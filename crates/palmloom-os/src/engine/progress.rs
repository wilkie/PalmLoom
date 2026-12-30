//! The progress dialogs, `PrgStartDialog` and the three calls after it: a
//! form of the ROM's whose text, picture and button are as a routine of the
//! program's would have them at each stage. Each makes the ROM's own calls
//! in its order [read out: Palm III ROM 3.0 +$50DA8 to +$514F0; measured:
//! case:progress].

use super::memory::DYNAMIC;
use super::streams::{MEM_CHUNK_FREE, MEM_PTR_SET_OWNER, pushed};
use super::{Answer, Engine, Stop, fault};

const CTL_DRAW_CONTROL: u16 = 0xA10D;
const CTL_HIDE_CONTROL: u16 = 0xA10F;
const CTL_SHOW_CONTROL: u16 = 0xA110;
const CTL_SET_LABEL: u16 = 0xA114;
const DM_GET_RESOURCE: u16 = 0xA05F;
const EVT_GET_EVENT: u16 = 0xA11D;
const EVT_WAKEUP: u16 = 0xA12F;
const FLD_WORD_WRAP: u16 = 0xA156;
const FNT_LINE_HEIGHT: u16 = 0xA168;
const FNT_SET_FONT: u16 = 0xA164;
const FRM_DELETE_FORM: u16 = 0xA170;
const FRM_DRAW_FORM: u16 = 0xA171;
const FRM_ERASE_FORM: u16 = 0xA172;
const FRM_GET_ACTIVE_FORM: u16 = 0xA173;
const FRM_GET_OBJECT_INDEX: u16 = 0xA180;
const FRM_GET_OBJECT_PTR: u16 = 0xA183;
const FRM_HANDLE_EVENT: u16 = 0xA17A;
const FRM_INIT_FORM: u16 = 0xA16F;
const FRM_SET_ACTIVE_FORM: u16 = 0xA174;
const FRM_SET_TITLE: u16 = 0xA191;
const INS_PT_ENABLED: u16 = 0xA1AC;
const INS_PT_GET_LOCATION: u16 = 0xA1AA;
const INS_PT_SET_LOCATION: u16 = 0xA1A9;
const KEY_CURRENT_STATE: u16 = 0xA2A2;
const MEM_HANDLE_LOCK: u16 = 0xA021;
const MEM_HANDLE_UNLOCK: u16 = 0xA022;
const MEM_PTR_NEW: u16 = 0xA013;
const MENU_HANDLE_EVENT: u16 = 0xA1BF;
const SND_PLAY_SYSTEM_SOUND: u16 = 0xA234;
const STR_NCOMPARE: u16 = 0xA2ED;
const STR_NCOPY: u16 = 0xA2CE;
const SYS_ERR_STRING: u16 = 0xA2F4;
const SYS_HANDLE_EVENT: u16 = 0xA0A9;
const SYS_STRING_BY_INDEX: u16 = 0xA2F5;
const WIN_DRAW_BITMAP: u16 = 0xA226;
const WIN_DRAW_CHARS: u16 = 0xA220;
const WIN_ERASE_RECTANGLE: u16 = 0xA219;
const WIN_GET_ACTIVE_WINDOW: u16 = 0xA1FF;
const WIN_GET_DRAW_WINDOW: u16 = 0xA1FE;
const WIN_SET_ACTIVE_WINDOW: u16 = 0xA1FC;
const WIN_SET_DRAW_WINDOW: u16 = 0xA1FD;

/// The form, its strings' list, and its one button.
const FORM: u16 = 11600;
const BUTTON: u16 = 11603;
/// The picture of an error, where the program's routine leaves its text to
/// the system.
const ERROR_PICTURE: u16 = 11623;

/// The dialog's chunk, and its fields.
const DIALOG: u32 = 0xD2;
const TIMEOUT: u32 = 4;
const FLAGS: u32 = 8;
const ERROR: u32 = 10;
const STAGE: u32 = 12;
const MESSAGE: u32 = 14;
const PICTURE: u32 = 144;
const LABEL: u32 = 146;
const DRAW_WINDOW: u32 = 166;
const ACTIVE_WINDOW: u32 = 170;
const ACTIVE_FORM: u32 = 174;
const INSERTION: u32 = 178;
const INSERTION_X: u32 = 180;
const INSERTION_Y: u32 = 182;
const ROUTINE: u32 = 184;
const TITLE: u32 = 188;

// Its flags.
const TO_DRAW: u8 = 0x80;
const CANCELLED: u8 = 0x40;
const ENDED: u8 = 0x20;
const DETAILS: u8 = 0x10;
const NEW_MESSAGE: u8 = 0x08;

/// The most of a text or a message.
const MOST: u16 = 128;

// What the program's routine is given.
const ASKED: u32 = 22;
const ASKED_CANCELLED: u8 = 0x80;
const ASKED_DETAILS: u8 = 0x40;
const ASKED_TEXT: u8 = 0x20;
const ASKED_TIMED_OUT: u8 = 0x10;

/// Where the text goes: its left, top, width and height.
const BOX: [u16; 4] = [40, 12, 110, 52];

/// Room on the stack: the routine's block, a rectangle, an event.
const ROOM: u32 = 64;
const RECTANGLE: u32 = 24;
const EVENT: u32 = 32;

impl Engine {
    fn progress_flags(&mut self, dialog: u32, clear: u8, set: u8) -> Answer {
        let flags = self.byte(dialog + FLAGS)?;
        self.write(dialog + FLAGS, &[flags & !clear | set])
    }

    /// Room on the stack while one of these runs: where it was, and the
    /// room.
    fn progress_room(&mut self) -> (u32, u32) {
        let sp = self.cpu.registers.sp();
        let at = (sp - ROOM) & !1;
        self.cpu.registers.set_sp(at);
        (sp, at)
    }

    /// `ProgressPtr PrgStartDialog(const Char *title, PrgCallbackFunc
    /// textCallback)`: its form drawn, with no text until the first update;
    /// what was active kept, to be so again.
    pub(super) fn prg_start_dialog(&mut self) -> Answer {
        const PAGE_DOWN_KEY: u32 = 4;
        const TITLE_MOST: u16 = 20;
        let (title, routine) = (self.arg32(0)?, self.arg32(4)?);
        let Some(dialog) = self.new_chunk(DYNAMIC, DIALOG, None) else {
            return fault("PrgStartDialog with no room: not measured");
        };
        self.ask(MEM_PTR_SET_OWNER, &pushed().long(dialog).word(0))?;
        self.write(dialog, &[0; DIALOG as usize])?;
        let (_, active) = self.ask(FRM_GET_ACTIVE_FORM, &pushed())?;
        self.write32(dialog + ACTIVE_FORM, active)?;
        if active == 0 {
            let (_, draw) = self.ask(WIN_GET_DRAW_WINDOW, &pushed())?;
            self.write32(dialog + DRAW_WINDOW, draw)?;
            let (_, window) = self.ask(WIN_GET_ACTIVE_WINDOW, &pushed())?;
            self.write32(dialog + ACTIVE_WINDOW, window)?;
        }
        let (enabled, _) = self.ask(INS_PT_ENABLED, &pushed())?;
        self.write(dialog + INSERTION, &[enabled as u8])?;
        self.ask(INS_PT_GET_LOCATION, &pushed().long(dialog + INSERTION_X).long(dialog + INSERTION_Y))?;
        let (_, form) = self.ask(FRM_INIT_FORM, &pushed().word(FORM))?;
        self.write32(dialog, form)?;
        self.ask(MEM_PTR_SET_OWNER, &pushed().long(form).word(0))?;
        self.ask(FRM_SET_ACTIVE_FORM, &pushed().long(form))?;
        if title != 0 && self.byte(title)? != 0 {
            self.ask(STR_NCOPY, &pushed().long(dialog + TITLE).long(title).word(TITLE_MOST))?;
            self.ask(FRM_SET_TITLE, &pushed().long(form).long(dialog + TITLE))?;
        }
        self.write32(dialog + ROUTINE, routine)?;
        let (keys, _) = self.ask(KEY_CURRENT_STATE, &pushed())?;
        // The scroll-down button held as it starts asks for details.
        self.progress_flags(dialog, 0, TO_DRAW | if keys & PAGE_DOWN_KEY != 0 { DETAILS } else { 0 })?;
        // One not visible already.
        if self.byte(form + 42)? & 0x20 == 0 {
            self.ask(FRM_DRAW_FORM, &pushed().long(form))?;
        }
        self.cpu.registers.a[0] = dialog;
        Ok(())
    }

    /// `void PrgStopDialog(ProgressPtr prgP, Boolean force)`: one ended in
    /// an error waits for its button, unless forced; then what was active
    /// before is again.
    pub(super) fn prg_stop_dialog(&mut self) -> Answer {
        let dialog = self.arg32(0)?;
        let force = self.byte(self.cpu.registers.sp() + 4)? != 0;
        if dialog == 0 {
            return Ok(());
        }
        let (sp, at) = self.progress_room();
        if self.byte(dialog + FLAGS)? & ENDED != 0 && !force {
            loop {
                self.ask(EVT_GET_EVENT, &pushed().long(at + EVENT).long(u32::MAX))?;
                if !self.progress_handled(dialog, at + EVENT, at)? {
                    break;
                }
            }
        }
        let form = self.read32(dialog)?;
        let active = self.read32(dialog + ACTIVE_FORM)?;
        self.ask(FRM_ERASE_FORM, &pushed().long(form))?;
        let (x, y) = (self.read16(dialog + INSERTION_X)?, self.read16(dialog + INSERTION_Y)?);
        self.ask(INS_PT_SET_LOCATION, &pushed().word(x).word(y))?;
        self.ask(FRM_SET_ACTIVE_FORM, &pushed().long(active))?;
        self.ask(FRM_DELETE_FORM, &pushed().long(form))?;
        if active == 0 {
            let (draw, window) = (self.read32(dialog + DRAW_WINDOW)?, self.read32(dialog + ACTIVE_WINDOW)?);
            self.ask(WIN_SET_DRAW_WINDOW, &pushed().long(draw))?;
            self.ask(WIN_SET_ACTIVE_WINDOW, &pushed().long(window))?;
            self.ask(FRM_SET_ACTIVE_FORM, &pushed().long(active))?;
        }
        self.ask(MEM_CHUNK_FREE, &pushed().long(dialog))?;
        self.cpu.registers.set_sp(sp);
        Ok(())
    }

    /// `void PrgUpdateDialog(ProgressPtr prgP, UInt16 err, UInt16 stage,
    /// const Char *messageP, Boolean updateNow)`: drawn again only for
    /// what is new, now or at the next event handled.
    pub(super) fn prg_update_dialog(&mut self) -> Answer {
        let (dialog, error, stage, message) = (self.arg32(0)?, self.arg16(4)?, self.arg16(6)?, self.arg32(8)?);
        let now = self.byte(self.cpu.registers.sp() + 12)? != 0;
        if dialog == 0 {
            return Ok(());
        }
        self.progress_flags(dialog, NEW_MESSAGE, 0)?;
        let mut new = self.read16(dialog + STAGE)? != stage;
        self.write16(dialog + STAGE, stage)?;
        let kept = dialog + MESSAGE;
        if message != 0 {
            let arguments = pushed().long(kept).long(message).long(u32::from(MOST));
            if self.ask(STR_NCOMPARE, &arguments)?.0 as u16 != 0 {
                self.ask(STR_NCOPY, &pushed().long(kept).long(message).word(MOST))?;
                self.progress_flags(dialog, 0, NEW_MESSAGE)?;
                new = true;
            }
        } else if self.byte(kept)? != 0 {
            self.write(kept, &[0])?;
            self.progress_flags(dialog, 0, NEW_MESSAGE)?;
            new = true;
        }
        new |= self.read16(dialog + ERROR)? != error;
        self.write16(dialog + ERROR, error)?;
        if new {
            self.progress_flags(dialog, 0, TO_DRAW)?;
        }
        if !now {
            self.ask(EVT_WAKEUP, &pushed())?;
            return Ok(());
        }
        let (sp, at) = self.progress_room();
        self.progress_drawn(dialog, at)?;
        self.cpu.registers.set_sp(sp);
        Ok(())
    }

    /// `Boolean PrgHandleEvent(ProgressPtr prgP, EventType *eventP)`:
    /// false once it is cancelled, or its error seen.
    pub(super) fn prg_handle_event(&mut self) -> Answer {
        let (dialog, event) = (self.arg32(0)?, self.arg32(4)?);
        let mut goes_on = false;
        if dialog != 0 {
            let (sp, at) = self.progress_room();
            if event == 0 {
                self.progress_drawn(dialog, at)?;
            } else {
                goes_on = self.progress_handled(dialog, event, at)?;
            }
            self.cpu.registers.set_sp(sp);
        }
        self.answer_number(i32::from(goes_on))
    }

    fn progress_handled(&mut self, dialog: u32, event: u32, at: u32) -> Result<bool, Stop> {
        const KEY_DOWN: u16 = 4;
        const CONTROL_SELECTED: u16 = 9;
        const APP_STOP: u16 = 22;
        const PAGE_DOWN: u16 = 12;
        // Two of the system's own characters, not to be acted on: the
        // second is where there is an error.
        const LET_BY: u16 = 0x010E;
        const LET_BY_UNLESS_ENDED: u16 = 0x0114;
        if self.read16(event)? == KEY_DOWN {
            match self.read16(event + 8)? {
                PAGE_DOWN => self.progress_flags(dialog, 0, DETAILS | TO_DRAW)?,
                LET_BY => return Ok(true),
                LET_BY_UNLESS_ENDED if self.read16(dialog + ERROR)? == 0 => return Ok(true),
                _ => {}
            }
        }
        if self.ask(SYS_HANDLE_EVENT, &pushed().long(event))?.0 as u8 == 0
            && self.ask(MENU_HANDLE_EVENT, &pushed().long(0).long(event).long(at))?.0 as u8 == 0
        {
            let form = self.read32(dialog)?;
            self.ask(FRM_HANDLE_EVENT, &pushed().long(form).long(event))?;
        }
        let mut goes_on = true;
        match self.read16(event)? {
            CONTROL_SELECTED if self.read16(event + 8)? == BUTTON => {
                goes_on = false;
                if self.byte(dialog + FLAGS)? & ENDED != 0 || self.read16(dialog + ERROR)? != 0 {
                    return Ok(false);
                }
                self.progress_flags(dialog, 0, CANCELLED | TO_DRAW)?;
            }
            APP_STOP => {
                self.ask(SND_PLAY_SYSTEM_SOUND, &pushed().byte(2))?;
            }
            _ => {}
        }
        self.progress_drawn(dialog, at)?;
        Ok(goes_on)
    }

    /// The dialog drawn as it now is, if it is to be: its text asked of
    /// the program's routine, or the system's where that says it has none.
    fn progress_drawn(&mut self, dialog: u32, at: u32) -> Answer {
        let timeout = self.read32(dialog + TIMEOUT)?;
        let mut timed_out = false;
        if timeout != 0 && self.events.ticks > timeout {
            self.write32(dialog + TIMEOUT, 0)?;
            timed_out = self.byte(dialog + FLAGS)? & TO_DRAW == 0;
            self.progress_flags(dialog, 0, TO_DRAW)?;
        }
        let flags = self.byte(dialog + FLAGS)?;
        if flags & TO_DRAW == 0 {
            return Ok(());
        }
        let (_, text) = self.ask(MEM_PTR_NEW, &pushed().long(u32::from(MOST) + 1))?;
        let (_, message) = self.ask(MEM_PTR_NEW, &pushed().long(u32::from(MOST) + 1))?;
        if text == 0 || message == 0 {
            return fault("a progress dialog with no room for its text: not measured");
        }
        self.write(text, &[0])?;
        self.ask(STR_NCOPY, &pushed().long(message).long(dialog + MESSAGE).word(MOST))?;
        self.progress_flags(dialog, TO_DRAW, 0)?;
        let (stage, error, picture) =
            (self.read16(dialog + STAGE)?, self.read16(dialog + ERROR)?, self.read16(dialog + PICTURE)?);
        let mut cancelled = flags & CANCELLED != 0;
        let told = [
            (cancelled, ASKED_CANCELLED),
            (flags & DETAILS != 0, ASKED_DETAILS),
            (true, ASKED_TEXT),
            (timed_out, ASKED_TIMED_OUT),
        ];
        let told = told.iter().filter(|(is, _)| *is).fold(0, |all, (_, flag)| all | flag);
        let block = pushed().word(stage).long(text).word(MOST).long(message).word(error).word(picture);
        let block = block.byte(told).long(self.read32(dialog + TIMEOUT)?);
        debug_assert_eq!(block.0.len(), ASKED as usize);
        self.write(at, &block.0)?;
        let routine = self.read32(dialog + ROUTINE)?;
        let answered = self.call_now(routine, &at.to_be_bytes())? as u8 != 0;
        let told = self.byte(at + 16)?;
        let (mut error, mut picture) = (error, picture);
        if answered {
            self.write32(dialog + TIMEOUT, self.read32(at + 18)?)?;
            cancelled = told & ASKED_CANCELLED != 0;
            (error, picture) = (self.read16(at + 12)?, self.read16(at + 14)?);
        } else {
            let index = match (cancelled, error) {
                (true, 0) => 2,
                (_, 0) => 4,
                _ => 3,
            };
            self.ask(SYS_STRING_BY_INDEX, &pushed().word(FORM).word(index).long(text).word(MOST))?;
            if index == 3 {
                let length = self.string(text)?.len() as u32;
                let arguments = pushed().word(error).long(text + length).word(MOST - length as u16);
                self.ask(SYS_ERR_STRING, &arguments)?;
                picture = ERROR_PICTURE;
            }
            // Without an error the ROM draws a picture of an ID it never
            // set: the last one kept here.
        }
        if told & ASKED_TEXT != 0 {
            self.progress_text(text, at + RECTANGLE)?;
        }
        if picture != self.read16(dialog + PICTURE)? {
            let (_, bitmap) = self.ask(DM_GET_RESOURCE, &pushed().long(u32::from_be_bytes(*b"Tbmp")).word(picture))?;
            if bitmap != 0 {
                let (_, bits) = self.ask(MEM_HANDLE_LOCK, &pushed().long(bitmap))?;
                self.ask(WIN_DRAW_BITMAP, &pushed().long(bits).word(4).word(12))?;
                self.ask(MEM_HANDLE_UNLOCK, &pushed().long(bitmap))?;
                self.write16(dialog + PICTURE, picture)?;
            }
        }
        self.progress_button(dialog, cancelled, error)?;
        self.ask(MEM_CHUNK_FREE, &pushed().long(text))?;
        self.ask(MEM_CHUNK_FREE, &pushed().long(message))?;
        Ok(())
    }

    /// The button gone from one cancelled; an error's, OK.
    fn progress_button(&mut self, dialog: u32, cancelled: bool, error: u16) -> Answer {
        let form = self.read32(dialog)?;
        let (index, _) = self.ask(FRM_GET_OBJECT_INDEX, &pushed().long(form).word(BUTTON))?;
        let (_, button) = self.ask(FRM_GET_OBJECT_PTR, &pushed().long(form).word(index as u16))?;
        match (cancelled, error) {
            (true, 0) => {
                self.ask(CTL_HIDE_CONTROL, &pushed().long(button))?;
            }
            (false, 1..) => {
                self.ask(CTL_SHOW_CONTROL, &pushed().long(button))?;
                let label = dialog + LABEL;
                self.ask(SYS_STRING_BY_INDEX, &pushed().word(FORM).word(1).long(label).word(7))?;
                self.ask(CTL_SET_LABEL, &pushed().long(button).long(label))?;
                self.ask(CTL_DRAW_CONTROL, &pushed().long(button))?;
                self.progress_flags(dialog, 0, ENDED)?;
            }
            _ => {}
        }
        Ok(())
    }

    /// The text in its box, in bold, wrapped, and in the middle where it
    /// is not as tall.
    fn progress_text(&mut self, text: u32, rectangle: u32) -> Answer {
        let [left, top, width, height] = BOX;
        let (font, _) = self.ask(FNT_SET_FONT, &pushed().byte(1))?;
        let line = self.ask(FNT_LINE_HEIGHT, &pushed())?.0 as u16;
        let mut rest = self.string(text)?.len() as u16;
        let (mut lines, mut at) = (1, text);
        loop {
            let wrapped = self.ask(FLD_WORD_WRAP, &pushed().long(at).word(width))?.0 as u16;
            rest = rest.wrapping_sub(wrapped);
            at += u32::from(wrapped);
            if wrapped == 0 || rest == 0 {
                break;
            }
            lines += 1;
        }
        for (index, word) in BOX.into_iter().enumerate() {
            self.write16(rectangle + index as u32 * 2, word)?;
        }
        self.ask(WIN_ERASE_RECTANGLE, &pushed().long(rectangle).word(0))?;
        let mut row = top;
        if line * lines < height {
            row += (height - line * lines) / 2;
        } else {
            lines = height / line;
        }
        let mut at = text;
        for _ in 0..lines {
            let wrapped = self.ask(FLD_WORD_WRAP, &pushed().long(at).word(width))?.0 as u16;
            let last = at + u32::from(wrapped).wrapping_sub(1);
            if wrapped > 0 && self.byte(last)? == b'\n' {
                self.write(last, b" ")?;
            }
            self.ask(WIN_DRAW_CHARS, &pushed().long(at).word(wrapped).word(left).word(row))?;
            at += u32::from(wrapped);
            row += line;
        }
        self.ask(FNT_SET_FONT, &pushed().byte(font as u8))?;
        Ok(())
    }
}
