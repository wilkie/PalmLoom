//! `SysHandleEvent`: what the system takes of a program's events, as far as
//! Memo Pad's first screen and its stopping ask [measured:
//! case:memopad#launch].
//!
//! The pen on the silkscreen is the system's: on one of its buttons, as it
//! is lifted, the button's key, a command key; and the launch key, the
//! program asked to stop. Everything else is the program's, the menu key
//! too, which `MenuHandleEvent` takes.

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
/// The silkscreen's buttons, as `EvtGetPenBtnList` gives them: each one's
/// rectangle, and its key's character, key code and modifiers -- Menu,
/// Applications, Calculator and Find [measured: case:silkscreen].
const BUTTONS: [([i16; 4], [u16; 3]); 4] = [
    ([0, 192, 27, 28], [0x0105, 0, COMMAND]),
    ([0, 164, 27, 28], [LAUNCH, 0, COMMAND]),
    ([133, 164, 27, 28], [0x010B, 0, COMMAND]),
    ([133, 192, 27, 28], [0x010A, 0, COMMAND]),
];

impl Engine {
    /// `Boolean SysHandleEvent(EventPtr eventP)`.
    pub(super) fn sys_handle_event(&mut self) -> Answer {
        let event = self.arg32(0)?;
        let (x, y) = self.pen_start();
        let on_silkscreen = y >= SILKSCREEN;
        let handled = match self.read16(event)? {
            PEN_DOWN => on_silkscreen,
            PEN_UP if on_silkscreen => {
                let button = BUTTONS.iter().find(|([left, top, width, height], _)| {
                    (*left..left + width).contains(&x) && (*top..top + height).contains(&y)
                });
                if let Some(&(_, key)) = button {
                    self.enqueue_key(key);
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

impl Engine {
    /// `const PenBtnInfoType *EvtGetPenBtnList(UInt16 *numButtons)`: the
    /// table, made in memory the first time it is asked for.
    pub(super) fn evt_get_pen_btn_list(&mut self) -> Answer {
        let at = if let Some(at) = self.pen_buttons {
            at
        } else {
            let mut bytes = Vec::new();
            for (rectangle, key) in BUTTONS {
                bytes.extend(rectangle.iter().flat_map(|word| word.to_be_bytes()));
                bytes.extend(key.iter().flat_map(|word| word.to_be_bytes()));
            }
            let at = self.chunk(bytes.len() as u32)?;
            self.write(at, &bytes)?;
            self.pen_buttons = Some(at);
            at
        };
        self.write16(self.arg32(0)?, BUTTONS.len() as u16)?;
        self.cpu.registers.a[0] = at;
        Ok(())
    }
}

impl Engine {
    /// `UInt32 KeyCurrentState(void)`: the hard keys held down, none, as
    /// the host presses none.
    #[allow(clippy::unnecessary_wraps)]
    pub(super) fn key_current_state(&mut self) -> Answer {
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `UInt32 KeySetMask(UInt32 keyMask)`: the mask before, all the keys
    /// after a reset. What a key masked does is not yet modelled: the host
    /// presses none.
    pub(super) fn key_set_mask(&mut self) -> Answer {
        let mask = self.arg32(0)?;
        self.cpu.registers.d[0] = std::mem::replace(&mut self.key_mask, mask);
        Ok(())
    }
}
