//! Graffiti: a stroke of the pen in the silkscreen's writing area, made a
//! key. The ROM's recognizer is not PalmLoom's to have, and none is
//! written here in its stead: what is kept is a table of the strokes the
//! reference has been seen to recognize, each by its shape and the half of
//! the writing area it was drawn in [measured: case:graffiti]. A stroke is
//! the host's, a line through points (`oracle/host/record.lua`); its shape
//! is the direction of each of its lines, to the nearest of eight, the
//! same one twice running counted once. A stroke not in the table, or
//! drawn faster than the strokes measured, is a fault, not a guess.

use super::{Stop, fault};

/// A direction on the digitizer, y growing down.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Way {
    East,
    SouthEast,
    South,
    SouthWest,
    West,
    NorthWest,
    North,
    NorthEast,
}

use Way::{East, North, NorthEast, NorthWest, South, SouthEast, SouthWest, West};

/// The letters' half of the writing area, and the numbers', on the
/// digitizer, by where a stroke begins: they meet between x 89 and 90 (a
/// line down begun at 76 to 89 an i, at 90 to 94 a 1 [measured:
/// case:graffitimiddle]).
/// `grfErrMacroNotFound`.
const ERR_MACRO_NOT_FOUND: u32 = 0x1006;
const LETTERS: std::ops::Range<i16> = 27..90;
pub(super) const NUMBERS: std::ops::Range<i16> = 90..133;

/// The strokes recognized, in the letters' half and in the numbers', and
/// the character each makes [measured: case:graffiti, case:alphabet,
/// case:numbers]. The
/// shapes are those the probes drew; the reference's own are rounder, and
/// another stroke of the same directions may be read otherwise by it. K
/// is a "<" whose corner is a loop, round clockwise; a "<" with a corner
/// is a "c". Q is an O with a line off to the right at its top. X is a
/// line down and left after the extended shift, below.
const LETTER_STROKES: [(&[Way], u16); 66] = [
    (&[South], b'i' as u16),
    (&[South, East], b'l' as u16),
    (&[East], b' ' as u16),
    (&[West], 0x08),
    (&[South, North], b'u' as u16),
    (&[North, SouthEast, North], b'n' as u16),
    (&[NorthEast, SouthEast], b'a' as u16),
    (
        &[South, North, East, SouthWest, SouthEast, West],
        b'b' as u16,
    ),
    (&[West, SouthWest, SouthEast, East], b'c' as u16),
    (&[South, North, SouthEast, South, SouthWest], b'd' as u16),
    (&[West, SouthEast, SouthWest, East], b'e' as u16),
    (&[West, South], b'f' as u16),
    (&[West, South, East, North, West], b'g' as u16),
    (&[South, North, East, South], b'h' as u16),
    (&[South, West, North], b'j' as u16),
    (&[North, SouthEast, NorthEast, South], b'm' as u16),
    (
        &[
            West, SouthWest, South, SouthEast, East, NorthEast, North, NorthWest, West,
        ],
        b'o' as u16,
    ),
    (&[North, East, SouthWest], b'p' as u16),
    (&[North, East, SouthWest, SouthEast], b'r' as u16),
    (&[West, South, East, South, West], b's' as u16),
    (&[East, South], b't' as u16),
    (&[South, East, North], b'u' as u16),
    (&[SouthWest, NorthWest], b'v' as u16),
    (&[South, North, South, North], b'w' as u16),
    (&[SouthWest], b'\n' as u16),
    (&[SouthEast, SouthWest, NorthWest, NorthEast], b'y' as u16),
    (&[East, SouthWest, East], b'z' as u16),
    (&[SouthWest, SouthEast], b'c' as u16),
    (
        &[SouthWest, West, NorthWest, NorthEast, East, SouthEast],
        b'k' as u16,
    ),
    (
        &[
            SouthWest, South, SouthEast, East, NorthEast, North, NorthWest, West, East,
        ],
        b'q' as u16,
    ),
    // A line across, back halfway, and down, a t; a line down and left,
    // then across, an e [measured: case:graffitistrokes#t, #e].
    (&[East, West, South], b't' as u16),
    (&[SouthWest, East], b'e' as u16),
    (&[North], SHIFT),
    (&[NorthEast], COMMAND),
    // The numbers' strokes in the letters' half [measured:
    // case:graffitiswap1 to case:graffitiswap4].
    (&[East, SouthWest], b't' as u16),
    (&[East, SouthWest, SouthEast, South, SouthWest, West], b'b' as u16),
    (&[NorthEast, East, SouthEast, South, SouthWest, East], b'z' as u16),
    (&[SouthWest, SouthEast, East, NorthEast, NorthWest, West], b'g' as u16),
    (&[West, South, East, SouthEast, SouthWest, West], b's' as u16),
    (&[West, South, SouthEast, South, West, North, NorthEast, North, NorthWest], b'y' as u16),
    (&[NorthWest, West, SouthWest, SouthEast, East, South], b's' as u16),
    // The marks' strokes in the letters' half, with no shift before
    // [measured: case:graffitiplain1 to case:graffitiplain4]; a down and
    // right then down and left a t, where after the extended shift's
    // line it is an x.
    (&[SouthEast, SouthWest], b't' as u16),
    (&[SouthEast, North, SouthWest], b'x' as u16),
    (&[NorthEast, SouthEast, SouthWest, SouthEast, NorthEast], b'z' as u16),
    (&[NorthEast, SouthEast, South, SouthWest, NorthWest, North], b's' as u16),
    (&[SouthEast, NorthEast, SouthEast], b' ' as u16),
    (&[East, West], 0x1D),
    // And back the other way [measured: case:cursorleft].
    (&[West, East], 0x1C),
    // Down and up in a point, no tail after [measured: case:cursorleft#u].
    (&[SouthEast, NorthEast], b'u' as u16),
    (&[East, NorthWest, South], SHORTCUT),
    (&[NorthEast, SouthEast, NorthWest, East], b'a' as u16),
    (&[NorthEast, West], NOTHING),
    (&[NorthEast, West, South], SHORTCUT),
    (&[East, NorthWest, SouthWest], NOTHING),
    (&[NorthEast, SouthEast, SouthWest, South], b't' as u16),
    (&[South, North, South], b'h' as u16),
    (&[East, South, West], b't' as u16),
    (&[East, SouthWest, SouthEast, West], b'b' as u16),
    (&[South, NorthWest, East], b'y' as u16),
    (&[North, SouthEast], b'f' as u16),
    (&[West, South, East], b'c' as u16),
    (&[NorthWest, NorthEast, SouthEast, SouthWest, East], b'q' as u16),
    (&[West, SouthEast, West], b's' as u16),
    (&[NorthWest, SouthWest, South, SouthEast, NorthEast, North], b'e' as u16),
    (&[NorthWest, SouthWest, SouthEast, SouthWest, NorthWest], b's' as u16),
    (&[NorthWest, East], 0xE7),
];
/// What the shift stroke, a line up in the letters' half, is answered
/// as: no character, but the shift's turn [measured: case:capitals].
pub(super) const SHIFT: u16 = 0xFFFF;
/// What the command stroke, a line up and right in the letters' half, is
/// answered as: the command character to come [measured:
/// case:graffiticommand, its trace: `EvtEnqueueKey` of 0x106].
pub(super) const COMMAND: u16 = 0xFFFE;
/// What a stroke that makes no key is answered as [measured:
/// case:graffitiswap1, a line up in the numbers' half]; what it does to
/// the shift's indicator is not pictured.
pub(super) const NOTHING: u16 = 0xFFFD;
/// The shortcut stroke's character, which a stroke across and back up
/// left and down makes, in either half: the letters written after it a
/// shortcut's name [measured: case:graffitiswap2, case:graffitiplain2].
pub(super) const SHORTCUT: u16 = 0x9E;

/// The strokes after the extended shift, a line down and right in the
/// letters' half, which alone makes nothing, there, and the character
/// each makes, or none [measured: case:graffitiafterx1 to
/// case:graffitiafterx6]. X is its line down and left; so are a line
/// down, a line up and right, and an A's bar's shape. Two strokes, a
/// backquote's shape and a loop, the references read otherwise.
const EXTENDED_STROKES: [(&[Way], Option<u16>); 66] = [
    (&[East, SouthWest], None),
    (&[East, SouthWest, SouthEast, South, SouthWest, West], Some(0xDF)),
    (&[NorthEast, East, SouthEast, South, SouthWest, East], Some(b'=' as u16)),
    (&[South, East], Some(0xA3)),
    (&[West, SouthWest, South, SouthEast, East, NorthEast, North, NorthWest, West], None),
    (&[SouthWest, SouthEast, East, NorthEast, NorthWest, West], None),
    (&[West, South, East, SouthEast, SouthWest, West], Some(0x83)),
    (&[West, South, SouthEast, South, West, North, NorthEast, North, NorthWest], None),
    (&[NorthWest, West, SouthWest, SouthEast, East, South], None),
    (&[South, North, South, North], None),
    (&[East, South], None),
    (&[SouthEast, SouthWest], None),
    (&[SouthEast], None),
    (&[SouthEast, West], None),
    (&[SouthEast, North, SouthWest], Some(b'x' as u16)),
    (&[East, SouthWest, East], Some(b'=' as u16)),
    (&[East, West, South], None),
    (&[NorthEast, SouthEast, SouthWest, SouthEast, NorthEast], Some(b'=' as u16)),
    (&[NorthEast, SouthEast, South, SouthWest, NorthWest, North], Some(0x83)),
    (&[SouthEast, NorthEast, SouthEast], Some(b'-' as u16)),
    (&[NorthEast, SouthEast], None),
    (&[East], Some(b'-' as u16)),
    (&[East, West], None),
    (&[East, NorthWest, South], None),
    (&[NorthEast, SouthEast, NorthEast], None),
    (&[North, SouthEast, NorthEast, South], Some(0x99)),
    (&[NorthEast, SouthEast, NorthWest, East], None),
    (&[NorthEast], Some(b'x' as u16)),
    (&[NorthEast, West], None),
    (&[NorthEast, West, South], None),
    (&[East, NorthWest, SouthWest], None),
    (&[SouthEast, SouthWest, NorthWest, NorthEast], Some(0xA5)),
    (&[South, East, North], None),
    (&[South, North, East, SouthWest, SouthEast, West], Some(0xDF)),
    (&[South, North, SouthEast, South, SouthWest], None),
    (&[South, North, East, South], None),
    (&[NorthEast, SouthEast, SouthWest, South], None),
    (&[North, East, SouthWest], None),
    (&[North, East, SouthWest, SouthEast], Some(0xAE)),
    (&[South, North, South], None),
    (&[East, South, West], None),
    (&[East, SouthWest, SouthEast, West], Some(0xDF)),
    (&[North, SouthEast, North], Some(0x93)),
    (&[SouthWest, South, SouthEast, East, NorthEast, North, NorthWest, West, East], None),
    (&[South], Some(b'x' as u16)),
    (&[South, NorthWest, East], None),
    (&[South, North], None),
    (&[North], Some(0xA1)),
    (&[North, SouthEast], Some(0x91)),
    (&[South, West, North], None),
    (&[SouthWest], Some(b'x' as u16)),
    (&[West, South, East], Some(0xA9)),
    (&[West, SouthEast, SouthWest, East], None),
    (&[SouthWest, SouthEast], Some(0xA9)),
    (&[West, South, East, South, West], Some(0x83)),
    (&[West, SouthEast, West], Some(0x83)),
    (&[SouthWest, East], Some(0xA3)),
    (&[West, South], None),
    (&[West, South, East, North, West], None),
    (&[West, SouthWest, SouthEast, East], Some(0xA9)),
    (&[NorthWest, SouthWest, South, SouthEast, NorthEast, North], None),
    (&[NorthWest, SouthWest, SouthEast, SouthWest, NorthWest], Some(0x83)),
    (&[West], None),
    (&[NorthWest, East], Some(0xA2)),
    (&[SouthWest, West, NorthWest, NorthEast, East, SouthEast], Some(b'+' as u16)),
    (&[SouthWest, NorthWest], None),
];

const NUMBER_STROKES: [(&[Way], u16); 66] = [
    (&[South], b'1' as u16),
    (
        &[
            West, SouthWest, South, SouthEast, East, NorthEast, North, NorthWest, West,
        ],
        b'0' as u16,
    ),
    (
        &[NorthEast, East, SouthEast, South, SouthWest, East],
        b'2' as u16,
    ),
    (
        &[East, SouthWest, SouthEast, South, SouthWest, West],
        b'3' as u16,
    ),
    (&[South, East], b'4' as u16),
    (
        &[West, South, East, SouthEast, SouthWest, West],
        b'5' as u16,
    ),
    (
        &[SouthWest, SouthEast, East, NorthEast, NorthWest, West],
        b'6' as u16,
    ),
    (&[East, SouthWest], b'7' as u16),
    (
        &[
            West, South, SouthEast, South, West, North, NorthEast, North, NorthWest,
        ],
        b'8' as u16,
    ),
    (
        &[NorthWest, West, SouthWest, SouthEast, East, South],
        b'9' as u16,
    ),
    // The letters' and the marks' strokes in the numbers' half, some
    // making nothing, a line down and up the next field's key [measured:
    // case:graffitiswap1 to case:graffitiswap4].
    (&[South, North, South, North], NOTHING),
    (&[East, South], b'7' as u16),
    (&[SouthEast, SouthWest], b'7' as u16),
    (&[SouthEast], NOTHING),
    (&[SouthEast, West], NOTHING),
    (&[SouthEast, North, SouthWest], b'6' as u16),
    (&[East, SouthWest, East], b'2' as u16),
    (&[East, West, South], b'7' as u16),
    (&[NorthEast, SouthEast, SouthWest, SouthEast, NorthEast], b'2' as u16),
    (&[NorthEast, SouthEast, South, SouthWest, NorthWest, North], b'5' as u16),
    (&[SouthEast, NorthEast, SouthEast], b' ' as u16),
    (&[NorthEast, SouthEast], b'1' as u16),
    (&[East], b' ' as u16),
    (&[East, West], 0x1D),
    // And back the other way [measured: case:cursorleft].
    (&[West, East], 0x1C),
    (&[East, NorthWest, South], 0x9E),
    (&[NorthEast, SouthEast, NorthWest, East], b'1' as u16),
    (&[NorthEast, West], NOTHING),
    (&[NorthEast, West, South], 0x9E),
    (&[South, East, North], NOTHING),
    (&[South, North, East, SouthWest, SouthEast, West], NOTHING),
    (&[South, North, East, South], b'9' as u16),
    (&[NorthEast, SouthEast, SouthWest, South], b'7' as u16),
    (&[North, East, SouthWest], NOTHING),
    (&[North, East, SouthWest, SouthEast], NOTHING),
    (&[South, North, South], b'9' as u16),
    (&[East, South, West], b'7' as u16),
    (&[East, SouthWest, SouthEast, West], b'3' as u16),
    (&[North, SouthEast, North], NOTHING),
    (&[SouthWest, South, SouthEast, East, NorthEast, North, NorthWest, West, East], NOTHING),
    (&[South, NorthWest, East], b'8' as u16),
    (&[South, North], 0x0103),
    (&[North], NOTHING),
    (&[North, SouthEast], NOTHING),
    (&[South, West, North], NOTHING),
    (&[SouthWest], 0x0A),
    (&[West, South, East], b'4' as u16),
    (&[West, SouthEast, SouthWest, East], b'9' as u16),
    (&[SouthWest, SouthEast], b'4' as u16),
    (&[SouthWest, NorthWest, North, NorthEast, SouthEast, South, SouthEast], NOTHING),
    (&[NorthWest, NorthEast, SouthEast, SouthWest, East], NOTHING),
    (&[West, South, East, South, West], b'5' as u16),
    (&[West, SouthEast, West], b'5' as u16),
    (&[West, South], NOTHING),
    (&[West, South, East, North, West], b'6' as u16),
    (&[West, SouthWest, SouthEast, East], b'4' as u16),
    (&[NorthWest, SouthWest, South, SouthEast, NorthEast, North], b'9' as u16),
    (&[NorthWest, SouthWest, SouthEast, SouthWest, NorthWest], b'5' as u16),
    (&[West], 0x08),
    (&[NorthWest, East], NOTHING),
    (&[SouthWest, West, NorthWest, NorthEast, East, SouthEast], NOTHING),
    (&[SouthWest, NorthWest], b'0' as u16),
    (&[North, SouthEast, NorthEast, South], NOTHING),
    (&[South, North, SouthEast, South, SouthWest], NOTHING),
    (&[East, NorthWest, SouthWest], NOTHING),
    // [measured: case:graffitifastnum500a].
    (&[SouthEast, SouthWest, NorthWest, NorthEast], b'8' as u16),
];

/// The shortest time a stroke has taken that was recognized, in
/// milliseconds, as those of a second are [measured: case:graffitifast500a
/// to case:graffitifastpunct500b]. The same strokes in 350 make others here
/// and there, not the same ones each time, by where the pen's samples fall.
pub(super) const QUICKEST_MEASURED: u32 = 500;

fn way((dx, dy): (i32, i32)) -> Way {
    let angle = f64::from(dy).atan2(f64::from(dx)).to_degrees();
    let sector = ((angle / 45.0).round() as i32).rem_euclid(8);
    [
        East, SouthEast, South, SouthWest, West, NorthWest, North, NorthEast,
    ][sector as usize]
}

/// A stroke's shape: the direction of each of its lines, the same one
/// twice running counted once.
fn shape(points: &[(i16, i16)], ms: u32) -> Result<Vec<Way>, Stop> {
    if ms < QUICKEST_MEASURED {
        return fault(format!("a Graffiti stroke of {ms} ms: not measured"));
    }
    let mut ways: Vec<Way> = Vec::new();
    for pair in points.windows(2) {
        let (dx, dy) = (
            i32::from(pair[1].0 - pair[0].0),
            i32::from(pair[1].1 - pair[0].1),
        );
        if (dx, dy) == (0, 0) {
            continue;
        }
        let next = way((dx, dy));
        if ways.last() != Some(&next) {
            ways.push(next);
        }
    }
    Ok(ways)
}

/// The strokes recognized after a tap, the punctuation shift, in the
/// letters' half, and the character each makes, or none; a second tap is
/// a period [measured: case:punctuation, case:punctuation2,
/// case:punctuation3, case:punctuation4]. A line left makes nothing, as
/// some strokes of three lines or more do, and the shift is gone after
/// them as after a mark. The reference's matching is not by directions:
/// an A with its bar is read as the caret; a bracket's shape as a
/// parenthesis or a question mark; a cross as an ampersand, and a
/// mirrored S as an equals sign; and down, up and down is a number sign
/// apart and an apostrophe on one line, which this table cannot tell
/// apart, and has as the first.
const PUNCTUATION_STROKES: [(&[Way], Option<u8>); 68] = [
    // [measured: case:graffitifastpunct500a].
    (&[East, SouthWest], Some(b'?')),
    (&[East, SouthWest, SouthEast, South, SouthWest, West], Some(b'}')),
    (&[NorthEast, East, SouthEast, South, SouthWest, East], Some(b'=')),
    (&[South, East], Some(b'(')),
    (&[SouthWest, SouthEast, East, NorthEast, NorthWest, West], None),
    (&[West, South, East, SouthEast, SouthWest, West], Some(b'$')),
    (&[West, South, SouthEast, South, West, North, NorthEast, North, NorthWest], Some(b'&')),
    (&[NorthWest, West, SouthWest, SouthEast, East, South], None),
    (&[South], Some(b'\'')),
    (&[SouthWest], Some(b',')),
    (&[East], Some(b'-')),
    (&[NorthEast, SouthEast], Some(b'^')),
    (&[NorthEast], Some(b'/')),
    (&[SouthEast], Some(b'\\')),
    (&[North], Some(b'!')),
    (&[West], None),
    (&[SouthWest, SouthEast], Some(b'(')),
    (&[SouthEast, SouthWest], Some(b')')),
    (&[NorthEast, SouthEast, SouthWest, South], Some(b'?')),
    (&[South, North, South], Some(b'#')),
    // A wave, up first: nothing [measured: case:punctuation2]; a scout
    // of `punctuation4` had it a hyphen on the release ROM and nothing on
    // the debug one, the reference's reading of it hanging on where the
    // pen's samples fall.
    (&[NorthEast, SouthEast, NorthEast], None),
    (&[East, SouthWest, East], Some(b'=')),
    (&[South, North], Some(b':')),
    (&[East, West], Some(b'_')),
    (&[NorthEast, SouthEast, NorthWest, East], Some(b'^')),
    (&[North, SouthEast], Some(b'\t')),
    // N's stroke: a double quote [measured: case:punctuationkeys#quoted].
    (&[North, SouthEast, North], Some(b'"')),
    (&[SouthWest, East], Some(b'(')),
    (&[East, SouthWest, SouthEast, West], Some(b'}')),
    (&[West, South, East], Some(b'(')),
    (&[East, South, West], Some(b'?')),
    (&[West, SouthEast, SouthWest, East], Some(b'{')),
    (&[NorthEast, West], Some(b'>')),
    (&[SouthEast, West], Some(b')')),
    (&[NorthWest, East], Some(b'<')),
    (&[East, NorthWest, South], None),
    (&[SouthEast, North, SouthWest], Some(b'*')),
    (
        &[NorthWest, SouthWest, SouthEast, SouthWest, NorthWest],
        Some(b'$'),
    ),
    (&[East, NorthWest, SouthWest], None),
    (
        &[
            SouthWest, NorthWest, North, NorthEast, SouthEast, South, SouthEast,
        ],
        Some(b'`'),
    ),
    (
        &[NorthWest, SouthWest, South, SouthEast, NorthEast, North],
        Some(b'{'),
    ),
    (
        &[NorthEast, SouthEast, South, SouthWest, NorthWest, North],
        Some(b'$'),
    ),
    (&[SouthEast, NorthEast, SouthEast], Some(b'-')),
    (&[South, NorthWest, East], Some(b'&')),
    (&[West, SouthEast, West], Some(b'$')),
    (
        &[NorthEast, SouthEast, SouthWest, SouthEast, NorthEast],
        Some(b'='),
    ),
    (&[NorthWest, NorthEast, SouthEast, SouthWest, East], None),
    (&[NorthEast, West, South], None),
    // The t of case:graffitistrokes, after the shift: a ? [measured:
    // case:graffitistrokes#pt]. Its e, down and left then across, is a {
    // there, but the table has those directions as the ( above.
    (&[East, West, South], Some(b'?')),
    // The strokes of the other probes after the shift [measured:
    // case:graffitipunct1 to case:graffitipunct6]: B's a sharp s, O's an
    // at sign, K's a plus. R's nothing [measured: case:graffitiswallow];
    // the r of case:graffitipunct3 is a plain one, its tap taken by the P
    // before.
    (&[North, East, SouthWest, SouthEast], None),
    (&[South, North, South, North], None),
    (&[East, South], Some(b'?')),
    (&[North, SouthEast, NorthEast, South], None),
    (&[SouthEast, SouthWest, NorthWest, NorthEast], Some(b'&')),
    (&[South, East, North], None),
    (
        &[South, North, East, SouthWest, SouthEast, West],
        Some(0xDF),
    ),
    (&[South, North, SouthEast, South, SouthWest], None),
    (&[South, North, East, South], Some(b'#')),
    (&[North, East, SouthWest], None),
    (
        &[
            SouthWest, South, SouthEast, East, NorthEast, North, NorthWest, West, East,
        ],
        None,
    ),
    (
        &[
            West, SouthWest, South, SouthEast, East, NorthEast, North, NorthWest, West,
        ],
        Some(b'@'),
    ),
    (&[South, West, North], Some(b',')),
    (&[West, South, East, South, West], Some(b'$')),
    (&[West, South], None),
    (&[West, South, East, North, West], None),
    (&[West, SouthWest, SouthEast, East], Some(b'(')),
    (
        &[SouthWest, West, NorthWest, NorthEast, East, SouthEast],
        Some(b'+'),
    ),
    (&[SouthWest, NorthWest], None),
];

/// The strokes after the punctuation shift in the numbers' half that
/// make there otherwise than in the letters', or that only there were
/// drawn: the numbers' marks [measured:
/// case:graffitipunctnum1 to case:graffitipunctnum6].
const NUMBER_PUNCTUATION: [(&[Way], Option<u8>); 9] = [
    (&[East, SouthWest], Some(b'?')),
    (&[East, SouthWest, SouthEast, South, SouthWest, West], Some(b'}')),
    (&[NorthEast, East, SouthEast, South, SouthWest, East], Some(b'=')),
    (&[South, East], Some(b'(')),
    (&[SouthWest, SouthEast, East, NorthEast, NorthWest, West], None),
    (&[West, South, East, SouthEast, SouthWest, West], Some(b'$')),
    (&[West, South, SouthEast, South, West, North, NorthEast, North, NorthWest], Some(b'&')),
    (&[NorthWest, West, SouthWest, SouthEast, East, South], None),
    (&[East, NorthWest, South], None),
];

/// What a tap in the writing area makes when the punctuation shift is on.
pub(super) const PERIOD: u16 = b'.' as u16;

/// The clocks the system takes to make out a stroke, from the pen lifted to
/// its key queued and taken: 0.48 ms a point the pen was read at, of which
/// a longer stroke has more, up to 50, and 1.6 by the root of its turns (a
/// fit to 80 shapes traced, case:memoshift2 and case:fieldtapshift among
/// them, within 2 ms of most and 5.2 of all: an i 9.5 ms, a 7 23.7, a
/// circle 24.8).
pub(super) fn recognition_clocks(points: &[(i16, i16)], ms: u32) -> Result<u64, Stop> {
    let turns = shape(points, ms)?.len().saturating_sub(1);
    let long: f64 = points
        .windows(2)
        .map(|pair| {
            let (dx, dy) = (pair[1].0 - pair[0].0, pair[1].1 - pair[0].1);
            f64::from(dx).hypot(f64::from(dy))
        })
        .sum();
    let read = 50.0 * (1.0 - (-long / 52.0).exp());
    let taken = 0.48 * read + 1.6 * f64::from(u32::try_from(turns).unwrap_or(0)).sqrt();
    Ok((taken * 16_580.0) as u64)
}

/// Whether a stroke after the punctuation shift is a P.
pub(super) fn is_p(points: &[(i16, i16)], ms: u32) -> Result<bool, Stop> {
    Ok(shape(points, ms)? == [North, East, SouthWest])
}

/// Whether a stroke is a caret.
pub(super) fn is_caret(points: &[(i16, i16)], ms: u32) -> Result<bool, Stop> {
    Ok(shape(points, ms)? == [NorthEast, SouthEast])
}

/// The character a stroke makes after the punctuation shift, or none.
pub(super) fn punctuation(points: &[(i16, i16)], ms: u32) -> Result<Option<u16>, Stop> {
    let ways = shape(points, ms)?;
    // In the numbers' half as in the letters' [measured:
    // case:graffitihalves#one, #cee, #dash, its ' ( and -].
    if !points.first().is_some_and(|&(x, _)| LETTERS.contains(&x) || NUMBERS.contains(&x)) {
        return fault("a punctuation stroke outside the writing area's halves: not measured");
    }
    let numbers = points.first().is_some_and(|&(x, _)| NUMBERS.contains(&x));
    let extra: &[(&[Way], Option<u8>)] = if numbers { &NUMBER_PUNCTUATION } else { &[] };
    match extra
        .iter()
        .chain(PUNCTUATION_STROKES.iter())
        .find(|(shape, _)| *shape == ways.as_slice())
    {
        Some(&(_, character)) => Ok(character.map(u16::from)),
        None => fault(format!("a punctuation stroke {ways:?}: not measured")),
    }
}

/// A line down and as far back up, or up and back down, in the letters'
/// half: the next field's key or a u, the field before's or an a, by how
/// far to the right it ends, 6 of 36 high the one and 9 the other
/// [measured: case:graffitidownup, case:graffitiupdown]. Between, not
/// measured: a fifth of its height taken.
fn there_and_back(points: &[(i16, i16)], ways: &[Way]) -> Option<u16> {
    let (narrow, wide) = match ways {
        [South, North | NorthEast] => (0x0103, b'u'),
        [North, South | SouthEast] => (0x010C, b'a'),
        _ => return None,
    };
    let (&(_, from), &(right, to)) = (points.first()?, points.last()?);
    let &(turned, end) = points.iter().max_by_key(|&&(_, y)| (y - from).abs())?;
    let high = (end - from).abs();
    let across = right - turned;
    if across < 0 || (to - from).abs() * 3 > high {
        return None;
    }
    Some(if across * 5 <= high { narrow } else { wide.into() })
}

/// The character a stroke through these points makes, on the digitizer,
/// drawn in this many milliseconds; none where it is the extended shift,
/// which `extended` then keeps for the next.
pub(super) fn recognize(
    points: &[(i16, i16)],
    ms: u32,
    extended: &mut bool,
) -> Result<Option<u16>, Stop> {
    let ways = shape(points, ms)?;
    let Some(&(x, _)) = points.first() else {
        return fault("a Graffiti stroke of no points");
    };
    let table: &[(&[Way], u16)] = if LETTERS.contains(&x) {
        &LETTER_STROKES
    } else if NUMBERS.contains(&x) {
        &NUMBER_STROKES
    } else {
        return fault(format!("a Graffiti stroke begun at x {x}: not measured"));
    };
    let letters = LETTERS.contains(&x);
    // After the extended shift, a stroke in the numbers' half is as ever,
    // the shift gone [measured: case:graffitishifts, a 1 and an A's 1].
    if std::mem::take(extended) && letters {
        return match EXTENDED_STROKES
            .iter()
            .find(|(shape, _)| *shape == ways.as_slice())
        {
            Some(&(_, character)) => Ok(Some(character.unwrap_or(NOTHING))),
            None => fault(format!(
                "a Graffiti stroke {ways:?} after the extended shift: not measured"
            )),
        };
    }
    if letters && ways == [SouthEast] {
        *extended = true;
        return Ok(None);
    }
    if letters && let Some(character) = there_and_back(points, &ways) {
        return Ok(Some(character));
    }
    // An e's stroke turned over, a q, drawn quicker than a second an r
    // [measured: case:graffitifast500b].
    if letters && ms < 1000 && ways == [NorthWest, NorthEast, SouthEast, SouthWest, East] {
        return Ok(Some(b'r'.into()));
    }
    // And a u in the numbers' half, which makes nothing in a second, a 0
    // [measured: case:graffitifastnum500a].
    if !letters && ms < 1000 && ways == [South, East, North] {
        return Ok(Some(b'0'.into()));
    }
    // Down and left then across, its first line the steeper, is an l, and
    // the shallower an e [measured: case:graffitislope, 35 by 36 and 35 by
    // 30]; as much across as down, either, by how the pen is sampled: here
    // an e, as case:graffitistrokes has it.
    if letters
        && ways == [SouthWest, East]
        && let Some(&(left, low)) = points.iter().max_by_key(|&&(px, py)| (py, -px))
        && low - points[0].1 > points[0].0 - left
    {
        return Ok(Some(b'l'.into()));
    }
    match table.iter().find(|(shape, _)| *shape == ways.as_slice()) {
        Some(&(_, character)) => Ok(Some(character)),
        None => fault(format!("a Graffiti stroke {ways:?}: not measured")),
    }
}

/// A shortcut: its name and its expansion.
pub(super) type Shortcut = (Vec<u8>, Vec<u8>);

/// A word of the shortcuts' table.
fn table_word(table: &[u8], at: usize) -> Result<usize, Stop> {
    table
        .get(at..at + 2)
        .map(|bytes| usize::from(u16::from_be_bytes([bytes[0], bytes[1]])))
        .ok_or_else(|| Stop::Fault("the shortcuts' table ends early".into()))
}

fn set_table_word(table: &mut [u8], at: usize, value: usize) {
    table[at..at + 2].copy_from_slice(&(value as u16).to_be_bytes());
}

/// The shortcuts of their table, `macr` 10000 of Graffiti `ShortCuts`: a
/// word, then where its entries are; a count, then for each shortcut where
/// its name is, its expansion's length, and where its expansion is
/// [measured: case:macros, the image's fifteen in that order and the
/// reset's three].
fn shortcuts_of(table: &[u8]) -> Result<Vec<Shortcut>, Stop> {
    let word = |at: usize| table_word(table, at);
    let start = word(2)?;
    let mut macros = Vec::new();
    for index in 0..word(start)? {
        let entry = start + 2 + index * 6;
        let (name, length, data) = (word(entry)?, word(entry + 2)?, word(entry + 4)?);
        let name = table.get(name..).unwrap_or(&[]);
        let name = name.split(|&byte| byte == 0).next().unwrap_or(&[]).to_vec();
        let Some(expansion) = table.get(data..data + length) else {
            return fault("a shortcut's expansion past the table");
        };
        macros.push((name, expansion.to_vec()));
    }
    Ok(macros)
}

/// A shortcut added to the table: its name and its expansion, each to an
/// even place, the byte that takes left as it was, put where the entries
/// are, and those moved past them [read out: Palm III ROM 3.0 +$25BC6;
/// measured: case:macrocalls, the table's bytes].
fn shortcut_added(table: &mut Vec<u8>, name: &[u8], expansion: &[u8]) -> Result<(), Stop> {
    let start = table_word(table, 2)?;
    let count = table_word(table, start)?;
    let end = start + 2 + count * 6;
    let name_room = (name.len() + 1).next_multiple_of(2);
    let moved = name_room + expansion.len().next_multiple_of(2);
    if end > table.len() {
        return fault("the shortcuts' table ends early");
    }
    table.resize(end + moved + 6, 0);
    table.copy_within(start..end, start + moved);
    let entry = end + moved;
    set_table_word(table, entry, start);
    set_table_word(table, entry + 2, expansion.len());
    set_table_word(table, entry + 4, start + name_room);
    table[start..start + name.len()].copy_from_slice(name);
    table[start + name.len()] = 0;
    table[start + name_room..start + name_room + expansion.len()].copy_from_slice(expansion);
    set_table_word(table, start + moved, count + 1);
    set_table_word(table, 2, start + moved);
    Ok(())
}

/// The shortcut of an index taken out of the table, what is after its name
/// and its expansion moved down over them [read out: Palm III ROM 3.0
/// +$259DE; measured: case:macrocalls, the table's bytes].
fn shortcut_deleted(table: &mut Vec<u8>, index: usize) -> Result<(), Stop> {
    let start = table_word(table, 2)?;
    let count = table_word(table, start)?;
    let entry = start + 2 + index * 6;
    let (name, length, data) =
        (table_word(table, entry)?, table_word(table, entry + 2)?, table_word(table, entry + 4)?);
    let named = table.get(name..).unwrap_or(&[]).iter().take_while(|&&byte| byte != 0).count() + 1;
    let (name_room, data_room) = (named.next_multiple_of(2), length.next_multiple_of(2));
    if data < name + name_room || data + data_room > start || start + 2 + count * 6 > table.len() {
        return fault("a shortcut's expansion before its name");
    }
    for other in 0..count {
        for at in [start + 2 + other * 6, start + 6 + other * 6] {
            let place = table_word(table, at)?;
            let less = if place > name { name_room } else { 0 } + if place > data { data_room } else { 0 };
            set_table_word(table, at, place - less);
        }
    }
    table.drain(data..data + data_room);
    table.drain(name..name + name_room);
    let start = start - name_room - data_room;
    set_table_word(table, 2, start);
    set_table_word(table, start, count - 1);
    let entry = start + 2 + index * 6;
    table.drain(entry..entry + 6);
    table.truncate(start + 2 + (count - 1) * 6);
    Ok(())
}

/// The shortcuts the reset adds after the image's: `.t`, its expansion
/// `.x`'s, then `.i` and `.s`, each a command and twelve digits; their
/// names and expansions found by their sizes and CRCs [measured:
/// case:macros, 15 to 17].
const ADDED: [(&[u8], &[u8]); 3] = [
    (b".t", b"\x01011500020400"),
    (b".i", b"\x01011700020400"),
    (b".s", b"\x0101FE00020400"),
];

/// The shortcuts' table as the reset leaves it in Graffiti `ShortCuts`:
/// the image's, each shortcut added after its last name and expansion --
/// the name, its terminator and, to an even place, a byte 4; the
/// expansion and, to an even place, a byte 2 -- the word saying where the
/// table is moved past them, and the table its count and each one's
/// entry, the added after the image's [measured: case:ramsystem, by its
/// size and CRC]. None where the image's table does not read.
pub(super) fn reset_shortcuts(table: &[u8]) -> Option<Vec<u8>> {
    let word = |at: usize| {
        table
            .get(at..at + 2)
            .map(|bytes| u16::from_be_bytes([bytes[0], bytes[1]]))
    };
    let start = usize::from(word(2)?);
    let count = usize::from(word(start)?);
    let mut entries = table.get(start + 2..start + 2 + count * 6)?.to_vec();
    let mut data = table.get(..start)?.to_vec();
    for (name, expansion) in ADDED {
        let name_at = data.len() as u16;
        data.extend_from_slice(name);
        data.push(0);
        if data.len() % 2 == 1 {
            data.push(4);
        }
        let expansion_at = data.len() as u16;
        data.extend_from_slice(expansion);
        if data.len() % 2 == 1 {
            data.push(2);
        }
        for value in [name_at, expansion.len() as u16, expansion_at] {
            entries.extend_from_slice(&value.to_be_bytes());
        }
    }
    let table_at = data.len() as u16;
    data[2..4].copy_from_slice(&table_at.to_be_bytes());
    data.extend_from_slice(&((count + ADDED.len()) as u16).to_be_bytes());
    data.extend_from_slice(&entries);
    Some(data)
}

/// What `GrfGetMacro` answers of a name that is only the beginning of
/// another's [read out: Palm III ROM 3.0 +$25962 to +$25976, +$20894;
/// measured: case:macrocalls].
const ERR_MACRO_BEGUN: u32 = 0x1081;

impl super::Engine {
    /// The bytes of the shortcuts' table.
    fn shortcuts_table(&self) -> Result<(u32, Vec<u8>), Stop> {
        let Some(handle) = self.shortcuts_handle() else {
            return fault("no table of the shortcuts");
        };
        let (at, size) = self.handle_chunk(handle)?;
        Ok((handle, self.bytes(at, size)?))
    }

    /// The table as it now is, in its database.
    fn set_shortcuts_table(&mut self, handle: u32, table: &[u8]) -> super::Answer {
        if self.resize_handle(handle, table.len() as u32)? != 0 {
            return fault("the shortcuts' table with no room to grow: not measured");
        }
        let (at, _) = self.handle_chunk(handle)?;
        self.write(at, table)?;
        self.shortcuts_changed();
        self.answer_number(0)
    }

    /// The shortcuts, their names and expansions, as they now are.
    pub(super) fn macros(&self) -> Result<Vec<Shortcut>, Stop> {
        shortcuts_of(&self.shortcuts_table()?.1)
    }

    /// `Err GrfAddMacro(const Char *nameP, UInt8 *macroDataP, UInt16
    /// dataLen)`: after the last, whether or not there is one of the name
    /// [measured: case:macrocalls].
    pub(super) fn grf_add_macro(&mut self) -> super::Answer {
        let name = self.string(self.arg32(0)?)?;
        let expansion = self.bytes(self.arg32(4)?, u32::from(self.arg16(8)?))?;
        let (handle, mut table) = self.shortcuts_table()?;
        let after = shortcuts_of(&table)?.iter().filter(|(other, _)| *other > name).count();
        self.cpu.cycles += changed_clocks(after);
        shortcut_added(&mut table, &name, &expansion)?;
        self.set_shortcuts_table(handle, &table)
    }

    /// `Err GrfDeleteMacro(UInt16 index)`: past the last,
    /// `grfErrMacroNotFound` [measured: case:macrocalls].
    pub(super) fn grf_delete_macro(&mut self) -> super::Answer {
        let index = usize::from(self.arg16(0)?);
        let (handle, mut table) = self.shortcuts_table()?;
        let held = shortcuts_of(&table)?.len();
        self.cpu.cycles += changed_clocks(held.saturating_sub(index + 1));
        if index >= held {
            self.cpu.registers.d[0] = ERR_MACRO_NOT_FOUND;
            return Ok(());
        }
        shortcut_deleted(&mut table, index)?;
        self.set_shortcuts_table(handle, &table)
    }

    /// `Err GrfGetMacroName(UInt16 index, Char *nameP)`: the name of the
    /// shortcut of that index [measured: case:macros]; past the last,
    /// `grfErrMacroNotFound`.
    pub(super) fn grf_get_macro_name(&mut self) -> super::Answer {
        let (index, to) = (self.arg16(0)?, self.arg32(2)?);
        let macros = self.macros()?;
        let Some((name, _)) = macros.get(usize::from(index)) else {
            self.cpu.registers.d[0] = ERR_MACRO_NOT_FOUND;
            return Ok(());
        };
        self.set_string(to, name)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err GrfGetMacro(Char *nameP, UInt8 *macroDataP, UInt16
    /// *dataLenP)`: the expansion of the first shortcut of that name, as
    /// much as there is room for, and that length [measured: case:macros,
    /// case:macrocalls]. Of a name there is none of, an error, and nothing
    /// written [measured: case:pastends].
    pub(super) fn grf_get_macro(&mut self) -> super::Answer {
        let (name, to, length_at) = (self.arg32(0)?, self.arg32(4)?, self.arg32(8)?);
        self.cpu.registers.d[0] = self.macro_got(name, to, length_at)?;
        Ok(())
    }

    fn macro_got(&mut self, name: u32, to: u32, length_at: u32) -> Result<u32, Stop> {
        let name = self.string(name)?;
        let macros = self.macros()?;
        // A quarter of a tick, and 240 for each passed, less where there is
        // none of that name (case:trapcost36).
        let place = macros.iter().position(|(found, _)| *found == name);
        self.cpu.cycles += place.map_or(38_500 + 240 * macros.len() as u64, |place| 40_500 + 240 * place as u64);
        let Some((_, expansion)) = place.map(|place| &macros[place]) else {
            let begun = macros.iter().any(|(found, _)| found.starts_with(&name));
            return Ok(if begun { ERR_MACRO_BEGUN } else { ERR_MACRO_NOT_FOUND });
        };
        let length = expansion.len().min(usize::from(self.read16(length_at)?));
        self.write(to, &expansion[..length])?;
        self.write16(length_at, length as u16)?;
        Ok(0)
    }

    /// `Err GrfGetAndExpandMacro(Char *nameP, UInt8 *macroDataP, UInt16
    /// *dataLenP)`: the same, the stamps of one beginning with @ put in,
    /// and a terminator [read out: Palm III ROM 3.0 +$20274; measured:
    /// case:macrocalls].
    pub(super) fn grf_get_and_expand_macro(&mut self) -> super::Answer {
        let (name, to, length_at) = (self.arg32(0)?, self.arg32(4)?, self.arg32(8)?);
        self.write(to, &[0])?;
        let error = self.macro_got(name, to, length_at)?;
        if error == 0 {
            let got = self.bytes(to, u32::from(self.read16(length_at)?))?;
            if got.first() == Some(&b'@') {
                let expanded = self.stamps_put_in(&got)?;
                self.set_string(to, &expanded)?;
                self.write16(length_at, expanded.len() as u16)?;
            } else if got.is_empty() {
                self.write(to, &[0])?;
            }
        }
        self.cpu.registers.d[0] = error;
        Ok(())
    }

    /// An expansion as it is typed: of one beginning with @, the rest, its
    /// first D or DS the date and its first T or TS the time, a space
    /// between two together; any other, itself [read out: Palm III ROM 3.0
    /// +$200F8; measured: case:macrocalls].
    pub(super) fn stamps_put_in(&self, expansion: &[u8]) -> Result<Vec<u8>, Stop> {
        let Some(text) = expansion.strip_prefix(b"@") else {
            return Ok(expansion.to_vec());
        };
        let (mut out, mut dated, mut timed) = (Vec::new(), false, false);
        let mut at = 0;
        while let Some(&byte) = text.get(at) {
            at += 1;
            let (date, time) = (byte == b'D' && !dated, byte == b'T' && !timed);
            if !date && !time {
                out.push(byte);
                continue;
            }
            out.extend(self.date_time_stamp(date, time)?.bytes());
            dated |= date;
            timed |= time;
            if text.get(at) == Some(&b'S') {
                at += 1;
            }
            if text.get(at) == Some(if date { &b'T' } else { &b'D' }) {
                out.push(b' ');
            }
        }
        Ok(out)
    }
}

/// What a shortcut added or deleted costs: nine tenths of a tick, and 1,600
/// for each after it, moved (case:trapcost36, two of each in turn).
fn changed_clocks(after: usize) -> u64 {
    150_000 + 1_600 * after as u64
}
