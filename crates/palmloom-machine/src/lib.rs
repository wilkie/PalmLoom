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

#[cfg(test)]
mod tests {
    use super::*;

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
}
