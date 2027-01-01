//! The insertion point, as the ROM's routines keep it: whether it is
//! enabled, whether it is drawn, where and how tall, the tick it was last
//! turned, and the display's bits under it [read out: Palm III ROM 3.0
//! +$40A2A to +$40C1C, `InsPtInitialize` to `InsPtSetLocation`].
//!
//! It is two pixels wide and its height tall, drawn black on the display
//! window over the bits saved from under it, and taken away by putting
//! them back. Enabled, it is drawn at once, and turned each 50 ticks
//! after by `EvtGetEvent`, which waits no longer than until the next turn
//! [read out: +$331F4, +$332EA].

// The traps answer alike, some never failing.
#![allow(clippy::unnecessary_wraps)]

use super::window::Mode;
use super::{Answer, Engine};

/// The ticks between the insertion point's turns.
pub(super) const BLINK_TICKS: u32 = 50;

/// The clocks the insertion point takes to be drawn past the bits under it
/// saved, and to be taken away past their putting back: its rectangle, 6,700,
/// and the display made the draw window and not (case:corpus/wwalk308,
/// traced; timed, case:trapcost37).
const DRAWN: u64 = 8_500;
const TAKEN_AWAY: u64 = 1_300;
/// Its width.
const WIDTH: i32 = 2;

/// The insertion point's state.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub(super) struct InsPt {
    pub(super) enabled: bool,
    /// Whether it is drawn now.
    on: bool,
    pub(super) at: (i16, i16),
    pub(super) height: i16,
    /// The tick it was last turned at.
    last: u32,
    /// The display's bits saved from under it while it is drawn.
    saved: u32,
}

impl Engine {
    /// Drawn where it is not, taken away where it is, on the display
    /// window whichever is drawn in [read out: +$40A60].
    fn ins_pt_turn(&mut self) -> Answer {
        let draw = std::mem::replace(&mut self.draw, self.display);
        let turned = self.ins_pt_draw();
        self.draw = draw;
        turned
    }

    fn ins_pt_draw(&mut self) -> Answer {
        let (x, y) = (i32::from(self.inspt.at.0), i32::from(self.inspt.at.1));
        if self.inspt.on {
            self.restore_bits(self.inspt.saved, (x, y))?;
            self.cpu.cycles += TAKEN_AWAY;
            self.inspt.on = false;
        } else if self.inspt.height != 0 {
            let height = i32::from(self.inspt.height);
            // The window what is under it is kept in is a chunk of the
            // program's, by its `SysAppInfoType` [read out: +$40AA0;
            // measured: case:corpus/rot13ckeys2, traced].
            self.own_info()?;
            self.inspt.saved = self.save_bits([x, y, WIDTH, height])?;
            self.rectangle_in_draw([x, y, WIDTH, height], 0, Mode::Draw)?;
            self.cpu.cycles += DRAWN;
            self.inspt.on = true;
        }
        Ok(())
    }

    /// `void InsPtInitialize(void)`: off, and nowhere, what it showed not
    /// taken away [read out: +$40A2A; measured: case:smallcalls, not on
    /// after].
    pub(super) fn ins_pt_initialize(&mut self) -> Answer {
        self.inspt = InsPt::default();
        Ok(())
    }

    /// Enabled or not: turned where that changes whether it is drawn, the
    /// tick counted from where it is drawn so [read out: +$40B36].
    pub(super) fn insertion_enable(&mut self, enabled: bool) -> Answer {
        self.inspt.enabled = enabled;
        if enabled == self.inspt.on {
            return Ok(());
        }
        if enabled {
            // The tick as `TimGetTicks` reads it, what the call has spent
            // so far counted.
            self.spent();
            self.inspt.last = self.events.ticks;
        }
        self.ins_pt_turn()
    }

    /// Moved: taken away from where it was, and drawn where it now is if
    /// it was enabled [read out: +$40BF4].
    pub(super) fn insertion_locate(&mut self, at: (i16, i16)) -> Answer {
        let enabled = self.inspt.enabled;
        self.insertion_enable(false)?;
        self.inspt.at = at;
        self.insertion_enable(enabled)
    }

    /// Where it is and the tick its blink is counted from.
    pub(super) fn insertion_since(&self) -> ((i16, i16), u32) {
        (self.inspt.at, self.inspt.last)
    }

    /// Its blink counted from a tick again, where it is still where it was.
    pub(super) fn insertion_counted(&mut self, (at, last): ((i16, i16), u32)) {
        if self.inspt.at == at {
            self.inspt.last = last;
        }
    }

    /// What `FrmActiveState` keeps of it as a dialog comes up: whether it
    /// was enabled, and where it was [read out: +$403B4].
    pub(super) fn insertion_kept(&self) -> (bool, (i16, i16)) {
        (self.inspt.enabled, self.inspt.at)
    }

    /// Put back as it was kept, as the dialog goes: where it was, and
    /// enabled as it was, drawn again so [read out: +$40410, +$4043E].
    pub(super) fn insertion_put_back(&mut self, (enabled, at): (bool, (i16, i16))) -> Answer {
        self.insertion_locate(at)?;
        self.insertion_enable(enabled)
    }

    /// Whether it is enabled and any of its box, two wide, is in a
    /// rectangle of the display.
    pub(super) fn insertion_under(&self, [left, top, width, height]: [i32; 4]) -> bool {
        let (x, y) = (i32::from(self.inspt.at.0), i32::from(self.inspt.at.1));
        self.inspt.enabled
            && x < left + width
            && left < x + 2
            && y < top + height
            && top < y + i32::from(self.inspt.height)
    }

    /// Its height set, not drawn so until it is next turned [read out:
    /// +$40BD4].
    pub(super) fn insertion_height(&mut self, height: i16) {
        self.inspt.height = height;
    }

    /// Turned where it is enabled and 50 ticks have gone since it last
    /// was [read out: +$40AF8].
    pub(super) fn insertion_blink(&mut self) -> Answer {
        if self.inspt.enabled && self.events.ticks.wrapping_sub(self.inspt.last) >= BLINK_TICKS {
            self.inspt.last = self.events.ticks;
            self.ins_pt_turn()?;
        }
        Ok(())
    }

    /// Left as it shows, or not, while something waits in a loop that never
    /// turns it: whether it was enabled before.
    pub(super) fn insertion_held(&mut self, enabled: bool) -> bool {
        std::mem::replace(&mut self.inspt.enabled, enabled)
    }

    /// Its blink, begun at this tick, begun so many clocks before instead.
    pub(super) fn insertion_earlier(&mut self, clocks: u64) {
        if !self.inspt.enabled || self.inspt.last != self.events.ticks {
            return;
        }
        let into = self.cpu.cycles - self.cycles_counted;
        let ticks = clocks.saturating_sub(into).div_ceil(super::CYCLES_PER_TICK);
        self.inspt.last = self.inspt.last.wrapping_sub(ticks as u32);
    }

    /// The tick of its next turn, where it is enabled.
    pub(super) fn insertion_due(&self) -> Option<u32> {
        self.inspt.enabled.then(|| self.inspt.last.wrapping_add(BLINK_TICKS))
    }

    /// The ticks `EvtGetEvent` waits for, the insertion point's next turn
    /// the longest where it is enabled, never less than one: `timeout`,
    /// -1 for ever, otherwise [read out: +$332EA].
    pub(super) fn insertion_timeout(&self, timeout: i32) -> i32 {
        if !self.inspt.enabled {
            return timeout;
        }
        let due = (self.inspt.last.wrapping_add(BLINK_TICKS).wrapping_sub(self.events.ticks) as i32).max(1);
        if timeout == -1 || timeout > due { due } else { timeout }
    }

    /// `void InsPtEnable(Boolean enableIt)`.
    pub(super) fn ins_pt_enable(&mut self) -> Answer {
        let enabled = self.byte(self.cpu.registers.sp())? != 0;
        self.insertion_enable(enabled)
    }

    /// `Boolean InsPtEnabled(void)`.
    pub(super) fn ins_pt_enabled(&mut self) -> Answer {
        self.cpu.registers.d[0] = u32::from(self.inspt.enabled);
        Ok(())
    }

    /// `void InsPtSetLocation(Int16 x, Int16 y)`.
    pub(super) fn ins_pt_set_location(&mut self) -> Answer {
        let at = (self.arg16(0)? as i16, self.arg16(2)? as i16);
        self.insertion_locate(at)
    }

    /// `void InsPtGetLocation(Int16 *x, Int16 *y)`.
    pub(super) fn ins_pt_get_location(&mut self) -> Answer {
        let (x, y) = self.inspt.at;
        self.write16(self.arg32(0)?, x as u16)?;
        self.write16(self.arg32(4)?, y as u16)
    }

    /// `void InsPtSetHeight(Int16 height)`.
    pub(super) fn ins_pt_set_height(&mut self) -> Answer {
        let height = self.arg16(0)? as i16;
        self.insertion_height(height);
        Ok(())
    }

    /// `Int16 InsPtGetHeight(void)`.
    pub(super) fn ins_pt_get_height(&mut self) -> Answer {
        self.cpu.registers.d[0] = u32::from(self.inspt.height as u16);
        Ok(())
    }

    /// `void InsPtCheckBlink(void)`.
    pub(super) fn ins_pt_check_blink(&mut self) -> Answer {
        self.insertion_blink()
    }
}
