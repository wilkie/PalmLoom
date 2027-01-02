//! The Font Manager's measures of text, as `text` recorded them: each
//! font's metrics, the width of strings, and where text wraps. Nothing
//! here draws: the glyphs are the ROM's.

// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use std::borrow::Cow;

use super::window::{self, Mode};
use super::{Answer, Engine, Stop, fault};
use crate::fonts::{FONTS, HEADER, WIDTH};

/// Tab stops, every so many pixels: `fntTabChrWidth`
/// [measured: case:text#chars].
const TAB_STOP: i32 = 20;
/// `FontType`'s size.
const HEADER_BYTES: u32 = 26;

const TAB: u8 = b'\t';
const SPACE: u8 = b' ';
const NEWLINE: u8 = b'\n';

pub(super) fn width(font: usize, c: u8) -> i32 {
    i32::from(WIDTH[font][usize::from(c)])
}

/// A line's width, a tab to its stop from the line's start, as a field
/// draws it [measured: case:keyboardlayouts#numbers, a tab at a line's
/// start 20 wide in the keyboard's field].
pub(super) fn line_width(font: usize, text: &[u8]) -> i32 {
    text.iter().fold(0, |x, &c| if c == TAB { tab(x) } else { x + width(font, c) })
}

/// Where a tab starting at `x` ends: the next stop.
pub(super) fn tab(x: i32) -> i32 {
    (x / TAB_STOP + 1) * TAB_STOP
}

/// The first line's length, as `FntWordWrap` finds it: up to and with a
/// newline; spaces and tabs, tabs to their stops, never too wide, and
/// taken with the word before them; a word that is too wide put on the
/// next line, or, alone on its line, broken where it no longer fits, even
/// before its first character [measured: case:text#wrap]. A space or a tab
/// where the line is full already ends it after the space before, or, the
/// first on it, after itself, the spaces that follow taken and a newline
/// after them; a newline past the width after a tab goes on the next
/// line [read out: +$387AC; measured: case:wrapedges].
pub(super) fn wrap(font: usize, text: &[u8], max: i32) -> usize {
    wrapped(font, text, max).0
}

/// As `wrap`, and how many characters it looks at to say so.
pub(super) fn wrapped(font: usize, text: &[u8], max: i32) -> (usize, usize) {
    let (mut x, mut at, mut after_space) = (0, 0, 0);
    while let Some(&c) = text.get(at) {
        at += 1;
        if c == SPACE || c == TAB {
            if x >= max {
                let mut end = if after_space == 0 { at } else { after_space };
                while text.get(end) == Some(&SPACE) {
                    end += 1;
                }
                return (end + usize::from(text.get(end) == Some(&NEWLINE)), at);
            }
            after_space = at;
            x = if c == TAB { tab(x) } else { x + width(font, c) };
        } else if c == NEWLINE {
            return (if x > max && at > 1 && text[at - 2] != SPACE { after_space } else { at }, at);
        } else {
            x += width(font, c);
            if x > max {
                return (if after_space == 0 { at - 1 } else { after_space }, at);
            }
        }
    }
    (at, at)
}

/// Where each line begins, and one more after a last newline. None where
/// a line would be empty, and the reference's routine would not come back
/// [measured: case:text#wrap, the calls that are not in it].
pub(super) fn starts(font: usize, text: &[u8], max: i32) -> Option<Vec<usize>> {
    let mut starts = Vec::new();
    let mut at = 0;
    while at < text.len() {
        starts.push(at);
        let length = wrap(font, &text[at..], max);
        if length == 0 {
            return None;
        }
        at += length;
    }
    if text.last() == Some(&NEWLINE) {
        starts.push(text.len());
    }
    Some(starts)
}

/// The first number of a program's own fonts.
const OWN_FONTS: u8 = 128;

impl Engine {
    /// The font text is measured in, one of the eight: measuring in a font
    /// a program defined is not measured but where `fontdefine` does.
    pub(super) fn font(&self) -> Result<usize, Stop> {
        let font = usize::from(self.standing(self.font));
        if font >= FONTS {
            return fault(format!("text measured in font {font}, defined: not measured"));
        }
        Ok(font)
    }

    /// The font a number stands for: a program's own place with no font
    /// defined for it, the standard one [read out: Palm III ROM 3.0
    /// +$382DC; measured: case:oddargs#128].
    fn standing(&self, font: u8) -> u8 {
        if font >= OWN_FONTS && self.defined(font).is_none() { 0 } else { font }
    }

    /// Where a font a program defined is, if the font is one.
    fn defined(&self, font: u8) -> Option<u32> {
        self.defined_fonts
            .iter()
            .find(|(id, _)| *id == font)
            .map(|&(_, at)| at)
    }

    /// The font's `FontType`, a defined font's as its program made it.
    pub(super) fn header(&self) -> Result<[i16; 13], Stop> {
        self.header_of(self.font)
    }

    /// A font's `FontType`, by its number.
    pub(super) fn header_of(&self, font: u8) -> Result<[i16; 13], Stop> {
        if let Some(at) = self.defined(font) {
            let mut header = [0; 13];
            for (index, field) in header.iter_mut().enumerate() {
                *field = self.read16(at + index as u32 * 2)? as i16;
            }
            return Ok(header);
        }
        match HEADER.get(usize::from(self.standing(font))) {
            Some(header) => Ok(*header),
            None => fault(format!("text measured in font {font}, defined: not measured")),
        }
    }

    /// A character's width in the font: a defined font's from its own
    /// table, as a missing glyph's where it has not the character, -1
    /// where that is the table's end [measured: case:fontdefine].
    pub(super) fn char_width(&self, c: u8) -> Result<i32, Stop> {
        match self.defined(self.font) {
            Some(at) => Ok(self.defined_glyphs(at)?.table_width(c)),
            None => Ok(width(self.font()?, c)),
        }
    }

    /// The font's glyphs, a ROM font's or a defined one's; None where no
    /// ROM was read.
    pub(super) fn font_glyphs(&self) -> Result<Option<Cow<'_, Glyphs>>, Stop> {
        Ok(match self.defined(self.font) {
            Some(at) => Some(Cow::Owned(self.defined_glyphs(at)?)),
            None => self.glyphs.as_ref().and_then(|all| all.get(usize::from(self.standing(self.font)))).map(Cow::Borrowed),
        })
    }

    /// Whether text is drawn underlined.
    pub(super) fn underlined(&self) -> bool {
        self.underline != 0
    }

    /// A defined font's glyphs, read where its program keeps them.
    fn defined_glyphs(&self, at: u32) -> Result<Glyphs, Stop> {
        let header = (0..13)
            .map(|index| Ok(self.read16(at + index * 2)? as i16))
            .collect::<Result<Vec<_>, Stop>>()?;
        let (first, last, ow) = (i32::from(header[1]), i32::from(header[2]), i32::from(header[8]));
        if last < first || ow <= 0 {
            return fault("a font defined with no characters: not measured");
        }
        let end = 16 + ow as u32 * 2 + (last - first + 3) as u32 * 2;
        let bytes = (0..end).map(|offset| self.byte(at + offset)).collect::<Result<_, Stop>>()?;
        Ok(Glyphs { bytes })
    }

    /// `Err FntDefineFont(FontID font, FontPtr fontP)`: the font kept where
    /// its program made it, for its id from 128; again, and it is replaced
    /// [measured: case:fontdefine]. One past the four places there are
    /// makes them as many as its own place, and so has none itself: it
    /// cannot be set till another further is defined [read out: +$3839C;
    /// measured: case:oddargs#defined].
    pub(super) fn fnt_define_font(&mut self) -> Answer {
        let font = self.byte_arg(0)?;
        let at = self.arg32(2)?;
        // One below is kept where no text of the font's is looked for
        // [read out: Palm III ROM 3.0 +$3831E; measured: case:prefall].
        if font < OWN_FONTS {
            return self.answer_number(0);
        }
        self.defined_glyphs(at)?;
        self.font_places = self.font_places.max(font - OWN_FONTS);
        self.defined_fonts.retain(|(id, _)| *id != font);
        self.defined_fonts.push((font, at));
        self.answer_number(0)
    }

    /// Text's width in a font, and the font's line height.
    pub(super) fn measured(font: u8, text: &[u8]) -> Result<(i32, i32), Stop> {
        let Some(header) = HEADER.get(usize::from(font)) else {
            return fault(format!("font {font}: none such"));
        };
        let wide = text.iter().map(|&c| width(usize::from(font), c)).sum();
        Ok((wide, i32::from(header[7]) + i32::from(header[11])))
    }

    fn byte_arg(&self, offset: u32) -> Result<u8, Stop> {
        self.byte(self.cpu.registers.sp() + offset)
    }

    /// A string of a length, or to its terminator where the length is
    /// none.
    pub(super) fn text(&self, at: u32, length: Option<u32>) -> Result<Vec<u8>, Stop> {
        match length {
            Some(length) => (0..length).map(|index| self.byte(at + index)).collect(),
            None => self.string(at),
        }
    }

    /// `FontID FntGetFont(void)`: the standard font at launch
    /// [measured: case:text#font].
    pub(super) fn fnt_get_font(&mut self) -> Answer {
        self.cpu.registers.d[0] = u32::from(self.font);
        Ok(())
    }

    /// `FontID FntSetFont(FontID font)`: the one before. One past the
    /// eight, or past the places a program's own have, is the standard
    /// font set [read out: Palm III ROM 3.0 +$3826C; measured:
    /// case:oddargs#FntSetFont].
    pub(super) fn fnt_set_font(&mut self) -> Answer {
        let font = self.byte_arg(0)?;
        let there = match font.checked_sub(OWN_FONTS) {
            Some(place) => place < self.font_places,
            None => usize::from(font) < FONTS,
        };
        self.cpu.registers.d[0] = u32::from(self.font);
        self.font = if there { font } else { 0 };
        Ok(())
    }

    /// `FontPtr FntGetFontPtr(void)`: the font's header, and nothing after
    /// it here: its glyphs are the ROM's. A font defined, where its
    /// program made it [measured: case:fontdefine].
    pub(super) fn fnt_get_font_ptr(&mut self) -> Answer {
        if let Some(at) = self.defined(self.font) {
            self.cpu.registers.a[0] = at;
            return Ok(());
        }
        if self.font_headers == 0 {
            self.font_headers = self.chunk(HEADER_BYTES * FONTS as u32)?;
            for (font, header) in HEADER.iter().enumerate() {
                for (index, &field) in header.iter().enumerate() {
                    let at = self.font_headers + font as u32 * HEADER_BYTES + index as u32 * 2;
                    self.write16(at, field as u16)?;
                }
            }
        }
        self.cpu.registers.a[0] = self.font_headers + self.font()? as u32 * HEADER_BYTES;
        Ok(())
    }

    /// `FntBaseLine`, the ascent; `FntCharHeight`, the font rectangle's
    /// height; `FntLineHeight`, that and the leading;
    /// `FntAverageCharWidth`, the font rectangle's width;
    /// `FntDescenderHeight`, the descent [measured: case:text#font].
    pub(super) fn fnt_base_line(&mut self) -> Answer {
        self.answer_number(i32::from(self.header()?[9]))
    }
    pub(super) fn fnt_char_height(&mut self) -> Answer {
        self.answer_number(i32::from(self.header()?[7]))
    }
    /// The font's line height, as `FntLineHeight` answers.
    pub(super) fn line_height(&self) -> Result<i32, Stop> {
        let header = self.header()?;
        Ok(i32::from(header[7]) + i32::from(header[11]))
    }

    pub(super) fn fnt_line_height(&mut self) -> Answer {
        let header = self.header()?;
        self.answer_number(i32::from(header[7]) + i32::from(header[11]))
    }
    pub(super) fn fnt_average_char_width(&mut self) -> Answer {
        self.answer_number(i32::from(self.header()?[6]))
    }
    pub(super) fn fnt_descender_height(&mut self) -> Answer {
        self.answer_number(i32::from(self.header()?[10]))
    }

    /// `Int16 FntCharWidth(Char ch)`.
    pub(super) fn fnt_char_width(&mut self) -> Answer {
        let c = self.byte_arg(0)?;
        let wide = self.char_width(c)?;
        self.answer_number(wide)
    }

    /// `Int16 FntCharsWidth(Char const *chars, Int16 len)`: the widths
    /// added, a tab and a newline as wide as their glyphs.
    pub(super) fn fnt_chars_width(&mut self) -> Answer {
        let text = self.text(self.arg32(0)?, Some(u32::from(self.arg16(4)?)))?;
        let mut wide = 0;
        for &c in &text {
            wide += self.char_width(c)?;
        }
        self.answer_number(wide)
    }

    /// `Int16 FntLineWidth(Char const *pChars, UInt16 length)`: the same,
    /// a tab to its stop.
    pub(super) fn fnt_line_width(&mut self) -> Answer {
        let text = self.text(self.arg32(0)?, Some(u32::from(self.arg16(4)?)))?;
        let font = self.font()?;
        self.answer_number(line_width(font, &text))
    }

    /// `void FntCharsInWidth(Char const *string, Int16 *stringWidthP,
    /// Int16 *stringLengthP, Boolean *fitWithinWidth)`: as many characters
    /// as fit, a tab as wide as its glyph, to a newline; spaces and tabs
    /// at the end left out; and whether every character but those fitted
    /// [measured: case:text#chars].
    pub(super) fn fnt_chars_in_width(&mut self) -> Answer {
        let (string, width_at, length_at, fits_at) = (
            self.arg32(0)?,
            self.arg32(4)?,
            self.arg32(8)?,
            self.arg32(12)?,
        );
        let max = i32::from(self.read16(width_at)? as i16);
        let length = i32::from(self.read16(length_at)? as i16).max(0) as u32;
        let mut text = self.text(string, Some(length))?;
        // The string ends at its NUL, whatever the length says: the
        // Address Book gives the width for the length, and its names fit
        // [measured: case:address#first].
        if let Some(end) = text.iter().position(|&c| c == 0) {
            text.truncate(end);
        }
        let font = self.font()?;
        let (mut x, mut count) = (0, 0);
        for &c in &text {
            if c == NEWLINE || x + width(font, c) > max {
                break;
            }
            x += width(font, c);
            count += 1;
        }
        // What is left spaces and tabs alone, to the string's own end, it
        // fits all the same [read out: Palm III ROM 3.0 +$38686; measured:
        // case:txtcalls].
        let fits = count as u32 == length || {
            let mut rest = string + count as u32;
            while matches!(self.byte(rest)?, SPACE | TAB) {
                rest += 1;
            }
            self.byte(rest)? == 0
        };
        while count > 0 && (text[count - 1] == SPACE || text[count - 1] == TAB) {
            count -= 1;
            x -= width(font, text[count]);
        }
        self.write16(width_at, x as u16)?;
        self.write16(length_at, count as u16)?;
        self.write(fits_at, &[u8::from(fits)])
    }

    /// `UInt16 FntWordWrap(Char const *chars, UInt16 maxWidth)`.
    pub(super) fn fnt_word_wrap(&mut self) -> Answer {
        let text = self.text(self.arg32(0)?, None)?;
        let max = i32::from(self.arg16(4)?);
        self.answer_number(wrap(self.font()?, &text, max) as i32)
    }

    fn lines(&self, text: &[u8], max: i32) -> Result<Vec<usize>, Stop> {
        starts(self.font()?, text, max).map_or_else(
            || {
                fault(format!(
                    "{max} pixels: narrower than a character, and the reference does not come back"
                ))
            },
            Ok,
        )
    }

    /// `void FntGetScrollValues(Char const *chars, UInt16 width, UInt16
    /// scrollPos, UInt16 *linesP, UInt16 *topLine)`: how many lines, and
    /// which the position is in [measured: case:text#wrap].
    pub(super) fn fnt_get_scroll_values(&mut self) -> Answer {
        let text = self.text(self.arg32(0)?, None)?;
        let (max, position) = (i32::from(self.arg16(4)?), usize::from(self.arg16(6)?));
        let starts = self.lines(&text, max)?;
        // `FntWordWrap` for each, and 117 clocks about it [read out:
        // +$38A0A; Mail's message of 46 lines, 257,305: case:mailreply,
        // traced].
        let clocks = self.lines_clocks(&text, &starts, max)?;
        self.cpu.cycles += u64::from(clocks) + 117 * starts.len() as u64 + 200;
        let top = starts
            .iter()
            .rposition(|&start| start <= position)
            .unwrap_or(0);
        self.write16(self.arg32(8)?, starts.len() as u16)?;
        self.write16(self.arg32(12)?, top as u16)
    }

    /// `void FntWordWrapReverseNLines(Char const *const chars, UInt16
    /// maxWidth, UInt16 *linesToScrollP, UInt16 *scrollPosP)`: the start
    /// of the line so many before the position, and how many that was. A
    /// paragraph at a time back, its lines counted from its start to the
    /// position or past it, then down again by the lines too many: of no
    /// lines asked, or from within a line, it is the lines' starts that are
    /// come to and not the position [read out: Palm III ROM 3.0 +$38904;
    /// measured: case:unrun2#back]. The empty string does not come back.
    pub(super) fn fnt_word_wrap_reverse_n_lines(&mut self) -> Answer {
        let text = self.text(self.arg32(0)?, None)?;
        if text.is_empty() {
            return fault("FntWordWrapReverseNLines of nothing: the reference does not come back");
        }
        let max = i32::from(self.arg16(4)?);
        let (lines_at, position_at) = (self.arg32(6)?, self.arg32(10)?);
        let wanted = self.read16(lines_at)?;
        let mut position = usize::from(self.read16(position_at)?);
        if position == 0 {
            // The device looks past the string's end for a line's.
            return self.write16(lines_at, 0);
        }
        let font = self.font()?;
        let mut from = position - 1;
        if from != 0 && text.get(from) == Some(&b'\n') {
            from -= 1;
        }
        let mut lines = 0;
        let mut start;
        loop {
            start = text[..from.min(text.len())].iter().rposition(|&c| c == b'\n').map_or(0, |at| at + 1);
            let mut at = start;
            while at < position {
                let line = text.get(at..).map_or(0, |rest| wrap(font, rest, max));
                if line == 0 {
                    return fault("FntWordWrapReverseNLines of a line of nothing: the reference does not come back");
                }
                lines += 1;
                at += line;
            }
            if start == 1 {
                start = 0;
                lines += 1;
            }
            if start == 0 || lines >= wanted {
                break;
            }
            position = start;
            from = position - 2;
        }
        for _ in wanted..lines {
            start += text.get(start..).map_or(0, |rest| wrap(font, rest, max));
        }
        if lines < wanted {
            self.write16(lines_at, lines)?;
        }
        self.write16(position_at, start as u16)
    }
}

/// Where a character falls against a font's first and last.
#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum Reach {
    Below,
    Within,
    Past,
}

/// A font's glyphs, from a ROM: its `FontType`, its bit image, its
/// location table and its offset and width table, as the Macintosh's
/// `NFNT` lays them out [read out: the ROM, where each font's measured
/// header is found once].
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Glyphs {
    bytes: Vec<u8>,
}

impl Glyphs {
    fn field(&self, index: usize) -> i32 {
        i32::from(i16::from_be_bytes([
            self.bytes[index * 2],
            self.bytes[index * 2 + 1],
        ]))
    }

    /// The font whose header this is, in a ROM: None where it is not there
    /// once.
    fn find(rom: &[u8], header: &[i16; 13]) -> Option<Self> {
        let key: Vec<u8> = header
            .iter()
            .flat_map(|field| field.to_be_bytes())
            .collect();
        let mut found = rom
            .windows(key.len())
            .enumerate()
            .filter(|(_, window)| *window == key.as_slice());
        let (at, _) = found.next()?;
        if found.next().is_some() {
            return None;
        }
        let (first, last, ow) = (
            i32::from(header[1]),
            i32::from(header[2]),
            i32::from(header[8]),
        );
        let end = 16 + ow as usize * 2 + (last - first + 3) as usize * 2;
        rom.get(at..at + end).map(|bytes| Self {
            bytes: bytes.to_vec(),
        })
    }

    /// A character's glyph: where it is in the image, how wide it is
    /// there, and how far the pen moves. A character the font has not is
    /// its missing-character glyph. The glyph is drawn at the pen: the
    /// table's offsets and `kernMax` are not used, as the bold font's
    /// three glyphs of offset 0 against a `kernMax` of -1 show
    /// [measured: case:glyphs#font 1 from 128, case:glyphs#font 1 from 144].
    /// The pen moves as wide as the glyph is in the image, not as wide as
    /// the table says, which `FntCharWidth` answers: the symbol font's
    /// character 16 is 10 in the one and 8 in the other
    /// [measured: case:glyphs#font 3 from 16].
    fn glyph(&self, c: u8) -> (i32, i32, i32) {
        let index = self.index(c);
        let (height, row_words) = (self.field(7), self.field(12));
        let word = |at: usize| u16::from_be_bytes([self.bytes[at], self.bytes[at + 1]]);
        let locations = 26 + (row_words * 2 * height) as usize;
        let start = i32::from(word(locations + index as usize * 2));
        let end = i32::from(word(locations + index as usize * 2 + 2));
        (start, end - start, end - start)
    }

    /// Where a character is in the font's tables: its own place, or the
    /// missing glyph's where the font has it not or marks it none.
    fn index(&self, c: u8) -> i32 {
        let (first, last, ow) = (self.field(1), self.field(2), self.field(8));
        let missing = last - first + 1;
        let word = |at: usize| u16::from_be_bytes([self.bytes[at], self.bytes[at + 1]]);
        let ow_at = |index: i32| 16 + ow as usize * 2 + index as usize * 2;
        let c = i32::from(c);
        let index = if (first..=last).contains(&c) {
            c - first
        } else {
            missing
        };
        if word(ow_at(index)) == 0xFFFF { missing } else { index }
    }

    /// Where a character falls in the font, and whether its table marks it
    /// none.
    pub(super) fn reach(&self, c: u8) -> (Reach, bool) {
        let (first, last) = (self.field(1), self.field(2));
        let c = i32::from(c);
        if c < first {
            return (Reach::Below, false);
        }
        if c > last {
            return (Reach::Past, false);
        }
        let at = 16 + self.field(8) as usize * 2 + (c - first) as usize * 2;
        (Reach::Within, self.bytes[at + 1] == 0xFF)
    }

    /// Where a character's glyph is in the image, its columns there, and
    /// whether the missing glyph stands for its own, empty one.
    pub(super) fn place(&self, c: u8) -> (i32, i32, bool) {
        let (start, columns, _) = self.glyph(c);
        let (reach, hole) = self.reach(c);
        (start, columns, reach == Reach::Within && hole)
    }

    /// A character's width as the font's table says, its low byte, with
    /// its sign.
    pub(super) fn table_width(&self, c: u8) -> i32 {
        let at = 16 + self.field(8) as usize * 2 + self.index(c) as usize * 2;
        i32::from(self.bytes[at + 1] as i8)
    }

    fn bit(&self, column: i32, row: i32) -> bool {
        let row_bytes = self.field(12) * 2;
        let at = 26 + (row * row_bytes + column / 8) as usize;
        self.bytes[at] & (0x80 >> (column % 8)) != 0
    }
}

/// Each of the eight fonts' glyphs in a ROM, or None where any is not.
pub fn glyphs_in(rom: &[u8]) -> Option<Vec<Glyphs>> {
    HEADER
        .iter()
        .map(|header| Glyphs::find(rom, header))
        .collect()
}

/// How text is drawn: the cell painted, or the glyph's pixels alone.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Ink {
    Paint,
    PaintInverted,
    Erase,
    Invert,
}

impl Engine {
    /// The fonts' glyphs, read from a person's ROM: text is drawn with
    /// them, and cannot be drawn without. False where the ROM has not all
    /// eight fonts measured.
    pub fn read_fonts(&mut self, rom: &[u8]) -> bool {
        self.glyphs = glyphs_in(rom);
        self.rom_databases = super::rom::databases_in(rom).unwrap_or_default();
        self.rom_sizes = super::rom::sizes_in(rom).unwrap_or_default();
        self.events.small.card = super::rom::card_in(rom);
        self.midi = super::sounds::Midi::Unread(rom.to_vec().into());
        self.reset_databases();
        let _ = self.protect_system_databases();
        self.glyphs.is_some()
    }

    /// The text traps: `(const Char *chars, Int16 len, Coord x, Coord y)`.
    /// The text's rectangle is as wide as `FntCharsWidth` says and as high
    /// as the font, and nothing is drawn past it, though the glyphs within
    /// are placed by their own widths [measured: case:glyphs#font 3 from
    /// 16]. Painting makes it white, or black inverted, and draws the
    /// glyphs in it; erasing and inverting touch the glyph's pixels alone
    /// [measured: case:glyphs#modes]. An underline, gray or solid, is
    /// black on the even columns of the bits drawn in, in the rectangle's
    /// last row, over what painted, erased and inverted text alike leave
    /// there [measured: case:glyphs#underline, case:patternplace]; at two
    /// bits, the lighter gray all along, a glyph's black kept [read out: Palm III ROM 3.0
    /// +$39EAC; measured: case:corpus/loderunnerstate].
    fn win_chars(&mut self, ink: Ink) -> Answer {
        let length = i32::from(self.arg16(4)? as i16).max(0) as u32;
        let text = self.text(self.arg32(0)?, Some(length))?;
        let (pen, top) = (self.coord(6)?, self.coord(8)?);
        let font = self.font;
        self.draw_text(font, &text, (pen, top), ink)
    }

    /// Text drawn in a font in the draw window, as the text traps draw it.
    pub(super) fn draw_text(
        &mut self,
        font: u8,
        text: &[u8],
        (mut pen, top): (i32, i32),
        ink: Ink,
    ) -> Answer {
        let font = self.standing(font);
        let defined = self.defined(font);
        let glyphs = match defined {
            Some(at) => self.defined_glyphs(at)?,
            None => match self.glyphs.as_ref().and_then(|all| all.get(usize::from(font))) {
                Some(glyphs) => glyphs.clone(),
                None => return fault("text drawn, and no ROM's fonts to draw it with"),
            },
        };
        let height = glyphs.field(7);
        // A defined font's widths are its own table's; the rectangle is as
        // wide as they say or as the glyphs are, the less: a table width
        // wider than its glyph leaves the inverted ground short
        // [measured: case:fontdefine#drawn], narrower cuts the glyph
        // [measured: case:glyphs#font 3 from 16].
        let table: i32 = text
            .iter()
            .map(|&c| match defined {
                Some(_) => glyphs.table_width(c),
                None => width(usize::from(font), c),
            })
            .sum();
        let drawn: i32 = text.iter().map(|&c| glyphs.glyph(c).2).sum();
        let wide = table.min(drawn);
        let window = self.drawn_in()?;
        // Past an edge of the clip, text that shows one column of itself or
        // one row, at the clip's own edge, is taken to show none
        // [measured: case:textedge] [read out: +$4B204].
        let (last, last_row) = (pen + table - 1, top + height - 1);
        let edges = window.clip;
        let past = pen < edges.left || top < edges.top || last >= edges.right || last_row >= edges.bottom;
        if past
            && (pen >= edges.right - 1
                || top >= edges.bottom - 1
                || last <= edges.left
                || last_row <= edges.top)
        {
            return Ok(());
        }
        let clip = window::Bounds {
            left: window.clip.left.max(pen),
            top: window.clip.top.max(top),
            right: window.clip.right.min(pen + wide),
            bottom: window.clip.bottom.min(top + height),
        };
        if matches!(ink, Ink::Paint | Ink::PaintInverted) {
            let ground = if ink == Ink::Paint {
                Mode::Erase
            } else {
                Mode::Draw
            };
            for y in top..top + height {
                for x in pen..pen + wide {
                    self.plot_in(&window, clip, x, y, ground)?;
                }
            }
        }
        let mode = match ink {
            Ink::Paint => Mode::Draw,
            Ink::PaintInverted | Ink::Erase => Mode::Erase,
            Ink::Invert => Mode::Invert,
        };
        let left = pen;
        for &c in text {
            let (start, columns, advance) = glyphs.glyph(c);
            for row in 0..height {
                for column in 0..columns {
                    if glyphs.bit(start + column, row) {
                        self.plot_in(&window, clip, pen + column, top + row, mode)?;
                    }
                }
            }
            pen += advance;
        }
        if self.underline != 0 {
            let y = top + height - 1;
            if window.depth() == 1 {
                for x in (left..left + wide).filter(|&x| window.even(x)) {
                    self.plot_in(&window, clip, x, y, Mode::Draw)?;
                }
            } else {
                for x in left..left + wide {
                    if clip.left <= x && x < clip.right && clip.top <= y && y < clip.bottom {
                        let was = self.pixel(&window, x, y)?;
                        self.plot_in(&window, clip, x, y, Mode::Value(was | 1))?;
                    }
                }
            }
        }
        Ok(())
    }

    pub(super) fn win_draw_chars(&mut self) -> Answer {
        self.win_chars(Ink::Paint)
    }
    pub(super) fn win_draw_inverted_chars(&mut self) -> Answer {
        self.win_chars(Ink::PaintInverted)
    }
    pub(super) fn win_erase_chars(&mut self) -> Answer {
        self.win_chars(Ink::Erase)
    }
    pub(super) fn win_invert_chars(&mut self) -> Answer {
        self.win_chars(Ink::Invert)
    }

    /// `UnderlineModeType WinSetUnderlineMode(UnderlineModeType mode)`: the
    /// one before [measured: case:glyphs#underline].
    pub(super) fn win_set_underline_mode(&mut self) -> Answer {
        let mode = self.byte_arg(0)?;
        self.cpu.registers.d[0] = u32::from(self.underline);
        self.underline = mode;
        Ok(())
    }
}
