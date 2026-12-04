//! The Feature Manager, as `features` recorded it: a table in the ROM, a
//! table in RAM that programs add to, and a feature found in either.

// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use super::{Answer, Engine, fault};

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
        let Some(value) = fixed
            .map(|(_, _, value)| *value)
            .or(made.map(|(_, _, value)| *value))
        else {
            return self.answer_err(ERR_NO_SUCH_FEATURE);
        };
        self.write32(out, value)?;
        self.answer_err(0)
    }

    /// `Err FtrSet(UInt32 creator, UInt16 featureNum, UInt32 newValue)`:
    /// made, or changed where it is.
    pub(super) fn ftr_set(&mut self) -> Answer {
        let (creator, number, value) = (self.arg32(0)?, self.arg16(4)?, self.arg32(6)?);
        if ROM.iter().any(|(c, n, _)| (*c, *n) == (creator, number)) {
            return fault("FtrSet of a feature the ROM has: not measured");
        }
        match self
            .features
            .iter_mut()
            .find(|(c, n, _)| (*c, *n) == (creator, number))
        {
            Some(feature) => feature.2 = value,
            None => self.features.push((creator, number, value)),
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
                self.answer_err(0)
            }
            None => self.answer_err(ERR_NO_SUCH_FEATURE),
        }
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
