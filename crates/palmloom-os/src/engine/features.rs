//! The Feature Manager, as `features` recorded it: a table in the ROM, a
//! table in RAM that programs add to, and a feature found in either.

// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use super::{Answer, Engine};

/// `ftrErrNoSuchFeature` [measured: case:features#none].
const ERR_NO_SUCH_FEATURE: u32 = 0x0C02;

const PSYS: u32 = u32::from_be_bytes(*b"psys");

/// The ROM's table: the ROM's version, 3.0, and the processor, a 68328
/// [measured: case:features#rom table].
const ROM: [(u32, u16, u32); 2] = [(PSYS, 1, 0x0300_3000), (PSYS, 2, 0x0001_0000)];

/// A feature in RAM: its creator, its number, its value.
pub(super) type Feature = (u32, u16, u32);

/// The RAM table as a program first finds it, in its order: the country,
/// the language, encryption, the display's depth, and the versions of the
/// net library, 2.0, and the infrared library, 3.0
/// [measured: case:features#ram table, case:features#system,
/// case:features#library].
pub(super) fn at_launch() -> Vec<Feature> {
    vec![
        (PSYS, 5, 0x17),
        (PSYS, 6, 0),
        (PSYS, 4, 1),
        (PSYS, 7, 1),
        (u32::from_be_bytes(*b"netl"), 0, 0x0200_3000),
        (u32::from_be_bytes(*b"irda"), 0, 0x0300_3000),
    ]
}

impl Engine {
    fn answer_err(&mut self, err: u32) -> Answer {
        self.cpu.registers.d[0] = err;
        Ok(())
    }

    /// `Err FtrGet(UInt32 creator, UInt16 featureNum, UInt32 *valueP)`:
    /// the value is left as it was where there is no such feature.
    pub(super) fn ftr_get(&mut self) -> Answer {
        let (creator, number, out) = (self.arg32(0)?, self.arg16(4)?, self.arg32(6)?);
        let fixed = ROM.iter().find(|(c, n, _)| (*c, *n) == (creator, number));
        let made = self
            .features
            .iter()
            .find(|(c, n, _)| (*c, *n) == (creator, number));
        let Some(value) = made
            .map(|(_, _, value)| *value)
            .or(fixed.map(|(_, _, value)| *value))
        else {
            return self.answer_err(ERR_NO_SUCH_FEATURE);
        };
        self.write32(out, value)?;
        self.answer_err(0)
    }

    /// `Err FtrSet(UInt32 creator, UInt16 featureNum, UInt32 newValue)`:
    /// made, or changed where it is; one the ROM has, made too, and found
    /// before the ROM's until it is unregistered [measured:
    /// case:smalledges#FtrGet].
    pub(super) fn ftr_set(&mut self) -> Answer {
        let (creator, number, value) = (self.arg32(0)?, self.arg16(4)?, self.arg32(6)?);
        if let Some(feature) = self
            .features
            .iter_mut()
            .find(|(c, n, _)| (*c, *n) == (creator, number))
        {
            feature.2 = value;
        } else {
            // After the last of its creator's, a new creator's after all
            // [read out: Palm III ROM 3.0 +$CD94; measured:
            // case:syscalls2#FtrGetByIndex].
            let last = self.features.iter().rposition(|feature| feature.0 == creator);
            let at = last.map_or(self.features.len(), |last| last + 1);
            self.features.insert(at, (creator, number, value));
            // No room: the chunk unlocked to grow is unlocked again on the
            // way out [read out: +$CDE4, +$CCEC; measured:
            // case:unrun7#full].
            if self.features_sized()? != 0 {
                self.features.remove(at);
                return super::fatal("MemoryMgrNew.c", 4498, "Chunk under-locked");
            }
        }
        self.answer_err(0)
    }

    /// `Err FtrUnregister(UInt32 creator, UInt16 featureNum)`: a feature
    /// of the ROM's is not found [measured: case:features#own/unregister
    /// the ROM's version].
    pub(super) fn ftr_unregister(&mut self) -> Answer {
        let (creator, number) = (self.arg32(0)?, self.arg16(4)?);
        let found = self
            .features
            .iter()
            .position(|(c, n, _)| (*c, *n) == (creator, number));
        match found {
            Some(index) => {
                self.features.remove(index);
                self.resize_features()?;
                self.answer_err(0)
            }
            None => self.answer_err(ERR_NO_SUCH_FEATURE),
        }
    }

    /// The features' chunk, by the last of the system's handles, made the
    /// size they take: two bytes, six for each creator and six for each of
    /// its features [measured: case:heapcalls#FtrSet].
    fn resize_features(&mut self) -> Answer {
        if self.features_sized()? != 0 {
            return super::fault("a feature taken away with no room: not measured");
        }
        Ok(())
    }

    /// The same: the memory manager's error.
    fn features_sized(&mut self) -> Result<u32, super::Stop> {
        let creators: std::collections::BTreeSet<u32> = self.features.iter().map(|feature| feature.0).collect();
        let size = 2 + 6 * (creators.len() + self.features.len()) as u32;
        self.resize_system_features(size)
    }

    /// `Err FtrGetByIndex(UInt16 index, Boolean romTable, UInt32
    /// *creatorP, UInt16 *numP, UInt32 *valueP)`.
    pub(super) fn ftr_get_by_index(&mut self) -> Answer {
        let index = usize::from(self.arg16(0)?);
        let rom = self.byte(self.cpu.registers.sp() + 2)? != 0;
        let found = if rom {
            ROM.get(index).copied()
        } else {
            self.features.get(index).copied()
        };
        let Some((creator, number, value)) = found else {
            return self.answer_err(ERR_NO_SUCH_FEATURE);
        };
        self.write32(self.arg32(4)?, creator)?;
        self.write16(self.arg32(8)?, number)?;
        self.write32(self.arg32(12)?, value)?;
        self.answer_err(0)
    }
}
