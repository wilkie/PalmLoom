//! Alerts: a `Talt` resource shown as a modal dialog that waits inside the
//! call for a button to be tapped [measured: case:alerts].
//!
//! Its icons are bitmaps in the ROM, read from a person's own when PalmLoom
//! runs, as the fonts' glyphs are: what they look like is never here.

use super::font::{self, Ink};
use super::window::Mode;
use super::{Answer, Engine, Stop, fault};
use crate::fonts::HEADER;

/// `dialogFrame`: corners of three, two wide.
const DIALOG_FRAME: u16 = 0x0302;
/// A button's frame.
const ROUND_FRAME: u16 = 0x0401;
const BOLD: u8 = 1;
const STANDARD: u8 = 0;
/// The first alert icon's resource ID; one an alert type, from
/// information to error.
const FIRST_ICON: u16 = 10004;
const ICONS: u16 = 4;

// The layout, in the alert's window [measured: case:alerts]. It is as wide
// as the screen but for its frame, and stands on the screen's bottom.
const LEFT: i32 = 2;
const WIDTH: i32 = 156;
const ICON_AT: (i32, i32) = (8, 19);
const MESSAGE_AT: (i32, i32) = (32, 19);
/// The message's lines wrap at this: somewhere from 122 to 123, by the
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

/// The alert icons from a ROM: None where they are not all there. The
/// resource directory's entries for them give their places as local IDs;
/// the standard font's entry, `NFNT` 9000, and where its header is found
/// by its metrics give how local IDs become places in the ROM's image.
pub fn icons_in(rom: &[u8]) -> Option<Vec<Vec<u8>>> {
    let key: Vec<u8> = HEADER[0]
        .iter()
        .flat_map(|field| field.to_be_bytes())
        .collect();
    let font_at = once(rom, &key)?;
    let entry = once(rom, b"NFNT\x23\x28")?;
    let base = u32::from_be_bytes(rom.get(entry + 6..entry + 10)?.try_into().ok()?)
        .checked_sub(u32::try_from(font_at).ok()?)?;
    (FIRST_ICON..FIRST_ICON + ICONS)
        .map(|id| {
            let mut entry = *b"Tbmp\0\0";
            entry[4..].copy_from_slice(&id.to_be_bytes());
            rom.windows(entry.len())
                .enumerate()
                .filter(|(_, window)| *window == entry.as_slice())
                .find_map(|(at, _)| {
                    let local = u32::from_be_bytes(rom.get(at + 6..at + 10)?.try_into().ok()?);
                    bitmap(rom, local.checked_sub(base)? as usize)
                })
        })
        .collect()
}

fn once(rom: &[u8], key: &[u8]) -> Option<usize> {
    let mut found = rom
        .windows(key.len())
        .enumerate()
        .filter(|(_, window)| *window == key);
    let (at, _) = found.next()?;
    found.next().is_none().then_some(at)
}

/// An uncompressed bitmap of one bit, small enough to be an icon, at a
/// place: its header and rows.
fn bitmap(rom: &[u8], at: usize) -> Option<Vec<u8>> {
    let field = |index: usize| -> Option<usize> {
        Some(usize::from(u16::from_be_bytes(
            rom.get(at + index * 2..at + index * 2 + 2)?
                .try_into()
                .ok()?,
        )))
    };
    let (width, height, row_bytes, flags) = (field(0)?, field(1)?, field(2)?, field(3)?);
    if !(1..=32).contains(&width) || !(1..=32).contains(&height) || flags != 0 {
        return None;
    }
    if row_bytes * 8 < width || row_bytes > 4 {
        return None;
    }
    rom.get(at..at + 16 + row_bytes * height)
        .map(<[u8]>::to_vec)
}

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

    /// The alert drawn [measured: case:alerts]: the bits behind saved; a
    /// window of a dialog's frame, as wide as the screen and on its
    /// bottom, as high as its message needs; the title on a bar twelve
    /// rows deep, centered, as a modal form's; the icon of its type; the
    /// message in the bold font, wrapped; the buttons along the bottom.
    /// The window active, with no window events, and the pen waited for
    /// until it goes down on a button; then all put back, and the window
    /// An alert's title: a bar twelve rows deep, the text centered, white
    /// on black; with help, the "i" at its right, as a form's [measured:
    /// case:security#hide, the Security program's Hide Records].
    fn draw_alert_title(&mut self, title: &[u8], width: i32, help: bool) -> Answer {
        self.rectangle_in_draw([0, 0, width, 12], 0, Mode::Draw)?;
        let (wide, _) = Self::measured(BOLD, title)?;
        self.draw_text(BOLD, title, ((width - wide + 1) / 2, 0), Ink::PaintInverted)?;
        if help {
            self.rectangle_in_draw([width - 12, 0, 10, 10], super::forms::HELP_CORNER, Mode::Erase)?;
            self.draw_text(super::forms::SYMBOL_FONT, &[super::forms::HELP_SYMBOL], (width - 9, 0), Ink::Paint)?;
        }
        Ok(())
    }

    /// events saying the pen's point in the alert's window.
    pub(super) fn alert(&mut self, id: u16, strings: [u32; 3]) -> Answer {
        let Some(resource) = self.any_resource(*b"Talt", id) else {
            return fault(format!("Talt {id}: none"));
        };
        // The menu let go of, as a dialog lets it go, to be loaded again
        // on its first pull-down [measured: case:todofont, To Do's menu
        // opened again on Record after Lookup's alert].
        self.leave_for_dialog()?;
        // The insertion point kept, off while the alert shows, and put
        // back after [read out: +$3F186, +$3F1F2, `FrmCustomAlert`].
        let insertion = self.insertion_kept();
        self.insertion_enable(false)?;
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
        let Some(mut starts) = font::starts(usize::from(BOLD), &message, MESSAGE_WIDTH) else {
            return fault("an alert's message that does not wrap");
        };
        let (_, line) = Self::measured(BOLD, b"")?;
        // No line after a newline that ends the message, as BattleShip's
        // ends [measured: case:alerttrail#ten, ten lines and a newline as
        // high as ten]; and no more lines than the screen holds, the alert
        // standing on the screen's bottom and reaching its top, the rest
        // of the message not shown [measured: case:alerttrail#tall,
        // fourteen lines, ten shown].
        if starts.len() > 1 && starts.last() == Some(&message.len()) {
            starts.pop();
        }
        let most = (160 - 2 * LEFT - MESSAGE_AT.1 - ABOVE_BUTTONS - BUTTON_HEIGHT - BELOW_BUTTONS) / line;
        let ends: Vec<usize> = starts.iter().skip(1).copied().chain([message.len()]).collect();
        starts.truncate(most as usize);
        let lines = starts.len() as i32;
        let height = MESSAGE_AT.1
            + (lines * line).max(MESSAGE_LEAST)
            + ABOVE_BUTTONS
            + BUTTON_HEIGHT
            + BELOW_BUTTONS;
        let bounds @ [left, top, width, _] = [LEFT, 160 - LEFT - height, WIDTH, height];
        let framed = Self::frames_rectangle(DIALOG_FRAME, bounds);
        let saved = self.save_bits(framed)?;
        let window = self.new_window(bounds, DIALOG_FRAME)?;
        // The frame's rectangle erased, its rounded corners left white
        // [measured: case:datedetails, an alert over a dialog's title].
        self.erase_on_display(framed)?;
        self.draw_frame_of(window)?;
        let was_draw = self.draw;
        self.draw = window;
        self.draw_alert_title(&title, width, help != 0)?;
        self.draw_icon(kind, ICON_AT)?;
        for (index, &start) in starts.iter().enumerate() {
            let text = &message[start..ends[index]];
            let text = text.strip_suffix(b"\n").unwrap_or(text);
            let y = MESSAGE_AT.1 + index as i32 * line;
            self.draw_text(BOLD, text, (MESSAGE_AT.0, y), Ink::Paint)?;
        }
        let places = self.draw_alert_buttons(&buttons, height)?;
        let was_active = self.events.active;
        self.events.active = window;
        let (chosen, point) = self.alert_wait([left, top, width], help, usize::from(default), &places)?;
        self.set_last_point(point);
        self.forget_window(window)?;
        self.restore_bits(saved, (framed[0], framed[1]))?;
        self.draw = was_draw;
        self.set_active_window(was_active);
        // The form behind active again, its indicator shows the shift as
        // it now is [measured: case:shiftbehind, traced].
        self.indicator_again()?;
        self.insertion_put_back(insertion)?;
        self.cpu.registers.d[0] = chosen as u32;
        Ok(())
    }

    /// What is written while an alert shows: the alert the active form,
    /// with no state indicator, so nothing drawn of the shifts [measured:
    /// case:indicatorleft#alert, tapped, #alert, written].
    fn writing_over_alert(&mut self) -> Result<bool, Stop> {
        let form = std::mem::replace(&mut self.forms.active, 0);
        let written = self.writing_later(true);
        self.forms.active = form;
        written
    }

    /// An alert drawn waited on until a button of it, at one of `places`, is
    /// tapped, or it ends as its default does: which, and where the pen was
    /// in its window.
    fn alert_wait(
        &mut self,
        [left, top, width]: [i32; 3],
        help: u16,
        default: usize,
        places: &[[i32; 4]],
    ) -> Result<(usize, (i16, i16)), Stop> {
        loop {
            self.pictures_later()?;
            // The hard buttons and Graffiti, as a dialog takes them
            // [measured: case:alertwrite].
            let ends = if let Some(key) = self.button_next() {
                Some(self.button_ends(key)?)
            } else if self.writing_over_alert()? {
                Some(self.written_in_alert()?)
            } else {
                None
            };
            match ends {
                Some(true) => return Ok((default, (0, 0))),
                Some(false) => continue,
                None => {}
            }
            let (x, y) = self.tap_later()?;
            // The Applications button ends it as its default button, the
            // `appStopEvent` queued for the program [measured: case:fontstop,
            // To Do's Phone Lookup alert, its trace]; but while the
            // Launcher runs its key is the Launcher's own, and the alert
            // stays, the key gone [measured: case:launcherdelete].
            let leaves = self.button_leaves(x, y);
            if leaves.is_some() {
                self.take_pen_up();
            }
            if leaves == Some(false) {
                continue;
            }
            // The Calculator's button as well, as it ends any dialog
            // [measured: case:hotsyncabout].
            if leaves == Some(true) {
                self.enqueue_app_stop()?;
                return Ok((default, (x - left as i16, y - top as i16)));
            }
            let (x, y) = (i32::from(x) - left, i32::from(y) - top);
            // The title's "i", where the alert has help: its Tips, and the
            // alert as it was after [measured: case:formhelp#tips, #back].
            if help != 0 && super::forms::on_help(width, (x, y)) {
                self.track_pen();
                self.help(help)?;
                if self.stop_queued() {
                    return fault("Applications tapped in an alert's Tips: not measured");
                }
                continue;
            }
            let on = places
                .iter()
                .position(|&[l, t, w, h]| (l..l + w).contains(&x) && (t..t + h).contains(&y));
            if let Some(chosen) = on {
                return Ok((chosen, (x as i16, y as i16)));
            }
        }
    }

    /// An alert's buttons drawn along its bottom, in the draw window: where
    /// each is.
    fn draw_alert_buttons(&mut self, buttons: &[Vec<u8>], height: i32) -> Result<Vec<[i32; 4]>, Stop> {
        let (_, button_line) = Self::measured(STANDARD, b"")?;
        let mut places = Vec::new();
        let mut button_left = BUTTON_LEFT;
        for label in buttons {
            let (wide, _) = Self::measured(STANDARD, label)?;
            let place @ [x, y, w, h] = [
                button_left,
                height - BELOW_BUTTONS - BUTTON_HEIGHT,
                BUTTON_WIDTH.max(wide + BUTTON_MARGIN),
                BUTTON_HEIGHT,
            ];
            button_left += w + BUTTON_GAP;
            self.rectangle_in_draw(place, 0, Mode::Erase)?;
            self.frame_in_draw(ROUND_FRAME, place, Mode::Draw)?;
            let at = (x + (w - wide + 1) / 2, y + (h - button_line) / 2);
            self.draw_text(STANDARD, label, at, Ink::Paint)?;
            places.push(place);
        }
        Ok(places)
    }

    /// An alert type's icon, painted in the draw window.
    fn draw_icon(&mut self, kind: u16, at: (i32, i32)) -> Answer {
        let Some(icon) = self
            .icons
            .as_ref()
            .and_then(|icons| icons.get(usize::from(kind)))
            .cloned()
        else {
            return fault(format!("alert icon {kind}: none in the ROM read"));
        };
        self.draw_bitmap_bytes(&icon, at)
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
