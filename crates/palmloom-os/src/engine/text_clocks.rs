//! What `WinDrawChars` costs in the processor's clocks, read out of the
//! ROM's routines that do it and counted as the 68000 spends them, as
//! `copy_clocks` counts `WinCopyRectangle`'s. `WinDrawChars` [read out:
//! +$4B198] measures the text with `FntCharsWidth` [read out: +$3850C],
//! tries it against each edge of the clip, leaves off the characters
//! wholly past either side one at a time with `FntCharWidth` [read out:
//! +$3847C], and has `ScrDrawChars` [read out: +$39C4C] copy each glyph
//! left out of the font's bits as `ScrCopyRectangle` copies a rectangle.
//!
//! Text whole or cut at its right is held to the reference's
//! instructions [measured: case:trapcost2, case:trapcost11, traced]; text
//! cut at its left, top or bottom, and characters the font has not, to
//! the time their calls took, within some 6 clocks of each
//! [measured: case:trapcost25].

use super::copy_clocks::{glyph_copy, glyph_doubled, multiply};
use super::font::{Glyphs, Reach};
use super::{Engine, Stop};

/// The `TRAP` instruction, which the processor here counts itself when
/// the program calls.
const INSTRUCTION: u32 = 34;

/// A trap, dispatched: the instruction, and 174 for the dispatcher.
const TRAP: u32 = INSTRUCTION + 174;

/// `FntWordWrap` of no characters [read out: +$387AE].
const WRAP: u32 = 356;

/// The modes text is copied in: drawn, erased, inverted, and drawn white
/// on black.
pub(super) const PAINT: u8 = 0;
pub(super) const ERASE: u8 = 2;
pub(super) const INVERT: u8 = 3;
pub(super) const INVERTED: u8 = 5;

/// `WinDrawChars` of no characters: in and out again.
const NONE: u32 = 616;

/// `WinDrawChars` in and out, with `FntLineHeight` and `FntCharsWidth`
/// past its characters.
const AROUND: u32 = 1_588;

/// From `FntGetFontPtr` to `ScrDrawChars`' return, past its characters
/// and its multiplies.
const DRAWN: u32 = 2_418;

/// What a bitmap of two bits a pixel takes more of a text, its colors
/// found and the table of its glyphs' bytes (Chess Genius's and Lode
/// Runner's 104 texts, traced: each but one within 2 clocks).
const COLORED: u32 = 1_000;

/// A character as the text's routines find it.
struct Char {
    /// How far `FntCharWidth` says it goes, and its glyph's place and
    /// width in the font's bits.
    wide: i32,
    start: i32,
    columns: i32,
    /// `FntCharsWidth`'s clocks for it, `FntCharWidth`'s whole, and
    /// `ScrDrawChars`' to find its glyph.
    summed: u32,
    alone: u32,
    found: u32,
}

impl Char {
    fn of(glyphs: &Glyphs, c: u8) -> Self {
        let (reach, hole) = glyphs.reach(c);
        let (summed, alone) = match reach {
            Reach::Below => (106, 268),
            Reach::Past => (126, 296),
            Reach::Within if hole => (180, 410),
            Reach::Within => (188, 284),
        };
        let (start, columns, empty) = glyphs.place(c);
        let found = match reach {
            Reach::Below => 38,
            Reach::Past => 58,
            Reach::Within => 54,
        };
        Self {
            wide: glyphs.table_width(c),
            start,
            columns,
            summed,
            alone: TRAP + alone,
            // An empty glyph is the missing one instead.
            found: 64 + found + 64 + if empty { 32 } else { 10 },
        }
    }
}

/// Where text is drawn: the clip's edges, its last column and row
/// inclusive; the window's corner in its bits; and their bytes a row.
struct Place {
    clip: [i32; 4],
    origin: (i32, i32),
    row_bytes: i32,
    /// The mode the glyphs are copied in.
    mode: u8,
    /// The bits a pixel of the window's.
    depth: i32,
}

/// The font's: its line's height, its glyphs' and their bytes a row.
struct Font {
    line: i32,
    tall: i32,
    row_bytes: i32,
}

fn clocks(text: &[Char], (x, y): (i32, i32), font: &Font, place: &Place) -> u32 {
    if text.is_empty() {
        return NONE;
    }
    let [left, top, right, bottom] = place.clip;
    let mut k = AROUND + text.iter().map(|c| c.summed).sum::<u32>();
    let mut last = x + text.iter().map(|c| c.wide).sum::<i32>() - 1;
    let last_row = y + font.line - 1;
    let (mut from, mut chars) = (x, text);
    // What is cut: columns at the left, rows at the top and the bottom.
    let (mut hidden, mut above, mut below) = (0, 0, 0);

    // Each edge tried until one is passed (+$4B1E4).
    let edges = [(x < left, 28), (y < top, 20), (last > right, 20), (last_row > bottom, 32)];
    let mut inside = true;
    for (past, clocks) in edges {
        k += clocks;
        if past {
            k += if clocks == 32 { 4 } else { 2 };
            inside = false;
            break;
        }
    }
    if inside {
        k += 2;
    } else {
        for out in [x >= right, y >= bottom, last <= left] {
            k += 20;
            if out {
                return k + 2 + 10;
            }
        }
        if last_row <= top {
            return k + 32 + 10;
        }
        k += 34;
        k += if y < top { above = top - y; 20 + 40 } else { 22 };
        k += if last_row > bottom { below = last_row - bottom; 32 + 56 } else { 34 };
        if from < left {
            k += 20 + 10;
            while let Some((first, rest)) = chars.split_first() {
                k += 14 + 12 + first.alone + 4 + 4 + 4 + 12 + 8;
                if from + first.wide >= left {
                    k += 10;
                    break;
                }
                k += 8 + 4 + 8 + 4;
                from += first.wide;
                chars = rest;
            }
            k += if chars.is_empty() { 12 } else { 0 } + 40;
            hidden = left - from;
            from = left;
        } else {
            k += 22;
        }
        if last > right {
            k += 20 + 10;
            while let Some((end, rest)) = chars.split_last() {
                k += 14 + 38 + end.alone + 32;
                if last - end.wide < right {
                    k += 10;
                    break;
                }
                k += 8 + 8;
                last -= end.wide;
                chars = rest;
            }
            k += if chars.is_empty() { 12 } else { 0 } + 40;
            last = right;
        } else {
            k += 22;
        }
    }

    // `ScrDrawChars`: a signed multiply for the font's tables, 2 for each
    // change of bit in the glyphs' height; and one for the first row.
    let changes = ((font.tall << 1) ^ font.tall).count_ones();
    k += DRAWN + 2 * changes + multiply(y.max(top) + place.origin.1, place.row_bytes);
    if above > 0 {
        k += 52 + multiply(above, font.row_bytes) + 42 - 22;
    }
    if below > 0 {
        k -= 56;
    }
    let rows = font.line - above - below;
    if place.depth == 2 {
        k += COLORED;
    }
    k + drawn(chars, (from + place.origin.0, last - from + 1), hidden, (rows, place))
}

/// `ScrDrawChars`' two loops: while columns are hidden (+$39D62), and
/// after (+$39E02). `room` is the columns there are for the text.
fn drawn(chars: &[Char], (mut at, mut room): (i32, i32), mut hidden: i32, (rows, place): (i32, &Place)) -> u32 {
    let mut chars = chars.iter();
    let mut k = 0;
    let mut drawing = |c: &Char, skipped: i32, columns: i32, room: &mut i32| {
        let clocks = 160
            + if place.depth == 2 {
                glyph_doubled(c.start + skipped, at, columns, rows, place.mode)
            } else {
                glyph_copy(c.start + skipped, at, columns, rows, place.mode)
            };
        at += columns;
        *room -= columns;
        clocks
    };
    while hidden != 0 {
        let Some(c) = chars.next() else { break };
        k += 16 + c.found + 4;
        if c.columns <= hidden {
            k += 8 + 4 + 10 + 16;
            hidden -= c.columns;
        } else {
            k += 10 + 12 + 12 + 4;
            let skipped = hidden;
            hidden = 0;
            let mut columns = c.columns - skipped;
            if columns <= room {
                k += 10;
            } else {
                columns = room;
                k += 16;
                if columns <= 0 {
                    // No more room: the count cleared, and out.
                    return k + 8 + 16 + 10 + 22;
                }
                k += 10;
            }
            k += drawing(c, skipped, columns, &mut room);
        }
        k += if chars.len() == 0 { 12 } else { 10 };
    }
    if chars.len() == 0 {
        return k + 22;
    }
    k += 14 + 20;
    while let Some(c) = chars.next() {
        k += c.found + 4;
        let mut columns = c.columns;
        if columns <= room {
            k += 10;
        } else {
            columns = room;
            k += 16;
            if columns <= 0 {
                return k + 10;
            }
            k += 8;
        }
        k += drawing(c, 0, columns, &mut room);
        k += if chars.len() == 0 { 8 } else { 10 };
    }
    k
}

impl Engine {
    /// `FntCharsWidth`'s clocks, read out; without a ROM's fonts, those of
    /// characters the font has.
    pub(super) fn widths_clocks(&self) -> Result<f64, Stop> {
        let count = u32::from(self.arg16(4)?);
        let characters = match self.font_glyphs()? {
            Some(glyphs) => self
                .text(self.arg32(0)?, Some(count))?
                .iter()
                .map(|&c| Char::of(&glyphs, c).summed)
                .sum(),
            None => 188 * count,
        };
        Ok(f64::from(TRAP - INSTRUCTION + 322 + characters))
    }

    /// `FntLineWidth`'s clocks: `FntCharsWidth`'s, and 18 a character to
    /// ask whether it is a tab, which takes 235 [read out: +$386FC;
    /// measured: case:trapcost28].
    pub(super) fn line_width_clocks(&self) -> Result<f64, Stop> {
        let glyphs = self.font_glyphs()?;
        let text = self.text(self.arg32(0)?, Some(u32::from(self.arg16(4)?)))?;
        let characters: u32 = text
            .iter()
            .map(|&c| if c == b'\t' { 235 } else { 18 + glyphs.as_ref().map_or(188, |g| Char::of(g, c).summed) })
            .sum();
        Ok(f64::from(TRAP - INSTRUCTION + 322 + characters))
    }

    /// `FntWordWrap`'s clocks for the characters it looks at.
    fn looked_at_clocks(&self, text: &[u8]) -> Result<u32, Stop> {
        let glyphs = self.font_glyphs()?;
        Ok(text
            .iter()
            .map(|&c| match c {
                b' ' => 230,
                b'\t' => 399,
                _ => match glyphs.as_ref().map(|g| g.reach(c)) {
                    Some((Reach::Below, _)) => 210,
                    Some((Reach::Past, _)) => 230,
                    Some((Reach::Within, true)) => 308,
                    _ => 234,
                },
            })
            .sum())
    }

    /// `FntWordWrap`'s clocks: a part a character looked at, to where the
    /// line is full [read out: +$387AE; measured: case:trapcost28].
    pub(super) fn wrap_clocks(&self) -> Result<f64, Stop> {
        let text = self.text(self.arg32(0)?, None)?;
        let (_, seen) = super::font::wrapped(self.font()?, &text, i32::from(self.arg16(4)?));
        Ok(f64::from(TRAP - INSTRUCTION + WRAP + self.looked_at_clocks(&text[..seen])?))
    }

    /// The clocks of `FntWordWrap` called for each line of a text, in the
    /// font that is set.
    pub(super) fn lines_clocks(&self, text: &[u8], starts: &[usize], width: i32) -> Result<u32, Stop> {
        let font = self.font()?;
        let mut clocks = 0;
        for &start in starts {
            let line = text.get(start..).unwrap_or_default();
            let (_, seen) = super::font::wrapped(font, line, width);
            clocks += TRAP + WRAP + self.looked_at_clocks(&line[..seen])?;
        }
        Ok(clocks)
    }

    /// `FntWordWrapReverseNLines`' clocks: back to the newline before the
    /// position, 44 a character, the lines from there to it wrapped, and,
    /// where they are not enough, the same from there; then those too many
    /// wrapped again from the first [read out: +$38904; measured:
    /// case:trapcost28].
    pub(super) fn wrap_back_clocks(&self) -> Result<f64, Stop> {
        // The call it makes for each line, and its own around that.
        const LINE: u32 = TRAP + WRAP + 90;
        const PARAGRAPH: u32 = 300;
        let text = self.text(self.arg32(0)?, None)?;
        let (font, max) = (self.font()?, i32::from(self.arg16(4)?));
        let wanted = usize::from(self.read16(self.arg32(6)?)?);
        let mut before = usize::from(self.read16(self.arg32(10)?)?).min(text.len());
        let (mut clocks, mut lines, mut start) = (TRAP - INSTRUCTION + 300, 0, 0);
        while before > 0 {
            let mut from = before - 1;
            if from != 0 && text[from] == b'\n' {
                from -= 1;
            }
            start = text[..from].iter().rposition(|&c| c == b'\n').map_or(0, |at| at + 1);
            clocks += PARAGRAPH + 44 * u32::try_from(from - start).unwrap_or(0);
            let mut at = start;
            while at < before {
                let (length, seen) = super::font::wrapped(font, &text[at..], max);
                clocks += LINE + self.looked_at_clocks(&text[at..at + seen])?;
                // A line of nothing, which the call itself then faults.
                if length == 0 {
                    return Ok(f64::from(clocks));
                }
                (at, lines) = (at + length, lines + 1);
            }
            if start == 0 || lines >= wanted {
                break;
            }
            before = start;
        }
        for _ in wanted..lines {
            let (length, seen) = super::font::wrapped(font, &text[start..], max);
            clocks += LINE + self.looked_at_clocks(&text[start..start + seen])?;
            start += length;
        }
        Ok(f64::from(clocks))
    }

    /// `WinDrawChars`' clocks of text in a font, whole on the display, at a
    /// point of a window; none without a ROM's fonts.
    pub(super) fn whole_text_clocks(&mut self, font: u8, text: &[u8], at: (i32, i32), origin: (i32, i32)) -> Result<Option<f64>, Stop> {
        self.text_clocks_within(font, text, at, origin, [0, 0, 159, 159])
    }

    /// The same of a form's title, which is inverted: as drawn in a window
    /// of one bit a pixel, to which the title's own clocks are fitted, and
    /// what it costs more inverted in one of two.
    pub(super) fn title_text_clocks(&mut self, font: u8, text: &[u8], at: (i32, i32), origin: (i32, i32)) -> Result<Option<f64>, Stop> {
        let clip = [0, 0, 159, 159];
        let place = |mode: u8, depth: i32| Place { clip, origin, row_bytes: 20 * depth, mode, depth };
        let Some(drawn) = self.text_clocks_at(font, text, at, &place(PAINT, 1))? else { return Ok(None) };
        if self.drawn_in()?.depth() != 2 {
            return Ok(Some(drawn));
        }
        let deep = self.text_clocks_at(font, text, at, &place(INVERT, 2))?;
        let plain = self.text_clocks_at(font, text, at, &place(INVERT, 1))?;
        Ok(deep.zip(plain).map(|(deep, plain)| drawn + deep - plain))
    }

    /// What a text drawn costs more in a window of two bits a pixel than in
    /// one of one; nothing in any other.
    pub(super) fn text_deeper(&mut self, font: u8, text: &[u8], at: (i32, i32), origin: (i32, i32)) -> Result<f64, Stop> {
        if self.drawn_in()?.depth() != 2 {
            return Ok(0.0);
        }
        let place = |depth: i32| Place { clip: [0, 0, 159, 159], origin, row_bytes: 20 * depth, mode: PAINT, depth };
        let deep = self.text_clocks_at(font, text, at, &place(2))?;
        let plain = self.text_clocks_at(font, text, at, &place(1))?;
        Ok(deep.zip(plain).map_or(0.0, |(deep, plain)| deep - plain))
    }

    /// The same of what a clip, in the window's coordinates, shows of it.
    pub(super) fn text_clocks_within(
        &mut self,
        font: u8,
        text: &[u8],
        at: (i32, i32),
        origin: (i32, i32),
        clip: [i32; 4],
    ) -> Result<Option<f64>, Stop> {
        let depth = self.drawn_in()?.depth();
        if depth > 2 {
            return Ok(None);
        }
        self.text_clocks_at(font, text, at, &Place { clip, origin, row_bytes: 20 * depth, mode: PAINT, depth })
    }

    fn text_clocks_at(&mut self, font: u8, text: &[u8], at: (i32, i32), place: &Place) -> Result<Option<f64>, Stop> {
        let current = std::mem::replace(&mut self.font, font);
        let glyphs = self.font_glyphs().map(|glyphs| glyphs.map(|glyphs| text.iter().map(|&c| Char::of(&glyphs, c)).collect::<Vec<_>>()));
        let line = self.line_height();
        self.font = current;
        let Some(chars) = glyphs? else { return Ok(None) };
        let header = self.header_of(font)?;
        let font = Font { line: line?, tall: i32::from(header[7]), row_bytes: i32::from(header[12]) * 2 };
        Ok(Some(f64::from(clocks(&chars, at, &font, place) - INSTRUCTION)))
    }

    /// `WinDrawChars`' clocks, and by its mode `WinEraseChars`',
    /// `WinInvertChars`' and `WinDrawInvertedChars`' [read out: +$4B354 to
    /// +$4B3EC; measured:
    /// case:trapcost30], read out; None where they are not, for
    /// `chars_fitted`: underlined, or in a bitmap of more than one bit a
    /// pixel. A font a program defined is taken to lie past the window's
    /// bits, as the ROM's do, not measured.
    pub(super) fn text_clocks(&self, mode: u8) -> Result<Option<f64>, Stop> {
        let window = self.drawn_in()?;
        if window.depth() > 2 || self.underlined() {
            return Ok(None);
        }
        let Some(glyphs) = self.font_glyphs()? else {
            return Ok(None);
        };
        let count = i32::from(self.arg16(4)? as i16).max(0) as u32;
        let text: Vec<Char> =
            self.text(self.arg32(0)?, Some(count))?.iter().map(|&c| Char::of(&glyphs, c)).collect();
        let header = self.header()?;
        let font = Font {
            line: self.line_height()?,
            tall: i32::from(header[7]),
            row_bytes: i32::from(header[12]) * 2,
        };
        let clip = window.clip;
        let place = Place {
            clip: [clip.left, clip.top, clip.right - 1, clip.bottom - 1],
            origin: window.origin(),
            row_bytes: window.row_bytes(),
            mode,
            depth: window.depth(),
        };
        let at = (self.coord(6)?, self.coord(8)?);
        Ok(Some(f64::from(clocks(&text, at, &font, &place) - INSTRUCTION)))
    }
}

#[cfg(test)]
mod tests {
    use super::{clocks, Char, Font, Place};

    /// Characters the font has, each `(start, columns)` in its bits.
    fn chars(glyphs: &[(i32, i32)]) -> Vec<Char> {
        glyphs
            .iter()
            .map(|&(start, columns)| Char { wide: columns, start, columns, summed: 188, alone: 492, found: 192 })
            .collect()
    }

    /// The calls as traced, in the standard font: each its instructions
    /// counted, and 8 more where text is drawn for the signed multiply,
    /// whose operand the trace does not hold.
    #[test]
    fn calls_as_traced() {
        let font = Font { line: 11, tall: 11, row_bytes: 146 };
        let draw = |glyphs: &[(i32, i32)], at, clip| {
            let place = Place { clip, origin: (0, 0), row_bytes: 20, mode: 0, depth: 1 };
            clocks(&chars(glyphs), at, &font, &place)
        };
        let whole = [0, 0, 159, 159];
        let seventy = [(240, 5), (330, 5), (378, 2), (380, 8), (2, 2), (233, 7), (257, 5)];
        assert_eq!(draw(&seventy[..1], (10, 20), whole), 9_176 + 8);
        assert_eq!(draw(&seventy, (10, 20), whole), 41_840 + 8);
        let palm_os = [&seventy[..], &[(2, 2)]].concat();
        let palms = |count| palm_os.iter().copied().cycle().take(count).collect::<Vec<_>>();
        assert_eq!(draw(&palms(28), (10, 20), whole), 155_330 + 8);
        assert_eq!(draw(&palms(10), (0, 0), whole), 59_224 + 8);
        let digits: Vec<_> = (0..10).map(|digit| (75 + 5 * digit, 5)).collect();
        assert_eq!(draw(&digits, (0, 0), whole), 60_142 + 8);
        assert_eq!(draw(&digits, (10, 0), whole), 60_392 + 8);
        assert_eq!(draw(&digits, (0, 0), [0, 0, 24, 159]), 36_514 + 8);
        assert_eq!(draw(&digits, (0, 0), [100, 0, 119, 159]), 3_570);
    }
}
