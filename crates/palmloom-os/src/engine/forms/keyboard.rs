//! `SysKeyboardDialog`, the System's keyboard, which the writing area's
//! "abc" and "123" open over the form whose field has the focus.

use super::super::window::Mode;
use super::super::{Answer, Engine, fault};
use super::{BUTTON, CONTROL, CONTROL_STYLE, FIELD, PUSH_BUTTON, REPEATING_BUTTON};

/// The System's keyboard form.
const FORM: u16 = 10300;

/// The System's keyboards' layouts: five headers of 20 bytes, the
/// letters', the numbers' three blocks and the international's, then
/// their keys, 6 bytes each, then the labels' strings [measured:
/// case:keyboard#keyboard, drawn as they say].
const LAYOUTS: u16 = 10000;

/// The font the keys' labels are in.
const LABELS: u8 = 0;

/// The System's bitmaps of the keys that show one: backspace, tab and
/// return.
const BITMAPS: [(u8, u16); 3] = [(0x08, 10001), (0x09, 10002), (0x0A, 10003)];

/// A layout's header, as the layouts' resource has it.
struct Layout {
    left: i32,
    top: i32,
    width: i32,
    row_height: i32,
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
            row_height: i32::from(*layouts.get(header + 8)?),
            keys: word(10)? as u16 as usize,
            rows: layouts.get(header + 12..header + 16)?.try_into().ok()?,
        })
    }
}

impl Engine {
    /// The keyboard, the letters' or the numbers' [measured:
    /// case:keyboard, its trace: `SysKeyboardDialog` from `SysHandleEvent`
    /// of the key "abc" makes; the focused field's text handed to the
    /// System's form 10300's field, its insertion point there, the
    /// arrows hidden, "abc" on; the form drawn and the keys after; its own
    /// loop; Done the text handed back, the form erased and deleted, the
    /// field drawn again with its insertion point where it was left]. The
    /// numbers', the international's, the keys and the push buttons are
    /// not measured, nor a keyboard with no field focused.
    pub(in super::super) fn keyboard(&mut self, numbers: bool) -> Answer {
        if numbers {
            return fault("the numbers' keyboard: not measured");
        }
        let active = self.forms.active;
        let original = if active == 0 { None } else { self.focused_field(active)? };
        let Some(original) = original else {
            return fault("the keyboard with no field focused: not measured");
        };
        let Some(layouts) = self.any_resource(*b"tkbd", LAYOUTS) else {
            return fault("no tkbd of the keyboard's layouts");
        };
        let (draw, window) = (self.draw, self.events.active);
        self.set_insertion_enabled(false);
        self.init_form(FORM)?;
        let form = self.cpu.registers.a[0];
        let (mut field, mut done, mut abc, mut arrows) = (None, None, None, Vec::new());
        for index in 0..self.object_count(form)? {
            match self.object(form, index)? {
                (FIELD, at) => field = Some((index, at)),
                (CONTROL, at) => match self.byte(at + CONTROL_STYLE)? {
                    BUTTON => done = Some(self.read16(at)?),
                    PUSH_BUTTON if abc.is_none() => abc = Some(at),
                    REPEATING_BUTTON => arrows.push(index),
                    _ => {}
                },
                _ => {}
            }
        }
        let (Some((focus, field)), Some(done), Some(abc), &[up, down]) =
            (field, done, abc, arrows.as_slice())
        else {
            return fault("the keyboard's form not a field, Done, push buttons and two arrows");
        };
        let at = self.insertion(original);
        let dirty = self.field_dirty(original)?;
        self.set_field_max_chars(field, self.field_max_chars(original)?)?;
        self.set_field_font(field, self.field_font(original)?)?;
        self.hand_field_text(original, field)?;
        self.set_insertion(field, at)?;
        self.set_field_dirty(field, dirty)?;
        self.set_control_value(abc, true)?;
        let (top, visible, total) = self.field_lines(field)?;
        self.update_scrollers(form, (up, down), (top > 0, top + visible < total))?;
        self.events_taken_by_dialog();
        self.set_active_form(form);
        self.write16(form + super::FOCUS, focus)?;
        self.draw_form(form)?;
        self.draw_keys(&layouts, 0)?;
        self.focus_field(Some(field), None)?;
        self.set_insertion_enabled(true);
        // Its own loop, waited on until Done; the keys and anything else
        // there are not yet.
        self.pictures_later()?;
        if let Some(key) = self.button_next() {
            return fault(format!("the keyboard given key {key:#x}: not measured"));
        }
        let (x, y) = self.tap_later()?;
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        let point = (i32::from(x) - left, i32::from(y) - top);
        self.track_pen();
        if self.dialog_control_at(form, point)? != Some(done) {
            return fault("the keyboard tapped elsewhere than its Done: not measured");
        }
        let (at, dirty) = (self.insertion(field), self.field_dirty(field)?);
        self.hand_field_text(field, original)?;
        self.erase_form(form)?;
        self.delete_form(form)?;
        self.set_active_form(active);
        self.draw = draw;
        self.set_active_window(window);
        self.set_field_dirty(original, dirty)?;
        self.set_insertion(original, at)?;
        self.redraw_field(original)?;
        self.focus_field(Some(original), None)?;
        self.set_insertion_enabled(true);
        self.events_taken_by_dialog();
        Ok(())
    }

    /// A layout's keys drawn in the draw window: all of it erased; each
    /// row a line along its top, each key a line at its right edge, its
    /// inside erased and its label, its character, string or bitmap,
    /// in its middle; a line along the last row's foot.
    fn draw_keys(&mut self, layouts: &[u8], header: usize) -> Answer {
        let Some(layout) = Layout::at(layouts, header) else {
            return fault("a keyboard's layout cut short");
        };
        let rows: i32 = layout.rows.iter().map(|&count| i32::from(u8::from(count > 0))).sum();
        let height = rows * layout.row_height;
        self.rectangle_in_draw([layout.left, layout.top, layout.width, height], 0, Mode::Erase)?;
        let mut key = layout.keys;
        let right = layout.left + layout.width;
        for (row, &count) in layout.rows.iter().enumerate() {
            let top = layout.top + row as i32 * layout.row_height;
            self.line_in_draw([layout.left + 1, top, right, top], Mode::Draw)?;
            let mut x = layout.left;
            for _ in 0..count {
                let Some(bytes) = layouts.get(key..key + 6) else {
                    return fault("a keyboard's key cut short");
                };
                key += 6;
                let width = i32::from(bytes[3]);
                let left = x + 1;
                x += width;
                self.line_in_draw([x, top, x, top + layout.row_height], Mode::Draw)?;
                let inside = [left, top + 1, width - 1, layout.row_height - 1];
                self.rectangle_in_draw(inside, 0, Mode::Erase)?;
                self.draw_key_label(layouts, bytes, inside)?;
            }
        }
        let foot = layout.top + height;
        self.line_in_draw([layout.left + 1, foot, right, foot], Mode::Draw)
    }

    /// A key's label in the middle of its inside: its plain character, the
    /// string its label's offset names, or the System's bitmap of its key.
    fn draw_key_label(&mut self, layouts: &[u8], key: &[u8], [left, top, width, height]: [i32; 4]) -> Answer {
        let label = usize::from(u16::from_be_bytes([key[4], key[5]]));
        let text: Vec<u8> = match label {
            0 => vec![key[2]],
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
        let w: i32 = text.iter().map(|&c| super::super::font::width(usize::from(LABELS), c)).sum();
        let was = self.font;
        self.font = LABELS;
        let h = i32::from(self.header()?[7]);
        self.font = was;
        let ink = super::super::font::Ink::Paint;
        // A character a pixel right of the middle, a string in it
        // [measured: case:keyboard#keyboard, every letter, "cap", "shift"
        // and "space"].
        let x = left + (width - w) / 2 + i32::from(label == 0);
        self.draw_text(LABELS, &text, (x, top + (height - h) / 2), ink)
    }
}

/// Whether a pen's key opens the keyboard, and which.
pub(in super::super) fn opens(key: u16) -> Option<bool> {
    match key {
        0x0110 => Some(false),
        0x0111 => Some(true),
        _ => None,
    }
}
