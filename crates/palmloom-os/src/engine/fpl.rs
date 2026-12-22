//! The Palm OS 1.0 floating point calls, kept in 3.0 for the programs that
//! call them (`FplInit` to `FplDiv`, `A0DF` to `A0EA`): a `FloatType` is a
//! 32-bit mantissa, normalized with its top bit set, a 16-bit exponent and
//! a byte's sign, +1 or -1, its value the mantissa times two to the
//! exponent; an exponent of 16000 is infinity. A routine that answers one
//! writes it through a pointer, its first argument, as the compilers call
//! routines that return a structure.
//!
//! Each routine is the ROM's, read out of it [read out: Palm III ROM 3.0
//! +$1598A to +$16630], and confirmed by `fpl`'s records of 48 pairs of
//! operands and the edges [measured: case:fpl]. Its rounding is its own:
//! a product of 16-bit partial products, each rounded; operands aligned
//! by truncating; a quotient of halved mantissas; a float made a long
//! rounded only within 16 bits of the point.
//!
//! The byte after the sign is the routine's own local's where it builds
//! its answer there, other from call to call; where it answers an operand
//! as it came, the operand's. Ours leaves the first unwritten.

use super::memory::DYNAMIC;
use super::{Answer, Engine, Stop, fault};

/// `kExpInf`: the exponent of infinity.
const INFINITY: i16 = 16000;
/// The low-memory global the table of powers of ten is kept in.
const TABLE: u32 = 0x168;
/// The table's size: 200 floats, `10^-99` to `10^99` and one unused.
const TABLE_BYTES: u32 = 0x640;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
struct Fpl {
    man: u32,
    exp: i16,
    sign: i8,
    unused: u8,
}

impl Fpl {
    const fn of(man: u32, exp: i16, sign: i8) -> Self {
        Self { man, exp, sign, unused: 0 }
    }

    /// `FNormalize`: shifted until its top bit is set, each shift taken
    /// from the exponent; nought as it is [read out: Palm III ROM 3.0
    /// +$163CE].
    const fn normalized(mut self) -> Self {
        if self.man != 0 {
            while self.man & 0x8000_0000 == 0 {
                self.man <<= 1;
                self.exp = self.exp.wrapping_sub(1);
            }
        }
        self
    }
}

/// What an answer is written as: all eight bytes, an operand as it came,
/// or the first seven, made.
#[derive(Debug, Clone, Copy)]
enum Answered {
    Whole(Fpl),
    Made(Fpl),
}

/// `x * (y >> 16 rounded)`: a 32-bit product's top half, rounded on its
/// bit 15.
const fn rounded_high(x: u32) -> u32 {
    (x >> 16) + ((x >> 15) & 1)
}

/// `FplMul` [read out: Palm III ROM 3.0 +$15F28].
fn mul(a: Fpl, b: Fpl) -> Answered {
    if a.man == 0 {
        return Answered::Whole(a);
    }
    if b.man == 0 {
        return Answered::Whole(b);
    }
    if a.exp >= INFINITY || b.exp >= INFINITY {
        return Answered::Whole(Fpl { sign: a.sign.wrapping_mul(b.sign), ..a });
    }
    let (mut a, mut b) = (a.normalized(), b.normalized());
    loop {
        let (ah, al, bh, bl) = (a.man >> 16, a.man & 0xFFFF, b.man >> 16, b.man & 0xFFFF);
        let low = rounded_high(al * bl);
        let first = low.wrapping_add(ah * bl);
        let middle = first.wrapping_add(al * bh);
        // The middle overflowing, each mantissa is halved, rounded up, and
        // the product begun again.
        if middle < first {
            a.man = a.man.wrapping_add(1) >> 1;
            b.man = b.man.wrapping_add(1) >> 1;
            a.exp = a.exp.wrapping_add(1);
            b.exp = b.exp.wrapping_add(1);
            continue;
        }
        let man = rounded_high(middle).wrapping_add(ah * bh);
        let exp = a.exp.wrapping_add(b.exp).wrapping_add(32);
        let sign = if a.sign == b.sign { 1 } else { -1 };
        return Answered::Made(Fpl::of(man, exp, sign).normalized());
    }
}

/// `Div32`: the mantissas halved, rounded up, divided a bit at a time, the
/// quotient rounded by what remains [read out: Palm III ROM 3.0 +$165F2].
fn div32(a: u32, b: u32) -> u32 {
    let divisor = (b >> 1) + (b & 1);
    let mut rest = (a >> 1) + (a & 1);
    let mut quotient = 0u32;
    for bit in (0..32).rev() {
        if rest >= divisor {
            rest -= divisor;
            quotient |= 1 << bit;
        }
        rest <<= 1;
    }
    if rest >= divisor {
        quotient = quotient.wrapping_add(1);
    }
    quotient
}

/// `FplDiv` [read out: Palm III ROM 3.0 +$15E44]: by nought, infinity of
/// the dividend's sign; of infinity, infinity; by infinity, nought. Of
/// like signs, the dividend's: two negatives' quotient is negative.
fn div(a: Fpl, b: Fpl) -> Answered {
    if a.man == 0 {
        return Answered::Whole(a);
    }
    if b.man == 0 {
        return Answered::Made(Fpl::of(0x8000_0000, INFINITY, a.sign));
    }
    if a.exp >= INFINITY {
        return Answered::Whole(a);
    }
    if b.exp >= INFINITY {
        return Answered::Made(long_to_float(0));
    }
    let (a, b) = (a.normalized(), b.normalized());
    let exp = a.exp.wrapping_sub(b.exp).wrapping_sub(31);
    let sign = if a.sign == b.sign { a.sign } else { -1 };
    Answered::Made(Fpl::of(div32(a.man, b.man), exp, sign).normalized())
}

/// Aligned: the one of the lesser exponent shifted to the other's,
/// truncated; `None` where they are more than 31 apart, and the one of
/// the greater answered.
fn aligned(mut a: Fpl, mut b: Fpl) -> Result<(Fpl, Fpl), bool> {
    let apart = (i32::from(a.exp) - i32::from(b.exp)) as u16;
    if a.exp > b.exp {
        if apart > 31 {
            return Err(true);
        }
        b.man >>= apart;
        b.exp = b.exp.wrapping_add(apart as i16);
    } else if a.exp < b.exp {
        let apart = apart.wrapping_neg();
        if apart > 31 {
            return Err(false);
        }
        a.man >>= apart;
        a.exp = a.exp.wrapping_add(apart as i16);
    }
    Ok((a, b))
}

/// The magnitudes of two aligned floats added into the first: a carry
/// halves it, rounded up, and sets its top bit (`Add33`) [read out: Palm
/// III ROM 3.0 +$165CE].
fn added(mut a: Fpl, b: Fpl) -> Fpl {
    let (sum, carry) = a.man.overflowing_add(b.man);
    a.man = sum;
    if carry {
        a.man = ((a.man >> 1) + (a.man & 1)) | 0x8000_0000;
        a.exp = a.exp.wrapping_add(1);
    }
    a
}

/// The lesser magnitude taken from the greater, into the first, of the
/// sign `sign` where the second's is greater or the same.
fn taken(mut a: Fpl, b: Fpl, sign: i8) -> Fpl {
    if a.man > b.man {
        a.man -= b.man;
    } else {
        a.man = b.man - a.man;
        a.sign = sign;
    }
    a
}

/// `FplAdd` [read out: Palm III ROM 3.0 +$16266].
fn add(a: Fpl, b: Fpl) -> Answered {
    if a.man == 0 {
        return Answered::Whole(b);
    }
    if b.man == 0 || a.exp >= INFINITY {
        return Answered::Whole(a);
    }
    if b.exp >= INFINITY {
        return Answered::Whole(b);
    }
    let (a, b) = match aligned(a, b) {
        Ok(both) => both,
        Err(first) => return Answered::Whole(if first { a } else { b }),
    };
    let sum = if a.sign == b.sign { added(a, b) } else { taken(a, b, b.sign) };
    Answered::Whole(sum.normalized())
}

/// `FplSub` [read out: Palm III ROM 3.0 +$160A6]: the subtrahend's
/// sign turned where it is answered as the difference, but not where it
/// is the greater by more than 31 places: then it is answered as it is.
fn sub(a: Fpl, b: Fpl) -> Answered {
    let turned = Fpl { sign: b.sign.wrapping_neg(), ..b };
    if a.man == 0 {
        return Answered::Whole(turned);
    }
    if b.man == 0 || a.exp >= INFINITY {
        return Answered::Whole(a);
    }
    if b.exp >= INFINITY {
        return Answered::Whole(turned);
    }
    let (a, b) = match aligned(a, b) {
        Ok(both) => both,
        Err(first) => return Answered::Whole(if first { a } else { b }),
    };
    let difference = if a.sign == b.sign { taken(a, b, b.sign.wrapping_neg()) } else { added(a, b) };
    Answered::Whole(difference.normalized())
}

/// `FplLongToFloat` [read out: Palm III ROM 3.0 +$15D94]: nought of the
/// sign +1, `0x80000000` of -1.
const fn long_to_float(x: i32) -> Fpl {
    let sign = if x < 0 { -1 } else { 1 };
    Fpl::of(x.unsigned_abs(), 0, sign).normalized()
}

/// `FConvert`, a float made a long of the sign `by`: past 2^31, the
/// largest long, whatever its sign; under 2^-31, nought. Rounded by the
/// bit below the point where it is within 16 bits of the mantissa's
/// bottom: the mask of that bit made in 16 bits and widened with its
/// sign, so that 16 bits from the point every normalized mantissa rounds
/// up, and further none does [read out: Palm III ROM 3.0 +$1654A].
fn to_long(f: Fpl, by: i8) -> u32 {
    let by = i32::from(by) as u32;
    if f.exp > 0 {
        return 0x7FFF_FFFF;
    }
    if f.exp < -31 {
        return 0;
    }
    if f.exp == 0 {
        return f.man.wrapping_mul(by);
    }
    let shift = f.exp.unsigned_abs();
    let mask = i32::from(1u16.checked_shl(u32::from(shift - 1)).unwrap_or(0) as i16) as u32;
    let round = u32::from(f.man & mask != 0);
    ((f.man >> shift) + round).wrapping_mul(by)
}

impl Engine {
    fn fpl_at(&self, at: u32) -> Result<Fpl, Stop> {
        let man = self.read32(at)?;
        let exp = self.read16(at + 4)? as i16;
        let sign = self.byte(at + 6)? as i8;
        let unused = self.byte(at + 7)?;
        Ok(Fpl { man, exp, sign, unused })
    }

    fn write_fpl(&mut self, at: u32, answered: Answered) -> Answer {
        let (f, bytes) = match answered {
            Answered::Whole(f) => (f, 8),
            Answered::Made(f) => (f, 7),
        };
        let mut all = [0u8; 8];
        all[..4].copy_from_slice(&f.man.to_be_bytes());
        all[4..6].copy_from_slice(&f.exp.to_be_bytes());
        all[6] = f.sign as u8;
        all[7] = f.unused;
        self.write(at, &all[..bytes])
    }

    /// The two-operand routines: the answer's pointer, then two floats.
    fn fpl_operation(&mut self, operation: fn(Fpl, Fpl) -> Answered) -> Answer {
        let sp = self.cpu.registers.sp();
        let to = self.arg32(0)?;
        let a = self.fpl_at(sp + 4)?;
        let b = self.fpl_at(sp + 12)?;
        self.write_fpl(to, operation(a, b))
    }

    pub(super) fn fpl_mul(&mut self) -> Answer {
        self.fpl_operation(mul)
    }

    pub(super) fn fpl_add(&mut self) -> Answer {
        self.fpl_operation(add)
    }

    pub(super) fn fpl_sub(&mut self) -> Answer {
        self.fpl_operation(sub)
    }

    pub(super) fn fpl_div(&mut self) -> Answer {
        self.fpl_operation(div)
    }

    /// `FloatType FplLongToFloat(Long x)`.
    pub(super) fn fpl_long_to_float(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let x = self.arg32(4)? as i32;
        self.write_fpl(to, Answered::Made(long_to_float(x)))
    }

    /// `Long FplFloatToLong(FloatType f)`: of its own sign.
    pub(super) fn fpl_float_to_long(&mut self) -> Answer {
        let f = self.fpl_at(self.cpu.registers.sp())?;
        self.cpu.registers.d[0] = to_long(f, f.sign);
        Ok(())
    }

    /// `ULong FplFloatToULong(FloatType f)`: its magnitude, of the sign +1.
    pub(super) fn fpl_float_to_ulong(&mut self) -> Answer {
        let f = self.fpl_at(self.cpu.registers.sp())?;
        self.cpu.registers.d[0] = to_long(f, 1);
        Ok(())
    }

    /// `Err FplInit(void)`: a chunk of 1600 bytes, again each time it is
    /// called, the first left, kept in low memory at `0x168`; in it the
    /// powers of ten, `10^0` to `10^99` multiplied up from its 100th
    /// float, and `10^0` down to `10^-99` divided, its last float not
    /// written. Nought [read out: Palm III ROM 3.0 +$1598A; measured:
    /// case:fpl#FplInit].
    pub(super) fn fpl_init(&mut self) -> Answer {
        let Some(table) = self.new_chunk(DYNAMIC, TABLE_BYTES, None) else {
            return fault("FplInit with no room for its table: not measured");
        };
        self.write32(TABLE, table)?;
        let ten = long_to_float(10);
        let mut power = long_to_float(1);
        for index in 99..199 {
            self.write_fpl(table + index * 8, Answered::Made(power))?;
            power = made(mul(power, ten));
        }
        let mut power = long_to_float(1);
        for index in (0..100).rev() {
            self.write_fpl(table + index * 8, Answered::Made(power))?;
            power = made(div(power, ten));
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `void FplFree(void)`: the table freed, where there is one, and
    /// forgotten [read out: Palm III ROM 3.0 +$15AE2].
    pub(super) fn fpl_free(&mut self) -> Answer {
        let table = self.read32(TABLE)?;
        if table != 0 {
            self.free(table, "FplFree")?;
        }
        self.write32(TABLE, 0)
    }
}

fn made(answered: Answered) -> Fpl {
    match answered {
        Answered::Whole(f) | Answered::Made(f) => f,
    }
}
