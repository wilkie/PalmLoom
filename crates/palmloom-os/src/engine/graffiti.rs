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
const LETTERS: std::ops::Range<i16> = 27..90;
pub(super) const NUMBERS: std::ops::Range<i16> = 90..133;

/// The strokes recognized, in the letters' half and in the numbers', and
/// the character each makes [measured: case:graffiti, case:alphabet,
/// case:numbers]. The
/// shapes are those the probes drew; the reference's own are rounder, and
/// another stroke of the same directions may be read otherwise by it. K
/// is a "<" whose corner is a loop, round clockwise; a "<" with a corner
/// is a "c". Q is an O with a line off to the right at its top. X is two
/// strokes, below.
const LETTER_STROKES: [(&[Way], u16); 34] = [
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
];
/// What the shift stroke, a line up in the letters' half, is answered
/// as: no character, but the shift's turn [measured: case:capitals].
pub(super) const SHIFT: u16 = 0xFFFF;
/// What the command stroke, a line up and right in the letters' half, is
/// answered as: the command character to come [measured:
/// case:graffiticommand, its trace: `EvtEnqueueKey` of 0x106].
pub(super) const COMMAND: u16 = 0xFFFE;

/// The letters of two strokes, in the letters' half: the first, which
/// makes nothing, and the second, which alone is something else, and the
/// character the two make [measured: case:alphabet, X: a line down and
/// right, then a return's line down and left].
const LETTER_PAIRS: [(&[Way], &[Way], u16); 1] = [(&[SouthEast], &[SouthWest], b'x' as u16)];

const NUMBER_STROKES: [(&[Way], u16); 10] = [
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
];

/// The shortest time a stroke has taken that was recognized, in
/// milliseconds: the same strokes in 300 were not, or were otherwise.
pub(super) const SLOWEST_MEASURED: u32 = 1000;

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
    if ms < SLOWEST_MEASURED {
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
const PUNCTUATION_STROKES: [(&[Way], Option<u8>); 41] = [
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
];

/// What a tap in the writing area makes when the punctuation shift is on.
pub(super) const PERIOD: u16 = b'.' as u16;

/// The character a stroke makes after the punctuation shift, or none.
pub(super) fn punctuation(points: &[(i16, i16)], ms: u32) -> Result<Option<u16>, Stop> {
    let ways = shape(points, ms)?;
    // In the numbers' half as in the letters' [measured:
    // case:graffitihalves#one, #cee, #dash, its ' ( and -].
    if !points.first().is_some_and(|&(x, _)| LETTERS.contains(&x) || NUMBERS.contains(&x)) {
        return fault("a punctuation stroke outside the writing area's halves: not measured");
    }
    match PUNCTUATION_STROKES
        .iter()
        .find(|(shape, _)| *shape == ways.as_slice())
    {
        Some(&(_, character)) => Ok(character.map(u16::from)),
        None => fault(format!("a punctuation stroke {ways:?}: not measured")),
    }
}

/// The character a stroke through these points makes, on the digitizer,
/// drawn in this many milliseconds; none where it begins a letter of two,
/// which `pending` then keeps for the next.
pub(super) fn recognize(
    points: &[(i16, i16)],
    ms: u32,
    pending: &mut Option<usize>,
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
    if let Some(first) = pending.take() {
        let (_, second, character) = LETTER_PAIRS[first];
        if letters && second == ways.as_slice() {
            return Ok(Some(character));
        }
        return fault(format!(
            "a Graffiti stroke {ways:?} after the first of a letter of two: not measured"
        ));
    }
    if letters
        && let Some(first) = LETTER_PAIRS
            .iter()
            .position(|(shape, _, _)| *shape == ways.as_slice())
    {
        *pending = Some(first);
        return Ok(None);
    }
    match table.iter().find(|(shape, _)| *shape == ways.as_slice()) {
        Some(&(_, character)) => Ok(Some(character)),
        None => fault(format!("a Graffiti stroke {ways:?}: not measured")),
    }
}

/// A shortcut: its name and its expansion.
type Shortcut = (Vec<u8>, Vec<u8>);

/// The shortcuts the reset gives: the System's default image of Graffiti
/// `ShortCuts`, `dflt` 10000, its `macr` 10000. That resource is a word,
/// then where its table is; the table a count, then for each shortcut
/// where its name is, its expansion's length, and where its expansion is
/// [measured: case:macros, the fifteen in that order].
fn rom_macros(image: &[u8]) -> Result<Vec<Shortcut>, Stop> {
    let Ok(parsed) = palmloom_pdb::Database::parse(image) else {
        return fault("the shortcuts' image does not read");
    };
    let palmloom_pdb::Entries::Resources(resources) = &parsed.entries else {
        return fault("the shortcuts' image is not of resources");
    };
    let Some(table) = resources
        .iter()
        .find(|resource| resource.kind.0 == *b"macr" && resource.id == 10000)
        .map(|resource| resource.data)
    else {
        return fault("the shortcuts' image has no macr 10000");
    };
    let word = |at: usize| {
        table
            .get(at..at + 2)
            .map(|bytes| usize::from(u16::from_be_bytes([bytes[0], bytes[1]])))
            .ok_or_else(|| Stop::Fault("the shortcuts' table ends early".into()))
    };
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

/// `grfErrMacroNotFound`.
const MACRO_NOT_FOUND: u32 = 0x1006;

impl super::Engine {
    fn macros(&self) -> Result<Vec<Shortcut>, Stop> {
        let Some(image) = self.any_resource(*b"dflt", 10000) else {
            return fault("no default image of the shortcuts");
        };
        let mut macros = rom_macros(&image)?;
        macros.extend(ADDED.iter().map(|(name, expansion)| (name.to_vec(), expansion.to_vec())));
        Ok(macros)
    }

    /// `Err GrfGetMacroName(UInt16 index, Char *nameP)`: the name of the
    /// shortcut of that index, as the reset left them [measured:
    /// case:macros]; past the last, `grfErrMacroNotFound`.
    pub(super) fn grf_get_macro_name(&mut self) -> super::Answer {
        let (index, to) = (self.arg16(0)?, self.arg32(2)?);
        let macros = self.macros()?;
        let Some((name, _)) = macros.get(usize::from(index)) else {
            self.cpu.registers.d[0] = MACRO_NOT_FOUND;
            return Ok(());
        };
        self.set_string(to, name)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err GrfGetMacro(Char *nameP, UInt8 *macroDataP, UInt16
    /// *dataLenP)`: the expansion of the shortcut of that name, and its
    /// length [measured: case:macros]. A name there is none of, or room
    /// too little for it, is not measured.
    pub(super) fn grf_get_macro(&mut self) -> super::Answer {
        let name = self.string(self.arg32(0)?)?;
        let (to, length_at) = (self.arg32(4)?, self.arg32(8)?);
        let macros = self.macros()?;
        let Some((_, expansion)) = macros.iter().find(|(found, _)| *found == name) else {
            return fault("GrfGetMacro of a name there is none of: not measured");
        };
        if usize::from(self.read16(length_at)?) < expansion.len() {
            return fault("GrfGetMacro with too little room: not measured");
        }
        self.write(to, expansion)?;
        self.write16(length_at, expansion.len() as u16)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }
}
