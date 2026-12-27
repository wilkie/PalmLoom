//! What `WinSaveBits` and `WinRestoreBits` cost in the processor's
//! clocks, read out of the ROM's routines and counted as the 68000 spends
//! them, as `copy_clocks` counts `WinCopyRectangle`'s.
//!
//! `WinSaveBits` makes a window off the screen that keeps its bits
//! compressed, and copies the display's into it with `WinCopyRectangle`
//! [read out: +$4A9EA, +$4AA1A]. `ScrCopyRectangle`, copying into such a
//! window, shifts each line of the display into a buffer of the window's
//! words [read out: +$3A8EE] and compresses it against the line before
//! with `ScrCompressScanLine` [read out: +$F50]; when what it has written
//! would pass the window's bits uncompressed, it gives up and copies them
//! as they are, as any copy [read out: +$3A9F2, +$3B176]. Kept
//! compressed, the window's chunk is shrunk to what was written
//! (`MemPtrResize`, +$4AA44). `WinRestoreBits` copies the window back
//! with `WinCopyRectangle`, which decompresses a line at a time with
//! `ScrDeCompressScanLine` [read out: +$FCE] and shifts each into the
//! display's words, then deletes the window [read out: +$4AACC,
//! +$4AAD4].
//!
//! Each routine's clocks are the sum of its instructions' on its path,
//! held to the reference's instructions call by call: saves and restores
//! of 16, 40, 80 and 160 across, at 0 and at 60, 80 and 160 lines high,
//! of screens blank, black and differing from the line above in a
//! quarter, a half and every byte, sixteen traces [measured:
//! case:trapcost18, traced]. What is not a routine's own path, the
//! windows' making and deleting and the copies' clipping, is the rest
//! of each call taken whole, the same to within 8 clocks in every one.

use super::copy_clocks::{multiply, paint_copy};

// These leave out the 34 clocks of the program's `TRAP` instruction,
// which the processor here counts itself.

/// The rest of a save kept compressed: making its window
/// (`WinCreateOffscreenWindow`, 25,362), `WinCopyRectangle`'s clipping,
/// `ScrCopyRectangle`'s making ready and finishing, and `MemPtrResize`.
const SAVED: u32 = 40_390;

/// The rest of a save that gave up compressing: as `SAVED`, but no chunk
/// shrunk and the copy as it is charged apart (`paint_copy`).
const SAVED_PLAIN: u32 = 32_300;

/// The rest of a restore of bits kept compressed, its window deleted
/// (`WinDeleteWindow`, 12,000).
const RESTORED: u32 = 21_204;

/// The rest of a restore of bits kept as they are, the copy charged
/// apart; its window deleted (11,770).
const RESTORED_PLAIN: u32 = 17_032;

/// `ScrCompressScanLine` of a line of `bytes`, `differing` of them
/// differing from the line before [read out: +$F50]: its entry and
/// return, 230; a byte 128, and 14 more if it differs; 18 more for each
/// eight begun, which take a byte of flags, and 6 for each eight
/// finished; and the flags of the last eight shifted into place.
fn compress(bytes: u32, differing: u32) -> u32 {
    let end = match bytes % 8 {
        0 => 14,
        7 => 34,
        left => 38 + 2 * (7 - left),
    };
    124 + 128 * bytes + 18 * bytes.div_ceil(8) + 6 * (bytes / 8) - 2 + 14 * differing + end + 106
}

/// `ScrDeCompressScanLine` of a line of `bytes`, `differing` of them
/// kept [read out: +$FCE]: 180, a byte 66 and 12 more if kept, 10 for
/// each eight's flags.
fn decompress(bytes: u32, differing: u32) -> u32 {
    100 + 66 * bytes + 10 * bytes.div_ceil(8) - 2 + 12 * differing + 80
}

/// `ScrCopyRectangle`'s own part of a line compressed or decompressed,
/// by the words of the line it writes: a first word, the whole words
/// between at 98 each, and a last; with the line's call of its routine,
/// its trap and dispatch [read out: +$3A8EE to +$3AA40]. A shift within
/// the word costs the same whatever it is (lsl and lsr together, 44).
fn line(words: u32) -> u32 {
    match words {
        0 | 1 => 816,
        2 => 968,
        _ => 974 + 98 * (words - 2),
    }
}

/// The display's 16-bit words a span of it covers.
fn spanned(x: i32, width: i32) -> u32 {
    if width <= 0 {
        return 0;
    }
    u32::try_from((x + width - 1).div_euclid(16) - x.div_euclid(16) + 1).unwrap_or(0)
}

fn count(value: i32) -> u32 {
    u32::try_from(value.max(0)).unwrap_or(0)
}

/// What a save is, for its clocks.
pub(super) struct Save {
    /// Where it is from on the display, and its window's size.
    pub(super) left: i32,
    pub(super) top: i32,
    pub(super) width: i32,
    pub(super) height: i32,
    /// The saved window's bytes a row, and the display's, and the
    /// display's side.
    pub(super) row_bytes: i32,
    pub(super) display_rows: i32,
    pub(super) screen: i32,
    /// The lines compressed, and the bytes of them past the first that
    /// differ from the line before (`compressed_differing`).
    pub(super) compressed: i32,
    pub(super) differing: i32,
    pub(super) gave_up: bool,
}

/// The bytes past the first line that `ScrCompressScanLine` finds
/// differing: those of the pixels that differ, and a byte of each line
/// where the width on the display is not of whole words, which the
/// line's buffers keep as they were (40 across at 0 and at 60, and 30 at
/// 130, one a line: case:trapcost18, case:savebeyond, traced). What the
/// buffers keep is the heap's: 100 across at 0,130 keeps none differing,
/// 60 at 100,100 three, so this is not always so.
pub(super) fn compressed_differing(differing: i32, lines: i32, row_bytes: i32, width: i32) -> i32 {
    let later = (lines - 1).max(0);
    let kept = i32::from(width % 16 != 0);
    (differing + kept * later).min(row_bytes * later)
}

/// A span of the display, from `at` of `size`, as much as the display
/// holds: where it starts, and its size.
fn on_display(at: i32, size: i32, screen: i32) -> (i32, i32) {
    let start = at.max(0);
    (start, ((at + size).min(screen) - start).max(0))
}

/// `WinSaveBits`' clocks.
///
/// From above the display or left of it, it compresses nothing: its
/// rest, 31,096 with the top clipped, 31,074 with the left and 31,190
/// with both (100 by 40 at 0,-1 and 160 by 40 at 0,-1, 100 by 40 at -1,0
/// and -8,0, 165 by 165 at -2,-2), and the copy as any.
pub(super) fn save_clocks(save: &Save) -> f64 {
    let (x, width) = on_display(save.left, save.width, save.screen);
    let (y, lines) = on_display(save.top, save.height, save.screen);
    let rows = (save.display_rows, save.row_bytes);
    let into = (x - save.left, y - save.top);
    if save.left < 0 || save.top < 0 {
        let rest = match (save.left < 0, save.top < 0) {
            (true, true) => 31_156,
            (true, false) => 31_040,
            _ => 31_062,
        };
        return f64::from(rest + paint_copy((x, y), into, (width, lines), rows, true));
    }
    let bytes = count(save.row_bytes);
    let each = line(spanned(0, width)) + compress(bytes, 0);
    let mut clocks = count(save.compressed) * each + 14 * count(save.differing);
    if save.gave_up {
        return f64::from(clocks + SAVED_PLAIN + paint_copy((x, y), into, (width, lines), rows, true));
    }
    // A width not of whole words, 46 more (40 across, at 0 and at 60);
    // past the display's right, 58 (40 by 100 at 130,0; 161 by 161, 60);
    // from a line but the first, the multiply that finds it in
    // `ScrCopyRectangle`'s making ready [read out: +$3A1AA]. Past the
    // display's foot, not measured apart.
    if width % 16 != 0 && save.left + save.width <= save.screen {
        clocks += 46;
    }
    if save.left + save.width > save.screen {
        clocks += 58;
    }
    if y > 0 {
        clocks += 8 + 24 + multiply(y, save.display_rows) + 42 - 10;
    }
    f64::from(clocks + SAVED)
}

/// `WinRestoreBits`' clocks, of bits kept compressed, `Some` of the
/// lines and their differing bytes as `compressed_differing` gives them,
/// or as they are. Left of the display or above it, its rest 17,118 and
/// 17,120, both 17,230, and the copy as any.
pub(super) fn restore_clocks(at: (i32, i32), size: (i32, i32), (row_bytes, display_rows, screen): (i32, i32, i32), compressed: Option<(i32, i32)>) -> f64 {
    let (x, width) = on_display(at.0, size.0, screen);
    let (y, lines) = on_display(at.1, size.1, screen);
    let from = (x - at.0, y - at.1);
    let rows = (row_bytes, display_rows);
    let Some((compressed, differing)) = compressed else {
        let rest = match (at.0 < 0, at.1 < 0) {
            (true, true) => 17_196,
            (true, false) => 17_084,
            (false, true) => 17_086,
            (false, false) => RESTORED_PLAIN,
        };
        return f64::from(rest + paint_copy(from, (x, y), (width, lines), rows, false));
    };
    let bytes = count(row_bytes);
    // The first line is kept whole.
    let kept = if compressed > 0 { bytes + count(differing) } else { 0 };
    let each = line(spanned(x, width)) - 90 + decompress(bytes, 0);
    // A first word in part, 86 more; a last, 38 (40 across at 0 and at
    // 60).
    let first = if x % 16 == 0 { 0 } else { 86 };
    let last = if (x + width) % 16 == 0 { 0 } else { 38 };
    f64::from(RESTORED + first + last + count(compressed) * each + 12 * kept)
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The lines' clocks as traced: compressed, blank, at 160, 80, 40 and
    /// 16 across; and differing in every byte.
    #[test]
    fn lines_as_traced() {
        assert_eq!(line(10) + compress(20, 0), 4_656);
        assert_eq!(line(5) + compress(10, 0), 2_866);
        assert_eq!(line(3) + compress(6, 1), 2_140);
        assert_eq!(line(1) + compress(2, 0), 1_366);
        assert_eq!(line(10) + compress(20, 20), 4_936);
        assert_eq!(line(10) - 90 + decompress(20, 0), 3_196);
        assert_eq!(line(5) - 90 + decompress(10, 0), 2_036);
        assert_eq!(line(3) - 90 + decompress(6, 1), 1_578);
        assert_eq!(line(4) - 90 + decompress(6, 1), 1_676);
        assert_eq!(line(1) - 90 + decompress(2, 0), 1_046);
    }
}
