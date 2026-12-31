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

// Whether a conversion lost anything is a strict comparison of floats; an
// integer to a float rounds, as the reference's does.
#![allow(clippy::float_cmp, clippy::cast_precision_loss)]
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
    Upward,
}

/// The rounding mode the FPSCR holds. `flpDownward` rounds as `flpUpward`
/// does, on every case measured: up for two thirds, to infinity past the
/// largest, to +0 for one less one [measured: case:float#round/downward].
fn rounding(fpscr: u32) -> Rounding {
    match (fpscr & MODE) >> 4 {
        0 => Rounding::Nearest,
        1 => Rounding::TowardZero,
        _ => Rounding::Upward,
    }
}

/// What the two IEEE formats share, for doing arithmetic on either.
trait Ieee:
    Copy
    + PartialOrd
    + std::ops::Add<Output = Self>
    + std::ops::Sub<Output = Self>
    + std::ops::Mul<Output = Self>
    + std::ops::Div<Output = Self>
    + std::ops::Neg<Output = Self>
{
    const ZERO: Self;
    const MAX: Self;
    /// The quiet bit, the top of the fraction.
    const QUIET: u64;
    /// An invalid operation's NaN [measured: case:float#d/add inf, -inf,
    /// case:float#f/div 0, 0].
    const DEFAULT_NAN: u64;
    fn bits(self) -> u64;
    fn of_bits(bits: u64) -> Self;
    fn fma(self, b: Self, c: Self) -> Self;
    fn up(self) -> Self;
    fn down(self) -> Self;
    fn nan(self) -> bool;
    fn finite(self) -> bool;
    fn subnormal_or_zero(self) -> bool;
}

macro_rules! ieee {
    ($t:ty, $quiet:expr, $default:expr) => {
        impl Ieee for $t {
            const ZERO: Self = 0.0;
            const MAX: Self = <$t>::MAX;
            const QUIET: u64 = $quiet;
            const DEFAULT_NAN: u64 = $default;
            fn bits(self) -> u64 {
                u64::from(self.to_bits())
            }
            #[allow(clippy::cast_possible_truncation)]
            fn of_bits(bits: u64) -> Self {
                <$t>::from_bits(bits as _)
            }
            fn fma(self, b: Self, c: Self) -> Self {
                self.mul_add(b, c)
            }
            fn up(self) -> Self {
                self.next_up()
            }
            fn down(self) -> Self {
                self.next_down()
            }
            fn nan(self) -> bool {
                self.is_nan()
            }
            fn finite(self) -> bool {
                self.is_finite()
            }
            fn subnormal_or_zero(self) -> bool {
                !self.is_normal() && self.is_finite()
            }
        }
    };
}

ieee!(f64, 1 << 51, 0x7FFF_FFFF_FFFF_FFFF);
ieee!(f32, 1 << 22, 0x7FFF_FFFF);

fn sign<F: Ieee>(x: F) -> Ordering {
    x.partial_cmp(&F::ZERO).unwrap_or(Ordering::Equal)
}

/// One of the four operations, as the reference does it, and the flags it
/// raises.
fn arith<F: Ieee>(fpscr: &mut u32, op: Op, a: F, b: F) -> F {
    if a.nan() || b.nan() {
        let signalling = |x: F| x.nan() && x.bits() & F::QUIET == 0;
        if signalling(a) || signalling(b) {
            *fpscr |= INVALID;
        }
        let nan = if a.nan() { a } else { b };
        return F::of_bits(nan.bits() | F::QUIET);
    }
    let r = match op {
        Op::Add => a + b,
        Op::Sub => a - b,
        Op::Mul => a * b,
        Op::Div => a / b,
    };
    if r.nan() {
        *fpscr |= INVALID;
        return F::of_bits(F::DEFAULT_NAN);
    }
    if !r.finite() {
        if op == Op::Div && b.partial_cmp(&F::ZERO) == Some(Ordering::Equal) {
            if a.finite() {
                *fpscr |= DIVIDE_BY_ZERO;
            }
            return r;
        }
        if a.finite() && b.finite() {
            *fpscr |= OVERFLOW | INEXACT;
            let negative = sign(r) == Ordering::Less;
            return match (rounding(*fpscr), negative) {
                (Rounding::TowardZero, false) => F::MAX,
                (Rounding::TowardZero | Rounding::Upward, true) => -F::MAX,
                _ => r,
            };
        }
        return r;
    }
    // Which way the exact answer lies from the rounded one.
    let error = match op {
        Op::Add | Op::Sub => {
            let b = if op == Op::Sub { -b } else { b };
            let bb = r - a;
            sign((a - (r - bb)) + (b - bb))
        }
        Op::Mul => sign(a.fma(b, -r)),
        Op::Div => {
            let remainder = -(r.fma(b, -a));
            match sign(b) {
                Ordering::Less => sign(remainder).reverse(),
                _ => sign(remainder),
            }
        }
    };
    if error == Ordering::Equal {
        return r;
    }
    *fpscr |= INEXACT;
    if r.subnormal_or_zero() {
        *fpscr |= UNDERFLOW;
    }
    match (rounding(*fpscr), error, sign(r)) {
        (Rounding::Upward, Ordering::Greater, _)
        | (Rounding::TowardZero, Ordering::Greater, Ordering::Less) => r.up(),
        (Rounding::TowardZero, Ordering::Less, Ordering::Greater) => r.down(),
        _ => r,
    }
}

/// A comparison: `flpEqual` 0, `flpLess` 1, `flpGreater` 2,
/// `flpUnordered` 3 [measured: case:float#compare].
fn order<F: Ieee>(a: F, b: F) -> u32 {
    match a.partial_cmp(&b) {
        Some(Ordering::Equal) => 0,
        Some(Ordering::Less) => 1,
        Some(Ordering::Greater) => 2,
        None => 3,
    }
}

/// A double, to an integer between two: toward nought, whatever the mode;
/// past them, the nearer, and invalid; inexact where a fraction is lost
/// [measured: case:float#convert, case:float#raised/dtoi 2.5].
fn to_integer(fpscr: &mut u32, x: f64, lowest: f64, highest: f64, nan: u32) -> u32 {
    if x.is_nan() {
        *fpscr |= INVALID;
        return nan;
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

/// A double to a float, to nearest; a NaN keeps its sign and the top of
/// its payload [measured: case:float#convert/dtof NaN].
fn narrow(fpscr: &mut u32, x: f64) -> u32 {
    if x.is_nan() {
        let bits = x.to_bits();
        return ((bits >> 32) as u32 & 0x8000_0000)
            | 0x7FC0_0000
            | ((bits >> 29) as u32 & 0x003F_FFFF);
    }
    let narrowed = x as f32;
    if f64::from(narrowed) != x {
        *fpscr |= INEXACT;
        if narrowed.is_infinite() {
            *fpscr |= OVERFLOW;
        }
    }
    narrowed.to_bits()
}

/// A float to a double; a NaN keeps its payload, quieted
/// [measured: case:float#convert/ftod NaN].
fn widen(x: u32) -> u64 {
    let x = f32::from_bits(x);
    if x.is_nan() {
        let bits = u64::from(x.to_bits());
        return ((bits & 0x8000_0000) << 32) | 0x7FF8_0000_0000_0000 | ((bits & 0x003F_FFFF) << 29);
    }
    f64::from(x).to_bits()
}

/// A double's eight significant decimal digits, and the power of ten of
/// the first: nought and its exponent 1 for nought, either sign
/// [measured: case:float#base10/0, case:float#base10/-0]. None past the
/// range answered.
fn decimal(x: f64) -> Option<(u32, i32)> {
    if x == 0.0 {
        return Some((0, 1 + 7));
    }
    if !x.is_finite() {
        return None;
    }
    let text = format!("{:.7e}", x.abs());
    let (digits, power) = text.split_once('e')?;
    let mantissa = digits.replace('.', "").parse().ok()?;
    let power: i32 = power.parse().ok()?;
    (LOWEST..=HIGHEST)
        .contains(&power)
        .then_some((mantissa, power))
}

/// Text to a double, as `FlpAToF` reads it [measured: case:float#atof]: a
/// `-`; digits, in thirty-two bits that wrap; a point, each of which
/// starts the count of the fraction's digits again; a small `e`, a `-`,
/// and at most two digits. Anything else ends it, a `+` or a space first
/// among them. The digits are then multiplied by ten to the power,
/// correctly rounded.
fn parse(text: &[u8]) -> f64 {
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
    let scale: f64 = format!("1e{}", power - fraction).parse().unwrap_or(0.0);
    let value = f64::from(digits) * scale;
    if negative { -value } else { value }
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
                self.answer64(parse(&text).to_bits())
            }
            3 => self.flp_corrected(false),
            4 => self.flp_corrected(true),
            5 => self.answer32(VERSION),
            selector => fault(format!("FlpDispatch selector {selector}: none such")),
        }
    }

    /// `Err FlpBase10Info(FlpDouble a, UInt32 *mantissaP, Int16
    /// *exponentP, Int16 *signP)`: the eight digits, the power of ten of
    /// the last, and the sign; nothing written past the range.
    fn flp_base10_info(&mut self) -> Answer {
        let x = self.arg64(0)?;
        let Some((mantissa, power)) = decimal(x) else {
            return self.answer32(ERR_OUT_OF_RANGE);
        };
        self.write32(self.arg32(8)?, mantissa)?;
        self.write16(self.arg32(12)?, (power - 7) as u16)?;
        self.write16(self.arg32(16)?, u16::from(x < 0.0))?;
        self.answer32(0)
    }

    /// `Err FlpFToA(FlpDouble a, Char *s)`: `d.ddddddde` and the power in
    /// two digits, `-` before a negative one; nought is `0`
    /// [measured: case:float#ftoa].
    fn flp_f_to_a(&mut self) -> Answer {
        let x = self.arg64(0)?;
        let Some((mantissa, power)) = decimal(x) else {
            return self.answer32(ERR_OUT_OF_RANGE);
        };
        let text = if mantissa == 0 {
            "0".to_string()
        } else {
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
        let r = if subtract { a - b } else { a + b };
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
        match selector {
            // _fp_round: the mode in two bits, answered where the FPSCR
            // keeps it [measured: case:float#round].
            0 => {
                *fpscr = (*fpscr & !MODE) | (self.arg32(0)? & 3) << 4;
                self.answer32(*fpscr & MODE)
            }
            1 => self.answer32(*fpscr),
            2 => {
                *fpscr = self.arg32(0)?;
                Ok(())
            }
            3 => self.answer32((self.arg32(0)? as f32).to_bits()),
            4 => self.answer32((self.arg32(0)? as i32 as f32).to_bits()),
            7 => self.answer64(f64::from(self.arg32(4)?).to_bits()),
            8 => self.answer64(f64::from(self.arg32(4)? as i32).to_bits()),
            11 => self.answer64(widen(self.arg32(4)?)),
            12 => {
                let x = self.arg64(0)?;
                self.answer32(narrow(fpscr, x))
            }
            17 => {
                let x = f64::from(float(self, 0)?);
                self.answer32(to_integer(fpscr, x, 0.0, f64::from(u32::MAX), 0))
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
                self.answer32(to_integer(fpscr, x, 0.0, f64::from(u32::MAX), 0))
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
                let (a, b) = compare_f(self)?;
                let op = [Op::Add, Op::Mul, Op::Sub, Op::Div][selector as usize - 46];
                self.answer32(arith(fpscr, op, a, b).to_bits())
            }
            50 => {
                let x = self.arg64(4)?;
                self.answer64(x.to_bits() ^ (1 << 63))
            }
            51..=54 => {
                let (a, b) = (self.arg64(4)?, self.arg64(12)?);
                let op = [Op::Add, Op::Mul, Op::Sub, Op::Div][selector as usize - 51];
                self.answer64(arith(fpscr, op, a, b).to_bits())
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
