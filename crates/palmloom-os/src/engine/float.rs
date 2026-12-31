//! The floating-point managers, as `float` recorded them: `FlpDispatch`
//! (`A305`), text and decimal parts, and `FlpEmDispatch` (`A306`), IEEE
//! arithmetic. Each picks its routine by the selector in D2.
//!
//! A routine that answers a double writes it through a pointer, its first
//! argument, as prc-tools' `libnfm` calls them.
//!
//! The arithmetic is IEEE's, with the reference's own answers where IEEE
//! leaves them open: an invalid operation's NaN is all ones, a NaN operand
//! comes back quieted with its sign and payload
//! [measured: case:float#d/add a NaN with a payload, 1]. What was not
//! measured, and is IEEE's here: the underflow flag, and the flags of a
//! comparison that is not `cmp` or `cmpe`.

// Whether a conversion lost anything is a strict comparison of floats.
#![allow(clippy::float_cmp)]
// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use std::cmp::Ordering;

use super::{Answer, Engine, Stop, fault};

/// `flpErrOutOfRange` [measured: case:float#ftoa/largest].
const ERR_OUT_OF_RANGE: u32 = 0x0681;
/// `FlpVersion` [measured: case:float#version].
const VERSION: u32 = 0x0200_8000;

/// The flags of the software FPSCR.
const INVALID: u32 = 0x8000;
const OVERFLOW: u32 = 0x4000;
const UNDERFLOW: u32 = 0x2000;
const DIVIDE_BY_ZERO: u32 = 0x1000;
const INEXACT: u32 = 0x0800;
/// Its rounding mode, `flpModeMask`.
const MODE: u32 = 0x30;
/// The FPSCR as a program first finds it: every flag raised, by what ran
/// before it [measured: case:float#round/fpscr at launch].
pub(super) const AT_LAUNCH: u32 = 0xF800;

/// The decimal exponents `FlpBase10Info` and `FlpFToA` answer for
/// [measured: case:float#bound].
const LOWEST: i32 = -91;
const HIGHEST: i32 = 98;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Op {
    Add,
    Sub,
    Mul,
    Div,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Rounding {
    Nearest,
    TowardZero,
    Downward,
    Upward,
}

/// The rounding mode the FPSCR holds [read out: Palm III ROM 3.0 +$532A4;
/// measured: case:fltzoo].
fn rounding(fpscr: u32) -> Rounding {
    match (fpscr & MODE) >> 4 {
        0 => Rounding::Nearest,
        1 => Rounding::TowardZero,
        2 => Rounding::Downward,
        _ => Rounding::Upward,
    }
}

/// One of the two IEEE formats: the bits of its significand, the leading
/// one with them, and its exponent's bias.
#[derive(Debug, Clone, Copy)]
struct Format {
    precision: u32,
    bias: i32,
}

const SINGLE: Format = Format { precision: 24, bias: 127 };
const DOUBLE: Format = Format { precision: 53, bias: 1023 };

/// A number that is neither nought, infinite nor NaN: its sign, its
/// significand shifted up to the format's precision, and the power of two
/// of that one's last bit.
#[derive(Debug, Clone, Copy)]
struct Number {
    negative: bool,
    significand: u128,
    power: i32,
}

impl Format {
    /// Where the exponent is.
    fn exponent_at(self) -> u32 {
        self.precision - 1
    }

    fn sign(self) -> u64 {
        (2 * self.bias as u64 + 2) << self.exponent_at()
    }

    fn infinity(self) -> u64 {
        (2 * self.bias as u64 + 1) << self.exponent_at()
    }

    /// The quiet bit, the top of the fraction.
    fn quiet(self) -> u64 {
        1 << (self.precision - 2)
    }

    fn size(self, x: u64) -> u64 {
        x & (self.sign() - 1)
    }

    fn nan(self, x: u64) -> bool {
        self.size(x) > self.infinity()
    }

    fn signalling(self, x: u64) -> bool {
        self.nan(x) && x & self.quiet() == 0
    }

    fn number(self, x: u64) -> Number {
        let fraction = x & ((1 << self.exponent_at()) - 1);
        let exponent = (self.size(x) >> self.exponent_at()) as i32;
        let whole = if exponent == 0 { fraction } else { fraction | 1 << self.exponent_at() };
        let up = whole.leading_zeros() as i32 - (64 - self.precision as i32);
        Number {
            negative: x & self.sign() != 0,
            significand: u128::from(whole << up),
            power: exponent.max(1) - self.bias - self.exponent_at() as i32 - up,
        }
    }

    /// A number brought to the format in the FPSCR's rounding mode, its
    /// flags raised: `more` where it is a little larger than given.
    /// Underflow is raised where it was below the smallest normal number
    /// before it was rounded, and lost something [read out: Palm III ROM
    /// 3.0 +$52B44, +$53292].
    fn pack(self, fpscr: &mut u32, number: Number, more: bool) -> u64 {
        let Number { negative, significand, power } = number;
        let precision = self.precision as i32;
        let top = power + 127 - significand.leading_zeros() as i32;
        let tiny = top < 1 - self.bias;
        // The power of two of its last bit kept.
        let mut last = (top + 1 - precision).max(2 - self.bias - precision);
        let (mut kept, rest, half) = match last - power {
            down @ 1..=127 => (significand >> down, significand & ((1 << down) - 1), 1 << (down - 1)),
            128.. => (0, 1, 2),
            up => (significand << -up, 0, 1),
        };
        if rest != 0 || more {
            *fpscr |= INEXACT | if tiny { UNDERFLOW } else { 0 };
            let up = match rounding(*fpscr) {
                Rounding::Nearest => rest > half || rest == half && (more || kept & 1 != 0),
                Rounding::TowardZero => false,
                Rounding::Downward => negative,
                Rounding::Upward => !negative,
            };
            kept += u128::from(up);
            if kept >> precision != 0 {
                kept >>= 1;
                last += 1;
            }
        }
        let sign = if negative { self.sign() } else { 0 };
        let normal = kept >> self.exponent_at() != 0;
        let exponent = if normal { last + precision - 1 + self.bias } else { 0 };
        if exponent > 2 * self.bias {
            *fpscr |= OVERFLOW | INEXACT;
            let infinite = match rounding(*fpscr) {
                Rounding::Nearest => true,
                Rounding::TowardZero => false,
                Rounding::Downward => negative,
                Rounding::Upward => !negative,
            };
            return sign | (self.infinity() - u64::from(!infinite));
        }
        let fraction = kept as u64 & ((1 << self.exponent_at()) - 1);
        sign | (exponent as u64) << self.exponent_at() | fraction
    }

    /// One of the four operations, on the bits of two, as the ROM does it,
    /// and the flags it raises. Of two NaNs the answer is the first, but
    /// where only the second is signalling that one, quieted [read out:
    /// Palm III ROM 3.0 +$53436]. An invalid operation's NaN is every bit
    /// but the sign [measured: case:float#d/add inf, -inf, case:float#f/div
    /// 0, 0].
    fn arith(self, fpscr: &mut u32, op: Op, a: u64, b: u64) -> u64 {
        if self.nan(a) || self.nan(b) {
            let (first, second) = (self.signalling(a), self.signalling(b));
            if first || second {
                *fpscr |= INVALID;
            }
            let second = !self.nan(a) || second && !first;
            return if second { b } else { a } | self.quiet();
        }
        let b = if op == Op::Sub { b ^ self.sign() } else { b };
        let sign = (a ^ b) & self.sign();
        let (nought_a, nought_b) = (self.size(a) == 0, self.size(b) == 0);
        let infinite = |x: u64| self.size(x) == self.infinity();
        let invalid = self.sign() - 1;
        match op {
            Op::Add | Op::Sub => {
                if infinite(a) && infinite(b) && sign != 0 {
                    *fpscr |= INVALID;
                    return invalid;
                }
                if nought_a && nought_b && sign != 0 {
                    return self.cancelled(*fpscr);
                }
                if infinite(a) || nought_b {
                    return a;
                }
                if infinite(b) || nought_a {
                    return b;
                }
                self.sum(fpscr, self.number(a), self.number(b))
            }
            Op::Mul => {
                if infinite(a) && nought_b || nought_a && infinite(b) {
                    *fpscr |= INVALID;
                    return invalid;
                }
                if infinite(a) || infinite(b) {
                    return sign | self.infinity();
                }
                if nought_a || nought_b {
                    return sign;
                }
                let (a, b) = (self.number(a), self.number(b));
                let product = Number {
                    negative: sign != 0,
                    significand: a.significand * b.significand,
                    power: a.power + b.power,
                };
                self.pack(fpscr, product, false)
            }
            Op::Div => {
                if infinite(a) && infinite(b) || nought_a && nought_b {
                    *fpscr |= INVALID;
                    return invalid;
                }
                if infinite(a) {
                    return sign | self.infinity();
                }
                if nought_a || infinite(b) {
                    return sign;
                }
                if nought_b {
                    *fpscr |= DIVIDE_BY_ZERO;
                    return sign | self.infinity();
                }
                let (a, b) = (self.number(a), self.number(b));
                let up = a.significand << 64;
                let quotient = Number {
                    negative: sign != 0,
                    significand: up / b.significand,
                    power: a.power - b.power - 64,
                };
                self.pack(fpscr, quotient, up % b.significand != 0)
            }
        }
    }

    /// Nought where a sum leaves nothing: below it rounding downward [read
    /// out: Palm III ROM 3.0 +$52F4A].
    fn cancelled(self, fpscr: u32) -> u64 {
        if rounding(fpscr) == Rounding::Downward { self.sign() } else { 0 }
    }

    fn sum(self, fpscr: &mut u32, a: Number, b: Number) -> u64 {
        let (large, small) = if a.power >= b.power { (a, b) } else { (b, a) };
        // Room below the larger for the smaller to be shifted into.
        let (kept, shifted) = (large.significand << 70, small.significand << 70);
        let down = (large.power - small.power) as u32;
        let near = shifted.checked_shr(down).unwrap_or(0);
        let lost = near.checked_shl(down).unwrap_or(0) != shifted;
        let power = large.power - 70;
        if a.negative == b.negative {
            let sum = Number { negative: a.negative, significand: kept + near, power };
            return self.pack(fpscr, sum, lost);
        }
        // What is lost is taken from it too, all but a little.
        let near = near + u128::from(lost);
        if kept == near {
            return self.cancelled(*fpscr);
        }
        let negative = if kept > near { large.negative } else { small.negative };
        let left = Number { negative, significand: kept.abs_diff(near), power };
        self.pack(fpscr, left, lost)
    }

    /// An integer, in the format.
    fn whole(self, fpscr: &mut u32, value: i64) -> u64 {
        if value == 0 {
            return 0;
        }
        let number = Number {
            negative: value < 0,
            significand: u128::from(value.unsigned_abs()),
            power: 0,
        };
        self.pack(fpscr, number, false)
    }
}

/// A comparison: `flpEqual` 0, `flpLess` 1, `flpGreater` 2,
/// `flpUnordered` 3 [measured: case:float#compare].
fn order<F: Copy + PartialOrd>(a: F, b: F) -> u32 {
    match a.partial_cmp(&b) {
        Some(Ordering::Equal) => 0,
        Some(Ordering::Less) => 1,
        Some(Ordering::Greater) => 2,
        None => 3,
    }
}

/// A double, to an integer between two: toward nought, whatever the mode;
/// past them, the nearer, and invalid; inexact where a fraction is lost
/// [measured: case:float#convert, case:float#raised/dtoi 2.5]. One below
/// nought is nought to an integer without a sign, and no flag raised [read
/// out: Palm III ROM 3.0 +$526EE; measured: `case:fltzoo#_d_dtou`].
fn to_integer(fpscr: &mut u32, x: f64, lowest: f64, highest: f64, nan: u32) -> u32 {
    if x.is_nan() {
        *fpscr |= INVALID;
        return nan;
    }
    if lowest == 0.0 && x < 0.0 {
        return 0;
    }
    let whole = x.trunc();
    if whole < lowest || whole > highest {
        *fpscr |= INVALID;
        let clamped = whole.clamp(lowest, highest);
        return if lowest < 0.0 {
            clamped as i32 as u32
        } else {
            clamped as u32
        };
    }
    if whole != x {
        *fpscr |= INEXACT;
    }
    if lowest < 0.0 {
        whole as i32 as u32
    } else {
        whole as u32
    }
}

/// A double to a float; a NaN keeps its sign and the top of its payload
/// [measured: case:float#convert/dtof NaN], and is invalid if signalling
/// [read out: Palm III ROM 3.0 +$52590].
fn narrow(fpscr: &mut u32, x: u64) -> u32 {
    let sign = (x >> 32) as u32 & 0x8000_0000;
    if DOUBLE.nan(x) {
        if DOUBLE.signalling(x) {
            *fpscr |= INVALID;
        }
        return sign | 0x7FC0_0000 | ((x >> 29) as u32 & 0x003F_FFFF);
    }
    if DOUBLE.size(x) == 0 {
        return sign;
    }
    if DOUBLE.size(x) == DOUBLE.infinity() {
        return sign | 0x7F80_0000;
    }
    SINGLE.pack(fpscr, DOUBLE.number(x), false) as u32
}

/// A float to a double; a NaN keeps its payload, quieted
/// [measured: case:float#convert/ftod NaN], and is invalid if signalling
/// [read out: Palm III ROM 3.0 +$525DE].
fn widen(fpscr: &mut u32, x: u32) -> u64 {
    if SINGLE.signalling(x.into()) {
        *fpscr |= INVALID;
    }
    let x = f32::from_bits(x);
    if x.is_nan() {
        let bits = u64::from(x.to_bits());
        return ((bits & 0x8000_0000) << 32) | 0x7FF8_0000_0000_0000 | ((bits & 0x003F_FFFF) << 29);
    }
    f64::from(x).to_bits()
}

/// A power of ten, as the ROM's table has it from -99 to 100, correctly
/// rounded.
fn ten_to(power: i32) -> u64 {
    format!("1e{power}").parse::<f64>().unwrap_or(0.0).to_bits()
}

/// A double's eight significant decimal digits, and the power of ten of
/// the first: divided by each power of ten from a little above it down
/// until something is left, then by one eight below that, to nine digits
/// and the rest cut off; and the ninth rounded by adding five. All of it
/// to nearest, the FPSCR cleared before it and again before the last
/// [read out: Palm III ROM 3.0 +$519A2; measured: case:fltzoo#ftoa]. None
/// past the range answered. It is not asked for nought.
fn decimal(fpscr: &mut u32, x: u64) -> Option<(u32, i32)> {
    *fpscr = 0;
    let x = DOUBLE.size(x);
    let whole = |fpscr: &mut u32, x: u64| to_integer(fpscr, f64::from_bits(x), 0.0, f64::from(u32::MAX), u32::MAX);
    let mut power = (((x >> 52) as i32 - 1023) / 3 + 11).min(99);
    let mut first = 0;
    while power >= -99 {
        let left = DOUBLE.arith(fpscr, Op::Div, x, ten_to(power));
        first = whole(fpscr, left);
        if first != 0 {
            break;
        }
        power -= 1;
    }
    if first > 10 || !(LOWEST..=HIGHEST).contains(&power) {
        return None;
    }
    let nine = DOUBLE.arith(fpscr, Op::Div, x, ten_to(power - 8));
    *fpscr = 0;
    let mut digits = whole(fpscr, nine);
    if digits >= 999_999_995 {
        digits /= 10;
        power += 1;
    }
    Some(((digits + 5) / 10, power))
}

/// Text to a double, as `FlpAToF` reads it [measured: case:float#atof]: a
/// `-`; digits, in thirty-two bits that wrap; a point, each of which
/// starts the count of the fraction's digits again; a small `e`, a `-`,
/// and at most two digits. Anything else ends it, a `+` or a space first
/// among them. The digits are then multiplied by ten to the power, in the
/// FPSCR's rounding mode and raising its flags [read out: Palm III ROM 3.0
/// +$5197A; measured: case:fltzoo#FlpAToF].
fn parse(fpscr: &mut u32, text: &[u8]) -> u64 {
    let mut at = 0;
    let negative = text.first() == Some(&b'-');
    if negative {
        at += 1;
    }
    let (mut digits, mut fraction, mut in_fraction) = (0u32, 0i32, false);
    while let Some(&c) = text.get(at) {
        match c {
            b'0'..=b'9' => {
                digits = digits.wrapping_mul(10).wrapping_add(u32::from(c - b'0'));
                fraction += i32::from(in_fraction);
            }
            b'.' => {
                in_fraction = true;
                fraction = 0;
            }
            _ => break,
        }
        at += 1;
    }
    let mut power = 0i32;
    if text.get(at) == Some(&b'e') {
        at += 1;
        let below = text.get(at) == Some(&b'-');
        if below {
            at += 1;
        }
        for &c in text[at.min(text.len())..]
            .iter()
            .take(2)
            .take_while(|c| c.is_ascii_digit())
        {
            power = power * 10 + i32::from(c - b'0');
        }
        if below {
            power = -power;
        }
    }
    let sign = if negative { DOUBLE.sign() } else { 0 };
    let value = f64::from(digits).to_bits() | sign;
    DOUBLE.arith(fpscr, Op::Mul, value, ten_to(power - fraction))
}

/// A double's power of two.
fn exponent(x: f64) -> i32 {
    ((x.to_bits() >> 52) & 0x7FF) as i32 - 1023
}

impl Engine {
    fn arg64(&self, offset: u32) -> Result<f64, Stop> {
        let (high, low) = (self.arg32(offset)?, self.arg32(offset + 4)?);
        Ok(f64::from_bits(u64::from(high) << 32 | u64::from(low)))
    }

    /// Writes a double's bits through the pointer that is the first
    /// argument, left in A0, through which `CodeWarrior`'s code reads them
    /// [measured: case:floatpointer].
    fn answer64(&mut self, bits: u64) -> Answer {
        let to = self.arg32(0)?;
        self.cpu.registers.a[0] = to;
        self.write32(to, (bits >> 32) as u32)?;
        self.write32(to + 4, bits as u32)
    }

    fn answer32(&mut self, value: u32) -> Answer {
        self.cpu.registers.d[0] = value;
        Ok(())
    }

    /// `FlpDispatch`, `A305`.
    pub(super) fn flp_dispatch(&mut self) -> Answer {
        match self.cpu.registers.d[2] & 0xFF {
            0 => self.flp_base10_info(),
            1 => self.flp_f_to_a(),
            2 => {
                let text = self.string(self.arg32(4)?)?;
                let bits = parse(&mut self.fpscr, &text);
                self.answer64(bits)
            }
            3 => self.flp_corrected(false),
            4 => self.flp_corrected(true),
            5 => self.answer32(VERSION),
            selector => fault(format!("FlpDispatch selector {selector}: none such")),
        }
    }

    /// `Err FlpBase10Info(FlpDouble a, UInt32 *mantissaP, Int16
    /// *exponentP, Int16 *signP)`: the eight digits, the power of ten of
    /// the last, and the sign; nothing written past the range. Nought and
    /// an exponent of 1 for nought, either sign [measured:
    /// case:float#base10/0, case:float#base10/-0].
    fn flp_base10_info(&mut self) -> Answer {
        let x = self.arg64(0)?;
        let (mantissa, power) = if x == 0.0 {
            (0, 1 + 7)
        } else if let Some(found) = decimal(&mut self.fpscr, x.to_bits()) {
            found
        } else {
            return self.answer32(ERR_OUT_OF_RANGE);
        };
        self.write32(self.arg32(8)?, mantissa)?;
        self.write16(self.arg32(12)?, (power - 7) as u16)?;
        self.write16(self.arg32(16)?, u16::from(x != 0.0 && x.is_sign_negative()))?;
        self.answer32(0)
    }

    /// `Err FlpFToA(FlpDouble a, Char *s)`: `d.ddddddde` and the power in
    /// two digits, `-` before a negative one; nought is `0`
    /// [measured: case:float#ftoa].
    fn flp_f_to_a(&mut self) -> Answer {
        let x = self.arg64(0)?;
        let text = if x == 0.0 {
            "0".to_string()
        } else {
            let Some((mantissa, power)) = decimal(&mut self.fpscr, x.to_bits()) else {
                return self.answer32(ERR_OUT_OF_RANGE);
            };
            let digits = mantissa.to_string();
            let minus = if x < 0.0 { "-" } else { "" };
            let below = if power < 0 { "-" } else { "" };
            format!(
                "{minus}{}.{}e{below}{:02}",
                &digits[..1],
                &digits[1..],
                power.abs()
            )
        };
        let to = self.arg32(8)?;
        self.write(to, text.as_bytes())?;
        self.write(to + text.len() as u32, &[0])?;
        self.answer32(0)
    }

    /// `FlpCorrectedAdd` and `FlpCorrectedSub`: the answer, or nought where
    /// it is more than `howAccurate` powers of two below the smaller
    /// operand, nought's power being 0; a `howAccurate` of 0 is 48 [read
    /// out: Palm III ROM 3.0 +$51AF2 and +$51BD6; measured:
    /// case:float#corrected, case:oddargs2#corrected].
    fn flp_corrected(&mut self, subtract: bool) -> Answer {
        let (a, b, accurate) = (
            self.arg64(4)?,
            self.arg64(12)?,
            i32::from(self.arg16(20)? as i16),
        );
        let op = if subtract { Op::Sub } else { Op::Add };
        let r = f64::from_bits(DOUBLE.arith(&mut self.fpscr, op, a.to_bits(), b.to_bits()));
        let accurate = if accurate == 0 { 48 } else { accurate };
        let power = |x: f64| if x == 0.0 { 0 } else { exponent(x) };
        let r = if r != 0.0 && power(a).min(power(b)) - exponent(r) > accurate {
            0.0
        } else {
            r
        };
        self.answer64(r.to_bits())
    }

    /// `FlpEmDispatch`, `A306`.
    pub(super) fn flp_em_dispatch(&mut self) -> Answer {
        let selector = self.cpu.registers.d[2] & 0xFF;
        let mut fpscr = self.fpscr;
        let answered = self.flp_em(selector, &mut fpscr);
        self.fpscr = fpscr;
        answered
    }

    #[allow(clippy::too_many_lines)]
    fn flp_em(&mut self, selector: u32, fpscr: &mut u32) -> Answer {
        let float = |engine: &Self, offset| engine.arg32(offset).map(f32::from_bits);
        let compare_d = |engine: &Self| Ok::<_, Stop>((engine.arg64(0)?, engine.arg64(8)?));
        let compare_f = |engine: &Self| Ok::<_, Stop>((float(engine, 0)?, float(engine, 4)?));
        // Any comparison of a signalling NaN is invalid [read out: Palm III
        // ROM 3.0 +$5292C, +$529EE].
        let signalling = match selector {
            25..=34 => SINGLE.signalling(self.arg32(0)?.into()) || SINGLE.signalling(self.arg32(4)?.into()),
            35..=44 => DOUBLE.signalling(self.arg64(0)?.to_bits()) || DOUBLE.signalling(self.arg64(8)?.to_bits()),
            _ => false,
        };
        if signalling {
            *fpscr |= INVALID;
        }
        match selector {
            // _fp_round: the mode in two bits, answered where the FPSCR
            // keeps it. It clears the FPSCR's last two bits, not the
            // mode's, so that the mode is added to the one there: upward
            // once set, no other is until the FPSCR is [read out: Palm III
            // ROM 3.0 +$523CC; measured: case:float#round].
            0 => {
                let mode = (self.arg32(0)? & 3) << 4;
                *fpscr = *fpscr & !3 | mode;
                self.answer32(mode)
            }
            1 => self.answer32(*fpscr),
            2 => {
                *fpscr = self.arg32(0)?;
                Ok(())
            }
            3 | 4 => {
                let value = self.arg32(0)?;
                let value = if selector == 3 { i64::from(value) } else { i64::from(value as i32) };
                self.answer32(SINGLE.whole(fpscr, value) as u32)
            }
            7 => self.answer64(f64::from(self.arg32(4)?).to_bits()),
            8 => self.answer64(f64::from(self.arg32(4)? as i32).to_bits()),
            11 => {
                let bits = widen(fpscr, self.arg32(4)?);
                self.answer64(bits)
            }
            12 => {
                let x = self.arg64(0)?.to_bits();
                self.answer32(narrow(fpscr, x))
            }
            17 => {
                let x = f64::from(float(self, 0)?);
                self.answer32(to_integer(fpscr, x, 0.0, f64::from(u32::MAX), u32::MAX))
            }
            18 => {
                let x = f64::from(float(self, 0)?);
                self.answer32(to_integer(
                    fpscr,
                    x,
                    f64::from(i32::MIN),
                    f64::from(i32::MAX),
                    0x8000_0000,
                ))
            }
            21 => {
                let x = self.arg64(0)?;
                self.answer32(to_integer(fpscr, x, 0.0, f64::from(u32::MAX), u32::MAX))
            }
            22 => {
                let x = self.arg64(0)?;
                self.answer32(to_integer(
                    fpscr,
                    x,
                    f64::from(i32::MIN),
                    f64::from(i32::MAX),
                    0x8000_0000,
                ))
            }
            25 | 26 => {
                let (a, b) = compare_f(self)?;
                if selector == 26 && (a.is_nan() || b.is_nan()) {
                    *fpscr |= INVALID;
                }
                self.answer32(order(a, b))
            }
            27..=34 => {
                let (a, b) = compare_f(self)?;
                self.answer32(predicate(fpscr, selector - 27, order(a, b)))
            }
            35 | 36 => {
                let (a, b) = compare_d(self)?;
                if selector == 36 && (a.is_nan() || b.is_nan()) {
                    *fpscr |= INVALID;
                }
                self.answer32(order(a, b))
            }
            37..=44 => {
                let (a, b) = compare_d(self)?;
                self.answer32(predicate(fpscr, selector - 37, order(a, b)))
            }
            45 => self.answer32(self.arg32(0)? ^ 0x8000_0000),
            46..=49 => {
                let (a, b) = (self.arg32(0)?, self.arg32(4)?);
                let op = [Op::Add, Op::Mul, Op::Sub, Op::Div][selector as usize - 46];
                self.answer32(SINGLE.arith(fpscr, op, a.into(), b.into()) as u32)
            }
            50 => {
                let x = self.arg64(4)?;
                self.answer64(x.to_bits() ^ (1 << 63))
            }
            51..=54 => {
                let (a, b) = (self.arg64(4)?, self.arg64(12)?);
                let op = [Op::Add, Op::Mul, Op::Sub, Op::Div][selector as usize - 51];
                self.answer64(DOUBLE.arith(fpscr, op, a.to_bits(), b.to_bits()))
            }
            selector => fault(format!("FlpEmDispatch selector {selector}: not measured")),
        }
    }
}

/// `feq`, `fne`, `flt`, `fle`, `fgt`, `fge`, `fun`, `for`, from an order:
/// one where it holds [measured: case:float#compare]. The four that order
/// raise invalid on a NaN [measured: case:oddargs2#raised].
fn predicate(fpscr: &mut u32, which: u32, order: u32) -> u32 {
    let unordered = order == 3;
    if unordered && (2..=5).contains(&which) {
        *fpscr |= INVALID;
    }
    let holds = match which {
        0 => order == 0,
        1 => order != 0,
        2 => order == 1,
        3 => order == 0 || order == 1,
        4 => order == 2,
        5 => order == 0 || order == 2,
        6 => unordered,
        _ => !unordered,
    };
    u32::from(holds)
}
