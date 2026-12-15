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

/// Where the engine's own few words of code are, as the ROM's are on the
/// bus: what the processor is sent to when only the engine can answer.
pub const ENGINE_BASE: u32 = 0xC0_0000;

/// What the processor's bus reaches: RAM, the engine's own words where the
/// ROM would be, the UART's register written and LSSA read. Anything else
/// is the host's to answer, and nothing answers it yet, so the run stops
/// there.
#[derive(Debug, Clone)]
pub struct Machine {
    pub memory: Memory,
    /// The words at `ENGINE_BASE`.
    pub engine: Vec<u16>,
    /// Every byte written to the UART, in order.
    pub sent: Vec<u8>,
    /// Where the screen's bits are, as LSSA says.
    pub screen_start: u32,
}

impl Machine {
    pub fn new(ram: usize, engine: Vec<u16>) -> Self {
        Self {
            memory: Memory::new(ram),
            engine,
            sent: Vec::new(),
            screen_start: 0,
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
            return Ok(());
        }
        self.memory
            .write8(address, value)
            .ok_or(macloom_m68k::Host(address))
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
