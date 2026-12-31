//! The system's fatal error: its dialog, drawn on the display with no form
//! and no window of its own, its button followed in a loop of its own, and
//! the device reset.

use super::font::{self, Ink};
use super::window::Mode;
use super::{fault, Answer, Engine, Stop, ERR_DISPLAY, SYS_RESET};

/// The dialog's rectangle, the display's lower two thirds inset by 2, and
/// its frame, round and 2 wide [read out: Palm III ROM 3.0 +$1571C].
const DIALOG: [i32; 4] = [2, 55, 156, 103];
const DIALOG_FRAME: u16 = 0x0302;
const TITLE: &[u8] = b"Fatal Error";
/// Its one button: its rectangle, frame and corner [read out: +$15836].
const BUTTON: [i32; 4] = [53, 141, 50, 12];
const BUTTON_FRAME: u16 = 0x0401;
const BUTTON_LABEL: &[u8] = b"Reset";
const BUTTON_CORNER: u16 = 4;
/// The bold font, the program's own after.
const BOLD: u8 = 1;
/// The system's flags of errors: its lowest bit set while one is shown.
pub(super) const ERRORS: u32 = 0x270;
/// What a program finds in them: without the bit, an error goes to the
/// debugger [read out: +$14008; measured: case:errdisplay].
pub(super) const ERRORS_AT_START: u16 = 0x40;

/// The fatal error `MemHandleLock` makes with the memory's semaphore held:
/// the system's timers stop, and with them the digitizer's reads, so that
/// the dialog's button is never pressed. "Not a Handle", made without it,
/// takes the tap [measured: case:corpus/databasetaps, its trace].
const IN_SEMAPHORE: (&str, u16) = ("MemoryMgrNew.c", 3970);

/// Where the pen came down, and where it lifted.
pub(super) type Stroke = [(i16, i16); 2];

impl Engine {
    /// `void ErrDisplayFileLineMsg(const Char *filename, UInt16 lineNo,
    /// const Char *msg)`: the three in a line, given to `SysFatalAlert`,
    /// and the device reset after; going on where a patch of `SysReset`
    /// returns [read out: Palm III ROM 3.0 +$13FB4; measured:
    /// case:errdisplay].
    pub(super) fn err_display_file_line_msg(&mut self) -> Answer {
        let mut text = self.string(self.arg32(0)?)?;
        text.extend_from_slice(format!(", Line:{}, ", self.arg16(4)?).as_bytes());
        text.extend(self.string(self.arg32(6)?)?);
        if text.len() >= 256 {
            return fault("a fatal error of more text than its room: not measured");
        }
        let flags = self.read16(ERRORS)?;
        if flags & 1 != 0 {
            return fault("a fatal error while one is shown: the device stops for good");
        }
        self.write16(ERRORS, flags | 1)?;
        self.fatal_alert(&text)?;
        self.sys_reset()?;
        self.write16(ERRORS, self.read16(ERRORS)? & !1)
    }

    /// A fatal error of a routine of the system's, given to a program's
    /// patch of `ErrDisplayFileLineMsg` where there is one, which may throw
    /// out of it [measured: case:pastends]. Where the patch returns the
    /// routine goes on, which is not modelled.
    pub(super) fn patched_error(&mut self, file: &'static str, line: u16, message: &'static str) -> Stop {
        let fatal = Stop::Fatal { file, line, message };
        match self.patched(ERR_DISPLAY) {
            Ok(Some(patch)) => self.error_given(patch, file, line, message).err().unwrap_or(fatal),
            Ok(None) => fatal,
            Err(stop) => stop,
        }
    }

    fn error_given(&mut self, patch: u32, file: &str, line: u16, message: &str) -> Answer {
        let text = [file.as_bytes(), b"\0", message.as_bytes(), b"\0"].concat();
        let sp = self.cpu.registers.sp();
        let at = (sp - text.len() as u32) & !1;
        self.write(at, &text)?;
        self.cpu.registers.set_sp(at);
        let mut arguments = at.to_be_bytes().to_vec();
        arguments.extend(line.to_be_bytes());
        arguments.extend((at + file.len() as u32 + 1).to_be_bytes());
        self.call_now(patch, &arguments)?;
        fault("a system's routine gone on with after its fatal error: not measured")
    }

    /// An error of the system's own shown so, and the device reset. The
    /// routine it was in goes on where a patch of `SysReset` returns, which
    /// is not modelled.
    pub(super) fn system_error(&mut self, file: &str, line: u16, message: &str) -> Answer {
        self.write16(ERRORS, self.read16(ERRORS)? | 1)?;
        // An exception of the processor's says no more than that it is one
        // [read out: Palm III ROM 3.0 +$1360].
        let text = if file.is_empty() {
            message.to_string()
        } else {
            format!("{file}, Line:{line}, {message}")
        };
        self.fatal_dialog(text.as_bytes())?;
        if (file, line) == IN_SEMAPHORE {
            self.pictures_taken(None)?;
            return fault("a fatal error with the memory's semaphore held: the device stops for good");
        }
        self.fatal_button()?;
        self.sys_reset()?;
        fault("a system's routine gone on with after its fatal error: not measured")
    }

    /// `UInt16 SysFatalAlert(const Char *msg)`: nought, its one button's.
    pub(super) fn sys_fatal_alert(&mut self) -> Answer {
        let text = self.string(self.arg32(0)?)?;
        self.fatal_alert(&text)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// The fatal error's dialog, until its button is tapped: the display
    /// left as it is then, and the draw window, and the font bold.
    fn fatal_alert(&mut self, text: &[u8]) -> Answer {
        self.fatal_dialog(text)?;
        self.fatal_button()
    }

    fn fatal_dialog(&mut self, text: &[u8]) -> Answer {
        self.draw = self.display;
        let [left, top, width, height] = DIALOG;
        self.rectangle_in_draw([left - 2, top - 2, width + 4, height + 4], 0, Mode::Erase)?;
        self.frame_in_draw(DIALOG_FRAME, DIALOG, Mode::Draw)?;
        self.font = BOLD;
        let bold = usize::from(BOLD);
        let line = self.line_height()?;
        self.rectangle_in_draw([left, top, width, line], 0, Mode::Draw)?;
        let middle = (width - font::line_width(bold, TITLE) + 1) >> 1;
        self.draw_text(BOLD, TITLE, (middle, top - 1), Ink::Invert)?;
        let mut rest = text;
        let mut y = top + 8 + line;
        loop {
            let taken = font::wrap(bold, rest, width - 16);
            if taken == 0 {
                break;
            }
            self.draw_text(BOLD, &rest[..taken], (left + 8, y), Ink::Paint)?;
            rest = &rest[taken..];
            y += line;
        }
        self.frame_in_draw(BUTTON_FRAME, BUTTON, Mode::Draw)?;
        let [left, top, width, height] = BUTTON;
        let across = left + ((width + 1 - font::line_width(bold, BUTTON_LABEL)) >> 1);
        self.draw_text(BOLD, BUTTON_LABEL, (across, top + (height - line) / 2), Ink::Paint)
    }

    fn fatal_button(&mut self) -> Answer {
        // The loop asks `EvtGetPen` and nothing else: the insertion point
        // stays as the dialog found it [measured: case:corpus/rulingstaps,
        // its trace].
        let turning = self.insertion_held(false);
        let mut strokes = Vec::new();
        while !self.fatal_button_tapped(&mut strokes)? {}
        self.insertion_held(turning);
        self.leave_strokes(&strokes);
        Ok(())
    }

    /// The pen down next, followed until it lifts where it came down on
    /// the button, inverted while the pen is on it: whether it lifted on
    /// it [read out: +$155E8].
    ///
    /// On the device a second tap may be lost. The strokes are left in the
    /// queue, so after one the loop no longer sleeps in `EvtGetPen`, which
    /// copies the point first and whether the pen is down some hundred
    /// clocks later [read out: +$174E4]: a pen put down between is looked
    /// for where the last was, and then not until it lifts (Add Assist's
    /// alert, traced: the second, fourth and sixth of seven taps). Here
    /// every tap is looked for where it is.
    fn fatal_button_tapped(&mut self, strokes: &mut Vec<Stroke>) -> Result<bool, Stop> {
        self.pictures_before_pen()?;
        let (x, y) = self.tap_later()?;
        if !Self::contains(BUTTON, (i32::from(x), i32::from(y))) {
            strokes.push([(x, y), self.track_pen()]);
            return Ok(false);
        }
        let down = (x, y);
        self.rectangle_in_draw(BUTTON, BUTTON_CORNER, Mode::Invert)?;
        self.pictures_until(self.pen_until())?;
        let (x, y) = self.track_pen();
        strokes.push([down, (x, y)]);
        let on = Self::contains(BUTTON, (i32::from(x), i32::from(y)));
        if !on {
            self.rectangle_in_draw(BUTTON, BUTTON_CORNER, Mode::Invert)?;
        }
        Ok(on)
    }

    /// `void SysReset(void)`: the program gone, and all else but the
    /// storage heap; or a patch of it called.
    pub(super) fn sys_reset(&mut self) -> Answer {
        match self.patched(SYS_RESET)? {
            Some(patch) => self.call_now(patch, &[]).map(|_| ()),
            None => Err(Stop::Reset),
        }
    }
}
