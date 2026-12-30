//! The Modem Manager, with no modem on the port: what it sends goes out,
//! no answer ever comes, and each wait for one runs its course.

use super::{Answer, Engine, Stop};

/// `mdmErrUserCan`, `mdmErrCmdError` and `mdmErrNoModem`.
const CANCELLED: u32 = 0x1104;
const COMMAND_ERROR: u32 = 0x1105;
const NO_MODEM: u32 = 0x1106;

/// `MdmInfoType`: the port's library, its speed, how long to wait for an
/// answer in microseconds, the speaker's volume, automatic answering's
/// speed, handshaking, whether the speed follows the connection's, the
/// program's function asked whether to go on and what it is given, the
/// command, the answer and the stage.
const BAUD: u32 = 2;
const ANSWER_WAIT: u32 = 6;
const VOLUME: u32 = 14;
const AUTO_BAUD: u32 = 16;
const HANDSHAKE: u32 = 17;
const FOLLOWS: u32 = 18;
const ASKED: u32 = 20;
const ASKED_WITH: u32 = 24;
const COMMAND: u32 = 28;
const ANSWER: u32 = 109;
const STAGE: u32 = 194;
/// `mdmStageInitializing` and `mdmStageHangingUp`.
const INITIALIZING: u8 = 2;
const HANGING_UP: u8 = 6;

/// The Modem panel's preference, its version and how long it is with it.
const PANEL: (u32, u16) = (u32::from_be_bytes(*b"psys"), 7);
const PANEL_VERSION: [u8; 2] = [0, 2];
const PANEL_LENGTH: usize = 0x6C;

/// Hardware handshaking, on in the serial port's settings.
const RTS_CTS: u32 = 0x30;

/// Microseconds in ticks, as the manager counts them.
fn ticks(microseconds: u32) -> u32 {
    microseconds.wrapping_mul(100) / 1_000_000 + 1
}

impl Engine {
    /// `Err MdmDial(MdmInfoPtr modemP, Char *okDialP, Char *userInitP,
    /// Char *phoneNumP)`: the Modem panel's settings taken where no other
    /// is given or the speed is none, the port set by them and the modem
    /// set up: told so, hung up and told again. None answering,
    /// `mdmErrNoModem`, eleven seconds on; nothing is dialled [read out:
    /// Palm III ROM 3.0 +$2C4A4 to +$2C7D2; measured:
    /// case:corpus/hotsyncphone].
    pub(super) fn mdm_dial(&mut self) -> Answer {
        let (modem, given) = (self.arg32(0)?, self.arg32(8)?);
        self.wait_ticks(11)?;
        let mut set_up = Vec::new();
        if given == 0 || self.read32(modem + BAUD)? == 0 {
            let panel = self.modem_panel()?;
            self.write(modem + BAUD, &panel[2..6])?;
            self.write16(modem + VOLUME, u16::from(panel[6]))?;
            self.write(modem + AUTO_BAUD, &panel[7..8])?;
            let fast = self.read32(modem + BAUD)? > 2_400;
            let handshake = if panel[8] == 0 { fast } else { panel[8] == 2 };
            self.write(modem + HANDSHAKE, &[u8::from(handshake)])?;
            self.write(modem + FOLLOWS, &panel[9..10])?;
            set_up = panel[10..27].iter().copied().take_while(|&byte| byte != 0).collect();
        }
        let [_, flags, timeout] = self.port_settings()?;
        let flags = if self.byte(modem + HANDSHAKE)? != 0 { flags | RTS_CTS } else { flags & !RTS_CTS };
        let baud = self.read32(modem + BAUD)?;
        self.set_port([baud, flags, 270])?;
        self.write(modem + STAGE, &[INITIALIZING])?;
        set_up.extend_from_slice(b"V1Z");
        let error = self.modem_set_up(modem, &set_up)?;
        self.set_port([baud, flags, timeout])?;
        self.cpu.registers.d[0] = error;
        Ok(())
    }

    /// The Modem panel's settings, or those there are before it has any.
    fn modem_panel(&self) -> Result<Vec<u8>, Stop> {
        let kept = self.kept_app_preference(false, PANEL.0, PANEL.1)?;
        Ok(kept.filter(|kept| kept.len() == PANEL_LENGTH && kept[..2] == PANEL_VERSION).unwrap_or_else(|| {
            let mut panel = vec![0; PANEL_LENGTH];
            panel[..2].copy_from_slice(&PANEL_VERSION);
            panel[2..6].copy_from_slice(&19_200_u32.to_be_bytes());
            panel[6] = 1;
            panel
        }))
    }

    /// The modem set up, no answer coming: its error, never none.
    fn modem_set_up(&mut self, modem: u32, set_up: &[u8]) -> Result<u32, Stop> {
        let mut error = self.modem_command(modem, set_up, 2_000_000)?;
        if error == 0 {
            error = self.modem_escape(modem)?;
        }
        if error == 0 {
            error = self.modem_command(modem, b"H0", 300_000)?;
        }
        if error == 0 {
            error = self.modem_command(modem, set_up, 4_000_000)?;
        }
        Ok(if error == 0 { NO_MODEM } else { error })
    }

    /// Whether the program's function has it stop; hanging up it goes on.
    fn modem_stopped(&mut self, modem: u32) -> Result<bool, Stop> {
        let asked = self.read32(modem + ASKED)?;
        if asked == 0 {
            return Ok(false);
        }
        let with = self.read32(modem + ASKED_WITH)?;
        let stop = self.call_now(asked, &with.to_be_bytes())? as u16 != 0;
        Ok(stop && self.byte(modem + STAGE)? != HANGING_UP)
    }

    /// A command sent, in capitals between `ATQ0` and a return, and its
    /// answer waited for [read out: +$2CB32].
    fn modem_command(&mut self, modem: u32, command: &[u8], microseconds: u32) -> Result<u32, Stop> {
        self.write(modem + ANSWER, &[0])?;
        if self.modem_stopped(modem)? {
            return Ok(CANCELLED);
        }
        let command = match command {
            [b'A' | b'a', b'T' | b't', rest @ ..] => rest,
            _ => command,
        };
        let mut line = b"ATQ0".to_vec();
        self.write(modem + COMMAND, b"ATQ0\0")?;
        if line.len() + command.len() + 1 >= 81 {
            return Ok(COMMAND_ERROR);
        }
        line.extend(command.iter().map(u8::to_ascii_uppercase));
        line.push(b'\r');
        for &byte in &line {
            self.transmit(byte);
        }
        line.push(0);
        self.write(modem + COMMAND, &line)?;
        self.wait_ticks(ticks(microseconds))?;
        let answer = self.read32(modem + ANSWER_WAIT)?;
        self.none_received(1, ticks(answer))?;
        Ok(if self.modem_stopped(modem)? { CANCELLED } else { 0 })
    }

    /// The modem brought back to taking commands, a second and a half
    /// quiet before and after [read out: +$2C7EC].
    fn modem_escape(&mut self, modem: u32) -> Result<u32, Stop> {
        if self.modem_stopped(modem)? {
            return Ok(CANCELLED);
        }
        self.wait_ticks(151)?;
        for byte in *b"+++" {
            self.transmit(byte);
        }
        if self.modem_stopped(modem)? {
            return Ok(CANCELLED);
        }
        self.none_received(1, 150)?;
        Ok(0)
    }

    /// `Err MdmHangUp(MdmInfoPtr modemP)`: no error [read out: +$2C672].
    pub(super) fn mdm_hang_up(&mut self) -> Answer {
        let modem = self.arg32(0)?;
        self.write(modem + STAGE, &[HANGING_UP])?;
        let [kept, flags, _] = self.port_settings()?;
        let baud = self.read32(modem + BAUD)?;
        self.set_port([if baud == 0 { kept } else { baud }, flags, 100])?;
        self.transmit(b' ');
        self.modem_escape(modem)?;
        self.modem_command(modem, b"H0", 300_000)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }
}
