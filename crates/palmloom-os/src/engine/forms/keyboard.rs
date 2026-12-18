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
        let mut state = Modifier::None;
        self.draw_keys(&layouts, 0, state)?;
        self.focus_field(Some(field), None)?;
        self.set_insertion_enabled(true);
        // Its own loop, until Done.
        loop {
            self.pictures_later()?;
            if let Some(key) = self.button_next() {
                return fault(format!("the keyboard given key {key:#x}: not measured"));
            }
            let (x, y) = self.tap_later()?;
            let ([left, top, _, _], _) = self.window_rectangles(form)?;
            let point = (i32::from(x) - left, i32::from(y) - top);
            if let Some(key) = key_at(&layouts, 0, point) {
                state = self.key_tapped(&layouts, form, field, (up, down), key, state)?;
                continue;
            }
            self.track_pen();
            if self.dialog_control_at(form, point)? != Some(done) {
                return fault("the keyboard tapped elsewhere than its keys and Done: not measured");
            }
            break;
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

    /// A key tapped [measured: case:keyboard#typed, its trace]: its inside
    /// inverted as the pen goes down; lifted on it, a click; a character's
    /// key inverted back, the character the shift's, cap's or plain one,
    /// given to the field as a key, the shift going off after, every label
    /// drawn plain again first; the shift or cap key on, every label drawn
    /// again as it says, the key left inverted; cap again, off. The arrows
    /// set after a key. Lifted off the key, the shift under cap and cap
    /// under the shift, and the tab and return keys are not measured.
    fn key_tapped(
        &mut self,
        layouts: &[u8],
        form: u32,
        field: u32,
        (up, down): (u16, u16),
        key: Key,
        state: Modifier,
    ) -> Result<Modifier, super::super::Stop> {
        self.rectangle_in_draw(key.inside, 0, Mode::Invert)?;
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        let (x, y) = self.track_pen();
        let lifted = (i32::from(x) - left, i32::from(y) - top);
        if key_at(layouts, 0, lifted).map(|on| on.offset) != Some(key.offset) {
            return fault("a keyboard key lifted off: not measured");
        }
        let [shifted, capital, plain] = [key.bytes[0], key.bytes[1], key.bytes[2]];
        let after = match (plain, state) {
            (SHIFT_KEY, Modifier::None) => Modifier::Shift,
            (CAP_KEY, Modifier::None) => Modifier::Cap,
            (CAP_KEY, Modifier::Cap) => Modifier::None,
            (SHIFT_KEY | CAP_KEY, _) => return fault("the shift and cap keys together: not measured"),
            (0x09 | 0x0A, _) => return fault("the keyboard's tab or return key: not measured"),
            _ => {
                self.rectangle_in_draw(key.inside, 0, Mode::Invert)?;
                let character = match state {
                    Modifier::Shift => shifted,
                    Modifier::Cap => capital,
                    Modifier::None => plain,
                };
                let after = if state == Modifier::Shift { Modifier::None } else { state };
                if after != state {
                    self.draw_labels(layouts, 0, after)?;
                }
                self.field_key(field, u16::from(character))?;
                let (top, visible, total) = self.field_lines(field)?;
                self.update_scrollers(form, (up, down), (top > 0, top + visible < total))?;
                return Ok(after);
            }
        };
        self.draw_labels(layouts, 0, after)?;
        Ok(after)
    }

    /// Every key's label drawn again as the shift or cap says, each key's
    /// inside erased first, the lines left; the shift or cap key, on,
    /// inverted after.
    fn draw_labels(&mut self, layouts: &[u8], header: usize, state: Modifier) -> Answer {
        for key in keys(layouts, header) {
            self.rectangle_in_draw(key.inside, 0, Mode::Erase)?;
            self.draw_key_label(layouts, &key.bytes, key.inside, state)?;
        }
        self.invert_modifier(layouts, header, state)
    }

    /// The shift or cap key inverted, whichever is on.
    fn invert_modifier(&mut self, layouts: &[u8], header: usize, state: Modifier) -> Answer {
        let on = match state {
            Modifier::None => return Ok(()),
            Modifier::Shift => SHIFT_KEY,
            Modifier::Cap => CAP_KEY,
        };
        if let Some(key) = keys(layouts, header).into_iter().find(|key| key.bytes[2] == on) {
            self.rectangle_in_draw(key.inside, 0, Mode::Invert)?;
        }
        Ok(())
    }

    /// A layout's keys drawn in the draw window: all of it erased; each
    /// row a line along its top, each key a line at its right edge, its
    /// inside erased and its label, its character, string or bitmap,
    /// in its middle; a line along the last row's foot.
    fn draw_keys(&mut self, layouts: &[u8], header: usize, state: Modifier) -> Answer {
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
                self.draw_key_label(layouts, bytes, inside, state)?;
            }
        }
        let foot = layout.top + height;
        self.line_in_draw([layout.left + 1, foot, right, foot], Mode::Draw)
    }

    /// A key's label in the middle of its inside: its plain character, the
    /// string its label's offset names, or the System's bitmap of its key.
    fn draw_key_label(
        &mut self,
        layouts: &[u8],
        key: &[u8],
        [left, top, width, height]: [i32; 4],
        state: Modifier,
    ) -> Answer {
        let label = usize::from(u16::from_be_bytes([key[4], key[5]]));
        let text: Vec<u8> = match label {
            0 => vec![key[state as usize]],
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

/// The keys' characters that are not: the shift and cap keys
/// [measured: case:keyboard, the layouts' 2 and 1, each to its label].
const SHIFT_KEY: u8 = 2;
const CAP_KEY: u8 = 1;

/// The shift or cap on, or neither: the index of a key's character for it.
#[derive(Clone, Copy, PartialEq, Eq)]
enum Modifier {
    Shift = 0,
    Cap = 1,
    None = 2,
}

/// A key of a layout: where its bytes are, them, and its inside.
#[derive(Clone, Copy)]
struct Key {
    offset: usize,
    bytes: [u8; 6],
    inside: [i32; 4],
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
            all.push(Key { offset, bytes, inside: [x + 1, top + 1, width - 1, layout.row_height - 1] });
            x += width;
            offset += 6;
        }
    }
    all
}

/// The key under a point of the keyboard's window: its inside and the
/// line at its right edge.
fn key_at(layouts: &[u8], header: usize, (x, y): (i32, i32)) -> Option<Key> {
    keys(layouts, header).into_iter().find(|key| {
        let [left, top, width, height] = key.inside;
        (left..=left + width).contains(&x) && (top..top + height).contains(&y)
    })
}

/// Whether a pen's key opens the keyboard, and which.
pub(in super::super) fn opens(key: u16) -> Option<bool> {
    match key {
        0x0110 => Some(false),
        0x0111 => Some(true),
        _ => None,
    }
}
