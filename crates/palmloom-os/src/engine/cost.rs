//! What the system's calls cost in the processor's clocks: charged to the
//! program's time as the device would spend it, so that its ticks pass as
//! the device's do (`Engine::spent`). Each call's cost is a part of its
//! own and a part a unit -- a byte, a character, a row -- fitted to how
//! many ticks many calls of it take at two sizes or more, a third size
//! checking the fit [measured: case:trapcost, case:trapcost2,
//! case:trapcost3, case:trapcost4, case:trapcost5, case:trapcost6,
//! case:trapcost7, case:trapcost8, case:trapcost17, case:trapcost19,
//! case:trapcost28, case:trapcost29, the
//! loop's own clocks
//! taken away]. A call not measured
//! costs nothing here, as every call did before.

use super::frame_clocks::corner_clocks;
use super::text_clocks::{ERASE, INVERT, INVERTED, PAINT};
use super::{Answer, Engine, TICK};

/// What `FrmDispatchEvent` takes once its form's handler is back, in
/// clocks, 374 before it is called; and, the handler not handling a nil
/// event, `FrmHandleEvent`'s (the means of 17,000 turns of PAC's loop, whose
/// handler handles it, and of 40,000 of three more's: traced, each within
/// one).
pub(super) const DISPATCHED: u64 = 90;
pub(super) const NIL_HANDLED: f64 = 760.0;
/// And of a character's, a pen down's and a control's, any other event's
/// as a nil one's (case:trapcost44).
pub(super) const KEY_HANDLED: u64 = 515;
pub(super) const PEN_HANDLED: u64 = 50;
pub(super) const CONTROL_HANDLED: u64 = 600;

/// `MemSet`: 603 clocks, and its bytes to the next long one by one, all
/// four where it begins on one, 50 each, then 30.2 a long, and 26 a byte
/// left [read out: Palm III ROM 3.0 +$AB34 to +$AB7C, its instructions'
/// clocks; measured: case:trapcost, its 7.55 a byte].
fn set_clocks(at: u32, size: u32) -> f64 {
    let first = size.min(4 - (at & 3));
    let (longs, left) = ((size - first) / 4, (size - first) % 4);
    603.0 + 50.0 * f64::from(first) + 30.2 * f64::from(longs) + 26.0 * f64::from(left)
}

/// What the program has made and not let go of, for what the next costs.
#[derive(Debug, Default)]
pub(super) struct Live {
    /// The windows of `WinCreateOffscreenWindow`, less `WinDeleteWindow`'s.
    windows: u32,
    /// The handles of `MemHandleNew`, less `MemHandleFree`'s.
    handles: u32,
}

/// What is looked for in a program as it is launched: 392 clocks a resource
/// passed, and 12,560 to read its `pref` 0 where it has one.
pub(super) fn searched(passed: usize, read: bool) -> f64 {
    392.0 * f64::from(u32::try_from(passed).unwrap_or(u32::MAX)) + if read { 12_560.0 } else { 0.0 }
}

/// A bitmap's bits a pixel, by its first words: one of a version 0.
fn bitmap_depth(head: &[u16; 9]) -> i32 {
    if head[4].trailing_zeros() >= 8 { 1 } else { i32::from(head[4] >> 8) }
}

/// The first words of the bitmap drawn of a family, in a window of a depth,
/// a word of it read by its place: the one of that depth, else the deepest
/// of less, as `WinDrawBitmap` takes it (Lode Runner's in two bits a pixel
/// beside one, traced: 216,902, where one widened is 167,000).
pub(super) fn bitmap_drawn(depth: i32, word: impl Fn(u32) -> Option<u16>) -> [u16; 9] {
    /// No family has as many.
    const MOST: usize = 8;
    let head = |at: u32| {
        let mut words = [0; 9];
        for (index, read) in (0..).zip(&mut words) {
            *read = word(at + index * 2).unwrap_or(0);
        }
        words
    };
    let (mut at, mut drawn) = (0, head(0));
    for _ in 0..MOST {
        let next = head(at);
        if bitmap_depth(&next) <= depth {
            drawn = next;
        }
        if next[4].trailing_zeros() >= 8 || next[5] == 0 || bitmap_depth(&next) >= depth {
            break;
        }
        at += u32::from(next[5]) * 4;
    }
    drawn
}

impl Engine {
    /// Charges `FrmHandleEvent` of a pen come down for the objects it looks
    /// at: each asked its kind, those the pen can be on whether they are
    /// usable, and those whether it is in their rectangle, up to the one
    /// it is on; on none, the title, looked for among them all again and
    /// its text measured [read out: Palm III ROM 3.0 +$3E1EE, +$3FA4E;
    /// measured: case:trapcost31, its trace]. A table's and a scroll bar's
    /// are taken as a list's, a dialog's title as another's, and the
    /// form's help costs nothing: none of the four measured. What the
    /// object does with it is not charged.
    pub(super) fn charge_passed(&mut self, form: u32, (x, y): (i32, i32), on: Option<u16>) -> Answer {
        use super::forms::{CONTROL, FIELD, LIST, SCROLL_BAR, TITLE, USABLE};
        use super::tables::TABLE;
        const CALL: u32 = 940;
        let count = self.object_count(form)?;
        let mut clocks = CALL;
        for index in 0..on.map_or(count, |on| on + 1) {
            let (kind, at) = self.object(form, index)?;
            let (usable, left, more) = match kind {
                CONTROL => (self.control_attr(at)? & USABLE != 0, at + 2, 0_u32),
                LIST => (self.read16(at + 10)? & USABLE != 0, at + 2, 17),
                FIELD => (self.read16(at + 10)? & USABLE != 0, at + 2, 28),
                TABLE => (true, at + 2, 17),
                SCROLL_BAR => (true, at, 17),
                _ => {
                    clocks += 429;
                    continue;
                }
            };
            clocks += match usable {
                false => 700,
                // Left of it, the rectangle's first test says so; above
                // it, the second.
                true if x < i32::from(self.read16(left)? as i16) => 1_174 + more,
                true if y < i32::from(self.read16(left + 2)? as i16) => 1_190 + more,
                true => 1_222 + more,
            };
        }
        if on.is_none() {
            clocks += 602;
            for index in 0..count {
                let (kind, at) = self.object(form, index)?;
                if kind == TITLE {
                    let length = self.string(self.read32(at + 8)?)?.len() as u32;
                    clocks += if length == 0 { 0 } else { 3_218 + 212 * length };
                    break;
                }
                clocks += 357;
            }
        }
        self.cpu.cycles += u64::from(clocks);
        Ok(())
    }

    /// Whether `MenuHandleEvent` has a menu to look at, the one given or
    /// the one loaded: an event that is not for it then goes past each
    /// test, the instructions' clocks counted [read out: Palm III ROM 3.0
    /// +$43788 to +$43962; measured: case:corpus/blockskeys, its 38,000
    /// turns of its loop some 125 more of it, traced]. Not loaded yet, the
    /// event is looked at for the menu button's key: 36 (11 programs,
    /// traced).
    fn menu_looked_at(&mut self, loaded: f64) -> Result<f64, super::Stop> {
        Ok(if self.arg32(0)? != 0 || self.menu_current() {
            loaded
        } else if self.menu_to_load()? {
            36.0
        } else {
            0.0
        })
    }

    /// What the click costs that `SysHandleEvent` makes for a key of the
    /// system's, though none is heard: the scroll buttons' 5,626, the menu
    /// button's 788 more [read out: Palm III ROM 3.0 +$6BAE to +$6C06;
    /// 31 programs, traced].
    fn key_clicked(&self, event: u32) -> Result<f64, super::Stop> {
        use super::events::{COMMAND, MENU_KEY};
        const SILENT: [u16; 6] = [0x0101, 0x010D, 0x010E, 0x0114, 0x0116, 0x0208];
        let key = self.read16(event + 8)?;
        let clicks = self.read16(event + 12)? & COMMAND != 0 && !SILENT.contains(&key);
        Ok(match key {
            _ if !clicks => 0.0,
            MENU_KEY => 6_414.0,
            _ => 5_626.0,
        })
    }

    /// What `EvtGetEvent` costs giving what waits: a window's change,
    /// 1,786 entered and 1,724 left; an event queued, copied, 3,420. The
    /// insertion point shown, 327 more, its turn looked for [read out: Palm
    /// III ROM 3.0 +$331F4 to +$332E4, +$40AFE; 37 programs, traced].
    fn given_cost(&self) -> f64 {
        let given = match self.change_waiting() {
            Some(true) => 1_786.0,
            Some(false) => 1_724.0,
            None => 3_420.0,
        };
        given + if self.insertion_enabled() { 327.0 } else { 0.0 }
    }

    /// What the system's handlers cost of an event that is not nil
    /// [measured: case:trapcost44]; what a pen down costs to look for
    /// among the form's objects is charged as it is (`charge_passed`).
    fn handled_clocks(&mut self, selector: u16) -> Result<f64, super::Stop> {
        use super::events::{KEY_DOWN, PEN_DOWN, PEN_UP};
        let event = self.arg32(if matches!(selector, 0xA0A9 | 0xA1A0) { 0 } else { 4 })?;
        Ok(match (selector, self.read16(event)?) {
            (0xA0A9, PEN_DOWN) => 861.0,
            (0xA0A9, KEY_DOWN) => 555.0 + self.key_clicked(event)?,
            (0xA0A9, PEN_UP) => 458.0,
            (0xA0A9, _) => 454.0,
            (0xA1BF, _) => 475.0 + self.menu_looked_at(48.0)?,
            (0xA17A, PEN_DOWN) => 0.0,
            (0xA17A, KEY_DOWN) => 480.0,
            (0xA17A, super::forms::CTL_SELECT) => 565.0,
            (0xA17A, _) => 706.0,
            _ => 374.0,
        })
    }

    /// Charges a call of the system's its clocks, before it is answered:
    /// its arguments as the program gave them.
    ///
    /// The fits are of loops' ticks on the reference less the system's
    /// own 60,000 clocks every 500 ticks (`Engine::spent`) in the loops
    /// that held one.
    pub(super) fn charge(&mut self, selector: u16) -> Answer {
        let clocks: f64 = match selector {
            // TimGetTicks, SysRandom.
            0xA0F7 => 250.0,
            // EvtResetAutoOffTimer: about 310, the loop's own taken away
            // (2,000 in 4 ticks; case:autooffreset).
            0xA130 => 310.0,
            0xA0F5 => self.seconds_clocks(),
            // TimSetSeconds: as it goes (`tell_time_set`).
            0xA0F6 => 0.0,
            0xA306 => self.flp_em_cost()?,
            // SysRandom (10,000 calls of PAC, traced).
            0xA0C2 => 668.0,
            // EvtEnqueueKey, and EvtFlushKeyQueue (case:trapcost45).
            0xA12D => 2_000.0,
            0xA12C => 1_000.0,
            // StrLen: 264 and 22 a character (0, 7 and 70 measured).
            0xA0C7 => 264.0 + 22.0 * self.string_length(self.arg32(0)?)?,
            // StrCopy: 380 and 30.04 a character copied (7 and 70).
            0xA0C5 => 380.0 + 30.04 * self.string_length(self.arg32(4)?)?,
            // MemSet: 773.4 and 7.551 a byte (16 and 160).
            0xA027 => set_clocks(self.arg32(0)?, self.arg32(4)?),
            // MemMove: 537.9 and 16.035 a byte (16 and 160).
            0xA026 => 537.9 + 16.035 * f64::from(self.arg32(8)?),
            // FntCharsWidth: read out (`text_clocks`).
            0xA16B => self.widths_clocks()?,
            // FntLineWidth, FntWordWrap and FntWordWrapReverseNLines: read
            // out (`text_clocks`).
            0xA16E => self.line_width_clocks()?,
            0xA2D9 => self.wrap_clocks()?,
            0xA2E3 => self.wrap_back_clocks()?,
            0xA21A => self.invert_cost()?,
            0xA2B6 => self.scroll_bar_cost()?,
            0xA2B7 => self.bar_drawn_clocks(self.arg32(0)?)?,
            // WinDrawChars: read out (`text_clocks`).
            0xA220 => self.chars_cost(PAINT)?,
            0xA221 => self.chars_cost(ERASE)?,
            0xA222 => self.chars_cost(INVERT)?,
            0xA22A => self.chars_cost(INVERTED)?,
            0xA218 | 0xA219 => self.rectangle_cost(selector == 0xA219)?,
            // WinSetClip and WinResetClip: 2,000 of each in turn, 35 ticks
            // (case:trapcost11), shared between them as Sigma's 134 of
            // each are (traced).
            0xA210 => 2_260.0,
            0xA211 => 524.0,
            0xA206 => self.erase_window_cost()?,
            0xA229 => self.fill_cost()?,
            0xA21B | 0xA21C => self.frame_cost(selector == 0xA21C)?,
            // WinSetPattern (29 of Solitaire's, traced).
            0xA224 => 948.0,
            // FplInit and ExgRegisterData, one call of each traced.
            0xA0DF => 637_200.0,
            // The ROM's own programs, there already, 230,750 to 237,390
            // (eight starts, traced).
            0xA30F => if matches!(&self.arg32(0)?.to_be_bytes(), b"addr" | b"memo" | b"date" | b"todo") { 235_000.0 } else { 340_600.0 },
            0xA209 => self.copy_cost()?,
            // Of another depth than one bit a pixel, not measured.
            0xA20A => self.scroll_clocks()?.unwrap_or(0.0),
            0xA213 => self.line_cost()?,
            0xA226 => self.bitmap_cost()? - self.bitmap_aligned() - 3.3,
            // MemHandleLock with MemHandleUnlock 9,553: halved between the
            // two, how the pair is split not measured.
            0xA021 => 4_648.0,
            0xA022 => 4_882.0,
            // MemPtrNew: 8,400, and 70.5 for each chunk and free run of the
            // heap past the 44 a program starts with, all passed to find
            // its place (the 442 of the game reddog, traced, the heap's
            // here within three of what each passed); MemChunkFree 5,250
            // (200, 400 and 800 chunks of 16 bytes in a run, 18, 55 and 178
            // ticks to make, 6, 12 and 25 to free, and 60 in 3).
            0xA013 => 8_400.0 + self.heap_walk(),
            0xA012 => 5_150.0,
            // WinCreateOffscreenWindow: 25,350 and 550 for each made before
            // it and not deleted, the heap walked twice, whatever its size;
            // WinDeleteWindow 11,900 and 50 for each (seven made by Blocks
            // and eleven deleted by four programs, traced; 16 square, 100 in
            // a run, 32 ticks to make and 8 to delete; made and deleted in
            // turn, 16 and 160 square, 45 ticks for 200). Fifty of 64 square in a run take 14 ticks,
            // which this does not fit (a gap).
            0xA1F7 => {
                self.live.windows += 1;
                25_350.0 + 550.0 * f64::from(self.live.windows - 1)
            }
            // One `WinSaveBits` made, 11,990 (the median of 710 in traces
            // of the reference, case:trapcost18, case:savebeyond).
            0xA1F8 => {
                self.live.windows = self.live.windows.saturating_sub(1);
                if self.saved.contains_key(&self.arg32(0)?) { 11_990.0 } else { 11_900.0 + 50.0 * f64::from(self.live.windows) }
            }
            // WinSetDrawWindow and WinGetDrawWindow (5,000 each, 11 and 8
            // ticks), and MemPtrUnlock (with MemHandleLock, 2,000 in 116
            // ticks): the probe's loop around each its own.
            0xA1FD => 290.0,
            0xA1FE | 0xA173 => 234.0,
            0xA035 => 4_836.0,
            // SysAppStartup: 7.47 a byte of the program's globals, made
            // and cleared, past what the launch's own clocks hold
            // (time::installed_launch_ticks): 30,000 bytes more take 1.36
            // ticks more (traced, launchinstall and launchinstall4); and
            // 391 a resource passed in searches of the program's own: for
            // `code` 0 and `data` 0, and one through all of them, past the
            // 6 of the probe the launch was fitted to. 200 resources more
            // take 0.475 ticks more, 400 0.958 (launchinstall2 and 3), and
            // Bridge, holding them 80th and 81st of 81, 0.60 (traced).
            // Launched without globals, as Find's programs are, none of it:
            // 0.012 ticks to `SysAppExit` (27 traced).
            0xA08F if self.launch.2 & super::NEW_GLOBALS == 0 => 1_000.0,
            0xA08F if self.launched_beside() => self.start_cost(),
            0xA08F => {
                let passed = self.own_position(*b"code", 0)
                    + self.own_position(*b"data", 0)
                    + f64::from(u32::try_from(self.resources.len()).unwrap_or(u32::MAX));
                self.globals_cost() + 391.0 * (passed - 6.0)
            }
            // PrefGetAppPreferencesV10 of one that is kept (44 traced, 193,000
            // to 207,000 past its one search and its two chunks made, the
            // heap walked for each: PJongg's 177 blocks 25,000 more); of none,
            // `pref_get_app_preferences_v10` adds what it has.
            0xA22E => super::prefs::FOUND + 4_680.0 * self.made_databases() + 2.0 * self.heap_walk().max(0.0),
            // FtrGet of the system's version (1,000 in 128 ticks),
            // PrefGetPreference of the time format (100 in 129),
            // PrefSetAppPreferencesV10 of 8 bytes (50 in 70), and
            // DmOpenDatabaseByTypeCreator with DmCloseDatabase of one of
            // the program's own (100 in 114): as Tank! calls them,
            // case:trapcost9. The pair
            // split as Tank!'s open took 0.93 ticks (traced); other
            // features, preferences and databases not measured.
            0xA27B => if self.arg32(0)? == u32::from_be_bytes(*b"psys") { 21_000.0 } else { 20_756.0 },
            // PrefSetPreference of any choice, changed or not, 100 in 134,
            // and 3 more with a database made, PrefGetPreference the same
            // (case:trapcost39, case:trapcost40); two in each of six programs
            // traced, in the upper half of what takes as long.
            0xA2D1 => 213_200.0 + 4_940.0 * self.made_databases(),
            0xA2D2 => 221_350.0 + 4_940.0 * self.made_databases(),
            // As case:trapcost9 has it; the first time, the program's own are
            // looked through too (`pref_set_app_preferences_v10`).
            0xA22F => 230_700.0 + 4_940.0 * self.made_databases() + 2.0 * self.heap_walk().max(0.0),
            0xA04A => 14_300.0,
            0xA11E => self.pen_cost(),
            // EvtAddEventToQueue with EvtGetEvent taking the event back
            // 6,423: less the EvtGetEvent's, `given_cost`.
            0xA11B => 3_003.0,
            0xA11D if self.change_waiting().is_some() || self.event_waiting() || self.pen_queued() => self.given_cost(),
            // A game's loop of nil events, each 2,000 times (trapcost15):
            // EvtGetEvent with no wait and nothing to give 7,412 a call,
            // a pen or key event it gives then charged the same, not
            // measured; SysHandleEvent of the nil event 494, MenuHandleEvent
            // 576, FrmHandleEvent 741 and FrmDispatchEvent, its form's
            // handler handling nothing, 1,318; less the loop's own clocks,
            // which ours counts. FrmDispatchEvent's is its own and, the
            // handler not handling it, FrmHandleEvent's (`NIL_HANDLED`).
            // Of other events, they are charged nothing. As Checkers' and
            // PAC's 32,000 turns of their loops have them, within 13 clocks
            // a call: 32 more of EvtGetEvent, 69 of SysHandleEvent and 46
            // of FrmHandleEvent than trapcost15 said to a tick (traced).
            0xA11D if self.arg32(4)? == 0 && self.no_change_waiting() => {
                // The pen held, its queue is looked through, 222
                // (case:pollpen, traced, each of 1,322).
                7_362.0
                    + if self.insertion_enabled() { 690.0 } else { 0.0 }
                    + if self.pen_down_now() { 222.0 } else { 0.0 }
            }
            0xA0A9 if self.nil_event(0)? => self.nil_handled_cost(),
            0xA1BF if self.nil_event(4)? => 472.0 + self.menu_looked_at(108.0)?,
            0xA17A if self.nil_event(4)? => 706.0,
            0xA1A0 if self.nil_event(0)? => 374.0,
            0xA0A9 | 0xA1BF | 0xA17A | 0xA1A0 => self.handled_clocks(selector)?,
            0xA2CC => 300.0,
            0xA183 => 562.0,
            0xA2A2 => 278.0,
            0xA135 => self.field_draw_cost(self.arg32(0)?)?,
            0xA108 | 0xA171 | 0xA10D | 0xA110 | 0xA114 | 0xA184 | 0xA185 => self.shown_cost(selector)?,
            0xA04F => 262.0,
            0xA05B => 2_020.0,
            // DmWrite: 5,591 and 16.01 a byte (16 and 160).
            0xA076 => 5_558.0 + 16.01 * f64::from(self.arg32(12)?),
            // DmGetRecord with DmReleaseRecord 10,211, shared between them as
            // Power Converter Pro's 563 of each are (traced).
            0xA05C => 5_738.0,
            0xA05E => 4_540.0,
            0xA05F | 0xA060 => self.resource_cost(selector)?,
            0xA061 => 222.0,
            0xA041 => self.create_clocks()?,
            // DmDeleteDatabase, 110 for each there is (case:randomcreate,
            // traced, 61 deleted).
            0xA042 => 79_300.0 + 110.0 * self.made_databases(),
            // MemHeapCompact, nothing to move: the dynamic heap 24,200 and 110
            // a handle, each chunk stepped over [read out: Palm III ROM 3.0
            // +$C03E]; the storage heap 11,500 and 600 a record made, the
            // chunks after each of its holes looked through again (Galax,
            // traced, 24,200 and 17,560; case:trapcost26). What is moved the
            // first time is not charged: 430,600 as Galax starts.
            0xA00E if self.arg16(0)? == 0 => 24_200.0 + 110.0 * f64::from(self.live.handles),
            0xA00E => 11_500.0 + 600.0 * self.made_records(),
            _ => self.traced_cost(selector)?,
        };
        self.cpu.cycles += clocks as u64;
        Ok(())
    }

    /// `DmGetResource` of the program's own `code` 1 8,650, and
    /// `DmReleaseResource` next to nothing, 200 in no tick
    /// (case:trapcost10); of the system's with `DmReleaseResource` 30,140
    /// from a probe of 6 resources (case:trapcost5): a resource the
    /// program's own database does not hold is looked for through all of it
    /// first, 390 a resource it holds; one it holds, 412 for each passed
    /// (3,200 calls of 40 programs, traced). `DmGet1Resource` of one it does
    /// not hold, 391 a resource: of 4 and of 204 resources, 0.049 and 0.531
    /// ticks (traced, launchinstall and launchinstall2).
    fn resource_cost(&self, selector: u16) -> Result<f64, super::Stop> {
        Ok(self.found_cost(selector, self.arg32(0)?.to_be_bytes(), self.arg16(4)?))
    }

    /// The same of a resource by its type and ID.
    pub(super) fn found_cost(&self, selector: u16, kind: [u8; 4], id: u16) -> f64 {
        let held = self.resource(kind, id).is_some();
        match (selector, held) {
            (0xA060, true) => 7_750.0 + 391.0 * self.own_position(kind, id),
            (0xA060, false) => 5_770.0 + 391.0 * self.own_position(kind, id),
            (_, true) => 7_772.0 + 411.8 * self.own_position(kind, id),
            (_, false) => {
                // Then through the system's: to its place there, the
                // probe's 46th, or past all of its 125 and not found
                // (Pocket Racer's `tAIS`, traced).
                let after = self.system_resource_index(kind, id).map_or(30_460.0, |at| {
                    403.6 * (f64::from(u32::try_from(at).unwrap_or(u32::MAX)) - 46.0)
                });
                29_890.0 + after + self.own_search(6)
            }
        }
    }

    /// A database of the ROM's opened, one of resources: a table made of
    /// where each of them is, 864 clocks a resource and 11,300 (390 calls
    /// of 21 databases, of 7 to 125 resources, traced: 36,900 to 139,150
    /// clocks, where any other takes 19,700).
    pub(super) fn opened_cost(&self, db: u32) -> f64 {
        const RESOURCES: u8 = 1;
        let Some(file) = self.rom_database(db).map(|database| &database.file) else { return 0.0 };
        match file.get(33) {
            Some(flags) if flags & RESOURCES != 0 => {
                11_300.0 + 864.0 * file.get(76..78).map_or(0.0, |count| f64::from(u16::from_be_bytes([count[0], count[1]])))
            }
            _ => 0.0,
        }
    }

    /// `FrmSetFocus`: 870 to none, 1,220 to a field that takes none, 2,700
    /// to the one that has it already; to another 1,500 and as
    /// `FldGrabFocus` (118 of 37 programs', traced).
    fn focus_cost(&mut self) -> Result<f64, super::Stop> {
        let (form, index) = (self.arg32(0)?, self.arg16(4)?);
        if index >= self.object_count(form)? {
            return Ok(870.0);
        }
        Ok(match self.object(form, index)? {
            (super::forms::FIELD, field) if self.has_focus(field)? => 2_700.0,
            (super::forms::FIELD, field) if !self.takes_focus(field)? => 1_220.0,
            // Of a form not active, no more (Duel's, traced).
            (super::forms::FIELD, _) if self.forms.active != form => 1_220.0,
            (super::forms::FIELD, field) => {
                let drawn = self.read16(form + super::forms::ATTR)? & super::forms::VISIBLE != 0;
                // Another's let go of first, 5,400.
                let left = if self.focused_field(form)?.is_some() { 5_400.0 } else { 0.0 };
                1_500.0 + left + self.grabbed_clocks(field, drawn)?
            }
            _ => 870.0,
        })
    }

    /// `DmCreateDatabase`: its header's chunk found in the device's storage
    /// heap, 5,600 for each database made before, whose name is compared
    /// with its own, 85 a letter they begin alike by, and the directory of them
    /// an entry longer, where it is or moved (87 calls of 60 programs,
    /// traced, half within 440 and all within 1,330). Of a probe, 200 a
    /// resource of its own (case:trapcost21).
    fn create_clocks(&self) -> Result<f64, super::Stop> {
        const HEADER: u32 = 80;
        let made = self.made_databases();
        let Some(search) = self.storage_search(HEADER) else {
            return Ok(118_000.0 + 6_900.0 * made + 200.0 * self.own_held());
        };
        let name = self.string(self.arg32(2)?)?;
        let moved = self.directory_moves(made as u32).map_or(0.0, |found| 2_630.0 + 1.62 * found);
        Ok(106_870.0 + search + 5_600.0 * made + 85.0 * self.letters_shared(&name) + moved)
    }

    /// `DmNewRecord`: its chunk found in the device's storage heap, and the
    /// database's list an entry longer, where it is or moved: 160 calls of
    /// 50 programs, traced, most within 150. Of a probe, whose storage
    /// heap is not followed, 137.1 a record there is.
    fn new_record_clocks(&mut self) -> Result<f64, super::Stop> {
        let (database, size) = (self.arg32(0)?, self.arg32(8)?);
        let held = self.records_held(database);
        let Some(search) = self.storage_search(size) else {
            let held = u32::try_from(held).unwrap_or(u32::MAX);
            return Ok(35_314.0 + 137.1 * f64::from(held));
        };
        Ok(search
            + match self.list_moves(database, 8, size) {
                Some((found, bytes)) => 27_530.0 + 1.41 * found + 50.0 * f64::from(bytes.saturating_sub(80)),
                None if held == 0 => 23_190.0,
                None => 24_830.0,
            })
    }

    /// `DmNewResource`, `DmAttachRecord` and `DmResizeRecord`. The first
    /// as `DmNewRecord`, but that its list moves at other times than the
    /// heap kept here tells, and is not charged for it: 20,000 to 30,000,
    /// seven of 41 (case:corpus/froggykeys, traced).
    fn lengthened_clocks(&mut self, selector: u16) -> Result<f64, super::Stop> {
        match selector {
            0xA052 => self.attached_clocks(),
            0xA05D => self.resized_clocks(),
            _ => Ok(23_700.0 + self.storage_search(self.arg32(10)?).unwrap_or(11_000.0)),
        }
    }

    /// `DmAttachRecord`: one put in another's place, or the database's list
    /// an entry longer, where it is or moved as `DmNewRecord`'s (47 calls of
    /// ten programs, traced).
    fn attached_clocks(&mut self) -> Result<f64, super::Stop> {
        let database = self.arg32(0)?;
        if self.arg32(12)? != 0 {
            return Ok(11_420.0);
        }
        Ok(match self.list_moves(database, 8, 0) {
            Some((found, bytes)) => 21_650.0 + 1.41 * found + 50.0 * f64::from(bytes.saturating_sub(80)),
            None if self.records_held(database) == 0 => 17_550.0,
            None => 19_000.0,
        })
    }

    /// `DmResizeRecord`: where it is, or moved and copied, 50 a byte (18
    /// calls of four programs, traced).
    fn resized_clocks(&mut self) -> Result<f64, super::Stop> {
        let (database, index, size) = (self.arg32(0)?, self.arg16(4)?, self.arg32(6)?);
        Ok(match self.record_moves(database, index, size) {
            Some((found, bytes)) => 10_890.0 + 1.41 * found + 50.0 * f64::from(bytes),
            None => 8_190.0,
        })
    }

    /// Calls of a few hundred clocks many programs make, and `FldSetText`,
    /// each traced: `StrCat` 690, 22 a character passed and 30 one copied
    /// (High 5, Blackjack and `BPM2Delay`, within 30); `StrCompare` 750 (7
    /// calls, 590 to 1,440), `RctSetRectangle` 350 (171) and
    /// `TblMarkRowInvalid` 580 (53), the medians.
    fn small_cost(&mut self, selector: u16) -> Result<f64, super::Stop> {
        Ok(match selector {
            0xA0C6 => {
                let (to, from) = (self.arg32(0)?, self.arg32(4)?);
                698.0 + 22.0 * self.string_length(to)? + 30.0 * self.string_length(from)?
            }
            0xA0C8 => 750.0,
            0xA1C4 => 310.0,
            // TblSetRowUsable (79 calls, traced).
            0xA1D3 => 655.0,
            0xA1DF => 617.0,
            _ => self.field_set_cost()?,
        })
    }

    /// Calls whose clocks are the median of theirs in traces of 72 programs
    /// of the corpus on the reference, each call's time there and here
    /// compared (from 1 call to 34,000 of each; oracle/README.md, "What the
    /// calls of real programs cost"); any other, `small_clocks`.
    fn traced_cost(&mut self, selector: u16) -> Result<f64, super::Stop> {
        Ok(match selector {
            // FrmGetObjectIndex: 1,400, and 1,083 an object passed (207
            // of 28 programs, traced; the second of two, case:trapcost4).
            0xA180 => {
                let form = self.arg32(0)?;
                let passed = self.object_index(form, self.arg16(4)?)?;
                1_400.0 + 1_083.0 * f64::from(passed)
            }
            0xA16F => self.form_init_clocks(self.arg16(0)?),
            // MemHandleNew: the handles' pointers held passed to find one
            // free, and the chunks and free runs passed to find room, by
            // the clocks of their loops, and a run parted [read out: Palm
            // III ROM 3.0 +$B3B0, +$B442; 2,200 of 3,200 calls of 100
            // programs, traced, within 20].
            0xA01E => {
                self.live.handles += 1;
                let (held, chunks, small, parted) = self.handle_new_steps(self.arg32(0)?);
                let steps = f64::from(64 * held + 70 * chunks + 84 * small);
                5_530.0 + steps + if parted { 155.0 } else { 0.0 }
            }
            0xA02B => {
                self.live.handles = self.live.handles.saturating_sub(1);
                5_146.0 + 230.0 * self.handle_joins(self.arg32(0)?)
            }
            // MemSemaphoreReserve and MemSemaphoreRelease.
            0xA03C => 1_608.0,
            0xA03D => 1_920.0,
            // DmOpenDatabase, and by type and creator: 150,600 where there
            // is none of them, 174,600 with the one the program made, and
            // 4,680 to 4,900 for each other there is (eight programs', alone
            // and with one installed beside, traced).
            0xA049 => 22_500.0 + self.opened_cost(self.arg32(2)?),
            0xA075 => {
                let found = self.database_of(self.arg32(0)?, self.arg32(4)?);
                let made = self.made_databases();
                if found { 169_700.0 + 4_900.0 * made } else { 150_600.0 + 4_680.0 * made }
            }
            0xA055 => self.new_record_clocks()?,
            0xA052 | 0xA05D | 0xA06C => self.lengthened_clocks(selector)?,
            // DmDatabaseInfo, DmSetDatabaseInfo, DmNewHandle, DmSet and
            // MemLocalIDToLockedPtr, as DietLog sets up its databases.
            // One of the ROM's has its header where it is; its name asked
            // for is copied, 30 a letter (181 calls of six programs, traced,
            // within 250).
            0xA046 => {
                let id = self.arg32(2)?;
                let named = self.arg32(6)? != 0;
                let rom = self.rom_database(id).map(|database| database.name.len());
                let length = rom.unwrap_or_else(|| self.held_name_length(id)).min(31) as u32;
                let copied = 30.04 * f64::from(length);
                match (rom.is_some(), named) {
                    (true, false) => 5_985.0,
                    (true, true) => 6_500.0 + copied,
                    (false, false) => 10_900.0,
                    (false, true) => 11_390.0 + copied,
                }
            }
            0xA047 => 12_150.0,
            // DmNewHandle: 16,300 and 128 a resource of the program's, the
            // storage heap looked through past them (14 calls of 11
            // programs, 17 to 211 resources, traced, within 1,000); where
            // that heap is followed, 6,580 and its search (77 calls, all but
            // five within 3).
            0xA059 => match self.storage_search(self.arg32(4)?) {
                Some(search) => 6_580.0 + search,
                None => 16_300.0 + 128.0 * self.own_held(),
            },
            // DmSet: 4,950 and its `MemSet`'s (2 to 2,944 bytes, traced, within
            // some 110).
            0xA07E => 4_950.0 + set_clocks(self.arg32(0)?.wrapping_add(self.arg32(4)?), self.arg32(8)?),
            0xA079 => 818.0,
            0xA0FC => 5_602.0,
            // FntGetFont (4,000 in 6 ticks, the loop but 1: case:trapcost32).
            0xA163 => 206.0,
            0xA164 => 480.0,
            // FrmSetActiveForm: and 359.3 an object of the form's.
            0xA174 => {
                let form = self.arg32(0)?;
                let objects = if form == 0 { 0 } else { self.object_count(form)? };
                3_129.0 + 359.3 * f64::from(objects)
            }
            0xA199 => 1_430.0,
            // FrmGotoForm: the form loaded and opened, and closed first where
            // one is active, 3,070 (290 calls, traced, each within 100).
            0xA19B => 7_620.0 + if self.forms.active == 0 { 0.0 } else { 3_070.0 },
            0xA1C9 => 1_092.0,
            // TblMarkTableInvalid: each row marked (three of 11 rows, traced).
            0xA1E0 => 391.0 * f64::from(self.read16(self.arg32(0)? + 14)?),
            0xA200 => 234.0,
            // CategoryGetName of all the categories, a string of the
            // system's looked for through the program's own resources first
            // (27 of six programs', traced); and of one.
            0xA104 => if self.arg16(4)? == 0xFF { 36_390.0 + 402.3 * self.own_held() } else { 23_300.0 },
            // SysCopyStringResource: the string found, locked and copied.
            0xA0BC => 9_820.0 + self.found_cost(0xA05F, *b"tSTR", self.arg16(4)?),
            0xA158 => self.text_handle_clocks()?,
            // FldGetTextHandle: the same in each of three programs (66
            // calls, traced).
            0xA153 => 250.0,
            // FldSetTextPtr: 600, and 28 a character (81 calls in Tank!,
            // of one to seven, traced).
            0xA159 => match self.arg32(4)? {
                0 => 600.0,
                text => 600.0 + 28.0 * self.string_length(text)?,
            },
            0xA179 => self.focus_cost()?,
            0xA13F | 0xA0C6 | 0xA0C8 | 0xA1C4 | 0xA1DF | 0xA1D3 => self.small_cost(selector)?,
            0xA18A => self.group_clocks(self.arg32(0)?, self.byte(self.cpu.registers.sp() + 4)?)?.0,
            0xA18B => {
                let group = self.byte(self.cpu.registers.sp() + 4)?;
                self.group_set_clocks(self.arg32(0)?, group, self.arg16(6)?)?
            }
            0xA10F => self.hidden_clocks(self.arg32(0)?)?,
            0xA112 => self.value_clocks(self.arg32(0)?, self.arg16(4)? != 0)?,
            0xA0C9 => self.digits_cost()?,
            // DateToAscii in a short format.
            // MenuInit, past the menu loaded (`load_menu`): 38,800 and 42,400
            // in all of two programs' (traced).
            0xA1BD => 400.0,
            0xA22B => 50_000.0,
            // WinDrawGrayLine: by the pixel, across, down and aslant.
            0xA214 => {
                let (across, down) = self.line_extent()?;
                match (across, down) {
                    (_, 0) => 6_570.0 + 1.4 * f64::from(across),
                    (0, _) => 6_300.0 + 405.0 * f64::from(down),
                    _ => 6_300.0 + 1_030.0 * f64::from(across.max(down)),
                }
            }
            // WinEraseLine: as WinDrawLine, and 355 more (case:trapcost47).
            0xA215 => 355.0 + self.line_cost()?,
            0xA27C => self.feature_set_cost()?,
            // AlmSetAlarm: 57,100 and 63,700, by the interrupts' turn (traced,
            // case:alarmpen and case:alarmheld); one taken away where the
            // program has none, 21,160 (Tipu's and To Do PLUS's sixteen,
            // traced, within 4).
            0xA238 if self.no_alarm_taken_away()? => 21_160.0,
            0xA238 => 50_200.0,
            // EvtFlushPenQueue (traced, case:pollpen).
            0xA125 => 1_010.0,
            0xA036 => 5_150.0,
            0xA2A9 => 299_200.0,
            0xA2AC => 277_700.0,
            0xA33E => self.display_mode_cost()?,
            _ => self.worked_clocks(selector)?,
        })
    }

    /// `WinDrawChars`: read out where it can be (`text_clocks`), fitted
    /// where it cannot.
    fn chars_cost(&self, mode: u8) -> Result<f64, super::Stop> {
        match self.text_clocks(mode)? {
            Some(clocks) => Ok(clocks),
            None => self.chars_fitted(),
        }
    }

    /// `WinDrawChars` as fitted: 3,738.4, and 5,440.6 a character, 0.859 less for
    /// each there are (case:trapcost2). Of characters the draw window's clip shows: of ten
    /// the clip shows none of, 3,623; of the first five of them, 4,677
    /// a character less than of all ten (case:trapcost11).
    fn chars_fitted(&self) -> Result<f64, super::Stop> {
        let count = self.arg16(4)?;
        let characters = f64::from(count);
        let text = self.text(self.arg32(0)?, Some(u32::from(count)))?;
        let (mut x, y) = (self.coord(6)?, self.coord(8)?);
        let clip = self.drawing_clip()?;
        let tall = self.line_height()?;
        if y >= clip.bottom || y + tall <= clip.top {
            return Ok(3_623.0);
        }
        let mut hidden = 0.0;
        for &c in &text {
            let wide = self.char_width(c)?;
            if x + wide <= clip.left || x >= clip.right {
                hidden += 1.0;
            }
            x += wide;
        }
        if hidden >= characters {
            return Ok(3_623.0);
        }
        Ok(3_738.4 + characters * (5_440.6 - 0.859 * characters) - 4_677.0 * hidden)
    }

    /// `WinFillRectangle`: 6,720, and a row 471.2 and 21.5 a word of the
    /// window's it is in (40 by 20, 40 by 80 and 160 by 20,
    /// case:trapcost3; 16 by 16 and 64, and 64 by 16), whatever the
    /// pattern; its round corners 1.26 of those drawn at 3 and 1.28 at 8
    /// (case:trapcost30), between and past them on the same line.
    fn fill_cost(&self) -> Result<f64, super::Stop> {
        let (rectangle, corner) = (self.arg32(0)?, self.arg16(4)?);
        let (width, height) = self.extent(rectangle)?;
        let within = f64::from(self.read16(rectangle)? % 16);
        let words = ((within + width) / 16.0).ceil();
        let corners = (1.248 + 0.004 * f64::from(corner)) * corner_clocks(corner);
        Ok(6_720.0 + height * (471.2 + 21.5 * words) + corners)
    }

    /// `WinCopyRectangle`: read out where it can be (`copy_clocks`), fitted
    /// where it cannot.
    fn copy_cost(&self) -> Result<f64, super::Stop> {
        if let Some(clocks) = self.copy_clocks()? {
            return Ok(clocks);
        }
        self.copy_fitted()
    }

    /// `WinCopyRectangle` where its clocks are not read out
    /// (`copy_clocks`): of the display to itself 8,520, and a row 117.5
    /// (32 by 32, 32 by 64 and 128 by 32, case:trapcost3); from a window
    /// off the screen 7,490 and a row 140 (16 and 32 square,
    /// case:trapcost9), and 20 more where the rectangle reaches past what
    /// is copied; and a row 12.44 a byte its destination spans; shifted
    /// within the byte, a row 254 from the display and 258 from off it, and
    /// 1.75 a pixel across (10, 16 and 32 across): fitted to one bit a
    /// pixel, not measured at another depth.
    fn copy_fitted(&self) -> Result<f64, super::Stop> {
        let Some(super::window::Copied { width, height, to, from, offscreen }) = self.copied()? else {
            return Ok(8_520.0);
        };
        let bytes = f64::from((to + width - 1).div_euclid(8) - to.div_euclid(8) + 1);
        let (part, row, shifted) = if offscreen {
            (7_640.0, 132.0, 258.0)
        } else {
            (8_520.0, 117.5, 254.0)
        };
        let shift = if (from - to).rem_euclid(8) != 0 {
            shifted + 1.75 * f64::from(width)
        } else if to.rem_euclid(8) != 0 || (to + width).rem_euclid(8) != 0 {
            // Not shifted, with a part of a byte at an edge: 17 across at
            // column 47, 51 a row more (case:trapcost12).
            51.0
        } else {
            0.0
        };
        // A rectangle reaching past what is copied, 20 more.
        let clipped = if self.copy_clipped()? { 4.0 * f64::from(height) } else { 0.0 };
        Ok(part + clipped + f64::from(height) * (row + shift + 12.44 * bytes))
    }

    /// How far a line's ends are apart, across and down.
    fn line_extent(&self) -> Result<(i32, i32), super::Stop> {
        let across = i32::from(self.arg16(4)? as i16) - i32::from(self.arg16(0)? as i16);
        let down = i32::from(self.arg16(6)? as i16) - i32::from(self.arg16(2)? as i16);
        Ok((across.abs(), down.abs()))
    }

    /// `StrIToA`: 1,060 to a digit's number, and 795 a digit more.
    fn digits_cost(&self) -> Result<f64, super::Stop> {
        let number = self.arg32(4)? as i32;
        let digits = number.unsigned_abs().checked_ilog10().unwrap_or(0);
        // Of one digit or two, and of more (8,300 of 50 programs, traced).
        let first = if digits < 2 { 1_152.0 } else { 1_070.0 };
        Ok(first + 795.0 * f64::from(digits))
    }

    /// `WinDrawLine`, traced whole (case:trapcost47): down, 3,817 and 52 a
    /// row; across, 4,612 in one word of the window's bits, 119 more in two
    /// and 26 for each past them; aslant, 3,174, 893 a step of its longer
    /// side and 18 of its shorter, 14 past half of the longer; a little more
    /// to the left or up; and 680 where the clip leaves any out.
    pub(super) fn line_cost(&self) -> Result<f64, super::Stop> {
        let point = |at: u32| -> Result<(i32, i32), super::Stop> {
            Ok((i32::from(self.arg16(at)? as i16), i32::from(self.arg16(at + 2)? as i16)))
        };
        let (from, to) = (point(0)?, point(4)?);
        let (columns, rows, words, cut) = self.line_shown(from, to)?;
        let drawn = if from.1 == to.1 {
            let more = if words > 1 { 119.0 + 26.0 * f64::from(words - 2) } else { 0.0 };
            let left = if to.0 < from.0 { 40.0 } else { 0.0 };
            4_612.0 + more + left
        } else if from.0 == to.0 {
            3_817.0 + 52.0 * f64::from(rows)
        } else {
            let longer = (from.0 - to.0).abs().max((from.1 - to.1).abs()) + 1;
            let (long, short) = (columns.max(rows), columns.min(rows));
            let up = if to.1 < from.1 { 70.0 } else if rows > columns { 40.0 } else { 0.0 };
            let (half, across) = (f64::from(long / 2), f64::from(short - 1));
            let aslant = 18.0 * across.min(half) + 14.0 * (across - half).max(0.0);
            3_174.0 + 893.0 * f64::from(long) + aslant + 11.0 * f64::from(longer - long) + up
        };
        Ok(drawn + if cut { 680.0 } else { 0.0 })
    }

    /// What `WinDrawBitmap` saves where its bitmap on the stack begins
    /// within a long: its `MemSet`, 1,423 clocks for 1,540, every other
    /// step alike (case:corpus/pac run by itself and by another program,
    /// traced).
    fn bitmap_aligned(&self) -> f64 {
        if self.cpu.registers.sp() & 2 == 0 { 117.0 } else { 0.0 }
    }

    /// `WinDrawBitmap` of an uncompressed bitmap: 12,240, a row 271.07 and
    /// 51.254 a byte of it, less 58.33 a byte of a row -- fitted to
    /// four sizes, 16, 32 and 64 square and 64 by 16, drawn at x 8, which
    /// a cost of a part and a part a row fits none of; not a rule found.
    fn bitmap_cost(&self) -> Result<f64, super::Stop> {
        let bitmap = self.arg32(0)?;
        let words = bitmap_drawn(self.drawn_in()?.depth(), |at| self.read16(bitmap + at).ok());
        self.bitmap_clocks(&words, (self.arg16(4)? as i16, self.arg16(6)? as i16), bitmap > self.drawn_in()?.bits_at())
    }

    /// The same of a bitmap's first words, at a point.
    pub(super) fn bitmap_clocks(&self, head: &[u16; 9], (x, y): (i16, i16), above: bool) -> Result<f64, super::Stop> {
        let [width, height, row_bytes, flags, ..] = *head;
        // None of it in the clip, no bit is copied (PAC's 8 by 8 below the
        // display and right of it, traced: case:corpus/pac).
        let clip = self.drawn_in()?.clip;
        let across = clip.right.min(i32::from(x) + i32::from(width as i16)) - clip.left.max(i32::from(x));
        let down = clip.bottom.min(i32::from(y) + i32::from(height as i16)) - clip.top.max(i32::from(y));
        if across <= 0 || down <= 0 {
            // 52 more off the screen (Pocket Racer's, traced).
            // Right of it 35 less than below (case:trapcost32).
            let right = if across <= 0 { 35.0 } else { 0.0 };
            return Ok(if self.drawing_offscreen()? { 7_162.0 } else { 7_125.0 - right });
        }
        // One of the window's own depth is copied as it is; of less, each of
        // its pixels widened.
        let depth = self.drawn_in()?.depth();
        if depth == 2 && bitmap_depth(head) != 2 {
            return self.gray_bitmap_clocks(head, (x, y), (across, down));
        }
        // Only its rows on the display cost (10 by 16 and 16 by 21 partly
        // below it, compressed and not: case:trapcost33).
        let shown = f64::from(down) / f64::from(height as i16);
        let height = f64::from(down);
        let offscreen = self.drawing_offscreen()?;
        // The words of the window's bits a row spans, from its own corner.
        let first = (self.drawn_in()?.origin().0 + i32::from(x)) * depth;
        let last = first + i32::from(width as i16).max(1) * depth - 1;
        let words = last.div_euclid(16) - first.div_euclid(16) + 1;
        if flags & 0x8000 != 0 {
            // Compressed by rows: 11,875 (off the screen 241 less of a word
            // across, 297 where it spans two of the window's: Pocket
            // Racer's, 540 traced), 340 less at row 0; and a row 968,
            // 115.9 a byte and 11.8 a byte (14.3 in a row of one word) that
            // differs from the row above,
            // which is what the packed bytes hold past a flag byte for each
            // eight; less where the row spans no more of the display's
            // words than its own (five widths at sixteen columns,
            // case:trapcost49, traced row by row, and case:trapcost8).
            let groups = f64::from(row_bytes.div_ceil(8));
            let packed = f64::from(head[8]);
            let differing = ((packed - 2.0) * shown - height * groups).max(0.0);
            let row = match (words * 2 <= i32::from(row_bytes), row_bytes) {
                (true, ..=2) => 804.0,
                (true, 3..=4) => 864.0,
                (true, _) => 870.0,
                (_, ..=2) => 963.0,
                _ => 968.0,
            };
            let byte = if row_bytes <= 2 { 14.3 } else { 11.8 };
            let part = match (row_bytes <= 2 && offscreen, words) {
                (true, 1) => 11_634.0,
                (true, _) => 11_578.0,
                _ => 11_875.0,
            };
            let part = if y == 0 { part - 340.0 } else { part };
            return Ok(part + height * (row + 115.9 * f64::from(row_bytes)) + byte * differing);
        }
        // Not compressed: 7,494 and the display's copy of what is shown, the
        // ROM's own loops counted (86 of five widths, four heights and
        // sixteen columns, each to within 2 clocks: case:trapcost48,
        // traced).
        let window = self.drawn_in()?;
        let (left, top) = window.origin();
        let from = ((clip.left - i32::from(x)).max(0) * depth, (clip.top - i32::from(y)).max(0));
        let to = ((left + i32::from(x)) * depth + from.0, top + i32::from(y) + from.1);
        let rows = (i32::from(row_bytes), window.row_bytes());
        let copy = super::copy_clocks::paint_copy(from, to, (across * depth, down), rows, above);
        Ok(7_494.0 + f64::from(copy))
    }

    /// A bitmap drawn to a window of two bits a pixel: 9,300, and what
    /// `ScrCopyRectangle` spends on it there, so many pixels of it shown;
    /// compressed, a row 980 and 122.4 a byte besides, 165 more of one a
    /// word across (11 by 11, 11 by 56, 23 square and 160 by 121, at
    /// columns shifted and not: within 3,000 of 120,000, `case:corpus/bgv1_3b1keys`,
    /// its trace).
    fn gray_bitmap_clocks(&self, head: &[u16; 9], (x, y): (i16, i16), (across, down): (i32, i32)) -> Result<f64, super::Stop> {
        let [_, _, row_bytes, flags, ..] = *head;
        let window = self.drawn_in()?;
        let (left, top) = window.origin();
        let to = (2 * (left + i32::from(x)), top + i32::from(y));
        let rows = ((2 * across + 15) / 16 * 2, window.row_bytes());
        let copy = super::copy_clocks::paint_copy((0, 0), to, (2 * across, down), rows, false);
        let mut clocks = 9_300.0 + f64::from(copy);
        if flags & 0x8000 != 0 {
            let narrow = if row_bytes <= 2 { 165.0 } else { 0.0 };
            clocks += f64::from(down) * (980.0 + narrow + 122.4 * f64::from(row_bytes));
        }
        Ok(clocks)
    }

    /// `FtrSet`: a feature there is set again, or a new one, its creator's
    /// list sized anew (24 calls traced, case:alarmheld).
    fn feature_set_cost(&self) -> Result<f64, super::Stop> {
        let (creator, number) = (self.arg32(0)?, self.arg16(4)?);
        let there = self.features.iter().any(|&(c, n, _)| (c, n) == (creator, number));
        Ok(if there { 20_700.0 } else { 42_000.0 })
    }

    /// `WinEraseWindow`: 3,920, and 1.0453 times `WinEraseRectangle`'s rows
    /// of the draw window's width and height (200 of 160 by 160 in 75
    /// ticks, of 80 by 40 in 18, of the display in 75; case:trapcost20).
    fn erase_window_cost(&self) -> Result<f64, super::Stop> {
        let width = f64::from(self.read16(self.draw)?);
        let height = f64::from(self.read16(self.draw + 2)?);
        Ok(3_920.0 + 1.0453 * height * (175.65 + 1.0638 * width))
    }

    /// `TimSetSeconds`: the system launching each program to tell it the
    /// time has changed: 58.8 ticks to the time it is and to another (ten
    /// of the time it is 589 ticks, twenty of a day later and back 1,180,
    /// case:trapcost17); for each installed beside it 3.675 and what is
    /// looked for in it (`launch_cost`): 16 programs' to within 0.02, but
    /// two that do something at it, traced; and more the second time and
    /// the third, 12,000 clocks and 22,000, the heap looked through further
    /// for a chunk, little more after (five sets in 314 ticks, traced call
    /// by call, case:trapcost40).
    pub(super) fn time_set_cost(&self) -> Result<f64, super::Stop> {
        let same = self.arg32(0)? == self.seconds_now();
        let beside = 3.675 * TICK * self.made_programs() + self.made_programs_searched();
        let again = match self.events.times_set {
            0 => 0.0,
            1 => 12_000.0,
            _ => 22_000.0,
        };
        Ok(beside + again + if same { 58.79 * TICK } else { 58.84 * TICK })
    }

    /// Whether what runs is a program `SysAppLaunch` ran, and not the ROM's.
    fn launched_beside(&self) -> bool {
        self.running.is_some_and(|id| self.rom_database(id).is_none())
            && self.forms.waiting.iter().any(|waiting| matches!(waiting, super::forms::Waiting::Launched { .. }))
    }

    /// From `SysAppLaunch` of a program installed beside the case's own to
    /// its `SysAppStartup`: its `pref` 0 and its `code` 1 looked for, 392 a
    /// resource passed, and 12,560 to read the first where it has one (16
    /// programs of 9 to 81 resources, traced call by call; of them
    /// case:launchbeside's and case:launchbeside2's).
    pub(super) fn launch_cost(&self) -> f64 {
        let place = |kind, id| self.resources.iter().position(|(k, i, _)| k.0 == kind && *i == id);
        let (pref, code, all) = (place(*b"pref", 0), place(*b"code", 1), self.resources.len());
        72_855.0 + searched(pref.unwrap_or(all) + code.unwrap_or(all), pref.is_some())
    }

    /// Such a program's `SysAppStartup`, past what unpacking its globals
    /// and relocating them is charged (`unpack_data`): its `code` 0 and
    /// `data` 0 looked for, and its globals cleared (the same 16).
    fn start_cost(&self) -> f64 {
        let passed = self.own_position(*b"code", 0) + self.own_position(*b"data", 0);
        47_900.0 + 392.0 * passed + 848.0 + 7.5 * self.globals_bytes()
    }

    /// What `SysAppStartup` costs past the 300 bytes of globals of the
    /// programs the launch was fitted to.
    fn globals_cost(&self) -> f64 {
        7.47 * (self.globals_bytes() - 300.0)
    }

    /// The bytes of the program's globals, as its `code` 0 says.
    fn globals_bytes(&self) -> f64 {
        let bytes = self
            .resource(*b"code", 0)
            .filter(|code| code.len() >= 8)
            .map_or(0, |code| {
                u32::from_be_bytes([code[0], code[1], code[2], code[3]])
                    .saturating_add(u32::from_be_bytes([code[4], code[5], code[6], code[7]]))
            });
        f64::from(bytes)
    }

    /// The resources of the program's own a search passes to find one: all
    /// of them where it holds none.
    pub(super) fn own_position(&self, kind: [u8; 4], id: u16) -> f64 {
        let at = self
            .resources
            .iter()
            .position(|(k, i, _)| k.0 == kind && *i == id)
            .unwrap_or(self.resources.len());
        f64::from(u32::try_from(at).unwrap_or(u32::MAX))
    }

    /// A search through all the program's own resources, past the
    /// `measured` the probe it was measured in held: 390 a resource.
    fn own_search(&self, measured: u32) -> f64 {
        390.0 * (self.own_held() - f64::from(measured))
    }

    /// What a chunk's making takes past the 44 chunks and free runs of the
    /// dynamic heap a program starts with: 70.5 for each passed.
    pub(super) fn heap_walk(&self) -> f64 {
        let walked = u32::try_from(self.heaps[0].walked()).unwrap_or(u32::MAX);
        70.5 * (f64::from(walked) - 44.0)
    }

    /// `TimGetSeconds`: the hours since 1904 and the minutes are multiplied,
    /// 2 clocks a bit set in either [read out: +$1451C, `muluw %d0,%d3`;
    /// measured: case:trapcost19, 40,000 in 577 ticks; and by the minute and
    /// the day, 60,000 of BPM Delay's and 5,500 of Dali Clock's, traced].
    fn seconds_clocks(&self) -> f64 {
        let seconds = self.seconds_now();
        let bits = ((seconds / 3_600) & 0xFFFF).count_ones() + (seconds / 60 % 60).count_ones();
        2_254.5 + 2.0 * f64::from(bits)
    }

    /// How many resources the program has.
    pub(super) fn own_held(&self) -> f64 {
        f64::from(u32::try_from(self.resources.len()).unwrap_or(u32::MAX))
    }

    /// A rectangle's width and height, none below nothing.
    pub(super) fn extent(&self, rectangle: u32) -> Result<(f64, f64), super::Stop> {
        let width = f64::from(self.read16(rectangle + 4)? as i16).max(0.0);
        let height = f64::from(self.read16(rectangle + 6)? as i16).max(0.0);
        Ok((width, height))
    }

    /// A string's characters, as a cost counts them.
    fn string_length(&self, at: u32) -> Result<f64, super::Stop> {
        let length = u32::try_from(self.string(at)?.len()).unwrap_or(u32::MAX);
        Ok(f64::from(length))
    }

    /// What `SysHandleEvent` of a nil event costs: 488 a call; from tick
    /// 1,583 until the pen first goes down, 3,072, as 5,800 turns of PAC's
    /// loop from tick 1,583 to 2,060 have it, and 2,000 calls' 38 ticks (200 calls at ticks 1,568 and 1,588 of a probe's, 0 ticks and
    /// 3; PAC's loop dearer from its call at 1,583 to its tap: traced).
    /// Why, and whether it comes again after the pen, is not measured.
    fn nil_handled_cost(&self) -> f64 {
        if self.events.ticks >= 1_583 && self.pen_never_down() {
            3_072.0
        } else {
            488.0
        }
    }

    /// Whether the event the call's argument at `offset` points to is a
    /// nil event.
    fn nil_event(&self, offset: u32) -> Result<bool, super::Stop> {
        Ok(self.read16(self.arg32(offset)?)? == 0)
    }
}
