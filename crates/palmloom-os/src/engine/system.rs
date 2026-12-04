//! `SysHandleEvent`: what the system takes of a program's events, as far as
//! Memo Pad's first screen and its stopping ask [measured:
//! case:memopad#launch].
//!
//! The pen on the silkscreen is the system's: on Applications, as it is
//! lifted, a launch key, command and all; and that key, the program asked
//! to stop. Everything else is the program's.

use super::{Answer, Engine};

const PEN_DOWN: u16 = 1;
const PEN_UP: u16 = 2;
const KEY_DOWN: u16 = 4;
const APP_STOP: u16 = 22;
/// `launchChr`, and the modifier a command key has.
const LAUNCH: u16 = 0x0108;
const COMMAND: u16 = 0x0008;
/// Below the screen is the silkscreen.
const SILKSCREEN: i16 = 160;
/// Applications, on the silkscreen: where the host taps it
/// (`oracle/host/record.lua`, `APPLICATIONS`); its edges not measured.
const APPLICATIONS: [i16; 4] = [0, 160, 27, 30];

impl Engine {
    /// `Boolean SysHandleEvent(EventPtr eventP)`.
    pub(super) fn sys_handle_event(&mut self) -> Answer {
        let event = self.arg32(0)?;
        let (x, y) = self.pen_start();
        let on_silkscreen = y >= SILKSCREEN;
        let handled = match self.read16(event)? {
            PEN_DOWN => on_silkscreen,
            PEN_UP if on_silkscreen => {
                let [left, top, width, height] = APPLICATIONS;
                if (left..left + width).contains(&x) && (top..top + height).contains(&y) {
                    self.enqueue_key([LAUNCH, 0, COMMAND]);
                }
                true
            }
            KEY_DOWN => {
                let (key, modifiers) = (self.read16(event + 8)?, self.read16(event + 12)?);
                let launch = key == LAUNCH && modifiers & COMMAND != 0;
                if launch {
                    self.enqueue_form_event(APP_STOP, 0)?;
                }
                launch
            }
            _ => false,
        };
        self.cpu.registers.d[0] = u32::from(handled);
        Ok(())
    }
}

impl Engine {
    /// `void GrfSetState(Boolean capsLock, Boolean numLock, Boolean
    /// upperShift)`: kept for Graffiti, which PalmLoom has none of yet.
    /// Memo Pad sets the shift for a new memo; the reference's screen
    /// shows nothing of it after keys [measured: case:memoedit#launch].
    pub(super) fn grf_set_state(&mut self) -> Answer {
        let sp = self.cpu.registers.sp();
        let state = [self.byte(sp)?, self.byte(sp + 2)?, self.byte(sp + 4)?];
        self.graffiti = state.map(|flag| flag != 0);
        Ok(())
    }
}
