//! Forms made at run time: `FrmNewForm`, the objects added to one, each
//! growing its chunk by an object's entry and its structure, and
//! `FrmRemoveObject`, which takes one out again. The form's bytes are the
//! reference's after each [read out: Palm III ROM 3.0 +$3FCF0 to +$40371;
//! measured: case:newforms].

use super::super::memory::DYNAMIC;
use super::super::{Answer, Engine, Stop, fault};
use super::{
    ATTR, BITMAP, CONTROL, CONTROL_ATTR, CONTROL_FONT, CONTROL_GROUP, CONTROL_STYLE, CONTROL_TEXT,
    DEFAULT_BUTTON, FIELD, FOCUS, FORM_FIELDS, FORM_ID, GADGET, HELP, LABEL, LIST, NO_ID, OBJECTS,
    OBJECT_COUNT, POPUP, PUSH_BUTTON, SAVE_BEHIND, TITLE, USABLE,
};

/// An object's entry in the form's list: its type and its address.
const ENTRY: u32 = 6;
const MENU: u32 = 0x3C;
const WINDOW_FRAME: u32 = 30;
/// `dialogFrame`, a modal form's.
const DIALOG_FRAME: u16 = 0x0302;

fn even(size: u32) -> u32 {
    (size + 1) & !1
}

impl Engine {
    /// An argument that is a `Boolean`: a byte, pushed as a word and the
    /// first of it.
    fn arg_flag(&self, offset: u32) -> Result<bool, Stop> {
        Ok(self.byte(self.cpu.registers.sp() + offset)? & 1 != 0)
    }

    fn arg_byte(&self, offset: u32) -> Result<u8, Stop> {
        self.byte(self.cpu.registers.sp() + offset)
    }

    /// A text given, its nought with it; none of nil.
    fn text_given(&self, at: u32) -> Result<Option<Vec<u8>>, Stop> {
        if at == 0 {
            return Ok(None);
        }
        let mut text = self.string(at)?;
        text.push(0);
        Ok(Some(text))
    }

    /// `FormType *FrmNewForm(UInt16 formID, const Char *titleStrP, Coord x,
    /// Coord y, Coord width, Coord height, Boolean modal, UInt16
    /// defaultButton, UInt16 helpRscID, UInt16 menuRscID)`: a form of no
    /// objects but its title, where it has one.
    pub(in super::super) fn frm_new_form(&mut self) -> Answer {
        let id = self.arg16(0)?;
        let title = self.text_given(self.arg32(2)?)?;
        let modal = self.arg_flag(14)?;
        let size = FORM_FIELDS + title.as_ref().map_or(0, |title| ENTRY + 12 + title.len() as u32);
        let Some(handle) = self.new_handle(DYNAMIC, size)? else {
            self.cpu.registers.a[0] = 0;
            return Ok(());
        };
        let form = self.lock_handle(handle)?;
        self.write(form, &vec![0; size as usize])?;
        for (to, from) in [(10, 6), (12, 8), (14, 10), (16, 12), (DEFAULT_BUTTON, 16), (HELP, 18), (MENU, 20)] {
            self.write16(form + to, self.arg16(from)?)?;
        }
        self.write16(form + WINDOW_FRAME, if modal { DIALOG_FRAME } else { 0 })?;
        self.write16(form + FORM_ID, id)?;
        self.write16(form + ATTR, USABLE | SAVE_BEHIND)?;
        self.write16(form + FOCUS, NO_ID)?;
        if let Some(title) = title {
            let list = form + FORM_FIELDS;
            let at = list + ENTRY;
            self.write16(form + OBJECT_COUNT, 1)?;
            self.write32(form + OBJECTS, list)?;
            self.write(list, &[TITLE])?;
            self.write32(list + 2, at)?;
            self.write32(at + 8, at + 12)?;
            self.write(at + 12, &title)?;
        }
        self.make_form_window(form, if modal { 0x3200 } else { 0x1200 })?;
        self.forms.open.insert(0, (form, size));
        self.forms.deleted.remove(&form);
        self.cpu.registers.a[0] = form;
        Ok(())
    }

    /// `Err FrmAddSpaceForObject(FormType **formPP, MemPtr *objectPP,
    /// FormObjectKind objectKind, UInt16 objectSize)`: an object of nought
    /// after the last, where it is; or the error of no room. The form may
    /// move, and is told where it is by the pointer it was given by.
    fn object_added(&mut self, form_at: u32, kind: u8, size: u32) -> Result<Result<u32, u32>, Stop> {
        let form = self.read32(form_at)?;
        let count = self.object_count(form)?;
        let was = even(self.form_size(form)?);
        // The first of a form with no title: its list is nil on the
        // reference, and what it writes is over low memory.
        if self.read32(form + OBJECTS)? == 0 {
            return fault("an object added to a form made with none: the device writes over low memory");
        }
        let form = match self.form_resized(form, was + ENTRY + size)? {
            Ok(form) => form,
            Err(error) => return Ok(Err(error)),
        };
        self.write32(form_at, form)?;
        let list = self.read32(form + OBJECTS)?;
        let entry = list + u32::from(count) * ENTRY;
        let after = self.bytes_at(entry, form + was - entry)?;
        self.write(entry + ENTRY, &after)?;
        self.addresses_moved(list, was + ENTRY - (list - form), (entry, form + was), ENTRY)?;
        self.fields_moved(entry, form + was, ENTRY);
        let at = form + was + ENTRY;
        self.write(entry, &[kind])?;
        self.write32(entry + 2, at)?;
        self.write16(form + OBJECT_COUNT, count + 1)?;
        self.write(at, &vec![0; size as usize])?;
        Ok(Ok(at))
    }

    fn form_size(&self, form: u32) -> Result<u32, Stop> {
        let Some(&(_, size)) = self.forms.open.iter().find(|&&(at, _)| at == form) else {
            return fault(format!("{form:08x}: no form"));
        };
        Ok(size)
    }

    fn bytes_at(&self, at: u32, count: u32) -> Result<Vec<u8>, Stop> {
        (at..at + count).map(|at| self.byte(at)).collect()
    }

    /// A form's chunk made another size, and the form, where it moved, its
    /// addresses and all that knows it by where it was.
    fn form_resized(&mut self, form: u32, size: u32) -> Result<Result<u32, u32>, Stop> {
        let was = self.form_size(form)?;
        let Some(handle) = self.form_handle(form)? else {
            return fault(format!("a form at {form:08x} with no handle"));
        };
        self.unlock_chunk(form)?;
        let error = self.resize_handle(handle, size)?;
        let to = self.lock_handle(handle)?;
        if to != form {
            let by = to.wrapping_sub(form);
            self.addresses_moved(to, even(was), (form, form + even(was)), by)?;
            self.fields_moved(form, form + even(was), by);
            self.window_moved(form, to);
            if self.forms.active == form {
                self.forms.active = to;
            }
            if self.events.active == form {
                self.events.active = to;
            }
        }
        for open in &mut self.forms.open {
            if open.0 == form {
                *open = (to, if error == 0 { size } else { was });
            }
        }
        self.forms.deleted.remove(&to);
        Ok(if error == 0 { Ok(to) } else { Err(error) })
    }

    /// Each long, at any word of a run, that is an address within the
    /// bounds, both ends too, made so much more [read out: +$3FE76].
    fn addresses_moved(&mut self, at: u32, count: u32, (from, to): (u32, u32), by: u32) -> Answer {
        for word in 0..(count / 2).saturating_sub(1) {
            let at = at + word * 2;
            let long = self.read32(at)?;
            if (from..=to).contains(&long) {
                self.write32(at, long.wrapping_add(by))?;
            }
        }
        Ok(())
    }

    /// `FormLabelType *FrmNewLabel(FormType **formPP, UInt16 ID, const Char
    /// *textP, Coord x, Coord y, FontID font)`.
    pub(in super::super) fn frm_new_label(&mut self) -> Answer {
        let text = self.text_given(self.arg32(6)?)?;
        let size = 14 + text.as_ref().map_or(0, |text| text.len() as u32);
        let Ok(at) = self.object_added(self.arg32(0)?, LABEL, size)? else {
            return self.none_made();
        };
        self.write16(at, self.arg16(4)?)?;
        self.write16(at + 2, self.arg16(10)?)?;
        self.write16(at + 4, self.arg16(12)?)?;
        self.write16(at + 6, USABLE)?;
        self.write(at + 8, &[self.arg_byte(14)?])?;
        if let Some(text) = text {
            self.write32(at + 10, at + 14)?;
            self.write(at + 14, &text)?;
        }
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// No room: nil.
    fn none_made(&mut self) -> Answer {
        self.cpu.registers.a[0] = 0;
        Ok(())
    }

    /// `FormBitmapType *FrmNewBitmap(FormType **formPP, UInt16 ID, UInt16
    /// rscID, Coord x, Coord y)`: its own ID is kept nowhere.
    pub(in super::super) fn frm_new_bitmap(&mut self) -> Answer {
        let Ok(at) = self.object_added(self.arg32(0)?, BITMAP, 8)? else {
            return self.none_made();
        };
        for (to, from) in [(2, 8), (4, 10), (6, 6)] {
            self.write16(at + to, self.arg16(from)?)?;
        }
        self.write16(at, USABLE)?;
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// `FormGadgetType *FrmNewGadget(FormType **formPP, UInt16 id, Coord x,
    /// Coord y, Coord width, Coord height)`.
    pub(in super::super) fn frm_new_gadget(&mut self) -> Answer {
        let Ok(at) = self.object_added(self.arg32(0)?, GADGET, 16)? else {
            return self.none_made();
        };
        for (to, from) in [(0, 4), (4, 6), (6, 8), (8, 10), (10, 12)] {
            self.write16(at + to, self.arg16(from)?)?;
        }
        self.write16(at + 2, USABLE)?;
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// `FieldType *FldNewField(void **formPP, UInt16 id, Coord x, Coord y,
    /// Coord width, Coord height, FontID font, UInt32 maxChars, Boolean
    /// editable, Boolean underlined, Boolean singleLine, Boolean
    /// dynamicSize, JustificationType justification, Boolean autoShift,
    /// Boolean hasScrollBar, Boolean numeric)`: of the most characters, the
    /// low word is kept.
    pub(in super::super) fn fld_new_field(&mut self) -> Answer {
        let Ok(at) = self.object_added(self.arg32(0)?, FIELD, 40)? else {
            return self.none_made();
        };
        self.forget_field(at);
        for (to, from) in [(0, 4), (2, 6), (4, 8), (6, 10), (8, 12), (28, 18)] {
            self.write16(at + to, self.arg16(from)?)?;
        }
        // Usable, and its insertion point showing.
        let mut attr = USABLE | 0x0200;
        for (argument, bit) in [(20, 0x2000), (24, 0x1000), (26, 0x0400), (30, 8), (32, 4), (34, 2)] {
            if self.arg_flag(argument)? {
                attr |= bit;
            }
        }
        if self.arg_byte(22)? != 0 {
            attr |= 0x40;
        }
        attr |= u16::from(self.arg_byte(28)? & 3) << 4;
        self.write16(at + 10, attr)?;
        self.write(at + 38, &[self.arg_byte(14)?])?;
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// `ControlType *CtlNewControl(void **formPP, UInt16 ID, ControlStyleType
    /// style, const Char *textP, Coord x, Coord y, Coord width, Coord
    /// height, FontID font, UInt8 group, Boolean leftAnchor)`: of no width,
    /// as wide as its label makes it, else as its text in the font there is
    /// and nine, thirty-six at the least; of no height, its font's line and
    /// two.
    pub(in super::super) fn ctl_new_control(&mut self) -> Answer {
        let given = self.arg32(8)?;
        let text = self.text_given(given)?;
        let size = 20 + text.as_ref().map_or(0, |text| text.len() as u32);
        let (style, font) = (self.arg_byte(6)?, self.arg_byte(20)?);
        let (width, height) = (self.arg16(16)?, self.arg16(18)?);
        let Ok(at) = self.object_added(self.arg32(0)?, CONTROL, size)? else {
            return self.none_made();
        };
        for (to, from) in [(0, 4), (2, 12), (4, 14), (6, 16), (8, 18)] {
            self.write16(at + to, self.arg16(from)?)?;
        }
        let framed = if style <= PUSH_BUTTON { 0x0100 } else { 0 };
        let anchored = if self.arg_flag(24)? { super::LEFT_ANCHOR } else { 0 };
        self.write16(at + CONTROL_ATTR, USABLE | super::ENABLED | framed | anchored)?;
        self.write(at + CONTROL_STYLE, &[style])?;
        self.write(at + CONTROL_FONT, &[font])?;
        self.write(at + CONTROL_GROUP, &[self.arg_byte(22)?])?;
        if let (0, Some(text)) = (width, &text) {
            self.set_label(at, given)?;
            if self.read16(at + 6)? == 0 {
                let wide = Self::measured(self.font, &text[..text.len() - 1])?.0 + 9;
                self.write16(at + 6, wide.max(36) as u16)?;
            }
        }
        if height == 0 {
            let before = std::mem::replace(&mut self.font, font);
            let line = self.line_height();
            self.font = before;
            self.write16(at + 8, (line? + 2) as u16)?;
        }
        if let Some(text) = text {
            self.write32(at + CONTROL_TEXT, at + 20)?;
            self.write(at + 20, &text)?;
        }
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// `Err LstNewList(void **formPP, UInt16 id, Coord x, Coord y, Coord
    /// width, Coord height, FontID font, Int16 visibleItems, Int16
    /// triggerId)`: of no items, as high as those shown at once, whatever
    /// height is given; with a trigger, not shown till it pops up, and a
    /// popup of the two after it.
    pub(in super::super) fn lst_new_list(&mut self) -> Answer {
        let form_at = self.arg32(0)?;
        let (id, font, trigger) = (self.arg16(4)?, self.arg_byte(14)?, self.arg16(18)?);
        let at = match self.object_added(form_at, LIST, 32)? {
            Ok(at) => at,
            Err(error) => {
                self.cpu.registers.d[0] = error;
                return Ok(());
            }
        };
        for (to, from) in [(0, 4), (2, 6), (4, 8), (6, 10)] {
            self.write16(at + to, self.arg16(from)?)?;
        }
        let before = std::mem::replace(&mut self.font, font);
        let line = self.line_height();
        self.font = before;
        self.write16(at + 8, (line? as u16).wrapping_mul(self.arg16(16)?))?;
        self.write(at + 22, &[font])?;
        if trigger == 0 {
            self.write16(at + 10, USABLE)?;
        } else {
            match self.object_added(form_at, POPUP, 4)? {
                Ok(popup) => {
                    self.write16(popup, trigger)?;
                    self.write16(popup + 2, id)?;
                }
                Err(error) => {
                    self.cpu.registers.d[0] = error;
                    return Ok(());
                }
            }
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err FrmRemoveObject(FormType **formPP, UInt16 objIndex)`: what is
    /// after it moved down over it, and over its entry; the last's room
    /// is let go of whole.
    pub(in super::super) fn frm_remove_object(&mut self) -> Answer {
        let (form_at, index) = (self.arg32(0)?, self.arg16(4)?);
        let form = self.read32(form_at)?;
        let count = self.object_count(form)?;
        let (_, at) = self.object(form, index)?;
        let list = self.read32(form + OBJECTS)?;
        let mut size = even(self.form_size(form)?);
        self.forget_field(at);
        if index + 1 < count {
            let next = self.object(form, index + 1)?.1;
            let rest = self.bytes_at(next, form + size - next)?;
            self.write(at, &rest)?;
            let down = at.wrapping_sub(next);
            self.addresses_moved(list, size - FORM_FIELDS, (next, form + size), down)?;
            self.fields_moved(next, form + size, down);
            size -= next - at;
        } else {
            size = at - form;
        }
        let entry = list + u32::from(index) * ENTRY;
        let rest = self.bytes_at(entry + ENTRY, form + size - entry - ENTRY)?;
        self.write(entry, &rest)?;
        let end = form + size;
        size -= ENTRY;
        self.addresses_moved(list, size - FORM_FIELDS, (entry + ENTRY, end), ENTRY.wrapping_neg())?;
        self.fields_moved(entry + ENTRY, end, ENTRY.wrapping_neg());
        self.write16(form + OBJECT_COUNT, count - 1)?;
        let error = match self.form_resized(form, size)? {
            Ok(form) => {
                self.write32(form_at, form)?;
                0
            }
            Err(error) => error,
        };
        self.cpu.registers.d[0] = error;
        Ok(())
    }
}
