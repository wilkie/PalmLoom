//! `StrPrintF` and `StrVPrintF`, as `strprintf` and `strprintfodd`
//! recorded them.

use super::{Answer, Engine, Stop, fault};

/// What goes before a number not below nought, and before any of `%u`'s:
/// nothing; `+`; a space.
#[derive(Clone, Copy, Default, PartialEq, Eq)]
enum Sign {
    #[default]
    None,
    Plus,
    Space,
}

/// A conversion's flags and width, as its `%` gives them, and as those
/// before it left them.
#[derive(Default)]
struct Spec {
    /// Spaces after, not before: `-`.
    left: bool,
    /// Zeros before, not spaces: `0`, in this conversion or any before it
    /// [read out: Palm III ROM 3.0 +$D630, +$D6D2; measured:
    /// case:strzoo#StrPrintF].
    zeros: bool,
    /// Kept until a number in decimal is printed [read out: Palm III ROM
    /// 3.0 +$D7AC, +$D812].
    sign: Sign,
    width: usize,
    long: bool,
}

/// A number's digits, as `StrIToA` makes them: one below nought made
/// positive, and digits taken while what is left is above nought, so that
/// the smallest gives `-(` [measured: case:strings#itoa/-2147483648,
/// case:strprintf#%lu].
pub(super) fn decimal(number: i32) -> Vec<u8> {
    let mut rest = number;
    let mut text = Vec::new();
    if rest < 0 {
        text.push(b'-');
        rest = rest.wrapping_neg();
    }
    let digits = text.len();
    loop {
        text.insert(digits, (i32::from(b'0') + rest % 10) as u8);
        rest /= 10;
        if rest <= 0 {
            break;
        }
    }
    text
}

impl Engine {
    /// `Int16 StrPrintF(Char *s, const Char *formatStr, ...)`: the
    /// arguments after the format, on the stack.
    pub(super) fn str_printf(&mut self) -> Answer {
        let args = self.cpu.registers.sp() + 8;
        self.printf(self.arg32(0)?, self.arg32(4)?, args)
    }

    /// `Int16 StrVPrintF(Char *s, const Char *formatStr, _Palm_va_list
    /// arg)`: the arguments where the list points.
    pub(super) fn str_v_printf(&mut self) -> Answer {
        self.printf(self.arg32(0)?, self.arg32(4)?, self.arg32(8)?)
    }

    /// The text made, its terminator after it, and its length answered;
    /// `%%` is a `%`, as any letter that is no conversion is itself, no
    /// argument taken, `l` or not [measured: case:strprintfodd#a%qb%dc,
    /// a%lqb].
    /// Each argument is a word but where `l` makes it a long, and `%s`'s
    /// pointer [measured: case:strprintf].
    fn printf(&mut self, to: u32, format: u32, mut args: u32) -> Answer {
        let format = self.string(format)?;
        let mut out = Vec::new();
        let (mut plain, mut conversions) = (0, Vec::new());
        let mut at = 0;
        let mut spec = Spec::default();
        while at < format.len() {
            let byte = format[at];
            at += 1;
            if byte != b'%' {
                plain += 1;
                out.push(byte);
                continue;
            }
            spec = Spec { zeros: spec.zeros, sign: spec.sign, ..Spec::default() };
            at = self.spec(&format, at, &mut spec, &mut args)?;
            // A `%` at the format's end ends the text [measured:
            // case:strprintfodd#ends %].
            let Some(&conversion) = format.get(at) else {
                break;
            };
            at += 1;
            // A letter that is no conversion is itself, its width not kept
            // [measured: case:strprintfodd#%5.2d|].
            if !b"diuxXcs".contains(&conversion) {
                out.push(conversion);
                continue;
            }
            let text = self.converted(conversion, &spec, &mut args)?;
            conversions.push((conversion, spec.long, text.len()));
            out.extend(padded(text, &spec));
            if b"diu".contains(&conversion) {
                spec.sign = Sign::None;
            }
        }
        // The length to the first nought: `%c` of nought ends what is
        // counted [measured: case:strprintfodd#%lc].
        let length = out.iter().position(|&byte| byte == 0).unwrap_or(out.len());
        out.push(0);
        self.cpu.cycles += Self::printed_clocks(plain, &conversions) as u64;
        self.write(to, &out)?;
        self.answer_number(length as i32)
    }

    /// The flags `-`, `+` and space; then `*`, the width read from the
    /// arguments as a word, or `0` and a width given; then `l` or `h`;
    /// where the conversion is [read out: Palm III ROM 3.0 +$D6AA].
    fn spec(&self, format: &[u8], mut at: usize, spec: &mut Spec, args: &mut u32) -> Result<usize, Stop> {
        while let Some(&flag) = format.get(at) {
            match flag {
                b'-' => spec.left = true,
                b'+' => spec.sign = Sign::Plus,
                b' ' if spec.sign != Sign::Plus => spec.sign = Sign::Space,
                b' ' => {}
                _ => break,
            }
            at += 1;
        }
        if format.get(at) == Some(&b'*') {
            // Below nought, no width [measured: case:smalledges#%*d, -6].
            let width = self.read16(*args)? as i16;
            *args += 2;
            spec.width = usize::try_from(width).unwrap_or(0);
            at += 1;
        } else {
            if format.get(at) == Some(&b'0') {
                spec.zeros = true;
                at += 1;
            }
            while let Some(&digit) = format.get(at).filter(|byte| byte.is_ascii_digit()) {
                spec.width = spec.width * 10 + usize::from(digit - b'0');
                at += 1;
            }
        }
        match format.get(at) {
            Some(b'l' | b'L') => {
                spec.long = true;
                at += 1;
            }
            Some(b'h') => at += 1,
            _ => {}
        }
        Ok(at)
    }

    /// One conversion's text, its argument taken. `%d` and `%i` widen a
    /// word with its sign, `%u` without, and both print a long with its
    /// sign; `%x` and `%X` eight capital digits at least, a word widened
    /// with its sign; `%c` the word's low byte, `l` or not.
    fn converted(&mut self, conversion: u8, spec: &Spec, args: &mut u32) -> Result<Vec<u8>, Stop> {
        let mut take = |engine: &Self, signed: bool| -> Result<u32, Stop> {
            let value = if spec.long {
                let value = engine.read32(*args)?;
                *args += 4;
                value
            } else {
                let value = engine.read16(*args)?;
                *args += 2;
                if signed { i32::from(value as i16) as u32 } else { u32::from(value) }
            };
            Ok(value)
        };
        let text = match conversion {
            b'd' | b'i' | b'u' => {
                let number = take(self, conversion != b'u')? as i32;
                let mut text = decimal(number);
                match spec.sign {
                    Sign::Plus if number >= 0 || conversion == b'u' => text.insert(0, b'+'),
                    Sign::Space if number >= 0 || conversion == b'u' => text.insert(0, b' '),
                    _ => {}
                }
                text
            }
            b'x' | b'X' => format!("{:08X}", take(self, true)?).into_bytes(),
            b'c' => {
                let word = self.read16(*args)?;
                *args += 2;
                vec![word as u8]
            }
            // `%ls` the same [measured: case:smalledges#%ls].
            b's' => {
                let at = self.read32(*args)?;
                *args += 4;
                self.string(at)?
            }
            other => return fault(format!("StrPrintF's %{}: no conversion", other as char)),
        };
        Ok(text)
    }
}

/// Spaces to the width, after the text if `-`, else before; or zeros
/// before, in front of any sign: -42 in five is `00-42` [measured:
/// case:strprintf#%05d|].
fn padded(mut text: Vec<u8>, spec: &Spec) -> Vec<u8> {
    let short = spec.width.saturating_sub(text.len());
    if spec.left {
        text.extend(std::iter::repeat_n(b' ', short));
    } else {
        let pad = if spec.zeros { b'0' } else { b' ' };
        drop(text.splice(0..0, std::iter::repeat_n(pad, short)));
    }
    text
}
