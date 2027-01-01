//! File streams: `FileOpen` and the calls that read and write what it
//! opens, a database of records of 4,096 bytes and a header of eight. Each
//! does what the ROM's does, by the same calls of the Data and Memory
//! Managers [read out: Palm III ROM 3.0 +$2EB98 to +$30236; measured:
//! case:filestream].
//!
//! The stream is a chunk of the program's, its fields the reference's but
//! for the block it keeps in hand, which is not kept: each block is asked
//! for again.

use super::memory::DYNAMIC;
use super::{Answer, Engine, Stop, fatal};

/// `STRM`, at a stream's start.
const MAGIC: u32 = u32::from_be_bytes(*b"STRM");
/// `DBLK`, at a block's.
const BLOCK_MAGIC: u32 = u32::from_be_bytes(*b"DBLK");
const BLOCK: u32 = 4096;
const HEADER: u32 = 8;
const STREAM: u32 = 0x2E;

// The stream's fields.
const MODE: u32 = 4;
const FLAGS: u32 = 8;
const DATABASE: u32 = 10;
const LAST_ERROR: u32 = 14;
const SIZE: u32 = 16;
const BLOCKS: u32 = 20;
const AT: u32 = 24;
/// The block the stream has hold of: its handle, its index, and whether it
/// was got to be written, busy till it is let go of.
const HELD: u32 = 28;
const HELD_INDEX: u32 = 32;
const HELD_BUSY: u32 = 36;

// Its flags.
const OPEN: u16 = 0x8000;
const WRITABLE: u16 = 0x4000;
const DESTRUCTIVE: u16 = 0x2000;
const APPENDS: u16 = 0x1000;
const CREATED: u16 = 0x0800;
/// Its last block no longer than what is in it.
const COMPRESSED: u16 = 0x0400;
const AT_END: u16 = 2;
const FAILED: u16 = 1;

// `FileOpen`'s modes.
const READ_ONLY: u32 = 0x8000_0000;
const READ_WRITE: u32 = 0x4000_0000;
const UPDATE: u32 = 0x2000_0000;
const APPEND: u32 = 0x1000_0000;
const LEAVE_OPEN: u32 = 0x0800_0000;
const EXCLUSIVE: u32 = 0x0400_0000;
const ANY_TYPE_CREATOR: u32 = 0x0200_0000;
const TEMPORARY: u32 = 0x0100_0000;
const DONT_OVERWRITE: u32 = 0x0080_0000;

const NO_MEMORY: u16 = 5633;
const INVALID_PARAM: u16 = 5634;
const CORRUPT: u16 = 5635;
const NOT_FOUND: u16 = 5636;
const TYPE_CREATOR: u16 = 5637;
const REPLACE: u16 = 5638;
const CREATE: u16 = 5639;
const OPEN_ERROR: u16 = 5640;
const IN_USE: u16 = 5641;
const READ_ONLY_ERROR: u16 = 5642;
const INVALID_STREAM: u16 = 5643;
const CLOSE: u16 = 5644;
const INVALID_POSITION: u16 = 5645;
const PERMISSION: u16 = 5646;
const IO: u16 = 5647;
const EOF: u16 = 5648;
const NOT_STREAM: u16 = 5649;

// The system calls the ROM's make.
pub(super) const DM_CLOSE_DATABASE: u16 = 0xA04A;
pub(super) const DM_CREATE_DATABASE: u16 = 0xA041;
pub(super) const DM_DATABASE_INFO: u16 = 0xA046;
pub(super) const DM_DELETE_DATABASE: u16 = 0xA042;
pub(super) const DM_FIND_DATABASE: u16 = 0xA045;
pub(super) const DM_GET_LAST_ERR: u16 = 0xA04E;
const DM_GET_RECORD: u16 = 0xA05C;
pub(super) const DM_NEW_RECORD: u16 = 0xA055;
pub(super) const DM_NUM_RECORDS: u16 = 0xA04F;
pub(super) const DM_OPEN_DATABASE: u16 = 0xA049;
pub(super) const DM_OPEN_DATABASE_INFO: u16 = 0xA04C;
pub(super) const DM_QUERY_RECORD: u16 = 0xA05B;
pub(super) const DM_RELEASE_RECORD: u16 = 0xA05E;
pub(super) const DM_REMOVE_RECORD: u16 = 0xA056;
pub(super) const DM_RESIZE_RECORD: u16 = 0xA05D;
pub(super) const DM_SET_DATABASE_INFO: u16 = 0xA047;
pub(super) const DM_WRITE: u16 = 0xA076;
pub(super) const MEM_CHUNK_FREE: u16 = 0xA012;
pub(super) const MEM_MOVE: u16 = 0xA026;
pub(super) const MEM_PTR_SET_OWNER: u16 = 0xA01B;
const SYS_CUR_APP_DATABASE: u16 = 0xA0AC;

/// `dmHdrAttrStream`.
const STREAM_DATABASE: u16 = 0x80;

/// Room below the stack's top for what a routine asked is to write.
const LOCALS: u32 = 64;

/// A call's arguments, as they are pushed.
#[derive(Default)]
pub(super) struct Pushed(pub(super) Vec<u8>);

impl Pushed {
    pub(super) fn word(mut self, value: u16) -> Self {
        self.0.extend(value.to_be_bytes());
        self
    }

    pub(super) fn long(mut self, value: u32) -> Self {
        self.0.extend(value.to_be_bytes());
        self
    }

    /// A byte, in the first of a word.
    pub(super) fn byte(self, value: u8) -> Self {
        self.word(u16::from(value) << 8)
    }
}

pub(super) fn pushed() -> Pushed {
    Pushed::default()
}

/// What a stream's routine comes to: its answer, or its error.
pub(super) type Done<T> = Result<Result<T, u16>, Stop>;

impl Engine {
    /// The system's own routine asked, as this one's would ask it: D0 and
    /// A0 after.
    pub(super) fn ask(&mut self, selector: u16, arguments: &Pushed) -> Result<(u32, u32), Stop> {
        let (sp, pc) = (self.cpu.registers.sp(), self.cpu.registers.pc);
        let frame = sp - LOCALS - arguments.0.len() as u32;
        self.write(frame, &arguments.0)?;
        self.cpu.registers.set_sp(frame);
        self.answer(selector, pc)?;
        self.cpu.registers.set_sp(sp);
        Ok((self.cpu.registers.d[0], self.cpu.registers.a[0]))
    }

    fn locals(&self) -> u32 {
        self.cpu.registers.sp() - LOCALS
    }

    /// A database's attributes, type and creator.
    fn header_asked(&mut self, card: u16, id: u32) -> Result<(u16, u32, u32), Stop> {
        let at = self.locals();
        let arguments = pushed().word(card).long(id).long(0).long(at);
        let arguments = arguments.long(0).long(0).long(0).long(0).long(0).long(0).long(0);
        self.ask(DM_DATABASE_INFO, &arguments.long(at + 4).long(at + 8))?;
        Ok((self.read16(at)?, self.read32(at + 4)?, self.read32(at + 8)?))
    }

    /// A stream given: it, or the error of none.
    fn stream_given(&self, stream: u32) -> Done<u32> {
        if stream == 0 || self.read32(stream)? != MAGIC {
            return Ok(Err(INVALID_STREAM));
        }
        Ok(Ok(stream))
    }

    fn stream_flag(&mut self, stream: u32, flag: u16) -> Answer {
        self.write16(stream + FLAGS, self.read16(stream + FLAGS)? | flag)
    }

    /// `FileHand FileOpen(UInt16 cardNo, Char *nameP, UInt32 type, UInt32
    /// creator, UInt32 openMode, Err *errP)`: with an error found once it
    /// had room for the stream, its address all the same, though it is
    /// gone.
    pub(super) fn file_open(&mut self) -> Answer {
        let mut stream = 0;
        let opened = self.stream_opened(&mut stream)?;
        let error = self.arg32(18)?;
        if let Err(_) | Ok(0) = opened
            && stream != 0
        {
            self.ask(MEM_CHUNK_FREE, &pushed().long(stream))?;
        }
        if error != 0 {
            self.write16(error, opened.err().unwrap_or(0))?;
        }
        self.cpu.registers.a[0] = stream;
        Ok(())
    }

    fn stream_opened(&mut self, stream: &mut u32) -> Done<u32> {
        let (card, name, kind, creator) = (self.arg16(0)?, self.arg32(2)?, self.arg32(6)?, self.arg32(10)?);
        let mode = self.arg32(14)?;
        let of = |bits: u32| mode & bits != 0;
        if name == 0 || self.byte(name)? == 0 || mode & 0x007F_FFFF != 0 {
            return Ok(Err(INVALID_PARAM));
        }
        if (mode & (READ_ONLY | READ_WRITE | UPDATE | APPEND)).count_ones() != 1 {
            return Ok(Err(INVALID_PARAM));
        }
        let writes = !of(READ_ONLY);
        let mut database_mode: u16 = if writes { 3 } else { 1 };
        if of(LEAVE_OPEN) {
            database_mode |= 4;
        }
        if of(EXCLUSIVE) {
            database_mode |= 8;
        }
        let Some(at) = self.new_chunk(DYNAMIC, STREAM, None) else {
            return Ok(Err(NO_MEMORY));
        };
        *stream = at;
        if of(LEAVE_OPEN) {
            self.ask(MEM_PTR_SET_OWNER, &pushed().long(at).word(0))?;
        }
        self.write(at, &[0; STREAM as usize])?;

        let (mut id, _) = self.ask(DM_FIND_DATABASE, &pushed().word(card).long(name))?;
        if id != 0 {
            let (attributes, its_kind, its_creator) = self.header_asked(card, id)?;
            if !of(READ_WRITE) && attributes & STREAM_DATABASE == 0 {
                return Ok(Err(NOT_STREAM));
            }
            if !of(ANY_TYPE_CREATOR) && (kind != 0 && kind != its_kind || creator != 0 && creator != its_creator) {
                return Ok(Err(TYPE_CREATOR));
            }
            if of(READ_WRITE) {
                if of(DONT_OVERWRITE) {
                    return Ok(Err(REPLACE));
                }
                match self.ask(DM_DELETE_DATABASE, &pushed().word(card).long(id))?.0 as u16 {
                    0 => id = 0,
                    517 => return Ok(Err(IN_USE)),
                    _ => return Ok(Err(REPLACE)),
                }
            }
        }
        let created = id == 0 && writes;
        if created {
            id = match self.stream_created(card, name, (kind, creator), of(TEMPORARY))? {
                Ok(id) => id,
                Err(error) => return Ok(Err(error)),
            };
        }
        if id == 0 {
            return Ok(Err(NOT_FOUND));
        }
        let (_, database) = self.ask(DM_OPEN_DATABASE, &pushed().word(card).long(id).word(database_mode))?;
        if database == 0 {
            let error = self.ask(DM_GET_LAST_ERR, &pushed())?.0 as u16;
            return Ok(Err(match error {
                513 => NO_MEMORY,
                517 | 534 | 535 => IN_USE,
                516 => READ_ONLY_ERROR,
                _ => OPEN_ERROR,
            }));
        }
        self.write32(at, MAGIC)?;
        self.write32(at + MODE, mode)?;
        self.write32(at + DATABASE, database)?;
        let flags = if writes { WRITABLE } else { 0 }
            | if of(APPEND) { APPENDS } else { 0 }
            | if created { CREATED } else { COMPRESSED };
        self.write16(at + FLAGS, flags)?;
        if let Err(error) = self.stream_measured(at)? {
            self.ask(DM_CLOSE_DATABASE, &pushed().long(database))?;
            return Ok(Err(error));
        }
        self.stream_flag(at, OPEN)?;
        Ok(Ok(at))
    }

    /// The database made for a stream there is none of, its creator the
    /// running program's where none is given.
    fn stream_created(&mut self, card: u16, name: u32, (kind, creator): (u32, u32), temporary: bool) -> Done<u32> {
        let kind = match (kind, temporary) {
            (0, true) => u32::from_be_bytes(*b"temp"),
            (0, false) => u32::from_be_bytes(*b"strm"),
            (kind, _) => kind,
        };
        let mut creator = creator;
        if creator == 0 {
            let at = self.locals() + 16;
            self.ask(SYS_CUR_APP_DATABASE, &pushed().long(at).long(at + 2))?;
            let (own_card, own) = (self.read16(at)?, self.read32(at + 2)?);
            if own != 0 {
                creator = self.header_asked(own_card, own)?.2;
            }
            if creator == 0 {
                return Ok(Err(CREATE));
            }
        }
        let arguments = pushed().word(card).long(name).long(creator).long(kind).byte(0);
        if self.ask(DM_CREATE_DATABASE, &arguments)?.0 as u16 != 0 {
            return Ok(Err(CREATE));
        }
        let (id, _) = self.ask(DM_FIND_DATABASE, &pushed().word(card).long(name))?;
        let (attributes, _, _) = self.header_asked(card, id)?;
        let at = self.locals();
        self.write16(at, attributes | STREAM_DATABASE)?;
        let arguments = pushed().word(card).long(id).long(0).long(at);
        let arguments = arguments.long(0).long(0).long(0).long(0).long(0).long(0).long(0);
        self.ask(DM_SET_DATABASE_INFO, &arguments.long(0).long(0))?;
        Ok(Ok(id))
    }

    /// How many blocks a stream's database has, and its size, by the last's
    /// header.
    fn stream_measured(&mut self, stream: u32) -> Done<()> {
        let database = self.read32(stream + DATABASE)?;
        let count = self.ask(DM_NUM_RECORDS, &pushed().long(database))?.0 & 0xFFFF;
        let mut size = 0;
        if count > 0 {
            let Ok(at) = self.block_at(stream, count - 1, false)? else {
                return Ok(Err(CORRUPT));
            };
            size = (count - 1) * BLOCK + self.read32(at + 4)?;
        }
        self.write32(stream + SIZE, size)?;
        self.write32(stream + BLOCKS, count)?;
        Ok(Ok(()))
    }

    /// The block a stream has hold of let go of: one got to be written
    /// released, dirty [read out: +$2FAF2; measured: case:unrun5#read].
    fn let_go(&mut self, stream: u32) -> Answer {
        if self.read32(stream + HELD)? != 0 && self.byte(stream + HELD_BUSY)? != 0 {
            let (database, index) = (self.read32(stream + DATABASE)?, self.read16(stream + HELD_INDEX + 2)?);
            self.ask(DM_RELEASE_RECORD, &pushed().long(database).word(index).byte(1))?;
        }
        self.write32(stream + HELD, 0)
    }

    fn hold(&mut self, stream: u32, handle: u32, index: u32, busy: bool) -> Answer {
        self.write32(stream + HELD, handle)?;
        self.write32(stream + HELD_INDEX, index)?;
        self.write(stream + HELD_BUSY, &[u8::from(busy)])
    }

    /// Where a block is, its header with it, the stream's hold on it kept:
    /// got to be written, it stays busy till another is asked for, or the
    /// stream is closed, flushed or truncated [read out: +$2FF88;
    /// measured: case:unrun5#written].
    fn block_at(&mut self, stream: u32, index: u32, to_write: bool) -> Done<u32> {
        let held = self.read32(stream + HELD)?;
        let handle = if held != 0
            && self.read32(stream + HELD_INDEX)? == index
            && (!to_write || self.byte(stream + HELD_BUSY)? != 0)
        {
            held
        } else {
            self.let_go(stream)?;
            let database = self.read32(stream + DATABASE)?;
            let call = if to_write { DM_GET_RECORD } else { DM_QUERY_RECORD };
            let (_, handle) = self.ask(call, &pushed().long(database).word(index as u16))?;
            if handle == 0 {
                return Ok(Err(CORRUPT));
            }
            self.hold(stream, handle, index, to_write)?;
            handle
        };
        let at = self.read32(handle)?;
        if self.read32(at)? != BLOCK_MAGIC || self.read32(at + 4)? > BLOCK {
            self.let_go(stream)?;
            return Ok(Err(CORRUPT));
        }
        Ok(Ok(at))
    }

    /// A block to be made longer: the last made its full size again first
    /// [read out: +$2FFA2, +$301D0].
    fn block_to_grow(&mut self, stream: u32, index: u32) -> Done<u32> {
        let database = self.read32(stream + DATABASE)?;
        let flags = self.read16(stream + FLAGS)?;
        if flags & COMPRESSED != 0 && index + 1 == self.read32(stream + BLOCKS)? {
            self.let_go(stream)?;
            let arguments = pushed().long(database).word(index as u16).long(BLOCK + HEADER);
            if self.ask(DM_RESIZE_RECORD, &arguments)?.1 == 0 {
                return Ok(Err(CORRUPT));
            }
            self.write16(stream + FLAGS, flags & !COMPRESSED)?;
        }
        self.block_at(stream, index, true)
    }

    /// A block after the last, of so much in it.
    fn block_added(&mut self, stream: u32, size: u32) -> Done<()> {
        let at = self.locals();
        self.write16(at, 0xFFFF)?;
        let database = self.read32(stream + DATABASE)?;
        let (_, handle) = self.ask(DM_NEW_RECORD, &pushed().long(database).long(at).long(BLOCK + HEADER))?;
        if handle == 0 {
            return Ok(Err(NO_MEMORY));
        }
        let index = self.read16(at)?;
        let block = self.read32(handle)?;
        self.write32(block, BLOCK_MAGIC)?;
        self.write32(block + 4, size)?;
        self.write32(stream + SIZE, self.read32(stream + SIZE)? + size)?;
        self.write32(stream + BLOCKS, self.read32(stream + BLOCKS)? + 1)?;
        self.let_go(stream)?;
        self.hold(stream, handle, u32::from(index), true)?;
        Ok(Ok(()))
    }

    /// A stream made to be so long, what is in between as it comes. One
    /// that comes to a block's end gets the next, empty.
    fn stream_extended(&mut self, stream: u32, to: u32) -> Done<()> {
        let (size, count) = (self.read32(stream + SIZE)?, self.read32(stream + BLOCKS)?);
        let (last, over) = (to / BLOCK, to % BLOCK);
        if to < size || to == size && last + 1 == count {
            return Ok(Ok(()));
        }
        for index in count.saturating_sub(1)..=last {
            let within = if index == last { over } else { BLOCK };
            if index >= count {
                if let Err(error) = self.block_added(stream, within)? {
                    return Ok(Err(error));
                }
            } else {
                let Ok(at) = self.block_to_grow(stream, index)? else {
                    return Ok(Err(CORRUPT));
                };
                let was = self.read32(at + 4)?;
                self.write32(at + 4, within)?;
                self.write32(stream + SIZE, self.read32(stream + SIZE)? + within - was)?;
            }
        }
        Ok(Ok(()))
    }

    /// `Err FileClose(FileHand stream)`: the last block made no longer than
    /// what is in it, where it was not so already; a temporary one's
    /// database deleted.
    pub(super) fn file_close(&mut self) -> Answer {
        let stream = match self.stream_given(self.arg32(0)?)? {
            Ok(stream) => stream,
            Err(error) => return self.answer_number(i32::from(error)),
        };
        let database = self.read32(stream + DATABASE)?;
        let (flags, count) = (self.read16(stream + FLAGS)?, self.read32(stream + BLOCKS)?);
        if flags & WRITABLE != 0
            && flags & COMPRESSED == 0
            && count > 0
            && let Ok(at) = self.block_at(stream, count - 1, false)?
        {
            let within = self.read32(at + 4)?;
            if within < BLOCK {
                self.let_go(stream)?;
                let arguments = pushed().long(database).word((count - 1) as u16).long(within + HEADER);
                self.ask(DM_RESIZE_RECORD, &arguments)?;
            }
        }
        self.let_go(stream)?;
        let mut gone = None;
        if self.read32(stream + MODE)? & TEMPORARY != 0 {
            let at = self.locals();
            let arguments = pushed().long(database).long(at).long(0).long(0).long(at + 4).long(0);
            self.ask(DM_OPEN_DATABASE_INFO, &arguments)?;
            gone = Some((self.read16(at + 4)?, self.read32(at)?));
        }
        if self.ask(DM_CLOSE_DATABASE, &pushed().long(database))?.0 as u16 != 0 {
            self.write16(stream + LAST_ERROR, CLOSE)?;
            return self.answer_number(i32::from(CLOSE));
        }
        if let Some((card, id)) = gone {
            self.ask(DM_DELETE_DATABASE, &pushed().word(card).long(id))?;
        }
        self.ask(MEM_CHUNK_FREE, &pushed().long(stream))?;
        self.answer_number(0)
    }

    /// `Err FileDelete(UInt16 cardNo, Char *nameP)`: whatever the database.
    pub(super) fn file_delete(&mut self) -> Answer {
        let (card, name) = (self.arg16(0)?, self.arg32(2)?);
        let (id, _) = self.ask(DM_FIND_DATABASE, &pushed().word(card).long(name))?;
        let error = if id == 0 {
            NOT_FOUND
        } else {
            match self.ask(DM_DELETE_DATABASE, &pushed().word(card).long(id))?.0 as u16 {
                0 => 0,
                517 | 539 => IN_USE,
                _ => IO,
            }
        };
        self.answer_number(i32::from(error))
    }

    /// What a stream's call leaves: its error where it is asked for, by
    /// pointer and in the stream, and its answer.
    fn stream_done(&mut self, stream: Option<u32>, error: u16, error_at: u32, answer: u32) -> Answer {
        if let Some(stream) = stream {
            self.write16(stream + LAST_ERROR, error)?;
        }
        if error_at != 0 {
            self.write16(error_at, error)?;
        }
        self.cpu.registers.d[0] = answer;
        Ok(())
    }

    /// `Int32 FileReadLow(FileHand stream, void *baseP, Int32 offset,
    /// Boolean dataStoreBased, Int32 objSize, Int32 numObj, Err *errP)`,
    /// which `FileRead` and `FileDmRead` are: how many whole objects were
    /// read; fewer than asked, the end's error. Read destructively, each
    /// block read to its end is let go of, and what is left begins anew.
    pub(super) fn file_read_low(&mut self) -> Answer {
        let (base, offset, stored) = (self.arg32(4)?, self.arg32(8)?, self.arg16(12)? >> 8 != 0);
        let (each, count, error_at) = (self.arg32(14)? as i32, self.arg32(18)? as i32, self.arg32(22)?);
        let stream = match self.stream_given(self.arg32(0)?)? {
            Ok(stream) => stream,
            Err(error) => return self.stream_done(None, error, error_at, 0),
        };
        if each < 0 || count < 0 {
            return self.stream_done(Some(stream), INVALID_PARAM, error_at, 0);
        }
        if base == 0 {
            return fatal("FileStream.c", 686, "null baseP passed");
        }
        let asked = each.wrapping_mul(count);
        if asked == 0 {
            return self.stream_done(Some(stream), 0, error_at, 0);
        }
        let rest = (self.read32(stream + SIZE)? as i32).wrapping_sub(self.read32(stream + AT)? as i32);
        let wanted = asked.min(rest);
        let (mut left, mut to, mut error) = (wanted, offset, 0);
        while left > 0 {
            let at = self.read32(stream + AT)?;
            let (index, within) = (at / BLOCK, at % BLOCK);
            let Ok(block) = self.block_at(stream, index, false)? else {
                error = CORRUPT;
                break;
            };
            let held = self.read32(block + 4)?;
            let some = (held as i32 - within as i32).min(left);
            let from = block + HEADER + within;
            if stored {
                self.ask(DM_WRITE, &pushed().long(base).long(to).long(from).long(some as u32))?;
            } else {
                self.ask(MEM_MOVE, &pushed().long(base.wrapping_add(to)).long(from).long(some as u32))?;
            }
            self.write32(stream + AT, at.wrapping_add_signed(some))?;
            left -= some;
            to = to.wrapping_add_signed(some);
            if self.read16(stream + FLAGS)? & DESTRUCTIVE != 0 && within.wrapping_add_signed(some) == held {
                self.let_go(stream)?;
                let database = self.read32(stream + DATABASE)?;
                if self.ask(DM_REMOVE_RECORD, &pushed().long(database).word(index as u16))?.0 as u16 != 0 {
                    error = CORRUPT;
                    break;
                }
                self.write32(stream + BLOCKS, self.read32(stream + BLOCKS)? - 1)?;
                self.write32(stream + SIZE, self.read32(stream + SIZE)? - held)?;
                self.write32(stream + AT, 0)?;
            } else if some <= 0 {
                // A block in the middle with less in it than a whole one:
                // the device goes round for ever.
                return super::fault("a stream's block short of its end: the device reads it for ever");
            }
        }
        let got = (wanted - left) / each;
        if error == 0 && got < count {
            error = EOF;
            self.stream_flag(stream, AT_END)?;
        }
        self.stream_done(Some(stream), error, error_at, got as u32)
    }

    /// `Int32 FileWrite(FileHand stream, void *dataP, Int32 objSize, Int32
    /// numObj, Err *errP)`: how many whole objects were written, over what
    /// is there and past its end; one that appends, after all there is,
    /// where it is left as it was.
    pub(super) fn file_write(&mut self) -> Answer {
        let (data, each, count) = (self.arg32(4)?, self.arg32(8)? as i32, self.arg32(12)? as i32);
        let error_at = self.arg32(16)?;
        let stream = match self.stream_given(self.arg32(0)?)? {
            Ok(stream) => stream,
            Err(error) => return self.stream_done(None, error, error_at, 0),
        };
        if each < 0 || count < 0 {
            return self.stream_done(Some(stream), INVALID_PARAM, error_at, 0);
        }
        if data == 0 {
            return fatal("FileStream.c", 858, "null dataP passed");
        }
        let flags = self.read16(stream + FLAGS)?;
        if flags & WRITABLE == 0 || flags & (DESTRUCTIVE | APPENDS) == DESTRUCTIVE {
            self.stream_flag(stream, FAILED)?;
            return self.stream_done(Some(stream), PERMISSION, error_at, 0);
        }
        let mut total = each.wrapping_mul(count);
        if total <= 0 {
            let error = if total == 0 { 0 } else { INVALID_PARAM };
            return self.stream_done(Some(stream), error, error_at, 0);
        }
        let before = self.read32(stream + AT)?;
        if flags & APPENDS != 0 {
            self.write32(stream + AT, self.read32(stream + SIZE)?)?;
        }
        let at = self.read32(stream + AT)?;
        let end = at.wrapping_add_signed(total);
        if end > self.read32(stream + SIZE)? {
            // A little written within a block there is, its header alone is
            // to be changed.
            let (index, blocks) = (at / BLOCK, self.read32(stream + BLOCKS)?);
            let compressed = flags & COMPRESSED != 0 && index + 1 == blocks;
            let little = total < BLOCK as i32 && !compressed && index < blocks && at % BLOCK + total as u32 <= BLOCK;
            if !little && self.stream_extended(stream, end)?.is_err() {
                total = self.read32(stream + SIZE)?.wrapping_sub(at) as i32;
            }
        }
        let (mut written, mut error) = (0, 0);
        while written < total {
            let at = self.read32(stream + AT)?;
            let within = at % BLOCK;
            let Ok(block) = self.block_at(stream, at / BLOCK, true)? else {
                error = CORRUPT;
                break;
            };
            let some = ((BLOCK - within) as i32).min(total - written);
            let from = data.wrapping_add_signed(written);
            self.ask(DM_WRITE, &pushed().long(block).long(within + HEADER).long(from).long(some as u32))?;
            let (now, held) = (within + some as u32, self.read32(block + 4)?);
            if now > held {
                self.write32(block + 4, now)?;
                self.write32(stream + SIZE, self.read32(stream + SIZE)? + now - held)?;
            }
            self.write32(stream + AT, at + some as u32)?;
            written += some;
        }
        if flags & (DESTRUCTIVE | APPENDS) == DESTRUCTIVE | APPENDS {
            self.write32(stream + AT, before)?;
        }
        let done = written / each;
        if done < count && error == 0 {
            error = NO_MEMORY;
            self.stream_flag(stream, FAILED)?;
        }
        self.stream_done(Some(stream), error, error_at, done as u32)
    }

    /// `Err FileSeek(FileHand stream, Int32 offset, FileOriginEnum
    /// origin)`: past the end, one that can be written made as long.
    pub(super) fn file_seek(&mut self) -> Answer {
        let (offset, origin) = (self.arg32(4)? as i32, self.arg16(8)? >> 8);
        let stream = match self.stream_given(self.arg32(0)?)? {
            Ok(stream) => stream,
            Err(error) => return self.answer_number(i32::from(error)),
        };
        let error = self.stream_sought(stream, offset, origin)?.err().unwrap_or(0);
        self.stream_done(Some(stream), error, 0, u32::from(error))
    }

    fn stream_sought(&mut self, stream: u32, offset: i32, origin: u16) -> Done<()> {
        let flags = self.read16(stream + FLAGS)?;
        if flags & DESTRUCTIVE != 0 {
            self.stream_flag(stream, FAILED)?;
            return Ok(Err(PERMISSION));
        }
        let from = match origin {
            1 => 0,
            2 => self.read32(stream + AT)?,
            3 => self.read32(stream + SIZE)?,
            _ => return Ok(Err(INVALID_PARAM)),
        };
        let to = (from as i32).wrapping_add(offset);
        let past = to >= 0 && to as u32 > self.read32(stream + SIZE)?;
        let error = if to < 0 || past && flags & WRITABLE == 0 {
            Some(INVALID_POSITION)
        } else if past {
            self.stream_extended(stream, to as u32)?.err()
        } else {
            None
        };
        if let Some(error) = error {
            self.stream_flag(stream, FAILED)?;
            return Ok(Err(error));
        }
        self.write32(stream + AT, to as u32)?;
        self.write16(stream + FLAGS, self.read16(stream + FLAGS)? & !AT_END)?;
        Ok(Ok(()))
    }

    /// `Int32 FileTell(FileHand stream, Int32 *fileSizeP, Err *errP)`.
    pub(super) fn file_tell(&mut self) -> Answer {
        let (size_at, error_at) = (self.arg32(4)?, self.arg32(8)?);
        let (stream, at, size, error) = match self.stream_given(self.arg32(0)?)? {
            Ok(stream) => (Some(stream), self.read32(stream + AT)?, self.read32(stream + SIZE)?, 0),
            Err(error) => (None, u32::MAX, u32::MAX, error),
        };
        if size_at != 0 {
            self.write32(size_at, size)?;
        }
        self.stream_done(stream, error, error_at, at)
    }

    /// `Err FileTruncate(FileHand stream, Int32 newSize)`.
    pub(super) fn file_truncate(&mut self) -> Answer {
        let stream = match self.stream_given(self.arg32(0)?)? {
            Ok(stream) => stream,
            Err(error) => return self.answer_number(i32::from(error)),
        };
        let error = self.stream_truncated(stream, self.arg32(4)? as i32)?.err().unwrap_or(0);
        self.stream_done(Some(stream), error, 0, u32::from(error))
    }

    fn stream_truncated(&mut self, stream: u32, to: i32) -> Done<()> {
        let flags = self.read16(stream + FLAGS)?;
        if flags & WRITABLE == 0 || flags & DESTRUCTIVE != 0 {
            self.stream_flag(stream, FAILED)?;
            return Ok(Err(PERMISSION));
        }
        let size = self.read32(stream + SIZE)?;
        let Some(to) = u32::try_from(to).ok().filter(|&to| to <= size) else {
            // Of less than nothing the ROM makes no check.
            return Ok(Err(INVALID_PARAM));
        };
        if to == size {
            return Ok(Ok(()));
        }
        self.let_go(stream)?;
        let kept = if to == 0 { 0 } else { to / BLOCK + 1 };
        let database = self.read32(stream + DATABASE)?;
        let mut count = self.read32(stream + BLOCKS)?;
        while count > kept {
            if self.ask(DM_REMOVE_RECORD, &pushed().long(database).word((count - 1) as u16))?.0 as u16 != 0 {
                self.stream_flag(stream, FAILED)?;
                return Ok(Err(CORRUPT));
            }
            count -= 1;
            self.write32(stream + BLOCKS, count)?;
        }
        self.write32(stream + SIZE, to)?;
        self.write32(stream + AT, self.read32(stream + AT)?.min(to))?;
        if count > 0 {
            let Ok(at) = self.block_at(stream, to / BLOCK, true)? else {
                return Ok(Err(CORRUPT));
            };
            self.write32(at + 4, to % BLOCK)?;
        }
        Ok(Ok(()))
    }

    /// `Err FileControl(FileOpEnum op, FileHand stream, void *valueP, Int32
    /// *valueLenP)`, which `FileEOF`, `FileError`, `FileGetLastError`,
    /// `FileClearerr` and `FileFlush` are. The last error is the
    /// operation's own after, so that to ask for it takes it away.
    pub(super) fn file_control(&mut self) -> Answer {
        let (operation, value, length) = (self.arg16(0)? >> 8, self.arg32(6)?, self.arg32(10)?);
        let stream = match self.stream_given(self.arg32(2)?)? {
            Ok(stream) => stream,
            Err(error) => return self.answer_number(i32::from(error)),
        };
        let flags = self.read16(stream + FLAGS)?;
        let sized = |engine: &Self, size: u32| Ok(value != 0 && length != 0 && engine.read32(length)? == size);
        let (mut own, mut answer) = (0, 0);
        match operation {
            1 => {
                if flags & WRITABLE == 0 {
                    self.stream_flag(stream, FAILED)?;
                    own = PERMISSION;
                } else if flags & DESTRUCTIVE == 0 {
                    match self.stream_sought(stream, 0, 1)? {
                        Ok(()) => self.stream_flag(stream, DESTRUCTIVE)?,
                        Err(error) => own = error,
                    }
                }
                answer = own;
            }
            2 if flags & AT_END != 0 => answer = EOF,
            3 => answer = self.read16(stream + LAST_ERROR)?,
            4 => self.write16(stream + FLAGS, flags & !(AT_END | FAILED))?,
            5 if flags & FAILED != 0 => answer = IO,
            6 if sized(self, 1)? => self.write(value, &[u8::from(flags & CREATED != 0)])?,
            7 if sized(self, 4)? => self.write32(value, self.read32(stream + DATABASE)?)?,
            2 | 5 => {}
            8 => self.let_go(stream)?,
            _ => (own, answer) = (INVALID_PARAM, INVALID_PARAM),
        }
        self.stream_done(Some(stream), own, 0, u32::from(answer))
    }
}
