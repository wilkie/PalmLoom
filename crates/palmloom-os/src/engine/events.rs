//! The event queue, the key queue, the pen, and the ticks that nil events
//! wait out [measured: case:events].

// The traps answer alike, some never failing.
#![allow(clippy::unnecessary_wraps)]

use std::collections::VecDeque;

use super::fatal::Stroke;
use super::{Answer, CYCLES_PER_TICK, Engine, TICK, fatal, fault};

/// An `EventType`'s size: its type, the pen, and 16 bytes of data.
pub(super) const EVENT: usize = 24;
/// How many events the queue holds: an eleventh is a fatal error
/// [measured: case:events#queue].
const QUEUE: usize = 10;
/// What `EvtKeyQueueSize` and `EvtPenQueueSize` answer, in bytes
/// [measured: case:events#keys, case:events#pen].
const KEY_QUEUE: u32 = 64;
const PEN_QUEUE: u32 = 256;
pub(super) const PEN_DOWN: u16 = 1;
pub(super) const PEN_UP: u16 = 2;
const PEN_MOVE: u16 = 3;
/// The ticks from one of a drag's `penMoveEvent`s to the next [measured:
/// case:pendrag, a scout of its times: every second tick].
const MOVE_TICKS: u32 = 2;

/// The clocks the system's interrupt takes of every tick, not in the
/// program's own (`CYCLES_PER_TICK`): 165,804 but those.
pub(super) const TICKS_OWN: u64 = 1_158;

/// The clocks a read of the digitizer takes from a program woken by it:
/// 159 fewer polls of 308 to the next tick [measured: case:waitpen], and
/// 44 waits out at a read, traced in fifteen programs, 47,900 past those
/// that are not.
const DIGITIZER_CLOCKS: u64 = 47_900;

/// The clocks past a tick's interrupt that `EvtGetEvent`, waiting, goes on
/// at as the pen is lifted (23 taps of fifteen programs, traced).
const LIFTED_PAST: u64 = 12_360;
/// The ticks the host holds a drag at its first point before it moves,
/// and at its last before it lifts it (`oracle/host/record.lua`).
const DWELL: u32 = 10;
const DWELL_END: u32 = 30;

/// The ticks from a stroke in the writing area seen begun to its being made
/// out: two fewer than the host draws it in (239 of 276 strokes traced, the
/// rest while the program was busy).
fn stroke_ticks(ms: u32) -> u32 {
    (ms / 10).saturating_sub(2)
}

pub(super) const KEY_DOWN: u16 = 4;
const WIN_ENTER: u16 = 5;
const WIN_EXIT: u16 = 6;

/// A window event to come: its type, the window entered, the one exited,
/// and the point it says where that is not the last one's. Window events
/// say the last point made the draw window's, which is the active one but
/// where a menu is open [measured: case:menus].
pub(super) type Change = (u16, u32, u32, Option<(i16, i16)>);

/// What a stroke before leaves waiting for the next.
#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub(super) enum Waiting {
    #[default]
    Nothing,
    /// The extended shift, a line down and right in the letters' half,
    /// waiting for the stroke it changes.
    Extended,

}

/// Whether Graffiti reads the strokes of the writing area.
#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub(super) enum Reading {
    #[default]
    On,
    Off,
}

/// What Graffiti keeps between strokes.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub(super) struct GraffitiInput {
    /// What a stroke before leaves waiting.
    pub(super) waiting: Waiting,
    /// Whether a form's indicator shows the extended shift, which it does
    /// after a field tapped has ended it, until next drawn.
    pub(super) extended_shown: bool,
    /// Whether the last stroke or tap was in the numbers' half.
    pub(super) numbered: bool,
    /// After the shortcut stroke, `graffiti::SHORTCUT`, the letters of a
    /// shortcut's name written since.
    pub(super) shortcut: Option<Vec<u8>>,
    /// The punctuation shift, a tap in the writing area: whether in the
    /// numbers' half.
    pub(super) punctuation: Option<bool>,
    /// A P after the punctuation shift, which makes nothing, but takes the
    /// next tap or line in its half with it: whether in the numbers'.
    pub(super) swallows: Option<bool>,
    /// The pen down in the writing area for no stroke: a tap, read when it
    /// is lifted.
    pub(super) tapping: bool,
    /// The indicator where a program has placed it, and whether it is on,
    /// until a form is made active; else it is the active form's, on while
    /// that is shown.
    pub(super) placed: Option<Placed>,
    /// Where one was last, by a form gone since or a program, for one
    /// turned on with none placed.
    pub(super) last_place: (i32, i32),
    /// What `GsiSetShiftState` has a program's indicator show, a glyph of
    /// the symbol font, until Graffiti's own strokes change it.
    pub(super) state_set: Option<u8>,
    /// Whether strokes are read, as `EvtEnableGraffiti` has it.
    pub(super) reading: Reading,
    /// The points a program has put in Graffiti's store since it emptied
    /// it; none where it holds what the system's own strokes left.
    points: Option<Vec<(i16, i16)>>,
}

/// Where Graffiti's state indicator is, and whether it is on.
pub(super) type Placed = ((i32, i32), bool);

impl GraffitiInput {
    /// A field losing the focus, as `GrfFieldChange`: a shortcut ended
    /// [measured: case:shortcutends], the extended shift not [read out:
    /// +$1FD3A; measured: case:shiftleft].
    pub(super) fn field_changed(&mut self) {
        self.shortcut = None;
    }

    /// The store of points left with a stroke of the system's.
    pub(super) fn system_points(&mut self) {
        self.points = None;
    }

    /// A field given the focus, or tapped, `GrfSetState`: the extended
    /// shift ended, its mark left [measured: case:extendedshift#i], but a
    /// shortcut begun goes on [measured: case:shortcutfind].
    ///
    /// What a P under the punctuation shift left, ended too [measured:
    /// case:graffitiswallow3].
    pub(super) fn field_taken(&mut self) {
        self.swallows = None;
        self.waiting = Waiting::Nothing;
    }
}

/// What the system's small calls keep.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub(super) struct Small {
    /// `EvtWakeup` called, and no wait ended by the pen or a key since.
    woken: bool,
    /// Whether the pen down has ended a wait and is not said yet.
    unsaid: bool,
    /// Whether `HwrBatteryLevel` has read the battery.
    pub(super) level_reads: Vec<u32>,
    /// The battery's thresholds and what goes with them.
    pub(super) battery: super::time::Battery,
    /// The tick the auto-off time was last counted again from by a call
    /// or an alarm, and that of the last key it queued since, or nought.
    pub(super) used: (u32, u32),
    /// The ticks the system's timer ran at last of those it ran at one
    /// after another, the key that turns the device off queued at each.
    pub(super) timer_again: Vec<u32>,
    /// The flags `MemSetDebugMode` was given.
    pub(super) memory_debugged: u16,
    /// What the ROM's card says of itself, for `MemCardInfo`.
    pub(super) card: Option<super::rom::Card>,
    /// How many owners `SysNewOwnerID` has given.
    pub(super) owners: u16,
}

/// A tap on a silkscreen button: its key, and where.
type SilkTap = (u16, (i16, i16));

/// What is left of a pen's stroke for the system.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum PenLeft {
    Nothing,
    /// Lifted before its going down was asked for.
    Lifted,
    /// Its lifting said, what it wrote still there.
    Stroke,
}

/// What the engine keeps of events.
#[derive(Debug, Clone, PartialEq, Eq)]
pub(super) struct Events {
    pub(super) queue: VecDeque<[u8; EVENT]>,
    /// The events of the queue `EvtAddUniqueEventToQueue` gave an id, and
    /// it.
    ids: Vec<([u8; EVENT], u32)>,
    /// The busy flag `SysUIBusy` keeps.
    busy: bool,
    /// Each key's character, key code and modifiers.
    keys: VecDeque<[u16; 3]>,
    /// Where the pen last was, and whether it is down. At launch it is
    /// at (80, 59) and up [measured: case:events#start].
    pen: (i16, i16, bool),
    /// Ticks since the engine started: they pass as the program's clocks
    /// are spent and as nil events wait.
    pub(super) ticks: u32,
    /// The ticks when a control's enter event was last made, from which a
    /// repeating button's first repeat is timed.
    pub(super) entered: u32,
    /// Seconds the clock has been set on by, from where it starts.
    pub(super) clock: u32,
    /// The tick of the clock's next midnight, as it was last set
    /// (`Engine::midnight_from`), or of the last it passed since.
    pub(super) midnight: u32,
    /// How many times the program has set the clock.
    pub(super) times_set: u32,
    /// The point the last nil or key event gave, in the window it was given
    /// in; window events give it again, in theirs.
    last: (i16, i16),
    /// The active window, the one last left, and the window events to come
    /// of changing it: the type, the window entered and the one exited.
    pub(super) active: u32,
    exited: u32,
    /// The window `WinSetActiveWindow` was given, made active and drawn
    /// in when its enter event is got.
    pub(super) activating: Option<u32>,
    /// Each with the point it says, where that is not the last one's.
    changes: VecDeque<Change>,
    /// The pen on the glass, where a probe has asked for it: where, and
    /// the tick it is lifted at; whether an event has said it is down, and
    /// where it went down; how much of what the probe has written is read.
    touch: Option<(i16, i16, u32)>,
    /// Every time the pen has been put down, the tick it went down, the
    /// tick it was lifted and the column it left, for the emulator's
    /// battery.
    pub(super) presses: Vec<(u32, u32, i16)>,
    /// When the host puts the pen down: the tick, and the clocks into it.
    struck: Vec<(u32, u64)>,
    /// The hard buttons pressed so far: the character of each, the tick it
    /// went down so many clocks before, and the ticks it was held.
    pub(super) button_presses: Vec<(u16, u32, u64, u32)>,
    said_down: bool,
    /// The tick the pen, held as its queue was flushed, is found down
    /// again at.
    seen_again: u32,
    /// The tick the stroke in the writing area is made out by.
    written_by: u32,
    /// Whether the window under the pen has been made active for it.
    entered_for_pen: bool,
    pen_left: PenLeft,
    start: (i16, i16),
    pub(super) read: usize,
    /// What a probe has asked of the host for later, for while it waits
    /// inside a call: taps, each where, when and for how long, and
    /// pictures, each its name and whether its rows are wanted.
    pub(super) later: VecDeque<Later>,
    /// A Graffiti stroke the pen is drawing: its points on the digitizer,
    /// and how long it takes, in milliseconds.
    pub(super) stroke: Option<(Vec<(i16, i16)>, u32)>,
    /// The points of the stroke whose `penUpEvent` was given last, till
    /// the next event is asked for: what `EvtDequeuePenPoint` reads.
    drawn: Option<VecDeque<(i16, i16)>>,
    /// That stroke as the host drew it, and in how many milliseconds: a
    /// tap, its one point.
    traced: Option<(Vec<(i16, i16)>, u32)>,
    pub(super) small: Small,
    /// A stroke over the display being drawn: its points, the tick it
    /// began, the ticks it takes, and the tick of its next move.
    drag: Option<Drag>,
    /// What Graffiti keeps between strokes.
    pub(super) graffiti: GraffitiInput,
}

impl Events {
    /// The events and windows' changes of the program before forgotten;
    /// the pen, the clock and what the host will do stay, and the keys not
    /// yet taken, a queue of their own [read out: Palm III ROM 3.0 +$32F1A,
    /// `EvtInitialize`; measured: case:corpus/dialogsleft, the low
    /// battery's key come after a hard button's].
    pub(super) fn reset(&mut self) {
        let new = Self::default();
        self.queue.clear();
        self.ids.clear();
        self.changes.clear();
        (self.active, self.exited, self.activating) = (new.active, new.exited, None);
        // A tap over already and not told of yet is still in the pen's
        // queue, for the next program however long it is in asking
        // [measured: case:corpus/bpm2dlyback, two taps made while it waits,
        // Applications', then one the Launcher opens Memo Pad by].
        if self.pen_left == PenLeft::Lifted
            && !self.said_down
            && self.drag.is_none()
            && let Some((x, y, until)) = self.touch.take()
        {
            // As it was pressed, and entered among the presses again when it
            // is taken.
            let (at, ticks) = self.presses.pop().map_or((until, 0), |(down, up, _)| (down, up - down));
            self.pen_left = PenLeft::Nothing;
            self.entered_for_pen = false;
            self.later.push_front(Later::Tap { x, y, at: at.min(self.ticks), ticks });
        }
    }
}

/// The first hard button's key, `vchrHard1`, the others after it; the
/// scroll button's halves', `vchrPageUp` and `vchrPageDown`; the modifiers
/// a hard button's key has, a command key's and auto-repeat's [measured:
/// case:buttonpress].
pub(super) const HARD_KEYS: u16 = 0x0204;
pub(super) const PAGE_UP: u16 = 0x000B;
pub(super) const PAGE_DOWN: u16 = 0x000C;
pub(super) const COMMAND: u16 = 0x0008;
/// The menu button's key.
pub(super) const MENU_KEY: u16 = 0x0105;
const AUTO_REPEAT: u16 = 0x0080;
/// `poweredOnKeyMask`: the key's button turned the device on.
pub(super) const POWERED_ON: u16 = 0x0100;

/// A stroke over the display, a drag, being drawn.
#[derive(Debug, Clone, PartialEq, Eq)]
struct Drag {
    points: Vec<(i16, i16)>,
    /// The tick it is seen going down, and the one it is seen lifted.
    down: u32,
    until: u32,
    /// The display's frame the host puts it down at, in thousandths of a
    /// tick from the reference's power on.
    put: u64,
    /// The ticks it is held there.
    dwell: u32,
    /// The tick of the last sample that finds it down.
    last: u32,
    /// How many ticks the host moves it for.
    ticks: u32,
    next: u32,
    /// Where the last event of it said the pen was, on the display.
    told: (i16, i16),
    /// The tick it is taken from: its going down, or the first sample of
    /// it since the pen's queue was flushed.
    from: u32,
    /// Whether it was lifted before the program came to it: then nothing
    /// follows it [measured: case:busyzoo#2 form].
    over: bool,
}

/// Where a program puts the tick `EvtGetEvent` is to give it a `nilEvent`
/// by, whatever its timeout, nought for none: the system's own, in low
/// memory, as the Date Book writes it [read out: +$3330E].
pub(super) const WAKE_BY: u32 = 0x1D2;

/// The pen is seen going down by the fifth of the digitizer's samples, every
/// second tick from the first tick after the host puts it down: this long
/// after that at the least, in thousandths of a tick (`Engine::pen_seen`).
const SEEN: u64 = 8_000;
/// The ticks before the pen is said to be down that the digitizer is read.
const SETTLING: u32 = 6;
/// How long before a sample of the pen is said the digitizer found it.
const FOUND: u64 = 3_700;

/// How far the ticks here run behind hundredths of a second from the
/// reference's power on, by a tick, in thousandths: a tick is 165,804 of the
/// processor's 16,580,608 clocks a second, a hundredth 165,806.08, which
/// parts them by a fortieth of a tick in 2,000 (the digitizer's reads traced
/// in forty cases, 35,000 of them, to tick 8,500: 0.01247 in a thousand
/// ticks, each within 0.003). The tick's edge is where its interrupt falls:
/// 2,790 clocks before the first call of a read (2,763 calls in steady
/// loops, one in each tick longer by the interrupt: traced).
fn behind(tick: u32) -> u64 {
    226_923 - u64::from(tick) / 80
}

/// The program's clocks into a tick at which a second of the device's power
/// on begins, where one does in it.
pub(super) fn second_within(tick: u32) -> Option<u64> {
    const SECOND: u64 = 100_000;
    let past = (u64::from(tick) * 1_000 + behind(tick)) % SECOND;
    let left = (SECOND - past) % SECOND;
    (left < 1_000).then(|| (left * (CYCLES_PER_TICK + TICKS_OWN) / 1_000).saturating_sub(TICKS_OWN))
}

/// The first of the host's display's frames at a time or after it, or the
/// last not past it, in thousandths of a tick from the reference's power
/// on: three frames are five ticks.
fn frame_from(time: u64) -> u64 {
    (time * 3).div_ceil(5_000) * 5_000 / 3
}

fn frame_by(time: u64) -> u64 {
    time * 3 / 5_000 * 5_000 / 3
}

impl Drag {
    /// A drag seen going down at a tick: moved by the host at each of its
    /// display's frames, held `DWELL` first and `DWELL_END` last, and seen
    /// lifted four ticks after the first of the digitizer's samples, every
    /// second tick from its going down, that finds it so (five drags
    /// traced to the tick: case:fielddragscroll).
    fn seen(points: Vec<(i16, i16)>, down: u32, ticks: u32) -> Self {
        const LIFTED: u64 = 1_600;
        let put = frame_by((u64::from(down) * 1000 + behind(down)).saturating_sub(SEEN));
        // Held at its ends over the display alone: in the writing area it
        // is lifted the frame after it comes to its end.
        let (dwell, held) = if points[0].1 < 160 { (DWELL, u64::from(DWELL_END) * 1000) } else { (0, 1) };
        let moved = frame_from(put + u64::from(dwell + ticks) * 1000);
        let up = frame_from(moved + held);
        // The last sample that finds it, often before the last place it was
        // moved to in the writing area [measured: case:penflush, ten
        // lengths].
        let found = (up + LIFTED).saturating_sub(u64::from(down) * 1000 + behind(down) + 1);
        let last = down + (found / 2_000) as u32 * MOVE_TICKS;
        let lifted = up + LIFTED;
        let after = lifted.saturating_sub(u64::from(down) * 1000 + behind(down));
        let until = down + after.div_ceil(2_000) as u32 * MOVE_TICKS + 4;
        let told = (points[0].0, digitized(i32::from(points[0].1)) as i16);
        Self {
            points,
            down,
            until,
            put,
            dwell,
            last,
            told,
            ticks,
            next: down + MOVE_TICKS,
            from: down,
            over: false,
        }
    }

    /// Where the pen is found at a tick, on the display: as far along the
    /// stroke's points as the host had moved it 3.7 ticks before, at an
    /// even speed, y found as the digitizer finds it.
    fn at(&self, tick: u32) -> (i16, i16) {
        let tick = tick.min(self.last);
        let began = self.put + u64::from(self.dwell) * 1000;
        let frame = frame_by((u64::from(tick) * 1000 + behind(tick)).saturating_sub(FOUND));
        let whole = self.ticks * 1000;
        let gone = u32::try_from(frame.saturating_sub(began)).unwrap_or(whole).min(whole);
        let fraction = if whole == 0 {
            1.0
        } else {
            f64::from(gone) / f64::from(whole)
        };
        let length = |a: (i16, i16), b: (i16, i16)| {
            f64::from(b.0 - a.0).hypot(f64::from(b.1 - a.1))
        };
        let total: f64 = self.points.windows(2).map(|w| length(w[0], w[1])).sum();
        let mut left = fraction * total;
        let mut found = self.points[self.points.len() - 1];
        for w in self.points.windows(2) {
            let part = length(w[0], w[1]);
            if left <= part {
                let along = if part > 0.0 { left / part } else { 1.0 };
                let step = |a: i16, b: i16| (f64::from(a) + f64::from(b - a) * along).round() as i16;
                found = (step(w[0].0, w[1].0), step(w[0].1, w[1].1));
                break;
            }
            left -= part;
        }
        (found.0, digitized(i32::from(found.1)) as i16)
    }
}

/// A step of a program case's timeline, at a tick.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Step {
    /// A picture taken, at a tick and so many of the processor's clocks
    /// into it.
    Picture { name: String, at: u32, into: u64 },
    /// The pen put down at a point of the screen, and lifted so many ticks
    /// later: seen at a tick, put down at another and so many of the
    /// processor's clocks into it.
    Tap { x: i16, y: i16, at: u32, held: u32, struck: (u32, u64) },
    /// A stroke of the pen begun at a tick, through the points, over so many
    /// milliseconds, put down as a tap is.
    Stroke { points: Vec<(i16, i16)>, at: u32, ms: u32, struck: (u32, u64) },
    /// Keys typed, their characters queued at a tick and so many of the
    /// processor's clocks into it.
    Keys { text: Vec<u8>, at: u32, into: u64 },
    /// A hard button pressed so many of the processor's clocks before a
    /// tick, by its name, and held so many ticks.
    Button { name: String, at: u32, early: u64, held: u32 },
}

/// A probe's request for later (`oracle/host/record.lua`).
#[derive(Debug, Clone, PartialEq, Eq)]
pub(super) enum Later {
    Tap {
        x: i16,
        y: i16,
        at: u32,
        ticks: u32,
    },
    /// A stroke of the pen the host draws: its points on the digitizer,
    /// when it begins, in ticks, and how long it takes, in milliseconds.
    Stroke {
        points: Vec<(i16, i16)>,
        at: u32,
        ms: u32,
    },
    /// Keys the host types, its `EvtEnqueueKey` queuing them, and when, in
    /// ticks, and the clocks into that one.
    Keys {
        text: Vec<u8>,
        at: u32,
        into: u64,
        /// Whether a probe asked for them, and the time is when: the host
        /// queues them as the program next asks for an event after it. Of a
        /// play it is when they were queued.
        asked: bool,
    },
    /// A hard button the host presses: its key's character, when it goes
    /// down, so many clocks before a tick, and how long it is held, in
    /// ticks.
    Button {
        character: u16,
        at: u32,
        early: u64,
        held: u32,
    },
    /// A key the system queues of itself, and when, so many clocks before
    /// a tick: a hard button's as it is let go.
    Key {
        key: [u16; 3],
        at: u32,
        early: u64,
    },
    /// A picture, and when it is taken: the tick, and the clocks into it,
    /// where they are known.
    Picture {
        name: String,
        rows: bool,
        at: u32,
        into: Option<u64>,
    },
}

impl Later {
    /// When it is.
    fn at_mut(&mut self) -> &mut u32 {
        match self {
            Self::Tap { at, .. }
            | Self::Stroke { at, .. }
            | Self::Keys { at, .. }
            | Self::Button { at, .. }
            | Self::Key { at, .. }
            | Self::Picture { at, .. } => at,
        }
    }
}

impl Default for Events {
    fn default() -> Self {
        Self {
            clock: 0,
            midnight: super::time::FIRST_MIDNIGHT,
            times_set: 0,
            queue: VecDeque::new(),
            ids: Vec::new(),
            busy: false,
            keys: VecDeque::new(),
            pen: (80, 59, false),
            ticks: 0,
            entered: 0,
            last: (0, 0),
            active: 0,
            exited: 0,
            activating: None,
            button_presses: Vec::new(),
            changes: VecDeque::new(),
            touch: None,
            presses: Vec::new(),
            struck: Vec::new(),
            said_down: false,
            seen_again: 0,
            written_by: 0,
            pen_left: PenLeft::Nothing,
            entered_for_pen: false,
            start: (0, 0),
            read: 0,
            later: VecDeque::new(),
            stroke: None,
            drawn: None,
            traced: None,
            small: Small::default(),
            drag: None,
            graffiti: GraffitiInput::default(),
        }
    }
}

impl Events {
    /// The windows' events still to be given.
    pub(super) fn changes_to_come(&self) -> VecDeque<Change> {
        self.changes.clone()
    }

    pub(super) fn put_back_changes(&mut self, changes: VecDeque<Change>) {
        self.changes = changes;
    }

}

impl Engine {
    fn read_event(&self, at: u32) -> Result<[u8; EVENT], super::Stop> {
        let mut event = [0; EVENT];
        for (index, byte) in event.iter_mut().enumerate() {
            *byte = self.byte(at + index as u32)?;
        }
        Ok(event)
    }

    /// Where the active window is on the display: points in events are
    /// given in its coordinates [measured: case:forms#popup].
    pub(super) fn active_origin(&self) -> Result<(i16, i16), super::Stop> {
        if self.events.active == 0 {
            return Ok((0, 0));
        }
        let ([x, y, _, _], _) = self.window_rectangles(self.events.active)?;
        Ok((x as i16, y as i16))
    }

    /// Writes an event's type, that the pen is not down, and a point: its
    /// tap count and data are left as they were.
    fn write_pen_event(&mut self, at: u32, kind: u16, (x, y): (i16, i16)) -> Answer {
        self.write16(at, kind)?;
        self.write(at + 2, &[0])?;
        self.write16(at + 4, x as u16)?;
        self.write16(at + 6, y as u16)
    }

    /// Where the draw window is on the display: window events' points are
    /// given in its coordinates [measured: case:menus, the bar's].
    pub(super) fn draw_origin(&self) -> Result<(i16, i16), super::Stop> {
        let ([x, y, _, _], _) = self.window_rectangles(self.draw)?;
        Ok((x as i16, y as i16))
    }

    /// The pen, in the active window's coordinates; kept for the window
    /// events to come.
    pub(super) fn pen_here(&mut self) -> Result<(i16, i16), super::Stop> {
        let (x, y, _) = self.events.pen;
        let (left, top) = self.active_origin()?;
        self.events.last = (x - left, y - top);
        Ok(self.events.last)
    }

    /// Makes a window the active one: a `winExitEvent` from the one there
    /// was, if any, and a `winEnterEvent` to this, if any, to come before
    /// any other event. Each says the window entered and the one exited:
    /// an enter event's, the one last exited, even after it is gone
    /// [measured: case:forms#goto, case:forms#popup, case:forms#again].
    pub(super) fn set_active_window(&mut self, window: u32) {
        self.let_activation_go(window);
        let was = self.events.active;
        if was == window {
            return;
        }
        self.change_window(was, window, None);
    }

    /// `void WinSetActiveWindow(WinHandle winHandle)`: nothing changed
    /// yet; the next `EvtGetEvent` gives a `winExitEvent` and a
    /// `winEnterEvent`, each with the window and the one before, and the
    /// enter makes the window the active one and the one drawn in. The
    /// window already active, an enter alone, from nil [measured:
    /// case:winactive, an off-screen window and a form's].
    pub(super) fn win_set_active_window(&mut self) -> Answer {
        let window = self.window_handle(self.arg32(0)?)?;
        if window == 0 && self.events.active == 0 {
            // None, where there is none: nothing to come of it [read out:
            // Palm III ROM 3.0 +$4A3E4].
            self.let_activation_go(0);
        } else if window == self.events.active {
            self.enter_alone(window);
        } else {
            self.activate_later(window);
        }
        Ok(())
    }

    /// The enter to come of the window that is the active one already.
    pub(super) fn enter_alone(&mut self, window: u32) {
        self.events.changes.push_back((WIN_ENTER, window, 0, None));
        self.events.activating = Some(window);
    }

    /// A window made the active one by the enter the next `EvtGetEvent`
    /// gives: its exit and enter to come, the active one as it was until
    /// then. One such alone is kept, the last asked for [read out: Palm III
    /// ROM 3.0 +$4A3C2; measured: case:dialoghandler, a dialog done as the
    /// form behind it is drawn].
    pub(super) fn activate_later(&mut self, window: u32) {
        self.let_activation_go(window);
        let was = self.events.active;
        self.change_window(was, window, None);
        self.events.active = was;
        self.events.activating = Some(window);
    }

    /// No window made the active one, by the exit the next `EvtGetEvent`
    /// gives [read out: +$4A3C2, +$3324A; measured: case:closekept#two
    /// kept].
    pub(super) fn activate_none(&mut self) {
        if self.events.active == 0 {
            self.let_activation_go(0);
        } else {
            self.activate_later(0);
        }
    }

    /// What was to come of a window asked to be active before another was,
    /// not to come; but the exit of one gone since does, for the other
    /// [read out: Palm III ROM 3.0 +$4A3D2, +$4A766].
    fn let_activation_go(&mut self, window: u32) {
        if self.events.activating.take().is_none() {
            return;
        }
        let gone = self.events.active == 0;
        self.events.changes.retain_mut(|change| {
            change.1 = window;
            gone && change.0 == WIN_EXIT
        });
    }

    /// The window events of a change, made whether or not the window is
    /// the one already active: a menu makes its bar active again so
    /// [measured: case:menus#Options].
    pub(super) fn change_window(&mut self, was: u32, window: u32, points: Option<[(i16, i16); 2]>) {
        if was != 0 {
            let point = points.map(|points| points[0]);
            self.events
                .changes
                .push_back((WIN_EXIT, window, was, point));
            self.events.exited = was;
        }
        if window != 0 {
            // The exit of one deleted, still to come, says the window made
            // active since [read out: Palm III ROM 3.0 +$4A762, +$4A3DE;
            // measured: case:forms#returned].
            for change in &mut self.events.changes {
                if change.0 == WIN_EXIT && change.1 == 0 {
                    change.1 = window;
                }
            }
            let exited = self.events.exited;
            let point = points.map(|points| points[1]);
            self.events
                .changes
                .push_back((WIN_ENTER, window, exited, point));
        }
        self.events.active = window;
    }

    /// The pen gone down outside the active window, in another: that one
    /// made active, its window events saying the pen's point made the draw
    /// window's, and then that made the draw window's again
    /// [measured: case:menus#away, case:menus#Options, case:menus#About].
    pub(super) fn pen_into_window(&mut self, (x, y): (i16, i16)) -> Answer {
        let active = self.events.active;
        let inside = |[left, top, width, height]: [i32; 4]| {
            let (x, y) = (i32::from(x), i32::from(y));
            x >= left && x < left + width && y >= top && y < top + height
        };
        // With none active, as after a list popped up before any event, the
        // one under the pen is made it, an enter alone [read out: Palm III
        // ROM 3.0 +$32E76; measured: case:latezoo#0 popup].
        if active == 0 {
            if let Some(under) = self.window_under(inside)? {
                let (left, top) = self.draw_origin()?;
                let point = (x - left, y - top);
                self.change_window(0, under, Some([point, point]));
            }
            return Ok(());
        }
        let (bounds, _) = self.window_rectangles(active)?;
        // A modal window stays active, and the pen's events are its, its
        // point outside it [measured: case:mailreplyoutside#above, Mail's
        // Reply Options; its trace: `EvtGetEvent`'s `RctPtInRectangle` of
        // the active window, and no window events].
        if inside(bounds) || self.window_modal(active)? {
            return Ok(());
        }
        let Some(under) = self.window_under(inside)? else {
            return Ok(());
        };
        let (left, top) = self.draw_origin()?;
        let exit = (x - left, y - top);
        let enter = (exit.0 - left, exit.1 - top);
        self.change_window(active, under, Some([exit, enter]));
        Ok(())
    }

    /// A probe's asking for the pen, read from what it has written: a
    /// record `pen`, `tap X Y`, `MS` puts it down at X,Y and lifts it MS
    /// milliseconds later (`oracle/host/record.lua`). Where the system
    /// finds it is the reference's digitizer's doing: x as it is, y in 160
    /// steps of 220 rows, which the emulator's analog input scales again,
    /// to steps of 1,024 a screen, and the OS calibrates linearly. Not
    /// one factor finds what nineteen taps found, 56 at 55 and 58 at 58,
    /// 80 at 80 and 93 at 92; the two roundings do, the second by a
    /// factor from 0.21411 to 0.21417, of which one is taken
    /// [measured: case:taps, case:fields#tap, case:tables#below,
    /// case:alerts, case:popups, case:writingedge, 176 at 176].
    pub(super) fn read_pen_requests(&mut self) {
        let sent = &self.machine.sent;
        let mut found = None;
        let before = self.events.later.len();
        while let Some(end) = sent[self.events.read..].iter().position(|&b| b == b'\n') {
            let line = &sent[self.events.read..self.events.read + end];
            self.events.read += end + 1;
            let Ok(line) = std::str::from_utf8(line) else {
                continue;
            };
            let mut fields = line.split('\t');
            let (Some(function), Some(args), Some(ms)) =
                (fields.next(), fields.next(), fields.next())
            else {
                continue;
            };
            let Ok(ms) = ms.parse::<u32>() else {
                continue;
            };
            if function == "picture" || function == "picture rows" {
                let picture = Later::Picture {
                    name: args.to_string(),
                    rows: function == "picture rows",
                    at: self.events.ticks + ms / 10,
                    into: None,
                };
                self.events.later.push_back(picture);
                continue;
            }
            // Keys the host types: `key`, `type TEXT after D`
            // (`oracle/host/record.lua`).
            if function == "key" {
                let typed = args
                    .strip_prefix("type ")
                    .and_then(|rest| rest.rsplit_once(" after "));
                if let Some((text, after)) = typed
                    && let Ok(after) = after.parse::<u32>()
                {
                    let at = self.events.ticks + after / 10;
                    self.events.later.push_back(Later::Keys {
                        text: text.as_bytes().to_vec(),
                        at,
                        into: 0,
                        asked: true,
                    });
                }
                continue;
            }
            if function == "button" {
                self.events.later.extend(button_request(args, ms, (self.events.ticks, self.cpu.cycles.saturating_sub(self.cycles_counted))));
                continue;
            }
            if function != "pen" {
                continue;
            }
            // A stroke: `stroke X,Y X,Y ... after D`, MS.
            if let Some(rest) = args.strip_prefix("stroke ") {
                let Some((points, after)) = rest.rsplit_once(" after ") else {
                    continue;
                };
                let points: Option<Vec<(i16, i16)>> = points
                    .split(' ')
                    .map(|point| {
                        let (x, y) = point.split_once(',')?;
                        Some((x.parse().ok()?, y.parse().ok()?))
                    })
                    .collect();
                if let (Some(points), Ok(after)) = (points, after.parse::<u32>()) {
                    let (at, struck) = self.pen_seen(after);
                    self.events.struck.push(struck);
                    self.events.later.push_back(Later::Stroke { points, at, ms });
                }
                continue;
            }
            let words: Vec<&str> = args.split(' ').collect();
            let (["tap", x, y] | ["tap", x, y, "after", _]) = words.as_slice() else {
                continue;
            };
            let (Ok(x), Ok(y)) = (x.parse::<i32>(), y.parse::<i32>()) else {
                continue;
            };
            let y = digitized(y);
            if let ["tap", _, _, "after", after] = words.as_slice() {
                let Ok(after) = after.parse::<u32>() else {
                    continue;
                };
                let (at, struck) = self.pen_seen(after);
                self.events.struck.push(struck);
                // Seen lifted five ticks sooner than it is held after it
                // is seen down: the press seen ten ticks after the host
                // makes it, the lifting five (memoclip's taps held 0.2 s:
                // their points from 9.5 to 21.2 ticks after they are
                // asked for, lifted at 25.2: traced).
                self.events.later.push_back(Later::Tap {
                    x: x as i16,
                    y: y as i16,
                    at,
                    ticks: (ms / 10).saturating_sub(4),
                });
            } else {
                found = Some((x as i16, y as i16, ms));
            }
        }
        self.past_midnight(before, u32::MAX);
        if let Some((x, y, ms)) = found {
            self.events.touch = Some((x, y, self.events.ticks + ms / 10));
            self.events.presses.push((self.events.ticks, self.events.ticks + ms / 10, x));
            self.events.pen = (x, y, true);
        }
    }

    /// The tick the pen is seen going down, put down so many milliseconds
    /// after the request is written. The host's pen is put down at the next
    /// of its display's frames, sixty a second from the reference's power
    /// on, and seen at the first tick `SEEN` after that. Beside it, the tick
    /// it is put down in, and the clocks into that.
    fn pen_seen(&self, after: u32) -> (u32, (u32, u64)) {
        // In thousandths of a tick.
        let into = (self.cpu.cycles - self.cycles_counted + TICKS_OWN) * 1000 / (CYCLES_PER_TICK + TICKS_OWN);
        let now = self.events.ticks;
        let put = u64::from(now) * 1000 + into + u64::from(after) * 100 + behind(now);
        if self.trace {
            eprintln!("PUT {now} {into} {after}");
        }
        let down = frame_from(put).saturating_sub(behind(now + after / 10));
        let struck = ((down / 1000) as u32, down % 1000 * CYCLES_PER_TICK / 1000);
        ((down + SEEN).div_ceil(1000) as u32, struck)
    }

    /// A step of a program case's timeline, as the host plays it
    /// (`oracle/host/record.lua`): a picture taken, keys typed, or a tap
    /// or a hard button at a tick, held so many. Whether it is a step
    /// played here: a hard button but those measured is not.
    pub(super) fn timeline_step(&mut self, step: Step) -> bool {
        let later = match step {
            Step::Picture { name, at, into } => Later::Picture {
                name,
                rows: false,
                at,
                into: Some(into),
            },
            Step::Tap { x, y, at, held, struck } => {
                self.events.struck.push(struck);
                Later::Tap {
                    x,
                    y: digitized(i32::from(y)) as i16,
                    at,
                    ticks: held,
                }
            }
            Step::Stroke { points, at, ms, struck } => {
                self.events.struck.push(struck);
                Later::Stroke { points, at, ms }
            }
            Step::Keys { text, at, into } => Later::Keys { text, at, into, asked: false },
            Step::Button { name, at, early, held } => {
                let Some(character) = button_character(&name) else {
                    return false;
                };
                Later::Button { character, at, early, held }
            }
        };
        self.events.later.push_back(later);
        self.past_midnight(self.events.later.len() - 1, u32::MAX);
        true
    }

    /// What the host is to do, from the `first` of it on, put where its time
    /// falls among the ticks, `STALL` of which the clock's midnight passes
    /// uncounted (`midnight_from`): later by so many where it was put past
    /// the midnight `before`, and sooner past the one there is now; within
    /// the two seconds, at their start.
    pub(super) fn past_midnight(&mut self, first: usize, before: u32) {
        let (now, midnight) = (self.events.ticks, self.events.midnight);
        for later in self.events.later.iter_mut().skip(first) {
            let at = later.at_mut();
            if before > now && *at > before {
                *at += super::time::STALL;
            }
            if midnight > now && *at > midnight {
                *at = at.saturating_sub(super::time::STALL).max(midnight);
            }
        }
    }

    /// A stroke drawn, its time passed: the pen down at its start, as the
    /// system says it once the stroke is over, and lifted when
    /// `SysHandleEvent` has taken it [measured: case:graffiti, its trace:
    /// the stroke's points are all queued before its `penDownEvent`, and
    /// its `penUpEvent` comes before the key]. The stroke kept for
    /// `SysHandleEvent`.
    fn stroke_now(&mut self, points: Vec<(i16, i16)>, at: u32, ms: u32) {
        let (x, y) = points[0];
        let left_at = points.last().map_or(x, |point| point.0);
        // Over the display, a drag: the pen down at its start, held there
        // `DWELL`, moved, held at its end `DWELL_END` and lifted, as the host
        // draws it [measured: case:pendrag].
        if y < 160 {
            // From when the pen went down, the program busy then or not: it
            // moves on meanwhile [measured: case:dragbusy].
            let down = at;
            let mut drag = Drag::seen(points, down, ms / 10);
            let until = drag.until;
            drag.over = until <= self.events.ticks;
            self.woken_by_pen(down);
            self.events.presses.push((down, until, left_at));
            // Over already, it is down and lifted at once to a program come
            // late, as a tap is [measured: case:busyzoo2#6 form].
            let now = self.events.ticks;
            let until = if until <= now { now + (until - down) } else { until };
            self.events.touch = Some((x, digitized(i32::from(y)) as i16, until));
            self.events.pen = (x, digitized(i32::from(y)) as i16, true);
            self.events.said_down = false;
            self.events.entered_for_pen = false;
            self.events.drag = Some(drag);
            self.events.stroke = None;
            return;
        }
        // In the writing area it is followed so too, till `SysHandleEvent`
        // is given its going down and waits it out [measured:
        // case:penflush#writing].
        let y = digitized(i32::from(y)) as i16;
        let now = self.events.ticks;
        let drawn = stroke_ticks(ms);
        let lifted = now.max(at + drawn);
        self.woken_by_pen(at);
        self.events.presses.push((lifted - drawn, lifted, left_at));
        let mut drag = Drag::seen(points.clone(), at, ms / 10);
        drag.over = lifted <= now;
        self.events.touch = Some((x, y, if drag.over { u32::MAX } else { drag.until }));
        self.events.pen = (x, y, true);
        self.events.said_down = false;
        self.events.entered_for_pen = false;
        self.events.written_by = lifted;
        self.events.drag = Some(drag);
        self.events.stroke = Some((points, ms));
    }

    /// Whether a window is the active one, the `winEnterEvent` that makes
    /// it so taken.
    pub(super) fn window_entered(&self, window: u32) -> bool {
        self.events.active == window
            && self.events.activating.is_none()
            && !self.events.changes.iter().any(|&(kind, entered, _, _)| kind == WIN_ENTER && entered == window)
    }

    /// An alert shown over a popup list, which closes with it: the alert's
    /// exit stays to come, what it was to make active does not [read out:
    /// Palm III ROM 3.0 +$4A3D2, +$426A6; measured: case:alarmlist].
    pub(super) fn activation_over_left(&mut self, list: u32) {
        if self.events.active == list {
            return;
        }
        self.events.activating = None;
        self.events.changes.retain(|change| change.0 == WIN_EXIT);
        self.events.active = 0;
    }

    /// The `nilEvent` `EvtWakeup` has coming, taken by a wait of the
    /// system's own [measured: case:wakeinside].
    pub(super) fn wakeup_taken(&mut self) {
        self.events.small.woken = false;
    }

    /// The window events made so far taken by a dialog's own loop.
    pub(super) fn events_taken_by_dialog(&mut self) {
        self.events.changes.clear();
    }

    /// The events queued before a list popped up or a dialog of the
    /// system's waits, taken by its own loop, which has no use for them and
    /// leaves only an `appStopEvent`: a form just asked for never comes
    /// [read out: Palm III ROM 3.0 +$42526 to +$4265E; measured:
    /// case:popupqueue]. The pen's and the keys' are the loop's own to
    /// read.
    pub(super) fn queued_events_taken(&mut self) {
        let kept = [PEN_DOWN, PEN_UP, KEY_DOWN, super::system::APP_STOP].map(u16::to_be_bytes);
        self.events.queue.retain(|event| kept.iter().any(|kind| event[..2] == *kind));
    }

    /// The characters queued before an alert, taken by it and gone
    /// [measured: case:popupqueue#alert]; the buttons' keys, commands,
    /// left, but for the running program's own, which stops nothing and is
    /// dropped as a character is [measured: case:corpus/wwalk305, its
    /// trace, the Date Book's queued before the low battery's alert].
    pub(super) fn queued_characters_taken(&mut self) {
        let mut keys = std::mem::take(&mut self.events.keys);
        keys.retain(|&[key, _, modifiers]| modifiers & COMMAND != 0 && !self.own_button(key));
        self.events.keys = keys;
    }

    /// The pen put down for a dialog waiting inside a call, at the next tap
    /// a probe asked for later, the time passing to it: where, on the
    /// display. An event already says it is down, so its lifting gives a
    /// `penUpEvent` and its going down none [measured: case:popups].
    pub(super) fn tap_later(&mut self) -> Result<(i16, i16), super::Stop> {
        self.read_pen_requests();
        let Some(index) = self
            .events
            .later
            .iter()
            .position(|later| match later {
                Later::Tap { .. } => true,
                Later::Stroke { points, .. } => points.first().is_some_and(|&(_, y)| y < 160),
                _ => false,
            })
        else {
            return fault("a dialog waits for the pen, and no tap is asked for");
        };
        // A drag over the display, its pen down at its start, followed as
        // the dialog follows the pen [measured: case:tipstaps#dragged].
        let (x, y, at, ticks) = match self.events.later.remove(index) {
            Some(Later::Tap { x, y, at, ticks }) => (x, y, at, ticks),
            Some(Later::Stroke { points, at, ms }) => {
                self.stroke_now(points, at, ms);
                self.events.said_down = true;
                let (x, y, _) = self.events.pen;
                // Over already, as a tap's is below.
                let now = self.events.ticks;
                if self.events.drag.as_ref().is_some_and(|drag| drag.until <= now) {
                    self.events.touch = Some((x, y, now));
                }
                // Its lift is this drag's, not of the tap that opened the
                // dialog, the silkscreen's Find [measured:
                // case:dialogdrag#within].
                self.events.start = (x, y);
                return Ok((x, y));
            }
            _ => return fault("a tap asked for, and not one"),
        };
        // Waited for: what was spent before it gone with the waiting
        // (Patience's dialog, its drawing charged, ends as the device's
        // does after its tap: traced).
        self.woken_by_pen(at);
        self.events.drag = None;
        self.pressed((x, y), at, ticks);
        // Lifted already, the dialog come late to it: not waited for, nor
        // the time it was held spent again [measured:
        // case:corpus/di27keys2, five taps made before its alert, traced].
        let now = self.events.ticks;
        if at + ticks <= now {
            self.events.touch = Some((x, y, now));
        }
        self.events.pen = (x, y, true);
        self.events.said_down = true;
        self.events.entered_for_pen = false;
        self.events.start = (x, y);
        Ok((x, y))
    }

    /// The next step of the pen a dialog waits for, where it is a stroke or
    /// a tap in the writing area: taken as `SysHandleEvent` takes it, the
    /// keys it makes queued, where `read` says, or let pass; and whether it
    /// was.
    pub(super) fn writing_later(&mut self, read: bool) -> Result<bool, super::Stop> {
        self.read_pen_requests();
        if self.button_stroke_later()? {
            return Ok(true);
        }
        let writing = |x: i16, y: i16| y >= 160 && (27..133).contains(&x);
        let Some(index) = self
            .events
            .later
            .iter()
            .position(|later| matches!(later, Later::Tap { .. } | Later::Stroke { .. }))
        else {
            return Ok(false);
        };
        match self.events.later.get(index) {
            Some(Later::Stroke { points, .. }) if points.first().is_some_and(|&(x, y)| writing(x, y)) => {}
            Some(Later::Tap { x, y, .. }) if writing(*x, *y) => {}
            _ => return Ok(false),
        }
        let written = |y: i16| y >= super::system::WRITING_TOP;
        match self.events.later.remove(index) {
            Some(Later::Stroke { points, at, ms }) => {
                let left_at = points.last().map_or(0, |&(x, _)| x);
                self.pictures_until(Some(at))?;
                self.events.presses.push((at, at + stroke_ticks(ms), left_at));
                let lifted = self.events.ticks.max(at) + stroke_ticks(ms);
                self.pictures_taken(Some(lifted.saturating_sub(1)))?;
                self.woken_at(lifted);
                self.blink_overdue()?;
                if read && points.first().is_some_and(|&(_, y)| written(digitized(i32::from(y)) as i16)) {
                    self.graffiti_stroke(&points, ms)?;
                }
            }
            Some(Later::Tap { x, y, at, ticks }) => {
                self.events.presses.push((at, at + ticks, x));
                self.woken_at(self.events.ticks.max(at) + ticks);
                self.blink_overdue()?;
                if read && written(y) {
                    self.graffiti_tap(x, y)?;
                }
            }
            _ => {}
        }
        Ok(true)
    }

    /// The next step of the pen, where it is a stroke begun on one of the
    /// silkscreen's buttons: lifted on the same one, it is a tap there, left
    /// to be taken as one; anywhere else, it is waited out and nothing comes
    /// of it [read out: +$16AB4; measured: case:corpus/crossfind]. Whether
    /// it was waited out.
    fn button_stroke_later(&mut self) -> Result<bool, super::Stop> {
        let next = self
            .events
            .later
            .iter()
            .position(|later| matches!(later, Later::Tap { .. } | Later::Stroke { .. }));
        let Some(index) = next else {
            return Ok(false);
        };
        let Some(Later::Stroke { points, at, ms }) = self.events.later.get(index) else {
            return Ok(false);
        };
        let (at, ticks) = (*at, stroke_ticks(*ms));
        let (Some(&(x, y)), Some(&(last_x, last_y))) = (points.first(), points.last()) else {
            return Ok(false);
        };
        let Some(button) = super::system::silkscreen_button(x, y) else {
            return Ok(false);
        };
        if super::system::silkscreen_button(last_x, last_y) == Some(button) {
            self.events.later[index] = Later::Tap { x, y, at, ticks };
            return Ok(false);
        }
        self.events.later.remove(index);
        self.pictures_until(Some(at))?;
        self.events.presses.push((at, at + ticks, last_x));
        let lifted = self.events.ticks.max(at) + ticks;
        // The pictures of it held, the insertion point not turning till it
        // is lifted.
        self.pictures_taken(Some(lifted.saturating_sub(1)))?;
        self.woken_at(lifted);
        self.blink_overdue()?;
        Ok(true)
    }

    /// The next step of the pen a popup list waits for, where it is a tap
    /// on one of the silkscreen's four buttons: taken, and its key and
    /// where. Keys the host typed before it is lifted, the device asleep,
    /// are queued as the pen's going down is taken, before the button's
    /// [measured: case:popuptyped; case:corpus/wrldtimekeys, traced].
    pub(super) fn silkscreen_later(&mut self) -> Result<Option<SilkTap>, super::Stop> {
        self.read_pen_requests();
        self.masked_buttons_passed();
        let next = self
            .events
            .later
            .iter()
            .position(|later| matches!(later, Later::Tap { .. } | Later::Stroke { .. } | Later::Button { .. }));
        let Some(index) = next else {
            return Ok(None);
        };
        let Some(&Later::Tap { x, y, at, ticks }) = self.events.later.get(index) else {
            return Ok(None);
        };
        let Some(key) = super::system::silkscreen_button(x, y) else {
            return Ok(None);
        };
        self.events.later.remove(index);
        // The battery is read by it as by any other [measured:
        // case:corpus/formatsround].
        self.events.presses.push((at, at + ticks, x));
        self.woken_at(self.events.ticks.max(at) + ticks);
        self.blink_overdue()?;
        let now = self.events.ticks;
        while let Some(index) =
            self.events.later.iter().position(|later| matches!(later, Later::Keys { at, .. } if *at <= now))
        {
            if let Some(Later::Keys { text, .. }) = self.events.later.remove(index) {
                self.type_keys(&text);
            }
        }
        Ok(Some((key, (x, y))))
    }

    /// The pen's lifting left for the program to be told, its going down
    /// taken by a list's own loop.
    pub(super) fn pen_up_left(&mut self, (x, y): (i16, i16)) {
        self.events.touch = Some((x, y, self.events.ticks));
        self.events.pen = (x, y, true);
        self.events.start = (x, y);
        self.events.said_down = true;
    }

    /// Where a drag over the display is, on the display, at each of the
    /// digitizer's samples till it is lifted; none for a tap.
    pub(super) fn drag_samples(&self) -> Vec<(i32, i32)> {
        let Some(drag) = self.events.drag.as_ref().filter(|drag| !drag.over) else {
            return Vec::new();
        };
        (drag.down..drag.until)
            .step_by(MOVE_TICKS as usize)
            .map(|tick| {
                let (x, y) = drag.at(tick);
                (i32::from(x), i32::from(y))
            })
            .collect()
    }

    /// Where a drag over the display was, on the display, at each of the
    /// digitizer's samples till it was lifted, now, with their ticks.
    pub(super) fn drag_timed(&self) -> Vec<(u32, (i32, i32))> {
        let Some(drag) = self.events.drag.as_ref().filter(|drag| !drag.over) else {
            return Vec::new();
        };
        (drag.down..drag.until)
            .step_by(MOVE_TICKS as usize)
            .map(|tick| {
                let (x, y) = drag.at(tick);
                (tick, (i32::from(x), i32::from(y)))
            })
            .collect()
    }

    /// The insertion point's turn, due while the pen was down, taken as it
    /// is lifted, before what was written is made out (case:findcommand,
    /// traced: `InsPtCheckBlink`, then `GrfProcessStroke`).
    fn blink_overdue(&mut self) -> Answer {
        if self.insertion_due().is_some_and(|due| due <= self.events.ticks) {
            self.insertion_blink()?;
        }
        Ok(())
    }

    /// The pictures a probe asked for later, taken now, as the host takes
    /// them, those due before the next tap: written as the probe's records
    /// are. A dialog that waits for the pen takes them.
    pub(super) fn pictures_later(&mut self) -> Answer {
        self.read_pen_requests();
        self.pictures_before_tap()
    }

    /// The last point, set by a dialog that took the pen inside a call.
    pub(super) fn set_last_point(&mut self, point: (i16, i16)) {
        self.events.last = point;
    }

    /// Where the pen is now, on the display, a drag's moved to it.
    pub(super) fn pen_point(&mut self) -> (i16, i16) {
        self.pen_dragged();
        let (x, y, _) = self.events.pen;
        (x, y)
    }

    /// Where the pen went down, its going down not said yet: a drag's
    /// start, wherever it has moved to since [measured: case:dragbusy].
    fn pen_put_down(&self) -> (i16, i16) {
        let (x, y, _) = self.events.pen;
        self.events.drag.as_ref().map_or((x, y), |drag| drag.at(drag.from))
    }

    /// The pen moved to where a drag has it now, to its end once lifted.
    fn pen_dragged(&mut self) {
        if let Some(drag) = &self.events.drag {
            let (x, y) = drag.at(self.events.ticks);
            self.events.pen = (x, y, self.events.pen.2);
            if let Some((_, _, until)) = self.events.touch {
                self.events.touch = Some((x, y, until));
            }
        }
    }

    pub(super) fn pen_down_now(&self) -> bool {
        self.events
            .touch
            .is_some_and(|(_, _, until)| self.events.ticks < until)
    }

    /// When the pen goes down and is lifted that the program has not come
    /// to yet: the system follows it all the same.
    pub(super) fn pen_waiting(&self) -> impl Iterator<Item = (u32, u32)> + '_ {
        self.events.later.iter().filter_map(|later| match later {
            Later::Tap { at, ticks, .. } => Some((*at, at + ticks)),
            Later::Stroke { at, ms, .. } => Some((*at, at + ms / 10)),
            _ => None,
        })
    }

    /// The clocks the system's interrupts take of this tick to notice the
    /// pen put down, eight ticks before it is said to be, or to find it
    /// lifted, in the last three reads before that is said: the digitizer
    /// asked whether it is touched, not where [measured:
    /// case:corpus/tjtaps, its delays of 20 milliseconds, traced, within
    /// a thousand].
    ///
    /// Put down, its interrupt is its own (`pen_struck`), and the tick's after
    /// it takes 7,558 (Balloon's loop, traced).
    ///
    /// Of a program `woken` by that tick, less: what its waking waits for
    /// (63 of 20 programs, each within 80, traced).
    pub(super) fn pen_noticed(&self, woken: bool) -> u64 {
        const NOTICED: u32 = 8;
        let now = self.events.ticks;
        let taken = self.events.presses.last().map(|&(down, up, _)| (down, up));
        for (down, up) in self.pen_waiting().chain(taken) {
            if down.checked_sub(NOTICED) == Some(now) {
                return if woken { 5_010 } else { 7_558 };
            }
            if now < down || !(now - down).is_multiple_of(MOVE_TICKS) {
                continue;
            }
            match i64::from(up) - i64::from(now) {
                3 | 4 => return if woken { 6_090 } else { 8_700 },
                1 | 2 => return if woken { 5_210 } else { 7_760 },
                -1 | 0 => return if woken { 0 } else { 8_800 },
                _ => {}
            }
        }
        0
    }

    /// Whether the pen has been put down by so many clocks into a tick, in
    /// it.
    pub(super) fn pen_struck(&self, tick: u32, into: u64) -> bool {
        self.events.struck.iter().any(|&(at, from)| at == tick && into >= from)
    }

    /// Whether the digitizer is read this tick: every second one from the
    /// pen's going down till it is lifted. Of one put down while the
    /// program is busy, too, from six ticks before it is said to be down:
    /// the interrupt that sees it eight before, which takes little, then
    /// each read (`PenGetRawPen` while Find searches, two traced).
    /// The last three before it is said to be lifted find it up, and take
    /// next to nothing (BM's taps: traced). One lifted before the program
    /// came to it is read no more, though it is told of it then (Pac's
    /// taps, traced).
    pub(super) fn digitizer_read(&self) -> bool {
        const LIFTING: u32 = 4;
        let now = self.events.ticks;
        let read = |down: u32| now.wrapping_sub(down).is_multiple_of(MOVE_TICKS);
        let pressed = self.events.touch.is_some_and(|(_, _, until)| now < until.saturating_sub(LIFTING));
        pressed
            && self.events.presses.last().is_some_and(|&(down, up, _)| now < up.saturating_sub(LIFTING) && read(down))
            || self.events.later.iter().any(|later| {
                let (at, held) = match later {
                    Later::Tap { at, ticks, .. } => (*at, *ticks),
                    Later::Stroke { at, ms, .. } => (*at, ms / 10),
                    _ => return false,
                };
                now + SETTLING >= at && now + LIFTING < at + held && read(at)
            })
    }

    /// The clocks a read of the digitizer takes of a tick, the program
    /// running: the three before the pen is said to be down, which only
    /// gather its points, fewer, the one that says it more (Tank!, Time
    /// Alarm, `DianaK`, traced, within 300).
    pub(super) fn read_clocks(&self) -> u64 {
        const HELD: u64 = 51_380;
        let now = self.events.ticks;
        let taken = self.events.presses.last().map(|&(down, _, _)| down);
        let since = self.pen_waiting().map(|(down, _)| down).chain(taken).map(|down| i64::from(now) - i64::from(down));
        match since.filter(|since| *since >= -i64::from(SETTLING)).min() {
            Some(-6) => HELD - 1_364,
            Some(-4) => HELD - 1_304,
            Some(-2) => HELD - 1_044,
            Some(0) => HELD + 1_291,
            _ => HELD,
        }
    }

    /// How many ticks from now the pen is held.
    pub(super) fn held_ticks(&self) -> u32 {
        self.events
            .touch
            .map_or(0, |(_, _, until)| until.saturating_sub(self.events.ticks))
    }

    /// The first tick from now that the pen is up at, the one it is down
    /// with lifted and any put down since, which the program has not come
    /// to.
    pub(super) fn pen_free_at(&self) -> u32 {
        let mut free = self.events.ticks + self.held_ticks();
        while let Some((_, up)) = self.pen_waiting().find(|&(down, up)| down <= free && free < up) {
            free = up;
        }
        free
    }

    /// Whether the pen is lifted by this tick.
    pub(super) fn pen_up_by(&self, tick: u32) -> bool {
        self.events.touch.is_none_or(|(_, _, until)| until <= tick)
    }

    /// The pen followed until it is lifted, and its lifting taken by a
    /// dialog's own loop: no `penUpEvent` for it after.
    pub(super) fn take_pen_up(&mut self) {
        self.track_pen();
        self.events.said_down = false;
    }

    /// The tick the pen, down, is lifted by.
    pub(super) fn pen_until(&self) -> Option<u32> {
        self.events.touch.map(|(_, _, until)| until)
    }

    /// The pen followed until it is lifted, the ticks passing: where it was
    /// lifted, on the display. Each that follows it asks for it in a loop,
    /// and finds it lifted after the interrupt has read the digitizer, some
    /// 14,100 clocks into the tick (menus' 387 and fields' 67 taps of 69
    /// programs, traced).
    pub(super) fn track_pen(&mut self) -> (i16, i16) {
        const FOUND: u64 = 14_100;
        self.read_pen_requests();
        if let Some((_, _, until)) = self.events.touch {
            self.woken_past(self.events.ticks.max(until), FOUND);
        }
        self.pen_dragged();
        let (x, y, _) = self.events.pen;
        self.events.pen = (x, y, false);
        self.tapped_since().unwrap_or((x, y))
    }

    /// The last tap made since the one being handled, by a program come
    /// late to it: where, and the tick it is lifted at. The pen is found
    /// there, whichever tap's event is handled [read out: +$174DC,
    /// `EvtGetPen`; measured: case:corpus/bj11utaps, a button not pressed
    /// so].
    pub(super) fn tap_since(&self) -> Option<((i16, i16), u32)> {
        let now = self.events.ticks;
        let made = self.events.later.iter().filter_map(|later| match *later {
            Later::Tap { x, y, at, ticks } if at <= now => Some((at, ((x, y), at + ticks))),
            // A drag's end, or where it is yet [measured: case:busyzoo#6
            // form, case:busyzoo3#10 form].
            Later::Stroke { ref points, at, ms } if at <= now && points.first().is_some_and(|&(_, y)| y < 160) => {
                let drag = Drag::seen(points.clone(), at, ms / 10);
                Some((at, (drag.at(now.min(drag.until)), drag.until)))
            }
            _ => None,
        });
        made.max_by_key(|&(at, _)| at).map(|(_, tap)| tap)
    }

    /// Where the pen is lifted from the last tap made since, followed.
    fn tapped_since(&mut self) -> Option<(i16, i16)> {
        let mut found = None;
        while let Some((point, until)) = self.tap_since() {
            found = Some(point);
            if until <= self.events.ticks {
                break;
            }
            self.woken_at(until);
        }
        found
    }

    /// A window event of a change, given: the window `WinSetActiveWindow`
    /// was given made active and drawn in as its enter is.
    fn give_change(&mut self, at: u32, (kind, entered, exited, point): Change) -> Answer {
        if kind == WIN_ENTER && self.events.activating == Some(entered) {
            self.events.activating = None;
            self.events.active = entered;
            self.draw = entered;
        }
        if kind == WIN_EXIT && entered == 0 && self.events.activating == Some(0) {
            self.events.activating = None;
            self.events.active = 0;
            self.draw = self.display;
        }
        // One the pen went down in too, drawn in from here [read out: Palm
        // III ROM 3.0 +$3325E; measured: case:frmzoo2#12]; but not a menu's,
        // gone since [measured: case:corpus/wwalk311].
        if kind == WIN_ENTER && point.is_some() && self.window_rectangles(entered).is_ok() {
            self.draw = entered;
        }
        let (left, top) = self.draw_origin()?;
        let (x, y) = self.events.last;
        self.write_pen_event(at, kind, point.unwrap_or((x - left, y - top)))?;
        // Whether the pen is down now [measured: case:menus#Cut], or the
        // last pen event said so, its lifting's still to come, a dialog
        // having followed it up [measured: case:formhelp#dialog].
        let down = self.pen_down_now() || self.events.said_down;
        self.write(at + 2, &[u8::from(down)])?;
        self.write32(at + 8, entered)?;
        self.write32(at + 12, exited)
    }

    /// `EvtGetEvent` as a program asks it: the pen's event given at once
    /// takes 7,713 clocks with the program's own (Tank!'s, traced), which
    /// `charge` counts only where the program waits for nothing.
    pub(super) fn evt_get_event_asked(&mut self) -> Answer {
        const AT_ONCE: u64 = 7_362;
        const VIRTUAL: u64 = 500;
        const INSERTION: u64 = 690;
        let (at, timeout, before) = (self.arg32(0)?, self.arg32(4)?, self.events.ticks);
        // Put in the events' queue as it entered a window (`given_cost`).
        let queued = self.pen_queued();
        self.evt_get_event()?;
        let kind = self.read16(at)?;
        if timeout != 0 && !queued && self.events.ticks == before && matches!(kind, PEN_DOWN | PEN_UP) {
            self.cpu.cycles += AT_ONCE;
        }
        // The pen's lifting 1,132 more, its stroke taken from the queue (20
        // programs', traced).
        if self.events.ticks == before && kind == PEN_UP {
            const STROKE: u64 = 1_132;
            self.cpu.cycles += STROKE;
        }
        // With the insertion point on, the ticks asked for twice.
        if timeout != 0 && self.events.ticks == before && matches!(kind, KEY_DOWN | PEN_UP) && self.insertion_enabled() {
            self.cpu.cycles += INSERTION;
        }
        // The pen lifted as it waits: 0.03 of a tick past what the end of
        // its time takes, the stroke taken from its queue (93 of 20
        // programs', traced).
        if self.events.ticks != before && kind == PEN_UP {
            const LIFTED: u64 = 5_000;
            self.cpu.cycles += LIFTED;
        }
        // A key that ends the wait, and the pen put down in another window:
        // 1,250 and 3,900 past what the end of its time takes (45 and 116
        // of 25 programs, traced).
        if self.events.ticks != before {
            self.cpu.cycles += match kind {
                KEY_DOWN => 1_250,
                WIN_ENTER | WIN_EXIT if self.events.entered_for_pen => 3_900,
                _ => 0,
            };
        }
        // A key's takes 1,730 less (16 of three programs', and 23 more
        // programs', traced).
        if self.events.ticks == before && kind == KEY_DOWN {
            const KEY_LESS: u64 = 1_730;
            if timeout == 0 {
                self.cpu.cycles = self.cpu.cycles.saturating_sub(KEY_LESS);
            } else {
                self.cpu.cycles += AT_ONCE - KEY_LESS;
            }
            // A virtual character's more than a letter's: a next field's
            // 400 in 20 ticks for 18 (case:trapcost45).
            if self.read16(at + 8)? > 0xFF {
                self.cpu.cycles += VIRTUAL;
            }
        }
        Ok(())
    }

    /// `void EvtGetEvent(EventType *event, Int32 timeout)`: a window event
    /// first, if the active window has changed; else the queue's first,
    /// whole but for its point, made the active window's; else a key, as
    /// a `keyDownEvent` whose data is the character, the key code and the
    /// modifiers; else a `nilEvent` after the timeout's ticks. A key event
    /// and a nil event say the pen, in the active window's coordinates, are
    /// not down, and leave the tap count and the rest as they were; a
    /// window event says the point the last of them said, made the active
    /// window's again [measured: case:events, case:forms]. Waiting for ever,
    /// with nothing to come, waits no time.
    pub(super) fn evt_get_event(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let timeout = self.arg32(4)? as i32;
        if self.events.pen_left == PenLeft::Stroke {
            self.events.pen_left = PenLeft::Nothing;
        }
        // What is left of the last stroke let go of [read out: Palm III
        // ROM 3.0 +$168C0; measured: case:penpoints].
        self.events.drawn = None;
        // The insertion point turned first, where it is due [read out:
        // +$331F4].
        let (from, into) = (self.cpu.cycles, self.cpu.cycles.saturating_sub(self.cycles_counted));
        let tick = self.events.ticks + (into / CYCLES_PER_TICK) as u32;
        self.insertion_blink()?;
        if self.cpu.cycles != from {
            self.keys_after_call((tick, into % CYCLES_PER_TICK + TICKS_OWN));
        }
        // Not of a window event, given before the wait.
        let waits = self.events.changes.is_empty();
        self.event_got(at, timeout)?;
        // The tick a program asked to be woken by, forgotten once it has
        // come [read out: +$3333A to +$3334C].
        let wake = self.read32(WAKE_BY)?;
        if waits && wake != 0 && self.events.ticks >= wake {
            self.write32(WAKE_BY, 0)?;
        }
        Ok(())
    }

    /// The keys a host asks for as the insertion point is turned, the call
    /// begun: queued as it is next called, like those asked for while the
    /// device sleeps, and not by this one [measured:
    /// case:corpus/weightlokeys2, its trace: a key at 0.10 of the tick, the
    /// turn from 0.07 to 0.23, and the key's event 50 ticks after].
    fn keys_after_call(&mut self, called: (u32, u64)) {
        self.spent();
        let now = (self.events.ticks, self.cpu.cycles - self.cycles_counted + TICKS_OWN);
        for later in &mut self.events.later {
            if let Later::Keys { at, into, asked: false, .. } = later
                && (*at, *into) > called
                && (*at, *into) <= now
            {
                (*at, *into) = (now.0 + 1, 0);
            }
        }
    }

    /// The pen gone down: its point, and the tap count left as it was.
    fn give_pen_down(&mut self, at: u32, (left, top): (i16, i16)) -> Answer {
        let (x, y) = self.pen_put_down();
        let point = (x - left, y - top);
        self.events.said_down = true;
        self.events.entered_for_pen = false;
        // Where it went down, on the display [measured:
        // case:menus#Options].
        self.events.start = (x, y);
        self.events.last = point;
        if self.events.pen_left == PenLeft::Lifted {
            self.events.pen_left = PenLeft::Nothing;
            self.events.touch = Some((x, y, self.events.ticks));
        }
        self.write16(at, PEN_DOWN)?;
        self.write(at + 2, &[1])?;
        self.write16(at + 4, point.0 as u16)?;
        self.write16(at + 6, point.1 as u16)
    }

    /// The first key queued given as the event: whether there was one.
    fn key_given(&mut self, at: u32) -> Result<bool, super::Stop> {
        let Some(key) = self.events.keys.pop_front() else {
            return Ok(false);
        };
        let point = self.pen_here()?;
        self.write_pen_event(at, KEY_DOWN, point)?;
        for (index, word) in key.into_iter().enumerate() {
            self.write16(at + 8 + index as u32 * 2, word)?;
        }
        Ok(true)
    }

    /// `EvtGetEvent`'s event, once the insertion point is turned: not
    /// turned again as the pen ends the wait, till the next call
    /// (fieldtapshift, traced: a stroke and a turn due at one tick, the
    /// turn taken after the stroke).
    fn event_got(&mut self, at: u32, timeout: i32) -> Answer {
        if let Some(change) = self.events.changes.pop_front() {
            return self.give_change(at, change);
        }
        let (left, top) = self.active_origin()?;
        if let Some(mut event) = self.events.queue.pop_front() {
            for (offset, by) in [(4, left), (6, top)] {
                let was = i16::from_be_bytes([event[offset], event[offset + 1]]);
                event[offset..offset + 2].copy_from_slice(&(was - by).to_be_bytes());
            }
            return self.write(at, &event);
        }
        self.read_pen_requests();
        self.pictures_due()?;
        self.all_due();
        // The keys queued before anything of the pen's [read out: Palm III
        // ROM 3.0 +$16906; measured: case:delaytap#keys].
        if self.key_given(at)? {
            return Ok(());
        }
        self.lifted_unsaid();
        let down = self.pen_found_again(timeout);
        if down && !self.events.said_down && !self.events.entered_for_pen {
            let (x, y) = self.pen_put_down();
            self.events.entered_for_pen = true;
            self.pen_into_window((x, y))?;
            if !self.events.changes.is_empty() {
                return self.evt_get_event();
            }
        }
        let (left, top) = self.active_origin()?;
        if down && !self.events.said_down {
            return self.give_pen_down(at, (left, top));
        }
        if down && self.events.said_down && self.pen_moved(at, timeout, (left, top))? {
            return Ok(());
        }
        if !down && self.events.said_down {
            return self.give_pen_up(at, (left, top));
        }
        // An alarm come due goes off as the event is asked for, with a time
        // to wait or none [read out: +$169AC; measured: case:almpoll].
        if self.alarms_due()? && self.key_given(at)? {
            return Ok(());
        }
        let asked = timeout;
        let Some(timeout) = self.blink_wait(timeout)? else {
            return self.evt_get_event();
        };
        // A tap or a button that ends a wait with a time comes before keys
        // asked for in it, the device asleep: they are typed as this is
        // next called [measured: case:corpus/wtskeys, its trace, a wait of
        // 500 ticks].
        if timeout > 0 && self.woken_within(timeout as u32) && self.woken_before_keys()? {
            return self.event_got_keys_held(at, asked);
        }
        if timeout > 0 && self.wait_timed(timeout as u32)? {
            if self.woken_first() {
                return self.woken_by_nil(at);
            }
            // A key queued in the wait, before the window events of what an
            // alarm showed in it [read out: +$169CC; measured:
            // case:almother2].
            if self.key_given(at)? {
                return Ok(());
            }
            return self.event_got(at, asked);
        }
        // Waiting for ever with the pen down, until it is lifted: before
        // the next tap, which cannot come while it is down.
        if timeout < 0
            && let Some((_, _, until)) = self.events.touch
            && self.events.ticks < until
        {
            // The low battery's key ends it sooner [measured:
            // case:corpus/heldmail#p34, its alert while the pen is held].
            let key = self.timer_key_by(until).filter(|&key| key > self.events.ticks);
            self.woken_past(key.unwrap_or(until), if key.is_some() { 5_800 } else { LIFTED_PAST });
            return self.evt_get_event();
        }
        self.keys_slept_through(timeout);
        // Waiting for ever, the screen is as it will be until the pen: the
        // pictures asked for are taken, and the next tap asked for comes
        // [measured: case:memopad#launch].
        if timeout < 0 && self.tap_waiting() {
            if self.alarm_before_tap()? || self.battery_key_before_tap() {
                if self.key_given(at)? {
                    return Ok(());
                }
                return self.evt_get_event();
            }
            if self.woken_before_keys()? {
                return self.event_got_keys_held(at, asked);
            }
            // Still negative, a timeout has no turn of the insertion point
            // to come: it is off, or the timeout is not -1, which alone is
            // cut short for it. A program that pushes a word of -1 for its
            // high half so waits with nothing blinking [read out: +$33302
            // to +$3330C; measured: case:corpus/scribkeys].
            self.spent();
            let coming = self.next_coming().map(|(_, tick)| tick);
            self.pictures_taken(coming)?;
            self.tap_now();
            if self.woken_first() {
                return self.woken_by_nil(at);
            }
            return self.event_got(at, asked);
        }
        // Nothing asked for to come, the device sleeps: any negative
        // timeout is for ever [read out: +$168AE, `EvtGetSysEvent`], the
        // insertion point no longer turned, and the pictures still asked
        // for taken so (Memo Search's, waiting for -65536).
        if timeout < 0 {
            self.pictures_taken(None)?;
        }
        let point = self.pen_here()?;
        self.write_pen_event(at, 0, point)
    }

    /// A stroke over the display as the pen's queue holds it: where the
    /// digitizer found it at each sample, the same place twice running
    /// kept once; one in the writing area too [read out: Palm III ROM 3.0
    /// +$16D00; measured: case:penpoints, case:penflush].
    fn stroke_points(&self) -> VecDeque<(i16, i16)> {
        let mut points = vec![self.events.start];
        if let Some(drag) = &self.events.drag {
            points.extend((drag.from..drag.until).step_by(MOVE_TICKS as usize).map(|tick| drag.at(tick)));
        }
        points.dedup();
        points.into()
    }

    /// `Err EvtDequeuePenPoint(PointType *retP)`: the next point of the
    /// stroke whose `penUpEvent` was just given, on the display, and -1,
    /// -1 past its last; nought [measured: case:penpoints]. With no stroke
    /// to read, the device's error [read out: Palm III ROM 3.0 +$17282;
    /// measured: case:numlock].
    pub(super) fn evt_dequeue_pen_point(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let Some(points) = &mut self.events.drawn else {
            if self.events.touch.is_some() {
                return fault("EvtDequeuePenPoint with a stroke under way: not measured");
            }
            return fatal("SysEvtMgr.c", 1218, "Pen q out of sync");
        };
        let point = points.pop_front();
        if point.is_none() {
            self.stroke_let_go();
        }
        let (x, y) = point.unwrap_or((-1, -1));
        self.write16(to, x as u16)?;
        self.write16(to + 2, y as u16)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// The stroke over the display whose `penUpEvent` was just given,
    /// taken whole, as `GrfProcessStroke` takes its points.
    pub(super) fn traced_stroke(&mut self) -> Option<(Vec<(i16, i16)>, u32)> {
        self.events.drawn.as_ref()?;
        self.stroke_let_go();
        self.events.traced.take()
    }

    fn stroke_let_go(&mut self) {
        self.events.drawn = None;
        if self.events.pen_left == PenLeft::Stroke {
            self.events.pen_left = PenLeft::Nothing;
        }
    }

    /// `Err EvtFlushNextPenStroke(void)`: the stroke just given let go of;
    /// nought [measured: case:penpoints]. One the pen is drawing,
    /// not measured.
    pub(super) fn evt_flush_next_pen_stroke(&mut self) -> Answer {
        if self.events.stroke.is_some() || self.events.drag.is_some() {
            return fault("EvtFlushNextPenStroke with a stroke under way: not measured");
        }
        self.stroke_let_go();
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// Whether a `nilEvent` comes before the pen or the key that has ended
    /// a wait: the first since `EvtWakeup` [read out: Palm III ROM 3.0
    /// +$169DE; measured: case:hwrcalls].
    fn woken_first(&mut self) -> bool {
        let ended = !self.events.keys.is_empty() || self.pen_down_now() != self.events.said_down;
        ended && std::mem::take(&mut self.events.small.woken)
    }

    /// `Err EvtWakeup(void)`: nought, and the wait after it no shorter
    /// [measured: case:penpoints], but the pen or a key that ends one
    /// comes after a `nilEvent` (`woken_first`), however many waits later;
    /// one queued already does not [measured: case:hwrcalls]. It ends only
    /// a wait under way, as an interrupt calls it: there are none here.
    pub(super) fn evt_wakeup(&mut self) -> Answer {
        self.events.small.woken = true;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `void EvtEnableGraffiti(Boolean enable)`: strokes in the writing
    /// area read or not [measured: case:penpoints].
    pub(super) fn evt_enable_graffiti(&mut self) -> Answer {
        let on = self.byte(self.cpu.registers.sp())? != 0;
        self.events.graffiti.reading = if on { Reading::On } else { Reading::Off };
        Ok(())
    }

    /// `Err GrfFlushPoints(void)`: Graffiti's store of points emptied.
    pub(super) fn grf_flush_points(&mut self) -> Answer {
        self.events.graffiti.points = Some(Vec::new());
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err GrfAddPoint(PointType *pt)`: a point put in the store as it
    /// is, a hundred at most, `grfErrPointBufferFull` past them [measured:
    /// case:penpoints#full].
    pub(super) fn grf_add_point(&mut self) -> Answer {
        const MOST: usize = 100;
        let at = self.arg32(0)?;
        let point = (self.read16(at)? as i16, self.read16(at + 2)? as i16);
        let points = self.graffiti_points()?;
        let full = points.len() >= MOST;
        if !full {
            points.push(point);
        }
        self.cpu.registers.d[0] = if full { 0x1002 } else { 0 };
        Ok(())
    }

    /// `Err GrfGetNumPoints(UInt16 *numPtsP)` [measured: case:penpoints].
    pub(super) fn grf_get_num_points(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let count = self.graffiti_points()?.len();
        self.cpu.registers.d[0] = 0;
        self.write16(to, count as u16)
    }

    /// `Err GrfGetPoint(UInt16 index, PointType *pointP)`: past the last,
    /// nought, nought and `grfErrBadParam` [measured: case:penpoints#none].
    pub(super) fn grf_get_point(&mut self) -> Answer {
        let (index, to) = (self.arg16(0)?, self.arg32(2)?);
        let found = self.graffiti_points()?.get(usize::from(index)).copied();
        self.cpu.registers.d[0] = if found.is_some() { 0 } else { 0x1001 };
        let (x, y) = found.unwrap_or((0, 0));
        self.write16(to, x as u16)?;
        self.write16(to + 2, y as u16)
    }

    fn graffiti_points(&mut self) -> Result<&mut Vec<(i16, i16)>, super::Stop> {
        match &mut self.events.graffiti.points {
            Some(points) => Ok(points),
            None => fault("Graffiti's points, not a program's own: not measured"),
        }
    }

    /// A `penUpEvent` given: where the pen went down and where it came up.
    fn give_pen_up(&mut self, at: u32, (left, top): (i16, i16)) -> Answer {
        let (x, y, _) = self.events.pen;
        // Where the pen is now, though that is of a tap made since; its own
        // two points the data [measured: case:latesilk].
        let (now_x, now_y) = self.tap_since().map_or((x, y), |(point, _)| point);
        let point = (now_x - left, now_y - top);
        self.events.drawn = Some(self.stroke_points());
        self.events.traced = Some(match &self.events.drag {
            Some(drag) => (drag.points.clone(), drag.ticks * 10),
            None => (vec![self.events.start], 0),
        });
        self.events.last = point;
        self.events.said_down = false;
        self.events.touch = None;
        self.events.drag = None;
        self.events.pen.2 = false;
        self.events.pen_left = PenLeft::Stroke;
        self.write_pen_event(at, PEN_UP, point)?;
        let (sx, sy) = self.events.start;
        for (index, word) in [sx, sy, x, y].into_iter().enumerate() {
            self.write16(at + 8 + index as u32 * 2, word as u16)?;
        }
        Ok(())
    }

    /// Keys the host types with nothing to wake the device are never
    /// queued: it types as the system next calls `EvtGetEvent` or
    /// `InsPtCheckBlink`, and asleep, no insertion point turning, it calls
    /// neither [measured: case:corpus/tinylifekeys, its trace]. Nor does
    /// one enabled turn, the timeout negative still: only -1 is cut short
    /// for it [read out: +$33302 to +$3330C; measured:
    /// `case:corpus/ms_v15keys`, its trace, waiting for $FFFF0002].
    pub(super) fn keys_slept_through(&mut self, timeout: i32) {
        if timeout >= 0 || self.next_waking().is_some() || self.alarms.any_set() {
            return;
        }
        let now = self.events.ticks;
        self.events
            .later
            .retain(|later| !matches!(later, Later::Keys { at, .. } if *at > now));
    }

    /// Whether the next tap or button comes in a wait of so many ticks,
    /// before the pen down is lifted and any alarm.
    fn woken_within(&mut self, timeout: u32) -> bool {
        let now = self.events.ticks;
        self.tap_waiting()
            && self.events.touch.is_none_or(|(_, _, until)| until <= now)
            && self.next_waking().is_some_and(|waking| {
                waking <= now.wrapping_add(timeout)
                    && self.next_alarm_tick().is_none_or(|alarm| waking < alarm)
                    && self.timer_key_by(waking).is_none()
            })
    }

    /// Keys the host types while the program waits for ever, queued as
    /// `EvtGetEvent` is next called, once what ends the wait has come:
    /// whether it was waited for so [measured: case:memoundo3#typed, its
    /// trace: asked for at 3078 ticks, typed at 3118, after the tap].
    fn woken_before_keys(&mut self) -> Result<bool, super::Stop> {
        let (Some((_, at)), Some(waking)) = (self.next_coming(), self.next_waking()) else {
            return Ok(false);
        };
        if waking <= at {
            return Ok(false);
        }
        // Nothing turns the insertion point in a wait for ever.
        self.spent();
        self.pictures_taken(Some(waking))?;
        self.woken_at(waking);
        Ok(true)
    }

    /// The event that ended the wait, the keys the host types queued only
    /// as `EvtGetEvent` is next called: the scroll button's that woke the
    /// device before them [measured: case:corpus/calconvekeys, its trace].
    fn event_got_keys_held(&mut self, at: u32, timeout: i32) -> Answer {
        let (typed, others) = std::mem::take(&mut self.events.later)
            .into_iter()
            .partition(|later| matches!(later, Later::Keys { .. }));
        self.events.later = others;
        let got = if self.woken_first() {
            let point = self.pen_here()?;
            self.write_pen_event(at, 0, point)
        } else {
            self.event_got(at, timeout)
        };
        let after = std::mem::replace(&mut self.events.later, typed);
        self.events.later.extend(after);
        got
    }

    /// Dragged: a move every second tick, at the point the pen has
    /// reached, while it is down, waited for within the timeout; none
    /// while it is held where it was last said to be; whether one is
    /// written [measured: case:pendrag, case:penwait].
    fn pen_moved(&mut self, at: u32, timeout: i32, (left, top): (i16, i16)) -> Result<bool, super::Stop> {
        let Some(drag) = &self.events.drag else {
            return Ok(false);
        };
        let Some((_, _, until)) = self.events.touch else {
            return Ok(false);
        };
        let mut next = drag.next.max(self.events.ticks);
        while next < until && drag.at(next) == drag.told {
            next += MOVE_TICKS;
        }
        if next >= until || (timeout >= 0 && next > self.events.ticks.wrapping_add(timeout as u32)) {
            return Ok(false);
        }
        // An alarm due first goes off between two moves, the pen down
        // [measured: case:alarmpen#dragged].
        if self.next_alarm_tick().is_some_and(|alarm| alarm <= next) {
            return Ok(false);
        }
        self.woken_at(next);
        if let Some(drag) = &mut self.events.drag {
            drag.next = self.events.ticks + MOVE_TICKS;
            drag.told = drag.at(self.events.ticks);
        }
        self.pen_dragged();
        let (x, y, _) = self.events.pen;
        let point = (x - left, y - top);
        self.events.last = point;
        self.write16(at, PEN_MOVE)?;
        self.write(at + 2, &[1])?;
        self.write16(at + 4, point.0 as u16)?;
        self.write16(at + 6, point.1 as u16)?;
        Ok(true)
    }

    /// Waiting a while: until the time is out, the pen is lifted, a tap
    /// asked for comes or an alarm goes off; whether an event is to be
    /// had now.
    fn wait_timed(&mut self, timeout: u32) -> Result<bool, super::Stop> {
        // The time is out `timeout` ticks after the tick it reads, 7,600
        // clocks into the call: one called in a tick's last twentieth reads
        // the next (1,186 waits of some sixty programs, traced: called
        // 158,203 clocks past the tick's edge or before, they end as asked,
        // 158,207 or after, a tick later).
        let read = self.events.ticks
            + u32::from(self.cpu.cycles - self.cycles_counted + 7_600 >= CYCLES_PER_TICK);
        // An alarm due before the time is out goes off then.
        let mut until = read.wrapping_add(timeout);
        until = self.next_alarm_tick().map_or(until, |alarm| until.min(alarm));
        // The low battery's key too [measured: case:lowbattery].
        until = self.timer_key_by(until).map_or(until, |key| key.max(self.events.ticks));
        // The pen lifted before the time is out comes then, its event
        // the wait's, not a nil event (MineSweeper's square, a tap held
        // 0.3 s within a wait of a second: traced).
        let mut lifting = false;
        if let Some((_, _, lifted)) = self.events.touch
            && self.events.said_down
            && lifted > self.events.ticks
            && lifted <= until
        {
            until = lifted;
            lifting = true;
        }
        // A tap asked for before the time is out comes then, as the
        // Launcher, waiting a second at a time, has the pen [measured:
        // case:launcher#menu]. Keys the host types do not: it queues them
        // at the next call of `EvtGetEvent` or `InsPtCheckBlink`, as the
        // wait ends (oracle/host/record.lua; addrtype's, typed while
        // the Address Book waited for its insertion point's turn, queued
        // as it turned: traced).
        if self.tap_waiting()
            && let Some(at) = self.next_waking()
            && at <= until
        {
            self.pictures_before_tap()?;
            self.tap_now();
            return Ok(true);
        }
        // The pictures due while it waits are of the screen as it waits,
        // not as the next turn of its loop draws it (Neko's cat, a frame
        // each 48 ticks, pictured between two: traced). The insertion
        // point, due a tick before a wait called late ends, is not turned
        // in it, but as this is next called (case:corpus/bigclipkeys,
        // traced).
        self.pictures_taken(Some(until.saturating_sub(1)))?;
        // `EvtGetEvent`'s time out, the program going on 6,810 clocks past
        // the tick's interrupt, wherever its wait of 1 to 12 ticks began
        // [measured: case:waitwake, TimGetTicks called 511 times before
        // the next tick turns], some 80 less in 1,477 waits of fifteen
        // programs, traced; the pen's lifting put in its queue, later.
        self.woken_past(until, if lifting { LIFTED_PAST + 360 } else { 6_810 });
        let key = self.timer_key_due();
        Ok(self.alarms_due()? || key || lifting)
    }

    /// The processor woken by the tick `tick`: what was spent into the
    /// tick it slept in gone with the waiting, and the program going on
    /// 5,800 clocks past the tick's edge (Invaders' two-tick waits end 2.1
    /// to 2.8 ticks after they begin, its next call 0.028 to 0.038 of a
    /// tick past the edge, 321 of them: traced).
    pub(super) fn woken_at(&mut self, tick: u32) {
        self.woken_past(tick, 5_800);
    }

    /// A tone waited out, its ticks counted from when the wait begins: 0.02
    /// of a tick, 4,000 clocks, after the call (case:corpus/invaderstaps,
    /// traced), and the program going on 5,648 past the last one's edge (337
    /// of nine programs, traced).
    pub(super) fn sounded_for(&mut self, ticks: u32) {
        if ticks > 0 {
            let turned = u32::from(self.cpu.cycles - self.cycles_counted + 4_000 >= CYCLES_PER_TICK);
            self.woken_past(self.events.ticks + turned + ticks, 5_648);
        }
    }

    /// The processor woken by the pen's first point at the tick `tick`,
    /// the digitizer read for it and the point put in the pen's queue (61
    /// taps of fifteen programs, traced).
    fn woken_by_pen(&mut self, tick: u32) {
        if tick > self.events.ticks {
            self.woken_after(tick, 12_950 + DIGITIZER_CLOCKS);
        }
    }

    /// The processor woken by the tick `tick`, going on `past` clocks past
    /// its edge, and past the digitizer's read where it is read then.
    fn woken_past(&mut self, tick: u32, past: u64) {
        if tick != self.events.ticks {
            self.events.ticks = tick;
            let read = if self.digitizer_read() { DIGITIZER_CLOCKS } else { self.pen_noticed(true) };
            self.woken_after(tick, past + read);
        }
    }

    /// The program going on so many clocks past the tick's edge, and past
    /// the system's own check where that is made then.
    fn woken_after(&mut self, tick: u32, clocks: u64) {
        self.events.ticks = tick;
        self.cycles_counted = self.cpu.cycles.saturating_sub(clocks + self.checked());
        // A second begun while it slept is over.
        if second_within(tick).is_some_and(|at| at < clocks) {
            self.second_in = tick;
        }
        if self.button_struck(tick, clocks) {
            self.button_in = tick;
        }
        if self.pen_struck(tick, clocks) {
            self.pen_in = tick;
        }
    }

    /// `UInt16 SysUIBusy(Boolean set, Boolean value)`: the flag, clear
    /// after the reset; set, to the value, the value answered [measured:
    /// case:pencalib]. What it holds back, not measured.
    pub(super) fn sys_ui_busy(&mut self) -> Answer {
        let sp = self.cpu.registers.sp();
        let (set, value) = (self.byte(sp)? != 0, self.byte(sp + 2)? != 0);
        if set {
            self.events.busy = value;
        }
        self.cpu.registers.d[0] = u32::from(self.events.busy);
        Ok(())
    }

    /// `Err EvtFlushPenQueue(void)`: nought [measured: case:pencalib], as
    /// the Digitizer panel asks after its last tap. A tap or a stroke made
    /// and lifted while the program was busy is gone, as 4 In Line's are
    /// while it thinks [measured: case:corpus/finlinekeys, traced]. One the
    /// pen is still down in is let go of so far: the pen goes down again,
    /// where it is, at the next sample that finds it, and where none does
    /// its lifting is not said [read out: +$16C2E to +$16C5C, +$16D2A,
    /// +$16E0C; measured: case:penflush].
    pub(super) fn evt_flush_pen_queue(&mut self) -> Answer {
        self.read_pen_requests();
        let now = self.events.ticks;
        let mut lifted = Vec::new();
        self.events.later.retain(|later| {
            let (down, up, x) = match later {
                Later::Tap { x, at, ticks, .. } => (*at, at + ticks, *x),
                Later::Stroke { points, at, ms } => (*at, at + ms / 10, points.last().map_or(0, |point| point.0)),
                _ => return true,
            };
            if up <= now {
                lifted.push((down, up, x));
            }
            up > now
        });
        // The battery's converted all the same as each was lifted.
        self.events.presses.extend(lifted);
        self.taps_due();
        self.stroke_let_go();
        self.pen_flushed();
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// Whether the pen is down, as is known within a wait: held as its
    /// queue was flushed, from the next sample of it.
    fn pen_found_again(&mut self, timeout: i32) -> bool {
        let again = self.events.seen_again;
        if again > self.events.ticks && (timeout < 0 || again <= self.events.ticks + timeout as u32) {
            self.woken_at(again);
        }
        self.pen_down_now() && again <= self.events.ticks
    }

    /// The stroke the pen is down in let go of so far.
    fn pen_flushed(&mut self) {
        let now = self.events.ticks;
        let events = &mut self.events;
        events.said_down = false;
        events.entered_for_pen = false;
        let held = events.touch.filter(|_| events.pen_left != PenLeft::Lifted);
        let began = events.presses.last().map_or(now, |press| press.0);
        let again = now + MOVE_TICKS - now.saturating_sub(began) % MOVE_TICKS;
        // A tap's last samples before it is said to be lifted find it up.
        let last = |touch: &(i16, i16, u32)| events.drag.as_ref().map_or(touch.2.saturating_sub(3), |drag| drag.last);
        let Some((_, _, until)) = held.filter(|touch| again <= last(touch)) else {
            if let Some(drag) = &events.drag {
                let (x, y) = drag.at(drag.until);
                events.pen = (x, y, false);
            }
            events.touch = None;
            events.drag = None;
            events.stroke = None;
            events.pen.2 = false;
            events.pen_left = PenLeft::Nothing;
            return;
        };
        events.seen_again = again;
        events.small.unsaid = true;
        if let Some(drag) = &mut events.drag {
            drag.from = again;
            drag.told = drag.at(again);
            drag.next = again + MOVE_TICKS;
            // What is left of it, for Graffiti to read.
            if let Some((points, ms)) = &mut events.stroke {
                *points = (again..until).step_by(MOVE_TICKS as usize).map(|tick| drag.at(tick)).collect();
                points.dedup();
                *ms = (until - again) * 10;
            }
        }
    }

    /// `Err PenResetCalibration(void)`: nought [measured: case:pencalib].
    /// PalmLoom's taps are the screen's points, calibrated or not.
    pub(super) fn pen_reset_calibration(&mut self) -> Answer {
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err PenCalibrate(PointType *digTopLeftP, PointType *digBotRightP,
    /// PointType *scrTopLeftP, PointType *scrBotRightP)`: the digitizer's
    /// points increasing both ways, top left to bottom right, nought;
    /// otherwise -1 [read out: Palm III ROM 3.0 +$18DFA; measured:
    /// case:pencalib, the Digitizer panel's taps;
    /// case:corpus/spacetradercalib]. PalmLoom's taps are the screen's points, whatever the
    /// calibration.
    pub(super) fn pen_calibrate(&mut self) -> Answer {
        let point = |engine: &Self, at: u32| -> Result<(i16, i16), super::Stop> {
            Ok((engine.read16(at)? as i16, engine.read16(at + 2)? as i16))
        };
        let top_left = point(self, self.arg32(0)?)?;
        let bottom_right = point(self, self.arg32(4)?)?;
        self.cpu.registers.d[0] = if bottom_right.0 > top_left.0 && bottom_right.1 > top_left.1 {
            0
        } else {
            0xFFFF
        };
        Ok(())
    }

    /// `Err SysTaskDelay(Int32 delay)`: the ticks passed, answered nought
    /// [measured: case:batteryagain]; the pen and keys that come meanwhile
    /// wait for whoever asks after [measured: case:delaytap]. An alarm due
    /// meanwhile goes off as events are next asked for [measured:
    /// case:alarmdelay]. One of no ticks, or of fewer, does not end: a
    /// probe asking for 0 and one for -1 went no further in the 75 seconds
    /// a recording may last, tapped and its buttons pressed or not (by
    /// hand: no recording is kept of a probe that does not end).
    pub(super) fn sys_task_delay(&mut self) -> Answer {
        let delay = self.arg32(0)?;
        if delay as i32 <= 0 {
            self.pictures_taken(None)?;
            return fault("SysTaskDelay of no ticks or fewer: the program waits for ever");
        }
        // A tap asked for before it is made meanwhile [measured:
        // case:fldzoo#4].
        self.read_pen_requests();
        let just = self.events.presses.last().is_some_and(|&(down, _, _)| self.events.ticks.saturating_sub(down) <= 1);
        if just
            && !self.events.said_down
            && let Some((x, y, until)) = self.events.touch.filter(|touch| touch.2 > self.events.ticks)
        {
            self.events.touch = None;
            self.events.presses.pop();
            self.events.pen.2 = false;
            let ((at, struck), held) = (self.pen_seen(0), until - self.events.ticks);
            self.events.struck.push(struck);
            self.events.later.push_back(Later::Tap { x, y, at, ticks: held.saturating_sub(4) });
        }
        self.wait_ticks(delay)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// Ticks waited out, the program asleep.
    pub(super) fn wait_ticks(&mut self, delay: u32) -> Answer {
        let until = self.events.ticks.wrapping_add(delay);
        // The program going on 4,233 clocks past the tick's edge (556 of ten
        // programs, of 1 to 100 ticks, each within ten, traced).
        self.woken_past(until, 4_233);
        self.pictures_due()
    }

    /// The pictures whose time has come, taken: a program that waits a
    /// while for each event, as the General panel does to keep its clock,
    /// is pictured when the time has passed [measured:
    /// case:prefgeneral#launch].
    ///
    /// One whose clocks into this tick are known and yet to come is left
    /// to what the program does next (`pictures_meanwhile`), what it draws
    /// as it is woken seen [measured: case:corpus/finlinekeys2#p6].
    fn pictures_due(&mut self) -> Answer {
        let ticks = self.events.ticks;
        let into = self.cpu.cycles.saturating_sub(self.cycles_counted) + TICKS_OWN;
        let mut kept = VecDeque::new();
        while let Some(later) = self.events.later.pop_front() {
            match later {
                Later::Picture { name, rows, at, into: due } if at < ticks || at == ticks && due.is_none_or(|due| due <= into) => {
                    let records = self.picture_records(&name, rows)?;
                    self.machine.sent.extend_from_slice(records.as_bytes());
                }
                other => kept.push_back(other),
            }
        }
        self.events.later = kept;
        Ok(())
    }

    /// The wait no longer than the insertion point's next turn, where it
    /// is enabled [read out: +$332EA], and for ever with nothing asked for
    /// to come as before; none where the menu's status goes first, taken
    /// away so.
    fn blink_wait(&mut self, timeout: i32) -> Result<Option<i32>, super::Stop> {
        let timeout = if timeout >= 0 || self.tap_waiting() || self.pictures_waiting() {
            self.insertion_timeout(timeout)
        } else {
            timeout
        };
        // No longer than to the tick a program asked for [read out:
        // +$3330E to +$33330; the Date Book's, 150 ticks after its title
        // tapped, to put the date back: traced].
        let wake = self.read32(WAKE_BY)?;
        let timeout = if wake == 0 {
            timeout
        } else {
            let left = (wake.wrapping_sub(self.events.ticks) as i32).max(0);
            if timeout == -1 || timeout > left { left } else { timeout }
        };
        Ok(Some(timeout))
    }

    /// Whether a picture is still asked for.
    fn pictures_waiting(&self) -> bool {
        self.events.later.iter().any(|later| matches!(later, Later::Picture { .. }))
    }

    /// The pictures asked for that are taken before the next tap, by
    /// their times: a screen waiting for ever until it is tapped is as it
    /// will be until then.
    pub(super) fn pictures_before_tap(&mut self) -> Answer {
        let Some((index, tap)) = self.next_coming() else {
            return self.pictures_until(None);
        };
        // A turn due at the tap's own tick, after it; at a button's,
        // before it, its key queued 1.4 ticks after it is pressed (Find
        // open, the scroll button pressed as a turn was due: traced).
        let button = matches!(self.events.later.get(index), Some(Later::Button { .. }));
        self.pictures_until(Some(if button { tap } else { tap.saturating_sub(1) }))?;
        self.pictures_taken(Some(tap))
    }

    /// The pictures taken before the pen next comes down, for a wait that
    /// asks for the pen alone: keys typed and buttons pressed before then
    /// change nothing of it [measured: case:corpus/loderunnerserial].
    pub(super) fn pictures_before_pen(&mut self) -> Answer {
        self.read_pen_requests();
        let tap = self.events.later.iter().filter_map(|later| match later {
            Later::Tap { at, .. } | Later::Stroke { at, .. } => Some(*at),
            _ => None,
        });
        let tap = tap.min();
        self.pictures_until(tap)
    }

    /// The pictures due while a program works on, waiting for nothing,
    /// taken as they are due: a curve half drawn, as the host sees it. Not
    /// within a line the program is sending, which the host waits out. One
    /// whose clocks into its tick are known is taken then, not as the tick
    /// is over [measured: case:corpus/tjtaps].
    pub(super) fn pictures_meanwhile(&mut self) -> Answer {
        // A program woken for the insertion point's turn turns it as the
        // tick begins, before the host's frame 0.07 into it [measured:
        // case:corpus/wwalk407#p3, its trace].
        const TURNED_BY: u64 = 16_000;
        let now = self.events.ticks;
        let into = self.cpu.cycles.saturating_sub(self.cycles_counted) + TICKS_OWN;
        let turning = into < TURNED_BY && self.insertion_due() == Some(now);
        let until = self.events.later.iter().filter_map(|later| match later {
            Later::Picture { at, .. } if *at < now => Some(now - 1),
            Later::Picture { at, into: Some(due), .. } if *at == now && *due <= into && !turning => Some(now),
            _ => None,
        });
        let until = until.max();
        let between = self.machine.sent.last().is_none_or(|&byte| byte == b'\n');
        if between && until.is_some() {
            self.pictures_taken(until)?;
        }
        Ok(())
    }

    /// The pictures due within so many clocks from now, taken now: a call
    /// that draws only after them is seen before it has.
    pub(super) fn pictures_within(&mut self, clocks: u64) -> Answer {
        let now = self.cpu.cycles;
        let from = self.events.ticks;
        let by = now - self.cycles_counted + clocks + TICKS_OWN;
        let due = self.events.later.iter().any(|later| match later {
            Later::Picture { at, into: Some(into), .. } => *at == from && *into <= by,
            _ => false,
        });
        if due {
            self.cpu.cycles = now + clocks;
            self.pictures_meanwhile()?;
            self.cpu.cycles = now;
        }
        Ok(())
    }

    /// Whether a picture is to be taken within this tick.
    pub(super) fn picture_now(&self) -> bool {
        let now = self.events.ticks;
        self.events.later.iter().any(|later| matches!(later, Later::Picture { at, .. } if *at == now))
    }

    /// The pictures asked for by a time, or all of them.
    /// Where a time is given, the insertion point turned as it is due
    /// before then, each turn after the pictures before it: the system's
    /// own dialogs wait in `EvtGetEvent`, which turns it [read out:
    /// +$331F4], the keyboard's field's blinking so.
    pub(super) fn pictures_until(&mut self, until: Option<u32>) -> Answer {
        // A dialog waiting for ever, its insertion point turns still, up
        // to the last picture [measured: case:corpus/duel, its trace].
        let last = self.events.later.iter().filter_map(|later| match later {
            Later::Picture { at, .. } => Some(*at),
            _ => None,
        });
        if let Some(until) = until.or(last.max()) {
            self.spent();
            while let Some(due) = self.insertion_due().map(|due| self.after_presses(due))
                && due <= until
            {
                self.pictures_taken(Some(due.saturating_sub(1)))?;
                self.woken_at(due.max(self.events.ticks));
                self.insertion_blink()?;
            }
        }
        self.pictures_taken(until)
    }

    /// The insertion point turned as it is due while the pen is down and
    /// nothing follows it.
    pub(super) fn blink_until_lifted(&mut self) -> Answer {
        let Some((_, _, until)) = self.events.touch else {
            return Ok(());
        };
        while let Some(due) = self.insertion_due()
            && due <= until
        {
            self.pictures_taken(Some(due.saturating_sub(1)))?;
            self.woken_at(due.max(self.events.ticks));
            self.insertion_blink()?;
        }
        Ok(())
    }

    /// A tick, or where the pen is down then, the tick it is lifted: the
    /// system follows the pen in a loop of its own, not `EvtGetEvent`,
    /// and the insertion point's turn waits for it (the keyboard's, due
    /// at 18.60 seconds, came at 18.65 and one due at 24.46 at 24.66, a
    /// key held: traced).
    fn after_presses(&self, tick: u32) -> u32 {
        self.events
            .presses
            .iter()
            .find(|&&(down, up, _)| down <= tick && tick < up)
            .map_or(tick, |&(_, up, _)| up)
    }

    /// Whether a picture is asked for by a tick.
    pub(super) fn picture_due(&self, till: u32) -> bool {
        self.events.later.iter().any(|later| matches!(later, Later::Picture { at, .. } if *at <= till))
    }

    /// `void SysSleep(Boolean untilReset, Boolean emergency)`: the device
    /// off, its screen's bits left as they are, its ticks stopped and its
    /// clock going on, till a hard button or an alarm wakes it [measured:
    /// case:wakeup]; neither the pen nor the scroll button does, which the
    /// system takes out of what wakes it [read out: Palm III ROM 3.0
    /// +$1E3CA]. Keys are typed only as an event is asked for [measured:
    /// case:corpus/appmanoff]. With nothing to wake it, nothing is run any
    /// more.
    pub(super) fn sys_sleep(&mut self) -> Answer {
        self.read_pen_requests();
        self.keys_pressed_by_now();
        let wakes = |character: u16| !matches!(character, PAGE_UP | PAGE_DOWN);
        if self.events.later.iter().any(|later| matches!(later, Later::Key { key: [character, ..], .. } if wakes(*character))) {
            return fault("SysSleep with a hard button down: not measured");
        }
        let button = self.events.later.iter().filter_map(|later| match later {
            Later::Button { character, at, .. } if wakes(*character) => Some(*at),
            _ => None,
        });
        let button = button.min().map(|at| at.max(self.events.ticks));
        let seen = self.events.later.iter().map(|later| match later {
            Later::Picture { at, .. } => *at,
            _ => 0,
        });
        // An alarm for after all that is asked for changes nothing seen
        // [measured: case:corpus/lockmebuttons].
        let last = seen.max().unwrap_or(0).max(self.events.ticks).saturating_add(100);
        // The seconds the system counts stand still while it is off but as
        // a minute turns: an alarm within a minute does not wake it, its
        // interrupt taken over and over, till the minute after turns [read
        // out: +$4FD4, +$193B0, +$1952A; measured: case:wakeup#an alarm].
        let alarm = self.next_alarm().zip(self.next_alarm_tick()).map(|(alarm, tick)| tick + (60 - alarm % 60) % 60 * 100);
        let alarm = alarm.filter(|&at| button.map_or(at <= last || self.events.later.is_empty(), |button| at < button));
        let Some(woken) = alarm.or(button) else {
            self.pictures_taken(None)?;
            return fault("SysSleep: the device is off, and nothing asked for wakes it");
        };
        self.pictures_taken(Some(woken))?;
        self.slept_till(woken);
        if alarm.is_some() {
            self.used_now();
        } else {
            self.woken_by_button();
        }
        Ok(())
    }

    /// The buttons gone down or let go by now and not yet asked for, their
    /// keys queued: an interrupt's are, whatever the program does.
    fn keys_pressed_by_now(&mut self) {
        let now = self.events.ticks;
        while let Some(index) = self.events.later.iter().position(|later| {
            matches!(later, Later::Button { at, .. } | Later::Key { at, .. } if *at <= now)
        }) {
            match self.events.later.remove(index) {
                Some(Later::Button { character, at, early, held }) => self.press_button(character, at, early, held),
                Some(Later::Key { key, at, .. }) => self.enqueue_let_go(key, at),
                _ => {}
            }
        }
    }

    /// The time passed asleep to a tick there would have been: the ticks
    /// stay, the clock goes on, and what is asked for comes as much
    /// sooner by them; what the pen and the scroll button did meanwhile
    /// was nothing.
    fn slept_till(&mut self, woken: u32) {
        let slept = woken - self.events.ticks;
        let asleep = self.events.ticks;
        self.events.ticks = woken;
        let now = self.seconds_now();
        self.events.ticks = asleep;
        self.events.clock = self.events.clock.wrapping_add(now.wrapping_sub(self.seconds_now()));
        self.events.later.retain(|later| match later {
            Later::Tap { at, .. }
            | Later::Stroke { at, .. }
            | Later::Button { character: PAGE_UP | PAGE_DOWN, at, .. }
            | Later::Key { at, .. } => *at >= woken,
            Later::Button { .. } | Later::Keys { .. } | Later::Picture { .. } => true,
        });
        for later in &mut self.events.later {
            let at = later.at_mut();
            *at = at.saturating_sub(slept + WAKING);
        }
        self.events.midnight = self.midnight_from(self.events.ticks);
    }

    /// The button that woke the device: the keys queued before it let go
    /// of, and its own queued, a command key with the modifier of one that
    /// turned it on, never a second press of the last; and its key as it
    /// is let go as ever [read out: Palm III ROM 3.0 +$1E0BC to +$1E0CE;
    /// measured: case:wakeup].
    fn woken_by_button(&mut self) {
        let now = self.events.ticks;
        let woke = self.events.later.iter().position(|later| {
            matches!(later, Later::Button { character, at, .. } if *at <= now && !matches!(*character, PAGE_UP | PAGE_DOWN))
        });
        let Some(Later::Button { character, early, held, .. }) = woke.and_then(|index| self.events.later.remove(index)) else {
            return;
        };
        let (at, held) = (now, held.saturating_sub(WAKING));
        self.used_now();
        self.events.button_presses.push((character, at, early, held));
        self.events.keys.clear();
        // Masked by `KeySetMask` or not [read out: +$1E0AA; measured:
        // case:offdialog#masked].
        self.enqueue_key([character, 0, COMMAND | POWERED_ON]);
        let key = [character, 0, COMMAND | AUTO_REPEAT];
        self.events.later.push_back(Later::Key { key, at: at + held, early });
    }

    pub(super) fn pictures_taken(&mut self, until: Option<u32>) -> Answer {
        let mut kept = VecDeque::new();
        while let Some(later) = self.events.later.pop_front() {
            match later {
                Later::Picture { name, rows, at, .. } if until.is_none_or(|until| at <= until) => {
                    let records = self.picture_records(&name, rows)?;
                    self.machine.sent.extend_from_slice(records.as_bytes());
                }
                other => kept.push_back(other),
            }
        }
        self.events.later = kept;
        Ok(())
    }

    /// The keys asked for, where they come before any tap: taken, for a
    /// dialog that waits inside a call to type them into its field. The
    /// host queues them at the next call of `EvtGetEvent` or
    /// `InsPtCheckBlink`: as the insertion point next turns, where it is
    /// enabled, or as what ends the wait sooner comes [measured:
    /// case:find#typed, its trace: asked for at 1372 ticks, typed as it
    /// turned at 1405; case:memocatrename#typed, no insertion point, as
    /// the tap after came].
    pub(super) fn keys_next(&mut self) -> Result<Option<Vec<u8>>, super::Stop> {
        self.read_pen_requests();
        let Some((index, at)) = self.next_coming() else {
            return Ok(None);
        };
        if !matches!(self.events.later.get(index), Some(Later::Keys { .. })) {
            return Ok(None);
        }
        let turn = self.insertion_due().map(|mut due| {
            while due < at {
                due += super::inspt::BLINK_TICKS;
            }
            due
        });
        if let Some(until) = turn.into_iter().chain(self.next_waking()).min() {
            self.pictures_until(Some(until))?;
            self.woken_at(self.events.ticks.max(until));
        }
        // The pictures taken went from the list before it.
        let index = self
            .events
            .later
            .iter()
            .position(|later| matches!(later, Later::Keys { at: typed, .. } if *typed == at));
        match index.and_then(|index| self.events.later.remove(index)) {
            Some(Later::Keys { text, at, .. }) => {
                self.events.ticks = self.events.ticks.max(at);
                Ok(Some(text))
            }
            _ => Ok(None),
        }
    }

    /// The keys typed, where they come next for a dialog of the system's
    /// that waits inside a call: whether they did. The host queues them
    /// as the system next calls `EvtGetEvent` or `InsPtCheckBlink`: where
    /// an insertion point turns, as `keys_next` has them; where none
    /// does, only once what ends the wait is taken, so a tap that ends
    /// the dialog leaves them to the program [measured: case:dialogkeys].
    /// Until then they are put off to it, and what else is asked for
    /// meanwhile typed with them [measured: case:corpus/bmickeys2].
    pub(super) fn keys_typed(&mut self) -> Result<bool, super::Stop> {
        self.read_pen_requests();
        let Some((index, at)) = self.next_coming() else {
            return Ok(false);
        };
        if !matches!(self.events.later.get(index), Some(Later::Keys { .. })) {
            return Ok(false);
        }
        if self.insertion_due().is_none() {
            let typed = self.events.later.remove(index);
            if at <= self.events.ticks {
                if let Some(Later::Keys { text, .. }) = typed {
                    self.type_keys(&text);
                }
            } else if let (Some(Later::Keys { text, .. }), Some(waking)) = (typed, self.next_waking()) {
                let mut held = vec![(at, text)];
                let mut kept = VecDeque::new();
                while let Some(later) = self.events.later.pop_front() {
                    match later {
                        Later::Keys { text, at, .. } if at <= waking => held.push((at, text)),
                        other => kept.push_back(other),
                    }
                }
                self.events.later = kept;
                held.sort_by_key(|&(at, _)| at);
                let text = held.into_iter().flat_map(|(_, text)| text).collect();
                self.events.later.push_back(Later::Keys { text, at: waking, into: 0, asked: false });
            }
        } else if let Some(text) = self.keys_next()? {
            self.type_keys(&text);
        }
        Ok(true)
    }

    /// The keys of the `keyDownEvent`s in the event queue, taken from it.
    pub(super) fn key_events_queued(&mut self) -> Vec<[u16; 3]> {
        let word = |event: &[u8; EVENT], at: usize| u16::from_be_bytes([event[at], event[at + 1]]);
        let mut keys = Vec::new();
        self.events.queue.retain(|event| {
            let key = word(event, 0) == KEY_DOWN;
            if key {
                keys.push([word(event, 8), word(event, 10), word(event, 12)]);
            }
            !key
        });
        keys
    }

    /// The hard button asked for, where it comes before any tap: taken, the
    /// time passing to it, for a dialog that waits inside a call; its key
    /// as it is let go is the dialog's too.
    pub(super) fn button_next(&mut self) -> Option<u16> {
        self.button_keys_next().map(|(character, _)| character)
    }

    /// The same, and how many keys it gives: one as it goes down and one
    /// as it is let go, or the last alone, of a button that was down as
    /// the dialog opened [measured: `case:corpus/pa_v10keys`, its trace:
    /// `FrmHelp` for a scroll button's first key, paged by its second].
    pub(super) fn button_keys_next(&mut self) -> Option<(u16, u32)> {
        self.button_keys_due(false)
    }

    /// Its keys one at a time, each as it comes: the button's as it goes
    /// down, and the other left to come as it is let go.
    pub(super) fn button_key_next(&mut self) -> Option<u16> {
        self.button_keys_due(true).map(|(character, _)| character)
    }

    fn button_keys_due(&mut self, singly: bool) -> Option<(u16, u32)> {
        self.read_pen_requests();
        self.masked_buttons_passed();
        let (index, _) = self.next_coming()?;
        if !matches!(self.events.later.get(index), Some(Later::Button { .. } | Later::Key { .. })) {
            return None;
        }
        match self.events.later.remove(index) {
            Some(Later::Button { character, at, early, held }) => {
                self.events.button_presses.push((character, at, early, held));
                // One that launches a program ends the dialog as it goes
                // down; its key as it is let go comes to whatever runs by
                // then, the Date Book turned to its week by it [measured:
                // case:corpus/dialogleft].
                if singly || character == HARD_KEYS {
                    self.events.ticks = self.events.ticks.max(at);
                    let key = [character, 0, COMMAND | AUTO_REPEAT];
                    self.events.later.push_back(Later::Key { key, at: at + held, early });
                    return Some((character, 1));
                }
                self.events.ticks = self.events.ticks.max(at + held);
                Some((character, 2))
            }
            Some(Later::Key { key: [character, ..], at, .. }) => {
                self.events.ticks = self.events.ticks.max(at);
                Some((character, 1))
            }
            _ => None,
        }
    }

    /// The buttons `KeySetMask` has masked that come next, and their keys
    /// as they are let go, passed over: whatever waits is given none
    /// [measured: case:maskdlg].
    fn masked_buttons_passed(&mut self) {
        while let Some((index, _)) = self.next_coming() {
            let character = match &self.events.later[index] {
                Later::Button { character, .. } | Later::Key { key: [character, ..], .. } => *character,
                _ => break,
            };
            if self.button_unmasked(character) {
                break;
            }
            if let Some(Later::Button { character, at, early, held }) = self.events.later.remove(index) {
                self.events.button_presses.push((character, at, early, held));
            }
        }
    }

    /// Whether a key is no button's `KeySetMask` has masked.
    fn button_unmasked(&self, character: u16) -> bool {
        Self::button_bit(character).is_none_or(|bit| bit & self.key_mask != 0)
    }

    /// Whether a scroll button pressed is what comes next: the time then
    /// passed to its going down, for a menu it closes.
    pub(super) fn scroll_button_down(&mut self) -> bool {
        self.read_pen_requests();
        self.masked_buttons_passed();
        let Some((index, _)) = self.next_coming() else {
            return false;
        };
        let Some(&Later::Button { character: 0x0B | 0x0C, at, .. }) = self.events.later.get(index) else {
            return false;
        };
        self.events.ticks = self.events.ticks.max(at);
        true
    }

    /// The taps whose time has come down, and the strokes, for
    /// a program that reads the pen without waiting for an event: the pen
    /// is on the screen then, whatever the program is doing (case:penraw;
    /// case:penload, a drag).
    fn taps_due(&mut self) {
        while let Some((index, at)) = self.next_coming() {
            let of_pen = matches!(self.events.later[index], Later::Tap { .. } | Later::Stroke { .. });
            if at > self.events.ticks || !of_pen {
                break;
            }
            // One whose events wait behind another's, or have another's
            // behind them, is left for `EvtGetEvent` to come to, each in
            // its turn, and only looked at (`tap_since`) [measured:
            // case:latesilk].
            let due = self.events.later.iter().filter(|later| {
                matches!(later, Later::Tap { at, .. } if *at <= self.events.ticks)
            });
            if due.count() > 1 || self.stroke_untold() {
                break;
            }
            let ticks = match &self.events.later[index] {
                Later::Tap { ticks, .. } => Some(*ticks),
                _ => None,
            };
            self.tap_now();
            // A tap over before the program looked: up, though neither
            // said yet; one that is not, till its own end [measured:
            // case:delaytap#within, #past].
            if let (Some(ticks), Some(touch)) = (ticks, self.events.touch.as_mut()) {
                let lifted = at + ticks;
                if lifted > self.events.ticks {
                    touch.2 = lifted;
                }
                self.already_lifted(lifted);
            }
        }
    }

    /// Whether the pen's last stroke has an event still to be given.
    fn stroke_untold(&self) -> bool {
        self.events.said_down || self.events.pen_left == PenLeft::Lifted || self.pen_down_now()
    }

    /// Where the pen is as it is asked for, whatever of it the program has
    /// been told: where, on the display, and whether it is down [read out:
    /// +$174DC].
    fn pen_asked_for(&mut self) -> (i16, i16, bool) {
        self.read_pen_requests();
        self.taps_due();
        self.pen_dragged();
        if let Some(((x, y), until)) = self.tap_since() {
            return (x, y, self.events.ticks < until);
        }
        let (x, y, _) = self.events.pen;
        (x, y, self.pen_down_now() && self.events.pen_left != PenLeft::Lifted)
    }

    fn tap_waiting(&mut self) -> bool {
        self.read_pen_requests();
        self.next_coming().is_some()
    }

    /// The tap or the keys asked for that come first: which, and when. To
    /// a loop come late to both, the keys and buttons before any tap [read
    /// out: Palm III ROM 3.0 +$16906; measured: case:latezoo#0 popup,
    /// case:latezoo2#7 alert].
    pub(super) fn next_coming(&self) -> Option<(usize, u32)> {
        let now = self.events.ticks;
        self.events
            .later
            .iter()
            .enumerate()
            .filter_map(|(index, later)| match later {
                Later::Tap { at, .. } | Later::Stroke { at, .. } => Some((true, *at, index)),
                Later::Keys { at, .. } | Later::Button { at, .. } | Later::Key { at, .. } => Some((*at > now, *at, index)),
                Later::Picture { .. } => None,
            })
            .min()
            .map(|(_, at, index)| (index, at))
    }

    /// When the first of what is asked for that ends a wait comes: any
    /// but keys typed.
    fn next_waking(&self) -> Option<u32> {
        self.events
            .later
            .iter()
            .filter_map(|later| match later {
                Later::Tap { at, .. } | Later::Stroke { at, .. } | Later::Button { at, .. } | Later::Key { at, .. } => {
                    Some(*at)
                }
                Later::Keys { .. } | Later::Picture { .. } => None,
            })
            .min()
    }

    /// The pen put down at a tick, and held so many: come to late, the
    /// program busy, it is lifted no later for that, and its digitizer
    /// read on the same ticks [measured: case:corpus/sabtaps, its trace].
    /// Lifted already, it is taken as down from now, to be said lifted at
    /// once (`already_lifted`); the battery is read as it was lifted all
    /// the same [measured: case:corpus/diapasonback, its trace].
    fn pressed(&mut self, (x, y): (i16, i16), at: u32, held: u32) {
        let now = self.events.ticks;
        let down = if at + held > now { at.min(now) } else { now };
        self.events.touch = Some((x, y, down + held));
        self.events.stroke = None;
        let seen = at.min(now);
        self.events.presses.push((seen, seen + held, x));
    }

    /// The next tap or keys asked for, the time passing to them: the pen
    /// down, for `EvtGetEvent` to say, or the keys queued.
    fn tap_now(&mut self) {
        let Some((index, _)) = self.next_coming() else {
            return;
        };
        match self.events.later.remove(index) {
            Some(Later::Tap { x, y, at, ticks }) => {
                self.woken_by_pen(at);
                self.events.drag = None;
                self.pressed((x, y), at, ticks);
                self.events.pen = (x, y, true);
                self.events.said_down = false;
                self.events.entered_for_pen = false;
            }
            Some(Later::Keys { text, at, .. }) => {
                self.events.ticks = self.events.ticks.max(at);
                self.type_keys(&text);
            }
            Some(Later::Stroke { points, at, ms }) => self.stroke_now(points, at, ms),
            Some(Later::Button { character, at, early, held }) => {
                self.woken_by_key(at, early);
                self.press_button(character, at, early, held);
            }
            Some(Later::Key { key, at, early }) => {
                self.woken_by_key(at, early);
                self.enqueue_let_go(key, at);
            }
            _ => {}
        }
    }

    /// The `nilEvent` of `woken_first`: nothing taken from the pen's queue,
    /// 2,965 clocks less where it is the pen's (Tank!, traced).
    fn woken_by_nil(&mut self, at: u32) -> Answer {
        if self.pen_down_now() && !self.events.said_down {
            self.events.small.unsaid = true;
            self.cycles_counted += 2_965;
        }
        let point = self.pen_here()?;
        self.write_pen_event(at, 0, point)
    }

    /// The pen that ended a wait given a `nilEvent`, or a window's event
    /// before its own, lifted since: both are still in its queue (Tank!, a
    /// tap of 0.2 s over before its next call, traced). So is one the queue
    /// was flushed in, a stroke too, from where it was found again
    /// [measured: case:flushbusy].
    fn lifted_unsaid(&mut self) {
        let began = self.events.presses.last().map_or(0, |press| press.0);
        let flushed = self.events.seen_again > began;
        let unsaid = std::mem::take(&mut self.events.small.unsaid) || self.events.entered_for_pen;
        if unsaid
            && !self.events.said_down
            && (self.events.drag.is_none() || flushed)
            && let Some((_, _, until)) = self.events.touch
        {
            self.already_lifted(until);
        }
    }

    /// The pen put down, and lifted at a tick before now: both said as
    /// soon as they are asked for [measured: case:sysavail].
    fn already_lifted(&mut self, lifted: u32) {
        if lifted <= self.events.ticks {
            self.events.pen_left = PenLeft::Lifted;
            // However long it is before they are asked for: a menu opened
            // and closed by keys before them [measured: case:busyzoo#1
            // menu].
            if let Some(touch) = &mut self.events.touch {
                touch.2 = u32::MAX;
            }
        }
    }

    /// A hard button pressed: its key, a command key, queued as it goes
    /// down, and again as it is let go, each with the double tap's modifier
    /// where it comes soon after the last (`key_again`) [measured:
    /// case:buttonpress].
    fn press_button(&mut self, character: u16, at: u32, early: u64, held: u32) {
        let last = self.events.button_presses.last();
        let again = last.is_some_and(|&(last, from, _, held)| last == character && self.key_again(from + held, at));
        self.events.button_presses.push((character, at, early, held));
        let modifiers = if again { COMMAND | AUTO_REPEAT } else { COMMAND };
        self.enqueue_button_key([character, 0, modifiers]);
        let key = [character, 0, COMMAND | AUTO_REPEAT];
        self.events.later.push_back(Later::Key { key, at: at + held, early });
    }

    /// Whether a button's key at a tick is a double tap of its last: sooner
    /// after it than `KeyRates`' delay, the pen not down between, each of
    /// whose points forgets the last key [read out: Palm III ROM 3.0
    /// +$1E0DC to +$1E102, `KeyResetDoubleTap`; measured:
    /// case:buttonover#held].
    fn key_again(&self, last: u32, at: u32) -> bool {
        at.saturating_sub(last) < self.double_tap_delay()
            && !self.events.presses.iter().any(|&(down, lifted, _)| down <= at && lifted > last)
    }

    /// A button's key as it is let go queued: a double tap of the one as
    /// it went down, where that was not long before.
    fn enqueue_let_go(&mut self, [character, code, modifiers]: [u16; 3], at: u32) {
        let pressed = self.events.button_presses.iter().rev().find(|&&(button, ..)| button == character);
        let again = pressed.is_none_or(|&(_, from, _, _)| self.key_again(from, at));
        let modifiers = if again { modifiers } else { modifiers & !AUTO_REPEAT };
        self.enqueue_button_key([character, code, modifiers]);
    }

    /// A hard button's key queued, as it goes down or is let go, but where
    /// `KeySetMask` has masked it then: none is [read out: Palm III ROM 3.0
    /// +$1E09A to +$1E0B4; measured: case:keyhard#1 masked, #up masked].
    fn enqueue_button_key(&mut self, key: [u16; 3]) {
        if self.button_unmasked(key[0]) {
            self.enqueue_key(key);
        }
    }

    /// The processor woken by a hard button's key, so many clocks before a
    /// tick: the program goes on 14,047 clocks after (11 of four
    /// programs', every one of them, traced), not at the tick.
    fn woken_by_key(&mut self, at: u32, early: u64) {
        const AWAKE: u64 = 14_000;
        if early == 0 || at <= self.events.ticks {
            self.events.ticks = self.events.ticks.max(at);
            return;
        }
        self.events.ticks = at - 1;
        let into = (CYCLES_PER_TICK + AWAKE).saturating_sub(early);
        self.cycles_counted = self.cpu.cycles.saturating_sub(into);
        self.button_in = self.events.ticks;
        self.spent();
    }

    /// Characters queued as `EvtEnqueueKey` queues them, no key code and no
    /// modifiers, in 2,000 clocks each (case:todonotekey's 35, traced: 4 ms
    /// from the first's call to the last's).
    fn type_keys(&mut self, text: &[u8]) {
        self.cpu.cycles += 2_000 * text.len() as u64;
        for &character in text {
            self.enqueue_key([u16::from(character), 0, 0]);
        }
    }

    /// The keys and the pen's strokes whose time has come, and the low
    /// battery's key: before those queued after it, while a program was
    /// launched [measured: case:corpus/wwalk305, its trace: the hard
    /// button's as it is let go come after].
    fn all_due(&mut self) {
        if self.battery_before_keys() {
            self.timer_key_due();
        }
        self.keys_due();
        self.pen_dragged();
        self.timer_key_due();
    }

    /// Whether the low battery's key is due, and before any other that is.
    fn battery_before_keys(&self) -> bool {
        self.timer_key_by(self.events.ticks).is_some_and(|battery| {
            self.events.later.iter().all(|later| match later {
                Later::Keys { at, .. } | Later::Key { at, .. } | Later::Button { at, .. } => battery < *at,
                _ => true,
            })
        })
    }

    /// The keys, strokes and taps asked for whose time has come, waiting
    /// with a timeout: the keys queued, the first stroke or tap begun while
    /// the pen is up [measured: case:punctuation, taps between strokes in
    /// the writing area].
    fn keys_due(&mut self) {
        let ticks = self.events.ticks;
        let now = self.cpu.cycles.saturating_sub(self.cycles_counted) + TICKS_OWN;
        let mut kept = VecDeque::new();
        let mut pen = None;
        let free = !self.pen_down_now() && !self.events.said_down;
        // The buttons' keys, queued by their interrupts, before what a
        // probe has typed: that the host queues only as the program next
        // asks [measured: case:busyzoo#3 form].
        let typed = |later: &Later| matches!(later, Later::Keys { at, asked: true, .. } if *at < ticks);
        while self.events.later.iter().any(typed)
            && let Some(index) = self.events.later.iter().position(|later| {
                matches!(later, Later::Key { at, .. } | Later::Button { at, .. } if *at < ticks)
            })
        {
            match self.events.later.remove(index) {
                Some(Later::Key { key, at, .. }) => self.enqueue_let_go(key, at),
                Some(Later::Button { character, at, early, held }) => {
                    self.press_button(character, at, early, held);
                }
                _ => {}
            }
        }
        while let Some(later) = self.events.later.pop_front() {
            match later {
                Later::Keys { text, at, into, .. } if at < ticks || (at == ticks && into <= now) => {
                    self.type_keys(&text);
                }
                Later::Key { key, at, .. } if at <= ticks => self.enqueue_let_go(key, at),
                Later::Button { character, at, early, held } if at <= ticks => {
                    self.press_button(character, at, early, held);
                }
                Later::Stroke { at, .. } | Later::Tap { at, .. }
                    if at <= ticks && pen.is_none() && free =>
                {
                    pen = Some(later);
                }
                other => kept.push_back(other),
            }
        }
        self.events.later = kept;
        match pen {
            Some(Later::Stroke { points, at, ms }) => {
                self.stroke_now(points, at, ms);
                let lifted = self.events.drag.as_ref().map_or(at + stroke_ticks(ms), |drag| drag.until);
                self.already_lifted(lifted);
            }
            Some(Later::Tap { x, y, at, ticks }) => {
                self.events.drag = None;
                self.pressed((x, y), at, ticks);
                self.already_lifted(at + ticks);
                self.events.pen = (x, y, true);
                self.events.said_down = false;
                self.events.entered_for_pen = false;
            }
            _ => {}
        }
    }

    /// The hard buttons pressed, and those of a press the program has not
    /// come to with them.
    fn buttons(&self) -> impl Iterator<Item = (u16, u32, u64, u32)> + '_ {
        let coming = self.events.later.iter().filter_map(|later| match *later {
            Later::Button { character, at, early, held } => Some((character, at, early, held)),
            _ => None,
        });
        self.events.button_presses.iter().copied().chain(coming)
    }

    /// The ticks the hard buttons' keys come at, as each goes down and as
    /// it is let go.
    pub(super) fn button_keys(&self) -> Vec<u32> {
        self.buttons().flat_map(|(_, at, _, held)| [at, at + held]).collect()
    }

    /// Whether a hard button's interrupt comes by so many clocks into a tick,
    /// the one before its key's.
    pub(super) fn button_struck(&self, tick: u32, into: u64) -> bool {
        self.buttons().any(|(_, at, early, held)| {
            [at, at + held].into_iter().any(|from| from == tick + 1 && into + early >= CYCLES_PER_TICK)
        })
    }

    /// The characters of the hard buttons down now, as the system keeps
    /// them: from the interrupt each gives as it goes down till a fifth
    /// tick running finds it up [read out: Palm III ROM 3.0 +$1E1C0 to
    /// +$1E1F2]. The emulator's port reads as up however long it is held,
    /// and its letting go gives the interrupt again, so it is down twice,
    /// for five ticks each [measured: case:corpus/gravkeys, its trace].
    pub(super) fn buttons_down(&self) -> Vec<u16> {
        let into = self.cpu.cycles.saturating_sub(self.cycles_counted);
        let clocks = |tick: u32| u64::from(tick) * CYCLES_PER_TICK;
        let now = clocks(self.events.ticks) + into;
        self.buttons()
            .filter(|&(_, at, early, held)| {
                [at, at + held].into_iter().any(|from| now + early >= clocks(from) && now < clocks(from + 4))
            })
            .map(|(character, ..)| character)
            .collect()
    }

    /// The stroke the pen has drawn, taken: its points and milliseconds,
    /// and the pen lifted.
    pub(super) fn take_stroke(&mut self) -> Option<(Vec<(i16, i16)>, u32)> {
        self.events.stroke.as_ref()?;
        self.stroke_waited_out();
        self.events.stroke.take()
    }

    /// A stroke in the writing area followed till it is made out, and the
    /// pen lifted, the stroke kept.
    pub(super) fn stroke_waited_out(&mut self) {
        self.woken_at(self.events.ticks.max(self.events.written_by));
        self.lift_stroke();
    }

    /// The pen lifted from the stroke it has drawn, the stroke kept.
    pub(super) fn lift_stroke(&mut self) {
        // Lifted at its end, as its `penUpEvent` says, within two rows
        // [measured: case:writingedge, whether past the middle].
        if self.events.stroke.is_some()
            && self.events.touch.is_some()
            && let Some((x, y)) = self.events.drag.as_ref().map(|drag| drag.at(drag.until))
        {
            self.events.touch = Some((x, y, self.events.ticks));
            self.events.pen = (x, y, self.events.pen.2);
        }
    }

    /// The pen followed by `SysHandleEvent` till it is lifted, looked for
    /// at each tick: back to the program 10,700 clocks past the edge it is
    /// found lifted at (461 taps of 129 programs, traced, half within
    /// 1,000; case:alarmmenu). Whether it was down yet to follow.
    pub(super) fn pen_followed_out(&mut self) -> bool {
        const BACK: u64 = 10_700;
        let free = self.pen_free_at();
        let down = free > self.events.ticks;
        if down {
            self.woken_past(free, BACK);
        }
        down
    }

    /// Where the pen went down, on the display.
    pub(super) fn pen_start(&self) -> (i16, i16) {
        self.events.start
    }

    /// A key, as `EvtEnqueueKey` queues one.
    pub(super) fn enqueue_key(&mut self, key: [u16; 3]) {
        self.events.keys.push_back(key);
    }

    /// The next key queued, taken.
    pub(super) fn dequeue_key(&mut self) -> Option<[u16; 3]> {
        self.events.keys.pop_front()
    }

    /// Whether no key is queued, as `EvtKeyQueueEmpty` says.
    pub(super) fn key_queue_empty(&self) -> bool {
        self.events.keys.is_empty()
    }

    /// `void EvtAddEventToQueue(const EventType *event)`: copied whole.
    pub(super) fn evt_add_event_to_queue(&mut self) -> Answer {
        let event = self.read_event(self.arg32(0)?)?;
        self.enqueue(event)?;
        self.place_answered();
        Ok(())
    }

    /// The pen's strokes that were only looked at as they came, left for
    /// `EvtGetEvent` to give: each its going down, where it did, and its
    /// lifting, at the point the pen is at now, its own two points the data
    /// [measured: case:fatalalert#event].
    pub(super) fn leave_strokes(&mut self, strokes: &[Stroke]) {
        let (x, y, _) = self.events.pen;
        self.events.touch = None;
        self.events.said_down = false;
        // Those left before are at that point too.
        for event in self.events.queue.iter_mut().filter(|event| event[..2] == PEN_UP.to_be_bytes()) {
            event[4..6].copy_from_slice(&x.to_be_bytes());
            event[6..8].copy_from_slice(&y.to_be_bytes());
        }
        for &[start, end] in strokes {
            for (kind, at) in [(PEN_DOWN, start), (PEN_UP, (x, y))] {
                let mut event = [0; EVENT];
                event[..2].copy_from_slice(&kind.to_be_bytes());
                event[2] = u8::from(kind == PEN_DOWN);
                let data = if kind == PEN_UP { [at, start, end] } else { [at, (0, 0), (0, 0)] };
                for (offset, (x, y)) in [4, 8, 12].into_iter().zip(data) {
                    event[offset..offset + 2].copy_from_slice(&x.to_be_bytes());
                    event[offset + 2..offset + 4].copy_from_slice(&y.to_be_bytes());
                }
                self.events.queue.push_back(event);
            }
        }
    }

    /// An event of a type, its data a form's id, the rest nought: as
    /// `FrmGotoForm` and `FrmPopupForm` queue them [measured: case:forms].
    pub(super) fn enqueue_form_event(&mut self, kind: u16, form: u16) -> Answer {
        let mut event = [0; EVENT];
        event[..2].copy_from_slice(&kind.to_be_bytes());
        event[8..10].copy_from_slice(&form.to_be_bytes());
        // Its point the draw window's corner, the display's as it is queued
        // [read out: Palm III ROM 3.0 +$32FCE; measured: case:frmzoo2#90].
        let (left, top) = self.draw_origin()?;
        event[4..6].copy_from_slice(&left.to_be_bytes());
        event[6..8].copy_from_slice(&top.to_be_bytes());
        self.enqueue(event)
    }

    /// An event made of one in memory: its type and data changed, its point
    /// made the display's again, as the system's own are queued.
    pub(super) fn enqueue_made_of(
        &mut self,
        from: u32,
        kind: u16,
        down: bool,
        data: &[u8],
    ) -> Answer {
        let mut event = self.read_event(from)?;
        event[..2].copy_from_slice(&kind.to_be_bytes());
        event[2] = u8::from(down);
        event[8..8 + data.len()].copy_from_slice(data);
        let (left, top) = self.active_origin()?;
        for (offset, by) in [(4, left), (6, top)] {
            let was = i16::from_be_bytes([event[offset], event[offset + 1]]);
            event[offset..offset + 2].copy_from_slice(&(was + by).to_be_bytes());
        }
        self.enqueue(event)
    }

    /// The same, of the pen lifted at a point of the active window: the
    /// event's own [measured: case:ctlhandle#edge past, #direct list off].
    pub(super) fn enqueue_lifted(
        &mut self,
        from: u32,
        kind: u16,
        data: &[u8],
        point: (i32, i32),
    ) -> Answer {
        self.enqueue_made_of(from, kind, false, data)?;
        self.pointed(point)
    }

    /// The event last queued given a point of the active window.
    pub(super) fn pointed(&mut self, (x, y): (i32, i32)) -> Answer {
        let (left, top) = self.active_origin()?;
        if let Some(queued) = self.events.queue.back_mut() {
            queued[4..6].copy_from_slice(&(x as i16 + left).to_be_bytes());
            queued[6..8].copy_from_slice(&(y as i16 + top).to_be_bytes());
        }
        Ok(())
    }

    pub(super) fn enqueue(&mut self, event: [u8; EVENT]) -> Answer {
        if self.events.queue.len() >= QUEUE {
            return fatal("Event.c", 163, "Event queue full");
        }
        self.events.queue.push_back(event);
        Ok(())
    }

    /// `void EvtAddUniqueEventToQueue(const EventType *event, UInt32 id,
    /// Boolean inPlace)`: as `enqueue_unique` [measured:
    /// case:events#unique, case:uniqueevents].
    pub(super) fn evt_add_unique_event_to_queue(&mut self) -> Answer {
        let event = self.read_event(self.arg32(0)?)?;
        let in_place = self.byte(self.cpu.registers.sp() + 8)? != 0;
        self.enqueue_unique(event, self.arg32(4)?, in_place)
    }

    /// An event queued in the place of the first of its type and id, or
    /// where that is and it added at the end; of its type alone, with an
    /// id of nought. An event added but so has no id [read out: +$33016;
    /// measured: case:uniqueevents].
    pub(super) fn enqueue_unique(&mut self, event: [u8; EVENT], id: u32, in_place: bool) -> Answer {
        let events = &mut self.events;
        events.ids.retain(|(of, _)| events.queue.contains(of));
        let same = events.queue.iter().position(|queued| {
            queued[..2] == event[..2] && (id == 0 || events.ids.contains(&(*queued, id)))
        });
        let mut kept = id;
        if let Some(index) = same {
            let was = events.queue[index];
            let named = events.ids.iter().position(|(of, _)| *of == was);
            let before = named.map_or(0, |named| events.ids.swap_remove(named).1);
            if in_place {
                events.queue[index] = event;
                kept = before;
            } else {
                events.queue.remove(index);
            }
        }
        if kept != 0 {
            events.ids.push((event, kept));
        }
        if in_place && same.is_some() {
            return Ok(());
        }
        self.enqueue(event)
    }

    /// `void EvtCopyEvent(const EventType *source, EventType *destination)`.
    pub(super) fn evt_copy_event(&mut self) -> Answer {
        let event = self.read_event(self.arg32(0)?)?;
        self.write(self.arg32(4)?, &event)
    }

    /// `Boolean EvtEventAvail(void)`: an event or a key waiting, or a
    /// window event to come.
    pub(super) fn evt_event_avail(&mut self) -> Answer {
        let any = !self.events.queue.is_empty()
            || !self.events.keys.is_empty()
            || !self.events.changes.is_empty();
        self.cpu.registers.d[0] = u32::from(any);
        Ok(())
    }

    /// `Boolean EvtSysEventAvail(Boolean ignorePenUps)`: a key waiting, or
    /// the pen down and not yet said so; its lifting too, from when its
    /// going down is said, unless pen ups are ignored; and what it wrote,
    /// from its lifting said to the next event asked for [read out: +$16A3C;
    /// measured: case:sysavail]. The queue's events are not the system's
    /// [measured: case:events#queue].
    pub(super) fn evt_sys_event_avail(&mut self) -> Answer {
        let ignoring = self.byte(self.cpu.registers.sp())? != 0;
        let any = self.system_event_waits() || self.events.said_down && !ignoring;
        self.cpu.registers.d[0] = u32::from(any);
        Ok(())
    }

    /// Whether the system has an event waiting, a pen's lifting apart.
    pub(super) fn system_event_waits(&mut self) -> bool {
        self.spent();
        self.read_pen_requests();
        !self.events.keys.is_empty()
            || self.pen_due()
            || self.pen_down_now() && !self.events.said_down && self.events.seen_again <= self.events.ticks
            || self.events.pen_left == PenLeft::Stroke
    }

    /// Whether the time of a tap, a stroke or a button asked for has come.
    fn pen_due(&self) -> bool {
        self.next_waking().is_some_and(|at| at <= self.events.ticks)
    }

    /// Whether the time of a tap or a drag on the display has.
    pub(super) fn tap_due(&self) -> bool {
        self.events.later.iter().any(|later| match later {
            Later::Tap { at, y, .. } => *at <= self.events.ticks && *y < 160,
            Later::Stroke { at, points, .. } => {
                *at <= self.events.ticks && points.first().is_some_and(|&(_, y)| y < 160)
            }
            _ => false,
        })
    }

    /// `Err EvtEnqueueKey(WChar ascii, UInt16 keycode, UInt16 modifiers)`.
    pub(super) fn evt_enqueue_key(&mut self) -> Answer {
        let key = [self.arg16(0)?, self.arg16(2)?, self.arg16(4)?];
        self.events.keys.push_back(key);
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err EvtResetAutoOffTimer(void)`: nought, on both ROMs [measured:
    /// case:autooffreset]. PalmLoom does not turn the device off for want
    /// of use, so there is nothing to put off.
    pub(super) fn evt_reset_auto_off_timer(&mut self) -> Answer {
        self.used_now();
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Boolean EvtKeyQueueEmpty(void)`.
    pub(super) fn evt_key_queue_empty(&mut self) -> Answer {
        self.cpu.registers.d[0] = u32::from(self.events.keys.is_empty());
        Ok(())
    }

    /// `Err EvtFlushKeyQueue(void)`.
    pub(super) fn evt_flush_key_queue(&mut self) -> Answer {
        self.events.keys.clear();
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `UInt32 EvtKeyQueueSize(void)`.
    pub(super) fn evt_key_queue_size(&mut self) -> Answer {
        self.cpu.registers.d[0] = KEY_QUEUE;
        Ok(())
    }

    /// `UInt32 EvtPenQueueSize(void)`.
    pub(super) fn evt_pen_queue_size(&mut self) -> Answer {
        self.cpu.registers.d[0] = PEN_QUEUE;
        Ok(())
    }

    /// Whether `EvtGetEvent` would give an event of the queue's at once, no
    /// window's change before it.
    pub(super) fn event_waiting(&self) -> bool {
        self.events.changes.is_empty() && !self.events.queue.is_empty()
    }

    /// What `EvtGetPen` costs: it waits for an event, a tick at most
    /// [read out: +$17510]. One queued or the pen down, 2,900 clocks
    /// (2,957 a call of trapcost4's loop, the low battery's key queued);
    /// else to the tick's end and the 7,000 clocks after it that
    /// `EvtGetEvent`'s waits take (trapcost4's first 5,118 and
    /// fieldselect's loop, a tick each call: traced).
    pub(super) fn pen_cost(&self) -> f64 {
        if self.pen_down_now() || !self.events.queue.is_empty() || !self.events.keys.is_empty() {
            return 2_834.0;
        }
        let into = u32::try_from(self.cpu.cycles - self.cycles_counted).unwrap_or(u32::MAX);
        TICK - f64::from(into).min(TICK - 1.0) + 7_000.0
    }

    /// Whether no tap has put the pen down yet.
    pub(super) fn pen_never_down(&self) -> bool {
        self.events.presses.is_empty()
    }

    /// Whether the window's change `EvtGetEvent` would give is one
    /// entered; none with none.
    pub(super) fn change_waiting(&self) -> Option<bool> {
        self.events.changes.front().map(|change| change.0 == WIN_ENTER)
    }

    /// Whether the pen's going down, its window entered, is the next event.
    pub(super) fn pen_queued(&self) -> bool {
        self.events.entered_for_pen && !self.events.said_down && self.events.changes.is_empty()
    }

    /// Whether no window's change is waiting for `EvtGetEvent` to give.
    pub(super) fn no_change_waiting(&self) -> bool {
        self.events.changes.is_empty()
    }

    /// `void EvtGetPen(Int16 *x, Int16 *y, Boolean *down)`. With the pen
    /// up and nothing queued it waits to the tick's end (`cost`), so that
    /// a program following the pen itself, as Memo Pad's list does a row
    /// tapped, sees it lifted in time [measured: case:memodelete#launch].
    pub(super) fn evt_get_pen(&mut self) -> Answer {
        let (x, y, down) = self.pen_asked_for();
        self.write16(self.arg32(0)?, x as u16)?;
        self.write16(self.arg32(4)?, y as u16)?;
        self.write(self.arg32(8)?, &[u8::from(down)])
    }

    /// `Err PenGetRawPen(PointType *penP)`: the pen up, 0xFFF6 and the
    /// point left; down, 0 and the digitizer's point: x 255 less the
    /// screen's, y 255 less the digitizer's step (the pen held at five
    /// points, case:penraw).
    pub(super) fn pen_get_raw_pen(&mut self) -> Answer {
        let (x, y, down) = self.pen_asked_for();
        if !down {
            return self.answer_number(0xFFF6);
        }
        let at = self.arg32(0)?;
        self.write16(at, (255 - i32::from(x)) as u16)?;
        self.write16(at + 2, (255 - step_of(i32::from(y))) as u16)?;
        self.answer_number(0)
    }

    /// `Err PenRawToScreen(PointType *penP)`: x 255 less the digitizer's;
    /// y its step calibrated, as the pen's events give it (case:penraw); 0.
    /// Kept to the screen, and nothing done where x is nought or less, the
    /// pen up [read out: Palm III ROM 3.0 +$18F86; measured: case:hwrcalls].
    pub(super) fn pen_raw_to_screen(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let (x, y) = (i32::from(self.read16(at)? as i16), i32::from(self.read16(at + 2)? as i16));
        if x > 0 {
            let across = (255 - x).max(0);
            let down = calibrated((255 - y).max(0));
            self.write16(at, if across > 160 { 159 } else { across as u16 })?;
            self.write16(at + 2, if down > 216 { 215 } else { down as u16 })?;
        }
        self.answer_number(0)
    }

    /// `Err PenScreenToRaw(PointType *penP)`: the digitizer's point 256
    /// less the screen's scaled, the scales' 256ths 256 across and 351
    /// down, and one more; where x is nought or less, nothing done [read
    /// out: Palm III ROM 3.0 +$19020; measured: case:hwrcalls]. Nought.
    pub(super) fn pen_screen_to_raw(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let (x, y) = (i32::from(self.read16(at)? as i16), i32::from(self.read16(at + 2)? as i16));
        if x > 0 {
            self.write16(at, (255 - x) as u16)?;
            self.write16(at + 2, (255 - y * 256 / 351) as u16)?;
        }
        self.answer_number(0)
    }

    /// `UInt32 TimGetTicks(void)`: they pass only as nil events wait out
    /// their timeouts, a tick each [measured: case:events#nil]. Where they
    /// start is not measured. They are read as the call ends, all but its
    /// last 40 clocks gone: a tick begun within it is counted [read out:
    /// Palm III ROM 3.0 +$19398; measured: case:waitwake, traced, the last
    /// poll 95 clocks before the tick reading the new one].
    pub(super) fn tim_get_ticks(&mut self) -> Answer {
        const AFTER: u64 = 40;
        self.cpu.cycles -= AFTER;
        if self.cpu.cycles > self.cycles_counted {
            self.spent();
        }
        self.cpu.cycles += AFTER;
        self.cpu.registers.d[0] = self.events.ticks;
        Ok(())
    }
}

/// Where the system finds a point's y on the digitizer, given the host's:
/// in 160 steps of 220 rows, scaled to 1,024 a screen, calibrated
/// (`read_pen_requests`); no lower than row 215, though the pen's steps go
/// on [measured: case:silkbuttons, rows 216 to 219 asked for, each 215].
fn digitized(y: i32) -> i32 {
    calibrated(y * 160 / 220).min(BOTTOM_ROW)
}

/// The ticks not counted as the device is woken, its display's turning on
/// waited out: 77 milliseconds (case:wakeup, traced).
const WAKING: u32 = 7;

/// The lowest row the system finds the pen on.
const BOTTOM_ROW: i32 = 215;

/// The digitizer's step `steps`, scaled and calibrated to a row, 351
/// 256ths [read out: Palm III ROM 3.0 +$18F86; measured: case:penrows,
/// case:pensilk, each row of the screen and of the silkscreen].
fn calibrated(steps: i32) -> i32 {
    (steps * 351 + 128).div_euclid(256)
}

/// The digitizer's step a row was found at: each step a row of its own.
fn step_of(row: i32) -> i32 {
    (0..=255).find(|&steps| calibrated(steps) >= row).unwrap_or(255)
}

/// A hard button the host presses, asked for at a tick: `button`, `press
/// N after D`, MS. The first, the Date Book's, and the scroll button's
/// halves, `up` and `down`, are measured; the others are not, and are not
/// pressed: in the reference's emulator each stops it in its debugger.
/// It is asked for at a tick and so many clocks into it.
fn button_request(args: &str, ms: u32, (ticks, into): (u32, u64)) -> Option<Later> {
    let (button, after) = args.strip_prefix("press ")?.split_once(" after ")?;
    let after = after.parse::<u32>().ok()?;
    let character = button_character(button)?;
    let down = u64::from(ticks) * 1_000 + into * 1_000 / CYCLES_PER_TICK + u64::from(after) * 100 + behind(ticks);
    let held = (frames_held((down * 3).div_ceil(5_000), ms) * 5).div_ceil(3);
    Some(Later::Button { character, at: ticks + after / 10, early: 0, held })
}

/// The host's display's frames a button pressed at one is held for, to the
/// first at which as many milliseconds are past by the host's own sum: of
/// 300, which are 18 frames, 18 or 19 as its numbers round (each of 2,124
/// presses the host told of, case:offover3's two one of each).
fn frames_held(frame: u64, ms: u32) -> u32 {
    /// A frame in attoseconds, as MAME counts time, and a second.
    const FRAME: u128 = SECOND / 60;
    const SECOND: u128 = 1_000_000_000_000_000_000;
    const HALF: u128 = 1_000_000_000;
    // Whole numbers a float holds, each part of them.
    let number = |part: u128| f64::from(u32::try_from(part).unwrap_or(u32::MAX));
    let seconds = |frame: u64| {
        let past = u128::from(frame) * FRAME;
        let within = past % SECOND;
        number(past / SECOND) + (number(within / HALF) * 1e9 + number(within % HALF)) * 1e-18
    };
    let release = seconds(frame) + f64::from(ms) / 1_000.0;
    // Past any the sum can round to.
    let most = ms.saturating_mul(60) / 1_000 + 2;
    (0..most).find(|&held| seconds(frame + u64::from(held)) >= release).unwrap_or(most)
}

/// The character of a hard button's key, by the host's name for it, where
/// it is measured.
fn button_character(button: &str) -> Option<u16> {
    match button {
        "1" => Some(HARD_KEYS),
        "up" => Some(PAGE_UP),
        "down" => Some(PAGE_DOWN),
        _ => None,
    }
}
