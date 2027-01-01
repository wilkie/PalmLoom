//! What `FlpEmDispatch`'s arithmetic costs in the processor's clocks, which
//! turns on its operands: how far one is shifted to meet the other, how far
//! the answer is shifted up, whether it is rounded. The clocks are fitted to
//! the reference's own routines, run over thousands of operands, and are
//! within some 28 of them for sums, 3 in 100 for the rest mostly; the
//! routines so run are the device's clocks within 25 a call [measured:
//! case:trapcost29].

use super::{Engine, Stop};

/// To the routine and back: the trap's dispatcher, 168 by the routines
/// run alone; 4 more by 43,000 calls traced (case:corpus/spiralstaps)
/// and case:trapcost29.
const DISPATCH: f64 = 172.0;
/// An answer some bits of which are lost; and one rounded up for them.
const INEXACT: f64 = 82.0;
const ROUND: f64 = 50.0;
const ROUND_SINGLE: f64 = 38.0;
/// A negative operand.
const NEGATIVE: f64 = 10.0;

fn when(condition: bool, clocks: f64) -> f64 {
    if condition { clocks } else { 0.0 }
}

/// An operand: its sign, its exponent, and its fraction with the bit above
/// it, at the top of 64.
struct Parts {
    negative: bool,
    exponent: i32,
    fraction: u64,
}

impl Parts {
    /// None of a nought, a number too small to have its top bit, an
    /// infinity or a NaN.
    fn double(bits: u64) -> Option<Self> {
        let exponent = (bits >> 52) as i32 & 0x7FF;
        (1..0x7FF).contains(&exponent).then_some(Self {
            negative: bits >> 63 != 0,
            exponent,
            fraction: (bits | 1 << 52) << 11,
        })
    }

    fn single(bits: u32) -> Option<Self> {
        let exponent = (bits >> 23) as i32 & 0xFF;
        (1..0xFF).contains(&exponent).then_some(Self {
            negative: bits >> 31 != 0,
            exponent,
            fraction: u64::from((bits | 1 << 23) << 8) << 32,
        })
    }
}

/// A sum's, what it turns on: how far apart the operands are, how far up its
/// answer is shifted, whether the two were taken one from the other, whether
/// it carried, and the clocks of its signs, order and rounding.
struct Sum {
    apart: u32,
    up: u32,
    taken: bool,
    carried: bool,
    rest: f64,
}

/// `below`: the bits of the fraction the format has not.
fn sum(a: &Parts, b: &Parts, below: u32, round: f64) -> Sum {
    let apart = a.exponent.abs_diff(b.exponent);
    let swapped = a.exponent < b.exponent;
    let (large, small) = if swapped { (b.fraction, a.fraction) } else { (a.fraction, b.fraction) };
    let shifted = small.checked_shr(apart).unwrap_or(0);
    let mut lost = shifted.checked_shl(apart).unwrap_or(0) != small;
    let taken = a.negative != b.negative;
    let (value, up, carried) = if taken {
        let value = large.abs_diff(shifted).wrapping_sub(u64::from(lost));
        let up = value.leading_zeros();
        (value.checked_shl(up).unwrap_or(0), up, false)
    } else {
        let (value, carried) = large.overflowing_add(shifted);
        if carried {
            lost |= value & 1 != 0;
            (value >> 1 | 1 << 63, 0, true)
        } else {
            (value, 0, false)
        }
    };
    let tail = value << (64 - below);
    let rest = when(swapped, -26.0)
        + when(a.negative, NEGATIVE)
        + when(b.negative, NEGATIVE)
        + when(tail != 0 || lost, INEXACT)
        + when(tail >> 63 != 0, round);
    Sum { apart, up, taken, carried, rest }
}

fn double_sum(a: u64, b: u64) -> f64 {
    let (Some(a), Some(b)) = (Parts::double(a), Parts::double(b)) else {
        return 846.0;
    };
    let sum = sum(&a, &b, 11, ROUND);
    let apart = match sum.apart {
        0 => 23.0,
        1 => 86.0,
        2..=11 => 214.5 + 2.0 * f64::from(sum.apart),
        12..=31 => 339.0,
        32 => 163.0,
        33..=54 => 275.0,
        _ => 128.0,
    };
    let up = match sum.up {
        _ if !sum.taken => when(sum.carried, 34.0),
        0 => 75.0 - 72.5,
        1 if sum.apart > 1 => 75.0 - 41.5,
        up => 75.0 + 28.0 * f64::from(up % 32),
    };
    1_060.0 + apart + up + sum.rest
}

fn single_sum(a: u32, b: u32) -> f64 {
    let (Some(a), Some(b)) = (Parts::single(a), Parts::single(b)) else {
        return 594.0;
    };
    let sum = sum(&a, &b, 40, ROUND_SINGLE);
    let apart = if sum.apart == 0 { -52.0 } else { 5.7 * f64::from(sum.apart) };
    let up = match sum.up {
        _ if !sum.taken => 0.0,
        0 => -5.0,
        up => 14.0 + 25.5 * f64::from(up),
    };
    837.0 + apart + up + sum.rest
}

/// A product's or a quotient's signs and rounding: `rest`, what is past the
/// answer's own bits, its top bit half the last of them.
fn signs_and_rounding(a: &Parts, b: &Parts, rest: u128, round: f64) -> f64 {
    when(a.negative, NEGATIVE)
        + when(b.negative, NEGATIVE)
        + when(rest != 0, INEXACT)
        + when(rest >> 127 != 0, round)
}

fn double_product(a: u64, b: u64) -> f64 {
    let (Some(a), Some(b)) = (Parts::double(a), Parts::double(b)) else {
        return 824.0;
    };
    // Four products of halves, each of four of quarters, less where a
    // quarter is nought.
    let halves = |fraction: u64| [(fraction >> 32) as u32, fraction as u32];
    let quarters = |half: u32| (half >> 16 != 0, half & 0xFFFF != 0);
    let mut clocks = 536.0;
    for x in halves(a.fraction) {
        for y in halves(b.fraction) {
            clocks += match (quarters(x), quarters(y)) {
                _ if x == 0 || y == 0 => 268.0,
                ((true, true), (true, true)) => 605.0,
                ((true, true), _) | (_, (true, true)) => 458.0,
                _ => 386.0,
            };
        }
    }
    let product = u128::from(a.fraction) * u128::from(b.fraction);
    let up = product.leading_zeros();
    clocks + when(up != 0, 14.0) + signs_and_rounding(&a, &b, product << up << 53, ROUND)
}

fn single_product(a: u32, b: u32) -> f64 {
    let (Some(x), Some(y)) = (Parts::single(a), Parts::single(b)) else {
        return 584.0;
    };
    let short = match (a.trailing_zeros() >= 8, b.trailing_zeros() >= 8) {
        (true, true) => 222.0,
        (false, false) => 0.0,
        _ => 150.0,
    };
    let product = u128::from(x.fraction) * u128::from(y.fraction);
    let up = product.leading_zeros();
    1_150.0 - short + when(up != 0, 16.0) + signs_and_rounding(&x, &y, product << up << 24, ROUND_SINGLE)
}

/// What is past a quotient's `bits`: its next bit at the top, and any of the
/// rest.
fn past_quotient(a: &Parts, b: &Parts, bits: u32) -> u128 {
    let (above, below) = (u128::from(a.fraction), u128::from(b.fraction));
    let quotient = (above << 63) / below;
    let left = (above << 63) % below != 0;
    let up = quotient.leading_zeros();
    (quotient << up << bits) | u128::from(left)
}

fn double_quotient(a: u64, b: u64) -> f64 {
    let (Some(x), Some(y)) = (Parts::double(a), Parts::double(b)) else {
        return 824.0;
    };
    3_420.0
        + when(b.trailing_zeros() >= 32, -708.0)
        + when(x.fraction < y.fraction, -21.0)
        + signs_and_rounding(&x, &y, past_quotient(&x, &y, 53), ROUND)
}

fn single_quotient(a: u32, b: u32) -> f64 {
    let (Some(x), Some(y)) = (Parts::single(a), Parts::single(b)) else {
        return 584.0;
    };
    1_400.0
        + when(b.trailing_zeros() >= 8, -28.0)
        + when(x.fraction < y.fraction, -13.0)
        + signs_and_rounding(&x, &y, past_quotient(&x, &y, 24), ROUND_SINGLE)
}

/// An integer's, its top bit shifted up to where a fraction's is.
fn from_integer(value: u32, base: f64) -> f64 {
    if value == 0 { 330.0 } else { base + 18.0 * f64::from(value.leading_zeros()) }
}

impl Engine {
    /// What a call of `FlpEmDispatch` costs; of its flags and rounding mode,
    /// read and set, not measured, and nothing here.
    pub(super) fn flp_em_cost(&self) -> Result<f64, Stop> {
        let selector = self.cpu.registers.d[2] & 0xFF;
        let double = |at: u32| -> Result<u64, Stop> {
            Ok(u64::from(self.arg32(at)?) << 32 | u64::from(self.arg32(at + 4)?))
        };
        let signs = |a: u32, b: u32, both: f64| when((a ^ b) >> 31 != 0, 26.0) + when((a & b) >> 31 != 0, both);
        let clocks = match selector {
            3 | 4 | 7 | 8 => {
                let value = self.arg32(if selector < 7 { 0 } else { 4 })?;
                let negative = selector.is_multiple_of(4) && value >> 31 != 0;
                let value = if negative { value.wrapping_neg() } else { value };
                let lost = selector < 7 && value.checked_shl(value.leading_zeros() + 24).unwrap_or(0) != 0;
                let base = if selector < 7 { 417.0 } else { 560.0 };
                from_integer(value, base) + when(negative, 25.0) + when(lost, 106.0)
            }
            11 => 574.0,
            12 => {
                let tail = self.arg32(4)? << 3;
                610.0 + when(tail != 0, 84.0) + when(tail >> 31 != 0, 38.0)
            }
            17 | 18 => {
                let value = self.arg32(0)? << 1;
                if value >> 24 < 127 { 550.0 } else { 636.0 }
            }
            21 | 22 => {
                let value = f64::from_bits(double(0)?);
                when(selector == 21, 12.0) + 700.0 + when(value.fract() != 0.0, 32.0)
            }
            25..=34 => 362.0 + signs(self.arg32(0)?, self.arg32(4)?, 38.0),
            35..=44 => 398.0 + signs(self.arg32(0)?, self.arg32(8)?, 52.0),
            45 => 204.0,
            46 => single_sum(self.arg32(0)?, self.arg32(4)?),
            47 => single_product(self.arg32(0)?, self.arg32(4)?),
            48 => 34.0 + single_sum(self.arg32(0)?, self.arg32(4)? ^ 1 << 31),
            49 => single_quotient(self.arg32(0)?, self.arg32(4)?),
            50 => 274.0,
            51 => double_sum(double(4)?, double(12)?),
            52 => double_product(double(4)?, double(12)?),
            53 => 26.0 + double_sum(double(4)?, double(12)? ^ 1 << 63),
            54 => double_quotient(double(4)?, double(12)?),
            _ => return Ok(0.0),
        };
        Ok(DISPATCH + clocks)
    }
}
