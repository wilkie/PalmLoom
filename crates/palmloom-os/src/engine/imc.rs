//! The `Imc` calls, which read and write the text of vCards and the like
//! through routines of the program's [read out: Palm III ROM 3.0 +$1C80A
//! to +$1D0C0; measured: case:imc]; and the small calls near them in the
//! table [measured: case:validate].

use super::memory::DYNAMIC;
use super::streams::pushed;
use super::{Answer, Engine, Stop, fatal, fault};

/// What a program's routine gives at the end of its text.
const END: u16 = 0xFFFF;
const TAB: u16 = 9;
const LINE: u16 = 10;
const RETURN: u16 = 13;
const SPACE: u16 = 32;

const MEM_PTR_SIZE: u16 = 0xA016;
const STR_NCOPY: u16 = 0xA2CE;

const SOFT_BREAK: &[u8] = b"=\r\n";
/// The most of a line of quoted text, its soft break with it.
const LINE_MOST: usize = 76;

/// A text read: the program's routine, what it is given, and where the
/// character last read is kept.
#[derive(Clone, Copy)]
struct Reader {
    stream: u32,
    get: u32,
    at: u32,
}

/// A field as it is read: its bytes, the most it may have, and its chunk's
/// size, sixteen more each time it fills.
struct Field {
    text: Vec<u8>,
    most: u16,
    size: u16,
}

impl Field {
    fn new(most: u16) -> Self {
        Self { text: Vec::new(), most, size: most.wrapping_add(1).min(16) }
    }

    /// A character added: a line feed in place of the return before it.
    fn push(&mut self, character: u16) {
        if character == LINE && self.text.last() == Some(&13) {
            self.text.pop();
            self.text.push(10);
        } else if self.text.len() < usize::from(self.most) {
            self.text.push(character as u8);
        }
    }

    fn grow(&mut self) {
        let whole = self.most.wrapping_add(1);
        if self.text.len() == usize::from(self.size) && self.size < whole {
            self.size = self.size.wrapping_add(16).min(whole);
        }
    }
}

impl Engine {
    fn reader(&self) -> Result<Reader, Stop> {
        Ok(Reader { stream: self.arg32(0)?, get: self.arg32(4)?, at: self.arg32(8)? })
    }

    /// The next character, kept where the program would have it.
    fn imc_next(&mut self, reader: Reader) -> Result<u16, Stop> {
        let character = self.call_now(reader.get, &reader.stream.to_be_bytes())? as u16;
        self.write16(reader.at, character)?;
        Ok(character)
    }

    /// Past spaces and tabs, from the character there.
    fn imc_past_spaces(&mut self, reader: Reader) -> Result<u16, Stop> {
        let mut character = self.read16(reader.at)?;
        while matches!(character, SPACE | TAB) {
            character = self.imc_next(reader)?;
        }
        Ok(character)
    }

    /// A field's text answered, in a chunk of its own; one empty, nil.
    fn imc_field(&mut self, field: &Field) -> Answer {
        self.cpu.registers.a[0] = 0;
        if field.text.is_empty() {
            return Ok(());
        }
        let Some(at) = self.new_chunk(DYNAMIC, u32::from(field.size), None) else {
            return fault("an Imc field with no room for it: not measured");
        };
        self.write(at, &field.text)?;
        self.write(at + field.text.len() as u32, &[0])?;
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// `Char *ImcReadFieldNoSemicolon(void *stream, GetCharF *getChar,
    /// UInt16 *c, UInt16 maxChars)`: to a semicolon, which is read past, a
    /// return or the end; a backslash's next character taken as it is.
    pub(super) fn imc_read_no_semicolon(&mut self) -> Answer {
        let (reader, mut field) = (self.reader()?, Field::new(self.arg16(12)?));
        let mut character = self.imc_past_spaces(reader)?;
        while !matches!(character, RETURN | 0x3B | END) {
            if character == 0x5C {
                character = self.imc_next(reader)?;
            }
            field.push(character);
            character = self.imc_next(reader)?;
            field.grow();
        }
        if character == 0x3B {
            self.imc_next(reader)?;
        }
        self.imc_field(&field)
    }

    /// `Char *ImcReadFieldQuotablePrintable(void *stream, GetCharF
    /// *getChar, UInt16 *c, Char stopAt, Boolean quotedPrintable, UInt16
    /// maxChars)`: to a return, the end or the character to stop at, which
    /// is read past; `=` and two figures the character they are, `=` at a
    /// line's end nothing. One badly put is what is left of it.
    pub(super) fn imc_read_quotable(&mut self) -> Answer {
        let (reader, mut field) = (self.reader()?, Field::new(self.arg16(16)?));
        let sp = self.cpu.registers.sp();
        let stop = i16::from(self.byte(sp + 12)?.cast_signed()).cast_unsigned();
        let quoted = self.byte(sp + 14)? != 0;
        let mut character = self.imc_past_spaces(reader)?;
        loop {
            let mut decoded = false;
            while quoted && character == 0x3D && !decoded {
                character = self.imc_next(reader)?;
                if let Some(high) = figure(character) {
                    character = self.imc_next(reader)?;
                    // Without a second, the first alone.
                    character = figure(character).map_or(high, |low| (high << 4) | low);
                    self.write16(reader.at, character)?;
                    decoded = true;
                } else if character == RETURN {
                    character = self.imc_next(reader)?;
                    if character == LINE {
                        character = self.imc_next(reader)?;
                    }
                }
            }
            field.grow();
            if !decoded && (matches!(character, RETURN | END) || character == stop) {
                break;
            }
            field.push(character);
            character = self.imc_next(reader)?;
        }
        if character == stop && character != RETURN {
            self.imc_next(reader)?;
        }
        self.imc_field(&field)
    }

    /// `void ImcReadPropertyParameter(void *stream, GetCharF *getChar,
    /// UInt16 *c, Char *nameP, Char *valueP)`: to a colon, a semicolon, a
    /// line feed or the end, spaces, tabs and `=` left out; what is before
    /// a `=` the name.
    pub(super) fn imc_read_parameter(&mut self) -> Answer {
        let (reader, name, value) = (self.reader()?, self.arg32(12)?, self.arg32(16)?);
        self.imc_parameter(reader, name, value)
    }

    fn imc_parameter(&mut self, reader: Reader, name: u32, value: u32) -> Answer {
        // Where the program keeps the character is not written to until
        // the end.
        let mut character = self.read16(reader.at)?;
        let mut length = 0;
        if name != 0 {
            self.write(name, &[0])?;
        }
        while !matches!(character, 0x3A | 0x3B | LINE | END) {
            match character {
                SPACE | TAB => {}
                0x3D => {
                    if name != 0 {
                        self.ask(STR_NCOPY, &pushed().long(name).long(value).word(length))?;
                        self.write(name + u32::from(length), &[0])?;
                    }
                    length = 0;
                }
                _ => {
                    self.write(value + u32::from(length), &[character as u8])?;
                    length += 1;
                }
            }
            character = self.call_now(reader.get, &reader.stream.to_be_bytes())? as u16;
        }
        self.write(value + u32::from(length), &[0])?;
        self.write16(reader.at, character)
    }

    /// `void ImcSkipAllPropertyParameters(void *stream, GetCharF *getChar,
    /// UInt16 *c, Char *identifierP, Boolean *quotedPrintableP)`: past the
    /// colon, or to the end; whether one was `QUOTED-PRINTABLE`.
    pub(super) fn imc_skip_parameters(&mut self) -> Answer {
        let (reader, identifier, quoted) = (self.reader()?, self.arg32(12)?, self.arg32(16)?);
        while !matches!(self.read16(reader.at)?, END | 0x3A) {
            self.imc_next(reader)?;
            self.imc_parameter(reader, 0, identifier)?;
            if self.string(identifier)?.eq_ignore_ascii_case(b"QUOTED-PRINTABLE") {
                self.write(quoted, &[1])?;
            }
        }
        self.imc_next(reader)?;
        Ok(())
    }

    /// `void ImcReadWhiteSpace(void *stream, GetCharF *getChar, const
    /// UInt16 *charAttrP, UInt16 *c)`: past what the attributes given say
    /// is white.
    pub(super) fn imc_read_white_space(&mut self) -> Answer {
        const WHITE: u16 = 0x0144;
        let (attributes, at) = (self.arg32(8)?, self.arg32(12)?);
        let reader = Reader { at, ..self.reader()? };
        let mut character = self.read16(at)?;
        while character != END && self.read16(attributes + u32::from(character & 0xFF) * 2)? & WHITE != 0 {
            character = self.imc_next(reader)?;
        }
        Ok(())
    }

    /// `Boolean ImcStringIsAscii(const Char *s)`: nil is.
    pub(super) fn imc_string_is_ascii(&mut self) -> Answer {
        let text = self.arg32(0)?;
        let ascii = text == 0 || self.string(text)?.is_ascii();
        self.answer_number(i32::from(ascii))
    }

    /// A text given to the program's routine, from the stack.
    fn imc_put(&mut self, stream: u32, put: u32, text: &[u8]) -> Answer {
        let sp = self.cpu.registers.sp();
        let at = (sp - text.len() as u32 - 1) & !1;
        self.write(at, text)?;
        self.write(at + text.len() as u32, &[0])?;
        self.cpu.registers.set_sp(at);
        self.call_now(put, &pushed().long(stream).long(at).0)?;
        self.cpu.registers.set_sp(sp);
        Ok(())
    }

    /// `void ImcWriteNoSemicolon(void *stream, PutStringF *putString,
    /// const Char *s)`: a character at a time, a semicolon, a line feed
    /// and a backslash after a backslash.
    pub(super) fn imc_write_no_semicolon(&mut self) -> Answer {
        let (stream, put, text) = (self.arg32(0)?, self.arg32(4)?, self.arg32(8)?);
        if text == 0 {
            return Ok(());
        }
        for byte in self.string(text)? {
            let one = [byte];
            let piece: &[u8] = match byte {
                b';' => b"\\;",
                b'\n' => b"\\\r\n",
                b'\\' => b"\\\\",
                _ => &one,
            };
            self.imc_put(stream, put, piece)?;
        }
        Ok(())
    }

    /// `void ImcWriteQuotedPrintable(void *stream, PutStringF *putString,
    /// const Char *s, Boolean noSemicolons)`: after a colon; or, one with
    /// what cannot be put so -- a control, a line feed or, asked, a
    /// semicolon, a space at an end, more than 76 characters -- encoded,
    /// and told to be, in lines of no more. An accent is told of and has
    /// the rest encoded, but is put as it is.
    pub(super) fn imc_write_quoted(&mut self) -> Answer {
        let (stream, put, text) = (self.arg32(0)?, self.arg32(4)?, self.arg32(8)?);
        if text == 0 {
            return Ok(());
        }
        let no_semicolons = self.byte(self.cpu.registers.sp() + 12)? != 0;
        let refused = if no_semicolons { b';' } else { b'\n' };
        let text_at = text;
        let text = self.string(text_at)?;
        let blank = |byte: Option<&u8>| matches!(byte, Some(b' ' | b'\t'));
        let accented = !text.is_ascii();
        let encoded = accented
            || text.iter().any(|&byte| byte < b' ' || byte == refused)
            || blank(text.first())
            || blank(text.last())
            || text.len() > LINE_MOST;
        if accented {
            self.imc_put(stream, put, b";CHARSET=ISO-8859-1")?;
        }
        if !encoded {
            self.imc_put(stream, put, b":")?;
            self.call_now(put, &pushed().long(stream).long(text_at).0)?;
            return Ok(());
        }
        self.imc_put(stream, put, b";ENCODING=QUOTED-PRINTABLE:=\r\n")?;
        let (mut column, mut at) = (0, 0);
        while at < text.len() {
            let plain = |&byte: &u8| (byte >= b' ' || byte == b'\t') && byte != b'=' && byte != refused;
            let end = text[at..].iter().position(|byte| !plain(byte)).map_or(text.len(), |length| at + length);
            if end > at {
                while column + end - at >= LINE_MOST {
                    let some = LINE_MOST - 1 - column;
                    self.imc_put(stream, put, &text[at..at + some])?;
                    self.imc_put(stream, put, SOFT_BREAK)?;
                    at += some;
                    column = 0;
                }
                self.imc_put(stream, put, &text[at..end])?;
                column += end - at;
            }
            at = end;
            let Some(&byte) = text.get(at) else {
                if blank(text.last()) {
                    self.imc_put(stream, put, SOFT_BREAK)?;
                }
                break;
            };
            let long = if byte == b'\n' { 7 } else { 3 };
            if column + long >= LINE_MOST {
                self.imc_put(stream, put, SOFT_BREAK)?;
                column = 0;
            }
            if byte == b'\n' {
                self.imc_put(stream, put, b"=0D=0A=\r\n")?;
                column = 0;
            } else {
                self.imc_put(stream, put, format!("={byte:02X}").as_bytes())?;
                column += long;
            }
            at += 1;
        }
        Ok(())
    }

    /// `Boolean WinValidateHandle(WinHandle winHandle)`: whether its frame
    /// and its bitmap are as a window's are [read out: Palm III ROM 3.0
    /// +$4C2DA].
    pub(super) fn win_validate_handle(&mut self) -> Answer {
        let window = self.arg32(0)?;
        let valid = self.window_valid(window)?;
        self.answer_number(i32::from(valid))
    }

    fn window_valid(&self, window: u32) -> Result<bool, Stop> {
        if window == 0 {
            return Err(Stop::Fatal { file: "WindowNew.c", line: 3084, message: "NULL window" });
        }
        if self.read16(window + 8)? & 0x01FF != 0 {
            return Ok(false);
        }
        let bitmap = self.read32(window + 26)?;
        let (size, bits) = if bitmap == 0 && self.window_shown(window) {
            // One on the display is as its bitmap has it, of which none is
            // kept here.
            (0x00A0_00A0, self.screen)
        } else if bitmap != 0 && self.byte(bitmap + 10)? > 2 {
            return Ok(false);
        } else {
            (self.read32(bitmap + 4)?, self.read32(bitmap)?)
        };
        Ok(self.read32(window)? == size && self.read32(window + 4)? == bits)
    }

    /// `Boolean FrmValidatePtr(const FormType *formP)`: one of enough
    /// bytes, its attributes and focus as a form's are, and its window
    /// among those there are [read out: Palm III ROM 3.0 +$3FC06].
    pub(super) fn frm_validate_ptr(&mut self) -> Answer {
        const FORM: u32 = 68;
        let form = self.arg32(0)?;
        if form == 0 {
            return fatal("Form.c", 4350, "NULL form");
        }
        let size = self.ask(MEM_PTR_SIZE, &pushed().long(form))?.0;
        let count = self.read16(form + 62)?;
        if size < FORM || self.read32(form + 64)? == form + FORM && size < FORM + 6 * u32::from(count) {
            return self.answer_number(0);
        }
        let (attributes, focus) = (self.read16(form + 42)?, self.read16(form + 54)?);
        let mut valid = self.read16(form + 44)? >> 5 == 0
            && (attributes & 0x2000 == 0 || attributes & 0x8000 != 0)
            && (focus == 0xFFFF || focus <= count);
        if valid {
            let behind = self.read32(form + 46)?;
            if behind != 0 {
                self.window_valid(behind)?;
            }
            valid = self.window_there(form) && self.window_valid(form)?;
        }
        self.answer_number(i32::from(valid))
    }

    /// `Boolean SysGetStackInfo(MemPtr *startPP, MemPtr *endPP)`: the
    /// program's stack, and whether the byte at its end is as it was set
    /// [read out: Palm III ROM 3.0 +$7230]: one compared with a signed
    /// byte's reach, which it is not.
    pub(super) fn sys_get_stack_info(&mut self) -> Answer {
        let (start_at, end_at) = (self.arg32(0)?, self.arg32(4)?);
        let info = self.own_info()?;
        if info == 0 {
            return fault("SysGetStackInfo without a program started with globals: not measured");
        }
        let (start, end) = (self.read32(info + 20)?, self.read32(info + 44)?);
        self.write32(start_at, start)?;
        self.write32(end_at, end)?;
        self.answer_number(i32::from(end == 0))
    }

    /// `UInt16 HwrLCDGetDepth(UInt16 request)`: the screen's bits a pixel,
    /// asked with nought; else nought.
    pub(super) fn hwr_lcd_get_depth(&mut self) -> Answer {
        let depth = if self.arg16(0)? == 0 { self.depth } else { 0 };
        self.answer_number(depth)
    }
}

/// A capital hexadecimal figure's number.
fn figure(character: u16) -> Option<u16> {
    match character {
        0x30..=0x39 => Some(character - 0x30),
        0x41..=0x46 => Some(character - 0x37),
        _ => None,
    }
}
