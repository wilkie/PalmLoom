//! `ExgDBRead` and `ExgDBWrite`: a database read from a file's image and
//! written as one, a piece at a time, by a routine of the program's. Each
//! makes the ROM's own calls in its order [read out: Palm III ROM 3.0
//! +$3024C to +$31686; measured: case:exgdb].

use super::streams::{
    DM_CLOSE_DATABASE, DM_CREATE_DATABASE, DM_DATABASE_INFO, DM_DELETE_DATABASE, DM_FIND_DATABASE,
    DM_GET_LAST_ERR, DM_NEW_RECORD, DM_OPEN_DATABASE, DM_QUERY_RECORD, DM_RELEASE_RECORD,
    DM_RESIZE_RECORD, DM_SET_DATABASE_INFO, DM_WRITE, Done, MEM_CHUNK_FREE, pushed,
};
use super::{Answer, Engine, Stop, fault};

const DM_RECORD_INFO: u16 = 0xA050;
const DM_SET_RECORD_INFO: u16 = 0xA051;
const DM_ATTACH_RECORD: u16 = 0xA052;
const DM_NEW_HANDLE: u16 = 0xA059;
const DM_RELEASE_RESOURCE: u16 = 0xA061;
const DM_RESIZE_RESOURCE: u16 = 0xA062;
const DM_RESOURCE_INFO: u16 = 0xA068;
const DM_NEW_RESOURCE: u16 = 0xA06C;
const DM_GET_RESOURCE_INDEX: u16 = 0xA06E;
const MEM_PTR_NEW: u16 = 0xA013;
const MEM_PTR_SIZE: u16 = 0xA016;
const MEM_HANDLE_TO_LOCAL_ID: u16 = 0xA020;
const MEM_HANDLE_LOCK: u16 = 0xA021;
const MEM_HANDLE_UNLOCK: u16 = 0xA022;
const MEM_HANDLE_FREE: u16 = 0xA02B;
const MEM_HANDLE_SIZE: u16 = 0xA02D;
const MEM_HANDLE_RESIZE: u16 = 0xA033;
const MEM_PTR_UNLOCK: u16 = 0xA035;
const MEM_LOCAL_ID_TO_LOCKED_PTR: u16 = 0xA036;

/// The header as it is read and written, short of the list's.
const HEADER: u32 = 72;
/// The most asked for at a time.
const PIECE: u32 = 1024;

// The header's fields.
const ATTRIBUTES: u32 = 32;
const VERSION: u32 = 34;
const CREATED: u32 = 36;
const MODIFIED: u32 = 40;
const BACKED_UP: u32 = 44;
const NUMBER: u32 = 48;
const INFORMATION: u32 = 52;
const SORT: u32 = 56;
const TYPE: u32 = 60;
const CREATOR: u32 = 64;

const RESOURCES: u16 = 1;
const RESET_AFTER: u16 = 0x20;
const DELETED: u16 = 0x80;

// What is on the stack while either runs, after the header.
const ENTRY: u32 = 72;
const SIZE: u32 = 84;
const WORD: u32 = 88;
const LONG: u32 = 92;
const ROOM: u32 = 96;

/// The value, or its error the routine's answer.
macro_rules! tried {
    ($done:expr) => {
        match $done? {
            Ok(value) => value,
            Err(error) => return Ok(Err(error)),
        }
    };
}

/// An image being read or written: the program's routine and what it is
/// given back, and the stack's room.
#[derive(Clone, Copy)]
struct Image {
    routine: u32,
    user: u32,
    card: u16,
    at: u32,
}

/// What a whole's pieces are read into, and made longer for.
#[derive(Clone, Copy)]
enum Growing {
    Information,
    Resource,
    Record { database: u32, index: u16 },
}

impl Engine {
    /// The system's routine asked for an error alone.
    fn image_asked(&mut self, selector: u16, arguments: &super::streams::Pushed) -> Done<()> {
        let error = self.ask(selector, arguments)?.0 as u16;
        Ok(if error == 0 { Ok(()) } else { Err(error) })
    }

    /// The system's routine asked for a handle or pointer, the Data
    /// Manager's last error where there is none.
    fn image_got(&mut self, selector: u16, arguments: &super::streams::Pushed) -> Done<u32> {
        let (_, got) = self.ask(selector, arguments)?;
        if got == 0 {
            return Ok(Err(self.ask(DM_GET_LAST_ERR, &pushed())?.0 as u16));
        }
        Ok(Ok(got))
    }

    /// The program's routine called for so many bytes: its error, and how
    /// many it says it did.
    fn image_moved(&mut self, image: Image, data: u32, size: u32) -> Result<(u16, u32), Stop> {
        self.write32(image.at + SIZE, size)?;
        let arguments = pushed().long(data).long(image.at + SIZE).long(image.user);
        let error = self.call_now(image.routine, &arguments.0)? as u16;
        Ok((error, self.read32(image.at + SIZE)?))
    }

    fn image_piece(&mut self, image: Image, data: u32, size: u32) -> Done<()> {
        let (error, _) = self.image_moved(image, data, size)?;
        Ok(if error == 0 { Ok(()) } else { Err(error) })
    }

    /// Room on the stack for as long as either runs.
    fn image_room(&mut self) -> Result<(u32, u32), Stop> {
        let sp = self.cpu.registers.sp();
        let at = (sp - ROOM) & !1;
        self.write(at, &[0; ROOM as usize])?;
        self.cpu.registers.set_sp(at);
        Ok((sp, at))
    }

    /// `Err ExgDBWrite(ExgDBWriteProcPtr writeProcP, void *userDataP, const
    /// char *nameP, LocalID dbID, UInt16 cardNo)`.
    pub(super) fn exg_db_write(&mut self) -> Answer {
        let (routine, user, name, id, card) = (
            self.arg32(0)?,
            self.arg32(4)?,
            self.arg32(8)?,
            self.arg32(12)?,
            self.arg16(16)?,
        );
        let (sp, at) = self.image_room()?;
        let image = Image {
            routine,
            user,
            card,
            at,
        };
        let error = self.image_written(image, name, id)?.err().unwrap_or(0);
        self.cpu.registers.set_sp(sp);
        self.answer_number(i32::from(error))
    }

    fn image_written(&mut self, image: Image, name: u32, id: u32) -> Done<()> {
        let mut id = id;
        if id == 0 {
            id = self
                .ask(DM_FIND_DATABASE, &pushed().word(image.card).long(name))?
                .0;
            if id == 0 {
                return Ok(Err(self.ask(DM_GET_LAST_ERR, &pushed())?.0 as u16));
            }
        }
        let database = tried!(self.image_got(
            DM_OPEN_DATABASE,
            &pushed().word(image.card).long(id).word(1)
        ));
        let done = self.image_of(image, id, database)?;
        self.ask(DM_CLOSE_DATABASE, &pushed().long(database))?;
        Ok(done)
    }

    /// A chunk's size by its local ID, nought of none.
    fn image_size(&mut self, image: Image, local: u32) -> Result<u32, Stop> {
        if local == 0 {
            return Ok(0);
        }
        let (_, chunk) = self.ask(
            MEM_LOCAL_ID_TO_LOCKED_PTR,
            &pushed().long(local).word(image.card),
        )?;
        let (size, _) = self.ask(MEM_PTR_SIZE, &pushed().long(chunk))?;
        self.ask(MEM_PTR_UNLOCK, &pushed().long(chunk))?;
        Ok(size)
    }

    /// A chunk written whole, by its local ID.
    fn image_put(&mut self, image: Image, local: u32) -> Done<()> {
        if local == 0 {
            return Ok(Ok(()));
        }
        let (_, chunk) = self.ask(
            MEM_LOCAL_ID_TO_LOCKED_PTR,
            &pushed().long(local).word(image.card),
        )?;
        let (size, _) = self.ask(MEM_PTR_SIZE, &pushed().long(chunk))?;
        let done = self.image_piece(image, chunk, size)?;
        self.ask(MEM_PTR_UNLOCK, &pushed().long(chunk))?;
        Ok(done)
    }

    /// The header, the list in one, two bytes of nought, the information
    /// blocks and each entry's. The sorting's place is told by the other
    /// block's: with it alone, it is written and the header has no word of
    /// it. The records' unique IDs are not theirs but counted from one.
    fn image_of(&mut self, image: Image, id: u32, database: u32) -> Done<()> {
        let at = image.at;
        let arguments = pushed()
            .word(image.card)
            .long(id)
            .long(at)
            .long(at + ATTRIBUTES)
            .long(at + VERSION);
        let arguments = arguments
            .long(at + CREATED)
            .long(at + MODIFIED)
            .long(at + BACKED_UP)
            .long(at + NUMBER);
        let arguments = arguments
            .long(at + INFORMATION)
            .long(at + SORT)
            .long(at + TYPE)
            .long(at + CREATOR);
        tried!(self.image_asked(DM_DATABASE_INFO, &arguments));
        let attributes = self.read16(at + ATTRIBUTES)?;
        let resources = attributes & RESOURCES != 0;
        let (count, _) = self.ask(super::streams::DM_NUM_RECORDS, &pushed().long(database))?;
        let count = count as u16;
        let entry = if resources { 10 } else { 8 };
        let mut offset = HEADER + 6 + u32::from(count) * entry + 2;
        self.write16(at + ATTRIBUTES, attributes & 0x7FFF)?;
        let blocks = if resources {
            [0; 2]
        } else {
            [self.read32(at + INFORMATION)?, self.read32(at + SORT)?]
        };
        let sizes = [
            self.image_size(image, blocks[0])?,
            self.image_size(image, blocks[1])?,
        ];
        let information = if blocks[0] == 0 { 0 } else { offset };
        let sort = if blocks[1] == 0 || information + sizes[0] == 0 {
            0
        } else {
            information + sizes[0]
        };
        self.write32(at + INFORMATION, information)?;
        self.write32(at + SORT, sort)?;
        offset += sizes[0] + sizes[1];
        tried!(self.image_piece(image, at, HEADER));

        self.write32(at + ENTRY, 0)?;
        self.write16(at + ENTRY + 4, count)?;
        tried!(self.image_piece(image, at + ENTRY, 6));
        for index in 0..count {
            let local = if resources {
                let arguments = pushed()
                    .long(database)
                    .word(index)
                    .long(at + ENTRY)
                    .long(at + ENTRY + 4);
                tried!(self.image_asked(DM_RESOURCE_INFO, &arguments.long(at + LONG)));
                self.write32(at + ENTRY + 6, offset)?;
                self.read32(at + LONG)?
            } else {
                let arguments = pushed()
                    .long(database)
                    .word(index)
                    .long(at + WORD)
                    .long(0)
                    .long(at + LONG);
                tried!(self.image_asked(DM_RECORD_INFO, &arguments));
                let attributes = u32::from(self.read16(at + WORD)?);
                self.write32(at + ENTRY, offset)?;
                self.write32(at + ENTRY + 4, (attributes << 24) | (u32::from(index) + 1))?;
                self.read32(at + LONG)?
            };
            let size = self.image_size(image, local)?;
            tried!(self.image_piece(image, at + ENTRY, entry));
            offset += size;
        }
        self.write16(at + WORD, 0)?;
        tried!(self.image_piece(image, at + WORD, 2));
        tried!(self.image_put(image, blocks[0]));
        tried!(self.image_put(image, blocks[1]));
        for index in 0..count {
            let arguments = pushed()
                .long(database)
                .word(index)
                .long(0)
                .long(0)
                .long(at + LONG);
            let selector = if resources {
                DM_RESOURCE_INFO
            } else {
                DM_RECORD_INFO
            };
            tried!(self.image_asked(selector, &arguments));
            let local = self.read32(at + LONG)?;
            tried!(self.image_put(image, local));
        }
        Ok(Ok(()))
    }

    /// `Err ExgDBRead(ExgDBReadProcPtr readProcP, ExgDBDeleteProcPtr
    /// deleteProcP, void *userDataP, LocalID *dbIDP, UInt16 cardNo, Boolean
    /// *needResetP, Boolean keepDates)`: with an error, what was made of
    /// the database is deleted, though the one it was to replace is gone.
    pub(super) fn exg_db_read(&mut self) -> Answer {
        let (routine, delete, user, id_at) = (
            self.arg32(0)?,
            self.arg32(4)?,
            self.arg32(8)?,
            self.arg32(12)?,
        );
        let (card, reset_at, keep) = (self.arg16(16)?, self.arg32(18)?, self.arg16(22)? >> 8 != 0);
        let (sp, at) = self.image_room()?;
        let image = Image {
            routine,
            user,
            card,
            at,
        };
        let (_, buffer) = self.ask(MEM_PTR_NEW, &pushed().long(PIECE))?;
        if buffer == 0 {
            return fault("ExgDBRead with no room for its buffer: not measured");
        }
        let (mut id, mut database) = (0, 0);
        let done = self.image_read(image, delete, keep, buffer, (&mut id, &mut database))?;
        if database != 0 {
            self.ask(DM_CLOSE_DATABASE, &pushed().long(database))?;
        }
        let mut reset = self.read16(at + ATTRIBUTES)? & RESET_AFTER != 0;
        if done.is_err() && id != 0 {
            self.ask(DM_DELETE_DATABASE, &pushed().word(card).long(id))?;
            id = 0;
        }
        if done == Ok(false) {
            // The one there is kept, and the buffer never freed.
            (id, reset) = (0, false);
        } else {
            self.ask(MEM_CHUNK_FREE, &pushed().long(buffer))?;
        }
        self.write32(id_at, id)?;
        if reset_at != 0 {
            self.write(reset_at, &[u8::from(reset)])?;
        }
        self.cpu.registers.set_sp(sp);
        self.answer_number(i32::from(done.err().unwrap_or(0)))
    }

    /// The image read: false where the program would keep the one there.
    fn image_read(
        &mut self,
        image: Image,
        delete: u32,
        keep: bool,
        buffer: u32,
        (id, database): (&mut u32, &mut u32),
    ) -> Done<bool> {
        let (at, card) = (image.at, image.card);
        tried!(self.image_piece(image, at, HEADER));
        let mut length = 0;
        while length < HEADER && self.byte(at + length)? != 0 {
            length += 1;
        }
        if length >= 32 {
            return Ok(Err(521));
        }
        *id = self.ask(DM_FIND_DATABASE, &pushed().word(card).long(at))?.0;
        if *id != 0 {
            if delete == 0 {
                tried!(self.image_asked(DM_DELETE_DATABASE, &pushed().word(card).long(*id)));
            } else {
                let arguments = pushed()
                    .long(at)
                    .word(self.read16(at + VERSION)?)
                    .word(card);
                let gone = self.call_now(delete, &arguments.long(*id).long(image.user).0)?;
                if gone as u8 == 0 {
                    return Ok(Ok(false));
                }
            }
        }
        let resources = self.read16(at + ATTRIBUTES)? & RESOURCES;
        let arguments = pushed()
            .word(card)
            .long(at)
            .long(self.read32(at + CREATOR)?);
        let arguments = arguments
            .long(self.read32(at + TYPE)?)
            .byte(resources as u8);
        tried!(self.image_asked(DM_CREATE_DATABASE, &arguments));
        *id = self.ask(DM_FIND_DATABASE, &pushed().word(card).long(at))?.0;
        if *id == 0 {
            return Ok(Err(self.ask(DM_GET_LAST_ERR, &pushed())?.0 as u16));
        }
        if !keep {
            self.write(at + CREATED, &[0; 12])?;
        }
        let arguments = pushed()
            .word(card)
            .long(*id)
            .long(0)
            .long(at + ATTRIBUTES)
            .long(at + VERSION);
        let arguments = arguments
            .long(at + CREATED)
            .long(at + MODIFIED)
            .long(at + BACKED_UP)
            .long(at + NUMBER);
        tried!(self.image_asked(
            DM_SET_DATABASE_INFO,
            &arguments.long(0).long(0).long(at + TYPE).long(at + CREATOR)
        ));
        *database =
            tried!(self.image_got(DM_OPEN_DATABASE, &pushed().word(card).long(*id).word(3)));
        tried!(self.image_body(image, *id, *database, resources != 0, buffer));
        Ok(Ok(true))
    }

    /// What is after the header: the lists, the gap, the information
    /// blocks and the entries', each as long as to the next one's place,
    /// the last to the end; the places are never gone to.
    fn image_body(
        &mut self,
        image: Image,
        id: u32,
        database: u32,
        resources: bool,
        buffer: u32,
    ) -> Done<()> {
        let at = image.at;
        let (mut first, mut index, mut total) = (0, 0, 0u16);
        loop {
            tried!(self.image_piece(image, at + ENTRY, 6));
            let (next, count) = (self.read32(at + ENTRY)?, self.read16(at + ENTRY + 4)?);
            total = total.wrapping_add(count);
            if count > 0 {
                first = tried!(self.image_list(image, database, resources, count, &mut index));
            }
            if next == 0 {
                break;
            }
        }
        tried!(self.image_piece(image, at + WORD, 2));
        let (information, sort) = (self.read32(at + INFORMATION)?, self.read32(at + SORT)?);
        let to_first = (total != 0).then_some(first);
        for (place, next) in [
            (information, if sort != 0 { Some(sort) } else { to_first }),
            (sort, to_first),
        ] {
            if place == 0 {
                continue;
            }
            let size = next.map_or(1, |next| next.wrapping_sub(place) & 0xFFFF);
            let mut handle =
                tried!(self.image_got(DM_NEW_HANDLE, &pushed().long(database).long(size)));
            let done = if next.is_some() {
                self.image_filled(image, handle, buffer)?
            } else {
                self.image_rest(image, &mut handle, buffer, Growing::Information)?
            };
            if done.is_err() {
                self.ask(MEM_HANDLE_FREE, &pushed().long(handle))?;
                return Ok(done);
            }
            let (local, _) = self.ask(MEM_HANDLE_TO_LOCAL_ID, &pushed().long(handle))?;
            self.write32(at + LONG, local)?;
            let slots = if place == information {
                [at + LONG, 0]
            } else {
                [0, at + LONG]
            };
            let arguments = pushed()
                .word(image.card)
                .long(id)
                .long(0)
                .long(0)
                .long(0)
                .long(0)
                .long(0)
                .long(0)
                .long(0);
            self.ask(
                DM_SET_DATABASE_INFO,
                &arguments.long(slots[0]).long(slots[1]).long(0).long(0),
            )?;
        }
        for index in 0..total {
            let mut handle = if resources {
                tried!(self.image_got(DM_GET_RESOURCE_INDEX, &pushed().long(database).word(index)))
            } else {
                tried!(self.image_record(image, database, index))
            };
            if handle == 0 {
                continue;
            }
            let done = if index < total - 1 {
                self.image_filled(image, handle, buffer)?
            } else {
                let growing = if resources {
                    Growing::Resource
                } else {
                    Growing::Record { database, index }
                };
                self.image_rest(image, &mut handle, buffer, growing)?
            };
            if resources && handle != 0 {
                self.ask(DM_RELEASE_RESOURCE, &pushed().long(handle))?;
            }
            tried!(Ok::<_, Stop>(done));
        }
        Ok(Ok(()))
    }

    /// A record's handle, one archived too: its deletion taken away while
    /// it is asked for.
    fn image_record(&mut self, image: Image, database: u32, index: u16) -> Done<u32> {
        let at = image.at;
        let arguments = pushed()
            .long(database)
            .word(index)
            .long(at + WORD)
            .long(0)
            .long(at + LONG);
        tried!(self.image_asked(DM_RECORD_INFO, &arguments));
        let attributes = self.read16(at + WORD)?;
        let archived = attributes & DELETED != 0 && self.read32(at + LONG)? != 0;
        let set = pushed().long(database).word(index).long(at + WORD).long(0);
        if archived {
            self.write16(at + WORD, attributes & !DELETED)?;
            tried!(self.image_asked(DM_SET_RECORD_INFO, &set));
        }
        let (_, handle) = self.ask(DM_QUERY_RECORD, &pushed().long(database).word(index))?;
        if archived {
            self.write16(at + WORD, attributes)?;
            tried!(self.image_asked(DM_SET_RECORD_INFO, &set));
        }
        Ok(Ok(handle))
    }

    /// One list's entries, each made as long as from its place to the
    /// next's, the last of one byte: the first one's place.
    fn image_list(
        &mut self,
        image: Image,
        database: u32,
        resources: bool,
        count: u16,
        index: &mut u16,
    ) -> Done<u32> {
        let (size, place) = if resources { (10, 6) } else { (8, 0) };
        let entry = image.at + ENTRY;
        tried!(self.image_piece(image, entry, size));
        let first = self.read32(entry + place)?;
        let mut from = first;
        for left in (0..count).rev() {
            let (kind, number) = (self.read32(entry)?, self.read16(entry + 4)?);
            let tail = self.read32(entry + 4)?;
            let long = if left == 0 {
                1
            } else {
                tried!(self.image_piece(image, entry, size));
                let next = self.read32(entry + place)?;
                let long = next.wrapping_sub(from);
                from = next;
                long
            };
            if resources {
                let arguments = pushed().long(database).long(kind).word(number).long(long);
                let handle = tried!(self.image_got(DM_NEW_RESOURCE, &arguments));
                tried!(self.image_asked(DM_RELEASE_RESOURCE, &pushed().long(handle)));
                continue;
            }
            let at = image.at + WORD;
            self.write16(at, *index)?;
            if long == 0 {
                tried!(self.image_asked(
                    DM_ATTACH_RECORD,
                    &pushed().long(database).long(at).long(0).long(0)
                ));
            } else {
                tried!(self.image_got(DM_NEW_RECORD, &pushed().long(database).long(at).long(long)));
            }
            let made = self.read16(at)?;
            self.write16(at, (tail >> 24) as u16)?;
            self.write32(image.at + LONG, tail & 0x00FF_FFFF)?;
            let arguments = pushed()
                .long(database)
                .word(made)
                .long(at)
                .long(image.at + LONG);
            tried!(self.image_asked(DM_SET_RECORD_INFO, &arguments));
            tried!(self.image_asked(
                DM_RELEASE_RECORD,
                &pushed().long(database).word(made).byte(0)
            ));
            *index = made.wrapping_add(1);
        }
        Ok(Ok(first))
    }

    /// A chunk filled, a piece at a time: one that fits a piece asked for
    /// once, whatever comes.
    fn image_filled(&mut self, image: Image, handle: u32, buffer: u32) -> Done<()> {
        let (_, chunk) = self.ask(MEM_HANDLE_LOCK, &pushed().long(handle))?;
        let (size, _) = self.ask(MEM_HANDLE_SIZE, &pushed().long(handle))?;
        let mut done = 0;
        let filled = loop {
            let (error, got) = self.image_moved(image, buffer, (size - done).min(PIECE))?;
            if error != 0 {
                break Err(error);
            }
            let written = self.image_asked(
                DM_WRITE,
                &pushed().long(chunk).long(done).long(buffer).long(got),
            )?;
            done += got;
            if written.is_err() || done == size || size <= PIECE {
                break written;
            }
            if got == 0 {
                return fault(
                    "ExgDBRead of an image that ends in a long record: the device asks for ever",
                );
            }
        };
        self.ask(MEM_HANDLE_UNLOCK, &pushed().long(handle))?;
        Ok(filled)
    }

    /// The last of the image into a chunk made longer for each piece,
    /// until none comes; that one's error is the answer.
    fn image_rest(
        &mut self,
        image: Image,
        handle: &mut u32,
        buffer: u32,
        growing: Growing,
    ) -> Done<()> {
        let mut done = 0;
        loop {
            let (error, got) = self.image_moved(image, buffer, PIECE)?;
            if got == 0 {
                return Ok(if error == 0 { Ok(()) } else { Err(error) });
            }
            let size = done + got;
            match growing {
                Growing::Information => {
                    // Without room to grow where it is, the ROM makes
                    // another: ours moves it.
                    tried!(self.image_asked(MEM_HANDLE_RESIZE, &pushed().long(*handle).long(size)));
                }
                Growing::Resource => {
                    *handle = tried!(
                        self.image_got(DM_RESIZE_RESOURCE, &pushed().long(*handle).long(size))
                    );
                }
                Growing::Record { database, index } => {
                    let arguments = pushed().long(database).word(index).long(size);
                    *handle = tried!(self.image_got(DM_RESIZE_RECORD, &arguments));
                }
            }
            let (_, chunk) = self.ask(MEM_HANDLE_LOCK, &pushed().long(*handle))?;
            tried!(self.image_asked(
                DM_WRITE,
                &pushed().long(chunk).long(done).long(buffer).long(got)
            ));
            self.ask(MEM_HANDLE_UNLOCK, &pushed().long(*handle))?;
            done = size;
        }
    }
}
