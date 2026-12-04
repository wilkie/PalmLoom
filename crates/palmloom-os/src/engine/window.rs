//! The display and drawing on it, one bit a pixel, as `draw` and `corners`
//! recorded them: the window's structure, lines, rectangles with rounded
//! corners, frames and their shadows, patterns, and the clip.
//!
//! The display's window is a `WindowType` in guest memory, as Palm OS 3.0
//! lays it out, and its bits are where its `displayAddrV20` says: a
//! program may read them, as the probes do. The display window is the only
//! window, and the one drawn in.

// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use std::collections::BTreeSet;

use super::{Answer, Engine, Stop, fault};
use crate::corners::{FILL, OUTER};

/// The display, in pixels each way [measured: case:draw#window].
pub(super) const SCREEN: i32 = 160;
/// Its bytes a row, a bit a pixel, the first pixel the high bit.
const ROW_BYTES: i32 = SCREEN / 8;
/// `WindowType`'s size.
pub(super) const WINDOW: u32 = 40;
/// The pattern a program first finds: gray [measured: case:draw#window].
pub(super) const GRAY: [u8; 8] = [0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55];

/// What drawing does to each pixel it reaches.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Mode {
    Draw,
    Erase,
    Invert,
    /// The pattern's pixel, black or white.
    Fill,
    /// Black where the column and row add to an even number, and nothing
    /// elsewhere [measured: case:draw#gray]. The column and row are the
    /// window's for a line, and counted from the rectangle's corner for a
    /// frame: a frame about (110, 45) has the other half of the pixels to
    /// one about (30, 30) [measured: case:draw#frames drawn,
    /// case:corners#gray frame].
    Gray {
        from: (i32, i32),
    },
}

/// A rectangle: left, top, and the first column and row past it.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) struct Bounds {
    pub left: i32,
    pub top: i32,
    pub right: i32,
    pub bottom: i32,
}

pub(super) const WHOLE: Bounds = Bounds {
    left: 0,
    top: 0,
    right: SCREEN,
    bottom: SCREEN,
};

/// The rows of a rectangle with rounded corners, each with how far in
/// from both sides it begins.
///
/// A corner of diameter `d` is drawn only on a rectangle at least `2d - 1`
/// wide; the rows between the corners are drawn whole, and where the
/// rectangle is too short for both corners, the rows between where the
/// one would end and the other begin, even past the rectangle: a square of
/// one pixel with a corner diameter of 7 is four rows of it
/// [measured: case:corners#band, case:corners#small].
fn rounded(table: &[u8], width: i32, height: i32, diameter: usize) -> Vec<(i32, i32)> {
    if width <= 0 || height <= 0 {
        return Vec::new();
    }
    let n = table.len() as i32;
    let mut rows = std::collections::BTreeMap::new();
    for y in n.min(height - n)..n.max(height - n) {
        rows.insert(y, 0);
    }
    if width >= 2 * diameter as i32 - 1 {
        for (i, &inset) in table.iter().enumerate() {
            for y in [i as i32, height - 1 - i as i32] {
                let at = rows.entry(y).or_insert(i32::MAX);
                *at = (*at).min(i32::from(inset));
            }
        }
    }
    rows.into_iter().collect()
}

fn table(tables: &'static [&'static [u8]], diameter: u16) -> Result<&'static [u8], Stop> {
    tables.get(usize::from(diameter)).copied().map_or_else(
        || {
            fault(format!(
                "a corner diameter of {diameter}: none measured past 40"
            ))
        },
        Ok,
    )
}

/// A filled rectangle's pixels, rounded.
fn filled(
    left: i32,
    top: i32,
    width: i32,
    height: i32,
    diameter: u16,
) -> Result<BTreeSet<(i32, i32)>, Stop> {
    let shape = rounded(
        table(&FILL, diameter)?,
        width,
        height,
        usize::from(diameter),
    );
    Ok(shape
        .into_iter()
        .flat_map(|(y, inset)| (inset..width - inset).map(move |x| (left + x, top + y)))
        .collect())
}

/// A frame word's parts: corner diameter, 3D, shadow, width.
fn frame_parts(frame: u16) -> (u16, bool, i32, i32) {
    (
        frame >> 8,
        frame & 0x10 != 0,
        i32::from(frame >> 2 & 3),
        i32::from(frame & 3),
    )
}

/// A frame's pixels about a rectangle [measured: case:corners#frame,
/// case:corners#whole]: what is inside its outside edge and not inside
/// the rectangle, rounded; and its shadow, the same for any width: as
/// many columns and rows as it is wide, from two past the rectangle's
/// right and bottom, beside it less its first row and column, and the one
/// pixel at the corner between. A 3D frame with square corners is its
/// right and bottom sides alone; with round ones, an ordinary frame. A 3D
/// frame wider than one is not measured, and drawn as one.
///
/// A frame about a rectangle too narrow for its corners, as a filled one's
/// are reckoned, is square: a round frame about two pixels is a box of
/// four [measured: case:draw#frames drawn]. That one case is all that
/// measured it.
fn framed(
    frame: u16,
    left: i32,
    top: i32,
    width: i32,
    height: i32,
) -> Result<BTreeSet<(i32, i32)>, Stop> {
    let (corner, three_d, shadow, wide) = frame_parts(frame);
    let corner = if width < 2 * i32::from(corner) - 1 {
        0
    } else {
        corner
    };
    let (right, bottom) = (left + width - 1, top + height - 1);
    let mut pixels = BTreeSet::new();
    if three_d && corner == 0 {
        if wide > 0 {
            pixels.extend((top..=bottom).map(|y| (right + 1, y)));
            pixels.extend((left..=right).map(|x| (x, bottom + 1)));
        }
    } else if wide > 0 {
        let (w, h) = (width + 2 * wide, height + 2 * wide);
        let outside = rounded(table(&OUTER, corner)?, w, h, usize::from(corner));
        let inside = filled(left, top, width, height, corner)?;
        for (y, inset) in outside {
            for x in inset..w - inset {
                let at = (left - wide + x, top - wide + y);
                if !inside.contains(&at) {
                    pixels.insert(at);
                }
            }
        }
    }
    if shadow > 0 {
        for x in right + 2..right + 2 + shadow {
            pixels.extend((top + 1..=bottom).map(|y| (x, y)));
        }
        for y in bottom + 2..bottom + 2 + shadow {
            pixels.extend((left + 1..=right).map(|x| (x, y)));
        }
        pixels.insert((right + 1, bottom + 1));
    }
    Ok(pixels)
}

/// A line's pixels: its ends first brought inside the clip along it, each
/// to the nearest row or column; then from the end with the lesser
/// coordinate along the longer axis, stepping across when what is owed
/// reaches nought from half the length, rounded up
/// [measured: case:draw#lines].
fn line(clip: Bounds, ends: [i32; 4]) -> Vec<(i32, i32)> {
    let Some([x0, y0, x1, y1]) = clipped(clip, ends) else {
        return Vec::new();
    };
    let (dx, dy) = ((x1 - x0).abs(), (y1 - y0).abs());
    let ((x0, y0), (x1, y1)) = if (dx >= dy && x0 > x1) || (dx < dy && y0 > y1) {
        ((x1, y1), (x0, y0))
    } else {
        ((x0, y0), (x1, y1))
    };
    let (sx, sy) = ((x1 - x0).signum(), (y1 - y0).signum());
    let (major, minor) = (dx.max(dy), dx.min(dy));
    let mut owed = (major + 1) / 2;
    let (mut x, mut y) = (x0, y0);
    let mut pixels = Vec::new();
    for _ in 0..=major {
        pixels.push((x, y));
        owed -= minor;
        let step = owed <= 0;
        if step {
            owed += major;
        }
        if dx >= dy {
            x += sx;
            if step {
                y += sy;
            }
        } else {
            y += sy;
            if step {
                x += sx;
            }
        }
    }
    pixels
}

/// Brings a line's ends inside the clip, or `None` where none of it is.
/// Measured only past the left and right; above and below are done alike.
fn clipped(clip: Bounds, [x0, y0, x1, y1]: [i32; 4]) -> Option<[i32; 4]> {
    let along = |from: i32, to: i32, a0: i32, a1: i32, at: i32| -> i32 {
        let t = f64::from(at - from) * f64::from(a1 - a0) / f64::from(to - from);
        a0 + t.round() as i32
    };
    let mut ends = [[x0, y0], [x1, y1]];
    for _ in 0..2 {
        for end in 0..2 {
            let [ox, oy] = ends[1 - end];
            let [mut x, mut y] = ends[end];
            for (edge, past) in [
                (clip.left, x < clip.left),
                (clip.right - 1, x > clip.right - 1),
            ] {
                if past && ox != x {
                    y = along(x, ox, y, oy, edge);
                    x = edge;
                }
            }
            for (edge, past) in [
                (clip.top, y < clip.top),
                (clip.bottom - 1, y > clip.bottom - 1),
            ] {
                if past && oy != y {
                    x = along(y, oy, x, ox, edge);
                    y = edge;
                }
            }
            ends[end] = [x, y];
        }
    }
    let inside =
        |[x, y]: [i32; 2]| x >= clip.left && x < clip.right && y >= clip.top && y < clip.bottom;
    let [[x0, y0], [x1, y1]] = ends;
    (inside(ends[0]) && inside(ends[1])).then_some([x0, y0, x1, y1])
}

impl Engine {
    /// The display's window and its bits, as a program first finds them
    /// [measured: case:draw#window]: 160 by 160, no flags, no frame, its
    /// clip the whole of it. Where it keeps its bitmap and draw state is
    /// not measured, and nil here.
    pub(super) fn make_display(&mut self) -> Answer {
        self.screen = self.chunk((ROW_BYTES * SCREEN) as u32)?;
        self.display = self.chunk(WINDOW)?;
        let window = self.display;
        self.write16(window, SCREEN as u16)?;
        self.write16(window + 2, SCREEN as u16)?;
        self.write32(window + 4, self.screen)?;
        self.write16(window + 8, 0)?;
        for (index, word) in [0, 0, SCREEN, SCREEN].into_iter().enumerate() {
            self.write16(window + 10 + index as u32 * 2, word as u16)?;
        }
        self.set_clip(WHOLE)
    }

    /// Sets the clip, and the window's `clippingBounds`, which are its
    /// last column and row, not past them.
    fn set_clip(&mut self, clip: Bounds) -> Answer {
        self.clip = clip;
        let window = self.display;
        let corners = [clip.left, clip.top, clip.right - 1, clip.bottom - 1];
        for (index, word) in corners.into_iter().enumerate() {
            self.write16(window + 18 + index as u32 * 2, word as u16)?;
        }
        Ok(())
    }

    fn plot(&mut self, x: i32, y: i32, mode: Mode) -> Answer {
        let clip = self.clip;
        if x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom {
            return Ok(());
        }
        let at = self.screen + (y * ROW_BYTES + x / 8) as u32;
        let bit = 0x80u8 >> (x % 8);
        let pattern = self.pattern[(y % 8) as usize] & bit != 0;
        let was = self.byte(at)?;
        let black = match mode {
            Mode::Draw => Some(true),
            Mode::Erase => Some(false),
            Mode::Invert => Some(was & bit == 0),
            Mode::Fill => Some(pattern),
            Mode::Gray { from } => ((x - from.0 + y - from.1) % 2 == 0).then_some(true),
        };
        let now = match black {
            Some(true) => was | bit,
            Some(false) => was & !bit,
            None => was,
        };
        self.write(at, &[now])
    }

    fn plot_all(&mut self, pixels: impl IntoIterator<Item = (i32, i32)>, mode: Mode) -> Answer {
        for (x, y) in pixels {
            self.plot(x, y, mode)?;
        }
        Ok(())
    }

    fn coord(&self, offset: u32) -> Result<i32, Stop> {
        Ok(i32::from(self.arg16(offset)? as i16))
    }

    /// A `RectangleType` from memory: left, top, width, height. A
    /// negative height is the rectangle that far above [measured:
    /// case:draw#rectangles]; a negative width, alike, is not measured.
    fn drawn_rectangle(&self, at: u32) -> Result<(i32, i32, i32, i32), Stop> {
        let field = |index: u32| -> Result<i32, Stop> {
            Ok(i32::from(self.read16(at + index * 2)? as i16))
        };
        let (mut left, mut top, mut width, mut height) =
            (field(0)?, field(1)?, field(2)?, field(3)?);
        if width < 0 {
            left += width;
            width = -width;
        }
        if height < 0 {
            top += height;
            height = -height;
        }
        Ok((left, top, width, height))
    }

    fn write_rectangle(&mut self, at: u32, fields: [i32; 4]) -> Answer {
        for (index, value) in fields.into_iter().enumerate() {
            self.write16(at + index as u32 * 2, value as u16)?;
        }
        Ok(())
    }

    /// `WinEraseWindow`: every pixel of the window white.
    pub(super) fn win_erase_window(&mut self) -> Answer {
        let bytes = vec![0; (ROW_BYTES * SCREEN) as usize];
        self.write(self.screen, &bytes)
    }

    /// The five line traps: `(Coord x1, Coord y1, Coord x2, Coord y2)`.
    fn win_line(&mut self, mode: Mode) -> Answer {
        let ends = [
            self.coord(0)?,
            self.coord(2)?,
            self.coord(4)?,
            self.coord(6)?,
        ];
        let pixels = line(self.clip, ends);
        self.plot_all(pixels, mode)
    }

    pub(super) fn win_draw_line(&mut self) -> Answer {
        self.win_line(Mode::Draw)
    }
    pub(super) fn win_draw_gray_line(&mut self) -> Answer {
        self.win_line(Mode::Gray { from: (0, 0) })
    }
    pub(super) fn win_erase_line(&mut self) -> Answer {
        self.win_line(Mode::Erase)
    }
    pub(super) fn win_invert_line(&mut self) -> Answer {
        self.win_line(Mode::Invert)
    }
    pub(super) fn win_fill_line(&mut self) -> Answer {
        self.win_line(Mode::Fill)
    }

    /// The four rectangle traps: `(RectangleType *rP, UInt16 cornerDiam)`.
    fn win_rectangle(&mut self, mode: Mode) -> Answer {
        let (left, top, width, height) = self.drawn_rectangle(self.arg32(0)?)?;
        let pixels = filled(left, top, width, height, self.arg16(4)?)?;
        self.plot_all(pixels, mode)
    }

    pub(super) fn win_draw_rectangle(&mut self) -> Answer {
        self.win_rectangle(Mode::Draw)
    }
    pub(super) fn win_erase_rectangle(&mut self) -> Answer {
        self.win_rectangle(Mode::Erase)
    }
    pub(super) fn win_invert_rectangle(&mut self) -> Answer {
        self.win_rectangle(Mode::Invert)
    }
    pub(super) fn win_fill_rectangle(&mut self) -> Answer {
        self.win_rectangle(Mode::Fill)
    }

    /// The frame traps: `(FrameType frame, RectangleType *rP)`.
    fn win_frame(&mut self, mode: Mode) -> Answer {
        let (left, top, width, height) = self.drawn_rectangle(self.arg32(2)?)?;
        let mode = match mode {
            Mode::Gray { .. } => Mode::Gray { from: (left, top) },
            mode => mode,
        };
        let pixels = framed(self.arg16(0)?, left, top, width, height)?;
        self.plot_all(pixels, mode)
    }

    pub(super) fn win_draw_rectangle_frame(&mut self) -> Answer {
        self.win_frame(Mode::Draw)
    }
    pub(super) fn win_draw_gray_rectangle_frame(&mut self) -> Answer {
        self.win_frame(Mode::Gray { from: (0, 0) })
    }
    pub(super) fn win_erase_rectangle_frame(&mut self) -> Answer {
        self.win_frame(Mode::Erase)
    }

    /// `void WinGetFramesRectangle(FrameType frame, RectangleType *rP,
    /// RectangleType *obscuredRectP)`: the rectangle and its frame, as
    /// wide as the frame each side and its shadow more right and below
    /// [measured: case:draw#frames]. A 3D frame's is not measured.
    pub(super) fn win_get_frames_rectangle(&mut self) -> Answer {
        let (_, _, shadow, wide) = frame_parts(self.arg16(0)?);
        let from = self.arg32(2)?;
        let field = |index: u32| -> Result<i32, Stop> {
            Ok(i32::from(self.read16(from + index * 2)? as i16))
        };
        let (left, top, width, height) = (field(0)?, field(1)?, field(2)?, field(3)?);
        self.write_rectangle(
            self.arg32(6)?,
            [
                left - wide,
                top - wide,
                width + 2 * wide + shadow,
                height + 2 * wide + shadow,
            ],
        )
    }

    /// `void WinSetPattern(const CustomPatternType *patternP)`.
    pub(super) fn win_set_pattern(&mut self) -> Answer {
        let from = self.arg32(0)?;
        for index in 0..8 {
            self.pattern[index] = self.byte(from + index as u32)?;
        }
        Ok(())
    }

    /// `void WinGetPattern(CustomPatternType *patternP)`.
    pub(super) fn win_get_pattern(&mut self) -> Answer {
        let pattern = self.pattern;
        self.write(self.arg32(0)?, &pattern)
    }

    /// `void WinSetClip(const RectangleType *rP)`: the clip, within the
    /// window [measured: case:draw#clip]. Past the window is not measured.
    pub(super) fn win_set_clip(&mut self) -> Answer {
        let (left, top, width, height) = self.drawn_rectangle(self.arg32(0)?)?;
        let clip = Bounds {
            left: left.max(0),
            top: top.max(0),
            right: (left + width).min(SCREEN),
            bottom: (top + height).min(SCREEN),
        };
        self.set_clip(clip)
    }

    /// `void WinResetClip(void)`: the whole window again.
    pub(super) fn win_reset_clip(&mut self) -> Answer {
        self.set_clip(WHOLE)
    }

    /// `void WinGetClip(RectangleType *rP)` [measured: case:draw#clip].
    pub(super) fn win_get_clip(&mut self) -> Answer {
        let clip = self.clip;
        let at = self.arg32(0)?;
        self.write_rectangle(
            at,
            [
                clip.left,
                clip.top,
                clip.right - clip.left,
                clip.bottom - clip.top,
            ],
        )
    }

    /// `void WinGetWindowBounds(RectangleType *rP)`, and
    /// `WinGetDisplayExtent` and `WinGetWindowExtent`, `(Coord *x, Coord
    /// *y)`: the whole display [measured: case:draw#window].
    pub(super) fn win_get_window_bounds(&mut self) -> Answer {
        let at = self.arg32(0)?;
        self.write_rectangle(at, [0, 0, SCREEN, SCREEN])
    }

    pub(super) fn win_get_extent(&mut self) -> Answer {
        let (x, y) = (self.arg32(0)?, self.arg32(4)?);
        self.write16(x, SCREEN as u16)?;
        self.write16(y, SCREEN as u16)
    }
}
