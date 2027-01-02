//! `SysHandleEvent`: what the system takes of a program's events, as far as
//! Memo Pad's first screen and its stopping ask [measured:
//! case:memopad#launch].
//!
//! The pen on the silkscreen is the system's: on one of its buttons, as it
//! is lifted, the button's key, a command key; and the launch key, the
//! program asked to stop. Everything else is the program's, the menu key
//! too, which `MenuHandleEvent` takes.

use super::events::{PEN_UP, Waiting};
use super::forms::{CAPS_LOCK, EXTENDED_SHIFT, NO_SHIFT, PUNCTUATION_SHIFT, UPPER_SHIFT};
use super::font::Ink;
use super::window::Mode;
use super::{Answer, CYCLES_PER_TICK, Engine, Stop, fatal, fault};

/// The command character the command stroke makes.
const COMMAND_KEY: u16 = 0x0106;

const PEN_DOWN: u16 = 1;
const KEY_DOWN: u16 = 4;
pub(super) const APP_STOP: u16 = 22;
/// `launchChr`, and the modifier a command key has.
const LAUNCH: u16 = 0x0108;
const COMMAND: u16 = 0x0008;
/// The Calculator button's key.
const CALCULATOR: u16 = 0x010B;
/// The preferences naming the Calculator's button's program and the
/// Applications button's.
const CALCULATOR_CHOICE: u8 = 24;
const LAUNCHER_CHOICE: u8 = 26;

/// Below the screen is the silkscreen.
const SILKSCREEN: i16 = 160;
/// The writing area, between the silkscreen's buttons.
const WRITING_LEFT: i16 = 27;
const WRITING_RIGHT: i16 = 133;
/// Its first row, level with the buttons': a tap or a stroke begun on the
/// four rows above is taken, and nothing made of it [measured:
/// case:writingedge].
pub(super) const WRITING_TOP: i16 = 164;
/// `lowBatteryChr`, the battery to be looked at.
pub(super) const LOW_BATTERY: u16 = 0x0101;
/// `autoOffChr`, the system's timer's once nothing is done for as long as
/// the auto-off time.
pub(super) const AUTO_OFF: u16 = 0x0114;
/// `vchrRonamatic`, the key of a stroke up the display, and the preference
/// naming the key it is taken for.
const RONAMATIC: u16 = 0x010E;
const RONAMATIC_CHOICE: u8 = 19;
/// The Find button's key, `vchrFind`.
const FIND: u16 = 0x010A;
/// The writing area's keyboard buttons, in its lower corners: each one's
/// columns and first row, to the writing area's foot, and its key,
/// `vchrKeyboardAlpha` and `vchrKeyboardNumeric`, with the command
/// modifier [measured: case:silkbuttons, "abc" x 27 to 44 and "123" 116
/// to 132, from y 207].
const KEYBOARD_BUTTONS: [(std::ops::Range<i16>, i16, u16); 2] =
    [(27..45, 207, 0x0110), (116..133, 207, 0x0111)];

/// The key of the keyboard button at a point of the writing area, if one
/// is there.
fn keyboard_button(x: i16, y: i16) -> Option<u16> {
    KEYBOARD_BUTTONS
        .iter()
        .find(|(columns, top, _)| columns.contains(&x) && y >= *top)
        .map(|&(_, _, key)| key)
}

/// The key a stroke from the writing area makes by where it goes, whatever
/// its shape: from below its first row to above the display's row 106,
/// `vchrRonamatic`; all in a lower corner, the keyboard button's there
/// [read out: Palm III ROM 3.0 +$1F3C4 to +$1F434; measured:
/// case:syskeys].
fn stroke_key(points: &[(i16, i16)]) -> Option<u16> {
    const UP: i16 = 106;
    let (&(_, first), &(_, last)) = (points.first()?, points.last()?);
    if first > WRITING_TOP && last < UP {
        return Some(RONAMATIC);
    }
    if points.iter().any(|&(_, y)| y <= 206) {
        return None;
    }
    if points.iter().all(|&(x, _)| x < 45) {
        return Some(0x0110);
    }
    points.iter().all(|&(x, _)| x > 115).then_some(0x0111)
}

/// The silkscreen's buttons, as `EvtGetPenBtnList` gives them: each one's
/// rectangle, and its key's character, key code and modifiers -- Menu,
/// Applications, Calculator and Find [measured: case:silkscreen].
const BUTTONS: [([i16; 4], [u16; 3]); 4] = [
    ([0, 192, 27, 28], [0x0105, 0, COMMAND]),
    ([0, 164, 27, 28], [LAUNCH, 0, COMMAND]),
    ([133, 164, 27, 28], [CALCULATOR, 0, COMMAND]),
    ([133, 192, 27, 28], [FIND, 0, COMMAND]),
];

/// The key of the silkscreen's button at a point, if one is there.
pub(super) fn silkscreen_button(x: i16, y: i16) -> Option<u16> {
    BUTTONS
        .iter()
        .find(|([left, top, wide, high], _)| (*left..left + wide).contains(&x) && (*top..top + high).contains(&y))
        .map(|&(_, [key, ..])| key)
}

/// Whether a point on the display is on the silkscreen's Applications
/// button.
pub(super) fn on_applications(x: i16, y: i16) -> bool {
    let ([left, top, width, height], _) = BUTTONS[1];
    (left..left + width).contains(&x) && (top..top + height).contains(&y)
}

/// Whether a point on the display is on the silkscreen's Menu button.
pub(super) fn on_menu(x: i16, y: i16) -> bool {
    let ([left, top, width, height], _) = BUTTONS[0];
    (left..left + width).contains(&x) && (top..top + height).contains(&y)
}

/// Whether a point on the display is on one of the silkscreen's buttons.
pub(super) fn on_button(x: i16, y: i16) -> bool {
    BUTTONS.iter().any(|&([left, top, width, height], _)| {
        (left..left + width).contains(&x) && (top..top + height).contains(&y)
    })
}

/// Whether a point on the display is on the silkscreen's Calculator
/// button.
pub(super) fn on_calculator(x: i16, y: i16) -> bool {
    let ([left, top, width, height], _) = BUTTONS[2];
    (left..left + width).contains(&x) && (top..top + height).contains(&y)
}

/// The character a tap under the extended shift makes.
const BULLET: u16 = 0x95;

/// The system's version, as `SysGetOSVersionString` gives it.
const OS_VERSION: &[u8] = b"v. 3.0";

/// The CRC of the bytes after others whose CRC is given.
pub(super) fn crc16(before: u16, bytes: &[u8]) -> u16 {
    bytes.iter().fold(before, |crc, &byte| {
        (0..8).fold(crc ^ u16::from(byte) << 8, |crc, _| if crc & 0x8000 != 0 { crc << 1 ^ 0x1021 } else { crc << 1 })
    })
}

impl Engine {
    /// An `appStopEvent` queued, as the Applications button's key makes
    /// one.
    pub(super) fn enqueue_app_stop(&mut self) -> Answer {
        self.enqueue_form_event(APP_STOP, 0)
    }

    /// Whether an `appStopEvent` waits.
    pub(super) fn stop_queued(&self) -> bool {
        self.events.queue.iter().any(|event| event[..2] == APP_STOP.to_be_bytes())
    }

    /// `UInt16 SysDisableInts(void)`: the processor's status as it was, its
    /// interrupts masked [measured: case:hwrcalls]. The ticks go on here
    /// where the device's stop.
    pub(super) fn sys_disable_ints(&mut self) -> Answer {
        let status = self.cpu.registers.sr;
        self.cpu.registers.sr = status | 0x0700;
        self.answer_number(i32::from(status))
    }

    /// `void SysRestoreStatus(UInt16 status)`.
    pub(super) fn sys_restore_status(&mut self) -> Answer {
        self.cpu.registers.sr = self.arg16(0)?;
        Ok(())
    }

    /// `UInt32 SysSetA5(UInt32 newValue)`: A5 as it was [read out: Palm III
    /// ROM 3.0 +$7CBC; measured: case:hwrcalls].
    pub(super) fn sys_set_a5(&mut self) -> Answer {
        let new = self.arg32(0)?;
        let old = std::mem::replace(&mut self.cpu.registers.a[5], new);
        self.cpu.registers.d[0] = old;
        Ok(())
    }

    /// `UInt16 SysNewOwnerID(void)`: the next of the fifteen a chunk's
    /// owner may be, the third the first a program has [measured:
    /// case:hwrcalls]. Past them, the device's error [measured:
    /// case:refused].
    pub(super) fn sys_new_owner_id(&mut self) -> Answer {
        const LAST: u16 = 15;
        if self.events.small.owners + 3 > LAST {
            return fatal("SystemMgr.c", 3658, "No More Owner IDs");
        }
        self.events.small.owners += 1;
        self.answer_number(i32::from(self.events.small.owners) + 2)
    }

    /// `Boolean SysHandleEvent(EventPtr eventP)`.
    pub(super) fn sys_handle_event(&mut self) -> Answer {
        let event = self.arg32(0)?;
        let (x, y) = self.pen_start();
        let on_silkscreen = y >= SILKSCREEN;
        let writes = y >= WRITING_TOP && (WRITING_LEFT..WRITING_RIGHT).contains(&x);
        let handled = match self.read16(event)? {
            // In the writing area, the pen followed here till it is lifted,
            // the insertion point not turning meanwhile (memoshift,
            // traced), and what it drew read then.
            PEN_DOWN if writes => {
                if self.events.stroke.is_some() {
                    self.stroke_waited_out();
                } else {
                    self.events.graffiti.tapping = true;
                    self.pen_followed_out();
                }
                true
            }
            // Turned off by `EvtEnableGraffiti`, neither a stroke nor a tap
            // is read or handled [measured: case:penpoints].
            PEN_UP if writes && self.events.graffiti.reading == super::events::Reading::Off => {
                self.events.stroke = None;
                self.events.graffiti.tapping = false;
                false
            }
            // A stroke in the writing area: the key it makes queued
            // [measured: case:graffiti, the reference's GrfProcessStroke
            // from here]. One begun on a keyboard button is Graffiti's, as
            // any [measured: case:memoshift, its N begun at 40,208]; only a
            // tap is the button's.
            PEN_UP if writes && self.events.stroke.is_some() => {
                self.traced_stroke();
                if let Some((points, ms)) = self.events.stroke.take() {
                    self.graffiti_stroke(&points, ms)?;
                }
                true
            }
            // A tap in the writing area: the punctuation shift, or with it
            // on, a period, its key after the pen's lifting [measured:
            // case:punctuation].
            PEN_UP if self.events.graffiti.tapping => {
                self.events.graffiti.tapping = false;
                self.graffiti_tap(x, y)?;
                true
            }
            // On the silkscreen's buttons, the pen followed here too till it
            // is lifted: Piloworm's worm waits meanwhile [measured:
            // case:corpus/pilowormkeys, traced]; and where the program is
            // late to it, till a tap made since is lifted, as the pen is
            // asked for as it is now [read out: Palm III ROM 3.0 +$16A2C;
            // measured: case:latesilk, case:corpus/sigmakeys, traced]. One
            // lifted already is looked for once, to the tick's end (Pac's
            // menu, traced).
            PEN_DOWN => {
                if on_silkscreen && self.take_stroke().is_none() && !self.pen_followed_out() {
                    self.looked_late()?;
                }
                on_silkscreen
            }
            //
            // The button's only where it is lifted on the same one too, its
            // `penUpEvent` telling both points [read out: +$16AB4; measured:
            // case:corpus/heldbelow].
            PEN_UP if on_silkscreen => {
                let end = (self.read16(event + 12)? as i16, self.read16(event + 14)? as i16);
                let button = BUTTONS.iter().find(|([left, top, width, height], _)| {
                    [(x, y), end]
                        .iter()
                        .all(|(x, y)| (*left..left + width).contains(x) && (*top..top + height).contains(y))
                });
                if let Some(&(_, key)) = button {
                    // 5,000 to find it and queue its key (two programs,
                    // 20 taps, traced).
                    self.cpu.cycles += 5_000;
                    self.enqueue_key(key);
                }
                true
            }
            KEY_DOWN => {
                let (key, modifiers) = (self.read16(event + 8)?, self.read16(event + 12)?);
                // The Calculator's button as Applications': the program
                // running asked to stop [measured: case:launcher, the
                // Launcher stopped], and the button's run after it.
                // The Applications' key is the Launcher's own while it
                // runs: it shows the next category [measured:
                // case:launcherprefs#next].
                let launch = modifiers & COMMAND != 0
                    && (key == LAUNCH && !self.launcher_runs() || key == CALCULATOR && !self.calculator_runs());
                if launch {
                    self.system_switch(if key == LAUNCH { LAUNCHER_CHOICE } else { CALCULATOR_CHOICE }, 0)?;
                }
                let hard = key.wrapping_sub(super::events::HARD_KEYS);
                if key == super::alarms::ALARM_KEY && modifiers & COMMAND != 0 {
                    self.alarms_shown()?;
                    true
                } else if key == LOW_BATTERY && modifiers & COMMAND != 0 {
                    // The battery looked at: taken, whoever queued it [read
                    // out: Palm III ROM 3.0 +$6EDC; measured:
                    // case:corpus/alcalckeys2, case:lowbattery].
                    self.sys_battery_dialog()?;
                    true
                } else if key == FIND && modifiers & COMMAND != 0 {
                    self.find(0)?;
                    true
                } else if hard < 4 && modifiers & COMMAND != 0 {
                    self.hard_button(hard as u8)?
                } else if let Some(kind) = super::forms::keyboard_opens(key)
                    && modifiers & COMMAND != 0
                {
                    // With a menu showing, nothing: the menu left open
                    // [measured: case:menuback#abc].
                    if !self.menu_showing()? {
                        self.keyboard(kind)?;
                    }
                    true
                } else {
                    launch || self.system_key(event, key, modifiers)?
                }
            }
            _ => false,
        };
        self.cpu.registers.d[0] = u32::from(handled);
        Ok(())
    }
}

impl Engine {
    /// `Err GrfProcessStroke(PointType *startPtP, PointType *endPtP, Boolean
    /// upShift)`: the stroke whose `penUpEvent` was just given, over the
    /// display, read as one in the letters' half, wherever it is, or as a
    /// tap there; or, asked for, the upper shift's own stroke in its
    /// place. Nought [read out: Palm III ROM 3.0 +$1F29C; measured:
    /// case:processstroke]. One begun below the display is numbers to the
    /// right of the middle: not measured.
    pub(super) fn grf_process_stroke(&mut self) -> Answer {
        /// Where the letters' half is written in, clear of its buttons.
        const IN_LETTERS: (i16, i16) = (60, 190);
        let shift = self.byte(self.cpu.registers.sp() + 8)? & 1 != 0;
        let traced = self.traced_stroke().filter(|(points, _)| points[0].1 < 160);
        let Some((mut points, ms)) = traced else {
            return fault("GrfProcessStroke of no stroke, or one in the writing area: not measured");
        };
        if shift {
            let (x, y) = IN_LETTERS;
            self.stroke_read(&[(x, y), (x, y - 25)], super::graffiti::QUICKEST_MEASURED)?;
            return self.nought();
        }
        let (left, top) = points[0];
        for (x, y) in &mut points {
            *x += IN_LETTERS.0 - left;
            *y += IN_LETTERS.1 - top;
        }
        if points.len() == 1 {
            self.graffiti_tap(IN_LETTERS.0, IN_LETTERS.1)?;
        } else {
            self.stroke_read(&points, ms)?;
        }
        self.nought()
    }

    /// A stroke in the writing area, as `SysHandleEvent` takes it: the key
    /// it makes queued, or the shift it changes.
    pub(super) fn graffiti_stroke(&mut self, points: &[(i16, i16)], ms: u32) -> Answer {
        if let Some(key) = stroke_key(points) {
            self.events.graffiti.system_points();
            self.enqueue_key([key, 0, COMMAND]);
            return Ok(());
        }
        self.stroke_read(points, ms)
    }

    /// A stroke read as Graffiti, wherever it goes.
    fn stroke_read(&mut self, points: &[(i16, i16)], ms: u32) -> Answer {
        self.stroke_taken(points, ms)?;
        self.half_written(points.first().is_some_and(|&(x, _)| super::graffiti::NUMBERS.contains(&x)))
    }

    /// The half a stroke was written in: where not the last one's, the
    /// state's indicator drawn again, though nothing of it changed, so an
    /// arrow or a dot left there goes [read out: +$1F440 to +$1F4C8,
    /// +$1F704 to +$1F71A; measured: case:halfredraw].
    fn half_written(&mut self, numbers: bool) -> Answer {
        if std::mem::replace(&mut self.events.graffiti.numbered, numbers) == numbers {
            return Ok(());
        }
        let now = if self.events.graffiti.waiting == Waiting::Extended {
            Some(EXTENDED_SHIFT)
        } else if self.events.graffiti.punctuation.is_some() {
            Some(PUNCTUATION_SHIFT)
        } else {
            Self::indicated(self.graffiti)
        };
        self.show_graffiti_state(Some(NO_SHIFT), now)
    }

    fn stroke_taken(&mut self, points: &[(i16, i16)], ms: u32) -> Answer {
        self.events.graffiti.system_points();
        self.cpu.cycles += super::graffiti::recognition_clocks(points, ms)?;
        let numbers = points.first().is_some_and(|&(x, _)| super::graffiti::NUMBERS.contains(&x));
        // After a P under the punctuation shift, a stroke in its half
        // makes nothing, and ends what the P left, but a caret, which
        // leaves it [measured: case:graffitiswallow, a line;
        // case:graffitiswallow2, a caret, an R, an N and a P; the others
        // taken to be as these]. In the other half, its own [measured:
        // case:graffitiswallow2, a 1].
        if let Some(half) = self.events.graffiti.swallows.take()
            && half == numbers
        {
            if super::graffiti::is_caret(points, ms)? {
                self.events.graffiti.swallows = Some(half);
            }
            return Ok(());
        }
        if let Some(half) = self.events.graffiti.punctuation.take() {
            // After a tap, the punctuation shift, a stroke in the tap's
            // half is a mark [measured: case:punctuation; case:graffitihalves,
            // the numbers' half's ' ( and -]. In the other half, its letter
            // or number: the punctuation shift goes [measured:
            // case:graffitimiddle, a 1 and no period after;
            // case:graffitihalves#soon, an n].
            self.show_graffiti_state(Some(PUNCTUATION_SHIFT), self.locked_mark())?;
            if numbers == half {
                if super::graffiti::is_p(points, ms)? {
                    self.events.graffiti.swallows = Some(half);
                }
                if let Some(character) = super::graffiti::punctuation(points, ms)? {
                    self.graffiti_enqueue([character, 0, 0])?;
                }
                return Ok(());
            }
        }
        let was_extended = self.events.graffiti.waiting == Waiting::Extended;
        let mut extended = was_extended;
        let recognized = super::graffiti::recognize(points, ms, &mut extended)?;
        self.events.graffiti.waiting = if extended {
            Waiting::Extended
        } else {
            Waiting::Nothing
        };
        // The extended shift shown, the upper shift gone for it, till the
        // next stroke, a second of its own ending it [measured:
        // case:extendedshift#extended, #extended c, #twice].
        if extended {
            let was = Self::indicated(self.graffiti);
            self.graffiti[2] = false;
            self.show_graffiti_state(was, Some(EXTENDED_SHIFT))?;
        } else if was_extended {
            self.show_graffiti_state(None, self.locked_mark())?;
        }
        // In the letters' half a backspace under the upper shift lets go of
        // it, and makes no key; in the numbers' half, or under caps lock,
        // its key [measured: case:shiftbackspace, its trace].
        if recognized == Some(0x08) && !numbers && self.graffiti[2] {
            return self.shift_used();
        }
        if let Some(character) = recognized {
            self.graffiti_key(character)?;
        }
        Ok(())
    }

    /// A key Graffiti makes, queued; after the shortcut stroke, a letter of
    /// a shortcut's name: one that begins a name still, as it is; one that
    /// begins none, as it is, then a backspace for each of the name's
    /// letters and the shortcut stroke's character; one that ends a name,
    /// as it is, the backspaces, then the name's expansion. The shift, the
    /// punctuation shift and the extended shift make a name's letters as
    /// they make keys [measured: case:graffitiswap2, a 1, two backspaces;
    /// case:graffitiplain2, an m then an a, three; case:graffitishortcut,
    /// lu, br, me and ds, and an M; case:graffitishortcut2, a ?, an x, a
    /// space, and a period then an m]. A key with a modifier, and a name
    /// that ends one and begins another, are not measured.
    fn graffiti_enqueue(&mut self, key: [u16; 3]) -> Answer {
        // A key made clears the shift's mark of being set by itself
        // [measured: case:memoautoshift, Memo Pad's new memo's i, then a
        // line up the shift; case:memoshift, a period, then two lines up
        // caps lock].
        self.graffiti_auto = false;
        let Some(mut name) = self.events.graffiti.shortcut.take() else {
            self.enqueue_key(key);
            if key == [super::graffiti::SHORTCUT, 0, 0] {
                self.events.graffiti.shortcut = Some(Vec::new());
            }
            return Ok(());
        };
        // The shortcut stroke again, a shortcut begun again, the letters
        // before it left; the command stroke, a backspace for each letter
        // and the stroke, then its key [read out: Palm III ROM 3.0 +$1F67C,
        // +$1F914; measured: case:graffitishifts, each just after the
        // stroke; case:dotshortcuts, after a letter].
        if key == [super::graffiti::SHORTCUT, 0, 0] {
            self.events.graffiti.shortcut = Some(Vec::new());
            self.enqueue_key(key);
            return Ok(());
        }
        if key == [COMMAND_KEY, 0, 0] {
            self.shortcut_taken_back(name.len());
            self.enqueue_key(key);
            return Ok(());
        }
        // A backspace takes the name's last letter off it, or, with none,
        // ends the shortcut [read out: +$1FC98; measured:
        // case:shortcutbackspace].
        if key == [0x08, 0, 0] {
            self.enqueue_key(key);
            self.events.graffiti.shortcut = name.pop().map(|_| name);
            return Ok(());
        }
        // The next field's key and the field before's, or another that is
        // no character, not of the name, which goes on [read out: +$1F836;
        // measured: case:shortcutfields].
        let Some(byte) = u8::try_from(key[0]).ok().filter(|_| key[1..] == [0, 0]) else {
            self.enqueue_key(key);
            self.events.graffiti.shortcut = Some(name);
            return Ok(());
        };
        name.push(byte);
        self.enqueue_key(key);
        let macros = self.macros()?;
        let whole = macros.iter().find(|(found, _)| *found == name);
        let longer = macros
            .iter()
            .any(|(found, _)| found.len() > name.len() && found.starts_with(&name));
        // One whose name begins another's is it [read out: +$25976;
        // measured: case:dotshortcuts, dt before dts].
        if longer && whole.is_none() {
            self.events.graffiti.shortcut = Some(name);
            return Ok(());
        }
        let expansion = whole.map(|(_, expansion)| expansion.clone());
        self.shortcut_taken_back(name.len());
        if let Some(expansion) = expansion {
            self.expand_shortcut(&expansion)?;
        }
        Ok(())
    }

    /// A shortcut's stroke and its letters so far taken back, a backspace
    /// each.
    fn shortcut_taken_back(&mut self, letters: usize) {
        for _ in 0..=letters {
            self.enqueue_key([0x08, 0, 0]);
        }
    }

    /// The date, the time, or both a space apart, now, in the formats the
    /// preferences choose.
    pub(super) fn date_time_stamp(&self, date: bool, time: bool) -> Result<String, Stop> {
        let seconds = self.seconds_now();
        let prefs = self.system_preferences();
        let mut parts = Vec::new();
        if date {
            let (year, month, day) = super::time::date_of(i64::from(seconds / 86_400));
            let text = super::time::date_text(month as u8, day as u8, year as u16, prefs[3]);
            let Some(text) = text else {
                return fault(format!("the date stamp in format {}: not measured", prefs[3]));
            };
            parts.push(text);
        }
        if time {
            let (hours, minutes) = ((seconds / 3600 % 24) as u8, (seconds / 60 % 60) as u8);
            let Some(text) = super::time::time_text(hours, minutes, prefs[6]) else {
                return fault(format!("the time stamp in format {}: not measured", prefs[6]));
            };
            parts.push(text);
        }
        Ok(parts.join(" "))
    }

    /// A shortcut's expansion, typed: @DS, the date in the short
    /// format the preferences choose [measured: case:graffitishortcut, ds's
    /// 1/1/98]; @TS, the time in theirs, and @DTS, the date, a space and the
    /// time [measured: case:graffitishortcut3, 2:02 am]; any other but one
    /// its characters [measured: case:graffitishortcut, lu, br and me]. A
    /// 1 in it, and what is after it is a key: its character, its code and
    /// its modifiers, of four digits in hexadecimal each, the modifiers'
    /// as many as are left (fewer before them, or a 1 not the first, and
    /// the device reads what is past the expansion's end); a 2, and it and
    /// the byte after it type nothing; a 3, and the byte after it is a thing
    /// to do [read out: Palm III ROM 3.0 +$1F81C, +$1F93E; measured:
    /// case:dotshortcuts, case:macrokeys].
    fn expand_shortcut(&mut self, expansion: &[u8]) -> Answer {
        let expansion = self.stamps_put_in(expansion)?;
        let mut rest = expansion.as_slice();
        while let [byte, after @ ..] = rest {
            rest = after;
            match byte {
                1 => {
                    let digits = |from: usize, to: usize| {
                        let digits = after.get(from..to.min(after.len())).unwrap_or(&[]);
                        digits.iter().fold(0u16, |value, &digit| {
                            let less = if digit > b'9' { 55 } else { 48 };
                            (value << 4).wrapping_add(u16::from(digit).wrapping_sub(less))
                        })
                    };
                    self.enqueue_key([digits(0, 4), digits(4, 8), digits(8, after.len())]);
                    return Ok(());
                }
                2 => rest = after.get(1..).unwrap_or(&[]),
                3 => {
                    let Some((&act, after)) = after.split_first() else {
                        return fault("a shortcut's act with none after it");
                    };
                    rest = after;
                    self.shortcut_act(act)?;
                }
                &byte => self.enqueue_key([u16::from(byte), 0, 0]),
            }
        }
        Ok(())
    }

    fn typed_out(&mut self, text: &str) {
        for byte in text.bytes() {
            self.enqueue_key([u16::from(byte), 0, 0]);
        }
    }

    /// What a shortcut does that types no text of its own, the `.3` to `.7`
    /// the ROM has: 2, the device turned off by itself no more, "[No
    /// Auto-Off]" typed; 3, the user's name and number shown for two
    /// seconds; 4, them forgotten, the Unsaved Preferences' `psys` 4; 5,
    /// the ROM's date typed, the System's database's; 6, the battery's kind
    /// turned from alkaline to `NiCad` or back, and typed; 1, how strokes are
    /// read, and any other, nothing [read out: Palm III ROM 3.0 +$1F98C;
    /// measured: case:dotshortcuts].
    fn shortcut_act(&mut self, act: u8) -> Answer {
        const SYS_SET_AUTO_OFF_TIME: u16 = 0xA0C0;
        const BATTERY_CHOICE: u8 = 15;
        match act {
            1 => return fault("a shortcut's act 1, how strokes are read: not measured"),
            2 => {
                self.ask(SYS_SET_AUTO_OFF_TIME, &super::streams::pushed().word(0))?;
                self.typed_out("[No Auto-Off]");
            }
            3 => return self.user_shown(),
            4 => return self.remove_app_preference(false, u32::from_be_bytes(*b"psys"), 4),
            5 => {
                let system = self.rom_databases.iter().find(|database| database.file.starts_with(b"System\0"));
                let made = system.and_then(|database| database.file.get(36..40));
                let seconds = made.map_or(0, |b| u32::from_be_bytes([b[0], b[1], b[2], b[3]]));
                let (year, month, day) = super::time::date_of(i64::from(seconds / 86_400));
                let date = super::time::date_text(month as u8, day as u8, year as u16, 0);
                let (hours, minutes) = ((seconds / 3600 % 24) as u8, (seconds / 60 % 60) as u8);
                let time = super::time::time_text(hours, minutes, 1);
                self.typed_out(&format!("{}, {}", date.unwrap_or_default(), time.unwrap_or_default()));
            }
            6 => {
                let kind = match self.choice(BATTERY_CHOICE) {
                    0 => 1,
                    1 => 0,
                    _ => return Ok(()),
                };
                self.events.small.battery.kind = kind;
                self.write_saved_system(18, &[kind])?;
                self.typed_out(if kind == 1 { "NiCad" } else { "Alkaline" });
            }
            _ => {}
        }
        Ok(())
    }

    /// The user's name and number, as a synchronization leaves them, drawn
    /// over the display for two seconds.
    fn user_shown(&mut self) -> Answer {
        const SYS_TASK_DELAY: u16 = 0xA0A0;
        const BOLD: u8 = 1;
        const LEFT: i32 = 30;
        const TOP: i32 = 50;
        let user = self.app_preference(false, u32::from_be_bytes(*b"psys"), 4)?;
        let line = Self::measured(BOLD, b"")?.1;
        let bounds = [0, TOP, 160, line * 2];
        let saved = self.save_bits(bounds)?;
        self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
        let user = user.filter(|user| user.len() > 42);
        let name = user.as_ref().filter(|user| user[42] != 0).map(|user| {
            let length = usize::from(user[38]).saturating_sub(1);
            user[42..].iter().copied().take(length).collect::<Vec<u8>>()
        });
        self.draw_text(BOLD, name.as_deref().unwrap_or(b"no name available"), (LEFT, TOP), Ink::Paint)?;
        if let Some(user) = user {
            let number = i32::from_be_bytes([user[2], user[3], user[4], user[5]]).to_string();
            self.draw_text(BOLD, number.as_bytes(), (LEFT, TOP + line), Ink::Paint)?;
        }
        self.ask(SYS_TASK_DELAY, &super::streams::pushed().long(200))?;
        self.restore_bits(saved, (0, TOP))
    }

    /// A tap in the writing area, as `SysHandleEvent` takes it when the pen
    /// is lifted.
    pub(super) fn graffiti_tap(&mut self, x: i16, y: i16) -> Answer {
        // On a keyboard button, its key, the punctuation shift staying
        // where no keyboard opens [measured: case:shiftstays].
        if let Some(key) = keyboard_button(x, y) {
            // In a shortcut, its key as ever, the shortcut going on, the
            // key not of its name [measured: case:graffitishortcut4, "abc"
            // after the stroke; case:graffitishortcut5, "123" after l; lu
            // after each Lunch, three backspaces].
            self.enqueue_key([key, 0, COMMAND]);
            return Ok(());
        }
        if self.events.graffiti.swallows.take() == Some(super::graffiti::NUMBERS.contains(&x)) {
            // After a P under the punctuation shift, a tap in its half
            // makes nothing; in the other, the shift as ever [measured:
            // case:graffitiswallow].
        } else if self.events.graffiti.waiting == Waiting::Extended && !super::graffiti::NUMBERS.contains(&x) {
            // Under the extended shift, a bullet, and the shift gone
            // [measured: case:extendedshift#extended tapped].
            self.events.graffiti.waiting = Waiting::Nothing;
            self.show_graffiti_state(None, self.locked_mark())?;
            self.graffiti_enqueue([BULLET, 0, 0])?;
        } else if self.events.graffiti.punctuation == Some(super::graffiti::NUMBERS.contains(&x)) {
            self.events.graffiti.punctuation = None;
            self.show_graffiti_state(Some(PUNCTUATION_SHIFT), self.locked_mark())?;
            self.graffiti_enqueue([super::graffiti::PERIOD, 0, 0])?;
        } else {
            // Under the upper shift, the shift goes, and the dot
            // shows in its arrow's place [measured: case:memoshift2,
            // the letter after the period small]. After a tap in the other
            // half, the shift begun again, in this one [measured:
            // case:extendedshift#numbers].
            let was = if self.events.graffiti.punctuation.is_some() {
                Some(PUNCTUATION_SHIFT)
            } else if self.graffiti[2] {
                Some(UPPER_SHIFT)
            } else {
                self.locked_mark()
            };
            self.graffiti[2] = false;
            // The shift no longer one set by itself: a field left keeps
            // the dot [measured: case:shiftstays#list].
            self.graffiti_auto = false;
            // The extended shift gone, a tap among the numbers the
            // punctuation shift as ever [measured: case:extendedhalves].
            self.events.graffiti.waiting = Waiting::Nothing;
            self.events.graffiti.punctuation = Some(super::graffiti::NUMBERS.contains(&x));
            self.show_graffiti_state(was, Some(PUNCTUATION_SHIFT))?;
        }
        self.half_written(super::graffiti::NUMBERS.contains(&x))
    }

    /// Whether the Launcher runs.
    fn launcher_runs(&self) -> bool {
        self.header.creator.0 == *b"lnch"
    }

    /// Whether the program the Calculator's button launches, choice 24,
    /// runs: its key is then the program's, as a hard button's is [read
    /// out: +$6E60, +$6F56; measured: case:calctwice].
    fn calculator_runs(&self) -> bool {
        self.choice(CALCULATOR_CHOICE) == u32::from_be_bytes(self.header.creator.0)
    }

    /// Whether the pen on the silkscreen's Applications or Calculator
    /// button ends the dialog waiting, the program asked to stop, or not,
    /// the button's program running; none on neither.
    pub(super) fn button_leaves(&self, x: i16, y: i16) -> Option<bool> {
        if on_applications(x, y) {
            Some(!self.launcher_runs())
        } else if on_calculator(x, y) {
            Some(!self.calculator_runs())
        } else {
            None
        }
    }

    /// A key `SysHandleEvent` takes besides the silkscreen's, the hard
    /// buttons' and the keyboard's: with the command modifier, a stroke
    /// up the display, the preference's key queued; Graffiti Help; the
    /// backlight, which there is none of; the device turned off, by itself
    /// or its button; it locked, Security run with command 16; and a
    /// `HotSync` button's program, with commands of theirs. With a
    /// notification's modifier, the application of the creator the
    /// character and code make, launched on the spot with the event; with
    /// a library's, that library's own [read out: Palm III ROM 3.0 +$6B2A
    /// to +$707E; measured: case:syskeys].
    fn system_key(&mut self, event: u32, key: u16, modifiers: u16) -> Result<bool, Stop> {
        const NOTIFIED: u16 = 0x0200;
        const LIBRARY: u16 = 0x0400;
        const NOTIFY: u16 = 25;
        const LOCK: u16 = 16;
        const SYS_SLEEP: u16 = 0xA0B2;
        if modifiers & NOTIFIED != 0 {
            let creator = self.read32(event + 8)?;
            if let Some(id) = self.application(creator) {
                self.launch_now(id, NOTIFY, event)?;
            }
            return Ok(true);
        }
        if modifiers & LIBRARY != 0 {
            // The Exchange Manager's, over the IR library: the shortcuts
            // .t, .i and .s, its tests, nothing of which is seen.
            return Ok(true);
        }
        if modifiers & COMMAND == 0 {
            return Ok(false);
        }
        match key {
            RONAMATIC => {
                let key = self.choice(RONAMATIC_CHOICE) as u16;
                self.enqueue_key([key, 0, COMMAND]);
            }
            0x010F => self.graffiti_help(0xFF)?,
            0x0113 => {}
            0x0114 | 0x0208 => {
                self.ask(SYS_SLEEP, &super::streams::pushed().word(0))?;
            }
            0x0112 => {
                if let Some(id) = self.application(u32::from_be_bytes(*b"secr")) {
                    self.switched_to((id, LOCK, 0))?;
                }
            }
            0x0209 | 0x020A => {
                let (choice, command) = if key == 0x0209 { (25, 9) } else { (28, 17) };
                let creator = self.choice(choice);
                if creator == u32::from_be_bytes(self.header.creator.0) {
                    return Ok(false);
                }
                // The command `HotSync`'s alone.
                let theirs = creator == u32::from_be_bytes(*b"sync") || self.application(creator).is_none();
                self.system_switch(choice, if theirs { command } else { 0 })?;
            }
            _ => return Ok(false),
        }
        Ok(true)
    }

    /// Such a key with a dialog up, but for those that end it: whether it
    /// was one [measured: case:dialogup].
    pub(super) fn dialog_system_key(&mut self, key: u16) -> Result<bool, Stop> {
        Ok(matches!(key, RONAMATIC | 0x010F | 0x0113) && self.system_key(0, key, COMMAND)?)
    }

    /// The application of a creator: the one installed, or the ROM's.
    fn application(&self, creator: u32) -> Option<u32> {
        let own = &self.own.0;
        if self.installed && own.kind.0 == *b"appl" && own.creator.0 == creator.to_be_bytes() {
            return Some(super::launched::SELF);
        }
        let kind = [*b"appl", creator.to_be_bytes()].concat();
        let found = self.rom_databases.iter().find(|database| database.file.get(60..68) == Some(&kind));
        found.map(|database| database.id)
    }

    /// A hard button's key, as it goes down and as it is let go: the
    /// program asked to stop, unless the button's preference (choices 20
    /// to 23) names the one running, whose the key is [measured:
    /// case:buttonpress, its own, the Date Book's and a creator no program
    /// has]. The preference's program is run after it.
    pub(super) fn hard_button(&mut self, hard: u8) -> Result<bool, Stop> {
        if self.own_button(super::events::HARD_KEYS + u16::from(hard)) {
            return Ok(false);
        }
        self.system_switch(20 + hard, 0)?;
        Ok(true)
    }

    /// Whether a key is a hard button's whose preference names the program
    /// running.
    pub(super) fn own_button(&self, key: u16) -> bool {
        let hard = key.wrapping_sub(super::events::HARD_KEYS);
        hard < 4 && self.choice(20 + hard as u8) == u32::from_be_bytes(self.header.creator.0)
    }

    /// Applications or the Calculator's button, tapped with a dialog up:
    /// the program asked to stop, and the button's run after it.
    pub(super) fn left_by_button(&mut self, x: i16, y: i16) -> Answer {
        self.system_switch(if on_applications(x, y) { LAUNCHER_CHOICE } else { CALCULATOR_CHOICE }, 0)
    }

    /// The system switching programs itself, to the application a
    /// preference names by its creator [measured:
    /// case:corpus/buttonsround]; where no application has it, the
    /// button's own of the ROM's, and else Preferences [read out: Palm III
    /// ROM 3.0 +$6F62 to +$7076].
    fn system_switch(&mut self, choice: u8, command: u16) -> Answer {
        // The choice read and its program looked for among the databases,
        // before `SysUIAppSwitch`: those a program has made, 25,200 each (50
        // of as many programs, traced, each within 1,700; three of them
        // with one or two made).
        self.cpu.cycles += 786_700 + 25_200 * self.made_databases() as u64;
        let own = match choice {
            20 => b"date",
            21 => b"addr",
            22 => b"todo",
            23 => b"memo",
            CALCULATOR_CHOICE => b"calc",
            LAUNCHER_CHOICE => b"lnch",
            _ => b"sync",
        };
        let named = self.application(self.choice(choice)).or_else(|| self.application(u32::from_be_bytes(*own)));
        let to = named.map(|id| (id, command, 0));
        match to.or_else(|| Some((self.application(u32::from_be_bytes(*b"pref"))?, 0, 0))) {
            Some(to) => self.switched_to(to),
            None => self.enqueue_app_stop(),
        }
    }

    /// `SysUIAppSwitch` as the system calls it, a program's patch of it
    /// called in its place, as Kids Pilot's is [measured:
    /// case:corpus/kidspiloagain]. A probe's end is its recording's.
    pub(super) fn switched_to(&mut self, (id, command, block): super::Switch) -> Answer {
        if let Some(patch) = self.patched(super::SYS_UI_APP_SWITCH)? {
            let arguments = super::streams::pushed().word(0).long(id).word(command).long(block);
            return self.call_now(patch, &arguments.0).map(|_| ());
        }
        if self.installed {
            self.switch_named((id, command, block))?;
        }
        self.enqueue_app_stop()
    }

    /// The program to be run next, the block of one named before it freed.
    fn switch_named(&mut self, to: super::Switch) -> Answer {
        if let Some((_, _, block)) = self.switching.replace(to)
            && block != 0
        {
            self.free(block, "a launch's block")?;
        }
        Ok(())
    }

    /// What the state indicator shows once a shift of one stroke is used:
    /// caps lock's arrow again, where it is on, or nothing [measured:
    /// case:capsshifts].
    fn locked_mark(&self) -> Option<u8> {
        self.graffiti[0].then_some(CAPS_LOCK)
    }

    /// A Graffiti stroke's character: the shift stroke turns the shift
    /// on, then caps lock, then neither, and makes no key; a letter under
    /// the shift is a capital, and the shift goes off; under caps lock,
    /// every letter is [measured: case:capitals].
    fn graffiti_key(&mut self, character: u16) -> Answer {
        let [caps_lock, _, shift] = self.graffiti;
        // The shift stroke where the shift was set by `GrfSetState`, or
        // the mark of it is left: the mark gone, the shift and caps lock
        // as they were [measured: case:grfstate, the upper shift kept;
        // case:grfstate2, nothing and caps lock kept; case:memoshift3,
        // Memo Pad's new memo, its first line up doing nothing].
        if character == super::graffiti::SHIFT && self.graffiti_auto {
            self.graffiti_auto = false;
            return Ok(());
        }
        if character == super::graffiti::SHIFT {
            if caps_lock {
                self.graffiti[0] = false;
                self.show_graffiti_state(Some(CAPS_LOCK), None)?;
            } else if shift {
                self.graffiti[2] = false;
                self.graffiti[0] = true;
                self.show_graffiti_state(Some(UPPER_SHIFT), Some(CAPS_LOCK))?;
            } else {
                self.set_upper_shift(true)?;
                self.graffiti_auto = false;
            }
            return Ok(());
        }
        // The command stroke: the command character, with no modifier,
        // and the upper shift let go of [measured:
        // case:graffiticommand#command, #command2, its trace:
        // `EvtEnqueueKey` of 0x106, `GsiSetShiftState` of 0 after the new
        // memo's shift; case:graffitishifts, its modifiers none]; caps
        // lock stays [measured: case:capsshifts].
        if character == super::graffiti::COMMAND {
            if shift {
                self.shift_used()?;
            }
            self.graffiti_enqueue([COMMAND_KEY, 0, 0])?;
            return Ok(());
        }
        // A stroke that makes nothing, and a virtual key, the next
        // field's, with the command key's modifier [measured:
        // case:graffitiswap1 to case:graffitiswap4], caps lock kept
        // [measured: case:capsshifts].
        // A stroke making nothing lets the upper shift go, caps lock kept
        // [measured: case:graffitishifts, an a after, and an A].
        if character == super::graffiti::NOTHING {
            if shift {
                self.shift_used()?;
            }
            return Ok(());
        }
        if character >= 0x100 {
            // The upper shift goes with it [measured: case:shiftfield].
            // The field before's with none [measured: case:shortcutfields].
            let modifiers = if character == 0x010C { 0 } else { COMMAND };
            self.graffiti_enqueue([character, 0, modifiers])?;
            if shift {
                self.shift_used()?;
            }
            return Ok(());
        }
        // The c with a cedilla as any letter [measured: case:cedilla].
        let letter = (u16::from(b'a')..=u16::from(b'z')).contains(&character) || character == 0xE7;
        let mut key = character;
        if letter && (caps_lock || shift) {
            key = character - 0x20;
            if shift {
                self.shift_used()?;
            }
        } else if shift {
            // Not a letter: as it is, and the shift goes [measured:
            // case:memoshift2, a 7].
            self.shift_used()?;
        }

        self.graffiti_enqueue([key, 0, 0])
    }

    /// `UInt16 Crc16CalcBlock(const void *bufP, UInt16 count, UInt16 crc)`:
    /// CRC-CCITT, its polynomial 0x1021, the high bit first, from the seed
    /// given [measured: case:traps36, "123456789" 0x31C3 from nought].
    pub(super) fn crc16_calc_block(&mut self) -> Answer {
        let (at, count) = (self.arg32(0)?, self.arg16(4)?);
        let mut crc = self.arg16(6)?;
        for index in 0..u32::from(count) {
            crc = crc16(crc, &[self.byte(at + index)?]);
        }
        self.cpu.registers.d[0] = u32::from(crc);
        Ok(())
    }

    /// `MemPtr *ErrExceptionList(void)`: where the head of the list of
    /// `ErrTry`'s handlers is kept, the same each time, nil first
    /// [measured: case:traps36].
    pub(super) fn err_exception_list(&mut self) -> Answer {
        if self.exceptions == 0 {
            self.exceptions = self.chunk(4)?;
            self.write32(self.exceptions, 0)?;
        }
        self.cpu.registers.a[0] = self.exceptions;
        Ok(())
    }

    /// `Int16 ErrSetJump(ErrJumpBuf buf)`: D3 to D7, where it returns to,
    /// A2 to A6, and the stack pointer as the trap has it, its argument on
    /// it, kept in the buffer's twelve longs; nought answered [measured:
    /// case:errjump].
    pub(super) fn err_set_jump(&mut self) -> Answer {
        let buffer = self.arg32(0)?;
        let r = &self.cpu.registers;
        let longs = [r.d[3], r.d[4], r.d[5], r.d[6], r.d[7], r.pc, r.a[2], r.a[3], r.a[4], r.a[5], r.a[6], r.sp()];
        for (index, long) in (0u32..).zip(longs) {
            self.write32(buffer + index * 4, long)?;
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `void ErrLongJump(ErrJumpBuf buf, Int16 result)`: the registers
    /// `ErrSetJump` kept put back, and it returns again, answering the
    /// result [measured: case:errjump, by `ErrThrow`], out of code the
    /// system called back too [measured: case:errjumpout]; of nought, 1
    /// [read out: Palm III ROM 3.0 +$13EE6; measured: case:unrun3].
    pub(super) fn err_long_jump(&mut self) -> Answer {
        let (buffer, result) = (self.arg32(0)?, self.arg16(4)?);
        self.long_jump(buffer, if result == 0 { 1 } else { result })
    }

    fn long_jump(&mut self, buffer: u32, result: u16) -> Answer {
        let mut longs = [0u32; 12];
        for (index, long) in (0u32..).zip(longs.iter_mut()) {
            *long = self.read32(buffer + index * 4)?;
        }
        let target = longs[11];
        // Out of code the system called, its routines that called it are
        // left where they were, as their stack is.
        let mut nested = false;
        let mut at = self.cpu.registers.sp();
        while at < target {
            match self.read32(at)? {
                super::NESTED => nested = true,
                super::CALLED_BACK => {
                    if matches!(self.forms.waiting.pop(), None | Some(super::forms::Waiting::Launched { .. })) {
                        return fault("ErrLongJump out of a program launched: not measured");
                    }
                }
                _ => {}
            }
            at += 2;
        }
        let r = &mut self.cpu.registers;
        [r.d[3], r.d[4], r.d[5], r.d[6], r.d[7]] = [longs[0], longs[1], longs[2], longs[3], longs[4]];
        [r.a[2], r.a[3], r.a[4], r.a[5], r.a[6]] = [longs[6], longs[7], longs[8], longs[9], longs[10]];
        r.pc = longs[5];
        r.set_sp(target);
        r.d[0] = u32::from(result);
        if nested { Err(Stop::Jumped) } else { Ok(()) }
    }

    /// `void ErrThrow(Int32 err)`: the latest `ErrTry` taken off the list
    /// `ErrExceptionList` keeps, its error set, and jumped back to, where
    /// `ErrCatch` has the error [measured: case:errjump]. Thrown with no
    /// `ErrTry`, the device's error [read out: Palm III ROM 3.0 +$13F54]; the value its `ErrSetJump` answers, not
    /// nought, not measured either.
    pub(super) fn err_throw(&mut self) -> Answer {
        let error = self.arg32(0)?;
        let head = if self.exceptions == 0 { 0 } else { self.read32(self.exceptions)? };
        if head == 0 {
            return fatal("ErrorMgr.c", 182, "ErrThrow called without a pending ErrTry");
        }
        let next = self.read32(head)?;
        self.write32(self.exceptions, next)?;
        // `ErrExceptionType`: the next, the jump buffer's twelve longs,
        // the error.
        self.write32(head + 52, error)?;
        self.long_jump(head + 4, 1)
    }

    /// `Err GrfSetState(Boolean capsLock, Boolean numLock, Boolean
    /// upperShift)`: caps lock and the shift as given, the upper shift
    /// marked as set by itself, and the mark kept where it is not set
    /// [measured: case:grfstate, case:grfstate2, as `GrfGetState` reads
    /// them]. Memo Pad sets the shift for a new memo; the reference's
    /// screen shows nothing of it after keys [measured:
    /// case:memoedit#launch]. Nought always [read out: +$1FED4; measured:
    /// case:numlock].
    pub(super) fn grf_set_state(&mut self) -> Answer {
        let sp = self.cpu.registers.sp();
        let state = [self.byte(sp)?, self.byte(sp + 2)?, self.byte(sp + 4)?];
        self.graffiti_state_set(state.map(|flag| flag != 0))?;
        self.nought()
    }

    /// Caps lock, num lock and the upper shift set, as `GrfSetState` sets
    /// them: num lock puts caps lock off, the shift with it both, and num
    /// lock is not shown [measured: case:numlock].
    pub(super) fn graffiti_state_set(&mut self, state: [bool; 3]) -> Answer {
        let state = match state {
            [_, true, shift] => [false, !shift, shift],
            state => state,
        };
        self.events.graffiti.swallows = None;
        // The punctuation shift goes, and its dot [measured:
        // case:writingedge, `GrfGetState` after].
        let dotted = self.events.graffiti.punctuation.take().is_some();
        let was = if dotted { Some(PUNCTUATION_SHIFT) } else { Self::indicated(self.graffiti) };
        self.graffiti = state;
        if self.graffiti[2] {
            self.graffiti_auto = true;
        }
        let now = Self::indicated(self.graffiti);
        // Out of the numbers' half too [read out: +$1FE5A].
        let numbered = std::mem::take(&mut self.events.graffiti.numbered);
        let was = if numbered && was.is_none() { Some(NO_SHIFT) } else { was };
        let set = self.events.graffiti.state_set.is_some();
        if now != was || set || self.events.graffiti.extended_shown {
            self.show_graffiti_state(was, now)?;
        }
        Ok(())
    }

    /// What the state indicator shows of caps lock, num lock and the upper
    /// shift as `GrfSetState` sets them: caps lock's arrow, or the shift's,
    /// or, both set or neither, nothing [measured: case:grfdraw].
    pub(super) fn indicated([caps, _, shift]: [bool; 3]) -> Option<u8> {
        match (caps, shift) {
            (true, false) => Some(CAPS_LOCK),
            (false, true) => Some(UPPER_SHIFT),
            _ => None,
        }
    }

    /// `Err GrfGetState(Boolean *capsLockP, Boolean *numLockP, UInt16
    /// *tempShiftP, Boolean *autoShiftedP)`: caps lock, num lock, the
    /// temporary shift, 1 the punctuation, 2 the extended and 3 the
    /// upper, and whether it was set by itself [measured: case:grfstate,
    /// case:grfstate2, case:writingedge, case:capsshifts]. After a stroke
    /// among the numbers, num lock is on and caps lock off, till one among
    /// the letters puts it back [read out: Palm III ROM 3.0 +$1F46A,
    /// +$1F4AE; measured: case:capsshifts#after 23].
    pub(super) fn grf_get_state(&mut self) -> Answer {
        let [caps, num, shift] = self.graffiti;
        let numbered = self.events.graffiti.numbered;
        let (caps, num) = (caps && !numbered, num || numbered);
        let extended = self.events.graffiti.waiting == Waiting::Extended;
        self.write(self.arg32(0)?, &[u8::from(caps)])?;
        self.write(self.arg32(4)?, &[u8::from(num)])?;
        self.write16(self.arg32(8)?, match (self.events.graffiti.punctuation.is_some(), extended, shift) {
            (true, ..) => 1,
            (false, true, _) => 2,
            (false, false, true) => 3,
            (false, false, false) => 0,
        })?;
        self.write(self.arg32(12)?, &[u8::from(self.graffiti_auto)])?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// The upper shift used up by what Graffiti made, and its mark of
    /// being set by itself gone with it [measured: case:grfstate, an I
    /// under the shift `GrfSetState` set].
    fn shift_used(&mut self) -> Answer {
        self.graffiti_auto = false;
        self.set_upper_shift(false)
    }
}

impl Engine {
    /// `const PenBtnInfoType *EvtGetPenBtnList(UInt16 *numButtons)`: the
    /// table, made in memory the first time it is asked for.
    pub(super) fn evt_get_pen_btn_list(&mut self) -> Answer {
        let at = if let Some(at) = self.pen_buttons {
            at
        } else {
            let mut bytes = Vec::new();
            for (rectangle, key) in BUTTONS {
                bytes.extend(rectangle.iter().flat_map(|word| word.to_be_bytes()));
                bytes.extend(key.iter().flat_map(|word| word.to_be_bytes()));
            }
            let at = self.chunk(bytes.len() as u32)?;
            self.write(at, &bytes)?;
            self.pen_buttons = Some(at);
            at
        };
        self.write16(self.arg32(0)?, BUTTONS.len() as u16)?;
        self.cpu.registers.a[0] = at;
        Ok(())
    }
}

/// The Key Manager's globals, a chunk of the system's in the dynamic heap,
/// and where low memory keeps their address [measured: case:lowmem#globals
/// 384]: the tick after the buttons went down, nought where none is; those down;
/// the ticks they have been found up for; the last tick any went down, and
/// which [measured: case:keyglobals].
const KEY_GLOBALS_POINTER: u32 = 0x188;
const KEY_GLOBALS: u32 = 0x0001_5262;
const KEYS_DOWN: u32 = 4;
const KEYS_MASK: u32 = 5;
const KEYS_UP_FOR: u32 = 6;
const KEYS_LAST_TICK: u32 = 14;
const KEYS_LAST: u32 = 20;
const KEYS_AT_START: [u8; 22] =
    [0, 0, 0, 0, 0, 0xFF, 0, 50, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 200, 0, 0];

impl Engine {
    /// `UInt32 KeyCurrentState(void)`: the hard buttons down as it is
    /// called, a bit each, the scroll button's `up` 2 and `down` 4, the
    /// first button 8 [measured: case:corpus/gravkeys, its menu's arrow
    /// moved by `down`; case:keyglobals; read out: Palm III ROM 3.0
    /// +$1DF28, +$1DFE6 to +$1E004].
    pub(super) fn key_current_state(&mut self) -> Answer {
        self.read_pen_requests();
        let Some(state) = self.key_state() else {
            return fault("KeyCurrentState with a button but the first or the scroll button down: not measured");
        };
        self.cpu.registers.d[0] = u32::from(state);
        Ok(())
    }

    /// The hard buttons down now, a bit each; none for one not measured.
    pub(super) fn key_state(&self) -> Option<u8> {
        self.buttons_down().into_iter().try_fold(0, |state, character| {
            Self::button_bit(character).map(|bit| state | bit)
        })
    }

    /// A hard button's bit, by its key's character; none for one not
    /// measured.
    pub(super) fn button_bit(character: u16) -> Option<u8> {
        match character {
            super::events::PAGE_UP => Some(2),
            super::events::PAGE_DOWN => Some(4),
            super::events::HARD_KEYS => Some(8),
            _ => None,
        }
    }

    /// The Key Manager's globals as a program finds them, and their
    /// address in low memory: a mask, and `KeyRates`' ticks [measured:
    /// case:keyglobals#idle].
    pub(super) fn leave_key_globals(&mut self) -> Answer {
        self.write32(KEY_GLOBALS_POINTER, KEY_GLOBALS)?;
        self.write(KEY_GLOBALS, &KEYS_AT_START)
    }

    /// The Key Manager's globals kept as the buttons go down and up:
    /// `BoulderMan`, `BombRun` and `Impactor` read the buttons there, by
    /// low memory's pointer, and call nothing [measured:
    /// case:keyglobals#down, #idle after]. Written as they change alone: a
    /// program may write there too.
    pub(super) fn keep_key_globals(&mut self) -> Answer {
        let Some(state) = self.key_state().filter(|&state| state != self.keys_kept) else {
            return Ok(());
        };
        self.keys_kept = state;
        // The tick after the one it is now, those a trap has just taken
        // counted.
        let taken = self.cpu.cycles.saturating_sub(self.cycles_counted) / CYCLES_PER_TICK;
        let ticks = self.events.ticks + taken as u32 + 1;
        if state == 0 {
            self.write32(KEY_GLOBALS, 0)?;
            self.write(KEY_GLOBALS + KEYS_UP_FOR, &[5])?;
        } else {
            self.write32(KEY_GLOBALS, ticks)?;
            self.write(KEY_GLOBALS + KEYS_UP_FOR, &[0])?;
            self.write32(KEY_GLOBALS + KEYS_LAST_TICK, ticks)?;
            self.write(KEY_GLOBALS + KEYS_LAST, &[state])?;
        }
        self.write(KEY_GLOBALS + KEYS_DOWN, &[state])
    }

    /// `UInt32 KeySetMask(UInt32 keyMask)`: the mask before, all the keys
    /// after a reset, only its lowest byte kept, in the Key Manager's
    /// globals [read out: Palm III ROM 3.0 +$1DF42; measured:
    /// case:leftzoo#12]. A button masked gives no key, `KeyCurrentState` telling it all the
    /// same [measured: case:keyhard].
    pub(super) fn key_set_mask(&mut self) -> Answer {
        let mask = self.arg32(0)? as u8;
        self.cpu.registers.d[0] = u32::from(std::mem::replace(&mut self.key_mask, mask));
        self.write(KEY_GLOBALS + KEYS_MASK, &[mask])
    }
}

/// What two elements are compared by: a program's routine, or the
/// system's own for `SysCreateDataBaseList`, the second's creator less the
/// first's, its low word alone [read out: Palm III ROM 3.0 +$85A6], or
/// `StrCompare` of their names [read out: +$85DC].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Compare {
    Program(u32),
    Creators,
    Names,
}

/// The elements `SysInsertionSort` or `SysQSort` puts in order, the
/// program's comparator and what it is given besides.
struct Elements {
    base: u32,
    width: u32,
    compare: Compare,
    other: u32,
}

/// What `SysQSort` and `SysInsertionSort` take past their comparator's own
/// clocks, which are counted as it runs [measured: case:trapcost41, 13
/// sorts of 5 to 400 elements, each within one tick in a hundred]: each
/// stretch sorted by insertion, and each pivot put in its place by way of
/// a buffer, a chunk made and freed; each part a quicksort makes, its
/// products and its divisions, and the quicksort itself; asking the comparator, of a
/// quicksort's less; each step of the search for an element's place, its
/// division and its product; and an element put in there, past 16 clocks
/// a byte moved. Two exchanged take 43 a byte past theirs.
const SORT_CALL: u64 = 14_400;
const SORT_COMPARE: u64 = 128;
const SORT_QUICK_COMPARE: u64 = 99;
const SORT_STEP: u64 = 884;
const SORT_PART: u64 = 2_100;
const SORT_EXCHANGE: u64 = 120;
const SORT_QUICK: u64 = 700;
const SORT_PUT_IN: u64 = 2_120;

impl Elements {
    /// Clocks spent sorting for a program; the system's own sorts are
    /// within what the calls that make them are charged.
    fn spend(&self, cycles: &mut u64, clocks: u64) {
        if matches!(self.compare, Compare::Program(_)) {
            *cycles += clocks;
        }
    }
}

/// The most elements `SysQSort` sorts by insertion [read out: Palm III ROM
/// 3.0 +$19F20].
const INSERTION_MOST: u32 = 12;

impl Engine {
    /// `Char *SysGetOSVersionString(void)`: "v. 3.0", in a new chunk of
    /// the dynamic heap each call, the caller's to free [measured:
    /// case:osversion].
    pub(super) fn sys_get_os_version_string(&mut self) -> Answer {
        // Of a resource found, no error the last [read out: +$88EC;
        // measured: case:unrun7#with room].
        self.set_last_error(0);
        let Some(at) = self.new_chunk(super::memory::DYNAMIC, OS_VERSION.len() as u32 + 1, None) else {
            // [measured: case:unrun7#full].
            self.cpu.registers.a[0] = 0;
            return Ok(());
        };
        self.write(at, OS_VERSION)?;
        self.write(at + OS_VERSION.len() as u32, &[0])?;
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// `Err HwrGetROMToken(UInt16 cardNo, UInt32 token, UInt8 **dataP,
    /// UInt16 *sizeP)`, `SysGetROMToken`: the references' ROMs have no
    /// tokens, the serial number's among them, so none is found: on card
    /// 0, -1, on another -3; the data nought and the size nought either
    /// way [measured: case:romtoken].
    pub(super) fn hwr_get_rom_token(&mut self) -> Answer {
        let card = self.arg16(0)?;
        let (data, size) = (self.arg32(6)?, self.arg32(10)?);
        self.out32(data, 0)?;
        self.out16(size, 0)?;
        self.cpu.registers.d[0] = if card == 0 { 0xFFFF } else { 0xFFFD };
        Ok(())
    }

    /// `void SysInsertionSort(void *baseP, Int16 numOfElements, Int16
    /// width, CmpFuncPtr comparF, Int32 other)`: a binary insertion sort,
    /// stable, as `insert_elements` has it; of fewer than two elements, or
    /// ones none wide, nothing [read out: Palm III ROM 3.0 +$19CEE,
    /// +$19E80; measured: case:sysqsort#insertion].
    pub(super) fn sys_insertion_sort(&mut self) -> Answer {
        match self.elements()? {
            Some((elements, count)) => self.insert_elements(&elements, 0, count),
            None => Ok(()),
        }
    }

    /// `void SysQSort(void *baseP, Int16 numOfElements, Int16 width,
    /// CmpFuncPtr comparF, Int32 other)`: of twelve elements or fewer the
    /// insertion sort, stable [measured: case:qsortties, every comparison
    /// in order; case:expense]; of more a quicksort, not stable, that of
    /// `DmQuickSort` but for the pivot, which where few were exchanged
    /// changes places with none: the last found below goes first and the
    /// rest up one [read out: +$19EFC; measured: case:sysqsort#quick].
    pub(super) fn sys_q_sort(&mut self) -> Answer {
        match self.elements()? {
            Some((elements, count)) => {
                elements.spend(&mut self.cpu.cycles, SORT_QUICK);
                self.quick_elements(&elements, 0, count)
            }
            None => Ok(()),
        }
    }

    /// `Boolean SysBinarySearch(void const *baseP, const Int16
    /// numOfElements, const Int16 width, SearchFuncPtr searchF, void const
    /// *searchData, const Int32 other, Int32 *position, const Boolean
    /// findFirst)`: whether the comparator, `(searchData, element, other)`,
    /// answered nought last, and where. Searched between the first and past
    /// the last; where the two meet, that one compared too, though it be
    /// past the last, and the position the one after it unless it is
    /// greater than what is searched for: so one found there is told of a
    /// place late. `findFirst`, back past those equal before it. Of no
    /// elements, or none wide, not found, the position not written [read out: Palm III ROM
    /// 3.0 +$19BC8; measured: case:latecalls, every comparison in order].
    pub(super) fn sys_binary_search(&mut self) -> Answer {
        let (base, count, width) = (self.arg32(0)?, self.arg16(4)?, i64::from(self.arg16(6)?));
        let position = self.arg32(20)?;
        let find_first = self.byte(self.cpu.registers.sp() + 24)? != 0;
        if count == 0 || width == 0 {
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        let (compare, sought, other) = (self.arg32(8)?, self.arg32(12)?, self.arg32(16)?);
        let ask = |engine: &mut Self, index: i64| -> Result<i16, Stop> {
            let mut arguments = sought.to_be_bytes().to_vec();
            let element = i64::from(base) + index * width;
            arguments.extend_from_slice(&(element as u32).to_be_bytes());
            arguments.extend_from_slice(&other.to_be_bytes());
            engine.call_now(compare, &arguments)?;
            Ok(engine.cpu.registers.d[0] as u16 as i16)
        };
        let (mut low, mut high) = (0, i64::from(count));
        let mut at = 0;
        let mut result = 1;
        while low < high {
            at = i64::midpoint(low, high);
            result = ask(self, at)?;
            match result {
                1.. => low = at + 1,
                0 => break,
                _ => high = at - 1,
            }
        }
        if low >= high {
            at = low;
            result = ask(self, at)?;
            at += i64::from(result >= 0);
        }
        while find_first && at > 0 && ask(self, at - 1)? == 0 {
            at -= 1;
        }
        self.write32(position, at as u32)?;
        self.cpu.registers.d[0] = u32::from(result == 0);
        Ok(())
    }

    /// `count` elements sorted as `SysQSort` sorts them, by a comparator of
    /// the system's.
    pub(super) fn sort_items(&mut self, base: u32, width: u32, count: u32, compare: Compare) -> Answer {
        let elements = Elements { base, width, compare, other: 0 };
        if count < 2 { Ok(()) } else { self.quick_elements(&elements, 0, count) }
    }

    /// The elements a sort is given and how many, none where there is
    /// nothing to sort.
    fn elements(&mut self) -> Result<Option<(Elements, u32)>, Stop> {
        let count = u32::from(self.arg16(4)?);
        let elements = Elements {
            base: self.arg32(0)?,
            width: u32::from(self.arg16(6)?),
            compare: Compare::Program(self.arg32(8)?),
            other: self.arg32(12)?,
        };
        Ok((elements.width != 0 && count >= 2).then_some((elements, count)))
    }

    /// The comparator's answer of two elements, `(void *, void *, Int32
    /// other)`.
    fn compare_elements(&mut self, elements: &Elements, one: u32, two: u32) -> Result<i16, Stop> {
        let [first, second] = [one, two].map(|index| elements.base + index * elements.width);
        let compare = match elements.compare {
            Compare::Program(compare) => compare,
            Compare::Creators => {
                let apart = self.read32(second + 32)?.wrapping_sub(self.read32(first + 32)?);
                return Ok(apart as u16 as i16);
            }
            Compare::Names => {
                let (first, second) = (self.string(first)?, self.string(second)?);
                let value = |text: &[u8], at: usize| {
                    text.get(at).map_or(0, |byte| i16::from(crate::collation::VALUE[usize::from(*byte)]))
                };
                return Ok((0..=first.len().max(second.len()))
                    .map(|at| value(&first, at) - value(&second, at))
                    .find(|apart| *apart != 0)
                    .unwrap_or(0));
            }
        };
        let mut arguments = Vec::with_capacity(12);
        for value in [first, second, elements.other] {
            arguments.extend_from_slice(&value.to_be_bytes());
        }
        self.call_now(compare, &arguments)?;
        Ok(self.cpu.registers.d[0] as u16 as i16)
    }

    /// The last of elements `from` to `last` put first, the others up one.
    fn last_first(&mut self, elements: &Elements, from: u32, last: u32) -> Answer {
        let width = elements.width;
        elements.spend(&mut self.cpu.cycles, SORT_PUT_IN + 16 * u64::from((last - from + 2) * width));
        let at = elements.base + from * width;
        let mut moved = self.bytes(elements.base + last * width, width)?;
        moved.extend(self.bytes(at, (last - from) * width)?);
        self.write(at, &moved)
    }

    fn swap_elements(&mut self, elements: &Elements, one: u32, two: u32) -> Answer {
        elements.spend(&mut self.cpu.cycles, SORT_EXCHANGE + 43 * u64::from(elements.width));
        let [one, two] = [one, two].map(|index| elements.base + index * elements.width);
        let (first, second) = (self.bytes(one, elements.width)?, self.bytes(two, elements.width)?);
        self.write(one, &second)?;
        self.write(two, &first)
    }

    /// `count` elements from `start` put in order. Each is compared with
    /// the one before it, `(before, it)`; where it is less, its place among
    /// those before is searched for between the first and the one before
    /// it, `(it, middle)` with the middle rounded down, going on after the
    /// middle where it is not less and before it where it is, while the
    /// bounds are apart; then compared with the one at the lower bound, it
    /// goes in before that one where less, else after.
    fn insert_elements(&mut self, elements: &Elements, start: u32, count: u32) -> Answer {
        elements.spend(&mut self.cpu.cycles, SORT_CALL);
        for index in start + 1..start + count {
            elements.spend(&mut self.cpu.cycles, SORT_COMPARE);
            if self.compare_elements(elements, index - 1, index)? <= 0 {
                continue;
            }
            let (mut low, mut high) = (i64::from(start), i64::from(index) - 1);
            while low < high {
                let middle = i64::midpoint(low, high);
                elements.spend(&mut self.cpu.cycles, SORT_STEP);
                if self.compare_elements(elements, index, middle as u32)? < 0 {
                    high = middle - 1;
                } else {
                    low = middle + 1;
                }
            }
            let mut place = low as u32;
            elements.spend(&mut self.cpu.cycles, SORT_COMPARE);
            if self.compare_elements(elements, index, place)? >= 0 {
                place += 1;
            }
            // A comparator at odds with itself may leave it past itself.
            if place < index {
                self.last_first(elements, place, index)?;
            }
        }
        Ok(())
    }

    /// `count` elements from `start` put in order by `SysQSort`: as
    /// `quick_sort` has the records', the smaller part first.
    fn quick_elements(&mut self, elements: &Elements, mut start: u32, mut count: u32) -> Answer {
        while count > INSERTION_MOST {
            let end = start + count;
            let (middle, apart) = (start + count / 2, count >> 4 | 1);
            let (mut first, mut pivot, mut last) = (middle - apart, middle, middle + apart);
            elements.spend(&mut self.cpu.cycles, SORT_PART + 3 * SORT_QUICK_COMPARE);
            if self.compare_elements(elements, first, pivot)? > 0 {
                std::mem::swap(&mut first, &mut pivot);
            }
            if self.compare_elements(elements, pivot, last)? > 0 {
                std::mem::swap(&mut pivot, &mut last);
            }
            if self.compare_elements(elements, first, pivot)? > 0 {
                pivot = first;
            }
            self.swap_elements(elements, start, pivot)?;
            let (mut up, mut down, mut exchanged) = (start + 1, end - 1, 0);
            loop {
                elements.spend(&mut self.cpu.cycles, 2 * SORT_QUICK_COMPARE);
                // Of a comparator at odds with itself, as one that shuffles
                // by answering at random is, past the part's ends and the
                // array's [read out: +$1A02C to +$1A05E; measured:
                // case:shuffles].
                while self.compare_elements(elements, up, start)? < 0 {
                    up += 1;
                    elements.spend(&mut self.cpu.cycles, SORT_QUICK_COMPARE);
                }
                while self.compare_elements(elements, start, down)? < 0 {
                    if down == start {
                        return fault("SysQSort on a comparator at odds with itself: the device moves memory by less than nothing");
                    }
                    down -= 1;
                    elements.spend(&mut self.cpu.cycles, SORT_QUICK_COMPARE);
                }
                if up > down {
                    break;
                }
                self.swap_elements(elements, up, down)?;
                up += 1;
                down -= 1;
                exchanged += 1;
            }
            if exchanged > count >> 2 || down == pivot {
                self.swap_elements(elements, start, down)?;
            } else {
                elements.spend(&mut self.cpu.cycles, SORT_CALL);
                self.last_first(elements, start, down)?;
            }
            // A few exchanged: nearly in order, and all sorted by insertion
            // [read out: +$1A124].
            if (1..=count >> 5).contains(&exchanged) {
                break;
            }
            if up > end {
                return fault("SysQSort on a comparator at odds with itself: the device sorts less than nothing");
            }
            let (below, above) = (down + 1 - start, end - up);
            if below > above {
                self.quick_elements(elements, up, above)?;
                count = below;
            } else {
                self.quick_elements(elements, start, below)?;
                (start, count) = (up, above);
            }
        }
        self.insert_elements(elements, start, count)
    }

    pub(super) fn bytes(&self, at: u32, count: u32) -> Result<Vec<u8>, Stop> {
        (0..count).map(|index| self.byte(at + index)).collect()
    }
}

/// What is done with a resource semaphore.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Semaphore {
    Delete,
    Reserve,
    Release,
}

/// Where PalmLoom's resource semaphores' IDs begin: the reference's are
/// the kernel's, not nought, and not recorded.
const FIRST_SEMAPHORE: u32 = 0x0000_5E00;

impl Engine {
    /// `Err SysResSemaphoreCreate(UInt32 *smIDP, UInt32 *tagP)`: a new ID,
    /// not nought, each its own, and no error; a tag or none, the tag left
    /// as it was [measured: case:semaphore].
    pub(super) fn sys_res_semaphore_create(&mut self) -> Answer {
        let id_at = self.arg32(0)?;
        let id = FIRST_SEMAPHORE + self.semaphores.len() as u32 * 2;
        self.semaphores.push((id, false));
        self.write32(id_at, id)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `SysResSemaphoreDelete`, `SysResSemaphoreReserve` and
    /// `SysResSemaphoreRelease` of a semaphore made: no error each
    /// [measured: case:semaphore, one reserved, released and deleted].
    /// Reserved again by the program that has it, no error and no wait;
    /// deleted while reserved, no error [measured: case:oddargs2]. The
    /// reference stops where one is released while free or deleted twice.
    pub(super) fn sys_res_semaphore(&mut self, what: Semaphore) -> Answer {
        let id = self.arg32(0)?;
        let Some(at) = self.semaphores.iter().position(|(made, _)| *made == id && id != 0) else {
            return fault(format!("a resource semaphore of {id:08x}, not made: not measured"));
        };
        let reserved = self.semaphores[at].1;
        match (what, reserved) {
            (Semaphore::Reserve, _) => self.semaphores[at].1 = true,
            (Semaphore::Release, true) => self.semaphores[at].1 = false,
            (Semaphore::Delete, _) => self.semaphores[at].0 = 0,
            (Semaphore::Release, false) => return fault(format!("{what:?} of a resource semaphore reserved {reserved}: not measured")),
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }
}

impl Engine {
    /// `Err SysUIAppSwitch(UInt16 cardNo, LocalID dbID, UInt16 cmd, MemPtr
    /// cmdPBP)`: the program running asked to stop, and no error
    /// [measured: case:hotsyncmodem, HotSync's Modem Setup switching to the
    /// Modem panel, HotSync stopped]. A program of the ROM's, its command
    /// given and no block, is run when the one running returns
    /// (`switch_program`), as Sort's Memo Pad, and Alarm Bee's Preferences,
    /// which goes on to its General panel with command 13 [measured:
    /// case:corpus/sort#first, case:corpus/alarmbee#first]; so is the
    /// program installed, from the Launcher [measured:
    /// case:corpus/openedagain], and one that names itself [measured:
    /// case:switchheap], and another installed, from the Launcher
    /// [measured: case:corpus/twoprograms]. With any other ID the run ends
    /// where the program returns.
    pub(super) fn sys_ui_app_switch(&mut self) -> Answer {
        let card = self.arg16(0)?;
        if card != 0 {
            // [read out: Palm III ROM 3.0 +$709E to +$70BA]
            return Err(Stop::Fatal { file: "SystemMgr.c", line: 2321, message: "Invalid card" });
        }
        let (id, command, block) = (self.arg32(2)?, self.arg16(6)?, self.arg32(8)?);
        let there = self.rom_database(id).is_some() || self.ram_program(id)?.is_some();
        let known = there && (self.installed || block == 0);
        if known || id == super::launched::SELF {
            self.switch_named((id, command, block))?;
        }
        self.enqueue_app_stop()?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }
}
