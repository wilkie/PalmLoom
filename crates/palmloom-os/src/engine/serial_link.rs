//! The Serial Link Manager, with nothing on the port: its sockets, the
//! packets sent out by the serial port, and none ever received. The ROM's
//! transport library calls it, for `HotSync`.

use super::{Answer, Engine, fatal, fault};

/// `slkErrBadParam`, `slkErrAlreadyOpen`, `slkErrOutOfSockets`,
/// `slkErrSocketNotOpen`, `slkErrNotOpen` and `slkErrTimeOut`.
const BAD_PARAMETER: u32 = 0x040B;
const ALREADY_OPEN: u32 = 0x040C;
const OUT_OF_SOCKETS: u32 = 0x040D;
const SOCKET_NOT_OPEN: u32 = 0x040E;
const NOT_OPEN: u32 = 0x0412;
const TIMED_OUT: u32 = 0x0404;
/// `serErrTimeOut`, which the manager answers as its own.
const SERIAL_TIMED_OUT: u32 = 0x0305;

/// The first socket opened that is not asked for by its number.
const FIRST_DYNAMIC: usize = 4;
/// A packet's header, its two signatures, and the CRC after its body.
const HEADER: u32 = 10;
const SIGNATURE: [u8; 3] = [0xBE, 0xEF, 0xED];

/// The manager's globals: how often it is open, each socket's serial
/// library where it is open, and the last transaction's number; and the
/// kernel's timers made for it.
#[derive(Debug)]
pub(super) struct Link {
    opens: u16,
    sockets: [Option<u16>; 5],
    transaction: u8,
    timers: u32,
}

impl Default for Link {
    /// As the system starts it: open once, by itself, with no socket [read
    /// out: Palm III ROM 3.0 +$5FC94; measured: case:unrun4].
    fn default() -> Self {
        Self { opens: 1, sockets: [None; 5], transaction: 0, timers: 0 }
    }
}

impl Engine {
    /// `Err SlkOpen(void)`: its globals made anew the first time, and
    /// after that counted, with the error `slkErrAlreadyOpen` [read out:
    /// Palm III ROM 3.0 +$1463A].
    pub(super) fn slk_open(&mut self) -> Answer {
        let open = self.link.opens != 0;
        if !open {
            self.link.sockets = [None; 5];
            self.link.transaction = 0;
        }
        self.link.opens += 1;
        self.answer_number(if open { ALREADY_OPEN as i32 } else { 0 })
    }

    /// `Err SlkClose(void)`: counted, and with the last its sockets closed
    /// [read out: +$146BA].
    pub(super) fn slk_close(&mut self) -> Answer {
        let error = if self.link.opens == 0 { NOT_OPEN as i32 } else { 0 };
        self.link.opens = self.link.opens.saturating_sub(1);
        if self.link.opens == 0 {
            self.link.sockets = [None; 5];
        }
        self.answer_number(error)
    }

    /// `Err SlkOpenSocket(UInt16 libRefNum, UInt16 *socketP, Boolean
    /// staticSocket)`: the socket asked for, or the first free from 4
    /// [read out: +$1472C].
    pub(super) fn slk_open_socket(&mut self) -> Answer {
        let (library, at) = (self.arg16(0)?, self.arg32(2)?);
        let asked = self.arg16(6)? >> 8 != 0;
        let socket = if asked { usize::from(self.read16(at)?) } else { FIRST_DYNAMIC };
        self.cpu.registers.d[0] = match self.link.sockets.get(socket) {
            None => BAD_PARAMETER,
            Some(Some(_)) if asked => ALREADY_OPEN,
            Some(Some(_)) => OUT_OF_SOCKETS,
            Some(None) => {
                self.link.sockets[socket] = Some(library);
                self.write16(at, socket as u16)?;
                0
            }
        };
        Ok(())
    }

    /// The serial library of the socket, where it is open.
    fn socket_library(&self, socket: u16) -> Option<u16> {
        self.link.sockets.get(usize::from(socket)).copied().flatten()
    }

    /// `Err SlkCloseSocket(UInt16 socket)` [read out: +$14808].
    pub(super) fn slk_close_socket(&mut self) -> Answer {
        let socket = self.arg16(0)?;
        self.cpu.registers.d[0] = if self.socket_library(socket).is_some() {
            self.link.sockets[usize::from(socket)] = None;
            0
        } else {
            SOCKET_NOT_OPEN
        };
        Ok(())
    }

    /// `Err SlkSocketRefNum(UInt16 socket, UInt16 *refNumP)`: the serial
    /// library it was opened with [read out: +$148A8; measured:
    /// case:unrun4].
    pub(super) fn slk_socket_ref_num(&mut self) -> Answer {
        let (socket, out) = (self.arg16(0)?, self.arg32(2)?);
        self.cpu.registers.d[0] = match self.socket_library(socket) {
            Some(library) => {
                self.write16(out, library)?;
                0
            }
            None => SOCKET_NOT_OPEN,
        };
        Ok(())
    }

    /// `Err SlkSocketSetTimeout(UInt16 socket, Int32 timeout)`: how long
    /// the rest of a packet is waited for; none comes here [read out:
    /// +$148EC; measured: case:unrun4].
    pub(super) fn slk_socket_set_timeout(&mut self) -> Answer {
        let open = self.socket_library(self.arg16(0)?).is_some();
        self.cpu.registers.d[0] = if open { 0 } else { SOCKET_NOT_OPEN };
        Ok(())
    }

    /// `Err SlkSetSocketListener(UInt16 socket, SlkSocketListenPtr
    /// socketP)`: refused of a socket there is not, and of a listener that
    /// lacks its routine, its header, its body or its data; open or not. No
    /// packet comes for it here [read out: +$14982; measured: case:unrun4].
    pub(super) fn slk_set_socket_listener(&mut self) -> Answer {
        let (socket, listener) = (self.arg16(0)?, self.arg32(2)?);
        let mut whole = usize::from(socket) < self.link.sockets.len();
        if whole && listener != 0 {
            for at in (0..16).step_by(4) {
                whole &= self.read32(listener + at)? != 0;
            }
        }
        self.cpu.registers.d[0] = if whole { 0 } else { BAD_PARAMETER };
        Ok(())
    }

    /// `Err SlkFlushSocket(UInt16 socket, Int32 timeout)`: what waits on
    /// its port let go of, as `SerReceiveFlush` does, and no error [read
    /// out: +$14930].
    pub(super) fn slk_flush_socket(&mut self) -> Answer {
        let (socket, timeout) = (self.arg16(0)?, self.arg32(2)?);
        if self.socket_library(socket).is_none() {
            return fault(format!("SlkFlushSocket of {socket}, not open: not measured"));
        }
        self.none_received(1, timeout)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err SlkSendPacket(SlkPktHeaderPtr headerP, SlkWriteDataPtr
    /// writeList)`: the header's signatures, its body's size, a
    /// transaction where it has none and its checksum written; and it, the
    /// body's parts and their CRC sent [read out: +$149F8].
    pub(super) fn slk_send_packet(&mut self) -> Answer {
        let (header, mut list) = (self.arg32(0)?, self.arg32(4)?);
        if self.socket_library(u16::from(self.byte(header + 4)?)).is_none() {
            self.cpu.registers.d[0] = SOCKET_NOT_OPEN;
            return Ok(());
        }
        self.write(header, &SIGNATURE)?;
        let mut body = Vec::new();
        loop {
            let size = self.read16(list)?;
            if size == 0 {
                break;
            }
            let from = self.read32(list + 2)?;
            for at in from..from + u32::from(size) {
                body.push(self.byte(at)?);
            }
            list += 6;
        }
        self.write16(header + 6, body.len() as u16)?;
        if self.byte(header + 8)? == 0 {
            // Never nought.
            self.link.transaction = self.link.transaction.wrapping_add(1).max(1);
            self.write(header + 8, &[self.link.transaction])?;
        }
        let mut packet = Vec::new();
        for at in header..header + HEADER - 1 {
            packet.push(self.byte(at)?);
        }
        let sum = packet.iter().fold(0_u8, |sum, &byte| sum.wrapping_add(byte));
        self.write(header + HEADER - 1, &[sum])?;
        packet.push(sum);
        packet.extend_from_slice(&body);
        let crc = super::system::crc16(0, &packet);
        packet.extend_from_slice(&crc.to_be_bytes());
        for byte in packet {
            self.transmit(byte);
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err SlkReceivePacket(UInt16 socket, Boolean andOtherSockets,
    /// SlkPktHeaderPtr headerP, void *bodyP, UInt16 bodySize, Int32
    /// timeout)`: none coming, the timeout waited out [read out: +$14B86;
    /// measured: case:corpus/hotsynclocal, 2 seconds each].
    pub(super) fn slk_receive_packet(&mut self) -> Answer {
        let (socket, timeout) = (self.arg16(0)?, self.arg32(14)?);
        if usize::from(socket) >= self.link.sockets.len() {
            return fatal("SerialLinkMgr.c", 706, "Invalid Socket ID");
        }
        // The library is looked for first: of a socket not open it is
        // nought, and no socket's [read out: +$14BE2, +$154B2; measured:
        // case:unrun4#3].
        if self.socket_library(socket).is_none() {
            if !self.link.sockets.contains(&Some(0)) {
                return fatal("SerialLinkMgr.c", 1833, "Can't find refNum");
            }
            self.cpu.registers.d[0] = SOCKET_NOT_OPEN;
            return Ok(());
        }
        self.cpu.registers.d[0] = match self.none_received(1, timeout)? {
            SERIAL_TIMED_OUT => TIMED_OUT,
            error => error,
        };
        Ok(())
    }

    /// `Err SysTimerCreate(UInt32 *timerIDP, UInt32 *tagP, void
    /// (*timerProc)(Int32, Int32), UInt32 periodicDelay, UInt32 param)`:
    /// one not set going, its ID written. The ID is the kernel's own.
    pub(super) fn sys_timer_create(&mut self) -> Answer {
        if self.arg32(12)? != 0 {
            return fault("SysTimerCreate of a timer that goes on: not measured");
        }
        self.link.timers += 1;
        self.write32(self.arg32(0)?, self.link.timers)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err SysTimerWrite(UInt32 timerID, UInt32 value)`, to stop it.
    pub(super) fn sys_timer_write(&mut self) -> Answer {
        if self.arg32(4)? != 0 {
            return fault("SysTimerWrite of a timer to go off: not measured");
        }
        self.timer_answered("SysTimerWrite")
    }

    /// `Err SysTimerDelete(UInt32 timerID)`.
    pub(super) fn sys_timer_delete(&mut self) -> Answer {
        self.timer_answered("SysTimerDelete")
    }

    fn timer_answered(&mut self, call: &str) -> Answer {
        let id = self.arg32(0)?;
        if id == 0 || id > self.link.timers {
            return fault(format!("{call} of {id:08X}, no timer: not measured"));
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }
}
