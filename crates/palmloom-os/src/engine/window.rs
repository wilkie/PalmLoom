//! The display and drawing on it, one bit a pixel, as `draw` and `corners`
//! recorded them: the window's structure, lines, rectangles with rounded
//! corners, frames and their shadows, patterns, and the clip.
//!
//! Each window is a `WindowType` in guest memory, as Palm OS 3.0 lays it
//! out, and the display's bits are where its `displayAddrV20` says: a
//! program may read them, as the probes do. A window on the screen draws
//! into the display's bits, offset by its corner and clipped to itself; a
//! window off the screen has bits of its own [measured: case:copy].

// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use std::collections::{BTreeMap, BTreeSet};
use std::fmt::Write as _;

use super::memory::DYNAMIC;
use super::{Answer, Engine, Stop, fatal, fault, save_clocks};

/// The display, in pixels each way [measured: case:draw#window].
pub(super) const SCREEN: i32 = 160;
/// Its bytes a row, a bit a pixel, the first pixel the high bit.
const ROW_BYTES: i32 = SCREEN / 8;
/// A window's `nextWindow`, the one made before it.
const NEXT_WINDOW: u32 = 36;
/// `WindowType`'s size.
pub(super) const WINDOW: u32 = 40;

/// A window off the screen's bitmap, after its structure: where its bits
/// are, its size, its rows' bytes, its depth and its flags.
const BITMAP: u32 = 18;
/// Where a window's structure says its bitmap is.
const WINDOW_BITMAP: u32 = 26;
/// What saving bits costs in clocks, the lines and differing bytes they
/// compress to if they do, and those.
type Saving = (f64, Option<(i32, i32)>, Vec<u8>);

/// The flag, of a bitmap, of bits kept compressed.
const COMPRESSED: u16 = 0x2000;
/// `windowFlags`: off the screen, modal, focusable [measured:
/// case:copy#offscreen].
const OFFSCREEN: u16 = 0x4000;
const MODAL: u16 = 0x2000;
const FOCUSABLE: u16 = 0x1000;
/// `windowFlags`' enabled bit [measured: case:winenable].
const ENABLED: u16 = 0x0800;
/// The colours `WinSetColors` keeps first: black on white [measured:
/// case:traps35].
pub(super) const DEFAULT_COLORS: [u32; 2] = [0x0000_0000, 0x00FF_FFFF];
/// The pattern a program first finds: gray [measured: case:draw#window].
pub(super) const GRAY: [u8; 8] = [0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55];

/// Which way a gray line goes.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Slope {
    /// Along a row.
    Row,
    /// Along a column.
    Column,
    /// Neither.
    Other,
}

/// What drawing does to each pixel it reaches.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Mode {
    Draw,
    /// A pixel's value as it is: a bitmap's at its own depth.
    Value(u8),
    Erase,
    Invert,
    /// The pattern's pixel, black or white.
    Fill,
    /// Black where the column and row add to an even number, and white
    /// elsewhere, whatever was there [measured: case:draw#gray;
    /// case:depthcopy#over black]. The column and row are the
    /// window's for a line, and counted from the rectangle's corner for a
    /// frame: a frame about (110, 45) has the other half of the pixels to
    /// one about (30, 30) [measured: case:draw#frames drawn,
    /// case:corners#gray frame].
    Gray {
        from: (i32, i32),
    },
    /// A field's underline: black where the column and row, counted from a
    /// point, add to an even number; elsewhere what was there under its
    /// text, from one column to another, and white past it.
    Dots {
        from: (i32, i32),
        text: (i32, i32),
    },
    /// `WinDrawGrayLine`'s: black and white dots over what was there: the
    /// Date Book's week view draws its hours' lines over its days', which
    /// are broken where the gray is white [measured: case:dateviews#week].
    /// A row's black on even columns, whatever its row and its ends
    /// [measured: case:draw#gray, case:expensepage#launch, rows 39 and 50,
    /// case:graylines]; a column's, and a slope's, where column and row add
    /// to an even number, whatever its ends [measured: case:graylines,
    /// case:draw#gray].
    GrayLine {
        /// Its slope: a row, a column, or neither.
        slope: Slope,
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

/// A filled rectangle's pixels, rounded, and how many times each is drawn:
/// two inverted twice are as they were.
fn filled([left, top, width, height]: [i32; 4], corner: u16) -> BTreeMap<(i32, i32), u32> {
    if corner == 0 {
        return (top..top + height)
            .flat_map(|y| (left..left + width).map(move |x| ((x, y), 1)))
            .collect();
    }
    let mut arc = Arc::new([left, top, width, height], i32::from(corner));
    let mut times = Times::default();
    // Its middle; where the corners leave less than no rows for it, those
    // from its last back [measured: case:wincalls, a height of nought;
    // case:corners#small].
    let (from, tall) = (arc.north - arc.along, arc.south - arc.north + 2 * arc.along + 1);
    let rows = if tall < 0 { from + tall..from } else { from..from + tall };
    for y in rows {
        times.block(left, y, width, 1);
    }
    if arc.east < arc.west {
        return times.0;
    }
    let mut from = arc.along + 1;
    while arc.out > arc.along {
        arc.step();
        if arc.along > arc.out {
            continue;
        }
        if arc.error >= 0 {
            for y in [arc.north - arc.out, arc.south + arc.out] {
                times.line((arc.west - from + 1, y), (arc.east + from - 1, y));
            }
            from = arc.along + 1;
        }
        if arc.along != arc.out {
            for y in [arc.north - arc.along, arc.south + arc.along] {
                times.line((arc.west - arc.out + 1, y), (arc.east + arc.out - 1, y));
            }
        }
    }
    times.0
}

/// How many times each pixel is drawn.
#[derive(Default)]
struct Times(BTreeMap<(i32, i32), u32>);

impl Times {
    fn block(&mut self, x: i32, y: i32, w: i32, h: i32) {
        for at in (y..y + h).flat_map(|y| (x..x + w).map(move |x| (x, y))) {
            *self.0.entry(at).or_insert(0) += 1;
        }
    }

    /// A row or a column between two ends, whichever is first.
    fn line(&mut self, (x0, y0): (i32, i32), (x1, y1): (i32, i32)) {
        self.block(x0.min(x1), y0.min(y1), (x1 - x0).abs() + 1, (y1 - y0).abs() + 1);
    }
}

/// The arc of a round corner as the device steps along it, to where it
/// turns, and the corners' centers, in the rectangle a pixel larger each
/// way [read out: Palm III ROM 3.0 +$4B7AC].
struct Arc {
    west: i32,
    north: i32,
    east: i32,
    south: i32,
    along: i32,
    out: i32,
    error: i32,
    straight: i32,
    turn: i32,
}

impl Arc {
    fn new([left, top, width, height]: [i32; 4], corner: i32) -> Self {
        let mut arc = Self {
            west: left - 1 + corner,
            north: top - 1 + corner,
            east: left + width - corner,
            south: top + height - corner,
            along: 0,
            out: corner,
            error: 1 - corner,
            straight: 3,
            turn: 5 - 2 * corner,
        };
        while arc.out > arc.along && arc.error < 0 {
            arc.step();
        }
        arc
    }

    fn step(&mut self) {
        self.along += 1;
        if self.error < 0 {
            self.error += self.straight;
            self.turn += 2;
        } else {
            self.error += self.turn;
            self.turn += 4;
            self.out -= 1;
        }
        self.straight += 2;
    }
}

/// A rectangle cut to a clip, as the device cuts it, the clip's right and
/// bottom its last column and row [read out: Palm III ROM 3.0 +$4AEA0,
/// `WinClipRectangle`].
fn cut_to(clip: Bounds, [mut x, mut y, mut width, mut height]: [i32; 4]) -> [i32; 4] {
    let (right, bottom) = (clip.right - 1, clip.bottom - 1);
    if x < clip.left {
        width = (width - (clip.left - x)).max(0);
        x = clip.left;
    } else if x > right {
        (x, width) = (right, 0);
    }
    if y < clip.top {
        height = (height - (clip.top - y)).max(0);
        y = clip.top;
    } else if y > bottom {
        // Its width none, and not its height.
        (y, width) = (bottom, 0);
    }
    [x, y, width.min(right + 1 - x), height.min(bottom + 1 - y)]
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
/// one wider has each side's lines begin further back the further out they
/// are, and no shadow [measured: case:oddargs#3D 2, #3D 3, #3D 2, shadow 1].
fn framed(
    frame: u16,
    left: i32,
    top: i32,
    width: i32,
    height: i32,
) -> Result<BTreeSet<(i32, i32)>, Stop> {
    let (corner, three_d, shadow, wide) = frame_parts(frame);
    let (right, bottom) = (left + width - 1, top + height - 1);
    let mut pixels = BTreeSet::new();
    if three_d && corner == 0 {
        for k in 1..=wide {
            pixels.extend((top - k + 1..bottom + wide).map(|y| (right + k, y)));
            pixels.extend((left - k.min(wide - 1)..right + wide).map(|x| (x, bottom + k)));
        }
        if wide > 1 {
            return Ok(pixels);
        }
    } else if wide > 0 {
        if corner > 0 {
            pixels.extend(round_frame([left, top, width, height], i32::from(corner), wide).into_keys());
        } else {
            for y in top - wide..top + height + wide {
                let inside = (top..top + height).contains(&y);
                pixels.extend(
                    (left - wide..left + width + wide)
                        .filter(|x| !inside || !(left..left + width).contains(x))
                        .map(|x| (x, y)),
                );
            }
        }
    }
    if shadow > 0 {
        pixels.extend(frame_shadow([left, top, width, height], shadow).into_keys());
    }
    Ok(pixels)
}

/// How many times the device draws each pixel of a frame's shadow: the
/// rows below the rectangle, the columns beside it, and the pixel between.
/// Of a rectangle with no height the columns are one row less than none,
/// which is the row above where they begin, and so with no width [read out:
/// Palm III ROM 3.0 +$4C23C to +$4C2BC; measured: case:framenil,
/// case:dlgzoo2].
fn frame_shadow([left, top, width, height]: [i32; 4], shadow: i32) -> BTreeMap<(i32, i32), u32> {
    let mut times = Times::default();
    let (right, bottom) = (left + width, top + height);
    let (wide, high) = ((width - 1).abs(), (height - 1).abs());
    times.block(if width > 0 { left + 1 } else { right }, bottom + 1, wide, shadow);
    times.block(right + 1, if height > 0 { top + 1 } else { bottom }, shadow, high);
    times.block(right, bottom, 1, 1);
    times.0
}

/// How many times the device draws each pixel of a square frame about a
/// rectangle: four lines a pixel of its width, those at the sides between
/// the other two, whose ends pass each other about one of no height [read
/// out: Palm III ROM 3.0 +$4C1E4; measured: case:framenil].
fn square_frame([left, top, width, height]: [i32; 4], wide: i32) -> BTreeMap<(i32, i32), u32> {
    let mut times = Times::default();
    for k in 1..=wide {
        let (west, north, east, south) = (left - k, top - k, left + width - 1 + k, top + height - 1 + k);
        times.line((west, north), (east, north));
        times.line((west, south), (east, south));
        times.line((west, north + 1), (west, south - 1));
        times.line((east, north + 1), (east, south - 1));
    }
    times.0
}

/// How many times the device draws each pixel of a round frame about a
/// rectangle: four lines a pixel of its width, then for each step of the
/// corner's arc eight blocks, which overlap where the arc turns [read
/// out: +$4B7AC; measured: case:invertframe#round].
fn round_frame(rectangle: [i32; 4], corner: i32, wide: i32) -> BTreeMap<(i32, i32), u32> {
    let mut times = Times::default();
    let mut arc = Arc::new(rectangle, corner);
    let Arc { west, north, east, south, .. } = arc;
    let reach = arc.along + wide - 1;
    for k in corner..corner + wide {
        times.line((west - reach, north - k), (east + reach, north - k));
        times.line((west - k, north - reach), (west - k, south + reach));
        times.line((east + k, north - reach), (east + k, south + reach));
        times.line((west - reach, south + k), (east + reach, south + k));
    }
    if east < west {
        return times.0;
    }
    let mut from = arc.along + 1;
    while arc.out > arc.along {
        arc.step();
        if arc.error < 0 {
            continue;
        }
        let long = arc.along - from + wide;
        let (far, near) = (arc.along + wide - 1, arc.out + wide - 1);
        times.block(east + arc.out, north - far, wide, long);
        times.block(east + from, north - near, long, wide);
        times.block(west - far, north - near, long, wide);
        times.block(west - near, north - far, wide, long);
        times.block(west - near, south + from, wide, long);
        times.block(west - far, south + arc.out, long, wide);
        times.block(east + from, south + arc.out, long, wide);
        times.block(east + arc.out, south + from, wide, long);
        from = arc.along + 1;
    }
    times.0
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

/// Brings a line's ends inside the clip, or `None` where none of it is,
/// as the ROM does [read out: Palm III ROM 3.0 +$4B47A, `DrawLine`, and
/// +$4B42E, `GetClipCode`]: an end outside, the other taken first where
/// it is the inside one, brought to the left edge, else the right, else
/// the top, else the bottom, each the other way along the line by the
/// part of it, divided toward nought; and again until both are in, or
/// both are past one edge. Brought to the bottom, it is moved along by
/// the top's part: the ROM's own. Memo Search's lines to x 160 and -1
/// [measured: case:corpus/ms-v15#first].
fn clipped(clip: Bounds, [x0, y0, x1, y1]: [i32; 4]) -> Option<[i32; 4]> {
    let (left, top, right, bottom) = (clip.left, clip.top, clip.right - 1, clip.bottom - 1);
    let code = |x: i32, y: i32| {
        let across = if x < left {
            1
        } else if x > right {
            2
        } else {
            0
        };
        across
            | if y < top {
                4
            } else if y > bottom {
                8
            } else {
                0
            }
    };
    let word = |value: i32| i32::from(value as i16);
    let ([mut ax, mut ay], [mut bx, mut by]) = ([x0, y0], [x1, y1]);
    let mut other = code(bx, by);
    for _ in 0..32 {
        let mut this = code(ax, ay);
        if this & other != 0 {
            return None;
        }
        if this | other == 0 {
            return Some([ax, ay, bx, by]);
        }
        if this == 0 {
            ([ax, ay], [bx, by]) = ([bx, by], [ax, ay]);
            (this, other) = (other, 0);
        }
        if this & 1 != 0 {
            ay = word(ay + (by - ay) * (left - ax) / (bx - ax));
            ax = left;
        } else if this & 2 != 0 {
            ay = word(ay + (by - ay) * (right - ax) / (bx - ax));
            ax = right;
        } else if this & 4 != 0 {
            ax = word(ax + (bx - ax) * (top - ay) / (by - ay));
            ay = top;
        } else {
            ax = word(ax + (bx - ax) * (top - ay) / (by - ay));
            ay = bottom;
        }
    }
    None
}

/// A window, as the engine keeps it beside its structure.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) struct Window {
    /// Its `WindowType`, and its handle.
    handle: u32,
    /// Where its bits are, their bytes a row, and where in them its
    /// corner is.
    bits: u32,
    row_bytes: i32,
    origin: (i32, i32),
    width: i32,
    height: i32,
    /// How many columns and rows its bits are: what it was made, whatever
    /// bounds it is given after, or the display's.
    size: (i32, i32),
    /// Its clip, in its own coordinates.
    pub(super) clip: Bounds,
    frame: u16,
    offscreen: bool,
    /// Its bits a pixel: a window on the screen has the display's.
    depth: i32,
}

impl Window {
    /// Its bits a pixel.
    pub(super) fn depth(&self) -> i32 {
        self.depth
    }

    /// Where its bits are, their bytes a row, and where in them its
    /// corner is: what `ScrCopyRectangle` reckons a copy's words from.
    pub(super) fn bits_at(&self) -> u32 {
        self.bits
    }

    pub(super) fn row_bytes(&self) -> i32 {
        self.row_bytes
    }

    pub(super) fn origin(&self) -> (i32, i32) {
        self.origin
    }

    /// How far down the display it is: an offscreen one, nought.
    pub(super) fn down(&self) -> i32 {
        if self.offscreen { 0 } else { self.origin.1 }
    }

    fn extent(&self) -> Bounds {
        Bounds {
            left: 0,
            top: 0,
            right: self.width,
            bottom: self.height,
        }
    }

    /// Where a pixel of it is in its bits: the byte and the bit. None past
    /// its bits.
    fn at(&self, x: i32, y: i32) -> Option<(u32, u8)> {
        let (x, y) = (x + self.origin.0, y + self.origin.1);
        let (columns, rows) = self.size;
        (x >= 0 && y >= 0 && x < columns && y < rows).then(|| {
            (
                self.bits + (y * self.row_bytes + x * self.depth / 8) as u32,
                (8 - self.depth - x * self.depth % 8) as u8,
            )
        })
    }

    /// Whether a column of it is even in its bits.
    pub(super) fn even(&self, x: i32) -> bool {
        (x + self.origin.0) % 2 == 0
    }

    /// Its black: every bit of a pixel set.
    fn black(&self) -> u8 {
        (1 << self.depth) - 1
    }
}

/// A copy's pixel, from the source's and the destination's: the seven
/// modes of `WinDrawOperation`, on each bit of the pixel. At one bit,
/// `winErase` and `winSwap` change nothing [measured: case:copy#modes]; at
/// two, the others work on both bits [measured: case:gray#copies].
fn combine(mode: u16, source: u8, destination: u8, black: u8) -> Result<u8, Stop> {
    Ok(match mode {
        0 => source,
        1 | 6 => destination,
        2 => destination & !source & black,
        3 => destination ^ source,
        4 => destination | source,
        5 => !source & black,
        mode => return fault(format!("WinCopyRectangle in mode {mode}: none such")),
    })
}

impl Engine {
    /// The display's window and its bits, as a program first finds them
    /// [measured: case:draw#window]: 160 by 160, no flags, no frame, its
    /// clip the whole of it. Where it keeps its bitmap and draw state is
    /// not measured, and nil here.
    pub(super) fn make_display(&mut self) -> Answer {
        // Room for the display at two bits a pixel, its bits where they
        // were at one [measured: case:gray#mode]. In one of the system's
        // chunks in the dynamic heap [measured: case:unrun5#from heap 0].
        self.screen = super::memory::SCREEN_BITS;
        // The display controller is pointed at them [measured:
        // case:lcdaddress].
        self.machine.screen_start = self.screen;
        self.display = self.chunk(WINDOW)?;
        let display = Window {
            handle: self.display,
            bits: self.screen,
            row_bytes: ROW_BYTES,
            origin: (0, 0),
            width: SCREEN,
            height: SCREEN,
            clip: WHOLE,
            frame: 0,
            offscreen: false,
            size: (SCREEN, SCREEN),
            depth: 1,
        };
        self.draw = self.display;
        self.make_window(display, 0, (0, 0))
    }

    /// Writes a window's structure and keeps it. A window on the screen
    /// says the display's size and bits, not its own [measured:
    /// case:copy#window].
    fn make_window(&mut self, window: Window, flags: u16, corner: (i32, i32)) -> Answer {
        let at = window.handle;
        let (size, bits) = if window.offscreen {
            ((window.width, window.height), window.bits)
        } else {
            ((SCREEN, SCREEN), self.screen)
        };
        self.write16(at, size.0 as u16)?;
        self.write16(at + 2, size.1 as u16)?;
        self.write32(at + 4, bits)?;
        self.write16(at + 8, flags)?;
        self.write_rectangle(at + 10, [corner.0, corner.1, window.width, window.height])?;
        self.write16(at + 30, window.frame)?;
        self.unlink_window(at)?;
        // The display, the first of them, to none.
        let bottom = if at == self.display { 0 } else { self.display };
        let next = self.windows.last().map_or(bottom, |window| window.handle);
        self.write32(at + NEXT_WINDOW, next)?;
        self.windows.push(window);
        self.set_clip(at, window.clip)?;
        self.patched_window(at)
    }

    /// A window taken out of the list of them, the one made after it
    /// leading to the one made before it, or to the display [read out: Palm
    /// III ROM 3.0 +$4A8C8, +$4A89A; measured: case:closekept].
    fn unlink_window(&mut self, handle: u32) -> Answer {
        let Some(index) = self.windows.iter().position(|kept| kept.handle == handle) else {
            return Ok(());
        };
        self.windows.remove(index);
        if let Some(after) = self.windows.get(index).map(|window| window.handle) {
            let bottom = if after == self.display { 0 } else { self.display };
            let before = index.checked_sub(1).map_or(bottom, |index| self.windows[index].handle);
            self.write32(after + NEXT_WINDOW, before)?;
        }
        Ok(())
    }

    /// `void WinAddWindow(WinHandle winHandle)`, as a patch calls the
    /// routine it replaced: the window kept already, nothing to do.
    pub(super) fn win_add_window(&mut self) -> Answer {
        let window = self.arg32(0)?;
        if !self.windows.iter().any(|kept| kept.handle == window) {
            return fault("WinAddWindow of a window not made: not measured");
        }
        Ok(())
    }

    /// `void WinEnableWindow(WinHandle winHandle)` and `void
    /// WinDisableWindow(WinHandle winHandle)`.
    pub(super) fn win_enable_window(&mut self, enabled: bool) -> Answer {
        let window = self.window_handle(self.arg32(0)?)?;
        self.enable_window(window, enabled)
    }

    /// A window's `windowFlags` with its enabled bit set or clear: a
    /// form's or one off the screen; the display's left nought, either
    /// way [measured: case:winenable].
    pub(super) fn enable_window(&mut self, window: u32, enabled: bool) -> Answer {
        if window == self.display {
            return Ok(());
        }
        let flags = self.read16(window + 8)?;
        let flags = if enabled { flags | ENABLED } else { flags & !ENABLED };
        self.write16(window + 8, flags)
    }

    /// A window's handle, checked to be one.
    pub(super) fn window_handle(&self, handle: u32) -> Result<u32, Stop> {
        Ok(self.window(handle)?.handle)
    }

    /// A window by its handle, nil the draw window.
    pub(super) fn window_of(&self, handle: u32) -> Result<Window, Stop> {
        self.window(handle)
    }

    fn window(&self, handle: u32) -> Result<Window, Stop> {
        let handle = if handle == 0 { self.draw } else { handle };
        self.windows
            .iter()
            .find(|window| window.handle == handle)
            .copied()
            .map_or_else(|| fault(format!("{handle:08X}: no window")), Ok)
    }

    pub(super) fn drawn_in(&self) -> Result<Window, Stop> {
        self.window(self.draw)
    }

    /// Text drawn clipped to a rectangle of the draw window as well, the
    /// clip put back after, as a control's label is
    /// [measured: case:memofont#launch, `FontSelect`'s large bold "A"
    /// taller than its push button, the frame left whole].
    pub(super) fn draw_text_within(
        &mut self,
        [left, top, width, height]: [i32; 4],
        font: u8,
        text: &[u8],
        at: (i32, i32),
        ink: super::font::Ink,
    ) -> Answer {
        let handle = self.draw;
        let was = self.drawn_in()?.clip;
        let within = Bounds {
            left: was.left.max(left),
            top: was.top.max(top),
            right: was.right.min(left + width),
            bottom: was.bottom.min(top + height),
        };
        self.set_clip(handle, within)?;
        let drawn = self.draw_text(font, text, at, ink);
        self.set_clip(handle, was)?;
        drawn
    }

    /// Something drawn clipped to a rectangle of the draw window as well,
    /// the clip put back after.
    pub(super) fn clipped_within(
        &mut self,
        [left, top, width, height]: [i32; 4],
        draw: impl FnOnce(&mut Self) -> Answer,
    ) -> Answer {
        let handle = self.draw;
        let was = self.drawn_in()?.clip;
        let within = Bounds {
            left: was.left.max(left),
            top: was.top.max(top),
            right: was.right.min(left + width),
            bottom: was.bottom.min(top + height),
        };
        self.set_clip(handle, within)?;
        let drawn = draw(self);
        self.set_clip(handle, was)?;
        drawn
    }

    /// Sets a window's clip, and its `clippingBounds`, which are its last
    /// column and row, not past them, in its own coordinates
    /// [measured: case:copy#window].
    fn set_clip(&mut self, handle: u32, clip: Bounds) -> Answer {
        for window in &mut self.windows {
            if window.handle == handle {
                window.clip = clip;
            }
        }
        let corners = [clip.left, clip.top, clip.right - 1, clip.bottom - 1];
        for (index, word) in corners.into_iter().enumerate() {
            self.write16(handle + 18 + index as u32 * 2, word as u16)?;
        }
        Ok(())
    }

    pub(super) fn pixel(&self, window: &Window, x: i32, y: i32) -> Result<u8, Stop> {
        match window.at(x, y) {
            Some((at, shift)) => Ok(self.byte(at)? >> shift & window.black()),
            None => Ok(0),
        }
    }

    fn set_pixel(&mut self, window: &Window, x: i32, y: i32, value: u8) -> Answer {
        let Some((at, shift)) = window.at(x, y) else {
            return Ok(());
        };
        let (was, mask) = (self.byte(at)?, window.black() << shift);
        self.write(at, &[was & !mask | (value << shift) & mask])
    }

    /// A pixel drawn in a window, within a clip. The pattern, and a gray
    /// line's dots, are counted in the bits it is drawn in, the display's
    /// or a window's off the screen, not from the window's corner
    /// [measured: case:patternplace].
    pub(super) fn plot_in(
        &mut self,
        window: &Window,
        clip: Bounds,
        x: i32,
        y: i32,
        mode: Mode,
    ) -> Answer {
        if x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom {
            return Ok(());
        }
        let was = self.pixel(window, x, y)?;
        let (across, down) = (x + window.origin.0, y + window.origin.1);
        let pattern = self.pattern[down.rem_euclid(8) as usize] & (0x80 >> across.rem_euclid(8)) != 0;
        // Black at two bits is every bit set: gray lines, frames and
        // patterns are black and white dots still [measured: case:gray#shapes].
        let black = window.black();
        // In WinSetColors' colours at two bits, and at one not [measured:
        // case:depthcopy#dark on light, #white on black].
        let (dark, light) = if window.depth == 1 {
            (black, 0)
        } else {
            (self.shade(0, window.depth), self.shade(1, window.depth))
        };
        let value = match mode {
            Mode::Draw => self.shade(0, window.depth),
            Mode::Value(value) => value & black,
            Mode::Erase => self.shade(1, window.depth),
            // By the foreground: nothing, where that is white [measured:
            // case:depthcopy#white on black].
            Mode::Invert => was ^ self.shade(0, window.depth),
            Mode::Fill => if pattern { dark } else { light },
            // At two bits a pixel its text's is a light gray with no dots,
            // as `WinDrawChars` underlines [measured:
            // case:corpus/chessgeniuskeys#p3].
            Mode::Dots { text, .. } if window.depth == 2 && (text.0..text.1).contains(&x) => was | 1,
            Mode::Dots { from, text } => {
                if (x - from.0 + y - from.1) % 2 == 0 {
                    dark
                } else if (text.0..text.1).contains(&x) {
                    was
                } else {
                    light
                }
            }
            Mode::Gray { from } => {
                if (x - from.0 + y - from.1) % 2 == 0 { dark } else { light }
            }
            Mode::GrayLine { slope } => {
                let even = match slope {
                    Slope::Row => across % 2 == 0,
                    Slope::Column => (across + down).rem_euclid(2) == 0,
                    Slope::Other => (across + down) % 2 == 0,
                };
                if even { dark } else { light }
            }
        };
        self.set_pixel(window, x, y, value)
    }

    fn plot_all(&mut self, pixels: impl IntoIterator<Item = (i32, i32)>, mode: Mode) -> Answer {
        let window = self.drawn_in()?;
        for (x, y) in pixels {
            self.plot_in(&window, window.clip, x, y, mode)?;
        }
        Ok(())
    }

    pub(super) fn coord(&self, offset: u32) -> Result<i32, Stop> {
        Ok(i32::from(self.arg16(offset)? as i16))
    }

    /// A `RectangleType` from memory: left, top, width, height. A
    /// negative height is the rectangle that far above [measured:
    /// case:draw#rectangles]; a negative width, that far to the left
    /// [measured: case:barheld, a scroll bar's own].
    fn drawn_rectangle(&self, at: u32) -> Result<(i32, i32, i32, i32), Stop> {
        let (mut left, mut top, mut width, mut height) = self.plain_rectangle(at)?;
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

    pub(super) fn plain_rectangle(&self, at: u32) -> Result<(i32, i32, i32, i32), Stop> {
        let field = |index: u32| -> Result<i32, Stop> {
            Ok(i32::from(self.read16(at + index * 2)? as i16))
        };
        Ok((field(0)?, field(1)?, field(2)?, field(3)?))
    }

    pub(super) fn write_rectangle(&mut self, at: u32, fields: [i32; 4]) -> Answer {
        for (index, value) in fields.into_iter().enumerate() {
            self.write16(at + index as u32 * 2, value as u16)?;
        }
        Ok(())
    }

    /// `WinEraseWindow`: the draw window white, within its clip; not its
    /// frame [measured: case:copy#erased].
    pub(super) fn win_erase_window(&mut self) -> Answer {
        let window = self.drawn_in()?;
        let pixels: Vec<_> = (0..window.height)
            .flat_map(|y| (0..window.width).map(move |x| (x, y)))
            .collect();
        self.plot_all(pixels, Mode::Erase)
    }

    /// The five line traps: `(Coord x1, Coord y1, Coord x2, Coord y2)`.
    fn win_line(&mut self, mode: Mode) -> Answer {
        let ends = [
            self.coord(0)?,
            self.coord(2)?,
            self.coord(4)?,
            self.coord(6)?,
        ];
        let pixels = line(self.drawn_in()?.clip, ends);
        let mode = match mode {
            Mode::GrayLine { .. } => Mode::GrayLine {
                slope: if ends[1] == ends[3] {
                    Slope::Row
                } else if ends[0] == ends[2] {
                    Slope::Column
                } else {
                    Slope::Other
                },
            },
            mode => mode,
        };
        self.plot_all(pixels, mode)
    }

    pub(super) fn win_draw_line(&mut self) -> Answer {
        self.win_line(Mode::Draw)
    }
    /// `WinDrawGrayLine`. One along a row leaves its dots the pattern, for
    /// whatever is filled next [read out: Palm III ROM 3.0 +$4B6C8;
    /// measured: case:depthcopy#over black at one 2, `WinFillLine` after;
    /// case:patternleft].
    pub(super) fn win_draw_gray_line(&mut self) -> Answer {
        if self.coord(2)? == self.coord(6)? {
            self.leave_gray_row();
        }
        self.win_line(Mode::GrayLine { slope: Slope::Other })
    }
    /// The pattern a gray row leaves, a field's underline too.
    pub(super) fn leave_gray_row(&mut self) {
        self.pattern = [0xAA; 8];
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
        self.rectangle_in_draw([left, top, width, height], self.arg16(4)?, mode)
    }

    /// A line drawn in the draw window, between its ends, within its clip.
    pub(super) fn line_in_draw(&mut self, ends: [i32; 4], mode: Mode) -> Answer {
        let pixels = line(self.drawn_in()?.clip, ends);
        self.plot_all(pixels, mode)
    }

    /// How wide the draw window is, as `WinGetWindowExtent` says.
    pub(super) fn draw_width(&self) -> Result<i32, Stop> {
        Ok(self.window(self.draw)?.width)
    }

    /// A rectangle drawn in the draw window, rounded. One of less than no
    /// height or width is the rows above its top or the columns left of it,
    /// as a table whose edited row outgrows it erases the foot of that row
    /// [read out: Palm III ROM 3.0 +$4D94C; measured: case:unrun2#negative,
    /// case:unrun2#six].
    pub(super) fn rectangle_in_draw(
        &mut self,
        [left, top, width, height]: [i32; 4],
        diameter: u16,
        mode: Mode,
    ) -> Answer {
        let bounds = [left + width.min(0), top + height.min(0), width.abs(), height.abs()];
        let once = matches!(mode, Mode::Invert);
        let pixels = filled(bounds, diameter)
            .into_iter()
            .filter_map(|(at, times)| (!once || times % 2 == 1).then_some(at));
        self.plot_all(pixels, mode)
    }

    /// A frame drawn about a rectangle in the draw window; a gray one's
    /// dots counted from the rectangle's corner, and left the pattern for
    /// whatever is filled next [read out: Palm III ROM 3.0 +$4BD90;
    /// measured: case:patternleft].
    pub(super) fn frame_in_draw(
        &mut self,
        frame: u16,
        [l, t, w, h]: [i32; 4],
        mode: Mode,
    ) -> Answer {
        let mode = if matches!(mode, Mode::Gray { .. }) {
            let (across, down) = self.window(self.draw)?.origin;
            let even = (l + across + t + down) % 2 == 0;
            self.pattern = std::array::from_fn(|row| if (row % 2 == 0) == even { 0xAA } else { 0x55 });
            Mode::Gray { from: (l, t) }
        } else {
            mode
        };
        let pixels = framed(frame, l, t, w, h)?;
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
        self.frame_in_draw(self.arg16(0)?, [left, top, width, height], mode)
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

    /// `void WinInvertRectangleFrame(FrameType frame, const RectangleType
    /// *rP)`: each of the frame's pixels once, so that again it leaves
    /// what was there [measured: case:invertframe].
    ///
    /// But where a round corner's blocks overlap: a pixel inverted twice
    /// is as it was.
    pub(super) fn win_invert_rectangle_frame(&mut self) -> Answer {
        let (left, top, width, height) = self.drawn_rectangle(self.arg32(2)?)?;
        let frame = self.arg16(0)?;
        let mut pixels = framed(frame, left, top, width, height)?;
        let (corner, three_d, shadow, wide) = frame_parts(frame);
        if (corner > 0 || !three_d) && wide > 0 {
            let rectangle = [left, top, width, height];
            let mut times = if corner > 0 {
                round_frame(rectangle, i32::from(corner), wide)
            } else {
                square_frame(rectangle, wide)
            };
            if shadow > 0 {
                for (at, more) in frame_shadow(rectangle, shadow) {
                    *times.entry(at).or_insert(0) += more;
                }
            }
            for (at, times) in times {
                if times % 2 == 0 {
                    pixels.remove(&at);
                }
            }
        }
        self.plot_all(pixels, Mode::Invert)
    }

    /// A frame's rectangle: as wide as the frame each side and its shadow
    /// more right and below [measured: case:draw#frames,
    /// case:copy#window]; a 3D frame's too [measured: case:oddargs#3D 1].
    pub(super) fn frames_rectangle(frame: u16, [left, top, width, height]: [i32; 4]) -> [i32; 4] {
        let (_, _, shadow, wide) = frame_parts(frame);
        [
            left - wide,
            top - wide,
            width + 2 * wide + shadow,
            height + 2 * wide + shadow,
        ]
    }

    /// `void WinGetFramesRectangle(FrameType frame, RectangleType *rP,
    /// RectangleType *obscuredRectP)`.
    pub(super) fn win_get_frames_rectangle(&mut self) -> Answer {
        let (left, top, width, height) = self.plain_rectangle(self.arg32(2)?)?;
        let framed = Self::frames_rectangle(self.arg16(0)?, [left, top, width, height]);
        self.write_rectangle(self.arg32(6)?, framed)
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
    /// window [measured: case:draw#clip, case:copy#window].
    pub(super) fn win_set_clip(&mut self) -> Answer {
        let (left, top, width, height) = self.drawn_rectangle(self.arg32(0)?)?;
        self.clip_to([left, top, width, height])
    }

    /// The draw window's clip made a rectangle, within the window.
    pub(super) fn clip_to(&mut self, [left, top, width, height]: [i32; 4]) -> Answer {
        let window = self.drawn_in()?;
        // One wholly past it, its last column or row [read out: Palm III
        // ROM 3.0 +$4ADB8; measured: case:wincalls2].
        let whole = Bounds { left: 0, top: 0, right: window.width, bottom: window.height };
        let [left, top, width, height] = cut_to(whole, [left, top, width, height]);
        let clip = Bounds { left, top, right: left + width, bottom: top + height };
        self.set_clip(window.handle, clip)
    }

    /// `void WinInitializeWindow(WinHandle winHandle)`: the window's
    /// display the screen's, and its clip the whole window again [read
    /// out: Palm III ROM 3.0 +$4A832; measured: case:traps39, a form's
    /// window, its first ten bytes as they were]. One off the screen is
    /// drawn on the display from then, where its bounds are [measured:
    /// case:depthcopy#initialized].
    pub(super) fn win_initialize_window(&mut self) -> Answer {
        let window = self.window(self.arg32(0)?)?;
        let (bits, depth) = (self.screen, self.depth);
        for kept in &mut self.windows {
            if kept.handle == window.handle {
                (kept.bits, kept.depth, kept.size) = (bits, depth, (SCREEN, SCREEN));
                kept.row_bytes = ROW_BYTES * depth;
            }
        }
        self.write16(window.handle, SCREEN as u16)?;
        self.write16(window.handle + 2, SCREEN as u16)?;
        self.write32(window.handle + 4, self.screen)?;
        self.set_clip(window.handle, window.extent())
    }

    /// `void WinResetClip(void)`: the whole window again.
    pub(super) fn win_reset_clip(&mut self) -> Answer {
        let window = self.drawn_in()?;
        self.set_clip(window.handle, window.extent())
    }

    /// `void WinGetClip(RectangleType *rP)` [measured: case:draw#clip].
    pub(super) fn win_get_clip(&mut self) -> Answer {
        let clip = self.drawn_in()?.clip;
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

    /// `void WinClipRectangle(RectangleType *rP)`: the rectangle made what
    /// of it is inside the draw window's clip, in the window's coordinates
    /// [measured: case:expensenew, Expense's rows drawn by its own
    /// routine]. One wholly outside it, or touching it from outside: across,
    /// cut at the clip's left, then at its right, a size cut below nothing
    /// none, and its left at most the clip's last column; down, cut at the
    /// clip's top, its top at most the clip's last row, then cut at its
    /// bottom, so one below the clip is its last row, one high, and of no
    /// width [measured:
    /// case:clipoutside, each side, the corners and the edges]. A size of
    /// nothing kept, and a negative one where nothing is cut [measured:
    /// case:clipoutside, a width of -5]; a negative one cut at the left or
    /// the top, none [read out: Palm III ROM 3.0 +$4AEA0; measured:
    /// case:smalledges#-5 50 -50 10].
    pub(super) fn win_clip_rectangle(&mut self) -> Answer {
        let clip = self.drawn_in()?.clip;
        let at = self.arg32(0)?;
        let cut = cut_to(clip, self.rect_at(at)?);
        self.write_rectangle(at, cut)
    }

    /// `void WinGetWindowBounds(RectangleType *rP)`: the draw window's,
    /// on the display [measured: case:copy#window].
    pub(super) fn win_get_window_bounds(&mut self) -> Answer {
        let window = self.drawn_in()?;
        let (x, y) = window.origin;
        let at = self.arg32(0)?;
        self.write_rectangle(at, [x, y, window.width, window.height])
    }

    /// `void WinSetWindowBounds(WinHandle winHandle, const RectangleType
    /// *rP)`: a window's bounds on the display others, nothing drawn and its
    /// clip as it was; of one showing, the device's error [read out: Palm
    /// III ROM 3.0 +$4AC4E; measured: case:latemenu#moved]. One off the
    /// screen alike, its corner then where in its bits it is drawn
    /// [measured: case:depthcopy#bounds set].
    pub(super) fn win_set_window_bounds(&mut self) -> Answer {
        let handle = self.arg32(0)?;
        let (left, top, width, height) = self.plain_rectangle(self.arg32(4)?)?;
        self.window(handle)?;
        if self.read16(handle + 8)? & 0x0400 != 0 {
            return fault("WinSetWindowBounds of a window showing: the device's error");
        }
        for window in &mut self.windows {
            if window.handle == handle {
                (window.origin, window.width, window.height) = ((left, top), width, height);
            }
        }
        self.write_rectangle(handle + 10, [left, top, width, height])
    }

    /// `WinGetDisplayExtent(Coord *x, Coord *y)`: the display's.
    pub(super) fn win_get_display_extent(&mut self) -> Answer {
        let (x, y) = (self.arg32(0)?, self.arg32(4)?);
        self.write16(x, SCREEN as u16)?;
        self.write16(y, SCREEN as u16)
    }

    /// `WinGetWindowExtent(Coord *x, Coord *y)`: the draw window's.
    pub(super) fn win_get_window_extent(&mut self) -> Answer {
        let window = self.drawn_in()?;
        let (x, y) = (self.arg32(0)?, self.arg32(4)?);
        self.write16(x, window.width as u16)?;
        self.write16(y, window.height as u16)
    }

    /// `WinWindowToDisplayPt` and `WinDisplayToWindowPt`, `(Coord *x,
    /// Coord *y)`: by the draw window's corner [measured: case:copy#window].
    pub(super) fn win_point(&mut self, to_display: bool) -> Answer {
        let (x, y) = self.drawn_in()?.origin;
        let sign = if to_display { 1 } else { -1 };
        for (at, by) in [(self.arg32(0)?, x), (self.arg32(4)?, y)] {
            let was = i32::from(self.read16(at)? as i16);
            self.write16(at, (was + sign * by) as u16)?;
        }
        Ok(())
    }

    /// `WinHandle WinCreateWindow(const RectangleType *bounds, FrameType
    /// frame, Boolean modal, Boolean focusable, UInt16 *error)`: a window
    /// on the screen, not drawn [measured: case:copy#made].
    pub(super) fn win_create_window(&mut self) -> Answer {
        let (left, top, width, height) = self.plain_rectangle(self.arg32(0)?)?;
        let frame = self.arg16(4)?;
        let flags = (if self.byte(self.cpu.registers.sp() + 6)? & 1 != 0 {
            MODAL
        } else {
            0
        }) | (if self.byte(self.cpu.registers.sp() + 8)? & 1 != 0 {
            FOCUSABLE
        } else {
            0
        });
        let error = self.arg32(10)?;
        let handle = self.window_chunk()?;
        let window = Window {
            handle,
            bits: self.screen,
            row_bytes: ROW_BYTES * self.depth,
            origin: (left, top),
            width,
            height,
            clip: Bounds {
                left: 0,
                top: 0,
                right: width,
                bottom: height,
            },
            frame,
            offscreen: false,
            size: (SCREEN, SCREEN),
            depth: self.depth,
        };
        self.make_window(window, flags, (left, top))?;
        if error != 0 {
            self.write16(error, 0)?;
        }
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    /// A window off the screen of a size, white, at the display's depth
    /// [measured: case:gray#copies]. Its rows are a whole number of words.
    /// The structure, its bitmap after it, and the bits are chunks of the
    /// dynamic heap by handle, locked [read out: Palm III ROM 3.0 +$4A616;
    /// measured: case:heapcalls#WinCreateOffscreenWindow]; none where
    /// there is no room for them [read out: +$4A64C].
    fn offscreen(&mut self, width: i32, height: i32) -> Result<Option<Window>, Stop> {
        let row_bytes = (width * self.depth + 15) / 16 * 2;
        let Some(structure) = self.new_handle(DYNAMIC, WINDOW + BITMAP)? else {
            return Ok(None);
        };
        let size = u32::from((row_bytes * height) as u16);
        let Some(held) = self.new_handle(DYNAMIC, size)? else {
            self.free_handle(structure)?;
            return Ok(None);
        };
        let handle = self.lock_handle(structure)?;
        self.write(handle, &[0; (WINDOW + BITMAP) as usize])?;
        let bits = self.lock_handle(held)?;
        let bitmap = handle + WINDOW;
        self.write32(handle + WINDOW_BITMAP, bitmap)?;
        self.write32(bitmap, bits)?;
        for (at, value) in [(4, width), (6, height), (8, row_bytes), (10, self.depth << 8)] {
            self.write16(bitmap + at, value as u16)?;
        }
        let window = Window {
            handle,
            bits,
            row_bytes,
            origin: (0, 0),
            width,
            height,
            clip: Bounds {
                left: 0,
                top: 0,
                right: width,
                bottom: height,
            },
            frame: 0,
            offscreen: true,
            size: (width, height),
            depth: self.depth,
        };
        self.make_window(window, OFFSCREEN, (0, 0))?;
        Ok(Some(window))
    }

    /// `WinHandle WinCreateOffscreenWindow(Coord width, Coord height,
    /// WindowFormatType format, UInt16 *error)` [measured:
    /// case:copy#offscreen].
    pub(super) fn win_create_offscreen_window(&mut self) -> Answer {
        let window = self.offscreen(self.coord(0)?, self.coord(2)?)?;
        let error = self.arg32(6)?;
        if error != 0 {
            self.write16(error, 0)?;
        }
        self.cpu.registers.a[0] = window.map_or(0, |window| window.handle);
        Ok(())
    }

    /// `void WinDeleteWindow(WinHandle winHandle, Boolean eraseIt)`: gone,
    /// and erased with its frame if asked; the draw window the display's
    /// if it was the draw window [measured: case:copy#deleted].
    pub(super) fn win_delete_window(&mut self) -> Answer {
        let window = self.window(self.arg32(0)?)?;
        let erase = self.byte(self.cpu.registers.sp() + 4)? != 0;
        self.delete_window(window, erase)
    }

    fn delete_window(&mut self, window: Window, erase: bool) -> Answer {
        self.saved.remove(&window.handle);
        if erase && !window.offscreen {
            let display = self.window(self.display)?;
            let [left, top, width, height] = Self::frames_rectangle(
                window.frame,
                [
                    window.origin.0,
                    window.origin.1,
                    window.width,
                    window.height,
                ],
            );
            for y in top..top + height {
                for x in left..left + width {
                    self.plot_in(&display, WHOLE, x, y, Mode::Erase)?;
                }
            }
        }
        self.unlink_window(window.handle)?;
        if self.draw == window.handle {
            self.draw = self.display;
        }
        // Its bits and then its structure, where they are chunks of their
        // own [read out: Palm III ROM 3.0 +$4A7BC, +$4A7EC].
        if window.offscreen {
            self.free(window.bits, "a window's bits")?;
        }
        // A form's own chunk goes with the form.
        if self.forms.open.iter().any(|&(form, _)| form == window.handle) {
            return Ok(());
        }
        self.free(window.handle, "a window")
    }

    /// `WinHandle WinSetDrawWindow(WinHandle winHandle)`: the one before.
    /// `void WinSetColors(const RGBColorType *newForeColorP, RGBColorType
    /// *oldForeColorP, const RGBColorType *newBackColorP, RGBColorType
    /// *oldBackColorP)`, a trap of Palm OS 3.5 that the 3.0 ROM's table
    /// already answers, as Chess Genius and Backgammon call it: each old
    /// colour given, the one kept, black and white first; each new one
    /// given, kept [measured: case:traps35]; what is then drawn in them,
    /// `shade`.
    pub(super) fn win_set_colors(&mut self) -> Answer {
        for (index, at) in [0, 8].into_iter().enumerate() {
            let (new, old) = (self.arg32(at)?, self.arg32(at + 4)?);
            if old != 0 {
                self.write32(old, self.colors[index])?;
            }
            if new != 0 {
                self.colors[index] = self.read32(new)?;
            }
        }
        Ok(())
    }

    /// A pixel's value for the foreground (0) or the background (1)
    /// `WinSetColors` keeps, at a depth: the display's gray nearest it by
    /// its red, green and blue, white, light gray, dark gray and black at
    /// two bits and white and black at one, its index not looked at
    /// [measured: case:wincolors, grays, red and indexes]. Colours as far
    /// from two grays: not measured, the lighter here.
    fn shade(&self, which: usize, depth: i32) -> u8 {
        let [_, red, green, blue] = self.colors[which].to_be_bytes();
        let levels: &[i32] = if depth == 2 { &[0xFF, 0xAA, 0x55, 0] } else { &[0xFF, 0] };
        let distance = |level: i32| [red, green, blue].iter().map(|&c| (i32::from(c) - level).pow(2)).sum::<i32>();
        let nearest = (0..levels.len()).min_by_key(|&code| distance(levels[code])).unwrap_or(0);
        u8::try_from(nearest).unwrap_or(0)
    }

    /// `WinHandle WinGetFirstWindow(void)`: the latest window made that is
    /// not deleted, a form's, one off the screen, one made, or one a form
    /// saves what is behind it in; the display with none [measured:
    /// case:launch, case:winfirst].
    pub(super) fn win_get_first_window(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.windows.last().map_or(self.display, |window| window.handle);
        Ok(())
    }

    /// The windows there are, the first, made last, before the others.
    pub(super) fn windows_from_front(&self) -> Vec<u32> {
        self.windows.iter().rev().map(|window| window.handle).collect()
    }

    pub(super) fn win_set_draw_window(&mut self) -> Answer {
        let window = self.window(self.arg32(0)?)?;
        self.cpu.registers.a[0] = self.draw;
        self.draw = window.handle;
        Ok(())
    }

    /// `WinHandle WinGetDrawWindow(void)`.
    pub(super) fn win_get_draw_window(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.draw;
        Ok(())
    }

    /// `void WinDrawWindowFrame(void)`: the draw window's frame, about it
    /// on the display, outside its own clip and under the display's [read
    /// out: Palm III ROM 3.0 +$4AB00; measured: case:copy#framed].
    pub(super) fn win_draw_window_frame(&mut self) -> Answer {
        let window = self.drawn_in()?;
        let display = self.window(self.display)?;
        let pixels = framed(
            window.frame,
            window.origin.0,
            window.origin.1,
            window.width,
            window.height,
        )?;
        for (x, y) in pixels {
            self.plot_in(&display, display.clip, x, y, Mode::Draw)?;
        }
        Ok(())
    }

    /// `void WinGetWindowFrameRect(WinHandle winHandle, RectangleType *r)`
    /// [measured: case:copy#window].
    pub(super) fn win_get_window_frame_rect(&mut self) -> Answer {
        let window = self.window(self.arg32(0)?)?;
        let (x, y) = window.origin;
        let framed = Self::frames_rectangle(window.frame, [x, y, window.width, window.height]);
        self.write_rectangle(self.arg32(4)?, framed)
    }

    /// Copies a rectangle of one window to a point of another: every
    /// source pixel read before any is written, the destination's clip
    /// kept to. Of the source, only what is within its own clip is copied,
    /// each pixel to its place; past it, before it, or outside a clip set
    /// smaller, the destination is left as it was [measured:
    /// case:copyclip].
    fn copy(
        &mut self,
        from: Window,
        to: Window,
        [left, top, width, height]: [i32; 4],
        at: (i32, i32),
        mode: u16,
    ) -> Answer {
        // Between depths, a source's pixel made the destination's first: of
        // one bit, the foreground or the background; of two, black where it
        // is one of the two darker [measured: case:depthcopy].
        let shades = [self.shade(1, to.depth), self.shade(0, to.depth)];
        let converted = |pixel: u8| match (from.depth, to.depth) {
            (1, 2) => shades[usize::from(pixel)],
            (2, 1) => pixel >> 1,
            _ => pixel,
        };
        let within = |clip: &Bounds, x: i32, y: i32| {
            x >= clip.left && x < clip.right && y >= clip.top && y < clip.bottom
        };
        if from.depth == to.depth
            && self.copied_backwards(&from, &to, [left, top, width, height], at, mode)?
        {
            return Ok(());
        }
        let mut source = Vec::new();
        for y in 0..height {
            for x in 0..width {
                let (sx, sy) = (left + x, top + y);
                source.push(if within(&from.clip, sx, sy) { Some(converted(self.pixel(&from, sx, sy)?)) } else { None });
            }
        }
        let clip = to.clip;
        for y in 0..height {
            for x in 0..width {
                let (dx, dy) = (at.0 + x, at.1 + y);
                let Some(pixel) = source[(y * width + x) as usize] else {
                    continue;
                };
                if !within(&clip, dx, dy) {
                    continue;
                }
                let was = self.pixel(&to, dx, dy)?;
                let now = combine(mode, pixel, was, to.black())?;
                self.set_pixel(&to, dx, dy, now)?;
            }
        }
        Ok(())
    }

    /// A copy the ROM makes from its last word to its first, where that is
    /// not the copy asked for; whether it was one. It goes backwards where
    /// the first word written is at or past the first read, and not past
    /// the rows read. Backwards it knows four modes, and in the others
    /// draws nothing; and where the bits are to be shifted, in all but
    /// `winPaint` it does not step past a row's first word, so that each
    /// row up is a word further to the right [read out: Palm III ROM 3.0
    /// +$3A3BE, +$3BB96, +$3B300; measured: case:drawzoo3#14,
    /// case:drawzoo4#9].
    fn copied_backwards(
        &mut self,
        from: &Window,
        to: &Window,
        [left, top, width, height]: [i32; 4],
        at: (i32, i32),
        mode: u16,
    ) -> Result<bool, Stop> {
        if mode == 0 {
            return Ok(false);
        }
        // What both clips leave of it.
        let (dx, dy) = (at.0 - left, at.1 - top);
        let x = left.max(from.clip.left).max(to.clip.left - dx);
        let y = top.max(from.clip.top).max(to.clip.top - dy);
        let right = (left + width).min(from.clip.right).min(to.clip.right - dx);
        let bottom = (top + height).min(from.clip.bottom).min(to.clip.bottom - dy);
        if right <= x || bottom <= y {
            return Ok(false);
        }
        let rows = bottom - y;
        // The word a row starts in, and the bit of it.
        let place = |window: &Window, x: i32, y: i32| {
            let bit = (x + window.origin.0) * window.depth;
            let row = (y + window.origin.1) * window.row_bytes;
            (window.bits as i32 + row + bit.div_euclid(16) * 2, bit.rem_euclid(16))
        };
        let (read, read_bit) = place(from, x, y);
        let (written, bit) = place(to, x + dx, y + dy);
        if written < read || read + rows * from.row_bytes < written {
            return Ok(false);
        }
        if !matches!(mode, 2..=4) {
            return Ok(true);
        }
        if read_bit == bit {
            return Ok(false);
        }
        let end = bit + (right - x) * to.depth;
        let last = (end - 1) / 16;
        // Of the two words a word is made of, the later one's shift.
        let (shift, ahead) = match 16 + bit - read_bit {
            shift @ 17.. => (shift - 16, 0),
            shift => (shift, 2),
        };
        let mut into = written + (rows - 1) * to.row_bytes + last * 2;
        for row in (0..rows).rev() {
            let mut out_of = read + row * from.row_bytes + last * 2 + ahead;
            let mut later = u32::from(self.read16(out_of as u32)?);
            for word in (0..=last).rev() {
                out_of -= 2;
                let earlier = u32::from(self.read16(out_of as u32)?);
                let mut bits = (later >> shift | earlier << (16 - shift)) as u16;
                later = earlier;
                if word == 0 {
                    bits &= 0xFFFF >> bit;
                }
                if word == last {
                    bits &= 0xFFFF << (last * 16 + 16 - end);
                }
                let place = (into - (last - word) * 2) as u32;
                let was = self.read16(place)?;
                let now = match mode {
                    2 => was & !bits,
                    3 => was ^ bits,
                    _ => was | bits,
                };
                self.write16(place, now)?;
            }
            into -= to.row_bytes - 2;
        }
        Ok(true)
    }

    /// What `WinCopyRectangle` copies, for what it costs: the rectangle
    /// within the source's clip and, where it lands, the destination's:
    /// its width, height, the column it lands at, the column it is taken
    /// from, and whether the source is off the screen. None where nothing
    /// is copied.
    pub(super) fn copied(&self) -> Result<Option<Copied>, Stop> {
        let (from, to) = (self.window(self.arg32(0)?)?, self.window(self.arg32(4)?)?);
        let (left, top, width, height) = self.plain_rectangle(self.arg32(8)?)?;
        let (at_x, at_y) = (self.coord(12)?, self.coord(14)?);
        let (kept_left, kept_top) = (left.max(from.clip.left), top.max(from.clip.top));
        let kept_right = (left + width).min(from.clip.right);
        let kept_bottom = (top + height).min(from.clip.bottom);
        let (lands_x, lands_y) = (at_x + kept_left - left, at_y + kept_top - top);
        let (into_left, into_top) = (lands_x.max(to.clip.left), lands_y.max(to.clip.top));
        let into_right = (lands_x + kept_right - kept_left).min(to.clip.right);
        let into_bottom = (lands_y + kept_bottom - kept_top).min(to.clip.bottom);
        if into_right <= into_left || into_bottom <= into_top {
            return Ok(None);
        }
        Ok(Some(Copied {
            width: into_right - into_left,
            height: into_bottom - into_top,
            to: into_left,
            from: kept_left + into_left - lands_x,
            offscreen: from.offscreen,
        }))
    }

    /// The draw window's clip.
    pub(super) fn drawing_clip(&self) -> Result<Bounds, Stop> {
        Ok(self.window(0)?.clip)
    }

    /// What a line between two points of the draw window shows there: how
    /// many columns and rows of it its clip leaves, how many words of the
    /// window's bits they span, and whether any of it is left out.
    pub(super) fn line_shown(&self, from: (i32, i32), to: (i32, i32)) -> Result<(i32, i32, i32, bool), Stop> {
        let window = self.window(0)?;
        let clip = window.clip;
        let within = |a: i32, b: i32, low: i32, high: i32| (a.min(b).max(low), a.max(b).min(high));
        let (left, right) = within(from.0, to.0, clip.left.max(0), clip.right.min(window.width) - 1);
        let (top, bottom) = within(from.1, to.1, clip.top.max(0), clip.bottom.min(window.height) - 1);
        let (columns, rows) = ((right - left + 1).max(0), (bottom - top + 1).max(0));
        let (at, depth) = (window.origin.0, window.depth);
        let words = ((at + right + 1) * depth - 1).div_euclid(16) - ((at + left) * depth).div_euclid(16) + 1;
        let whole = columns > (from.0 - to.0).abs() && rows > (from.1 - to.1).abs();
        Ok((columns, rows, words, !whole))
    }

    /// Whether the draw window is off the screen, for what drawing costs.
    pub(super) fn drawing_offscreen(&self) -> Result<bool, Stop> {
        Ok(self.window(0)?.offscreen)
    }

    /// Whether `WinCopyRectangle`'s rectangle reaches past what it copies.
    pub(super) fn copy_clipped(&self) -> Result<bool, Stop> {
        let (_, _, width, height) = self.plain_rectangle(self.arg32(8)?)?;
        Ok(self
            .copied()?
            .is_none_or(|copied| copied.width != width || copied.height != height))
    }

    /// `void WinCopyRectangle(WinHandle srcWin, WinHandle dstWin, const
    /// RectangleType *srcRect, Coord destX, Coord destY, WinDrawOperation
    /// mode)`: a nil window is the draw window [measured: case:copy#copies].
    pub(super) fn win_copy_rectangle(&mut self) -> Answer {
        let (from, to) = (self.window(self.arg32(0)?)?, self.window(self.arg32(4)?)?);
        let (left, top, width, height) = self.plain_rectangle(self.arg32(8)?)?;
        let at = (self.coord(12)?, self.coord(14)?);
        // An enum is a byte, in the high half of its word.
        let mode = u16::from(self.byte(self.cpu.registers.sp() + 16)?);
        self.whole_or_fatal(&from, &to, [left, top, width, height], at)?;
        let from = self.expanded(from)?;
        self.copy(from, to, [left, top, width, height], at, mode)
    }

    /// `void WinScrollRectangle(const RectangleType *rP, WinDirectionType
    /// direction, Coord distance, RectangleType *vacatedP)`: what is in
    /// the rectangle moved within it, and what it leaves as it was; the
    /// vacated rectangle as deep as the distance, even past the rectangle
    /// [measured: case:copy#scroll].
    pub(super) fn win_scroll_rectangle(&mut self) -> Answer {
        let (left, top, width, height) = self.plain_rectangle(self.arg32(0)?)?;
        let direction = self.byte(self.cpu.registers.sp() + 4)?;
        let distance = self.coord(6)?;
        let vacated = self.scroll_bits([left, top, width, height], direction, distance)?;
        self.write_rectangle(self.arg32(8)?, vacated)
    }

    /// The draw window's bits in a rectangle moved within it, up, down,
    /// left or right; the part left, answered.
    pub(super) fn scroll_bits(
        &mut self,
        [left, top, width, height]: [i32; 4],
        direction: u8,
        distance: i32,
    ) -> Result<[i32; 4], Stop> {
        let (dx, dy, vacated) = match direction {
            0 => (
                0,
                -distance,
                [left, top + height - distance, width, distance],
            ),
            1 => (0, distance, [left, top, width, distance]),
            2 => (
                -distance,
                0,
                [left + width - distance, top, distance, height],
            ),
            3 => (distance, 0, [left, top, distance, height]),
            way => return fault(format!("WinScrollRectangle {way}: no such way")),
        };
        let window = self.drawn_in()?;
        let (w, h) = (width - dx.abs(), height - dy.abs());
        if w > 0 && h > 0 {
            let from = [left + (-dx).max(0), top + (-dy).max(0), w, h];
            let at = (left + dx.max(0), top + dy.max(0));
            self.copy(window, window, from, at, 0)?;
        }
        Ok(vacated)
    }

    /// The draw window's bits in a rectangle moved to a point within it,
    /// as `WinScrollRectangle` moves them.
    pub(super) fn move_bits(&mut self, from: [i32; 4], to: (i32, i32)) -> Answer {
        let window = self.drawn_in()?;
        self.copy(window, window, from, to, 0)
    }

    /// The display's bits in a rectangle, kept in a window off the screen,
    /// and the processor's time the device spends compressing them, a line
    /// at a time, charged (`save_cost`).
    pub(super) fn save_bits(&mut self, bounds: [i32; 4]) -> Result<u32, Stop> {
        match self.saved_bits(self.display, bounds)? {
            0 => fault("the bits behind something kept with no room for them: not measured"),
            saved => Ok(saved),
        }
    }

    /// `save_bits`, or nil with no room. Bits it compresses are left as
    /// they compress, in a chunk no bigger than they are [read out: Palm
    /// III ROM 3.0 +$4AA44; measured: case:heapcalls#WinSaveBits].
    pub(super) fn saved_bits(
        &mut self,
        window: u32,
        [left, top, width, height]: [i32; 4],
    ) -> Result<u32, Stop> {
        const OF_PROBES: f64 = 2_000.0;
        let Some(saved) = self.offscreen(width, height)? else {
            return Ok(0);
        };
        // A chunk so big is looked for past the heap's small ones (PalmJongg's
        // 27,000 clocks for 2,600, traced); the few of the probes the save
        // was measured in are in what it is charged.
        self.cpu.cycles += (self.heap_walk() - OF_PROBES).max(0.0) as u64;
        let from = self.window(window)?;
        self.write16(saved.bits, 0)?;
        self.copy(from, saved, [left, top, width, height], (0, 0), 0)?;
        let (clocks, compressed, packed) = self.save_cost(&saved, &from, (left, top))?;
        self.cpu.cycles += clocks as u64;
        self.saved.insert(saved.handle, compressed);
        if compressed.is_some() {
            self.write(saved.bits, &packed)?;
            self.resize_chunk(saved.bits, packed.len() as u32)?;
            self.write16(saved.handle + WINDOW + 12, COMPRESSED)?;
        }
        Ok(saved.handle)
    }

    /// Saved bits back on the display at a point, and their window gone,
    /// the processor's time charged (`restore_cost`).
    pub(super) fn restore_bits(&mut self, handle: u32, at: (i32, i32)) -> Answer {
        self.restore_bits_in(self.display, handle, at)
    }

    /// The same, in a window, where its clip lets them.
    fn restore_bits_in(&mut self, window: u32, handle: u32, at: (i32, i32)) -> Answer {
        let saved = self.window(handle)?;
        let to = self.window(window)?;
        self.whole_or_fatal(&saved, &to, [0, 0, saved.width, saved.height], at)?;
        let whole = self.expanded(saved)?;
        let compressed = self.saved.remove(&handle).flatten();
        let clocks = self.restore_cost(&saved, compressed, at, to.height)?;
        self.cpu.cycles += clocks as u64;
        self.copy(whole, to, [0, 0, saved.width, saved.height], at, 0)?;
        self.delete_window(saved, false)
    }

    /// Bits kept compressed are copied from their first row and column
    /// only: where what both clips leave begins past either, the ROM stops
    /// with an alert [read out: Palm III ROM 3.0 +$39ADC; measured:
    /// case:savedcut].
    fn whole_or_fatal(
        &self,
        from: &Window,
        to: &Window,
        [left, top, width, height]: [i32; 4],
        at: (i32, i32),
    ) -> Answer {
        if !matches!(self.saved.get(&from.handle), Some(Some(_))) {
            return Ok(());
        }
        let (dx, dy) = (at.0 - left, at.1 - top);
        let x = left.max(from.clip.left).max(to.clip.left - dx);
        let y = top.max(from.clip.top).max(to.clip.top - dy);
        let right = (left + width).min(from.clip.right).min(to.clip.right - dx);
        let bottom = (top + height).min(from.clip.bottom).min(to.clip.bottom - dy);
        if x < right && y < bottom && (x, y) != (0, 0) {
            return fatal("ScrDriverNew.c", 499, "Invalid Params");
        }
        Ok(())
    }

    /// A window as it is to copy from: one whose bits are kept compressed,
    /// with them whole, in room kept for it.
    fn expanded(&mut self, window: Window) -> Result<Window, Stop> {
        let Some(Some((lines, _))) = self.saved.get(&window.handle).copied() else {
            return Ok(window);
        };
        let row_bytes = usize::try_from(window.row_bytes).unwrap_or(0);
        let mut whole = vec![0u8; row_bytes * usize::try_from(window.height).unwrap_or(0)];
        let mut at = window.bits + 2;
        for line in 0..usize::try_from(lines).unwrap_or(0) {
            for group in (0..row_bytes).step_by(8) {
                let which = self.byte(at)?;
                at += 1;
                for index in group..(group + 8).min(row_bytes) {
                    let to = line * row_bytes + index;
                    if which & (0x80 >> (index - group)) != 0 {
                        whole[to] = self.byte(at)?;
                        at += 1;
                    } else if line > 0 {
                        whole[to] = whole[to - row_bytes];
                    }
                }
            }
        }
        if self.expansion.1 < whole.len() as u32 {
            self.expansion = (self.chunk(whole.len() as u32)?, whole.len() as u32);
        }
        let bits = self.expansion.0;
        self.write(bits, &whole)?;
        Ok(Window { bits, ..window })
    }

    /// How the device compresses the display's bits saved from a point into
    /// a window of a width, its lines of `row_bytes`: how many lines it
    /// compresses, the bytes of those past the first that differ from the
    /// line above, and what it writes, if it does not give up. That is its
    /// size, and for each line a byte of flags for each eight of its bytes
    /// and those that differ from the line above, the first line's all
    /// [read out: Palm III ROM 3.0 +$F50; measured: case:savedbits#bits].
    /// After each line it gives up where that is as long as the lines but
    /// two are [read out: +$3A9F2]: 160 lines by 160 of every byte
    /// differing compressed 138 times, by 80 132, by 40 136, by 16 105, and
    /// 160 by 80 68 times and by 20 16 [measured: case:trapcost18].
    ///
    /// Bits past the width are those of two lines' buffers in turn, on the
    /// device's stack, whatever was there; most often one byte differs
    /// between them [measured: case:heapcalls#WinSaveBits;
    /// case:trapcost18, traced], and here the last bit always does.
    fn compression(&self, from: &Window, (left, top): (i32, i32), width: i32, row_bytes: i32, lines: i32) -> Result<(i32, i32, Option<Vec<u8>>), Stop> {
        let per_byte = 8 / from.depth;
        let mut above = vec![0u8; usize::try_from(row_bytes).unwrap_or(0)];
        let mut differing = 0i32;
        let mut packed = vec![0u8; 2];
        for y in 0..lines {
            let mut which = 0;
            for (index, before) in above.iter_mut().enumerate() {
                let mut byte = 0u8;
                for pixel in 0..per_byte {
                    let x = index as i32 * per_byte + pixel;
                    let value = if x < width { self.pixel(from, left + x, top + y)? } else { 0 };
                    byte = byte << from.depth | value;
                }
                if index as i32 == row_bytes - 1 && width * from.depth % 16 != 0 {
                    byte |= (y % 2) as u8;
                }
                if index % 8 == 0 {
                    which = packed.len();
                    packed.push(0);
                }
                if y == 0 || byte != *before {
                    packed[which] |= 0x80 >> (index % 8);
                    packed.push(byte);
                    differing += i32::from(y > 0);
                }
                *before = byte;
            }
            if packed.len() as i32 >= (lines - 2) * row_bytes {
                return Ok((y + 1, differing, None));
            }
        }
        let size = packed.len() as u16;
        packed[..2].copy_from_slice(&size.to_be_bytes());
        Ok((lines, differing, Some(packed)))
    }

    /// What saving bits from a point of a window costs the device in
    /// clocks, and how many lines it keeps compressed and how many bytes
    /// of those differ, if it keeps them compressed.
    ///
    /// From a point within the display it compresses the lines on the
    /// display, and no more (`ScrCompressScanLine` asked 160 times of 161
    /// lines by 161 at 0,0, 60 of 80 by 80 at 100,100, 30 of 100 by 40 at
    /// 0,130 [measured: case:savebeyond]), a line at a time until it gives
    /// up (`compression`); where it gives up, and from above the display or
    /// left of it, it keeps the bits as they are. Its clocks are read out
    /// (`save_clocks`).
    fn save_cost(&self, saved: &Window, from: &Window, (left, top): (i32, i32)) -> Result<Saving, Stop> {
        let screen = self.window(self.display)?.height;
        let mut save = save_clocks::Save {
            left: left + from.origin.0,
            top: top + from.origin.1,
            width: saved.width,
            height: saved.height,
            row_bytes: saved.row_bytes,
            display_rows: from.row_bytes,
            screen,
            depth: from.depth,
            compressed: 0,
            differing: 0,
            gave_up: true,
        };
        let mut packed = Vec::new();
        // Nor does it compress less than sixteen across [read out: Palm III
        // ROM 3.0 +$39B02; measured: case:savedbits#bitmap, 2 across].
        // What the clip cuts on the left or above is the same to it.
        let width = saved.width.min(from.clip.right - left);
        if left >= from.clip.left && top >= from.clip.top && width >= 16 {
            let lines = ((top + saved.height).min(from.clip.bottom) - top).max(0);
            let (compressed, differing, bytes) = self.compression(from, (left, top), width, saved.row_bytes, lines)?;
            save.compressed = compressed;
            save.differing = differing;
            save.gave_up = bytes.is_none();
            packed = bytes.unwrap_or_default();
        }
        let clocks = save_clocks::save_clocks(&save);
        Ok((clocks, if save.gave_up { None } else { Some((save.compressed, save.differing)) }, packed))
    }

    /// What restoring saved bits to a point of the display costs the
    /// device in clocks, read out (`save_clocks`).
    fn restore_cost(&self, saved: &Window, compressed: Option<(i32, i32)>, at: (i32, i32), screen: i32) -> Result<f64, Stop> {
        let rows = (saved.row_bytes, self.window(self.display)?.row_bytes, screen);
        Ok(save_clocks::restore_clocks(at, (saved.width, saved.height), saved.depth, rows, compressed))
    }

    /// A window's frame drawn about it, on the display, under its clip
    /// [read out: Palm III ROM 3.0 +$4AB00; measured: case:dlgzoo2].
    pub(super) fn draw_frame_of(&mut self, handle: u32) -> Answer {
        let window = self.window(handle)?;
        let display = self.window(self.display)?;
        let pixels = framed(
            window.frame,
            window.origin.0,
            window.origin.1,
            window.width,
            window.height,
        )?;
        for (x, y) in pixels {
            self.plot_in(&display, display.clip, x, y, Mode::Draw)?;
        }
        Ok(())
    }

    /// What the display's clip leaves of a rectangle.
    pub(super) fn cut_to_display(&self, rectangle: [i32; 4]) -> Result<[i32; 4], Stop> {
        Ok(cut_to(self.window(self.display)?.clip, rectangle))
    }

    /// The display's clip all of it.
    pub(super) fn display_clip_whole(&mut self) -> Answer {
        let display = self.window(self.display)?;
        self.set_clip(display.handle, display.extent())
    }

    /// A rectangle of the display erased.
    pub(super) fn erase_on_display(&mut self, [left, top, width, height]: [i32; 4]) -> Answer {
        let display = self.window(self.display)?;
        for y in top..top + height {
            for x in left..left + width {
                self.plot_in(&display, WHOLE, x, y, Mode::Erase)?;
            }
        }
        Ok(())
    }

    /// A window on the display whose structure is already at `handle`, as a
    /// form's is, the start of its `FormType`: its bounds and frame are
    /// the structure's, and are written again with the display's size and
    /// bits.
    pub(super) fn make_form_window(&mut self, handle: u32, flags: u16) -> Answer {
        let (left, top, width, height) = self.plain_rectangle(handle + 10)?;
        let frame = self.read16(handle + 30)?;
        let window = Window {
            handle,
            bits: self.screen,
            row_bytes: ROW_BYTES * self.depth,
            origin: (left, top),
            width,
            height,
            clip: Bounds {
                left: 0,
                top: 0,
                right: width,
                bottom: height,
            },
            frame,
            offscreen: false,
            size: (SCREEN, SCREEN),
            depth: self.depth,
        };
        self.make_window(window, flags, (left, top))
    }

    /// A window's bounds on the display, and its frame's rectangle.
    pub(super) fn window_rectangles(&self, handle: u32) -> Result<([i32; 4], [i32; 4]), Stop> {
        let window = self.window(handle)?;
        let (x, y) = window.origin;
        let bounds = [x, y, window.width, window.height];
        Ok((bounds, Self::frames_rectangle(window.frame, bounds)))
    }

    /// Whether a window is modal, by its `windowFlags`.
    pub(super) fn window_modal(&self, handle: u32) -> Result<bool, Stop> {
        Ok(self.read16(handle + 8)? & MODAL != 0)
    }

    /// The latest window on the display, other than the display, that a
    /// test finds a point in: its bounds given to the test.
    pub(super) fn window_under(
        &self,
        inside: impl Fn([i32; 4]) -> bool,
    ) -> Result<Option<u32>, Stop> {
        for window in self.windows.iter().rev() {
            if window.offscreen || window.handle == self.display {
                continue;
            }
            if inside([
                window.origin.0,
                window.origin.1,
                window.width,
                window.height,
            ]) {
                return Ok(Some(window.handle));
            }
        }
        Ok(None)
    }

    /// The display's bits, one a pixel, twenty bytes a row, the first row
    /// first: what a program run alone has drawn, to be held to the
    /// reference's screen.
    pub fn display_bits(&self) -> Result<Vec<u8>, Stop> {
        (0..ROW_BYTES as u32 * SCREEN as u32).map(|index| self.byte(self.screen + index)).collect()
    }

    /// The screen as the LCD controller shows it: each pixel's code, the
    /// first row first, read from where LSSA says, a line LVPW words long,
    /// two bits a pixel where LPICF's gray bit is set and one where it is
    /// not [documented: the MC68328's manual]. Codes, not shades: how the
    /// gray palette (LGPMR) maps them is not measured. A pan offset (LPOSR)
    /// is not modelled.
    pub fn display_codes(&self) -> Result<Vec<u8>, Stop> {
        let lcd = &self.machine.lcd;
        let gray = lcd[0x20] & 1 != 0;
        let line = u32::from(lcd[0x05]) * 2;
        let start = self.machine.screen_start;
        let mut codes = Vec::with_capacity(160 * 160);
        for y in 0..160 {
            for x in 0..160u32 {
                let code = if gray {
                    self.byte(start + y * line + x / 4)? >> (6 - 2 * (x % 4)) & 3
                } else {
                    self.byte(start + y * line + x / 8)? >> (7 - x % 8) & 1
                };
                codes.push(code);
            }
        }
        Ok(codes)
    }

    /// The records `picture.h` writes of the display, as the host writes
    /// them for a picture asked for later: `drawn` with the CRC-32 of its
    /// bits, how many pixels are black and the box they are in, and, if
    /// asked, each row that has any, never to be committed. A pixel is a
    /// bit of memory, two of them one of the display's in four grays, where the LCD controller's start address says, as the host
    /// takes it: a program that moves the screen itself, as the corpus's
    /// minesweeper does, is pictured where it moved it.
    pub(super) fn picture_records(&self, name: &str, rows: bool) -> Result<String, Stop> {
        if self.trace {
            let into = self.cpu.cycles.saturating_sub(self.cycles_counted);
            eprintln!("picture {name} at {} and {into} clocks", self.events.ticks);
        }
        // As long as the LCD controller has them, LVPW in words: twice as
        // long where the display has four grays.
        let row_bytes = i32::from(self.machine.lcd[5]) * 2;
        let mut bytes = Vec::new();
        for index in 0..(row_bytes * SCREEN) as u32 {
            bytes.push(self.byte(self.machine.screen_start + index)?);
        }
        let mut crc = 0xFFFF_FFFFu32;
        for &byte in &bytes {
            crc ^= u32::from(byte);
            for _ in 0..8 {
                crc = (crc >> 1) ^ (0xEDB8_8320 & (crc & 1).wrapping_neg());
            }
        }
        let (mut count, mut left, mut top, mut right, mut bottom) = (0, 999, 999, -1, -1);
        for (index, &byte) in bytes.iter().enumerate() {
            let y = index as i32 / row_bytes;
            for bit in 0..8 {
                if byte >> (7 - bit) & 1 != 0 {
                    let x = index as i32 % row_bytes * 8 + bit;
                    count += 1;
                    left = left.min(x);
                    right = right.max(x);
                    top = top.min(y);
                    bottom = y;
                }
            }
        }
        let mut result = format!("{:08X} {count}", !crc);
        if count > 0 {
            let _ = write!(result, " {left} {top} {right} {bottom}");
        }
        let mut records = format!("drawn\t{name}\t{result}\n");
        if rows {
            for (y, row) in bytes.chunks(row_bytes.max(1) as usize).enumerate() {
                if row.iter().any(|&byte| byte != 0) {
                    let _ = write!(records, "screen\t{name} {y}\t");
                    for byte in row {
                        let _ = write!(records, "{byte:02X}");
                    }
                    records.push('\n');
                }
            }
        }
        Ok(records)
    }

    /// A chunk for a window on the display's structure, of the dynamic heap
    /// by pointer [read out: Palm III ROM 3.0 +$4A534; measured:
    /// case:heapcalls#WinCreateWindow].
    fn window_chunk(&mut self) -> Result<u32, Stop> {
        let Some(handle) = self.new_chunk(DYNAMIC, WINDOW, None) else {
            // [measured: case:unrun7#full].
            return fatal("WindowNew.c", 478, "Error creating window");
        };
        self.write(handle, &[0; WINDOW as usize])?;
        Ok(handle)
    }

    /// Whether a window is one there is, none for nil.
    pub(super) fn window_exists(&self, handle: u32) -> bool {
        self.windows.iter().any(|window| window.handle == handle)
    }

    /// A window on the display, made: its structure a chunk of its own.
    pub(super) fn new_window(&mut self, bounds: [i32; 4], frame: u16) -> Result<u32, Stop> {
        let handle = self.window_chunk()?;
        self.write_rectangle(handle + 10, bounds)?;
        self.write16(handle + 30, frame)?;
        self.make_form_window(handle, 0)?;
        Ok(handle)
    }

    /// A window's structure moved, as a form's is that grows.
    pub(super) fn window_moved(&mut self, from: u32, to: u32) {
        for window in &mut self.windows {
            if window.handle == from {
                window.handle = to;
            }
        }
        if self.draw == from {
            self.draw = to;
        }
    }

    /// Whether there is a window of that handle on the display.
    pub(super) fn window_shown(&self, handle: u32) -> bool {
        self.windows.iter().any(|window| window.handle == handle && !window.offscreen)
    }

    /// Whether there is a window of that handle.
    pub(super) fn window_there(&self, handle: u32) -> bool {
        self.windows.iter().any(|window| window.handle == handle)
    }

    /// A window gone, not erased.
    pub(super) fn forget_window(&mut self, handle: u32) -> Answer {
        let window = self.window(handle)?;
        self.delete_window(window, false)
    }

    /// `WinHandle WinSaveBits(const RectangleType *source, UInt16 *error)`:
    /// a window off the screen with the draw window's bits in it [read out:
    /// Palm III ROM 3.0 +$4AA18; measured: case:savezoo].
    pub(super) fn win_save_bits(&mut self) -> Answer {
        let (left, top, width, height) = self.plain_rectangle(self.arg32(0)?)?;
        let handle = self.saved_bits(0, [left, top, width, height])?;
        let error = self.arg32(4)?;
        if error != 0 {
            self.write16(error, 0)?;
        }
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    /// `void WinRestoreBits(WinHandle winHandle, Coord destX, Coord
    /// destY)`: them, at a point of the draw window, as its clip lets them,
    /// and the window gone [read out: Palm III ROM 3.0 +$4AAC8; measured:
    /// case:copy#restored, case:corpus/bridgekeys2].
    pub(super) fn win_restore_bits(&mut self) -> Answer {
        let at = (self.coord(4)?, self.coord(6)?);
        self.restore_bits_in(0, self.arg32(0)?, at)
    }

    /// `void WinDrawBitmap(BitmapPtr bitmapP, Coord x, Coord y)`: painted,
    /// white and black, in the draw window's clip. One bit a pixel, its
    /// version 0 or 1, and compressed by rows: each row a byte of flags
    /// for each eight of its bytes, a bit for each that differs from the
    /// row above, and those bytes [measured: case:copy#bitmaps]. At two
    /// bits, one bit's black is black, and two bits' pixels are as they
    /// are [measured: case:gray#bitmaps]; two bits drawn at one, the two
    /// darker are black [measured: case:depthcopy#bitmap].
    pub(super) fn win_draw_bitmap(&mut self) -> Answer {
        let bitmap = self.arg32(0)?;
        let at = (self.coord(4)?, self.coord(6)?);
        self.draw_bitmap(at, &|engine, at| engine.byte(bitmap + at))
    }

    /// A bitmap drawn at a point of the draw window, any byte of it given
    /// by its place. Of a family, the one of the window's depth is drawn,
    /// each telling at +10 how many fours of bytes on the next is: the
    /// last where all are of fewer bits, but the first where one of more
    /// is come to before it [read out: Palm III ROM 3.0 +$4BECA; measured:
    /// case:corpus/loderunnerstate, one bit and two]. Its bits are after
    /// its header, and after the color table one may have, a word of its
    /// entries, four bytes each [read out: Palm III ROM 3.0 +$4BF36]. Of a
    /// depth but one bit or two, and any of it in the clip, the system's
    /// copying traps, a fatal exception [read out: +$3BEE8;
    /// measured: case:corpus/loderunnerserial, one of eight bits].
    pub(super) fn draw_bitmap(
        &mut self,
        (x, y): (i32, i32),
        byte: &dyn Fn(&Self, u32) -> Result<u8, Stop>,
    ) -> Answer {
        let window = self.drawn_in()?;
        let mut from = 0;
        loop {
            // A version 0 bitmap has no depth, nor one after it.
            let depth = i32::from(byte(self, from + 8)?);
            if byte(self, from + 9)? == 0 || depth == window.depth {
                break;
            }
            if depth > window.depth {
                from = 0;
                break;
            }
            let next = u16::from_be_bytes([byte(self, from + 10)?, byte(self, from + 11)?]);
            if next == 0 {
                break;
            }
            from += u32::from(next) * 4;
        }
        let byte = |engine: &Self, at: u32| byte(engine, from + at);
        let mut head = [0; 10];
        for (at, shown) in (0..).zip(&mut head) {
            *shown = byte(self, at)?;
        }
        let word = |at: usize| u16::from_be_bytes([head[at], head[at + 1]]);
        let (width, height) = (i32::from(word(0) as i16), i32::from(word(2) as i16));
        let row_bytes = u32::from(word(4));
        let flags = word(6);
        // A version 0 bitmap has no depth: one bit.
        let depth = if head[9] == 0 { 1 } else { i32::from(head[8]) };
        if !(1..=2).contains(&depth) {
            let clip = window.clip;
            let across = clip.right.min(x + width) - clip.left.max(x);
            let down = clip.bottom.min(y + height) - clip.top.max(y);
            if across > 0 && down > 0 {
                return Err(Stop::Fatal { file: "", line: 0, message: "Fatal Exception" });
            }
            return Ok(());
        }
        let mut at = 16;
        if flags & 0x4000 != 0 {
            let entries = u16::from_be_bytes([byte(self, at)?, byte(self, at + 1)?]);
            at += 2 + 4 * u32::from(entries);
        }
        let mut rows = Vec::new();
        if flags & 0x8000 != 0 {
            at += 2;
            let mut row = vec![0u8; row_bytes as usize];
            for _ in 0..height {
                for group in row.chunks_mut(8) {
                    let which = byte(self, at)?;
                    at += 1;
                    for (index, shown) in group.iter_mut().enumerate() {
                        if which & (0x80 >> index) != 0 {
                            *shown = byte(self, at)?;
                            at += 1;
                        }
                    }
                }
                rows.push(row.clone());
            }
        } else {
            for index in 0..height {
                let from = at + index as u32 * row_bytes;
                let row: Result<Vec<u8>, Stop> = (0..row_bytes).map(|column| byte(self, from + column)).collect();
                rows.push(row?);
            }
        }
        for (row, bytes) in rows.iter().enumerate() {
            for column in 0..width {
                let bit = column * depth;
                let value = bytes
                    .get((bit / 8) as usize)
                    .map_or(0, |byte| byte >> (8 - depth - bit % 8) & ((1 << depth) - 1));
                // A bitmap of one bit at one bit is as it is, whatever the
                // colours; at two its pixels are the foreground and the
                // background [measured: case:wincolors].
                let mode = match (depth, value, window.depth) {
                    (1, _, 1) => Mode::Value(value),
                    (1, 1, _) => Mode::Draw,
                    (1, _, _) => Mode::Erase,
                    (2, _, 1) => Mode::Value(value >> 1),
                    _ => Mode::Value(value),
                };
                self.plot_in(&window, window.clip, x + column, y + row as i32, mode)?;
            }
        }
        Ok(())
    }
}

/// What `ScrDisplayMode` answers for a depth it has not, and for what it
/// does not do at all [measured: case:gray#mode].
const NO_SUCH_MODE: u32 = 0x0502;

impl Engine {
    /// `Err ScrDisplayMode(ScrDisplayModeOperation operation, UInt32
    /// *widthP, UInt32 *heightP, UInt32 *depthP, Boolean *enableColorP)`,
    /// `WinScreenMode` from 3.5: the defaults are 160 by 160 at one bit,
    /// without color; one bit or two may be set, and setting either
    /// leaves the display white, its window and bits where they were;
    /// asking the depths there are, or whether there is color, is not
    /// done [measured: case:gray#mode].
    pub(super) fn scr_display_mode(&mut self) -> Answer {
        let operation = self.byte(self.cpu.registers.sp())?;
        let pointers = [
            self.arg32(2)?,
            self.arg32(6)?,
            self.arg32(10)?,
            self.arg32(14)?,
        ];
        let say = |engine: &mut Self, depth: i32| -> Answer {
            for (at, value) in pointers[..3].iter().zip([SCREEN, SCREEN, depth]) {
                if *at != 0 {
                    engine.write32(*at, value as u32)?;
                }
            }
            if pointers[3] != 0 {
                engine.write(pointers[3], &[0])?;
            }
            Ok(())
        };
        let error = match operation {
            0 => say(self, 1).map(|()| 0)?,
            1 => say(self, self.depth).map(|()| 0)?,
            2 => self.set_depth(1).map(|()| 0)?,
            3 => {
                let depth = if pointers[2] == 0 {
                    self.depth
                } else {
                    self.read32(pointers[2])? as i32
                };
                if matches!(depth, 1 | 2) {
                    self.set_depth(depth)?;
                    0
                } else {
                    NO_SUCH_MODE
                }
            }
            _ => NO_SUCH_MODE,
        };
        self.cpu.registers.d[0] = error;
        Ok(())
    }

    /// The screen set so many bits deep, and the LCD controller told:
    /// LVPW 20 and LLBAR 19 and LPICF's gray bit at two bits, 10 and 9 and
    /// not at one, LGPMR 0x0073, LSSA where it was [measured: case:lcdgray,
    /// two bits then one].
    fn set_depth(&mut self, depth: i32) -> Answer {
        // As deep already, nothing is done [read out: +$3998A; measured:
        // case:corpus/spacetraderkeys2, the program told of the time in
        // Preferences].
        if depth == self.depth {
            return Ok(());
        }
        self.depth = depth;
        let lcd = &mut self.machine.lcd;
        let gray = depth == 2;
        lcd[0x05] = if gray { 20 } else { 10 };
        lcd[0x29] = if gray { 19 } else { 9 };
        lcd[0x20] = lcd[0x20] & !1 | u8::from(gray);
        lcd[0x32] = 0;
        lcd[0x33] = 0x73;
        for window in &mut self.windows {
            if !window.offscreen {
                window.depth = depth;
                window.row_bytes = ROW_BYTES * depth;
            }
        }
        self.write(self.screen, &vec![0; (ROW_BYTES * 2 * SCREEN) as usize])
    }
}

/// What `WinCopyRectangle` copies: its width and height, the column it
/// lands at, the column it is taken from, and whether its source is off the
/// screen.
pub(super) struct Copied {
    pub(super) width: i32,
    pub(super) height: i32,
    pub(super) to: i32,
    pub(super) from: i32,
    pub(super) offscreen: bool,
}
