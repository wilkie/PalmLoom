//! What the system's calls cost in the processor's clocks: charged to the
//! program's time as the device would spend it, so that its ticks pass as
//! the device's do (`Engine::spent`). Each call's cost is a part of its
//! own and a part a unit -- a byte, a character, a row -- fitted to how
//! many ticks many calls of it take at two sizes or more, a third size
//! checking the fit [measured: case:trapcost, case:trapcost2,
//! case:trapcost3, case:trapcost4, case:trapcost5, the loop's own clocks
//! taken away]. A call not measured
//! costs nothing here, as every call did before.

use super::{Answer, Engine};

impl Engine {
    /// Charges a call of the system's its clocks, before it is answered:
    /// its arguments as the program gave them.
    pub(super) fn charge(&mut self, selector: u16) -> Answer {
        let clocks: f64 = match selector {
            // TimGetTicks, SysRandom.
            0xA0F7 => 250.0,
            0xA0C2 => 669.0,
            // StrLen: 264 and 22 a character (0, 7 and 70 measured).
            0xA0C7 => 264.0 + 22.0 * self.string_length(self.arg32(0)?)?,
            // StrCopy: 380.7 and 30.09 a character copied (7 and 70).
            0xA0C5 => 380.7 + 30.09 * self.string_length(self.arg32(4)?)?,
            // MemSet: 773.1 and 7.572 a byte (16 and 160).
            0xA027 => 773.1 + 7.572 * f64::from(self.arg32(4)?),
            // MemMove: 538.9 and 16.035 a byte (16 and 160).
            0xA026 => 538.9 + 16.035 * f64::from(self.arg32(8)?),
            // FntCharsWidth: 497 and 188.2 a character (1, 7 and 70), in
            // the standard font.
            0xA16B => 497.0 + 188.2 * f64::from(self.arg16(4)?),
            // WinDrawChars: 3,748, and 5,443 a character, a little less the
            // more there are (1, 7 and 28, in the standard font: a line
            // fits none of them).
            0xA220 => {
                let characters = f64::from(self.arg16(4)?);
                3_747.7 + characters * (5_443.2 - 0.811 * characters)
            }
            // WinEraseRectangle: 5,436, and a row 175.65 and 1.0638 a
            // column (40 by 20, 40 by 80 and 160 by 20).
            0xA219 => {
                let (width, height) = self.extent(self.arg32(0)?)?;
                5_436.0 + height * (175.65 + 1.0638 * width)
            }
            0xA229 => self.fill_cost()?,
            0xA209 => self.copy_cost()?,
            0xA213 => self.line_cost()?,
            0xA226 => self.bitmap_cost()?,
            // MemHandleLock with MemHandleUnlock 9,553, and MemPtrNew of 64
            // bytes with MemPtrFree 13,670: halved between the two, how
            // each pair is split not measured.
            0xA021 | 0xA022 => 4_776.0,
            0xA013 | 0xA012 => 6_835.0,
            // EvtGetPen reads the digitizer: 44,411 with the pen up, and as
            // much taken with it down, not measured.
            0xA11E => 44_411.0,
            // EvtAddEventToQueue with EvtGetEvent taking the event back
            // 6,423: halved, how it is split not measured, and the
            // EvtGetEvent of other events charged nothing.
            0xA11B => 3_211.0,
            0xA11D if self.event_waiting() => 3_211.0,
            0xA2CC => 296.0,
            0xA173 => 239.0,
            // FrmGetObjectIndex of the second of two objects, the only one
            // measured.
            0xA180 => 3_566.0,
            0xA183 => 568.0,
            0xA2A2 => 288.0,
            0xA171 => self.form_cost()?,
            0xA04F => 264.0,
            0xA05B => 2_026.0,
            // DmWrite: 5,591 and 16.01 a byte (16 and 160).
            0xA076 => 5_591.0 + 16.01 * f64::from(self.arg32(12)?),
            // DmGetRecord with DmReleaseRecord 10,211, and DmGetResource of
            // the system's with DmReleaseResource 30,140: halved, how each
            // pair is split not measured.
            0xA05C | 0xA05E => 5_106.0,
            0xA05F | 0xA061 => 15_070.0,
            _ => return Ok(()),
        };
        self.cpu.cycles += clocks as u64;
        Ok(())
    }

    /// `WinFillRectangle`: 6,752, and a row 485.9 and 1.236 a column (40
    /// by 20, 40 by 80 and 160 by 20, of the black pattern).
    fn fill_cost(&self) -> Result<f64, super::Stop> {
        let (width, height) = self.extent(self.arg32(0)?)?;
        Ok(6_752.0 + height * (485.9 + 1.236 * width))
    }

    /// `WinCopyRectangle` of the display to itself: 8,564, and a row 117.6
    /// and 12.43 a byte it spans (32 by 32, 32 by 64 and 128 by 32, to a
    /// place a byte's whole width off). A copy shifted within the byte
    /// costs 321.7 more a row: measured only at a pixel off and 32 wide.
    fn copy_cost(&self) -> Result<f64, super::Stop> {
        let rectangle = self.arg32(8)?;
        let (width, height) = self.extent(rectangle)?;
        let from = self.read16(rectangle)? as i16;
        let to = self.arg16(12)? as i16;
        let shift = if (i32::from(from) - i32::from(to)).rem_euclid(8) == 0 {
            0.0
        } else {
            321.7
        };
        Ok(8_564.0 + height * (117.6 + shift + 12.43 * (width / 8.0).ceil()))
    }

    /// `WinDrawLine`: 4,612 for a dot, and a pixel more 2.63 across, 44.46
    /// down, and 896 of the longer side aslant (101 pixels across and down,
    /// and 100 by 50: one slope only measured).
    fn line_cost(&self) -> Result<f64, super::Stop> {
        let across = (i32::from(self.arg16(4)? as i16) - i32::from(self.arg16(0)? as i16)).abs();
        let down = (i32::from(self.arg16(6)? as i16) - i32::from(self.arg16(2)? as i16)).abs();
        let per = match (across, down) {
            (_, 0) => 2.63,
            (0, _) => 44.46,
            _ => 896.0,
        };
        Ok(4_612.0 + per * f64::from(across.max(down)))
    }

    /// `WinDrawBitmap` of an uncompressed bitmap: 12,242, and a row 265.1
    /// and 51.04 a byte of it (16, 32 and 64 square, drawn at x 8).
    fn bitmap_cost(&self) -> Result<f64, super::Stop> {
        let bitmap = self.arg32(0)?;
        let height = f64::from(self.read16(bitmap + 2)? as i16).max(0.0);
        let row_bytes = f64::from(self.read16(bitmap + 4)?);
        Ok(12_242.0 + height * (265.1 + 51.04 * row_bytes))
    }

    /// `FrmDrawForm`: 72,468 for a form of a title alone, and 93,056 a
    /// button more (two measured). Other objects are charged nothing, not
    /// measured.
    fn form_cost(&self) -> Result<f64, super::Stop> {
        let form = self.arg32(0)?;
        let mut buttons = 0.0;
        for index in 0..self.object_count(form)? {
            if self.object(form, index)?.0 == super::forms::CONTROL {
                buttons += 1.0;
            }
        }
        Ok(72_468.0 + 93_056.0 * buttons)
    }

    /// A rectangle's width and height, none below nothing.
    fn extent(&self, rectangle: u32) -> Result<(f64, f64), super::Stop> {
        let width = f64::from(self.read16(rectangle + 4)? as i16).max(0.0);
        let height = f64::from(self.read16(rectangle + 6)? as i16).max(0.0);
        Ok((width, height))
    }

    /// A string's characters, as a cost counts them.
    fn string_length(&self, at: u32) -> Result<f64, super::Stop> {
        let length = u32::try_from(self.string(at)?.len()).unwrap_or(u32::MAX);
        Ok(f64::from(length))
    }
}
