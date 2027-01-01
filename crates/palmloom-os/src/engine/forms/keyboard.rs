//! `SysKeyboardDialog`, the System's keyboard, which the writing area's
//! "abc" and "123" open over the form whose field has the focus.

use super::super::window::Mode;
use super::super::{Answer, Engine, fault};
use super::{BUTTON, CONTROL, CONTROL_STYLE, FIELD, PUSH_BUTTON, REPEATING_BUTTON};

/// The System's keyboard form.
/// The clocks the keyboard takes to open, made and drawn over an empty
/// field; more on the numbers' layout; and for each character it shows.
const OPENING_CLOCKS: u64 = 2_910_000;
const NUMBERS_CLOCKS: u64 = 165_000;
const OPENING_CHARACTER_CLOCKS: u64 = 4_800;
/// The clocks from Done's lifting to the keyboard's erasing, and from
/// there to the field's insertion point on again, but for what is under
/// the keyboard put back and the field drawn, charged where they are done
/// [measured: case:keyboardclosed, its trace].
const CLOSING_CLOCKS: u64 = 100_000;
const CLOSING_LINE_CLOCKS: u64 = 174_600;
const CLOSED_CLOCKS: u64 = 391_000;
const CLOSED_LINE_CLOCKS: u64 = 89_000;
/// The clocks its keys' labels take to be drawn again.
const LABELS_CLOCKS: u64 = 1_120_000;
const FORM: u16 = 10300;

/// The System's keyboards' layouts: five headers of 20 bytes, the
/// letters', the numbers' three blocks and the international's, then
/// their keys, 6 bytes each, then the labels' strings [measured:
/// case:keyboard#keyboard, drawn as they say].
const LAYOUTS: u16 = 10000;

/// The layouts each push button shows, its headers': "abc" the letters',
/// "123" the numbers' three blocks, "Int'l" the international's
/// [measured: case:keyboardlayouts, each drawn as its headers say].
const BOARDS: [&[usize]; 3] = [&[0], &[20, 40, 60], &[80]];

/// The System's bitmaps of the keys that show one: backspace, tab and
/// return.
const BITMAPS: [(u8, u16); 3] = [(0x08, 10001), (0x09, 10002), (0x0A, 10003)];

/// A layout's header, as the layouts' resource has it.
struct Layout {
    left: i32,
    top: i32,
    width: i32,
    height: i32,
    row_height: i32,
    font: u8,
    keys: usize,
    rows: [u8; 4],
}

impl Layout {
    fn at(layouts: &[u8], header: usize) -> Option<Self> {
        let word = |at: usize| -> Option<i32> {
            let bytes = layouts.get(header + at..header + at + 2)?;
            Some(i32::from(i16::from_be_bytes([bytes[0], bytes[1]])))
        };
        Some(Self {
            left: word(0)?,
            top: word(2)?,
            width: word(4)?,
            height: word(6)?,
            row_height: i32::from(*layouts.get(header + 8)?),
            font: *layouts.get(header + 9)?,
            keys: word(10)? as u16 as usize,
            rows: layouts.get(header + 12..header + 16)?.try_into().ok()?,
        })
    }
}

impl Engine {
    /// `void SysKeyboardDialog(KeyboardType kbd)`: on the letters' layout,
    /// of 1 the numbers', of 2 the international one, or of 0xFF the
    /// default [measured: case:graffitihelpcalls, case:keyboards]. Another
    /// is past the layouts.
    pub(in super::super) fn sys_keyboard_dialog(&mut self) -> Answer {
        // Nothing where the form's window is not the active one, as before
        // the program has taken the event that makes it so [read out:
        // +$47850; measured: case:graffitihelpcalls].
        if !self.window_entered(self.forms.active) {
            return Ok(());
        }
        match self.byte(self.cpu.registers.sp())? {
            kind @ (0..=2 | DEFAULT) => self.keyboard(kind),
            kind => fault(format!("SysKeyboardDialog of keyboard {kind}: not measured")),
        }
    }

    /// The keyboard: the letters', 0, the numbers', 1, or the
    /// international, 2; by default, the numbers' for a field that is
    /// numeric or under Graffiti's num lock, else the letters' [read out:
    /// Palm III ROM 3.0 +$4791C; measured: case:keyboards]. [measured:
    /// case:keyboard, its trace: `SysKeyboardDialog` from `SysHandleEvent`
    /// of the key "abc" makes; the focused field's text handed to the
    /// System's form 10300's field, its insertion point there, the
    /// arrows hidden, "abc" on; the form drawn and the keys after; its own
    /// loop; Done the text handed back, the form erased and deleted, the
    /// field drawn again with its insertion point where it was left]; its
    /// keys and push buttons [measured: case:keyboardtype,
    /// case:keyboardlayouts].
    pub(in super::super) fn keyboard(&mut self, kind: u8) -> Answer {
        let active = self.forms.active;
        let original = if active == 0 { None } else { self.focused_field(active)? };
        // No field focused, nothing but a sound, which ours does not make
        // [measured: case:keyboardnumbers#nofield, Memo Pad's list, its
        // trace: `FrmGetFocus`, `SndPlaySystemSound`].
        let Some(original) = original else {
            return Ok(());
        };
        // Nor for one that cannot be edited, or not usable, the
        // Calculator's display one [read out: +$478CC; measured:
        // case:calcabc].
        if !self.takes_focus(original)? {
            return Ok(());
        }
        let Some(layouts) = self.any_resource(*b"tkbd", LAYOUTS) else {
            return fault("no tkbd of the keyboard's layouts");
        };
        let (draw, shifted) = (self.draw, self.graffiti[2]);
        self.insertion_enable(false)?;
        let opened = self.cpu.cycles;
        self.init_form(FORM)?;
        let form = self.cpu.registers.a[0];
        let Some((focus, field, done, buttons, (up, down))) = self.keyboard_objects(form)? else {
            return fault("the keyboard's form not a field, Done, push buttons and two arrows");
        };
        self.keyboard_field_from(original, field)?;
        // "123" below the screen opens it on the numbers' layout, its push
        // button on [measured: case:keyboardnumbers#numbers].
        let (mut board, mut state) = self.keyboard_opened(kind, original)?;
        self.set_control_value(buttons[board].1, true)?;
        let (top, visible, total) = self.field_lines(field)?;
        self.update_scrollers(form, (up, down), (u8::from(top > 0), u8::from(top + visible < total)))?;
        self.events_taken_by_dialog();
        self.set_active_form(form)?;
        self.write16(form + super::FOCUS, focus)?;
        self.draw_form(form)?;
        self.draw_board(&layouts, board, state)?;
        self.invert_modifier(&layouts, board, state)?;
        // Made and drawn in 17.7 ticks over an empty field, the numbers'
        // layout in one more (graffitihelpcalls'); in 22.1 over Memo Pad's
        // first memo (keyboardshiftcap's), what its text shown takes to
        // draw; from the field's insertion point taken away to the
        // keyboard's turned on: traced.
        let shown = total.saturating_sub(top).min(visible);
        let characters = self.field_text(field)?.len() * shown / total.max(1);
        let layout = if board == 0 { 0 } else { NUMBERS_CLOCKS };
        let opening = OPENING_CLOCKS + layout + OPENING_CHARACTER_CLOCKS * characters as u64;
        self.cpu.cycles = self.cpu.cycles.max(opened + opening);
        self.focus_field(Some(field), None)?;
        self.insertion_enable(true)?;
        // Its own loop, until Done.
        loop {
            if self.dialog_left_over()? {
                break;
            }
            // Keys typed go into its text [measured: case:dialogkeys].
            if self.keys_typed()? {
                for [key, _, _] in self.keys_queued() {
                    self.field_key(field, key)?;
                }
                continue;
            }
            self.pictures_later()?;
            // Graffiti written does nothing [measured: case:keyboardwrite,
            // a tap, a stroke and N's after the keyboard opened].
            if self.writing_later(false)? {
                continue;
            }
            if let Some(key) = self.button_next() {
                if self.keyboard_page(form, field, (up, down), key)? {
                    break;
                }
                continue;
            }
            let (x, y) = self.tap_later()?;
            if self.keyboard_menu(form, field, (up, down), (x, y))? {
                continue;
            }
            let ([left, top, width, height], _) = self.window_rectangles(form)?;
            let point = (i32::from(x) - left, i32::from(y) - top);
            // As the window events of its leaving say [measured:
            // case:dialogsleft4#keyboard].
            self.set_last_point((point.0 as i16, point.1 as i16));
            // A pixel left of its window, its row's first key; further
            // left, or right of it, nothing [measured:
            // case:keyboardsides, q, tab, cap and shift at x 1; nothing at
            // x 0, 158 and 159].
            if let Some(key) = key_at(&layouts, board, point) {
                state = self.key_tapped(&layouts, board, form, field, (up, down), key, state)?;
                continue;
            }
            if self.keyboard_outside((x, y), point, (width, height))? {
                continue;
            }
            if self.keyboard_field_tapped(field, point, (left, top))? {
                continue;
            }
            if self.keyboard_left(x, y)? {
                break;
            }
            if self.keyboard_arrow(form, field, (up, down), point)? {
                continue;
            }
            let pushed = self.push_button_at(&buttons, point)?;
            let tapped = if pushed.is_some() { None } else { self.dialog_control_at(form, point)? };
            if tapped == Some(done) {
                break;
            }
            // A push button, another layout's: it on and the one before
            // off, the layout before erased, block by block, and its drawn
            // [measured: case:keyboardlayouts, "123", "Int'l" and "abc"].
            // Its title's "i": its Tips, then back to the keyboard as it was
            // [measured: case:keyboardhelp#tips, #back]. Nothing else does
            // anything: the rest of its title, and the space between its
            // controls [measured: case:keyboardtaps#blank, #title].
            let Some(next) = pushed else {
                if tapped.is_some() {
                    return fault("the keyboard's control tapped: not measured");
                }
                if self.dialog_help(form, point)? && self.stop_queued() {
                    break;
                }
                continue;
            };
            // Its own does nothing [measured: case:keyboardswitch#own] but
            // put the shift or cap off [measured: case:corpus/heldkeyboard];
            // another, with the shift or cap on, puts it off, its layout
            // drawn plain and plain when it is back [measured:
            // case:keyboardswitch#numbers, #letters, #typed, a lower-case
            // q; #cap numbers, #cap typed].
            self.switch_board(&layouts, (buttons[board].1, buttons[next].1), (board, next), state)?;
            board = next;
            state = Modifier::None;
        }
        self.keyboard_closed((form, field), (active, original), draw, shifted)
    }

    /// A tap its own menu takes, Edit's without the keyboard, and whether
    /// it was [measured: case:corpus/crosskeyboard]: its text changed by
    /// an item, the arrows as it is now [read out: +$4710E].
    fn keyboard_menu(
        &mut self,
        form: u32,
        field: u32,
        arrows: (u16, u16),
        tapped: (i16, i16),
    ) -> Result<bool, super::super::Stop> {
        if !self.dialog_menu(form, tapped)? {
            return Ok(false);
        }
        if !self.menu_showing()? {
            let (top, visible, total) = self.field_lines(field)?;
            self.update_scrollers(form, arrows, (u8::from(top > 0), u8::from(top + visible < total)))?;
        }
        Ok(true)
    }

    /// An item of a dialog's menu, the keyboard's own numbered from 100,
    /// Undo to Select All, as the system's Edit menu numbers it [read out:
    /// Palm III ROM 3.0 +$4724A; measured: case:corpus/kbmenuitems].
    pub(super) fn keyboard_item(&self, form: u32, item: u16) -> Result<u16, super::super::Stop> {
        const ITEMS: std::ops::RangeInclusive<u16> = 100..=104;
        let own = self.read16(form + super::FORM_ID)? == FORM && ITEMS.contains(&item);
        Ok(if own { item - ITEMS.start() + super::super::fields::EDIT_UNDO } else { item })
    }

    /// Applications, or the Calculator's button, tapped, the program asked
    /// to stop: whether one was, the keyboard to close as by Done
    /// [measured: case:keyboardwrite#end].
    fn keyboard_left(&mut self, x: i16, y: i16) -> Result<bool, super::super::Stop> {
        use super::super::system::{on_applications, on_calculator};
        if !on_applications(x, y) && !on_calculator(x, y) {
            return Ok(false);
        }
        self.track_pen();
        self.take_pen_up();
        self.left_by_button(x, y)?;
        Ok(true)
    }

    /// The keyboard put away: its text handed back to the field it was
    /// opened for, it erased and deleted, the form before active again,
    /// and that field drawn again with its insertion point where the
    /// keyboard's was.
    fn keyboard_closed(
        &mut self,
        (form, field): (u32, u32),
        (active, original): (u32, u32),
        draw: u32,
        shifted: bool,
    ) -> Answer {
        // Done: the keyboard erased a little after the pen lifts, more for
        // each line of its text, and the field's insertion point on again
        // some after that, more for each line it shows [measured:
        // case:keyboardclosed, case:keyboardpage, their traces].
        let (_, _, total) = self.field_lines(field)?;
        self.cpu.cycles += CLOSING_CLOCKS + CLOSING_LINE_CLOCKS * total.saturating_sub(1) as u64;
        let (at, dirty) = (self.insertion(field), self.field_dirty(field)?);
        self.hand_field_text(field, original)?;
        // The window events of its leaving are the program's to take, and
        // its form's window not active till then [measured:
        // case:graffitihelpcalls].
        self.events_taken_by_dialog();
        self.erase_form(form)?;
        self.delete_form(form)?;
        self.set_active_form(active)?;
        self.draw = draw;
        self.set_field_dirty(original, dirty)?;
        // Of a field of dynamic size now of more lines or fewer, its height's
        // event queued, it drawn from its first line and not scrolled to
        // the insertion point, which is put once it has the focus [read
        // out: Palm III ROM 3.0 +$47B66, +$47BAC; measured:
        // case:keyboardheight]. Else its change told, a `fldChangedEvent` queued [measured:
        // case:keyboardscroll#done, its trace: `FldSendChangeNotification`
        // after `FldDrawField`, Memo Pad's scroll bar set by it].
        let resized = self.keyboard_changed_height(original, at)?;
        if resized {
            self.redraw_field(original)?;
        } else {
            self.set_insertion(original, at)?;
            self.redraw_field(original)?;
            self.queue_field_changed(original)?;
        }
        let (top, visible, total) = self.field_lines(original)?;
        let shown = total.saturating_sub(top).min(visible);
        self.cpu.cycles += CLOSED_CLOCKS + CLOSED_LINE_CLOCKS * shown as u64;
        self.focus_field(Some(original), None)?;
        if resized {
            self.point_put(original, at)?;
        }
        // Graffiti's shift as it was, its arrow not drawn again [measured:
        // case:dialogkeyboard#back, no arrow; #written, i a capital].
        self.graffiti[2] = shifted;
        self.insertion_enable(true)
    }

    /// A key tapped [measured: case:keyboard#typed, its trace]: its inside
    /// inverted as the pen goes down; lifted on it, a click; a character's
    /// key inverted back, the character the shift's, cap's or plain one,
    /// given to the field as a key, the shift going off after, every label
    /// drawn plain again first; the shift or cap key on, every label drawn
    /// again as it says, the key left inverted; cap again, off. The arrows
    /// set after a key. Tab and return given as the keys they are, as in
    /// the field [measured: case:keyboardlayouts]. Dragged off
    /// its key and lines, it is drawn plain, and inverted again back on it;
    /// lifted off it, nothing is typed [read out: +$46F64 to +$47044;
    /// measured: case:keyboarddrag].
    #[allow(clippy::too_many_arguments)]
    fn key_tapped(
        &mut self,
        layouts: &[u8],
        board: usize,
        form: u32,
        field: u32,
        (up, down): (u16, u16),
        key: Key,
        state: Modifier,
    ) -> Result<Modifier, super::super::Stop> {
        self.rectangle_in_draw(key.inside, 0, Mode::Invert)?;
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        let mut on = true;
        for (tick, (x, y)) in self.drag_timed() {
            let [key_left, key_top, width, height] = key.inside;
            let within = (key_left - 1..key_left + width).contains(&(x - left))
                && (key_top - 1..=key_top + height).contains(&(y - top));
            if within != on {
                self.pictures_taken(Some(tick.saturating_sub(1)))?;
                if tick > self.events.ticks {
                    self.woken_at(tick);
                }
                self.rectangle_in_draw(key.inside, 0, Mode::Invert)?;
                on = within;
            }
        }
        if let Some(until) = self.pen_until() {
            self.pictures_taken(Some(until.saturating_sub(1)))?;
        }
        self.track_pen();
        if !on {
            return Ok(state);
        }
        // The shift again, off; the shift under cap, both; cap under the
        // shift, cap alone; the shift under both, cap alone; cap under
        // both, neither [measured: case:keyboardshiftcap#twice, #capshift,
        // #shiftcap, #bothshift, #bothcap].
        let after = match (key.bytes[2], state) {
            (SHIFT_KEY, Modifier::None) => Modifier::Shift,
            (SHIFT_KEY, Modifier::Cap) => Modifier::CapShift,
            (CAP_KEY, Modifier::None | Modifier::Shift) | (SHIFT_KEY, Modifier::CapShift) => Modifier::Cap,
            (SHIFT_KEY, Modifier::Shift) | (CAP_KEY, Modifier::Cap | Modifier::CapShift) => Modifier::None,
            _ => {
                self.rectangle_in_draw(key.inside, 0, Mode::Invert)?;
                let character = state.character(key.bytes);
                // A key under both, cap kept [measured:
                // case:keyboardshiftcap#w].
                let after = match state {
                    Modifier::Shift => Modifier::None,
                    Modifier::CapShift => Modifier::Cap,
                    _ => state,
                };
                if after != state {
                    self.draw_labels(layouts, board, after)?;
                }
                self.field_key(field, u16::from(character))?;
                let (top, visible, total) = self.field_lines(field)?;
                self.update_scrollers(form, (up, down), (u8::from(top > 0), u8::from(top + visible < total)))?;
                return Ok(after);
            }
        };
        self.draw_labels(layouts, board, after)?;
        Ok(after)
    }

    /// Every key's label drawn again as the shift or cap says, each key's
    /// inside erased first, the lines left; the shift or cap key, on,
    /// inverted after. Of the letters, in 6.8 ticks (keyboardshiftcap's
    /// insertion point turned that long after a shift's tap is lifted, and
    /// after a letter's under the shift: traced).
    fn draw_labels(&mut self, layouts: &[u8], board: usize, state: Modifier) -> Answer {
        self.cpu.cycles += LABELS_CLOCKS;
        for key in board_keys(layouts, board) {
            self.rectangle_in_draw(key.inside, 0, Mode::Erase)?;
            self.draw_key_label(layouts, &key, state)?;
        }
        self.invert_modifier(layouts, board, state)
    }

    /// The keyboard's form's objects: its field's index and the field, Done's
    /// id, its push buttons' ids and controls, and its arrows' indexes.
    #[allow(clippy::type_complexity)]
    fn keyboard_objects(
        &self,
        form: u32,
    ) -> Result<Option<(u16, u32, u16, Vec<(u16, u32)>, (u16, u16))>, super::super::Stop> {
        let (mut field, mut done, mut buttons, mut arrows) = (None, None, Vec::new(), Vec::new());
        for index in 0..self.object_count(form)? {
            match self.object(form, index)? {
                (FIELD, at) => field = Some((index, at)),
                (CONTROL, at) => match self.byte(at + CONTROL_STYLE)? {
                    BUTTON => done = Some(self.read16(at)?),
                    PUSH_BUTTON => buttons.push((self.read16(at)?, at)),
                    REPEATING_BUTTON => arrows.push(index),
                    _ => {}
                },
                _ => {}
            }
        }
        let (Some((focus, field)), Some(done), 3, &[up, down]) =
            (field, done, buttons.len(), arrows.as_slice())
        else {
            return Ok(None);
        };
        Ok(Some((focus, field, done, buttons, (up, down))))
    }

    /// The layout the keyboard opens on, and its shift and cap: Graffiti's
    /// shift on, the keyboard's, its labels shifted; caps lock, its cap
    /// [read out: Palm III ROM 3.0 +$4790C, +$47946; measured:
    /// case:dialogkeyboard#keyboard, a name's field empty;
    /// case:keyboards#shift opened, #caps lock opened].
    fn keyboard_opened(&self, kind: u8, original: u32) -> Result<(usize, Modifier), super::super::Stop> {
        let [caps, locked, shifted] = self.graffiti;
        let numbered = self.events.graffiti.numbered;
        let numeric = self.field_attr(original)? & super::super::fields::NUMERIC != 0;
        let state = match (shifted, caps && !numbered) {
            (true, true) => Modifier::CapShift,
            (true, false) => Modifier::Shift,
            (false, true) => Modifier::Cap,
            (false, false) => Modifier::None,
        };
        let numbers = numeric || locked || numbered;
        let board = if kind == DEFAULT { usize::from(numbers) } else { usize::from(kind) };
        Ok((board, state))
    }

    /// Its field given the text of the one it was opened for, and its
    /// insertion point, dirtiness, longest text and font.
    fn keyboard_field_from(&mut self, original: u32, field: u32) -> Answer {
        let at = self.insertion(original);
        let dirty = self.field_dirty(original)?;
        self.set_field_max_chars(field, self.field_max_chars(original)?)?;
        self.set_field_font(field, self.field_font(original)?)?;
        // Its attributes, but shown, focused and growing: a single line,
        // numeric, underlined [read out: Palm III ROM 3.0 +$473A8;
        // measured: case:dialogkeyboard#keyboard, a category's name;
        // case:keyboards#numeric opened].
        let taken = self.field_attr(original)?;
        for bit in (0..16).map(|bit| 1 << bit).filter(|bit| OWN & bit == 0) {
            self.set_field_attr(field, bit, taken & bit != 0)?;
        }
        self.hand_field_text(original, field)?;
        self.set_insertion(field, at)?;
        self.set_field_dirty(field, dirty)?;
        Ok(())
    }

    /// A tap above or below its window, nothing [measured:
    /// case:keyboardedges#above, #below], or left or right of it, or by
    /// its corners [measured: case:keyboardsides], and whether it was.
    fn keyboard_outside(
        &mut self,
        (x, y): (i16, i16),
        point: (i32, i32),
        (width, height): (i32, i32),
    ) -> Result<bool, super::super::Stop> {
        if (!(0..height).contains(&point.1) || !(0..width).contains(&point.0))
            && !super::super::system::on_applications(x, y)
            && !super::super::system::on_calculator(x, y)
            && y < 160
        {
            self.track_pen();
            return Ok(true);
        }
        Ok(false)
    }

    /// The hard buttons' up and down, the page keys: six lines each, the
    /// field showing four [measured: case:keyboardpage, up twice and down,
    /// from a field's fifteenth line]; where fewer are that way, as many
    /// as there are, and none, nothing [measured: case:keyboardpage2, down
    /// at the end, up from the third line and at the top]. Date Book's,
    /// the keyboard closed as by Done, the key going on to launch Date
    /// Book [measured: case:keyboardbutton, Memo Pad stopped]: true. Any
    /// other key, not measured.
    fn keyboard_page(&mut self, form: u32, field: u32, arrows: (u16, u16), key: u16) -> Result<bool, super::super::Stop> {
        use super::super::events::{PAGE_DOWN, PAGE_UP};
        const LINES: usize = 6;
        if key != PAGE_UP && key != PAGE_DOWN {
            return self.button_ends(key);
        }
        // Its menu showing, closed, the key its form's still [measured:
        // case:corpus/kbmenuother, its trace].
        self.menu_left_by_key()?;
        let (top, visible, total) = self.field_lines(field)?;
        let downward = key == PAGE_DOWN;
        let room = if downward { total.saturating_sub(top + visible) } else { top };
        if room == 0 {
            return Ok(false);
        }
        self.scroll_field(field, room.min(LINES) as u16, downward)?;
        let (top, visible, total) = self.field_lines(field)?;
        self.update_scrollers(form, arrows, (u8::from(top > 0), u8::from(top + visible < total)))?;
        Ok(false)
    }

    /// Its field's arrows: a line its way, the arrows set again [measured:
    /// case:keyboardscroll#up, #up2, #down, one line each]; the pen
    /// followed up, and whether one was tapped.
    fn keyboard_arrow(
        &mut self,
        form: u32,
        field: u32,
        (up, down): (u16, u16),
        point: (i32, i32),
    ) -> Result<bool, super::super::Stop> {
        // Hidden, where there is nothing to scroll, nothing [measured:
        // case:keyboardedges#arrow, #arrow2].
        for index in [up, down] {
            let (_, at) = self.object(form, index)?;
            let [left, top, width, height] = self.rect_at(at + 2)?;
            if (left..left + width).contains(&point.0)
                && (top..top + height).contains(&point.1)
                && self.control_attr(at)? & super::USABLE == 0
            {
                self.track_pen();
                return Ok(true);
            }
        }
        let Some((index, enabled)) = self.help_arrow_at(form, (up, down), point)? else {
            self.dialog_held(form, point)?;
            return Ok(false);
        };
        // Gray, nothing [measured: case:keyboardarrows#gray]; held, a line
        // for each repeat as it comes [measured: case:keyboardarrows#held,
        // case:keyboardhold].
        if !enabled {
            self.track_pen();
            return Ok(true);
        }
        let (_, arrow) = self.object(form, index)?;
        self.repeat_held(form, arrow, super::Acted::AsItComes, |engine| {
            engine.scroll_field(field, 1, index == down)?;
            let (top, visible, total) = engine.field_lines(field)?;
            engine.update_scrollers(form, (up, down), (u8::from(top > 0), u8::from(top + visible < total)))
        })?;
        Ok(true)
    }

    /// Its field tapped or dragged over as any field is, if the pen came
    /// down in it [measured: case:keyboardtaps#field, #typed].
    fn keyboard_field_tapped(
        &mut self,
        field: u32,
        point: (i32, i32),
        (left, top): (i32, i32),
    ) -> Result<bool, super::super::Stop> {
        let [x, y, width, height] = self.rect_at(field + 2)?;
        if !((x..x + width).contains(&point.0) && (y..y + height).contains(&point.1)) {
            return Ok(false);
        }
        let (ux, uy) = self.track_pen();
        self.field_dragged(field, point, (i32::from(ux) - left, i32::from(uy) - top))?;
        Ok(true)
    }

    /// Which of the keyboard's push buttons is under a point, if one is.
    fn push_button_at(
        &self,
        buttons: &[(u16, u32)],
        (x, y): (i32, i32),
    ) -> Result<Option<usize>, super::super::Stop> {
        for (index, &(_, at)) in buttons.iter().enumerate() {
            let [left, top, width, height] = self.rect_at(at + 2)?;
            if (left..left + width).contains(&x) && (top..top + height).contains(&y) {
                return Ok(Some(index));
            }
        }
        Ok(None)
    }

    /// Another push button's layout: the one on before off, the other
    /// on, the layout before erased block by block, the other's drawn. Its
    /// own, its labels drawn plain where the shift or cap was on.
    fn switch_board(
        &mut self,
        layouts: &[u8],
        (off, on): (u32, u32),
        (board, next): (usize, usize),
        state: Modifier,
    ) -> Answer {
        if next == board {
            return if state == Modifier::None { Ok(()) } else { self.draw_labels(layouts, board, Modifier::None) };
        }
        self.set_control_value(off, false)?;
        self.set_control_value(on, true)?;
        for &header in BOARDS[board] {
            if let Some(layout) = Layout::at(layouts, header) {
                self.rectangle_in_draw([layout.left, layout.top, layout.width, layout.height], 0, Mode::Erase)?;
            }
        }
        self.draw_board(layouts, next, Modifier::None)
    }

    /// A push button's layouts drawn, block by block.
    fn draw_board(&mut self, layouts: &[u8], board: usize, state: Modifier) -> Answer {
        for &header in BOARDS[board] {
            self.draw_keys(layouts, header, state)?;
        }
        Ok(())
    }

    /// The shift or cap key inverted, whichever is on.
    fn invert_modifier(&mut self, layouts: &[u8], board: usize, state: Modifier) -> Answer {
        // Both on, both inverted [measured: case:keyboardshiftcap#capshift].
        let on: &[u8] = match state {
            Modifier::None => return Ok(()),
            Modifier::Shift => &[SHIFT_KEY],
            Modifier::Cap => &[CAP_KEY],
            Modifier::CapShift => &[CAP_KEY, SHIFT_KEY],
        };
        for key in board_keys(layouts, board) {
            if on.contains(&key.bytes[2]) {
                self.rectangle_in_draw(key.inside, 0, Mode::Invert)?;
            }
        }
        Ok(())
    }

    /// A layout's keys drawn in the draw window [measured:
    /// case:keyboardlayouts, its trace]: all of it erased; each row a line
    /// along its top, each key a line at its right edge, its inside erased
    /// and its label, its character, string or bitmap, in its middle; a
    /// line along the last row's foot and one down its left edge, and its
    /// top right corner's pixel erased.
    fn draw_keys(&mut self, layouts: &[u8], header: usize, state: Modifier) -> Answer {
        let Some(layout) = Layout::at(layouts, header) else {
            return fault("a keyboard's layout cut short");
        };
        let (left, width, rh) = (layout.left, layout.width, layout.row_height);
        self.rectangle_in_draw([left, layout.top, width, layout.height], 0, Mode::Erase)?;
        let all = keys(layouts, header);
        let mut index = 0;
        for (row, &count) in layout.rows.iter().enumerate() {
            let top = layout.top + row as i32 * rh;
            self.line_in_draw([left + 1, top, left + width - 2, top], Mode::Draw)?;
            for key in all.iter().skip(index).take(usize::from(count)) {
                let right = key.inside[0] + key.inside[2];
                self.line_in_draw([right, top, right, top + rh - 1], Mode::Draw)?;
                self.rectangle_in_draw(key.inside, 0, Mode::Erase)?;
                self.draw_key_label(layouts, key, state)?;
            }
            index += usize::from(count);
        }
        let foot = layout.top + 4 * rh;
        self.line_in_draw([left + 1, foot, left + width - 2, foot], Mode::Draw)?;
        self.line_in_draw([left, layout.top + 1, left, foot - 1], Mode::Draw)?;
        let corner = left + width - 1;
        self.line_in_draw([corner, layout.top, corner, layout.top], Mode::Erase)
    }

    /// A key's label in the middle of its inside: its plain character, the
    /// string its label's offset names, or the System's bitmap of its key.
    fn draw_key_label(&mut self, layouts: &[u8], key: &Key, state: Modifier) -> Answer {
        let [left, top, width, height] = key.inside;
        let (font, key) = (key.font, &key.bytes);
        let label = usize::from(u16::from_be_bytes([key[4], key[5]]));
        let text: Vec<u8> = match label {
            0 => vec![state.character(*key)],
            1..=0xFF => {
                let Some(&(_, id)) = BITMAPS.iter().find(|&&(c, _)| usize::from(c) == label) else {
                    return fault(format!("a keyboard key's label {label}: not measured"));
                };
                let Some(bitmap) = self.any_resource(*b"Tbmp", id) else {
                    return fault(format!("no Tbmp {id} of a keyboard's key"));
                };
                let size = |at: usize| i32::from(u16::from_be_bytes([bitmap[at], bitmap[at + 1]]));
                let (w, h) = (size(0), size(2));
                // [measured: case:keyboard#keyboard, tab 1 in, backspace
                // 7 and return 2.]
                let x = left + (width + 1 - w) / 2 - 1;
                return self.draw_bitmap_bytes(&bitmap, (x, top + (height - h) / 2));
            }
            _ => layouts.get(label..).unwrap_or_default().iter().take_while(|&&c| c != 0).copied().collect(),
        };
        let w: i32 = text.iter().map(|&c| super::super::font::width(usize::from(font), c)).sum();
        let was = self.font;
        self.font = font;
        let h = i32::from(self.header()?[7]);
        self.font = was;
        let ink = super::super::font::Ink::Paint;
        // A character a pixel right of the middle, a string in it
        // [measured: case:keyboard#keyboard, every letter, "cap", "shift"
        // and "space"].
        let x = left + (width - w) / 2 + i32::from(label == 0);
        self.draw_text(font, &text, (x, top + (height - h) / 2), ink)
    }
}

/// The keys' characters that are not: the shift and cap keys
/// [measured: case:keyboard, the layouts' 2 and 1, each to its label].
const SHIFT_KEY: u8 = 2;
const CAP_KEY: u8 = 1;

/// The shift or cap on, both, or neither.
#[derive(Clone, Copy, PartialEq, Eq)]
enum Modifier {
    Shift,
    Cap,
    None,
    CapShift,
}

impl Modifier {
    /// A key's character under it, of its shifted, capital and plain
    /// ones. Both on, a letter's plain one, another key's shifted one
    /// [measured: case:keyboardshiftcap#capshift, its labels, and #w, w
    /// typed].
    fn character(self, [shifted, capital, plain, ..]: [u8; 6]) -> u8 {
        match self {
            Self::Cap => capital,
            Self::None => plain,
            Self::CapShift if capital != plain => plain,
            Self::Shift | Self::CapShift => shifted,
        }
    }
}

/// A key of a layout: where its bytes are, them, and its inside.
#[derive(Clone, Copy)]
struct Key {
    bytes: [u8; 6],
    inside: [i32; 4],
    font: u8,
}

/// A layout's keys, row by row.
fn keys(layouts: &[u8], header: usize) -> Vec<Key> {
    let Some(layout) = Layout::at(layouts, header) else {
        return Vec::new();
    };
    let mut all = Vec::new();
    let mut offset = layout.keys;
    for (row, &count) in layout.rows.iter().enumerate() {
        let top = layout.top + row as i32 * layout.row_height;
        let mut x = layout.left;
        for _ in 0..count {
            let Some(bytes) = layouts.get(offset..offset + 6).and_then(|b| <[u8; 6]>::try_from(b).ok()) else {
                return all;
            };
            let width = i32::from(bytes[3]);
            let inside = [x + 1, top + 1, width - 1, layout.row_height - 1];
            all.push(Key { bytes, inside, font: layout.font });
            x += width;
            offset += 6;
        }
    }
    all
}

/// A push button's layouts' keys.
fn board_keys(layouts: &[u8], board: usize) -> Vec<Key> {
    BOARDS[board].iter().flat_map(|&header| keys(layouts, header)).collect()
}

/// The key under a point of the keyboard's window, within its blocks of
/// keys: its inside and the lines at its left and below it, a top row's
/// above it too [read out: +$46F2E to +$46F60, +$46826 to +$4693A;
/// measured: case:keysedge].
fn key_at(layouts: &[u8], board: usize, (x, y): (i32, i32)) -> Option<Key> {
    let within = |block: Layout| {
        (block.left..block.left + block.width).contains(&x) && (block.top..block.top + block.height).contains(&y)
    };
    if !BOARDS[board].iter().filter_map(|&header| Layout::at(layouts, header)).any(within) {
        return None;
    }
    board_keys(layouts, board).into_iter().find(|key| {
        let [left, top, width, height] = key.inside;
        (left - 1..left + width).contains(&x) && y <= top + height
    })
}

/// A field's attributes that are its own state: shown, focused, growing.
const OWN: u16 = 0x4C00;

/// The keyboard asked for by no layout of its own.
pub(in super::super) const DEFAULT: u8 = 0xFF;

/// Whether a key opens the keyboard, and which: by default,
/// `keyboardChr`, or the pen's "abc" and "123" [read out: Palm III ROM
/// 3.0 +$6D4A to +$6D6C].
pub(in super::super) fn opens(key: u16) -> Option<u8> {
    match key {
        0x0109 => Some(DEFAULT),
        0x0110 => Some(0),
        0x0111 => Some(1),
        _ => None,
    }
}
