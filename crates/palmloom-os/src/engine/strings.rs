//! The String Manager, as `strings` and `collate` recorded it.
//!
//! A pointer is answered in A0 and a number in D0, as the compiler's
//! convention has it. What the upper word of D0 holds after a routine that
//! answers a word is not measured: the whole register is set, sign and all.

use super::{Answer, Engine, Stop};

/// The longest string read from the guest: longer is a pointer gone wrong.
const LONGEST: u32 = 0x1_0000;

impl Engine {
    /// The bytes of a string in the guest, less its terminator.
    pub(super) fn string(&self, at: u32) -> Result<Vec<u8>, Stop> {
        let mut text = Vec::new();
        for offset in 0..LONGEST {
            match self.byte(at + offset)? {
                0 => return Ok(text),
                byte => text.push(byte),
            }
        }
        Err(Stop::Fault(format!(
            "a string at {at:08x} that does not end"
        )))
    }

    pub(super) fn byte(&self, at: u32) -> Result<u8, Stop> {
        let read = self
            .machine
            .memory
            .read8(at & palmloom_machine::ADDRESS_MASK);
        read.ok_or_else(|| Stop::Fault(format!("a byte read at {at:08x}, which is not RAM")))
    }

    /// Writes text and its terminator.
    pub(super) fn set_string(&mut self, at: u32, text: &[u8]) -> Answer {
        self.write(at, text)?;
        self.write(at + text.len() as u32, &[0])
    }

    // An answer, as every routine ends with one.
    #[allow(clippy::unnecessary_wraps)]
    fn answer_pointer(&mut self, pointer: u32) -> Answer {
        self.cpu.registers.a[0] = pointer;
        Ok(())
    }

    // An answer, as every routine ends with one.
    #[allow(clippy::unnecessary_wraps)]
    pub(super) fn answer_number(&mut self, number: i32) -> Answer {
        self.cpu.registers.d[0] = number as u32;
        Ok(())
    }

    /// `Int16 StrLen(const Char *src)`.
    pub(super) fn str_len(&mut self) -> Answer {
        let length = self.string(self.arg32(0)?)?.len();
        self.answer_number(length as i32)
    }

    /// `void SysCopyStringResource(Char *string, Int16 theID)`: the
    /// string resource's text and the nought after it, nothing past
    /// [measured: case:copystring]. One there is none of, a fatal error
    /// [measured: case:pastends].
    pub(super) fn sys_copy_string_resource(&mut self) -> Answer {
        self.own_info()?;
        let (to, id) = (self.arg32(0)?, self.arg16(4)?);
        let Some(mut text) = self.any_resource(*b"tSTR", id) else {
            return super::fatal("SysUtils.c", 629, "String resource not found.");
        };
        let end = text.iter().position(|&byte| byte == 0).unwrap_or(text.len());
        text.truncate(end);
        text.push(0);
        self.write(to, &text)
    }

    /// `Char *StrCopy(Char *dst, const Char *src)`.
    pub(super) fn str_copy(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let text = self.string(self.arg32(4)?)?;
        self.set_string(to, &text)?;
        self.answer_pointer(to)
    }

    /// `Char *StrNCopy(Char *dst, const Char *src, Int16 n)`: at most `n`
    /// characters. A source that ends sooner is ended in the copy, once,
    /// and the rest of the destination left; one that does not is not
    /// ended [measured: case:strings#ncopy]. (The debug ROM fills the rest
    /// with `FE`; this is the retail ROM's.)
    pub(super) fn str_n_copy(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let mut text = self.string(self.arg32(4)?)?;
        let count = usize::try_from(self.arg16(8)? as i16).unwrap_or(0);
        text.push(0);
        text.truncate(count);
        self.write(to, &text)?;
        self.answer_pointer(to)
    }

    /// `Char *StrCat(Char *dst, const Char *src)`.
    pub(super) fn str_cat(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let end = to + self.string(to)?.len() as u32;
        let text = self.string(self.arg32(4)?)?;
        self.set_string(end, &text)?;
        self.answer_pointer(to)
    }

    /// `Char *StrNCat(Char *dst, const Char *src, Int16 n)`: `n` is the
    /// room the whole destination has, its terminator counted, not how
    /// much may be added [measured: case:strings#ncat].
    pub(super) fn str_n_cat(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let has = self.string(to)?.len();
        let mut text = self.string(self.arg32(4)?)?;
        let room = usize::try_from(self.arg16(8)? as i16).unwrap_or(0);
        text.truncate(room.saturating_sub(has + 1));
        if !text.is_empty() {
            self.set_string(to + has as u32, &text)?;
        }
        self.answer_pointer(to)
    }

    /// `StrCompare`, `StrCaselessCompare` and, with a count at `counted`
    /// on the stack, `StrNCompare` and `StrNCaselessCompare`: the
    /// difference of two characters' values in a table, at the first
    /// place the strings differ in value; a string's end is nought
    /// [measured: case:collate#step, case:collate#pair].
    pub(super) fn str_compare(&mut self, table: &[u8; 256], counted: Option<u32>) -> Answer {
        let (one, other) = (self.string(self.arg32(0)?)?, self.string(self.arg32(4)?)?);
        let count = match counted {
            Some(offset) => usize::try_from(self.arg32(offset)? as i32).unwrap_or(0),
            None => usize::MAX,
        };
        let value = |text: &[u8], at: usize| {
            text.get(at)
                .map_or(0, |byte| i32::from(table[usize::from(*byte)]))
        };
        let longest = one.len().max(other.len()) + 1;
        let difference = (0..longest.min(count))
            .map(|at| value(&one, at) - value(&other, at))
            .find(|difference| *difference != 0);
        self.answer_number(difference.unwrap_or(0))
    }

    /// `MemHandle SysFormPointerArrayToStrings(Char *c, Int16
    /// stringCount)`: a handle of its own holding a pointer to each of
    /// that many strings, one after another from `c`: the Modem panel's
    /// lists [measured: case:oddargs#strings].
    pub(super) fn sys_form_pointer_array_to_strings(&mut self) -> Answer {
        let (mut at, count) = (self.arg32(0)?, self.arg16(4)? as i16);
        let Ok(count) = u32::try_from(count) else {
            return super::fault("SysFormPointerArrayToStrings of fewer than none");
        };
        if count == 0 {
            // Its handle of nothing is nil [measured: case:refused].
            return super::fatal("MemoryMgrNew.c", 3970, "Invalid handle");
        }
        let Some(handle) = self.new_handle(super::memory::DYNAMIC, count * 4)? else {
            // [measured: case:unrun7#full].
            return super::fatal("MemoryMgrNew.c", 3970, "Invalid handle");
        };
        let array = self.read32(handle)?;
        for index in 0..count {
            self.write32(array + index * 4, at)?;
            at += self.string(at)?.len() as u32 + 1;
        }
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    /// `Char *StrChr(const Char *str, WChar chr)`: the terminator is
    /// found, as any character is [measured: case:strings#chr].
    pub(super) fn str_chr(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let wanted = self.arg16(4)?;
        let mut text = self.string(at)?;
        text.push(0);
        let found = text.iter().position(|byte| u16::from(*byte) == wanted);
        self.answer_pointer(found.map_or(0, |index| at + index as u32))
    }

    /// `Char *StrStr(const Char *str, const Char *token)`: the empty
    /// string is not found [measured: case:strings#str/abcabc, empty].
    pub(super) fn str_str(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let (text, token) = (self.string(at)?, self.string(self.arg32(4)?)?);
        let found = match token.len() {
            0 => None,
            length => text.windows(length).position(|window| window == token),
        };
        self.answer_pointer(found.map_or(0, |index| at + index as u32))
    }

    /// `Char *StrIToA(Char *s, Int32 i)`. A number below nought is made
    /// positive, and digits are taken while what is left is above nought:
    /// the smallest number stays below it, gives one digit that is none,
    /// and is `-(` [measured: case:strings#itoa/-2147483648].
    pub(super) fn str_i_to_a(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let text = super::printf::decimal(self.arg32(4)? as i32);
        self.set_string(to, &text)?;
        self.answer_pointer(to)
    }

    /// `Char *StrIToH(Char *s, UInt32 i)`: eight digits, the letters
    /// capital.
    pub(super) fn str_i_to_h(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let text = format!("{:08X}", self.arg32(4)?);
        self.set_string(to, text.as_bytes())?;
        self.answer_pointer(to)
    }

    /// `Int32 StrAToI(const Char *str)`: a sign, then digits. No space is
    /// skipped before them, and a number too large wraps
    /// [measured: case:strings#atoi].
    pub(super) fn str_a_to_i(&mut self) -> Answer {
        let text = self.string(self.arg32(0)?)?;
        let (negative, digits) = match text.split_first() {
            Some((b'-', rest)) => (true, rest),
            Some((b'+', rest)) => (false, rest),
            _ => (false, text.as_slice()),
        };
        let mut number = 0i32;
        for digit in digits.iter().take_while(|byte| byte.is_ascii_digit()) {
            number = number
                .wrapping_mul(10)
                .wrapping_add(i32::from(digit - b'0'));
        }
        self.answer_number(if negative {
            number.wrapping_neg()
        } else {
            number
        })
    }

    /// `Char *SysStringByIndex(UInt16 resID, UInt16 index, Char *strP,
    /// UInt16 maxLen)`: of the string list `tSTL` `resID` -- its prefix,
    /// a count, then its strings, each ended -- the prefix and the string
    /// `index` put together, as much as `maxLen` holds with its end
    /// [measured: case:expensewho#note, Expense's note titled with its
    /// type]. An index past its strings, the prefix alone; no such list,
    /// nothing [read out: Palm III ROM 3.0 +$1A37A; measured:
    /// case:latecalls].
    pub(super) fn sys_string_by_index(&mut self) -> Answer {
        let (id, index) = (self.arg16(0)?, self.arg16(2)?);
        let (to, room) = (self.arg32(4)?, self.arg16(8)?);
        if to != 0 && room != 0 {
            let text = self.string_by_index(id, index, room)?;
            self.set_string(to, &text)?;
        }
        self.answer_pointer(to)
    }

    fn string_by_index(&self, id: u16, index: u16, room: u16) -> Result<Vec<u8>, Stop> {
        let Some(list) = self.any_resource(*b"tSTL", id) else {
            return Ok(Vec::new());
        };
        let mut parts = list.splitn(2, |&byte| byte == 0);
        let prefix = parts.next().unwrap_or_default().to_vec();
        let rest = parts.next().unwrap_or_default();
        let Some(&[high, low]) = rest.get(..2) else {
            return super::fault(format!("tSTL {id}: no count"));
        };
        let count = u16::from_be_bytes([high, low]);
        let mut text = prefix;
        if index < count {
            let Some(string) = rest[2..].split(|&byte| byte == 0).nth(usize::from(index)) else {
                return super::fault(format!("tSTL {id}: fewer strings than its count"));
            };
            text.extend_from_slice(string);
        }
        text.truncate(usize::from(room).saturating_sub(1));
        Ok(text)
    }

    /// `Char *SysErrString(Err err, Char *strP, UInt16 maxLen)`: the
    /// error's text, of the string list 10000 and its class, by its low
    /// byte, and its number after in eight hexadecimal digits, " (%x)",
    /// where there is room for seven characters more, though it takes
    /// eleven; the number alone where it has no text [read out: Palm III ROM 3.0 +$1A454; measured:
    /// case:latecalls].
    pub(super) fn sys_err_string(&mut self) -> Answer {
        let (error, to, room) = (self.arg16(0)?, self.arg32(2)?, self.arg16(6)?);
        if to != 0 && room != 0 {
            let mut text = self.string_by_index(10000 + (error >> 8), error & 0xFF, room)?;
            if text.len() + 7 < usize::from(room) {
                text.extend_from_slice(format!(" ({error:08X})").as_bytes());
            }
            self.set_string(to, &text)?;
        }
        self.answer_pointer(to)
    }

    /// `Char *StrLocalizeNumber(Char *s, Char thousandSeparator, Char
    /// decimalSeparator)`: each comma made the one and each point the
    /// other, a comma's just made a point too [read out: Palm III ROM 3.0
    /// +$D2F0; measured: case:latecalls].
    pub(super) fn str_localize_number(&mut self) -> Answer {
        self.separators_changed(|byte, thousand, decimal| {
            let byte = if byte == b',' { thousand } else { byte };
            if byte == b'.' { decimal } else { byte }
        })
    }

    /// `Char *StrDelocalizeNumber(Char *s, Char thousandSeparator, Char
    /// decimalSeparator)`: the other way, the same in turn [read out: Palm
    /// III ROM 3.0 +$D334; measured: case:latecalls].
    pub(super) fn str_delocalize_number(&mut self) -> Answer {
        self.separators_changed(|byte, thousand, decimal| {
            let byte = if byte == thousand { b',' } else { byte };
            if byte == decimal { b'.' } else { byte }
        })
    }

    fn separators_changed(&mut self, change: impl Fn(u8, u8, u8) -> u8) -> Answer {
        let at = self.arg32(0)?;
        let sp = self.cpu.registers.sp();
        let (thousand, decimal) = (self.byte(sp + 4)?, self.byte(sp + 6)?);
        let mut text = self.string(at)?;
        for byte in &mut text {
            *byte = change(*byte, thousand, decimal);
        }
        self.set_string(at, &text)?;
        self.answer_pointer(at)
    }

    /// `Char *StrToLower(Char *dst, const Char *src)`: `A` to `Z` only; a
    /// capital with an accent is left [measured: case:strings#lower].
    pub(super) fn str_to_lower(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let text = self.string(self.arg32(4)?)?.to_ascii_lowercase();
        self.set_string(to, &text)?;
        self.answer_pointer(to)
    }
}

impl Engine {
    /// `const UInt8 *GetCharSortValue(void)`: the table `StrCompare`
    /// compares by, as `GetCharCaselessValue`'s [measured:
    /// case:smallcalls].
    pub(super) fn get_char_sort_value(&mut self) -> Answer {
        let at = if let Some(at) = self.char_sort {
            at
        } else {
            let at = self.chunk(256)?;
            self.write(at, &crate::collation::VALUE)?;
            self.char_sort = Some(at);
            at
        };
        self.answer_pointer(at)
    }

    /// `const UInt8 *GetCharCaselessValue(void)`: the table
    /// `StrCaselessCompare` compares by, each character's value, in a
    /// chunk of its own made once [measured: case:expensenew, Expense
    /// finding a type by the letters typed, which passes no character and
    /// looks in the table itself; case:addredit].
    pub(super) fn get_char_caseless_value(&mut self) -> Answer {
        let at = if let Some(at) = self.char_caseless {
            at
        } else {
            let at = self.chunk(256)?;
            self.write(at, &crate::collation::CASELESS)?;
            self.char_caseless = Some(at);
            at
        };
        self.answer_pointer(at)
    }
}
