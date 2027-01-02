//! Fields: their text put in, selected, deleted and limited; their lines
//! wrapped and scrolled; focus, keys typed and the pen; and the insertion
//! point [measured: case:fields].
//!
//! A field's text, its length, its block's size, its limit, its selection
//! and its font are where a program finds them, in its `FieldType`. Where
//! its insertion point is in the text, and which of its lines is the first
//! shown, the engine keeps: the reference keeps them as a line and a
//! column, and its table of lines, and no program measured reads those.
//!
//! The insertion point is never drawn. Whether it shows is the time's,
//! which no picture can share, so `fields` turns it off for each; where it
//! is, and whether it is on, are recorded, and are kept.

// The traps answer alike, some never failing.
#![allow(clippy::unnecessary_wraps)]

use super::events::EVENT;
use super::font::{self, Ink};
use super::window::Mode;
use super::memory::{DYNAMIC, STORAGE_HEAP};
use super::streams::{DM_RESIZE_RECORD, pushed};
use super::{Answer, Engine, Stop};

// `FieldType`'s fields.
const RECT: u32 = 2;
const ATTR: u32 = 10;
pub(super) const TEXT: u32 = 12;
pub(super) const HANDLE: u32 = 16;
/// Where a field of several lines has them, a chunk of its own.
pub(super) const LINES: u32 = 20;
pub(super) const LENGTH: u32 = 24;
const BLOCK: u32 = 26;
const MAX_CHARS: u32 = 28;
const SELECTION_FIRST: u32 = 30;
const SELECTION_LAST: u32 = 32;
const FONT: u32 = 38;

// `FieldAttrType`'s bits.
const USABLE: u16 = 0x8000;
const VISIBLE: u16 = 0x4000;
const EDITABLE: u16 = 0x2000;
pub(super) const SINGLE_LINE: u16 = 0x1000;
pub(super) const HAS_FOCUS: u16 = 0x0800;
const DYNAMIC_SIZE: u16 = 0x0400;
const DIRTY: u16 = 0x0100;
/// Whether the insertion point is where it can be seen.
const INS_PT_VISIBLE: u16 = 0x0200;
const UNDERLINED: u16 = 0x00C0;
const GRAY_UNDERLINE: u16 = 0x0040;
const JUSTIFICATION: u16 = 0x0030;
pub(super) const NUMERIC: u16 = 0x0002;
const RIGHT_ALIGN: u16 = 0x0020;
const AUTO_SHIFT: u16 = 0x0008;
const HAS_SCROLL_BAR: u16 = 0x0004;

pub(super) const FLD_ENTER: u16 = 15;

/// `GrfFieldChange`'s clocks, 0.24 of a tick: called as a field is tapped,
/// and as one loses the focus [read out: +$3805E, +$368B6]
/// (case:corpus/fiveohontaps, traced).
const CHANGED_CLOCKS: f64 = 40_000.0;
const KEY_DOWN_EVENT: u16 = 4;
pub(super) const FLD_HEIGHT_CHANGED: u16 = 16;
const FLD_CHANGED: u16 = 17;

// The keys a field takes that are not text.
const BACKSPACE: u16 = 0x08;
const LEFT_ARROW: u16 = 0x1C;
const UP_ARROW: u16 = 0x1E;
const DOWN_ARROW: u16 = 0x1F;
const RIGHT_ARROW: u16 = 0x1D;

/// What the engine keeps of fields.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub(super) struct Fields {
    /// Whether the field the pen is followed in is a table's.
    pub(super) of_table: bool,
    /// The field the pen went down in, and where, its insertion point put
    /// there as it went down.
    pressed: Option<(u32, (i32, i32))>,
    /// Each field's insertion point, an offset into its text, and its
    /// first line shown, by where the field is.
    kept: std::collections::BTreeMap<u32, (u16, u16)>,
    /// The fields whose insertion point, at a wrapped line's start, is at
    /// the end of the line above instead, and the offset it was put at.
    upper: std::collections::BTreeMap<u32, u16>,
    /// Where an arrow up or down left a field's insertion point past its
    /// line's end: its offset, and the column kept [read out: +$35246 to
    /// +$352FC; measured: case:arrowkeys#from a long line].
    column: std::collections::BTreeMap<u32, (u16, usize)>,
    /// An insertion point `FldSetInsertionPoint` put past the text's end:
    /// as given, and where it is kept, at the end.
    past_end: std::collections::BTreeMap<u32, (u16, u16)>,
    /// Whether the character typed last ended the last line shown, too wide
    /// for it.
    overran: bool,
    /// The fields whose insertion point is not among the lines they show:
    /// it is where their selection begins.
    hidden: std::collections::BTreeSet<u32>,
    /// Each field given a handle by `FldSetTextHandle`, and it, which it keeps
    /// locked [measured: case:texthandle].
    locked: std::collections::BTreeSet<(u32, u32)>,
    /// The clipboard's items, one of each format, text, ink and a bitmap:
    /// its chunk and its length [read out: +$32A8A, +$32A92].
    clipboard: [Option<(u32, u16)>; 3],
    /// What Undo would undo, in whichever field it is asked of: the last
    /// change made by hand [read out: +$35F56 to +$361E0].
    undo: Option<Undo>,
    /// Where a field's text begins in its handle's chunk, where not at its
    /// start: a table's field editing a record's text, after the record's
    /// other fields.
    offsets: std::collections::BTreeMap<u32, u32>,
    /// A key being handled, the insertion point off until it has been.
    keying: bool,
    /// Tables' own fields.
    tables: std::collections::BTreeSet<u32>,
    /// The lines of fields of more than one line as `FldSetTextPtr` left
    /// them, not laid out again for the text it gave: each line's start
    /// and length, from the first shown; none where the field had no
    /// lines yet. `FldSetTextPtr` sets only the text and its length [read
    /// out: +$36D86], and the field's drawing, its text's height and its
    /// blank lines read the lines it has [measured: case:fieldtextptr].
    unlaid: std::collections::BTreeMap<u32, Option<Vec<(u16, u16)>>>,
    /// Those of them whose lines `FldSetBounds` left, broken for the width
    /// before: drawn so, all else done as though laid out again, which is
    /// measured only of what `FldGetScrollValues` and
    /// `FldGetVisibleLines` answer [measured: case:fieldbounds#wider].
    rebound: std::collections::BTreeSet<u32>,
    /// The fields of more than one line laid out with text since they were
    /// made, which have lines: a form drawn makes none for a field with no
    /// text [measured: case:fieldtextptr#drawn, its blank lines after].
    laid: std::collections::BTreeSet<u32>,
}

/// A change Undo would undo. What it puts back goes where the insertion
/// point is by then, not where it was [measured: case:undocutmoved#moved,
/// case:undobackmoved#undone]. Forgotten when the pen goes down in a
/// field, a selection is set, the focus is let go, or a character is typed
/// over nothing selected; not by the arrows, nor by a program's own
/// `FldInsert` and `FldDelete` [read out: +$35F3E and its callers;
/// measured: case:undocutmoved#tapped].
#[derive(Debug, Clone, PartialEq, Eq)]
enum Undo {
    /// A Cut: the clipboard's text put back.
    Cut,
    /// Backspaces, the characters they took, the last hundred at most.
    Backspace(Vec<u8>),
    /// A Paste, or a key or a backspace over a selection: where its text
    /// went, how long, none for a backspace, and the text it took the
    /// place of.
    Replaced(u16, u16, Vec<u8>),
}

/// The most characters backspaces keep for Undo [read out: +$35FD6].
const BACKSPACES_KEPT: usize = 100;
/// The selection too long to Cut or Copy, and the System's alert that says
/// so, "Clipboard limit exceeded." [read out: +$36300, +$36368; measured:
/// case:cutlong].
const CLIPBOARD_LIMIT: u16 = 1000;
const CLIPBOARD_ALERT: u16 = 10007;

/// The longest selection a Paste over it keeps for Undo: over a longer
/// one, it asks first [measured: case:pastelimit, 99 kept, 100 asked].
const UNDO_KEPT: u16 = 99;
/// The System's alert it asks with, "This editing operation cannot be
/// undone", OK and Cancel [measured: case:memoundo4#alert].
const UNDO_ALERT: u16 = 10004;

/// A count as clocks are counted.
fn count(n: usize) -> f64 {
    f64::from(u32::try_from(n).unwrap_or(u32::MAX))
}

/// A field's geometry and text, read at once.
struct Shape {
    bounds: [i32; 4],
    font: u8,
    line: i32,
    text: Vec<u8>,
    /// Where each line begins; none where there is no text.
    starts: Vec<usize>,
}

impl Shape {
    fn visible(&self) -> usize {
        (self.bounds[3] / self.line).max(0) as usize
    }

    /// The line an offset is on.
    fn line_of(&self, at: usize) -> usize {
        self.starts
            .iter()
            .rposition(|&start| start <= at)
            .unwrap_or(0)
    }

    /// How long a line that begins at an offset is, broken for the width.
    fn broken_at(&self, start: usize) -> usize {
        let rest = self.text.get(start..).unwrap_or_default();
        font::wrap(usize::from(self.font), rest, self.bounds[2])
    }

    fn line_text(&self, index: usize) -> &[u8] {
        let start = self.starts.get(index).copied().unwrap_or(0);
        let end = self
            .starts
            .get(index + 1)
            .copied()
            .unwrap_or(self.text.len());
        let mut line = &self.text[start.min(end)..end];
        if line.last() == Some(&b'\n') {
            line = &line[..line.len() - 1];
        }
        line
    }
}

/// A field in a font, that cannot be edited, as a form holds it.
pub(super) fn fixed_field(id: u16, [x, y, wide, tall]: [i32; 4], font: u8) -> Vec<u8> {
    let mut field = super::forms::words(&[id, x as u16, y as u16, wide as u16, tall as u16, USABLE]);
    field.resize(40, 0);
    field[FONT as usize] = font;
    field
}

impl Fields {
    /// Another program run: all forgotten but the clipboard.
    pub(super) fn reset(&mut self) {
        *self = Self { clipboard: self.clipboard, ..Self::default() };
    }
}

impl Engine {
    /// `void FldSetUsable(FieldType *fldP, Boolean usable)`: its usable bit,
    /// and nothing drawn or erased, the field drawn as it was [measured:
    /// case:traps36].
    pub(super) fn fld_set_usable(&mut self) -> Answer {
        let field = self.field_arg()?;
        let usable = self.byte(self.cpu.registers.sp() + 4)? & 1 != 0;
        let attr = self.field_attr(field)?;
        self.write16(field + 10, if usable { attr | USABLE } else { attr & !USABLE })
    }

    fn field_arg(&self) -> Result<u32, Stop> {
        self.arg32(0)
    }

    fn kept(&self, field: u32) -> (u16, u16) {
        self.fields.kept.get(&field).copied().unwrap_or((0, 0))
    }

    pub(super) fn insertion(&self, field: u32) -> u16 {
        self.kept(field).0
    }

    fn top_line(&self, field: u32) -> usize {
        usize::from(self.kept(field).1)
    }

    /// A form's field made anew: nothing kept of the one that was there.
    pub(super) fn forget_field(&mut self, field: u32) {
        self.fields.kept.remove(&field);
        self.fields.hidden.remove(&field);
        self.fields.unlaid.remove(&field);
        self.fields.rebound.remove(&field);
        self.fields.laid.remove(&field);
    }

    /// The fields between two places moved with the form they are in: what
    /// is kept of each, kept by where it is now.
    pub(super) fn fields_moved(&mut self, from: u32, to: u32, by: u32) {
        use std::collections::{BTreeMap, BTreeSet};
        fn map<T>(kept: &mut BTreeMap<u32, T>, place: impl Fn(u32) -> u32) {
            *kept = std::mem::take(kept).into_iter().map(|(at, of)| (place(at), of)).collect();
        }
        fn set(kept: &mut BTreeSet<u32>, place: impl Fn(u32) -> u32) {
            *kept = std::mem::take(kept).into_iter().map(place).collect();
        }
        let place = |at: u32| if (from..to).contains(&at) { at.wrapping_add(by) } else { at };
        let fields = &mut self.fields;
        map(&mut fields.kept, place);
        map(&mut fields.upper, place);
        map(&mut fields.column, place);
        map(&mut fields.past_end, place);
        map(&mut fields.offsets, place);
        map(&mut fields.unlaid, place);
        set(&mut fields.hidden, place);
        set(&mut fields.rebound, place);
        set(&mut fields.laid, place);
        fields.locked = std::mem::take(&mut fields.locked).into_iter().map(|(at, of)| (place(at), of)).collect();
    }

    pub(super) fn field_attr(&self, field: u32) -> Result<u16, Stop> {
        self.read16(field + ATTR)
    }

    pub(super) fn set_field_attr(&mut self, field: u32, bit: u16, on: bool) -> Answer {
        let attr = self.field_attr(field)?;
        self.write16(field + ATTR, if on { attr | bit } else { attr & !bit })
    }

    pub(super) fn field_text(&self, field: u32) -> Result<Vec<u8>, Stop> {
        let text = self.read32(field + TEXT)?;
        if text == 0 {
            return Ok(Vec::new());
        }
        let length = self.read16(field + LENGTH)?;
        (0..u32::from(length))
            .map(|index| self.byte(text + index))
            .collect()
    }

    fn shape(&self, field: u32) -> Result<Shape, Stop> {
        if self.fields.unlaid.contains_key(&field) && !self.fields.rebound.contains(&field) {
            return super::fault(
                "a field FldSetTextPtr gave text, its lines not laid out again, but drawn or measured: not measured",
            );
        }
        self.laid_shape(field)
    }

    /// The field's text laid out in lines anew.
    fn laid_shape(&self, field: u32) -> Result<Shape, Stop> {
        let (l, t, w, h) = self.plain_rectangle(field + RECT)?;
        let font = self.byte(field + FONT)?;
        let (_, line) = Self::measured(font, b"")?;
        // To its terminator, whatever length the field keeps [measured:
        // case:fieldagain#shorter, #longer, written through its handle].
        let text = match self.read32(field + TEXT)? {
            0 => Vec::new(),
            _ if self.read16(field + LENGTH)? == 0 => Vec::new(),
            // Of one line, as many as it keeps, a NUL put in among them
            // drawn as any character it has none for [measured:
            // case:fieldnul].
            _ if self.field_attr(field)? & SINGLE_LINE != 0 => self.field_text(field)?,
            at => self.string(at)?,
        };
        let starts = if text.is_empty() {
            Vec::new()
        } else if self.field_attr(field)? & SINGLE_LINE != 0 {
            vec![0]
        } else {
            font::starts(usize::from(font), &text, w).unwrap_or_else(|| {
                // Narrower than a character: every line from there on
                // empty, and begun at it [read out: Palm III ROM 3.0
                // +$344DE; measured: case:tblzoo].
                let mut starts = vec![0];
                let mut at = 0;
                loop {
                    let length = font::wrap(usize::from(font), &text[at..], w);
                    at += length;
                    if length == 0 {
                        break;
                    }
                    starts.push(at);
                }
                starts.extend(std::iter::repeat_n(at, (h / line).max(0) as usize));
                starts
            })
        };
        Ok(Shape {
            bounds: [l, t, w, h],
            font,
            line,
            text,
            starts,
        })
    }

    /// The field's text made this: its block grown to hold it and its
    /// terminator, where the field has one, else one made for it. Typed, a
    /// block too small, or none, grows by sixteen or a fifth of itself,
    /// the more, but no further than the field's most characters and the
    /// terminator [read out: Palm III ROM 3.0 +$354D6; measured:
    /// case:texthandle#typed, case:fieldheap].
    pub(super) fn set_field_text(&mut self, field: u32, text: &[u8], typed: bool) -> Answer {
        self.lay_out(field);
        let mut handle = self.read32(field + HANDLE)?;
        let needed = text.len() as u32 + 1;
        let block = u32::from(self.read16(field + BLOCK)?);
        let size = self.block_to_hold(field, needed, typed)?;
        if let Some(&offset) = self.fields.offsets.get(&field)
            && handle != 0
        {
            if block < needed {
                self.resize_block(field, handle, offset, block, size)?;
            }
            let (chunk, _) = self.handle_chunk(handle)?;
            let at = chunk + offset;
            self.write(at, text)?;
            self.write(at + text.len() as u32, &[0])?;
            self.write32(field + TEXT, at)?;
            return self.write16(field + LENGTH, text.len() as u16);
        }
        if handle == 0 {
            let Some(made) = self.new_handle(0, size)? else {
                // Its handle of nothing is locked [read out: +$3567E].
                return super::fatal("MemoryMgrNew.c", 3970, "Invalid handle");
            };
            handle = made;
            self.write32(field + HANDLE, handle)?;
            self.lock_handle(handle)?;
            self.fields.locked.insert((field, handle));
            self.make_lines(field)?;
            // The first character typed into a field with none makes its
            // text's chunk and its lines', 12,790 and 12,961 clocks more
            // than another (case:fieldtapshift, traced); of one line, which
            // has no lines' chunk, 14,700 (eight of six programs, traced,
            // most within 3,000).
            if typed {
                let single = self.field_attr(field)? & SINGLE_LINE != 0;
                self.cpu.cycles += if single { 14_700 } else { 25_751 };
            }
            self.write16(field + BLOCK, size as u16)?;
        } else if block < needed {
            self.text_sized(field, handle, size)?;
            // Its block grown for a character typed, 26,000 clocks (sixteen
            // in case:todonotekey, traced).
            if typed {
                self.cpu.cycles += 26_000;
            }
            self.write16(field + BLOCK, size as u16)?;
        }
        let (at, _) = self.handle_chunk(handle)?;
        self.write(at, text)?;
        self.write(at + text.len() as u32, &[0])?;
        self.write32(field + TEXT, at)?;
        self.write16(field + LENGTH, text.len() as u16)
    }

    /// A field given its text's chunk and its lines', both made already.
    pub(super) fn give_field_chunks(&mut self, field: u32, text: u32, lines: u32) -> Answer {
        self.write32(field + HANDLE, text)?;
        let (_, room) = self.handle_chunk(text)?;
        self.write16(field + BLOCK, room as u16)?;
        self.lock_handle(text)?;
        self.fields.locked.insert((field, text));
        let at = self.lock_handle(lines)?;
        self.write32(field + LINES, at)
    }

    /// A field of several lines given a chunk for them, where it has none:
    /// four bytes a line it shows, or for none; locked, the program's
    /// [read out: Palm III ROM 3.0 +$33DBA; measured: case:fieldheap].
    /// What it would hold, each line's start and length, is not written.
    fn make_lines(&mut self, field: u32) -> Answer {
        if self.field_attr(field)? & SINGLE_LINE != 0 || self.read32(field + LINES)? != 0 {
            return Ok(());
        }
        let size = (self.whole_lines(field)? * 4).max(4);
        let Some(handle) = self.new_handle(DYNAMIC, size)? else {
            // [read out: +$33DFA; measured: case:unrun7#full].
            return super::fatal("Field.c", 773, "Allocation error");
        };
        let at = self.lock_handle(handle)?;
        self.write(at, &vec![0; size as usize])?;
        self.write32(field + LINES, at)
    }

    /// How many lines a field's rectangle shows whole.
    fn whole_lines(&self, field: u32) -> Result<u32, Stop> {
        let height = i32::from(self.read16(field + RECT + 6)? as i16);
        let (_, line) = Self::measured(self.byte(field + FONT)?, b"")?;
        Ok(u32::try_from(height / line).unwrap_or(0))
    }

    /// A field left with no lines, none it had kept.
    fn no_lines(&mut self, field: u32) -> Answer {
        self.fields.unlaid.remove(&field);
        self.fields.rebound.remove(&field);
        self.fields.laid.remove(&field);
        self.free_lines(field)
    }

    /// A field's lines' chunk freed.
    fn free_lines(&mut self, field: u32) -> Answer {
        let at = self.read32(field + LINES)?;
        if at != 0 {
            self.free(at, "a field's lines")?;
            self.write32(field + LINES, 0)?;
        }
        Ok(())
    }

    /// How big a field's block is made to hold so much.
    fn block_to_hold(&mut self, field: u32, needed: u32, typed: bool) -> Result<u32, Stop> {
        let block = u32::from(self.read16(field + BLOCK)?);
        if !typed || block >= needed {
            return Ok(needed);
        }
        let most = u32::from(self.read16(field + MAX_CHARS)?) + 1;
        Ok((block + (block / 5).max(16)).min(most).max(needed))
    }

    /// Whether a field whose text is a record's can hold so much, asked
    /// before anything of it is changed: where there is no room for the
    /// record grown the system's alert says so, and the text is refused
    /// [read out: Palm III ROM 3.0 +$355CE to +$3563C, +$364BC, +$33892;
    /// measured: case:unrun8#full].
    fn record_grows(&mut self, field: u32, needed: u32, typed: bool) -> Result<bool, Stop> {
        const DM_SEARCH_RECORD: u16 = 0xA2B2;
        const NO_ROOM: u16 = 10013;
        let (handle, block) = (self.read32(field + HANDLE)?, u32::from(self.read16(field + BLOCK)?));
        if handle == 0 || block >= needed {
            return Ok(true);
        }
        let (chunk, whole) = self.handle_chunk(handle)?;
        if self.heap_of(chunk) != Some(STORAGE_HEAP) {
            return Ok(true);
        }
        let size = whole + self.block_to_hold(field, needed, typed)? - block;
        let locked = self.fields.locked.contains(&(field, handle));
        if locked {
            self.unlock_handle(handle)?;
        }
        let grows = self.resize_handle(handle, size)? == 0;
        if grows {
            self.resize_handle(handle, whole)?;
        } else {
            // Asked of the Data Manager too, in vain.
            let out = self.cpu.registers.sp() - 4;
            let index = self.ask(DM_SEARCH_RECORD, &pushed().long(handle).long(out))?.0;
            let reference = self.read32(out)?;
            self.ask(DM_RESIZE_RECORD, &pushed().long(reference).word(index as u16).long(size))?;
        }
        if locked {
            self.lock_handle(handle)?;
        }
        let (chunk, _) = self.handle_chunk(handle)?;
        let offset = self.fields.offsets.get(&field).copied().unwrap_or(0);
        self.write32(field + TEXT, chunk + offset)?;
        if !grows {
            self.alert(NO_ROOM, [0; 3])?;
        }
        Ok(grows)
    }

    /// A field's text's chunk made a size, its lock let go meanwhile. No
    /// room for one of the dynamic heap's is fatal [read out: +$355C0;
    /// measured: case:unrun7#full]; a record's is asked after before
    /// (`record_grows`).
    fn text_sized(&mut self, field: u32, handle: u32, size: u32) -> Answer {
        let locked = self.fields.locked.contains(&(field, handle));
        if locked {
            self.unlock_handle(handle)?;
        }
        let error = self.resize_handle(handle, size)?;
        if locked {
            self.lock_handle(handle)?;
        }
        if error == 0 {
            return Ok(());
        }
        let (chunk, _) = self.handle_chunk(handle)?;
        if self.heap_of(chunk) != Some(DYNAMIC) {
            return super::fault("a record's field given text there is no room for");
        }
        super::fatal("Field.c", 2665, "Memory reallocation error")
    }

    /// A block that begins inside its chunk made another size, what follows
    /// it in the chunk moved with its end.
    fn resize_block(
        &mut self,
        field: u32,
        handle: u32,
        offset: u32,
        block: u32,
        size: u32,
    ) -> Answer {
        let (chunk, whole) = self.handle_chunk(handle)?;
        let after = chunk + offset + block;
        let rest: Vec<u8> = (after..chunk + whole)
            .map(|at| self.byte(at))
            .collect::<Result<_, _>>()?;
        self.text_sized(field, handle, offset + size + rest.len() as u32)?;
        let (chunk, _) = self.handle_chunk(handle)?;
        self.write(chunk + offset + size, &rest)?;
        self.write16(field + BLOCK, size as u16)
    }

    /// A field given text in a chunk from an offset, `size` bytes of it its
    /// block, as `FldSetText` gives it: the text to its terminator, the
    /// insertion point at its end and nothing selected. The chunk locked
    /// while the field has it.
    pub(super) fn set_field_text_at(
        &mut self,
        field: u32,
        handle: u32,
        offset: u32,
        size: u16,
    ) -> Answer {
        self.lay_out(field);
        self.let_go_text(field)?;
        let at = self.lock_handle(handle)? + offset;
        self.fields.locked.insert((field, handle));
        self.fields.offsets.insert(field, offset);
        let mut length = 0;
        while length < size && self.byte(at + u32::from(length))? != 0 {
            length += 1;
        }
        self.write32(field + HANDLE, handle)?;
        self.write32(field + TEXT, at)?;
        self.write16(field + LENGTH, length)?;
        self.write16(field + BLOCK, size)?;
        self.make_lines(field)?;
        if self.has_focus(field)? {
            self.fields.undo = None;
        }
        self.set_selection(field, (length, length))?;
        self.fields.kept.insert(field, (length, 0));
        self.mark_insertion(field, length)
    }

    /// A field's text handed to another as it is, its chunk, the offset in
    /// it and its block, the first left with none, as the keyboard hands
    /// its field's text over and back.
    pub(super) fn hand_field_text(&mut self, from: u32, to: u32) -> Answer {
        let handle = self.read32(from + HANDLE)?;
        let offset = self.fields.offsets.get(&from).copied().unwrap_or(0);
        let block = self.read16(from + BLOCK)?;
        self.release_field_text(from)?;
        if handle == 0 {
            return self.release_field_text(to);
        }
        self.set_field_text_at(to, handle, offset, block)
    }

    /// Whether a field is dirty.
    pub(super) fn field_dirty(&self, field: u32) -> Result<bool, Stop> {
        Ok(self.field_attr(field)? & DIRTY != 0)
    }

    /// A field made dirty, or not.
    pub(super) fn set_field_dirty(&mut self, field: u32, dirty: bool) -> Answer {
        self.set_field_attr(field, DIRTY, dirty)
    }

    /// A field's most characters.
    pub(super) fn field_max_chars(&self, field: u32) -> Result<u16, Stop> {
        self.read16(field + MAX_CHARS)
    }

    /// A field's font.
    pub(super) fn field_font(&self, field: u32) -> Result<u8, Stop> {
        self.byte(field + FONT)
    }

    /// A field's font set, not drawn.
    pub(super) fn set_field_font(&mut self, field: u32, font: u8) -> Answer {
        self.write(field + FONT, &[font])
    }

    /// A field's text let go, not freed: its handle unlocked, and none.
    pub(super) fn release_field_text(&mut self, field: u32) -> Answer {
        self.let_go_text(field)?;
        self.no_lines(field)
    }

    /// As `release_field_text`, its lines' chunk kept for the next.
    pub(super) fn let_go_text(&mut self, field: u32) -> Answer {
        let was = self.read32(field + HANDLE)?;
        if was != 0 && self.fields.locked.remove(&(field, was)) {
            self.unlock_handle(was)?;
        }
        self.fields.offsets.remove(&field);
        self.write32(field + HANDLE, 0)?;
        self.write32(field + TEXT, 0)?;
        self.write16(field + LENGTH, 0)?;
        self.write16(field + BLOCK, 0)?;
        self.set_selection(field, (0, 0))?;
        self.fields.kept.remove(&field);
        self.fields.hidden.remove(&field);
        Ok(())
    }

    /// `void FldGrabFocus(FieldType *fldP)`: the field's, the insertion
    /// point on in it.
    pub(super) fn fld_grab_focus(&mut self) -> Answer {
        let field = self.field_arg()?;
        // Nothing to one that has it [read out: +$367EC].
        if self.has_focus(field)? {
            return Ok(());
        }
        let shift = self.shift_clocks(field, true)?;
        self.focus_field(Some(field), None)?;
        self.shift_if_empty(field)?;
        self.cpu.cycles += shift;
        Ok(())
    }

    /// A field given the focus that shifts itself sets Graffiti's shift:
    /// up where it is empty, beginning a sentence [measured:
    /// case:addredit, a new address's last name; case:datedetails, a new
    /// appointment's description tapped], down where it is not
    /// [measured: case:memograffiti, its trace: `FldGrabFocus` calls
    /// `GrfSetState` on a new memo Memo Pad has begun with "N", and the
    /// next letter is small].
    pub(super) fn shift_if_empty(&mut self, field: u32) -> Answer {
        if !self.takes_focus(field)? {
            return Ok(());
        }
        // Caps lock off, whatever the field [read out: +$36858].
        if self.graffiti[0] {
            self.graffiti[0] = false;
            self.show_graffiti_state(Some(super::forms::CAPS_LOCK), None)?;
        }
        // And the shift, but for one that shifts itself, empty: a program's
        // `GrfSetState` before its form is drawn undone [read out: +$36848
        // to +$3686E; measured: case:corpus/gemhuntkeys].
        let shifts = self.shifts_empty(field)?;
        self.set_upper_shift(shifts)
    }

    /// Whether a field shifts itself and is empty.
    pub(super) fn shifts_empty(&mut self, field: u32) -> Result<bool, Stop> {
        Ok(self.field_attr(field)? & AUTO_SHIFT != 0 && self.field_text(field)?.is_empty())
    }

    /// After a space or a linefeed typed, in a field that shifts by itself,
    /// Graffiti's shift up where a sentence ended before it, any more of the
    /// same between, or the field is empty; caps lock off for it [read out:
    /// +$33710; measured: case:sentenceshift]. A sentence of its mark alone
    /// at the field's start is none [read out: +$33788].
    fn shift_after_typed(&mut self, field: u32) -> Answer {
        if self.field_attr(field)? & AUTO_SHIFT == 0 {
            return Ok(());
        }
        let text = self.field_text(field)?;
        let at = usize::from(self.insertion(field));
        let ends = match text.get(..at).and_then(<[u8]>::last) {
            Some(&blank @ (b' ' | b'\n')) => {
                let before = text[..at].iter().rposition(|&c| c != blank);
                before.is_some_and(|at| at > 0 && matches!(text[at], b'.' | b'!' | b'?'))
            }
            _ => text.is_empty(),
        };
        if ends {
            if self.graffiti[0] {
                self.graffiti[0] = false;
                self.show_graffiti_state(Some(super::forms::CAPS_LOCK), None)?;
            }
            self.set_upper_shift(true)?;
        }
        Ok(())
    }

    /// A field's text compacted, as `FldCompactText` does.
    pub(super) fn compact_field(&mut self, field: u32) -> Answer {
        let handle = self.read32(field + HANDLE)?;
        if handle == 0 {
            return Ok(());
        }
        let size = u32::from(self.read16(field + LENGTH)?) + 1;
        let block = u32::from(self.read16(field + BLOCK)?);
        if block <= size {
            return Ok(());
        }
        if let Some(&offset) = self.fields.offsets.get(&field) {
            self.resize_block(field, handle, offset, block, size)?;
            let (chunk, _) = self.handle_chunk(handle)?;
            return self.write32(field + TEXT, chunk + offset);
        }
        self.text_sized(field, handle, size)?;
        // Where the chunk is after: the field's text, whoever locked it
        // [measured: case:addrdetails, the Address Book's own lock].
        let (at, _) = self.handle_chunk(handle)?;
        self.write32(field + TEXT, at)?;
        self.write16(field + BLOCK, size as u16)
    }

    pub(super) fn selection(&self, field: u32) -> Result<(u16, u16), Stop> {
        Ok((
            self.read16(field + SELECTION_FIRST)?,
            self.read16(field + SELECTION_LAST)?,
        ))
    }

    /// A field's selection set, not drawn.
    pub(super) fn set_field_selection(&mut self, field: u32, range: (u16, u16)) -> Answer {
        self.set_selection(field, range)
    }

    /// Text selected in the field with the focus, its insertion point
    /// off [read out: +$35108, `UpdateInsPt`: a selection, not enabled].
    pub(super) fn set_selection(&mut self, field: u32, (first, last): (u16, u16)) -> Answer {
        self.write16(field + SELECTION_FIRST, first)?;
        self.write16(field + SELECTION_LAST, last)?;
        if self.fields.hidden.contains(&field) {
            self.hidden_at(field, first)?;
        }
        if first != last && self.field_attr(field)? & HAS_FOCUS != 0 {
            self.insertion_enable(false)?;
        }
        Ok(())
    }

    /// Whether the field has text selected.
    fn has_selection(&mut self, field: u32) -> Result<bool, Stop> {
        Ok(self.read16(field + SELECTION_FIRST)? != self.read16(field + SELECTION_LAST)?)
    }

    /// The insertion point put at an offset, its lines scrolled to show it,
    /// and the insertion point moved there where the field has the focus.
    /// Where a line wraps, at the end of the line above, but after a
    /// linefeed [read out: +$34BBA to +$34C2C; measured: case:wrapcursor].
    pub(super) fn set_insertion(&mut self, field: u32, at: u16) -> Answer {
        let shape = self.shape(field)?;
        let end = usize::from(at).min(shape.text.len());
        // Above what is shown, the field is scrolled up only until a line
        // begins at it or before: where one begins at it, on that line
        // [read out: +$34B88; measured: case:underzoo7#7].
        let first = shape.starts.get(self.top_line(field)).copied().unwrap_or(shape.text.len());
        let above = end > first && end.checked_sub(1).is_some_and(|before| shape.text[before] != b'\n');
        self.put_insertion(field, at, above)
    }

    /// The insertion point put where the pen is: on the line it is on
    /// [read out: +$34F64; measured: case:wrapcursor].
    fn insertion_tapped(&mut self, field: u32, at: usize, (_, y): (i32, i32)) -> Answer {
        let shape = self.shape(field)?;
        let row = ((y - shape.bounds[1]) / shape.line).max(0) as usize;
        let above = self.top_line(field) + row < shape.line_of(at);
        self.put_insertion(field, at as u16, above)
    }

    /// The line a field's insertion point is on.
    fn insertion_line(&self, field: u32, shape: &Shape) -> usize {
        let at = self.insertion(field);
        let line = shape.line_of(usize::from(at));
        let begins = shape.starts.get(line) == Some(&usize::from(at));
        if line > 0 && begins && self.fields.upper.get(&field) == Some(&at) { line - 1 } else { line }
    }

    fn put_insertion(&mut self, field: u32, at: u16, above: bool) -> Answer {
        let shape = self.shape(field)?;
        // A field shorter than its line, with none laid out: at its start,
        // whatever is asked, and never scrolled [read out: Palm III ROM
        // 3.0 +$34C78 to +$34CBC; measured: case:fldzoo#0].
        if shape.visible() == 0 && self.field_attr(field)? & SINGLE_LINE == 0 {
            self.fields.kept.insert(field, (0, 0));
            self.fields.hidden.remove(&field);
            self.fields.past_end.remove(&field);
            return if self.has_focus(field)? { self.move_insertion_point(field) } else { Ok(()) };
        }
        let at = at.min(shape.text.len() as u16);
        let mut top = self.top_line(field);
        self.fields.kept.insert(field, (at, top as u16));
        self.fields.hidden.remove(&field);
        self.fields.past_end.remove(&field);
        // Where the first line shown begins it is on that line, though
        // that is past the last too [read out: Palm III ROM 3.0 +$34B90,
        // +$34BC8; measured: case:fieldscroll].
        let first = shape.starts.get(top).copied().unwrap_or(shape.text.len());
        // But an arrow goes to the end of the line above it [read out:
        // +$35376; measured: case:underzoo7#34].
        let on_first = !above && top > 0 && usize::from(at) == first;
        if above {
            self.fields.upper.insert(field, at);
        } else {
            self.fields.upper.remove(&field);
        }
        self.fields.column.remove(&field);
        let line = self.insertion_line(field, &shape);
        let visible = shape.visible().max(1);
        if line < top && !on_first {
            top = line;
        } else if line >= top + visible {
            top = line + 1 - visible;
        }
        self.fields.kept.insert(field, (at, top as u16));
        let attr = self.field_attr(field)?;
        if attr & HAS_FOCUS != 0 {
            self.move_insertion_point(field)?;
            // On again where nothing is selected and it is shown [read
            // out: +$3511E].
            // While a key is handled, once it has been [read out: +$37E70,
            // +$37FF0].
            if attr & VISIBLE != 0 && !self.fields.keying && !self.has_selection(field)? {
                self.insertion_enable(true)?;
            }
        }
        Ok(())
    }

    /// The insertion point put where a field has it: on the last column
    /// of the text before it on its line, on that line
    /// [measured: case:fields#focus, after "Y" 5 wide at 40, 45], no
    /// further than the field's width, on the display: in a form's window
    /// at (2, 2), as much more [measured: case:corpus/dietlog#first]; drawn
    /// again where it is enabled [read out: +$34E6A to +$34EC8]. As high as
    /// it was: only the focus taken and the font set change its height,
    /// though this field's font be another than the last to take it [read
    /// out: Palm III ROM 3.0 +$3680E, +$36F3C; measured: case:fields#XY,
    /// put in a field without the focus, nothing seen of it;
    /// case:fieldheap2, two fields each with the focus].
    fn move_insertion_point(&mut self, field: u32) -> Answer {
        let shape = self.shape(field)?;
        let at = usize::from(self.insertion(field));
        let line = self.insertion_line(field, &shape);
        let start = shape.starts.get(line).copied().unwrap_or(0);
        let before = font::line_width(usize::from(shape.font), &shape.text[start..at]);
        let row = line as i32 - self.top_line(field) as i32;
        let [left, top, width, _] = shape.bounds;
        let (ox, oy) = self.draw_origin()?;
        // Of text wider than the field, at its right edge [measured:
        // case:rightfield#narrow, end].
        let left = left + self.right_by(field, &shape)?;
        let x = (left + (before - 1).min(width)).max(0) + i32::from(ox);
        self.insertion_locate((x as i16, (top + row * shape.line + i32::from(oy)) as i16))
    }

    /// How far right of its left edge a field's text begins: one line
    /// aligned right ends at its right [measured: case:rightfield; read
    /// out: Palm III ROM 3.0 +$34DFE].
    fn right_by(&self, field: u32, shape: &Shape) -> Result<i32, Stop> {
        let attr = self.field_attr(field)?;
        if attr & SINGLE_LINE == 0 || attr & JUSTIFICATION != RIGHT_ALIGN {
            return Ok(0);
        }
        Ok(shape.bounds[2] - font::line_width(usize::from(shape.font), &shape.text))
    }

    // --- drawing ------------------------------------------------------

    /// A field drawn in the draw window, where it is usable: its rectangle
    /// erased, its lines shown, each underlined, gray, where it says so,
    /// and its selection inverted. One drawn and then made not usable
    /// under an erased form is still drawn again as its text changes [read
    /// out: Palm III ROM 3.0 +$361F8, +$36566; measured: case:frmcalls2].
    pub(super) fn draw_field(&mut self, field: u32) -> Answer {
        if self.field_attr(field)? & USABLE == 0 {
            return Ok(());
        }
        self.draw_field_erasing(field)?;
        // Its insertion point at its place, though the field was moved since
        // [read out: Palm III ROM 3.0 +$36240; measured: case:frmcalls3].
        if self.field_attr(field)? & HAS_FOCUS != 0 && self.inspt.enabled {
            self.move_insertion_point(field)?;
        }
        Ok(())
    }

    /// A field drawn. Shown already, drawn again, as many rows as its
    /// whole lines take are erased first: what is below them in it is left
    /// [measured: case:security#again, the Security program's password
    /// verified, a field twenty high of one line of eleven over its
    /// label]. Not shown, nothing is: its lines are drawn over what is
    /// there, as the ROM erases a line only where the field is visible
    /// [read out: Palm III ROM 3.0 +$36220, `FldDrawField`, and +$3347A;
    /// measured: case:corpus/pintcalc#first, the calculator's field at 0,0 over
    /// its modal frame's corner].
    fn draw_field_erasing(&mut self, field: u32) -> Answer {
        let attr = self.field_attr(field)?;
        // Its insertion point taken away while it is drawn, and drawn again
        // after, its blink counted from then [read out: +$3621A, +$3623A].
        let inside = attr & HAS_FOCUS != 0 && self.inspt.enabled;
        if inside {
            self.insertion_enable(false)?;
        }
        self.draw_field_lines(field, attr)?;
        if inside {
            self.insertion_enable(true)?;
        }
        Ok(())
    }

    /// Each line's start and end, from the first drawn: as laid out, or
    /// as `FldSetTextPtr` left them, drawn from the text it gave [measured:
    /// case:fieldtextptr#six, long set].
    fn drawn_lines(&self, field: u32, shape: &Shape) -> Result<(usize, Vec<(usize, usize)>), Stop> {
        if let Some(lines) = self.fields.unlaid.get(&field) {
            let mut spans = Vec::new();
            for &(start, length) in lines.iter().flatten() {
                let (start, end) = (usize::from(start), usize::from(start) + usize::from(length));
                if end > shape.text.len() {
                    return super::fault("a field drawn with lines left longer than its text: not measured");
                }
                spans.push((start, end));
            }
            return Ok((0, spans));
        }
        let end = shape.text.len();
        let spans = (0..shape.starts.len())
            .map(|line| (shape.starts[line], shape.starts.get(line + 1).copied().unwrap_or(end)))
            .collect();
        Ok((self.top_line(field), spans))
    }

    fn draw_field_lines(&mut self, field: u32, attr: u16) -> Answer {
        let shape = self.laid_shape(field)?;
        let (first, spans) = self.drawn_lines(field, &shape)?;
        let [left, top, width, height] = shape.bounds;
        if attr & VISIBLE != 0 {
            // A single line's rows alone, though the field be taller [read
            // out: Palm III ROM 3.0 +$3347A; measured:
            // case:corpus/zdockeys, a check box under the field left].
            let erased = if attr & SINGLE_LINE != 0 {
                height.min(shape.line)
            } else if height < shape.line {
                height
            } else {
                height / shape.line * shape.line
            };
            self.rectangle_in_draw([left, top, width, erased], 0, Mode::Erase)?;
        }
        let mut y = top;
        let mut index = first;
        // A single line drawn though its font be taller than the field,
        // clipped to it: the Calculator's display, 18 high, in the LED
        // font's 19 rows [measured: case:calculator#first]; and only that
        // though the field be taller [measured: case:dialogkeyboard#keyboard,
        // the keyboard's field of a category's name, one line underlined].
        let single = attr & SINGLE_LINE != 0;
        while if single { index == first } else { y + shape.line <= top + height } {
            self.draw_field_line(field, &shape, spans.get(index).copied(), y)?;
            y += shape.line;
            index += 1;
        }
        self.set_field_attr(field, VISIBLE, true)
    }

    /// One line of a field, from a row of the draw window: its text, its
    /// underline and what of it is selected.
    fn draw_field_line(&mut self, field: u32, shape: &Shape, span: Option<(usize, usize)>, y: i32) -> Answer {
        let attr = self.field_attr(field)?;
        let single = attr & SINGLE_LINE != 0;
        let [left, top, width, height] = shape.bounds;
        let (from, to) = self.selection(field)?;
        let mut written = (left, left);
        let mut over = 0;
        if let Some((start, end)) = span {
            let mut text = shape.text[start..end].to_vec();
            if text.last() == Some(&b'\n') {
                text.pop();
            }
            // Not the spaces it ends with, which a right-justified line
            // is not placed by [read out: Palm III ROM 3.0 +$33418 to
            // +$3342E; measured: case:fieldagain#three right given].
            while text.last() == Some(&b' ') {
                text.pop();
            }
            // Right-justified, it ends at the field's right
            // [measured: case:calculator#first], each line where there
            // are more; centered, it is at the left all the same
            // [measured: case:fieldagain#one centered given, #three
            // right given].
            let x = if attr & JUSTIFICATION == RIGHT_ALIGN {
                left + width - font::line_width(usize::from(shape.font), &text)
            } else {
                left
            };
            // A tab's run to its stop from the line's start, the text
            // after it drawn from there [measured:
            // case:keyboardlayouts#numbers].
            let mut run = 0;
            for part in text.split(|&c| c == b'\t') {
                if !part.is_empty() {
                    self.draw_text_within(shape.bounds, shape.font, part, (x + run, y), Ink::Paint)?;
                }
                let wide = font::line_width(usize::from(shape.font), part);
                // Text as wide as the field or wider, the underline past it
                // is drawn from its end back a column, on the field's last
                // [read out: Palm III ROM 3.0 +$33646; measured:
                // case:fieldcalls3].
                let end = x + run + wide;
                over = end - left;
                written = (x, if end - left < width { end } else { end.min(left + width - 1) });
                run = font::tab(run + wide);
            }
        }
        // A single line's underline clipped to the field too, as the
        // ROM's drawing of a line clips a single line's to its bounds
        // [read out: Palm III ROM 3.0 +$334DE]: none, where the
        // field is shorter than its font's line [measured:
        // case:corpus/hmaki#first, HMaki's score, 10 high].
        let row = y + shape.line - 1;
        if attr & UNDERLINED != 0 && (!single || row < top + height) {
            // Of more lines, nothing clips it to the field: text just as
            // wide, its last dot is one past, but right-justified [read out: Palm III ROM 3.0
            // +$3365E; measured: case:tblcalls2].
            self.leave_gray_row();
            let past = i32::from(!single && attr & JUSTIFICATION != RIGHT_ALIGN && over >= width) * (over + 1 - width);
            self.rectangle_in_draw(
                [left, row, width + past, 1],
                0,
                // Its dots on the display's even columns, whatever the
                // row [measured: case:fields#empty, where the fields'
                // lefts are even, and case:todo#first, where To Do's
                // is 25 and its dots begin at 26; and
                // case:corpus/palmerro#first, Palm Error's dialog at
                // 5, its field's dots on the display's even columns].
                // Under the text its characters', their tails left; past
                // it `WinDrawGrayLine`'s, white between [read out: Palm III
                // ROM 3.0 +$33650; measured: case:tableelsewhere#dates and
                // text over black].
                Mode::Dots {
                    text: written,
                    from: (-i32::from(self.draw_origin()?.0), y + shape.line - 1),
                },
            )?;
        }
        // The selection inverted after the underline, which it inverts
        // too [measured: case:fields#selected]; a line's linefeed too,
        // as wide as the font has it [measured: case:memoclip#launch,
        // a memo selected whole].
        if let Some((start, end)) = span {
            self.invert_selected(field, shape, (start, end), (from, to), y)?;
        }
        Ok(())
    }

    /// What of a line from `start` to `end` is selected, inverted.
    fn invert_selected(
        &mut self,
        field: u32,
        shape: &Shape,
        (start, end): (usize, usize),
        (from, to): (u16, u16),
        y: i32,
    ) -> Answer {
        let (from, to) = (usize::from(from).max(start), usize::from(to).min(end));
        if from >= to {
            return Ok(());
        }
        // One line's where its text is, right-justified; of more, as
        // though at the left. Kept to the field's width [read out: Palm
        // III ROM 3.0 +$3577C; measured: case:fieldagain#one right
        // selected, #three right selected].
        let [left, _, width, _] = shape.bounds;
        let by = self.right_by(field, shape)?;
        let x0 = by + font::line_width(usize::from(shape.font), &shape.text[start..from]);
        let x1 = by + font::line_width(usize::from(shape.font), &shape.text[start..to]);
        if x0 <= width {
            let across = x1.min(width) - x0;
            self.rectangle_in_draw([left + x0, y, across, shape.line], 0, Mode::Invert)?;
        }
        Ok(())
    }

    /// A field's selection inverted where it shows, over what is drawn.
    fn invert_selection(&mut self, field: u32) -> Answer {
        let shape = self.laid_shape(field)?;
        let (first, spans) = self.drawn_lines(field, &shape)?;
        let range = self.selection(field)?;
        let mut y = shape.bounds[1];
        for &span in spans.iter().skip(first).take(shape.visible().max(1)) {
            self.invert_selected(field, &shape, span, range, y)?;
            y += shape.line;
        }
        Ok(())
    }

    /// A field drawn again where it is shown.
    pub(super) fn redraw_field(&mut self, field: u32) -> Answer {
        if self.field_attr(field)? & VISIBLE == 0 {
            return Ok(());
        }
        self.draw_field_erasing(field)?;
        Ok(())
    }

    /// `void FldRecalculateField(FieldType *fldP, Boolean redraw)`, as the
    /// Network panel calls it after `FldSetTextHandle`. A field of one
    /// line: nothing, not drawn even when asked. One of more lines, not
    /// scrolled, its text as it was given: nothing changed, and drawn when
    /// asked [measured: case:fieldrecalc]. Its insertion point, where one
    /// is shown, goes to the start of its first line shown, and is off
    /// where it is drawn [read out: Palm III ROM 3.0 +$3677C to +$36794].
    /// Its text changed underneath it, its lines are laid out again, and
    /// the length it keeps is not [measured: case:fieldagain#shorter]; but
    /// not drawn, or scrolled, its lines are those of the text before, or
    /// broken from where they began [read out: +$3677C, +$3422A], which
    /// ours does not keep.
    pub(super) fn fld_recalculate_field(&mut self) -> Answer {
        let field = self.field_arg()?;
        let redraw = self.byte(self.cpu.registers.sp() + 4)? != 0;
        if self.field_attr(field)? & SINGLE_LINE != 0 {
            return Ok(());
        }
        self.make_lines(field)?;
        // Lines `FldSetTextPtr` left: not laid out unless drawn, lines made,
        // none long, where there were none [read out: +$3676E, +$3677C;
        // measured: case:fieldtextptr#six recalculated].
        if let Some(lines) = self.fields.unlaid.get(&field).cloned() {
            if !redraw {
                if lines.is_none() {
                    let visible = self.laid_shape(field)?.visible();
                    self.fields.unlaid.insert(field, Some(vec![(0, 0); visible]));
                }
                return Ok(());
            }
            let rebound = self.fields.rebound.contains(&field);
            self.lay_out(field);
            // Broken again from where its first line begins, though that
            // be within a line of all its text [measured:
            // case:fieldbounds#scrolled, recalculated].
            if rebound {
                let first = lines.iter().flatten().next().map_or(0, |line| line.0);
                let again = self.broken_from(field, first)?;
                self.keep_lines(field, &again)?;
            }
        }
        let text = self.read32(field + TEXT)?;
        let length = if text == 0 { 0 } else { self.string(text)?.len() };
        let changed = length != usize::from(self.read16(field + LENGTH)?);
        if changed && (!redraw || self.top_line(field) != 0) {
            return super::fault("FldRecalculateField of text changed, not drawn or scrolled: the lines before are not kept");
        }
        if !self.fields.past_end.contains_key(&field) && self.insertion_shown(field)? {
            let top = self.top_line(field);
            let start = self.laid_shape(field)?.starts.get(top).copied().unwrap_or(0);
            self.fields.kept.insert(field, (start as u16, top as u16));
        }
        if redraw {
            if self.field_attr(field)? & HAS_FOCUS != 0 {
                self.insertion_enable(false)?;
            }
            self.redraw_field(field)?;
        }
        Ok(())
    }

    /// `void FldDrawField(FieldType *fldP)`.
    pub(super) fn fld_draw_field(&mut self) -> Answer {
        self.draw_field(self.field_arg()?)
    }

    /// `void FldEraseField(FieldType *fldP)`: its rectangle erased, and it
    /// not shown; one not shown or not usable, nothing [read out: Palm III
    /// ROM 3.0 +$3628C].
    pub(super) fn fld_erase_field(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.erase_field(field)
    }

    pub(super) fn erase_field(&mut self, field: u32) -> Answer {
        // Its insertion point taken away first, where it has the focus
        // and is shown [read out: +$362A6].
        let attr = self.field_attr(field)?;
        if attr & VISIBLE == 0 || attr & USABLE == 0 {
            return Ok(());
        }
        if attr & HAS_FOCUS != 0 {
            self.insertion_enable(false)?;
        }
        let (l, t, w, h) = self.plain_rectangle(field + RECT)?;
        self.rectangle_in_draw([l, t, w, h], 0, Mode::Erase)?;
        self.set_field_attr(field, VISIBLE, false)
    }

    // --- text ---------------------------------------------------------

    /// Text put in at the insertion point, or over the selection, which
    /// goes: the insertion point after it, the selection, where there was
    /// one, empty where it began [measured: case:fields#insert]. None where
    /// it would pass the field's limit. A character typed over a selection
    /// goes in as `FldInsert` has it [read out: +$33866].
    fn put_in(&mut self, field: u32, text: &[u8], typed: bool) -> Result<bool, Stop> {
        let place = self.inspt.at;
        let was_top = self.top_line(field);
        let was_line = self.insertion_line(field, &self.shape(field)?);
        let blockless = self.read32(field + HANDLE)? == 0;
        let before = self.laid_shape(field)?;
        let mut whole = self.field_text(field)?;
        let (first, last) = self.selection(field)?;
        let (from, to) = if first < last {
            (usize::from(first), usize::from(last).min(whole.len()))
        } else {
            let at = usize::from(self.insertion(field)).min(whole.len());
            (at, at)
        };
        if whole.len() - (to - from) + text.len() > usize::from(self.read16(field + MAX_CHARS)?) {
            return Ok(false);
        }
        if !self.record_grows(field, (whole.len() - (to - from) + text.len()) as u32 + 1, typed)? {
            return Ok(false);
        }
        self.unselected(field)?;
        // Scrolled out of what is shown, it is brought there first [read
        // out: +$3389E; measured: case:underzoo5#49].
        if typed && first >= last {
            self.insertion_brought(field)?;
        }
        let shown_from = self.top_line(field);
        let begun = (!typed || first < last) && self.begins_at_change(field, from)?;
        whole.splice(from..to, text.iter().copied());
        self.set_field_text(field, &whole, typed)?;
        // Off while the field is drawn, wherever it was, once the text's
        // block holds it [read out: Palm III ROM 3.0 +$36562; measured:
        // case:fieldcalls, case:fieldheap].
        if !typed {
            self.insertion_enable(false)?;
        }
        if begun {
            self.begin_at(field, from)?;
        }
        if first < last {
            self.set_selection(field, (first, first))?;
        }
        // Put in, not typed, where the field must grow, it is told so and
        // the insertion point left where it was [read out: Palm III ROM
        // 3.0 +$365CC to +$365F4; measured: case:fldzoo3#13].
        let after = (from + text.len()) as u16;
        let grows = self.queue_height_changed(field, after)?;
        if !grows {
            self.set_insertion(field, after)?;
        }
        self.set_field_attr(field, DIRTY, true)?;
        // Put in, not typed, the field is drawn again whole, as
        // `FldDrawField` costs, its text wrapped again: 37,000 clocks and
        // 290 a character of it (case:trapcost23, a character put in 10
        // lines of 10 and of 30, anywhere in them); in a field with no text's
        // block, 24,500 more, one made and its lines too (nine fields of
        // four programs, traced, seven within 4,000:
        // `case:corpus/timezonekeys`, `case:corpus/sbattlekeys`). Not shown,
        // and a block made, 47,400 (47,400 to 50,700, six of two programs,
        // traced; with one there, not measured). Typed, `typed_cost`.
        if !typed && blockless && !self.shown(field)? {
            self.spend(47_400.0);
        }
        if typed && self.shown(field)? {
            let cost = self.typed_cost(field, was_line, was_top)?;
            self.spend(cost);
        }
        if !typed && self.shown(field)? {
            // Of one line, less: 28,000 (six fields of two programs, traced,
            // within 4,500).
            let single = self.field_attr(field)? & SINGLE_LINE != 0 && !blockless;
            let wrapped = if single { 28_000.0 } else { 36_550.0 };
            let again = self.field_draw_cost(field)? + wrapped + 290.0 * count(whole.len()) + if blockless { 24_500.0 } else { 0.0 };
            self.spend(again);
            let scrolled = self.scroll_cost(field, was_top)?;
            self.spend(scrolled);
        }
        // Over a selection it is put in as `FldInsert` does, every line
        // drawn [read out: +$33866, +$341CE].
        let mut drawn = false;
        if typed && first >= last && self.top_line(field) >= shown_from {
            let ends = self.typed_at_end(field, usize::from(after))?;
            self.fields.overran = ends && was_line + 1 == shown_from + before.visible() && {
                let start = before.starts.get(was_line).copied().unwrap_or(0).min(from);
                font::line_width(usize::from(before.font), &whole[start..usize::from(after)]) > before.bounds[2]
            };
            drawn = ends
                && self.top_line(field) == shown_from
                && self.insertion_line(field, &self.shape(field)?) == was_line
                && self.draw_typed(field, usize::from(after))?;
            if !drawn {
                // Within its line, the line before is looked at too: a
                // word may go up to it [read out: +$33A42].
                let from = if ends { was_line } else { was_line.saturating_sub(1).max(shown_from) };
                drawn = self.draw_changed(field, &before, shown_from, (from, was_line), 1)?;
                // And then scrolled [read out: +$33A6C, +$33A92].
                if drawn {
                    self.scroll_shown(field, shown_from)?;
                }
            }
        }
        if !drawn {
            self.redraw_field(field)?;
        }
        // Put in, it goes to a field without the focus too [read out: Palm
        // III ROM 3.0 +$365E2; measured: case:fieldbounds#one,
        // case:fieldcalls].
        if grows && typed && first >= last {
            // Typed, it is put after the character, and the field not
            // scrolled to it: hidden till the field has grown [read out:
            // +$33A5C, +$33A92; measured: case:unrun2#six].
            self.point_put(field, after)?;
        } else if grows {
            self.insertion_locate(place)?;
        } else if !typed {
            self.move_insertion_point(field)?;
        }
        // Not grown, it may take fewer lines, a character typed only where
        // it is a space or a tab [read out: +$33A66, +$365CC].
        if !grows && (!typed || matches!(text, b" " | b"\t")) {
            self.queue_height_less(field)?;
        }
        Ok(true)
    }

    /// Whether a character typed, the offset after it given, is the last of
    /// its line, and no linefeed nor tab [read out: Palm III ROM 3.0
    /// +$33956, +$35710].
    fn typed_at_end(&self, field: u32, after: usize) -> Result<bool, Stop> {
        let single = self.field_attr(field)? & SINGLE_LINE != 0;
        let text = self.field_text(field)?;
        let ends = after == text.len() || !single && text[after] == b'\n';
        Ok(ends && !matches!(text[after - 1], b'\n' | b'\t'))
    }

    /// A field of several lines drawn again after a change to its text that
    /// did not scroll it, only in the lines that changed: from one line on,
    /// the insertion point's, and those that begin elsewhere than they did,
    /// those after the insertion point's moved by the change, or are of
    /// another length, to the first after that is as it was. Whether it
    /// was so; not where the first of them begins elsewhere, a word gone up
    /// from it, and the field is to be drawn whole [read out: Palm III ROM
    /// 3.0 +$34364, +$34284, +$33FE0; measured: case:underzoo].
    fn draw_changed(
        &mut self,
        field: u32,
        before: &Shape,
        was_top: usize,
        (from, point): (usize, usize),
        by: isize,
    ) -> Result<bool, Stop> {
        let attr = self.field_attr(field)?;
        if attr & VISIBLE == 0 || attr & SINGLE_LINE != 0 {
            return Ok(false);
        }
        let line_at = |shape: &Shape, line: usize| {
            let end = shape.text.len();
            let start = shape.starts.get(line).copied().unwrap_or(end);
            (start, shape.starts.get(line + 1).copied().unwrap_or(end))
        };
        let shape = self.laid_shape(field)?;
        if from < was_top {
            return Ok(false);
        }
        if line_at(&shape, from).0 != line_at(before, from).0 {
            // The first line shown, it is then shown from the line the word
            // went up to [read out: +$343CE; measured: case:underzoo7#65].
            if from == was_top && was_top > 0 {
                let at = self.insertion(field);
                self.fields.kept.insert(field, (at, was_top as u16 - 1));
                self.set_insertion(field, at)?;
            }
            return Ok(false);
        }
        let inside = attr & HAS_FOCUS != 0 && self.inspt.enabled;
        if inside {
            self.insertion_enable(false)?;
        }
        let [left, top, width, _] = shape.bounds;
        for line in from..was_top + shape.visible() {
            let (start, end) = line_at(&shape, line);
            let (was, was_end) = line_at(before, line);
            let moved = if line > point { by } else { 0 };
            if line != point && was.checked_add_signed(moved) == Some(start) && was_end - was == end - start {
                if line > point {
                    break;
                }
                continue;
            }
            if was_end == was && end == start {
                continue;
            }
            let y = top + (line - was_top) as i32 * shape.line;
            self.rectangle_in_draw([left, y, width, shape.line], 0, Mode::Erase)?;
            self.draw_field_line(field, &shape, Some((start, end)), y)?;
        }
        if inside {
            self.insertion_enable(true)?;
        }
        Ok(true)
    }

    /// What a field shows brought from the line it began with to the one it
    /// now does: a line at a time, what is on the screen of its whole lines
    /// moved, whatever it is, and the line come in drawn [read out: Palm
    /// III ROM 3.0 +$349EE, +$34A88, +$3498C; measured:
    /// case:underzoo3#67].
    fn scroll_shown(&mut self, field: u32, was_top: usize) -> Answer {
        let attr = self.field_attr(field)?;
        let now = self.top_line(field);
        if attr & VISIBLE == 0 || attr & SINGLE_LINE != 0 || now == was_top {
            return Ok(());
        }
        let shape = self.laid_shape(field)?;
        let visible = shape.visible();
        if visible == 0 {
            return Ok(());
        }
        let inside = attr & HAS_FOCUS != 0 && self.inspt.enabled;
        if inside {
            self.insertion_enable(false)?;
        }
        let (_, spans) = self.drawn_lines(field, &shape)?;
        let [left, top, width, _] = shape.bounds;
        let whole = [left, top, width, visible as i32 * shape.line];
        let mut first = was_top;
        while first != now {
            let down = now > first;
            first = if down { first + 1 } else { first - 1 };
            let vacated = self.scroll_bits(whole, u8::from(!down), shape.line)?;
            self.rectangle_in_draw(vacated, 0, Mode::Erase)?;
            let line = if down { first + visible - 1 } else { first };
            let y = top + (line - first) as i32 * shape.line;
            self.draw_field_line(field, &shape, spans.get(line).copied(), y)?;
        }
        if inside {
            self.insertion_enable(true)?;
        }
        Ok(())
    }

    /// A field of lines scrolled to its insertion point, where that is on
    /// none it shows.
    fn insertion_brought(&mut self, field: u32) -> Answer {
        let shape = self.shape(field)?;
        let top = self.top_line(field);
        let shown = top..top + shape.visible().max(1);
        if self.field_attr(field)? & SINGLE_LINE != 0 || shown.contains(&self.insertion_line(field, &shape)) {
            return Ok(());
        }
        self.set_insertion(field, self.insertion(field))?;
        self.scroll_shown(field, top)
    }

    /// A character typed at the end of its line, and fitting there, drawn
    /// alone: what is past it in the field is left, a label under it say.
    /// Whether it was so; else the field is to be drawn again [read out:
    /// Palm III ROM 3.0 +$35710, +$339AA to +$339F4; measured:
    /// case:livezoo4#type].
    fn draw_typed(&mut self, field: u32, after: usize) -> Result<bool, Stop> {
        let attr = self.field_attr(field)?;
        if attr & VISIBLE == 0 || attr & JUSTIFICATION != 0 {
            return Ok(false);
        }
        let shape = self.laid_shape(field)?;
        let key = shape.text[after - 1];
        let line = self.insertion_line(field, &shape);
        let start = shape.starts.get(line).copied().unwrap_or(0);
        let [left, top, width, _] = shape.bounds;
        let font = usize::from(shape.font);
        let wide = font::line_width(font, &shape.text[start.min(after - 1)..after]);
        if wide > width {
            return Ok(false);
        }
        let inside = attr & HAS_FOCUS != 0 && self.inspt.enabled;
        if inside {
            self.insertion_enable(false)?;
        }
        let across = font::line_width(font, &[key]);
        let x = left + wide - across;
        let y = top + (line - self.top_line(field)) as i32 * shape.line;
        self.draw_text(shape.font, &[key], (x, y), Ink::Paint)?;
        if attr & UNDERLINED != 0 {
            self.leave_gray_row();
            let row = y + shape.line - 1;
            self.rectangle_in_draw(
                [x, row, across, 1],
                0,
                Mode::Dots {
                    text: (x, x + across),
                    from: (-i32::from(self.draw_origin()?.0), row),
                },
            )?;
        }
        if inside {
            self.insertion_enable(true)?;
        }
        Ok(true)
    }

    /// What a character typed costs beyond its drawing and the insertion
    /// point's: 45,000 clocks and 620 a character before it on its line,
    /// 16,500 fewer in a field of one line not underlined (case:trapcost46);
    /// gone on to another line, its word with it, 241,000 more and 10,000
    /// a line above, and each line scrolled as `scroll_cost` has it (traced,
    /// case:todonotekey's twelve lines of To Do's note: 7.7 to 8.9 ms a
    /// key along a line, 22 to 28 ms the one that wraps, and 33 to 35 past
    /// the note's last line shown; case:extendedhalves's first period, the
    /// memo scrolled seven lines to it, 108 ms). Before others on its
    /// line, the line is drawn again whole, 5,270 a character (195,000 of
    /// 37: `case:corpus/sortkeys2`, its trace).
    fn typed_cost(&mut self, field: u32, was_line: usize, was_top: usize) -> Result<f64, Stop> {
        let shape = self.shape(field)?;
        let at = usize::from(self.insertion(field));
        let line = self.insertion_line(field, &shape);
        let before = at - shape.starts.get(line).copied().unwrap_or(0).min(at);
        let plain = self.field_attr(field)? & (SINGLE_LINE | UNDERLINED) == SINGLE_LINE;
        let mut clocks = if plain { 28_500.0 } else { 45_000.0 } + 620.0 * count(before);
        if line > was_line {
            clocks += 241_000.0 + 10_000.0 * count(line);
        } else if line < shape.starts.len() {
            // Within its line, the line drawn again whole.
            let chars = shape.line_text(line).len();
            if chars > before {
                clocks += if plain { 26_500.0 } else { 24_000.0 } + 5_270.0 * count(chars);
            }
        }
        if self.top_line(field) != was_top {
            clocks += self.scroll_cost(field, was_top)?;
        }
        Ok(clocks)
    }

    /// What `FldDelete` costs drawing the field again: its line, and where
    /// the lines after it begin elsewhere, them and the one left empty,
    /// to the last shown; 46,000 clocks, 27,000 a line and 5,740 a
    /// character (case:trapcost23: a character taken from 10 lines of 10
    /// and of 30, one line drawn, and the first line and its newline, ten:
    /// traced, `WinDrawChars` each line); 41,500 with no text left (39,198 to
    /// 43,367: `case:corpus/sbattlekeys`, its trace).
    fn delete_cost(&mut self, field: u32, before: &[usize], from: usize, gone: usize) -> Result<f64, Stop> {
        let shape = self.shape(field)?;
        if shape.starts.len() <= 1 && shape.line_text(0).is_empty() {
            return Ok(41_500.0);
        }
        let first = shape.line_of(from);
        let moved = before.len() != shape.starts.len()
            || before
                .iter()
                .zip(&shape.starts)
                .skip(first + 1)
                .any(|(&a, &b)| a.saturating_sub(gone) != b);
        let top = self.top_line(field);
        let bottom = top + shape.visible();
        let last = if moved { (shape.starts.len() + 1).min(bottom) } else { first + 1 };
        let mut clocks = 46_000.0;
        for line in first.max(top)..last.max(first.max(top)) {
            let chars = if line < shape.starts.len() { shape.line_text(line).len() } else { 0 };
            clocks += 27_000.0 + 5_740.0 * count(chars);
        }
        Ok(clocks)
    }

    /// What scrolling a field to its insertion point after text is put in
    /// costs: a line at a time, each 60,000 clocks and 5,740 a character
    /// of the line it brings into sight (memoclip's paste: the field
    /// drawn, then 17 lines scrolled one by one, `WinScrollRectangle` and
    /// the line each, in 23.5 ticks: traced).
    fn scroll_cost(&mut self, field: u32, was_top: usize) -> Result<f64, Stop> {
        let shape = self.shape(field)?;
        let top = self.top_line(field);
        let visible = shape.visible();
        let mut clocks = 0.0;
        for line in (was_top + visible)..(top + visible) {
            let chars = if line < shape.starts.len() { shape.line_text(line).len() } else { 0 };
            clocks += 60_000.0 + 5_740.0 * count(chars);
        }
        Ok(clocks)
    }

    /// What finding the last full page takes, from the text's last line back
    /// to the page's first: at each, its paragraph wrapped again from its
    /// start to the line after, 10,700 a line wrapped (`Sort`'s about text,
    /// 40 wrapped for its page of ten, traced).
    fn paged_back_clocks(shape: &Shape, top: usize) -> f64 {
        let (mut within, mut wrapped) = (0, 0);
        for (line, &start) in shape.starts.iter().enumerate() {
            let begins = start == 0 || shape.text.get(start - 1) == Some(&b'\n');
            within = if begins { 0 } else { within + 1 };
            if line >= top {
                wrapped += within + 2;
            }
        }
        10_700.0 * count(wrapped)
    }

    /// Whether a field is drawn again as it changes.
    fn shown(&self, field: u32) -> Result<bool, Stop> {
        Ok(self.field_attr(field)? & VISIBLE != 0 && self.forms.active != 0)
    }

    /// A field tapped: the system's sound asked for, `GrfFieldChange` and
    /// where in its text the pen is, before its insertion point is on: 56,500
    /// clocks in all from the pen's event, and 37,000 more in one with the
    /// focus already (`pen_in_focused`; 67 taps of 30 programs, traced, the
    /// most within 2,000).
    pub(super) fn spend_entered(&mut self) {
        self.spend(55_000.0);
    }

    /// Clocks passed in the system's own work.
    fn spend(&mut self, clocks: f64) {
        self.cpu.cycles += clocks as u64;
    }

    /// A field of dynamic size whose text now takes more lines or fewer
    /// than it shows: a `fldHeightChangedEvent` queued, one a field, its
    /// new height the lines' and where the insertion point is, for the
    /// program to make room [measured: case:datepaste#pasted, the Date
    /// Book's appointment grown to two lines]; fewer, none.
    /// The same after the keyboard's Done, but fewer lines too: whether the
    /// height is another's [read out: +$47B66; measured:
    /// case:keyboardheight].
    pub(super) fn keyboard_changed_height(&mut self, field: u32, at: u16) -> Result<bool, Stop> {
        if self.field_attr(field)? & DYNAMIC_SIZE == 0 || self.one_line_only(field)? {
            return Ok(false);
        }
        let shape = self.shape(field)?;
        let needed = Self::held_to_most(shape.starts.len().max(1), shape.line);
        if needed == shape.visible() {
            return Ok(false);
        }
        let height = (needed as i32 * shape.line) as i16;
        self.enqueue_height_changed(field, height, at)?;
        Ok(true)
    }

    fn queue_height_changed(&mut self, field: u32, at: u16) -> Result<bool, Stop> {
        if self.field_attr(field)? & DYNAMIC_SIZE == 0 {
            return Ok(false);
        }
        let shape = self.shape(field)?;
        let needed = Self::held_to_most(shape.starts.len().max(1), shape.line);
        let visible = shape.visible();
        // Fewer lines than it shows, nothing: Mail's body, many lines
        // high, typed into [measured: case:mail#body; its trace: each key
        // one `TblHandleEvent`, no height's event].
        if needed <= visible {
            return Ok(false);
        }
        let height = (needed as i32 * shape.line) as i16;
        self.enqueue_height_changed(field, height, at)?;
        Ok(true)
    }

    /// The same where lines it shows are left empty at its end, as text is
    /// taken out: its height the lines left, one at least [read out:
    /// +$348DC; measured: case:tablegrown#shrunk].
    fn queue_height_less(&mut self, field: u32) -> Answer {
        if self.field_attr(field)? & DYNAMIC_SIZE == 0 {
            return Ok(());
        }
        let shape = self.shape(field)?;
        let left = shape.starts.len().saturating_sub(self.top_line(field)).max(1);
        if left >= shape.visible() {
            return Ok(());
        }
        let at = self.insertion(field);
        self.enqueue_height_changed(field, (left as i32 * shape.line) as i16, at)
    }

    /// `void FldSendHeightChangeNotification(const FieldType *fldP, UInt16
    /// pos, Int16 numLines)`: a `fldHeightChangedEvent` queued, its height
    /// the lines times the font's line, its position the one given; one
    /// sent while another for the field waits takes its place [measured:
    /// case:fieldheight].
    pub(super) fn fld_send_height_change_notification(&mut self) -> Answer {
        let field = self.field_arg()?;
        let (at, lines) = (self.arg16(4)?, self.arg16(6)? as i16);
        let line = self.shape(field)?.line;
        let lines = Self::held_to_most(usize::from(lines as u16), line);
        self.enqueue_height_changed(field, (lines as i32 * line) as i16, at)
    }

    /// A `fldHeightChangedEvent` of the field queued, one of the field's
    /// that waits taken out [read out: +$37B88].
    fn enqueue_height_changed(&mut self, field: u32, height: i16, at: u16) -> Answer {
        let id = self.read16(field)?;
        let mut event = [0; EVENT];
        event[..2].copy_from_slice(&FLD_HEIGHT_CHANGED.to_be_bytes());
        event[8..10].copy_from_slice(&id.to_be_bytes());
        event[10..14].copy_from_slice(&field.to_be_bytes());
        event[14..16].copy_from_slice(&height.to_be_bytes());
        event[16..18].copy_from_slice(&at.to_be_bytes());
        self.enqueue_unique(event, field, false)
    }

    /// Text put on the clipboard, then pasted over part of a field's
    /// text, selected for it, as `ClipboardAddItem`, `FldSetSelection` and
    /// `FldPaste` do it: a `fldChangedEvent` queued where it went in
    /// [measured: case:datepaste#pasted, the lookup's result].
    pub(super) fn paste_over(&mut self, field: u32, text: &[u8], (from, to): (u16, u16)) -> Answer {
        self.put_on_clipboard(0, text)?;
        self.fields.undo = None;
        self.set_selection(field, (from, to))?;
        self.field_edit_command(field, EDIT_PASTE)?;
        Ok(())
    }

    /// `void ClipboardAddItem(const ClipboardFormatType format, const
    /// void *ptr, UInt16 length)`: the format's item before freed, and
    /// this copied to a new chunk, of its length, the system's; none, of
    /// no length or no pointer [read out: +$32958; measured: case:calcmenu,
    /// the Calculator's Copy; case:clipboardslots].
    pub(super) fn clipboard_add_item(&mut self) -> Answer {
        let sp = self.cpu.registers.sp();
        let (format, at, length) = (self.byte(sp)?, self.arg32(2)?, self.arg16(6)?);
        let length = if at == 0 { 0 } else { u32::from(length) };
        let item: Vec<u8> = (0..length)
            .map(|index| self.byte(at + index))
            .collect::<Result<_, _>>()?;
        self.put_on_clipboard(format, &item)
    }

    fn put_on_clipboard(&mut self, format: u8, item: &[u8]) -> Answer {
        let slot = usize::from(format);
        let Some(&before) = self.fields.clipboard.get(slot) else {
            return super::fatal("ClipBoard.c", 47, "Invalid clipboard format");
        };
        self.fields.clipboard[slot] = None;
        if let Some((handle, _)) = before {
            self.free_handle(handle)?;
        }
        let Ok(length @ 1..) = u16::try_from(item.len()) else {
            return Ok(());
        };
        let Some(handle) = self.new_handle(DYNAMIC, u32::from(length))? else {
            // Its handle of nothing is locked [read out: +$329BE;
            // measured: case:unrun7#full].
            return super::fatal("MemoryMgrNew.c", 3970, "Invalid handle");
        };
        let (chunk, _) = self.handle_chunk(handle)?;
        self.set_owner(chunk, 0)?;
        self.write(chunk, item)?;
        self.fields.clipboard[slot] = Some((handle, length));
        Ok(())
    }

    /// The clipboard's text, as its chunk has it now.
    fn clipboard_text(&self) -> Result<Vec<u8>, Stop> {
        let Some((handle, length)) = self.fields.clipboard[0] else {
            return Ok(Vec::new());
        };
        let (chunk, _) = self.handle_chunk(handle)?;
        (0..u32::from(length)).map(|index| self.byte(chunk + index)).collect()
    }

    /// `MemHandle ClipboardGetItem(const ClipboardFormatType format,
    /// UInt16 *length)`: the chunk of the format's item, a program's or
    /// what a field's Cut or Copy put there, and its length [read out:
    /// +$32A5C; measured: case:calcmenu, the Calculator's Paste;
    /// case:clipboardslots]; none and a length of 0 where there is none
    /// [measured: case:clipboardempty].
    pub(super) fn clipboard_get_item(&mut self) -> Answer {
        let sp = self.cpu.registers.sp();
        let (format, length) = (self.byte(sp)?, self.arg32(2)?);
        let Some(&item) = self.fields.clipboard.get(usize::from(format)) else {
            return super::fatal("ClipBoard.c", 100, "Invalid clipboard format");
        };
        let (handle, long) = item.unwrap_or((0, 0));
        if length != 0 {
            self.write16(length, long)?;
        }
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    fn take_out(&mut self, field: u32, from: usize, to: usize) -> Answer {
        let was_top = self.top_line(field);
        let before = self.laid_shape(field)?;
        let mut whole = self.field_text(field)?;
        let to = to.min(whole.len());
        let from = from.min(to);
        // The line the insertion point is put on, as it was laid out
        // [read out: +$366BC; +$33CC8, a line up from its start].
        let point = before.line_of(from);
        self.unselected(field)?;
        let begun = self.begins_at_change(field, from)?;
        whole.drain(from..to);
        self.set_field_text(field, &whole, false)?;
        if begun {
            self.begin_at(field, from)?;
        }
        self.set_insertion(field, from as u16)?;
        self.set_field_attr(field, DIRTY, true)?;
        if begun || self.top_line(field) != was_top || !self.draw_changed(field, &before, was_top, (point, point), -((to - from) as isize))? {
            self.redraw_field(field)?;
        }
        self.queue_height_less(field)
    }

    /// The selection inverted back, as the text changes or is no longer
    /// selected: not all of the field may be drawn again, and a single
    /// line's is as tall as its font, where what is drawn after is only as
    /// the field [read out: Palm III ROM 3.0 +$35BB8, +$36662, +$364E8;
    /// measured: case:fieldcalls, case:underzoo].
    fn unselected(&mut self, field: u32) -> Answer {
        if self.field_attr(field)? & VISIBLE == 0 || !self.has_selection(field)? {
            return Ok(());
        }
        self.invert_selection(field)
    }

    /// Whether a change made at an offset has the field show from its line
    /// on: where that is above what it shows, or its insertion point is
    /// hidden [read out: Palm III ROM 3.0 +$36586, +$3668E; measured:
    /// case:fieldcalls].
    fn begins_at_change(&self, field: u32, from: usize) -> Result<bool, Stop> {
        if self.field_attr(field)? & SINGLE_LINE != 0 {
            return Ok(false);
        }
        let shape = self.laid_shape(field)?;
        let first = shape.starts.get(self.top_line(field)).copied().unwrap_or(0);
        Ok(from < first || self.fields.hidden.contains(&field))
    }

    /// A field shown from the line an offset is on.
    fn begin_at(&mut self, field: u32, from: usize) -> Answer {
        let line = self.laid_shape(field)?.line_of(from);
        let at = self.insertion(field);
        self.fields.kept.insert(field, (at, line as u16));
        Ok(())
    }

    /// Text put in a field as `FldInsert` does, by Paste and Undo too:
    /// whether any was.
    fn insert_text(&mut self, field: u32, text: &[u8]) -> Result<bool, Stop> {
        let attr = self.field_attr(field)?;
        if text.is_empty() || attr & EDITABLE == 0 {
            return Ok(false);
        }
        let keying = std::mem::replace(&mut self.fields.keying, true);
        let put = self.put_in(field, text, false);
        self.fields.keying = keying;
        if !put? {
            return Ok(false);
        }
        // The insertion point turned on last, where that shows [read out:
        // Palm III ROM 3.0 +$365FE; measured: case:fieldheap].
        self.insertion_enable(attr & VISIBLE != 0)?;
        self.queue_field_changed(field)?;
        Ok(true)
    }

    /// `Boolean FldInsert(FieldType *fldP, const Char *insertChars, UInt16
    /// insertLen)`: false where the field cannot be edited or the text
    /// would pass its limit; else a `fldChangedEvent` queued, one a field
    /// [measured: case:fields#focus, the events waiting].
    pub(super) fn fld_insert(&mut self) -> Answer {
        let field = self.field_arg()?;
        let at = self.arg32(4)?;
        let length = self.arg16(8)?;
        let text: Vec<u8> = (0..u32::from(length))
            .map(|index| self.byte(at + index))
            .collect::<Result<_, _>>()?;
        let done = self.insert_text(field, &text)?;
        self.cpu.registers.d[0] = u32::from(done);
        Ok(())
    }

    /// `void FldSendChangeNotification(const FieldType *fldP)`: a
    /// `fldChangedEvent` queued, one of the field's that waits taken out
    /// [read out: +$37ADC; measured: case:uniqueevents#sent].
    pub(super) fn fld_send_change_notification(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.queue_field_changed(field)
    }

    pub(super) fn queue_field_changed(&mut self, field: u32) -> Answer {
        let id = self.read16(field)?;
        let mut event = [0; EVENT];
        event[..2].copy_from_slice(&FLD_CHANGED.to_be_bytes());
        event[8..10].copy_from_slice(&id.to_be_bytes());
        event[10..14].copy_from_slice(&field.to_be_bytes());
        self.enqueue_unique(event, field, false)
    }

    /// `void FldDelete(FieldType *fldP, UInt16 start, UInt16 end)`: the
    /// insertion point where the text went, the selection empty where it
    /// began [read out: Palm III ROM 3.0 +$35BB8; measured:
    /// case:fields#insert, case:fieldagain#one centered deleted]; a `fldChangedEvent` queued, one a
    /// field has replaced: the Address Book's lookup takes its word out so,
    /// letter by letter, as nothing matches [measured:
    /// case:datelookup#lookup]. Of a field with no text of its own, nothing
    /// at all [read out: Palm III ROM 3.0 +$36648; measured:
    /// case:fieldvisible].
    pub(super) fn fld_delete(&mut self) -> Answer {
        let field = self.field_arg()?;
        let (from, to) = (self.arg16(4)?, self.arg16(6)?);
        if self.read32(field + TEXT)? == 0 {
            return Ok(());
        }
        // Nothing is erased in its first half, of 41,000 clocks or more
        // [measured: case:corpus/sbattlekeys#p4, 1,600 clocks into it, traced].
        self.pictures_within(20_000)?;
        let before = self.shape(field)?.starts;
        let (first, _) = self.selection(field)?;
        self.unselected(field)?;
        self.set_selection(field, (first, first))?;
        // The insertion point off while it is taken out and the field drawn,
        // where it has the focus [read out: Palm III ROM 3.0 +$3666E,
        // +$36706; measured: case:fieldheap].
        let focused = self.field_attr(field)? & HAS_FOCUS != 0;
        if focused {
            self.insertion_enable(false)?;
        }
        let keying = std::mem::replace(&mut self.fields.keying, true);
        let taken = self.take_out(field, usize::from(from), usize::from(to));
        self.fields.keying = keying;
        taken?;
        if focused {
            self.move_insertion_point(field)?;
            self.insertion_enable(self.field_attr(field)? & VISIBLE != 0)?;
        }
        if self.shown(field)? && from < to {
            let gone = usize::from(to - from);
            let clocks = self.delete_cost(field, &before, usize::from(from), gone)?;
            self.spend(clocks);
        }
        self.queue_field_changed(field)
    }

    /// `void FldSetTextPtr(FieldType *fldP, Char *textP)`: its text, not
    /// copied and not drawn [measured: case:fields#read only]; a field of
    /// more than one line keeps the lines it had, not laid out for it
    /// [measured: case:fieldtextptr].
    pub(super) fn fld_set_text_ptr(&mut self) -> Answer {
        let field = self.field_arg()?;
        let text = self.arg32(4)?;
        if self.field_attr(field)? & SINGLE_LINE == 0 && !self.fields.unlaid.contains_key(&field) {
            let lines = if self.fields.laid.contains(&field) || !self.field_text(field)?.is_empty() {
                Some(self.laid_lines(field)?)
            } else {
                None
            };
            self.fields.unlaid.insert(field, lines);
        }
        self.fields.rebound.remove(&field);
        let length = if text == 0 {
            0
        } else {
            self.string(text)?.len()
        };
        self.write32(field + TEXT, text)?;
        self.write16(field + LENGTH, length as u16)?;
        self.write16(field + BLOCK, if text == 0 { 0 } else { length as u16 + 1 })?;
        self.set_selection(field, (0, 0))?;
        self.fields.kept.insert(field, (0, 0));
        self.fields.hidden.remove(&field);
        Ok(())
    }

    /// The field laid out for its text again: the lines `FldSetTextPtr`
    /// left gone.
    fn lay_out(&mut self, field: u32) {
        self.fields.unlaid.remove(&field);
        self.fields.rebound.remove(&field);
        self.fields.laid.insert(field);
    }

    /// The lines shown as the field has them laid out, each one's start
    /// and length.
    fn laid_lines(&self, field: u32) -> Result<Vec<(u16, u16)>, Stop> {
        let shape = self.laid_shape(field)?;
        let (top, end) = (self.top_line(field), shape.text.len());
        Ok((top..top + shape.visible())
            .map(|line| match shape.starts.get(line) {
                Some(&start) => {
                    let next = shape.starts.get(line + 1).copied().unwrap_or(end);
                    (start as u16, (next - start) as u16)
                }
                None => (end as u16, 0),
            })
            .collect())
    }

    /// `Char *FldGetTextPtr(const FieldType *fldP)`: nil before it has text.
    pub(super) fn fld_get_text_ptr(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.read32(self.field_arg()? + TEXT)?;
        Ok(())
    }

    /// `MemHandle FldGetTextHandle(const FieldType *fldP)`.
    pub(super) fn fld_get_text_handle(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.read32(self.field_arg()? + HANDLE)?;
        Ok(())
    }

    fn answer_word(&mut self, offset: u32) -> Answer {
        self.cpu.registers.d[0] = u32::from(self.read16(self.field_arg()? + offset)?);
        Ok(())
    }

    /// `UInt16 FldGetTextLength(const FieldType *fldP)`.
    pub(super) fn fld_get_text_length(&mut self) -> Answer {
        self.answer_word(LENGTH)
    }

    /// `UInt16 FldGetTextAllocatedSize(const FieldType *fldP)`: the text
    /// and its terminator [measured: case:fields#insert].
    pub(super) fn fld_get_text_allocated_size(&mut self) -> Answer {
        self.answer_word(BLOCK)
    }

    /// `void FldSetTextAllocatedSize(FieldType *fldP, UInt16
    /// allocatedSize)`: the size kept, the chunk as it is [read out:
    /// +$37A66; measured: case:uniqueevents#size].
    pub(super) fn fld_set_text_allocated_size(&mut self) -> Answer {
        self.write16(self.field_arg()? + BLOCK, self.arg16(4)?)
    }

    /// `UInt16 FldGetMaxChars(const FieldType *fldP)`.
    pub(super) fn fld_get_max_chars(&mut self) -> Answer {
        self.answer_word(MAX_CHARS)
    }

    /// `void FldSetMaxChars(FieldType *fldP, UInt16 maxChars)`: kept, the
    /// text as it is [measured: case:mail#new, Mail's new message].
    pub(super) fn fld_set_max_chars(&mut self) -> Answer {
        let field = self.field_arg()?;
        let most = self.arg16(4)?;
        self.set_field_max_chars(field, most)
    }

    /// `FontID FldGetFont(const FieldType *fldP)`.
    pub(super) fn fld_get_font(&mut self) -> Answer {
        self.cpu.registers.d[0] = u32::from(self.byte(self.field_arg()? + FONT)?);
        Ok(())
    }

    /// `void FldSetFont(FieldType *fldP, FontID fontID)`: drawn again, and
    /// the insertion point at the selection's start
    /// [measured: case:fields#insert, "font set"].
    pub(super) fn fld_set_font(&mut self) -> Answer {
        let field = self.field_arg()?;
        let font = self.byte(self.cpu.registers.sp() + 4)?;
        if font == self.byte(field + FONT)? {
            return Ok(());
        }
        // Its text wrapped again, it shows the line its first shown line
        // begins on, no further than its last full page; its insertion
        // point as after any scroll [read out: Palm III ROM 3.0 +$36DF2;
        // measured: case:fieldcalls4].
        let (at, had) = (self.insertion(field), self.insertion_turned_on(field)?);
        let old = self.laid_shape(field)?;
        let from = old.starts.get(self.top_line(field)).copied().unwrap_or(0);
        if had {
            self.insertion_enable(false)?;
        }
        self.lay_out(field);
        self.write(field + FONT, &[font])?;
        if self.field_attr(field)? & VISIBLE != 0 {
            self.rectangle_in_draw(old.bounds, 0, Mode::Erase)?;
        }
        self.linefeed_looked_for(field)?;
        // Its lines' chunk another [read out: +$36E6C].
        if self.read32(field + LINES)? != 0 {
            self.free_lines(field)?;
            self.make_lines(field)?;
        }
        let shape = self.shape(field)?;
        let top = shape.line_of(from).min(shape.starts.len().saturating_sub(shape.visible()));
        self.fields.kept.insert(field, (at, top as u16));
        self.redraw_field(field)?;
        if self.field_attr(field)? & HAS_FOCUS != 0 {
            self.insertion_height(shape.line as i16);
        }
        self.insertion_restored(field, had, at)
    }

    /// The clocks `FldSetFont` takes of a field with text and no lines
    /// kept, a single line's: where its first begins is read through the
    /// nil pointer to them, the word at 0, and the linefeed before that
    /// looked for back through what memory there is, up to 64 KB. The
    /// device comes on one some fifteen ticks back, in the heap's free
    /// memory, left by what ran before; that byte is not kept here, only
    /// where it was in the one program measured [read out: Palm III ROM 3.0 +$36E58, +$34522, eleven
    /// words a byte; measured: case:corpus/calconvekeys2, traced].
    fn linefeed_looked_for(&mut self, field: u32) -> Answer {
        const CLOCKS_A_BYTE: u64 = 44;
        const LEFT_THERE: u32 = 0x3D60;
        let text = self.read32(field + TEXT)?;
        if text == 0 || self.read32(field + LINES)? != 0 {
            return Ok(());
        }
        let from = self.read16(0)?;
        let looked = (0..u32::from(from).saturating_sub(1))
            .rev()
            .take_while(|&at| text + at != LEFT_THERE && self.byte(text + at).is_ok_and(|byte| byte != b'\n'))
            .count();
        self.cpu.cycles += looked as u64 * CLOCKS_A_BYTE;
        // Long enough for a picture to be asked for meanwhile, the field
        // erased.
        self.spent();
        self.pictures_taken(Some(self.events.ticks))
    }

    /// `void FldGetSelection(const FieldType *fldP, UInt16 *startPosition,
    /// UInt16 *endPosition)`.
    pub(super) fn fld_get_selection(&mut self) -> Answer {
        let (first, last) = self.selection(self.field_arg()?)?;
        self.write16(self.arg32(4)?, first)?;
        self.write16(self.arg32(8)?, last)
    }

    /// `void FldSetSelection(FieldType *fldP, UInt16 startPosition, UInt16
    /// endPosition)`: drawn again, the selection inverted; the insertion
    /// point left [measured: case:fields#insert].
    pub(super) fn fld_set_selection(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.fields.undo = None;
        self.select_text(field, (self.arg16(4)?, self.arg16(6)?))
    }

    pub(super) fn select_text(&mut self, field: u32, (from, to): (u16, u16)) -> Answer {
        // Where the field shows, the selection before inverted back and
        // this one inverted, nothing else drawn [read out: Palm III ROM
        // 3.0 +$36916; measured: case:drawelsewhere#FldSetSelection].
        if self.field_attr(field)? & VISIBLE == 0 {
            return self.set_selection(field, (from, to));
        }
        // The insertion point off meanwhile where it has the focus, so
        // drawn again if something was drawn over it [read out: +$3693C;
        // measured: case:fieldcalls5].
        if self.has_focus(field)? {
            self.insertion_enable(false)?;
        }
        self.invert_selection(field)?;
        self.set_selection(field, (from.min(to), from.max(to)))?;
        self.invert_selection(field)?;
        if from == to && self.has_focus(field)? {
            self.insertion_enable(true)?;
        }
        Ok(())
    }

    /// `UInt16 FldGetInsPtPosition(const FieldType *fldP)`: past the
    /// text's end where `FldSetInsertionPoint` put it so [measured:
    /// case:fldinsertion].
    pub(super) fn fld_get_ins_pt_position(&mut self) -> Answer {
        let field = self.field_arg()?;
        let at = self.insertion(field);
        let at = match self.fields.past_end.get(&field) {
            Some(&(given, kept)) if kept == at => given,
            _ => at,
        };
        self.cpu.registers.d[0] = u32::from(at);
        Ok(())
    }

    /// `void FldSetInsertionPoint(FieldType *fldP, UInt16 pos)`: the
    /// insertion point put as given, past the text's end too; the
    /// selection made empty there; not scrolled to, and the focus left as
    /// it is [measured: case:fldinsertion]. Past the end, it is
    /// at the end for a key, a letter or a backspace, and for what is
    /// drawn, though `FldGetInsPtPosition` gives it as it was put and the
    /// selection stays there [measured: case:fldpast]; `FldInsert` there
    /// never returns on the reference, and ours puts its text at the end.
    pub(super) fn fld_set_insertion_point(&mut self) -> Answer {
        let (field, at) = (self.field_arg()?, self.arg16(4)?);
        self.point_put(field, at)
    }

    /// The insertion point put as `FldSetInsertionPoint` puts it.
    pub(super) fn point_put(&mut self, field: u32, at: u16) -> Answer {
        // One not shown is hidden, the field not scrolled to it [read out:
        // Palm III ROM 3.0 +$37114 to +$3715C; measured: case:fieldcalls].
        // The point is off meanwhile, and on again only where it was and is
        // shown [read out: +$370FE, +$37142; measured: case:fieldheap].
        let had = self.insertion_turned_on(field)?;
        if had {
            self.insertion_enable(false)?;
        }
        self.set_selection(field, (at, at))?;
        if !self.offset_shown(field, at)? {
            return self.hidden_at(field, at);
        }
        let keying = std::mem::replace(&mut self.fields.keying, true);
        let set = self.set_insertion(field, at);
        self.fields.keying = keying;
        set?;
        if had { self.insertion_enable(true) } else { Ok(()) }
    }

    /// `void FldSetInsPtPosition(FieldType *fldP, UInt16 pos)`: scrolled
    /// to, the selection kept [measured: case:fldinsertion].
    pub(super) fn fld_set_ins_pt_position(&mut self) -> Answer {
        let field = self.field_arg()?;
        let was = self.top_line(field);
        self.fields.past_end.remove(&field);
        // Turned on after only where it was on before [read out: Palm III
        // ROM 3.0 +$37078, +$370A8; measured: case:fieldbounds#focus].
        let off = self.fields.keying || !self.inspt.enabled;
        let keying = std::mem::replace(&mut self.fields.keying, off);
        let set = self.set_insertion(field, self.arg16(4)?);
        self.fields.keying = keying;
        set?;
        // Its lines scrolled on the screen too, the focus not its [measured:
        // case:fieldagain#at 100].
        self.scroll_shown(field, was)
    }

    /// `Boolean FldDirty(const FieldType *fldP)`.
    pub(super) fn fld_dirty(&mut self) -> Answer {
        let dirty = self.field_attr(self.field_arg()?)? & DIRTY != 0;
        self.cpu.registers.d[0] = u32::from(dirty);
        Ok(())
    }

    /// `void FldGetBounds(const FieldType *fldP, RectangleType *rect)`.
    pub(super) fn fld_get_bounds(&mut self) -> Answer {
        let (l, t, w, h) = self.plain_rectangle(self.field_arg()? + RECT)?;
        self.write_rectangle(self.arg32(4)?, [l, t, w, h])
    }

    /// `void FldSetBounds(FieldType *fldP, const RectangleType *rect)`:
    /// as `set_field_bounds`.
    pub(super) fn fld_set_bounds(&mut self) -> Answer {
        let field = self.field_arg()?;
        let (l, t, w, h) = self.plain_rectangle(self.arg32(4)?)?;
        self.set_field_bounds(field, [l, t, w, h])
    }

    /// A field's rectangle set. The lines it has stay as they are broken,
    /// though it is wider; each more it now shows is broken after them,
    /// and drawn, where the field shows, in the draw window. Nothing else
    /// is drawn, nor what it was erased. The insertion point goes with
    /// the field that has the focus [read out: Palm III ROM 3.0 +$369D0;
    /// measured: case:fieldbounds; case:datepaste#pasted, a table's
    /// field grown].
    pub(super) fn set_field_bounds(&mut self, field: u32, bounds: [i32; 4]) -> Answer {
        let single = self.field_attr(field)? & SINGLE_LINE != 0;
        let mut lines = match self.fields.unlaid.get(&field) {
            _ if single => None,
            Some(lines) => lines.clone(),
            None if self.fields.laid.contains(&field) || !self.field_text(field)?.is_empty() => {
                Some(self.laid_lines(field)?)
            }
            None => None,
        };
        let shown = self.whole_lines(field)?;
        self.write_rectangle(field + RECT, bounds)?;
        // Its lines' chunk as many as it shows [read out: +$36A00].
        let (at, now) = (self.read32(field + LINES)?, self.whole_lines(field)?);
        if at != 0 && now != shown {
            let Some(handle) = self.handle_of(at)? else {
                return super::fault("a field's lines with no handle");
            };
            self.unlock_handle(handle)?;
            if self.resize_handle(handle, now * 4)? != 0 {
                return super::fault("a field's lines with no room: not measured");
            }
            let at = self.lock_handle(handle)?;
            self.write32(field + LINES, at)?;
        }
        if let Some(lines) = &mut lines {
            self.more_lines(field, lines)?;
            if let Some(kept) = self.fields.unlaid.get_mut(&field) {
                *kept = Some(lines.clone());
            } else {
                self.keep_lines(field, lines)?;
            }
        }
        if self.field_attr(field)? & HAS_FOCUS == 0 {
            return Ok(());
        }
        if self.insertion_shown(field)? {
            return self.move_insertion_point(field);
        }
        // Out of sight, it is kept at the first line's start.
        let (x, y) = self.draw_origin()?;
        let (x, y) = (bounds[0] - 1 + i32::from(x), bounds[1] + i32::from(y));
        self.insertion_locate((x.max(0) as i16, y as i16))
    }

    /// A field's lines kept as they are, where laying it out again from its
    /// text's start would break them elsewhere; the first of them its top.
    fn keep_lines(&mut self, field: u32, lines: &[(u16, u16)]) -> Answer {
        if self.laid_lines(field)? == *lines {
            return Ok(());
        }
        let first = lines.first().map_or(0, |line| usize::from(line.0));
        let top = self.laid_shape(field)?.line_of(first);
        self.set_top_line(field, top);
        if self.laid_lines(field)? != *lines {
            self.fields.rebound.insert(field);
            self.fields.unlaid.insert(field, Some(lines.to_vec()));
        }
        Ok(())
    }

    /// The lines a field shows, broken from an offset on.
    fn broken_from(&self, field: u32, start: u16) -> Result<Vec<(u16, u16)>, Stop> {
        let shape = self.laid_shape(field)?;
        let mut start = usize::from(start);
        Ok((0..shape.visible())
            .map(|_| {
                let length = shape.broken_at(start);
                let line = (start as u16, length as u16);
                start += length;
                line
            })
            .collect())
    }

    /// A field's lines made as many as it shows: those past its last let
    /// go, or more broken from where they end, each drawn where it shows.
    fn more_lines(&mut self, field: u32, lines: &mut Vec<(u16, u16)>) -> Answer {
        let shape = self.laid_shape(field)?;
        lines.truncate(shape.visible());
        let [left, top, width, _] = shape.bounds;
        let attr = self.field_attr(field)?;
        while lines.len() < shape.visible() {
            let start = lines.last().map_or(0, |&(start, length)| usize::from(start + length));
            let length = shape.broken_at(start);
            if attr & VISIBLE != 0 {
                let y = top + lines.len() as i32 * shape.line;
                let tall = shape.line - i32::from(attr & UNDERLINED != 0);
                self.rectangle_in_draw([left, y, width, tall], 0, Mode::Erase)?;
                self.draw_field_line(field, &shape, Some((start, start + length)), y)?;
            }
            lines.push((start as u16, length as u16));
        }
        Ok(())
    }

    /// `void FldSetDirty(FieldType *fldP, Boolean dirty)`.
    pub(super) fn fld_set_dirty(&mut self) -> Answer {
        let field = self.field_arg()?;
        let dirty = self.byte(self.cpu.registers.sp() + 4)? & 1 != 0;
        self.set_field_attr(field, DIRTY, dirty)
    }

    // --- lines --------------------------------------------------------

    /// `UInt16 FldGetVisibleLines(const FieldType *fldP)`.
    pub(super) fn fld_get_visible_lines(&mut self) -> Answer {
        let shape = self.shape(self.field_arg()?)?;
        self.cpu.registers.d[0] = shape.visible() as u32;
        Ok(())
    }

    /// Lines held to as many as a field is ever made: as tall as eleven of
    /// the standard font, eleven high each [read out: Palm III ROM 3.0
    /// +$33E8C; measured: case:fieldvisible#at its end, #ten lines].
    fn held_to_most(lines: usize, line: i32) -> usize {
        lines.min((11 * 11 / line.max(1)) as usize)
    }

    /// `Boolean FldMakeFullyVisible(FieldType *fldP)`, as
    /// `made_fully_visible` [measured: case:fieldvisible; case:mail#body,
    /// Mail's new message, a line in a field of one].
    pub(super) fn fld_make_fully_visible(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.cpu.registers.d[0] = u32::from(self.made_fully_visible(field)?);
        Ok(())
    }

    /// A field of dynamic size and more than one line, its text's end
    /// below its last line shown: a `fldHeightChangedEvent` queued for all
    /// its text's lines, unless it is as tall as a field may be, eleven
    /// lines of the standard font; whether it was [read out: Palm III ROM
    /// 3.0 +$37BC8, +$33E8C; measured: case:fieldvisible]. Done as the pen
    /// goes down in one, which is not followed then [read out: +$380C8;
    /// measured: case:tablestatic#no longer].
    pub(super) fn made_fully_visible(&mut self, field: u32) -> Result<bool, Stop> {
        let attr = self.field_attr(field)?;
        if attr & DYNAMIC_SIZE == 0 || attr & SINGLE_LINE != 0 {
            return Ok(false);
        }
        let shape = self.shape(field)?;
        let shown = shape.visible();
        let needed = Self::held_to_most(shape.starts.len(), shape.line);
        if self.top_line(field) + shown >= shape.starts.len() || shown >= needed {
            return Ok(false);
        }
        let height = (needed as i32 * shape.line) as i16;
        let at = self.insertion(field);
        self.enqueue_height_changed(field, height, at)?;
        Ok(true)
    }

    /// The lines shown that have text, from the first shown.
    fn lines_shown(&self, field: u32, shape: &Shape) -> usize {
        shape
            .starts
            .len()
            .saturating_sub(self.top_line(field))
            .min(shape.visible())
    }

    /// `UInt16 FldGetNumberOfBlankLines(const FieldType *fldP)`.
    pub(super) fn fld_get_number_of_blank_lines(&mut self) -> Answer {
        let field = self.field_arg()?;
        // Of one line, which has no table of them, as many as it is high
        // [read out: Palm III ROM 3.0 +$37C8C; measured: case:fieldcalls].
        if self.field_attr(field)? & SINGLE_LINE != 0 {
            self.cpu.registers.d[0] = self.laid_shape(field)?.visible() as u32;
            return Ok(());
        }
        if let Some(lines) = self.fields.unlaid.get(&field).cloned() {
            let shape = self.laid_shape(field)?;
            // From the last line up, those of no length; one fewer where a
            // line has length and the text ends in a linefeed; all where
            // the field has no lines [read out: +$37C8C, +$37CA8;
            // measured: case:fieldtextptr].
            let blank = match lines {
                None => shape.visible(),
                Some(lines) => {
                    let blank = lines.iter().rev().take_while(|line| line.1 == 0).count();
                    if blank == 0 || blank == lines.len() {
                        blank
                    } else if shape.text.is_empty() {
                        return super::fault("FldGetNumberOfBlankLines of lines left long, no text: not measured");
                    } else {
                        blank - usize::from(shape.text.last() == Some(&b'\n'))
                    }
                }
            };
            self.cpu.registers.d[0] = blank as u32;
            return Ok(());
        }
        let shape = self.shape(field)?;
        self.cpu.registers.d[0] = (shape.visible() - self.lines_shown(field, &shape)) as u32;
        Ok(())
    }

    /// `UInt16 FldGetTextHeight(const FieldType *fldP)`: the lines shown
    /// that have text, one where none has [measured: case:fields#lines],
    /// the empty line after a linefeed at the end not among them; none,
    /// where a field that keeps a length has no text to lay out [read out:
    /// Palm III ROM 3.0 +$377D6; measured: case:fieldagain#empty].
    pub(super) fn fld_get_text_height(&mut self) -> Answer {
        let field = self.field_arg()?;
        if let Some(lines) = self.fields.unlaid.get(&field).cloned() {
            let shape = self.laid_shape(field)?;
            // One line where there is no text; else the lines from the
            // first that have length, and all where the field has no
            // lines, as the reference reads them from its memory's start
            // [read out: +$377C6, +$377EA; measured: case:fieldtextptr, of
            // six, three and twelve lines].
            let count = if shape.text.is_empty() {
                1
            } else {
                lines.map_or(shape.visible(), |lines| {
                    lines.iter().take_while(|line| line.1 != 0).count()
                })
            };
            self.cpu.registers.d[0] = (count as i32 * shape.line) as u32;
            return Ok(());
        }
        let shape = self.shape(field)?;
        let shown = self.lines_shown(field, &shape);
        // The empty line after a linefeed that ends the text, shown, not
        // counted [measured: case:scrollvalues#inserted].
        let last_empty = shape.starts.last() == Some(&shape.text.len())
            && !shape.text.is_empty()
            && self.top_line(field) + shown == shape.starts.len();
        let gone = shape.text.is_empty() && self.read16(field + LENGTH)? != 0;
        let mut lines = if gone { 0 } else { (shown - usize::from(last_empty)).max(1) };
        // As many lines looked at as the field would show in the font the
        // program has set, not the field's: past the field's, what lies
        // after them in memory, a chunk's header, taken as lines too, and
        // none where the field shows none [read out: Palm III ROM 3.0
        // +$377DE, +$33E60; measured: case:fldzoo#3, #16, #54].
        if !shape.text.is_empty() && self.field_attr(field)? & SINGLE_LINE == 0 {
            let (_, line) = Self::measured(self.font, b"")?;
            let looked = (shape.bounds[3] / line).max(0) as usize;
            if shape.visible() == 0 {
                lines = 0;
            } else if lines == shape.visible() {
                let table = self.read32(field + LINES)?;
                while table != 0 && lines < looked && self.read16(table + 4 * lines as u32 + 2)? != 0 {
                    lines += 1;
                }
            }
            lines = lines.min(looked);
        }
        let lines = lines as i32;
        self.cpu.registers.d[0] = (lines * shape.line) as u32;
        Ok(())
    }

    /// `UInt16 FldGetScrollPosition(const FieldType *fldP)`: where the first
    /// line shown begins.
    pub(super) fn fld_get_scroll_position(&mut self) -> Answer {
        let field = self.field_arg()?;
        let shape = self.shape(field)?;
        let top = self.top_line(field);
        // Scrolled past the last line, the text's end [measured:
        // case:fieldscroll].
        let position = match shape.starts.get(top) {
            Some(&start) => start,
            None if top > 0 => shape.text.len(),
            None => 0,
        };
        self.cpu.registers.d[0] = position as u32;
        Ok(())
    }

    /// `Boolean FldScrollable(const FieldType *fldP, WinDirectionType
    /// direction)`: up, a line above those shown; down, one below.
    pub(super) fn fld_scrollable(&mut self) -> Answer {
        let field = self.field_arg()?;
        let down = self.byte(self.cpu.registers.sp() + 4)? != 0;
        // One of a line is not [read out: Palm III ROM 3.0 +$3760C;
        // measured: case:fieldcalls].
        if self.field_attr(field)? & SINGLE_LINE != 0 {
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        let shape = self.shape(field)?;
        let top = self.top_line(field);
        let can = if shape.visible() == 0 {
            false
        } else if down {
            shape.starts.len() > top + shape.visible()
        } else {
            top > 0
        };
        self.cpu.registers.d[0] = u32::from(can);
        Ok(())
    }

    /// `void FldGetScrollValues(const FieldType *fldP, UInt16 *scrollPosP,
    /// UInt16 *textHeightP, UInt16 *fieldHeightP)`: in lines.
    pub(super) fn fld_get_scroll_values(&mut self) -> Answer {
        let field = self.field_arg()?;
        let shape = self.shape(field)?;
        // One more where the top line follows a linefeed; where it
        // follows a line wrapped, its own [measured: case:scrollvalues,
        // and case:fields#lines].
        // Scrolled past the last line, the last line's [measured:
        // case:fieldscroll].
        let top = self.top_line(field).min(shape.starts.len().saturating_sub(1));
        let start = shape.starts.get(top).copied().unwrap_or(0);
        let after_linefeed = start > 0 && shape.text.get(start - 1) == Some(&b'\n');
        self.write16(self.arg32(4)?, (top + usize::from(after_linefeed)) as u16)?;
        self.write16(self.arg32(8)?, shape.starts.len() as u16)?;
        self.write16(self.arg32(12)?, shape.visible() as u16)?;
        // Every line of its text wrapped to count them, in its own font
        // [read out: +$38A1A; case:todonotekey, traced: 0.053 of a tick a
        // line].
        let font = std::mem::replace(&mut self.font, shape.font);
        let clocks = self.lines_clocks(&shape.text, &shape.starts, shape.bounds[2]);
        self.font = font;
        self.spend(4_000.0 + f64::from(clocks?));
        Ok(())
    }

    /// `void FldScrollField(FieldType *fldP, UInt16 linesToScroll,
    /// WinDirectionType direction)`: drawn again. Down a line, it goes
    /// while the top line has text, past the last full page too, leaving
    /// lines blank [measured: case:fields#lines, case:fieldscroll]; down
    /// more, no further than the last full page, and never up from past
    /// it [measured: case:fieldscroll].
    pub(super) fn fld_scroll_field(&mut self) -> Answer {
        let field = self.field_arg()?;
        let lines = self.arg16(4)?;
        let down = self.byte(self.cpu.registers.sp() + 6)? != 0;
        let was = self.top_line(field);
        self.scroll_field(field, lines, down)?;
        let clocks = self.scrolled_clocks(field, was, lines)?;
        self.cpu.cycles += clocks as u64;
        Ok(())
    }

    /// What `FldScrollField` takes past drawing the field again: 3,400 with
    /// nothing to scroll; by one, the lines moved and the one come into
    /// sight drawn; by more, each line's start found, 3,600 (case:trapcost37).
    fn scrolled_clocks(&self, field: u32, was: usize, asked: u16) -> Result<f64, Stop> {
        let top = self.top_line(field);
        let moved = top.abs_diff(was);
        if moved == 0 || self.field_attr(field)? & VISIBLE == 0 {
            return Ok(3_400.0 + 3_600.0 * count(moved));
        }
        if asked != 1 {
            return Ok(3_600.0 * count(moved) + 5_300.0);
        }
        let shape = self.shape(field)?;
        let come = if top > was { top + shape.visible().max(1) - 1 } else { top };
        let chars = if come < shape.starts.len() { shape.line_text(come).len() } else { 0 };
        Ok(65_000.0 + 5_740.0 * count(chars))
    }

    /// What a field scrolled a page, or to a position, spends drawing
    /// itself again: as `FldDrawField` does (Memo Pad's memos of eleven
    /// lines and To Do's note, 1,890,000 to 2,170,000 clocks each, traced:
    /// case:scrollpress, case:todonotekey).
    fn field_scrolled(&mut self, field: u32) -> Answer {
        if self.field_attr(field)? & VISIBLE != 0 {
            let clocks = self.field_draw_cost(field)?;
            self.cpu.cycles += clocks as u64;
        }
        Ok(())
    }

    /// A field's top line, the lines it shows, and the lines of its text.
    pub(super) fn field_lines(&self, field: u32) -> Result<(usize, usize, usize), Stop> {
        let shape = self.shape(field)?;
        Ok((self.top_line(field), shape.visible(), shape.starts.len()))
    }

    /// A field scrolled as `FldScrollField` scrolls it, and drawn again.
    pub(super) fn scroll_field(&mut self, field: u32, lines: u16, down: bool) -> Answer {
        if self.field_attr(field)? & SINGLE_LINE != 0 {
            return Ok(());
        }
        let had = self.insertion_turned_on(field)?;
        let (at, top) = self.kept(field);
        let top = if down {
            let shape = self.shape(field)?;
            let (total, visible) = (shape.starts.len(), shape.visible());
            if lines == 1 {
                if usize::from(top) < total { top + 1 } else { top }
            } else {
                let last_page = total.saturating_sub(visible) as u16;
                top.max(top.saturating_add(lines).min(last_page))
            }
        } else {
            top.saturating_sub(lines)
        };
        let was = self.top_line(field);
        self.fields.kept.insert(field, (at, top));
        if had {
            self.insertion_enable(false)?;
        }
        // By more than a line, however few it moves, all of it drawn again
        // [read out: +$375A6; measured: case:scrollpress]; by one, the
        // rest moved and one line drawn [read out: +$37496, +$374C0].
        // And what is selected of the line come in inverted; up from the
        // text's start none comes in, and that of the first is inverted
        // back all the same [read out: +$349FE, +$374AA; measured:
        // case:underzoo5#68].
        if lines == 1 {
            self.scroll_shown(field, was)?;
            if !down && was == 0 && self.field_attr(field)? & VISIBLE != 0 {
                let shape = self.laid_shape(field)?;
                let range = self.selection(field)?;
                if let Some(&span) = self.drawn_lines(field, &shape)?.1.first() {
                    self.invert_selected(field, &shape, span, range, shape.bounds[1])?;
                }
            }
        } else if usize::from(top) != was {
            self.redraw_field(field)?;
            self.field_scrolled(field)?;
        }
        self.insertion_restored(field, had, at)
    }

    /// The field with the focus's insertion point as its lines now are:
    /// on where its line is shown and nothing is selected, off where not
    /// [read out: +$350F8 to +$35138, `UpdateInsPt`; measured:
    /// case:keyboardpage2#top, the keyboard's field scrolled to its top,
    /// the insertion point at its end not drawn].
    fn update_insertion(&mut self, field: u32) -> Answer {
        let attr = self.field_attr(field)?;
        if attr & HAS_FOCUS == 0 {
            return Ok(());
        }
        if self.insertion_shown(field)? && !self.has_selection(field)? {
            self.move_insertion_point(field)?;
            if attr & VISIBLE != 0 {
                self.insertion_enable(true)?;
            }
            Ok(())
        } else {
            self.insertion_enable(false)
        }
    }

    /// `Int16 FldWordWrap(const Char *chars, Int16 maxWidth)`: as
    /// `FntWordWrap`, in the font text is drawn in.
    pub(super) fn fld_word_wrap(&mut self) -> Answer {
        let text = self.string(self.arg32(0)?)?;
        let width = i32::from(self.arg16(4)? as i16);
        self.cpu.registers.d[0] = font::wrap(self.font()?, &text, width) as u32;
        Ok(())
    }

    /// `UInt16 FldCalcFieldHeight(const Char *chars, UInt16
    /// stringWidth)`: the lines the text takes, one at least; a nil
    /// pointer's is one, low memory not read [measured: case:lowmem#lines].
    pub(super) fn fld_calc_field_height(&mut self) -> Answer {
        let text = match self.arg32(0)? {
            0 => Vec::new(),
            at => self.string(at)?,
        };
        let width = i32::from(self.arg16(4)?);
        let lines =
            font::starts(self.font()?, &text, width).map_or(1, |s| s.len().max(1));
        self.cpu.registers.d[0] = lines as u32;
        Ok(())
    }

    // --- focus, keys and the pen ----------------------------------------

    /// A field given the focus, or none: the insertion point on in it, or
    /// off, where it was [measured: case:fields#focus].
    pub(super) fn focus_field(&mut self, field: Option<u32>, before: Option<u32>) -> Answer {
        // One that has it already, as Look Up does while the list beside it
        // has the form's, left as it is, its insertion point turning on
        // [read out: +$367EC; measured: case:tablefocus].
        if (before.is_none() || before == field)
            && let Some(field) = field
            && self.has_focus(field)?
        {
            return Ok(());
        }
        // One that has it not lets go of nothing, an insertion point another
        // left on still on [read out: Palm III ROM 3.0 +$36894; measured:
        // case:fldzoo3#59].
        if let Some(before) = before
            && self.has_focus(before)?
        {
            self.fields.undo = None;
            let shown = self.insertion_shown(before)?;
            self.set_field_attr(before, INS_PT_VISIBLE, shown)?;
            self.set_field_attr(before, HAS_FOCUS, false)?;
            self.insertion_enable(false)?;
            // A shortcut begun ended, its stroke's character left [read
            // out: +$368B6, `GrfFieldChange`; measured: case:shortcutends].
            self.events.graffiti.field_changed();
            self.spend(CHANGED_CLOCKS);
            // Graffiti's shift goes with the focus where a field set it,
            // caps lock with it [measured: case:addrdelete#listed,
            // case:expensewho#back]; one written stays, and the extended
            // shift [read out: +$1FD8A; measured: case:shiftleft].
            if self.graffiti_auto {
                self.graffiti[0] = false;
                self.set_upper_shift(false)?;
            }
        }
        // None given one that is not usable or cannot be edited [read out:
        // +$367D8; measured: case:showfocus, one hidden].
        if let Some(field) = field
            && self.takes_focus(field)?
        {
            self.set_field_attr(field, HAS_FOCUS, true)?;
            self.events.graffiti.field_taken();
            // As tall as its font's line, whatever is selected [read out:
            // Palm III ROM 3.0 +$3680E; measured: case:fieldcalls2].
            let (_, line) = Self::measured(self.field_font(field)?, b"")?;
            self.insertion_height(line as i16);
            // Put and turned on where it is on a line shown and nothing is
            // selected, turned on where the field is shown [read out:
            // Palm III ROM 3.0 +$36814 to +$3683A; measured:
            // case:fieldbounds#focus].
            if self.insertion_shown(field)? && !self.has_selection(field)? {
                self.move_insertion_point(field)?;
                if self.field_attr(field)? & VISIBLE != 0 {
                    self.insertion_enable(true)?;
                }
            }
            // The punctuation shift goes as a field takes the focus
            // [measured: case:addrpunct#edit, a tap in the Address View, then
            // the edit view: the next tap the shift again, no period].
            // Its dot goes with it [measured: case:indicatorleft#dot gone].
            if self.events.graffiti.punctuation.take().is_some() {
                self.show_graffiti_state(Some(super::forms::PUNCTUATION_SHIFT), None)?;
            }
            // The extended shift's mark, left by the field before, goes
            // too: `FldGrabFocus` sets the state [measured:
            // case:extendedleft, its trace: `GrfSetState`].
            if self.events.graffiti.extended_shown {
                self.show_graffiti_state(None, None)?;
            }
        }
        Ok(())
    }

    /// Whether a field has the focus, as `FldGrabFocus` marks it.
    pub(super) fn has_focus(&self, field: u32) -> Result<bool, Stop> {
        Ok(self.field_attr(field)? & HAS_FOCUS != 0)
    }

    /// Whether `FldGrabFocus` gives a field the focus.
    pub(super) fn takes_focus(&self, field: u32) -> Result<bool, Stop> {
        Ok(self.field_attr(field)? & (USABLE | EDITABLE) == USABLE | EDITABLE)
    }

    /// Whether a character is one a numeric field does not take.
    fn not_numeric(&self, field: u32, key: u8) -> Result<bool, Stop> {
        if self.field_attr(field)? & NUMERIC == 0 || key.is_ascii_digit() {
            return Ok(false);
        }
        Ok(key != self.decimal_point()? || self.field_text(field)?.contains(&key))
    }

    /// Whether a field takes no linefeed and no tab typed: of one line, or
    /// right-aligned.
    fn one_line_only(&self, field: u32) -> Result<bool, Stop> {
        let attr = self.field_attr(field)?;
        Ok(attr & SINGLE_LINE != 0 || attr & JUSTIFICATION == RIGHT_ALIGN)
    }

    /// A `keyDownEvent` to a field: none with the command key [read out:
    /// +$37E5E; measured: case:readonlykeys#command 120].
    pub(super) fn field_key_event(&mut self, field: u32, event: u32) -> Result<bool, Stop> {
        if self.read16(event + 12)? & 0x0008 != 0 {
            return Ok(false);
        }
        self.field_key(field, self.read16(event + 8)?)
    }

    /// A key, to the field with the focus: text put in, a backspace taking
    /// the character before, the arrows moving the insertion point; the
    /// selection left as it is, and no `fldChangedEvent` queued
    /// [measured: case:fields#focus] but where the lines scroll.
    pub(super) fn field_key(&mut self, field: u32, key: u16) -> Result<bool, Stop> {
        // None in a field not editable, the Calculator's display one [read
        // out: +$37E50; measured: case:readonlykeys].
        if self.field_attr(field)? & (USABLE | EDITABLE) != USABLE | EDITABLE {
            return Ok(false);
        }
        self.insertion_enable(false)?;
        self.fields.keying = true;
        let handled = self.key_put_in(field, key);
        self.fields.keying = false;
        let handled = handled?;
        // Whatever the key, its insertion point taken away and drawn again,
        // lit, where the field is shown and nothing is selected; a field
        // without the focus given it [read out: +$37E70, +$37FC4; measured:
        // case:linefeedblink].
        if self.field_attr(field)? & VISIBLE != 0 && !self.has_selection(field)? {
            if self.has_focus(field)? {
                self.move_insertion_point(field)?;
                self.insertion_enable(true)?;
            } else {
                self.focus_field(Some(field), None)?;
                self.shift_if_empty(field)?;
            }
        }
        Ok(handled)
    }

    /// An arrow character: the insertion point a line up or down, its
    /// column kept past a shorter line's end, or a column left or right,
    /// from a line's end to the next one's start, though it wraps there and
    /// the offset is the same; nothing past the text's either end, nor up
    /// or down in a field of one line. With text selected, to its start, up
    /// or left, or its end, and the selection empty at its start; and first
    /// back to where the selection is, scrolled away [read out: +$35246 to
    /// +$35428; measured: case:arrowkeys].
    fn arrow_key(&mut self, field: u32, key: u16) -> Answer {
        let shape = self.shape(field)?;
        if shape.text.is_empty() {
            return Ok(());
        }
        let (first, last) = self.selection(field)?;
        let backward = key == UP_ARROW || key == LEFT_ARROW;
        // What was selected inverted back, and no more [read out: +$35276,
        // +$35BB8; measured: case:underzoo5#36].
        if first != last {
            self.unselected(field)?;
            self.set_selection(field, (first, first))?;
            let top = self.top_line(field);
            self.set_insertion(field, if backward { first } else { last })?;
            return self.scroll_shown(field, top);
        }
        self.insertion_brought(field)?;
        let top = self.top_line(field);
        let line = self.insertion_line(field, &shape);
        let at = self.insertion(field);
        let start = |line: usize| shape.starts.get(line).copied().unwrap_or(0);
        let length = |line: usize| {
            let end = shape.starts.get(line + 1).copied().unwrap_or(shape.text.len());
            let feed = end > start(line) && shape.text[end - 1] == b'\n';
            end - start(line) - usize::from(feed)
        };
        let column = match self.fields.column.get(&field) {
            Some(&(kept, column)) if kept == at => column,
            _ => usize::from(at) - start(line),
        };
        let below = (line + 1 < shape.starts.len()).then_some(line + 1);
        let to = match key {
            UP_ARROW => line.checked_sub(1).map(|above| (above, column)),
            DOWN_ARROW => below.map(|below| (below, column)),
            LEFT_ARROW if column > 0 => Some((line, column - 1)),
            LEFT_ARROW => line.checked_sub(1).map(|above| (above, length(above))),
            _ if column < length(line) => Some((line, column + 1)),
            _ => below.map(|below| (below, 0)),
        };
        let Some((line, column)) = to else {
            return Ok(());
        };
        let to = start(line) + column.min(length(line));
        self.put_insertion(field, to as u16, shape.starts.get(line + 1) == Some(&to))?;
        self.scroll_shown(field, top)?;
        if column > length(line) {
            self.fields.column.insert(field, (to as u16, column));
        }
        Ok(())
    }

    /// What a key does to an editable field's text, and whether it is one a
    /// field handles.
    fn key_put_in(&mut self, field: u32, key: u16) -> Result<bool, Stop> {
        let at = self.insertion(field);
        let shown = self.shown_with_scroll_bar(field)?;
        let (mut inserted, mut overran) = (false, false);
        // A character or a backspace over a selection too long to keep
        // for Undo asks first, as a Paste does: Cancel leaves all as it
        // was, OK goes on and leaves nothing to undo [measured:
        // case:keylimit].
        let (first, last) = self.selection(field)?;
        let keeps = last - first <= UNDO_KEPT;
        // A character typed with the insertion point hidden brings it back
        // and tells of it [read out: +$3389E to +$338B0, +$33AB8].
        let moves = matches!(key, 0x08 | UP_ARROW | DOWN_ARROW | LEFT_ARROW | RIGHT_ARROW);
        let brought = first == last && !moves && typed(key) && self.fields.hidden.contains(&field);
        if !keeps && (key == BACKSPACE || typed(key)) {
            self.alert(UNDO_ALERT, [0; 3])?;
            if self.cpu.registers.d[0] != 0 {
                return Ok(true);
            }
        }
        match key {
            BACKSPACE => {
                if first < last {
                    // Undo puts back what it took [measured:
                    // case:keylimit, over 50].
                    let replaced = self
                        .field_text(field)?
                        .get(usize::from(first)..usize::from(last))
                        .unwrap_or_default()
                        .to_vec();
                    self.fields.undo =
                        keeps.then_some(Undo::Replaced(first, 0, replaced));
                    self.unselected(field)?;
                    self.set_selection(field, (first, first))?;
                    // Hidden though the insertion point be, the field is
                    // not drawn whole for it, as `FldDelete` has it [read
                    // out: +$33B6C; measured: case:penzoo3#42].
                    let shape = self.laid_shape(field)?;
                    if shape.starts.get(self.top_line(field)).is_some_and(|&start| start <= usize::from(first)) {
                        self.fields.hidden.remove(&field);
                    }
                    self.take_out(field, usize::from(first), usize::from(last))?;
                } else if at > 0 {
                    // Undo puts back what backspaces one after another took,
                    // wherever each was [measured: case:memoundo2#unerased,
                    // two; case:undobackmoved#undone, arrows between].
                    let taken = self.field_text(field)?[usize::from(at - 1)];
                    let mut text = match self.fields.undo.take() {
                        Some(Undo::Backspace(text)) => text,
                        _ => Vec::new(),
                    };
                    text.insert(0, taken);
                    text.truncate(BACKSPACES_KEPT);
                    self.fields.undo = Some(Undo::Backspace(text));
                    // [read out: +$33C06.]
                    self.insertion_brought(field)?;
                    self.take_out(field, usize::from(at - 1), usize::from(at))?;
                }
                // With no key waiting, it shifts as a space does, the field
                // emptied or back to a sentence's start [read out: +$37F6A;
                // measured: case:memocatmerge#cleared, a category's name
                // backspaced away; #typed, keys still to come, none;
                // case:backspaceshift].
                if self.key_queue_empty() {
                    self.shift_after_typed(field)?;
                }
            }
            UP_ARROW | DOWN_ARROW | LEFT_ARROW | RIGHT_ARROW => self.arrow_key(field, key)?,
            // A linefeed or a tab, in a field of one line or a right-aligned
            // one, nothing [read out: +$37F34; measured: case:fieldkeys].
            // But a linefeed shifts as one put in does [read out: +$37F52;
            // measured: case:sentenceshift; an empty field of Find's].
            0x09 | 0x0A if self.one_line_only(field)? => {
                if key == 0x0A {
                    self.shift_after_typed(field)?;
                }
            }
            // In a numeric field, a character but a digit or its first
            // decimal point, a beep [read out: +$37EA6; measured:
            // case:fieldkeys].
            key if key >= 0x20 && typed(key) && self.not_numeric(field, key as u8)? => {}
            key if typed(key) => {
                // Keys typed leave nothing to undo [measured:
                // case:memoundo#undone, its trace: FldUndo sounds], but
                // for one over a selection, which Undo puts back
                // [measured: case:memoundo3#untyped, its trace].
                // A selection past the text, left by a program that
                // changed the text itself, Calculator's display's, none.
                let replaced = self
                    .field_text(field)?
                    .get(usize::from(first)..usize::from(last))
                    .unwrap_or_default()
                    .to_vec();
                self.fields.undo = None;
                self.fields.overran = false;
                if self.field_attr(field)? & EDITABLE != 0 && self.put_in(field, &[key as u8], true)? {
                    // At the end of the last line shown and too wide for
                    // it, a space say, it is counted in that line twice,
                    // and taken for a scrolling [read out: +$33998,
                    // +$33A34 to +$33A40, +$33AAC; measured:
                    // case:memozoo16#47].
                    overran = self.fields.overran && self.field_attr(field)? & HAS_SCROLL_BAR != 0;
                    if !replaced.is_empty() {
                        inserted = true;
                        if keeps {
                            self.fields.undo = Some(Undo::Replaced(first, 1, replaced));
                        }
                    }
                }
                if key == 0x20 || key == 0x0A {
                    self.shift_after_typed(field)?;
                }
            }
            _ => return Ok(false),
        }
        // Its lines scrolled, a `fldChangedEvent` queued, for the program's
        // scroll bar, only where the field says it has one [measured:
        // case:memoundo#undone, Memo Pad's, its trace; case:tabzoo#39, a
        // table's field, which has none, as its row grows].
        // Over a selection, `FldInsert` puts it in, which always queues one
        // [read out: +$33866, +$365FA; measured: case:memoretyped].
        if brought || inserted || overran || self.scroll_bar_moved(field, shown)? {
            self.queue_field_changed(field)?;
        }
        Ok(true)
    }

    /// Where the lines a field shows begin and end, and its text's length,
    /// where it has a scroll bar.
    fn shown_with_scroll_bar(&self, field: u32) -> Result<Option<[usize; 3]>, Stop> {
        if self.field_attr(field)? & HAS_SCROLL_BAR == 0 {
            return Ok(None);
        }
        let shape = self.shape(field)?;
        let start = |line: usize| shape.starts.get(line).copied().unwrap_or(shape.text.len());
        let top = self.top_line(field);
        Ok(Some([start(top), start(top + shape.visible()), shape.text.len()]))
    }

    /// Whether a key has changed which of its text a field with a scroll
    /// bar shows, but by the characters put in or taken out [read out:
    /// +$33A98, +$33D7A; measured: case:memolinefeed].
    fn scroll_bar_moved(&self, field: u32, before: Option<[usize; 3]>) -> Result<bool, Stop> {
        let (Some([start, end, length]), Some([now, now_end, now_length])) = (before, self.shown_with_scroll_bar(field)?)
        else {
            return Ok(false);
        };
        Ok(length != now_length && (start != now || end + now_length != now_end + length))
    }

    /// The pen put down in a field: the insertion point at the character
    /// boundary nearest it, on the line under it, and the selection
    /// emptied there [measured: case:fields#tap]; Graffiti's shift down
    /// within a line.
    pub(super) fn field_tapped(&mut self, field: u32, point: (i32, i32)) -> Answer {
        let at = self.offset_at(field, point)?;
        self.set_selection(field, (at as u16, at as u16))?;
        self.set_insertion(field, at as u16)?;
        self.tap_shift(field, at)?;
        self.move_insertion_point(field)
    }

    /// In a field that shifts by itself, a tap within a line: Graffiti's
    /// shift down [measured: case:memoundo2#erased, its trace's
    /// `GrfFieldChange`]. At a line's start, not measured.
    fn tap_shift(&mut self, field: u32, at: usize) -> Answer {
        let shape = self.shape(field)?;
        if self.field_attr(field)? & AUTO_SHIFT != 0
            && at > 0
            && shape.text.get(at - 1) != Some(&b'\n')
        {
            self.set_upper_shift(false)?;
        }
        Ok(())
    }

    /// What `FldSetText` costs, in clocks: 22,400, and 240 for each line it
    /// has room for past the first; with text, 1,700, 262 a character of
    /// the lines shown and 740 a line past the first (one, two and nine
    /// lines of room, 0 to 109 characters, drawn before or not, within 4
    /// parts in a hundred: case:trapcost34); and
    /// some 8,000 more where it had no text before, a handle made for its
    /// lines (Pocket Racer's three and two of a phone log's, traced, within
    /// 100). With no handle, not measured apart: 15,200, what
    /// five calls of six took in earlier traces.
    pub(super) fn field_set_cost(&mut self) -> Result<f64, Stop> {
        let (offset, size) = (u32::from(self.arg16(8)?), u32::from(self.arg16(10)?));
        // Of one line only, its text is not laid out (29 calls of eight
        // programs, traced; one that had text, as `FldSetTextHandle`'s).
        let field = self.field_arg()?;
        if self.field_attr(field)? & SINGLE_LINE != 0 && self.arg32(4)? != 0 {
            let had = self.read32(field + HANDLE)? != 0;
            return Ok(if had { 20_950.0 } else { 15_380.0 });
        }
        self.text_set_clocks(22_400.0, offset, size)
    }

    /// What `FldSetTextHandle` costs, in clocks. Of a field of one line,
    /// whose text is not laid out, 19,330, and 24,900 where it had text to
    /// let go; of more lines, as `FldSetText` and 2,600 more; given none,
    /// 2,810, and 12,900 where it had (103 calls of ten programs, traced,
    /// most within 1,500).
    pub(super) fn text_handle_clocks(&self) -> Result<f64, Stop> {
        let field = self.field_arg()?;
        let had = self.read32(field + HANDLE)? != 0;
        let single = self.field_attr(field)? & SINGLE_LINE != 0;
        Ok(match (self.arg32(4)?, single, had) {
            (0, _, false) => 2_810.0,
            (0, _, true) => 12_900.0,
            (_, true, false) => 19_330.0,
            (_, true, true) => 24_900.0,
            _ => self.text_set_clocks(25_000.0, 0, u32::MAX)?,
        })
    }

    fn text_set_clocks(&self, base: f64, offset: u32, size: u32) -> Result<f64, Stop> {
        let (field, handle) = (self.field_arg()?, self.arg32(4)?);
        let (_, _, width, height) = self.plain_rectangle(field + RECT)?;
        let font = self.byte(field + FONT)?;
        let (_, line) = Self::measured(font, b"")?;
        let room = (height / line).max(1);
        let base = base + 240.0 * f64::from(room - 1);
        // A handle that is none is the call's to refuse.
        let Ok((at, _)) = self.handle(handle, "FldSetText") else {
            return Ok(15_200.0);
        };
        // Its lines' starts put in a handle made for them, its steps
        // `MemHandleNew`'s.
        let first = if self.read32(field + HANDLE)? == 0 {
            let (held, chunks, small, parted) = self.handle_new_steps(4 * room.unsigned_abs());
            6_880.0 + f64::from(64 * held + 70 * chunks + 84 * small) + if parted { 155.0 } else { 0.0 }
        } else {
            0.0
        };
        let base = base + first;
        let mut text = Vec::new();
        while (text.len() as u32) < size {
            match self.byte(at + offset + text.len() as u32)? {
                0 => break,
                byte => text.push(byte),
            }
        }
        if text.is_empty() {
            return Ok(base);
        }
        let single = self.field_attr(field)? & SINGLE_LINE != 0;
        let starts = if single { None } else { font::starts(usize::from(font), &text, width) };
        let starts = starts.unwrap_or_else(|| vec![0]);
        let chars = starts.get(room as usize).copied().unwrap_or(text.len());
        let further = starts.len().min(room as usize).saturating_sub(1);
        let count = |n: usize| f64::from(u32::try_from(n).unwrap_or(u32::MAX));
        Ok(base + 1_700.0 + 262.0 * count(chars) + 740.0 * count(further))
    }

    /// What `FldDrawField` costs, in clocks: a line it has room for at a
    /// time, its text measured and drawn, what is right of it erased where
    /// the field was shown before, and a gray line under it underlined; of
    /// one line only, its clip set and put back [read out: Palm III ROM 3.0
    /// +$3367C, +$333E2]. Fitted to 261 in the forms of 190 programs
    /// and to Pocket Racer's own calls, traced, and to case:trapcost22,
    /// case:trapcost23 and case:trapcost34, most within a tick of a loop.
    /// One not usable, 1,135.
    pub(super) fn field_draw_cost(&mut self, field: u32) -> Result<f64, Stop> {
        const AROUND: f64 = 2_190.0;
        const ERASED: f64 = 480.0;
        const LINE: f64 = 2_930.0;
        const CLIPPED: f64 = 5_800.0;
        const LETTER: f64 = 246.0;
        let attr = self.field_attr(field)?;
        if attr & USABLE == 0 {
            return Ok(1_135.0);
        }
        let shape = self.laid_shape(field)?;
        let (top, spans) = self.drawn_lines(field, &shape)?;
        let (underlined, single) = (attr & UNDERLINED != 0, attr & SINGLE_LINE != 0);
        let [left, above, width, height] = shape.bounds;
        let origin = self.window_rectangles(self.draw).map_or((0, 0), |([x, y, ..], _)| (x, y));
        // In the window's own coordinates, as the text's point is.
        let shown = [-origin.0, -origin.1, 159 - origin.0, 159 - origin.1];
        let clip = if single {
            [
                left.max(shown[0]),
                above.max(shown[1]),
                (left + width - 1).min(shown[2]),
                (above + height - 1).min(shown[3]),
            ]
        } else {
            shown
        };
        // One too short for its line shows it all the same (Tank!'s, 10
        // high of a font of 11, traced); one of no height, as a table's
        // text is laid out in before it is drawn, none.
        let room = if single { 1 } else { shape.visible().max(usize::from(height > 0)) };
        let mut clocks = AROUND + if single { CLIPPED } else { 0.0 };
        for row in 0..room {
            let (start, end) = spans.get(top + row).copied().unwrap_or((0, 0));
            let text = shape.text[start..end].strip_suffix(b"\n").unwrap_or(&shape.text[start..end]);
            let y = above + row as i32 * shape.line;
            clocks += LINE + LETTER * count(text.len());
            let wide = font::line_width(usize::from(shape.font), text).min(width);
            if !text.is_empty() {
                let shown = self.text_clocks_within(shape.font, text, (left, y), origin, clip)?;
                // Less the call of an empty one's.
                clocks += shown.unwrap_or(3_600.0 + 5_443.0 * count(text.len()));
                // Its gray line as it is drawn (105 traced, within 120).
                if underlined {
                    clocks += 3_050.0 + 2.7 * f64::from(wide);
                }
            }
            let tall = shape.line - i32::from(underlined);
            if attr & VISIBLE != 0 && wide < width {
                clocks += ERASED + self.rectangle_clocks([left + wide, y, width - wide, tall], 0, true)?;
            }
            if underlined {
                clocks += if width > 0 { 7_050.0 + 0.5 * f64::from(width) } else { 2_450.0 };
            }
        }
        Ok(clocks)
    }

    /// Whether a point is out of the insertion point's box, where the pen
    /// held is followed: from half the character before it to half the one
    /// after, a line high; in an empty line, the field's width [read out:
    /// Palm III ROM 3.0 +$35D24, +$38128; memoundo3's tap after its text,
    /// fieldselect's drag off its right and graffiticommand's tap below its
    /// line, traced; fieldselect's tap within the text, not out of it].
    fn past_insertion_line(&mut self, field: u32, (x, y): (i32, i32)) -> Result<bool, Stop> {
        // Of several lines and no text at all, its left edge is never set,
        // but is what the stack had [read out: Palm III ROM 3.0 +$35D96]: a
        // table's field, the pen is past it wherever it is [measured:
        // case:corpus/wwalk308#p1, its trace], and a form's, it is not
        // [measured: case:corpus/bigclipkeys, case:fldzoo2#17].
        if self.fields.of_table && self.field_attr(field)? & SINGLE_LINE == 0 && self.read32(field + TEXT)? == 0 {
            return Ok(true);
        }
        let shape = self.shape(field)?;
        let at = usize::from(self.insertion(field)).min(shape.text.len());
        let line = self.insertion_line(field, &shape);
        let [left, top, width, _] = shape.bounds;
        let row = line as i32 - self.top_line(field) as i32;
        let y0 = top + row * shape.line;
        let text = shape.line_text(line);
        let start = shape.starts.get(line).copied().unwrap_or(0);
        let before = (at - start).min(text.len());
        let edge = |to: usize| font::line_width(usize::from(shape.font), &text[..to]);
        let left = left + self.right_by(field, &shape)?;
        // A line of a linefeed alone is not empty [measured:
        // case:emptyhold].
        let (from, to) = if text.is_empty() && at == shape.text.len() {
            (left, left + width)
        } else {
            let here = left + edge(before);
            let half = match before.checked_sub(1) {
                Some(last) => (edge(before) - edge(last) + 1) / 2,
                None => 0,
            };
            let next = match text.get(before) {
                Some(_) => edge(before + 1) - edge(before),
                None => Self::measured(shape.font, &[shape.text.get(at).copied().unwrap_or(0)])?.0,
            };
            (here - half, here + next / 2)
        };
        Ok(!((y0..y0 + shape.line).contains(&y) && (from..to).contains(&x)))
    }

    /// The offset of the text the pen at a point of the window is at: the
    /// nearer edge of the character under it, in the line of its row; a
    /// row past the text's last line, the text's end [measured:
    /// case:fieldselect#across, #below], and below the last it has room for,
    /// that one [read out: Palm III ROM 3.0 +$34F42; measured:
    /// case:busyzoo6#9 form]. A right-justified line's from
    /// where its text begins, left of that its start [read out: +$36FC8
    /// to +$36FF6; measured: case:corpus/offsettokeys].
    fn offset_at(&mut self, field: u32, (x, y): (i32, i32)) -> Result<usize, Stop> {
        let shape = self.shape(field)?;
        let [left, top, _, _] = shape.bounds;
        // A field of a single line has it wherever the pen is below it
        // [read out: Palm III ROM 3.0 +$34F36; measured:
        // case:corpus/ipcalckeys2].
        let single = self.field_attr(field)? & SINGLE_LINE != 0;
        let row = if single { 0 } else { ((y - top) / shape.line).max(0) as usize };
        let row = match shape.visible() {
            0 => row,
            rows => row.min(rows - 1),
        };
        let line = self.top_line(field) + row;
        if line >= shape.starts.len() {
            return Ok(shape.text.len());
        }
        let mut at = shape.starts.get(line).copied().unwrap_or(0);
        let left = left + self.right_by(field, &shape)?;
        let mut edge = left;
        for &c in shape.line_text(line) {
            // A tab as wide as its run to its stop, as it is drawn
            // [measured: case:tabtap].
            let wide = if c == b'\t' {
                left + font::tab(edge - left) - edge
            } else {
                Self::measured(shape.font, &[c])?.0
            };
            if x < edge + wide / 2 {
                break;
            }
            edge += wide;
            at += 1;
        }
        Ok(at)
    }

    /// The pen going down in a field, where it has the focus already and
    /// can be edited: Graffiti's caps lock and shift off [read out:
    /// +$380AC, `GrfSetState`; measured: case:fieldtapshift].
    pub(super) fn pen_in_focused(&mut self, field: u32) -> Answer {
        const FOCUSED: u16 = EDITABLE | HAS_FOCUS;
        if self.field_attr(field)? & FOCUSED == FOCUSED {
            self.spend(37_000.0);
            self.graffiti_state_set([false; 3])?;
        }
        Ok(())
    }

    /// A field's insertion point put at a point of its text, nothing
    /// drawn, where nothing in it is selected.
    pub(super) fn insertion_put(&mut self, field: u32, point: (i32, i32)) -> Answer {
        if self.has_selection(field)? {
            return Ok(());
        }
        let at = self.offset_at(field, point)?;
        self.set_insertion(field, at as u16)
    }

    /// The pen going down in a field, before it is followed: a selection
    /// taken away, the insertion point put where it went down and turned
    /// on, its blink counted from then (fieldselect's, on a tap after a
    /// selection, on at the pen's going down and off 50 ticks after, the
    /// pen lifted between: traced).
    pub(super) fn field_pressed(&mut self, field: u32, point: (i32, i32)) -> Answer {
        // A shortcut begun ended [read out: +$3805E, `GrfFieldChange`;
        // measured: case:shortcutends].
        self.events.graffiti.field_changed();
        self.fields.undo = None;
        // The extended shift, only where the field can be edited [read
        // out: +$3808E; measured: case:calcextended, the Calculator's].
        if self.field_attr(field)? & EDITABLE != 0 {
            self.events.graffiti.field_taken();
        }
        let (first, last) = self.selection(field)?;
        if first != last {
            // [read out: +$38048.]
            self.unselected(field)?;
            self.set_selection(field, (first, first))?;
        }
        let at = self.offset_at(field, point)?;
        self.insertion_tapped(field, at, point)?;
        self.fields.pressed = Some((field, point));
        Ok(())
    }

    /// The pen put down in a field followed till it is lifted, then as
    /// `field_dragged` has it.
    pub(super) fn field_followed(&mut self, field: u32, down: (i32, i32)) -> Answer {
        self.read_pen_requests();
        // Lifted already, a tick waited out (Tank!'s field, a tap of 0.2 s,
        // traced).
        self.looked_late()?;
        if !self.drag_timed().is_empty() {
            self.selection_followed(field, down)?;
        }
        // The pen is read only while it is down: a tap ends where it went
        // down, wherever a later one has the pen by now, the program slow
        // to take it [read out: +$38190 to +$381A8; measured:
        // case:corpus/pconvkeys].
        let dragged = !self.drag_timed().is_empty();
        let lifted = self.lifted()?;
        self.field_dragged(field, down, if dragged { lifted } else { down })
    }

    /// The text from where the pen went down in a field to where it is
    /// shown selected as it goes, the insertion point with it, till it is
    /// lifted or leaves the field where that scrolls it, which
    /// `dragged_scrolling` shows [read out: Palm III ROM 3.0 +$380EC to
    /// +$381A8; measured: case:heldselect].
    fn selection_followed(&mut self, field: u32, down: (i32, i32)) -> Answer {
        let anchor = self.offset_at(field, down)?;
        let (_, top, _, height) = self.plain_rectangle(field + RECT)?;
        let shape = self.shape(field)?;
        let first = self.top_line(field);
        let single = self.field_attr(field)? & SINGLE_LINE != 0;
        let more = !single && first + shape.visible() < shape.starts.len();
        let mut end = anchor;
        loop {
            self.pictures_taken(Some(self.events.ticks))?;
            let (point, held) = self.pen_followed()?;
            let (above, below) = (point.1 < top, point.1 >= top + height);
            if !held || above && !single && first > 0 || below && more {
                return Ok(());
            }
            let at = if above || below { end } else { self.offset_at(field, point)? };
            if at != end {
                end = at;
                self.select_text(field, (anchor.min(end) as u16, anchor.max(end) as u16))?;
                self.insertion_tapped(field, end, point)?;
            }
            self.events.ticks += 1;
        }
    }

    /// The pen put down in a field at a point and lifted at another: the
    /// text between their offsets selected, the insertion point where it
    /// was lifted, and the field drawn again; at the same offset, a tap
    /// there, a selection before taken away [measured: case:fieldselect].
    pub(super) fn field_dragged(&mut self, field: u32, down: (i32, i32), up: (i32, i32)) -> Answer {
        let (first, last) = self.selection(field)?;
        let anchor = self.offset_at(field, down)?;
        // Lifted above or below the field, the insertion point turned off
        // and on at each sample there, its blink begun as the pen lifts
        // [read out: +$380F6 to +$3818E; measured: case:fieldleft].
        let (_, top, _, height) = self.plain_rectangle(field + RECT)?;
        let left_it = !(top..top + height).contains(&up.1);
        if self.dragged_scrolling(field, anchor, up)? {
            self.fields.pressed = None;
            return Ok(());
        }
        let up = self.last_in_field(field, down, up)?;
        let end = self.offset_at(field, up)?;
        // Lifted where it went down, the insertion point already there:
        // not put there again, its blink not begun again (fieldselect's
        // tap: traced, no `InsPtSetLocation` as it lifts).
        let pressed = self.fields.pressed.take() == Some((field, down));
        if anchor == end && pressed && first == last {
            self.set_selection(field, (anchor as u16, anchor as u16))?;
            // Held outside the insertion point's box, the insertion
            // point put there again at each of the pen's samples, so its
            // blink begins as it lifts (memoundo3's tap after the text
            // and fieldselect's drag off its right: off and on each 0.6
            // tick until then, traced) [read out: +$38128 to +$3818E].
            // On again only in a field that can be edited [read out:
            // +$3817E; measured: case:calctap].
            if left_it || self.past_insertion_line(field, up)? {
                self.insertion_enable(false)?;
                if self.field_attr(field)? & EDITABLE != 0 {
                    self.insertion_enable(true)?;
                }
            }
            return self.tap_shift(field, anchor);
        }
        if anchor == end {
            if first != last {
                self.unselected(field)?;
                self.set_selection(field, (first, first))?;
            }
            return self.field_tapped(field, down);
        }
        // Shown so already.
        let selected = (anchor.min(end) as u16, anchor.max(end) as u16);
        if (first, last) == selected && usize::from(self.insertion(field)) == end {
            return Ok(());
        }
        // What changes of it inverted, nothing else drawn [read out:
        // +$35B54, +$358D6].
        self.select_text(field, selected)?;
        self.insertion_tapped(field, end, up)
    }

    /// A field of lines scrolled by a drag from `anchor` out above it or
    /// below, where it has more to show that way, a line at a time while
    /// the pen is there, and the text selected to the first line shown or
    /// past the last: whether it was [read out: +$380EC to +$38172,
    /// +$35BF4, +$35C6E]. The insertion point is where the pen last had it
    /// within the field, kept by its row and its place in it, whatever line
    /// that row then shows; `fldChangedEvent` once, where it ends on other
    /// lines [measured: case:fielddragscroll].
    fn dragged_scrolling(&mut self, field: u32, anchor: usize, up: (i32, i32)) -> Result<bool, Stop> {
        // A line of six characters down 0.715 of a tick, up 0.775, and each
        // of the pen's samples 0.32 more (fielddragscroll, traced, 137
        // lines and 53).
        const DOWN: f64 = 0.715;
        const UP: f64 = 0.775;
        const READ: f64 = 0.32;
        let samples = self.drag_timed();
        let Some(&(last, end)) = samples.last() else {
            return Ok(false);
        };
        // A field of a single line never scrolls so [read out: +$35BFE,
        // +$35C80].
        if self.field_attr(field)? & SINGLE_LINE != 0 {
            return Ok(false);
        }
        let (left, over) = (end.0 - up.0, end.1 - up.1);
        let (_, top, _, height) = self.plain_rectangle(field + RECT)?;
        let shape = self.shape(field)?;
        let (visible, total) = (shape.visible(), shape.starts.len());
        let length = shape.text.len();
        let first = self.top_line(field);
        let line_start = |line: usize| shape.starts.get(line).copied().unwrap_or(length);
        let (mut shown, mut scrolled) = (first, false);
        let mut until = anchor;
        // The insertion point's row, and how far along it.
        let mut place = (shape.line_of(anchor).saturating_sub(first), 0);
        place.1 = anchor - line_start(first + place.0);
        let mut now = 0.0_f64;
        // The line the screen shows it from.
        let mut drawn = first;
        for (tick, (x, y)) in samples {
            let point = (x - left, y - over);
            if scrolled {
                drawn = self.scrolled_shown(field, (anchor, until), (drawn, shown), tick)?;
            }
            let next = f64::from(tick + 2);
            // None read once it is found lifted, four ticks before the end.
            now = now.max(f64::from(tick)) + if tick + 2 < last { READ } else { 0.0 };
            if (top..top + height).contains(&point.1) {
                self.set_top_line(field, shown);
                until = self.offset_at(field, point)?;
                place.0 = shape.line_of(until).saturating_sub(shown);
                place.1 = until - line_start(shown + place.0);
                continue;
            }
            let above = point.1 < top;
            while now < next && if above { shown > 0 } else { shown + visible < total } {
                if scrolled {
                    drawn = self.scrolled_shown(field, (anchor, until), (drawn, shown), now as u32)?;
                }
                shown = if above { shown - 1 } else { shown + 1 };
                until = line_start(if above { shown } else { shown + visible });
                scrolled = true;
                now += if above { UP } else { DOWN };
            }
        }
        self.set_top_line(field, first);
        if !scrolled {
            return Ok(false);
        }
        self.scroll_selected(field, (drawn, shown), (anchor.min(until) as u16, anchor.max(until) as u16))?;
        let at = (line_start(shown + place.0) + place.1).min(length);
        self.fields.kept.insert(field, (at as u16, shown as u16));
        self.update_insertion(field)?;
        if shown != first {
            self.queue_field_changed(field)?;
        }
        Ok(true)
    }

    /// A field a drag scrolls as it shows till a tick, its text selected
    /// from where the drag began: drawn only where a picture is due by
    /// then [measured: case:heldscroll].
    fn scrolled_shown(
        &mut self,
        field: u32,
        (from, to): (usize, usize),
        (drawn, top): (usize, usize),
        till: u32,
    ) -> Result<usize, Stop> {
        if !self.picture_due(till) {
            return Ok(drawn);
        }
        let kept = self.fields.kept.get(&field).copied();
        self.scroll_selected(field, (drawn, top), (from.min(to) as u16, from.max(to) as u16))?;
        self.pictures_taken(Some(till))?;
        if let Some(kept) = kept {
            self.fields.kept.insert(field, kept);
        }
        Ok(top)
    }

    /// A field shown from a line scrolled to be shown from another, its
    /// selection now another: that before inverted back, the lines moved,
    /// and this inverted [read out: +$35BF4, +$35C70].
    fn scroll_selected(&mut self, field: u32, (drawn, top): (usize, usize), selected: (u16, u16)) -> Answer {
        if self.has_focus(field)? {
            self.insertion_enable(false)?;
        }
        self.set_top_line(field, drawn);
        self.unselected(field)?;
        self.set_selection(field, (selected.0, selected.0))?;
        self.set_top_line(field, top);
        self.scroll_shown(field, drawn)?;
        self.set_selection(field, selected)?;
        if self.field_attr(field)? & VISIBLE != 0 { self.invert_selection(field) } else { Ok(()) }
    }

    fn set_top_line(&mut self, field: u32, top: usize) {
        let at = self.insertion(field);
        self.fields.kept.insert(field, (at, top as u16));
    }

    /// Where a drag begun in a field last was that counts: with the pen
    /// above the field, its first line shown, or below it, its last shown,
    /// nothing comes of it [read out: +$380EC, +$35BF4, +$35C6E; measured:
    /// case:fieldleft].
    fn last_in_field(&self, field: u32, down: (i32, i32), up: (i32, i32)) -> Result<(i32, i32), Stop> {
        let (_, top, _, height) = self.plain_rectangle(field + RECT)?;
        let within = |y: i32| (top..top + height).contains(&y);
        let samples = self.drag_samples();
        let (Some(&end), false) = (samples.last(), within(up.1)) else {
            return Ok(up);
        };
        let (left, over) = (end.0 - up.0, end.1 - up.1);
        let mut last = down;
        for (x, y) in samples {
            let point = (x - left, y - over);
            if within(point.1) {
                last = point;
            }
        }
        Ok(last)
    }

    pub(super) fn field_usable_at(&self, field: u32, (x, y): (i32, i32)) -> Result<bool, Stop> {
        let (left, top, width, height) = self.plain_rectangle(field + RECT)?;
        Ok(self.field_attr(field)? & USABLE != 0
            && (left..left + width).contains(&x)
            && (top..top + height).contains(&y))
    }
}

impl Engine {
    /// `void FldGetAttributes(const FieldType *fldP, FieldAttrPtr
    /// attrP)`. With the focus, `insPtVisible` is whether the insertion
    /// point's line is among those shown, however they came to be
    /// [measured: case:fieldscroll, scrolled, typed into and given text];
    /// without, as it was when the focus went [measured:
    /// case:fieldscroll#given paged before].
    pub(super) fn fld_get_attributes(&mut self) -> Answer {
        let field = self.field_arg()?;
        let mut attr = self.field_attr(field)?;
        if attr & HAS_FOCUS != 0 {
            let shown = !self.fields.hidden.contains(&field);
            attr = if shown { attr | INS_PT_VISIBLE } else { attr & !INS_PT_VISIBLE };
        }
        self.write16(self.arg32(4)?, attr)
    }

    /// Whether a field's insertion point is on a line it shows.
    pub(super) fn insertion_shown(&mut self, field: u32) -> Result<bool, Stop> {
        if self.fields.hidden.contains(&field) {
            return Ok(false);
        }
        // Always in a field of one line, though its font is taller than it
        // [read out: Palm III ROM 3.0 +$34D3A; measured: case:fieldheap3].
        if self.field_attr(field)? & SINGLE_LINE != 0 {
            return Ok(true);
        }
        let shape = self.shape(field)?;
        let line = self.insertion_line(field, &shape);
        let top = self.top_line(field);
        Ok((top..top + shape.visible()).contains(&line))
    }

    /// `void FldSetAttributes(FieldType *fldP, const FieldAttrPtr
    /// attrP)`: not drawn.
    pub(super) fn fld_set_attributes(&mut self) -> Answer {
        let field = self.field_arg()?;
        let attr = self.read16(self.arg32(4)?)?;
        self.write16(field + ATTR, attr)
    }

    /// `void FldSetTextHandle(FieldType *fldP, MemHandle textHandle)`: its
    /// text the chunk's, from its start to its terminator, its block the
    /// chunk, locked while the field has it; the selection and the
    /// insertion point at the text's end. Nil, none, and both at the
    /// start; the handle it had unlocked, not freed. Not drawn [measured:
    /// case:texthandle].
    pub(super) fn fld_set_text_handle(&mut self) -> Answer {
        let (field, handle) = (self.field_arg()?, self.arg32(4)?);
        self.lay_out(field);
        let was = self.read32(field + HANDLE)?;
        if was != 0 && self.fields.locked.remove(&(field, was)) {
            self.unlock_handle(was)?;
        }
        self.write32(field + HANDLE, handle)?;
        self.fields.offsets.remove(&field);
        let mut length = 0;
        if handle == 0 {
            self.write32(field + TEXT, 0)?;
            self.write16(field + LENGTH, 0)?;
            self.write16(field + BLOCK, 0)?;
            // Its lines let go [read out: Palm III ROM 3.0 +$36C3C;
            // measured: case:fieldbounds#none].
            self.fields.laid.remove(&field);
            self.free_lines(field)?;
        } else {
            // A string resource of the program's own as well, which is
            // not locked here, as none moves [measured:
            // case:fieldresource].
            let (size, at) = if self.own_resource_handle(handle) {
                let at = self.read32(handle)?;
                (self.resource_size_at(at)?.unwrap_or(0), at)
            } else {
                let (_, size) = self.handle_chunk(handle)?;
                let at = self.lock_handle(handle)?;
                self.fields.locked.insert((field, handle));
                (size, at)
            };
            length = self.string(at)?.len() as u16;
            self.write32(field + TEXT, at)?;
            self.write16(field + LENGTH, length)?;
            self.write16(field + BLOCK, size as u16)?;
            self.make_lines(field)?;
        }
        if self.has_focus(field)? {
            self.fields.undo = None;
        }
        self.set_selection(field, (length, length))?;
        self.fields.kept.insert(field, (length, 0));
        self.mark_insertion(field, length)?;
        // No longer dirty [measured: case:fieldscroll#given handle none].
        let attr = self.field_attr(field)?;
        self.write16(field + ATTR, attr & !DIRTY)?;
        Ok(())
    }

    /// `void FldSetScrollPosition(FieldType *fldP, UInt16 pos)`: the line
    /// the offset is on made the first shown, but past the last full page;
    /// drawn again where it shows.
    pub(super) fn fld_set_scroll_position(&mut self) -> Answer {
        let (field, position) = (self.field_arg()?, self.arg16(4)?);
        // Nor one with no lines laid out [read out: Palm III ROM 3.0
        // +$371DC; measured: case:fldzoo3#87].
        if self.field_attr(field)? & SINGLE_LINE != 0 || self.read32(field + LINES)? == 0 {
            return Ok(());
        }
        let shape = self.shape(field)?;
        // No further than the last full page [measured:
        // case:memopage#memoup, Memo Pad's previous memo shown from its
        // end; case:fieldscroll].
        let last_page = shape.starts.len().saturating_sub(shape.visible());
        let line = shape.line_of(usize::from(position).min(shape.text.len())).min(last_page);
        let at = self.insertion(field);
        let had = self.insertion_turned_on(field)?;
        if had {
            self.insertion_enable(false)?;
        }
        // Drawn again though the line stays, but where the field has no
        // text at all [read out: Palm III ROM 3.0 +$371DC, +$372E2;
        // measured: case:fieldcalls, case:memopage#memodown2].
        if self.read32(field + 12)? != 0 {
            if line == last_page && last_page > 0 {
                self.spend(Self::paged_back_clocks(&shape, line));
            }
            self.fields.kept.insert(field, (at, line as u16));
            self.redraw_field(field)?;
            self.field_scrolled(field)?;
        }
        if shape.starts.is_empty() {
            return Ok(());
        }
        // Where it was is kept only of one that was on: of another, it is
        // whatever register D5 held [read out: Palm III ROM 3.0 +$371FC;
        // measured: case:fieldagain#scrolled].
        let at = if had { at } else { self.cpu.registers.d[5] as u16 };
        self.insertion_restored(field, had, at)
    }

    /// Whether a field has the focus, its insertion point on.
    fn insertion_turned_on(&self, field: u32) -> Result<bool, Stop> {
        Ok(self.field_attr(field)? & HAS_FOCUS != 0 && self.inspt.enabled)
    }

    /// Whether an offset is among the lines a field shows: at the last
    /// one's end too, but past a linefeed [read out: Palm III ROM 3.0
    /// +$34D2A].
    fn offset_shown(&self, field: u32, at: u16) -> Result<bool, Stop> {
        let shape = self.shape(field)?;
        if self.field_attr(field)? & SINGLE_LINE != 0 || shape.starts.is_empty() {
            return Ok(true);
        }
        let (top, at) = (self.top_line(field), usize::from(at));
        let from = shape.starts.get(top).copied().unwrap_or(shape.text.len());
        Ok(at >= from
            && match shape.starts.get(top + shape.visible()) {
                Some(&to) => at < to || at == to && to > 0 && shape.text[to - 1] != b'\n',
                None => at <= shape.text.len(),
            })
    }

    /// The insertion point of a field given text, at its end, hidden where
    /// that is not shown [read out: Palm III ROM 3.0 +$36C60].
    fn mark_insertion(&mut self, field: u32, at: u16) -> Answer {
        self.fields.hidden.remove(&field);
        if self.offset_shown(field, at)? { Ok(()) } else { self.hidden_at(field, at) }
    }

    /// An insertion point not shown, kept where the selection begins, past
    /// the text's end too.
    fn hidden_at(&mut self, field: u32, at: u16) -> Answer {
        let kept = at.min(self.field_text(field)?.len() as u16);
        let top = self.kept(field).1;
        self.fields.kept.insert(field, (kept, top));
        self.fields.hidden.insert(field);
        if kept == at {
            self.fields.past_end.remove(&field);
        } else {
            self.fields.past_end.insert(field, (at, kept));
        }
        Ok(())
    }

    /// A field's insertion point after it scrolled or its font changed.
    /// One that was on goes back where it was, if that is shown. Else it
    /// goes where the selection begins, if nothing is selected and that is
    /// shown. Else it is hidden, an empty selection put where it was [read
    /// out: Palm III ROM 3.0 +$3509E to +$35168; measured: case:fieldcalls].
    fn insertion_restored(&mut self, field: u32, had: bool, at: u16) -> Answer {
        if had {
            if self.offset_shown(field, at)? {
                let keying = std::mem::replace(&mut self.fields.keying, true);
                let set = self.set_insertion(field, at);
                self.fields.keying = keying;
                set?;
                // On, then put there again, so turned twice more [read out:
                // +$350CA to +$350D4; measured: case:fieldheap4].
                self.insertion_enable(true)?;
                return self.move_insertion_point(field);
            }
            self.insertion_enable(false)?;
            self.write16(field + SELECTION_FIRST, at)?;
            self.write16(field + SELECTION_LAST, at)?;
            return self.hidden_at(field, at);
        }
        let (first, last) = self.selection(field)?;
        if first == last && self.offset_shown(field, first)? {
            return self.set_insertion(field, first);
        }
        if self.fields.hidden.contains(&field) {
            return Ok(());
        }
        if first == last {
            self.write16(field + SELECTION_FIRST, at)?;
            self.write16(field + SELECTION_LAST, at)?;
            return self.hidden_at(field, at);
        }
        self.hidden_at(field, first)
    }

    /// `void FldReleaseFocus(FieldType *fldP)`: the insertion point off,
    /// where it has the focus.
    pub(super) fn fld_release_focus(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.release_focus_of(field)
    }

    /// A field's focus let go of, where it has it, and Graffiti's shift
    /// with it.
    pub(super) fn release_focus_of(&mut self, field: u32) -> Answer {
        if self.field_attr(field)? & HAS_FOCUS != 0 {
            self.focus_field(None, Some(field))?;
        }
        Ok(())
    }

    /// `void FldCompactText(FieldType *fldP)`: its block made no larger
    /// than its text and terminator.
    pub(super) fn fld_compact_text(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.compact_field(field)
    }
}

impl Engine {
    /// `Boolean FldHandleEvent(FieldType *fldP, EventType *eventP)`: a key,
    /// to the field, as the form gives it one [measured:
    /// case:texthandle#typed], which takes the focus if it has not got it
    /// [measured: case:tblhandle#field, no focus]; none with the command
    /// key, as the Date Book's Preferences passes it Applications', which
    /// the system then takes [measured: case:dateprefs]. Of a field not
    /// usable, and of any other event, nothing [read out: Palm III ROM 3.0
    /// +$37E2A; measured: case:tblhandle].
    pub(super) fn fld_handle_event(&mut self) -> Answer {
        let (field, event) = (self.field_arg()?, self.arg32(4)?);
        let kind = self.read16(event)?;
        if self.field_attr(field)? & USABLE == 0 {
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        // The pen down, wherever it is: a `fldEnterEvent` queued. What is
        // answered, of this and a height changed, is the caller's D4 [read
        // out: +$3800C and +$381CC; measured: case:tblhandle#off the
        // field, the event].
        if kind == super::forms::PEN_DOWN_EVENT {
            let mut data = self.read16(field)?.to_be_bytes().to_vec();
            data.extend_from_slice(&field.to_be_bytes());
            self.enqueue_made_of(event, FLD_ENTER, true, &data)?;
            self.cpu.registers.d[0] = self.cpu.registers.d[4] & 0xFF;
            return Ok(());
        }
        if kind == FLD_HEIGHT_CHANGED {
            if self.has_focus(field)? {
                self.insertion_enable(true)?;
            }
            self.cpu.registers.d[0] = self.cpu.registers.d[4] & 0xFF;
            return Ok(());
        }
        // A `fldEnterEvent`: the focus taken, the pen followed and the
        // insertion point where it went down, or the text dragged over
        // selected, as the form's handling does, handled [measured:
        // case:expenseamount, Expense's amount, a table's field Expense
        // edits itself, given the event by it].
        if kind == FLD_ENTER {
            self.spend_entered();
            if self.field_attr(field)? & HAS_FOCUS == 0 {
                self.focus_field(Some(field), None)?;
                self.shift_if_empty(field)?;
            } else {
                self.pen_in_focused(field)?;
            }
            let point = (
                i32::from(self.read16(event + 4)? as i16),
                i32::from(self.read16(event + 6)? as i16),
            );
            self.field_pressed(field, point)?;
            self.field_followed(field, point)?;
            self.cpu.registers.d[0] = 1;
            return Ok(());
        }
        // Another, a `fldChangedEvent` too: not handled, nothing changed,
        // the focus or not [measured: case:fldchanged; case:addrlookup, the
        // Address Book's Look Up given one after a letter it takes back].
        let handled = kind == KEY_DOWN_EVENT && self.field_key_event(field, event)?;
        self.cpu.registers.d[0] = u32::from(handled);
        Ok(())
    }
}

/// The system's Edit menu's commands, as a form takes them for its field
/// with the focus.
pub(super) const EDIT_UNDO: u16 = 10000;
const EDIT_CUT: u16 = 10001;
const EDIT_COPY: u16 = 10002;
const EDIT_PASTE: u16 = 10003;
const EDIT_SELECT_ALL: u16 = 10004;

impl Engine {
    /// `void FldCopy(const FieldType *fldP)`: the selection put on the
    /// clipboard, as Edit's Copy puts it [measured: case:clipboardslots].
    pub(super) fn fld_copy(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.field_edit_command(field, EDIT_COPY)?;
        Ok(())
    }

    /// `void FldCut(FieldType *fldP)`: as Edit's Cut [measured:
    /// case:clipboardslots].
    pub(super) fn fld_cut(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.field_edit_command(field, EDIT_CUT)?;
        Ok(())
    }

    /// `void FldPaste(FieldType *fldP)`: the clipboard's text put in, as
    /// Edit's Paste puts it [measured: case:pastelimit].
    pub(super) fn fld_paste(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.field_edit_command(field, EDIT_PASTE)?;
        Ok(())
    }

    /// A field's most characters, as `FldSetMaxChars` sets them.
    pub(super) fn set_field_max_chars(&mut self, field: u32, most: u16) -> Answer {
        self.write16(field + MAX_CHARS, most)
    }

    /// `void FldUndo(FieldType *fldP)`: as Edit's Undo [measured:
    /// case:keylimit].
    pub(super) fn fld_undo(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.field_edit_command(field, EDIT_UNDO)?;
        Ok(())
    }

    /// Undo: what went in taken out, as `FldDelete` takes it, and what was
    /// taken put back where the insertion point is, as `FldInsert` puts it,
    /// and nothing left to undo [read out: +$36100; measured:
    /// case:memoundo, case:memoundo2, case:memoundo3, their traces]. With
    /// nothing to undo, a sound, and nothing changed [measured:
    /// case:memoundo#undone, after keys typed].
    fn undo_in(&mut self, field: u32) -> Answer {
        let Some(undo) = self.fields.undo.take() else {
            return Ok(());
        };
        if self.field_attr(field)? & EDITABLE == 0 {
            return Ok(());
        }
        let (text, out) = match undo {
            Undo::Cut => (self.clipboard_text()?, None),
            Undo::Backspace(text) => (text, None),
            Undo::Replaced(at, length, text) => (text, Some((at, at + length))),
        };
        if let Some((from, to)) = out
            && from < to
        {
            // As `FldDelete`, what is selected no longer so [read out: Palm
            // III ROM 3.0 +$3618E; measured: case:fieldcalls2].
            let (first, _) = self.selection(field)?;
            self.unselected(field)?;
            self.set_selection(field, (first, first))?;
            self.take_out(field, usize::from(from), usize::from(to))?;
            self.queue_field_changed(field)?;
        }
        self.insert_text(field, &text)?;
        Ok(())
    }

    /// A `menuEvent` of the system's Edit menu, done on the field with the
    /// focus, as the form does it [measured: case:memoclip#launch, its
    /// trace]: Select All selects the whole text; Cut puts the selection
    /// on the clipboard and deletes it; Copy puts it there; Paste puts the
    /// clipboard's text in, as `FldInsert`. A change queues a
    /// `fldChangedEvent`. With nothing selected, Cut and Copy sound, and
    /// change nothing [read out: +$362EC, +$36354; measured:
    /// case:undobackmoved#nothing, the clipboard empty after]. Undo as
    /// `undo_in`. Not one of them: not handled.
    pub(super) fn field_edit_command(&mut self, field: u32, command: u16) -> Result<bool, Stop> {
        let (first, last) = self.selection(field)?;
        let selected = |engine: &Self| -> Result<Vec<u8>, Stop> {
            Ok(engine.field_text(field)?.get(usize::from(first)..usize::from(last)).unwrap_or_default().to_vec())
        };
        match command {
            EDIT_SELECT_ALL => {
                let length = self.field_text(field)?.len() as u16;
                self.fields.undo = None;
                self.set_selection(field, (0, length))?;
                self.redraw_field(field)?;
            }
            // Too much of it: said so, and nothing done [measured:
            // case:cutlong].
            EDIT_CUT | EDIT_COPY if last.saturating_sub(first) >= CLIPBOARD_LIMIT => {
                self.alert(CLIPBOARD_ALERT, [0; 3])?;
            }
            EDIT_CUT | EDIT_COPY if first < last => {
                let cut = selected(self)?;
                self.put_on_clipboard(0, &cut)?;
                if command == EDIT_CUT && self.field_attr(field)? & EDITABLE != 0 {
                    self.unselected(field)?;
                    self.set_selection(field, (first, first))?;
                    self.take_out(field, usize::from(first), usize::from(last))?;
                    self.queue_field_changed(field)?;
                    self.fields.undo = Some(Undo::Cut);
                    // Graffiti's shift up where a sentence begins there, as
                    // after a space typed [read out: +$363A6; measured:
                    // case:memoclip#launch, case:undobackmoved#cut].
                    self.shift_after_typed(field)?;
                }
            }
            EDIT_CUT | EDIT_COPY => {}
            EDIT_PASTE => {
                // Over a selection too long to keep, an alert first:
                // Cancel leaves all as it was; OK pastes, and leaves
                // nothing to undo [measured: case:memoundo4#cancelled,
                // case:memoundo4#undone].
                if last - first > UNDO_KEPT {
                    self.alert(UNDO_ALERT, [0; 3])?;
                    if self.cpu.registers.d[0] != 0 {
                        return Ok(true);
                    }
                }
                let text = self.clipboard_text()?;
                let at = if first < last { first } else { self.insertion(field) };
                let replaced = selected(self)?;
                if self.insert_text(field, &text)? {
                    let undo = if last - first > UNDO_KEPT {
                        None
                    } else if first < last {
                        Some(Undo::Replaced(at, text.len() as u16, replaced))
                    } else {
                        Some(Undo::Replaced(at, text.len() as u16, Vec::new()))
                    };
                    self.fields.undo = undo;
                    // As after a space typed [read out: +$36442; measured:
                    // case:memoundo2#pasted].
                    self.shift_after_typed(field)?;
                }
            }
            EDIT_UNDO => self.undo_in(field)?,
            _ => return Ok(false),
        }
        Ok(true)
    }
}

impl Engine {
    /// A table's own field made ready for a text item's routine to load:
    /// usable, editable and underlined in gray, what the routine adds to it
    /// kept [measured: case:todo#first, To Do adds only Graffiti's
    /// auto-shift, and the text is drawn underlined]; of dynamic size, as
    /// it grows to take its text [measured: case:datepaste#pasted], unless
    /// its row's height is `fixed` [read out: Palm III ROM 3.0 +$4C7C8;
    /// measured: case:tablestatic]; and shown where it is to be edited, so
    /// drawn again as it is typed in [measured: case:dateedit#typed], not
    /// where it is to be drawn, so not drawn by what its routine calls
    /// before the table draws it [read out: +$4C78C, +$4CA68, +$4D81A;
    /// measured: case:mailreply, its trace: Mail's `FldSetScrollPosition`].
    pub(super) fn ready_table_field(&mut self, field: u32, fixed: bool, edited: bool) -> Answer {
        // As many characters as a table's text item holds,
        // `tableMaxTextItemSize`: the Date Book's typing takes them.
        self.write16(field + MAX_CHARS, 255)?;
        self.fields.tables.insert(field);
        let size = if fixed { 0 } else { DYNAMIC_SIZE };
        let shown = if edited { VISIBLE } else { 0 };
        self.write16(field + ATTR, USABLE | EDITABLE | GRAY_UNDERLINE | size | shown)
    }

    /// A field on the stack drawn with a text item's text: its bounds and
    /// font as they are, its text the program's, and after, its
    /// text let go [measured: case:todo#first, its trace: `FldSetText`,
    /// `FldDrawField`, `FldSetTextHandle` of none].
    pub(super) fn draw_table_text(
        &mut self,
        field: u32,
        text: u32,
        length: u16,
    ) -> Answer {
        self.write32(field + TEXT, text)?;
        self.write16(field + LENGTH, length)?;
        self.fields.kept.remove(&field);
        self.fields.hidden.remove(&field);
        let clocks = self.field_draw_cost(field)?;
        self.cpu.cycles += clocks as u64;
        self.draw_field(field)?;
        self.release_field_text(field)?;
        self.forget_field(field);
        self.fields.tables.remove(&field);
        Ok(())
    }
}

impl Engine {
    /// `void FldFreeMemory(FieldType *fldP)`: its text's handle freed, and
    /// none [measured: case:addredit, the Address Book's edit view];
    /// wherever in its chunk the text is, and whether it fills it or not
    /// [measured: case:freememory].
    pub(super) fn fld_free_memory(&mut self) -> Answer {
        let field = self.field_arg()?;
        self.free_field_text(field)
    }

    pub(super) fn free_field_text(&mut self, field: u32) -> Answer {
        let handle = self.read32(field + HANDLE)?;
        self.let_go_text(field)?;
        if handle != 0 {
            self.free_handle(handle)?;
        }
        self.no_lines(field)
    }
}

impl Engine {
    /// A field marked shown, so drawn again as it is typed in.
    pub(super) fn show_field(&mut self, field: u32) -> Answer {
        self.set_field_attr(field, VISIBLE, true)
    }
}

impl Engine {
    /// `void FldSetText(FieldType *fldP, MemHandle textHandle, UInt16
    /// offset, UInt16 size)`: the text from an offset into the chunk,
    /// `size` bytes its block, the handle it had let go, not freed. Not
    /// drawn [measured: case:tododetails, To Do's Details].
    pub(super) fn fld_set_text(&mut self) -> Answer {
        let (field, handle) = (self.field_arg()?, self.arg32(4)?);
        let (offset, size) = (self.arg16(8)?, self.arg16(10)?);
        if handle == 0 {
            self.release_field_text(field)?;
        }
        // The insertion point not where it is seen, until drawn or focused
        // [measured: case:fieldscroll#fonted given].
        self.set_field_attr(field, INS_PT_VISIBLE, false)?;
        if handle == 0 {
            return Ok(());
        }
        self.set_field_text_at(field, handle, u32::from(offset), size)
    }
}

/// A key a field puts in its text as a character: a printing one, a tab or
/// a linefeed [measured: case:keyboardlayouts, the keyboard's return and
/// tab, in the memo as 0A and 09].
fn typed(key: u16) -> bool {
    key == 0x09 || key == 0x0A || (0x20..0x100).contains(&key)
}
