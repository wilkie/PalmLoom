//! Forms: a `tFRM` resource made a `FormType` in memory, its objects and
//! controls, the forms there are and the active one, and the events going
//! to a form brings [measured: case:forms].
//!
//! A form's resource is its `FormType` as it is in memory, a `WindowType`
//! first, then the form's fields, its list of objects and each object, an
//! object's text after it where its pointer is nil. `FrmInitForm` copies it
//! and makes the offsets pointers, so a program that reads a form's
//! structure finds what it would.
//!
//! Drawn, a form's objects look as the reference's do, pixel for pixel,
//! for the kinds `forms` has: a title, a modal one, labels, an underlined
//! field, every style of control and a list. Tables, bitmaps, scroll bars
//! and the rest are not drawn yet.

// The traps answer alike, some never failing.
#![allow(clippy::unnecessary_wraps)]

mod built;
mod graffiti_help;
mod help;
pub(super) use help::on_help;
mod keyboard;
pub(super) use keyboard::{DEFAULT as DEFAULT_KEYBOARD, opens as keyboard_opens};
mod made;
pub(super) use made::{button_made, modal_form, text_of, words};
mod select_day;
mod select_time;

use std::collections::VecDeque;

use super::font::Ink;
use super::tables::{Step, TABLE, TBL_ENTER};
use super::window::Mode;
use super::datamgr::ALL_CATEGORIES;
use super::{Answer, Engine, Stop, fatal, fault};

// A `FormType`'s fields, past its `WindowType`.
pub(super) const WINDOW_FLAGS: u32 = 8;
pub(super) const MODAL: u16 = 0x2000;
pub(super) const FORM_ID: u32 = 0x28;
pub(super) const ATTR: u32 = 0x2A;
pub(super) const BITS_BEHIND: u32 = 0x2E;
const HANDLER: u32 = 0x32;
pub(super) const FOCUS: u32 = 0x36;
const DEFAULT_BUTTON: u32 = 0x38;
pub(super) const HELP: u32 = 0x3A;
pub(super) const OBJECT_COUNT: u32 = 0x3E;
const OBJECTS: u32 = 0x40;
pub(super) const FORM_FIELDS: u32 = 0x44;

// `FormAttrType`'s bits.
pub(super) const VISIBLE: u16 = 0x2000;
pub(super) const SAVE_BEHIND: u16 = 0x0800;

// The objects' types.
pub(super) const FIELD: u8 = 0;
pub(super) const CONTROL: u8 = 1;
/// The symbol font's arrow a list shows where it has items below.
const LIST_DOWN_ARROW: u8 = 7;
const LIST_UP_ARROW: u8 = 8;
pub(super) const LIST: u8 = 2;
pub(super) const BITMAP: u8 = 4;
const LINE: u8 = 5;
const FRAME: u8 = 6;
const RECTANGLE: u8 = 7;
pub(super) const LABEL: u8 = 8;
pub(super) const TITLE: u8 = 9;
const POPUP: u8 = 10;
pub(super) const GRAFFITI_STATE: u8 = 11;
const GADGET: u8 = 12;
pub(super) const SCROLL_BAR: u8 = 13;

// `ControlType`: its attributes, their bits, and its style.
pub(super) const CONTROL_TEXT: u32 = 10;
pub(super) const CONTROL_ATTR: u32 = 14;
/// A field's attributes, and among them whether it is shown.
const FIELD_ATTR: u32 = 10;
const FIELD_VISIBLE: u16 = 0x4000;
pub(super) const CONTROL_STYLE: u32 = 16;
const CONTROL_FONT: u32 = 17;
pub(super) const CONTROL_GROUP: u32 = 18;
pub(super) const USABLE: u16 = 0x8000;
const ENABLED: u16 = 0x4000;
pub(super) const ON: u16 = 0x1000;
const LEFT_ANCHOR: u16 = 0x0800;
pub(super) const DRAWN: u16 = 0x2000;
/// `ListAttrType`'s visible bit: set once a list is drawn.
const LIST_DRAWN: u16 = 0x2000;
/// A list with a scroll bar, which shows no arrows [read out: Palm III ROM
/// 3.0 +$40E76; measured: case:listover#scroll bar].
pub(super) const LIST_SCROLL_BAR: u16 = 0x0800;
/// `ListType`'s `drawItemsCallback`, the program's own drawing of its
/// items [documented: `List.h`].
pub(super) const LIST_DRAW_FUNCTION: u32 = 28;

/// The scroll button's lower half, as a key.
const PAGE_DOWN_KEY: u16 = 0x000C;
/// `prevFieldChr`.
const PREV_FIELD_KEY: u16 = 0x0103;
/// The scroll button's upper half, as a key.
const PAGE_UP_KEY: u16 = 0x000B;
/// The silkscreen's Find, as a key.
const FIND_KEY: u16 = 0x010A;
/// A control's attributes' frame bits.
const FRAME_BITS: u16 = 0x0700;
pub(super) const BUTTON: u8 = 0;
pub(super) const PUSH_BUTTON: u8 = 1;
pub(super) const CHECKBOX: u8 = 2;
pub(super) const POPUP_TRIGGER: u8 = 3;
pub(super) const SELECTOR_TRIGGER: u8 = 4;
pub(super) const REPEATING_BUTTON: u8 = 5;

// The fonts and frames controls are drawn with.
pub(super) const TITLE_FONT: u8 = 1;
pub(super) const CHECK_FONT: u8 = 4;
pub(super) const SYMBOL_FONT: u8 = 3;
pub(super) const HELP_SYMBOL: u8 = 10;
pub(super) const HELP_CORNER: u16 = 4;
const SIMPLE_FRAME: u16 = 0x0001;
const ROUND_FRAME: u16 = 0x0401;
/// `boldRoundFrame`: corners of seven, two wide, a bold button's.
const BOLD_ROUND_FRAME: u16 = 0x0702;
/// `popupFrame`: corners of two, a shadow of one, one wide.
const POPUP_FRAME: u16 = 0x0205;

// The events a form is sent.
const FRM_LOAD: u16 = 0x17;
const FRM_OPEN: u16 = 0x18;
const FRM_GOTO: u16 = 0x19;
const FRM_UPDATE: u16 = 0x1A;
/// `FrmHandleEvent`'s trap.
const FRM_HANDLE_EVENT: u16 = 0xA17A;
const MENU_EVENT: u16 = 21;
const FRM_CLOSE: u16 = 0x1C;
const FRM_SAVE: u16 = 0x1B;
/// An `EventType`'s size.
const EVENT_SIZE: u32 = 24;
const FRM_TITLE_ENTER: u16 = 0x1D;
const FRM_TITLE_SELECT: u16 = 0x1E;
pub(super) const PEN_DOWN_EVENT: u16 = 1;
pub(super) const KEY_DOWN_EVENT: u16 = 4;
const CTL_ENTER: u16 = 7;
pub(super) const CTL_EXIT: u16 = 8;
pub(super) const CTL_SELECT: u16 = 9;
/// The bit of a form's attributes `FrmGetUserModifiedState` asks.
const USER_MODIFIED: u8 = 0x10;
const CTL_REPEAT: u16 = 10;
/// A repeating button's first repeat is queued this many ticks ahead; each
/// is followed this many after its time, while the pen is down [measured:
/// case:tapsrepeat].
const REPEAT_FIRST: u32 = 22;
const REPEAT_NEXT: u32 = 9;
/// The pen asked held is found down ten ticks after it is put down and up
/// five after it is lifted: held five ticks less [measured:
/// case:tapsrepeat, its holds of 1,020, 2,460 and 300 ms; case:dategoto#year,
/// of 600].
pub(super) const PEN_SHORT: u32 = 5;

/// When a held repeating button's repeat is acted on: as it comes, or as
/// the wait for the one after it is over, `FrmHandleEvent` first.
#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum Acted {
    AsItComes,
    AfterTheWait,
}

const LST_ENTER: u16 = 11;
const LST_SELECT: u16 = 12;
const LST_EXIT: u16 = 13;
const POP_SELECT: u16 = 14;

/// What an id is where an object has none.
pub(super) const NO_ID: u16 = 0xFFFF;

/// A form's field given the focus again past its insertion point's drawing:
/// its font set, its text before the point measured and Graffiti's state
/// set (case:twiceplay4, case:corpus/addassisreset, traced;
/// case:corpus/exerlogkeys2, a blink by it).
const FOCUSED_CLOCKS: u64 = 44_000;

/// And its Graffiti indicator drawn, where it has one (seven returns of four
/// cases, traced: a letter of a font's, and its font set).
const INDICATED_CLOCKS: u64 = 11_000;

/// The caller's own A2, A3 and D3, put back as a form's handler returns.
type Kept = [u32; 3];

/// A trap waiting on a program's own code it called.
#[derive(Debug, Clone, PartialEq, Eq)]
pub(super) enum Waiting {
    /// `FrmDispatchEvent`, on the form's handler: where the program
    /// resumes, the form, the event.
    Dispatched {
        resume: u32,
        form: u32,
        event: u32,
        kept: Kept,
    },
    /// `FrmCloseAllForms`, on a form's handler: where the program resumes,
    /// its stack, the form, and the forms left.
    Closing {
        resume: u32,
        sp: u32,
        form: u32,
        forms: Vec<u32>,
        kept: Kept,
    },
    /// `FrmSaveAllForms`, on a form's handler: where the program resumes,
    /// its stack, the forms left, and the form that was active.
    Saving {
        resume: u32,
        sp: u32,
        forms: Vec<u32>,
        was: (u32, u32),
        kept: Kept,
    },
    /// Drawing, on a table column's routine: where the program resumes,
    /// its stack as it was, and the drawing left to do.
    Drawing {
        resume: u32,
        sp: u32,
        steps: VecDeque<Step>,
    },
    /// `FrmDoDialog`, on its loop: where the program resumes, the dialog,
    /// the form active before, and the insertion point as it was.
    Dialog {
        resume: u32,
        form: u32,
        was: u32,
        insertion: (bool, (i16, i16)),
    },
    /// `SysAppLaunch`, on the program it runs: where the caller resumes,
    /// its stack, where the answer goes, and the caller's own.
    Launched {
        resume: u32,
        sp: u32,
        result: u32,
        program: Box<super::Program>,
        lookup: Option<Box<super::lookup::Lookup>>,
    },
    /// `DmFindSortPosition`, on the program's comparator.
    Sorting(Box<super::datamgr::Search>),
}

/// What the engine keeps of forms.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub(super) struct Forms {
    /// The forms there are, the latest first, and each one's size.
    pub(super) open: Vec<(u32, u32)>,
    /// Where one was, deleted, till another is there.
    deleted: std::collections::BTreeSet<u32>,
    pub(super) active: u32,
    pub(super) waiting: Vec<Waiting>,
    /// A scroll bar's car the pen has taken: the bar, how far down the car
    /// the pen took it, and the value to go back to off the bar.
    pub(super) car: Option<(u32, i32, i16)>,
    /// Whether a list has popped up, in a window of its own.
    list_up: bool,
}

/// An item of a category list: its text, and its category, none for the
/// editing string.
type CategoryItem = (Vec<u8>, Option<u16>);

/// What ended a dialog's wait: a button, by its id, or the pen down in
/// the rectangle given, the point in the window.
pub(super) enum Waited {
    Button(u16),
    Within((i32, i32)),
}

/// The Edit menu's Keyboard, `sysEditMenuKeyboardCmd`.
const EDIT_KEYBOARD: u16 = 10006;

/// And its Graffiti Help, `sysEditMenuGraffitiCmd`.
const EDIT_GRAFFITI: u16 = 10007;

/// What comes next for a dialog without a field: a tap, or keys, each its
/// character, code and modifiers.
enum Next {
    Tap(i16, i16),
    Keys(Vec<[u16; 3]>),
    /// The program asked to stop, by a dialog shown over this one.
    Left,
}

/// What a key does to a popup list that waits.
enum PopupKey {
    Waits,
    Closes,
    Chooses(u16),
}

/// A list's attributes' bit of the kind looked up by what is typed.
const SEARCHED: u16 = 0x0400;

/// What came of the pen put down on a list.
enum Followed {
    /// It was on an arrow.
    Arrow,
    /// It was lifted on that item, there.
    Chosen(u16, (i32, i32)),
    /// It was lifted off the items, there.
    Left((i32, i32)),
}

/// `FrmEraseForm`'s steps but the erasing, of the active form
/// (case:corpus/renjukeys2, traced: 66,155 of a whole screen, 302 of them the
/// call's).
const AROUND: u64 = 5_380;

impl Engine {
    pub(super) fn form_arg(&self) -> Result<u32, Stop> {
        let form = self.arg32(0)?;
        if self.forms.open.iter().any(|&(at, _)| at == form) {
            Ok(form)
        } else {
            fault(format!("{form:08X}: no form"))
        }
    }

    /// A form, or one deleted already, its memory read as it was left:
    /// the ROM asks for none that is open.
    fn form_or_deleted(&self) -> Result<u32, Stop> {
        let form = self.arg32(0)?;
        if self.forms.deleted.contains(&form) { Ok(form) } else { self.form_arg() }
    }

    pub(super) fn object_count(&self, form: u32) -> Result<u16, Stop> {
        self.read16(form + OBJECT_COUNT)
    }

    /// An object's type and where it is.
    pub(super) fn object(&self, form: u32, index: u16) -> Result<(u8, u32), Stop> {
        if index >= self.object_count(form)? {
            return fault(format!("object {index} of a form of fewer"));
        }
        let entry = self.read32(form + OBJECTS)? + u32::from(index) * 6;
        Ok((self.byte(entry)?, self.read32(entry + 2)?))
    }

    fn object_id(&self, form: u32, index: u16) -> Result<u16, Stop> {
        let (kind, at) = self.object(form, index)?;
        match kind {
            FIELD | CONTROL | LIST | TABLE | LABEL | GADGET => self.read16(at),
            // After its bounds.
            SCROLL_BAR => self.read16(at + 8),
            // A bitmap's is its resource's: the Address Book's record view
            // finds its bitmap 1710 so [measured: case:address#view].
            BITMAP => self.read16(at + 6),
            // As the reference's FrmGetObjectIndex passes them by.
            TITLE | POPUP | GRAFFITI_STATE | LINE | FRAME | RECTANGLE => Ok(NO_ID),
            kind => fault(format!("the id of an object of type {kind}: not measured")),
        }
    }

    pub(super) fn object_index(&self, form: u32, id: u16) -> Result<u16, Stop> {
        // The device looks in low memory: no program is known to ask it.
        if form == 0 {
            return fault("FrmGetObjectIndex of no form: not measured");
        }
        for index in 0..self.object_count(form)? {
            if self.object_id(form, index)? == id {
                return Ok(index);
            }
        }
        fatal("Form.c", 1281, "Object not in form")
    }

    fn controls(&self, form: u32) -> Result<Vec<(u16, u32)>, Stop> {
        let mut found = Vec::new();
        for index in 0..self.object_count(form)? {
            if let (CONTROL, at) = self.object(form, index)? {
                found.push((index, at));
            }
        }
        Ok(found)
    }

    // --- making and unmaking ------------------------------------------

    /// `FormType *FrmInitForm(UInt16 rscID)`.
    pub(super) fn frm_init_form(&mut self) -> Answer {
        let id = self.arg16(0)?;
        self.init_form(id)
    }

    /// A form made from its `tFRM`, the program's or the System's.
    pub(super) fn init_form(&mut self, id: u16) -> Answer {
        self.own_info()?;
        let Some(resource) = self.any_resource(*b"tFRM", id) else {
            return fault(format!("tFRM {id}: none"));
        };
        let form = self.form_made_of(&resource)?;
        self.cpu.registers.a[0] = form;
        Ok(())
    }

    /// A form made in the dynamic heap of what a `tFRM` holds.
    pub(super) fn form_made_of(&mut self, resource: &[u8]) -> Result<u32, Stop> {
        let size = resource.len() as u32;
        // A chunk of the dynamic heap by handle, locked: from the bottom,
        // where the program's own are [measured: case:heapplace#FrmInitForm];
        // a form deleted and another made is where the first was
        // [measured: case:forms#again].
        let Some(handle) = self.new_handle(super::memory::DYNAMIC, size)? else {
            // Its handle of nothing is locked [read out: +$48C9E;
            // measured: case:unrun7#full].
            return fatal("MemoryMgrNew.c", 3970, "Invalid handle");
        };
        self.form_made_in(handle, resource)
    }

    /// The same, in a chunk it is given.
    pub(super) fn form_made_in(&mut self, handle: u32, resource: &[u8]) -> Result<u32, Stop> {
        let size = resource.len() as u32;
        let form = self.lock_handle(handle)?;
        self.write(form, resource)?;
        // The list of objects follows the form's fields, whatever its
        // pointer says: nil from pilrc, and in the ROM's forms an address
        // left by the tool that made them [measured: case:memopad#launch].
        let objects = form + FORM_FIELDS;
        self.write32(form + OBJECTS, objects)?;
        for index in 0..self.object_count(form)? {
            let entry = objects + u32::from(index) * 6;
            let at = form + self.read32(entry + 2)?;
            self.write32(entry + 2, at)?;
            self.place_text(self.byte(entry)?, at)?;
            if self.byte(entry)? == FIELD {
                self.forget_field(at);
                // Not shown until drawn [measured: case:fieldscroll#undrawn
                // given].
                let attr = self.read16(at + FIELD_ATTR)?;
                self.write16(at + FIELD_ATTR, attr & !FIELD_VISIBLE)?;
            }
        }
        // No object has the focus [measured: case:fields#empty].
        self.write16(form + FOCUS, NO_ID)?;
        {}
        let flags = self.read16(form + WINDOW_FLAGS)?;
        self.make_form_window(form, flags)?;
        self.forms.open.insert(0, (form, size));
        self.forms.deleted.remove(&form);
        Ok(form)
    }

    /// An object's text, after it, whatever its pointer said, given its
    /// pointer; a list's items, after the room for their pointers.
    fn place_text(&mut self, kind: u8, at: u32) -> Answer {
        let (pointer, size) = match kind {
            TITLE => (8, 12),
            LABEL => (10, 14),
            CONTROL => (CONTROL_TEXT, 20),
            LIST => {
                let items = u32::from(self.read16(at + 16)?);
                if items > 0 {
                    let table = at + 32;
                    self.write32(at + 12, table)?;
                    let mut text = table + items * 4;
                    for item in 0..items {
                        self.write32(table + item * 4, text)?;
                        text += self.string(text)?.len() as u32 + 1;
                    }
                }
                return Ok(());
            }
            TABLE => return self.place_table(at),
            _ => return Ok(()),
        };
        // Whatever the pointer says, as with the objects' list.
        self.write32(at + pointer, at + size)
    }

    /// `void FrmDeleteForm(FormType *formP)`: gone, not erased.
    pub(super) fn frm_delete_form(&mut self) -> Answer {
        let form = self.form_arg()?;
        self.delete_form(form)
    }

    pub(super) fn delete_form(&mut self, form: u32) -> Answer {
        // Its fields' memory freed, the insertion point left as it is [read
        // out: Palm III ROM 3.0 +$3CC3C; measured: case:fieldheap].
        // Graffiti's shift is left too, as a dialog's field set it [read
        // out: +$3CBE6; measured: case:corpus/checkkeys].
        for index in 0..self.object_count(form)? {
            if let (FIELD, at) = self.object(form, index)? {
                self.free_field_text(at)?;
            }
        }
        // What it saved behind it, if it was not erased, stays in the heap
        // [read out: +$3CC56; measured: case:fieldheap].
        self.forget_window(form)?;
        if self.forms.active == form {
            self.dispose_menu()?;
            self.forms.active = 0;
            // No exit where its window is not the active one, the pen gone
            // down in another since [read out: Palm III ROM 3.0 +$4A762;
            // measured: case:frmzoo2#16].
            if self.events.active == form || self.events.activating.is_some() {
                self.set_active_window(0);
            }
        } else if self.events.active == form && self.events.activating.is_some() {
            // Its exit still to come [read out: Palm III ROM 3.0 +$4A762;
            // measured: case:dialoghandler#event].
            self.events.active = 0;
        } else if self.events.active == form {
            // Not the active form, but its window the active one: none is
            // now [read out: +$4A762; measured: case:progress].
            self.set_active_window(0);
        }
        if let Some(index) = self.forms.open.iter().position(|&(at, _)| at == form) {
            self.forms.open.remove(index);
            self.free_form_chunk(form)?;
            self.forms.deleted.insert(form);
        }
        Ok(())
    }

    /// `void FrmDrawForm(FormType *formP)`: the bits behind it saved, where
    /// it saves them and has none yet; its window erased and framed; its
    /// objects drawn; and it visible.
    pub(super) fn frm_draw_form(&mut self) -> Answer {
        // A nil form, one no longer there asked for by its ID: what lies at
        // address 0 drawn as one, which shows nothing, five ticks long, and
        // the program goes on [measured: case:corpus/phonelogback, left with
        // two dialogs open, its trace].
        if self.arg32(0)? == 0 {
            const DRAWN_OF_NOTHING: u64 = 5;
            self.cpu.cycles += DRAWN_OF_NOTHING * super::CYCLES_PER_TICK;
            return Ok(());
        }
        let form = self.form_arg()?;
        self.draw_form_timed(form)
    }

    /// A form the system draws itself, for a `frmUpdateEvent` no program
    /// handles or a dialog of its own, in the time `FrmDrawForm` takes
    /// (case:expensewho, traced).
    fn draw_form_charged(&mut self, form: u32) -> Answer {
        let clocks = self.form_clocks(form)? - self.clocks_after_called(form)?;
        self.cpu.cycles += clocks as u64;
        self.draw_form_timed(form)
    }

    /// A form drawn, all but what follows its last call of the program
    /// charged already.
    fn draw_form_timed(&mut self, form: u32) -> Answer {
        let after = self.clocks_after_focus(form)?;
        let called = self.clocks_after_called(form)?;
        self.draw_form_spending(form, called as u64)?;
        if let Some(clocks) = after {
            self.insertion_earlier(clocks as u64);
        }
        Ok(())
    }

    pub(super) fn draw_form(&mut self, form: u32) -> Answer {
        self.draw_form_spending(form, 0)
    }

    /// A form drawn, and so many clocks spent after all of it.
    fn draw_form_spending(&mut self, form: u32, clocks: u64) -> Answer {
        let attr = self.read16(form + ATTR)?;
        let (_, framed) = self.window_rectangles(form)?;
        if attr & SAVE_BEHIND != 0 && self.read32(form + BITS_BEHIND)? == 0 {
            // What the display's clip leaves of it: a form of 161 by 161 at
            // 0,0 keeps 160 by 160 [read out: Palm III ROM 3.0 +$3D1A8;
            // measured: case:savebeyond, case:dlgzoo]. None where that is
            // nothing [measured: case:dlgzoo3#16], or the heap has no more
            // than 4,000 bytes free [read
            // out: +$3D1BA].
            const LEAST_FREE: u32 = 4000;
            let cut = self.cut_to_display(framed)?;
            let saved = if cut[2] == 0 || cut[3] == 0 || self.dynamic_free_bytes().0 <= LEAST_FREE {
                0
            } else {
                self.saved_bits(self.display, cut)?
            };
            self.write32(form + BITS_BEHIND, saved)?;
        }
        // A form that saves what is behind it: its frame's rectangle erased
        // whole, its round corners too, what was behind them not showing
        // [measured: case:memodelete#launch, Memo Pad's Delete Memo over a
        // field's dotted line; case:datelookup#lookup, the Address Book's
        // lookup over the Date Book]. Another's not: what its program drew
        // before stays [measured: case:datenote#note, the Date Book's note
        // title].
        // One shown already is drawn over, not erased: Expense's Details
        // drawn again keeps Graffiti's shift drawn on it [measured:
        // case:expensewho#attended; its trace: `FrmDrawForm` erases
        // nothing].
        if attr & SAVE_BEHIND != 0 && attr & VISIBLE == 0 {
            let cut = self.cut_to_display(framed)?;
            self.erase_on_display(cut)?;
        }
        self.draw_frame_of(form)?;
        // In steps, for a table's column may call the program's own code
        // (`tables.rs`). The form's window is left the draw window
        // [read out: Palm III ROM 3.0 +$3D1EC, `FrmDrawForm`; measured:
        // case:corpus/qmt142gd#first, QMate's own text after it, in its
        // Info form at 1,2].
        let mut steps = VecDeque::from([Step::Draw(form)]);
        for index in 0..self.object_count(form)? {
            let (kind, at) = self.object(form, index)?;
            steps.push_back(Step::Object { form, kind, at });
        }
        steps.push_back(Step::Draw(form));
        steps.push_back(Step::Visible(form));
        steps.push_back(Step::Spent(clocks));
        self.run_steps(steps)
    }

    /// What a modal form's frame of two costs the device to draw about
    /// bounds on the screen: 3,600, and its four lines across 4,700 each,
    /// its four down 3,590 and 51.6 a row the screen shows, and its eight
    /// corners 5,260 each; each the screen shows none of, 1,720
    /// (case:savebeyond: 111,013 about 156 by 156 at 2,2, 85,262 about 100
    /// by 30 at 30,50, 31,137 about 161 by 161 at 0,0, all of whose frame
    /// is beyond the screen).
    pub(super) fn dialog_frame_cost([left, top, width, height]: [i32; 4]) -> f64 {
        let screen = super::window::SCREEN;
        let within = |at: i32| (0..screen).contains(&at);
        let rows = f64::from((top + height).min(screen) - top.max(0)).max(0.0);
        let shown_across = left < screen && left + width > 0;
        let shown_down = top < screen && top + height > 0;
        let mut clocks = 3_600.0;
        for y in [top - 2, top - 1, top + height, top + height + 1] {
            clocks += if shown_across && within(y) { 4_700.0 } else { 1_720.0 };
        }
        for x in [left - 2, left - 1, left + width, left + width + 1] {
            clocks += if shown_down && within(x) { 3_590.0 + 51.6 * rows } else { 1_720.0 };
        }
        for (x, y) in [(left - 1, top - 1), (left + width, top - 1), (left - 1, top + height), (left + width, top + height)] {
            clocks += 2.0 * if within(x) && within(y) { 5_260.0 } else { 1_720.0 };
        }
        clocks
    }

    pub(super) fn set_visible(&mut self, form: u32) -> Answer {
        let attr = self.read16(form + ATTR)?;
        self.write16(form + ATTR, attr | VISIBLE)
    }

    // --- drawing ------------------------------------------------------

    pub(super) fn rect_at(&self, at: u32) -> Result<[i32; 4], Stop> {
        let (l, t, w, h) = self.plain_rectangle(at)?;
        Ok([l, t, w, h])
    }

    /// An object drawn in its form's window, where it is usable.
    pub(super) fn draw_object(&mut self, form: u32, kind: u8, at: u32) -> Answer {
        match kind {
            TITLE => self.draw_title(form, at),
            LABEL => {
                if self.read16(at + 6)? & USABLE == 0 {
                    return Ok(());
                }
                let (x, y) = (self.read16(at + 2)? as i16, self.read16(at + 4)? as i16);
                let text = self.string(self.read32(at + 10)?)?;
                let font = self.byte(at + 8)?;
                // A line a carriage return, each the font's height below
                // the last [measured: case:datemenus#purge, "Delete events
                // older" and "than:"]; a linefeed is a character as any other
                // [read out: Palm III ROM 3.0 +$3CE80; measured:
                // case:frmcalls].
                let (_, high) = Self::measured(font, b"")?;
                let mut y = i32::from(y);
                for line in text.split(|&byte| byte == b'\r') {
                    self.draw_text(font, line, (i32::from(x), y), Ink::Paint)?;
                    y += high;
                }
                Ok(())
            }
            FIELD => self.draw_field(at),
            CONTROL => self.draw_control(at),
            LIST => self.draw_list(at),
            SCROLL_BAR => self.draw_scroll_bar(at),
            // Its attributes, where it is, and its bitmap's id
            // [measured: case:memodelete#launch, Memo Pad's Delete Memo].
            BITMAP => {
                if self.read16(at)? & USABLE == 0 {
                    return Ok(());
                }
                let (x, y) = (self.read16(at + 2)? as i16, self.read16(at + 4)? as i16);
                let id = self.read16(at + 6)?;
                let Some(bitmap) = self.any_resource(*b"Tbmp", id) else {
                    return fault(format!("a form's bitmap {id}: none"));
                };
                self.draw_bitmap_bytes(&bitmap, (i32::from(x), i32::from(y)))
            }
            // The form's indicator shows the shift as the form is drawn
            // [measured: case:prefowner#launch, the Owner panel's field
            // focused before its form is drawn]; one a program has moved,
            // where it is now, and only where it was off [read out:
            // +$3D302; measured: case:gsicalls#drawn again].
            GRAFFITI_STATE => {
                let (x, y) = (self.read16(at)? as i16, self.read16(at + 2)? as i16);
                let mut place = (i32::from(x), i32::from(y));
                self.events.graffiti.last_place = place;
                if let Some((moved, on)) = &mut self.events.graffiti.placed {
                    if std::mem::replace(on, true) {
                        return Ok(());
                    }
                    place = *moved;
                } else if self.read16(form + ATTR)? & VISIBLE != 0 {
                    // On since the form was drawn first.
                    return Ok(());
                }
                // None, a blank over what is there [read out: Palm III ROM
                // 3.0 +$4086E; measured: case:frmcalls].
                let glyph = self.shift_shown().unwrap_or(NO_SHIFT);
                self.draw_text(SHIFT_FONT, &[glyph], place, Ink::Paint)
            }
            _ => Ok(()),
        }
    }

    /// A form's title: a tab of the bold font's text, white on black, its
    /// top corners round, on a bar two rows deep across the form; a modal
    /// form's, a bar twelve rows deep across it, the text centered
    /// [measured: case:forms#goto, case:forms#popup].
    fn draw_title(&mut self, form: u32, at: u32) -> Answer {
        let text = self.string(self.read32(at + 8)?)?;
        let (wide, _) = Self::measured(TITLE_FONT, &text)?;
        // As wide as the window drawn in, the form's or not [read out: Palm
        // III ROM 3.0 +$3CCAE; measured: case:titlecalls#dialog].
        let width = self.draw_width()?;
        if self.read16(form + WINDOW_FLAGS)? & MODAL != 0 {
            // Its first row a pixel in at each end [read out: +$3CCEA;
            // measured: case:titlecalls#unframed].
            self.line_in_draw([1, 0, width - 2, 0], Mode::Draw)?;
            self.rectangle_in_draw([0, 1, width, 11], 0, Mode::Draw)?;
            let x = (width - wide + 1) >> 1;
            self.draw_text(TITLE_FONT, &text, (x, 0), Ink::PaintInverted)?;
            // A form with help: at the title's right, a round white place
            // ten wide, and in it the symbol font's "i", character 10
            // [measured: case:memodelete#launch, Memo Pad's Details]. Its
            // corners are as 4's and 5's alike.
            if self.read16(form + HELP)? != 0 {
                self.rectangle_in_draw([width - 12, 0, 10, 10], HELP_CORNER, Mode::Erase)?;
                self.draw_text(SYMBOL_FONT, &[HELP_SYMBOL], (width - 9, 0), Ink::Paint)?;
            }
            return Ok(());
        }
        // A title given bounds as wide as the window, as the Address Book's
        // lookup sets them: a bar as wide, its text in the middle
        // [measured: case:datelookup#lookup]; narrower, a tab as without
        // [read out: +$3CD8A; measured: case:titlecalls#narrow].
        let (_, _, bar, _) = self.plain_rectangle(at)?;
        if bar == width {
            self.rectangle_in_draw([0, 0, bar, 13], 3, Mode::Draw)?;
            let x = (bar - wide + 1) >> 1;
            return self.draw_text(TITLE_FONT, &text, (x, 1), Ink::PaintInverted);
        }
        self.rectangle_in_draw([0, 0, wide + 5, 15], 3, Mode::Draw)?;
        self.rectangle_in_draw([0, 13, width, 2], 0, Mode::Draw)?;
        self.draw_text(TITLE_FONT, &text, (3, 2), Ink::PaintInverted)
    }

    /// A control, by its style.
    pub(super) fn draw_control(&mut self, at: u32) -> Answer {
        let attr = self.control_attr(at)?;
        if attr & USABLE == 0 {
            return Ok(());
        }
        let bounds @ [left, top, width, height] = self.rect_at(at + 2)?;
        let font = self.byte(at + 17)?;
        let text = match self.read32(at + CONTROL_TEXT)? {
            0 => Vec::new(),
            label => self.string(label)?,
        };
        let (wide, _) = Self::measured(font, &text)?;
        // Its ascent less its descent centred, rounded toward nought, and
        // its descent above that [read out: Palm III ROM 3.0 +$38C2C]: the
        // large bold font's 15 rows in a push button 14 high begin a row
        // above it [measured: case:memofont#launch, FontSelect's form],
        // and TIPU's arrows, of 8 rows in buttons of 7, at the top
        // [measured: case:corpus/tipu#first].
        let header = self.header_of(font)?;
        let (ascent, descent) = (i32::from(header[9]), i32::from(header[10]));
        let spare = height - ascent + descent;
        let centered = (left + (width - wide + 1) / 2, top + spare / 2 - descent);
        let on = attr & ON != 0;
        self.set_control_attr(at, DRAWN, true)?;
        let style = self.byte(at + CONTROL_STYLE)?;
        let frame = match style {
            BUTTON | REPEATING_BUTTON | PUSH_BUTTON => self.control_frame(at)?,
            _ => 0,
        };
        match style {
            BUTTON | REPEATING_BUTTON | PUSH_BUTTON => {
                // Its frame by its kind: round, bold, a rectangle's
                // [measured: case:buttonframes#drawn], or none, the
                // Calculator's over its bitmaps [measured:
                // case:calculator#first].
                if frame != 0 {
                    self.frame_in_draw(frame, bounds, Mode::Draw)?;
                }
                // What is under it is left, drawn again too, its label's
                // cells painted: the Date Book's view buttons over their
                // bitmap [measured: case:datebook#first]; but on with a
                // label, erased, to be inverted: Star Battle's Hard over
                // the frame of Med beside it [read out: Palm III ROM 3.0
                // +$38B7A; measured: case:ctlover, case:drawover2].
                if on && !text.is_empty() {
                    self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
                }
                // Its label kept within it: in a button a row lower than its
                // font, the frame's top above it is left [measured:
                // case:buttontop#drawn, Reversi's New Game].
                self.draw_text_within(bounds, font, &text, centered, Ink::Paint)?;
            }
            CHECKBOX => {
                // As low as the text is centered, as a popup trigger's
                // [measured: case:memodelete#launch, Memo Pad's Details].
                // Only its glyph and its text are painted, not all its
                // bounds: the Date Book's alarm checkbox, without text,
                // leaves the label it is drawn over [measured:
                // case:dateprefs].
                // The box placed by its own font's line, the half divided
                // toward nought; it and its label kept within the bounds'
                // rows, its label within their columns too, past them not
                // drawn, its mark not [measured: case:checkshort#drawn, 8 to
                // 12 high; Palmtration's of 10 wide, its mark past them].
                self.draw_mark(bounds, on)?;
                self.draw_text_within(bounds, font, &text, (left + 17, centered.1), Ink::Paint)?;
                return Ok(());
            }
            POPUP_TRIGGER => {
                // What is under it is not erased [read out: Palm III ROM
                // 3.0 +$38C02; measured: case:ctllabel#drawn 3903].
                // A triangle pointing down, of rows 8, 6, 4 and 2 wide, not
                // a glyph [measured: case:forms#goto]; the label as low as
                // the text is centered: one in Memo Pad's trigger, a row
                // taller than the text and one [measured:
                // case:memopad#launch]. The triangle centered in the
                // bounds, of any font, rounded up: (height - 3) / 2 below
                // their top, of heights 9 to 22 [measured:
                // case:popuparrow#drawn].
                let arrow = top + (height - 3).div_euclid(2);
                for row in 0..4 {
                    self.rectangle_in_draw(
                        [left + 3 + row, arrow + row, 8 - 2 * row, 1],
                        0,
                        Mode::Draw,
                    )?;
                }
                self.draw_text_within(bounds, font, &text, (left + 15, centered.1), Ink::Paint)?;
            }
            SELECTOR_TRIGGER => {
                self.frame_in_draw(SIMPLE_FRAME, bounds, Mode::Gray { from: (0, 0) })?;
                // From its left, not centered: "Chosen" in a trigger of 33
                // is at 3, as "Pick" in one of 22 [measured:
                // case:forms#controls].
                self.draw_text_within(bounds, font, &text, (left + 3, centered.1), Ink::Paint)?;
            }
            style => return fault(format!("a control of style {style}: not measured")),
        }
        // Any but a checkbox inverted when on, a trigger too, round as its
        // frame is [read out: Palm III ROM 3.0 +$39544; measured:
        // case:ctlover#on 3902].
        if on {
            self.rectangle_in_draw(bounds, frame >> 8, Mode::Invert)?;
        }
        Ok(())
    }

    /// `void LstEraseList(ListType *listP)`: its bounds and its frame about
    /// them erased [measured: case:traps36], and it shown no more [read
    /// out: Palm III ROM 3.0 +$41878; measured: case:lstselect#erased].
    pub(super) fn lst_erase_list(&mut self) -> Answer {
        let list = self.arg32(0)?;
        let attr = self.read16(list + 10)?;
        self.write16(list + 10, attr & !LIST_DRAWN)?;
        let [left, top, width, height] = self.rect_at(list + 2)?;
        // Erased, one pixel wider all round (case:corpus/datedifkeys2,
        // traced).
        let erased = self.erased_clocks(width + 2, height + 2);
        self.cpu.cycles += (2_200.0 + erased) as u64;
        self.rectangle_in_draw([left - 1, top - 1, width + 2, height + 2], 0, Mode::Erase)
    }

    /// A list, as `LstDrawList` draws it, alone or with its form: framed,
    /// its visible items' texts drawn over what it shows, nothing erased
    /// first, then its current item's row inverted where it shows; so a
    /// row inverted already is left with its text alone inverted [read
    /// out: Palm III ROM 3.0 +$416D0, `LstDrawList`, and +$40D44,
    /// `DrawItem`; measured: case:traps38#drawn again, "Six" over "Two",
    /// its "o" left; case:forms#goto, case:forms#shown].
    fn draw_list(&mut self, at: u32) -> Answer {
        self.draw_list_inverting(at, false)
    }

    /// A list drawn, erased first where `erased`, as it is paged.
    fn draw_list_inverting(&mut self, at: u32, erased: bool) -> Answer {
        if self.read16(at + 10)? & USABLE == 0 {
            return Ok(());
        }
        let attr = self.read16(at + 10)?;
        self.write16(at + 10, attr | LIST_DRAWN)?;
        if self.list_undrawn(at)? {
            return Ok(());
        }
        let bounds = self.rect_at(at + 2)?;
        if erased {
            self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
        }
        self.frame_in_draw(SIMPLE_FRAME, bounds, Mode::Draw)?;
        self.draw_list_items(at)
    }

    /// Whether nothing of a list is drawn: of no items and no rows high
    /// [measured: case:listzero#drawn, `LookAtMe`'s of no records]; and of
    /// items with neither texts nor a function [read out: Palm III ROM 3.0
    /// +$416EC; measured: case:listover#no texts].
    pub(super) fn list_undrawn(&self, at: u32) -> Result<bool, Stop> {
        if self.read16(at + 16)? == 0 {
            return Ok(self.rect_at(at + 2)?[3] <= 0);
        }
        Ok(self.read32(at + 12)? == 0 && self.read32(at + LIST_DRAW_FUNCTION)? == 0)
    }

    /// What is in a list's frame, in its form or popped up: kept within its
    /// bounds, as many rows as it holds of its first item on, past its last
    /// too [measured: case:listover#past its end].
    fn draw_list_items(&mut self, at: u32) -> Answer {
        let bounds @ [left, top, width, _] = self.rect_at(at + 2)?;
        let function = self.read32(at + LIST_DRAW_FUNCTION)?;
        let font = self.byte(at + 22)?;
        let (line, shown) = self.list_rows(at)?;
        let first = self.read16(at + 20)?;
        let table = self.read32(at + 12)?;
        self.clipped_within(bounds, |engine| {
            for row in 0..shown {
                let item = first.wrapping_add(row);
                let y = top + i32::from(row) * line;
                // A list its program draws: each item by its function, as a
                // popup list's, the current one's row inverted after, drawn
                // first or again [measured: case:prefshortcuts#launch,
                // case:prefshortcuts#cancelled].
                if function != 0 {
                    engine.draw_item_by_function(function, font, item, [left + 2, y, width - 2, line], table)?;
                } else {
                    let text = engine.string(engine.read32(table + u32::from(item) * 4)?)?;
                    engine.draw_text(font, &text, (left + 2, y), Ink::Paint)?;
                }
            }
            Ok(())
        })?;
        // Its arrows, over its frame, then the current item's row inverted,
        // an arrow in it too [read out: Palm III ROM 3.0 +$41826; measured:
        // case:lstselect#below].
        self.list_arrow(at, true, true)?;
        self.list_arrow(at, false, true)?;
        self.invert_list_row(at, self.read16(at + 18)?)
    }

    /// `void FrmEraseForm(FormType *formP)`: the bits behind it back, where
    /// it saved them, else its frame's rectangle erased; and it not
    /// visible.
    pub(super) fn frm_erase_form(&mut self) -> Answer {
        let form = self.form_arg()?;
        self.spend_erased(form, AROUND)?;
        self.erase_form(form)
    }

    /// The clocks of a form erased where it has nothing saved behind it.
    fn spend_erased(&mut self, form: u32, around: u64) -> Answer {
        let shown = self.read16(form + ATTR)? & VISIBLE != 0;
        if shown && self.read32(form + BITS_BEHIND)? == 0 {
            let (_, framed) = self.window_rectangles(form)?;
            let [_, _, width, height] = self.cut_to_display(framed)?;
            let erased = self.erased_clocks(width, height);
            self.cpu.cycles += around + erased as u64;
        }
        Ok(())
    }

    /// A form closed by its `frmCloseEvent`, its focus let go: its focus,
    /// its erasing, its deleting and its menu's disposing, as each costs (63
    /// of 30 cases, traced).
    pub(super) fn close_told(&mut self, form: u32) -> Answer {
        self.spend_erased(form, 0)?;
        let menu = if self.menu_current() { 6_700 } else { 0 };
        self.cpu.cycles += 6_600 + menu + self.deleted_clocks(form)? as u64;
        self.erase_form(form)?;
        self.delete_form(form)
    }

    /// An open form closed by `FrmCloseAllForms`: erased and deleted, as
    /// the calls for each cost, and 2,500 clocks around them (Piloworm's
    /// two, traced).
    fn close_form(&mut self, form: u32) -> Answer {
        self.erase_status()?;
        self.spend_erased(form, AROUND)?;
        self.cpu.cycles += 2_500 + self.deleted_clocks(form)? as u64;
        self.erase_form(form)?;
        self.delete_form(form)
    }

    /// A form not drawn, or erased already, is left as it is: the Date
    /// Book erases its Details dialog, then `FrmReturnToForm` erases it
    /// again, and what was behind it stays [measured: case:datedetails].
    /// What of a rectangle the screen shows.
    pub(super) fn on_screen([left, top, width, height]: [i32; 4]) -> [i32; 4] {
        let screen = super::window::SCREEN;
        let (l, t) = (left.max(0), top.max(0));
        let (r, b) = ((left + width).min(screen), (top + height).min(screen));
        [l, t, (r - l).max(0), (b - t).max(0)]
    }

    pub(super) fn erase_form(&mut self, form: u32) -> Answer {
        if self.read16(form + ATTR)? & VISIBLE == 0 {
            return Ok(());
        }
        // The active form's insertion point taken away first [read out:
        // +$3D35C].
        if form == self.forms.active {
            self.insertion_enable(false)?;
            // And the indicator turned off [read out: +$3D362; measured:
            // case:gsicalls#erased].
            if let Some((_, on)) = &mut self.events.graffiti.placed {
                *on = false;
            }
        }
        let (_, framed) = self.window_rectangles(form)?;
        let behind = self.read32(form + BITS_BEHIND)?;
        let attr = self.read16(form + ATTR)?;
        self.write16(form + ATTR, attr & !VISIBLE)?;
        // At the corner the display's clip leaves now, wherever they were
        // saved from [read out: Palm III ROM 3.0 +$3D38C, +$3D3A2;
        // measured: case:dlgzoo].
        let cut = self.cut_to_display(framed)?;
        if behind != 0 {
            self.restore_bits(behind, (cut[0], cut[1]))?;
            return self.write32(form + BITS_BEHIND, 0);
        }
        self.erase_on_display(cut)?;
        if attr & SAVE_BEHIND != 0 {
            self.drawn_again_behind(cut)?;
        }
        Ok(())
    }

    /// Where a form that saves what is behind it had nothing saved, the
    /// forms shown there drawn again, and the display's clip left all of
    /// it: from the front, each given a made `frmUpdateEvent` straight to
    /// its handler, it active, its window drawn in and its clip what the
    /// form erased covered of it, and where that does not take it, to
    /// `FrmHandleEvent`. What is left to cover ends above each form done,
    /// and no more are done once one reaches as high: a form behind it
    /// stays erased at its sides [read out: Palm III ROM 3.0 +$3D028;
    /// measured: case:lowsave; case:dlgzoo3, no other form there].
    fn drawn_again_behind(&mut self, covered: [i32; 4]) -> Answer {
        /// The event's update code, of a form the system has drawn again.
        const REDRAW: u16 = 0x8000;
        let [left, top, width, mut height] = covered;
        let (was, draw, sp) = (self.forms.active, self.draw, self.cpu.registers.sp());
        let forms: Vec<u32> = self.windows_from_front();
        for form in forms {
            if !self.forms.open.iter().any(|&(open, _)| open == form) || self.read16(form + ATTR)? & VISIBLE == 0 {
                continue;
            }
            let (window, framed) = self.window_rectangles(form)?;
            let (from, above) = (framed[0].max(left), framed[1].max(top));
            let wide = (framed[0] + framed[2]).min(left + width) - from;
            let tall = (framed[1] + framed[3]).min(top + height) - above;
            if wide <= 0 || tall <= 0 {
                continue;
            }
            self.forms.active = form;
            self.draw = form;
            let clip = self.drawing_clip()?;
            self.clip_to([from - window[0], above - window[1], wide, tall])?;
            let event = sp - super::events::EVENT as u32;
            let mut made = [0; super::events::EVENT];
            made[..2].copy_from_slice(&FRM_UPDATE.to_be_bytes());
            made[10..12].copy_from_slice(&REDRAW.to_be_bytes());
            self.write(event, &made)?;
            self.cpu.registers.set_sp(event);
            let handler = self.read32(form + HANDLER)?;
            let taken = handler != 0 && self.call_now(handler, &event.to_be_bytes())? & 0xFF != 0;
            if !taken {
                // By its routine, for a table's own code to be called from.
                let arguments = [form.to_be_bytes(), event.to_be_bytes()].concat();
                self.call_now(super::routine(FRM_HANDLE_EVENT), &arguments)?;
            }
            self.cpu.registers.set_sp(sp);
            self.draw = form;
            self.clip_to([clip.left, clip.top, clip.right - clip.left, clip.bottom - clip.top])?;
            if framed[1] <= top {
                break;
            }
            height = framed[1] - top;
        }
        self.forms.active = was;
        self.draw = draw;
        self.display_clip_whole()
    }

    // --- the forms there are ------------------------------------------

    /// `void FrmSetActiveForm(FormType *formP)`: it, its window the draw
    /// window and the active one. Another form made active lets go of the
    /// menu, which opens again on its first pull-down: the Date Book's
    /// Preferences, popped up from its Options [measured:
    /// case:dateprefs#again, and its trace's `MenuDispose`].
    ///
    /// None: no form is active, the one before let go of, and the windows
    /// are left as they were [read out: +$3DD68; measured:
    /// case:activenone].
    pub(super) fn frm_set_active_form(&mut self) -> Answer {
        if self.arg32(0)? == 0 {
            if self.forms.active != 0 {
                self.dispose_menu()?;
                self.form_menu_due();
                self.let_active_focus_go()?;
                self.forms.active = 0;
            }
            return Ok(());
        }
        let form = self.form_arg()?;
        // The menu of the form before disposed of: 6,700 clocks (55 calls,
        // traced, the most within 700).
        if self.menu_made() && self.forms.active != 0 && form != self.forms.active {
            self.cpu.cycles += 6_700;
        }
        self.make_form_active(form, true)?;
        Ok(())
    }

    pub(super) fn set_active_form(&mut self, form: u32) -> Answer {
        self.make_form_active(form, false)
    }

    /// A form made the active one, its window made active at once where
    /// not `later`: as the system's own dialogs' are, their events taken
    /// by their own loops; `later` as a program's `FrmSetActiveForm`
    /// makes it.
    fn make_form_active(&mut self, form: u32, later: bool) -> Answer {
        let another = form != self.forms.active;
        // The menu of the form before let go of [read out: +$3DCE6;
        // measured: case:dialogmenu#own, Find's Edit gone with it].
        if another {
            self.dispose_menu()?;
            self.form_menu_due();
            self.let_active_focus_go()?;
        }
        // A form with nothing focused turns the insertion point off
        // [read out: +$3DD94].
        if form != 0 && self.read16(form + FOCUS)? == 0xFFFF {
            self.insertion_enable(false)?;
        }
        self.forms.active = form;
        self.draw = form;
        // A program's own indicator gone for the form's [read out:
        // +$3DD5C, +$3DE58; measured: case:gsicalls#active].
        if let Some((at, _)) = self.events.graffiti.placed.take() {
            self.events.graffiti.last_place = at;
        }
        // Its window made active as `WinSetActiveWindow` makes it: by the
        // enter the next `EvtGetEvent` gives, `WinGetActiveWindow` nil
        // until then at launch [measured: case:winfirst].
        // One whose window is the active one already, an enter alone [read
        // out: +$4A3E4; measured: case:frmzoo2#16].
        if later && another && form != 0 && form == self.events.active && self.events.activating.is_none() {
            self.enter_alone(form);
        } else if !later || form == 0 || form == self.events.active {
            self.set_active_window(form);
        } else {
            self.activate_later(form);
        }
        // Its window enabled, as `WinEnableWindow` enables it [measured:
        // case:winenable#a modal form, drawn; Patience's trace:
        // FrmSetActiveForm, WinSetActiveWindow, WinEnableWindow].
        if form != 0 {
            self.enable_window(form, true)?;
        }
        // Its focused field given the focus again, where it is shown [read
        // out: +$3DD9C; measured: case:shortcutfind].
        if another
            && form != 0
            && self.read16(form + ATTR)? & VISIBLE != 0
            && let Some(field) = self.focused_field(form)?
            // Not one that has it: the shift set since stays [read out:
            // +$367EC; measured: case:corpus/qmat131dkeys, its trace].
            && !self.has_focus(field)?
        {
            self.focus_field(Some(field), None)?;
            self.shift_if_empty(field)?;
            // One that takes none is let be at once [read out: +$367D8;
            // measured: case:corpus/checkkeys, traced].
            if self.takes_focus(field)? {
                self.cpu.cycles += FOCUSED_CLOCKS;
            }
        }
        if another {
            if form != 0 && self.read16(form + ATTR)? & VISIBLE != 0 && self.graffiti_state_at()?.is_some() {
                self.cpu.cycles += INDICATED_CLOCKS;
            }
            self.indicator_again()?;
        }
        Ok(())
    }

    /// The active form's indicator, where it is shown, drawn again as the
    /// shift now is, the dot gone that a dialog's stroke used up [read
    /// out: +$3DE50, `GsiEnable`; measured: case:shiftbehind].
    pub(super) fn indicator_again(&mut self) -> Answer {
        let form = self.forms.active;
        if form == 0 || self.read16(form + ATTR)? & VISIBLE == 0 {
            return Ok(());
        }
        let now = self.shift_shown();
        self.show_graffiti_state(Some(PUNCTUATION_SHIFT), now)
    }

    /// The glyph the indicator shows, on: what a program has set, or the
    /// shift as Graffiti has it.
    fn shift_shown(&self) -> Option<u8> {
        let graffiti = &self.events.graffiti;
        if graffiti.state_set.is_some() {
            graffiti.state_set
        } else if graffiti.punctuation.is_some() {
            Some(PUNCTUATION_SHIFT)
        } else if graffiti.waiting == super::events::Waiting::Extended {
            Some(EXTENDED_SHIFT)
        } else {
            Self::indicated(self.graffiti)
        }
    }

    // --- Graffiti's state indicator, as programs ask for it -------------

    /// Where the indicator is, and whether it is on.
    fn indicator(&self) -> Result<Option<super::events::Placed>, Stop> {
        if self.events.graffiti.placed.is_some() {
            return Ok(self.events.graffiti.placed);
        }
        let Some(at) = self.graffiti_state_at()? else {
            return Ok(None);
        };
        Ok(Some((at, self.read16(self.forms.active + ATTR)? & VISIBLE != 0)))
    }

    /// The indicator drawn as it is, in the window drawn in, if it is on:
    /// its glyph over what was there, a blank for none [read out:
    /// +$4086E; measured: case:gsicalls#none].
    fn draw_indicator(&mut self) -> Answer {
        let Some((at, true)) = self.indicator()? else {
            return Ok(());
        };
        let glyph = self.shift_shown().unwrap_or(NO_SHIFT);
        self.draw_text(SHIFT_FONT, &[glyph], at, Ink::Paint)
    }

    /// `void GsiInitialize(void)`: off, at the window's corner, and set to
    /// the lower case's shift, whose glyph is the upper's [read out:
    /// +$40912; measured: case:gsicalls#initialized, on].
    pub(super) fn gsi_initialize(&mut self) -> Answer {
        self.events.graffiti.placed = Some(((0, 0), false));
        self.events.graffiti.state_set = Some(UPPER_SHIFT);
        Ok(())
    }

    /// `void GsiSetLocation(Int16 x, Int16 y)`: nothing drawn or erased
    /// [measured: case:gsicalls#moved].
    pub(super) fn gsi_set_location(&mut self) -> Answer {
        let (x, y) = (self.arg16(0)? as i16, self.arg16(2)? as i16);
        let on = self.indicator()?.is_some_and(|(_, on)| on);
        self.events.graffiti.placed = Some(((i32::from(x), i32::from(y)), on));
        Ok(())
    }

    /// `void GsiEnable(Boolean enableIt)`: turned on, drawn; turned off,
    /// what it showed left [read out: +$4093E; measured:
    /// case:gsicalls#turned off].
    pub(super) fn gsi_enable(&mut self) -> Answer {
        let on = self.byte(self.cpu.registers.sp())? != 0;
        // Placed by none, where the last was, a form gone's too, or the
        // window's corner [measured: case:aboutnone#at launch, #form
        // without].
        let last = self.events.graffiti.last_place;
        let at = self.indicator()?.map_or(last, |(at, _)| at);
        self.events.graffiti.placed = Some((at, on));
        self.draw_indicator()
    }

    /// `Boolean GsiEnabled(void)`: a form's on once it is drawn, and off
    /// once erased [measured: case:gsicalls#form drawn, #erased].
    pub(super) fn gsi_enabled(&mut self) -> Answer {
        let on = self.indicator()?.is_some_and(|(_, on)| on);
        self.cpu.registers.d[0] = u32::from(on);
        Ok(())
    }

    /// `void GsiSetShiftState(UInt16 lockFlags, UInt16 tempShift)`: what
    /// the indicator shows, Graffiti's own state left as it is: the
    /// temporary shift before the locks, num lock before caps lock, and
    /// nothing for a shift past the last [read out: +$409A2; measured:
    /// case:gsicalls].
    pub(super) fn gsi_set_shift_state(&mut self) -> Answer {
        let (locks, shift) = (self.arg16(0)?, self.arg16(2)?);
        self.events.graffiti.state_set = Some(match shift {
            1 => PUNCTUATION_SHIFT,
            2 => EXTENDED_SHIFT,
            3 | 4 => UPPER_SHIFT,
            _ if locks & 2 != 0 => NUM_LOCK,
            _ if locks & 1 != 0 => CAPS_LOCK,
            _ => NO_SHIFT,
        });
        self.draw_indicator()
    }

    /// The active form's focused field, or its table's, let go of as
    /// another form is made active, the form's focus still on it [read
    /// out: +$3DCF6; measured: case:shortcutfind, a memo's].
    fn let_active_focus_go(&mut self) -> Answer {
        let active = self.forms.active;
        if active != 0
            && self.forms.open.iter().any(|&(at, _)| at == active)
            && let Some(field) = self.focused_field(active)?
        {
            // Of a form erased, its indicator is off, and what it showed
            // is left [read out: +$3D35E, `GsiEnable`; measured:
            // case:memocatedit#added].
            if self.read16(active + ATTR)? & VISIBLE == 0 && self.graffiti_auto {
                self.graffiti[2] = false;
                self.graffiti_auto = false;
            }
            self.release_focus_of(field)?;
        }
        Ok(())
    }

    /// `FormType *FrmGetActiveForm(void)`.
    pub(super) fn frm_get_active_form(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.forms.active;
        Ok(())
    }

    /// `UInt16 FrmGetActiveFormID(void)`: nought where none is active.
    pub(super) fn frm_get_active_form_id(&mut self) -> Answer {
        let active = self.forms.active;
        self.cpu.registers.d[0] = if active == 0 {
            0
        } else {
            u32::from(self.read16(active + FORM_ID)?)
        };
        Ok(())
    }

    /// `FormType *FrmGetFirstForm(void)`: the latest made.
    pub(super) fn frm_get_first_form(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.forms.open.first().map_or(0, |&(at, _)| at);
        Ok(())
    }

    /// `WinHandle WinGetActiveWindow(void)`.
    pub(super) fn win_get_active_window(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.events.active;
        Ok(())
    }

    /// `void FrmGotoForm(UInt16 formId)`: a `frmCloseEvent` to the active
    /// form, if there is one, then a `frmLoadEvent` and a `frmOpenEvent`
    /// [measured: case:forms#goto, case:forms#again].
    pub(super) fn frm_goto_form(&mut self) -> Answer {
        let id = self.arg16(0)?;
        if self.forms.active != 0 {
            let active = self.read16(self.forms.active + FORM_ID)?;
            self.enqueue_form_event(FRM_CLOSE, active)?;
        }
        self.enqueue_form_event(FRM_LOAD, id)?;
        self.enqueue_form_event(FRM_OPEN, id)?;
        self.place_answered();
        Ok(())
    }

    /// What adding an event leaves in D0, though nothing is answered: how
    /// far down the draw window is, by `WinWindowToDisplayPt`. Some
    /// programs take it for their own answer, and quit where it is not
    /// nought [read out: Palm III ROM 3.0 +$32FCE, +$4AD1A; measured:
    /// case:gotoregs, case:gotoregs2].
    pub(super) fn place_answered(&mut self) {
        let down = self.drawn_in().map_or(0, |window| window.down());
        self.cpu.registers.d[0] = down as u32 & 0xFFFF;
    }

    /// `void FrmPopupForm(UInt16 formId)`: a `frmLoadEvent` and a
    /// `frmOpenEvent`, the active form left as it is
    /// [measured: case:forms#popup].
    pub(super) fn frm_popup_form(&mut self) -> Answer {
        let id = self.arg16(0)?;
        self.enqueue_form_event(FRM_LOAD, id)?;
        self.enqueue_form_event(FRM_OPEN, id)?;
        self.place_answered();
        Ok(())
    }

    /// What letting go of a form costs by what it holds, as the active one
    /// is returned from: 353 clocks each of its objects, 700 more a field
    /// or 11,650 its text freed, 4,900 where its lines start freed, and
    /// 6,400 its menu let go of [read out: +$3CC12; 17 programs', traced].
    fn closed_clocks(&self, form: u32) -> Result<u64, Stop> {
        let mut clocks = if self.menu_current() { 6_400 } else { 0 };
        for index in 0..self.object_count(form)? {
            clocks += 353;
            if let (FIELD, at) = self.object(form, index)? {
                clocks += if self.read32(at + super::fields::HANDLE)? == 0 { 700 } else { 11_650 };
                clocks += if self.read32(at + super::fields::LINES)? == 0 { 0 } else { 4_900 };
            }
        }
        Ok(clocks)
    }

    /// `void FrmReturnToForm(UInt16 formId)`: the active form erased and
    /// deleted, and the form of that id active, or the latest where it is
    /// nought, its field with the focus given it again; not drawn again
    /// [measured: case:forms#popup].
    pub(super) fn frm_return_to_form(&mut self) -> Answer {
        let id = self.arg16(0)?;
        let active = self.forms.active;
        if active != 0 {
            // From the one window to the other, with no window between
            // [measured: case:forms#popup]. Its insertion point taken
            // away first, as `FrmEraseForm` takes the active form's
            // [read out: +$3D352; measured: case:expensewho#attended, no
            // dot of the Attendees' underline left by it].
            self.insertion_enable(false)?;
            // The menu's status before that [read out: +$3F858].
            self.erase_status()?;
            self.cpu.cycles += self.closed_clocks(active)?;
            self.forms.active = 0;
            self.erase_form(active)?;
            self.delete_form(active)?;
        }
        let mut to = 0;
        for &(form, _) in &self.forms.open {
            if id == 0 || self.read16(form + FORM_ID)? == id {
                to = form;
                break;
            }
        }
        // None to return to is an error; one of an ID there is none of,
        // none active [read out: +$3F87A, +$3F8A4].
        if to == 0 && id == 0 {
            return fatal("Form.c", 3968, "No form to return to");
        }
        self.set_active_form(to)?;
        if to == 0 {
            return Ok(());
        }
        // Its objects gone through for its Graffiti indicator, 353 each.
        for index in 0..self.object_count(to)? {
            self.cpu.cycles += 353;
            if self.object(to, index)?.0 == GRAFFITI_STATE {
                break;
            }
        }
        // Its field with the focus given it again, and Graffiti's shift set
        // for it [measured: case:expensewho#attended, Expense's Details
        // after its Attendees, the shift's arrow; its trace:
        // `FrmSetActiveForm`, `FldGrabFocus`, `GrfSetState`].
        if let Some(field) = self.focused_field(to)? {
            let focus = self.read16(to + FOCUS)?;
            self.write16(to + FOCUS, NO_ID)?;
            self.set_focus(to, focus)?;
            self.shift_if_empty(field)?;
        }
        // Its indicator on again and drawn, a shift the dialog's field set
        // still on where the form's own takes no focus [read out: +$3DE6E,
        // `GsiEnable`; measured: case:corpus/checkkeys].
        self.indicator_again()
    }

    /// `void FrmCloseAllForms(void)`: each erased and deleted, no event
    /// queued [measured: case:forms#again].
    pub(super) fn frm_close_all_forms(&mut self) -> Answer {
        // With none open, too (`PhoneLog`, Piloworm: traced).
        self.cpu.cycles += 2_400;
        let (resume, sp) = (self.cpu.registers.pc, self.cpu.registers.sp());
        let forms = self.forms.open.iter().map(|&(form, _)| form).collect();
        self.close_next_form(resume, sp, forms)
    }

    /// The first open form made active and sent a `frmCloseEvent` of its
    /// id, to its handler, which the Address Book takes to delete an
    /// address left empty [measured: case:addredit, its trace; Memo Pad's
    /// handler, its active form deleted, asks for the active form,
    /// case:memodelete]; then erased and deleted, but where the handler
    /// answered that it had handled it, left open and on the screen; then
    /// the next. The program resumes with no form active, no window to be,
    /// and the display drawn in [read out: +$3F920, +$3F996 to +$3F9A6;
    /// measured: case:closekept].
    fn close_next_form(&mut self, resume: u32, sp: u32, mut forms: Vec<u32>) -> Answer {
        forms.retain(|&form| self.forms.open.iter().any(|&(at, _)| at == form));
        let Some(&form) = forms.first() else {
            self.forms.active = 0;
            self.activate_none();
            self.draw = self.display;
            self.cpu.registers.pc = resume;
            self.cpu.registers.set_sp(sp);
            return Ok(());
        };
        let handler = self.read32(form + HANDLER)?;
        if handler == 0 {
            self.close_form(form)?;
            return self.close_next_form(resume, sp, forms);
        }
        let event = sp - EVENT_SIZE;
        let mut bytes = [0; EVENT_SIZE as usize];
        bytes[..2].copy_from_slice(&FRM_CLOSE.to_be_bytes());
        bytes[8..10].copy_from_slice(&self.read16(form + FORM_ID)?.to_be_bytes());
        self.write(event, &bytes)?;
        self.cpu.registers.set_sp(event);
        // As `FrmSaveAllForms` does, no window made active [read out:
        // +$3F988; measured: case:flowzoo3#9 close all].
        self.forms.active = form;
        self.draw = form;
        let kept = self.caller_kept();
        forms.remove(0);
        self.forms.waiting.push(Waiting::Closing { resume, sp, form, forms, kept });
        self.call_each(handler, form, event)
    }

    /// A form's handler has had its `frmCloseEvent`.
    fn closing_called_back(&mut self, (resume, sp): (u32, u32), form: u32, forms: Vec<u32>, handled: bool) -> Answer {
        if !handled && self.forms.open.iter().any(|&(at, _)| at == form) {
            self.close_form(form)?;
        }
        self.close_next_form(resume, sp, forms)
    }

    // --- events -------------------------------------------------------

    /// `void FrmSetEventHandler(FormType *formP, FormEventHandlerType
    /// *handler)`.
    pub(super) fn frm_set_event_handler(&mut self) -> Answer {
        // A nil form: the handler written where its field would be, from
        // nought, and nothing else [measured: case:handlernil, on the
        // retail ROM; the debug ROM stops there]. Patience does this.
        if self.arg32(0)? == 0 {
            return self.write32(HANDLER, self.arg32(4)?);
        }
        // One deleted too: Patience deletes its rules' form, then sets its
        // handler to none [measured: case:corpus/patienceabout].
        let form = self.form_or_deleted()?;
        self.write32(form + HANDLER, self.arg32(4)?)
    }

    /// Calls a form's handler with an event, the registers as the device
    /// has them there: A2 the form, A3 the event and A0 the handler [read
    /// out: Palm III ROM 3.0 +$3F6F8 and +$3F914; measured:
    /// case:handlerregs]. A handler that never sets A2 may have its form
    /// from it, as Form 1.2b's does.
    fn call_handler(&mut self, handler: u32, form: u32, event: u32) -> Answer {
        let registers = &mut self.cpu.registers;
        registers.a[0] = handler;
        registers.a[2] = form;
        registers.a[3] = event;
        self.call(handler, &[event])
    }

    /// The same as each open form is closed or saved, by a routine that
    /// has nought in D3 as well: a handler that answers a D3 it has not
    /// set, as Alog's does, has not handled it [read out: Palm III ROM 3.0
    /// +$3F8F8; measured: case:handlerregs2, case:twiceplay5].
    fn call_each(&mut self, handler: u32, form: u32, event: u32) -> Answer {
        self.cpu.registers.d[3] = 0;
        self.call_handler(handler, form, event)
    }

    /// The registers `call_handler` changes that a call keeps.
    fn caller_kept(&self) -> Kept {
        [self.cpu.registers.a[2], self.cpu.registers.a[3], self.cpu.registers.d[3]]
    }

    fn put_back(&mut self, [a2, a3, d3]: Kept) {
        self.cpu.registers.a[2] = a2;
        self.cpu.registers.a[3] = a3;
        self.cpu.registers.d[3] = d3;
    }

    /// `Boolean FrmDispatchEvent(EventType *eventP)`: to the form a
    /// `frmOpenEvent` or a `frmGotoEvent` names, else the active form, an
    /// update's or a close's too [read out: +$3F6A0;
    /// measured: case:corpus/scratchppopup, the update of the form a
    /// popup came over given the popup]; its handler first, and
    /// `FrmHandleEvent` where that does not handle it. A form without a
    /// handler is a fatal error [measured: case:forms#again]; no form at
    /// all, nothing handles it.
    pub(super) fn frm_dispatch_event(&mut self) -> Answer {
        let event = self.arg32(0)?;
        let kind = self.read16(event)?;
        let mut form = self.forms.active;
        if (FRM_OPEN..=FRM_GOTO).contains(&kind) {
            let id = self.read16(event + 8)?;
            form = 0;
            for &(at, _) in &self.forms.open {
                if self.read16(at + FORM_ID)? == id {
                    form = at;
                    break;
                }
            }
        }
        // With no form, as between one closed and the next, not handled:
        // Memo Pad dispatches the window's events then [measured:
        // case:memoedit#launch].
        if form == 0 {
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        let handler = self.read32(form + HANDLER)?;
        if handler == 0 {
            return fatal("Form.c", 3772, "No event handler");
        }
        let resume = self.cpu.registers.pc;
        let kept = self.caller_kept();
        self.forms.waiting.push(Waiting::Dispatched {
            resume,
            form,
            event,
            kept,
        });
        self.cpu.registers.d[0] = form;
        self.call_handler(handler, form, event)
    }

    /// The program's own code it called has returned, its answer in D0.
    pub(super) fn called_back(&mut self) -> Answer {
        let Some(waiting) = self.forms.waiting.pop() else {
            return fault("returned to the engine, and nothing waits");
        };
        match waiting {
            Waiting::Dispatched {
                resume,
                form,
                event,
                kept,
            } => {
                self.put_back(kept);
                self.cpu.registers.pc = resume;
                let handled = self.cpu.registers.d[0] & 0xFF != 0;
                self.cpu.cycles += super::cost::DISPATCHED;
                if !handled {
                    self.cpu.cycles += match self.read16(event)? {
                        super::events::KEY_DOWN => super::cost::KEY_HANDLED,
                        super::events::PEN_DOWN => super::cost::PEN_HANDLED,
                        CTL_SELECT => super::cost::CONTROL_HANDLED,
                        _ => super::cost::NIL_HANDLED as u64,
                    };
                }
                let handled = handled || self.handle_event(form, event)?;
                self.cpu.registers.d[0] = u32::from(handled);
                Ok(())
            }
            Waiting::Drawing { resume, sp, steps } => self.drawing_called_back(resume, sp, steps),
            Waiting::Closing { resume, sp, form, forms, kept } => {
                let handled = self.cpu.registers.d[0] & 0xFF != 0;
                self.put_back(kept);
                self.closing_called_back((resume, sp), form, forms, handled)
            }
            Waiting::Saving {
                resume,
                sp,
                forms,
                was,
                kept,
            } => {
                self.put_back(kept);
                self.save_next_form(resume, sp, forms, was)
            }
            Waiting::Launched {
                resume,
                sp,
                result,
                program,
                lookup,
            } => self.launched_returned(resume, sp, result, *program, lookup.map(|lookup| *lookup)),
            Waiting::Dialog { resume, form, was, insertion } => {
                self.cpu.registers.pc = resume;
                let chosen = self.cpu.registers.d[0] as u16;
                self.dialog_ended(form, (was, true), insertion, chosen)
            }
            Waiting::Sorting(search) => self.sorting_called_back(*search),
        }
    }

    /// `Boolean FrmHandleEvent(FormType *formP, EventType *eventP)`. An
    /// event of a kind it does nothing with is not handled, its form not
    /// looked at, so a nil one too, as the Diddle Sync demo passes before it
    /// has a form [read out: Palm III ROM 3.0 +$40494, `FrmHandleEvent`:
    /// sixteen kinds handled, any other answered false].
    pub(super) fn frm_handle_event(&mut self) -> Answer {
        const HANDLED: [u16; 16] = [1, 4, 7, 9, 10, 11, 14, 15, 16, 18, 21, 26, 28, 29, 32, 34];
        let kind = self.read16(self.arg32(4)?)?;
        // Nor of one deleted, its dialog's loop going on: the close left
        // over from a run before has closed it [measured: case:twiceplay6].
        let form = self.arg32(0)?;
        if (form == 0 || self.forms.deleted.contains(&form)) && !HANDLED.contains(&kind) {
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        let form = self.form_arg()?;
        let handled = self.handle_event(form, self.arg32(4)?)?;
        self.cpu.registers.d[0] = u32::from(handled);
        Ok(())
    }

    /// What a form does with an event its handler leaves
    /// [measured: case:forms#again, case:taps]:
    ///
    /// - `frmCloseEvent` erases and deletes it.
    /// - `penDownEvent` on a usable control queues a `ctlEnterEvent`, on a
    ///   list a `lstEnterEvent`, each the pen's event with its type and
    ///   data changed; on the title, a `frmTitleEnterEvent` of the form's
    ///   id, the rest nought. Elsewhere it is not handled.
    /// - `ctlEnterEvent` follows the pen until it is lifted, and queues a
    ///   `ctlSelectEvent` saying whether the control is on: a checkbox
    ///   turned over, a push button on and its group's others off. A
    ///   repeating button's is not handled, and nothing comes of it.
    /// - `popSelectEvent` labels its trigger with the item chosen.
    /// - `lstEnterEvent` follows the pen, makes the item under it the
    ///   list's, and queues a `lstSelectEvent`.
    /// - `penDownEvent` on a table's item queues a `tblEnterEvent`; that
    ///   turns a checkbox over or selects the item (`tables.rs`).
    /// - `frmTitleEnterEvent` follows the pen, and queues a
    ///   `frmTitleSelectEvent`; that, without a menu, is not handled.
    ///
    /// Nothing else is measured, and nothing else is handled.
    fn handle_event(&mut self, form: u32, event: u32) -> Result<bool, Stop> {
        match self.read16(event)? {
            // A table editing lets its focus go first, its text compacted
            // and its save routine called [measured: case:todonote, To
            // Do's description, then Attach Note].
            FRM_CLOSE => {
                // The menu's status goes first, the bits under it the
                // form's still [read out: +$3F7D8; measured:
                // case:statusclose].
                self.erase_status()?;
                let focus = self.read16(form + FOCUS)?;
                if focus != NO_ID
                    && focus < self.object_count(form)?
                    && let (TABLE, table) = self.object(form, focus)?
                    && self.table_editing_field(table)?.is_some()
                {
                    self.write16(form + FOCUS, NO_ID)?;
                    return self
                        .release_table_focus(table, vec![Step::Closed(form), Step::Answer(1)])
                        .map(|()| true);
                }
                // Its focus given to none, Graffiti's shift with it
                // [measured: case:corpus/pbcigarkeys, its trace:
                // `FrmSetFocus`, `FrmEraseForm`, `FrmDeleteForm`].
                if focus < self.object_count(form)?
                    && let (FIELD, field) = self.object(form, focus)?
                    && self.has_focus(field)?
                {
                    // As `FldReleaseFocus` of it costs.
                    self.cpu.cycles += 39_700;
                }
                self.leave_focus(form, NO_ID)?;
                self.write16(form + FOCUS, NO_ID)?;
                self.close_told(form)?;
                Ok(true)
            }
            // Drawn again [read out: Palm III ROM 3.0 +$407FC].
            FRM_UPDATE => {
                self.draw_form_charged(form)?;
                Ok(true)
            }
            PEN_DOWN_EVENT => self.pen_down_on(form, event),
            CTL_ENTER => self.form_control_entered(form, event),
            CTL_REPEAT => self.control_repeated(event),
            CTL_SELECT => self.control_selected(form, event),
            // The trigger labelled with the item chosen, erased and drawn,
            // and said not handled [read out: Palm III ROM 3.0 +$40784], as
            // Morse Code's own `popSelectEvent` labels its speed's; with
            // none, of an item past the list's [measured:
            // case:ctllabel#past the list].
            POP_SELECT => {
                let control = self.read32(event + 10)?;
                let text = self.selection_text(self.read32(event + 16)?, self.read16(event + 20)?)?;
                self.erase_drawn_control(control)?;
                self.set_label(control, text)?;
                self.draw_control(control)?;
                Ok(false)
            }
            LST_ENTER => self.list_entered(self.read32(event + 10)?, event),
            super::scroll::SCL_ENTER => self.scroll_bar_entered(event),
            super::scroll::SCL_REPEAT => self.scroll_bar_repeated(event),
            TBL_ENTER => self.table_entered(form, event),
            super::fields::FLD_ENTER => {
                self.spend_entered();
                let field = self.read32(event + 10)?;
                let point = (
                    i32::from(self.read16(event + 4)? as i16),
                    i32::from(self.read16(event + 6)? as i16),
                );
                self.field_entered(form, field, point)?;
                Ok(true)
            }
            // To the table with the focus, as `TblHandleEvent` takes it
            // [read out: Palm III ROM 3.0 +$4067C; measured:
            // case:tablestatic#not static]; a field's own, not handled.
            super::fields::FLD_HEIGHT_CHANGED => {
                let focus = self.read16(form + FOCUS)?;
                if focus == NO_ID || focus >= self.object_count(form)? {
                    return Ok(false);
                }
                let (TABLE, table) = self.object(form, focus)? else {
                    return Ok(false);
                };
                // A table not to be edited takes none [read out: +$4E0A4;
                // measured: case:unrun3#put in].
                if !self.table_editable(table)? {
                    return Ok(false);
                }
                self.table_height_changed(table, event).map(|()| true)
            }
            MENU_EVENT => match self.focused_field(form)? {
                Some(field) => self.edit_menu_command(field, self.read16(event + 8)?),
                None => Ok(false),
            },
            KEY_DOWN_EVENT => self.form_key(form, event),
            // The pen followed, and chosen only where it was on the title
            // still as it was lifted [read out: +$3FB30; measured:
            // case:titledrag].
            FRM_TITLE_ENTER => {
                // With the pen up already, where the event says, which is
                // nowhere: the corner, on a title but a modal form's [read
                // out: +$3FB3C to +$3FB72, +$405BC; measured:
                // case:frmzoo#28].
                let up = if self.pen_up_by(self.events.ticks) {
                    self.track_pen();
                    (
                        i32::from(self.read16(event + 4)? as i16),
                        i32::from(self.read16(event + 6)? as i16),
                    )
                } else {
                    self.lifted()?
                };
                if self.on_title(form, up)? {
                    let id = self.read16(form + FORM_ID)?;
                    self.enqueue_form_event(FRM_TITLE_SELECT, id)?;
                }
                Ok(true)
            }
            _ => Ok(false),
        }
    }

    /// A key given a form: to its field or table with the focus; the
    /// confirming one, if that leaves it, presses the default button, if
    /// the form has one, handled whether or not [read out: Palm III ROM 3.0
    /// +$405DE, +$3E434; measured: case:confirmkey].
    fn form_key(&mut self, form: u32, event: u32) -> Result<bool, Stop> {
        let focus = self.read16(form + FOCUS)?;
        let taken = if focus == NO_ID || focus >= self.object_count(form)? {
            false
        } else {
            match self.object(form, focus)? {
                (FIELD, field) => self.field_key_event(field, event)?,
                (TABLE, table) => self.table_key(table, event)?,
                _ => false,
            }
        };
        if taken || self.read16(event + 8)? != super::tables::CONFIRM {
            return Ok(taken);
        }
        let button = self.read16(form + DEFAULT_BUTTON)?;
        if button != 0 {
            for index in 0..self.object_count(form)? {
                if let (CONTROL, control) = self.object(form, index)?
                    && self.read16(control)? == button
                {
                    self.hit_control(control)?;
                }
            }
        }
        Ok(true)
    }

    pub(super) fn contains([left, top, width, height]: [i32; 4], (x, y): (i32, i32)) -> bool {
        x >= left && x < left + width && y >= top && y < top + height
    }

    /// The first of a form's objects the pen is on: a control, a list, a
    /// field or a scroll bar that is usable, a table wherever in its
    /// bounds, rows there or not [read out: Palm III ROM 3.0 +$3E1EE;
    /// measured: case:tapfocus#behind the table].
    fn object_under(&mut self, form: u32, point: (i32, i32)) -> Result<Option<(u16, u8, u32)>, Stop> {
        for index in 0..self.object_count(form)? {
            let (kind, at) = self.object(form, index)?;
            let hit = match kind {
                CONTROL => {
                    self.control_attr(at)? & USABLE != 0 && Self::contains(self.rect_at(at + 2)?, point)
                }
                LIST => {
                    self.read16(at + 10)? & USABLE != 0 && Self::contains(self.rect_at(at + 2)?, point)
                }
                FIELD => self.field_usable_at(at, point)?,
                TABLE => Self::contains(self.rect_at(at + 2)?, point),
                SCROLL_BAR => self.scroll_bar_shown(at)? && Self::contains(self.rect_at(at)?, point),
                _ => false,
            };
            if hit {
                return Ok(Some((index, kind, at)));
            }
        }
        Ok(None)
    }

    /// The pen down on a form: on an object, what had the focus lets go of
    /// it, a field or a table takes the form's, and the object is given the
    /// event; else on the title [read out: Palm III ROM 3.0 +$404AE to
    /// +$405DA; measured: case:tapfocus].
    fn pen_down_on(&mut self, form: u32, event: u32) -> Result<bool, Stop> {
        let point = (
            i32::from(self.read16(event + 4)? as i16),
            i32::from(self.read16(event + 6)? as i16),
        );
        let under = self.object_under(form, point)?;
        self.charge_passed(form, point, under.map(|(index, ..)| index))?;
        let Some((index, kind, at)) = under else {
            return self.pen_down_on_title(form, point);
        };
        self.charge_tapped(form, index, kind)?;
        let editing = self.leave_focus(form, index)?;
        if matches!(kind, FIELD | TABLE) {
            self.write16(form + FOCUS, index)?;
        }
        let taken = match kind {
            CONTROL => self.control_pen_down(at, event)?,
            LIST => self.list_pen_down(at, event)?,
            // Its `fldEnterEvent` is queued, and the pen's event said not
            // handled [measured: case:fields#tap].
            FIELD => {
                let mut data = self.read16(at)?.to_be_bytes().to_vec();
                data.extend_from_slice(&at.to_be_bytes());
                self.enqueue_made_of(event, super::fields::FLD_ENTER, true, &data)?;
                false
            }
            // The table's item under the pen, after its id and pointer
            // [measured: case:tables].
            TABLE => match self.table_under(at, point)? {
                Some((row, column)) => {
                    self.table_item_down(at, row, column, event)?;
                    true
                }
                None => false,
            },
            // A scroll bar showing [measured: case:scrollpen].
            _ => {
                let mut data = self.read16(at + 8)?.to_be_bytes().to_vec();
                data.extend_from_slice(&at.to_be_bytes());
                self.enqueue_made_of(event, super::scroll::SCL_ENTER, true, &data)?;
                true
            }
        };
        // A table's save routine called [measured: case:tododetails, To
        // Do's Details tapped while its description is edited].
        if let Some(table) = editing {
            self.release_table_focus(table, vec![Step::Answer(u32::from(taken))])?;
        }
        Ok(taken)
    }

    /// What a control or a field takes to look at the pen and queue its
    /// event, by what has the form's focus before: a control 8,050, 1,350
    /// more with something in it; a field 5,640, 6,260 with the focus
    /// itself, 9,700 with another's to take (29 taps of controls and 60 of
    /// fields, of 35 programs, traced, most within 100).
    fn charge_tapped(&mut self, form: u32, index: u16, kind: u8) -> Answer {
        let focus = self.read16(form + FOCUS)?;
        self.cpu.cycles += match (kind, focus) {
            (CONTROL, NO_ID) => 8_050,
            (CONTROL, _) => 9_400,
            (FIELD, NO_ID) => 5_640,
            (FIELD, _) if focus == index => 6_260,
            (FIELD, _) => 9_700,
            _ => 0,
        };
        Ok(())
    }

    /// What has the active form's focus lets go of it for another object,
    /// or none: a field given up for none, or for another field, its
    /// selection then taken away; a table for any other, the form left
    /// with none, and its editing for the caller to end [read out: Palm III
    /// ROM 3.0 +$3D46E; measured: case:setfocus, case:tapfocus].
    fn leave_focus(&mut self, form: u32, index: u16) -> Result<Option<u32>, Stop> {
        let focus = self.read16(form + FOCUS)?;
        if form != self.forms.active
            || focus == index
            || focus == NO_ID
            || focus >= self.object_count(form)?
        {
            return Ok(None);
        }
        match self.object(form, focus)? {
            (FIELD, field) => {
                let to_field = self.focus_given(form, index)?.is_some();
                if index == NO_ID || to_field {
                    self.focus_field(None, Some(field))?;
                }
                if to_field {
                    self.select_text(field, (0, 0))?;
                }
                Ok(None)
            }
            (TABLE, table) => {
                self.write16(form + FOCUS, NO_ID)?;
                Ok(Some(table))
            }
            _ => Ok(None),
        }
    }

    /// The pen down on none of a form's objects: on its title, if it has
    /// one, or before that its "i".
    fn pen_down_on_title(&mut self, form: u32, point: (i32, i32)) -> Result<bool, Stop> {
        let titled = (0..self.object_count(form)?)
            .find(|&index| self.object(form, index).is_ok_and(|(kind, _)| kind == TITLE));
        if titled.is_none() {
            return Ok(false);
        }
        // Before the title, its "i", where the form has help:
        // the pen followed, and, lifted on it, the Tips [read
        // out: +$3E4C0, +$40588; measured: case:helpevent].
        let help = self.read16(form + HELP)?;
        let wide = self.form_width(form)?;
        if help != 0 && on_help(wide, point) {
            if self.help_held(wide)? {
                self.help(help)?;
            }
            return Ok(true);
        }
        if self.on_title(form, point)? {
            let id = self.read16(form + FORM_ID)?;
            self.enqueue_form_event(FRM_TITLE_ENTER, id)?;
            return Ok(true);
        }
        Ok(false)
    }

    /// The pen on a form's title's "i" followed till it is lifted: the "i"
    /// inverted while the pen is on it. Whether it was lifted there [read
    /// out: Palm III ROM 3.0 +$3E524; measured: case:heldselect#i].
    fn help_held(&mut self, wide: i32) -> Result<bool, Stop> {
        let mut on = false;
        loop {
            self.pictures_taken(Some(self.events.ticks))?;
            let (point, down) = self.pen_followed()?;
            let over = on_help(wide, point);
            if (over && down) != on {
                self.rectangle_in_draw([wide - 12, 0, 10, 10], 5, Mode::Invert)?;
                on = !on;
            }
            if !down {
                self.track_pen();
                return Ok(over);
            }
            self.events.ticks += 1;
        }
    }

    /// `Boolean FrmPointInTitle(const FormType *formP, Coord x, Coord y)`
    /// [measured: case:latemenu].
    pub(super) fn frm_point_in_title(&mut self) -> Answer {
        let form = self.arg32(0)?;
        let at = (i32::from(self.arg16(4)? as i16), i32::from(self.arg16(6)? as i16));
        self.cpu.registers.d[0] = u32::from(self.on_title(form, at)?);
        Ok(())
    }

    /// Whether a point is on a form's title, as `FrmPointInTitle` says: a
    /// modal form's, a line of the font set across its window from its
    /// second row; another's, its text and five columns, fifteen rows
    /// [read out: +$3FA3C; measured: case:titlefoot, case:titledrag]. An
    /// empty title is nowhere.
    fn on_title(&self, form: u32, point: (i32, i32)) -> Result<bool, Stop> {
        for index in 0..self.object_count(form)? {
            let (TITLE, at) = self.object(form, index)? else {
                continue;
            };
            let text = self.string(self.read32(at + 8)?)?;
            if text.is_empty() {
                return Ok(false);
            }
            if self.read16(form + WINDOW_FLAGS)? & MODAL != 0 {
                let wide = self.form_width(form)?;
                return Ok(Self::contains([0, 1, wide, self.line_height()?], point));
            }
            let (wide, _) = Self::measured(TITLE_FONT, &text)?;
            return Ok(Self::contains([0, 0, wide + 5, 15], point));
        }
        Ok(false)
    }

    /// A form's window's width: of one its handler has deleted, told of a
    /// tap, as its memory still has it [measured: case:formgone].
    fn form_width(&self, form: u32) -> Result<i32, Stop> {
        if self.forms.open.iter().any(|&(at, _)| at == form) {
            return Ok(self.window_rectangles(form)?.0[2]);
        }
        Ok(i32::from(self.read16(form + 14)? as i16))
    }

    /// Where the pen was lifted, in the active window.
    pub(super) fn lifted(&mut self) -> Result<(i32, i32), Stop> {
        let (x, y) = self.track_pen();
        let (left, top) = self.active_origin()?;
        Ok((i32::from(x - left), i32::from(y - top)))
    }

    /// `Boolean CtlHandleEvent(ControlType *controlP, EventType *pEvent)`:
    /// a `penDownEvent` on its frame or in it makes a `ctlEnterEvent`; its
    /// `ctlEnterEvent` and `ctlRepeatEvent` follow the pen; nothing else,
    /// nor another control's, is handled, nor anything of one not usable,
    /// enabled and drawn [read out: +$39234; measured: case:ctlhandle].
    pub(super) fn ctl_handle_event(&mut self) -> Answer {
        let (control, event) = (self.arg32(0)?, self.arg32(4)?);
        let kind = self.read16(event)?;
        let own = |engine: &Self| Ok::<_, Stop>(engine.read16(event + 8)? == engine.read16(control)?);
        let handled = match kind {
            PEN_DOWN_EVENT => {
                let point = (
                    i32::from(self.read16(event + 4)? as i16),
                    i32::from(self.read16(event + 6)? as i16),
                );
                Self::contains(self.control_framed(control)?, point)
                    && self.control_pen_down(control, event)?
            }
            CTL_ENTER if self.control_live(control)? && own(self)? => {
                self.control_entered(control, event)?
            }
            CTL_REPEAT if self.control_live(control)? && own(self)? => {
                self.control_repeated(event)?
            }
            _ => false,
        };
        self.cpu.registers.d[0] = u32::from(handled);
        Ok(())
    }

    /// Whether a control takes events: usable, enabled and drawn.
    fn control_live(&self, control: u32) -> Result<bool, Stop> {
        const LIVE: u16 = USABLE | ENABLED | DRAWN;
        Ok(self.control_attr(control)? & LIVE == LIVE)
    }

    /// A control's bounds and its frame's.
    fn control_framed(&self, control: u32) -> Result<[i32; 4], Stop> {
        Ok(Self::frames_rectangle(self.control_frame(control)?, self.rect_at(control + 2)?))
    }

    /// What a control takes from the pen found lifted to its event queued,
    /// its sound asked for: 14,700, and its turning back, which a push
    /// button and a check box have none of; square, as `WinInvertRectangle`
    /// inverts it, and a button's with a frame by its height and the words
    /// of 16 pixels it touches (487 taps of 90 programs, traced, half
    /// within 1,000: where in its loop the lifting falls is not followed).
    fn let_go_clocks(&self, control: u32, style: u8, [left, _, width, height]: [i32; 4]) -> Result<u64, Stop> {
        const LET_GO: f64 = 14_700.0;
        if style == PUSH_BUTTON || style == CHECKBOX {
            return Ok(LET_GO as u64);
        }
        let rows = f64::from(height);
        let framed = self.control_attr(control)? & FRAME_BITS != 0;
        Ok(if style == BUTTON && framed {
            let words = (left + width - 1).div_euclid(16) - left.div_euclid(16) + 1;
            40_870.0 + rows * (72.6 + 28.2 * f64::from(words))
        } else {
            LET_GO + 300.0 + super::frame_clocks::invert_clocks(left, f64::from(width), rows)
        } as u64)
    }

    /// The pen put down on a control: a `ctlEnterEvent` made of its event,
    /// where the control takes any.
    fn control_pen_down(&mut self, control: u32, event: u32) -> Result<bool, Stop> {
        if !self.control_live(control)? {
            return Ok(false);
        }
        let mut data = self.read16(control)?.to_be_bytes().to_vec();
        data.extend_from_slice(&control.to_be_bytes());
        self.enqueue_made_of(event, CTL_ENTER, true, &data)?;
        self.events.entered = self.events.ticks;
        Ok(true)
    }

    /// A form's control's `ctlEnterEvent`: a push button's group's others
    /// turned off first, and the one that was on turned on again where
    /// this is not [read out: +$406E6; measured: case:ctlhandle#group
    /// off].
    fn form_control_entered(&mut self, form: u32, event: u32) -> Result<bool, Stop> {
        let control = self.read32(event + 10)?;
        if !self.control_live(control)? {
            return Ok(false);
        }
        let group = self.byte(control + CONTROL_GROUP)?;
        let mut was = None;
        if group != 0 {
            for (_, other) in self.controls(form)? {
                if self.byte(other + CONTROL_GROUP)? == group
                    && self.control_attr(other)? & ON != 0
                {
                    was = Some(other);
                    self.set_control_attr(other, ON, false)?;
                    if other != control {
                        self.invert_control(other)?;
                    }
                }
            }
        }
        // The one tapped, on already, is inverted twice: as it was.
        if was == Some(control) {
            self.invert_control(control)?;
        }
        let handled = self.control_entered(control, event)?;
        if let Some(was) = was
            && self.control_attr(control)? & ON == 0
        {
            self.set_control_attr(was, ON, true)?;
            self.invert_control(was)?;
        }
        Ok(handled)
    }

    fn control_entered(&mut self, control: u32, event: u32) -> Result<bool, Stop> {
        let style = self.byte(control + CONTROL_STYLE)?;
        // A repeating button: a repeat queued at once, timed ahead of when
        // its enter event was made, on the pen going down, not of now: the
        // program's time between the two does not count [measured:
        // case:tapsrepeat#repeat, its first repeat 21 ticks after the enter
        // event is dispatched where the probe's own recording crossed a
        // tick, and 22 where it did not]. The pen lifted already, on it,
        // nothing [measured: case:ctlhandle#late].
        let framed = self.control_framed(control)?;
        let id = self.read16(control)?;
        let mut data = id.to_be_bytes().to_vec();
        data.extend_from_slice(&control.to_be_bytes());
        if style == REPEATING_BUTTON {
            self.read_pen_requests();
            let (point, down) = self.pen_followed()?;
            if down && Self::contains(framed, point) {
                self.show_pressed(control, true)?;
                data.extend_from_slice(&(self.events.entered + REPEAT_FIRST).to_be_bytes());
                self.enqueue_made_of(event, CTL_REPEAT, true, &data)?;
                return Ok(true);
            }
        }
        // Shown pressed while the pen is on it, the frame with it, and
        // as it was while it is off [read out: Palm III ROM 3.0 +$39278;
        // measured: case:ctldrag; its frame: case:ctlhandle#edge frame,
        // #edge past].
        self.show_pressed(control, true)?;
        self.looked_late()?;
        let mut on = true;
        let point = loop {
            // Found lifted, it is let go of as the tick begins, before a
            // picture asked for within it.
            let (point, down) = self.pen_followed()?;
            self.pictures_taken(Some(if down { self.events.ticks } else { self.events.ticks.saturating_sub(1) }))?;
            let within = Self::contains(framed, point);
            if within != on {
                self.show_pressed(control, within)?;
                on = within;
            }
            if !down {
                break point;
            }
            // Come back on a repeating button, a repeat at once, timed as
            // the first is.
            if on && style == REPEATING_BUTTON {
                let due = self.events.ticks + REPEAT_FIRST - 1;
                data.extend_from_slice(&due.to_be_bytes());
                self.enqueue_made_of(event, CTL_REPEAT, true, &data)?;
                return Ok(true);
            }
            self.woken_at(self.events.ticks + 1);
        };
        self.track_pen();
        self.cpu.cycles += self.let_go_clocks(control, style, framed)?;
        if !on {
            self.enqueue_lifted(event, CTL_EXIT, &data, point)?;
            return Ok(false);
        }
        // A push button and a check box are left as they show, turned over
        // [measured: case:mail#full; its trace: `CtlSetValue` of the other
        // and `CtlHandleEvent` each invert; case:ctlhandle#lone again].
        if style == PUSH_BUTTON || style == CHECKBOX {
            let attr = self.control_attr(control)?;
            self.set_control_attr(control, ON, attr & ON == 0)?;
        } else {
            self.show_pressed(control, false)?;
        }
        if style == REPEATING_BUTTON {
            return Ok(false);
        }
        let on = self.control_attr(control)? & ON != 0;
        data.extend_from_slice(&[u8::from(on), 0]);
        self.enqueue_lifted(event, CTL_SELECT, &data, point)?;
        Ok(true)
    }

    /// A control shown pressed, or let go of: a check box's box as it is
    /// not, or as it is; any other inverted.
    fn show_pressed(&mut self, control: u32, pressed: bool) -> Answer {
        if self.byte(control + CONTROL_STYLE)? == CHECKBOX {
            let on = self.control_attr(control)? & ON != 0;
            let bounds = self.rect_at(control + 2)?;
            return self.draw_mark(bounds, on != pressed);
        }
        self.show_control_value(control)
    }

    /// A repeating button's repeat, it shown pressed: the pen followed to
    /// its time and nine ticks after, and another repeat queued, timed
    /// then. The pen off it, it is let go of, and come back, pressed, the
    /// nine ticks from then. Lifted on it, nothing, and not handled; off
    /// it, its exit [read out: Palm III ROM 3.0 +$39302 to +$394AE;
    /// measured: case:tapsrepeat#repeat, #long, #short, case:ctldrag].
    fn control_repeated(&mut self, event: u32) -> Result<bool, Stop> {
        let control = self.read32(event + 10)?;
        // Disabled or hidden by what it did, nothing: how it shows is left
        // [read out: Palm III ROM 3.0 +$39248; measured:
        // case:addrlabeltop#paged, the arrow at the last page].
        if !self.control_live(control)? {
            return Ok(false);
        }
        let mut due = self.read32(event + 14)? + REPEAT_NEXT;
        let framed = self.control_framed(control)?;
        let mut data = self.read16(control)?.to_be_bytes().to_vec();
        data.extend_from_slice(&control.to_be_bytes());
        self.read_pen_requests();
        // Of a tap, five ticks less.
        let short = if self.drag_timed().is_empty() { PEN_SHORT } else { 0 };
        let mut on = true;
        loop {
            self.pictures_taken(Some(self.events.ticks))?;
            let (point, down) = self.pen_followed()?;
            let within = Self::contains(framed, point);
            if within != on {
                self.show_pressed(control, within)?;
                on = within;
                due = self.events.ticks + REPEAT_NEXT;
            }
            if !down || on && short != 0 && self.pen_up_by(due + short) {
                if let Some(until) = self.pen_until() {
                    self.pictures_taken(Some(until.saturating_sub(1)))?;
                }
                self.track_pen();
                if on {
                    self.show_pressed(control, false)?;
                } else {
                    self.enqueue_lifted(event, CTL_EXIT, &data, point)?;
                }
                return Ok(false);
            }
            if on && self.events.ticks >= due {
                data.extend_from_slice(&self.events.ticks.to_be_bytes());
                self.enqueue_made_of(event, CTL_REPEAT, true, &data)?;
                return Ok(true);
            }
            self.events.ticks += 1;
        }
    }

    /// A repeating button of a dialog the pen went down on, followed till
    /// it is lifted: inverted while the pen is on it; a repeat at once,
    /// the next thirty ticks after, then each nine; none while the pen is
    /// off it, and nine ticks after it comes back, the next. `act` is
    /// called for each, till it leaves the button disabled [read out:
    /// +$392E0 to +$394BE; measured: case:yeardragoff,
    /// case:graffitihelphold].
    pub(super) fn repeat_held(
        &mut self,
        form: u32,
        control: u32,
        acted: Acted,
        mut act: impl FnMut(&mut Self) -> Answer,
    ) -> Answer {
        let samples = self.drag_timed();
        let Some(lifted) = self.pen_until() else {
            return act(self);
        };
        let lifted = if samples.is_empty() { lifted.saturating_sub(PEN_SHORT) } else { lifted };
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        let bounds = self.rect_at(control + 2)?;
        self.invert_control(control)?;
        if acted == Acted::AsItComes {
            act(self)?;
        }
        let (mut on, mut live) = (true, self.control_attr(control)? & ENABLED != 0);
        let mut next = self.events.ticks.min(lifted) + REPEAT_FIRST + REPEAT_NEXT - 1;
        for tick in self.events.ticks + 1..lifted {
            if !live {
                break;
            }
            let at = samples.iter().rev().find(|&&(from, _)| from <= tick);
            let within = at.is_none_or(|&(_, (x, y))| Self::contains(bounds, (x - left, y - top)));
            if within != on {
                self.held_to(tick)?;
                self.invert_control(control)?;
                on = within;
                next = tick + REPEAT_NEXT;
            }
            if on && tick >= next {
                self.held_to(tick)?;
                next = tick + REPEAT_NEXT;
                act(self)?;
                live = self.control_attr(control)? & ENABLED != 0;
            }
        }
        if let Some(until) = self.pen_until() {
            self.pictures_taken(Some(until.saturating_sub(1)))?;
        }
        self.track_pen();
        if live && on {
            self.invert_control(control)?;
        }
        if live && acted == Acted::AfterTheWait {
            act(self)?;
        }
        Ok(())
    }

    /// The pen put down in a dialog, followed till it is lifted: what of
    /// it is under the pen, by `under`, shown by `show`, which shows it
    /// again as it was, in place of what was at first; the pictures taken
    /// meanwhile; and at the end all as it was at first, for the dialog to
    /// do what the lift does. Where it was lifted, on the display
    /// [measured: case:corpus/helddate, case:corpus/helddate2].
    pub(super) fn held_over(
        &mut self,
        form: u32,
        point: (i32, i32),
        first: Option<i32>,
        under: impl Fn((i32, i32)) -> Option<i32>,
        mut show: impl FnMut(&mut Self, i32) -> Answer,
    ) -> Result<(i16, i16), Stop> {
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        let was = std::mem::replace(&mut self.draw, form);
        let mut samples = vec![(self.events.ticks, point)];
        samples.extend(self.drag_timed().into_iter().map(|(tick, (x, y))| (tick, (x - left, y - top))));
        let mut change = |engine: &mut Self, from: Option<i32>, to: Option<i32>| {
            for what in [from, to].into_iter().flatten().filter(|_| from != to) {
                show(engine, what)?;
            }
            Ok(())
        };
        let mut shown = first;
        for (tick, point) in samples {
            let to = under(point);
            if to != shown {
                self.held_to(tick)?;
                change(self, shown, to)?;
                shown = to;
            }
        }
        if let Some(until) = self.pen_until() {
            self.pictures_taken(Some(until.saturating_sub(1)))?;
        }
        let lifted = self.track_pen();
        change(self, shown, first)?;
        self.draw = was;
        Ok(lifted)
    }

    /// The pen put down in a dialog followed till it is lifted, the
    /// control it went down on shown pressed while it is on it, and a push
    /// button's group's others off, as `control_entered` has them
    /// [measured: case:corpus/heldlauncher, the Low Batteries alert's OK].
    pub(super) fn dialog_held(&mut self, form: u32, point: (i32, i32)) -> Result<(i16, i16), Stop> {
        let mut held = None;
        for (_, at) in self.controls(form)? {
            if self.control_live(at)? && Self::contains(self.rect_at(at + 2)?, point) {
                held = Some(at);
                break;
            }
        }
        let Some(control) = held else {
            return self.held_over(form, point, None, |_| None, |_, _| Ok(()));
        };
        let framed = self.control_framed(control)?;
        let group = self.byte(control + CONTROL_GROUP)?;
        let mut others = Vec::new();
        for (_, other) in self.controls(form)? {
            if group != 0 && self.byte(other + CONTROL_GROUP)? == group && self.control_attr(other)? & ON != 0 {
                others.push(other);
            }
        }
        let was = std::mem::replace(&mut self.draw, form);
        for &other in &others {
            self.show_control_value(other)?;
        }
        let mut pressed = false;
        let lifted = self.held_over(
            form,
            point,
            None,
            |point| Self::contains(framed, point).then_some(0),
            |engine, _| {
                pressed = !pressed;
                engine.show_pressed(control, pressed)
            },
        )?;
        for other in others {
            self.show_control_value(other)?;
        }
        self.draw = was;
        Ok(lifted)
    }

    /// The pen held on to a tick, the pictures asked for before it taken.
    pub(super) fn held_to(&mut self, tick: u32) -> Answer {
        self.pictures_taken(Some(tick.saturating_sub(1)))?;
        if tick > self.events.ticks {
            self.woken_at(tick);
        }
        Ok(())
    }

    /// `Boolean LstHandleEvent(ListType *listP, const EventType *eventP)`:
    /// a `penDownEvent` in it makes a `lstEnterEvent`, and any list's
    /// `lstEnterEvent` follows the pen in this one, which the event it
    /// queues names [read out: Palm III ROM 3.0 +$41FD4, +$4238E]; nothing
    /// else is handled, nor anything of one not usable and drawn [read
    /// out: +$41F46; measured: case:ctlhandle#direct list].
    pub(super) fn lst_handle_event(&mut self) -> Answer {
        let (list, event) = (self.arg32(0)?, self.arg32(4)?);
        let handled = match self.read16(event)? {
            PEN_DOWN_EVENT => {
                let point = (
                    i32::from(self.read16(event + 4)? as i16),
                    i32::from(self.read16(event + 6)? as i16),
                );
                Self::contains(self.rect_at(list + 2)?, point)
                    && self.list_pen_down(list, event)?
            }
            LST_ENTER if self.list_live(list)? => {
                self.list_entered(list, event)?
            }
            _ => false,
        };
        self.cpu.registers.d[0] = u32::from(handled);
        Ok(())
    }

    fn list_live(&self, list: u32) -> Result<bool, Stop> {
        const LIVE: u16 = USABLE | LIST_DRAWN;
        Ok(self.read16(list + 10)? & LIVE == LIVE)
    }

    fn list_pen_down(&mut self, list: u32, event: u32) -> Result<bool, Stop> {
        if !self.list_live(list)? {
            return Ok(false);
        }
        let mut data = self.read16(list)?.to_be_bytes().to_vec();
        data.extend_from_slice(&list.to_be_bytes());
        self.enqueue_made_of(event, LST_ENTER, true, &data)?;
        Ok(true)
    }

    /// A list's `lstEnterEvent`: on an arrow's square, that followed; else
    /// the pen followed till it is lifted, the row under it inverted in
    /// place of the selection. Lifted on a row, that selected and
    /// `lstSelectEvent` queued; off them, the selection shown again and
    /// `lstExitEvent`. Held above or below the list, it scrolls an item at
    /// a time, 21 ticks after the pen was on a row and three sooner each
    /// time [read out: Palm III ROM 3.0 +$41FD4; measured:
    /// case:listarrowtap].
    fn list_entered(&mut self, list: u32, event: u32) -> Result<bool, Stop> {
        let mut data = self.read16(list)?.to_be_bytes().to_vec();
        data.extend_from_slice(&list.to_be_bytes());
        let put = (
            i32::from(self.read16(event + 4)? as i16),
            i32::from(self.read16(event + 6)? as i16),
        );
        match self.list_followed(list, put)? {
            Followed::Arrow => {}
            Followed::Chosen(item, point) => {
                data.extend_from_slice(&item.to_be_bytes());
                self.enqueue_lifted(event, LST_SELECT, &data, point)?;
            }
            Followed::Left(point) => self.enqueue_lifted(event, LST_EXIT, &data, point)?,
        }
        Ok(true)
    }

    /// The pen put down on a list followed till it is lifted, as
    /// `list_entered` says.
    fn list_followed(&mut self, list: u32, put: (i32, i32)) -> Result<Followed, Stop> {
        const REPEAT: u32 = 21;
        const SOONER: u32 = 3;
        if self.list_arrow_followed(list, put)? {
            return Ok(Followed::Arrow);
        }
        let (line, rows) = self.list_rows(list)?;
        let [left, top, width, height] = self.rect_at(list + 2)?;
        let first = self.read16(list + 20)?;
        let mut row = self.read16(list + 18)?.wrapping_sub(first);
        // Whether that row is inverted, and whether the selection is.
        let (mut shown, mut selected) = (false, true);
        let mut delay = REPEAT;
        let mut since = self.events.ticks;
        loop {
            self.pictures_taken(Some(self.events.ticks))?;
            let (point, down) = self.pen_followed()?;
            let (x, y) = point;
            if Self::contains([left, top, width, height.min(line * i32::from(rows))], point) {
                let under = ((y - top) / line) as u16;
                if under != row {
                    if shown {
                        self.invert_shown_row(list, row)?;
                    }
                    if selected {
                        self.invert_list_row(list, self.read16(list + 18)?)?;
                        selected = false;
                    }
                    self.invert_shown_row(list, under)?;
                    (row, shown) = (under, true);
                }
                if !down {
                    let item = self.read16(list + 20)? + under;
                    self.write16(list + 18, item)?;
                    self.track_pen();
                    return Ok(Followed::Chosen(item, point));
                }
                (delay, since) = (REPEAT, self.events.ticks);
            } else {
                let above = y < top;
                let by = x > left && x <= left + width && (above || y >= top + height);
                let end = if above { 0 } else { rows.saturating_sub(1) };
                let waited = self.events.ticks - since;
                // Not scrolled yet, the end's row inverted, if there are
                // items past it.
                let first = self.read16(list + 20)?;
                let more = if above { first != 0 } else { first + rows != self.read16(list + 16)? };
                let mut kept = by && more;
                if by && waited != 0 && waited > delay {
                    if shown {
                        self.invert_shown_row(list, row)?;
                        shown = false;
                    }
                    kept = self.scroll_list(list, above, 1)?;
                    if kept {
                        self.invert_shown_row(list, end)?;
                        (row, shown) = (end, true);
                        delay = delay.saturating_sub(SOONER);
                        // What scrolling an item takes: some 131,000 of a
                        // list of 60 by 44, some 172,000 of one of 147 by
                        // 99, the digitizer's reads apart, traced
                        // (case:popupdrag, case:memocatdrag); between, a
                        // line fitted.
                        self.cpu.cycles += 121_000 + 26 * ((width / 8 + 1) * height) as u64;
                        self.spent();
                        since = self.events.ticks;
                    }
                } else if kept && row != end {
                    if shown {
                        self.invert_shown_row(list, row)?;
                    }
                    self.invert_shown_row(list, end)?;
                    (row, shown) = (end, true);
                }
                if shown && !(kept && down) {
                    self.invert_shown_row(list, row)?;
                    shown = false;
                }
                if !kept {
                    row = u16::MAX;
                }
                if !down {
                    if !selected {
                        self.invert_list_row(list, self.read16(list + 18)?)?;
                    }
                    self.track_pen();
                    return Ok(Followed::Left(point));
                }
            }
            self.events.ticks += 1;
        }
    }

    /// What follows the pen looking for it the first time, where it is
    /// lifted already, the program come late to it: `EvtGetPen` waits for
    /// the tick's end with nothing queued [read out: Palm III ROM 3.0
    /// +$17510; measured: case:corpus/roadkeys2#p2, its trace].
    pub(super) fn looked_late(&mut self) -> Answer {
        if !self.pen_followed()?.1 {
            self.cpu.cycles += self.pen_cost() as u64;
            self.spent();
        }
        Ok(())
    }

    /// Where the pen is now, in the active window, and whether it is down.
    pub(super) fn pen_followed(&mut self) -> Result<((i32, i32), bool), Stop> {
        self.read_pen_requests();
        let ((x, y), down) = match self.tap_since() {
            Some((point, until)) if !self.pen_down_now() => (point, self.events.ticks < until),
            _ => (self.pen_point(), self.pen_down_now()),
        };
        let (left, top) = self.active_origin()?;
        Ok(((i32::from(x - left), i32::from(y - top)), down))
    }

    /// A shown list's row inverted, counted from its top.
    fn invert_shown_row(&mut self, list: u32, row: u16) -> Answer {
        if row == u16::MAX {
            return Ok(());
        }
        self.invert_list_row(list, self.read16(list + 20)? + row)
    }

    /// The pen put down on an arrow's square of nine, at the right of a
    /// list with more items than it shows: whether it was. At that end of
    /// the list, no more; else followed till it is lifted, and lifted on
    /// the square, the list scrolled a row less than it shows [read out:
    /// Palm III ROM 3.0 +$41D12; measured: case:listarrowtap#arrows].
    fn list_arrow_followed(&mut self, list: u32, (x, y): (i32, i32)) -> Result<bool, Stop> {
        const SIDE: i32 = 9;
        let [left, top, width, height] = self.rect_at(list + 2)?;
        let (_, rows) = self.list_rows(list)?;
        let items = self.read16(list + 16)?;
        let y = y - top;
        let up = y < SIDE;
        if x <= left + width - SIDE || rows >= items || !up && y <= height - SIDE {
            return Ok(false);
        }
        let first = self.read16(list + 20)?;
        if if up { first == 0 } else { first + rows == items } {
            return Ok(true);
        }
        let square = [left + width - SIDE, if up { top } else { top + height - SIDE }, SIDE, SIDE];
        // The square inverted while the pen is on it, and the list scrolled
        // once it is lifted there [measured: case:corpus/heldexpense].
        self.rectangle_in_draw(square, 0, Mode::Invert)?;
        self.looked_late()?;
        let mut on = true;
        let point = loop {
            self.pictures_taken(Some(self.events.ticks))?;
            let (point, down) = self.pen_followed()?;
            let within = Self::contains(square, point);
            if within != on {
                self.rectangle_in_draw(square, 0, Mode::Invert)?;
                on = within;
            }
            if !down {
                break point;
            }
            self.events.ticks += 1;
        };
        self.track_pen();
        if on {
            self.rectangle_in_draw(square, 0, Mode::Invert)?;
        }
        if Self::contains(square, point) {
            self.scroll_list(list, up, rows.saturating_sub(1))?;
        }
        Ok(true)
    }

    /// A popup trigger's `ctlSelectEvent`: its list popped up, and, an item
    /// chosen, a `popSelectEvent` queued; said not handled all the same
    /// [measured: case:popups#pick, case:popups#away; read out: Palm III
    /// ROM 3.0 +$3E11E].
    fn control_selected(&mut self, form: u32, event: u32) -> Result<bool, Stop> {
        let control = self.read32(event + 10)?;
        if self.byte(control + CONTROL_STYLE)? != POPUP_TRIGGER {
            return Ok(false);
        }
        let id = self.read16(control)?;
        let Some((list_id, list)) = self.trigger_list(form, control)? else {
            return Ok(false);
        };
        let prior = self.read16(list + 18)?;
        let Some(item) = self.popup_list(list)? else {
            return Ok(false);
        };
        let mut popped = [0; super::events::EVENT];
        popped[..2].copy_from_slice(&POP_SELECT.to_be_bytes());
        popped[8..10].copy_from_slice(&id.to_be_bytes());
        popped[10..14].copy_from_slice(&control.to_be_bytes());
        popped[14..16].copy_from_slice(&list_id.to_be_bytes());
        popped[16..20].copy_from_slice(&list.to_be_bytes());
        popped[20..22].copy_from_slice(&item.to_be_bytes());
        popped[22..24].copy_from_slice(&prior.to_be_bytes());
        self.enqueue(popped)?;
        Ok(false)
    }

    /// A popup trigger's list, by its id and where it is, as the form's
    /// popup object pairs them.
    fn trigger_list(&mut self, form: u32, control: u32) -> Result<Option<(u16, u32)>, Stop> {
        let id = self.read16(control)?;
        let mut list_id = None;
        for index in 0..self.object_count(form)? {
            if let (POPUP, at) = self.object(form, index)?
                && self.read16(at)? == id
            {
                list_id = Some(self.read16(at + 2)?);
            }
        }
        let Some(list_id) = list_id else {
            return Ok(None);
        };
        let (_, list) = self.object(form, self.object_index(form, list_id)?)?;
        Ok(Some((list_id, list)))
    }

    /// A list popped up and waiting inside the call for the pen
    /// [measured: case:popups]: the bits behind it saved, it in a window of
    /// its own with a popup frame, its items from its top, the current
    /// one's row inverted, all about it a pixel wide erased; the window active and drawn in, with no window
    /// events, those the reference's own loop takes. The pen chooses the
    /// item it is lifted on; away from the list, none. The list goes, the
    /// bits back, and the window before active again: the window events
    /// say the pen's point in the list's window.
    ///
    /// Its bounds are the active window's: in the Date Book's Preferences,
    /// a dialog at (2, 2), the list is two right and two down of its
    /// bounds, and raised so that it, its frame and its shadow stay on the
    /// screen [measured: case:dateprefs#sound]; moved left so, likewise
    /// [measured: case:prefgeneral#panels, the list of panels].
    /// The insertion point taken away while the list is up, and put back
    /// as it was after [read out: +$423EA, +$426D0, `LstPopupList`].
    pub(super) fn popup_list(&mut self, list: u32) -> Result<Option<u16>, Stop> {
        self.wakeup_taken();
        let insertion = self.inspt.enabled;
        self.insertion_enable(false)?;
        self.queued_events_taken();
        let below = std::mem::replace(&mut self.forms.list_up, true);
        let chosen = self.popup_list_shown(list);
        self.forms.list_up = below;
        let chosen = chosen?;
        self.insertion_enable(insertion)?;
        Ok(chosen)
    }

    fn popup_list_shown(&mut self, list: u32) -> Result<Option<u16>, Stop> {
        let [left, top, width, height] = self.rect_at(list + 2)?;
        let (x, y) = self.active_origin()?;
        let (left, top) = (left + i32::from(x), top + i32::from(y));
        // A pixel in from the left and the top at least [read out:
        // +$4244C, +$4248E].
        let top = top.min(super::window::SCREEN - height - 2).max(1);
        // One moved left is two in at least [read out: Palm III ROM 3.0
        // +$42476; measured: case:popupodd#160 wide].
        let room = super::window::SCREEN - width - 2;
        let left = if left > room { room.max(2) } else { left.max(1) };
        let bounds = [left, top, width, height];
        let [fl, ft, fw, fh] = Self::frames_rectangle(POPUP_FRAME, bounds);
        // A pixel more erased about the frame and its shadow
        // [measured: case:popups#popped, a label under the list's left].
        let framed = [fl - 1, ft - 1, fw + 2, fh + 2];
        // What the display's clip leaves of it [read out: Palm III ROM 3.0
        // +$424D8], put back at the corner it leaves then [read out:
        // +$42684].
        let cut = self.cut_to_display(framed)?;
        let saved = if cut[2] == 0 || cut[3] == 0 { 0 } else { self.save_bits(cut)? };
        let window = self.new_window(bounds, POPUP_FRAME)?;
        // One with nothing to draw is framed over what was there [measured:
        // case:popupodd#no texts].
        let undrawn = self.list_undrawn(list)?;
        if !undrawn {
            self.erase_on_display(framed)?;
        }
        self.draw_frame_of(window)?;
        let was_draw = self.draw;
        self.draw = window;
        // It at its window's corner while it is up [read out: Palm III ROM
        // 3.0 +$424FC].
        let placed = (self.read16(list + 2)?, self.read16(list + 4)?);
        self.write16(list + 2, 0)?;
        self.write16(list + 4, 0)?;
        let first = self.read16(list + 20)?;
        if !undrawn {
            self.draw_list_items(list)?;
        }
        // A form whose enter is still to come is not the active one yet
        // [measured: case:alarmlist, case:alarmlist2#not entered].
        let was_active = if self.window_entered(self.events.active) { self.events.active } else { 0 };
        self.events_taken_by_dialog();
        self.events.active = window;
        let kept = (self.read16(list + 18)?, first);
        let mut typed = Vec::new();
        let chosen = loop {
            // The program asked to stop, nothing is chosen [measured:
            // case:stopcalls].
            if self.stop_queued() {
                break None;
            }
            // What is queued before what the pen does.
            if let Some(key) = self.dequeue_key() {
                match self.popup_key(list, key, &mut typed, [width, height])? {
                    PopupKey::Waits => continue,
                    PopupKey::Chooses(item) => break Some(item),
                    PopupKey::Closes => break None,
                }
            }
            if self.key_come_first()? || self.keys_typed()? {
                continue;
            }
            self.pictures_later()?;
            // The pen in the writing area, Graffiti: a letter left to the
            // list, dropped where it looks none up [measured:
            // case:popupwrite#written]; "abc" or "123" closes it, nothing
            // chosen, no keyboard opened [measured: case:popupwrite#abc,
            // #numbers], and so the stroke for the field before [measured:
            // case:popupprevious].
            if self.writing_later(true)? {
                continue;
            }
            // A button of the silkscreen closes it, nothing chosen. Find
            // opens nothing, the list's window being modal, nor does Menu
            // [measured: case:popupsilk]; Calculator and Applications go
            // on, to stop the program [measured: case:popupsilk,
            // case:popupapps].
            if let Some((key, point)) = self.silkscreen_later()? {
                match self.popup_typed_meanwhile(list, &mut typed, [width, height], point)? {
                    PopupKey::Waits => {}
                    PopupKey::Chooses(item) => break Some(item),
                    PopupKey::Closes => break None,
                }
                if !matches!(key, FIND_KEY | 0x0105) {
                    self.enqueue_key([key, 0, 0x0008]);
                }
                break None;
            }
            // A scroll button pages it as it goes down, and again as it is
            // let go [measured: case:corpus/pimckeys2, its trace].
            let Some(key) = self.button_key_next() else {
                let (x, y) = self.tap_later()?;
                let point = (i32::from(x) - left, i32::from(y) - top);
                self.set_last_point((point.0 as i16, point.1 as i16));
                // Off it, it closes as the pen goes down.
                if !Self::contains([0, 0, width, height], point) {
                    break None;
                }
                // The pen followed as in a form's list, an arrow leaving
                // it up [read out: Palm III ROM 3.0 +$4254A; measured:
                // case:popupdrag].
                let (item, (x, y)) = match self.list_followed(list, point)? {
                    Followed::Arrow => {
                        self.take_pen_up();
                        continue;
                    }
                    Followed::Chosen(item, point) => (Some(item), point),
                    Followed::Left(point) => (None, point),
                };
                self.set_last_point((x as i16, y as i16));
                break item;
            };
            // Date Book's hard button closes it, nothing chosen, and
            // goes on as a key, to launch Date Book [measured:
            // case:memocatbutton, Memo Pad stopped].
            if key == super::events::HARD_KEYS && self.button_ends(key)? {
                break None;
            }
            self.enqueue_key([key, 0, 0x0008]);
        };
        self.write16(list + 2, placed.0)?;
        self.write16(list + 4, placed.1)?;
        self.forget_window(window)?;
        if saved != 0 {
            let cut = self.cut_to_display(framed)?;
            self.restore_bits(saved, (cut[0], cut[1]))?;
        }
        self.draw = was_draw;
        self.activation_over_left(window);
        self.set_active_window(was_active);
        // Nothing chosen, its selection and its top as they were, whatever
        // was looked up or paged to [read out: Palm III ROM 3.0 +$426AE;
        // measured: case:popupkeys].
        if let Some(item) = chosen {
            self.write16(list + 18, item)?;
        } else {
            self.write16(list + 18, kept.0)?;
            self.write16(list + 20, kept.1)?;
        }
        Ok(chosen)
    }

    /// What was typed before a silkscreen button was lifted, over a popup
    /// list: a letter that finds its item chooses it, the button then not
    /// the list's and its lifting left to the program [measured:
    /// case:popuptyped].
    fn popup_typed_meanwhile(
        &mut self,
        list: u32,
        typed: &mut Vec<u8>,
        size: [i32; 2],
        point: (i16, i16),
    ) -> Result<PopupKey, Stop> {
        while let Some(key) = self.dequeue_key() {
            let does = self.popup_key(list, key, typed, size)?;
            if !matches!(does, PopupKey::Waits) {
                self.pen_up_left(point);
                return Ok(does);
            }
        }
        Ok(PopupKey::Waits)
    }

    /// A key while a popup list waits. The scroll buttons' page it, a line
    /// less than it shows, to its end or its top [measured:
    /// case:memocatfull#paged, case:memocatpage2#up]; 0x101 does nothing;
    /// any other command closes it. A letter looks an item up
    /// (`popup_typed`) [read out: Palm III ROM 3.0 +$42582; measured:
    /// case:popupkeys].
    fn popup_key(
        &mut self,
        list: u32,
        [key, _, modifiers]: [u16; 3],
        typed: &mut Vec<u8>,
        size: [i32; 2],
    ) -> Result<PopupKey, Stop> {
        // The key's event has the pen's point, in the list's window
        // [measured: case:buttonover#list].
        self.pen_here()?;
        if modifiers & 0x0008 == 0 {
            return self.popup_typed(list, key as u8, typed, size);
        }
        // By `LstScrollList`, the rows that stay moved and not drawn again:
        // one an arrow was over is still without what it hid [read out:
        // Palm III ROM 3.0 +$425D0, +$42614; measured:
        // case:corpus/mcslkeys2].
        let page = self.list_rows(list)?.1.saturating_sub(1);
        match key {
            PAGE_UP_KEY => self.scroll_list(list, true, page)?,
            PAGE_DOWN_KEY => self.scroll_list(list, false, page)?,
            0x0101 => false,
            // An alarm's and the low battery's shown first, over it
            // [measured: case:corpus/allist].
            _ => {
                self.waking_key_shown([key, 0, modifiers])?;
                return Ok(PopupKey::Closes);
            }
        };
        Ok(PopupKey::Waits)
    }

    fn popup_drawn_again(&mut self, list: u32, size: [i32; 2]) -> Answer {
        self.rectangle_in_draw([0, 0, size[0], size[1]], 0, Mode::Erase)?;
        self.draw_list_items(list)
    }

    /// A character typed over a popup list of the kind looked up by its
    /// items' first letters, five at most: the first item they begin
    /// selected and shown, and chosen where no other begins so; none, the
    /// character dropped, the error sound not made here. A backspace takes the last
    /// back, with none left nothing selected; a linefeed chooses what is
    /// selected. Over another list, nothing [read out: Palm III ROM 3.0
    /// +$411C6; measured: case:popupkeys#search, #plain].
    fn popup_typed(&mut self, list: u32, key: u8, typed: &mut Vec<u8>, size: [i32; 2]) -> Result<PopupKey, Stop> {
        const BACKSPACE: u8 = 8;
        const LINEFEED: u8 = 10;
        if self.read16(list + 10)? & SEARCHED == 0 || !super::chars::typed_in_a_list(key) {
            return Ok(PopupKey::Waits);
        }
        let selected = self.read16(list + 18)?;
        match key {
            LINEFEED if selected == NO_ID => return Ok(PopupKey::Waits),
            LINEFEED => return Ok(PopupKey::Chooses(selected)),
            BACKSPACE => {
                typed.pop();
            }
            _ if typed.len() >= 5 => return Ok(PopupKey::Waits),
            _ => typed.push(key),
        }
        let (item, alone) = match self.item_beginning(list, typed)? {
            Some(found) => found,
            None if key == BACKSPACE && typed.is_empty() => (NO_ID, false),
            // After a backspace, what is selected is not told: the device
            // reads a word it never wrote.
            None if key == BACKSPACE => return fault("a popup list's letters taken back to none that begin an item"),
            None => {
                typed.pop();
                return Ok(PopupKey::Waits);
            }
        };
        if item != selected {
            self.write16(list + 18, item)?;
            let first = self.read16(list + 20)?;
            let shown = self.list_rows(list)?.1;
            if item == NO_ID {
                self.write16(list + 20, 0)?;
            } else if item < first || item >= first + shown {
                let end = self.read16(list + 16)? - shown;
                self.write16(list + 20, item.min(end))?;
            }
            self.popup_drawn_again(list, size)?;
        }
        Ok(if alone { PopupKey::Chooses(item) } else { PopupKey::Waits })
    }

    /// The first of a list's items, in order, that some letters begin,
    /// and whether it is the only one, looked for by halves as the device
    /// looks, their case nothing [read out: Palm III ROM 3.0 +$4108C].
    fn item_beginning(&self, list: u32, letters: &[u8]) -> Result<Option<(u16, bool)>, Stop> {
        if letters.is_empty() {
            return Ok(None);
        }
        let items = self.read16(list + 16)?;
        let texts = self.read32(list + 12)?;
        let order = |item: u16| -> Result<std::cmp::Ordering, Stop> {
            let text = self.string(self.read32(texts + u32::from(item) * 4)?)?;
            let value = |byte: u8| crate::collation::CASELESS[usize::from(byte)];
            Ok(letters
                .iter()
                .enumerate()
                .map(|(at, &letter)| value(letter).cmp(&value(text.get(at).copied().unwrap_or(0))))
                .find(|order| order.is_ne())
                .unwrap_or(std::cmp::Ordering::Equal))
        };
        let (mut from, mut left) = (0, items);
        while left > 0 {
            let half = left / 2;
            let mut item = from + half;
            match order(item)? {
                std::cmp::Ordering::Less => left = half,
                std::cmp::Ordering::Greater => {
                    from = item + 1;
                    left -= half + 1;
                }
                std::cmp::Ordering::Equal => {
                    let mut alone = true;
                    while item > 0 && order(item - 1)?.is_eq() {
                        item -= 1;
                        alone = false;
                    }
                    if alone && item + 1 < items && order(item + 1)?.is_eq() {
                        alone = false;
                    }
                    return Ok(Some((item, alone)));
                }
            }
        }
        Ok(None)
    }

    /// `void ListDrawDataFuncType(Int16 itemNum, RectangleType *bounds,
    /// Char **itemsText)`, the program's, called for an item: its bounds
    /// below the stack, the list's font the one set [read out: Palm III
    /// ROM 3.0 +$41764; measured: case:corpus/biotablekeys].
    fn draw_item_by_function(
        &mut self,
        function: u32,
        font: u8,
        item: u16,
        bounds: [i32; 4],
        table: u32,
    ) -> Answer {
        let sp = self.cpu.registers.sp();
        let rectangle = sp - 8;
        self.write_rectangle(rectangle, bounds)?;
        self.cpu.registers.set_sp(rectangle);
        let mut arguments = item.to_be_bytes().to_vec();
        arguments.extend_from_slice(&rectangle.to_be_bytes());
        arguments.extend_from_slice(&table.to_be_bytes());
        let before = std::mem::replace(&mut self.font, font);
        self.call_now(function, &arguments)?;
        self.font = before;
        self.cpu.registers.set_sp(sp);
        Ok(())
    }

    /// The System's form for editing categories, and its form for a
    /// category's name.
    const EDIT_CATEGORIES_FORM: u16 = 10000;
    const CATEGORY_NAME_FORM: u16 = 11100;

    /// A form's buttons' ids, from the left.
    fn buttons_from_left(&self, form: u32) -> Result<Vec<u16>, Stop> {
        let mut found = Vec::new();
        for (_, at) in self.controls(form)? {
            if self.byte(at + CONTROL_STYLE)? == BUTTON {
                found.push((self.rect_at(at + 2)?[0], self.read16(at)?));
            }
        }
        found.sort_unstable();
        Ok(found.into_iter().map(|(_, id)| id).collect())
    }

    /// The editable categories' names, sorted as `CategoryCreateList`
    /// sorts them, and their indexes.
    fn sorted_editable(names: &[Vec<u8>], uneditable: usize) -> Vec<(Vec<u8>, u16)> {
        let value = |text: &[u8]| -> Vec<u8> {
            text.iter()
                .map(|byte| crate::collation::VALUE[usize::from(*byte)])
                .collect()
        };
        let mut editable: Vec<(Vec<u8>, u16)> = (uneditable..names.len())
            .filter(|&index| !names[index].is_empty())
            .map(|index| (names[index].clone(), index as u16))
            .collect();
        editable.sort_by_key(|(name, _)| value(name));
        editable
    }

    /// A list given names as its items, in a chunk of their own, and
    /// drawn where it shows; the chunk.
    fn set_list_names(&mut self, list: u32, names: &[Vec<u8>]) -> Result<u32, Stop> {
        let count = names.len() as u32;
        let size = (count * 4 + names.iter().map(|name| name.len() as u32 + 1).sum::<u32>()).max(1);
        let Some(chunk) = self.new_chunk(super::memory::DYNAMIC, size, None) else {
            return fault("no room for a list's names");
        };
        let mut text_at = chunk + count * 4;
        for (index, name) in names.iter().enumerate() {
            self.write32(chunk + index as u32 * 4, text_at)?;
            self.write(text_at, name)?;
            self.write(text_at + name.len() as u32, &[0])?;
            text_at += name.len() as u32 + 1;
        }
        self.write32(list + 12, chunk)?;
        self.write16(list + 16, count as u16)?;
        self.write16(list + 20, 0)?;
        Ok(chunk)
    }

    /// The System's Edit Categories [measured: case:memocatedit, its
    /// trace]: its form, 10000, made active and drawn, its list given the
    /// editable categories, sorted, the current one selected; then the
    /// pen waited for, inside the call. A tap on an item selects it. New
    /// asks for a name with the form 11100 as `FrmDoDialog` asks, its
    /// field the focus, of fifteen characters at most; its OK gives the
    /// name to the first category without one, as `set_category` does;
    /// the list then made again, the new one selected. Rename and Delete
    /// are as `category_button` says. OK ends it, the form erased and
    /// gone, the one before active again. Answers whether the category it
    /// was given was changed, and what it is after: renamed, or merged
    /// into or from, the one it went to; deleted, 0 [read out: +$31FFC].
    fn category_edit(
        &mut self,
        reference: u32,
        uneditable: usize,
        title: &[u8],
        mut current: u16,
    ) -> Result<(bool, u16), Stop> {
        let mut changed = false;
        let before = self.forms.active;
        self.init_form(Self::EDIT_CATEGORIES_FORM)?;
        let form = self.cpu.registers.a[0];
        let title_at = self.category_edit_title(form, title)?;
        let buttons = self.buttons_from_left(form)?;
        let [Some(&ok), Some(&new), Some(&rename), Some(&delete)] =
            [0, 1, 2, 3].map(|index| buttons.get(index))
        else {
            return fault("an Edit Categories form of other buttons");
        };
        let list = (0..self.object_count(form)?)
            .map(|index| self.object(form, index))
            .find(|object| matches!(object, Ok((LIST, _))));
        let Some(Ok((_, list))) = list else {
            return fault("an Edit Categories form with no list");
        };
        self.dispose_menu()?;
        self.set_active_form(form)?;
        self.draw_form_charged(form)?;
        let names = self.category_names(reference)?;
        let sorted = Self::sorted_editable(&names, uneditable);
        let texts: Vec<Vec<u8>> = sorted.iter().map(|(name, _)| name.clone()).collect();
        let mut chunk = self.set_list_names(list, &texts)?;
        // The current category selected, none where it is not one of them
        // [measured: case:todocategory#edit, Business; case:memocatedit#edit,
        // All].
        let selected = sorted.iter().position(|(_, at)| *at == current);
        let selected = selected.map_or(0xFFFF, |at| at as u16);
        self.write16(list + 18, selected)?;
        // It made shown, none its last page [measured:
        // case:memocatfull#opened, fifteen categories, none selected].
        self.make_item_visible(list, selected)?;
        let mut sorted = sorted;
        self.redraw_list(list)?;
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        loop {
            // Asked to stop before it was called, too [measured:
            // case:stopcalls].
            if self.stop_queued() {
                break;
            }
            if self.categories_paged(list)? {
                // Date Book's button, and Applications, end it as OK does
                // [read out: Palm III ROM 3.0 +$32530; measured:
                // case:helpbutton#categories].
                continue;
            }
            let (x, y) = self.tap_later()?;
            let point = (i32::from(x) - left, i32::from(y) - top);
            self.set_last_point((point.0 as i16, point.1 as i16));
            // The pen on the list followed as `LstHandleEvent` follows it:
            // lifted on an item, that selected [measured:
            // case:memocatrename#selected, case:memocatdrag]; its arrows
            // page it, to its top or its end at most [measured:
            // case:memocatpage#up, #down, #top]; past its items, nothing
            // [measured: case:memocatmerge#past, #past selected].
            if Self::contains(self.rect_at(list + 2)?, point) {
                self.list_followed(list, point)?;
                self.take_pen_up();
                continue;
            }
            self.dialog_held(form, point)?;
            if self.button_leaves(x, y) == Some(true) {
                self.take_pen_up();
                self.left_by_button(x, y)?;
                break;
            }
            // On nothing, nothing [measured: case:memocatmerge#nothing].
            let Some(button) = self.dialog_control_at(form, point)? else {
                continue;
            };
            if button == ok {
                break;
            }
            let selected = sorted.get(usize::from(self.read16(list + 18)?)).cloned();
            let buttons = [new, rename, delete];
            let index = match self.category_button(reference, uneditable, button, buttons, selected)? {
                Edited::Unchanged => continue,
                Edited::Made(index) => Some(index),
                Edited::Renamed(was, now) => {
                    if [was, now].contains(&usize::from(current)) {
                        (changed, current) = (true, now as u16);
                    }
                    Some(now)
                }
                Edited::Deleted(was) => {
                    if usize::from(current) == was {
                        (changed, current) = (true, 0);
                    }
                    None
                }
            };
            let names = self.category_names(reference)?;
            sorted = Self::sorted_editable(&names, uneditable);
            let texts: Vec<Vec<u8>> = sorted.iter().map(|(name, _)| name.clone()).collect();
            self.write32(list + 12, 0)?;
            self.free(chunk, "CategoryFreeList")?;
            chunk = self.set_list_names(list, &texts)?;
            let selected = index.and_then(|index| {
                sorted.iter().position(|(_, at)| usize::from(*at) == index)
            });
            let selected = selected.map_or(0xFFFF, |at| at as u16);
            self.write16(list + 18, selected)?;
            // Made shown, none its last page [measured:
            // case:memocatpage#deleted].
            self.make_item_visible(list, selected)?;
            self.redraw_list(list)?;
        }
        self.write32(list + 12, 0)?;
        self.free(chunk, "CategoryFreeList")?;
        // The window events of its opening its own loop takes, those of its
        // leaving are the program's [measured: case:helpbutton#categories].
        self.events_taken_by_dialog();
        self.erase_form(form)?;
        self.delete_form(form)?;
        self.free(title_at, "MemPtrFree")?;
        if before != 0 {
            self.set_active_form(before)?;
        }
        Ok((changed, current))
    }

    /// `Boolean CategoryEdit(DmOpenRef db, UInt16 *category, UInt32
    /// titleStrID, UInt8 numUneditableCategories)`, and as it was before:
    /// without the last, one uneditable; without the title either, the
    /// System's [read out: +$3285E; measured: case:corpus/todoplusedit].
    pub(super) fn category_edit_asked(&mut self, titled: bool, counted: bool) -> Answer {
        let (reference, category_at) = (self.arg32(0)?, self.arg32(4)?);
        let id = if titled { self.arg32(8)? } else { u32::from(Self::DEFAULT_EDITING_STRING) };
        let uneditable = if counted { usize::from(self.byte(self.cpu.registers.sp() + 12)?) } else { 1 };
        let text = u16::try_from(id).ok().filter(|&id| id != 0).and_then(|id| self.any_resource(*b"tSTR", id));
        let Some(text) = text else {
            return fault(format!("CategoryEdit's title {id}: not measured"));
        };
        let title: Vec<u8> = text.iter().take_while(|&&byte| byte != 0).copied().collect();
        let current = self.read16(category_at)?;
        let (changed, category) = self.category_edit(reference, uneditable, &title, current)?;
        self.write16(category_at, category)?;
        self.cpu.registers.d[0] = u32::from(changed);
        Ok(())
    }

    /// The keys Edit Categories takes before the next tap, the pictures due
    /// taken: whether any came. The page keys page its list by the rows it
    /// shows less one, the scroll button's as it goes down and again as it
    /// is let go; any other, typed or written, does nothing [read out:
    /// Palm III ROM 3.0 +$32174; measured: case:memocatkeys].
    fn categories_paged(&mut self, list: u32) -> Result<bool, Stop> {
        let mut came = self.keys_typed()?;
        if !came {
            self.pictures_later()?;
            if let Some(key) = self.button_next() {
                if !matches!(key, PAGE_UP_KEY | PAGE_DOWN_KEY) {
                    self.button_ends(key)?;
                    return Ok(true);
                }
                self.enqueue_key([key, 0, 0x0008]);
                self.enqueue_key([key, 0, 0x0008]);
                came = true;
            } else {
                came = self.writing_later(true)?;
            }
        }
        for [key, _, _] in self.keys_queued() {
            if matches!(key, PAGE_UP_KEY | PAGE_DOWN_KEY) {
                let page = self.list_rows(list)?.1.saturating_sub(1);
                self.scroll_list(list, key == PAGE_UP_KEY, page)?;
            }
        }
        Ok(came)
    }

    /// Edit Categories' title the editing item's text, in a chunk of its
    /// own; the chunk [measured: case:memocatedit#edit, the title with its
    /// ellipsis; its trace: `StrCopy`, `StrStr`, `FrmSetTitle`].
    fn category_edit_title(&mut self, form: u32, title: &[u8]) -> Result<u32, Stop> {
        let Some(title_at) = self.new_chunk(super::memory::DYNAMIC, title.len() as u32 + 1, None) else {
            return fault("no room for Edit Categories' title");
        };
        self.write(title_at, title)?;
        self.write(title_at + title.len() as u32, &[0])?;
        let titled = (0..self.object_count(form)?)
            .map(|index| self.object(form, index))
            .find(|object| matches!(object, Ok((TITLE, _))));
        let Some(Ok((_, title_object))) = titled else {
            return fault("an Edit Categories form with no title");
        };
        self.write32(title_object + 8, title_at)?;
        Ok(title_at)
    }

    /// Edit Categories' New, Rename or Delete done, as `category_edit`
    /// says: none where all is left as it was; else the category given a
    /// name, to be selected after, if one was. Rename and Delete with none
    /// selected ask for one with the System's alert, and leave all as it
    /// was [measured: case:memocaterrors#unselected].
    fn category_button(
        &mut self,
        reference: u32,
        uneditable: usize,
        button: u16,
        [new, rename, delete]: [u16; 3],
        selected: Option<(Vec<u8>, u16)>,
    ) -> Result<Edited, Stop> {
        if button != new && selected.is_none() {
            self.alert(Self::SELECT_CATEGORY_ALERT, [0; 3])?;
            return Ok(Edited::Unchanged);
        }
        if button == new {
            // Its Cancel, and its OK on no name, leave all as it was
            // [measured: case:memocatdelete#cancelled,
            // case:memocaterrors#empty]; a name had already is said so,
            // with the System's alert, and all left as it was too
            // [measured: case:memocaterrors#had].
            // None free: said so with the System's alert, before any name
            // is asked for, and all left as it was [measured:
            // case:memocatfull#full].
            let names = self.category_names(reference)?;
            let Some(index) = (uneditable..16).find(|&index| names[index].is_empty()) else {
                self.alert(Self::CATEGORIES_FULL_ALERT, [0; 3])?;
                return Ok(Edited::Unchanged);
            };
            let Some(name) = self.ask_category_name(b"")? else {
                return Ok(Edited::Unchanged);
            };
            if name.is_empty() {
                return Ok(Edited::Unchanged);
            }
            if names.contains(&name) {
                self.say_category_had(&name)?;
                return Ok(Edited::Unchanged);
            }
            self.set_category(reference, index, &name, 2)?;
            Ok(Edited::Made(index))
        } else if button == rename {
            // The name dialog given the category's name, all of it
            // selected [measured: case:memocatrename#renaming].
            let Some((had, index)) = selected else {
                return fault("Rename with no category selected, which is answered before");
            };
            // Its Cancel leaves all as it was [measured:
            // case:memocaterrors#kept].
            let Some(name) = self.ask_category_name(&had)? else {
                return Ok(Edited::Unchanged);
            };
            let names = self.category_names(reference)?;
            // Empty, or as it was: all left as it was, the category still
            // selected [measured: case:memocatmerge#empty, #same].
            if name.is_empty() || name == had {
                return Ok(Edited::Unchanged);
            }
            // As another: asked whether to merge them, with the System's
            // alert; its Yes puts the category's records in the other, it
            // gone, the other selected after [measured:
            // case:memocatmerge#merging, #merged]; its No leaves all as it
            // was, the category still selected [measured:
            // case:memocatfull#not merged].
            if let Some(into) = names.iter().position(|other| *other == name) {
                self.alert(Self::MERGE_CATEGORY_ALERT, [0; 3])?;
                if self.cpu.registers.d[0] != 0 {
                    return Ok(Edited::Unchanged);
                }
                self.merge_category(reference, usize::from(index), into)?;
                return Ok(Edited::Renamed(usize::from(index), into));
            }
            self.set_category(reference, usize::from(index), &name, 1)?;
            Ok(Edited::Renamed(usize::from(index), usize::from(index)))
        } else if button == delete {
            // A category with no records deleted without asking, and none
            // selected after [measured: case:memocatrename#deleted]; one
            // with records asks first with the System's alert, whose Yes
            // goes on [measured: case:memocatdelete#asking].
            let Some((_, index)) = selected else {
                return fault("Delete with no category selected, which is answered before");
            };
            // Its No leaves all as it was [measured:
            // case:memocaterrors#refused].
            if self.category_holds(reference, usize::from(index))? {
                self.alert(Self::REMOVE_CATEGORY_ALERT, [0; 3])?;
                if self.cpu.registers.d[0] != 0 {
                    return Ok(Edited::Unchanged);
                }
            }
            self.delete_category(reference, usize::from(index))?;
            Ok(Edited::Deleted(usize::from(index)))
        } else {
            fault("an Edit Categories button not known")
        }
    }

    /// A category's name, asked for with the System's form, its field
    /// given the name there is, all of it selected: its OK gives the
    /// field's text, its Cancel none.
    fn ask_category_name(&mut self, had: &[u8]) -> Result<Option<Vec<u8>>, Stop> {
        self.init_form(Self::CATEGORY_NAME_FORM)?;
        let form = self.cpu.registers.a[0];
        let buttons = self.buttons_from_left(form)?;
        let Some(&ok) = buttons.first() else {
            return fault("a category name form with no button");
        };
        let field = (0..self.object_count(form)?).find(|&index| {
            matches!(self.object(form, index), Ok((FIELD, _)))
        });
        let Some(field_index) = field else {
            return fault("a category name form with no field");
        };
        let (_, field) = self.object(form, field_index)?;
        let before = self.forms.active;
        self.write16(form + FOCUS, field_index)?;
        self.set_field_max_chars(field, 15)?;
        if !had.is_empty() {
            self.set_field_text(field, had, false)?;
            self.set_field_selection(field, (0, had.len() as u16))?;
        }
        self.do_dialog(form)?;
        // The field let go of, and Graffiti's shift with it, the dialog
        // gone [measured: its trace: `FldReleaseFocus`, `GrfSetState`].
        self.set_upper_shift(false)?;
        let name = if self.cpu.registers.d[0] == u32::from(ok) {
            Some(self.field_text(field)?)
        } else {
            None
        };
        self.delete_form(form)?;
        if before != 0 {
            self.set_active_form(before)?;
        }
        Ok(name)
    }

    /// The System's Find form, and its results'.
    const FIND_FORM: u16 = 10500;

    /// What Find's form takes to make and draw beyond what ours charges:
    /// 69 ms from `Find` to its insertion point lit, 46 of them ours'
    /// (case:findcommand, case:corpus/crossfind, traced).
    const FIND_CLOCKS: u64 = 384_000;

    /// The Find button's key: the System's Find form as a dialog, its
    /// field focused [measured: case:find#find, its trace: `Find`,
    /// `FrmInitForm`, `FldSetTextHandle`, `FrmSetFocus`,
    /// `FldSetSelection`, `FrmDoDialog`]; Cancel closes it, the form
    /// under it as it was [measured: case:find#cancelled]; OK searches
    /// (`find_search`), with something typed. The text kept from a search
    /// before is not measured.
    ///
    /// With the active window modal, or the active form's, nothing [read
    /// out: +$46170; measured: case:modalfind#find, Mail's Show Options].
    pub(super) fn find(&mut self, go_to: u32) -> Answer {
        for window in [self.events.active, self.forms.active] {
            if window != 0 && window != self.display && self.window_modal(window)? {
                return Ok(());
            }
        }
        self.init_form(Self::FIND_FORM)?;
        let form = self.cpu.registers.a[0];
        let buttons = self.buttons_from_left(form)?;
        let Some(&ok) = buttons.first() else {
            return fault("the Find form with no button");
        };
        let field = (0..self.object_count(form)?).find(|&index| {
            matches!(self.object(form, index), Ok((FIELD, _)))
        });
        let Some(field_index) = field else {
            return fault("the Find form with no field");
        };
        let before = self.forms.active;
        let (_, field) = self.object(form, field_index)?;
        self.find_word_kept(before, field)?;
        self.write16(form + FOCUS, field_index)?;
        self.cpu.cycles += Self::FIND_CLOCKS;
        self.do_dialog(form)?;
        self.set_upper_shift(false)?;
        let searched = self.cpu.registers.d[0] == u32::from(ok);
        let text = self.field_text(field)?;
        self.delete_form(form)?;
        if before != 0 {
            self.set_active_form(before)?;
        }
        // OK with nothing typed: closed, nothing searched [measured:
        // case:findcommand#ok].
        if searched && !text.is_empty() {
            return self.find_search(&text, go_to);
        }
        Ok(())
    }

    /// A category's name had already, said so with the System's alert,
    /// the name in its message.
    fn say_category_had(&mut self, name: &[u8]) -> Answer {
        let Some(at) = self.new_chunk(super::memory::DYNAMIC, name.len() as u32 + 1, None) else {
            return fault("no room for a category's name");
        };
        self.write(at, name)?;
        self.write(at + name.len() as u32, &[0])?;
        self.alert(Self::CATEGORY_HAD_ALERT, [at, 0, 0])?;
        self.free(at, "MemPtrFree")
    }

    /// The System's alerts asking for a category to be selected, and
    /// saying a category's name is had already.
    const SELECT_CATEGORY_ALERT: u16 = 10000;
    const CATEGORY_HAD_ALERT: u16 = 10012;

    /// The System's alert asking whether to delete a category with
    /// records in it.
    const REMOVE_CATEGORY_ALERT: u16 = 10015;

    /// The System's alert asking whether to merge a category renamed as
    /// another.
    const MERGE_CATEGORY_ALERT: u16 = 10005;

    /// The System's alert saying all the categories are used.
    const CATEGORIES_FULL_ALERT: u16 = 10014;

    /// The System's string for the categories' editing item.
    const DEFAULT_EDITING_STRING: u16 = 10005;

    /// `Boolean CategorySelect(DmOpenRef db, const FormType *frm, UInt16
    /// ctlID, UInt16 lstID, Boolean title, UInt16 *categoryP, Char
    /// *categoryName, UInt8 numUneditableCategories, UInt32
    /// editingStrID)`: the form's list given the categories, popped up
    /// over the trigger, and the one chosen made the trigger's label
    /// [measured: case:memocategory, its trace]. The list: "All" where
    /// `title` asks for it; the editable categories, by `StrCompare`; the
    /// uneditable ones, by their index; and the editing item, the string
    /// resource `editingStrID`, the System's where it is none. The
    /// category current selected. A category
    /// chosen is copied to `categoryName`, found by its name for
    /// `categoryP`, and the trigger labelled with it, as
    /// `CategorySetTriggerLabel` labels it; the list freed. None chosen
    /// leaves all as it was; Edit Categories edits them, as
    /// `category_edit` does. Answers whether the categories were edited.
    pub(super) fn category_select(&mut self) -> Answer {
        let (reference, form) = (self.arg32(0)?, self.arg32(4)?);
        let (control_id, list_id) = (self.arg16(8)?, self.arg16(10)?);
        let sp = self.cpu.registers.sp();
        let title = self.byte(sp + 12)? != 0;
        let (category_at, name_at) = (self.arg32(14)?, self.arg32(18)?);
        let uneditable = usize::from(self.byte(sp + 22)?);
        let editing = self.arg32(24)?;
        let current = self.read16(category_at)?;
        // None asked for, the System's: Memo Pad's asks for none
        // [measured: case:memocategory#categories, the last item].
        let editing_id = match editing {
            0 => Self::DEFAULT_EDITING_STRING,
            id => match u16::try_from(id) {
                Ok(id) => id,
                Err(_) => return fault(format!("CategorySelect's editing string {id}")),
            },
        };
        let items = self.category_items(reference, title, uneditable, true, Some(editing_id))?;
        let chunk = self.category_chunk(&items)?;
        let list = self.object(form, self.object_index(form, list_id)?)?.1;
        let control = self.object(form, self.object_index(form, control_id)?)?.1;
        self.list_categories(reference, list, chunk, &items, (current, uneditable, true, true))?;
        self.chosen_category(reference, list, control, chunk, &items, (uneditable, current, category_at, name_at))
    }

    /// What `CategorySelect` does with the item chosen from its list.
    fn chosen_category(
        &mut self,
        reference: u32,
        list: u32,
        control: u32,
        chunk: u32,
        items: &[CategoryItem],
        (uneditable, current, category_at, name_at): (usize, u16, u32, u32),
    ) -> Answer {
        let before = self.read16(list + 18)?;
        let chosen = self.popup_list(list)?;
        // None chosen, a tap away from the list: all left as it was, the
        // list let go of [measured: case:memocatedit#closed]; and so where
        // it is the one selected already, its name not given either [read
        // out: Palm III ROM 3.0 +$32694; measured: case:catzoo2#1].
        let Some(chosen) =
            chosen.filter(|&chosen| chosen != before || items[usize::from(chosen)].1.is_none())
        else {
            self.write32(list + 12, 0)?;
            self.free(chunk, "CategoryFreeList")?;
            self.cpu.registers.d[0] = 0;
            return Ok(());
        };
        let (text, category) = items[usize::from(chosen)].clone();
        let Some(category) = category else {
            // The list let go of, and the categories edited [measured:
            // case:memocatedit, its trace: `CategoryEdit`, then
            // `CategoryFreeList`]; the category what it is after, its name
            // the trigger's, but for All and the first, whose trigger is
            // left [read out: +$32662 to +$32690].
            self.write32(list + 12, 0)?;
            self.free(chunk, "CategoryFreeList")?;
            let title = items[usize::from(chosen)].0.clone();
            let (changed, category) = self.category_edit(reference, uneditable, &title, current)?;
            if current != ALL_CATEGORIES && current != 0 {
                let names = self.category_names(reference)?;
                let name = names.get(usize::from(category)).cloned().unwrap_or_default();
                self.write(name_at, &name)?;
                self.write(name_at + name.len() as u32, &[0])?;
                self.set_category_label(control, name_at)?;
            }
            self.write16(category_at, category)?;
            self.cpu.registers.d[0] = u32::from(changed);
            return Ok(());
        };
        self.write(name_at, &text)?;
        self.write(name_at + text.len() as u32, &[0])?;
        self.write16(category_at, category)?;
        self.set_category_label(control, name_at)?;
        self.write32(list + 12, 0)?;
        self.free(chunk, "CategoryFreeList")?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// A category list's items, each its text and its category, none for
    /// the editing one: All where asked, the editable categories in their
    /// collation's order, the uneditable where asked, and the editing
    /// string where there is one [measured: case:memocategory,
    /// case:expensemenus#purge].
    fn category_items(
        &mut self,
        reference: u32,
        all: bool,
        uneditable: usize,
        uneditables: bool,
        editing: Option<u16>,
    ) -> Result<Vec<CategoryItem>, Stop> {
        let names = self.category_names(reference)?;
        let mut items: Vec<CategoryItem> = Vec::new();
        if all {
            items.push((b"All".to_vec(), Some(ALL_CATEGORIES)));
        }
        let mut editable: Vec<CategoryItem> = (uneditable..16)
            .filter(|&index| !names[index].is_empty())
            .map(|index| (names[index].clone(), Some(index as u16)))
            .collect();
        let value = |text: &[u8]| -> Vec<u8> {
            text.iter()
                .map(|byte| crate::collation::VALUE[usize::from(*byte)])
                .collect()
        };
        editable.sort_by_key(|(name, _)| value(name));
        items.extend(editable);
        if uneditables {
            items.extend(
                (0..uneditable.min(16))
                    .filter(|&index| !names[index].is_empty())
                    .map(|index| (names[index].clone(), Some(index as u16))),
            );
        }
        if let Some(id) = editing {
            let Some(mut text) = self.any_resource(*b"tSTR", id) else {
                return fault(format!("tSTR {id}: none"));
            };
            if let Some(end) = text.iter().position(|&byte| byte == 0) {
                text.truncate(end);
            }
            items.push((text, None));
        }
        Ok(items)
    }

    /// The texts of a category list and the table of them, in a chunk of
    /// their own.
    fn category_chunk(&mut self, items: &[CategoryItem]) -> Result<u32, Stop> {
        let count = items.len() as u32;
        let size = count * 4 + items.iter().map(|(text, _)| text.len() as u32 + 1).sum::<u32>();
        let Some(chunk) = self.new_chunk(super::memory::DYNAMIC, size, None) else {
            return fault("no room for a category list");
        };
        let mut text_at = chunk + count * 4;
        for (index, (text, _)) in items.iter().enumerate() {
            self.write32(chunk + index as u32 * 4, text_at)?;
            self.write(text_at, text)?;
            self.write(text_at + text.len() as u32, &[0])?;
            text_at += text.len() as u32 + 1;
        }
        Ok(chunk)
    }

    /// `void CategoryFreeList(DmOpenRef db, const ListType *listP, Boolean
    /// showAll, UInt32 editingStrID)`: the chunk of its items freed.
    pub(super) fn category_free_list(&mut self) -> Answer {
        let list = self.arg32(4)?;
        let chunk = self.read32(list + 12)?;
        if chunk != 0 {
            self.free(chunk, "CategoryFreeList")?;
        }
        Ok(())
    }

    /// `void CategoryCreateList(DmOpenRef db, ListType *listP, UInt16
    /// currentCategory, Boolean showAll, Boolean showUneditables, UInt8
    /// numUneditableCategories, UInt32 editingStrID, Boolean
    /// resizeList)`: the list's items made, in a chunk of their own, not
    /// drawn; no editing string where its id is nought [measured:
    /// case:expensemenus#purge, Expense's Purge Categories].
    pub(super) fn category_create_list(&mut self) -> Answer {
        let (reference, list, current) = (self.arg32(0)?, self.arg32(4)?, self.arg16(8)?);
        let sp = self.cpu.registers.sp();
        let (all, uneditables) = (self.byte(sp + 10)? != 0, self.byte(sp + 12)? != 0);
        let uneditable = usize::from(self.byte(sp + 14)?);
        let editing = match self.arg32(16)? {
            0 => None,
            id => match u16::try_from(id) {
                Ok(id) => Some(id),
                Err(_) => return fault(format!("CategoryCreateList's editing string {id}")),
            },
        };
        let resize = self.byte(sp + 20)? != 0;
        let items = self.category_items(reference, all, uneditable, uneditables, editing)?;
        let chunk = self.category_chunk(&items)?;
        self.list_categories(reference, list, chunk, &items, (current, uneditable, uneditables, resize))
    }

    /// A list given the categories made for it, by `CategoryCreateList`
    /// itself or by `CategorySelect`, which calls it [read out: Palm III
    /// ROM 3.0 +$3262A]: as tall as its items, where it is to be, and the
    /// current category's selected and shown.
    fn list_categories(
        &mut self,
        reference: u32,
        list: u32,
        chunk: u32,
        items: &[CategoryItem],
        (current, uneditable, uneditables, resize): (u16, usize, bool, bool),
    ) -> Answer {
        self.write32(list + 12, chunk)?;
        self.write16(list + 16, items.len() as u16)?;
        self.write16(list + 20, 0)?;
        if resize {
            // As `LstSetHeight` makes it [measured:
            // case:launcherprefs#categories, the Launcher's;
            // case:memocatfull#popup; case:corpus/masstrankeys2].
            self.set_list_height(list, items.len() as u16)?;
        }
        let names = self.category_names(reference)?;
        let selected = Self::category_selected(items, &names, current, uneditable, uneditables);
        self.write16(list + 18, selected)?;
        self.make_item_visible(list, selected)
    }

    /// The item of a category list selected: the current category's; not
    /// among them, as All where All is not shown, none [measured:
    /// case:expensemenus#purge, Expense's Purge Categories]; of a category
    /// with no name, where the first that is not editable would be, as many
    /// before the end as there are of those, shown or not [read out: Palm
    /// III ROM 3.0 +$31AE8; measured: case:listheight#few].
    fn category_selected(
        items: &[CategoryItem],
        names: &[Vec<u8>],
        current: u16,
        uneditable: usize,
        uneditables: bool,
    ) -> u16 {
        let end = items.len() - usize::from(items.last().is_some_and(|(_, category)| category.is_none()));
        let from_end = |back: usize| (end as u16).wrapping_sub(back as u16);
        let index = usize::from(current);
        if index < uneditable {
            return if uneditables { from_end(uneditable - index) } else { u16::MAX };
        }
        if current != ALL_CATEGORIES && names.get(index).is_none_or(Vec::is_empty) {
            return if items.is_empty() { u16::MAX } else { from_end(uneditable) };
        }
        items
            .iter()
            .position(|(_, category)| *category == Some(current))
            .map_or(u16::MAX, |at| at as u16)
    }

    /// `Int16 LstPopupList(ListType *listP)`: the item chosen, or -1
    /// [measured: case:popups#direct].
    pub(super) fn lst_popup_list(&mut self) -> Answer {
        let list = self.arg32(0)?;
        let chosen = self.popup_list(list)?;
        self.cpu.registers.d[0] = u32::from(chosen.unwrap_or(0xFFFF));
        Ok(())
    }

    /// A list drawn again, where drawing is set to.
    fn redraw_list(&mut self, list: u32) -> Answer {
        self.draw_list_inverting(list, true)
    }

    /// The active form left for an alert or a dialog: where its focus is
    /// a table editing, the table's field let go of, and Graffiti's
    /// shift with it, its indicator erased before the new form is drawn;
    /// the table still editing [measured: case:addrcard#yes, the Address
    /// Book's last name under Select Business Card; its trace:
    /// `FrmSetActiveForm`, `TblGetCurrentField`, `FldReleaseFocus`,
    /// `GrfSetState`, `GsiSetShiftState`, then `FrmDrawForm`]. A field's
    /// own focus is let go of as a dialog's form is made active
    /// (`let_active_focus_go`); under an alert, which makes none active here,
    /// it is left as it is.
    pub(super) fn leave_for_dialog(&mut self) -> Answer {
        self.dispose_menu()?;
        let form = self.forms.active;
        if form == 0 {
            return Ok(());
        }
        let focus = self.read16(form + FOCUS)?;
        if focus == NO_ID || focus >= self.object_count(form)? {
            return Ok(());
        }
        if let (TABLE, table) = self.object(form, focus)?
            && let Some(field) = self.table_editing_field(table)?
            && self.field_attr(field)? & super::fields::HAS_FOCUS != 0
        {
            self.release_focus_of(field)?;
        }
        Ok(())
    }

    /// The field with a form's focus, if a field has it.
    pub(super) fn focused_field(&self, form: u32) -> Result<Option<u32>, Stop> {
        let focus = self.read16(form + FOCUS)?;
        if focus == NO_ID || focus >= self.object_count(form)? {
            return Ok(None);
        }
        Ok(match self.object(form, focus)? {
            (FIELD, at) => Some(at),
            // A table's own field, while it edits [measured:
            // case:dateedit#typed, keys to the Date Book's description].
            (TABLE, at) => self.table_editing_field(at)?,
            _ => None,
        })
    }

    /// The focus given an object, or none: a field's insertion point on,
    /// the one before's off.
    ///
    /// Of a form not the active one, the index alone: its field takes the
    /// focus as the form is drawn [read out: +$3D486, +$3D578; measured:
    /// case:security#typed, a password's form given it before
    /// `FrmDoDialog`].
    fn set_focus(&mut self, form: u32, index: u16) -> Answer {
        if form != self.forms.active {
            return self.write16(form + FOCUS, index);
        }
        let before = self.focused_field(form)?;
        let had = self.focus_given(form, self.read16(form + FOCUS)?)?;
        self.write16(form + FOCUS, index)?;
        let after = self.focused_field(form)?;
        self.focus_field(after, before)?;
        // From one of the form's fields to another, the first's selection
        // taken away; to nothing, left [read out: Palm III ROM 3.0
        // +$3D4C4 to +$3D4F6; measured: case:heldselect#one line].
        if let (Some(before), Some(_)) = (had, self.focus_given(form, index)?)
            && had != after
        {
            self.select_text(before, (0, 0))?;
        }
        Ok(())
    }

    /// `UInt16 FrmGetFocus(const FormType *formP)`: 65535 for none.
    pub(super) fn frm_get_focus(&mut self) -> Answer {
        let form = self.form_arg()?;
        self.cpu.registers.d[0] = u32::from(self.read16(form + FOCUS)?);
        Ok(())
    }

    /// `void FrmSetFocus(FormType *formP, UInt16 fieldIndex)`: of the
    /// active form, the object that has the focus lets go of it first: a
    /// field given up for none, or for another field, its selection then
    /// taken away; a table for any other, its editing ended, the form left
    /// with none. Then a field or a table has it; any other object, none
    /// does that did not [read out: Palm III ROM 3.0 +$3D46E, +$3D538;
    /// measured: case:setfocus].
    pub(super) fn frm_set_focus(&mut self) -> Answer {
        let form = self.form_arg()?;
        let index = self.arg16(4)?;
        let drawn = self.read16(form + ATTR)? & VISIBLE != 0;
        let shift = match self.focus_given(form, index)? {
            Some(field) if form == self.forms.active => self.shift_clocks(field, drawn)?,
            _ => 0,
        };
        if let Some(table) = self.leave_focus(form, index)? {
            self.cpu.cycles += shift;
            return self.release_table_focus(table, vec![Step::Focus { form, index }]);
        }
        self.give_focus(form, index)?;
        self.cpu.cycles += shift;
        Ok(())
    }

    /// The focus given an object of a form where nothing has it to let go
    /// of; its field's only where the form is the active one.
    pub(super) fn give_focus(&mut self, form: u32, index: u16) -> Answer {
        if index == NO_ID {
            return self.write16(form + FOCUS, index);
        }
        if index >= self.object_count(form)? {
            return Ok(());
        }
        match self.object(form, index)? {
            (FIELD, field) => {
                self.write16(form + FOCUS, index)?;
                // A field given it sets Graffiti's shift, as `FldGrabFocus`
                // does [measured: case:memograffiti, its trace:
                // `FrmSetFocus`, `FldGrabFocus`, `GrfSetState`].
                if form == self.forms.active && !self.has_focus(field)? {
                    self.focus_field(Some(field), None)?;
                    self.shift_if_empty(field)?;
                }
                Ok(())
            }
            (TABLE, _) => self.write16(form + FOCUS, index),
            _ => Ok(()),
        }
    }

    /// The field an index of a form's objects is of, if of one.
    fn focus_given(&self, form: u32, index: u16) -> Result<Option<u32>, Stop> {
        if index == NO_ID || index >= self.object_count(form)? {
            return Ok(None);
        }
        Ok(match self.object(form, index)? {
            (FIELD, field) => Some(field),
            _ => None,
        })
    }

    /// `void LstSetPosition(ListType *listP, Coord x, Coord y)`: the list's
    /// corner, in its form's window [measured: case:expensedetails#currency,
    /// Expense's currencies popped up by their trigger].
    pub(super) fn lst_set_position(&mut self) -> Answer {
        let list = self.arg32(0)?;
        self.write16(list + 2, self.arg16(4)?)?;
        self.write16(list + 4, self.arg16(6)?)
    }

    /// `Int16 LstGetNumberOfItems(const ListType *listP)` [measured:
    /// case:expensenew, Expense's types, by the first letters typed].
    pub(super) fn lst_get_number_of_items(&mut self) -> Answer {
        let list = self.arg32(0)?;
        self.cpu.registers.d[0] = u32::from(self.read16(list + 16)?);
        Ok(())
    }

    /// `Int16 LstGetSelection(const ListType *listP)`.
    pub(super) fn lst_get_selection(&mut self) -> Answer {
        let list = self.arg32(0)?;
        self.cpu.registers.d[0] = u32::from(self.read16(list + 18)?);
        Ok(())
    }

    // --- what a form says of itself -----------------------------------

    /// `UInt16 FrmGetFormId(const FormType *formP)`.
    ///
    /// Of whatever it is given, the word where a form has its id: of nil,
    /// the top of the trap dispatcher's address in its vector [measured:
    /// case:nilform]; of a form closed, what its chunk still holds
    /// [measured: case:corpus/dinkypadclosed].
    pub(super) fn frm_get_form_id(&mut self) -> Answer {
        let form = self.arg32(0)?;
        self.cpu.registers.d[0] = u32::from(self.read16(form + FORM_ID)?);
        Ok(())
    }

    /// `Boolean FrmGetUserModifiedState(const FormType *formP)`: a bit of
    /// the form's attributes, which nothing the system does to its fields
    /// or controls sets [read out: +$3D3F8; measured:
    /// case:uniqueevents#modified].
    pub(super) fn frm_get_user_modified_state(&mut self) -> Answer {
        let attr = self.byte(self.form_arg()? + ATTR)?;
        self.cpu.registers.d[0] = u32::from(attr & USER_MODIFIED != 0);
        Ok(())
    }

    /// `void FrmSetNotUserModified(FormType *formP)`: the bit taken away.
    pub(super) fn frm_set_not_user_modified(&mut self) -> Answer {
        let at = self.form_arg()? + ATTR;
        let attr = self.byte(at)?;
        self.write(at, &[attr & !USER_MODIFIED])
    }

    /// `void CtlHitControl(const ControlType *controlP)`: a
    /// `ctlSelectEvent` queued, at the control's middle, not on, whatever
    /// it is, and nothing done to it [read out: +$39024; measured:
    /// case:uniqueevents#hit].
    pub(super) fn ctl_hit_control(&mut self) -> Answer {
        self.hit_control(self.arg32(0)?)
    }

    fn hit_control(&mut self, control: u32) -> Answer {
        let [left, top, wide, tall] = self.rect_at(control + 2)?;
        let mut event = [0; super::events::EVENT];
        event[..2].copy_from_slice(&CTL_SELECT.to_be_bytes());
        for (at, middle) in [(4, left + wide / 2), (6, top + tall / 2)] {
            event[at..at + 2].copy_from_slice(&(middle as i16).to_be_bytes());
        }
        event[8..10].copy_from_slice(&self.read16(control)?.to_be_bytes());
        event[10..14].copy_from_slice(&control.to_be_bytes());
        let (left, top) = self.active_origin()?;
        for (offset, by) in [(4, left), (6, top)] {
            let was = i16::from_be_bytes([event[offset], event[offset + 1]]);
            event[offset..offset + 2].copy_from_slice(&(was + by).to_be_bytes());
        }
        self.enqueue(event)
    }

    /// `WinHandle FrmGetWindowHandle(const FormType *formP)`: the form,
    /// whose structure begins with its window's.
    pub(super) fn frm_get_window_handle(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.form_arg()?;
        Ok(())
    }

    /// `Boolean FrmVisible(const FormType *formP)`.
    pub(super) fn frm_visible(&mut self) -> Answer {
        let form = self.form_arg()?;
        self.cpu.registers.d[0] = u32::from(self.read16(form + ATTR)? & VISIBLE != 0);
        Ok(())
    }

    /// `void FrmGetFormBounds(const FormType *formP, RectangleType *rP)`:
    /// its frame's rectangle [measured: case:forms#form].
    pub(super) fn frm_get_form_bounds(&mut self) -> Answer {
        let form = self.form_arg()?;
        let (_, framed) = self.window_rectangles(form)?;
        self.write_rectangle(self.arg32(4)?, framed)
    }

    /// `const Char *FrmGetTitle(const FormType *formP)`: nil without one,
    /// or where it is empty [read out: Palm III ROM 3.0 +$3EB24; measured:
    /// case:titlecalls#none, case:titlecalls#empty].
    pub(super) fn frm_get_title(&mut self) -> Answer {
        let form = self.form_arg()?;
        let mut title = 0;
        for index in 0..self.object_count(form)? {
            if let (TITLE, at) = self.object(form, index)? {
                title = self.read32(at + 8)?;
                if self.byte(title)? == 0 {
                    title = 0;
                }
            }
        }
        self.cpu.registers.a[0] = title;
        Ok(())
    }

    /// `UInt16 FrmGetNumberOfObjects(const FormType *formP)`.
    pub(super) fn frm_get_number_of_objects(&mut self) -> Answer {
        // Of no form, none [measured: case:nilform].
        if self.arg32(0)? == 0 {
            return self.nought();
        }
        let form = self.form_or_deleted()?;
        self.cpu.registers.d[0] = u32::from(self.object_count(form)?);
        Ok(())
    }

    /// `FormObjectKind FrmGetObjectType(const FormType *formP, UInt16
    /// objIndex)`.
    pub(super) fn frm_get_object_type(&mut self) -> Answer {
        let form = self.form_or_deleted()?;
        let (kind, _) = self.object(form, self.arg16(4)?)?;
        self.cpu.registers.d[0] = u32::from(kind);
        Ok(())
    }

    /// `UInt16 FrmGetObjectId(const FormType *formP, UInt16 objIndex)`: a
    /// title's, a popup's and the Graffiti state indicator's is 65535
    /// [measured: case:forms#form].
    pub(super) fn frm_get_object_id(&mut self) -> Answer {
        let form = self.form_or_deleted()?;
        let id = self.object_id(form, self.arg16(4)?)?;
        self.cpu.registers.d[0] = u32::from(id);
        Ok(())
    }

    /// `UInt16 FrmGetObjectIndex(const FormType *formP, UInt16 objID)`: the
    /// first of that id, 65535 the title's; an id not in the form is a
    /// fatal error [measured: case:forms#form].
    pub(super) fn frm_get_object_index(&mut self) -> Answer {
        let form = self.form_or_deleted()?;
        let index = self.object_index(form, self.arg16(4)?)?;
        self.cpu.registers.d[0] = u32::from(index);
        Ok(())
    }

    /// `const Char *FrmGetLabel(const FormType *formP, UInt16 labelID)`:
    /// the label's text.
    pub(super) fn frm_get_label(&mut self) -> Answer {
        let form = self.form_arg()?;
        let (kind, at) = self.object(form, self.object_index(form, self.arg16(4)?)?)?;
        if kind != LABEL {
            return fault("FrmGetLabel of an object not a label");
        }
        self.cpu.registers.a[0] = self.read32(at + 10)?;
        Ok(())
    }

    /// `void FrmCopyLabel(FormType *formP, UInt16 labelID, const Char
    /// *newLabel)`: the text copied over the label's own, its length not
    /// checked.
    pub(super) fn frm_copy_label(&mut self) -> Answer {
        let form = self.form_arg()?;
        let (kind, at) = self.object(form, self.object_index(form, self.arg16(4)?)?)?;
        // Over a control's label too, where the text's pointer is at the
        // same place, but nothing drawn: what would be the label's usable
        // bit is its width's top one [read out: +$3E5B4; measured:
        // case:labelnot].
        if kind == CONTROL {
            let text = self.string(self.arg32(6)?)?;
            let to = self.read32(at + 10)?;
            self.write(to, &text)?;
            return self.write(to + text.len() as u32, &[0]);
        }
        if kind != LABEL {
            return fault("FrmCopyLabel of an object not a label nor a control: not measured");
        }
        let drawn = self.read16(form + ATTR)? & VISIBLE != 0 && self.read16(at + 6)? & USABLE != 0;
        let text = self.string(self.arg32(6)?)?;
        let to = self.read32(at + 10)?;
        // On a form drawn, the new text drawn over the old, nothing erased
        // [measured: case:dategoto#chosen, its trace: only `WinDrawChars`].
        self.write(to, &text)?;
        self.write(to + text.len() as u32, &[0])?;
        if drawn {
            return self.draw_object(form, LABEL, at);
        }
        Ok(())
    }

    /// `void FrmSetGadgetData(FormType *formP, UInt16 objIndex, const void
    /// *data)`: kept after the gadget's rectangle.
    pub(super) fn frm_set_gadget_data(&mut self) -> Answer {
        let at = self.gadget_arg()?;
        self.write32(at + 12, self.arg32(6)?)
    }

    /// `void *FrmGetGadgetData(const FormType *formP, UInt16 objIndex)`.
    pub(super) fn frm_get_gadget_data(&mut self) -> Answer {
        let at = self.gadget_arg()?;
        self.cpu.registers.a[0] = self.read32(at + 12)?;
        Ok(())
    }

    /// The gadget the form and index arguments name.
    fn gadget_arg(&mut self) -> Result<u32, Stop> {
        let form = self.form_arg()?;
        let (kind, at) = self.object(form, self.arg16(4)?)?;
        if kind != GADGET {
            return fault("a gadget's data of an object not a gadget");
        }
        Ok(at)
    }

    /// `void *FrmGetObjectPtr(const FormType *formP, UInt16 objIndex)`.
    pub(super) fn frm_get_object_ptr(&mut self) -> Answer {
        let form = self.form_or_deleted()?;
        let index = self.arg16(4)?;
        // Of 65535, no object with the focus, no count is checked: whatever
        // is far past the form's objects, on the device a pointer that
        // cannot be read, the fatal exception the program's own as it reads
        // it [read out: Palm III ROM 3.0 +$3D84C; measured:
        // case:corpus/ipcalcfocus]. That is all that is known of it, so an
        // odd one here.
        if index == NO_ID {
            self.cpu.registers.a[0] = u32::MAX;
            return Ok(());
        }
        // Of an index past the form's objects, an object's id given for one,
        // whatever the memory after its list holds [read out: Palm III ROM
        // 3.0 +$3D846; measured: case:corpus/pintcalcbases, 1005 of 40, the
        // pointer turned usable or not and nothing shown of it].
        let entry = self.read32(form + OBJECTS)? + u32::from(index) * 6;
        self.cpu.registers.a[0] = self.read32(entry + 2)?;
        Ok(())
    }

    /// `void FrmGetObjectBounds(const FormType *formP, UInt16 objIndex,
    /// RectangleType *rP)`: a label's, its text's width and the font's
    /// line; a title's and a popup's, nought, a title's though its bounds
    /// were set; the Graffiti state indicator's, 19 by 10 from where it is
    /// [measured: case:forms#form, case:objedges].
    pub(super) fn frm_get_object_bounds(&mut self) -> Answer {
        let form = self.form_arg()?;
        let index = self.arg16(4)?;
        let bounds = match self.object(form, index)?.0 {
            TITLE | LINE | FRAME | RECTANGLE => [0; 4],
            _ => self.object_bounds(form, index)?,
        };
        self.write_rectangle(self.arg32(6)?, bounds)
    }

    /// `void FrmGetObjectPosition(const FormType *formP, UInt16 objIndex,
    /// Coord *x, Coord *y)`: where its bounds begin [measured:
    /// case:dateprefs, the Date Book's Preferences]; of a title or a popup,
    /// nothing written [measured: case:objedges], nor of a line, a frame
    /// or a rectangle [read out: Palm III ROM 3.0 +$3E704].
    pub(super) fn frm_get_object_position(&mut self) -> Answer {
        let form = self.form_arg()?;
        let index = self.arg16(4)?;
        if let TITLE | POPUP | LINE | FRAME | RECTANGLE = self.object(form, index)?.0 {
            return Ok(());
        }
        let [x, y, _, _] = self.object_bounds(form, index)?;
        self.out16(self.arg32(6)?, x as u16)?;
        self.out16(self.arg32(10)?, y as u16)
    }

    /// `void FrmSetObjectBounds(FormType *formP, UInt16 objIndex, const
    /// RectangleType *bounds)`: a field's, a control's, a list's, a
    /// table's, a title's, a scroll bar's or a gadget's rectangle set; a
    /// bitmap's, a label's or the Graffiti state indicator's place; a
    /// popup's nothing; nothing drawn [measured: case:objbounds,
    /// case:objedges;
    /// case:datelookup, the Address Book's lookup sizing its title;
    /// case:launcherdelete, the Launcher's Delete its scroll bar].
    /// A line's, a frame's or a rectangle's, nothing [read out: Palm III
    /// ROM 3.0 +$3E90C].
    pub(super) fn frm_set_object_bounds(&mut self) -> Answer {
        let form = self.form_arg()?;
        let index = self.arg16(4)?;
        let (l, t, w, h) = self.plain_rectangle(self.arg32(6)?)?;
        let (kind, at) = self.object(form, index)?;
        match kind {
            // As `FldSetBounds` [measured: case:fieldbounds#form].
            FIELD => self.set_field_bounds(at, [l, t, w, h]),
            CONTROL | LIST | TABLE => self.write_rectangle(at + 2, [l, t, w, h]),
            TITLE | SCROLL_BAR => self.write_rectangle(at, [l, t, w, h]),
            // A gadget's rectangle; a bitmap's place only, its size its
            // picture's [measured: case:objbounds].
            GADGET => self.write_rectangle(at + 4, [l, t, w, h]),
            BITMAP | LABEL => {
                self.write16(at + 2, l as u16)?;
                self.write16(at + 4, t as u16)
            }
            GRAFFITI_STATE => {
                self.write16(at, l as u16)?;
                self.write16(at + 2, t as u16)
            }
            POPUP | LINE | FRAME | RECTANGLE => Ok(()),
            kind => fault(format!("FrmSetObjectBounds of an object of type {kind}: not measured")),
        }
    }

    /// `void FrmSetObjectPosition(FormType *formP, UInt16 objIndex, Coord
    /// x, Coord y)`: where its bounds begin, as `FrmGetObjectPosition`
    /// reads it, nothing drawn [measured: case:hotsync#launch, HotSync
    /// placing its objects before its form is drawn; case:objedges, each
    /// type]; those it reads none of, left.
    pub(super) fn frm_set_object_position(&mut self) -> Answer {
        let form = self.form_arg()?;
        let (index, x, y) = (self.arg16(4)?, self.arg16(6)?, self.arg16(8)?);
        let (kind, at) = self.object(form, index)?;
        let offset = match kind {
            FIELD | CONTROL | LIST | TABLE | BITMAP | LABEL => 2,
            GADGET => 4,
            GRAFFITI_STATE | SCROLL_BAR => 0,
            TITLE | POPUP | LINE | FRAME | RECTANGLE => return Ok(()),
            kind => return fault(format!("FrmSetObjectPosition of an object of type {kind}: not measured")),
        };
        self.write16(at + offset, x)?;
        self.write16(at + offset + 2, y)
    }

    pub(super) fn object_bounds(&self, form: u32, index: u16) -> Result<[i32; 4], Stop> {
        let (kind, at) = self.object(form, index)?;
        let point = |engine: &Self, offset: u32| -> Result<(i32, i32), Stop> {
            Ok((
                i32::from(engine.read16(at + offset)? as i16),
                i32::from(engine.read16(at + offset + 2)? as i16),
            ))
        };
        Ok(match kind {
            FIELD | CONTROL | LIST | TABLE => {
                let (l, t, w, h) = self.plain_rectangle(at + 2)?;
                [l, t, w, h]
            }
            GADGET => {
                let (l, t, w, h) = self.plain_rectangle(at + 4)?;
                [l, t, w, h]
            }
            // A scroll bar's bounds come first, as the Launcher's Delete
            // reads them to set its table beside it [measured:
            // case:launcherdelete].
            TITLE | SCROLL_BAR => {
                let (l, t, w, h) = self.plain_rectangle(at)?;
                [l, t, w, h]
            }
            LABEL => {
                let (x, y) = point(self, 2)?;
                let font = self.byte(at + 8)?;
                let text = self.string(self.read32(at + 10)?)?;
                let (mut width, mut height) = (0, 0);
                for line in text.split(|&byte| byte == b'\r') {
                    let (wide, high) = Self::measured(font, line)?;
                    width = width.max(wide);
                    height += high;
                }
                [x, y, width, height]
            }
            POPUP => [0, 0, 0, 0],
            // A bitmap's: where it is, and its picture's size [measured:
            // case:objbounds, the ROM's alert icon, 16 by 16].
            BITMAP => {
                let (x, y) = point(self, 2)?;
                let id = self.read16(at + 6)?;
                let Some(bitmap) = self.any_resource(*b"Tbmp", id) else {
                    return fault(format!("the bounds of a bitmap of no Tbmp {id}: not measured"));
                };
                let size = |at: usize| bitmap.get(at..at + 2).map_or(0, |b| i32::from(i16::from_be_bytes([b[0], b[1]])));
                [x, y, size(0), size(2)]
            }
            GRAFFITI_STATE => {
                let (x, y) = point(self, 0)?;
                [x, y, 19, 10]
            }
            kind => {
                return fault(format!(
                    "the bounds of an object of type {kind}: not measured"
                ));
            }
        })
    }

    // --- controls -----------------------------------------------------

    /// A control drawn again where it has been drawn: a value or a label changed [measured: case:forms#controls].
    fn redraw_control(&mut self, control: u32, erase: bool) -> Answer {
        if self.control_attr(control)? & DRAWN == 0 {
            return Ok(());
        }
        if erase {
            self.erase_control(control)?;
        }
        self.draw_control(control)?;
        Ok(())
    }

    /// A push button turned on or off where it is shown: its bounds
    /// inverted. A check box of a group, its box alone drawn as it now is
    /// [measured: case:corpus/bmickeys, traced: `CtlSetValue` of each].
    fn invert_control(&mut self, control: u32) -> Answer {
        if self.control_attr(control)? & DRAWN == 0 {
            return Ok(());
        }
        if self.byte(control + CONTROL_STYLE)? == CHECKBOX {
            return self.show_control_value(control);
        }
        let bounds = self.rect_at(control + 2)?;
        self.rectangle_in_draw(bounds, 0, Mode::Invert)?;
        Ok(())
    }

    /// A control's rectangle erased, and its frame's, round as the frame
    /// is, where it has one: a checkbox, and any but a selector trigger
    /// whose frame is none, only its own rectangle [read out: Palm III ROM
    /// 3.0 +$38CB6, `CtlEraseControl`]. To Do's category trigger leaves
    /// the title's line under it [measured: case:todofont]; the
    /// spreadsheet's corner button of no frame, its neighbours' lines
    /// [measured: case:corpus/pimc#first].
    fn erase_control(&mut self, control: u32) -> Answer {
        let bounds = self.rect_at(control + 2)?;
        let style = self.byte(control + CONTROL_STYLE)?;
        let none = self.control_attr(control)? & FRAME_BITS == 0;
        if style == CHECKBOX || none && style != SELECTOR_TRIGGER {
            return self.rectangle_in_draw(bounds, 0, Mode::Erase);
        }
        let frame = self.control_frame(control)?;
        let framed = Self::frames_rectangle(frame, bounds);
        self.rectangle_in_draw(framed, frame >> 8, Mode::Erase)
    }

    /// The frame a control is drawn in: a button's or a repeating
    /// button's, round of 4, bold, round of 7 two wide, or a rectangle, as
    /// its frame says; a push button's and a selector trigger's a
    /// rectangle; others', none [read out: Palm III ROM 3.0 +$394D2].
    pub(super) fn control_frame(&self, control: u32) -> Result<u16, Stop> {
        Ok(match self.byte(control + CONTROL_STYLE)? {
            BUTTON | REPEATING_BUTTON => match (self.control_attr(control)? & FRAME_BITS) >> 8 {
                1 => ROUND_FRAME,
                2 => BOLD_ROUND_FRAME,
                3 => SIMPLE_FRAME,
                _ => 0,
            },
            PUSH_BUTTON | SELECTOR_TRIGGER => SIMPLE_FRAME,
            _ => 0,
        })
    }

    pub(super) fn control_attr(&self, control: u32) -> Result<u16, Stop> {
        self.read16(control + CONTROL_ATTR)
    }

    fn set_control_attr(&mut self, control: u32, bit: u16, on: bool) -> Answer {
        let attr = self.control_attr(control)?;
        self.write16(
            control + CONTROL_ATTR,
            if on { attr | bit } else { attr & !bit },
        )
    }

    /// `Int16 CtlGetValue(const ControlType *controlP)`: whether it is on,
    /// a button's never set [measured: case:forms#controls].
    pub(super) fn ctl_get_value(&mut self) -> Answer {
        let on = self.control_attr(self.arg32(0)?)? & ON != 0;
        self.cpu.registers.d[0] = u32::from(on);
        Ok(())
    }

    /// `void CtlSetValue(ControlType *controlP, Int16 newValue)`: on for
    /// any but nought, so 7 is got as 1 [measured: case:forms#controls].
    pub(super) fn ctl_set_value(&mut self) -> Answer {
        let control = self.arg32(0)?;
        let value = self.arg16(4)?;
        self.set_control_value(control, value != 0)
    }

    /// A control turned on or off, and drawn again only if that changes it:
    /// one set as it was draws nothing [measured: case:dategoto#chosen, the
    /// Date Book's week view's push button set again after `SelectDay`]. A
    /// push button is inverted, not drawn again: `FrmSetControlGroupSelection`
    /// of one over black inverts it to white [measured: case:drawover#middle
    /// on], as `CtlSetValue` inverts Mail's (`control_entered`).
    fn set_control_value(&mut self, control: u32, on: bool) -> Answer {
        if (self.control_attr(control)? & ON != 0) == on {
            return Ok(());
        }
        self.set_control_attr(control, ON, on)?;
        self.show_control_value(control)
    }

    /// A control shown turned on or off, where it is drawn: a check box's
    /// box alone, not its label; any other inverted, within its frame's
    /// corners a button [read out: Palm III ROM 3.0 +$39544; measured:
    /// case:drawelsewhere#CtlSetValue].
    fn show_control_value(&mut self, control: u32) -> Answer {
        let attr = self.control_attr(control)?;
        if attr & DRAWN == 0 {
            return Ok(());
        }
        let bounds = self.rect_at(control + 2)?;
        match self.byte(control + CONTROL_STYLE)? {
            CHECKBOX => self.draw_mark(bounds, attr & ON != 0),
            BUTTON | REPEATING_BUTTON => {
                let corner = self.control_frame(control)? >> 8;
                self.rectangle_in_draw(bounds, corner, Mode::Invert)
            }
            _ => self.rectangle_in_draw(bounds, 0, Mode::Invert),
        }
    }

    /// A check box's box, as it is on or off, in a control's bounds.
    fn draw_mark(&mut self, [left, top, width, height]: [i32; 4], on: bool) -> Answer {
        // Drawn within the control, of no width not at all [read out: Palm
        // III ROM 3.0 +$38B2C; measured: case:newforms#drawn].
        if width <= 0 {
            return Ok(());
        }
        let mark = [u8::from(on)];
        let (box_wide, box_line) = Self::measured(CHECK_FONT, &mark)?;
        let glyph = (left, top + (height - box_line) / 2);
        let rows = [left, top, width.max(box_wide), height];
        self.draw_text_within(rows, CHECK_FONT, &mark, glyph, Ink::Paint)
    }

    /// `Int16 FrmGetControlValue(const FormType *formP, UInt16
    /// controlID)`, which is the object's index.
    pub(super) fn frm_get_control_value(&mut self) -> Answer {
        let form = self.form_or_deleted()?;
        let (_, control) = self.object(form, self.arg16(4)?)?;
        let on = self.control_attr(control)? & ON != 0;
        self.cpu.registers.d[0] = u32::from(on);
        Ok(())
    }

    /// `void FrmSetControlValue(const FormType *formP, UInt16 controlID,
    /// Int16 newValue)`, whose id is the object's index.
    pub(super) fn frm_set_control_value(&mut self) -> Answer {
        let form = self.form_arg()?;
        let (_, control) = self.object(form, self.arg16(4)?)?;
        let value = self.arg16(6)?;
        self.set_control_value(control, value != 0)
    }

    /// `void FrmSetControlGroupSelection(const FormType *formP, UInt8
    /// groupNum, UInt16 controlID)`: the first of the group on turned off,
    /// no other, and that one turned on, of whichever group [read out: Palm
    /// III ROM 3.0 +$3DF10; measured: case:objhide#two on, #of another
    /// group].
    pub(super) fn frm_set_control_group_selection(&mut self) -> Answer {
        let form = self.form_arg()?;
        let group = self.byte(self.cpu.registers.sp() + 4)?;
        let id = self.arg16(6)?;
        let mut on = None;
        let mut chosen = None;
        for (_, control) in self.controls(form)? {
            if on.is_none()
                && self.byte(control + CONTROL_GROUP)? == group
                && self.control_attr(control)? & ON != 0
            {
                on = Some(control);
            }
            if chosen.is_none() && self.read16(control)? == id {
                chosen = Some(control);
            }
        }
        if let Some(control) = on.filter(|_| on != chosen) {
            self.set_control_value(control, false)?;
        }
        chosen.map_or(Ok(()), |control| self.set_control_value(control, true))
    }

    /// `UInt16 FrmGetControlGroupSelection(const FormType *formP, UInt8
    /// groupNum)`: the index of the group's control that is on
    /// [measured: case:forms#controls], else 255 [measured: case:taps].
    pub(super) fn frm_get_control_group_selection(&mut self) -> Answer {
        // Of a form deleted, as it was: Pikoban's options, asked for once
        // they are closed [measured: case:corpus/pikobanoptions].
        let form = self.form_or_deleted()?;
        let group = self.byte(self.cpu.registers.sp() + 4)?;
        let mut selected = 0xFF;
        for (index, control) in self.controls(form)? {
            if self.byte(control + CONTROL_GROUP)? == group && self.control_attr(control)? & ON != 0
            {
                selected = u32::from(index);
                break;
            }
        }
        self.cpu.registers.d[0] = selected;
        Ok(())
    }

    /// `const Char *CtlGetLabel(const ControlType *controlP)`.
    pub(super) fn ctl_get_label(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.read32(self.arg32(0)? + CONTROL_TEXT)?;
        Ok(())
    }

    /// `void CtlSetLabel(ControlType *controlP, const Char *newLabel)`: the
    /// label, not copied; a selector trigger as wide as it and 4 more
    /// [measured: case:forms#controls, "Chosen" 29 wide and the trigger
    /// 33].
    pub(super) fn ctl_set_label(&mut self) -> Answer {
        let control = self.arg32(0)?;
        let label = self.arg32(4)?;
        self.set_label(control, label)
    }

    /// A selector trigger is made as wide as its label and 4, made odd:
    /// "Chosen", 29, in 33, and "None", 21, in 25, but "Thu 1/1/98", 48,
    /// in 53 [measured: case:forms#relabelled, case:datedetails, the Date
    /// Book's Details]; a popup trigger as its label and 17 [measured:
    /// case:category#labels]; a checkbox as its label and its box and 7;
    /// each with its anchored edge kept, and what is left of its place at
    /// the other erased where it is narrower, no label a pixel wider than
    /// an empty one [read out: Palm III ROM 3.0 +$38EB4; measured:
    /// case:ctllabel].
    pub(super) fn set_label(&mut self, control: u32, label: u32) -> Answer {
        self.write32(control + CONTROL_TEXT, label)?;
        let style = self.byte(control + CONTROL_STYLE)?;
        let attr = self.control_attr(control)?;
        let shown = attr & (DRAWN | USABLE) == DRAWN | USABLE;
        if let SELECTOR_TRIGGER | POPUP_TRIGGER | CHECKBOX = style {
            let text = if label == 0 {
                0
            } else {
                let text = self.string(label)?;
                Self::measured(self.byte(control + 17)?, &text)?.0 - 1
            };
            let wide = match style {
                SELECTOR_TRIGGER => (text + 5) | 1,
                POPUP_TRIGGER => text + 18,
                _ => text + Self::measured(CHECK_FONT, &[1])?.0 + 8,
            };
            let [left, top, was, tall] = self.rect_at(control + 2)?;
            let mut rest = if attr & LEFT_ANCHOR == 0 {
                self.write16(control + 2, (left + was - wide) as u16)?;
                [left, top, was - (wide - 15), tall]
            } else {
                [left + wide - 3, top, was - (wide - 3), tall]
            };
            self.write16(control + 6, wide as u16)?;
            if !shown {
                return Ok(());
            }
            if rest[2] > 0 {
                if style == SELECTOR_TRIGGER {
                    rest = [rest[0] - 1, rest[1] - 1, rest[2] + 2, rest[3] + 2];
                }
                self.rectangle_in_draw(rest, 0, Mode::Erase)?;
            }
            return self.draw_control(control);
        }
        // Another's bounds alone erased, square, its frame left, and it
        // drawn [read out: Palm III ROM 3.0 +$38FA2, `CtlSetLabel`]: Power
        // Converter Pro's buttons relabelled keep the title's line by
        // their frames' corners [measured: case:corpus/pconvpro#first].
        // One not usable is left as it was [measured: case:ctlunusable].
        if !shown {
            return Ok(());
        }
        let bounds = self.rect_at(control + 2)?;
        self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
        self.draw_control(control)?;
        Ok(())
    }

    /// A control drawn erased, and not drawn; one not usable, or not
    /// drawn, left as it is [read out: Palm III ROM 3.0 +$38CBC; measured:
    /// case:ctlhide].
    fn erase_drawn_control(&mut self, control: u32) -> Answer {
        if self.control_attr(control)? & (DRAWN | USABLE) != DRAWN | USABLE {
            return Ok(());
        }
        self.erase_control(control)?;
        self.set_control_attr(control, DRAWN, false)
    }

    /// `void CtlEraseControl(ControlType *controlP)`: a control drawn,
    /// erased with the pixel about it where it has a frame, and not drawn
    /// [measured: case:dateprefs#chosen, the Date Book's sound trigger
    /// relabelled].
    pub(super) fn ctl_erase_control(&mut self) -> Answer {
        let control = self.arg32(0)?;
        self.erase_drawn_control(control)
    }

    /// `void CtlDrawControl(ControlType *controlP)`: drawn as the form
    /// draws it [measured: case:dateprefs#chosen], but in the window
    /// drawing is set to, whichever that is and with no form active too,
    /// as every control, list, field, label and title is drawn, erased or
    /// changed [measured: case:drawelsewhere].
    pub(super) fn ctl_draw_control(&mut self) -> Answer {
        let control = self.arg32(0)?;
        self.draw_control(control)?;
        Ok(())
    }

    /// `void CtlShowControl(ControlType *controlP)`: usable, and drawn in
    /// the active form at once, drawn or not, as `CtlDrawControl` draws
    /// it; shown again, drawn again [measured: case:ctlshow].
    pub(super) fn ctl_show_control(&mut self) -> Answer {
        self.show_control(self.arg32(0)?)
    }

    fn show_control(&mut self, control: u32) -> Answer {
        self.set_control_attr(control, USABLE, true)?;
        self.draw_control(control)?;
        Ok(())
    }

    /// `void CtlHideControl(ControlType *controlP)`: not usable, and
    /// erased where it was drawn, as `CtlEraseControl` erases it
    /// [measured: case:ctlshow].
    pub(super) fn ctl_hide_control(&mut self) -> Answer {
        self.hide_control(self.arg32(0)?)
    }

    fn hide_control(&mut self, control: u32) -> Answer {
        self.erase_drawn_control(control)?;
        self.set_control_attr(control, USABLE, false)
    }

    /// `Boolean CtlEnabled(const ControlType *controlP)`.
    pub(super) fn ctl_enabled(&mut self) -> Answer {
        let enabled = self.control_attr(self.arg32(0)?)? & ENABLED != 0;
        self.cpu.registers.d[0] = u32::from(enabled);
        Ok(())
    }

    /// `void CtlSetEnabled(ControlType *controlP, Boolean usable)`: drawn
    /// no differently [measured: case:forms#shown]; by its argument's
    /// lowest bit, as others that set a bit [read out: +$38DF4].
    pub(super) fn ctl_set_enabled(&mut self) -> Answer {
        let control = self.arg32(0)?;
        let on = self.byte(self.cpu.registers.sp() + 4)? & 1 != 0;
        self.set_control_attr(control, ENABLED, on)
    }

    /// `void CtlSetUsable(ControlType *controlP, Boolean usable)`: the
    /// usable bit alone, nothing drawn or erased. Made usable, a control
    /// hidden is drawn with its form [measured: case:hotsync#launch,
    /// HotSync's "Enter phone #"]; made not usable, its form drawn passes
    /// it over, so one drawn stays as it was [measured: case:forms#shown,
    /// case:ctlshow#second form drawn, Patience's New Game without its
    /// Cancel].
    pub(super) fn ctl_set_usable(&mut self) -> Answer {
        let control = self.arg32(0)?;
        let usable = self.byte(self.cpu.registers.sp() + 4)? & 1 != 0;
        self.set_control_attr(control, USABLE, usable)
    }

    /// `void FrmHideObject(FormType *formP, UInt16 objIndex)`: not usable.
    pub(super) fn frm_hide_object(&mut self) -> Answer {
        self.object_usable(false)
    }

    /// `void FrmShowObject(FormType *formP, UInt16 objIndex)`: usable.
    pub(super) fn frm_show_object(&mut self) -> Answer {
        self.object_usable(true)
    }

    fn object_usable(&mut self, usable: bool) -> Answer {
        let form = self.form_arg()?;
        let index = self.arg16(4)?;
        self.set_object_usable(form, index, usable)
    }

    pub(super) fn set_object_usable(&mut self, form: u32, index: u16, usable: bool) -> Answer {
        let (kind, at) = self.object(form, index)?;
        if kind == CONTROL && !usable {
            // A control hidden is erased; a list is not
            // [measured: case:forms#shown].
            self.erase_drawn_control(at)?;
        }
        // A label shown, hidden: the rectangle its lines take erased
        // [measured: case:mailsync#filter, Mail's HotSync Options; its
        // trace: `FrmHideObject`, `WinEraseRectangle`].
        if kind == LABEL
            && !usable
            && self.read16(at + 6)? & USABLE != 0
            && self.read16(form + ATTR)? & VISIBLE != 0
        {
            self.erase_label(at)?;
        }
        // A field of a form drawn, hidden: erased, and the focus taken from
        // it where it has it, the form's still on it [read out: Palm III
        // ROM 3.0 +$3DA92; measured: case:showfocus].
        if kind == FIELD && !usable && self.read16(form + ATTR)? & VISIBLE != 0 {
            self.erase_field(at)?;
            if self.read16(form + FOCUS)? == index {
                self.focus_field(None, Some(at))?;
            }
        }
        let offset = match kind {
            CONTROL => CONTROL_ATTR,
            FIELD => 10,
            LABEL => 6,
            BITMAP => {
                // A bitmap hidden that was not usable, as the Address
                // Book's record view hides its own [measured:
                // case:address#view]. One drawn, hidden, is erased and left
                // usable: the form drawn again draws it [measured:
                // case:hidebitmap, as Salvo hides its ships'].
                if !usable
                    && self.read16(at)? & USABLE != 0
                    && self.read16(form + ATTR)? & VISIBLE != 0
                {
                    let bounds = self.object_bounds(form, index)?;
                    self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
                    return Ok(());
                }
                0
            }
            // A list hidden is drawn all the same [measured:
            // case:forms#shown]; it, a table, a gadget and a scroll bar
            // left as they are [measured: case:objhide].
            _ => return Ok(()),
        };
        let attr = self.read16(at + offset)?;
        self.write16(
            at + offset,
            if usable {
                attr | USABLE
            } else {
                attr & !USABLE
            },
        )?;
        if usable && self.read16(form + ATTR)? & VISIBLE != 0 {
            self.draw_object(form, kind, at)?;
            // The field the form's focus is on takes it again, its
            // insertion point drawn [read out: Palm III ROM 3.0 +$3DBB2;
            // measured: case:showfocus].
            if kind == FIELD && self.read16(form + FOCUS)? == index {
                self.focus_field(Some(at), None)?;
                self.shift_if_empty(at)?;
            }
        }
        Ok(())
    }
}

impl Engine {
    /// A label's lines erased, as wide as the widest.
    fn erase_label(&mut self, at: u32) -> Answer {
        let (x, y) = (self.read16(at + 2)? as i16, self.read16(at + 4)? as i16);
        let text = self.string(self.read32(at + 10)?)?;
        let font = self.byte(at + 8)?;
        let (_, line) = Self::measured(font, b"")?;
        let mut wide = 0;
        let mut lines = 0;
        for part in text.split(|&byte| byte == b'\r') {
            wide = wide.max(Self::measured(font, part)?.0);
            lines += 1;
        }
        self.rectangle_in_draw([i32::from(x), i32::from(y), wide, lines * line], 0, Mode::Erase)?;
        Ok(())
    }

    /// `Err FrmActiveState(FormActiveStateType *stateP, Boolean save)`: the
    /// insertion point, on or not and where, and the active form, or with
    /// none the draw and active windows, kept or put back; its first byte
    /// 0x55 [read out: Palm III ROM 3.0 +$403AA; measured:
    /// case:corpus/loderunnerstate].
    pub(super) fn frm_active_state(&mut self) -> Answer {
        const KEPT: u8 = 0x55;
        let state = self.arg32(0)?;
        let save = self.byte(self.cpu.registers.sp() + 4)? != 0;
        if state == 0 {
            return fatal("Form.c", 4923, "null ptr arg");
        }
        if save {
            let (enabled, (x, y)) = self.insertion_kept();
            self.write(state, &[KEPT, u8::from(enabled)])?;
            self.write16(state + 6, x as u16)?;
            self.write16(state + 8, y as u16)?;
            self.write32(state + 2, self.forms.active)?;
            if self.forms.active == 0 {
                self.win_get_draw_window()?;
                self.write32(state + 10, self.cpu.registers.a[0])?;
                self.win_get_active_window()?;
                self.write32(state + 14, self.cpu.registers.a[0])?;
            }
        } else {
            if self.byte(state)? != KEPT {
                return fatal("Form.c", 4952, "invalid state passed");
            }
            self.insertion_locate((self.read16(state + 6)? as i16, self.read16(state + 8)? as i16))?;
            let form = self.read32(state + 2)?;
            if form == 0 {
                self.with_arguments(&self.read32(state + 10)?.to_be_bytes(), Self::win_set_draw_window)?;
                self.with_arguments(&self.read32(state + 14)?.to_be_bytes(), Self::win_set_active_window)?;
            } else {
                self.with_arguments(&form.to_be_bytes(), Self::frm_set_active_form)?;
            }
            self.insertion_enable(self.byte(state + 1)? != 0)?;
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `FormType *FrmGetFormPtr(UInt16 formId)`: the form of that id
    /// loaded, the latest; none, nil.
    pub(super) fn frm_get_form_ptr(&mut self) -> Answer {
        let id = self.arg16(0)?;
        let mut found = 0;
        for &(form, _) in &self.forms.open {
            if self.read16(form + FORM_ID)? == id {
                found = form;
                break;
            }
        }
        self.cpu.registers.a[0] = found;
        Ok(())
    }

    /// `void FrmCopyTitle(FormType *formP, const Char *newTitle)`: copied
    /// over the title the form has, its room not checked; on a form drawn,
    /// drawn as `FrmSetTitle` draws it [measured: case:dategoto#chosen, the
    /// Date Book's week view; case:titlecalls]. A form with no title is
    /// left.
    pub(super) fn frm_copy_title(&mut self) -> Answer {
        let (form, title) = (self.form_arg()?, self.arg32(4)?);
        let mut text = self.string(title)?;
        text.push(0);
        for index in 0..self.object_count(form)? {
            if let (TITLE, at) = self.object(form, index)? {
                let to = self.read32(at + 8)?;
                let old = self.string(to)?;
                self.write(to, &text)?;
                self.retitle(form, at, &old)?;
            }
        }
        Ok(())
    }
}

impl Engine {
    /// `UInt16 FrmDoDialog(FormType *formP)`: the form made active and
    /// drawn, and the pen waited for until it is lifted on a button,
    /// whose id is the answer; the dialog erased and the form active
    /// before made so again [measured: case:memodelete#launch, Memo Pad's
    /// Delete Memo; case:memofont#launch]. A push button tapped is turned
    /// on, its group's others off; a tap on another control is not
    /// measured; one on nothing is taken whole. The Applications button
    /// ends it as its default button, and the `appStopEvent` it makes is
    /// queued for the program [measured: case:fontstop, To Do's Select
    /// Font, its trace: `SysUIAppSwitch`, then `EvtAddEventToQueue`]. A
    /// form with a handler gives it every event first, one it takes gone no
    /// further, a button's `ctlSelectEvent` too [measured:
    /// case:dialoghandler].
    pub(super) fn frm_do_dialog(&mut self) -> Answer {
        let form = self.form_arg()?;
        // The loop itself run, for its handler, or a table's routines, the
        // program's own code, to be called from; the system's own dialogs
        // are done by `do_dialog`.
        let was = self.forms.active;
        let insertion = self.insertion_kept();
        self.leave_for_dialog()?;
        self.make_form_active(form, true)?;
        let resume = self.cpu.registers.pc;
        self.forms.waiting.push(Waiting::Dialog { resume, form, was, insertion });
        self.call(super::DIALOG_LOOP, &[form])
    }

    /// A dialog ended: it erased, the bits behind it put back, before the
    /// form before is made active again [measured: case:memofont#launch,
    /// its trace: `FrmEraseForm`, `WinRestoreBits`, `FrmSetActiveForm`],
    /// and the button chosen answered. Its window is active at the
    /// next `EvtGetEvent` where `later`.
    fn dialog_ended(
        &mut self,
        form: u32,
        (was, later): (u32, bool),
        insertion: (bool, (i16, i16)),
        chosen: u16,
    ) -> Answer {
        self.erase_form(form)?;
        // Where the insertion point was, and only then the form, whose
        // field with the focus has it again, wherever it was put since
        // [read out: Palm III ROM 3.0 +$40410, +$40420; measured:
        // case:insptalert].
        let (enabled, at) = insertion;
        self.insertion_locate(at)?;
        if was != 0 {
            self.make_form_active(was, later)?;
        }
        self.insertion_enable(enabled)?;
        self.cpu.registers.d[0] = u32::from(chosen);
        Ok(())
    }

    pub(super) fn do_dialog(&mut self, form: u32) -> Answer {
        self.queued_events_taken();
        let was = self.forms.active;
        let insertion = self.insertion_kept();
        // The menu let go of, to be loaded again for the form after
        // [measured: case:memofont#launch, its trace].
        self.leave_for_dialog()?;
        self.make_form_active(form, false)?;
        let waiting = self.forms.waiting.len();
        // Drawn in the time `FrmDrawForm` takes [measured:
        // case:dialogblink], where it is not shown already [read out:
        // +$3F238; measured: case:corpus/qmat131dkeys, its trace].
        if self.read16(form + ATTR)? & VISIBLE == 0 {
            self.cpu.cycles += self.form_clocks(form)? as u64;
            self.draw_form(form)?;
        }
        if self.forms.waiting.len() != waiting {
            return fault("FrmDoDialog of a form whose drawing calls the program: not measured");
        }
        // A field given the focus before is given it again, now drawn,
        // and Graffiti's shift set for it [measured: case:memocatedit#named,
        // the shift's arrow; its trace: `FrmDrawForm`, `FrmSetFocus`,
        // `FldGrabFocus`, `GrfSetState`].
        if let Some(field) = self.focused_field(form)?
            && !self.has_focus(field)?
        {
            let focus = self.read16(form + FOCUS)?;
            self.write16(form + FOCUS, NO_ID)?;
            self.set_focus(form, focus)?;
            self.shift_if_empty(field)?;
        }
        let Waited::Button(chosen) = self.dialog_wait(form, None)? else {
            return fault("a dialog waited on with no rectangle, a tap in it");
        };
        // The window events of its opening its own loop has taken
        // [measured: case:findleft].
        self.events_taken_by_dialog();
        self.dialog_ended(form, (was, false), insertion, chosen)
    }

    /// A dialog drawn waited on until one of its buttons is tapped, or the
    /// pen comes down in the rectangle given, keys typed into its field
    /// with the focus.
    pub(super) fn dialog_wait(&mut self, form: u32, within: Option<[i32; 4]>) -> Result<Waited, Stop> {
        self.wakeup_taken();
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        let (chosen, point) = loop {
            // The program asked to stop, the keyboard over the dialog left
            // so: it ends as by its default button [measured:
            // case:findmenu#after].
            if self.stop_queued() {
                return Ok(Waited::Button(self.read16(form + DEFAULT_BUTTON)?));
            }
            if self.dialog_woken()? {
                continue;
            }
            // "Command:" going before what comes next, the pictures due
            // before it taken first [measured: case:findcommand#timeout].
            self.read_pen_requests();
            // With no insertion point to turn, as in a field whose text is
            // selected, asleep [measured: case:corpus/todoplusedit].
            if !self.inspt.enabled {
                self.keys_slept_through(-1);
            }
            if let (Some(until), Some((_, next))) = (self.status_until(), self.next_coming())
                && until < next
            {
                self.pictures_until(Some(until.saturating_sub(1)))?;
                self.woken_at(until);
                self.take_status()?;
                continue;
            }
            self.pictures_later()?;
            if self.dialog_typed(form)? {
                continue;
            }
            // The menu closed as the button goes down, the insertion point
            // turning from then [measured: case:menupage#find, up].
            if self.menu_showing()? && self.scroll_button_down() {
                self.menu_left_by_key()?;
            }
            if let Some(key) = self.button_next() {
                if let Some(waited) = self.dialog_button(form, key)? {
                    return Ok(waited);
                }
                continue;
            }
            if self.writing_later(true)? {
                if let Some(waited) = self.dialog_written(form)? {
                    return Ok(waited);
                }
                continue;
            }
            let (x, y) = self.tap_later()?;
            if self.dialog_menu(form, (x, y))? {
                continue;
            }
            // A tap after the command stroke: "Command:" taken away, and
            // the tap taken as any is [measured: case:findcommand2#tapped,
            // #cancel].
            if self.command_waits()? {
                self.take_status()?;
            }
            let point = (i32::from(x) - left, i32::from(y) - top);
            // In a field, as in any form's: its focus taken, and the
            // insertion point's blink begun again as the pen lifts
            // [measured: case:findcommand2#tapped, its trace].
            if let Some(field) = self.field_tapped_at(form, point)? {
                self.field_entered(form, field, point)?;
                continue;
            }
            // In the rectangle given, the pen left to the caller to follow.
            if within.is_some_and(|within| Self::contains(within, point)) {
                return Ok(Waited::Within(point));
            }
            // Outside its window, or in it on none of its controls: the
            // pen not followed, and the insertion point turning still
            // while it is down [measured: case:findoutside].
            if y < 160 && !self.dialog_follows(form, point)? {
                self.blink_until_lifted()?;
            }
            self.dialog_held(form, point)?;
            // The Calculator's button as well [measured: case:hotsyncabout,
            // HotSync's About ended so].
            // The silkscreen's Find is done with here as well, not left to
            // the program after [measured: case:corpus/wwalk310].
            let leaves = self.button_leaves(x, y);
            if super::system::on_button(x, y) {
                self.take_pen_up();
            }
            if leaves == Some(false) {
                continue;
            }
            if leaves == Some(true) {
                // Its menu, open, is let go of with the dialog, once that
                // is erased: the bits behind the menu, the dialog's top in
                // them, back over the form [measured: case:findmenuleft].
                self.left_by_button(x, y)?;
                break (self.read16(form + DEFAULT_BUTTON)?, point);
            }
            // The title's "i", where the form has help: its Tips
            // [measured: case:formhelp#long tips].
            let help = self.read16(form + HELP)?;
            if help != 0 && on_help(self.window_rectangles(form)?.0[2], point) {
                self.help(help)?;
                continue;
            }
            if let Some(chosen) = self.dialog_control_at(form, point)? {
                break (chosen, point);
            }
        };
        self.set_last_point((point.0 as i16, point.1 as i16));
        Ok(Waited::Button(chosen))
    }

    /// Graffiti written, into the field with the focus, as
    /// `SysHandleEvent` takes it [measured: case:memocatwrite#named,
    /// Ni written, its N a capital].
    fn dialog_written(&mut self, form: u32) -> Result<Option<Waited>, Stop> {
        let field = self.focused_field(form)?;
        while let Some([key, _, modifiers]) = self.dequeue_key() {
            // "abc" or "123": the keyboard, over the dialog
            // [measured: case:dialogkeyboard#keyboard, #numbers].
            if let Some(kind) = keyboard_opens(key)
                && modifiers == 0x0008
                && field.is_some()
            {
                self.keyboard(kind)?;
                continue;
            }
            // "abc" or "123" with no field, dropped, no keyboard
            // opened, then or after [measured:
            // case:memodetailswrite#abc, #123, #closed].
            if keyboard_opens(key).is_some() && modifiers == 0x0008 {
                continue;
            }
            // The command stroke with no field, dropped, nothing
            // shown, and the letter after it dropped as any is
            // [measured: case:memodetailswrite#command, #commandi].
            if key == 0x0106 && modifiers == 0 && field.is_none() {
                continue;
            }
            // The stroke to the field before, dropped [measured:
            // case:dialogfields].
            if key == PREV_FIELD_KEY && !self.command_waits()? {
                self.menu_left_by_key()?;
                continue;
            }
            // The command stroke with a field: "Command:" shown,
            // and the letter or backspace after it, no shortcut of the
            // dialog's menu, taking it away, dropped [measured:
            // case:findcommand#command, #commandn,
            // case:findcommand2#back]. A shortcut's, its item done to the
            // field [measured: case:findshortcut].
            // With the menu open, it closes that, as any key [read out:
            // +$43888; measured: case:dialogmenu#command].
            if key == 0x0106 && modifiers == 0 {
                if self.menu_showing()? {
                    self.menu_left_by_key()?;
                } else {
                    self.show_command()?;
                }
                continue;
            }
            // A hard button's key, queued: as the button is taken;
            // and the silkscreen's Find.
            if modifiers & 0x0008 != 0 && [PAGE_UP_KEY, PAGE_DOWN_KEY, FIND_KEY, super::events::HARD_KEYS].contains(&key) {
                if let Some(waited) = self.dialog_button(form, key)? {
                    return Ok(Some(waited));
                }
                continue;
            }
            // A stroke up the display, and what it is taken for.
            if modifiers == 0x0008 && self.dialog_system_key(key)? {
                continue;
            }
            if modifiers != 0 && key != PREV_FIELD_KEY {
                return fault(format!("a command, {key:#x}, written in a dialog: not measured"));
            }
            self.menu_left_by_key()?;
            if self.command_waits()? {
                // Return too is dropped, and the stroke to the field
                // before [measured: case:findcommand3].
                if let Some(item) = self.dialog_shortcut(key)? {
                    self.dialog_item(form, item)?;
                }
                continue;
            }
            // With no field, a character dropped, nor given to the
            // form after [measured: case:memodetailswrite, i and 1
            // in Memo Pad's Details].
            if let Some(field) = field {
                self.field_key(field, key)?;
            }
        }
        Ok(None)
    }

    /// A tap in a dialog that its menu takes: the silkscreen's Menu opens
    /// it, where the form has one, and with it open the tap is the menu's,
    /// an item chosen done to the field with the focus, Keyboard too
    /// [measured: case:findmenu].
    fn dialog_menu(&mut self, form: u32, point: (i16, i16)) -> Result<bool, Stop> {
        let queued = self.events.queue.len();
        // The silkscreen's other buttons are not the menu's, which stays
        // [measured: case:menupage#find, find].
        if super::system::on_button(point.0, point.1) && !super::system::on_menu(point.0, point.1) {
            return Ok(false);
        }
        // The bar left alone, the pen down off it is in the window under it,
        // made active, and the menu closes [read out: +$32E58, +$437EA;
        // measured: case:corpus/wwalk311, case:corpus/wwalk309].
        if self.menu_showing()? {
            self.pen_into_window(point)?;
        }
        if !self.menu_tapped(point)? {
            return Ok(false);
        }
        // Closed by the pen put down off it, which nothing follows: the
        // insertion point turns on [measured: case:corpus/kbmenuwrite].
        if !self.menu_showing()? {
            self.blink_until_lifted()?;
        }
        self.track_pen();
        let chosen = (queued..self.events.queue.len())
            .find(|&index| self.events.queue[index][..2] == MENU_EVENT.to_be_bytes());
        let Some(event) = chosen.and_then(|index| self.events.queue.remove(index)) else {
            return Ok(true);
        };
        self.dialog_item(form, u16::from_be_bytes([event[8], event[9]]))?;
        Ok(true)
    }

    /// An item of a dialog's menu done to the field with the focus.
    fn dialog_item(&mut self, form: u32, item: u16) -> Answer {
        let item = self.keyboard_item(form, item)?;
        if let Some(field) = self.focused_field(form)?
            && !self.edit_menu_command(field, item)?
        {
            return fault(format!("a dialog's menu's item {item}: not measured"));
        }
        Ok(())
    }

    /// An item of the system's Edit menu, the last two the keyboard and
    /// Graffiti's strokes: whether it was one of them [read out: Palm III
    /// ROM 3.0 +$3E37E to +$3E40C; measured: case:corpus/wwalk411, Expense's
    /// Receipt Details, a form of the program's own].
    fn edit_menu_command(&mut self, field: u32, item: u16) -> Result<bool, Stop> {
        match item {
            EDIT_KEYBOARD => self.keyboard(DEFAULT_KEYBOARD)?,
            EDIT_GRAFFITI => self.graffiti_help(0xFF)?,
            _ => return self.field_edit_command(field, item),
        }
        Ok(true)
    }

    /// The keys queued, taken.
    pub(super) fn keys_queued(&mut self) -> Vec<[u16; 3]> {
        std::iter::from_fn(|| self.dequeue_key()).collect()
    }

    /// What comes next for a dialog that has no field: the pictures due
    /// taken, and a tap, or the keys a hard button or Graffiti makes.
    fn dialog_next(&mut self) -> Result<Next, Stop> {
        // Keys queued already come first [measured: case:timetyped].
        // And those in events the program queued before them, as the Date
        // Book queues the digit written that it opens Set Time for
        // [measured: case:timequeued].
        let mut queued = self.key_events_queued();
        queued.extend(self.keys_queued());
        if !queued.is_empty() {
            return Ok(Next::Keys(queued));
        }
        if self.dialog_left_over()? {
            return Ok(Next::Left);
        }
        // Keys typed [measured: case:dialogkeys].
        while self.keys_typed()? {
            let typed = self.keys_queued();
            if !typed.is_empty() {
                return Ok(Next::Keys(typed));
            }
        }
        self.pictures_later()?;
        if let Some(key) = self.button_next() {
            return Ok(Next::Keys(vec![[key, 0, 0x0008]]));
        }
        if self.writing_later(true)? {
            return Ok(Next::Keys(self.keys_queued()));
        }
        self.tap_later().map(|(x, y)| Next::Tap(x, y))
    }

    /// Whether keys hold the first hard button's, whose program is asked
    /// for: the dialog then ends, `appStopEvent` queued, and the key as
    /// the button is let go comes to the program [measured:
    /// case:pickerkeys]. The running program's own, dropped as any key is.
    fn picker_left(&mut self, keys: &[[u16; 3]]) -> Result<bool, Stop> {
        const HARD: u16 = super::events::HARD_KEYS;
        let pressed = keys.iter().any(|&[key, _, modifiers]| key == HARD && modifiers & 0x0008 != 0);
        if pressed {
            // The key's event has the pen's point, where it last was, in the
            // dialog's window, as the window events of its leaving say after
            // [measured: case:buttonover#help, #keyboard].
            self.pen_here()?;
        }
        Ok(pressed && self.hard_button(0)?)
    }

    /// Set Date or Set Time over: its own loop has taken the window events
    /// so far, an alert's over it among them [measured: case:alarmover1];
    /// those of its leaving say where the pen was last in its window, by a
    /// tap or as a key ended it [measured: case:buttonover2#day, #time].
    fn picker_done(&mut self, point: Option<(i32, i32)>) -> Answer {
        self.events_taken_by_dialog();
        match point {
            Some((x, y)) => self.set_last_point((x as i16, y as i16)),
            None => _ = self.pen_here()?,
        }
        Ok(())
    }

    /// Keys the host types, into the field with the focus, when they come
    /// before what is written: whether any did [measured:
    /// case:findcommand2#typed; case:memocatedit#named, a category's
    /// name].
    fn dialog_typed(&mut self, form: u32) -> Result<bool, Stop> {
        let Some(field) = self.focused_field(form)? else {
            // With none, dropped [measured: case:dialogkeys].
            let typed = self.keys_typed()?;
            if typed {
                self.keys_queued();
            }
            return Ok(typed);
        };
        let Some(text) = self.keys_next()? else {
            return Ok(false);
        };
        // Queued, then taken one by one: a key handled sees the rest still
        // waiting [measured: case:memocatmerge#typed, its trace:
        // `EvtKeyQueueEmpty`].
        for byte in text {
            self.enqueue_key([u16::from(byte), 0, 0]);
        }
        while let Some([key, _, _]) = self.dequeue_key() {
            self.field_key(field, key)?;
        }
        Ok(true)
    }

    /// The form's field that takes a tap at a point of its window.
    fn field_tapped_at(&self, form: u32, point: (i32, i32)) -> Result<Option<u32>, Stop> {
        for index in 0..self.object_count(form)? {
            let (kind, at) = self.object(form, index)?;
            if kind == FIELD && self.field_usable_at(at, point)? {
                return Ok(Some(at));
            }
        }
        Ok(None)
    }

    /// A form's field tapped: the form's focus on it, the pen followed
    /// until it lifts, and the insertion point put there or the text
    /// dragged over selected.
    fn field_entered(&mut self, form: u32, field: u32, point: (i32, i32)) -> Answer {
        self.pen_in_focused(field)?;
        // One without the focus has its insertion point put there first,
        // turned on once, there, its blink counted from then [measured:
        // case:corpus/fiveohontaps, its trace].
        let given = !self.has_focus(field)?;
        if given {
            self.insertion_put(field, point)?;
        }
        for index in 0..self.object_count(form)? {
            if self.object(form, index)? == (FIELD, field) {
                self.set_focus(form, index)?;
            }
        }
        // Graffiti's shift set for it, a program's caps lock off [measured:
        // case:corpus/flipfivekeys, its trace: `FldGrabFocus`,
        // `GrfSetState`].
        if given {
            self.shift_if_empty(field)?;
        }
        let since = self.insertion_since();
        self.field_pressed(field, point)?;
        if given {
            self.insertion_counted(since);
        }
        if self.made_fully_visible(field)? {
            return Ok(());
        }
        self.field_followed(field, point)
    }

    /// A hard button in a dialog: the page keys dropped [measured:
    /// case:findpage#up, #down]; Date Book's, the dialog ended as by its
    /// default button, the key going on to launch Date Book [measured:
    /// case:findbutton, Memo Pad stopped, nothing searched]; the
    /// silkscreen's Find's key, nothing, the dialog left as it is
    /// [measured: case:datepurgefind#find, the Date Book's Purge];
    /// another, not measured.
    fn dialog_button(&mut self, form: u32, key: u16) -> Result<Option<Waited>, Stop> {
        // A scroll button closes the menu showing; the silkscreen's Find
        // leaves it [measured: case:menupage#find, up, #find, find].
        if key == PAGE_UP_KEY || key == PAGE_DOWN_KEY {
            self.menu_left_by_key()?;
        }
        if self.button_ends(key)? {
            return Ok(Some(Waited::Button(self.read16(form + DEFAULT_BUTTON)?)));
        }
        Ok(None)
    }

    /// Whether a hard button's key ends a dialog, the program asked to
    /// stop, and the button's key as it is let go left to it [measured:
    /// case:helpbutton]; the running program's own, dropped.
    pub(super) fn button_ends(&mut self, key: u16) -> Result<bool, Stop> {
        if key == super::events::HARD_KEYS {
            return self.picker_left(&[[key, 0, 0x0008]]);
        }
        if ![FIND_KEY, PAGE_UP_KEY, PAGE_DOWN_KEY].contains(&key) {
            return fault(format!("a dialog given the key {key:#x}: not measured"));
        }
        Ok(false)
    }

    /// Whether a dialog follows the pen put down at a point of its window:
    /// on a control, or on the title's "i".
    fn dialog_follows(&self, form: u32, point: (i32, i32)) -> Result<bool, Stop> {
        for (_, at) in self.controls(form)? {
            let [left, top, width, height] = self.rect_at(at + 2)?;
            if self.control_attr(at)? & USABLE != 0
                && (left..left + width).contains(&point.0)
                && (top..top + height).contains(&point.1)
            {
                return Ok(true);
            }
        }
        // Its title, which follows the pen in a loop of its own [measured:
        // case:titlehold].
        Ok(self.on_title(form, point)?
            || self.read16(form + HELP)? != 0 && on_help(self.window_rectangles(form)?.0[2], point))
    }

    /// The button of a dialog under a point in its window, by its id; a
    /// push button there turned on, its group's others off, a checkbox
    /// turned over, and none answered.
    fn dialog_control_at(&mut self, form: u32, (x, y): (i32, i32)) -> Result<Option<u16>, Stop> {
        for index in 0..self.object_count(form)? {
            let (kind, at) = self.object(form, index)?;
            if kind != CONTROL || self.control_attr(at)? & USABLE == 0 {
                continue;
            }
            let [left, top, width, height] = self.rect_at(at + 2)?;
            if !((left..left + width).contains(&x) && (top..top + height).contains(&y)) {
                continue;
            }
            // Lifted off it, nothing [measured: case:dialogdrag]; nor where
            // a later tap has been made elsewhere, the program late to this
            // one: the pen is where that one left it [read out: Palm III ROM
            // 3.0 +$3930E; measured: case:corpus/di27keys2, its trace].
            let since = self.tap_since().map(|((x, y), _)| (i32::from(x), i32::from(y)));
            if let Some((up_x, up_y)) = since.or_else(|| self.drag_samples().last().copied()) {
                let ([window_left, window_top, _, _], _) = self.window_rectangles(form)?;
                if !Self::contains([left, top, width, height], (up_x - window_left, up_y - window_top)) {
                    return Ok(None);
                }
            }
            match self.byte(at + CONTROL_STYLE)? {
                BUTTON => return Ok(Some(self.read16(at)?)),
                PUSH_BUTTON => {
                    let group = self.byte(at + CONTROL_GROUP)?;
                    for (_, other) in self.controls(form)? {
                        let on = other == at;
                        if (on || group != 0 && self.byte(other + CONTROL_GROUP)? == group)
                            && (self.control_attr(other)? & ON != 0) != on
                        {
                            self.set_control_attr(other, ON, on)?;
                            self.invert_control(other)?;
                        }
                    }
                    return Ok(None);
                }
                // A checkbox turned over, drawn again, the dialog not ended
                // [measured: case:datedelete#unchecked, the Date Book's
                // Delete Event without a backup copy].
                CHECKBOX => {
                    let on = self.control_attr(at)? & ON != 0;
                    self.set_control_attr(at, ON, !on)?;
                    self.redraw_control(at, false)?;
                    return Ok(None);
                }
                // A popup trigger: its list, and the item chosen its
                // label, the dialog not ended [measured:
                // case:datepurgepopup#list, #chosen, the Date Book's Purge].
                POPUP_TRIGGER => {
                    let Some((_, list)) = self.trigger_list(form, at)? else {
                        return fault("FrmDoDialog: a popup trigger with no list");
                    };
                    if let Some(item) = self.popup_list(list)? {
                        let table = self.read32(list + 12)?;
                        self.set_label(at, self.read32(table + u32::from(item) * 4)?)?;
                    }
                    return Ok(None);
                }
                // A selector trigger or a repeating button, or a style there
                // is none of: nothing [read out: Palm III ROM 3.0 +$3F2B4;
                // measured: case:keyboards#selector, #repeating].
                _ => return Ok(None),
            }
        }
        Ok(None)
    }
}

/// `FontSelect`'s form, the System's, its push buttons' group, and its OK.
const FONT_FORM: u16 = 11900;
const FONT_GROUP: u8 = 1;
const FONT_OK: u16 = 11906;

impl Engine {
    /// `FontID FontSelect(FontID fontID)`: the System's form 11900, its push
    /// button whose font is the one given turned on, done as a dialog; OK
    /// answers the font of the push button on, anything else the font
    /// given [measured: case:memofont#launch, its trace: `FrmInitForm`,
    /// `FrmSetControlGroupSelection`, `FrmDoDialog`].
    pub(super) fn font_select(&mut self) -> Answer {
        let font = self.byte(self.cpu.registers.sp())?;
        self.init_form(FONT_FORM)?;
        let form = self.cpu.registers.a[0];
        let mut given = None;
        for (_, control) in self.controls(form)? {
            if self.byte(control + CONTROL_GROUP)? == FONT_GROUP
                && self.byte(control + CONTROL_FONT)? == font
            {
                given = Some(control);
            }
        }
        let Some(given) = given else {
            return fault(format!("FontSelect of font {font}: none of its buttons"));
        };
        self.set_control_attr(given, ON, true)?;
        self.do_dialog(form)?;
        let chosen = self.cpu.registers.d[0] as u16;
        let mut answer = font;
        if chosen == FONT_OK {
            for (_, control) in self.controls(form)? {
                if self.byte(control + CONTROL_GROUP)? == FONT_GROUP
                    && self.control_attr(control)? & ON != 0
                {
                    answer = self.byte(control + CONTROL_FONT)?;
                }
            }
        }
        self.delete_form(form)?;
        self.cpu.registers.d[0] = u32::from(answer);
        Ok(())
    }
}

impl Engine {
    /// `void AbtShowAbout(UInt32 creator)`: the System's form 11000 done
    /// as a dialog and deleted, the program's name, its `tAIN` 1000, put
    /// in its title at the `%` and over its first label, and its version,
    /// its `tver` 1, in its second label after "v. " [measured:
    /// case:datemenus#about, its trace]. The name is the program's asked
    /// about, of any other, and its database's where it has no `tAIN`: To
    /// Do's [measured: case:todoshow#about]; the version, though, is the
    /// running program's, or where it has none, the System's string 11003
    /// over the whole label. Of no program, nothing [read out: Palm III ROM
    /// 3.0 +$5054E; measured: case:aboutother, case:aboutnone].
    pub(super) fn abt_show_about(&mut self) -> Answer {
        let creator = self.arg32(0)?;
        let name = if creator == u32::from_be_bytes(self.header.creator.0) {
            self.resource(*b"tAIN", ABOUT_NAME)
                .map_or_else(|| self.header.name.clone(), <[u8]>::to_vec)
        } else {
            let program = u32::from_be_bytes(*b"appl");
            let Some((id, _, _)) = self
                .search_order()
                .into_iter()
                .find(|&(_, kind, of)| kind == program && of == creator)
            else {
                return Ok(());
            };
            match (self.rom_resource(id, *b"tAIN", ABOUT_NAME), self.rom_database(id)) {
                (Some(name), _) => name,
                (None, Some(database)) => database.name.clone(),
                (None, None) => {
                    return fault("AbtShowAbout of a program made in RAM: not measured");
                }
            }
        };
        let own = self.any_resource(*b"tver", ABOUT_VERSION);
        let versioned = own.is_some();
        let Some(version) = own.or_else(|| self.any_resource(*b"tSTR", ABOUT_NO_VERSION)) else {
            return fault("AbtShowAbout: no version, nor the System's string for none");
        };
        let until_nul = |bytes: &[u8]| {
            bytes
                .iter()
                .take_while(|&&b| b != 0)
                .copied()
                .collect::<Vec<u8>>()
        };
        let (name, version) = (until_nul(&name), until_nul(&version));
        self.init_form(ABOUT_FORM)?;
        let form = self.cpu.registers.a[0];
        let mut labels = 0;
        for index in 0..self.object_count(form)? {
            let (kind, at) = self.object(form, index)?;
            let (to, from) = match kind {
                TITLE => {
                    let to = self.read32(at + 8)?;
                    let text = self.string(to)?;
                    let Some(at) = text.iter().position(|&b| b == b'%') else {
                        return fault("AbtShowAbout's title without its %");
                    };
                    (to + at as u32, name.clone())
                }
                LABEL if labels < 2 => {
                    labels += 1;
                    let to = self.read32(at + 10)?;
                    if labels == 1 {
                        (to, name.clone())
                    } else {
                        let text = self.string(to)?;
                        let Some(at) = text.iter().position(|&b| b == b' ') else {
                            return fault("AbtShowAbout's version without its space");
                        };
                        // As much of it as its place holds.
                        let room = text.len() - at - 1;
                        if versioned {
                            let shown = version.iter().take(room).copied().collect();
                            (to + at as u32 + 1, shown)
                        } else {
                            (to, version.clone())
                        }
                    }
                }
                _ => continue,
            };
            let room = self.string(to)?.len();
            if from.len() > room {
                return fault(
                    "AbtShowAbout: a name or version longer than its place: not measured",
                );
            }
            self.write(to, &from)?;
            self.write(to + from.len() as u32, &[0])?;
        }
        self.do_dialog(form)?;
        self.delete_form(form)
    }
}

impl Engine {
    /// `void FrmUpdateForm(UInt16 formId, UInt16 updateCode)`: a
    /// `frmUpdateEvent` queued, of the form's id and the code
    /// [measured: case:memofont#launch, Memo Pad's list drawn again in the
    /// font chosen].
    pub(super) fn frm_update_form(&mut self) -> Answer {
        let (id, code) = (self.arg16(0)?, self.arg16(2)?);
        let mut event = [0; super::events::EVENT];
        event[..2].copy_from_slice(&FRM_UPDATE.to_be_bytes());
        event[8..10].copy_from_slice(&id.to_be_bytes());
        event[10..12].copy_from_slice(&code.to_be_bytes());
        self.enqueue(event)
    }
}

/// `AbtShowAbout`'s form, the System's, and the ids of the program's name
/// and version among its resources.
const ABOUT_FORM: u16 = 11000;
const ABOUT_NAME: u16 = 1000;
const ABOUT_VERSION: u16 = 1;
/// The System's string shown for a program without one.
const ABOUT_NO_VERSION: u16 = 11003;

/// The symbol font, and its character the upper shift shows.
const SHIFT_FONT: u8 = 3;
pub(super) const UPPER_SHIFT: u8 = 15;
/// The symbol font's caps lock, an arrow up over a line, and punctuation
/// shift, a dot, as the indicator shows them [measured: case:memoshift].
pub(super) const CAPS_LOCK: u8 = 13;
pub(super) const PUNCTUATION_SHIFT: u8 = 16;
/// And the extended shift's stroke [measured: case:extendedshift].
pub(super) const EXTENDED_SHIFT: u8 = 17;
/// And num lock's [measured: case:gsicalls#num lock].
const NUM_LOCK: u8 = 14;
/// And none, a blank [read out: +$408CE].
pub(super) const NO_SHIFT: u8 = 18;

impl Engine {
    /// Where the active form's Graffiti state indicator is, in its window.
    pub(super) fn graffiti_state_at(&self) -> Result<Option<(i32, i32)>, Stop> {
        // One a program has placed, where it is on.
        if let Some((at, on)) = self.events.graffiti.placed {
            return Ok(on.then_some(at));
        }
        let form = self.forms.active;
        if form == 0 {
            return Ok(None);
        }
        for index in 0..self.object_count(form)? {
            let (kind, at) = self.object(form, index)?;
            if kind == GRAFFITI_STATE {
                let (x, y) = (self.read16(at)? as i16, self.read16(at + 2)? as i16);
                return Ok(Some((i32::from(x), i32::from(y))));
            }
        }
        Ok(None)
    }

    /// The upper shift turned on or off, and the active form's indicator
    /// showing it: the symbol font's character 15, an arrow up, where the
    /// form has the indicator [measured: case:memoclip#launch, Memo Pad's
    /// memo cut empty], drawn again where it was on already [measured:
    /// case:addrnote#written, the Address Book's empty note given the
    /// focus, its form new]. It goes with the next letter, its
    /// glyph's place erased [measured: case:memoautoshift].
    pub(super) fn set_upper_shift(&mut self, on: bool) -> Answer {
        // As by `GrfSetState`: marked as set by itself [measured:
        // case:grfstate].
        if on {
            self.graffiti_auto = true;
        }
        let was_on = std::mem::replace(&mut self.graffiti[2], on);
        self.events.graffiti.state_set = None;
        if self.events.graffiti.extended_shown {
            self.show_graffiti_state(None, None)?;
        }
        // Off already, nothing drawn: a dot left there by a stroke written
        // with the menu open stays [measured: case:menudotleft]. But after
        // a stroke among the numbers, drawn again (`half_written`).
        let numbered = std::mem::take(&mut self.events.graffiti.numbered);
        if !on && !was_on && !numbered {
            return Ok(());
        }
        let Some(at) = self.graffiti_state_at()? else {
            return Ok(());
        };
        // With the menu open, not seen, as `show_graffiti_state`'s
        // [measured: case:findmenu#typed, the arrow left].
        if self.menu_showing()? || self.forms.list_up {
            return Ok(());
        }
        let was = self.draw;
        if self.forms.active != 0 {
            self.draw = self.forms.active;
        }
        let drawn = if on {
            self.draw_text(SHIFT_FONT, &[UPPER_SHIFT], at, Ink::Paint)
        } else {
            let (wide, high) = Self::measured(SHIFT_FONT, &[UPPER_SHIFT])?;
            self.rectangle_in_draw([at.0, at.1, wide, high], 0, Mode::Erase)
        };
        self.draw = was;
        drawn
    }
}

impl Engine {
    /// The active form's Graffiti state indicator, where it has one,
    /// showing `now`, a glyph of the symbol font, or nothing, in place of
    /// `was`: the punctuation shift's dot and caps lock's arrow, each drawn
    /// as a stroke or a tap turns it on, and erased as it goes [measured:
    /// case:memoshift].
    pub(super) fn show_graffiti_state(&mut self, was: Option<u8>, now: Option<u8>) -> Answer {
        self.events.graffiti.state_set = None;
        let extended = now == Some(EXTENDED_SHIFT);
        let left = std::mem::replace(&mut self.events.graffiti.extended_shown, extended);
        let was = if left { Some(EXTENDED_SHIFT) } else { was };
        let Some(at) = self.graffiti_state_at()? else {
            return Ok(());
        };
        // Drawn in the window drawn in: with the menu open, its pull-down,
        // whose bounds it is past, so not seen, then or after [read out:
        // +$408F0; measured: case:todomenudot]; as with a list popped up
        // [measured: case:shiftstays#n on the list].
        if self.menu_showing()? || self.forms.list_up {
            return Ok(());
        }
        let draw = self.draw;
        // With no form, a program's own is where it draws [measured:
        // case:gsicalls#GrfSetState upper].
        if self.forms.active != 0 {
            self.draw = self.forms.active;
        }
        let mut shown = Ok(());
        if let Some(glyph) = was {
            let (wide, high) = Self::measured(SHIFT_FONT, &[glyph])?;
            shown = self.rectangle_in_draw([at.0, at.1, wide, high], 0, Mode::Erase);
        }
        if let (Ok(()), Some(glyph)) = (&shown, now) {
            shown = self.draw_text(SHIFT_FONT, &[glyph], at, Ink::Paint);
        }
        self.draw = draw;
        shown
    }

    /// `void FrmUpdateScrollers(FormType *formP, UInt16 upIndex, UInt16
    /// downIndex, Boolean scrollableUp, Boolean scrollableDown)`: with
    /// nothing to scroll either way, both hidden [measured:
    /// case:todo#first, nothing where To Do's arrows are]; else both
    /// shown, each its arrow, enabled, where it can scroll, and the gray
    /// one, disabled, where it cannot: the arrows' labels are one
    /// character, of the symbol font of seven, written in place [measured:
    /// case:address#view].
    pub(super) fn frm_update_scrollers(&mut self) -> Answer {
        let form = self.form_arg()?;
        let (up, down) = (self.arg16(4)?, self.arg16(6)?);
        let sp = self.cpu.registers.sp();
        let on = (self.byte(sp + 8)?, self.byte(sp + 10)?);
        self.update_scrollers(form, (up, down), on)
    }

    /// A form's arrows set as `FrmUpdateScrollers` sets them.
    fn update_scrollers(&mut self, form: u32, (up, down): (u16, u16), (up_on, down_on): (u8, u8)) -> Answer {
        if up_on == 0 && down_on == 0 {
            for index in [up, down] {
                let at = self.arrow(form, index)?;
                self.hide_control(at)?;
            }
            return Ok(());
        }
        for (index, on, glyph) in [
            (up, up_on, if up_on != 0 { 1 } else { 3 }),
            (down, down_on, if down_on != 0 { 2 } else { 4 }),
        ] {
            let at = self.arrow(form, index)?;
            // Only what changes is drawn: an arrow hidden is shown, one
            // enabled or disabled erased and drawn, and one as it was left
            // alone, inverted under the pen as it may be [read out:
            // +$3F528 to +$3F638; measured: case:graffitihelphold]. A flag
            // of two is another than either state, and sets it by its
            // lowest bit, the arrow an enabled one's [read out: +$3F590;
            // measured: case:leftzoo2#35].
            let attr = self.control_attr(at)?;
            let changed = u8::from(attr & ENABLED != 0) != on;
            if changed {
                let label = self.read32(at + CONTROL_TEXT)?;
                self.write(label, &[glyph])?;
                self.set_control_attr(at, ENABLED, on & 1 != 0)?;
            }
            // Shown, it is drawn though its form is not [read out: +$3F5B6;
            // measured: case:leftzoo6#47].
            if attr & USABLE == 0 {
                self.show_control(at)?;
            } else if changed && self.read16(form + ATTR)? & VISIBLE != 0 {
                self.erase_control(at)?;
                self.draw_control(at)?;
            }
        }
        Ok(())
    }

    /// The control `FrmUpdateScrollers` is given an index of.
    fn arrow(&mut self, form: u32, index: u16) -> Result<u32, Stop> {
        let (kind, at) = self.object(form, index)?;
        if kind != CONTROL {
            return fault("FrmUpdateScrollers of an object not a control");
        }
        Ok(at)
    }

    /// `void FrmSaveAllForms(void)`: a `frmSaveEvent` of each open
    /// form's id to its handler, the topmost first, each made active and
    /// drawn in -- To Do's list, under its Details dialog, finds its own
    /// table in the active form -- and the active form put back after; the
    /// Date Book and To Do take it to save what they edit [measured:
    /// case:dateedit#typed, case:tododetails, their traces]. What a form
    /// does with it after is nothing.
    pub(super) fn frm_save_all_forms(&mut self) -> Answer {
        let (resume, sp) = (self.cpu.registers.pc, self.cpu.registers.sp());
        let forms: Vec<u32> = self.forms.open.iter().map(|&(form, _)| form).collect();
        let was = (self.forms.active, self.draw);
        self.save_next_form(resume, sp, forms, was)
    }

    /// The next form sent its `frmSaveEvent`; with none left, the program
    /// resumes, drawing where it drew.
    fn save_next_form(&mut self, resume: u32, sp: u32, mut forms: Vec<u32>, was: (u32, u32)) -> Answer {
        if forms.is_empty() {
            let (active, draw) = was;
            if self.forms.open.iter().any(|&(at, _)| at == active) {
                self.forms.active = active;
            }
            if self.window_exists(draw) {
                self.draw = draw;
            }
            self.cpu.registers.pc = resume;
            self.cpu.registers.set_sp(sp);
            return Ok(());
        }
        let form = forms.remove(0);
        let handler = self.read32(form + HANDLER)?;
        if handler == 0 {
            return self.save_next_form(resume, sp, forms, was);
        }
        let event = sp - EVENT_SIZE;
        let mut bytes = [0; EVENT_SIZE as usize];
        bytes[..2].copy_from_slice(&FRM_SAVE.to_be_bytes());
        bytes[8..10].copy_from_slice(&self.read16(form + FORM_ID)?.to_be_bytes());
        self.write(event, &bytes)?;
        self.cpu.registers.set_sp(event);
        // The active form and the one drawn in, and no more: its menu and
        // focus as they are, and no window made active [read out: +$3F904,
        // +$3F908, +$3FA16; measured: case:flowzoo#17 save all].
        self.forms.active = form;
        self.draw = form;
        self.forms.waiting.push(Waiting::Saving {
            resume,
            sp,
            forms,
            was,
            kept: self.caller_kept(),
        });
        self.call_each(handler, form, event)
    }
}

impl Engine {
    /// `void FrmSetCategoryLabel(const FormType *formP, UInt16 objIndex,
    /// Char *newLabel)`: the name cut to 80 pixels where it is
    /// (`truncate_category`), the label's text the pointer given, and the
    /// label moved to end at the form's right [measured: case:address#view,
    /// "Unfiled" at 127 in the record view's title, where its resource
    /// puts it at 123]. On a form drawn, in the window drawn in: what the
    /// old label had to the left of it erased, two columns before it too,
    /// and it drawn, usable or not [read out: Palm III ROM 3.0 +$3E9CE;
    /// measured: case:titlecalls#category].
    pub(super) fn frm_set_category_label(&mut self) -> Answer {
        let form = self.form_arg()?;
        let (kind, at) = self.object(form, self.arg16(4)?)?;
        if kind != LABEL {
            return fault("FrmSetCategoryLabel of an object not a label");
        }
        let font = self.byte(at + 8)?;
        let name = self.arg32(6)?;
        self.truncate_category(name, 80)?;
        self.write32(at + 10, name)?;
        let text = self.string(name)?;
        let (width, high) = Self::measured(font, &text)?;
        let ([_, _, form_width, _], _) = self.window_rectangles(form)?;
        let (was, y) = (i32::from(self.read16(at + 2)? as i16), i32::from(self.read16(at + 4)? as i16));
        let x = form_width - width;
        self.write16(at + 2, x as u16)?;
        if self.read16(form + ATTR)? & VISIBLE == 0 {
            return Ok(());
        }
        if was < x {
            self.rectangle_in_draw([was, y, x - was, high], 0, Mode::Erase)?;
        }
        self.rectangle_in_draw([x - 2, y, 2, high], 0, Mode::Erase)?;
        self.draw_text(font, &text, (x, y), Ink::Paint)
    }
}

impl Engine {
    /// `void FrmSetTitle(FormType *formP, Char *newTitle)`: the title the
    /// pointer given. Before the form is drawn, as the Date Book sets its
    /// date [measured: case:datebook#first]; on a form drawn, drawn again
    /// (`retitle`) [measured: case:settitle, case:titlecalls]. A form with
    /// no title is left [measured: case:titlecalls#none].
    pub(super) fn frm_set_title(&mut self) -> Answer {
        let form = self.form_arg()?;
        let title = self.arg32(4)?;
        for index in 0..self.object_count(form)? {
            if let (TITLE, at) = self.object(form, index)? {
                let old = self.string(self.read32(at + 8)?)?;
                self.write32(at + 8, title)?;
                self.retitle(form, at, &old)?;
            }
        }
        Ok(())
    }

    /// A title drawn again after another, in the window drawn in, where the
    /// form is shown: a modal form's as it was first; another's, whatever
    /// its bounds, as a tab, only what is between the two ends of it
    /// touched. Longer, black to its new end, square but for a pixel;
    /// shorter, white from its new end to the old, and that end rounded
    /// again [read out: Palm III ROM 3.0 +$3EB50; measured:
    /// case:titlecalls].
    fn retitle(&mut self, form: u32, at: u32, old: &[u8]) -> Answer {
        if self.read16(form + ATTR)? & VISIBLE == 0 {
            return Ok(());
        }
        if self.read16(form + WINDOW_FLAGS)? & MODAL != 0 {
            return self.draw_title(form, at);
        }
        let text = self.string(self.read32(at + 8)?)?;
        let was = Self::measured(TITLE_FONT, old)?.0;
        let wide = Self::measured(TITLE_FONT, &text)?.0;
        if wide > was {
            self.rectangle_in_draw([was + 3, 0, wide - was + 1, 15], 0, Mode::Draw)?;
            self.line_in_draw([wide + 4, 1, wide + 4, 13], Mode::Draw)?;
        } else if wide < was {
            self.rectangle_in_draw([wide + 5, 0, was - wide, 13], 0, Mode::Erase)?;
            self.line_in_draw([wide + 4, 0, wide + 4, 0], Mode::Erase)?;
            self.rectangle_in_draw([wide + 2, 0, 3, 13], 3, Mode::Draw)?;
        }
        self.draw_text(TITLE_FONT, &text, (3, 2), Ink::PaintInverted)
    }
}

/// What an Edit Categories button did.
enum Edited {
    /// All left as it was.
    Unchanged,
    /// A new category, to be selected after.
    Made(usize),
    /// A category renamed, or merged into another: which, and the one to
    /// be selected after.
    Renamed(usize, usize),
    /// A category deleted, none selected after.
    Deleted(usize),
}

impl Engine {
    /// `void LstSetListChoices(ListType *listP, Char **itemsText, Int16
    /// numItems)`: the texts and their count; the item selected past
    /// them made the last, none of none; the first shown made the last
    /// page's where it is past it; and the list, where it shows, erased
    /// inside its frame and no longer drawn [read out: Palm III ROM 3.0
    /// +$41B5A, and +$40DA8, `EraseInsideListBounds`; measured:
    /// case:listzero2, case:addredit, case:expensemenus#purged].
    pub(super) fn lst_set_list_choices(&mut self) -> Answer {
        let list = self.arg32(0)?;
        let items = self.arg16(8)?;
        self.write32(list + 12, self.arg32(4)?)?;
        self.write16(list + 16, items)?;
        let current = self.read16(list + 18)?;
        if current != 0xFFFF && current >= items {
            self.write16(list + 18, items.wrapping_sub(1))?;
        }
        let height = self.rect_at(list + 2)?[3];
        let (_, line) = Self::measured(self.byte(list + 22)?, b"")?;
        let shown = ((height / line).max(0) as u16).min(items);
        if items - shown < self.read16(list + 20)? {
            self.write16(list + 20, items - shown)?;
        }
        let attr = self.read16(list + 10)?;
        if attr & USABLE != 0 && attr & LIST_DRAWN != 0 {
            let bounds = self.rect_at(list + 2)?;
            self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
        }
        self.write16(list + 10, attr & !LIST_DRAWN)
    }

    /// `void LstSetHeight(ListType *listP, Int16 visibleItems)`: as tall
    /// as that many of its font's lines, not drawn [measured:
    /// case:addredit].
    pub(super) fn lst_set_height(&mut self) -> Answer {
        self.set_list_height(self.arg32(0)?, self.arg16(4)?)
    }

    /// A list as tall as a number of rows, moved up to end two rows above
    /// the screen's end; of more than the screen holds, as many as it
    /// does, centred; and scrolled back so its last page is full [read
    /// out: Palm III ROM 3.0 +$41C2E; measured: case:listheight].
    fn set_list_height(&mut self, list: u32, rows: u16) -> Answer {
        const ROOM: i32 = 158;
        let (_, line) = Self::measured(self.byte(list + 22)?, b"")?;
        let top = self.rect_at(list + 2)?[1];
        let mut rows = rows;
        let mut height = i32::from(rows as i16) * line;
        if height >= ROOM {
            rows = (ROOM / line) as u16;
            height = i32::from(rows) * line;
            self.write16(list + 4, ((ROOM - height) / 2) as u16)?;
        } else if ROOM - top < height {
            self.write16(list + 4, (ROOM - height) as u16)?;
        }
        self.write16(list + 8, height as u16)?;
        let (items, first) = (self.read16(list + 16)?, self.read16(list + 20)?);
        if rows >= items {
            self.write16(list + 20, 0)?;
        } else if first.wrapping_add(rows) > items {
            self.write16(list + 20, items - rows)?;
        }
        Ok(())
    }

    /// `void LstSetDrawFunction(ListType *listP, ListDrawDataFuncPtr
    /// func)`: kept, not drawn.
    pub(super) fn lst_set_draw_function(&mut self) -> Answer {
        let list = self.arg32(0)?;
        self.write32(list + LIST_DRAW_FUNCTION, self.arg32(4)?)
    }
}

impl Engine {
    /// `void LstSetSelection(ListType *listP, Int16 itemNum)`: the item
    /// selected, -1 none [measured: case:tododetails, To Do's Details, its
    /// lists not shown]. Of a list shown, the old item's row is inverted
    /// back [measured: case:expensemenus#purged, Expense's Purge
    /// Categories after a purge] and the new one's inverted; one out of
    /// view, the list is scrolled to have it first, or as near as its end
    /// lets it, and drawn again [read out: Palm III ROM 3.0 +$418DA;
    /// measured: case:lstselect].
    pub(super) fn lst_set_selection(&mut self) -> Answer {
        let list = self.arg32(0)?;
        let item = self.arg16(4)?;
        let shown = self.read16(list + 10)? & (LIST_DRAWN | USABLE) == LIST_DRAWN | USABLE;
        if shown {
            self.invert_list_row(list, self.read16(list + 18)?)?;
        }
        self.write16(list + 18, item)?;
        if !shown || item == u16::MAX {
            return Ok(());
        }
        let [_, _, _, height] = self.rect_at(list + 2)?;
        let (_, line) = Self::measured(self.byte(list + 22)?, b"")?;
        let items = self.read16(list + 16)?;
        let rows = u16::try_from(height / line).unwrap_or(0).min(items);
        let first = self.read16(list + 20)?;
        if item >= first && item < first + rows {
            return self.invert_list_row(list, item);
        }
        self.write16(list + 20, item.min(items - rows))?;
        self.draw_list_inverting(list, true)
    }

    /// `void LstDrawList(ListType *listP)`: drawn in the draw window, as
    /// with its form [measured: case:expensemenus#purged, Expense's Purge
    /// Categories after a purge].
    pub(super) fn lst_draw_list(&mut self) -> Answer {
        let list = self.arg32(0)?;
        self.cpu.cycles += self.list_clocks(list)? as u64;
        self.draw_list(list)
    }

    /// `void LstMakeItemVisible(ListType *listP, Int16 itemNum)`: the item
    /// among those shown, not drawn: one above made the first, one below
    /// made the first as far as the list's last page allows [measured:
    /// case:expensetype#again, Expense's Lunch at the top of its types;
    /// case:prefformats#launch, the Formats panel's countries].
    pub(super) fn lst_make_item_visible(&mut self) -> Answer {
        let list = self.arg32(0)?;
        let item = self.arg16(4)?;
        self.make_item_visible(list, item)
    }

    /// `void LstSetTopItem(ListType *listP, UInt16 itemNum)`: the item
    /// the first shown, as far as the list's last page allows, not drawn
    /// [measured: case:traps38, of eight items three shown: 4 and 7 made
    /// 5; case:traps38#set].
    pub(super) fn lst_set_top_item(&mut self) -> Answer {
        let list = self.arg32(0)?;
        let item = self.arg16(4)?;
        self.set_top_item(list, item)
    }

    /// `Int16 LstGetVisibleItems(const ListType *listP)`: the rows its
    /// height holds, or its items where fewer [read out: Palm III ROM 3.0
    /// +$40CDC; measured: case:lstscroll].
    pub(super) fn lst_get_visible_items(&mut self) -> Answer {
        let (_, shown) = self.list_rows(self.arg32(0)?)?;
        self.cpu.registers.d[0] = u32::from(shown);
        Ok(())
    }

    /// A list's line's height, and how many of its items show.
    pub(super) fn list_rows(&self, list: u32) -> Result<(i32, u16), Stop> {
        let (_, line) = Self::measured(self.byte(list + 22)?, b"")?;
        let height = self.rect_at(list + 2)?[3];
        Ok((line, self.read16(list + 16)?.min((height / line) as u16)))
    }

    /// `Boolean LstScrollList(ListType *listP, WinDirectionType direction,
    /// Int16 itemCount)`: so many items up, or else down, as far as there
    /// are any; whether it moved. Its bits are moved, usable or not, and
    /// the items come into view drawn: as many as it moved, though they be
    /// more than its rows, those drawn outside it [read out: Palm III ROM
    /// 3.0 +$41392; measured: case:lstscroll].
    pub(super) fn lst_scroll_list(&mut self) -> Answer {
        let (list, count) = (self.arg32(0)?, self.arg16(6)?);
        let up = self.byte(self.cpu.registers.sp() + 4)? == 0;
        self.cpu.registers.d[0] = 0;
        let moved = self.scroll_list(list, up, count)?;
        self.cpu.registers.d[0] = u32::from(moved);
        Ok(())
    }

    /// A list scrolled as `LstScrollList` does, and whether it moved.
    fn scroll_list(&mut self, list: u32, up: bool, count: u16) -> Result<bool, Stop> {
        let (line, shown) = self.list_rows(list)?;
        let (items, first) = (self.read16(list + 16)?, self.read16(list + 20)?);
        let left = if up { first } else { items.saturating_sub(shown).saturating_sub(first) };
        let moved = count.min(left);
        if moved == 0 {
            return Ok(false);
        }
        let current = self.read16(list + 18)?;
        let bounds = self.rect_at(list + 2)?;
        self.invert_list_row(list, current)?;
        self.list_arrow(list, up, false)?;
        let distance = i32::from(moved) * line;
        let vacated = self.scroll_bits(bounds, u8::from(up), distance)?;
        self.rectangle_in_draw(vacated, 0, Mode::Erase)?;
        let first = if up { first - moved } else { first + moved };
        self.write16(list + 20, first)?;
        let from = if up { first } else { (first + shown).saturating_sub(moved) };
        let function = self.read32(list + LIST_DRAW_FUNCTION)?;
        let table = self.read32(list + 12)?;
        let font = self.byte(list + 22)?;
        let [x, top, width, _] = bounds;
        for item in from..from + moved {
            let y = top + (i32::from(item) - i32::from(first)) * line;
            if function != 0 {
                self.draw_item_by_function(function, font, item, [x + 2, y, width - 2, line], table)?;
            } else {
                let text = self.string(self.read32(table + u32::from(item) * 4)?)?;
                self.draw_text(font, &text, (x + 2, y), Ink::Paint)?;
            }
        }
        self.list_arrow(list, true, true)?;
        self.list_arrow(list, false, true)?;
        self.invert_list_row(list, current)?;
        Ok(true)
    }

    /// A list's arrow inverted, where there are items past those shown that
    /// way, its box erased first or not.
    fn list_arrow(&mut self, list: u32, up: bool, erased: bool) -> Answer {
        let [left, top, width, height] = self.rect_at(list + 2)?;
        let (_, shown) = self.list_rows(list)?;
        let first = self.read16(list + 20)?;
        let past = if up {
            first != 0
        } else {
            first.wrapping_add(shown) != self.read16(list + 16)?
        };
        if !past || self.read16(list + 10)? & LIST_SCROLL_BAR != 0 {
            return Ok(());
        }
        let right = left + width - 10;
        let y = if up { top + 1 } else { top + height - 10 };
        if erased {
            self.rectangle_in_draw([right + 1, y, 9, 9], 0, Mode::Erase)?;
        }
        let arrow = if up { LIST_UP_ARROW } else { LIST_DOWN_ARROW };
        self.draw_text(SYMBOL_FONT, &[arrow], (right, y), Ink::Invert)
    }

    /// A list's item among those shown, as `LstMakeItemVisible` makes it:
    /// none, 0xFFFF, its last page.
    fn make_item_visible(&mut self, list: u32, item: u16) -> Answer {
        let (_, shown) = self.list_rows(list)?;
        let first = self.read16(list + 20)?;
        if item < first || item >= first.wrapping_add(shown) {
            self.set_top_item(list, item)?;
        }
        Ok(())
    }

    fn set_top_item(&mut self, list: u32, item: u16) -> Answer {
        let (_, shown) = self.list_rows(list)?;
        let items = self.read16(list + 16)?;
        self.write16(list + 20, item.min(items - shown))
    }

    /// A list's row of that item inverted, where it shows; of a list with
    /// no rows, whose last shown is before its first, any from its first,
    /// each time it is drawn [read out: Palm III ROM 3.0 +$40C32, +$40E00;
    /// measured: case:listzero#drawn, case:listzero#drawn again].
    fn invert_list_row(&mut self, list: u32, item: u16) -> Answer {
        let [left, top, width, _] = self.rect_at(list + 2)?;
        let (line, shown) = self.list_rows(list)?;
        let first = self.read16(list + 20)?;
        if item == u16::MAX || item < first || item > first.wrapping_add(shown).wrapping_sub(1) {
            return Ok(());
        }
        let y = top + i32::from(item - first) * line;
        self.rectangle_in_draw([left, y, width, line], 0, Mode::Invert)
    }

    /// `Char *LstGetSelectionText(const ListType *listP, Int16 itemNum)`:
    /// the item's text [measured: case:tododetails]; nil past its items, or
    /// of a list with no texts, as Z-DOC asks [measured: case:traps37]. A
    /// list drawn by its own routine, the same [read out: Palm III ROM 3.0
    /// +$41B1E].
    pub(super) fn lst_get_selection_text(&mut self) -> Answer {
        let (list, item) = (self.arg32(0)?, self.arg16(4)?);
        self.cpu.registers.a[0] = self.selection_text(list, item)?;
        Ok(())
    }

    /// A list's item's text, nil past its items or with no texts.
    pub(super) fn selection_text(&mut self, list: u32, item: u16) -> Result<u32, Stop> {
        let texts = self.read32(list + 12)?;
        if texts == 0 || item >= self.read16(list + 16)? {
            return Ok(0);
        }
        self.read32(texts + 4 * u32::from(item))
    }
}

impl Engine {
    /// The focus given a form's object, by where it is: a table's editing
    /// field's insertion point on.
    pub(super) fn focus_object_at(&mut self, form: u32, at: u32) -> Answer {
        for index in 0..self.object_count(form)? {
            if self.object(form, index)?.1 == at {
                return self.set_focus(form, index);
            }
        }
        fault("the focus given an object not in the form")
    }
}
