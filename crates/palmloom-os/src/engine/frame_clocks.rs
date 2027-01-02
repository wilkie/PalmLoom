//! What rectangles' round corners and frames cost, in the processor's
//! clocks: fitted to loops of 200 of each at three sizes [measured:
//! case:trapcost27], and to the calls of the corpus's programs, traced
//! (oracle/README.md, "What the calls of real programs cost").

use super::{Engine, Stop};

/// What a round corner adds to a rectangle drawn, whatever its size, by its
/// radius: 3 and 6 the probe's, the rest X Bombe's, Pyramid's and 5x5's
/// calls. Between two, a part of the way.
const CORNERS: [(f64, f64); 9] = [
    (0.0, 0.0),
    (1.0, 2_850.0),
    (2.0, 2_850.0),
    (3.0, 11_100.0),
    (5.0, 20_600.0),
    (6.0, 29_070.0),
    (8.0, 46_700.0),
    (11.0, 65_000.0),
    (14.0, 91_600.0),
];

/// What a round corner adds, by its radius.
pub(super) fn corner_clocks(radius: u16) -> f64 {
    let radius = f64::from(radius);
    let part = CORNERS.windows(2).find(|pair| radius <= pair[1].0);
    part.map_or(CORNERS[8].1, |pair| {
        let ((from, low), (to, high)) = (pair[0], pair[1]);
        low + (high - low) * (radius - from) / (to - from)
    })
}

/// `WinEraseRectangle`'s clocks of a square-cornered rectangle of a size.
pub(super) fn erase_clocks(width: f64, height: f64) -> f64 {
    5_436.0 + height * (175.65 + 1.0638 * width)
}

/// `WinInvertRectangle`'s of one at a column.
pub(super) fn invert_clocks(left: i32, width: f64, height: f64) -> f64 {
    5_100.0 + height * (99.6 + 17.76 * ((f64::from(left.rem_euclid(8)) + width) / 8.0).ceil())
}

/// `WinDrawRectangleFrame`'s of the frame of a menu, 0x0205.
pub(super) fn popup_frame_clocks(width: f64, height: f64) -> f64 {
    76_500.0 + 151.0 * height + 10.0 * width
}

impl Engine {
    /// `WinDrawRectangle` and `WinEraseRectangle`. Square-cornered, drawn:
    /// 4,700, and a row 148.4 and 1.235 a column (case:trapcost11), 400
    /// more where a side falls within a byte; erased: 5,436, and a row
    /// 175.65 and 1.0638 a column (case:trapcost2). Round-cornered, a row
    /// 146 and 1.3 a column, and the corners'; erased, 520 more and 325
    /// for each pixel of the radius.
    pub(super) fn rectangle_cost(&self, erase: bool) -> Result<f64, Stop> {
        let (rectangle, corner) = (self.arg32(0)?, self.arg16(4)?);
        let (width, height) = self.extent(rectangle)?;
        if erase && corner == 0 {
            // 168 more off the screen (Pocket Racer's, traced).
            // A narrow one there, 68 less a row (7 by 7 and 16 by 16, 800
            // traced of two games).
            let off = match (self.drawing_offscreen()?, width <= 16.0) {
                (true, true) => 168.0 - 68.0 * height,
                (true, false) => 168.0,
                _ => 0.0,
            };
            return Ok(off + erase_clocks(width, height));
        }
        let left = self.read16(rectangle)?;
        let within = !left.is_multiple_of(8) || !left.wrapping_add(self.read16(rectangle + 4)?).is_multiple_of(8);
        let sides = 4_700.0 + if within { 400.0 } else { 0.0 };
        if corner == 0 {
            return Ok(sides + height * (148.4 + 1.235 * width));
        }
        let erased = if erase { 520.0 + 325.0 * f64::from(corner) } else { 0.0 };
        Ok(sides + height * (146.0 + 1.3 * width) + corner_clocks(corner) + erased)
    }

    /// `WinInvertRectangle`: 5,100, and a row 99.6 and 17.76 for each byte
    /// of the window's it is in (case:trapcost28).
    pub(super) fn invert_cost(&self) -> Result<f64, Stop> {
        let rectangle = self.arg32(0)?;
        let (width, height) = self.extent(rectangle)?;
        Ok(invert_clocks(i32::from(self.read16(rectangle)?), width, height))
    }

    /// `ScrDisplayMode`: 21,550, and 1,677,200 more to set a depth the
    /// is not at (Lode Runner, one call traced), its bits cleared; one it
    /// has not is refused for no more.
    pub(super) fn display_mode_cost(&self) -> Result<f64, Stop> {
        const SET: u8 = 3;
        let depth = self.arg32(10)?;
        let set = self.byte(self.cpu.registers.sp())? == SET && depth != 0;
        let asked = if set { self.read32(depth)? as i32 } else { self.depth };
        let changed = matches!(asked, 1 | 2) && asked != self.depth;
        Ok(if changed { 1_698_700.0 } else { 21_550.0 })
    }

    /// `WinDrawRectangleFrame` and `WinDrawGrayRectangleFrame`: a part by
    /// the frame, a part a row and, for those with corners, 10 a column.
    /// A frame but those measured is taken for a round one of its kind.
    pub(super) fn frame_cost(&self, gray: bool) -> Result<f64, Stop> {
        let frame = self.arg16(0)?;
        let (width, height) = self.extent(self.arg32(2)?)?;
        Ok(match (gray, frame) {
            (true, 0 | 1) => 24_150.0 + 809.0 * height,
            // Solitaire's, 19 by 28.
            (true, _) => 77_850.0 + 809.0 * height,
            // Off the screen, 311 less (Maze Race's, 184 traced).
            (false, 0 | 1) => 17_700.0 + 96.0 * height - if self.drawing_offscreen()? { 311.0 } else { 0.0 },
            (false, 0x0702) => 119_500.0 + 220.0 * height + 10.0 * width,
            (false, 0x0205) => popup_frame_clocks(width, height),
            (false, 0x0302) => 78_000.0 + 206.0 * height + 10.0 * width,
            (false, _) => 57_500.0 + 110.0 * height + 10.0 * width,
        })
    }
}
