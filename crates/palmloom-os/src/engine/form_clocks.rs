//! What forms and their objects cost the device to draw, in clocks.
//!
//! `FrmDrawForm` goes through its objects one by one, each kind drawn from
//! its own place [read out: Palm III ROM 3.0 +$3D200], so a trace of the
//! reference times each apart. The costs are fitted to 650 objects of the
//! forms of 60 programs of the corpus, traced: past its text, as
//! `WinDrawChars` draws it (`text_clocks`), an object of a kind costs
//! nearly the same whatever it is, most within 1,500.

use super::forms::{
    ATTR, BITMAP, BITS_BEHIND, BUTTON, CHECKBOX, CONTROL, CONTROL_STYLE, CONTROL_TEXT, DRAWN, FIELD, HELP, LABEL, LIST, MODAL, ON, SCROLL_BAR,
    CONTROL_GROUP, PUSH_BUTTON, REPEATING_BUTTON, SAVE_BEHIND, SELECTOR_TRIGGER, TITLE, TITLE_FONT, USABLE, VISIBLE, WINDOW_FLAGS,
};
use super::{Engine, Stop};

/// A list's arrow: its square erased and its letter drawn.
const LIST_ARROW: f64 = 14_000.0;

/// A row of a list, past drawing it.
const LIST_ROW: f64 = 833.0;
/// An object looked at and, not usable, not drawn.
const NOT_USABLE: f64 = 1_160.0;
/// What the frame of a dialog of 160 by 160 costs past what
/// `dialog_frame_cost` has of one all off the screen, fitted to one of 161
/// by 161: 16,000 to 18,000, seven forms traced; why, not found.
const FULL_SCREEN_FRAME: f64 = 16_500.0;
/// A table.
const TABLE: u8 = 3;

/// A count as clocks are reckoned.
fn count(of: usize) -> f64 {
    f64::from(u32::try_from(of).unwrap_or(u32::MAX))
}

impl Engine {
    /// A form drawn, or a control: `FrmDrawForm`, `CtlDrawControl`,
    /// `CtlShowControl`, `CtlSetLabel`, `FrmHideObject`, `FrmShowObject`.
    pub(super) fn shown_cost(&mut self, selector: u16) -> Result<f64, Stop> {
        let at = self.arg32(0)?;
        Ok(match selector {
            0xA171 => self.form_clocks(at)? - self.clocks_after_called(at)?,
            0xA110 => self.control_clocks(self.forms.active, at, None, true)? - 430.0,
            0xA108 | 0xA114 => {
                let attr = self.control_attr(at)?;
                let label = self.arg32(4)?;
                // Not shown, its width is taken all the same, and a
                // category's name made to fit before (eleven names of eight
                // programs, and 22 labels of eleven, traced).
                if attr & USABLE == 0 || attr & DRAWN == 0 {
                    let chars = if label == 0 { 0.0 } else { count(self.string(label)?.len()) };
                    return Ok(if selector == 0xA108 { 5_633.0 + 420.0 * chars } else { 2_250.0 + 210.0 * chars });
                }
                // What was there erased, 17,600; a category's name made to
                // fit, 6,970 (57 of 18 programs', traced).
                let fitted = if selector == 0xA108 { 6_970.0 } else { 0.0 };
                fitted + 17_600.0 + self.control_clocks(self.forms.active, at, Some(label), true)?
            }
            0xA184 | 0xA185 => {
                let shown = selector == 0xA185;
                match self.object(at, self.arg16(4)?)? {
                    // In a form not drawn, usable and no more
                    // (case:mailreply, traced).
                    (CONTROL, _) if shown && self.read16(at + ATTR)? & VISIBLE == 0 => 1_800.0,
                    (CONTROL, control) if shown => 1_400.0 + self.control_clocks(at, control, None, true)?,
                    // Erased: 24,467 to 35,044, eleven traced.
                    // A push button's less (case:trapcost43).
                    (CONTROL, control) if self.control_attr(control)? & DRAWN != 0 => {
                        if self.byte(control + CONTROL_STYLE)? == PUSH_BUTTON { 10_000.0 } else { 33_100.0 }
                    }
                    (kind @ (LABEL | FIELD | BITMAP), object) => self.object_shown_clocks(at, (kind, object), shown)?,
                    _ => 1_450.0,
                }
            }
            _ => self.control_clocks(self.forms.active, at, None, false)?,
        })
    }

    /// A label, a field or a bitmap shown, drawn whether it was shown or
    /// not; or hidden, erased where it was [measured: case:trapcost43].
    fn object_shown_clocks(&mut self, form: u32, (kind, at): (u8, u32), shown: bool) -> Result<f64, Stop> {
        const LITTLE: f64 = 1_450.0;
        let place = at + match kind {
            LABEL => 6,
            FIELD => 10,
            _ => 0,
        };
        let attr = self.read16(place)?;
        if self.read16(form + ATTR)? & VISIBLE == 0 || (!shown && attr & USABLE == 0) {
            return Ok(LITTLE);
        }
        if shown {
            self.write16(place, attr | USABLE)?;
            let clocks = self.object_clocks(form, kind, at);
            self.write16(place, attr)?;
            // A bitmap's 1,500 more than drawn with its form.
            return Ok(LITTLE + clocks? + if kind == BITMAP { 1_500.0 } else { 0.0 });
        }
        Ok(match kind {
            LABEL => {
                let text = self.string(self.read32(at + 10)?)?;
                let (wide, _) = Self::measured(self.byte(at + 8)?, &text)?;
                14_500.0 + 107.0 * f64::from(wide)
            }
            FIELD => 2_500.0 + self.rectangle_clocks(self.rect_at(at + 2)?, 0, true)?,
            _ => 53_000.0,
        })
    }

    /// `CtlHideControl`'s: erased, as `CtlEraseControl` erases it, where it
    /// was drawn [read out: Palm III ROM 3.0 +$38CB2, +$38D6A].
    pub(super) fn hidden_clocks(&self, control: u32) -> Result<f64, Stop> {
        const SHOWN: u16 = DRAWN | USABLE;
        const FRAMES: u16 = 0x0700;
        if self.control_attr(control)? & SHOWN != SHOWN {
            return Ok(600.0);
        }
        let bounds = self.rect_at(control + 2)?;
        let style = self.byte(control + CONTROL_STYLE)?;
        if style == CHECKBOX || self.control_attr(control)? & FRAMES == 0 && style != SELECTOR_TRIGGER {
            return Ok(650.0 + self.rectangle_clocks(bounds, 0, true)?);
        }
        let frame = self.control_frame(control)?;
        Ok(2_400.0 + self.rectangle_clocks(Self::frames_rectangle(frame, bounds), frame >> 8, true)?)
    }

    /// `CtlSetValue`'s: shown changed, where it is drawn: a checkbox's mark,
    /// any other inverted [read out: +$38E3A, +$39544].
    pub(super) fn value_clocks(&self, control: u32, on: bool) -> Result<f64, Stop> {
        let attr = self.control_attr(control)?;
        if attr & DRAWN == 0 || (attr & ON != 0) == on {
            return Ok(430.0);
        }
        if self.byte(control + CONTROL_STYLE)? == CHECKBOX {
            return Ok(12_000.0);
        }
        let [left, _, width, height] = self.rect_at(control + 2)?;
        Ok(600.0 + super::frame_clocks::invert_clocks(left, f64::from(width), f64::from(height)))
    }

    /// `FrmGetControlGroupSelection`'s: the objects looked through to the
    /// group's that is on, a control's more [read out: +$3DEA0]; and which
    /// it is.
    pub(super) fn group_clocks(&self, form: u32, group: u8) -> Result<(f64, Option<u32>), Stop> {
        let (mut others, mut controls) = (0, 0);
        let mut on = None;
        for index in 0..self.object_count(form)? {
            let (kind, control) = self.object(form, index)?;
            if kind != CONTROL {
                others += 1;
                continue;
            }
            controls += 1;
            if self.byte(control + CONTROL_GROUP)? == group && self.control_attr(control)? & ON != 0 {
                on = Some(control);
                break;
            }
        }
        let none = if on.is_none() { 250.0 } else { 0.0 };
        Ok((320.0 + none + 109.0 * f64::from(others) + 222.0 * f64::from(controls), on))
    }

    /// `FrmSetControlGroupSelection`'s: the group's that is on looked for,
    /// the other by its ID, and each set [read out: +$3DF10].
    pub(super) fn group_set_clocks(&self, form: u32, group: u8, id: u16) -> Result<f64, Stop> {
        const SET: f64 = 960.0;
        let (looked, on) = self.group_clocks(form, group)?;
        let passed = self.object_index(form, id)?;
        let mut clocks = 690.0 + looked + 1_400.0 + 1_083.0 * f64::from(passed);
        let (_, chosen) = self.object(form, passed)?;
        if let Some(on) = on.filter(|&on| on != chosen) {
            clocks += SET + self.value_clocks(on, false)?;
        }
        Ok(clocks + SET + self.value_clocks(chosen, true)?)
    }

    /// `FrmInitForm`'s: the resource looked for, copied, and its offsets
    /// made addresses, an object at a time, and a list's items, the length
    /// of each taken [read out: Palm III ROM 3.0 +$44B9A, +$48D20; 197
    /// forms of 120 programs, traced, 173 of them within 600].
    pub(super) fn form_init_clocks(&self, id: u16) -> f64 {
        const LIST: u8 = 2;
        const ENTRIES: usize = 68;
        let count = |form: &[u8], at: usize| {
            form.get(at..).and_then(|two| two.first_chunk()).map_or(0, |two| usize::from(u16::from_be_bytes(*two)))
        };
        let looked = self.found_cost(0xA05F, *b"tFRM", id);
        let Some(form) = self.resource(*b"tFRM", id) else {
            return looked;
        };
        let number = |of: usize| f64::from(u32::try_from(of).unwrap_or(u32::MAX));
        let mut clocks = looked + 25_100.0 + 15.0 * number(form.len());
        for index in 0..count(form, super::forms::OBJECT_COUNT as usize) {
            let entry = ENTRIES + 6 * index;
            let Some(&kind) = form.get(entry) else {
                break;
            };
            clocks += match kind {
                1 | 8 | 9 => 540.0,
                LIST => 890.0,
                3 => 1_085.0,
                _ => 330.0,
            };
            if kind == LIST {
                let list = count(form, entry + 4);
                let items = count(form, list + 16);
                let text = form.get(list + 32 + 4 * items..).unwrap_or_default();
                let chars: usize = text.split(|&byte| byte == 0).take(items).map(<[u8]>::len).sum();
                clocks += 588.0 * number(items) + 21.6 * number(chars);
            }
        }
        clocks
    }

    /// `FrmDrawForm`, past saving the screen behind it (`save_clocks`):
    /// 4,890 for a form with nothing in it (166 traced, before its first
    /// object and after its last), and 10,400 more to save;
    /// erased, where it saves and is not shown, as `WinEraseRectangle` of
    /// what the screen shows of it; its frame; and its objects.
    pub(super) fn form_clocks(&mut self, form: u32) -> Result<f64, Stop> {
        let attr = self.read16(form + ATTR)?;
        let (bounds, framed) = self.window_rectangles(form)?;
        let mut clocks = 4_890.0;
        if attr & SAVE_BEHIND != 0 && attr & VISIBLE == 0 {
            let [_, _, width, height] = Self::on_screen(framed);
            clocks += self.erased_clocks(width, height);
            if self.read32(form + BITS_BEHIND)? == 0 {
                clocks += 10_400.0;
            }
        }
        if bounds[0] - framed[0] == 2 {
            clocks += Self::dialog_frame_cost(bounds);
            // One as large as the screen, all its frame just off it.
            if bounds == [0, 0, 160, 160] {
                clocks += FULL_SCREEN_FRAME;
            }
        }
        for index in 0..self.object_count(form)? {
            let (kind, at) = self.object(form, index)?;
            clocks += self.object_clocks(form, kind, at)?;
        }
        Ok(clocks)
    }

    /// What the objects after the field that has the focus cost, where the
    /// insertion point is on in it: its blink is counted from where the
    /// field is drawn, and 80,400 clocks of its own come after (76,000 to
    /// 84,000, thirteen forms of five programs, traced), not from the
    /// form's end [measured:
    /// `case:corpus/ms_v15keys`, its trace: 1.3 ticks into a `FrmDrawForm`
    /// of 7.6].
    pub(super) fn clocks_after_focus(&mut self, form: u32) -> Result<Option<f64>, Stop> {
        if self.insertion_due().is_none() {
            return Ok(None);
        }
        let mut after = None;
        for index in 0..self.object_count(form)? {
            let (kind, at) = self.object(form, index)?;
            if let Some(clocks) = after {
                after = Some(clocks + self.object_clocks(form, kind, at)?);
            } else if kind == FIELD && self.has_focus(at)? {
                after = Some(80_400.0);
            }
        }
        Ok(after)
    }

    /// What the objects after a list or a table whose rows the program draws cost:
    /// spent once its function has been called (`bj11u`, traced).
    pub(super) fn clocks_after_called(&mut self, form: u32) -> Result<f64, Stop> {
        let (mut after, mut called) = (0.0, false);
        for index in 0..self.object_count(form)? {
            let (kind, at) = self.object(form, index)?;
            if called {
                after += self.object_clocks(form, kind, at)?;
            } else if kind == LIST && self.read16(at + 10)? & USABLE != 0 {
                called = self.read32(at + super::forms::LIST_DRAW_FUNCTION)? != 0;
                if called {
                    let ([left, top, ..], _) = self.window_rectangles(form)?;
                    after += self.list_after_clocks(at, (left, top))?;
                }
            } else if kind == TABLE {
                called = self.table_calls(at)?;
            }
        }
        Ok(after)
    }

    /// An object of a form, drawn with it.
    fn object_clocks(&mut self, form: u32, kind: u8, at: u32) -> Result<f64, Stop> {
        let ([left, top, width, _], _) = self.window_rectangles(form)?;
        let origin = (left, top);
        Ok(match kind {
            // A title: the bar about it, and a modal form's, and its help
            // 40,000; its letters' widths taken, and a letter inverted a
            // little less than drawn (237 of them, traced, most within 600).
            TITLE => {
                let text = self.string(self.read32(at + 8)?)?;
                if self.read16(form + WINDOW_FLAGS)? & MODAL == 0 {
                    let (wide, _) = Self::measured(TITLE_FONT, &text)?;
                    let letters = 153.3 * count(text.len()) - 59.5 * f64::from(wide);
                    let drawn = self.title_text_clocks(TITLE_FONT, &text, (3, 2), origin)?;
                    return Ok(30_410.0 + letters + drawn.unwrap_or_else(|| text_guessed(&text)));
                }
                let (wide, _) = Self::measured(TITLE_FONT, &text)?;
                let help = if self.read16(form + HELP)? == 0 { 0.0 } else { 40_000.0 };
                let letters = 321.4 * count(text.len()) - 106.4 * f64::from(wide);
                let drawn = self.title_text_clocks(TITLE_FONT, &text, ((width - wide + 1) / 2, 0), origin)?;
                17_580.0 + help + letters + drawn.unwrap_or_else(|| text_guessed(&text))
            }
            // A label: 265, 2,000 a line of it, and 59.5 a letter, its length
            // taken and its width (516 traced, most within 70).
            LABEL => {
                if self.read16(at + 6)? & USABLE == 0 {
                    return Ok(0.0);
                }
                let place = (i32::from(self.read16(at + 2)? as i16), i32::from(self.read16(at + 4)? as i16));
                let font = self.byte(at + 8)?;
                let text = self.string(self.read32(at + 10)?)?;
                let mut clocks = 265.0 + 59.5 * count(text.len());
                for line in text.split(|&c| c == b'\r' || c == b'\n') {
                    clocks += 2_000.0 + self.text_shown(font, line, place, origin)?;
                }
                clocks
            }
            // The form's own round of its objects, 450.
            FIELD => 450.0 + self.field_draw_cost(at)?,
            CONTROL => self.control_clocks(form, at, None, false)?,
            LIST if self.read16(at + 10)? & USABLE != 0 => 450.0 + self.list_clocks_at(at, origin)?,
            LIST => NOT_USABLE,
            // A table's rows and what is erased below them are charged as
            // they are drawn (`table_steps`); what its items drawn by the
            // system cost, not known.
            TABLE => 4_000.0,
            BITMAP => self.form_bitmap_clocks(at)?,
            SCROLL_BAR => self.bar_drawn_clocks(at)?,
            // Graffiti's indicator, drawn where it was off: 11,350 (79
            // forms, traced, 10,800 to 13,800 with the form's end).
            super::forms::GRAFFITI_STATE => {
                let on = match self.events.graffiti.placed {
                    Some((_, on)) => on,
                    None => self.read16(form + ATTR)? & VISIBLE != 0,
                };
                if on { 0.0 } else { 11_350.0 }
            }
            _ => 0.0,
        })
    }

    /// `LstDrawList`'s clocks, in the draw window.
    pub(super) fn list_clocks(&mut self, list: u32) -> Result<f64, Stop> {
        if self.read16(list + 10)? & USABLE == 0 {
            return Ok(0.0);
        }
        let ([x, y, ..], _) = self.window_rectangles(self.draw)?;
        self.list_clocks_at(list, (x, y))
    }

    /// A list drawn, in a window so placed: its frame, by its height, its
    /// clip set and put back, each item's text shown with 833 more, and the
    /// current one's row inverted with 2,800 (case:corpus/datedifkeys2 and
    /// To Do PLUS's forms, traced). Its arrows, each an erased square and a
    /// letter.
    fn list_clocks_at(&mut self, list: u32, origin: (i32, i32)) -> Result<f64, Stop> {
        if self.list_undrawn(list)? {
            return Ok(0.0);
        }
        let [left, top, width, height] = self.rect_at(list + 2)?;
        let font = self.byte(list + 22)?;
        let (line, shown) = self.list_rows(list)?;
        let (first, table) = (self.read16(list + 20)?, self.read32(list + 12)?);
        let framed = [origin.0 + left, origin.1 + top, width, height];
        let frame = 17_700.0 + 96.0 * f64::from(height) - super::frame_clocks::sides_off_screen(framed);
        let mut clocks = 10_200.0 + frame + self.list_after_clocks(list, origin)?;
        // Its rows drawn by a function of the program's, what it is given
        // for choices need not be texts (the ShortCuts panel's are words:
        // case:prefshortcuts), and the function's calls cost their own.
        if self.read32(list + super::forms::LIST_DRAW_FUNCTION)? != 0 {
            return Ok(clocks + LIST_ROW);
        }
        for row in 0..shown {
            let text = self.string(self.read32(table + u32::from(first.wrapping_add(row)) * 4)?)?;
            clocks += LIST_ROW + self.text_shown(font, &text, (left + 2, top + i32::from(row) * line), origin)?;
        }
        Ok(clocks)
    }

    /// What of a list comes after its first row: its arrows, and the
    /// current one's row inverted, off the screen for 4,100
    /// (case:corpus/bmickeys2, traced); and the other rows of one the
    /// program draws (case:corpus/biotablekeys, traced).
    fn list_after_clocks(&mut self, list: u32, origin: (i32, i32)) -> Result<f64, Stop> {
        if self.list_undrawn(list)? {
            return Ok(0.0);
        }
        let [left, top, width, _] = self.rect_at(list + 2)?;
        let (line, shown) = self.list_rows(list)?;
        let first = self.read16(list + 20)?;
        let (mut clocks, current) = (0.0, self.read16(list + 18)?);
        if current != u16::MAX && (first..first.saturating_add(shown)).contains(&current) {
            let y = origin.1 + top + i32::from(current - first) * line;
            let [x, _, wide, high] = Self::on_screen([origin.0 + left, y, width, line]);
            let inverted = super::frame_clocks::invert_clocks(x, f64::from(wide), f64::from(high));
            clocks += 2_800.0 + if wide > 0 && high > 0 { inverted } else { 4_100.0 };
        }
        if self.read16(list + 10)? & super::forms::LIST_SCROLL_BAR == 0 {
            let arrows = u8::from(first != 0) + u8::from(first.wrapping_add(shown) != self.read16(list + 16)?);
            clocks += f64::from(arrows) * LIST_ARROW;
        }
        if self.read32(list + super::forms::LIST_DRAW_FUNCTION)? != 0 {
            clocks += LIST_ROW * f64::from(shown.saturating_sub(1));
        }
        Ok(clocks)
    }

    /// A form's bitmap: its resource found, locked and let go of, 9,553,
    /// and drawn, as `DmGetResource` and `WinDrawBitmap` cost.
    fn form_bitmap_clocks(&self, at: u32) -> Result<f64, Stop> {
        if self.read16(at)? & USABLE == 0 {
            return Ok(0.0);
        }
        let place = (self.read16(at + 2)? as i16, self.read16(at + 4)? as i16);
        let id = self.read16(at + 6)?;
        let Some(bitmap) = self.any_resource(*b"Tbmp", id) else {
            return Ok(0.0);
        };
        let head = super::cost::bitmap_drawn(self.drawn_in()?.depth(), |at| {
            let bytes = bitmap.get(at as usize..at as usize + 2)?;
            Some(u16::from_be_bytes([bytes[0], bytes[1]]))
        });
        Ok(10_460.0 + self.found_cost(0xA05F, *b"Tbmp", id) + self.bitmap_clocks(&head, place, true)?)
    }

    /// A control drawn: its text and, by its style and its frame, what is
    /// about it, the frame's sides by the button's height, and its letters'
    /// widths taken (825 of the forms of some 190 programs, traced: most
    /// within 300). A bold frame's are three, and a rectangle's taken as a
    /// push button's. One not usable, unless `shown`, 1,160.
    pub(super) fn control_clocks(&mut self, form: u32, at: u32, label: Option<u32>, shown: bool) -> Result<f64, Stop> {
        let attr = self.control_attr(at)?;
        if attr & USABLE == 0 && !shown {
            return Ok(NOT_USABLE);
        }
        let [left, top, width, height] = self.rect_at(at + 2)?;
        let font = self.byte(at + 17)?;
        let label = match label {
            Some(label) => label,
            None => self.read32(at + CONTROL_TEXT)?,
        };
        let text = self.string(label)?;
        let (wide, _) = Self::measured(font, &text)?;
        let origin = if form == 0 { (0, 0) } else { self.window_rectangles(form).map(|([x, y, _, _], _)| (x, y))? };
        let words = self.text_shown(font, &text, (left + (width - wide + 1) / 2, top + 1), origin)?;
        let letters = count(text.len());
        let around = match (self.byte(at + CONTROL_STYLE)?, attr >> 8 & 7) {
            (BUTTON | REPEATING_BUTTON, 0) => 11_055.0 + 314.0 * letters,
            (BUTTON | REPEATING_BUTTON, 1) => {
                68_956.0 + 153.6 * letters + 18.2 * f64::from(wide) + 126.2 * f64::from(height)
            }
            (BUTTON | REPEATING_BUTTON, 2) => 135_500.0,
            (PUSH_BUTTON, _) if attr & ON != 0 => 42_980.0 + 201.6 * letters + 86.5 * f64::from(width),
            (BUTTON | REPEATING_BUTTON | PUSH_BUTTON, _) => 29_790.0 + 241.3 * letters,
            // Its box a letter of a font's, as deep as the display.
            (CHECKBOX, _) => {
                let mark = u8::from(attr & ON != 0);
                let deeper = self.text_deeper(super::forms::CHECK_FONT, &[mark], (left, top), origin)?;
                deeper + if mark != 0 { 21_500.0 + 150.0 * letters } else { 22_300.0 + 90.0 * letters }
            }
            (SELECTOR_TRIGGER, _) => 44_550.0,
            _ => 31_000.0,
        };
        Ok(around + words)
    }

    /// Text drawn by the system, as `WinDrawChars` costs; without a ROM's
    /// fonts, 5,443 a character.
    pub(super) fn text_shown(&mut self, font: u8, text: &[u8], at: (i32, i32), origin: (i32, i32)) -> Result<f64, Stop> {
        let read = self.whole_text_clocks(font, text, at, origin)?;
        Ok(read.unwrap_or_else(|| text_guessed(text)))
    }
}

/// A text's clocks without a ROM's fonts.
fn text_guessed(text: &[u8]) -> f64 {
    3_600.0 + 5_443.0 * f64::from(u32::try_from(text.len()).unwrap_or(u32::MAX))
}
