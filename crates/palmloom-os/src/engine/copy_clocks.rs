//! What `WinCopyRectangle` costs in the processor's clocks, read out of
//! the ROM's routines that do it and counted as the 68000 spends them:
//! `WinCopyRectangle` itself, which clips the rectangle to each window
//! with `WinClipRectangle` [read out: +$4B044, +$4AEA0]; and
//! `ScrCopyRectangle` [read out: +$39A38], which works out the words a
//! row spans and their masks [read out: +$3A1AA], then copies rows
//! forwards, or backwards from the last when the destination lies over
//! its own source further on, not shifted within the word [read out:
//! +$3B176, +$3B300] or shifted [read out: +$3B4B8, +$3BB96]. Each
//! routine's clocks are the sum of its instructions' on the path its
//! branches take; a multiply's on the bits of its operands, a shift's on
//! its count. Every path held to the reference's instructions, call by
//! call [measured: case:trapcost13, case:trapcost24, case:trapcost3,
//! case:trapcost9, case:trapcost12, case:trapcost14, traced]. The
//! processor runs 16,580,608 clocks a second [measured: those traces'
//! times], 165,806 a tick, 164,636 of them the program's
//! (`super::CYCLES_PER_TICK`).
//!
//! Read out for bitmaps uncompressed, each end's the same depth, its
//! columns and width counted in bits: two bits a pixel twice the words
//! [measured: `case:corpus/bgv1_3b1keys`, its trace: 160 by 121 to the
//! display]. Other copies are not, and cost as `copy_fitted` says.
//! Backwards, only the paint mode's loops are read out; another mode's
//! backwards are charged as its forwards, not measured.

use super::window::Window;
use super::{Engine, Stop};

/// What a trap costs to reach its routine: TRAP and the dispatcher, 210.
const TRAP: u32 = 34 + 176;

/// `WinCopyRectangle`'s own clocks on its path with both windows given,
/// nothing clipped, past `WinClipRectangle`'s: its six traps' dispatch
/// and its other routines' (`WinGetDrawWindow`, `MemMove` of 8 bytes,
/// `WinSetDrawWindow` three times, `RctSetRectangle`).
const WRAPPER: u32 = 4_780 - 2 * CLIP_ALONE;

/// `WinScrollRectangle`'s own, past the copy's.
const SCROLL: f64 = 2_130.0;

/// `WinClipRectangle` clipping nothing.
const CLIP_ALONE: u32 = 348;

/// `ScrCopyRectangle`'s own clocks past its routines', for the path
/// forwards not shifted; and `ScrCopyRectangle`'s routine making ready
/// for depths alike, 722.
const SCREEN_COPY: u32 = 992 + 722;

/// A 68000 shift by a register: 6, and 2 a bit.
const fn shift(count: u32) -> u32 {
    6 + 2 * count
}

/// The ROM's multiply of longs (+$3965E) called: three `mulu.w`, each 38
/// and 2 a bit set of its multiplier, twice `b`'s low word and once `a`'s.
pub(super) fn multiply(a: i32, b: i32) -> u32 {
    let bits = |v: i32| (v as u32 & 0xFFFF).count_ones();
    18 + 132 + 2 * (38 + 2 * bits(b)) + 38 + 2 * bits(a)
}

/// A rectangle as `WinClipRectangle` keeps it: left, top, width, height.
#[derive(Clone, Copy)]
struct Rect {
    x: i32,
    y: i32,
    w: i32,
    h: i32,
}

/// `WinClipRectangle` of a rectangle to a window's clip, its last column
/// and row inclusive: the rectangle clipped, and the clocks spent.
fn clip(rect: &mut Rect, window: &Window) -> u32 {
    let (left, top) = (window.clip.left, window.clip.top);
    let (right, bottom) = (window.clip.right - 1, window.clip.bottom - 1);
    let mut k = 48 + 12 + 8;
    if left <= rect.x {
        k += 10 + 12 + 8;
        if right >= rect.x {
            k += 10;
        } else {
            k += 8 + 32;
            rect.x = right;
            rect.w = 0;
        }
    } else {
        k += 8 + 48;
        rect.w -= left - rect.x;
        if rect.w >= 0 {
            k += 10;
        } else {
            k += 8 + 16;
            rect.w = 0;
        }
        k += 26;
        rect.x = left;
    }
    k += 24;
    if top <= rect.y {
        k += 10 + 24;
        if bottom >= rect.y {
            k += 10;
        } else {
            k += 8 + 36;
            rect.y = bottom;
            rect.w = 0;
        }
    } else {
        k += 8 + 52;
        rect.h -= top - rect.y;
        if rect.h >= 0 {
            k += 10;
        } else {
            k += 8 + 16;
            rect.h = 0;
        }
        k += 30;
        rect.y = top;
    }
    k += 20;
    if right >= rect.x {
        k += 10 + 28;
        if right >= rect.x + rect.w - 1 {
            k += 10;
        } else {
            k += 8 + 28;
            rect.w = right - rect.x + 1;
        }
    } else {
        k += 8 + 34;
        rect.x = right;
        rect.w = 0;
    }
    k += 24;
    if bottom >= rect.y {
        k += 10 + 32;
        if bottom >= rect.y + rect.h - 1 {
            k += 10;
        } else {
            k += 8 + 32;
            rect.h = bottom - rect.y + 1;
        }
    } else {
        k += 8 + 38;
        rect.y = bottom;
        rect.h = 0;
    }
    k + 28
}

/// A row's words as `ScrCopyRectangle` works them out from where it
/// lands: the first word's mask, the last's, and the whole words
/// between, -1 for a row within one word.
#[derive(Clone, Copy)]
struct Words {
    first: u16,
    last: u16,
    middle: i32,
    /// The first word's bits, and the last's (0 for a whole word).
    first_bits: i32,
    last_bits: i32,
}

fn words(to_x: i32, width: i32) -> Words {
    let first_bits = 16 - (to_x & 15);
    let first = if first_bits >= 16 { 0xFFFF } else { 0xFFFF_u16 >> (16 - first_bits) };
    let last_bits = if width > first_bits { (width - first_bits) & 15 } else { (to_x & 15) + width };
    let last = if last_bits == 0 { 0xFFFF } else { 0xFFFF_u16 << (16 - last_bits) };
    if width <= first_bits {
        return Words { first: first & last, last, middle: -1, first_bits, last_bits };
    }
    let whole = if last_bits == 0 { 16 } else { last_bits };
    Words { first, last, middle: (width - first_bits - whole) >> 4, first_bits, last_bits }
}

/// What a copy is, past its clipping, for its clocks: in the bitmaps'
/// own coordinates.
struct Copy {
    from_x: i32,
    from_y: i32,
    to_x: i32,
    to_y: i32,
    width: i32,
    height: i32,
    from_rows: i32,
    to_rows: i32,
    /// Where the destination's first word lies against the source's.
    way: Way,
    mode: u8,
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Way {
    /// Before the source's first word: forwards, at once.
    Before,
    /// Past the source's last row: forwards.
    After,
    /// Within the source: backwards, from the last row.
    Within,
}

/// The routine making ready (+$3A1AA): the first word's place, its masks
/// and strides; and which way to copy.
fn ready(copy: &Copy, row: Words) -> u32 {
    let mut c = 16 + 56 + 16 + 12 + 12 + 12 + 28 + 8 + 28 + 4;
    c += if copy.to_y == 0 { 10 } else { 8 + 24 + multiply(copy.to_y, copy.to_rows) + 42 };
    c += 26 + 82;
    c += if row.first_bits < 16 { 8 + 12 + shift(16 - row.first_bits as u32) + 22 } else { 22 };
    c += 8;
    c += if row.first_bits < copy.width { 8 + 26 } else { 10 + 26 };
    c += 4;
    c += if row.last_bits == 0 { 26 } else { 8 + 12 + shift(16 - row.last_bits as u32) + 22 };
    c += 4;
    c += if row.first_bits >= copy.width { 8 + 62 } else { 10 + 38 };
    c += 12;
    c += if row.middle < 0 { 8 + 90 } else { 10 + 136 };
    c += 64;
    c += if copy.from_y == 0 { 10 } else { 8 + 32 + multiply(copy.from_y, copy.from_rows) + 42 };
    c += 28 + shift(4) + 36 + 16 + 12 + 34;
    let tail = 60 + 12 + 16;
    let against = 8 + 32 + multiply(copy.from_rows, copy.height) + 36;
    c + tail
        + match copy.way {
            Way::Before => 10 + 30,
            Way::After => against + 8 + 30,
            Way::Within => {
                let ends = if row.middle < 0 { 10 } else { 8 + 52 };
                let rows = copy.height - 1;
                against + 10 + 20
                    + 36 + multiply(rows, copy.to_rows) + 42 + 12 + ends
                    + 36 + multiply(rows, copy.from_rows) + 42 + 12 + ends
            }
        }
}

/// The other modes' rows, by mode: the first word's clocks, a middle
/// word's, the last's, the exit's jump, and where the mode falls in the
/// routine's order of them; not shifted (+$3B1EC) and shifted (+$3B8F2).
/// Erase and swap are none of them: the routine copies nothing.
fn modes(mode: u8, shifted: bool) -> Option<(u32, u32, u32, u32, u32)> {
    match (mode, shifted) {
        (5, false) => Some((40, 20, 48, 10, 1)),
        (2, false) => Some((28, 24, 36, 10, 2)),
        (3, false) => Some((24, 20, 24, 10, 3)),
        (4, false) => Some((24, 20, 24, 0, 4)),
        (5, true) => Some((92, 48, 80, 10, 1)),
        (2, true) => Some((64, 52, 56, 10, 2)),
        (3, true) => Some((60, 48, 60, 10, 3)),
        (4, true) => Some((60, 48, 60, 0, 4)),
        _ => None,
    }
}

/// A row's clocks past its first word: the middle words and the last.
fn rest(row: Words, middle: u32, last: u32) -> u32 {
    match row.middle {
        ..0 => 10 + 4 + 10,
        0 => 10 + 4 + 8 + last,
        m => 8 + m as u32 * (middle + 14) - 2 + 4 + 8 + last,
    }
}

/// Not shifted, forwards (+$3B176).
fn aligned(height: u32, row: Words, mode: u8) -> u32 {
    let (entry, first, middle, last, out) = if mode == 0 {
        (224, 36, 12, 44, 10)
    } else {
        let Some((first, middle, last, out, nth)) = modes(mode, false) else {
            return 224 + 2 + 4 * 22 + 80;
        };
        (224 + 2 + (nth - 1) * 22 + 20, first, middle, last, out)
    };
    let each = first + 16 + rest(row, middle, last) + 50;
    entry + height * each - 2 + out + 80
}

/// Shifted, forwards (+$3B4B8): `right` the source's shift right, 16 less
/// it the shift left; `back` when its first word is read from the word
/// before.
fn shifted(height: u32, row: Words, right: u32, back: bool, mode: u8) -> u32 {
    let left = 16 - right;
    let two = shift(left) + shift(right);
    let exit = 10 + 76 + 12 + 16;
    let mut c = 354 + 104 + if back { 62 } else { 26 };
    if mode != 0 {
        c += 16 + 18 + 14 + 18 + 18;
        let Some((first, middle, last, out, nth)) = modes(mode, true) else {
            return c + 4 * 22 + 104;
        };
        c += (nth - 1) * 22 + 24;
        let each = first + two + 16 + rest(row, middle - 4 + two, last + two) + 82;
        return c + height * each + 2 + out + 104;
    }
    c += 108;
    if row.middle < 0 {
        c += 32;
        if row.first & 0xFF00 == 0 {
            // The low byte alone (+$3B68C).
            let each = 8 + shift(left) + 8 + 12 + shift(right) + 146;
            return c + 24 + height * each - 2 + exit;
        }
        c += 30;
        if row.first.trailing_zeros() >= 8 {
            // The high byte alone (+$3B700).
            let each = 8 + shift(left) + 8 + 12 + shift(right) + 172;
            return c + 108 + height * each - 2 + exit;
        }
        c += 10;
    } else {
        c += 22;
        if row.middle == 0 {
            c += 32;
            if row.first & 0xFF00 == 0 {
                c += 32;
                if row.last.trailing_zeros() >= 8 {
                    // A byte of each word (+$3B79C).
                    let each = 2 * two + 300;
                    return c + 120 + height * each + 2 + exit;
                }
            }
        }
        c += 10;
    }
    c += 20;
    let each = 88 + shift(left) + 2 * shift(right) + 16 + rest(row, 40 + two, 76 + two) + 82;
    c + height * each + 2 + exit
}

/// Paint, backwards, not shifted (+$3B300): each row from its last word.
fn backwards(height: u32, row: Words) -> u32 {
    let mut each = 12 + if row.middle < 0 { 10 } else { 8 + 68 } + 16;
    each += if row.middle <= 0 { 10 } else { 8 + 50 * row.middle as u32 - 2 };
    each += 60 + 50;
    236 + height * each - 2 + 66 + 96
}

/// Paint, backwards, shifted (+$3BB96): `right` the source's shift right;
/// `over` when its first word is the one it lands in, not the next.
fn backwards_shifted(height: u32, row: Words, right: u32, over: bool) -> u32 {
    let two = shift(right) + shift(16 - right);
    let mut c = 304 + 104 + if over { 42 } else { 34 } + 38;
    let mut each = 32 + if row.middle < 0 { 10 } else { 8 + 88 + two } + 16;
    each += if row.middle <= 0 { 10 } else { 8 + row.middle as u32 * (66 + two) - 2 };
    each += 84 + two + 34;
    c += height * (each + 42) + 32 + 12;
    c + 10 + 96
}

impl Engine {
    /// `WinCopyRectangle`'s clocks, read out; None where it is not, for
    /// `copy_fitted`.
    pub(super) fn copy_clocks(&self) -> Result<Option<f64>, Stop> {
        let rectangle = self.plain_rectangle(self.arg32(8)?)?;
        let at = (self.coord(12)?, self.coord(14)?);
        let mode = self.byte(self.cpu.registers.sp() + 16)?;
        self.copy_clocks_of((self.arg32(0)?, self.arg32(4)?), rectangle, at, mode)
    }

    /// `WinScrollRectangle`'s: `WinCopyRectangle`'s, of what stays of the
    /// rectangle within the draw window, and its own [read out: Palm III
    /// ROM 3.0 +$4AF86; measured: case:trapcost35]. None as `copy_clocks`,
    /// or of no such way.
    pub(super) fn scroll_clocks(&self) -> Result<Option<f64>, Stop> {
        let (left, top, width, height) = self.plain_rectangle(self.arg32(0)?)?;
        let way = self.byte(self.cpu.registers.sp() + 4)?;
        let by = self.coord(6)?;
        let (rectangle, at) = match way {
            0 => ((left, top + by, width, height - by), (left, top)),
            1 => ((left, top, width, height - by), (left, top + by)),
            2 => ((left + by, top, width - by, height), (left, top)),
            3 => ((left, top, width - by, height), (left + by, top)),
            _ => return Ok(None),
        };
        let copy = self.copy_clocks_of((0, 0), rectangle, at, 0)?;
        Ok(copy.map(|clocks| SCROLL + clocks))
    }

    fn copy_clocks_of(
        &self,
        (from_handle, to_handle): (u32, u32),
        (left, top, width, height): (i32, i32, i32, i32),
        (at_x, at_y): (i32, i32),
        mode: u8,
    ) -> Result<Option<f64>, Stop> {
        let (from, to) = (self.window_of(from_handle)?, self.window_of(to_handle)?);
        let depth = to.depth();
        if from.depth() != depth {
            return Ok(None);
        }
        let mut k = WRAPPER + 2 * u32::from(from_handle == 0) + 2 * u32::from(to_handle == 0);
        let mut source = Rect { x: left, y: top, w: width, h: height };
        k += clip(&mut source, &from);
        let mut target = Rect { x: at_x + source.x - left, y: at_y + source.y - top, w: source.w, h: source.h };
        k += clip(&mut target, &to);
        let (moved_x, moved_y) = (target.x - (at_x + source.x - left), target.y - (at_y + source.y - top));
        source.x += moved_x;
        source.y += moved_y;
        source.w -= moved_x;
        source.h -= moved_y;
        let w = if source.w >= target.w { target.w } else { k += 8; source.w };
        let h = if source.h >= target.h { target.h } else { k += 8; source.h };
        // Nothing left to copy: past the tests, `ScrCopyRectangle` not
        // called, its arguments not pushed.
        if w <= 0 {
            return Ok(Some(f64::from(k + 10 - (8 + 12 + 8 + 188 + TRAP + 8))));
        }
        if h <= 0 {
            return Ok(Some(f64::from(k + 10 - (8 + 188 + TRAP + 8))));
        }
        let (from_origin, to_origin) = (from.origin(), to.origin());
        let mut copy = Copy {
            from_x: (source.x + from_origin.0) * depth,
            from_y: source.y + from_origin.1,
            to_x: (target.x + to_origin.0) * depth,
            to_y: target.y + to_origin.1,
            width: w * depth,
            height: h,
            from_rows: from.row_bytes(),
            to_rows: to.row_bytes(),
            way: Way::Before,
            mode,
        };
        // Which way turns on where the first words lie: the display's bits
        // above any window's off the screen, as on the reference (at
        // $15474, a window's from $1A54: case:trapcost13, case:trapcost24,
        // traced), and within a bitmap as its rows are. Two windows off the
        // screen, in the order they were made here, not measured.
        let word = |window: &Window, x: i32, y: i32| {
            let above = if window.bits_at() == self.screen { 1 << 32 } else { 0 };
            above + i64::from(window.bits_at()) + i64::from(y * window.row_bytes() + (x >> 4) * 2)
        };
        let (into, out_of) = (word(&to, copy.to_x, copy.to_y), word(&from, copy.from_x, copy.from_y));
        if into >= out_of {
            let end = out_of + i64::from(copy.from_rows * copy.height);
            copy.way = if end < into { Way::After } else { Way::Within };
        }
        Ok(Some(f64::from(k + SCREEN_COPY + screen_copy(&copy))))
    }
}

/// `ScrCopyRectangle`'s clocks past its own fixed ones.
fn screen_copy(copy: &Copy) -> u32 {
    let row = words(copy.to_x, copy.width);
    let height = copy.height as u32;
    let (from_bit, to_bit) = (copy.from_x & 15, copy.to_x & 15);
    let ready = ready(copy, row);
    if from_bit == to_bit {
        return ready
            + match copy.way {
                Way::Within if copy.mode == 0 => 2 + backwards(height, row),
                _ => aligned(height, row, copy.mode),
            };
    }
    let mut right = 16 + to_bit - from_bit;
    let over = right > 16;
    if over {
        right -= 16;
    }
    ready
        + match copy.way {
            Way::Within if copy.mode == 0 => 10 + backwards_shifted(height, row, right as u32, over),
            _ => 18 + shifted(height, row, right as u32, over, copy.mode),
        }
}

/// `ScrCopyRectangle`'s clocks for a paint copy, one bit a pixel each
/// end, of `size` from `from` in a bitmap of `from_rows` bytes a row to
/// `to` in one of `to_rows`: forwards, the destination's first word
/// before the source's (`before`) or past its last row.
pub(super) fn paint_copy(from: (i32, i32), to: (i32, i32), size: (i32, i32), (from_rows, to_rows): (i32, i32), before: bool) -> u32 {
    let copy = Copy {
        from_x: from.0,
        from_y: from.1,
        to_x: to.0,
        to_y: to.1,
        width: size.0,
        height: size.1,
        from_rows,
        to_rows,
        way: if before { Way::Before } else { Way::After },
        mode: 0,
    };
    SCREEN_COPY + screen_copy(&copy)
}

/// A glyph copied as `ScrDrawChars` copies each: made ready as a
/// rectangle is, then painted by the shifted rows even where nothing is to
/// shift, from the font's bits, which lie past the window's; in another
/// mode, by that mode's.
pub(super) fn glyph_copy(from_x: i32, to_x: i32, width: i32, height: i32, mode: u8) -> u32 {
    let row = words(to_x, width);
    let copy = Copy {
        from_x,
        from_y: 0,
        to_x,
        to_y: 0,
        width,
        height,
        from_rows: 0,
        to_rows: 0,
        way: Way::Before,
        mode,
    };
    let mut right = 16 + (to_x & 15) - (from_x & 15);
    let over = right > 16;
    if over {
        right -= 16;
    }
    ready(&copy, row) + shifted(height as u32, row, right as u32, over, mode)
}

/// A glyph painted in a bitmap of two bits a pixel, black on white, each
/// byte of the font's bits looked up in a table of two [read out: +$3A246,
/// `ready`'s own way of it; +$3B512, +$3C6B4 and +$3B58A]; in another mode
/// each row put in two bits a pixel first, by a call of its own [read out:
/// +$3C58C], and then as one bit a pixel is.
pub(super) fn glyph_doubled(from_x: i32, to_x: i32, width: i32, height: i32, mode: u8) -> u32 {
    let (to_x, width) = (2 * to_x, 2 * width);
    let row = words(to_x, width);
    let copy = Copy {
        from_x,
        from_y: 0,
        to_x,
        to_y: 0,
        width,
        height,
        from_rows: 0,
        to_rows: 0,
        way: Way::Before,
        mode,
    };
    let begun = ready(&copy, row) + 18 + if row.first_bits < width { 0 } else { 4 };
    let mut right = 16 + (to_x & 15) - 2 * (from_x & 7);
    let mut word = (from_x & 15) >> 3;
    // The table's look-up chosen.
    let mut chosen = 588;
    if right >= 16 {
        (right, word) = (right - 16, word - 1);
        chosen += 20;
    } else {
        chosen += 10;
    }
    chosen += if word > 0 { 28 } else { 10 };
    let right = right as u32;
    let two = shift(16 - right) + shift(right);
    if let Some((first, middle, last, out, nth)) = modes(mode, true).filter(|_| mode != 0) {
        let bytes = (row.middle + 3 + 2 * word.max(0)) as u32;
        let widened = 124 + 174 + 52 * bytes;
        let each = first + two + 16 + rest(row, middle - 4 + two, last + two) + 108 + widened;
        return begun + 352 + 116 + chosen + 34 + 12 + widened + 36 + (nth - 1) * 22 + 24
            + height as u32 * each + 2 + out + 104;
    }
    let strides = if row.middle < 0 { 58 } else { 70 };
    let each = 152 + two + rest(row, 74 + two - 4, 102 + two) + 62;
    begun + 352 + 116 + chosen + 36 + 54 + 64 + strides + height as u32 * each + 2 + 10 + 76 + 12 + 16
}

#[cfg(test)]
mod tests {
    use super::{screen_copy, Copy, Way, SCREEN_COPY};

    /// `ScrCopyRectangle`'s clocks, its routines' included, as the
    /// reference spent them: each traced call's instructions counted
    /// (from x and y, to x and y, width, height, the source's and the
    /// destination's bytes a row, the way, the mode, the clocks).
    type Traced = (i32, i32, i32, i32, i32, i32, i32, i32, Way, u8, u32);

    #[rustfmt::skip]
    const TRACED: [Traced; 87] = [
        (0, 0, 0, 40, 8, 16, 8, 20, Way::After, 0, 5696), // trapcost13, record 0
        (3, 0, 3, 40, 8, 16, 8, 20, Way::After, 0, 5722), // trapcost13, record 1
        (0, 0, 3, 40, 8, 16, 8, 20, Way::After, 0, 8504), // trapcost13, record 2
        (3, 0, 0, 40, 8, 16, 8, 20, Way::After, 0, 8164), // trapcost13, record 3
        (0, 0, 0, 40, 9, 16, 8, 20, Way::After, 0, 5694), // trapcost13, record 4
        (3, 0, 3, 40, 9, 16, 8, 20, Way::After, 0, 5720), // trapcost13, record 5
        (0, 0, 3, 40, 9, 16, 8, 20, Way::After, 0, 8502), // trapcost13, record 6
        (3, 0, 0, 40, 9, 16, 8, 20, Way::After, 0, 8760), // trapcost13, record 7
        (0, 0, 0, 40, 15, 16, 8, 20, Way::After, 0, 5682), // trapcost13, record 8
        (3, 0, 3, 40, 15, 16, 8, 20, Way::After, 0, 6436), // trapcost13, record 9
        (0, 0, 3, 40, 15, 16, 8, 20, Way::After, 0, 10426), // trapcost13, record 10
        (3, 0, 0, 40, 15, 16, 8, 20, Way::After, 0, 8748), // trapcost13, record 11
        (0, 0, 0, 40, 16, 16, 8, 20, Way::After, 0, 5680), // trapcost13, record 12
        (3, 0, 3, 40, 16, 16, 8, 20, Way::After, 0, 6434), // trapcost13, record 13
        (0, 0, 3, 40, 16, 16, 8, 20, Way::After, 0, 10424), // trapcost13, record 14
        (3, 0, 0, 40, 16, 16, 8, 20, Way::After, 0, 8746), // trapcost13, record 15
        (0, 0, 0, 40, 17, 16, 8, 20, Way::After, 0, 6406), // trapcost13, record 16
        (3, 0, 3, 40, 17, 16, 8, 20, Way::After, 0, 6432), // trapcost13, record 17
        (0, 0, 3, 40, 17, 16, 8, 20, Way::After, 0, 10422), // trapcost13, record 18
        (3, 0, 0, 40, 17, 16, 8, 20, Way::After, 0, 10680), // trapcost13, record 19
        (0, 0, 0, 40, 24, 16, 8, 20, Way::After, 0, 6392), // trapcost13, record 20
        (3, 0, 3, 40, 24, 16, 8, 20, Way::After, 0, 6418), // trapcost13, record 21
        (0, 0, 3, 40, 24, 16, 8, 20, Way::After, 0, 10408), // trapcost13, record 22
        (3, 0, 0, 40, 24, 16, 8, 20, Way::After, 0, 10666), // trapcost13, record 23
        (0, 0, 0, 40, 25, 16, 8, 20, Way::After, 0, 6390), // trapcost13, record 24
        (3, 0, 3, 40, 25, 16, 8, 20, Way::After, 0, 6416), // trapcost13, record 25
        (0, 0, 3, 40, 25, 16, 8, 20, Way::After, 0, 10406), // trapcost13, record 26
        (3, 0, 0, 40, 25, 16, 8, 20, Way::After, 0, 10664), // trapcost13, record 27
        (0, 0, 0, 40, 32, 16, 8, 20, Way::After, 0, 6354), // trapcost13, record 28
        (3, 0, 3, 40, 32, 16, 8, 20, Way::After, 0, 6786), // trapcost13, record 29
        (0, 0, 3, 40, 32, 16, 8, 20, Way::After, 0, 11896), // trapcost13, record 30
        (3, 0, 0, 40, 32, 16, 8, 20, Way::After, 0, 10628), // trapcost13, record 31
        (0, 0, 0, 40, 40, 16, 8, 20, Way::After, 0, 6744), // trapcost13, record 32
        (3, 0, 3, 40, 40, 16, 8, 20, Way::After, 0, 6770), // trapcost13, record 33
        (0, 0, 3, 40, 40, 16, 8, 20, Way::After, 0, 11880), // trapcost13, record 34
        (3, 0, 0, 40, 40, 16, 8, 20, Way::After, 0, 12138), // trapcost13, record 35
        (0, 0, 64, 80, 32, 32, 20, 20, Way::After, 0, 9044), // trapcost3, record 0
        (0, 0, 65, 80, 32, 32, 20, 20, Way::After, 0, 19418), // trapcost3, record 1
        (0, 0, 64, 80, 32, 64, 20, 20, Way::After, 0, 14420), // trapcost3, record 2
        (0, 0, 16, 80, 128, 32, 20, 20, Way::After, 0, 13908), // trapcost3, record 3
        (0, 0, 0, 0, 16, 16, 2, 20, Way::After, 0, 5340), // trapcost9, record 0
        (0, 0, 0, 0, 16, 16, 2, 20, Way::After, 0, 5340), // trapcost9, record 1
        (0, 0, 150, 150, 10, 10, 2, 20, Way::After, 0, 6972), // trapcost9, record 2
        (0, 0, 0, 0, 32, 32, 4, 20, Way::After, 0, 8702), // trapcost9, record 3
        (0, 0, 0, 0, 32, 32, 4, 20, Way::After, 0, 8702), // trapcost9, record 4
        (0, 0, 3, 0, 32, 32, 4, 20, Way::After, 0, 19204), // trapcost9, record 5
        (0, 0, 3, 0, 16, 16, 2, 20, Way::After, 0, 10084), // trapcost9, record 6
        (47, 0, 47, 40, 17, 16, 8, 20, Way::After, 0, 6410), // trapcost12, record 0
        (47, 0, 46, 40, 17, 16, 8, 20, Way::After, 0, 10802), // trapcost12, record 1
        (47, 0, 44, 40, 17, 16, 8, 20, Way::After, 0, 10738), // trapcost12, record 2
        (47, 0, 42, 40, 17, 16, 8, 20, Way::After, 0, 10674), // trapcost12, record 3
        (47, 0, 40, 40, 17, 16, 8, 20, Way::After, 0, 10610), // trapcost12, record 4
        (40, 0, 45, 40, 17, 16, 8, 20, Way::After, 0, 10518), // trapcost12, record 5
        (0, 0, 0, 0, 16, 16, 2, 20, Way::After, 0, 5340), // trapcost14, record 0
        (0, 0, 0, 40, 16, 16, 2, 20, Way::After, 0, 5680), // trapcost14, record 1
        (0, 0, 0, 0, 16, 16, 4, 20, Way::After, 0, 5340), // trapcost14, record 2
        (0, 0, 0, 0, 16, 16, 8, 20, Way::After, 0, 5340), // trapcost14, record 3
        (0, 0, 0, 40, 16, 16, 8, 20, Way::After, 0, 5680), // trapcost14, record 4
        (0, 0, 0, 0, 16, 16, 2, 20, Way::After, 0, 5340), // trapcost14, record 5
        (0, 48, 0, 0, 16, 16, 2, 20, Way::After, 0, 5684), // trapcost14, record 6
        (0, 40, 0, 41, 32, 16, 20, 20, Way::Within, 0, 8540), // trapcost24, record 0
        (0, 40, 0, 48, 32, 16, 20, 20, Way::Within, 0, 8538), // trapcost24, record 1
        (0, 40, 0, 41, 8, 16, 20, 20, Way::Within, 0, 7398), // trapcost24, record 2
        (0, 40, 0, 41, 20, 16, 20, 20, Way::Within, 0, 8586), // trapcost24, record 3
        (0, 40, 3, 41, 32, 16, 20, 20, Way::Within, 0, 13414), // trapcost24, record 4
        (3, 40, 0, 41, 32, 16, 20, 20, Way::Within, 0, 11630), // trapcost24, record 5
        (0, 40, 3, 41, 8, 16, 20, 20, Way::Within, 0, 9498), // trapcost24, record 6
        (0, 40, 16, 40, 32, 16, 20, 20, Way::Within, 0, 8538), // trapcost24, record 7
        (0, 40, 3, 40, 32, 16, 20, 20, Way::Within, 0, 13412), // trapcost24, record 8
        (0, 41, 0, 40, 32, 16, 20, 20, Way::Before, 0, 6360), // trapcost24, record 9
        (0, 41, 3, 40, 32, 16, 20, 20, Way::Before, 0, 11902), // trapcost24, record 10
        (0, 0, 8, 44, 24, 12, 8, 20, Way::After, 0, 9008), // trapcost24, record 11
        (8, 4, 0, 0, 24, 12, 8, 20, Way::After, 0, 8936), // trapcost24, record 12
        (0, 40, 0, 0, 32, 16, 20, 20, Way::Before, 0, 6018), // trapcost24, record 13
        (0, 0, 0, 40, 32, 16, 8, 20, Way::After, 0, 6354), // trapcost24, record 14
        (0, 0, 0, 40, 32, 16, 8, 20, Way::After, 1, 3748), // trapcost24, record 15
        (0, 0, 0, 40, 32, 16, 8, 20, Way::After, 2, 6142), // trapcost24, record 16
        (0, 0, 0, 40, 32, 16, 8, 20, Way::After, 3, 5908), // trapcost24, record 17
        (0, 0, 0, 40, 32, 16, 8, 20, Way::After, 4, 5920), // trapcost24, record 18
        (0, 0, 0, 40, 32, 16, 8, 20, Way::After, 5, 6504), // trapcost24, record 19
        (0, 0, 0, 40, 32, 16, 8, 20, Way::After, 6, 3748), // trapcost24, record 20
        (0, 0, 3, 40, 32, 16, 8, 20, Way::After, 1, 4248), // trapcost24, record 21
        (0, 0, 3, 40, 32, 16, 8, 20, Way::After, 2, 11098), // trapcost24, record 22
        (0, 0, 3, 40, 32, 16, 8, 20, Way::After, 3, 11056), // trapcost24, record 23
        (0, 0, 3, 40, 32, 16, 8, 20, Way::After, 4, 11068), // trapcost24, record 24
        (0, 0, 3, 40, 32, 16, 8, 20, Way::After, 5, 11844), // trapcost24, record 25
        (0, 0, 3, 40, 32, 16, 8, 20, Way::After, 6, 4248), // trapcost24, record 26
    ];

    #[test]
    fn as_traced() {
        for (n, &(from_x, from_y, to_x, to_y, width, height, from_rows, to_rows, way, mode, clocks)) in
            TRACED.iter().enumerate()
        {
            let copy = Copy { from_x, from_y, to_x, to_y, width, height, from_rows, to_rows, way, mode };
            assert_eq!(SCREEN_COPY + screen_copy(&copy), clocks, "{n}");
        }
    }
}

