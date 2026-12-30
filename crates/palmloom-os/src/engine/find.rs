//! Find: the System's search of every program for what was typed into
//! its dialog, each program launched to search its own records and draw
//! its matches into the results; and the four calls the programs make.

use super::font::{Ink, width};
use super::forms::{CONTROL, FORM_ID, LABEL, Waited};
use super::launched::SELF;
use super::window::Mode;
use super::{Answer, Engine, Stop, fault};

/// The System's results form, its table, label and buttons.
const RESULTS_FORM: u16 = 10600;
const RESULTS_TABLE: u16 = 10603;
const RESULTS_LABEL: u16 = 10602;
const CANCEL: u16 = 10605;
const FIND_MORE: u16 = 10606;
const STOP: u16 = 10607;
/// `tSTR` "Matches for " and "No matches for ".
const SEARCHING: u16 = 10607;
const MATCHES_FOR: u16 = 10608;
const NO_MATCHES_FOR: u16 = 10609;
/// `tSTR` " (cont.)".
const CONTINUED: u16 = 10610;

/// `sysAppLaunchCmdFind`, `sysAppLaunchCmdGoTo` and
/// `sysAppLaunchCmdSaveData`.
const FIND: u16 = 1;
const GO_TO: u16 = 2;
const SAVE_DATA: u16 = 10;

/// `FindParamsType`'s fields, as the SDK's `Find.h` places them.
const ACCESS_MODE: u32 = 0;
const RECORD_NUM: u32 = 2;
const MORE: u32 = 4;
const AS_TYPED: u32 = 5;
const TO_FIND: u32 = 22;
const NUM_MATCHES: u32 = 40;
const LINE_NUMBER: u32 = 42;
const CONTINUATION: u32 = 44;
const SEARCHED_CALLER: u32 = 45;
const CALLER_DB: u32 = 46;
const APP_DB: u32 = 52;
const APP_CARD: u32 = 56;
const NEW_SEARCH: u32 = 58;
const MATCHES: u32 = 92;
const MATCH_SIZE: u32 = 24;
/// `maxFinds`, and so the results' lines; `maxFindStrLen`.
const MAX_FINDS: u16 = 9;
const MAX_FIND_LENGTH: usize = 16;
const PARAMS_SIZE: u32 = MATCHES + MATCH_SIZE * MAX_FINDS as u32;

/// The mode each program is given: read only, and secret records shown
/// [measured: case:findcalls#given] unless the preferences hide them [read
/// out: Palm III ROM 3.0 +$4560C to +$45626; measured:
/// case:corpus/findhidden].
const ACCESS: u16 = 0x0001;
const SHOW_SECRET: u16 = 0x0010;

/// `hideSecretRecords`, in what `PrefGetPreferences` gives.
const HIDE_SECRET: usize = 12;

/// Where the word last sought is kept: Saved Preferences' `psys` 2, as
/// long as the longest word kept and its end [measured:
/// case:findsaved#first].
const SAVED_WORD: (u32, u16) = (u32::from_be_bytes(*b"psys"), 2);

/// The quotes and the ellipsis of the results' label, three full stops
/// [measured: case:findselected#results2]; the results' width.
const OPEN_QUOTE: u8 = 0x93;
const CLOSE_QUOTE: u8 = 0x94;
const ELLIPSIS: &[u8] = b"...";
const WINDOW_WIDTH: i32 = 156;

/// `'appl'`.
const APPLICATION: u32 = u32::from_be_bytes(*b"appl");
/// What Find spends on the program that called it, asked first, beyond its
/// own search (two traced: 0.15 and 0.46 ticks less than 482,000).
const CALLER_CLOCKS: u64 = 420_000;
/// And on each other: 0.15 ticks from one's return till it asks whether an
/// event waits (`RETURNED_CLOCKS`), 1.755 seeking the next
/// (`SEEK_CLOCKS`), and 0.51 launching it with 0.0085 for each resource it
/// holds, which opening it and finding its `pref` go through (eleven
/// programs of 8 to 89, 27 launches: traced). The first two sought take
/// 0.7 and 0.3 more.
const LAUNCHED_CLOCKS: u64 = 84_000;
const RETURNED_CLOCKS: u64 = 24_000;
const RESOURCE_CLOCKS: u64 = 1_400;
const FIRST_SOUGHT_CLOCKS: [u64; 2] = [115_000, 45_000];
/// The seeking alone, spent once more where the program that called Find
/// comes in the order and is passed over (case:findsearching, traced).
const SEEK_CLOCKS: u64 = 291_000;
/// Find's own form closed, what was under it put back, and its preferences
/// read, before the program saves its data, beyond what ours charges: 4.57
/// ticks from what was under it put back until the results' form saves what
/// is under it (case:findbusy, traced).
const CLOSED_CLOCKS: u64 = 521_000;
/// And where the program has a field with the focus, taken back and let go
/// of, Graffiti's state set each time: 6.1 ticks (case:findsearching,
/// traced), `GrfFieldChange`'s 40,000 charged both times it is let go of.
const FOCUSED_CLOCKS: u64 = 47_000;
/// The results' form made and drawn, beyond what ours charges: 10.4 ticks
/// from then until the first heading, 16.6 with another search first (the
/// two).
const RESULTS_CLOCKS: u64 = 179_000;
/// And `FindDrawHeader`: 0.343 ticks of Memos, 0.478 of Addresses, 0.543
/// of To Do Items and 0.598 of Mail Messages (traced), so by its title's
/// characters; the first tenth of a tick or so before it draws.
const HEADER_CLOCKS: u64 = 30_500;
const HEADER_CHARACTER_CLOCKS: u64 = 5_300;
/// `FindStrInStr`, and for each character it looks at (sixteen of the
/// Address Book's fields, 3 to 21 long, 0.0075 to 0.020 ticks: traced).
const SOUGHT_CLOCKS: u64 = 890;
const SOUGHT_CHARACTER_CLOCKS: u64 = 115;

impl Engine {
    /// Find's OK: the program running saves its data, a subcall
    /// [measured: case:findcalls#launched other]; the results drawn; the
    /// program running searched first, with its globals, then every other
    /// program, in `DmGetNextDatabaseByTypeCreator`'s order, without
    /// [measured: case:findcalls, case:findmemo#results]; the search's
    /// parameters what each is given [measured: case:findcalls#given]:
    /// what was typed, and it in the caseless order's values
    /// (`StrCaselessCompare`'s). Then "Matches for" what was typed, or "No
    /// matches for" [measured: case:findnothing#results], in bold where
    /// the label is, and Cancel in Stop's place, Find More beside it when
    /// a page is full [measured: case:findmore#full]; Cancel puts back what
    /// was under the results [measured: case:findmemo#cancelled].
    pub(super) fn find_search(&mut self, typed: &[u8], go_to: u32) -> Answer {
        if typed.is_empty() || typed.len() > MAX_FIND_LENGTH {
            return fault("Find's OK with nothing typed, or more than it keeps: not measured");
        }
        let caller = self.running.unwrap_or(SELF);
        self.cpu.cycles += CLOSED_CLOCKS;
        if self.insertion_kept().0 {
            self.cpu.cycles += FOCUSED_CLOCKS;
        }
        self.launch_now(caller, SAVE_DATA, 0)?;

        let before = self.forms.active;
        self.init_form(RESULTS_FORM)?;
        let form = self.cpu.registers.a[0];
        let table = self.results_table(form)?;
        for row in 0..MAX_FINDS {
            self.set_row_usable(table, row, false, false)?;
        }
        self.leave_for_dialog()?;
        self.set_active_form(form)?;
        self.draw_form(form)?;
        let params = self.find_params(typed, caller)?;
        let programs = self.programs_to_search(caller);
        self.cpu.cycles += RESULTS_CLOCKS;

        let index = self.object_index(form, RESULTS_TABLE)?;
        let lines = self.object_bounds(form, index)?;
        let mut from = (0, false);
        let chosen = loop {
            // "Searching..." where "Matches for" will be [measured:
            // case:findsearching].
            self.draw_status(form, SEARCHING)?;
            let full = self.search_programs(&programs, params, from)?;
            // Any on this page [read out: +$459C0; measured:
            // case:findstopped#more].
            let found = self.read16(params + NUM_MATCHES)? != 0;
            let mut tapped = self.tap_that_stopped(table, params, lines)?;
            self.results_buttons(form, false, full.is_some())?;
            let words = if found { MATCHES_FOR } else { NO_MATCHES_FOR };
            self.draw_matches_for(form, words, typed)?;
            // A line of no match, a heading or one empty, tapped: nothing
            // [measured: case:findheading#heading, #empty].
            let waited = loop {
                let next = match tapped.take() {
                    Some(point) => Waited::Within(point),
                    None => self.dialog_wait(form, Some(lines))?,
                };
                match next {
                    // Lifted off the match it went down on, none chosen
                    // [read out: +$4D100; measured: case:finddrag].
                    Waited::Within(point) => {
                        let chosen = self.match_at(table, params, point.1)?;
                        self.match_held(form, table, point, chosen.is_some())?;
                        if let Some(chosen) = chosen
                            && self.lifted_within(form, table, params, lines)? == Some(chosen)
                        {
                            break Ok(chosen);
                        }
                    }
                    Waited::Button(button) => break Err(button),
                }
            };
            match waited {
                Err(FIND_MORE) => {
                    let Some(at) = full else {
                        return fault("Find More with no page full");
                    };
                    self.next_page(form, table, lines, params)?;
                    from = (at, true);
                }
                Err(_) => break None,
                Ok(chosen) => break Some(chosen),
            }
        };
        // Find's own loop has taken the window events of its forms; the
        // results' leaving is left [measured: case:findgoto#event, a
        // `winExitEvent`, the probe with no form before].
        self.events_taken_by_dialog();
        self.erase_form(form)?;
        self.delete_form(form)?;
        if before == 0 {
            self.set_active_window(0);
        } else {
            self.set_active_form(before)?;
        }
        // The word kept for the next Find, after the results, where it was
        // or added; a change counted each time [measured:
        // case:findsaved#first, case:findsaved#second]. What follows its
        // end there on the device is whatever was in Find's own buffer.
        let mut kept = typed.to_vec();
        kept.resize(MAX_FIND_LENGTH + 1, 0);
        self.set_app_preference(true, SAVED_WORD.0, SAVED_WORD.1, &kept)?;
        if let Some(found) = chosen {
            self.go_to_match(found, typed.len() as u16, go_to)?;
        }
        self.free(params, "MemPtrFree")
    }

    /// The search's parameters, made: what was typed, as typed and in the
    /// caseless order's values, a new search, read only, the program that
    /// called Find.
    fn find_params(&mut self, typed: &[u8], caller: u32) -> Result<u32, Stop> {
        let Some(params) = self.new_chunk(super::memory::DYNAMIC, PARAMS_SIZE, None) else {
            return fault("no room for Find's parameters");
        };
        self.write(params, &vec![0; PARAMS_SIZE as usize])?;
        let hidden = self.system_preferences()[HIDE_SECRET] != 0;
        self.write16(params + ACCESS_MODE, if hidden { ACCESS } else { ACCESS | SHOW_SECRET })?;
        self.write(params + AS_TYPED, typed)?;
        let to_find: Vec<u8> = typed
            .iter()
            .map(|&c| crate::collation::CASELESS[usize::from(c)])
            .collect();
        self.write(params + TO_FIND, &to_find)?;
        self.write(params + NEW_SEARCH, &[1])?;
        self.write32(params + CALLER_DB, caller)?;
        Ok(params)
    }

    /// The program that called Find, then every other in order.
    fn programs_to_search(&self, caller: u32) -> Vec<u32> {
        let others = self
            .search_order()
            .into_iter()
            .filter(|&(id, kind, _)| kind == APPLICATION && id != caller)
            .map(|(id, ..)| id);
        std::iter::once(caller).chain(others).collect()
    }

    /// `Err SysBroadcastActionCode(UInt16 cmd, MemPtr cmdPBP)`: every
    /// application launched with it in turn, then every panel, what they
    /// answer not looked at [read out: Palm III ROM 3.0 +$7292 to +$7368;
    /// measured: case:corpus/forgotten, Security's as private records go].
    pub(super) fn sys_broadcast_action_code(&mut self) -> Answer {
        let (command, block) = (self.arg16(0)?, self.arg32(2)?);
        for asked in [APPLICATION, u32::from_be_bytes(*b"panl")] {
            let programs = self.search_order().into_iter().filter(|&(_, kind, _)| kind == asked);
            for (id, ..) in programs.collect::<Vec<_>>() {
                self.launch_now(id, command, block)?;
            }
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// How many programs are searched before Find comes to the one that
    /// called it in the databases' order, and passes it over.
    fn caller_passed(&self, caller: u32) -> usize {
        let order = self.search_order();
        1 + order
            .iter()
            .take_while(|&&(id, ..)| id != caller)
            .filter(|&&(_, kind, _)| kind == APPLICATION)
            .count()
    }

    /// The programs searched in turn from the one given, it continuing
    /// its search or not, until one fills the page: that one, or none.
    /// Each other program searched from its first record: Memo Pad, after
    /// the probe saved a match of its record 3, still finds its record 0
    /// [measured: case:findcalls#results]; the one continuing from the
    /// record that did not fit, as the program that called Find again
    /// [measured: case:findmore#more, the probe's search given it]. None
    /// is searched after a page is full [measured: case:findmore#full].
    fn search_programs(&mut self, programs: &[u32], params: u32, (from, continuing): (usize, bool)) -> Result<Option<usize>, Stop> {
        let passed = programs.first().map_or(0, |&caller| self.caller_passed(caller));
        for (index, &db) in programs.iter().enumerate().skip(from) {
            if index == passed {
                self.cpu.cycles += SEEK_CLOCKS;
            }
            let continues = continuing && index == from;
            self.cpu.cycles += if index == 0 {
                CALLER_CLOCKS
            } else {
                let more = FIRST_SOUGHT_CLOCKS.get(index - 1).copied().unwrap_or(0);
                SEEK_CLOCKS + LAUNCHED_CLOCKS + more + RESOURCE_CLOCKS * self.resources_in(db)
            };
            self.pictures_while_searching()?;
            self.write(params + SEARCHED_CALLER, &[u8::from(index > 0)])?;
            self.write(params + CONTINUATION, &[u8::from(continues)])?;
            self.write32(params + APP_DB, db)?;
            self.write16(params + APP_CARD, 0)?;
            if !continues {
                self.write16(params + RECORD_NUM, 0)?;
            }
            self.launch_now(db, FIND, params)?;
            self.cpu.cycles += RETURNED_CLOCKS;
            // The pen down or a key stops it there, this program's search
            // to go on with [read out: +$45CEE, +$45DDC; measured:
            // case:findstopped#stopped, #more].
            if self.byte(params + MORE)? != 0 || self.system_event_waits() {
                self.write(params + MORE, &[1])?;
                return Ok(Some(index));
            }
        }
        Ok(None)
    }

    /// How many resources a program of the ROM's holds, by its header.
    fn resources_in(&self, db: u32) -> u64 {
        self.rom_database(db)
            .and_then(|database| database.file.get(76..78))
            .map_or(0, |count| u64::from(u16::from_be_bytes([count[0], count[1]])))
    }

    /// The tap that stopped the search, taken with Stop still there, before
    /// its buttons change: on Stop or nothing, no more comes of it
    /// [measured: case:findstopped#stopped, #stop]. On a match, where it
    /// is, the pen followed from there once the buttons are changed, as on
    /// any match: gone to, or lifted off it, not [measured:
    /// case:findbusymatch, case:findbusydrag].
    fn tap_that_stopped(&mut self, table: u32, params: u32, lines: [i32; 4]) -> Result<Option<(i32, i32)>, Stop> {
        if !self.tap_due() {
            return Ok(None);
        }
        let (x, y) = self.tap_later()?;
        let (left, top) = self.active_origin()?;
        let point = (i32::from(x - left), i32::from(y - top));
        if Self::contains(lines, point) && self.match_at(table, params, point.1)?.is_some() {
            return Ok(Some(point));
        }
        self.track_pen();
        Ok(None)
    }

    /// The results' buttons: Stop while searching; after, Cancel in its
    /// place, and Find More when a page is full.
    fn results_buttons(&mut self, form: u32, searching: bool, more: bool) -> Answer {
        for (id, usable) in [(STOP, searching), (CANCEL, !searching), (FIND_MORE, !searching && more)] {
            let index = self.object_index(form, id)?;
            self.set_object_usable(form, index, usable)?;
            if usable {
                let (_, at) = self.object(form, index)?;
                self.draw_object(form, CONTROL, at)?;
            }
        }
        Ok(())
    }

    /// Find More: the lines erased and made unusable, Stop shown, and the
    /// page counted afresh, the record that did not fit kept [measured:
    /// case:findmore#more, the probe's search given no matches, line
    /// nought and its record 108].
    fn next_page(&mut self, form: u32, table: u32, lines: [i32; 4], params: u32) -> Answer {
        self.rectangle_in_draw(lines, 0, Mode::Erase)?;
        for row in 0..MAX_FINDS {
            self.set_row_usable(table, row, false, false)?;
        }
        self.results_buttons(form, true, false)?;
        self.write16(params + NUM_MATCHES, 0)?;
        self.write16(params + LINE_NUMBER, 0)?;
        self.write(params + MORE, &[0])
    }

    /// The pen put down on the results followed till it is lifted: the
    /// line it is on, a match's, inverted while it is on that [read out:
    /// +$4D138; measured: case:corpus/heldkeyboard].
    fn match_held(&mut self, form: u32, table: u32, point: (i32, i32), matched: bool) -> Answer {
        let mut line = [0; 4];
        for row in 0..MAX_FINDS {
            let rect = self.row_rectangle(table, row)?;
            if matched && Self::contains(rect, point) {
                line = rect;
                break;
            }
        }
        self.held_over(
            form,
            point,
            None,
            |at| Self::contains(line, at).then_some(0),
            |engine, _| engine.rectangle_in_draw(line, 0, Mode::Invert),
        )?;
        Ok(())
    }

    /// The match a drag was lifted on, or a tap was on.
    fn lifted_within(&mut self, form: u32, table: u32, params: u32, lines: [i32; 4]) -> Result<Option<u32>, Stop> {
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        let (x, y) = self.pen_point();
        let point = (i32::from(x) - left, i32::from(y) - top);
        if Self::contains(lines, point) { self.match_at(table, params, point.1) } else { Ok(None) }
    }

    /// The match on the results' line at a height in their window, where
    /// it is kept in the parameters, if it is a match's.
    fn match_at(&mut self, table: u32, params: u32, y: i32) -> Result<Option<u32>, Stop> {
        for row in 0..MAX_FINDS {
            let [_, top, _, tall] = self.row_rectangle(table, row)?;
            if !(top..top + tall).contains(&y) {
                continue;
            }
            if self.row_usable_selectable(table, row)? != (true, true) {
                break;
            }
            let index = self.item_number(table, row)?;
            return Ok(Some(params + MATCHES + u32::from(index) * MATCH_SIZE));
        }
        Ok(None)
    }

    /// A match tapped: the program that called Find launched with
    /// `sysAppLaunchCmdGoTo`, a subcall, the length of what was typed and
    /// where the match is; and the same written where Find was told
    /// [measured: case:findgoto#given, case:findgoto#after]. A match of
    /// another program: nothing launched and nothing written, but the
    /// program that called Find asked to stop, its `appStopEvent` queued
    /// after the results' window is left and before the pen's lifting
    /// [measured: case:findother], and the other run next, to go to its
    /// match.
    fn go_to_match(&mut self, found: u32, length: u16, go_to: u32) -> Answer {
        let mut block = length.to_be_bytes().to_vec();
        block.extend_from_slice(&self.read16(found + 8)?.to_be_bytes());
        for offset in [10, 14, 16, 18, 20] {
            let width = if matches!(offset, 10 | 20) { 4 } else { 2 };
            for at in 0..width {
                block.push(self.byte(found + offset + at)?);
            }
        }
        let program = self.read32(found + 2)?;
        // Another program's: switched to, the same its block, the system's
        // own [read out: Palm III ROM 3.0 +$46286 to +$4631C].
        if self.byte(found + 6)? == 0 {
            let Some(at) = self.new_chunk(super::memory::DYNAMIC, block.len() as u32, None) else {
                return Ok(());
            };
            self.set_owner(at, 0)?;
            self.write(at, &block)?;
            return self.switched_to((program, GO_TO, at));
        }
        // Find told nowhere, opened by the silkscreen's button: the program
        // launched the same, nothing written [measured: case:findsilk, the probe given its match].
        if go_to != 0 {
            self.write(go_to, &block)?;
        }
        let sp = self.cpu.registers.sp();
        let at = (sp - block.len() as u32) & !1;
        self.write(at, &block)?;
        self.cpu.registers.set_sp(at);
        let called = self.launch_now(program, GO_TO, at);
        self.cpu.registers.set_sp(sp);
        called.map(|_| ())
    }

    /// "Matches for", and what was typed in curved quotes two pixels past
    /// those words' width, in bold where the results' label is [measured:
    /// case:findcalls#results, case:findmemo#results]; "No matches for"
    /// the same [measured: case:findnothing#results].
    fn draw_matches_for(&mut self, form: u32, string: u16, typed: &[u8]) -> Answer {
        let ((x, y), past) = self.draw_status(form, string)?;
        // Too wide for the window, the word cut where it and an ellipsis
        // and the quote fit [measured: case:findselected#results2,
        // "Entering tex" of "Entering text in"; where between 155 and 160
        // the edge is, the window's width taken].
        let from = x + past + 2;
        let wide = |text: &[u8]| -> i32 { text.iter().map(|&c| width(1, c)).sum() };
        let room = WINDOW_WIDTH - from - width(1, OPEN_QUOTE) - width(1, CLOSE_QUOTE);
        let mut quoted = vec![OPEN_QUOTE];
        if wide(typed) <= room {
            quoted.extend_from_slice(typed);
        } else {
            let mut kept = typed.len();
            while kept > 0 && wide(&typed[..kept]) + wide(ELLIPSIS) > room {
                kept -= 1;
            }
            quoted.extend_from_slice(&typed[..kept]);
            quoted.extend_from_slice(ELLIPSIS);
        }
        quoted.push(CLOSE_QUOTE);
        self.draw_text(1, &quoted, (from, y), Ink::Paint)
    }

    /// Where the results' label is, its line erased and one of Find's
    /// strings drawn there in bold: where, and how wide [read out:
    /// +$45B70, +$459AE].
    fn draw_status(&mut self, form: u32, string: u16) -> Result<((i32, i32), i32), Stop> {
        let Some(mut words) = self.any_resource(*b"tSTR", string) else {
            return fault("no tSTR of Find's results");
        };
        if words.last() == Some(&0) {
            words.pop();
        }
        let index = self.object_index(form, RESULTS_LABEL)?;
        let (kind, at) = self.object(form, index)?;
        if kind != LABEL {
            return fault("Find's results with no label");
        }
        let (x, y) = (
            i32::from(self.read16(at + 2)? as i16),
            i32::from(self.read16(at + 4)? as i16),
        );
        let (past, tall) = Self::measured(1, &words)?;
        self.rectangle_in_draw([x, y, WINDOW_WIDTH - x, tall], 0, Mode::Erase)?;
        self.draw_text(1, &words, (x, y), Ink::Paint)?;
        Ok(((x, y), past))
    }

    /// The pictures a probe asked for due by now taken, of the page so
    /// far, Stop at its foot [measured: case:findsearching].
    fn pictures_while_searching(&mut self) -> Answer {
        self.spent();
        self.read_pen_requests();
        self.pictures_taken(Some(self.events.ticks))
    }

    /// What the Find form's field is given, chosen: where the form active
    /// has a field with the focus and text chosen in it, as much of that
    /// as Find keeps [measured: case:findselected#find2, "Entering text
    /// in" of a memo all chosen]; else the word last sought, if there is
    /// one [measured: case:findmemo#again, Memo Pad's list;
    /// case:findselected#find1, a memo with the focus and nothing chosen].
    /// With no form active, nothing [measured: case:findsaved, the probe's
    /// own Find]. A table's focus, the field it edits, the same
    /// [measured: case:findtable]. Another focus is not measured.
    pub(super) fn find_word_kept(&mut self, before: u32, field: u32) -> Answer {
        if before == 0 {
            return Ok(());
        }
        let focus = self.read16(before + super::forms::FOCUS)?;
        let mut word = None;
        if focus != super::forms::NO_ID {
            let (kind, at) = self.object(before, focus)?;
            // A table's, the field it edits [measured: case:findtable,
            // the Address Book's edit view].
            let focused = match kind {
                super::forms::FIELD => Some(at),
                super::tables::TABLE => self.table_editing_field(at)?,
                _ => return fault("Find over a form whose focus is neither a field's nor a table's: not measured"),
            };
            let (first, last) = match focused {
                Some(field) => self.selection(field)?,
                None => (0, 0),
            };
            if let Some(focused) = focused
                && first < last
            {
                let text = self.field_text(focused)?;
                let chosen = text.get(usize::from(first)..usize::from(last)).unwrap_or_default();
                word = Some(chosen.iter().copied().take(MAX_FIND_LENGTH).collect::<Vec<u8>>());
            }
        }
        if word.is_none()
            && let Some(kept) = self.app_preference(true, SAVED_WORD.0, SAVED_WORD.1)?
        {
            word = Some(kept.into_iter().take_while(|&c| c != 0).collect());
        }
        let Some(word) = word else {
            return Ok(());
        };
        self.set_field_text(field, &word, false)?;
        self.set_field_selection(field, (0, word.len() as u16))
    }

    /// The table of the results form, the form active.
    fn results_table(&self, form: u32) -> Result<u32, Stop> {
        if form == 0 || self.read16(form + FORM_ID)? != RESULTS_FORM {
            return fault("a Find call with no results drawn: not measured");
        }
        let index = self.object_index(form, RESULTS_TABLE)?;
        Ok(self.object(form, index)?.1)
    }

    /// `void Find(GoToParamsPtr goToP)`: Find's dialog, as the silkscreen's
    /// button opens it, a match tapped written where told [measured:
    /// case:findcalls, case:findgoto].
    pub(super) fn find_trap(&mut self) -> Answer {
        let go_to = self.arg32(0)?;
        self.find(go_to)
    }

    /// `Boolean FindStrInStr(Char const *strToSearch, Char const
    /// *strToFind, UInt16 *posP)`: the text in the caseless order's values
    /// sought for those given, where a word begins: at the start, or after
    /// a character that is neither a letter nor a digit, as `GetCharAttr`
    /// classes them; the first such place. Not found, the position left as
    /// it was [measured: case:findcalls#found].
    pub(super) fn find_str_in_str(&mut self) -> Answer {
        let text = self.string(self.arg32(0)?)?;
        let sought = self.string(self.arg32(4)?)?;
        let mapped: Vec<u8> = text
            .iter()
            .map(|&c| crate::collation::CASELESS[usize::from(c)])
            .collect();
        let found = (0..mapped.len()).find(|&start| {
            // Nothing sought is found nowhere [measured: case:dmedges].
            !sought.is_empty()
                && (start == 0 || !super::chars::alphanumeric(text[start - 1]))
                && mapped[start..].starts_with(&sought)
        });
        let looked = found.unwrap_or(text.len()) as u64;
        self.cpu.cycles += SOUGHT_CLOCKS + SOUGHT_CHARACTER_CLOCKS * looked;
        if let Some(start) = found {
            self.write16(self.arg32(8)?, start as u16)?;
        }
        self.answer_number(i32::from(found.is_some()))
    }

    /// `Boolean FindDrawHeader(FindParamsPtr findParams, Char const
    /// *title)`: the title on the next line, centred, a line either side
    /// of it, and the line counted; not full [measured:
    /// case:findcalls#results, the probe's own, Addresses', Memos' and the
    /// others']. Its place fitted to them: the text at the table's left
    /// and half its width less three and the text's; the lines five below
    /// the row's top, to three before the text and from three after it;
    /// on the page's last line as on any [measured: case:findcont#full].
    /// The page full, nothing is drawn: more to find, and full [measured:
    /// case:findpast].
    pub(super) fn find_draw_header(&mut self) -> Answer {
        let params = self.arg32(0)?;
        let mut title = self.string(self.arg32(4)?)?;
        let line = self.read16(params + LINE_NUMBER)?;
        if line >= MAX_FINDS {
            self.write(params + MORE, &[1])?;
            return self.answer_number(1);
        }
        // Continuing, " (cont.)" after the title [measured:
        // case:findcont#more].
        if self.byte(params + CONTINUATION)? != 0 {
            let Some(mut more) = self.any_resource(*b"tSTR", CONTINUED) else {
                return fault("no tSTR of Find's continued headings");
            };
            if more.last() == Some(&0) {
                more.pop();
            }
            title.extend_from_slice(&more);
        }
        let table = self.results_table(self.forms.active)?;
        let [x, y, wide, _] = self.row_rectangle(table, line)?;
        let text: i32 = title.iter().map(|&c| width(0, c)).sum();
        let left = x + (wide - 3 - text) / 2;
        let clocks = HEADER_CLOCKS + HEADER_CHARACTER_CLOCKS * title.len() as u64;
        self.cpu.cycles += clocks / 4;
        self.pictures_while_searching()?;
        self.draw_text(0, &title, (left, y), Ink::Paint)?;
        self.rectangle_in_draw([x, y + 5, left - 3 - x, 1], 0, Mode::Draw)?;
        let right = left + text + 3;
        self.rectangle_in_draw([right, y + 5, x + wide - right, 1], 0, Mode::Draw)?;
        self.set_row_usable(table, line, true, false)?;
        self.write16(params + LINE_NUMBER, line + 1)?;
        self.cpu.cycles += 3 * clocks / 4;
        self.answer_number(0)
    }

    /// `Boolean FindSaveMatch(FindParamsPtr findParams, UInt16 recordNum,
    /// UInt16 pos, UInt16 fieldNum, UInt32 appCustom, UInt16 dbCardNo,
    /// LocalID dbID)`: the match kept, the program's card and whether it
    /// is the one that called Find with it; the record kept as the last
    /// matched, the matches counted, the line not; not full [measured:
    /// case:findcalls#saved, case:findcalls#match]. A page full is not
    /// measured.
    pub(super) fn find_save_match(&mut self) -> Answer {
        let params = self.arg32(0)?;
        let (record, position, field) = (self.arg16(4)?, self.arg16(6)?, self.arg16(8)?);
        let (custom, card, db) = (self.arg32(10)?, self.arg16(14)?, self.arg32(16)?);
        let count = self.read16(params + NUM_MATCHES)?;
        let line = self.read16(params + LINE_NUMBER)?;
        // The page full: more to find, the record kept to go on from, the
        // match neither kept nor counted [measured: case:findmore#saved].
        if line >= MAX_FINDS {
            self.write(params + MORE, &[1])?;
            self.write16(params + RECORD_NUM, record)?;
            return self.answer_number(1);
        }
        if count >= MAX_FINDS {
            return fault("FindSaveMatch with every match kept: not measured");
        }
        // 0.055 ticks (six traced), and 0.14 more than ours charges to
        // draw the match after (three).
        self.cpu.cycles += 32_000;
        let at = params + MATCHES + u32::from(count) * MATCH_SIZE;
        self.write16(at, self.read16(params + APP_CARD)?)?;
        self.write32(at + 2, self.read32(params + APP_DB)?)?;
        let in_caller = self.byte(params + SEARCHED_CALLER)? == 0;
        self.write(at + 6, &[u8::from(in_caller), 0])?;
        self.write16(at + 8, card)?;
        self.write32(at + 10, db)?;
        self.write16(at + 14, record)?;
        self.write16(at + 16, position)?;
        self.write16(at + 18, field)?;
        self.write32(at + 20, custom)?;
        self.write16(params + RECORD_NUM, record)?;
        self.write16(params + NUM_MATCHES, count + 1)?;
        let table = self.results_table(self.forms.active)?;
        self.set_row_usable(table, line, true, true)?;
        self.set_item_number(table, line, count)?;
        self.answer_number(0)
    }

    /// `void FindGetLineBounds(const FindParamsType *findParams,
    /// RectanglePtr r)`: the next line's row, a pixel in from either side
    /// [measured: case:findcalls#bounds].
    pub(super) fn find_get_line_bounds(&mut self) -> Answer {
        let params = self.arg32(0)?;
        let line = self.read16(params + LINE_NUMBER)?;
        if line >= MAX_FINDS {
            return fault("FindGetLineBounds past the page: not measured");
        }
        let table = self.results_table(self.forms.active)?;
        let [x, y, wide, tall] = self.row_rectangle(table, line)?;
        let at = self.arg32(4)?;
        for (offset, value) in [(0, x + 1), (2, y), (4, wide - 2), (6, tall)] {
            self.write16(at + offset, value as i16 as u16)?;
        }
        Ok(())
    }
}
