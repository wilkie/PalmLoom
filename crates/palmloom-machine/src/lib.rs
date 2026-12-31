//! The machine a Palm program finds itself in: memory, for now.
//!
//! `PalmLoom` does not emulate a Palm's hardware. It keeps enough of one for a
//! program's own code to run in: the 68000's memory, big-endian; and, to
//! come, the heaps laid out as the real ones are, the low-memory globals, the
//! clock, and the few `DragonBall` registers programs touch
//! (`ARCHITECTURE.md`, "Memory" and "The hardware that is kept").
//!
//! Where RAM, the ROM and the processor's registers sit is not written here
//! yet: it is to be measured on each reference, not assumed.

/// RAM from address nought, big-endian, as a 68000 reads it.
///
/// Reads and writes outside it answer `None`: what the real machine does
/// there (a bus error, the ROM, a register) is the caller's to say.
#[derive(Debug, Clone)]
pub struct Memory {
    ram: Vec<u8>,
}

impl Memory {
    /// A machine's RAM, all noughts.
    pub fn new(size: usize) -> Self {
        Self { ram: vec![0; size] }
    }

    pub fn len(&self) -> usize {
        self.ram.len()
    }

    pub fn is_empty(&self) -> bool {
        self.ram.is_empty()
    }

    /// The bytes at an address, where all of them are RAM.
    pub fn bytes(&self, address: u32, len: usize) -> Option<&[u8]> {
        let start = address as usize;
        self.ram.get(start..start.checked_add(len)?)
    }

    /// Writes bytes at an address, where all of them are RAM.
    pub fn write(&mut self, address: u32, bytes: &[u8]) -> Option<()> {
        let start = address as usize;
        self.ram
            .get_mut(start..start.checked_add(bytes.len())?)?
            .copy_from_slice(bytes);
        Some(())
    }

    pub fn read8(&self, address: u32) -> Option<u8> {
        self.bytes(address, 1).map(|b| b[0])
    }

    pub fn read16(&self, address: u32) -> Option<u16> {
        self.bytes(address, 2)
            .map(|b| u16::from_be_bytes([b[0], b[1]]))
    }

    pub fn read32(&self, address: u32) -> Option<u32> {
        self.bytes(address, 4)
            .map(|b| u32::from_be_bytes([b[0], b[1], b[2], b[3]]))
    }

    pub fn write8(&mut self, address: u32, value: u8) -> Option<()> {
        self.write(address, &[value])
    }

    pub fn write16(&mut self, address: u32, value: u16) -> Option<()> {
        self.write(address, &value.to_be_bytes())
    }

    pub fn write32(&mut self, address: u32, value: u32) -> Option<()> {
        self.write(address, &value.to_be_bytes())
    }
}

/// The address lines a `DragonBall` has: what the core masks an address to
/// before it asks. The ROM's `0x10C00000` is `0xC00000` on the bus, and the
/// registers' `0xFFFFF000` are `0xFFF000`.
pub const ADDRESS_MASK: u32 = 0x00FF_FFFF;

/// The UART's transmit register, UTX: its low byte is the character sent.
/// A probe writes its records here (`oracle/README.md`, "Records through
/// the UART").
pub const UTX_DATA: u32 = 0xFF_F907;

/// The display controller's screen start address register, LSSA: a long,
/// read by programs that find the screen's bits themselves.
pub const LSSA: u32 = 0xFF_FA00;

/// The LCD controller's registers after LSSA, to 0xFFFFFA33: the bytes
/// the reference's are read as, as Palm OS 3.0 leaves them, by their
/// offset from LSSA; a byte not listed is not measured [measured:
/// case:lcdregs, both ROMs: LVPW 10, LXMAX and LYMAX 159, LCWCH 0x0101,
/// LBLKC 127, LPICF 4, LCKCON 216, LLBAR 9, LOTCR 63, LFRCM 185, LGPMR
/// 0x1073, the others 0].
const LCD_BYTES: [(u8, u8); 22] = [
    (0x05, 10), (0x08, 0), (0x09, 159), (0x0A, 0), (0x0B, 159),
    (0x18, 0), (0x19, 0), (0x1A, 0), (0x1B, 0), (0x1C, 1), (0x1D, 1),
    (0x1F, 127), (0x20, 4), (0x21, 0), (0x23, 0), (0x25, 0), (0x27, 216),
    (0x29, 9), (0x2B, 63), (0x2D, 0), (0x31, 185), (0x32, 0x10),
];

/// The LCD controller's registers a program may write, each read back as
/// written: LVPW, LPICF, LPOLCF (its lowest bit inverts the display, not
/// modelled) [measured: case:intregs#polarity], LCKCON (its top bit turns the display off and
/// on), LLBAR, LPOSR and LFRCM, and LGPMR's low byte; its high byte,
/// written, reads 0 after [measured: case:lcdregs].
const LCD_WRITTEN: [u8; 8] = [0x05, 0x20, 0x21, 0x27, 0x29, 0x2D, 0x31, 0x33];

/// The two timers' registers, the MC68328's manual's order: each timer's
/// control, prescaler, compare, capture, counter and status, timer 1's at
/// 0xFFFFF600 and timer 2's at 0xFFFFF60C.
pub const TIMERS: u32 = 0xFF_F600;

/// The timers' registers as a program reads them on the reference, which
/// does not count its timers' counters between their expiries: Palm OS
/// 3.0's tick on timer 1 (its control 3, its compare 249), timer 2 set
/// running (control 0x33, prescaler 2, compare 55,268), and both counters
/// 0 however long the program waits [measured: case:timer2, both ROMs].
const TIMER_WORDS: [u16; 12] = [3, 0, 249, 0, 0, 1, 0x33, 2, 55_268, 0, 0, 0];

/// The PWM's registers, the sound: PWMC, PWMP, PWMW and PWMCNT, words, as
/// the MC68328's manual places them.
pub const PWM: u32 = 0xFF_F500;

/// The UART's control register, USTCNT.
pub const USTCNT: u32 = 0xFF_F900;

/// PWMC, PWMP and PWMW as Palm OS 3.0 leaves them, and PWMCNT, which reads
/// nought, the PWM enabled too [measured: case:pwmregs, both ROMs].
const PWM_WORDS: [u16; 3] = [0x8081, 10_362, 5_181];

/// The PWM's control written with its enable bit is read once with its
/// bit 7 set too [measured: case:pwmregs#PWMC 0x10].
const PWM_ENABLE: u16 = 0x10;
const PWM_IRQ: u16 = 0x80;

/// Where the engine's own few words of code are, as the ROM's are on the
/// bus: what the processor is sent to when only the engine can answer.
pub const ENGINE_BASE: u32 = 0xC0_0000;

/// The interrupt controller's registers, the vector's to the pending's low
/// word: words as Palm OS 3.0 leaves them [measured: case:intregs, both
/// ROMs].
pub const INTERRUPTS: u32 = 0xFF_F300;
const INTERRUPT_WORDS: [u16; 10] = [0x1800, 0, 0xFF6E, 0x80ED, 0x0091, 0x7F52, 0, 0x0080, 0, 0x0080];
/// The interrupts masked, IMR, a long: read back as written [measured:
/// case:intregs]. What is masked comes all the same here.
const MASK: u32 = 4;
/// Timer 2's bit in IMR, in its last byte.
const TIMER_MASKED: u8 = 0x02;
/// The pen's bit in ISR, by its byte's offset.
const PEN_PENDING: u32 = 17;
const PEN_BIT: u8 = 0x10;
/// The low byte of timer 2's status, TSTAT2, by its offset: 1 once the
/// timer has come round, until it is written [read out: Galax's interrupt
/// routine, which writes it nought].
const TIMER_STATUS: u32 = 23;
/// Port D's data, a bit a button, as `KeyCurrentState` has them, by its
/// offset from `PORTS`.
pub const PORT_D: usize = 0x19;

/// The ports' registers, bytes as Palm OS 3.0 leaves them with no button
/// held [measured: case:portregs, both ROMs]. Port D's are the hard
/// buttons', none ever held here, as `KeyCurrentState` answers.
pub const PORTS: u32 = 0xFF_F400;
#[rustfmt::skip]
const PORT_BYTES: [u8; 74] = [
    0, 0, 0, 0xFF, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0x46, 0, 0, 0x46, 0, 0, 0, 0, 0, 0, 0xFF, 0, 0x7F, 0x7F, 0, 0x7F,
    0, 0, 0, 0x80, 0, 0, 0, 0, 0xFF, 0xDD, 0, 0xFF, 0, 0, 0, 0,
    0xF8, 0x50, 0, 0xD8, 0, 0, 0, 0, 0x30, 0x10, 0, 0x30, 0, 0, 0, 0,
    0xC0, 0, 0x3A, 0xC0, 0, 0, 0, 0, 0x50, 0x80,
];
/// Port D's registers but its data: its directions, pullups, polarity, and
/// its buttons' interrupts and their edges, read back as written [measured:
/// case:portwrites]. What they change of the buttons is not modelled, there
/// being none held.
const PORT_D_WRITTEN: [u32; 5] = [0x18, 0x1A, 0x1C, 0x1D, 0x1F];

/// What the processor's bus reaches: RAM, the engine's own words where the
/// ROM would be, the UART's register written, LSSA, the LCD controller's
/// and the PWM's registers, and the timers' read. Anything else
/// is the host's to answer, and nothing answers it yet, so the run stops
/// there.
#[derive(Debug, Clone)]
pub struct Machine {
    pub memory: Memory,
    /// The words at `ENGINE_BASE`.
    pub engine: Vec<u16>,
    /// Every byte written to the UART, in order.
    pub sent: Vec<u8>,
    /// Whether a program has written to the UART itself, as a probe does
    /// its records.
    pub records: bool,
    /// Where the screen's bits are, as LSSA says.
    pub screen_start: u32,
    /// The LCD controller's registers after LSSA, by their offset from it.
    pub lcd: [u8; 0x34],
    /// PWMC as written, and whether its next read has bit 7 set.
    pub pwm_control: (u16, bool),
    /// IMR, as written.
    pub interrupt_mask: [u8; 4],
    /// The ports' registers, as written.
    pub ports: [u8; 74],
    /// Whether timer 2 has come round and its status, TSTAT2, not been
    /// written since.
    pub timer_due: bool,
    /// Whether the pen is down, as ISR tells it.
    pub pen_down: bool,
    /// PWMP and PWMW, as written.
    pub pwm_period: [u16; 2],
}

impl Machine {
    pub fn new(ram: usize, engine: Vec<u16>) -> Self {
        Self {
            memory: Memory::new(ram),
            engine,
            sent: Vec::new(),
            records: false,
            screen_start: 0,
            lcd: {
                let mut lcd = [0; 0x34];
                for (offset, value) in LCD_BYTES {
                    lcd[usize::from(offset)] = value;
                }
                lcd[0x33] = 0x73;
                lcd
            },
            pwm_control: (PWM_WORDS[0], false),
            pwm_period: [PWM_WORDS[1], PWM_WORDS[2]],
            interrupt_mask: [0xFF, 0x6E, 0x80, 0xED],
            ports: PORT_BYTES,
            timer_due: false,
            pen_down: false,
        }
    }
}

impl macloom_m68k::Bus for Machine {
    fn read_byte(&mut self, address: u32) -> Result<u8, macloom_m68k::Host> {
        if let Some(byte) = self.memory.read8(address) {
            return Ok(byte);
        }
        if let Some(offset) = address.checked_sub(LSSA).filter(|&offset| offset < 4) {
            return Ok(self.screen_start.to_be_bytes()[offset as usize]);
        }
        if let Some(offset) = address.checked_sub(LSSA).filter(|&offset| offset < 0x34)
            && (LCD_BYTES.iter().any(|&(at, _)| u32::from(at) == offset) || offset == 0x33)
        {
            return Ok(self.lcd[offset as usize]);
        }
        if let Some(offset) = address.checked_sub(INTERRUPTS).filter(|&offset| offset < 20) {
            if let Some(byte) = offset.checked_sub(MASK).and_then(|at| self.interrupt_mask.get(at as usize)) {
                return Ok(*byte);
            }
            let word = INTERRUPT_WORDS[offset as usize / 2].to_be_bytes();
            let pen = if offset == PEN_PENDING && self.pen_down { PEN_BIT } else { 0 };
            return Ok(word[offset as usize % 2] | pen);
        }
        if let Some(byte) = address.checked_sub(PORTS).and_then(|at| self.ports.get(at as usize)) {
            return Ok(*byte);
        }
        if let Some(offset) = address.checked_sub(TIMERS).filter(|&offset| offset < 24) {
            if offset == TIMER_STATUS {
                return Ok(u8::from(self.timer_due));
            }
            let word = TIMER_WORDS[offset as usize / 2].to_be_bytes();
            return Ok(word[offset as usize % 2]);
        }
        if let Some(offset) = address.checked_sub(PWM).filter(|&offset| offset < 8) {
            return Ok(self.read_pwm(offset));
        }
        // USTCNT reads nought: Palm OS 3.0 leaves the UART so, and the
        // emulator's records go out through it regardless [measured:
        // case:pwmregs#USTCNT].
        if address == USTCNT || address == USTCNT + 1 {
            return Ok(0);
        }
        let word = address.checked_sub(ENGINE_BASE).and_then(|offset| {
            self.engine
                .get(offset as usize / 2)
                .map(|word| (offset, word))
        });
        match word {
            Some((offset, word)) => Ok(word.to_be_bytes()[offset as usize % 2]),
            None => Err(macloom_m68k::Host(address)),
        }
    }

    fn write_byte(&mut self, address: u32, value: u8) -> Result<(), macloom_m68k::Host> {
        if address == UTX_DATA {
            self.sent.push(value);
            self.records = true;
            return Ok(());
        }
        // LSSA, a long written: where the screen is [measured:
        // case:lcdregs#LSSA].
        if let Some(offset) = address.checked_sub(LSSA).filter(|&offset| offset < 4) {
            let mut bytes = self.screen_start.to_be_bytes();
            bytes[offset as usize] = value;
            self.screen_start = u32::from_be_bytes(bytes);
            return Ok(());
        }
        if let Some(offset) = address.checked_sub(LSSA).filter(|&offset| offset < 0x34) {
            if LCD_WRITTEN.contains(&(offset as u8)) {
                self.lcd[offset as usize] = value;
                return Ok(());
            }
            if offset == 0x32 {
                self.lcd[0x32] = 0;
                return Ok(());
            }
        }
        if let Some(byte) = address
            .checked_sub(INTERRUPTS + MASK)
            .and_then(|at| self.interrupt_mask.get_mut(at as usize))
        {
            *byte = value;
            return Ok(());
        }
        if let Some(at) = address.checked_sub(PORTS).filter(|at| PORT_D_WRITTEN.contains(at)) {
            self.ports[at as usize] = value;
            return Ok(());
        }
        if let Some(offset) = address.checked_sub(TIMERS).filter(|&offset| offset == 22 || offset == TIMER_STATUS) {
            if offset == TIMER_STATUS {
                self.timer_due = value & 1 != 0 && self.timer_due;
            }
            return Ok(());
        }
        if let Some(offset) = address.checked_sub(PWM).filter(|&offset| offset < 6) {
            self.write_pwm(offset, value);
            return Ok(());
        }
        // USTCNT written with what it holds, as Think clears its enable
        // bit, which is clear: nothing changes. Anything else, not
        // measured.
        if (address == USTCNT || address == USTCNT + 1) && value == 0 {
            return Ok(());
        }
        self.memory
            .write8(address, value)
            .ok_or(macloom_m68k::Host(address))
    }
}

impl Machine {
    /// Whether timer 2's interrupt is let through by IMR.
    pub fn timer_unmasked(&self) -> bool {
        self.interrupt_mask[3] & TIMER_MASKED == 0
    }

    /// PWMC read: as written, bit 7 set the first time where the PWM is
    /// enabled, and not again on the release ROM; on the debug ROM, slower,
    /// the PWM's period comes round again before the second read, and it
    /// is set again, which is not modelled [measured: case:pwmregs, PWMC
    /// read again].
    fn read_pwm(&mut self, offset: u32) -> u8 {
        let word = match offset / 2 {
            0 => {
                let (control, irq) = self.pwm_control;
                // The read is its low byte's.
                if offset == 1 {
                    self.pwm_control.1 = false;
                }
                if irq { control | PWM_IRQ } else { control }
            }
            1 | 2 => self.pwm_period[offset as usize / 2 - 1],
            _ => 0,
        };
        word.to_be_bytes()[offset as usize % 2]
    }

    /// PWMC, PWMP and PWMW written [measured: case:pwmregs].
    fn write_pwm(&mut self, offset: u32, value: u8) {
        let index = offset as usize % 2;
        if offset < 2 {
            let mut bytes = self.pwm_control.0.to_be_bytes();
            bytes[index] = value;
            let control = u16::from_be_bytes(bytes) & !PWM_IRQ;
            self.pwm_control = (control, control & PWM_ENABLE != 0);
            return;
        }
        let register = &mut self.pwm_period[offset as usize / 2 - 1];
        let mut bytes = register.to_be_bytes();
        bytes[index] = value;
        *register = u16::from_be_bytes(bytes);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use macloom_m68k::Bus;

    #[test]
    fn the_high_byte_comes_first() {
        let mut memory = Memory::new(16);
        memory.write32(4, 0x1234_5678).unwrap();
        assert_eq!(memory.bytes(4, 4).unwrap(), [0x12, 0x34, 0x56, 0x78]);
        assert_eq!(memory.read16(4), Some(0x1234));
        assert_eq!(memory.read16(6), Some(0x5678));
        assert_eq!(memory.read8(7), Some(0x78));
    }

    #[test]
    fn nothing_past_the_end() {
        let mut memory = Memory::new(8);
        assert_eq!(memory.read32(4), Some(0));
        assert_eq!(memory.read32(5), None);
        assert_eq!(memory.read8(8), None);
        assert_eq!(memory.write16(7, 1), None);
        assert_eq!(memory.read8(7), Some(0), "a refused write changes nothing");
        assert_eq!(memory.bytes(u32::MAX, usize::MAX), None);
    }

    #[test]
    fn what_the_bus_reaches() {
        let mut machine = Machine::new(0x1000, vec![0xA000, 0xA001]);
        machine.write_word(0x10, 0x1234).unwrap();
        assert_eq!(machine.read_word(0x10), Ok(0x1234));
        assert_eq!(machine.read_word(ENGINE_BASE + 2), Ok(0xA001));
        assert_eq!(machine.read_byte(ENGINE_BASE + 1), Ok(0x00));

        machine.write_byte(UTX_DATA, b'a').unwrap();
        machine.write_byte(UTX_DATA, b'\n').unwrap();
        assert_eq!(machine.sent, b"a\n");

        // Past RAM, past the engine's words, and the ROM's words written:
        // each is the host's to answer.
        assert_eq!(machine.read_byte(0x1000), Err(macloom_m68k::Host(0x1000)));
        assert!(machine.read_word(ENGINE_BASE + 4).is_err());
        assert!(machine.write_byte(ENGINE_BASE, 0).is_err());
    }
}
