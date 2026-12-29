//! Alerts: a `Talt` resource shown as a modal dialog that waits inside the
//! call for a button to be tapped [measured: case:alerts].
//!
//! Its icons are the System's bitmaps, from a person's own ROM as any of its
//! resources are: what they look like is never here.

use super::font;
use super::window::Mode;
use super::forms::{BITMAP, CONTROL, FIELD, TITLE, USABLE, button_made, modal_form, text_of, words};
use super::{Answer, Engine, Stop, fault};

const BOLD: u8 = 1;
/// An alert's form, its message's field and the first of its buttons.
const ALERT_FORM: u16 = 12000;
const MESSAGE_ID: u16 = 12003;
const FIRST_BUTTON: u16 = 12004;
/// Which of its objects the field is.
const MESSAGE_INDEX: u16 = 2;
const MOST_LINES: usize = 10;
const STANDARD: u8 = 0;
/// The first alert icon's resource ID; one an alert type, from
/// information to error.
const FIRST_ICON: u16 = 10004;

// The layout, in the alert's window [measured: case:alerts]. It is as wide
// as the screen but for its frame, and stands on the screen's bottom.
const LEFT: i32 = 2;
const WIDTH: i32 = 156;
const ICON_AT: (i32, i32) = (8, 19);
const MESSAGE_AT: (i32, i32) = (32, 19);
/// The message's field is as wide as this, and its lines wrap at it: somewhere from 122 to 123, by the
/// messages that wrap [measured: case:alerts#error; case:datedetails, the
/// Date Book's Private alert, a line of 122].
const MESSAGE_WIDTH: i32 = 122;
/// The message is never less high than this, a short one under the icon.
const MESSAGE_LEAST: i32 = 22;
/// A button is its label's width and this, and never narrower than
/// `BUTTON_WIDTH` [measured: case:alertwide, labels from 5 to 59 wide].
const BUTTON_WIDTH: i32 = 36;
const BUTTON_MARGIN: i32 = 9;
const BUTTON_HEIGHT: i32 = 13;
/// From one button's right to the next one's left [measured:
/// case:alertwide].
const BUTTON_GAP: i32 = 6;
const BUTTON_LEFT: i32 = 5;
/// Below the message, to the buttons; below them, to the window's bottom.
const ABOVE_BUTTONS: i32 = 9;
const BELOW_BUTTONS: i32 = 5;

/// How high an alert's message is: its lines, and no less than two.
fn message_height(message: &[u8]) -> Result<i32, Stop> {
    let Some(mut starts) = font::starts(usize::from(BOLD), message, MESSAGE_WIDTH) else {
        return fault("an alert's message that does not wrap");
    };
    let (_, line) = Engine::measured(BOLD, b"")?;
    // No line after a newline that ends the message, as BattleShip's ends
    // [measured: case:alerttrail#ten, ten lines and a newline as high as
    // ten]; and no more lines than ten, the rest of the message not shown
    // [read out: +$3F0A2; measured: case:alerttrail#tall, fourteen].
    if starts.len() > 1 && starts.last() == Some(&message.len()) {
        starts.pop();
    }
    Ok((starts.len().min(MOST_LINES) as i32 * line).max(MESSAGE_LEAST))
}

/// An alert's closing past its window's `WinRestoreBits`: its button let go
/// of, and its form, its text and what they are held in freed: 0.50 to
/// 0.55 of a tick (case:alertwide, case:alerttrail and the game reddog's,
/// ten traced).
const CLOSED_CLOCKS: u64 = 86_000;

impl Engine {
    /// `UInt16 FrmAlert(UInt16 alertId)`: the button tapped, from the left.
    pub(super) fn frm_alert(&mut self) -> Answer {
        let id = self.arg16(0)?;
        self.alert(id, [0; 3])
    }

    /// `UInt16 FrmCustomAlert(UInt16 alertId, const Char *s1, const Char
    /// *s2, const Char *s3)`: the same, `^1`, `^2` and `^3` in the message
    /// the strings [measured: case:alerts#warning].
    pub(super) fn frm_custom_alert(&mut self) -> Answer {
        let id = self.arg16(0)?;
        let strings = [self.arg32(2)?, self.arg32(6)?, self.arg32(10)?];
        self.alert(id, strings)
    }

    /// The alert, a form made for it and done as a dialog, as
    /// `FrmCustomAlert` makes it [read out: +$3EDD4]: the form 12000, modal,
    /// as wide as the screen but for its frame and on its bottom, as high as
    /// its message needs; its title; the icon of its type, 12002; the
    /// message, a field in the bold font that cannot be edited, 12003, whose
    /// text can be chosen all the same [measured: case:alertdrag]; and its
    /// buttons, from 12004, along the bottom [measured: case:alerts]. No
    /// window events of it, and the window active before made so again. The
    /// button chosen, from the left.
    pub(super) fn alert(&mut self, id: u16, strings: [u32; 3]) -> Answer {
        let Some(resource) = self.any_resource(*b"Talt", id) else {
            return fault(format!("Talt {id}: none"));
        };
        let word = |at: usize| {
            resource
                .get(at..at + 2)
                .map(|b| u16::from_be_bytes([b[0], b[1]]))
        };
        let (Some(kind), Some(help), Some(count), Some(default)) =
            (word(0), word(2), word(4), word(6))
        else {
            return fault(format!("Talt {id}: too short"));
        };
        let mut texts = resource[8..].split(|&byte| byte == 0).map(<[u8]>::to_vec);
        let title = texts.next().unwrap_or_default();
        let mut message = texts.next().unwrap_or_default();
        let buttons: Vec<Vec<u8>> = texts.take(usize::from(count)).collect();
        for (index, &string) in strings.iter().enumerate() {
            let with = if string == 0 {
                Vec::new()
            } else {
                self.string(string)?
            };
            message = replace(&message, &[b'^', b'1' + index as u8], &with);
        }
        let made = Self::alert_form(kind, help, default, &title, &message, &buttons)?;
        let form = self.form_made_of(&made)?;
        let (_, field) = self.object(form, MESSAGE_INDEX)?;
        self.set_field_text(field, &message, false)?;
        let (was_draw, was_active) = (self.draw, self.events.active);
        let changes = self.events.changes_to_come();
        self.queued_characters_taken();
        self.do_dialog(form)?;
        self.cpu.cycles += CLOSED_CLOCKS;
        let chosen = self.cpu.registers.d[0] - u32::from(FIRST_BUTTON);
        self.free_field_text(field)?;
        self.delete_form(form)?;
        // `FrmActiveState` keeps the windows' state and puts it back: no
        // events come of the alert's window but the leaving of it
        // [measured: case:alerts].
        self.events.put_back_changes(changes);
        self.events.active = form;
        self.draw = was_draw;
        self.set_active_window(was_active);
        self.cpu.registers.d[0] = chosen;
        Ok(())
    }

    /// An alert's form, laid out as a `tFRM` is.
    fn alert_form(
        kind: u16,
        help: u16,
        default: u16,
        title: &[u8],
        message: &[u8],
        buttons: &[Vec<u8>],
    ) -> Result<Vec<u8>, Stop> {
        let height = message_height(message)?;
        let mut objects = vec![
            (TITLE, [vec![0; 12], text_of(title)].concat()),
            (
                BITMAP,
                words(&[USABLE, ICON_AT.0 as u16, ICON_AT.1 as u16, FIRST_ICON + kind]),
            ),
            (FIELD, super::fields::fixed_field(MESSAGE_ID, [MESSAGE_AT.0, MESSAGE_AT.1, MESSAGE_WIDTH, height], BOLD)),
        ];
        let top = MESSAGE_AT.1 + height + ABOVE_BUTTONS;
        let mut left = BUTTON_LEFT;
        for (index, label) in buttons.iter().enumerate() {
            let (wide, _) = Self::measured(STANDARD, label)?;
            let wide = BUTTON_WIDTH.max(wide + BUTTON_MARGIN);
            let bounds = [left, top, wide, BUTTON_HEIGHT];
            objects.push((CONTROL, button_made(FIRST_BUTTON + index as u16, bounds, label)));
            left += wide + BUTTON_GAP;
        }
        let tall = top + BUTTON_HEIGHT + BELOW_BUTTONS;
        let bounds = [LEFT, 160 - LEFT - tall, WIDTH, tall];
        Ok(modal_form(ALERT_FORM, bounds, FIRST_BUTTON + default, help, &objects))
    }

    /// A bitmap, as a `BitmapType` and its bits, painted in the draw
    /// window: its set bits drawn, the rest erased. Compressed, not yet.
    pub(super) fn draw_bitmap_bytes(&mut self, icon: &[u8], (x, y): (i32, i32)) -> Answer {
        if icon.len() < 16 {
            return fault("a bitmap shorter than its header");
        }
        let field =
            |index: usize| i32::from(u16::from_be_bytes([icon[index * 2], icon[index * 2 + 1]]));
        let (width, height, row_bytes) = (field(0), field(1), field(2));
        let bits = if icon[6] & 0x80 == 0 {
            icon[16..].to_vec()
        } else {
            let Some(bits) = scan_lines(&icon[16..], row_bytes as usize, height as usize) else {
                return fault("a compressed bitmap that ends too soon");
            };
            bits
        };
        for row in 0..height {
            for column in 0..width {
                let Some(&byte) = bits.get((row * row_bytes + column / 8) as usize) else {
                    return fault("a bitmap shorter than its rows");
                };
                let mode = if byte & (0x80 >> (column % 8)) != 0 {
                    Mode::Draw
                } else {
                    Mode::Erase
                };
                self.rectangle_in_draw([x + column, y + row, 1, 1], 0, mode)?;
            }
        }
        Ok(())
    }
}

fn replace(text: &[u8], what: &[u8], with: &[u8]) -> Vec<u8> {
    let mut out = Vec::new();
    let mut at = 0;
    while at < text.len() {
        if text[at..].starts_with(what) {
            out.extend_from_slice(with);
            at += what.len();
        } else {
            out.push(text[at]);
            at += 1;
        }
    }
    out
}

impl Engine {
    /// A resource by kind and id: the running program's own, else the
    /// ROM's System's, as the reference looks through the databases open.
    /// A resource of one of the ROM's databases, or of the probe's.
    pub(super) fn rom_resource(&self, database: u32, kind: [u8; 4], id: u16) -> Option<Vec<u8>> {
        if database == super::launched::SELF {
            return self.own.1.iter().find(|(k, i, _)| k.0 == kind && *i == id).map(|(_, _, data)| data.clone());
        }
        let parsed = palmloom_pdb::Database::parse(&self.rom_database(database)?.file).ok()?;
        let palmloom_pdb::Entries::Resources(resources) = parsed.entries else {
            return None;
        };
        resources
            .iter()
            .find(|resource| resource.kind.0 == kind && resource.id == id)
            .map(|resource| resource.data.to_vec())
    }

    /// Where the system's database holds a resource, by its index.
    pub(super) fn system_resource_index(&self, kind: [u8; 4], id: u16) -> Option<usize> {
        let system = self
            .rom_databases
            .iter()
            .find(|database| database.name == b"System")?;
        let parsed = palmloom_pdb::Database::parse(&system.file).ok()?;
        let palmloom_pdb::Entries::Resources(resources) = parsed.entries else {
            return None;
        };
        resources
            .iter()
            .position(|resource| resource.kind.0 == kind && resource.id == id)
    }

    pub(super) fn any_resource(&self, kind: [u8; 4], id: u16) -> Option<Vec<u8>> {
        if let Some(found) = self.resource(kind, id) {
            return Some(found.to_vec());
        }
        let system = self
            .rom_databases
            .iter()
            .find(|database| database.name == b"System")?;
        let parsed = palmloom_pdb::Database::parse(&system.file).ok()?;
        let palmloom_pdb::Entries::Resources(resources) = parsed.entries else {
            return None;
        };
        resources
            .iter()
            .find(|resource| resource.kind.0 == kind && resource.id == id)
            .map(|resource| resource.data.to_vec())
    }
}

/// A bitmap's bits compressed by scan line, as the documentation of the
/// format has it: a word of their size, its own two bytes counted; then
/// each row in groups of eight bytes, each group a byte of flags, the first
/// the highest bit, a set flag's byte following, the others the row
/// above's, the first row's nought.
fn scan_lines(compressed: &[u8], row_bytes: usize, height: usize) -> Option<Vec<u8>> {
    let mut bits = vec![0u8; row_bytes * height];
    let mut at = 2;
    for row in 0..height {
        for group in (0..row_bytes).step_by(8) {
            let flags = *compressed.get(at)?;
            at += 1;
            for index in group..(group + 8).min(row_bytes) {
                bits[row * row_bytes + index] = if flags & (0x80 >> (index - group)) != 0 {
                    at += 1;
                    *compressed.get(at - 1)?
                } else if row > 0 {
                    bits[(row - 1) * row_bytes + index]
                } else {
                    0
                };
            }
        }
    }
    Some(bits)
}
