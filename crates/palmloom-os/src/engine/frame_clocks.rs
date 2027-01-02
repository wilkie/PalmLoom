//! What rectangles' round corners and frames cost, in the processor's
//! clocks: fitted to loops of 200 of each at three sizes [measured:
//! case:trapcost27], and to the calls of the corpus's programs, traced
//! (oracle/README.md, "What the calls of real programs cost").

use super::{Engine, Stop};

/// What a round corner adds to a rectangle drawn, whatever its size, by its
/// radius: 3 and 6 the probe's, the rest X Bombe's, Pyramid's and 5x5's
/// calls, and 4 a hundred of `BigClip`'s and Morse's, traced, within 600.
/// Between two, a part of the way.
const CORNERS: [(f64, f64); 10] = [
    (0.0, 0.0),
    (1.0, 2_850.0),
    (2.0, 2_850.0),
    (3.0, 11_100.0),
    (4.0, 20_300.0),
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
    part.map_or(CORNERS[9].1, |pair| {
        let ((from, low), (to, high)) = (pair[0], pair[1]);
        low + (high - low) * (radius - from) / (to - from)
    })
}

/// `WinEraseRectangle`'s clocks of a square-cornered rectangle of a size.
pub(super) fn erase_clocks(width: f64, height: f64) -> f64 {
    5_436.0 + height * (175.65 + 1.0638 * width)
}

/// The same by the words of 16 pixels each of its rows touches: 130 a row
/// and 22 a word, 4 fewer where every word is whole, or 115 within one (16 to
/// 160 wide, each within 3 a row: eleven of eight programs, traced; 20 by
/// 20 to 160 by 20, case:trapcost2).
fn erase_shown_clocks(words: i32, rows: i32, whole: bool) -> f64 {
    let row = if words <= 1 {
        115.0
    } else {
        130.0 + 22.0 * f64::from(words) - if whole { 4.0 } else { 0.0 }
    };
    5_436.0 + f64::from(rows) * row
}

/// A row of `WinInvertRectangle`'s, by the words it is in.
fn inverted_row(words: i32) -> f64 {
    98.0 + 34.0 * f64::from(words) + f64::from((9 - 3 * words).max(0))
}

/// `WinInvertRectangle`'s of one at a column.
pub(super) fn invert_clocks(left: i32, width: f64, height: f64) -> f64 {
    let words = (left.rem_euclid(16) + width as i32 + 15).div_euclid(16);
    5_070.0 + height * inverted_row(words)
}

/// `WinDrawRectangleFrame`'s of the frame of a menu, 0x0205.
pub(super) fn popup_frame_clocks(width: f64, height: f64) -> f64 {
    76_500.0 + 151.0 * height + 10.0 * width
}

/// What a simple frame costs less for its sides off the screen, as
/// `sides_hidden` of one in a window.
pub(super) fn sides_off_screen([left, top, width, height]: [i32; 4]) -> f64 {
    let off = |from: i32, to: i32| to < 0 || from >= 160;
    let across = |y: i32| if off(y, y) || off(left - 1, left + width) { 4_640.0 } else { 0.0 };
    let down = |x: i32| if off(x, x) || off(top, top + height - 1) { 1_700.0 + 50.5 * f64::from(height) } else { 0.0 };
    across(top - 1) + across(top + height) + down(left - 1) + down(left + width)
}

impl Engine {
    /// `erase_clocks` on the display at its depth: in two bits a pixel as
    /// many words of its bits again.
    pub(super) fn erased_clocks(&self, width: i32, height: i32) -> f64 {
        let (width, height) = (f64::from(width), f64::from(height));
        let deeper = if self.depth == 2 { 22.0 * width / 16.0 * height } else { 0.0 };
        erase_clocks(width, height) + deeper
    }

    /// `WinDrawRectangle` and `WinEraseRectangle`. Square-cornered, drawn:
    /// 5,100, and a row by the words it touches, as erased (130 of five
    /// programs, traced, within 110); erased: 5,436, and a row
    /// by the words it touches (`erase_shown_clocks`). Round-cornered, a row
    /// 146 and 1.3 a column, and the corners'; erased, 520 more and 325
    /// for each pixel of the radius.
    pub(super) fn rectangle_cost(&self, erase: bool) -> Result<f64, Stop> {
        let (left, top, across, down) = self.plain_rectangle(self.arg32(0)?)?;
        self.rectangle_clocks([left, top, across, down], self.arg16(4)?, erase)
    }

    /// The same of a rectangle and its corners' radius.
    pub(super) fn rectangle_clocks(&self, [left, top, across, down]: [i32; 4], corner: u16, erase: bool) -> Result<f64, Stop> {
        if corner == 0 {
            let off = if erase && self.drawing_offscreen()? { 168.0 } else { 0.0 };
            // As its clip leaves it (Blocks' board, 160 square from column
            // 101, 15 traced).
            let (columns, rows, words, _) = self.line_shown((left, top), (left + across - 1, top + down - 1))?;
            let whole = columns * self.drawn_in()?.depth() == words * 16;
            if erase && columns == 1 && rows > 1 {
                // A column, as drawn, and its pattern (Plumb's twelve, six
                // rows and seven off the screen, traced, within 60).
                return Ok(off + 4_640.0 + 55.0 * f64::from(rows));
            }
            if erase {
                return Ok(off + erase_shown_clocks(words, rows, whole));
            }
            // At the top, 340 less, as a bitmap there (case:trapcost11). Of a
            // column, down: seven rows or eight, four traced.
            let at_top = if top == 0 { 340.0 } else { 0.0 };
            let whole = if whole { 4.0 } else { 0.0 };
            return Ok(-at_top + match (columns, words) {
                (1, _) if rows > 1 => 4_455.0 + 55.0 * f64::from(rows),
                (_, ..=1) => 5_158.0 + 116.7 * f64::from(rows),
                _ => 5_100.0 + f64::from(rows) * (130.0 - whole + 22.0 * f64::from(words)),
            });
        }
        let (width, height) = (f64::from(across.max(0)), f64::from(down.max(0)));
        let within = left.rem_euclid(8) != 0 || (left + across).rem_euclid(8) != 0;
        let sides = 4_700.0 + if within { 400.0 } else { 0.0 };
        let erased = if erase { 520.0 + 325.0 * f64::from(corner) } else { 0.0 };
        Ok(sides + height * (146.0 + 1.3 * width) + corner_clocks(corner) + erased)
    }

    /// `WinInvertRectangle`, as its clip leaves it: 5,070, and a row 98 and
    /// 34 for each word of the window's it is in (case:trapcost28; `BigClip`'s
    /// and Sigma's, traced), 6 more in one and 3 in two; one column, 4,100 and 55 a row; its corners'
    /// (`corner_clocks`), within 1,150 (`FreeCell`'s, Cuarenta's, Senso's and
    /// `AppMan`'s, traced); 4,100 where nothing of it shows.
    pub(super) fn invert_cost(&self) -> Result<f64, Stop> {
        let (left, top, across, down) = self.plain_rectangle(self.arg32(0)?)?;
        let (columns, rows, words, _) = self.line_shown((left, top), (left + across - 1, top + down - 1))?;
        if across <= 0 || down <= 0 || columns == 0 || rows == 0 {
            return Ok(4_100.0);
        }
        let corner = self.arg16(4)?;
        Ok(if columns == 1 && corner == 0 {
            4_100.0 + 55.0 * f64::from(rows)
        } else {
            5_070.0 + f64::from(rows) * inverted_row(words) + corner_clocks(corner)
        })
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

    /// What a simple frame costs less for its sides that do not show, each
    /// a rectangle of its own that is not drawn: 4,640 one above or below,
    /// 1,700 and 50.5 a row one beside (Plumb's two, about its board and
    /// the display, and the sides of 280 frames traced).
    fn sides_hidden(&self, rectangle: u32) -> Result<f64, Stop> {
        let (left, top, width, height) = self.plain_rectangle(rectangle)?;
        let (right, bottom) = (left + width, top + height);
        let hidden = |from, to| self.line_shown(from, to).map(|(columns, rows, _, _)| columns == 0 || rows == 0);
        let mut less = 0.0;
        for y in [top - 1, bottom] {
            less += if hidden((left - 1, y), (right, y))? { 4_640.0 } else { 0.0 };
        }
        for x in [left - 1, right] {
            less += if hidden((x, top), (x, bottom - 1))? { 1_700.0 + 50.5 * f64::from(height) } else { 0.0 };
        }
        Ok(less)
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
            (false, 0 | 1) => {
                let off = if self.drawing_offscreen()? { 311.0 } else { 0.0 };
                17_700.0 + 96.0 * height - off - self.sides_hidden(self.arg32(2)?)?
            }
            (false, 0x0702) => 119_500.0 + 220.0 * height + 10.0 * width,
            (false, 0x0205) => popup_frame_clocks(width, height),
            (false, 0x0302) => 78_000.0 + 206.0 * height + 10.0 * width,
            (false, _) => 57_500.0 + 110.0 * height + 10.0 * width,
        })
    }
}
