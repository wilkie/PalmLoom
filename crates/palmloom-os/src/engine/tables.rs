//! Tables: a `TableType` in a form, its columns, rows and items, drawn and
//! tapped [measured: case:tables].
//!
//! A table in a form's resource is its `TableType`, then its columns'
//! attributes, its rows' and its items', row by row; `FrmInitForm` makes
//! the three pointers to them. A column the program draws calls the
//! program's own code for each item, from inside the drawing: so drawing
//! is a list of steps, which waits while the program's code runs
//! (`Step`, `Engine::run_steps`). A form is drawn the same way, a table
//! being one of its objects.

// The traps answer alike, some never failing.
#![allow(clippy::unnecessary_wraps)]

use std::collections::VecDeque;

use super::font::Ink;
use super::forms::Waiting;
use super::time::{DAY, date_of};
use super::window::Mode;
use super::{Answer, Engine, Stop, fault};

pub(super) const TABLE: u8 = 3;
pub(super) const TBL_ENTER: u16 = 18;
pub(super) const TBL_SELECT: u16 = 19;
const TBL_EXIT: u16 = 31;
/// `vchrConfirm`.
pub(super) const CONFIRM: u16 = 0x0107;

// A `TableType`'s fields.
const BOUNDS: u32 = 2;
const ATTR: u32 = 10;
const COLUMNS: u32 = 12;
const ROWS: u32 = 14;
const CURRENT_ROW: u32 = 16;
const CURRENT_COLUMN: u32 = 18;
const TOP_ROW: u32 = 20;
const COLUMN_ATTRS: u32 = 22;
const ROW_ATTRS: u32 = 26;
const ITEMS: u32 = 30;
/// Its size, with the field it edits in.
const TABLE_SIZE: u32 = 74;
const VISIBLE: u16 = 0x8000;
const EDITABLE: u16 = 0x4000;
const EDITING: u16 = 0x2000;
const HAS_SCROLL_BAR: u16 = 0x0800;
const SELECTED: u16 = 0x1000;

// A column's attributes: its width, flags, the space after it, and the
// program's routines.
const COLUMN_SIZE: u32 = 18;
const COLUMN_FLAGS: u32 = 2;
const COLUMN_SPACING: u32 = 4;
const COLUMN_DRAW: u32 = 6;
const COLUMN_LOAD: u32 = 10;
const COLUMN_SAVE: u32 = 14;
const COLUMN_USABLE: u16 = 0x0100;
const COLUMN_EDIT_INDICATOR: u16 = 0x0200;
const EDIT_INDICATOR_CORNER: u16 = 3;

// A row's: its id, height, data and flags.
const ROW_SIZE: u32 = 12;
const ROW_HEIGHT: u32 = 2;
const ROW_DATA: u32 = 4;
const ROW_FLAGS: u32 = 8;
const ROW_USABLE: u16 = 0x0100;
const ROW_INVALID: u16 = 0x0004;
const ROW_STATIC: u16 = 0x0002;
const ROW_SELECTABLE: u16 = 0x0001;

// An item's: its style, font, number and pointer.
const ITEM_SIZE: u32 = 8;
const ITEM_FONT: u32 = 1;
const ITEM_INT: u32 = 2;
const ITEM_PTR: u32 = 4;

const GRAB_FOCUS: u16 = 0xA1ED;
/// The retail ROM's own checks: of an item, its column and, a line of its
/// source on, its row; of a row; and of a column: each routine by its trap,
/// and the line of `Table.c` its alert tells. `TblGrabFocus` looks whether
/// the table has the focus first [read out: Palm III ROM 3.0's `Tbl`
/// routines; measured: case:corpus/highwaykeys, a row of -1].
const ITEM_CHECKS: [(u16, u16); 9] = [
    (0xA1CD, 1801), (0xA1CE, 1894), (0xA1CF, 1937), (0xA1D0, 1969), (0xA1EE, 2000),
    (0xA1D1, 2030), (0xA31E, 2068), (0xA31F, 2096), (0xA1ED, 3172),
];
const ROW_CHECKS: [(u16, u16); 15] = [
    (0xA1E6, 2124), (0xA1D3, 2153), (0xA2E5, 2184), (0xA1D6, 2248), (0xA1D7, 2276),
    (0xA1DD, 2381), (0xA1DE, 2408), (0xA1F3, 2436), (0xA1F4, 2465), (0xA1E4, 2492),
    (0xA1DF, 2521), (0xA1E2, 2583), (0xA1E3, 2629), (0xA1EB, 2767), (0xA1DB, 2794),
];
const COLUMN_CHECKS: [(u16, u16); 8] = [
    (0xA1DC, 2820), (0xA1EC, 2848), (0xA1F1, 2873), (0xA1F5, 2901), (0xA1EA, 2929),
    (0xA1D5, 2991), (0xA1D8, 3031), (0xA1D9, 3066),
];

// Items' styles.
const CHECKBOX_ITEM: u8 = 0;
const CUSTOM_ITEM: u8 = 1;
const DATE_ITEM: u8 = 2;
const LABEL_ITEM: u8 = 3;
const NUMERIC_ITEM: u8 = 4;
const POPUP_ITEM: u8 = 5;
const TEXT_ITEM: u8 = 6;
const TEXT_NOTE_ITEM: u8 = 7;
const TIME_ITEM: u8 = 8;
const NARROW_TEXT_ITEM: u8 = 9;

/// The table's own field, after its pointers.
const TABLE_FIELD: u32 = 34;
/// A `FieldType`'s size.
const FIELD_SIZE: u32 = 40;
/// A note's glyph, the symbol font's 11 [measured: case:todo#first].
const NOTE_FONT: u8 = 3;
const NOTE_GLYPH: u8 = 11;
/// The place at a text item's right a note is tapped in, from its top
/// [read out: +$4D77C].
const NOTE_WIDE: i32 = 7;
const NOTE_TALL: i32 = 11;

const CHECK_FONT: u8 = 4;
const BOLD: u8 = 1;
const STANDARD: u8 = 0;

/// What answers for no row.
const NO_ROW: i32 = -1;

/// A piece of drawing, done in order; a program's routine called waits
/// for it to return.
#[derive(Debug, Clone, PartialEq, Eq)]
pub(super) enum Step {
    /// A form's object drawn.
    Object { form: u32, kind: u8, at: u32 },
    /// The window drawn in.
    Draw(u32),
    /// The draw window's clip set.
    Clip([i32; 4]),
    /// A form said visible.
    Visible(u32),
    /// Clocks spent: what a form draws after the rows a program draws.
    Spent(u64),
    /// A table's item drawn.
    Item {
        table: u32,
        row: u16,
        column: u16,
        bounds: [i32; 4],
    },
    /// A table's row drawn, so valid.
    Valid { table: u32, row: u16 },
    /// A rectangle of the draw window erased.
    Erase([i32; 4]),
    /// The current font.
    Font(u8),
    /// The indicators of a table's row edited inverted, or its selection.
    Marked(u32),
    /// The row edited drawn again, its field put where it now is.
    Refit(u32),
    /// A text item's routine has loaded it to be edited.
    Grabbed {
        table: u32,
        row: u16,
        column: u16,
        slots: u32,
    },
    /// A text item's save routine has returned.
    Saved { table: u32, row: u16, column: u16 },
    /// A text item tapped, loaded and its editing begun: the focus the
    /// table's, the insertion point where the pen went down, in the
    /// form's coordinates, and a `tblSelectEvent` made of the
    /// `tblEnterEvent`.
    Tapped {
        form: u32,
        table: u32,
        point: (i32, i32),
        event: u32,
        data: Vec<u8>,
    },
    /// A form closed, as `frmCloseEvent` closes it: erased and deleted.
    Closed(u32),
    /// What the trap that waited answers, in D0.
    Answer(u32),
    /// A form's object given the focus, a table before having let go of it.
    Focus { form: u32, index: u16 },
    /// A text item drawn, its text's handle, offset and size where the
    /// program's routine put them.
    Loaded {
        table: u32,
        row: u16,
        column: u16,
        bounds: [i32; 4],
        slots: u32,
    },
}

impl Engine {
    // --- the structure ------------------------------------------------

    /// A table's pointers to its columns, rows and items, which follow it
    /// in its form's resource, whatever they said.
    pub(super) fn place_table(&mut self, at: u32) -> Answer {
        let (columns, rows) = (self.count(at, COLUMNS)?, self.count(at, ROWS)?);
        let column_attrs = at + TABLE_SIZE;
        let row_attrs = column_attrs + columns * COLUMN_SIZE;
        let items = row_attrs + rows * ROW_SIZE;
        for (field, place) in [
            (COLUMN_ATTRS, column_attrs),
            (ROW_ATTRS, row_attrs),
            (ITEMS, items),
        ] {
            self.write32(at + field, place)?;
        }
        // Every column shows editing until the program says not
        // [measured: case:dateedit#typed, the Date Book's time column
        // inverted, which it never turns on].
        for column in 0..columns {
            let flags = column_attrs + column * COLUMN_SIZE + COLUMN_FLAGS;
            let was = self.read16(flags)?;
            self.write16(flags, was | COLUMN_EDIT_INDICATOR)?;
        }
        Ok(())
    }

    /// The alert a table routine gives of a row or a column the table has
    /// not, each told as a number without a sign.
    pub(super) fn table_checks(&self, selector: u16) -> Answer {
        // Focus looked at before them.
        if selector == GRAB_FOCUS && self.read16(self.arg32(0)? + ATTR)? & EDITING != 0 {
            return Ok(());
        }
        let line = |checks: &[(u16, u16)]| checks.iter().find(|check| check.0 == selector).map(|check| check.1);
        let past = |offset: u32, field: u32| -> Result<bool, Stop> {
            Ok(u32::from(self.arg16(offset)?) >= self.count(self.arg32(0)?, field)?)
        };
        let checks = [
            (line(&ITEM_CHECKS), 6, COLUMNS),
            (line(&ITEM_CHECKS).map(|line| line + 1), 4, ROWS),
            (line(&ROW_CHECKS), 4, ROWS),
            (line(&COLUMN_CHECKS), 4, COLUMNS),
        ];
        for (line, offset, field) in checks {
            if let Some(line) = line
                && past(offset, field)?
            {
                return super::fatal("Table.c", line, "Invalid parameter");
            }
        }
        Ok(())
    }

    fn count(&self, table: u32, field: u32) -> Result<u32, Stop> {
        Ok(u32::from(self.read16(table + field)?))
    }

    fn column_at(&self, table: u32, column: u16) -> Result<u32, Stop> {
        if u32::from(column) >= self.count(table, COLUMNS)? {
            return fault(format!("column {column} of a table of fewer"));
        }
        Ok(self.read32(table + COLUMN_ATTRS)? + u32::from(column) * COLUMN_SIZE)
    }

    /// Whether a table drawn calls the program: a column of it usable, with
    /// a routine to draw or to load its items.
    pub(super) fn table_calls(&self, table: u32) -> Result<bool, Stop> {
        for column in 0..self.count(table, COLUMNS)? {
            let at = self.column_at(table, column as u16)?;
            let routines = self.read32(at + COLUMN_DRAW)? | self.read32(at + COLUMN_LOAD)?;
            if self.read16(at + COLUMN_FLAGS)? & COLUMN_USABLE != 0 && routines != 0 {
                return Ok(true);
            }
        }
        Ok(false)
    }

    fn row_at(&self, table: u32, row: u16) -> Result<u32, Stop> {
        if u32::from(row) >= self.count(table, ROWS)? {
            return fault(format!("row {row} of a table of fewer"));
        }
        Ok(self.read32(table + ROW_ATTRS)? + u32::from(row) * ROW_SIZE)
    }

    fn item_at(&self, table: u32, row: u16, column: u16) -> Result<u32, Stop> {
        self.column_at(table, column)?;
        let index = u32::from(row) * self.count(table, COLUMNS)? + u32::from(column);
        Ok(self.read32(table + ITEMS)? + self.row_at(table, row).map(|_| index)? * ITEM_SIZE)
    }

    fn row_flag(&self, table: u32, row: u16, flag: u16) -> Result<bool, Stop> {
        Ok(self.read16(self.row_at(table, row)? + ROW_FLAGS)? & flag != 0)
    }

    fn set_row_flag(&mut self, table: u32, row: u16, flag: u16, on: bool) -> Answer {
        let at = self.row_at(table, row)? + ROW_FLAGS;
        let flags = self.read16(at)?;
        self.write16(at, if on { flags | flag } else { flags & !flag })
    }

    /// The rows drawn, from the top row, the usable ones, each under the
    /// last, while they fit [measured: case:tables#hidden]: each with its
    /// top and height.
    /// A row's rectangle, whether rows above it are usable or not: the
    /// table's left and width, the rows' heights from the top added.
    pub(super) fn row_rectangle(&self, table: u32, row: u16) -> Result<[i32; 4], Stop> {
        let [left, mut top, width, _] = self.rect_at_table(table)?;
        for above in 0..row {
            top += i32::from(self.read16(self.row_at(table, above)? + ROW_HEIGHT)? as i16);
        }
        let tall = i32::from(self.read16(self.row_at(table, row)? + ROW_HEIGHT)? as i16);
        Ok([left, top, width, tall])
    }

    /// Whether a row is usable and selectable.
    pub(super) fn row_usable_selectable(&self, table: u32, row: u16) -> Result<(bool, bool), Stop> {
        Ok((
            self.row_flag(table, row, ROW_USABLE)?,
            self.row_flag(table, row, ROW_SELECTABLE)?,
        ))
    }

    /// An item's number, set and read.
    pub(super) fn set_item_number(&mut self, table: u32, row: u16, value: u16) -> Answer {
        let item = self.item_at(table, row, 0)?;
        self.write16(item + ITEM_INT, value)
    }
    pub(super) fn item_number(&self, table: u32, row: u16) -> Result<u16, Stop> {
        let item = self.item_at(table, row, 0)?;
        self.read16(item + ITEM_INT)
    }

    /// A row made usable, or not, and selectable, or not.
    pub(super) fn set_row_usable(&mut self, table: u32, row: u16, usable: bool, selectable: bool) -> Answer {
        self.set_row_flag(table, row, ROW_USABLE, usable)?;
        self.set_row_flag(table, row, ROW_SELECTABLE, selectable)
    }

    fn placed_rows(&self, table: u32) -> Result<Vec<(u16, i32, i32)>, Stop> {
        let [_, top, ..] = self.rect_at_table(table)?;
        let mut placed = Vec::new();
        let mut y = top;
        for row in self.read16(table + TOP_ROW)?..self.read16(table + ROWS)? {
            if !self.row_flag(table, row, ROW_USABLE)? {
                continue;
            }
            // Every usable row, one under another, past the table's foot
            // too [measured: case:tablepartial#open, a row across the
            // foot and one under it drawn, and tapped].
            let tall = i32::from(self.read16(self.row_at(table, row)? + ROW_HEIGHT)? as i16);
            placed.push((row, y, tall));
            y += tall;
        }
        Ok(placed)
    }

    /// The usable columns, each with its left and width; each after the
    /// last and the space after it [measured: case:tables#get].
    fn placed_columns(&self, table: u32) -> Result<Vec<(u16, i32, i32)>, Stop> {
        let [left, ..] = self.rect_at_table(table)?;
        let mut placed = Vec::new();
        let mut x = left;
        for column in 0..self.read16(table + COLUMNS)? {
            let at = self.column_at(table, column)?;
            if self.read16(at + COLUMN_FLAGS)? & COLUMN_USABLE == 0 {
                continue;
            }
            let wide = i32::from(self.read16(at)? as i16);
            placed.push((column, x, wide));
            x += wide + i32::from(self.read16(at + COLUMN_SPACING)? as i16);
        }
        Ok(placed)
    }

    /// A table's rectangle erased, for what it costs.
    pub(super) fn table_erased_clocks(&self) -> Result<f64, Stop> {
        let [_, _, width, height] = self.rect_at_table(self.arg32(0)?)?;
        Ok(self.erased_clocks(width, height))
    }

    fn rect_at_table(&self, table: u32) -> Result<[i32; 4], Stop> {
        let (l, t, w, h) = self.plain_rectangle(table + BOUNDS)?;
        Ok([l, t, w, h])
    }

    fn item_bounds(&self, table: u32, row: u16, column: u16) -> Result<Option<[i32; 4]>, Stop> {
        let rows = self.placed_rows(table)?;
        let columns = self.placed_columns(table)?;
        let found = rows
            .iter()
            .find(|(r, ..)| *r == row)
            .and_then(|&(_, y, tall)| {
                columns
                    .iter()
                    .find(|(c, ..)| *c == column)
                    .map(|&(_, x, wide)| [x, y, wide, tall])
            });
        Ok(found)
    }

    /// Where an item is, or would be, as `TblGetItemBounds` reckons it: below the usable rows from the top one to it, right of
    /// the usable columns before it and their spaces; its column's width,
    /// and its row's height for text, else its font's line [read out:
    /// Palm III ROM 3.0 +$4E2C4, `TblGetItemBounds`]. Handy Shopper asks
    /// of a column not usable.
    fn bounds_of_item(&self, table: u32, row: u16, column: u16) -> Result<[i32; 4], Stop> {
        let [mut x, mut y, ..] = self.rect_at_table(table)?;
        for above in self.read16(table + TOP_ROW)?..row {
            if self.row_flag(table, above, ROW_USABLE)? {
                y += i32::from(self.read16(self.row_at(table, above)? + ROW_HEIGHT)? as i16);
            }
        }
        for before in 0..column {
            let at = self.column_at(table, before)?;
            if self.read16(at + COLUMN_FLAGS)? & COLUMN_USABLE != 0 {
                x += i32::from(self.read16(at)? as i16) + i32::from(self.read16(at + COLUMN_SPACING)? as i16);
            }
        }
        let wide = i32::from(self.read16(self.column_at(table, column)?)? as i16);
        let item = self.item_at(table, row, column)?;
        let tall = if matches!(self.byte(item)?, TEXT_ITEM | TEXT_NOTE_ITEM | NARROW_TEXT_ITEM) {
            i32::from(self.read16(self.row_at(table, row)? + ROW_HEIGHT)? as i16)
        } else {
            Self::measured(self.byte(item + ITEM_FONT)?, b"")?.1
        };
        Ok([x, y, wide, tall])
    }

    /// The item under a point, if any.
    fn item_under(&self, table: u32, (x, y): (i32, i32)) -> Result<Option<(u16, u16)>, Stop> {
        let row = self
            .placed_rows(table)?
            .into_iter()
            .find(|&(_, top, tall)| (top..top + tall).contains(&y));
        let column = self
            .placed_columns(table)?
            .into_iter()
            .find(|&(_, left, wide)| (left..left + wide).contains(&x));
        Ok(row
            .zip(column)
            .map(|((row, ..), (column, ..))| (row, column)))
    }

    // --- drawing ------------------------------------------------------

    /// The steps that draw a table: every row placed, or the invalid ones
    /// only; and below the last, to the table's bottom, erased.
    fn table_steps(&mut self, table: u32, invalid_only: bool, restore: bool) -> Result<VecDeque<Step>, Stop> {
        let [left, top, width, height] = self.rect_at_table(table)?;
        let columns = self.placed_columns(table)?;
        let mut steps = VecDeque::new();
        let mut bottom = top;
        for (row, y, tall) in self.placed_rows(table)? {
            bottom = y + tall;
            if invalid_only && !self.row_flag(table, row, ROW_INVALID)? {
                continue;
            }
            // An invalid row erased first, the table's whole width; drawn
            // whole, nothing [read out: Palm III ROM 3.0 +$4DF24, +$4DD98;
            // measured: case:tableelsewhere#over black].
            if invalid_only {
                steps.push_back(Step::Erase([left, y, width, tall]));
                // As that row is come to (case:addrlookup, traced).
                steps.push_back(Step::Spent(self.erased_clocks(width, tall) as u64));
            }
            for &(column, x, wide) in &columns {
                // A number leaves the font bold, and every other item as it
                // was, a column's routine called with the font as the item
                // before left it [read out: Palm III ROM 3.0 +$4C9C4,
                // +$4C91E, +$4CB64, +$4CC52; measured: case:tablecustom,
                // case:tables#open, case:tableboxtap#open].
                if self.byte(self.item_at(table, row, column)?)? == NUMERIC_ITEM {
                    steps.push_back(Step::Font(BOLD));
                }
                steps.push_back(Step::Item {
                    table,
                    row,
                    column,
                    bounds: [x, y, wide, tall],
                });
            }
            steps.push_back(Step::Valid { table, row });
        }
        // Drawn whole, not again, what is edited or selected marked so
        // after every row [read out: Palm III ROM 3.0 +$4DDF4, +$4DF92;
        // measured: case:addrdelete#listed, the Address Book's selection
        // made before its form is drawn; case:tblcalls].
        if !invalid_only {
            steps.push_back(Step::Marked(table));
        }
        if bottom < top + height {
            let below = top + height - bottom;
            steps.push_back(Step::Erase([left, bottom, width, below]));
            // Of one drawn whole; one drawn again has it in its own.
            if !invalid_only {
                let erased = self.erased_clocks(width, below);
                steps.push_back(Step::Spent(770 + erased as u64));
            }
        }
        // The font as it was after, where a form draws the table
        // [measured: case:tables#open]; `TblDrawTable` leaves it as the
        // last item did [measured: case:tablecustom, after].
        if restore {
            steps.push_back(Step::Font(self.font));
        }
        let attr = self.read16(table + ATTR)?;
        self.write16(table + ATTR, attr | VISIBLE)?;
        Ok(steps)
    }

    /// Steps done in order, until one calls the program's own code: the
    /// rest wait for it to return (`drawing_called_back`).
    pub(super) fn run_steps(&mut self, mut steps: VecDeque<Step>) -> Answer {
        while let Some(step) = steps.pop_front() {
            match step {
                Step::Object { kind, at, .. } if kind == TABLE => {
                    let mut more = self.table_steps(at, false, true)?;
                    more.extend(steps);
                    steps = more;
                }
                Step::Object { form, kind, at } => self.draw_object(form, kind, at)?,
                Step::Draw(window) => self.draw = window,
                Step::Clip(clip) => self.clip_to(clip)?,
                Step::Closed(form) => self.close_told(form)?,
                Step::Font(font) => self.font = font,
                Step::Visible(form) => self.set_visible(form)?,
                Step::Spent(clocks) => self.cpu.cycles += clocks,
                Step::Valid { table, row } => self.set_row_flag(table, row, ROW_INVALID, false)?,
                Step::Loaded {
                    table,
                    row,
                    column,
                    bounds,
                    slots,
                } => {
                    self.draw_loaded(table, row, column, bounds, slots)?;
                    // A narrow item's space at the right, the column's
                    // routine to draw, given the item's whole rectangle,
                    // draws in [measured: case:datewrite, the Date Book's
                    // note icon].
                    let item = self.item_at(table, row, column)?;
                    if self.byte(item)? == NARROW_TEXT_ITEM {
                        let routine = self.read32(self.column_at(table, column)? + COLUMN_DRAW)?;
                        if routine != 0 {
                            return self.call_drawing(routine, table, row, column, bounds, steps);
                        }
                    }
                }
                Step::Refit(table) => self.refit_edited(table)?,
                Step::Marked(table) => self.mark_current(table)?,
                Step::Grabbed {
                    table,
                    row,
                    column,
                    slots,
                } => {
                    // A tap's routine answering an error: nothing edited
                    // [read out: Palm III ROM 3.0 +$4D836; measured:
                    // case:tblload#an error, text tapped].
                    let failed = self.read32(self.column_at(table, column)? + COLUMN_LOAD)? != 0
                        && self.cpu.registers.d[0] & 0xFFFF != 0;
                    if failed && matches!(steps.front(), Some(Step::Tapped { .. })) {
                        steps.pop_front();
                        let attr = self.read16(table + ATTR)?;
                        self.write16(table + ATTR, attr & !EDITING)?;
                    } else {
                        let tapped = matches!(steps.front(), Some(Step::Tapped { .. }));
                    self.cpu.cycles += if tapped { 0 } else { self.grabbed_clocks_of(table, slots)? };
                    self.grabbed(table, row, column, slots)?;
                    }
                }
                Step::Saved { table, row, column } => {
                    let changed = self.cpu.registers.d[0] & 0xFF != 0;
                    self.saved(table, row, column)?;
                    // Its answer true, the rows it said invalid drawn
                    // [read out: Palm III ROM 3.0 +$4D70A; measured:
                    // case:tblrelease#answered true].
                    if changed && self.read16(table + ATTR)? & VISIBLE != 0 {
                        let invalid = self.table_steps(table, true, true)?;
                        let mut more = self.clipped(table, invalid)?;
                        more.extend(steps);
                        steps = more;
                    }
                }
                Step::Tapped {
                    form,
                    table,
                    point,
                    event,
                    data,
                } => self.text_tapped(form, table, point, event, &data, false)?,
                Step::Answer(answer) => self.cpu.registers.d[0] = answer,
                Step::Focus { form, index } => self.give_focus(form, index)?,
                Step::Erase(bounds) => {
                    if bounds[3] > 0 {
                        self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
                    }
                }
                Step::Item {
                    table,
                    row,
                    column,
                    bounds,
                } => {
                    let item = self.item_at(table, row, column)?;
                    if Self::is_text(self.byte(item)?) {
                        let routine = self.read32(self.column_at(table, column)? + COLUMN_LOAD)?;
                        return self.call_loading(routine, table, row, column, bounds, steps);
                    }
                    if self.byte(item)? == CUSTOM_ITEM {
                        let routine = self.read32(self.column_at(table, column)? + COLUMN_DRAW)?;
                        if routine != 0 {
                            return self.call_drawing(routine, table, row, column, bounds, steps);
                        }
                    } else {
                        self.draw_item(item, bounds)?;
                    }
                }
            }
        }
        Ok(())
    }

    /// A column's routine called, `(void *tableP, Int16 row, Int16 column,
    /// RectangleType *bounds)`, the rectangle on the stack under its
    /// arguments, as the ROM's own call leaves it.
    fn call_drawing(
        &mut self,
        routine: u32,
        table: u32,
        row: u16,
        column: u16,
        bounds: [i32; 4],
        steps: VecDeque<Step>,
    ) -> Answer {
        // Its item looked at and the routine called (`ScoreShe`'s, Money's
        // and `JFile`'s rows, traced, each within 20).
        self.cpu.cycles += 2_450;
        let (resume, sp) = (self.cpu.registers.pc, self.cpu.registers.sp());
        let rectangle = sp - 8;
        self.write_rectangle(rectangle, bounds)?;
        let mut at = rectangle;
        at -= 4;
        self.write32(at, rectangle)?;
        at -= 2;
        self.write16(at, column)?;
        at -= 2;
        self.write16(at, row)?;
        at -= 4;
        self.write32(at, table)?;
        at -= 4;
        self.write32(at, super::CALLED_BACK)?;
        self.cpu.registers.set_sp(at);
        self.cpu.registers.pc = routine;
        self.forms
            .waiting
            .push(Waiting::Drawing { resume, sp, steps });
        Ok(())
    }

    /// A column's routine to load a text item called, `Err (void *tableP,
    /// Int16 row, Int16 column, Boolean editable, MemHandle *dataH, Int16
    /// *dataOffset, Int16 *dataSize, FieldPtr fld)`, not to edit: the
    /// handle, offset and size it answers in slots under the stack, and the
    /// table's own field given it.
    fn call_loading(
        &mut self,
        routine: u32,
        table: u32,
        row: u16,
        column: u16,
        bounds: [i32; 4],
        mut steps: VecDeque<Step>,
    ) -> Answer {
        let slots = self.cpu.registers.sp() - 8;
        steps.push_front(Step::Loaded {
            table,
            row,
            column,
            bounds,
            slots,
        });
        self.call_load_routine(routine, table, row, column, Some(bounds), steps)
    }

    /// A text item's routine called to load it, to be drawn in bounds or,
    /// without them, edited, the steps after it waiting; the field given the
    /// item's bounds and font before, which the routine may change
    /// [measured: case:corpus/todopluskeys, made narrower for an icon at
    /// its right]; the slots it answers in are just under the stack.
    /// Without one, the field has no text [read out: Palm III ROM 3.0
    /// +$4C8AA; measured: case:tblload].
    fn call_load_routine(
        &mut self,
        routine: u32,
        table: u32,
        row: u16,
        column: u16,
        drawn: Option<[i32; 4]>,
        steps: VecDeque<Step>,
    ) -> Answer {
        let editable = drawn.is_none();
        let (resume, sp) = (self.cpu.registers.pc, self.cpu.registers.sp());
        let slots = sp - 8;
        self.write(slots, &[0; 8])?;
        // To draw, a field of its own on the stack, the table's left as it
        // is with the item edited [measured: case:datelinefeed, its trace].
        let mut at = slots;
        let field = if editable {
            table + TABLE_FIELD
        } else {
            at -= FIELD_SIZE;
            self.write(at, &[0; FIELD_SIZE as usize])?;
            self.forget_field(at);
            at
        };
        let fixed = self.row_flag(table, row, ROW_STATIC)?;
        // The field cleared and made ready (case:corpus/dateround, traced).
        if !editable {
            self.cpu.cycles += 4_950;
        }
        self.ready_table_field(field, fixed, editable)?;
        if editable {
            self.release_field_text(field)?;
        }
        let item = self.item_at(table, row, column)?;
        let bounds = match drawn {
            None => self.item_bounds(table, row, column)?,
            drawn => drawn,
        };
        if let Some([x, y, wide, tall]) = bounds {
            let wide = self.text_wide(item, wide)?;
            // No taller than what is left of the table below its top, but
            // where it is past the foot: a line that does not fit is not
            // drawn [read out: +$4C81A to +$4C868; measured:
            // case:datezoo6#22].
            let [_, top, _, height] = self.rect_at_table(table)?;
            let left = top + height - y;
            let tall = if left < 0 { tall } else { tall.min(left) };
            self.write_rectangle(field + 2, [x, y, wide, tall])?;
        }
        self.write(field + 38, &[self.byte(item + ITEM_FONT)?])?;
        if routine == 0 {
            return self.run_steps(steps);
        }
        for word in [field, slots + 6, slots + 4, slots] {
            at -= 4;
            self.write32(at, word)?;
        }
        at -= 2;
        // A Boolean, in the first byte of its word.
        self.write16(at, if editable { 0x0100 } else { 0 })?;
        at -= 2;
        self.write16(at, column)?;
        at -= 2;
        self.write16(at, row)?;
        at -= 4;
        self.write32(at, table)?;
        at -= 4;
        self.write32(at, super::CALLED_BACK)?;
        self.cpu.registers.set_sp(at);
        self.cpu.registers.pc = routine;
        self.forms
            .waiting
            .push(Waiting::Drawing { resume, sp, steps });
        Ok(())
    }

    /// A text item drawn with what its routine loaded: the text in the
    /// field the routine was given, in the item's font, as wide as the item less the
    /// note's place where it has one; and the note's glyph at its right
    /// [measured: case:todo#first].
    fn draw_loaded(
        &mut self,
        table: u32,
        row: u16,
        column: u16,
        [x, y, wide, _]: [i32; 4],
        slots: u32,
    ) -> Answer {
        let item = self.item_at(table, row, column)?;
        let (handle, offset, size) = (
            self.read32(slots)?,
            self.read16(slots + 4)?,
            self.read16(slots + 6)?,
        );
        let note = self.byte(item)? == TEXT_NOTE_ITEM;
        // The routine may have given the field its text itself, which what
        // it answers does not change [read out: Palm III ROM 3.0 +$4C8E0;
        // measured: case:tblload#its own].
        let field = slots - FIELD_SIZE;
        let own = self.read32(field + super::fields::HANDLE)?;
        // Without a handle, the field drawn empty: its underline all the
        // same [measured: case:datebook#first, the Date Book's empty
        // hours].
        let (text, length) = if own != 0 {
            (
                self.read32(field + super::fields::TEXT)?,
                self.read16(field + super::fields::LENGTH)?,
            )
        } else if handle == 0 {
            (0, 0)
        } else {
            let (chunk, _) = self.handle(handle, "a table's text")?;
            let text = chunk + u32::from(offset);
            let mut length = 0;
            while length < size && self.byte(text + u32::from(length))? != 0 {
                length += 1;
            }
            (text, length)
        };
        // Besides its drawing, the field given the text and let go of it
        // (the Address Book's edit view, its rows traced); of no text, as
        // the Date Book's empty hours, little (35 traced).
        self.cpu.cycles += if own == 0 && handle == 0 { 10_000 } else { 52_500 };
        self.draw_table_text(field, text, length)?;
        // The stack left clear of it.
        self.write(slots - FIELD_SIZE, &[0; FIELD_SIZE as usize])?;
        if note {
            let (glyph, _) = Self::measured(NOTE_FONT, &[NOTE_GLYPH])?;
            self.draw_text(NOTE_FONT, &[NOTE_GLYPH], (x + wide - glyph, y), Ink::Paint)?;
        }
        Ok(())
    }

    /// A column's routine has returned: the drawing goes on.
    pub(super) fn drawing_called_back(
        &mut self,
        resume: u32,
        sp: u32,
        steps: VecDeque<Step>,
    ) -> Answer {
        self.cpu.registers.pc = resume;
        self.cpu.registers.set_sp(sp);
        self.run_steps(steps)
    }

    /// An item of the system's own drawing, in its rectangle, erased
    /// already [measured: case:tables#open]: a checkbox's glyph; a label's
    /// text and a colon, to the right; a number in bold, centered; a date
    /// as month and day, three in from the right, marked where it has come, or a line where it is
    /// none. A time, nothing, in Palm OS 3.0, whatever its value and the
    /// time's format [measured: case:tabletime#open, #24 hours].
    fn draw_item(&mut self, item: u32, [x, y, wide, _]: [i32; 4]) -> Answer {
        let value = self.read16(item + ITEM_INT)? as i16;
        // Its text measured and drawn, the characters mostly (the same
        // rows' labels and popups, traced).
        let chars = match self.byte(item)? {
            LABEL_ITEM => self.string(self.read32(item + ITEM_PTR)?)?.len() + 1,
            DATE_ITEM => 4,
            NUMERIC_ITEM => (value as u16).to_string().len(),
            _ => 1,
        };
        // A number made into its digits first (case:trapcost37).
        let made = if self.byte(item)? == NUMERIC_ITEM { 2_000 } else { 0 };
        // A popup's is its trigger's, below.
        if self.byte(item)? != POPUP_ITEM {
            self.cpu.cycles += 10_000 + made + 5_700 * chars as u64;
        }
        match self.byte(item)? {
            CHECKBOX_ITEM => {
                // A control as wide as its column, kept within it [read out:
                // Palm III ROM 3.0 +$4CB3C; measured: case:tblcalls].
                let (_, tall) = Self::measured(CHECK_FONT, b"")?;
                self.draw_text_within([x, y, wide, tall], CHECK_FONT, &[u8::from(value != 0)], (x, y), Ink::Paint)
            }
            // A label in the standard font, whatever the item's own
            // [measured: case:tablefonts#open, labels bold, large and
            // large bold].
            LABEL_ITEM => {
                let font = 0;
                let mut text = self.string(self.read32(item + ITEM_PTR)?)?;
                text.push(b':');
                let (width, _) = Self::measured(font, &text)?;
                self.draw_text(font, &text, (x + wide - width, y), Ink::Paint)
            }
            NUMERIC_ITEM => {
                // Without a sign; one wider than its column begins far off
                // to the right, half of what is left as if without a sign
                // too [read out: Palm III ROM 3.0 +$4C9DC, +$4CA1C].
                let text = (value as u16).to_string().into_bytes();
                let (width, _) = Self::measured(BOLD, &text)?;
                let by = i32::from((wide - width + 1) as u16 >> 1);
                self.draw_text(BOLD, &text, (i32::from((x + by) as i16), y), Ink::Paint)
            }
            DATE_ITEM => {
                if value == -1 {
                    // A line six wide, not a glyph [measured:
                    // case:tables#open].
                    return self.rectangle_in_draw([x + wide - 7, y + 6, 6, 1], 0, Mode::Draw);
                }
                let date = value as u16;
                let text = format!("{}/{}", date >> 5 & 15, date & 31).into_bytes();
                let (width, _) = Self::measured(STANDARD, &text)?;
                let left = x + wide - width - 3;
                self.draw_text(STANDARD, &text, (left, y), Ink::Paint)?;
                // Today's or one gone by, marked, in bold [read out: Palm
                // III ROM 3.0 +$4CDAA to +$4CE2C; measured:
                // case:tableboxtap#open].
                let (year, month, day) = date_of(i64::from(self.seconds_now()) / DAY);
                let own = (1904 + i64::from(date >> 9), i64::from(date >> 5 & 15), i64::from(date & 31));
                if own <= (year, month, day) {
                    self.draw_text(BOLD, b"!", (left + width + 1, y), Ink::Paint)?;
                }
                Ok(())
            }
            POPUP_ITEM => {
                // A popup trigger made on the stack, as wide as its column
                // and as tall as the standard font, whatever the item's,
                // its label the list's item of the number, or none past its
                // items, anchored at the right; and a colon at the column's
                // end [read out: Palm III ROM 3.0 +$4CB64 to +$4CC2A;
                // measured: case:addredit, case:tblzoo].
                let label = self.selection_text(self.read32(item + ITEM_PTR)?, value as u16)?;
                let control = (self.cpu.registers.sp() - 20) & !1;
                self.write(control, &[0; 20])?;
                let (_, tall) = Self::measured(STANDARD, b"")?;
                self.write_rectangle(control + 2, [x, y, wide, tall])?;
                // Usable and enabled, and the style.
                self.write(control + 14, &[0xC0, 0, super::forms::POPUP_TRIGGER])?;
                self.set_label(control, label)?;
                // Its name made to fit, and the colon, besides the trigger.
                let clocks = 13_000.0 + self.control_clocks(self.forms.active, control, None, false)?;
                self.cpu.cycles += clocks as u64;
                self.draw_control(control)?;
                let (colon, _) = Self::measured(STANDARD, b":")?;
                self.draw_text(STANDARD, b":", (x + wide - colon, y), Ink::Paint)
            }
            TIME_ITEM => Ok(()),
            style => fault(format!("a table item of style {style}: not measured")),
        }
    }

    /// The table drawn where drawing is set [measured:
    /// case:tableelsewhere], its routines called.
    fn draw_table_steps(&mut self, table: u32, invalid_only: bool) -> Answer {
        let steps = self.table_steps(table, invalid_only, invalid_only)?;
        if invalid_only {
            return self.run_clipped(table, steps);
        }
        self.run_steps(steps)
    }

    /// The steps of a table redrawn, the clip its bounds meanwhile, in
    /// place of the program's though that be smaller, and then as it was
    /// [read out: Palm III ROM 3.0 +$4DE98, +$4E038; measured:
    /// case:tableclip].
    fn run_clipped(&mut self, table: u32, steps: VecDeque<Step>) -> Answer {
        let steps = self.clipped(table, steps)?;
        self.run_steps(steps)
    }

    fn clipped(&mut self, table: u32, mut steps: VecDeque<Step>) -> Result<VecDeque<Step>, Stop> {
        let clip = self.drawing_clip()?;
        self.clip_to(self.rect_at_table(table)?)?;
        steps.push_back(Step::Clip([
            clip.left,
            clip.top,
            clip.right - clip.left,
            clip.bottom - clip.top,
        ]));
        Ok(steps)
    }

    // --- the traps ----------------------------------------------------

    fn table_arg(&self) -> Result<u32, Stop> {
        self.arg32(0)
    }

    /// `void TblDrawTable(TableType *tableP)`.
    pub(super) fn tbl_draw_table(&mut self) -> Answer {
        let table = self.table_arg()?;
        self.draw_table_steps(table, false)
    }

    /// `void TblRedrawTable(TableType *tableP)`: its invalid rows
    /// [measured: case:tables#redrawn]; of a table not yet shown, nothing,
    /// none of its routines called [measured: case:tablecheck, Mass
    /// Transit's before its form is drawn].
    pub(super) fn tbl_redraw_table(&mut self) -> Answer {
        let table = self.table_arg()?;
        if self.read16(table + ATTR)? & VISIBLE == 0 {
            return Ok(());
        }
        // The row edited among them, the insertion point off meanwhile,
        // and its field put where the row now is [read out: +$4DEEC,
        // +$4DF96; measured: case:datelinefeed, the Date Book's event
        // moved up to another row].
        let row = self.read16(table + CURRENT_ROW)?;
        let edited = self.read16(table + ATTR)? & EDITING != 0
            && row >= self.read16(table + TOP_ROW)?
            && self.row_flag(table, row, ROW_USABLE)?
            && self.row_flag(table, row, ROW_INVALID)?;
        if !edited {
            return self.draw_table_steps(table, true);
        }
        self.insertion_enable(false)?;
        let mut steps = self.table_steps(table, true, true)?;
        steps.push_back(Step::Refit(table));
        self.run_clipped(table, steps)
    }

    /// What a table drawn whole is marked with: the indicators of the row
    /// it edits, or else its selection.
    fn mark_current(&mut self, table: u32) -> Answer {
        let attr = self.read16(table + ATTR)?;
        let (row, column) = (self.read16(table + CURRENT_ROW)?, self.read16(table + CURRENT_COLUMN)?);
        if attr & EDITING != 0 {
            self.invert_edit_indicators(table, row, column)
        } else if attr & SELECTED != 0 {
            let bounds = self.bounds_of_item(table, row, column)?;
            self.rectangle_in_draw(bounds, 0, Mode::Invert)
        } else {
            Ok(())
        }
    }

    /// The indicators of the row edited inverted, the table's field given
    /// the item's bounds, and the insertion point on [read out: +$4DF96].
    fn refit_edited(&mut self, table: u32) -> Answer {
        let (row, column) = (self.read16(table + CURRENT_ROW)?, self.read16(table + CURRENT_COLUMN)?);
        self.invert_edit_indicators(table, row, column)?;
        let [x, y, wide, tall] = self.bounds_of_item(table, row, column)?;
        let wide = self.text_wide(self.item_at(table, row, column)?, wide)?;
        let field = table + TABLE_FIELD;
        self.write_rectangle(field + 2, [x, y, wide, tall])?;
        self.set_insertion(field, self.insertion(field))?;
        self.insertion_enable(true)
    }

    /// `void TblEraseTable(TableType *tableP)`: its bounds erased, it not
    /// shown, and its selection let go of: drawn again, none is inverted
    /// [measured: case:mailreply#outbox, Mail's list after another
    /// category, its message selected before].
    pub(super) fn tbl_erase_table(&mut self) -> Answer {
        let table = self.table_arg()?;
        let bounds = self.rect_at_table(table)?;
        self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
        let attr = self.read16(table + ATTR)?;
        self.write16(table + ATTR, attr & !(VISIBLE | SELECTED))
    }

    fn row_arg(&self, offset: u32) -> Result<u16, Stop> {
        self.arg16(offset)
    }

    pub(super) fn tbl_set_item_style(&mut self) -> Answer {
        let item = self.item_at(self.table_arg()?, self.row_arg(4)?, self.arg16(6)?)?;
        let style = self.byte(self.cpu.registers.sp() + 8)?;
        self.write(item, &[style])?;
        // Its column shows editing or not by it: of text, not [read out:
        // Palm III ROM 3.0 +$4E814; measured: case:tblrelease#as they
        // come].
        let flags = self.column_at(self.table_arg()?, self.arg16(6)?)? + COLUMN_FLAGS;
        let was = self.read16(flags)? & !COLUMN_EDIT_INDICATOR;
        self.write16(flags, if Self::is_text(style) { was } else { was | COLUMN_EDIT_INDICATOR })
    }

    /// `void TblSetItemFont(TableType *tableP, Int16 row, Int16 column,
    /// FontID fontID)`.
    pub(super) fn tbl_set_item_font(&mut self) -> Answer {
        let item = self.item_at(self.table_arg()?, self.row_arg(4)?, self.arg16(6)?)?;
        let font = self.byte(self.cpu.registers.sp() + 8)?;
        self.write(item + ITEM_FONT, &[font])
    }

    /// `void TblSetRowHeight(TableType *tableP, Int16 row, Coord height)`:
    /// its height, and nothing marked to be drawn again [read out: Palm III
    /// ROM 3.0 +$4F412].
    pub(super) fn tbl_set_row_height(&mut self) -> Answer {
        let (table, row, height) = (self.table_arg()?, self.row_arg(4)?, self.arg16(6)?);
        let at = self.row_at(table, row)? + ROW_HEIGHT;
        self.write16(at, height)
    }

    pub(super) fn tbl_set_item_int(&mut self) -> Answer {
        let item = self.item_at(self.table_arg()?, self.row_arg(4)?, self.arg16(6)?)?;
        self.write16(item + ITEM_INT, self.arg16(8)?)
    }

    pub(super) fn tbl_get_item_int(&mut self) -> Answer {
        let item = self.item_at(self.table_arg()?, self.row_arg(4)?, self.arg16(6)?)?;
        let value = self.read16(item + ITEM_INT)? as i16;
        self.answer_number(i32::from(value))
    }

    pub(super) fn tbl_set_item_ptr(&mut self) -> Answer {
        let item = self.item_at(self.table_arg()?, self.row_arg(4)?, self.arg16(6)?)?;
        self.write32(item + ITEM_PTR, self.arg32(8)?)
    }

    pub(super) fn tbl_set_row_usable(&mut self) -> Answer {
        let on = self.byte(self.cpu.registers.sp() + 6)? & 1 != 0;
        self.set_row_flag(self.table_arg()?, self.row_arg(4)?, ROW_USABLE, on)
    }

    pub(super) fn tbl_row_usable(&mut self) -> Answer {
        let on = self.row_flag(self.table_arg()?, self.row_arg(4)?, ROW_USABLE)?;
        self.answer_number(i32::from(on))
    }

    /// `void TblSetRowSelectable(TableType *tableP, Int16 row, Boolean
    /// selectable)`: the row's flag, as `TblRowSelectable` reads it, the
    /// other rows' kept [measured: case:traps37].
    pub(super) fn tbl_set_row_selectable(&mut self) -> Answer {
        let on = self.byte(self.cpu.registers.sp() + 6)? & 1 != 0;
        self.set_row_flag(self.table_arg()?, self.row_arg(4)?, ROW_SELECTABLE, on)
    }

    /// `void TblSetRowStaticHeight(TableType *tableP, Int16 row, Boolean
    /// staticHeight)`: whether a text item's field in it is kept to its
    /// height, not growing as it is typed in [read out: Palm III ROM 3.0
    /// +$4EAFC; measured: case:tablestatic].
    pub(super) fn tbl_set_row_static_height(&mut self) -> Answer {
        let on = self.byte(self.cpu.registers.sp() + 6)? & 1 != 0;
        self.set_row_flag(self.table_arg()?, self.row_arg(4)?, ROW_STATIC, on)
    }

    pub(super) fn tbl_row_selectable(&mut self) -> Answer {
        let on = self.row_flag(self.table_arg()?, self.row_arg(4)?, ROW_SELECTABLE)?;
        self.answer_number(i32::from(on))
    }

    pub(super) fn tbl_row_invalid(&mut self) -> Answer {
        let on = self.row_flag(self.table_arg()?, self.row_arg(4)?, ROW_INVALID)?;
        self.answer_number(i32::from(on))
    }

    pub(super) fn tbl_mark_row_invalid(&mut self) -> Answer {
        self.set_row_flag(self.table_arg()?, self.row_arg(4)?, ROW_INVALID, true)
    }

    pub(super) fn tbl_mark_table_invalid(&mut self) -> Answer {
        let table = self.table_arg()?;
        for row in 0..self.read16(table + ROWS)? {
            self.set_row_flag(table, row, ROW_INVALID, true)?;
        }
        Ok(())
    }

    pub(super) fn tbl_set_column_usable(&mut self) -> Answer {
        let at = self.column_at(self.table_arg()?, self.arg16(4)?)? + COLUMN_FLAGS;
        let on = self.byte(self.cpu.registers.sp() + 6)? & 1 != 0;
        let flags = self.read16(at)?;
        self.write16(
            at,
            if on {
                flags | COLUMN_USABLE
            } else {
                flags & !COLUMN_USABLE
            },
        )
    }

    /// `void TblSetColumnWidth(TableType *tableP, Int16 column, Coord
    /// width)`.
    pub(super) fn tbl_set_column_width(&mut self) -> Answer {
        let at = self.column_at(self.table_arg()?, self.arg16(4)?)?;
        self.write16(at, self.arg16(6)?)
    }

    /// `void TblSetColumnSpacing(TableType *tableP, Int16 column, Coord
    /// spacing)`.
    pub(super) fn tbl_set_column_spacing(&mut self) -> Answer {
        let at = self.column_at(self.table_arg()?, self.arg16(4)?)?;
        self.write16(at + COLUMN_SPACING, self.arg16(6)?)
    }

    /// `void TblSetColumnEditIndicator(TableType *tableP, Int16 column,
    /// Boolean editIndicator)`: kept; what it draws is not yet measured.
    pub(super) fn tbl_set_column_edit_indicator(&mut self) -> Answer {
        let at = self.column_at(self.table_arg()?, self.arg16(4)?)? + COLUMN_FLAGS;
        let on = self.byte(self.cpu.registers.sp() + 6)? & 1 != 0;
        let flags = self.read16(at)?;
        self.write16(
            at,
            if on {
                flags | COLUMN_EDIT_INDICATOR
            } else {
                flags & !COLUMN_EDIT_INDICATOR
            },
        )
    }

    /// `void TblSetLoadDataProcedure(TableType *tableP, Int16 column,
    /// TableLoadDataFuncPtr loadDataFunc)`.
    pub(super) fn tbl_set_load_data_procedure(&mut self) -> Answer {
        let at = self.column_at(self.table_arg()?, self.arg16(4)?)?;
        self.write32(at + COLUMN_LOAD, self.arg32(6)?)
    }

    /// `void TblSetSaveDataProcedure(TableType *tableP, Int16 column,
    /// TableSaveDataFuncPtr saveDataFunc)`.
    pub(super) fn tbl_set_save_data_procedure(&mut self) -> Answer {
        let at = self.column_at(self.table_arg()?, self.arg16(4)?)?;
        self.write32(at + COLUMN_SAVE, self.arg32(6)?)
    }

    pub(super) fn tbl_set_custom_draw_procedure(&mut self) -> Answer {
        let at = self.column_at(self.table_arg()?, self.arg16(4)?)?;
        self.write32(at + COLUMN_DRAW, self.arg32(6)?)
    }

    pub(super) fn tbl_get_number_of_rows(&mut self) -> Answer {
        let rows = self.read16(self.table_arg()? + ROWS)?;
        self.answer_number(i32::from(rows))
    }

    pub(super) fn tbl_get_row_height(&mut self) -> Answer {
        let at = self.row_at(self.table_arg()?, self.row_arg(4)?)?;
        let height = self.read16(at + ROW_HEIGHT)? as i16;
        self.answer_number(i32::from(height))
    }

    pub(super) fn tbl_get_row_id(&mut self) -> Answer {
        let at = self.row_at(self.table_arg()?, self.row_arg(4)?)?;
        let id = self.read16(at)?;
        self.answer_number(i32::from(id))
    }

    pub(super) fn tbl_set_row_id(&mut self) -> Answer {
        let at = self.row_at(self.table_arg()?, self.row_arg(4)?)?;
        self.write16(at, self.arg16(6)?)
    }

    pub(super) fn tbl_get_row_data(&mut self) -> Answer {
        let at = self.row_at(self.table_arg()?, self.row_arg(4)?)?;
        self.cpu.registers.d[0] = self.read32(at + ROW_DATA)?;
        Ok(())
    }

    pub(super) fn tbl_set_row_data(&mut self) -> Answer {
        let at = self.row_at(self.table_arg()?, self.row_arg(4)?)?;
        self.write32(at + ROW_DATA, self.arg32(6)?)
    }

    /// `Boolean TblFindRowID(TableType *tableP, UInt16 id, Int16
    /// *rowP)` and `TblFindRowData(..., UInt32 data, Int16 *rowP)`: the
    /// first usable row of it; none found, the row not written
    /// [measured: case:tables#get; read out: +$4ECEA, +$4ED48; measured:
    /// case:mailreturn, the body's row pushed past the table's foot].
    fn find_row(&mut self, field: u32, wide: bool) -> Answer {
        let table = self.table_arg()?;
        let (want, pointer) = if wide {
            (self.arg32(4)?, self.arg32(8)?)
        } else {
            (u32::from(self.arg16(4)?), self.arg32(6)?)
        };
        for row in 0..self.read16(table + ROWS)? {
            if !self.row_flag(table, row, ROW_USABLE)? {
                continue;
            }
            let at = self.row_at(table, row)? + field;
            let value = if wide {
                self.read32(at)?
            } else {
                u32::from(self.read16(at)?)
            };
            if value == want {
                self.write16(pointer, row)?;
                return self.answer_number(1);
            }
        }
        self.answer_number(0)
    }

    pub(super) fn tbl_find_row_id(&mut self) -> Answer {
        self.find_row(0, false)
    }

    pub(super) fn tbl_find_row_data(&mut self) -> Answer {
        self.find_row(ROW_DATA, true)
    }

    pub(super) fn tbl_get_column_width(&mut self) -> Answer {
        let at = self.column_at(self.table_arg()?, self.arg16(4)?)?;
        let width = self.read16(at)? as i16;
        self.answer_number(i32::from(width))
    }

    pub(super) fn tbl_get_column_spacing(&mut self) -> Answer {
        let at = self.column_at(self.table_arg()?, self.arg16(4)?)?;
        let spacing = self.read16(at + COLUMN_SPACING)? as i16;
        self.answer_number(i32::from(spacing))
    }

    /// `void TblGetItemBounds(TableType *tableP, Int16 row, Int16 column,
    /// RectangleType *rP)`: where it is drawn.
    pub(super) fn tbl_get_item_bounds(&mut self) -> Answer {
        let (table, row, column) = (self.table_arg()?, self.row_arg(4)?, self.arg16(6)?);
        let bounds = self.bounds_of_item(table, row, column)?;
        self.write_rectangle(self.arg32(8)?, bounds)
    }

    pub(super) fn tbl_get_bounds(&mut self) -> Answer {
        let bounds = self.rect_at_table(self.table_arg()?)?;
        self.write_rectangle(self.arg32(4)?, bounds)
    }

    /// `void TblHasScrollBar(TableType *tableP, Boolean hasScrollBar)`: its
    /// attribute so, by its argument's lowest bit as the setters have it,
    /// and nothing drawn [read out: +$4FA10; measured: case:mail#new,
    /// Mail's new message; case:leftzoo2].
    pub(super) fn tbl_has_scroll_bar(&mut self) -> Answer {
        let table = self.table_arg()?;
        let has = self.byte(self.cpu.registers.sp() + 4)? & 1 != 0;
        let attr = self.read16(table + ATTR)?;
        let attr = if has { attr | HAS_SCROLL_BAR } else { attr & !HAS_SCROLL_BAR };
        self.write16(table + ATTR, attr)
    }

    /// `void TblSetBounds(TableType *tableP, const RectangleType *rP)`:
    /// the bounds, nothing drawn [measured: case:mail#launch, Mail fitting
    /// its list to its form before drawing; case:mailshow#sorted, the list
    /// shown, its trace: `TblSetBounds`, then Mail's own `TblEraseTable`
    /// and `TblDrawTable`].
    pub(super) fn tbl_set_bounds(&mut self) -> Answer {
        let table = self.table_arg()?;
        let from = self.arg32(4)?;
        for offset in (0..8).step_by(2) {
            self.write16(table + BOUNDS + offset, self.read16(from + offset)?)?;
        }
        Ok(())
    }

    /// `Int16 TblGetLastUsableRow(TableType *tableP)`: the last row
    /// placed [measured: case:tables#hidden].
    pub(super) fn tbl_get_last_usable_row(&mut self) -> Answer {
        let last = self
            .placed_rows(self.table_arg()?)?
            .last()
            .map(|&(row, ..)| row);
        self.answer_number(last.map_or(NO_ROW, i32::from))
    }

    pub(super) fn tbl_editing(&mut self) -> Answer {
        let attr = self.read16(self.table_arg()? + ATTR)?;
        self.answer_number(i32::from(attr & EDITING != 0))
    }

    /// `Boolean TblGetSelection(TableType *tableP, Int16 *rowP, Int16
    /// *columnP)`: whether an item is selected, and the current row and
    /// column, written either way [measured: case:tables#get].
    pub(super) fn tbl_get_selection(&mut self) -> Answer {
        let table = self.table_arg()?;
        let (row, column) = (
            self.read16(table + CURRENT_ROW)?,
            self.read16(table + CURRENT_COLUMN)?,
        );
        self.write16(self.arg32(4)?, row)?;
        self.write16(self.arg32(8)?, column)?;
        let attr = self.read16(table + ATTR)?;
        self.answer_number(i32::from(attr & SELECTED != 0))
    }

    /// `void TblUnhighlightSelection(TableType *tableP)`: with nothing
    /// selected, nothing; a selection's item inverted again, where shown,
    /// and nothing selected [measured: case:launchercat#pick,
    /// the Launcher's Category, a program's trigger chosen].
    pub(super) fn tbl_unhighlight_selection(&mut self) -> Answer {
        let table = self.table_arg()?;
        self.unhighlight_selection(table)
    }

    /// A table's selection inverted again and let go of, as
    /// `TblUnhighlightSelection` does.
    fn unhighlight_selection(&mut self, table: u32) -> Answer {
        let attr = self.read16(table + ATTR)?;
        if attr & SELECTED == 0 {
            return Ok(());
        }
        let (row, column) = (self.read16(table + CURRENT_ROW)?, self.read16(table + CURRENT_COLUMN)?);
        if attr & VISIBLE != 0 {
            let bounds = self.bounds_of_item(table, row, column)?;
            self.rectangle_in_draw(bounds, 0, Mode::Invert)?;
        }
        self.write16(table + ATTR, attr & !SELECTED)
    }

    // --- the pen ------------------------------------------------------

    /// The pen down on another item than the one a table edits: its
    /// editing ended, as `TblReleaseFocus` ends it, its save routine
    /// called, before the `tblEnterEvent` queued is taken [measured:
    /// case:mail#body, Mail's new message, Subj tapped while To is edited;
    /// its trace: `TblHandleEvent`, `TblUnhighlightSelection`, the save
    /// routine, the field's focus let go, the event queued].
    pub(super) fn table_pen_down(&mut self, table: u32, row: u16, column: u16) -> Answer {
        // A selection let go of first, editing or not [measured:
        // case:addrlabeltap#company, the Address Book's label Last name
        // selected, then the company's field tapped; its trace:
        // `TblUnhighlightSelection` from within `TblHandleEvent`, before
        // the `tblEnterEvent` is queued and before `TblReleaseFocus`].
        self.unhighlight_selection(table)?;
        if self.read16(table + ATTR)? & EDITING == 0
            || (self.read16(table + CURRENT_ROW)?, self.read16(table + CURRENT_COLUMN)?)
                == (row, column)
        {
            return Ok(());
        }
        self.release_table_focus(table, vec![Step::Answer(1)])
    }

    /// The pen down on a table's item: its `tblEnterEvent` queued, and
    /// another's editing ended.
    pub(super) fn table_item_down(&mut self, table: u32, row: u16, column: u16, event: u32) -> Answer {
        let mut data = self.read16(table)?.to_be_bytes().to_vec();
        data.extend_from_slice(&table.to_be_bytes());
        data.extend_from_slice(&row.to_be_bytes());
        data.extend_from_slice(&column.to_be_bytes());
        self.enqueue_made_of(event, TBL_ENTER, true, &data)?;
        self.table_pen_down(table, row, column)
    }

    /// A key given a table: to the field it edits, if it edits one; one the
    /// field leaves, the confirming one, ends the editing [read out: Palm
    /// III ROM 3.0 +$4E0B8; measured: case:tblhandle#confirm].
    pub(super) fn table_key(&mut self, table: u32, event: u32) -> Result<bool, Stop> {
        let Some(field) = self.table_editing_field(table)? else {
            return Ok(false);
        };
        if self.field_key_event(field, event)? {
            return Ok(true);
        }
        if self.read16(event + 8)? != CONFIRM {
            return Ok(false);
        }
        self.release_table_focus(table, vec![Step::Answer(1)])?;
        Ok(true)
    }

    /// The pen down on a table: its item, if the pen is on one.
    pub(super) fn table_under(
        &self,
        table: u32,
        point: (i32, i32),
    ) -> Result<Option<(u16, u16)>, Stop> {
        if self.read16(table + ATTR)? & VISIBLE == 0 {
            return Ok(None);
        }
        let Some((row, column)) = self.item_under(table, point)? else {
            return Ok(None);
        };
        // A row not selectable takes no pen [read out: Palm III ROM 3.0
        // +$4CFAE; measured: case:corpus/jfileclosed].
        if !self.row_flag(table, row, ROW_SELECTABLE)? {
            return Ok(None);
        }
        // Below its highlight, in its row, a label, a number or a popup:
        // not on it, nothing selected or popped up, nothing queued, and
        // the selection before kept: any but a text's, as tall as the bold
        // font, whatever the item's own [read out: Palm III ROM 3.0
        // +$4D036 to +$4D076; measured: case:tablelabeltap,
        // case:tableboxtap].
        let item = self.item_at(table, row, column)?;
        let style = self.byte(item)?;
        if !Self::is_text(style)
            && let Some([_, top, _, _]) = self.item_bounds(table, row, column)?
        {
            let (_, tall) = Self::measured(BOLD, b"")?;
            if point.1 >= top + tall {
                return Ok(None);
            }
        }
        Ok(Some((row, column)))
    }

    /// A `tblEnterEvent`: the pen followed until it is lifted, and the item
    /// turned over, a checkbox, or else selected, inverted, and the one
    /// selected before put back; then a `tblSelectEvent` queued, and the
    /// event said not handled [measured: case:tables]. The pen lifted off
    /// the item, of all but text and popups, the table's exit instead
    /// [measured: case:tabledrag].
    pub(super) fn table_entered(&mut self, form: u32, event: u32) -> Result<bool, Stop> {
        let table = self.read32(event + 10)?;
        let (row, column) = (self.read16(event + 14)?, self.read16(event + 16)?);
        let Some(bounds) = self.item_bounds(table, row, column)? else {
            self.lifted()?;
            return Ok(false);
        };
        let item = self.item_at(table, row, column)?;
        let mut data = self.read16(table)?.to_be_bytes().to_vec();
        data.extend_from_slice(&table.to_be_bytes());
        data.extend_from_slice(&row.to_be_bytes());
        data.extend_from_slice(&column.to_be_bytes());
        // A text item's text, not its note's glyph: its editing begun
        // [measured: case:tododetails, To Do's description tapped].
        let style = self.byte(item)?;
        if Self::is_text(style) {
            let point = (
                i32::from(self.read16(event + 4)? as i16),
                i32::from(self.read16(event + 6)? as i16),
            );
            let text_wide = self.text_wide(item, bounds[2])?;
            // Below the note's place, the text's too [read out: +$4D7A2;
            // measured: case:todonoteedge#below].
            let below = style == TEXT_NOTE_ITEM && point.1 >= bounds[1] + NOTE_TALL;
            if point.0 < bounds[0] + text_wide || below {
                return self.text_entered(form, table, row, column, point, event, data);
            }
            if style == NARROW_TEXT_ITEM {
                // The table does nothing, and leaves the pen to whoever
                // takes its lifting [read out: +$4D7C8 to +$4D802;
                // measured: case:datealarmbelow].
                return Ok(false);
            }
        }
        let shown = self.pressed_bounds(table, row, column)?;
        if style == POPUP_ITEM {
            // The event made a pen's going down, for a control of the
            // item's; the pen beside that, at its left, nothing [read out:
            // Palm III ROM 3.0 +$4D2E0; measured: case:tablehold#popup off,
            // #popup's left off].
            self.write16(event, super::forms::PEN_DOWN_EVENT)?;
            let point = (
                i32::from(self.read16(event + 4)? as i16),
                i32::from(self.read16(event + 6)? as i16),
            );
            if !Self::contains(shown, point) {
                return Ok(false);
            }
        }
        let off = !self.item_held(item, shown)?;
        // Lifted off a popup's, no list: the exit of the control that
        // follows the pen for it, on the system's own stack, which the
        // program has instead [read out: +$4D25E to +$4D3DA; measured:
        // case:labeldragoff]. Its address, not measured, is none here.
        if style == POPUP_ITEM && off {
            self.enqueue_made_of(event, super::forms::CTL_EXIT, false, &[0; 6])?;
            return Ok(false);
        }
        if style == POPUP_ITEM {
            return self.popup_entered(item, bounds, event, &data);
        }
        // A time item tapped: a selection before taken away, nothing
        // selected, and nothing queued [measured: case:tabletime#time].
        if off || style == TIME_ITEM {
            return self.table_exited(table, event, &data, off);
        }
        if style == CHECKBOX_ITEM {
            let value = self.read16(item + ITEM_INT)?;
            self.write16(item + ITEM_INT, u16::from(value == 0))?;
            self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
            self.draw_item(item, bounds)?;
        } else if style == TEXT_NOTE_ITEM {
            // Selected as it shows, its glyph alone inverted.
            self.rectangle_in_draw(shown, 0, Mode::Invert)?;
            self.write16(table + CURRENT_ROW, row)?;
            self.write16(table + CURRENT_COLUMN, column)?;
            let attr = self.read16(table + ATTR)?;
            self.write16(table + ATTR, attr | SELECTED)?;
        } else {
            self.select_item(table, row, column)?;
        }
        self.enqueue_made_of(event, TBL_SELECT, false, &data)?;
        Ok(false)
    }

    /// What of an item shows the pen on it: a note's glyph's place; a
    /// popup's control, as wide as its label and 17, at its right
    /// [measured: case:tablehold#popup held, #note held]; of any other
    /// what its selection inverts.
    fn pressed_bounds(&self, table: u32, row: u16, column: u16) -> Result<[i32; 4], Stop> {
        let item = self.item_at(table, row, column)?;
        let [x, y, wide, tall] = self.bounds_of_item(table, row, column)?;
        let of_it = match self.byte(item)? {
            TEXT_NOTE_ITEM => return Ok([x + wide - NOTE_WIDE, y, NOTE_WIDE, NOTE_TALL]),
            POPUP_ITEM => {
                let list = self.read32(item + ITEM_PTR)?;
                let value = u32::from(self.read16(item + ITEM_INT)?);
                let texts = self.read32(list + 12)?;
                let label = self.string(self.read32(texts + 4 * value)?)?;
                Self::measured(0, &label)?.0 + 17
            }
            _ => wide,
        };
        Ok([x + wide - of_it, y, of_it, tall])
    }

    /// The pen on an item followed till it is lifted: the item shown
    /// pressed while the pen is on it, a checkbox turned over, any other
    /// inverted; then as it was. Whether it was lifted on it [read out:
    /// Palm III ROM 3.0 +$4D0FA, +$4D246, +$4D41E; measured:
    /// case:tablehold]. A time item shows nothing.
    fn item_held(&mut self, item: u32, shown: [i32; 4]) -> Result<bool, Stop> {
        let style = self.byte(item)?;
        let value = self.read16(item + ITEM_INT)? != 0;
        let mut on = false;
        loop {
            self.pictures_taken(Some(self.events.ticks))?;
            let (point, down) = self.pen_followed()?;
            let over = Self::contains(shown, point);
            // As it was, once lifted: what comes of it draws it.
            let pressed = over && down;
            if pressed != on && style != TIME_ITEM {
                if style == CHECKBOX_ITEM {
                    self.draw_text(CHECK_FONT, &[u8::from(value != pressed)], (shown[0], shown[1]), Ink::Paint)?;
                } else {
                    self.rectangle_in_draw(shown, 0, Mode::Invert)?;
                }
                on = pressed;
            }
            if !down {
                self.track_pen();
                return Ok(over);
            }
            self.events.ticks += 1;
        }
    }

    /// The pen lifted off the item it went down on: a checkbox as it was,
    /// nothing selected, the item selected before put back, its row and
    /// column kept, and a `tblExitEvent` queued; not handled [measured:
    /// case:tabledrag, #label then off the label selected before].
    fn table_exited(&mut self, table: u32, event: u32, data: &[u8], exit: bool) -> Result<bool, Stop> {
        let attr = self.read16(table + ATTR)?;
        if attr & SELECTED != 0 {
            let (row, column) = (self.read16(table + CURRENT_ROW)?, self.read16(table + CURRENT_COLUMN)?);
            if self.item_bounds(table, row, column)?.is_some() {
                let before = self.bounds_of_item(table, row, column)?;
                let inverted = self.rectangle_in_draw(before, 0, Mode::Invert);
                inverted?;
            }
            self.write16(table + ATTR, attr & !SELECTED)?;
        }
        if exit {
            self.enqueue_made_of(event, TBL_EXIT, false, data)?;
        }
        Ok(false)
    }

    /// A popup item tapped: its list popped up at the item, the item's
    /// value its selection; the item chosen made its value and drawn, and
    /// a `tblSelectEvent` queued; not handled [measured: case:addrlabel,
    /// the Address Book's phone labels; its trace: `TblHandleEvent`, a
    /// popup trigger of its own drawn and followed, `LstSetPosition`,
    /// `LstSetSelection`, `LstPopupList`]. The list left with none chosen,
    /// the item is as it was, and nothing queued [measured:
    /// case:addrlabel#away].
    fn popup_entered(
        &mut self,
        item: u32,
        bounds: [i32; 4],
        event: u32,
        data: &[u8],
    ) -> Result<bool, Stop> {
        let list = self.read32(item + ITEM_PTR)?;
        let value = self.read16(item + ITEM_INT)?;
        // At the item's corner, whatever its value [read out: +$4D32A;
        // measured: case:addrlabeltop#other].
        self.write16(list + 2, bounds[0] as u16)?;
        self.write16(list + 4, bounds[1] as u16)?;
        self.write16(list + 18, value)?;
        let Some(chosen) = self.popup_list(list)? else {
            return Ok(false);
        };
        self.write16(item + ITEM_INT, chosen)?;
        self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
        self.draw_item(item, bounds)?;
        self.enqueue_made_of(event, TBL_SELECT, false, data)?;
        Ok(false)
    }

    /// A text item tapped: its routine called to load it, editable, its
    /// editing begun as `TblGrabFocus` begins it, then the focus the
    /// table's and the insertion point where the pen went down, and a
    /// `tblSelectEvent` queued; not handled [measured: case:tododetails,
    /// its trace: the load routine, the edit indicator inverted, an event
    /// queued, the field given the pen, its focus].
    #[allow(clippy::too_many_arguments)]
    fn text_entered(
        &mut self,
        form: u32,
        table: u32,
        row: u16,
        column: u16,
        point: (i32, i32),
        event: u32,
        data: Vec<u8>,
    ) -> Result<bool, Stop> {
        if self.read16(table + ATTR)? & EDITING != 0 {
            // The item edited itself: nothing loaded or inverted, the
            // `tblSelectEvent` queued and the field given the pen, its
            // insertion point where it went down [measured:
            // case:addrview#work, the Address Book's Work tapped while
            // edited; its trace: `TblGetItemBounds`, the event queued,
            // `FldHandleEvent`].
            if (self.read16(table + CURRENT_ROW)?, self.read16(table + CURRENT_COLUMN)?)
                == (row, column)
            {
                self.text_tapped(form, table, point, event, &data, true)?;
                return Ok(false);
            }
            return fault("a text item tapped while the table edits another: not measured");
        }
        let routine = self.read32(self.column_at(table, column)? + COLUMN_LOAD)?;
        let slots = self.cpu.registers.sp() - 8;
        let steps = VecDeque::from([
            Step::Grabbed {
                table,
                row,
                column,
                slots,
            },
            Step::Tapped {
                form,
                table,
                point,
                event,
                data,
            },
            Step::Answer(0),
        ]);
        self.call_editing(routine, table, row, column, steps)?;
        Ok(false)
    }

    /// A text item's field given the pen, whether edited already: then as
    /// a field that has the focus takes it, or else the focus taken.
    #[allow(clippy::too_many_arguments)]
    fn text_tapped(
        &mut self,
        form: u32,
        table: u32,
        point: (i32, i32),
        event: u32,
        data: &[u8],
        edited: bool,
    ) -> Answer {
        self.enqueue_made_of(event, TBL_SELECT, false, data)?;
        let field = table + TABLE_FIELD;
        // What the device spends from `TblHandleEvent` to the insertion
        // point on, but in the load routine (59 taps on tables' text of
        // six programs, traced: 110,000 to 144,000 clocks of the item
        // edited, 105,000 to 190,000 of another).
        self.cpu.cycles += if edited { 125_000 } else { 130_000 };
        if edited {
            self.pen_in_focused(field)?;
        }
        self.focus_object_at(form, table)?;
        // The insertion point on as the pen goes down, and Graffiti's
        // shift, the pen followed after [measured: case:tablepress, a To
        // Do item held].
        self.field_pressed(field, point)?;
        if !edited {
            self.shift_if_empty(field)?;
        }
        if self.made_fully_visible(field)? {
            return Ok(());
        }
        // Dragged, the text it went over selected, as a field's own
        // [measured: case:tododrag#selected].
        self.fields.of_table = true;
        let followed = self.field_followed(field, point);
        self.fields.of_table = false;
        followed
    }

    /// Whether an item's style is of text the table's field edits.
    fn is_text(style: u8) -> bool {
        matches!(style, TEXT_ITEM | TEXT_NOTE_ITEM | NARROW_TEXT_ITEM)
    }

    /// How wide a text item's text is: its rectangle less, at the right,
    /// seven for a note, a pixel more than its glyph is wide [read out:
    /// +$4C87E; measured: case:todonoteedge], or a narrow item's number of pixels, which the
    /// program draws in [measured: case:datewrite, the Date Book's
    /// appointment with a note].
    fn text_wide(&self, item: u32, wide: i32) -> Result<i32, Stop> {
        Ok(match self.byte(item)? {
            TEXT_NOTE_ITEM => wide - NOTE_WIDE,
            NARROW_TEXT_ITEM => wide - i32::from(self.read16(item + ITEM_INT)? as i16),
            _ => wide,
        })
    }

    /// `FontID TblGetItemFont(const TableType *tableP, Int16 row, Int16
    /// column)`.
    pub(super) fn tbl_get_item_font(&mut self) -> Answer {
        let item = self.item_at(self.table_arg()?, self.row_arg(4)?, self.arg16(6)?)?;
        self.cpu.registers.d[0] = u32::from(self.byte(item + ITEM_FONT)?);
        Ok(())
    }
}

impl Engine {
    /// Whether a table is to be edited at all.
    pub(super) fn table_editable(&self, table: u32) -> Result<bool, Stop> {
        Ok(self.read16(table + ATTR)? & EDITABLE != 0)
    }

    /// The table's own field, where the table is editing.
    pub(super) fn table_editing_field(&self, table: u32) -> Result<Option<u32>, Stop> {
        Ok((self.read16(table + ATTR)? & EDITING != 0).then_some(table + TABLE_FIELD))
    }

    /// The first run of usable columns that show editing inverted as one in
    /// a row, eleven high from its top, its corners round. It is counted
    /// from the window's left, not the table's, and past its last column by
    /// that one's spacing where no other usable one follows [read out: Palm
    /// III ROM 3.0 +$4D526; measured: case:tblrelease; case:dateedit#typed,
    /// the Date Book's time while its description is edited;
    /// case:todoedit#typed, To Do's checkbox and priority in one].
    fn invert_edit_indicators(&mut self, table: u32, row: u16, column: u16) -> Answer {
        const TALL: i32 = 11;
        let (mut left, mut wide, mut before, mut begun) = (0, 0, 0, false);
        for shown in 0..self.read16(table + COLUMNS)? {
            let at = self.column_at(table, shown)?;
            let flags = self.read16(at + COLUMN_FLAGS)?;
            let spacing = i32::from(self.read16(at + COLUMN_SPACING)? as i16);
            let whole = i32::from(self.read16(at)? as i16) + spacing;
            if flags & COLUMN_USABLE != 0 {
                if flags & COLUMN_EDIT_INDICATOR != 0 {
                    begun = true;
                    wide += whole;
                } else if begun {
                    wide -= before;
                    break;
                } else {
                    left += whole;
                }
            }
            before = spacing;
        }
        let [_, top, _, _] = self.bounds_of_item(table, row, column)?;
        if !begun {
            return Ok(());
        }
        self.rectangle_in_draw([left, top, wide, TALL], EDIT_INDICATOR_CORNER, Mode::Invert)
    }

    /// `void TblGrabFocus(TableType *tableP, Int16 row, Int16 column)`: a
    /// text item made the one edited: its routine called to load it,
    /// editable, into the table's field, which takes the item's bounds and
    /// font; the table editing it, and the columns that show editing
    /// inverted [measured: case:dateedit#typed, its trace]. The field is
    /// not drawn; `FldGrabFocus` gives it the focus.
    pub(super) fn tbl_grab_focus(&mut self) -> Answer {
        let table = self.table_arg()?;
        let (row, column) = (self.arg16(4)?, self.arg16(6)?);
        if self.read16(table + ATTR)? & EDITING != 0 {
            // [read out: Palm III ROM 3.0 +$4F8FC].
            return super::fatal("Table.c", 3171, "Table already has focus");
        }
        // Any item, a number too, though `TblReleaseFocus` lets go only of
        // a text [read out: Palm III ROM 3.0 +$4F914; measured:
        // case:tblload#a handle, number].
        let routine = self.read32(self.column_at(table, column)? + COLUMN_LOAD)?;
        let slots = self.cpu.registers.sp() - 8;
        let steps = VecDeque::from([Step::Grabbed {
            table,
            row,
            column,
            slots,
        }]);
        self.call_editing(routine, table, row, column, steps)
    }

    /// The load routine asked for a text to edit: the table editing
    /// already as it is called, so that `TblGetCurrentField` gives it the
    /// field [read out: Palm III ROM 3.0 +$4C892; measured:
    /// case:tbleditload, `JFile`'s own routine, which sets the most
    /// characters the field takes there].
    fn call_editing(
        &mut self,
        routine: u32,
        table: u32,
        row: u16,
        column: u16,
        steps: VecDeque<Step>,
    ) -> Answer {
        let attr = self.read16(table + ATTR)?;
        self.write16(table + ATTR, attr | EDITING)?;
        self.call_load_routine(routine, table, row, column, None, steps)
    }

    /// What `TblGrabFocus` spends after a text's load routine: the item's
    /// indicators, 21,500, and the text it told of given the field, 33,100
    /// (ten by the Date Book, To Do and Mail, traced); a tap's is in
    /// `text_tapped`.
    fn grabbed_clocks_of(&self, table: u32, slots: u32) -> Result<u64, Stop> {
        let given = self.read32(slots)? != 0 && self.read32(table + TABLE_FIELD + super::fields::HANDLE)? == 0;
        Ok(if given { 54_600 } else { 21_500 })
    }

    /// A text loaded to be edited, its routine's error, if any, not heeded
    /// [measured: case:tblload#an error, text].
    fn grabbed(&mut self, table: u32, row: u16, column: u16, slots: u32) -> Answer {
        let (handle, offset, size) = (
            self.read32(slots)?,
            self.read16(slots + 4)?,
            self.read16(slots + 6)?,
        );
        let field = table + TABLE_FIELD;
        if self.read32(field + super::fields::HANDLE)? != 0 || handle == 0 {
            // Its text the routine's own (`draw_loaded`), or no text, as an
            // empty new address's last name: the field shown [measured:
            // case:addredit].
            self.show_field(field)?;
        } else {
            self.set_field_text_at(field, handle, u32::from(offset), size)?;
        }
        self.write16(table + CURRENT_ROW, row)?;
        self.write16(table + CURRENT_COLUMN, column)?;
        self.invert_edit_indicators(table, row, column)
    }

    /// `Boolean TblHandleEvent(TableType *tableP, EventType *event)`, of
    /// a `fldHeightChangedEvent` of the field it edits: the row and its
    /// field as tall as the event says, the rows moved to fit
    /// (`fit_edited_row`), the field drawn from its first line; the
    /// insertion point where it says; handled [measured:
    /// case:datepaste#pasted, its trace: `WinScrollRectangle`,
    /// `FldSetBounds`, `FldSetInsPtPosition`, and the Date Book draws its
    /// table again after], where it is editing; of the pen down on an item,
    /// of a key (`table_key`); of any other, and of a table not editable,
    /// nothing [read out: Palm III ROM 3.0 +$4E094; measured:
    /// case:tblhandle].
    pub(super) fn tbl_handle_event(&mut self) -> Answer {
        let (table, event) = (self.table_arg()?, self.arg32(4)?);
        let kind = self.read16(event)?;
        if !self.table_editable(table)? {
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        if kind == super::forms::PEN_DOWN_EVENT {
            let point = (
                i32::from(self.read16(event + 4)? as i16),
                i32::from(self.read16(event + 6)? as i16),
            );
            let under = self.table_under(table, point)?;
            self.cpu.registers.d[0] = u32::from(under.is_some());
            return match under {
                Some((row, column)) => self.table_item_down(table, row, column, event),
                None => Ok(()),
            };
        }
        if kind == super::forms::KEY_DOWN_EVENT {
            let handled = self.table_key(table, event)?;
            self.cpu.registers.d[0] = u32::from(handled);
            return Ok(());
        }
        if kind == super::fields::FLD_ENTER {
            self.with_arguments(
                &[(table + TABLE_FIELD).to_be_bytes(), event.to_be_bytes()].concat(),
                Self::fld_handle_event,
            )?;
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        // A `tblEnterEvent` as the form takes it [measured: case:mail#body,
        // Mail's new message passing its taps to its table itself].
        if kind == TBL_ENTER {
            let handled = self.table_entered(self.forms.active, event)?;
            self.cpu.registers.d[0] = u32::from(handled);
            return Ok(());
        }
        if kind != super::fields::FLD_HEIGHT_CHANGED {
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        self.table_height_changed(table, event)?;
        self.cpu.registers.d[0] = 1;
        Ok(())
    }

    /// A `fldHeightChangedEvent` of the field a table edits.
    pub(super) fn table_height_changed(&mut self, table: u32, event: u32) -> Answer {
        let Some(field) = self.table_editing_field(table)? else {
            return fault("TblHandleEvent of a field's height, not editing: not measured");
        };
        let height = i32::from(self.read16(event + 14)? as i16);
        let at = self.read16(event + 16)?;
        // The insertion point off meanwhile, or what moves would take it
        // along [read out: +$4D8B6; measured: case:tabzoo5#49].
        let on = self.inspt.enabled;
        self.insertion_enable(false)?;
        self.fit_edited_row(table, field, height)?;
        self.set_insertion(field, at)?;
        self.insertion_enable(on)
    }

    /// The row edited as tall as its field now is, the field's rectangle
    /// with it: too tall for the table below the field's top, rows taken off
    /// the table's top till it fits, and those left scrolled up; else the
    /// rows below moved down, those past the table's foot made unusable, or
    /// up [read out: +$4D8A6; measured: case:tablegrown].
    fn fit_edited_row(&mut self, table: u32, field: u32, height: i32) -> Answer {
        let (l, mut t, w, h) = self.plain_rectangle(field + 2)?;
        let [tl, tt, tw, th] = self.rect_at_table(table)?;
        let row = self.read16(table + CURRENT_ROW)?;
        let foot = tt + th;
        if height > foot - t {
            let mut gone = 0;
            let mut row = row;
            while row != 0 && gone < height - (foot - t) {
                gone += i32::from(self.read16(self.row_at(table, 0)? + ROW_HEIGHT)? as i16);
                self.remove_row(table, 0)?;
                row -= 1;
            }
            self.write16(table + CURRENT_ROW, row)?;
            let left = t + h - tt - gone;
            self.move_bits([tl, tt + gone, tw, left], (tl, tt))?;
            self.rectangle_in_draw([tl, tt + left, tw, th - left], 0, Mode::Erase)?;
            t -= gone;
            let at = self.row_at(table, row)? + ROW_HEIGHT;
            self.write16(at, height as u16)?;
            for below in row + 1..self.read16(table + ROWS)? {
                if self.row_flag(table, below, ROW_USABLE)? {
                    self.set_row_flag(table, below, ROW_INVALID, true)?;
                }
            }
        } else if height > h {
            let (below, grown) = (t + h, height - h);
            let left = foot - below - grown;
            if left > 0 {
                self.move_bits([tl, below, tw, left], (tl, below + grown))?;
            }
            self.rectangle_in_draw([tl, below, tw, grown.min(foot - below)], 0, Mode::Erase)?;
            let at = self.row_at(table, row)? + ROW_HEIGHT;
            let tall = i32::from(self.read16(at)? as i16);
            self.write16(at, (tall + grown) as u16)?;
            self.rows_past_foot(table)?;
        } else if height < h {
            let (from, less) = (t + height, h - height);
            let left = foot - from - less;
            if left > 0 {
                self.move_bits([tl, from + less, tw, left], (tl, from))?;
            }
            self.rectangle_in_draw([tl, foot - less, tw, less], 0, Mode::Erase)?;
            let at = self.row_at(table, row)? + ROW_HEIGHT;
            self.write16(at, height as u16)?;
            let last = (0..self.read16(table + ROWS)?)
                .rev()
                .find_map(|row| match self.row_flag(table, row, ROW_USABLE) {
                    Ok(true) => Some(Ok(row)),
                    Ok(false) => None,
                    Err(stop) => Some(Err(stop)),
                })
                .transpose()?;
            if let Some(last) = last {
                let [_, above, _, tall] = self.row_rectangle(table, last)?;
                if above + tall > foot - less {
                    self.set_row_flag(table, last, ROW_INVALID, true)?;
                }
            }
        }
        self.set_field_bounds(field, [l, t, w, height])
    }

    /// The rows past a table's foot made unusable, and to be drawn: one
    /// across it erased [read out: +$4DA2C].
    fn rows_past_foot(&mut self, table: u32) -> Answer {
        let [left, top, width, tall] = self.rect_at_table(table)?;
        let mut y = 0;
        for row in 0..self.read16(table + ROWS)? {
            if !self.row_flag(table, row, ROW_USABLE)? {
                continue;
            }
            let height = i32::from(self.read16(self.row_at(table, row)? + ROW_HEIGHT)? as i16);
            if y + height > tall {
                if y < tall {
                    self.rectangle_in_draw([left, top + y, width, tall - y], 0, Mode::Erase)?;
                }
                self.set_row_flag(table, row, ROW_INVALID, true)?;
                self.set_row_flag(table, row, ROW_USABLE, false)?;
            }
            y += height;
        }
        Ok(())
    }

    /// A row and its items taken out, those below moved up; the last row's
    /// ID nought, and it unusable and to be drawn [read out: +$4F186].
    fn remove_row(&mut self, table: u32, row: u16) -> Answer {
        let rows = self.read16(table + ROWS)?;
        let columns = self.count(table, COLUMNS)?;
        for to in row..rows.saturating_sub(1) {
            let (from_at, to_at) = (self.row_at(table, to + 1)?, self.row_at(table, to)?);
            for word in (0..ROW_SIZE).step_by(2) {
                let value = self.read16(from_at + word)?;
                self.write16(to_at + word, value)?;
            }
            let (from_at, to_at) = (self.item_at(table, to + 1, 0)?, self.item_at(table, to, 0)?);
            for word in (0..columns * ITEM_SIZE).step_by(2) {
                let value = self.read16(from_at + word)?;
                self.write16(to_at + word, value)?;
            }
        }
        let last = rows - 1;
        let at = self.row_at(table, last)?;
        self.write16(at, 0)?;
        self.set_row_flag(table, last, ROW_INVALID, true)?;
        self.set_row_flag(table, last, ROW_USABLE, false)
    }

    /// `void TblRemoveRow(TableType *tableP, Int16 row)`.
    pub(super) fn tbl_remove_row(&mut self) -> Answer {
        self.remove_row(self.table_arg()?, self.row_arg(4)?)
    }

    /// `FieldPtr TblGetCurrentField(TableType *tableP)`: the table's own
    /// field while it edits, else nil.
    pub(super) fn tbl_get_current_field(&mut self) -> Answer {
        let table = self.table_arg()?;
        self.cpu.registers.a[0] = self.table_editing_field(table)?.unwrap_or(0);
        Ok(())
    }

    /// `void TblReleaseFocus(TableType *tableP)`: where it edits, its
    /// field's text compacted, the column's save routine called, `Boolean
    /// (void *tableP, Int16 row, Int16 column)`; then the field's focus
    /// let go, the columns that show editing put back, and the text let
    /// go, not freed [measured: case:dateedit#typed, its trace]. Not
    /// editing, or editing an item not text, nothing.
    pub(super) fn tbl_release_focus(&mut self) -> Answer {
        let table = self.table_arg()?;
        self.release_table_focus(table, Vec::new())
    }

    /// A table's editing ended, as `TblReleaseFocus` ends it; then, if
    /// given, an answer in D0 for the trap that waited.
    pub(super) fn release_table_focus(&mut self, table: u32, then: Vec<Step>) -> Answer {
        let Some(field) = self.table_editing_field(table)? else {
            return self.run_steps(then.into());
        };
        let (row, column) = (
            self.read16(table + CURRENT_ROW)?,
            self.read16(table + CURRENT_COLUMN)?,
        );
        // Its item not text, nothing: the table still edits, and its field
        // is still the current one [measured: case:expensedetails, Expense's
        // amount, a custom item whose field Expense edits itself; its
        // trace: `TblReleaseFocus` calls nothing, and `TblGetCurrentField`
        // after gives the field].
        if !Self::is_text(self.byte(self.item_at(table, row, column)?)?) {
            return self.run_steps(then.into());
        }
        self.compact_field(field)?;
        let routine = self.read32(self.column_at(table, column)? + COLUMN_SAVE)?;
        if routine == 0 {
            self.saved(table, row, column)?;
            return self.run_steps(then.into());
        }
        let (resume, sp) = (self.cpu.registers.pc, self.cpu.registers.sp());
        let mut at = sp;
        at -= 2;
        self.write16(at, column)?;
        at -= 2;
        self.write16(at, row)?;
        at -= 4;
        self.write32(at, table)?;
        at -= 4;
        self.write32(at, super::CALLED_BACK)?;
        self.cpu.registers.set_sp(at);
        self.cpu.registers.pc = routine;
        let mut steps = VecDeque::from([Step::Saved { table, row, column }]);
        steps.extend(then);
        self.forms
            .waiting
            .push(Waiting::Drawing { resume, sp, steps });
        Ok(())
    }

    /// A table's text let go of, its save routine, if any, having seen it
    /// as it was, its selection too [read out: Palm III ROM 3.0 +$4D6DA;
    /// measured: case:tblrelease#selected, case:tododrag#other row].
    fn saved(&mut self, table: u32, row: u16, column: u16) -> Answer {
        let field = table + TABLE_FIELD;
        // Past the save routine, `FldReleaseFocus`, the item's indicators
        // and the text let go, 45,900 more than letting go of the focus
        // alone, and 38,300 with the insertion point on (seven by the Date
        // Book and To Do, traced).
        self.cpu.cycles += if self.insertion_drawn() { 38_300 } else { 45_900 };
        self.release_focus_of(field)?;
        self.select_text(field, (0, 0))?;
        self.invert_edit_indicators(table, row, column)?;
        self.release_field_text(field)?;
        let attr = self.read16(table + ATTR)?;
        self.write16(table + ATTR, attr & !EDITING)
    }
}

impl Engine {
    /// `void TblInsertRow(TableType *tableP, Int16 row)`: the rows from it
    /// moved down one, attributes and items, the last let go; the row
    /// inserted as the one there was [measured: case:tblcalls].
    pub(super) fn tbl_insert_row(&mut self) -> Answer {
        let table = self.table_arg()?;
        let row = self.arg16(4)?;
        let rows = self.read16(table + ROWS)?;
        if row >= rows {
            return fault(format!("TblInsertRow at row {row} of {rows}"));
        }
        let columns = self.count(table, COLUMNS)?;
        let (row_attrs, items) = (self.read32(table + ROW_ATTRS)?, self.read32(table + ITEMS)?);
        for to in (row + 1..rows).rev() {
            let from = to - 1;
            for (base, size) in [(row_attrs, ROW_SIZE), (items, columns * ITEM_SIZE)] {
                let source = base + u32::from(from) * size;
                let bytes: Vec<u8> = (0..size)
                    .map(|index| self.byte(source + index))
                    .collect::<Result<_, _>>()?;
                self.write(base + u32::from(to) * size, &bytes)?;
            }
        }
        // What is edited or selected moves with its row; nothing is said
        // invalid [read out: Palm III ROM 3.0 +$4F132; measured:
        // case:tblcalls2].
        let current = self.read16(table + CURRENT_ROW)?;
        if row < rows - 1 && row <= current && self.read16(table + ATTR)? & (EDITING | SELECTED) != 0 {
            self.write16(table + CURRENT_ROW, current + 1)?;
        }
        Ok(())
    }
}

impl Engine {
    /// An item made the one selected, inverted, and the one selected before
    /// put back, in the window drawn in.
    fn select_item(&mut self, table: u32, row: u16, column: u16) -> Answer {
        let attr = self.read16(table + ATTR)?;
        if attr & SELECTED != 0 {
            let (before_row, before_column) = (
                self.read16(table + CURRENT_ROW)?,
                self.read16(table + CURRENT_COLUMN)?,
            );
            let before = self.bounds_of_item(table, before_row, before_column)?;
            self.rectangle_in_draw(before, 0, Mode::Invert)?;
        }
        let shown = self.bounds_of_item(table, row, column)?;
        self.rectangle_in_draw(shown, 0, Mode::Invert)?;
        self.write16(table + CURRENT_ROW, row)?;
        self.write16(table + CURRENT_COLUMN, column)?;
        self.write16(table + ATTR, attr | SELECTED)
    }

    /// `void TblSelectItem(TableType *tableP, Int16 row, Int16 column)`:
    /// the item selected as the pen selects it, in the active form
    /// [measured: case:addrlook, the Address Book's look-up]; of a table not
    /// shown, nothing [read out: Palm III ROM 3.0 +$4E4EA; measured:
    /// case:tblcalls3]; one not shown too, where it would be.
    pub(super) fn tbl_select_item(&mut self) -> Answer {
        let table = self.table_arg()?;
        let (row, column) = (self.arg16(4)?, self.arg16(6)?);
        let attr = self.read16(table + ATTR)?;
        if attr & VISIBLE == 0 {
            return Ok(());
        }
        self.select_item(table, row, column)
    }
}
