//! The Serial Library, with nothing on the port: what is sent goes out by
//! the UART, and nothing is ever received.
//!
//! Its calls are library traps, the reference number their first argument
//! [measured: case:seriallib].

use super::memory::DYNAMIC;
use super::{Answer, Engine, fault};

/// The reference number of the library `"Serial Library"` [measured:
/// case:seriallib#reference].
pub(super) const SERIAL_LIBRARY: u16 = 1;

/// `serErrBadParam`, `serErrBadPort`; `serErrTimeOut`;
/// `serErrAlreadyOpen`; `serErrStillOpen`; `serErrNotOpen`; and the
/// kernel's `sysErrTimeout`.
const BAD_PARAMETER: u32 = 0x0301;
const TIMED_OUT: u32 = 0x0305;
const ALREADY_OPEN: u32 = 0x0307;
const STILL_OPEN: u32 = 0x0308;
const NOT_OPEN: u32 = 0x0309;
const KERNEL_TIMED_OUT: u32 = 0x0506;

/// The library's globals, and the receive buffer it opens with.
const GLOBALS: u32 = 0x44;
const BUFFER: u32 = 0x200;

/// `serSettingsFlagCTSAutoM`; the settings it opens with, and the ticks
/// of its CTS timeout.
const CTS_AUTO: u32 = 0x20;
const OPENED_WITH: u32 = 0xD0;
const CTS_TIMEOUT: u32 = 500;

/// The port, open.
#[derive(Debug, Clone)]
pub(super) struct Port {
    opens: u16,
    /// Its settings: the baud rate, the flags and the CTS timeout.
    settings: [u32; 3],
    /// How much its receive buffer holds.
    room: u32,
    /// The library's globals' chunk, and its own buffer's where it has one.
    globals: u32,
    buffer: Option<u32>,
}

impl Engine {
    /// A Serial Library trap.
    pub(super) fn serial_trap(&mut self, selector: u16) -> Answer {
        let error = match selector {
            0xA801 => self.ser_open()?,
            0xA802 => self.ser_close()?,
            // SerSetReceiveBuffer once closed: the globals written though
            // let go of, and no error [read out: +$541F8; measured:
            // case:corpus/vt100closed].
            0xA811 if self.serial.is_none() => 0,
            _ if self.serial.is_none() => {
                return fault(format!("the Serial Library's trap {selector:04X}, not open: not measured"));
            }
            // SerGetSettings, SerSetSettings.
            0xA805 => {
                let at = self.arg32(2)?;
                for (offset, value) in (0..).step_by(4).zip(self.port()?.settings) {
                    self.write32(at + offset, value)?;
                }
                0
            }
            0xA806 => {
                let at = self.arg32(2)?;
                let settings = [self.read32(at)?, self.read32(at + 4)?, self.read32(at + 8)?];
                self.set_port(settings)?;
                0
            }
            // SerGetStatus: no line error, CTS on and DSR off.
            0xA807 => {
                self.write(self.arg32(2)?, &[1])?;
                self.write(self.arg32(6)?, &[0])?;
                0
            }
            // SerClearErr, SerSendWait, SerSendFlush.
            0xA808 | 0xA80A | 0xA80C => 0,
            // SerSend10(refNum, bufP, size); SerSend(refNum, bufP, count,
            // errP), which answers the count.
            0xA809 | 0xA817 => {
                let (from, count) = (self.arg32(2)?, self.arg32(6)?);
                for at in from..from + count {
                    let byte = self.byte(at)?;
                    self.transmit(byte);
                }
                if selector == 0xA817 {
                    self.write16(self.arg32(10)?, 0)?;
                    count
                } else {
                    0
                }
            }
            // SerSendCheck, SerReceiveCheck: nothing waiting either way.
            0xA80B | 0xA80F => {
                self.write32(self.arg32(2)?, 0)?;
                0
            }
            // SerReceive10(refNum, bufP, bytes, timeout); SerReceive the
            // same and the error's place, answering the bytes received.
            0xA80D => self.none_received(self.arg32(6)?, self.arg32(10)?)?,
            0xA818 => {
                let error = self.none_received(self.arg32(6)?, self.arg32(10)?)?;
                self.write16(self.arg32(14)?, error as u16)?;
                0
            }
            // SerReceiveWait(refNum, bytes, timeout), of more than the
            // buffer holds refused.
            0xA80E if self.arg32(2)? > self.port()?.room => BAD_PARAMETER,
            0xA80E => self.none_received(self.arg32(2)?, self.arg32(6)?)?,
            // SerReceiveFlush(refNum, timeout): a byte waited for, and with
            // no time to wait 51 times over [read out: +$5418A].
            0xA810 => {
                self.none_received(1, self.arg32(2)?)?;
                0
            }
            0xA811 => self.ser_set_receive_buffer()?,
            0xA816 => self.ser_control()?,
            _ => return fault(format!("the Serial Library's trap {selector:04X}: not measured")),
        };
        self.cpu.registers.d[0] = error;
        Ok(())
    }

    /// The port's settings, open: the speed, the flags and the CTS timeout.
    pub(super) fn port_settings(&self) -> Result<[u32; 3], super::Stop> {
        Ok(self.port()?.settings)
    }

    fn port(&self) -> Result<&Port, super::Stop> {
        self.serial.as_ref().map_or_else(|| fault("the serial port, not open"), Ok)
    }

    /// `Err SerOpen(UInt16 refNum, UInt16 port, UInt32 baud)`: of the one
    /// port; open already, counted again and its settings left.
    fn ser_open(&mut self) -> Result<u32, super::Stop> {
        let (port, baud) = (self.arg16(2)?, self.arg32(4)?);
        if port & 0x7FFF != 0 {
            return Ok(BAD_PARAMETER);
        }
        if let Some(open) = &mut self.serial {
            open.opens += 1;
            return Ok(ALREADY_OPEN);
        }
        self.open_port(baud)
    }

    fn open_port(&mut self, baud: u32) -> Result<u32, super::Stop> {
        let (Some(globals), Some(buffer)) =
            (self.new_chunk(DYNAMIC, GLOBALS, None), self.new_chunk(DYNAMIC, BUFFER, None))
        else {
            return fault("SerOpen with no room: not measured");
        };
        // The system's, not the program's [read out: +$537F0, +$53878].
        self.set_owner(globals, 0)?;
        self.set_owner(buffer, 0)?;
        self.serial = Some(Port {
            opens: 1,
            settings: [0; 3],
            room: BUFFER,
            globals,
            buffer: Some(buffer),
        });
        self.set_port([baud, OPENED_WITH, CTS_TIMEOUT])?;
        Ok(0)
    }

    /// `Err SysLaunchConsole(void)`: the debugger's console, a task of its
    /// own with a stack in the dynamic heap, the serial port opened for it;
    /// nothing once it is there. No byte coming, it waits [read out: Palm
    /// III ROM 3.0 +$630C; measured: case:corpus/fpsutpr3console].
    pub(super) fn sys_launch_console(&mut self) -> Answer {
        const CONSOLE_STACK: u32 = 0x146;
        self.cpu.registers.d[0] = 0;
        if self.read32(CONSOLE_STACK)? != 0 {
            return Ok(());
        }
        if self.serial.is_some() {
            return fault("SysLaunchConsole with the serial port open: not measured");
        }
        let Some(stack) = self.new_chunk(DYNAMIC, 0x600, None) else {
            return fault("SysLaunchConsole with no room: not measured");
        };
        self.set_owner(stack, 0)?;
        self.write32(CONSOLE_STACK, stack)?;
        self.open_port(57_600)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err SerClose(UInt16 refNum)`: closed as often as it was opened.
    fn ser_close(&mut self) -> Result<u32, super::Stop> {
        let Some(open) = &mut self.serial else {
            return Ok(NOT_OPEN);
        };
        open.opens -= 1;
        if open.opens > 0 {
            return Ok(STILL_OPEN);
        }
        if let Some(open) = self.serial.take() {
            if let Some(buffer) = open.buffer {
                self.free(buffer, "SerClose")?;
            }
            self.free(open.globals, "SerClose")?;
        }
        Ok(0)
    }

    /// The port set. The transmit register's upper half is written, once to
    /// clear it and again to ignore CTS, each write with a lower half of
    /// nought, as the reference's host sees [read out: +$53C5A; measured:
    /// case:seriallib#SerSetSettings].
    pub(super) fn set_port(&mut self, settings: [u32; 3]) -> Answer {
        let Some(open) = &mut self.serial else {
            return fault("the serial port set, not open");
        };
        open.settings = settings;
        self.transmit_control();
        if settings[1] & CTS_AUTO == 0 {
            self.transmit_control();
        }
        Ok(())
    }

    /// A byte sent: among a probe's records, which leave by the same port;
    /// a program's own goes nowhere, as nothing is on the port.
    pub(super) fn transmit(&mut self, byte: u8) {
        if self.machine.records {
            self.machine.sent.push(byte);
        }
    }

    /// The transmit register's upper half written.
    fn transmit_control(&mut self) {
        self.transmit(0);
    }

    /// Bytes waited for that do not come: none asked for, no wait; the
    /// timeout nought, the kernel's error at once; else, after it, the
    /// library's.
    pub(super) fn none_received(&mut self, bytes: u32, timeout: u32) -> Result<u32, super::Stop> {
        if bytes == 0 {
            return Ok(0);
        }
        match timeout as i32 {
            0 => Ok(KERNEL_TIMED_OUT),
            1.. => {
                self.wait_ticks(timeout)?;
                Ok(TIMED_OUT)
            }
            _ => fault("the serial port waited on for ever, with nothing on it"),
        }
    }

    /// `Err SerSetReceiveBuffer(UInt16 refNum, void *bufP, UInt16
    /// bufSize)`: the program's, the library's own freed; of no size, one
    /// of its own again [read out: +$541EA].
    fn ser_set_receive_buffer(&mut self) -> Result<u32, super::Stop> {
        let size = u32::from(self.arg16(6)?);
        let own = self.port()?.buffer;
        let (room, buffer) = if size != 0 {
            if let Some(own) = own {
                self.free(own, "SerSetReceiveBuffer")?;
            }
            (size, None)
        } else if own.is_some() {
            (BUFFER, own)
        } else {
            let Some(at) = self.new_chunk(DYNAMIC, BUFFER, None) else {
                return fault("SerSetReceiveBuffer with no room: not measured");
            };
            self.set_owner(at, 0)?;
            (BUFFER, Some(at))
        };
        if let Some(open) = &mut self.serial {
            (open.room, open.buffer) = (room, buffer);
        }
        Ok(0)
    }

    /// `Err SerControl(UInt16 refNum, UInt16 op, void *valueP, UInt16
    /// *valueLenP)`: the break signal, the greatest baud rate and that
    /// above which it wants a handshake; loopback, infrared and the
    /// receiver not measured.
    fn ser_control(&mut self) -> Result<u32, super::Stop> {
        let (op, value) = (self.arg16(2)?, self.arg32(4)?);
        match op {
            1 | 2 => self.transmit_control(),
            // The length asked for is two bytes and any other a fatal error
            // [read out: +$547E4].
            3 => {
                if self.read16(self.arg32(8)?)? != 2 {
                    return fault("SerControl of the break's status, not two bytes: not measured");
                }
                // The word read is the reference's: never set.
                self.write16(value, 0)?;
            }
            6 => self.write32(value, 115_200)?,
            7 => self.write32(value, 19_200)?,
            0 | 15.. => return Ok(BAD_PARAMETER),
            _ => return fault(format!("SerControl {op}: not measured")),
        }
        Ok(0)
    }
}
