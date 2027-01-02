//! The Data Manager, for databases a program makes, as `datamgr` recorded
//! it: records made, written, moved, resized, deleted and removed.
//!
//! A record's chunk is a chunk by handle in the storage heap (`memory`).
//! What is not the reference's yet, and says so: the database is not in a
//! storage heap's directory (no `LocalID` is an address), no date is kept,
//! and nothing of a database outlives the run.

// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use std::collections::BTreeMap;

use super::memory::STORAGE_HEAP;
use super::{Answer, Engine, Stop, fatal, fault};

/// `memErrInvalidParam`, of more than a chunk holds [measured:
/// case:refused].
/// What `DmFindSortPosition` spends on each record it compares: its handle
/// found and locked, and the last one's let go of (PIMC, 1,239 calls traced:
/// two compared, 25,905 to 27,056, and three, 38,502 to 39,653).
const COMPARED: u64 = 12_450;
const ERR_CHUNK_SIZE: u32 = 0x0103;
/// `dmErrMemError`.
const ERR_MEMORY: u32 = 0x0201;

/// The Data Manager's errors [measured: case:datamgr].
const ERR_DATABASE_OPEN: u32 = 0x0205;
const ERR_CANT_OPEN: u32 = 0x0206;
const ERR_CANT_FIND: u32 = 0x0207;
const ERR_OPEN_FOR_WRITES: u32 = 0x0216;
/// `dmErrReadOnly` [measured: case:romopened].
const ERR_READ_ONLY: u32 = 0x0204;
const ERR_ROM_BASED: u32 = 0x020E;
const ERR_PROTECTED: u32 = 0x021B;
/// Where the system keeps the handle of the databases protected, nil for
/// none [read out: Palm III ROM 3.0 +$EE54].
const PROTECTED: u32 = 0x28A;
/// `dmErrResourceNotFound`.
pub(super) const ERR_RESOURCE_NOT_FOUND: u32 = 0x0210;
const ERR_UNIQUE_ID_NOT_FOUND: u32 = 0x0218;
const ERR_ALREADY_EXISTS: u32 = 0x0219;
const ERR_INVALID_NAME: u32 = 0x021A;
const ERR_SEEK_FAILED: u32 = 0x0215;
const ERR_RECORD_DELETED: u32 = 0x020A;
const ERR_INDEX_OUT_OF_RANGE: u32 = 0x0202;

/// A database's header attributes while it is open.
const OPEN: u16 = 0x8000;
/// `dmHdrAttrReadOnly`.
const READ_ONLY: u16 = 0x0002;
/// A record's attributes.
const DELETE: u8 = 0x80;
const DIRTY: u8 = 0x40;
/// `dmModeReadWrite`.
const READ_WRITE: u16 = 0x0003;
/// A database's attribute that it is of resources.
const RESOURCE_DATABASE: u16 = 0x0001;
const BUSY: u8 = 0x20;
const SECRET: u8 = 0x10;
const CATEGORY: u8 = 0x0F;
/// `dmModeShowSecret`.
const SHOW_SECRET: u16 = 0x0010;
/// `dmAllCategories`.
pub(super) const ALL_CATEGORIES: u16 = 0xFF;
/// The longest name, its terminator counted.
const NAME: usize = 32;
/// Where the record IDs of a database the reset made begin: on the
/// reference the low twelve bits are 1 and the rest is drawn as it is made
/// (`first_id`), here one for all.
const FIRST_ID: u32 = 0x0000_1001;

/// The most records `DmQuickSort` sorts by insertion, a whole database or
/// a part of one [measured: case:quicksort2, of twelve and of thirteen].
const INSERTION_MOST: usize = 12;

/// A sort's comparator, its `other`, the app info, whether `DmQuickSort`'s
/// and the changes counted.
struct Sorting {
    compare: u32,
    other: u16,
    app_info: u32,
    quick: bool,
    changes: u32,
}

#[derive(Debug, Clone)]
struct Record {
    attributes: u8,
    unique: u32,
    /// Its chunk's handle; none once it is deleted.
    handle: Option<u32>,
}

/// A database the reset makes of resources: its header's name, type and
/// creator, attributes, version, modification number and dates, whether
/// the system keeps it open, and its resources' types, IDs and bytes.
pub(super) struct Made<'a> {
    pub(super) name: &'a [u8],
    pub(super) kinds: (u32, u32),
    pub(super) attributes: u16,
    pub(super) version: u16,
    pub(super) modification: u32,
    pub(super) dates: [u32; 3],
    pub(super) kept_open: bool,
    pub(super) resources: Vec<(u32, u16, Vec<u8>)>,
}

/// A resource of a database in RAM: its type, ID and handle.
#[derive(Debug, Clone)]
struct Resource {
    kind: u32,
    id: u16,
    handle: u32,
}

#[derive(Debug, Clone)]
struct Database {
    id: u32,
    name: Vec<u8>,
    creator: u32,
    kind: u32,
    modification: u32,
    records: Vec<Record>,
    opens: u16,
    next_id: u32,
    /// The app info's handle, if it has one.
    app_info: Option<u32>,
    /// The sort info's, likewise.
    sort_info: Option<u32>,
    /// The header's attributes, but for open, and version, as
    /// `DmSetDatabaseInfo` leaves them.
    attributes: u16,
    version: u16,
    /// Created, modified and backed up, as `DmDatabaseInfo` gives them:
    /// nought but for those the reset makes.
    dates: [u32; 3],
    /// A database of resources': its resources, in order.
    resources: Vec<Resource>,
    /// Made by a program, its header in the storage heap counted
    /// (`header_bytes`); the reset's are of what the heap held at the
    /// start.
    program_made: bool,
    /// The bytes its record or resource list held when the reset made it,
    /// counted in what the heap held at the start (`header_bytes`).
    baseline: u32,
    /// Made by a program, its header's chunk in the storage heap: 80 bytes
    /// and its list's entries (`place_headers`).
    header: Option<u32>,
}

/// The databases made, and those open.
#[derive(Debug, Default)]
pub(super) struct DataManager {
    databases: Vec<Database>,
    /// An open database's reference: its database's ID, and the mode.
    open: BTreeMap<u32, (u32, u16)>,
    /// What the references closed were of.
    closed: BTreeMap<u32, (u32, u16)>,
    /// The modification number of each when it was opened, by reference.
    numbers: BTreeMap<u32, u32>,
    made: u32,
    last_error: u32,
    /// Chunks of the storage heap of no record: made by `DmNewHandle`,
    /// detached, or given back by an attach. They can be written as a
    /// record's.
    loose: Vec<u32>,
    /// The ROM's databases open, by reference: a program's own, opened
    /// for its resources.
    rom_open: BTreeMap<u32, u32>,
    /// Whether the program installed has been deleted.
    pub(super) own_deleted: bool,
    /// The mode each of them was opened in: to write only where it was
    /// open already.
    rom_modes: BTreeMap<u32, u16>,
    /// What the system keeps of each open database, by reference: the
    /// database and its chunks.
    kept: BTreeMap<u32, (u32, Vec<u32>)>,
    /// Every database open, by reference, in the order opened: the last
    /// is where `DmGet1Resource` looks.
    pub(super) order: Vec<u32>,
    /// Those open before the program opens any, once asked of: its own,
    /// and the two the system keeps, by reference, and their modes.
    before: Vec<(u32, u16)>,
}

/// A local ID of nought made a chunk's, as a deleted record's and the app
/// info of a database with none are [measured: case:pastends].
fn no_chunk() -> Answer {
    fatal("MemoryMgrNew.c", 2894, "Nill ID")
}

/// The same of one made a locked chunk's, as a database's header is
/// [measured: case:pastcalls].
fn no_header<T>() -> Result<T, Stop> {
    Err(Stop::Fatal { file: "MemoryMgrNew.c", line: 3009, message: "Nill ID" })
}

impl Engine {
    /// Whether a database in RAM is of that type and creator.
    pub(super) fn ram_database_of(&self, kind: u32, creator: u32) -> bool {
        self.dm
            .databases
            .iter()
            .any(|database| database.kind == kind && database.creator == creator)
    }

    /// The ROM's database a reference opened, if one of them.
    pub(super) fn rom_opened(&self, reference: u32) -> Option<u32> {
        self.dm.rom_open.get(&reference).copied()
    }

    fn dm_error(&mut self, err: u32) -> Answer {
        if err != 0 {
            self.dm.last_error = err;
        }
        self.cpu.registers.d[0] = err;
        Ok(())
    }

    fn database(&mut self, id: u32) -> Option<&mut Database> {
        self.dm
            .databases
            .iter_mut()
            .find(|database| database.id == id)
    }

    /// The database an open reference is of, and the mode it was opened in.
    /// One closed is read all the same while its chunk, freed, still holds
    /// what it did: Jail's records are, and To Do Plus asks of it, as each
    /// is left [measured: case:corpus/jail12again,
    /// case:corpus/todoplusagain].
    fn opened(&mut self, reference: u32) -> Result<(&mut Database, u16), Stop> {
        let closed = if self.is_chunk(reference) { None } else { self.dm.closed.get(&reference) };
        let found = self.dm.open.get(&reference).or(closed).copied();
        match found.and_then(|(id, mode)| Some((self.database(id)?, mode))) {
            Some(opened) => Ok(opened),
            None => fault(format!("{reference:08x} is no open database")),
        }
    }

    /// A change to a database's records while nothing has it open to write:
    /// fatal on the device, each call in its own words. It is the
    /// database's openings that are asked, not the one given [read out:
    /// Palm III ROM 3.0 +$11232, +$F406; measured: case:unrun2#to read].
    fn records_writable(&mut self, reference: u32, line: u16, message: &'static str) -> Answer {
        if self.written_by_any(reference)? { Ok(()) } else { fatal("DataMgr.c", line, message) }
    }

    /// Whether the database of an open reference is open to write, by it or
    /// by another.
    fn written_by_any(&mut self, reference: u32) -> Result<bool, Stop> {
        const WRITE: u16 = 0x0002;
        let (database, mode) = self.opened(reference)?;
        let id = database.id;
        Ok(mode & WRITE != 0 || self.dm.open.values().any(|&(held, mode)| held == id && mode & WRITE != 0))
    }

    /// The database and index of a record asked of, which must be there:
    /// past the end is a fatal error on the reference
    /// [seen: "DataMgr.c, Line:6503, Index out of range"].
    fn record(&mut self, reference: u32, index: u16) -> Result<(&mut Database, usize), Stop> {
        let (database, _) = self.opened(reference)?;
        let index = usize::from(index);
        if index >= database.records.len() {
            return fatal("DataMgr.c", 6503, "Index out of range");
        }
        Ok((database, index))
    }

    // --- databases -------------------------------------------------------

    /// The databases the program has made and not deleted, for what making
    /// and deleting one costs (`cost.rs`).
    /// How many databases the program made before the one of this name,
    /// where it made that one.
    pub(super) fn made_before(&self, name: &[u8]) -> Option<f64> {
        let at = self.dm.databases.iter().position(|database| database.name == name)?;
        if !self.dm.databases[at].program_made {
            return None;
        }
        let before = self.dm.databases[..at].iter().filter(|database| database.program_made).count();
        Some(f64::from(u32::try_from(before).unwrap_or(u32::MAX)))
    }

    /// How many programs are installed beside the one that runs.
    pub(super) fn made_programs(&self) -> f64 {
        let programs = self.dm.databases.iter().filter(|held| held.program_made && held.kind == u32::from_be_bytes(*b"appl"));
        f64::from(u32::try_from(programs.count()).unwrap_or(u32::MAX))
    }

    /// What looking for a `pref` 0 and a `code` 1 costs as each of them is
    /// launched, as `launch_cost` has it.
    pub(super) fn made_programs_searched(&self) -> f64 {
        let place = |held: &Database, kind: [u8; 4], id: u16| {
            let kind = u32::from_be_bytes(kind);
            held.resources.iter().position(|resource| resource.kind == kind && resource.id == id)
        };
        let programs = self.dm.databases.iter().filter(|held| held.program_made && held.kind == u32::from_be_bytes(*b"appl"));
        programs
            .map(|held| {
                let all = held.resources.len();
                let (pref, code) = (place(held, *b"pref", 0), place(held, *b"code", 1));
                super::cost::searched(pref.unwrap_or(all) + code.unwrap_or(all), pref.is_some())
            })
            .sum()
    }

    pub(super) fn made_databases(&self) -> f64 {
        let made = self.dm.databases.iter().filter(|database| database.program_made).count();
        f64::from(u32::try_from(made).unwrap_or(u32::MAX))
    }

    /// The letters a name begins with as each database made does, in all.
    pub(super) fn letters_shared(&self, name: &[u8]) -> f64 {
        let made = self.dm.databases.iter().filter(|database| database.program_made);
        let shared: usize =
            made.map(|database| database.name.iter().zip(name).take_while(|(one, other)| one == other).count()).sum();
        f64::from(u32::try_from(shared).unwrap_or(u32::MAX))
    }

    /// The first record's ID of a database made now: a number of
    /// `SysRandom`'s, the ticks and the seconds, one against the other,
    /// its low twelve bits over twelve of noughts, and one more; drawn
    /// again where they come to nought or one [read out: +$DDE0 to +$DE1E;
    /// measured: case:randomcreate, case:installeddb].
    fn first_id(&mut self) -> u32 {
        loop {
            let seed = self.random_drawn(0) ^ self.events.ticks ^ self.seconds_now();
            if seed > 1 {
                return (seed << 12 & 0x00FF_F000) + 1;
            }
        }
    }

    /// `Err DmCreateDatabase(UInt16 cardNo, const Char *nameP, UInt32
    /// creator, UInt32 type, Boolean resDB)`: created and modified now,
    /// never backed up [measured: case:createdates, Alog's own read so].
    pub(super) fn dm_create_database(&mut self) -> Answer {
        let name = self.string(self.arg32(2)?)?;
        let (creator, kind) = (self.arg32(6)?, self.arg32(10)?);
        // Of resources, its attribute so and none in it [measured:
        // case:dbheap].
        let resources = self.byte(self.cpu.registers.sp() + 14)? != 0;
        // [read out: Palm III ROM 3.0 +$DCFC; measured: case:exgdb]
        if name.is_empty() || name.len() >= NAME {
            return self.dm_error(ERR_INVALID_NAME);
        }
        if self
            .dm
            .databases
            .iter()
            .any(|database| database.name == name)
        {
            return self.dm_error(ERR_ALREADY_EXISTS);
        }
        // Its header's chunk is made first: no room, no number drawn [read
        // out: +$DD6C; measured: case:unrun6#full].
        let Some(header) = self.new_header_chunk(80, false) else {
            return self.dm_error(ERR_MEMORY);
        };
        let next_id = self.first_id();
        self.dm.made += 1;
        let id = self.dm.made * 2;
        let now = self.seconds_now();
        let database = Database {
            id,
            name,
            creator,
            kind,
            modification: 0,
            records: Vec::new(),
            opens: 0,
            next_id,
            app_info: None,
            sort_info: None,
            attributes: if resources { RESOURCE_DATABASE } else { 0 },
            version: 0,
            dates: [now, now, 0],
            resources: Vec::new(),
            program_made: true,
            baseline: 0,
            header: Some(header),
        };
        self.dm.databases.push(database);
        self.dm_error(0)
    }

    /// `Err DmCreateDatabaseFromImage(MemPtr bufferP)`: a database made of
    /// a file's bytes in a chunk [read out: Palm III ROM 3.0 +$DF80;
    /// measured: case:dbimage]. Its header is the image's, but the open
    /// attribute and the ID seed, which is a new database's; modified now
    /// where it has application information, else when the image says.
    /// The records are as their entries have them, dirty and not busy, an
    /// empty one left out. The application information ends where the sort
    /// information or the first entry begins. One read-only cannot be
    /// opened to be filled, and stays, empty. The name or its length
    /// refused leaves the last error as it was.
    pub(super) fn dm_create_database_from_image(&mut self) -> Answer {
        const ENTRIES: u32 = 78;
        let image = self.arg32(0)?;
        self.mem_ptr_size()?;
        let end = self.cpu.registers.d[0];
        let name = self.string(image)?;
        if name.is_empty() || name.len() >= NAME {
            return self.answer_number(ERR_INVALID_NAME as i32);
        }
        if self.dm.databases.iter().any(|database| database.name == name) {
            return self.answer_number(ERR_ALREADY_EXISTS as i32);
        }
        let next_id = self.first_id();
        self.dm.made += 1;
        let attributes = self.read16(image + 32)? & !OPEN;
        let mut database = Database {
            id: self.dm.made * 2,
            name,
            creator: self.read32(image + 64)?,
            kind: self.read32(image + 60)?,
            modification: self.read32(image + 48)?,
            records: Vec::new(),
            opens: 0,
            next_id,
            app_info: None,
            sort_info: None,
            attributes,
            version: self.read16(image + 34)?,
            dates: [self.read32(image + 36)?, self.read32(image + 40)?, self.read32(image + 44)?],
            resources: Vec::new(),
            program_made: true,
            baseline: 0,
            header: None,
        };
        if attributes & READ_ONLY != 0 {
            self.dm.databases.push(database);
            return self.dm_error(ERR_CANT_OPEN);
        }
        let count = u32::from(self.read16(image + 76)?);
        let resources = attributes & RESOURCE_DATABASE != 0;
        let (size, place) = if resources { (10, 6) } else { (8, 0) };
        let entry = |index: u32| image + ENTRIES + index * size;
        let information = self.read32(image + 52)?;
        if !resources && information != 0 {
            let sort = self.read32(image + 56)?;
            let after = if sort == 0 { self.read32(entry(0))? } else { sort };
            database.app_info = Some(self.image_chunk(image, information, after)?);
            database.dates[1] = self.seconds_now();
        }
        for index in 0..count {
            let from = self.read32(entry(index) + place)?;
            let until = if index + 1 < count { self.read32(entry(index + 1) + place)? } else { end };
            if resources {
                database.resources.push(Resource {
                    kind: self.read32(entry(index))?,
                    id: self.read16(entry(index) + 4)?,
                    handle: self.image_chunk(image, from, until)?,
                });
            } else if from != until {
                let word = self.read32(entry(index) + 4)?;
                database.records.push(Record {
                    attributes: word.to_be_bytes()[0] & !BUSY | DIRTY,
                    unique: word & 0x00FF_FFFF,
                    handle: Some(self.image_chunk(image, from, until)?),
                });
            }
        }
        self.dm.databases.push(database);
        // Opened as it is filled, and the last error gone with that [read
        // out: +$E032; measured: case:dbimage].
        self.dm.last_error = 0;
        self.dm_error(0)
    }

    /// The bytes of an image from one offset to another, in a chunk of the
    /// storage heap's.
    fn image_chunk(&mut self, image: u32, from: u32, until: u32) -> Result<u32, Stop> {
        let Some(size) = until.checked_sub(from).filter(|&size| size > 0) else {
            return fault("an image whose entries are out of order or empty: not measured");
        };
        let bytes = (0..size)
            .map(|index| self.byte(image + from + index))
            .collect::<Result<Vec<_>, _>>()?;
        self.installed_chunk(&bytes)
    }

    /// `LocalID DmFindDatabase(UInt16 cardNo, const Char *nameP)`: nought,
    /// and the last error `dmErrCantFind`, where there is none.
    pub(super) fn dm_find_database(&mut self) -> Answer {
        // None on a card that is not there [measured: case:cardinfo].
        if self.arg16(0)? != 0 {
            self.dm.last_error = ERR_CANT_FIND;
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        let name = self.string(self.arg32(2)?)?;
        let found = self
            .dm
            .databases
            .iter()
            .find(|database| database.name == name)
            .map(|database| database.id);
        let found = match found {
            Some(id) => Some(id),
            None => match self.default_database(|header| header.name == name)? {
                Some(id) => Some(id),
                None if name == super::sounds::MIDI_DATABASE => self.midi_sounds()?,
                None => None,
            },
        }
        .or_else(|| self.rom_database_named(&name))
        // The probe's own, by its name [measured: case:deleteself].
        .or_else(|| (name == self.own.0.name).then_some(super::launched::SELF));
        // The last error, nought where found [read out: +$EA84; measured:
        // case:lasterr2].
        self.dm.last_error = if found.is_none() { ERR_CANT_FIND } else { 0 };
        // Its cost: of a database the program made, 146,350 clocks and
        // 10,600 for each it made before; of a name none has, 303,000 and
        // 10,600 for each it has made (none, ten and twenty made,
        // case:trapcost21, as DietLog finds its own at launch). Of a
        // program of the ROM, whose databases are looked through after
        // memory's twelve and those made: 147,600 and 5,570 for each of
        // the ROM's before it (eight of them found, traced: case:memoshift,
        // case:mail, case:addrcard and others as they launch one). Of
        // another found, not measured, and nothing charged.
        let clocks = match (found, self.made_before(&name)) {
            (None, _) => 303_000.0 + 10_600.0 * self.made_databases(),
            (Some(_), Some(before)) => 146_350.0 + 10_600.0 * before,
            (Some(id), None) => self.rom_databases_before(id).map_or(0.0, |before| {
                147_600.0 + 9_940.0 * self.made_databases() + 5_570.0 * before
            }),
        };
        self.cpu.cycles += clocks as u64;
        self.cpu.registers.d[0] = found.unwrap_or(0);
        Ok(())
    }

    /// `Err DmDeleteDatabase(UInt16 cardNo, LocalID dbID)`: not while it is
    /// open, as the probe's own is while it runs: `dmErrDatabaseOpen`,
    /// and it stays [measured: case:deleteself].
    pub(super) fn dm_delete_database(&mut self) -> Answer {
        let id = self.arg32(2)?;
        // None at all, taken for one in the ROM [measured: case:pastcalls].
        // One in the ROM, told of before the last error is set [read out:
        // Palm III ROM 3.0 +$E31E; measured: case:dbprotect#entries].
        if id == 0 || self.rom_database(id).is_some() {
            self.cpu.registers.d[0] = ERR_ROM_BASED;
            return Ok(());
        }
        if self.running == Some(id) {
            return self.dm_error(ERR_DATABASE_OPEN);
        }
        if id == super::launched::SELF {
            // Open while it runs, and while a program it launched does
            // [measured: case:launcherdeleteyes, the probe's Launcher].
            let open = !self.installed
                || self.running.is_none()
                || self.dm.rom_open.values().any(|&open| open == id);
            if open {
                return self.dm_error(ERR_DATABASE_OPEN);
            }
            // The program installed, another running: gone from every list,
            // nothing left to find it by [measured:
            // case:corpus/launcherdelete].
            let (header, resources) = &mut *self.own;
            (header.name, header.kind.0, header.creator.0) = (Vec::new(), [0; 4], [0; 4]);
            resources.clear();
            self.dm.own_deleted = true;
            return self.dm_error(0);
        }
        let Some(index) = self
            .dm
            .databases
            .iter()
            .position(|database| database.id == id)
        else {
            return self.dm_error(ERR_CANT_FIND);
        };
        if self.dm.databases[index].opens > 0 {
            return self.dm_error(ERR_DATABASE_OPEN);
        }
        // Then one protected [read out: +$E362; measured: case:dbprotect].
        let card = self.arg16(0)? as u8;
        if self.protected_databases()?.iter().any(|entry| (entry.1, entry.2) == (card, id)) {
            return self.dm_error(ERR_PROTECTED);
        }
        let database = self.dm.databases.remove(index);
        if let Some(header) = database.header {
            self.free_storage_held(header);
        }
        for handle in database.records.iter().filter_map(|record| record.handle) {
            self.free_handle(handle)?;
        }
        for resource in &database.resources {
            self.free_handle(resource.handle)?;
        }
        // Its information blocks after [read out: +$E42C to +$E47A;
        // measured: case:exgdb].
        for handle in [database.app_info, database.sort_info].into_iter().flatten() {
            self.free_handle(handle)?;
        }
        // Opened to be emptied, and the last error gone with that [read
        // out: +$E3BC; measured: case:lasterr2].
        self.dm.last_error = 0;
        self.dm_error(0)
    }

    /// `Err DmDatabaseProtect(UInt16 cardNo, LocalID dbID, Boolean
    /// protect)`: one more, or one fewer, asking that the database not be
    /// deleted, whether there is such a one or not; and no error. A chunk
    /// of the dynamic heap, the system's, holds six bytes of each
    /// protected: how many ask, a byte, its card and its ID [read out: Palm III ROM 3.0 +$EE3C; measured:
    /// case:dbprotect].
    pub(super) fn dm_database_protect(&mut self) -> Answer {
        let (card, id) = (self.arg16(0)? as u8, self.arg32(2)?);
        let protect = self.byte(self.cpu.registers.sp() + 6)? != 0;
        let handle = self.read32(PROTECTED)?;
        let mut entries = self.protected_databases()?;
        let found = entries.iter().position(|entry| (entry.1, entry.2) == (card, id));
        match (found, protect) {
            (Some(at), true) => entries[at].0 = entries[at].0.wrapping_add(1),
            (Some(at), false) => entries[at].0 = entries[at].0.saturating_sub(1),
            (None, true) => entries.push((1, card, id)),
            (None, false) => {}
        }
        entries.retain(|entry| entry.0 != 0);
        if entries.is_empty() {
            return fault("the system's own databases protected no more: not measured");
        }
        if self.resize_handle(handle, entries.len() as u32 * 6)? != 0 {
            return fault("DmDatabaseProtect with no room: not measured");
        }
        self.write_protected(handle, &entries)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    fn write_protected(&mut self, handle: u32, entries: &[(u8, u8, u32)]) -> Answer {
        let (at, _) = self.handle_chunk(handle)?;
        for (index, &(asked, card, id)) in entries.iter().enumerate() {
            let entry = at + index as u32 * 6;
            self.write(entry, &[asked, card])?;
            self.write32(entry + 2, id)?;
        }
        Ok(())
    }

    /// The three databases the network's library protects as the reset
    /// loads it, in the system's chunk for them [measured:
    /// case:dbprotect#entries].
    pub(super) fn protect_system_databases(&mut self) -> Answer {
        let handle = self.system_handle(3);
        let made = self.dm.databases.iter().find(|database| database.name == b"Net Prefs");
        let ids = [
            made.map(|database| database.id),
            self.rom_database_named(b"Net Library"),
            self.rom_database_named(b"MS-CHAP Support"),
        ];
        self.write32(PROTECTED, handle)?;
        self.write_protected(handle, &ids.map(|id| (1, 0, id.unwrap_or(0))))
    }

    /// The databases protected: how many ask, the card and the ID of each.
    fn protected_databases(&mut self) -> Result<Vec<(u8, u8, u32)>, Stop> {
        let handle = self.read32(PROTECTED)?;
        if handle == 0 {
            return Ok(Vec::new());
        }
        let (at, size) = self.handle_chunk(handle)?;
        (at..at + size)
            .step_by(6)
            .map(|entry| Ok((self.byte(entry)?, self.byte(entry + 1)?, self.read32(entry + 2)?)))
            .collect()
    }

    /// A new open database's reference, a chunk of 14 bytes of the dynamic
    /// heap's top, the system's own; and for the database's first, 36
    /// bytes more of what the system keeps of it, and for one in the ROM
    /// the places of its records, four bytes each [read out: Palm III ROM
    /// 3.0 +$F25E, +$F32E, +$F45E; measured: case:heapcalls#DmOpenDatabase].
    /// None where there is no room for one of them, and none kept [read
    /// out: +$F272, +$F556; measured: case:unrun7#full].
    fn new_reference(&mut self, id: u32) -> Result<Option<u32>, Stop> {
        let kept = |engine: &mut Self, size: u32| {
            let Some(at) = engine.new_chunk(super::memory::DYNAMIC, size, None) else {
                return Ok(None);
            };
            engine.write(at, &vec![0; size as usize])?;
            engine.set_owner(at, 0)?;
            Ok(Some(at))
        };
        let Some(reference) = kept(self, 14)? else {
            return Ok(None);
        };
        let before = (self.dm.kept.values()).find(|(open, _)| *open == id).map(|(_, held)| held.clone());
        let system = self.dm.before.iter().any(|&(open, _)| self.reference_of(open) == Some(id));
        let held = match before {
            Some(held) => held,
            None if system => Vec::new(),
            None => {
                let mut held = Vec::new();
                let entries = self.rom_entries(id).map(|entries| entries * 4);
                for size in std::iter::once(36).chain(entries) {
                    let Some(at) = kept(self, size)? else {
                        for at in held.into_iter().chain([reference]) {
                            self.free(at, "DmOpenDatabase")?;
                        }
                        return Ok(None);
                    };
                    held.push(at);
                }
                held
            }
        };
        self.dm.kept.insert(reference, (id, held));
        Ok(Some(reference))
    }

    /// A database's reference kept, and its modification number then.
    fn keep_open(&mut self, reference: u32, id: u32, mode: u16) {
        let number = self.database(id).map_or(0, |database| database.modification);
        self.dm.open.insert(reference, (id, mode));
        self.dm.numbers.insert(reference, number);
    }

    /// The database a reference is to.
    fn reference_of(&self, reference: u32) -> Option<u32> {
        self.rom_opened(reference).or_else(|| self.dm.open.get(&reference).map(|&(id, _)| id))
    }

    /// How many records or resources a database of the ROM's has.
    fn rom_entries(&self, id: u32) -> Option<u32> {
        let database = self.rom_database(id)?;
        // Its header's count, after 76 bytes of it, in the file.
        let count = database.file.get(76..78)?;
        Some(u32::from(u16::from_be_bytes([count[0], count[1]])))
    }

    /// The modes a database is open in: the program's own and the ROM's
    /// System to read and Graffiti's shortcuts to write, by the system, and
    /// each opening since.
    fn openings(&self, id: u32) -> Vec<u16> {
        let mut modes = Vec::new();
        if id == self.running.unwrap_or(super::launched::SELF) {
            modes.push(1);
        } else if Some(id) == self.rom_database_named(b"System") {
            modes.push(5);
        } else if self.dm.databases.iter().any(|held| held.id == id && held.name == b"Graffiti ShortCuts") {
            modes.push(7);
        }
        let given = |reference: &u32| !self.dm.before.iter().any(|(before, _)| before == reference);
        modes.extend(self.dm.open.iter().filter(|(at, _)| given(at)).filter(|(_, held)| held.0 == id).map(|(_, held)| held.1));
        for (at, _) in self.dm.rom_open.iter().filter(|(at, held)| given(at) && **held == id) {
            modes.extend(self.dm.rom_modes.get(at));
        }
        modes
    }

    /// The error a database is not opened for: open exclusively, or to be
    /// while it is open; open to write already; or, not open yet, not to be
    /// written. One open already is not asked whether it may be [read out:
    /// Palm III ROM 3.0 +$F2A4 to +$F3B2; measured: case:openmodes].
    fn open_refused(&self, id: u32, mode: u16, read_only: bool) -> Option<u32> {
        const WRITE: u16 = 2;
        const EXCLUSIVE: u16 = 8;
        let open = self.openings(id);
        let any = |bit: u16| open.iter().any(|held| held & bit != 0);
        if any(EXCLUSIVE) || mode & EXCLUSIVE != 0 && !open.is_empty() {
            Some(ERR_DATABASE_OPEN)
        } else if mode & WRITE != 0 && any(WRITE) {
            Some(ERR_OPEN_FOR_WRITES)
        } else if mode & WRITE != 0 && open.is_empty() && read_only {
            Some(ERR_READ_ONLY)
        } else {
            None
        }
    }

    /// A database not opened: nil, and the error.
    fn not_opened(&mut self, error: u32) -> Answer {
        self.dm.last_error = error;
        self.cpu.registers.a[0] = 0;
        Ok(())
    }

    /// `DmOpenRef DmOpenDatabase(UInt16 cardNo, LocalID dbID, UInt16
    /// mode)`.
    pub(super) fn dm_open_database(&mut self) -> Answer {
        let (id, mode) = (self.arg32(2)?, self.arg16(6)?);
        // The last error gone, of none given too [read out: +$F55A;
        // measured: case:pastcalls, case:reszoo2].
        self.dm.last_error = 0;
        if id == 0 {
            return fatal("DataMgr.c", 1792, "Null dbID passed");
        }
        if self.rom_database(id).is_some() || id == super::launched::SELF {
            return self.open_kept(id, mode);
        }
        if matches!(
            self.made_name(id),
            Some(b"Unsaved Preferences" | b"Saved Preferences")
        ) && self.preferences_set()
        {
            return fault("the preferences' database after a preference set: not measured");
        }
        if self.database(id).is_none() {
            return fault(format!(
                "DmOpenDatabase of {id:08x}: no such database, and not measured"
            ));
        }
        self.open_made(id, mode)
    }

    /// Opens one of the ROM's databases, or the probe's own.
    fn open_kept(&mut self, id: u32, mode: u16) -> Answer {
        // Read only, for its resources, as the Date Book opens its
        // own [measured: case:datebook#first], and the Launcher each
        // program's, the probe's among them [measured: case:launcher].
        // The probe's own may be [measured: case:romopened].
        // The ROM's, not to be written: nil [measured: case:romopened].
        if let Some(error) = self.open_refused(id, mode, true) {
            return self.not_opened(error);
        }
        let Some(reference) = self.new_reference(id)? else {
            return self.not_opened(ERR_MEMORY);
        };
        self.dm.rom_open.insert(reference, id);
        self.dm.rom_modes.insert(reference, mode);
        self.dm.order.push(reference);
        self.cpu.registers.a[0] = reference;
        Ok(())
    }

    /// `Err DmCloseDatabase(DmOpenRef dbP)`.
    pub(super) fn dm_close_database(&mut self) -> Answer {
        let reference = self.arg32(0)?;
        // [read out: Palm III ROM 3.0 +$F732]
        if reference == 0 {
            return fatal("DataMgr.c", 2281, "Err closing DB");
        }
        self.dm.order.retain(|&open| open != reference);
        self.dm.rom_modes.remove(&reference);
        if self.dm.rom_open.remove(&reference).is_none() {
            let Some(&was) = self.dm.open.get(&reference) else {
                return fault(format!("{reference:08x} closed is no open database"));
            };
            self.dm.closed.insert(reference, was);
            let (number, now) = (self.dm.numbers.remove(&reference), self.seconds_now());
            let (database, mode) = self.opened(reference)?;
            database.opens -= 1;
            // Open to be written, and changed since: modified now [read
            // out: Palm III ROM 3.0 +$F75E; measured: case:exgdb].
            if mode & 0x0002 != 0 && number.is_some_and(|number| number != database.modification) {
                database.dates[1] = now;
            }
            self.dm.open.remove(&reference);
        }
        // Its last open: the ROM's records' places and what is kept of it
        // freed, then the reference.
        if let Some((_, held)) = self.dm.kept.remove(&reference) {
            let next = (self.dm.order.iter().copied())
                .find(|other| self.dm.kept.get(other).is_some_and(|(_, theirs)| *theirs == held));
            if next.is_none() {
                for chunk in held.into_iter().rev() {
                    self.free(chunk, "an open database's")?;
                }
            }
            self.free(reference, "an open database's reference")?;
        }
        self.dm_error(0)
    }

    /// The databases open, by reference, in the order opened.
    pub(super) fn databases_open(&self) -> Vec<u32> {
        self.dm.order.clone()
    }

    /// The databases a program leaves open closed as it ends, the last
    /// opened first, but those to be left so [read out: Palm III ROM 3.0's
    /// `SysAppExit`, +$7B52 to +$7BA8; measured: case:corpus/connect4back,
    /// its own opened to write again as it is run again]. Of one launched
    /// by another, its own alone, not those the caller had open [measured:
    /// case:twiceplay2].
    pub(super) fn close_left_open(&mut self, callers: &[u32]) -> Answer {
        const LEAVE_OPEN: u16 = 4;
        for reference in self.dm.order.clone().into_iter().rev() {
            if callers.contains(&reference) {
                continue;
            }
            let mode = (self.dm.open.get(&reference).map(|held| held.1)).or(self.dm.rom_modes.get(&reference).copied());
            if mode.is_some_and(|mode| mode & LEAVE_OPEN == 0) {
                self.with_arguments(&reference.to_be_bytes(), Self::dm_close_database)?;
            }
        }
        Ok(())
    }

    /// `Err DmOpenDatabaseInfo(DmOpenRef dbP, LocalID *dbIDP, UInt16
    /// *openCountP, UInt16 *modeP, UInt16 *cardNoP, Boolean *resDBP)`.
    pub(super) fn dm_open_database_info(&mut self) -> Answer {
        let reference = self.arg32(0)?;
        let before = self.dm.before.iter().find(|&&(open, _)| open == reference);
        // The program's own or the system's, open once [measured:
        // case:dmothers#open].
        let (id, opens, mode, resources) =
            if let (Some(id), Some(&(_, mode))) = (self.rom_opened(reference), before) {
                (id, 1, mode, 1)
            } else {
                let (database, mode) = self.opened(reference)?;
                let resources = u8::from(database.attributes & RESOURCE_DATABASE != 0);
                (database.id, database.opens, mode, resources)
            };
        self.out32(self.arg32(4)?, id)?;
        self.out16(self.arg32(8)?, opens)?;
        self.out16(self.arg32(12)?, mode)?;
        self.out16(self.arg32(16)?, 0)?;
        let resource = self.arg32(20)?;
        if resource != 0 {
            self.write(resource, &[resources])?;
        }
        self.dm_error(0)
    }

    /// `DmDatabaseInfo` of a database the program made: its header, open
    /// while it is, version nought, made and changed at the same moment
    /// (here, nought), never backed up, no app info
    /// [measured: case:datamgr#open/header].
    pub(super) fn made_database_info(&mut self, id: u32) -> Answer {
        if self.rom_database(id).is_some() {
            return self.rom_database_info(id);
        }
        let Some(database) = self.database(id).cloned() else {
            if id == 0 {
                return no_header();
            }
            return fault(format!("DmDatabaseInfo of {id:08x}: no such database"));
        };
        let name = self.arg32(6)?;
        if name != 0 {
            self.write(name, &database.name)?;
            self.write(name + database.name.len() as u32, &[0])?;
        }
        let attributes = database.attributes | if database.opens > 0 { OPEN } else { 0 };
        self.out16(self.arg32(10)?, attributes)?;
        self.out16(self.arg32(14)?, database.version)?;
        let longs = [
            database.dates[0],
            database.dates[1],
            database.dates[2],
            database.modification,
            database.app_info.map_or(0, local_id),
            database.sort_info.map_or(0, local_id),
            database.kind,
            database.creator,
        ];
        for (index, long) in longs.into_iter().enumerate() {
            self.out32(self.arg32(18 + index as u32 * 4)?, long)?;
        }
        self.dm_error(0)
    }

    /// `Err DmGetLastErr(void)`.
    /// `LocalID DmGetAppInfoID(DmOpenRef dbP)`: the application
    /// information's ID, as `DmDatabaseInfo` gives it; none, nought
    /// [measured: case:traps38].
    pub(super) fn dm_get_app_info_id(&mut self) -> Answer {
        let (database, _) = self.opened(self.arg32(0)?)?;
        self.cpu.registers.d[0] = database.app_info.map_or(0, local_id);
        Ok(())
    }

    pub(super) fn dm_get_last_err(&mut self) -> Answer {
        self.cpu.registers.d[0] = self.dm.last_error;
        Ok(())
    }

    // --- records ---------------------------------------------------------

    /// `UInt16 DmNumRecords(DmOpenRef dbP)`: deleted records counted.
    /// `Err DmResetRecordStates(DmOpenRef dbP)`: every record not busy, its
    /// other attributes as they were, and 0 answered; a record got then
    /// released as any other [measured: case:dmresetstates, both ROMs].
    pub(super) fn dm_reset_record_states(&mut self) -> Answer {
        for record in &mut self.opened(self.arg32(0)?)?.0.records {
            record.attributes &= !BUSY;
        }
        self.dm_error(0)
    }

    /// `UInt16 DmNumRecords(DmOpenRef dbP)`: its records, or its resources
    /// where it is of those [measured: case:dbimage].
    pub(super) fn dm_num_records(&mut self) -> Answer {
        // Of the ROM's and the program's own, its resources [measured:
        // case:ownresources].
        if let Some(kept) = self.kept_resources(self.arg32(0)?) {
            self.cpu.registers.d[0] = kept.len() as u32;
            return Ok(());
        }
        // Of nil, the count where the pointer in low memory leads, no check
        // made: nothing is there [read out: Palm III ROM 3.0 +$FB06; measured:
        // case:corpus/mtchstatnil].
        if self.arg32(0)? == 0 {
            let header = self.read32(6)?;
            self.cpu.registers.d[0] = self.read32_or_nothing(header.wrapping_add(26)) >> 16;
            return Ok(());
        }
        let database = self.opened(self.arg32(0)?)?.0;
        let count = database.records.len() + database.resources.len();
        self.cpu.registers.d[0] = count as u32;
        Ok(())
    }

    /// Whether a program has a database of a type and creator.
    pub(super) fn database_of(&self, kind: u32, creator: u32) -> bool {
        self.dm.databases.iter().any(|database| database.kind == kind && database.creator == creator)
    }

    /// The records an open database holds, none for a reference that is no
    /// database's.
    pub(super) fn records_held(&mut self, reference: u32) -> usize {
        self.opened(reference).map_or(0, |(database, _)| database.records.len())
    }

    /// A database's list made longer by an entry of so many bytes, where
    /// its chunk has to move on the device, the entry's own of `made`
    /// bytes there first: its room's search's clocks,
    /// and the bytes to copy.
    pub(super) fn list_moves(&mut self, reference: u32, by: u32, made: u32) -> Option<(f64, u32)> {
        let (header, size) = self.opened(reference).ok().and_then(|(database, _)| Some((database.header?, 80 + entry_bytes(database) + by)))?;
        self.storage_move(header, size, made)
    }

    /// The same of a record made so large.
    pub(super) fn record_moves(&mut self, reference: u32, index: u16, size: u32) -> Option<(f64, u32)> {
        let (database, index) = self.record(reference, index).ok()?;
        let handle = database.records[index].handle?;
        let (at, _) = self.handle(handle, "DmResizeRecord").ok()?;
        self.storage_move(at, size, 0)
    }

    /// The records and resources in the databases a program has made.
    pub(super) fn made_records(&self) -> f64 {
        let made = self.dm.databases.iter().filter(|database| database.program_made);
        let held: usize = made.map(|database| database.records.len() + database.resources.len()).sum();
        f64::from(u32::try_from(held).unwrap_or(u32::MAX))
    }

    /// `UInt16 DmNumRecordsInCategory(DmOpenRef dbP, UInt16 category)`:
    /// neither a deleted record nor, unless the database was opened to
    /// show them, a secret one [measured: case:datamgr#category,
    /// case:datamgr#delete/in all categories].
    pub(super) fn dm_num_records_in_category(&mut self) -> Answer {
        let category = self.arg16(4)?;
        let (database, mode) = self.opened(self.arg32(0)?)?;
        let shown = |record: &&Record| {
            record.attributes & DELETE == 0
                && (mode & SHOW_SECRET != 0 || record.attributes & SECRET == 0)
                && (category == ALL_CATEGORIES
                    || u16::from(record.attributes & CATEGORY) == category)
        };
        let count = database.records.iter().filter(shown).count();
        self.cpu.registers.d[0] = count as u32;
        Ok(())
    }

    /// `MemHandle DmNewRecord(DmOpenRef dbP, UInt16 *atP, UInt32 size)`:
    /// at the index asked, or at the end where that is past it; busy and
    /// dirty, with the next ID. The modification number goes up by two
    /// [measured: case:datamgr#records, case:datamgr#modification number].
    pub(super) fn dm_new_record(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 4027, "Err creating new rec")?;
        let (reference, at, size) = (self.arg32(0)?, self.arg32(4)?, self.arg32(8)?);
        let asked = usize::from(self.read16(at)?);
        // Of no bytes no chunk is made, and it is as if there were no room
        // [read out: +$11148, +$12282; measured: case:unrun5#filled,
        // #0 bytes].
        let made = if size == 0 { None } else { self.new_handle(STORAGE_HEAP, size)? };
        let Some(handle) = made else {
            self.cpu.registers.a[0] = 0;
            self.dm.last_error = ERR_MEMORY;
            return Ok(());
        };
        let (database, _) = self.opened(reference)?;
        let index = asked.min(database.records.len());
        let record = Record {
            attributes: BUSY | DIRTY,
            unique: database.next_id,
            handle: Some(handle),
        };
        database.records.insert(index, record);
        // No room for the list with it [read out: +$1116C].
        if !self.lists_placed()? {
            self.opened(reference)?.0.records.remove(index);
            self.free_handle(handle)?;
            self.cpu.registers.a[0] = 0;
            self.dm.last_error = ERR_MEMORY;
            return Ok(());
        }
        let (database, _) = self.opened(reference)?;
        database.next_id += 1;
        database.modification += 2;
        self.write16(at, index as u16)?;
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    /// `Err DmReleaseRecord(DmOpenRef dbP, UInt16 index, Boolean dirty)`:
    /// not busy; dirty, and the modification number up by one, if asked.
    /// Released clean, a record made dirty stays dirty.
    pub(super) fn dm_release_record(&mut self) -> Answer {
        let (reference, index) = (self.arg32(0)?, self.arg16(4)?);
        let dirty = self.byte(self.cpu.registers.sp() + 6)? != 0;
        let (database, index) = self.record(reference, index)?;
        let record = &mut database.records[index];
        record.attributes &= !BUSY;
        if dirty {
            record.attributes |= DIRTY;
            database.modification += 1;
        }
        self.dm_error(0)
    }

    /// `MemHandle DmQueryRecord(DmOpenRef dbP, UInt16 index)`: nil for a
    /// record marked deleted, its chunk gone or not
    /// [measured: case:datamgr#contents/removed]. (One busy and marked
    /// deleted was measured; one busy and not, not.) Past the last record,
    /// nil and `dmErrIndexOutOfRange`, not fatal as some routines are
    /// [measured: case:memodb#memodb, past and none].
    pub(super) fn dm_query_record(&mut self) -> Answer {
        let (reference, index) = (self.arg32(0)?, self.arg16(4)?);
        if let Some(kept) = self.kept_resources(reference) {
            return self.query_resource(reference, &kept, index);
        }
        if reference != 0 && self.opened(reference)?.0.attributes & RESOURCE_DATABASE != 0 {
            let made = self.opened(reference)?.0.resources.iter().map(|made| (made.kind.to_be_bytes(), made.id)).collect::<Vec<_>>();
            return self.query_resource(reference, &made, index);
        }
        // Of no database, as past the end of one [measured: case:dmnil].
        if reference == 0 || usize::from(index) >= self.opened(reference)?.0.records.len() {
            self.dm.last_error = ERR_INDEX_OUT_OF_RANGE;
            self.cpu.registers.a[0] = 0;
            return Ok(());
        }
        // A query that finds its record leaves no last error: the Date
        // Book asks `DmGetLastErr` after one, an open that failed before
        // [measured: case:dateedit#typed]. One deleted leaves
        // `dmErrRecordDeleted` [measured: case:dmedges].
        let (database, index) = self.record(reference, index)?;
        let record = &database.records[index];
        let (handle, error) = if record.attributes & DELETE == 0 {
            (record.handle, 0)
        } else {
            (None, ERR_RECORD_DELETED)
        };
        self.dm.last_error = error;
        self.cpu.registers.a[0] = handle.unwrap_or(0);
        Ok(())
    }

    /// A record queried of a database of resources, as `DataBase` does: the
    /// first's entry read as a record's is the resource's type for the
    /// chunk's local ID, and its ID's high byte for the attributes [read
    /// out: Palm III ROM 3.0 +$11544; measured: case:queryresource].
    ///
    /// The others', the same: a record's entry is eight bytes and a
    /// resource's ten, its type, its ID and its chunk's local ID [measured:
    /// case:pastends].
    fn query_resource(&mut self, reference: u32, kept: &[([u8; 4], u16)], index: u16) -> Answer {
        const CARD: u32 = 0x1000_0000;
        const HANDLE: u32 = 0x8000_0000;
        const RECORD: usize = 8;
        const RESOURCE: usize = 10;
        let index = usize::from(index);
        if index >= kept.len() {
            self.dm.last_error = ERR_INDEX_OUT_OF_RANGE;
            self.cpu.registers.a[0] = 0;
            return Ok(());
        }
        let from = index * RECORD;
        let first = from / RESOURCE;
        let mut entries = Vec::new();
        for (at, &(kind, id)) in kept.iter().enumerate().skip(first).take(2) {
            entries.extend(kind);
            entries.extend(id.to_be_bytes());
            // The first's is not reached.
            let handle = if index == 0 {
                0
            } else if self.kept_resources(reference).is_some() {
                self.kept_resource(reference, kind, id)?
            } else {
                self.opened(reference)?.0.resources[at].handle
            };
            entries.extend(local_id(handle).to_be_bytes());
        }
        let entry = &entries[from - first * RESOURCE..];
        let local = u32::from_be_bytes([entry[0], entry[1], entry[2], entry[3]]);
        let (answer, error) = if entry[4] & DELETE != 0 {
            (0, ERR_RECORD_DELETED)
        } else {
            let handle = if local & 1 == 0 { 0 } else { HANDLE };
            ((local & !1).wrapping_add(CARD) | handle, 0)
        };
        self.dm.last_error = error;
        self.cpu.registers.a[0] = answer;
        Ok(())
    }

    /// `MemHandle DmGetRecord(DmOpenRef dbP, UInt16 index)`: busy, and no
    /// last error; of one deleted, nil and left as it was [measured:
    /// case:dmedges]. One busy already stops the device [read out: Palm
    /// III ROM 3.0 +$115F6].
    pub(super) fn dm_get_record(&mut self) -> Answer {
        let (reference, index) = (self.arg32(0)?, self.arg16(4)?);
        let (database, index) = self.record(reference, index)?;
        let record = &mut database.records[index];
        let handle = if record.attributes & DELETE != 0 {
            None
        } else if record.attributes & BUSY != 0 {
            return fault("DmGetRecord of a busy record, which stops the device");
        } else {
            record.attributes |= BUSY;
            record.handle
        };
        self.dm.last_error = 0;
        self.cpu.registers.a[0] = handle.unwrap_or(0);
        Ok(())
    }

    /// `Err DmRecordInfo(DmOpenRef dbP, UInt16 index, UInt16 *attrP,
    /// UInt32 *uniqueIDP, LocalID *chunkIDP)`. The chunk's ID is no
    /// `LocalID` here, and only told from nought.
    pub(super) fn dm_record_info(&mut self) -> Answer {
        let (reference, index) = (self.arg32(0)?, self.arg16(4)?);
        let (database, index) = self.record(reference, index)?;
        let record = database.records[index].clone();
        self.out16(self.arg32(6)?, u16::from(record.attributes))?;
        self.out32(self.arg32(10)?, record.unique)?;
        // Its chunk's ID, its handle's (`local_id`) [measured:
        // case:traps40].
        self.out32(self.arg32(14)?, record.handle.map_or(0, local_id))?;
        self.dm_error(0)
    }

    /// `Err DmSetRecordInfo(DmOpenRef dbP, UInt16 index, UInt16 *attrP,
    /// UInt32 *uniqueIDP)`: the attributes are as given, all of them --
    /// dirty is not kept, and busy is taken [measured: case:datamgr#info/
    /// busy and delete asked]. The modification number up by one.
    pub(super) fn dm_set_record_info(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 2685, "Err setting rec info")?;
        let (reference, index) = (self.arg32(0)?, self.arg16(4)?);
        let (attributes, unique) = (self.arg32(6)?, self.arg32(10)?);
        let attributes = if attributes == 0 {
            None
        } else {
            Some(self.read16(attributes)? as u8)
        };
        let unique = if unique == 0 {
            None
        } else {
            Some(self.read32(unique)?)
        };
        let (database, index) = self.record(reference, index)?;
        let record = &mut database.records[index];
        if let Some(attributes) = attributes {
            record.attributes = attributes;
        }
        if let Some(unique) = unique {
            record.unique = unique;
        }
        database.modification += 1;
        self.dm_error(0)
    }

    /// `Err DmFindRecordByID(DmOpenRef dbP, UInt32 uniqueID, UInt16
    /// *indexP)`: the index is left where there is none.
    pub(super) fn dm_find_record_by_id(&mut self) -> Answer {
        let (reference, unique, out) = (self.arg32(0)?, self.arg32(4)?, self.arg32(8)?);
        let (database, _) = self.opened(reference)?;
        match database
            .records
            .iter()
            .position(|record| record.unique == unique)
        {
            Some(index) => {
                self.write16(out, index as u16)?;
                self.dm_error(0)
            }
            None => self.dm_error(ERR_UNIQUE_ID_NOT_FOUND),
        }
    }

    /// `Err DmMoveRecord(DmOpenRef dbP, UInt16 from, UInt16 to)`: to before
    /// the record that was at `to`, or the end; the modification number up
    /// by one, a move to where it is too [measured: case:datamgr#move].
    pub(super) fn dm_move_record(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 3049, "Err Moving rec")?;
        let (reference, from, to) = (self.arg32(0)?, self.arg16(4)?, usize::from(self.arg16(6)?));
        let (database, from) = self.record(reference, from)?;
        if to > database.records.len() {
            // [measured: case:pastends].
            return fatal("DataMgr.c", 3049, "Err Moving rec");
        }
        let record = database.records.remove(from);
        database
            .records
            .insert(if to > from { to - 1 } else { to }, record);
        database.modification += 1;
        self.dm_error(0)
    }

    /// `MemHandle DmResizeRecord(DmOpenRef dbP, UInt16 index, UInt32
    /// newSize)`: the same handle [measured: case:datamgr#resize].
    pub(super) fn dm_resize_record(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 4908, "Resizing record")?;
        let (reference, index, size) = (self.arg32(0)?, self.arg16(4)?, self.arg32(6)?);
        let (database, index) = self.record(reference, index)?;
        database.modification += 1;
        let Some(handle) = database.records[index].handle else {
            return no_chunk();
        };
        // More than a chunk holds, none, and the change counted all the
        // same [measured: case:refused].
        if size > super::memory::MOST_IN_CHUNK {
            self.cpu.registers.a[0] = 0;
            self.dm.last_error = ERR_CHUNK_SIZE;
            return Ok(());
        }
        // A chunk locked is fatal; for one there is no room for, a new one
        // would be sought, where there is none either [read out: +$11CAC;
        // measured: case:unrun5#grown, full].
        match self.resize_handle(handle, size)? {
            0 => {}
            super::memory::ERR_CHUNK_LOCKED => return fatal("DataMgr.c", 4908, "Resizing record"),
            error => {
                self.cpu.registers.a[0] = 0;
                self.dm.last_error = error;
                return Ok(());
            }
        }
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    /// `Err DmDeleteRecord(DmOpenRef dbP, UInt16 index)`: the chunk gone,
    /// the record kept, marked deleted and dirty, busy as it was: Memo
    /// Pad's memo deleted while it has it is busy after [measured:
    /// case:memorecord#after].
    pub(super) fn dm_delete_record(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 4159, "Err Deleting rec")?;
        let (reference, index) = (self.arg32(0)?, self.arg16(4)?);
        let (database, index) = self.record(reference, index)?;
        let record = &mut database.records[index];
        record.attributes |= DELETE | DIRTY;
        let handle = record.handle.take();
        database.modification += 1;
        if let Some(handle) = handle {
            self.free_handle(handle)?;
        }
        self.dm_error(0)
    }

    /// `Err DmDeleteCategory(DmOpenRef dbR, UInt16 categoryNum)`: each
    /// record of the category deleted as `DmDeleteRecord` deletes it, its
    /// chunk gone, kept where it is, marked deleted and dirty, its
    /// category kept; nought answered [measured: case:traps36, two of six].
    /// One change is counted, whether any was or not [read out: Palm III
    /// ROM 3.0 +$11BAA; measured: case:categoryedges#deleted].
    pub(super) fn dm_delete_category(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 4817, "Err deleting category")?;
        let (reference, category) = (self.arg32(0)?, self.arg16(4)?);
        let (database, _) = self.opened(reference)?;
        let mut freed = Vec::new();
        database.modification += 1;
        for record in &mut database.records {
            if u16::from(record.attributes & CATEGORY) == category && record.attributes & DELETE == 0 {
                record.attributes |= DELETE | DIRTY;
                freed.extend(record.handle.take());
            }
        }
        for handle in freed {
            self.free_handle(handle)?;
        }
        self.dm_error(0)
    }

    /// `Err DmMoveCategory(DmOpenRef dbP, UInt16 toCategory, UInt16
    /// fromCategory, Boolean dirty)`: each record of the one, but those
    /// deleted, given the other, and marked dirty where asked; a change
    /// counted whether any was [read out: +$11A34; measured:
    /// case:dmothers#category]. One past the last category has its low
    /// byte's other bits set in the attributes too [measured:
    /// case:categoryedges#to 0x51].
    pub(super) fn dm_move_category(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 4738, "Err moving category")?;
        let (reference, to, from) = (self.arg32(0)?, self.arg16(4)?, self.arg16(6)?);
        let dirty = if self.byte(self.cpu.registers.sp() + 8)? == 0 { 0 } else { DIRTY };
        let (database, _) = self.opened(reference)?;
        for record in &mut database.records {
            if u16::from(record.attributes & CATEGORY) == from && record.attributes & DELETE == 0 {
                record.attributes = record.attributes & !CATEGORY | to as u8 | dirty;
            }
        }
        database.modification += 1;
        self.dm_error(0)
    }

    /// `Err DmRemoveSecretRecords(DmOpenRef dbP)`: each secret one, deleted
    /// or not, removed as `DmRemoveRecord` removes it [read out: +$FD5A;
    /// measured: case:dmothers#secret].
    pub(super) fn dm_remove_secret_records(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 2736, "Err Removing Secret Records")?;
        let (database, _) = self.opened(self.arg32(0)?)?;
        let (gone, kept): (Vec<_>, Vec<_>) =
            database.records.drain(..).partition(|record| record.attributes & SECRET != 0);
        database.records = kept;
        database.modification += 2 * gone.len() as u32;
        for handle in gone.into_iter().filter_map(|record| record.handle) {
            self.free_handle(handle)?;
        }
        self.dm_error(0)
    }

    /// `UInt16 DmSearchRecord(MemHandle recH, DmOpenRef *dbPP)`: the index
    /// of the record of a handle, and the open database it is in; of none,
    /// -1 and nought [read out: +$11EF2; measured: case:dmothers#search].
    pub(super) fn dm_search_record(&mut self) -> Answer {
        let (handle, out) = (self.arg32(0)?, self.arg32(4)?);
        let mut found = None;
        for &reference in self.dm.order.iter().rev() {
            let database = self.dm.open.get(&reference).and_then(|(id, _)| {
                self.dm.databases.iter().find(|database| database.id == *id)
            });
            let at = database.and_then(|database| {
                database.records.iter().position(|record| record.handle == Some(handle))
            });
            if let Some(at) = at {
                found = Some((reference, at as u32));
                break;
            }
        }
        let (reference, index) = found.unwrap_or((0, 0xFFFF));
        self.write32(out, reference)?;
        self.cpu.registers.d[0] = index;
        Ok(())
    }

    /// `DmOpenRef DmNextOpenDatabase(DmOpenRef currentP)`: the database
    /// opened last, or the one opened before that given: the program's
    /// own before any it has opened, then those the system keeps open;
    /// then none [read out: +$F8DC; measured: case:dmothers#open].
    pub(super) fn dm_next_open_database(&mut self) -> Answer {
        self.next_open(false)
    }

    /// `DmOpenRef DmNextOpenResDatabase(DmOpenRef dbP)`: the same, of
    /// those of resources.
    pub(super) fn dm_next_open_res_database(&mut self) -> Answer {
        self.next_open(true)
    }

    fn next_open(&mut self, resources: bool) -> Answer {
        let from = self.arg32(0)?;
        self.open_before()?;
        let next = (self.dm.order.iter().rev().copied())
            .chain(self.dm.before.iter().map(|&(reference, _)| reference))
            .skip_while(|&open| from != 0 && open != from)
            .skip(usize::from(from != 0))
            .find(|&open| {
                !resources || self.rom_opened(open).is_some() || self.open_resources(open).is_some()
            });
        self.cpu.registers.a[0] = next.unwrap_or(0);
        Ok(())
    }

    /// The databases open before the program opens any given references:
    /// its own, open to read, Graffiti's shortcuts and the ROM's System.
    fn open_before(&mut self) -> Answer {
        let own = self.running.unwrap_or(super::launched::SELF);
        if let Some(&(first, _)) = self.dm.before.first() {
            if self.rom_opened(first) == Some(own) {
                return Ok(());
            }
            // Another program's, launched or come back from.
            for (reference, _) in std::mem::take(&mut self.dm.before) {
                self.dm.rom_open.remove(&reference);
                self.dm.open.remove(&reference);
            }
        }
        let system = self.rom_database_named(b"System");
        let shortcuts = (self.dm.databases.iter())
            .find(|database| database.name == b"Graffiti ShortCuts")
            .map(|database| database.id);
        for (id, mode) in [(Some(own), 1), (shortcuts, 7), (system, 5)] {
            let Some(id) = id else {
                return fault("a database the system keeps open is not there: not measured");
            };
            let reference = self.chunk(8)?;
            if Some(id) == shortcuts {
                self.dm.open.insert(reference, (id, mode));
            } else {
                self.dm.rom_open.insert(reference, id);
            }
            self.dm.before.push((reference, mode));
        }
        Ok(())
    }

    /// The Graffiti shortcuts' table, as the system keeps it.
    pub(super) fn shortcuts_handle(&self) -> Option<u32> {
        let database = self.dm.databases.iter().find(|database| database.name == b"Graffiti ShortCuts")?;
        let table = database.resources.iter().find(|resource| resource.kind == u32::from_be_bytes(*b"macr") && resource.id == 10000);
        Some(table?.handle)
    }

    /// The shortcuts changed: a change counted, and dated [measured:
    /// case:macrocalls].
    pub(super) fn shortcuts_changed(&mut self) {
        let now = self.seconds_now();
        if let Some(database) =
            self.dm.databases.iter_mut().find(|database| database.name == b"Graffiti ShortCuts")
        {
            database.modification += 1;
            database.dates[1] = now;
        }
    }

    /// `Err DmArchiveRecord(DmOpenRef dbP, UInt16 index)`: the record kept
    /// and its chunk, marked deleted and dirty, busy as it was: Memo Pad's
    /// memo archived while it has it is busy after [measured:
    /// case:memodelete#after].
    pub(super) fn dm_archive_record(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 4215, "Err Archiving rec")?;
        let (reference, index) = (self.arg32(0)?, self.arg16(4)?);
        let (database, index) = self.record(reference, index)?;
        database.records[index].attributes |= DELETE | DIRTY;
        database.modification += 1;
        self.dm_error(0)
    }

    /// `Err DmRemoveRecord(DmOpenRef dbP, UInt16 index)`: the record gone;
    /// the modification number up by two.
    pub(super) fn dm_remove_record(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 4090, "Err Removing rec")?;
        let (reference, index) = (self.arg32(0)?, self.arg16(4)?);
        let (database, index) = self.record(reference, index)?;
        let record = database.records.remove(index);
        database.modification += 2;
        if let Some(handle) = record.handle {
            self.free_handle(handle)?;
        }
        self.dm_error(0)
    }

    // --- writing ---------------------------------------------------------

    /// Where a write into a record would go: the record's pointer, which
    /// must be a record's, and the bytes inside it. Outside it is a fatal
    /// error on the reference [seen: "DataMgr.c, Line:5206, `DmWriteCheck`
    /// failed"].
    fn record_target(&self, pointer: u32, offset: u32, count: u32) -> Result<u32, Stop> {
        let inside = self
            .dm
            .databases
            .iter()
            .flat_map(|database| &database.records)
            .filter_map(|record| record.handle)
            .chain(
                self.dm
                    .databases
                    .iter()
                    .flat_map(|database| [database.app_info, database.sort_info])
                    .flatten(),
            )
            // A resource in RAM's as well [measured: case:resedit].
            .chain(
                self.dm
                    .databases
                    .iter()
                    .flat_map(|database| database.resources.iter().map(|resource| resource.handle)),
            )
            .chain(self.dm.loose.iter().copied())
            .find_map(|handle| {
                let (at, size) = self.handle_chunk(handle).ok()?;
                (at == pointer).then_some(size)
            })
            // The program's own resources too, its database in RAM as the
            // others installed are, as Alarm Clock writes its strings.
            .or_else(|| {
                let handle = self.resource_handle_at(pointer)?;
                if !self.is_own_resource(handle) {
                    return None;
                }
                self.resource_size_at(pointer).ok().flatten()
            })
            // Any chunk with a handle, the dynamic heap's too [read out:
            // Palm III ROM 3.0 +$11FEC; measured: case:corpus/cavist-ekeys].
            .or_else(|| self.movable_chunk_size(pointer));
        match inside {
            Some(size) if offset.checked_add(count).is_some_and(|end| end <= size) => {
                Ok(pointer + offset)
            }
            Some(_) => fatal("DataMgr.c", 5206, "DmWriteCheck failed"),
            None => fault(format!("a write into {pointer:08x}, which is no record")),
        }
    }

    /// `Err DmWrite(void *recordP, UInt32 offset, const void *srcP, UInt32
    /// bytes)`.
    pub(super) fn dm_write(&mut self) -> Answer {
        let (pointer, offset, from, count) = (
            self.arg32(0)?,
            self.arg32(4)?,
            self.arg32(8)?,
            self.arg32(12)?,
        );
        let to = self.record_target(pointer, offset, count)?;
        let mut bytes = Vec::with_capacity(count as usize);
        for index in 0..count {
            bytes.push(self.byte(from + index)?);
        }
        self.write(to, &bytes)?;
        self.dm_error(0)
    }

    /// `Err DmStrCopy(void *recordP, UInt32 offset, const Char *srcP)`: the
    /// terminator too.
    pub(super) fn dm_str_copy(&mut self) -> Answer {
        let (pointer, offset) = (self.arg32(0)?, self.arg32(4)?);
        let mut text = self.string(self.arg32(8)?)?;
        text.push(0);
        let to = self.record_target(pointer, offset, text.len() as u32)?;
        self.write(to, &text)?;
        self.dm_error(0)
    }

    /// `Err DmSet(void *recordP, UInt32 offset, UInt32 bytes, UInt8
    /// value)`.
    pub(super) fn dm_set(&mut self) -> Answer {
        let (pointer, offset, count) = (self.arg32(0)?, self.arg32(4)?, self.arg32(8)?);
        let value = self.byte(self.cpu.registers.sp() + 12)?;
        let to = self.record_target(pointer, offset, count)?;
        self.write(to, &vec![value; count as usize])?;
        self.dm_error(0)
    }

    /// `Err DmWriteCheck(void *recordP, UInt32 offset, UInt32 bytes)`.
    pub(super) fn dm_write_check(&mut self) -> Answer {
        let (pointer, offset, count) = (self.arg32(0)?, self.arg32(4)?, self.arg32(8)?);
        self.record_target(pointer, offset, count)?;
        self.dm_error(0)
    }
}

/// A handle's local ID: odd, as a handle's is on the reference; here the
/// handle itself and one. Only an app info's is given.
impl DataManager {
    /// The databases in RAM, in the order they were made: the reset's,
    /// the program's own, those made since. One deleted leaves no place,
    /// and one renamed or written keeps its own [measured: case:dborder].
    pub(super) fn ids_in_order(&self) -> impl Iterator<Item = u32> + '_ {
        let made = move |by_program: bool| {
            (self.databases.iter())
                .filter(move |database| database.program_made == by_program)
                .map(|database| database.id)
        };
        made(false).chain((!self.own_deleted).then_some(super::launched::SELF)).chain(made(true))
    }
}

impl Engine {
    /// The sizes of a made database's records, or resources, for
    /// `DmDatabaseSize`; and whether they are resources.
    pub(super) fn made_record_sizes(&self, id: u32) -> Result<(Vec<u32>, bool), Stop> {
        let Some(database) = self.dm.databases.iter().find(|database| database.id == id) else {
            if id == 0 {
                return no_header();
            }
            return fault(format!("DmDatabaseSize of {id:08x}: no such database"));
        };
        let mut sizes = Vec::new();
        if database.attributes & RESOURCE_DATABASE != 0 {
            for resource in &database.resources {
                sizes.push(self.handle_size(resource.handle)?);
            }
            return Ok((sizes, true));
        }
        for record in &database.records {
            // One deleted, its entry alone [measured: case:dmedges].
            sizes.push(match record.handle {
                Some(handle) => self.handle_size(handle)?,
                None => 0,
            });
        }
        Ok((sizes, false))
    }
}

/// The preferences' databases' names.
pub(super) const UNSAVED_PREFERENCES: &[u8] = b"Unsaved Preferences";
pub(super) const SAVED_PREFERENCES: &[u8] = b"Saved Preferences";

/// What a database's record or resource list holds in its header: 8 for
/// each record, 10 for each resource.
fn entry_bytes(database: &Database) -> u32 {
    8 * database.records.len() as u32 + 10 * database.resources.len() as u32
}

fn local_id(handle: u32) -> u32 {
    handle | 1
}

impl Engine {
    // --- databases made from the ROM's images ----------------------------

    /// A database the reset makes from a program's default image, `dflt`
    /// 1, if one of the ROM's programs has one that answers: made when it
    /// is first asked for, as it is there from the reset on the reference
    /// [measured: case:memopad#find, case:memodb]. Its records are the
    /// image's, attributes and IDs, and its modification number and app
    /// info.
    pub(super) fn default_database(
        &mut self,
        wanted: impl Fn(&palmloom_pdb::Header) -> bool,
    ) -> Result<Option<u32>, Stop> {
        let mut image = None;
        for database in &self.rom_databases {
            let Ok(program) = palmloom_pdb::Database::parse(&database.file) else {
                continue;
            };
            let palmloom_pdb::Entries::Resources(resources) = &program.entries else {
                continue;
            };
            let found = resources
                .iter()
                .find(|resource| resource.kind.0 == *b"dflt" && resource.id == 1);
            if let Some(found) = found
                && let Ok(made) = palmloom_pdb::Database::parse(found.data)
                && wanted(&made.header)
            {
                image = Some(found.data.to_vec());
                break;
            }
        }
        let Some(image) = image else {
            return Ok(None);
        };
        self.database_from_image(&image).map(Some)
    }

    /// A database the host's installer put on the device after the
    /// program (`oracle/host/install.lua`): each resource, or each record
    /// with its attributes, the busy bit off, and unique ID, and its
    /// application information block, its attributes but open, and its
    /// version; what each of the installer's calls counts in its
    /// modification number, and its IDs from after those drawn for its
    /// records [measured: case:installeddb]. Its dates are made now. A sort
    /// information block is not.
    pub(super) fn installed_database(&mut self, image: &[u8]) -> Result<u32, Stop> {
        let Ok(parsed) = palmloom_pdb::Database::parse(image) else {
            return fault("an installed database that does not read");
        };
        if parsed.header.sort_info != 0 {
            return fault("an installed database's sort information: not measured");
        }
        let mut starts: Vec<usize> = vec![image.len()];
        let offset = |data: &[u8]| data.as_ptr() as usize - image.as_ptr() as usize;
        let mut records = Vec::new();
        let mut resources = Vec::new();
        self.beside_begun();
        match &parsed.entries {
            palmloom_pdb::Entries::Records(found) => {
                for record in found {
                    starts.push(offset(record.data));
                    let handle = self.installed_chunk(record.data)?;
                    self.beside_entered(8);
                    records.push(Record {
                        attributes: record.attributes & !BUSY,
                        unique: record.unique_id,
                        handle: Some(handle),
                    });
                }
            }
            palmloom_pdb::Entries::Resources(found) => {
                for resource in found {
                    starts.push(offset(resource.data));
                    let handle = self.installed_chunk(resource.data)?;
                    self.beside_entered(10);
                    resources.push(Resource {
                        kind: u32::from_be_bytes(resource.kind.0),
                        id: resource.id,
                        handle,
                    });
                }
            }
        }
        let app_info = match parsed.header.app_info as usize {
            0 => None,
            start => {
                let end = starts.iter().copied().filter(|&at| at > start).min();
                let bytes = &image[start..end.unwrap_or(image.len())];
                Some(self.installed_chunk(bytes)?)
            }
        };
        // A record made, let go of dirty and its information set, a
        // resource made, and the header set at the last; an ID drawn for
        // each record, though it is given the image's.
        let modification = (records.len() * 4 + resources.len() + 1) as u32;
        let next_id = self.first_id() + records.len() as u32;
        self.dm.made += 1;
        let id = self.dm.made * 2;
        let now = self.seconds_now();
        self.dm.databases.push(Database {
            id,
            name: parsed.header.name.clone(),
            creator: u32::from_be_bytes(parsed.header.creator.0),
            kind: u32::from_be_bytes(parsed.header.kind.0),
            modification,
            records,
            opens: 0,
            next_id,
            app_info,
            sort_info: None,
            attributes: parsed.header.attributes & !OPEN,
            version: parsed.header.version,
            dates: [now, now, 0],
            resources,
            program_made: true,
            baseline: 0,
            header: None,
        });
        Ok(id)
    }

    /// The header of a database made in RAM.
    pub(super) fn ram_header(&self, id: u32) -> Option<palmloom_pdb::Header> {
        let held = self.dm.databases.iter().find(|held| held.id == id)?;
        let [created, modified, backed_up] = held.dates;
        Some(palmloom_pdb::Header {
            name: held.name.clone(),
            attributes: held.attributes,
            version: held.version,
            created,
            modified,
            backed_up,
            modification_number: held.modification,
            app_info: held.app_info.map_or(0, |handle| handle | 1),
            sort_info: held.sort_info.map_or(0, |handle| handle | 1),
            kind: palmloom_pdb::FourCc(held.kind.to_be_bytes()),
            creator: palmloom_pdb::FourCc(held.creator.to_be_bytes()),
            unique_id_seed: held.next_id,
        })
    }

    /// How many letters the name of a database in the program's memory has.
    pub(super) fn held_name_length(&self, id: u32) -> usize {
        self.dm.databases.iter().find(|held| held.id == id).map_or(0, |held| held.name.len())
    }

    /// The header and the resources of a program installed beside the one
    /// a case is of; none of any other database.
    pub(super) fn ram_program(&self, id: u32) -> Result<Option<super::OwnProgram>, Stop> {
        let Some(held) = self.dm.databases.iter().find(|held| held.id == id && !held.resources.is_empty()) else {
            return Ok(None);
        };
        let Some(header) = self.ram_header(id) else {
            return Ok(None);
        };
        let mut resources = Vec::new();
        for resource in &held.resources {
            let (at, size) = self.handle_chunk(resource.handle)?;
            resources.push((palmloom_pdb::FourCc(resource.kind.to_be_bytes()), resource.id, self.bytes(at, size)?));
        }
        Ok(Some((header, resources)))
    }

    /// A chunk of the storage heap's holding these bytes.
    fn installed_chunk(&mut self, bytes: &[u8]) -> Result<u32, Stop> {
        if bytes.is_empty() {
            return fault("an installed entry of no bytes, which the installer leaves out");
        }
        let Some(handle) = self.new_handle(STORAGE_HEAP, bytes.len() as u32)? else {
            return fault("no room for an installed database");
        };
        let (at, _) = self.handle_chunk(handle)?;
        self.write(at, bytes)?;
        Ok(handle)
    }

    pub(super) fn database_from_image(&mut self, image: &[u8]) -> Result<u32, Stop> {
        let Ok(parsed) = palmloom_pdb::Database::parse(image) else {
            return fault("a default image that does not read");
        };
        let palmloom_pdb::Entries::Records(found) = &parsed.entries else {
            return fault("a default image of resources: not measured");
        };
        let offset = |data: &[u8]| data.as_ptr() as usize - image.as_ptr() as usize;
        let mut records = Vec::new();
        for record in found {
            let Some(handle) = self.new_handle(STORAGE_HEAP, record.data.len() as u32)? else {
                return fault("no room for a default record");
            };
            let (at, _) = self.handle_chunk(handle)?;
            self.write(at, record.data)?;
            // Made as a program makes one, so dirty [measured:
            // case:todoedit, To Do's default record].
            records.push(Record {
                attributes: record.attributes | DIRTY,
                unique: record.unique_id,
                handle: Some(handle),
            });
        }
        let app_info = match parsed.header.app_info as usize {
            0 => None,
            start => {
                let end = found
                    .iter()
                    .map(|record| offset(record.data))
                    .filter(|&at| at > start)
                    .min()
                    .unwrap_or(image.len());
                let bytes = &image[start..end];
                let Some(handle) = self.new_handle(STORAGE_HEAP, bytes.len() as u32)? else {
                    return fault("no room for a default app info");
                };
                let (at, _) = self.handle_chunk(handle)?;
                self.write(at, bytes)?;
                Some(handle)
            }
        };
        self.dm.made += 1;
        let id = self.dm.made * 2;
        // An image's seed of nought is the system's, as a new database's
        // [measured: case:memoedit#after].
        if long(image, 68) != 0 {
            return fault("a default image with an ID seed: not measured");
        }
        let next_id = FIRST_ID;
        self.dm.databases.push(Database {
            id,
            name: parsed.header.name.clone(),
            creator: u32::from_be_bytes(parsed.header.creator.0),
            kind: u32::from_be_bytes(parsed.header.kind.0),
            modification: parsed.header.modification_number,
            records,
            opens: 0,
            next_id,
            app_info,
            sort_info: None,
            // The image's attributes but open, as NetworkDB's has it, and
            // its dates, but modified when made [measured: case:ramcontents,
            // LauncherDB's backup attribute, each one's dates].
            attributes: parsed.header.attributes & !OPEN,
            version: parsed.header.version,
            dates: [parsed.header.created, self.seconds_now(), parsed.header.backed_up],
            resources: Vec::new(),
            program_made: false,
            baseline: 0,
            header: None,
        });
        Ok(id)
    }

    /// `DmOpenRef DmOpenDatabaseByTypeCreator(UInt32 type, UInt32 creator,
    /// UInt16 mode)`: the first database of both; none, nil and
    /// `dmErrCantFind`.
    pub(super) fn dm_open_database_by_type_creator(&mut self) -> Answer {
        let (kind, creator, mode) = (self.arg32(0)?, self.arg32(4)?, self.arg16(8)?);
        let found = self
            .dm
            .databases
            .iter()
            .find(|database| database.kind == kind && database.creator == creator)
            .map(|database| database.id);
        let found = match found {
            Some(id) => Some(id),
            None => match self.default_database(|header| {
                header.kind.0 == kind.to_be_bytes() && header.creator.0 == creator.to_be_bytes()
            })? {
                Some(id) => Some(id),
                None if (kind, creator) == super::sounds::MIDI_KINDS => self.midi_sounds()?,
                None => None,
            },
        };
        // The program's own too, as Duel opens its own [measured:
        // case:romopened#own, by type].
        let own = &self.own.0;
        let is_own = own.kind.0 == kind.to_be_bytes() && own.creator.0 == creator.to_be_bytes();
        let Some(id) = found else {
            if is_own {
                self.dm.last_error = 0;
                return self.open_kept(super::launched::SELF, mode);
            }
            self.dm.last_error = ERR_CANT_FIND;
            self.cpu.registers.a[0] = 0;
            return Ok(());
        };
        // Found, the last error nought [measured: case:lasterr].
        self.dm.last_error = 0;
        self.open_made(id, mode)
    }

    /// What `DmGetLastErr` answers next.
    pub(super) fn set_last_error(&mut self, error: u32) {
        self.dm.last_error = error;
    }

    fn open_made(&mut self, id: u32, mode: u16) -> Answer {
        let Some(database) = self.database(id) else {
            return fault(format!("{id:08x}: no such database"));
        };
        let read_only = database.attributes & 0x0002 != 0;
        if let Some(error) = self.open_refused(id, mode, read_only) {
            return self.not_opened(error);
        }
        let Some(reference) = self.new_reference(id)? else {
            return self.not_opened(ERR_MEMORY);
        };
        if let Some(database) = self.database(id) {
            database.opens += 1;
        }
        self.keep_open(reference, id, mode);
        self.dm.order.push(reference);
        self.cpu.registers.a[0] = reference;
        Ok(())
    }

    /// `MemPtr MemLocalIDToLockedPtr(LocalID local, UInt16 cardNo)`: of a
    /// handle's local ID, its chunk locked; of a database's ID in RAM, its
    /// header, as the Launcher reads a program's version without a version
    /// resource [measured: case:dbheader, the probe's own;
    /// case:corpus/launcherinfotwo, another's].
    pub(super) fn mem_local_id_to_locked_ptr(&mut self) -> Answer {
        let local = self.arg32(0)?;
        if local == 0 {
            return no_header();
        }
        if local == super::launched::SELF || self.ram_header(local).is_some() {
            self.cpu.registers.a[0] = self.header_chunk(local)?;
            return Ok(());
        }
        // Of a handle, as MAM locks one before it is its app info, its
        // chunk locked, as `MemHandleLock` would; of a pointer, itself
        // [measured: case:traps40].
        let at = match self.local_named(local) {
            Some((true, handle)) => self.lock_handle(handle)?,
            Some((false, pointer)) => pointer,
            None => return fault(format!("MemLocalIDToLockedPtr of {local:08x}: no chunk's")),
        };
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    // --- records by category ---------------------------------------------

    /// Whether a record is one of a category, as the routines by category
    /// see it: not deleted, not secret unless shown.
    fn in_category(record: &Record, mode: u16, category: u16) -> bool {
        record.attributes & DELETE == 0
            && (mode & SHOW_SECRET != 0 || record.attributes & SECRET == 0)
            && (category == ALL_CATEGORIES || u16::from(record.attributes & CATEGORY) == category)
    }

    /// The indexes of a category's records, in order.
    fn category_indexes(&mut self, reference: u32, category: u16) -> Result<Vec<u16>, Stop> {
        let (database, mode) = self.opened(reference)?;
        Ok(database
            .records
            .iter()
            .enumerate()
            .filter(|(_, record)| Self::in_category(record, mode, category))
            .map(|(index, _)| index as u16)
            .collect())
    }

    /// `MemHandle DmQueryNextInCategory(DmOpenRef dbP, UInt16 *indexP,
    /// UInt16 category)`: the first of the category from the index on,
    /// and the index made its; none, nil and the index as it was
    /// [measured: case:memodb#memodb].
    pub(super) fn dm_query_next_in_category(&mut self) -> Answer {
        let (reference, at, category) = (self.arg32(0)?, self.arg32(4)?, self.arg16(8)?);
        let from = self.read16(at)?;
        let found = self
            .category_indexes(reference, category)?
            .into_iter()
            .find(|&index| index >= from);
        // The last error its own [read out: +$1171C, +$117A8; measured:
        // case:lasterr2].
        self.dm.last_error = if found.is_some() { 0 } else { ERR_INDEX_OUT_OF_RANGE };
        let Some(index) = found else {
            self.cpu.registers.a[0] = 0;
            return Ok(());
        };
        self.write16(at, index)?;
        let (database, index) = self.record(reference, index)?;
        self.cpu.registers.a[0] = database.records[index].handle.unwrap_or(0);
        Ok(())
    }

    /// `Err DmSeekRecordInCategory(DmOpenRef dbP, UInt16 *indexP, Int16
    /// offset, Int16 direction, UInt16 category)`: from the index, the
    /// first of the category that way, then as many more as the offset;
    /// the index made each found in turn, so that where one is not found
    /// it is the last that was, and `dmErrSeekFailed`
    /// [measured: case:memodb#memodb].
    pub(super) fn dm_seek_record_in_category(&mut self) -> Answer {
        let (reference, at) = (self.arg32(0)?, self.arg32(4)?);
        let (offset, direction) = (self.arg16(8)? as i16, self.arg16(10)? as i16);
        let category = self.arg16(12)?;
        // A seek's last error is its own, none when it finds one: the
        // Address Book asks `DmGetLastErr` after each, a failed seek before
        // [measured: case:address#first, its two rows].
        self.dm.last_error = 0;
        let indexes = self.category_indexes(reference, category)?;
        let mut index = self.read16(at)?;
        let backward = direction < 0;
        for step in 0..=offset.max(0) {
            let next = if backward {
                indexes
                    .iter()
                    .rev()
                    .find(|&&i| if step == 0 { i <= index } else { i < index })
            } else {
                indexes
                    .iter()
                    .find(|&&i| if step == 0 { i >= index } else { i > index })
            };
            let Some(&next) = next else {
                return self.dm_error(ERR_SEEK_FAILED);
            };
            index = next;
            self.write16(at, index)?;
        }
        self.dm_error(0)
    }

    /// `UInt16 DmPositionInCategory(DmOpenRef dbP, UInt16 index, UInt16
    /// category)`: how many of the category are before the index; of one
    /// not in it, one less, where any are [read out: Palm III ROM 3.0
    /// +$117D0; measured: case:dmcalls].
    pub(super) fn dm_position_in_category(&mut self) -> Answer {
        let (reference, index, category) = (self.arg32(0)?, self.arg16(4)?, self.arg16(6)?);
        // No last error [read out: +$117FA; measured: case:lasterr2].
        self.dm.last_error = 0;
        let through = self
            .category_indexes(reference, category)?
            .into_iter()
            .filter(|&i| i <= index)
            .count();
        self.cpu.registers.d[0] = through.saturating_sub(1) as u32;
        Ok(())
    }

    /// `UInt16 CategoryFind(DmOpenRef db, Char *name)`: the index of the
    /// category of that name [measured: case:expensemenus#confirm,
    /// Expense's purge of Unfiled]; none of it, 255 [measured:
    /// case:dmedges].
    pub(super) fn category_find(&mut self) -> Answer {
        let (reference, name) = (self.arg32(0)?, self.arg32(4)?);
        let name = self.string(name)?;
        let names = self.category_names(reference)?;
        let index = names.iter().position(|label| *label == name);
        self.cpu.registers.d[0] = index.map_or(255, |index| index as u32);
        Ok(())
    }

    /// `UInt16 CategoryGetNext(DmOpenRef db, UInt16 index)`: the next
    /// category by name, as `StrCompare` orders them, that has a record;
    /// from all of them the first; past the last, and from Unfiled, all of
    /// them again; from one with no name, the same as past the last [read
    /// out: +$31E82; measured: case:smallcalls].
    pub(super) fn category_get_next(&mut self) -> Answer {
        let (reference, index) = (self.arg32(0)?, self.arg16(4)?);
        self.cpu.registers.d[0] = u32::from(ALL_CATEGORIES);
        if index == 0 {
            return Ok(());
        }
        let order = |name: &[u8]| -> Vec<u8> {
            name.iter().map(|&byte| crate::collation::VALUE[usize::from(byte)]).collect()
        };
        let mut named: Vec<(Vec<u8>, u16)> = (0..)
            .zip(self.category_names(reference)?)
            .skip(1)
            .filter(|(_, name)| !name.is_empty())
            .map(|(at, name)| (order(&name), at))
            .collect();
        named.sort();
        // Found by its name, the first of any alike, and each after it the
        // first category of its name [read out: +$31F0E, +$31F3C;
        // measured: case:syscalls#CategoryGetNext].
        let first = |key: &[u8]| named.iter().find(|(other, _)| other == key).map(|&(_, at)| at);
        let from = if index == ALL_CATEGORIES {
            0
        } else {
            let key = named.iter().find(|&&(_, at)| at == index).map(|(key, _)| key);
            key.and_then(|key| named.iter().position(|(other, _)| other == key)).map_or(named.len(), |at| at + 1)
        };
        for at in named[from..].iter().filter_map(|(key, _)| first(key)) {
            if !self.category_indexes(reference, at)?.is_empty() {
                self.dm.last_error = 0;
                self.cpu.registers.d[0] = u32::from(at);
                return Ok(());
            }
            self.dm.last_error = ERR_SEEK_FAILED;
        }
        Ok(())
    }

    /// `void CategoryGetName(DmOpenRef db, UInt16 index, Char *name)`: the
    /// app info's label of the category, as the standard app info has
    /// them, sixteen of sixteen bytes after a word [measured:
    /// case:memodb#memodb].
    pub(super) fn category_get_name(&mut self) -> Answer {
        let (reference, index, name) = (self.arg32(0)?, self.arg16(4)?, self.arg32(6)?);
        // All of them: the system's name for that [measured:
        // case:category#names].
        if index == ALL_CATEGORIES {
            return self.write(name, b"All\0");
        }
        if index > 15 {
            return fatal("Category.c", 462, "Bad Category");
        }
        let (database, _) = self.opened(reference)?;
        let Some(app_info) = database.app_info else {
            return no_chunk();
        };
        let (at, _) = self.handle_chunk(app_info)?;
        let label = self.string(at + 2 + u32::from(index) * 16)?;
        self.write(name, &label)?;
        self.write(name + label.len() as u32, &[0])
    }
}

impl Engine {
    /// `void CategorySetName(DmOpenRef db, UInt16 index, const Char
    /// *nameP)`, in the standard app info [measured: case:categorysetname]:
    /// a name copied in, and its category's renamed bit set; a category
    /// that had no name, its first byte 0, given a new unique id too (#delta,
    /// #again, #five), and one that had a name keeping its id (#renamed). An
    /// empty name is a name as others are: it makes the first byte 0, and
    /// its category's bit set, and an id given it where it had none (#empty;
    /// case:categoryedges#unnamed). NULL makes it 0 and clears the bit
    /// (#none, #none0). A name longer than its place runs on into the next
    /// category's [read out: Palm III ROM 3.0 +$31CD8; measured:
    /// case:categoryedges#long].
    pub(super) fn category_set_name(&mut self) -> Answer {
        let (reference, index, name) = (self.arg32(0)?, self.arg16(4)?, self.arg32(6)?);
        if index > 15 {
            return fault("CategorySetName of a category past 15: not measured");
        }
        let (database, _) = self.opened(reference)?;
        let Some(app_info) = database.app_info else {
            return no_chunk();
        };
        let (at, _) = self.handle_chunk(app_info)?;
        let label = at + 2 + u32::from(index) * 16;
        let bit = 1u16 << index;
        let renamed = self.read16(at)?;
        if name == 0 {
            self.write(label, &[0])?;
            return self.write16(at, renamed & !bit);
        }
        let text = self.string(name)?;
        if self.byte(label)? == 0 {
            self.new_category_id(at, u32::from(index))?;
        }
        self.write(label, &text)?;
        self.write(label + text.len() as u32, &[0])?;
        self.write16(at, renamed | bit)
    }

    /// A category given a new unique id, the last, as it becomes: one past
    /// the last, 0 past 127, and past any another category has [read out:
    /// Palm III ROM 3.0 +$317CE; measured: case:categoryedges#past it].
    fn new_category_id(&mut self, at: u32, index: u32) -> Answer {
        let next = |id: u8| if id >= 127 { 0 } else { id + 1 };
        let used = self.bytes(at + 258, 16)?;
        let mut unique = next(self.byte(at + 274)?);
        while used.contains(&unique) {
            unique = next(unique);
        }
        self.write(at + 258 + index, &[unique])?;
        self.write(at + 274, &[unique])
    }

    /// A database's sixteen category names, from its app info as the
    /// standard app info has them.
    pub(super) fn category_names(&mut self, reference: u32) -> Result<Vec<Vec<u8>>, Stop> {
        let (database, _) = self.opened(reference)?;
        let Some(app_info) = database.app_info else {
            // [measured: case:declined].
            return no_chunk().map(|()| Vec::new());
        };
        let (at, _) = self.handle_chunk(app_info)?;
        (0..16)
            .map(|index| self.string(at + 2 + index * 16))
            .collect()
    }
}

impl Engine {
    /// A category given a name, as Edit Categories gives it [measured:
    /// case:memocatedit#after, case:memocatrename#after, the app info's
    /// bytes]: the name copied over the one before with its terminator,
    /// what is past it left; the category marked renamed; its unique ID
    /// the last one's `step` after, and the last that: two for New, one
    /// for Rename.
    pub(super) fn set_category(
        &mut self,
        reference: u32,
        index: usize,
        name: &[u8],
        step: u8,
    ) -> Answer {
        let (database, _) = self.opened(reference)?;
        let Some(app_info) = database.app_info else {
            return fault("a category set in a database with no app info");
        };
        let (at, _) = self.handle_chunk(app_info)?;
        let label = at + 2 + index as u32 * 16;
        self.write(label, name)?;
        self.write(label + name.len() as u32, &[0])?;
        let renamed = self.read16(at)? | 1 << index;
        self.write16(at, renamed)?;
        for _ in 0..step {
            self.new_category_id(at, index as u32)?;
        }
        Ok(())
    }
}

impl Engine {
    /// `void CategoryInitialize(AppInfoPtr appInfoP, UInt16
    /// localizedAppInfoStrID)`: the categories named from the program's
    /// `tAIS`, its strings one after another, a name to each category it
    /// has one for, copied with its terminator, and the category marked
    /// renamed; every category's unique ID its index, and the last ID
    /// fifteen [measured: case:expense#after, Expense's new database, its
    /// app info's bytes; its trace: `StrLen`, `DmStrCopy`, `DmWrite` and
    /// `DmSet` for each]. A category with no name in it is left as it
    /// was: Expense has cleared them all before. Its cost, of three
    /// categories, 148,200 clocks (case:trapcost21); of more, not measured.
    pub(super) fn category_initialize(&mut self) -> Answer {
        let (at, id) = (self.arg32(0)?, self.arg16(4)?);
        // Its names looked for along the program's resources, and each
        // copied (case:trapcost21; DietLog's four, WeightLo's and Kids'
        // Pilot's, traced, within 5,000).
        self.cpu.cycles += 126_500 + (391.0 * self.own_position(*b"tAIS", id)) as u64;
        // None of them, nothing done [read out: Palm III ROM 3.0 +$32776;
        // measured: case:categoryedges#initialize].
        let Some(strings) = self.any_resource(*b"tAIS", id) else {
            return Ok(());
        };
        let mut names = strings.split(|&byte| byte == 0);
        let mut renamed = self.read16(at)?;
        for index in 0..16u32 {
            let name = names.next().unwrap_or_default();
            if !name.is_empty() {
                self.cpu.cycles += 6_470;
                let label = at + 2 + index * 16;
                self.write(label, name)?;
                self.write(label + name.len() as u32, &[0])?;
                renamed |= 1 << index;
            }
            self.write(at + 258 + index, &[index as u8])?;
        }
        self.write16(at, renamed)?;
        self.write(at + 274, &[15])
    }

    /// Whether a category holds a record, not deleted, as
    /// `DmSeekRecordInCategory` finds one.
    pub(super) fn category_holds(&mut self, reference: u32, index: usize) -> Result<bool, Stop> {
        let (database, _) = self.opened(reference)?;
        Ok(database.records.iter().any(|record| {
            record.attributes & DELETE == 0 && usize::from(record.attributes & CATEGORY) == index
        }))
    }

    /// A category deleted, as Edit Categories' Delete deletes one with no
    /// record in it [measured: case:memocatrename#after, the app info's
    /// bytes]: its name's first byte nought, the rest left, its renamed
    /// mark cleared, its unique ID kept. Its records are moved to the
    /// first category, Unfiled, and marked dirty with `DmMoveCategory`,
    /// which puts the modification number up by one, with none to move
    /// too [measured: case:memocatrename#modifications,
    /// case:memocatdelete#after; their traces: `DmSeekRecordInCategory`,
    /// `DmMoveCategory`, `CategorySetName`].
    pub(super) fn delete_category(&mut self, reference: u32, index: usize) -> Answer {
        self.merge_category(reference, index, 0)
    }

    /// A category's records put in another, dirty, and it then without a
    /// name, as `delete_category` does with Unfiled [measured:
    /// case:memocatmerge#merged, Edit Categories' Rename to a name had].
    pub(super) fn merge_category(&mut self, reference: u32, index: usize, into: usize) -> Answer {
        let (database, _) = self.opened(reference)?;
        database.modification += 1;
        for record in &mut database.records {
            if usize::from(record.attributes & CATEGORY) == index {
                record.attributes = (record.attributes & !CATEGORY) | into as u8 | DIRTY;
            }
        }
        let Some(app_info) = database.app_info else {
            return fault("a category deleted in a database with no app info");
        };
        let (at, _) = self.handle_chunk(app_info)?;
        self.write(at + 2 + index as u32 * 16, &[0])?;
        let renamed = self.read16(at)? & !(1 << index);
        self.write16(at, renamed)
    }
}

/// The widest a category trigger's label may be [read out: Palm III ROM 3.0
/// +$31E4C; measured: case:category#labels, case:categoryedges#labels].
const TRIGGER_FITS: i32 = 70;

impl Engine {
    /// `void CategorySetTriggerLabel(ControlType *ctl, Char *name)`: the
    /// name cut, where it is too wide, to as much as fits with "..." after
    /// it, in place, and made the trigger's label [measured:
    /// case:category#labels].
    pub(super) fn category_set_trigger_label(&mut self) -> Answer {
        let (control, name) = (self.arg32(0)?, self.arg32(4)?);
        self.set_category_label(control, name)
    }

    /// A category trigger's label set, as `CategorySetTriggerLabel` sets
    /// it.
    pub(super) fn set_category_label(&mut self, control: u32, name: u32) -> Answer {
        self.truncate_category(name, TRIGGER_FITS)?;
        self.set_label(control, name)
    }

    /// `void CategoryTruncateName(Char *name, UInt16 maxWidth)`: a name
    /// that fits in the standard font left as it is [measured:
    /// case:dateprefs, the Date Book's alarm sound]; one too wide cut where
    /// it is (`truncate_category`).
    pub(super) fn category_truncate_name(&mut self) -> Answer {
        self.truncate_category(self.arg32(0)?, i32::from(self.arg16(4)?))
    }

    /// A name wider than that in the standard font cut to the letters that
    /// fit with three dots after them, twelve of them at most, and the dots
    /// written over the rest [read out: Palm III ROM 3.0 +$31D90; measured:
    /// case:titlecalls#category].
    pub(super) fn truncate_category(&mut self, name: u32, most: i32) -> Answer {
        let mut text = self.string(name)?;
        if Self::measured(0, &text)?.0 <= most {
            return Ok(());
        }
        let dots = Self::measured(0, b"...")?.0;
        while !text.is_empty() && Self::measured(0, &text)?.0 + dots > most {
            text.pop();
        }
        text.truncate(12);
        text.extend_from_slice(b"...\0");
        self.write(name, &text)
    }
}

fn long(bytes: &[u8], at: usize) -> u32 {
    bytes
        .get(at..at + 4)
        .map_or(0, |b| u32::from_be_bytes([b[0], b[1], b[2], b[3]]))
}

/// `DmFindSortPosition`'s search, waiting on the program's comparator:
/// the bounds, the record compared, and what the comparator is given.
#[derive(Debug, Clone, PartialEq, Eq)]
pub(super) struct Search {
    reference: u32,
    low: u16,
    high: u16,
    probe: u16,
    /// Past an equal record, going on through those equal.
    equal: bool,
    new_record: u32,
    new_info: u32,
    compare: u32,
    other: u16,
    app_info: u32,
    resume: u32,
    sp: u32,
    /// `DmFindSortPositionV10`'s: the comparator given the two records
    /// and the number asked, nothing more.
    v10: bool,
}

impl Engine {
    /// `MemPtr MemLocalIDToGlobal(LocalID local, UInt16 cardNo)`: of a
    /// handle's local ID, the handle, a record's as PIMC reads it; of a
    /// pointer's, the pointer [measured: case:traps40].
    pub(super) fn mem_local_id_to_global(&mut self) -> Answer {
        let local = self.arg32(0)?;
        if local == 0 {
            return no_chunk();
        }
        let Some((_, global)) = self.local_named(local) else {
            return fault(format!("MemLocalIDToGlobal of {local:08x}: no chunk's"));
        };
        self.cpu.registers.a[0] = global;
        Ok(())
    }

    /// `MemPtr MemLocalIDToPtr(LocalID local, UInt16 cardNo)`: of a
    /// handle's local ID, its chunk, not locked; of a pointer's, the
    /// pointer [measured: case:traps40].
    pub(super) fn mem_local_id_to_ptr(&mut self) -> Answer {
        let local = self.arg32(0)?;
        let at = match self.local_named(local) {
            Some((true, handle)) => self.handle_chunk(handle)?.0,
            Some((false, pointer)) => pointer,
            None => return fault(format!("MemLocalIDToPtr of {local:08x}: no chunk's")),
        };
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// `LocalID MemPtrToLocalID(MemPtr p)`: of a chunk of no handle, the
    /// pointer, even [measured: case:traps40]. Of any other address, how far
    /// it is into its card, whatever is there [read out: +$A99C; measured:
    /// case:declined].
    pub(super) fn mem_ptr_to_local_id(&mut self) -> Answer {
        const CARD: u32 = 0x1000_0000;
        let pointer = self.arg32(0)?;
        self.cpu.registers.d[0] = if self.local_named(pointer) == Some((false, pointer)) {
            pointer
        } else if pointer < CARD {
            pointer.wrapping_sub(CARD)
        } else {
            pointer % CARD
        };
        Ok(())
    }

    /// A loose chunk freed is no longer one.
    pub(super) fn forget_loose(&mut self, handle: u32) {
        self.dm.loose.retain(|&loose| loose != handle);
    }

    /// `MemHandle DmNewHandle(DmOpenRef dbP, UInt32 size)`: a chunk of the
    /// storage heap, of no record yet; in D0 as well as A0, as Puzzle takes
    /// it, and nought in both where it cannot be made, `DmGetLastErr` left
    /// as it was [measured: case:newhandle, 100 to 2,000,000 bytes].
    pub(super) fn dm_new_handle(&mut self) -> Answer {
        let size = self.arg32(4)?;
        // None of no bytes [read out: +$12282; measured:
        // case:unrun6#0 bytes].
        let handle = if size == 0 { None } else { self.new_handle(STORAGE_HEAP, size)? }.unwrap_or(0);
        if handle != 0 {
            self.dm.loose.push(handle);
        }
        self.cpu.registers.a[0] = handle;
        self.cpu.registers.d[0] = handle;
        Ok(())
    }

    /// `Err DmDetachRecord(DmOpenRef dbP, UInt16 index, MemHandle
    /// *oldHP)`: the record taken out, its handle given; the modification
    /// number up by one [measured: case:sorting#detach].
    pub(super) fn dm_detach_record(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 2965, "Err Detaching Rec")?;
        let (reference, index, out) = (self.arg32(0)?, self.arg16(4)?, self.arg32(6)?);
        let (database, index) = self.record(reference, index)?;
        let record = database.records.remove(index);
        database.modification += 1;
        self.dm.loose.extend(record.handle);
        self.out32(out, record.handle.unwrap_or(0))?;
        self.dm_error(0)
    }

    /// `Err DmAttachRecord(DmOpenRef dbP, UInt16 *atP, MemHandle newH,
    /// MemHandle *oldHP)`: with somewhere for the old handle, the record at
    /// the index given the new chunk, its attributes and ID kept, and the
    /// old handle given; without, a new record at the index, or at the end
    /// where that is past it, dirty, with the next ID. The modification
    /// number up by one either way [measured: case:sorting#attach,
    /// case:sorting#replace, case:sorting#past].
    pub(super) fn dm_attach_record(&mut self) -> Answer {
        self.records_writable(self.arg32(0)?, 2888, "Err Attaching rec")?;
        let (reference, at, handle, old) = (
            self.arg32(0)?,
            self.arg32(4)?,
            self.arg32(8)?,
            self.arg32(12)?,
        );
        let asked = self.read16(at)?;
        self.dm.loose.retain(|&loose| loose != handle);
        if old != 0 {
            let (database, index) = self.record(reference, asked)?;
            let was = database.records[index].handle.replace(handle);
            database.modification += 1;
            self.dm.loose.extend(was);
            self.write32(old, was.unwrap_or(0))?;
            return self.dm_error(0);
        }
        let (database, _) = self.opened(reference)?;
        let index = usize::from(asked).min(database.records.len());
        database.records.insert(
            index,
            Record {
                attributes: DIRTY,
                unique: database.next_id,
                handle: (handle != 0).then_some(handle),
            },
        );
        // No room for the list with it [read out: +$FF20].
        if !self.lists_placed()? {
            self.opened(reference)?.0.records.remove(index);
            self.dm.loose.extend((handle != 0).then_some(handle));
            return self.dm_error(ERR_MEMORY);
        }
        let (database, _) = self.opened(reference)?;
        database.next_id += 1;
        database.modification += 1;
        self.write16(at, index as u16)?;
        self.dm_error(0)
    }

    /// `UInt16 DmFindSortPosition(DmOpenRef dbP, void *newRecord,
    /// SortRecordInfoPtr newRecordInfo, DmComparF *compar, Int16 other)`:
    /// where a record would go among those sorted, the comparator asked of
    /// the new record and each it is compared with. A search of halves,
    /// from the whole: the middle record, (low + high) / 2 with high past
    /// the last; less, it is the new high; more, the new low is past it;
    /// equal, the records after it are asked in turn until one is not, and
    /// that is the place. A deleted record in the middle is the new high,
    /// as if it were more, and nothing asked [read out: Palm III ROM 3.0
    /// +$10F64; measured: case:sorting#search, case:sorting#deleted]; none
    /// but deleted down to the low, the low is the place
    /// [measured: case:sortdeleted, case:sortdeleted2]. The comparator is given the new record and
    /// its information, the other's and its own -- its attributes and ID
    /// -- the number asked, and the app info's handle.
    pub(super) fn dm_find_sort_position(&mut self) -> Answer {
        let reference = self.arg32(0)?;
        let (new_record, new_info, compare) = (self.arg32(4)?, self.arg32(8)?, self.arg32(12)?);
        let other = self.arg16(16)?;
        self.find_sort_position(reference, [new_record, new_info, compare], other, false)
    }

    /// `UInt16 DmFindSortPositionV10(DmOpenRef dbP, void *newRecord,
    /// DmComparF *compar, Int16 other)`, Palm OS 1.0's: searched as
    /// `DmFindSortPosition` searches, the same records compared in the same
    /// order, the comparator given the new record, the other and the
    /// number asked [measured: case:traps38].
    pub(super) fn dm_find_sort_position_v10(&mut self) -> Answer {
        let reference = self.arg32(0)?;
        let (new_record, compare) = (self.arg32(4)?, self.arg32(8)?);
        let other = self.arg16(12)?;
        self.find_sort_position(reference, [new_record, 0, compare], other, true)
    }

    fn find_sort_position(
        &mut self,
        reference: u32,
        [new_record, new_info, compare]: [u32; 3],
        other: u16,
        v10: bool,
    ) -> Answer {
        let (database, _) = self.opened(reference)?;
        let high = database.records.len() as u16;
        let app_info = database.app_info.unwrap_or(0);
        let search = Search {
            reference,
            low: 0,
            high,
            probe: 0,
            equal: false,
            new_record,
            new_info,
            compare,
            other,
            app_info,
            resume: self.cpu.registers.pc,
            sp: self.cpu.registers.sp(),
            v10,
        };
        self.search_on(search)
    }

    /// The next comparison, or the place found.
    fn search_on(&mut self, mut search: Search) -> Answer {
        if search.equal {
            let count = self.opened(search.reference)?.0.records.len() as u16;
            search.probe += 1;
            if search.probe >= count {
                // Asked for all the same [read out: +$10F64; measured:
                // case:lasterr2].
                self.dm.last_error = ERR_INDEX_OUT_OF_RANGE;
                return self.search_done(&search, search.probe);
            }
            // A deleted record ends a run of equal ones: the place is it,
            // nothing more asked [measured: case:sortdeleted2, "abbD",
            // "abbDb", "bDb"].
            if self.is_deleted(search.reference, search.probe)? {
                self.dm.last_error = ERR_RECORD_DELETED;
                return self.search_done(&search, search.probe);
            }
            return self.compare_with(search);
        }
        if search.low >= search.high {
            return self.search_done(&search, search.low);
        }
        search.probe = u16::midpoint(search.low, search.high);
        while self.is_deleted(search.reference, search.probe)? {
            search.high = search.probe;
            self.dm.last_error = ERR_RECORD_DELETED;
            if search.low >= search.high {
                return self.search_done(&search, search.low);
            }
            search.probe = u16::midpoint(search.low, search.high);
        }
        self.compare_with(search)
    }

    fn is_deleted(&mut self, reference: u32, index: u16) -> Result<bool, Stop> {
        let (database, index) = self.record(reference, index)?;
        Ok(database.records[index].attributes & DELETE != 0)
    }

    fn compare_with(&mut self, search: Search) -> Answer {
        let (database, index) = self.record(search.reference, search.probe)?;
        let record = database.records[index].clone();
        let Some(handle) = record.handle else {
            return fault("DmFindSortPosition of a record with no chunk");
        };
        let (at, _) = self.handle_chunk(handle)?;
        self.dm.last_error = 0;
        self.cpu.cycles += COMPARED;
        if search.v10 {
            let mut sp = search.sp - 2;
            self.write16(sp, search.other)?;
            sp -= 4;
            self.write32(sp, at)?;
            sp -= 4;
            self.write32(sp, search.new_record)?;
            sp -= 4;
            self.write32(sp, super::CALLED_BACK)?;
            self.cpu.registers.set_sp(sp);
            self.cpu.registers.pc = search.compare;
            self.forms.waiting.push(super::forms::Waiting::Sorting(Box::new(search)));
            return Ok(());
        }
        // Its information under the stack, then the arguments.
        let info = search.sp - 4;
        let unique = record.unique.to_be_bytes();
        self.write(info, &[record.attributes, unique[1], unique[2], unique[3]])?;
        let mut sp = info;
        sp -= 4;
        self.write32(sp, search.app_info)?;
        sp -= 4;
        self.write32(sp, info)?;
        sp -= 4;
        self.write32(sp, search.new_info)?;
        sp -= 2;
        self.write16(sp, search.other)?;
        sp -= 4;
        self.write32(sp, at)?;
        sp -= 4;
        self.write32(sp, search.new_record)?;
        sp -= 4;
        self.write32(sp, super::CALLED_BACK)?;
        self.cpu.registers.set_sp(sp);
        self.cpu.registers.pc = search.compare;
        self.forms
            .waiting
            .push(super::forms::Waiting::Sorting(Box::new(search)));
        Ok(())
    }

    /// `Err DmInsertionSort(DmOpenRef dbR, DmComparF *compar, Int16
    /// other)`: the records put in order by the program's comparator, an
    /// insertion sort, so that records equal keep their order. Each record
    /// is compared with the one before; where that one is greater, its
    /// place among those before is searched by halves, below the middle
    /// going below it, then compared with the record where the search
    /// ends, and it goes before that one or after it: the calls, in their
    /// order, are the reference's [measured: case:insertsort#calls]. The
    /// comparator is given the record put in place first, then the other,
    /// `other`, their attributes and IDs, and the app info, as
    /// `DmFindSortPosition` gives them [measured: case:insertsort]. Records
    /// deleted are greater than the rest, as `compare_sorted` says.
    pub(super) fn dm_insertion_sort(&mut self) -> Answer {
        self.sort_records(false)
    }

    /// `Err DmQuickSort(DmOpenRef dbR, DmComparF *compar, Int16 other)`:
    /// of twelve records or fewer, no quicksort but the insertion sort of
    /// `DmInsertionSort`, its ties taken otherwise, so that records equal
    /// do not keep their order: a record equal to the one before stays;
    /// one found equal to the middle of the search goes before it, the
    /// search ended; one equal to the record where the search ends goes
    /// before it [measured: case:quicksort, ten; case:quicksort2, eleven
    /// and twelve]. Of more, the quicksort of `quick_sort`. The calls in
    /// their order and the order after are the reference's; each exchange
    /// or move of a record counts a change [measured: case:quicksort2]. The
    /// Address Book sorts again so when its Preferences change [measured:
    /// case:addrprefs].
    pub(super) fn dm_quick_sort(&mut self) -> Answer {
        self.sort_records(true)
    }

    /// `DmInsertionSort`, or with `quick`, `DmQuickSort`.
    fn sort_records(&mut self, quick: bool) -> Answer {
        let (reference, compare) = (self.arg32(0)?, self.arg32(4)?);
        let other = self.arg16(8)?;
        if !self.written_by_any(reference)? {
            self.cpu.registers.d[0] = ERR_READ_ONLY;
            return Ok(());
        }
        let (database, _) = self.opened(reference)?;
        let app_info = database.app_info.unwrap_or(0);
        let mut records = database.records.clone();
        if records.iter().any(|record| record.attributes & DELETE == 0 && record.handle.is_none()) {
            return fault("a sort of a record with no data that is not deleted: not measured");
        }
        let mut sort = Sorting { compare, other, app_info, quick, changes: 0 };
        let count = records.len();
        // Each record locked before the first is compared, and let go of
        // after the last; fewer than two are left as they are (ten calls
        // of four programs', traced).
        if !quick {
            self.cpu.cycles += if count > 1 { 9_370 + 3_995 * count as u64 } else { 420 };
        }
        if quick && count > INSERTION_MOST {
            self.quick_sort(&mut sort, &mut records, 0, count - 1)?;
        } else {
            self.insertion_sort(&mut sort, &mut records, 0, count)?;
        }
        if !quick && count > 1 {
            self.cpu.cycles += 3_425 + 4_230 * count as u64;
        }
        // The modification number up by one for each record moved, none
        // where none is [measured: case:sortmod; case:quicksort2].
        let (database, _) = self.opened(reference)?;
        database.records = records;
        database.modification += sort.changes;
        // Each record asked for, the first the last of them, where there
        // are two [read out: +$10EAC, +$105C0; measured: case:lasterr2].
        let first = database.records.first().filter(|_| count > 1).map(|first| first.attributes & DELETE);
        if let Some(deleted) = first {
            self.dm.last_error = if deleted == 0 { 0 } else { ERR_RECORD_DELETED };
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// The insertion sort of records `start` to before `end`, as
    /// `DmInsertionSort` and `DmQuickSort` say.
    fn insertion_sort(&mut self, sort: &mut Sorting, records: &mut [Record], start: usize, end: usize) -> Answer {
        // From one comparison to the next, and a record moved (case:corpus/ct1-4b2menu,
        // Money's and To Do PLUS's, traced).
        const COMPARED: u64 = 3_043;
        const MOVED: u64 = 6_400;
        let quick = sort.quick;
        for next in start + 1..end {
            if !quick && next > start + 1 {
                self.cpu.cycles += COMPARED;
            }
            if self.compare_sorted(sort, &records[next - 1], &records[next])? <= 0 {
                continue;
            }
            let record = records[next].clone();
            let (mut low, mut high) = (start as i32, next as i32 - 1);
            let mut found = None;
            while low < high {
                let middle = i32::midpoint(low, high);
                self.cpu.cycles += if quick { 0 } else { COMPARED };
                let order = self.compare_sorted(sort, &record, &records[middle as usize])?;
                if quick && order == 0 {
                    found = Some(middle as usize);
                    break;
                }
                if order < 0 {
                    high = middle - 1;
                } else {
                    low = middle + 1;
                }
            }
            let place = if let Some(place) = found {
                place
            } else {
                let place = low as usize;
                self.cpu.cycles += if quick { 0 } else { COMPARED };
                let order = self.compare_sorted(sort, &record, &records[place])?;
                if order < 0 || (quick && order == 0) { place } else { place + 1 }
            };
            self.cpu.cycles += if quick { 0 } else { MOVED };
            records[place..=next].rotate_right(1);
            sort.changes += 1;
        }
        Ok(())
    }

    /// `DmQuickSort`'s quicksort of records `low` to `high`, more than
    /// twelve [measured: case:quicksort2, of 13 to 93 records, keys with
    /// ties, all equal, rising and falling, every call in order; and 120
    /// of thirteen, the order seen from the comparator at each call]. The
    /// pivot is the median of three, about the middle, `n / 2` past the
    /// first, `(n / 16) | 1` apart, by a network of three comparisons
    /// that exchanges the first two where greater, then the last two, then
    /// the first two; it is exchanged with the first. Then from the second
    /// up while less than the pivot, and from the last down while the
    /// pivot is less, the two found exchanged and passed, until they
    /// cross. The pivot is then exchanged with the last found below, where
    /// more than a quarter of the records were exchanged or that is where
    /// the pivot was; else it is moved to just before that one. The part
    /// from the first to that one and the part from the last found above
    /// are each sorted so, the smaller first, twelve or fewer by insertion.
    /// But where a few were exchanged, one to a thirty-second of the
    /// records, all of them are taken as nearly in order and sorted by
    /// insertion, the parts not [read out: Palm III ROM 3.0 +$10D88;
    /// measured: case:quicksort3].
    fn quick_sort(&mut self, sort: &mut Sorting, records: &mut [Record], mut low: usize, mut high: usize) -> Answer {
        loop {
            let count = high - low + 1;
            if count <= INSERTION_MOST {
                return self.insertion_sort(sort, records, low, high + 1);
            }
            let middle = low + count / 2;
            let apart = (count >> 4) | 1;
            let (mut first, mut pivot_at, mut last) = (middle - apart, middle, middle + apart);
            if self.compare_sorted(sort, &records[first], &records[pivot_at])? > 0 {
                std::mem::swap(&mut first, &mut pivot_at);
            }
            if self.compare_sorted(sort, &records[pivot_at], &records[last])? > 0 {
                std::mem::swap(&mut pivot_at, &mut last);
            }
            if self.compare_sorted(sort, &records[first], &records[pivot_at])? > 0 {
                pivot_at = first;
            }
            records.swap(low, pivot_at);
            sort.changes += 1;
            let pivot = records[low].clone();
            let (mut up, mut down, mut exchanged) = (low + 1, high, 0);
            loop {
                while up <= high && self.compare_sorted(sort, &records[up], &pivot)? < 0 {
                    up += 1;
                }
                while down > low && self.compare_sorted(sort, &pivot, &records[down])? < 0 {
                    down -= 1;
                }
                if up > down {
                    break;
                }
                records.swap(up, down);
                sort.changes += 1;
                exchanged += 1;
                up += 1;
                down -= 1;
            }
            // A part of every record, or of none below the pivot, cannot
            // be but of a comparator at odds with itself: a sample not less than the pivot stops the first search,
            // and one not more stops the second. One answering at random
            // comes to it in two of 128 sorts tried, and the device's probe
            // ends there too, at the same two; the rest agree [measured:
            // case:dmshuffle, case:dmshuffle2].
            if down <= low || down >= high {
                return fault("DmQuickSort on a comparator at odds with itself: the device stops too");
            }
            if 4 * exchanged > count || down == pivot_at {
                records.swap(low, down);
            } else {
                records[low..down].rotate_left(1);
            }
            sort.changes += 1;
            if (1..=count >> 5).contains(&exchanged) {
                return self.insertion_sort(sort, records, low, high + 1);
            }
            if down - low < high + 1 - up {
                self.quick_sort(sort, records, low, down)?;
                low = up;
            } else {
                self.quick_sort(sort, records, up, high)?;
                high = down;
            }
        }
    }

    /// The program's comparator of two records being sorted. A record
    /// marked deleted, archived or not, is greater than any other and
    /// equal to another so marked, the comparator not called: both sorts
    /// put such records after the rest, as their algorithms move them
    /// [measured: case:sortgone, deleted and archived records at the
    /// start, the middle and the end, of six and of twenty].
    fn compare_sorted(&mut self, sort: &Sorting, one: &Record, two: &Record) -> Result<i16, Stop> {
        let (one_gone, two_gone) = (one.attributes & DELETE != 0, two.attributes & DELETE != 0);
        if one_gone || two_gone {
            return Ok(i16::from(one_gone) - i16::from(two_gone));
        }
        self.compare_records(sort.compare, one, two, sort.other, sort.app_info)
    }

    /// The program's comparator of two records, run to its answer.
    fn compare_records(
        &mut self,
        compare: u32,
        one: &Record,
        two: &Record,
        other: u16,
        app_info: u32,
    ) -> Result<i16, Stop> {
        let sp = self.cpu.registers.sp();
        let info = sp - 8;
        let mut chunks = [0; 2];
        for (index, record) in [one, two].into_iter().enumerate() {
            let unique = record.unique.to_be_bytes();
            let at = info + index as u32 * 4;
            self.write(at, &[record.attributes, unique[1], unique[2], unique[3]])?;
            let handle = record.handle.unwrap_or(0);
            chunks[index] = self.handle_chunk(handle)?.0;
        }
        self.cpu.registers.set_sp(info);
        let mut arguments = Vec::new();
        arguments.extend_from_slice(&chunks[0].to_be_bytes());
        arguments.extend_from_slice(&chunks[1].to_be_bytes());
        arguments.extend_from_slice(&other.to_be_bytes());
        arguments.extend_from_slice(&info.to_be_bytes());
        arguments.extend_from_slice(&(info + 4).to_be_bytes());
        arguments.extend_from_slice(&app_info.to_be_bytes());
        let answer = self.call_now(compare, &arguments);
        self.cpu.registers.set_sp(sp);
        Ok(answer? as u16 as i16)
    }

    /// The comparator has answered.
    pub(super) fn sorting_called_back(&mut self, mut search: Search) -> Answer {
        let result = self.cpu.registers.d[0] as u16 as i16;
        self.cpu.registers.pc = search.resume;
        self.cpu.registers.set_sp(search.sp);
        if search.equal {
            if result != 0 {
                return self.search_done(&search, search.probe);
            }
            return self.search_on(search);
        }
        match result.cmp(&0) {
            std::cmp::Ordering::Less => search.high = search.probe,
            std::cmp::Ordering::Greater => search.low = search.probe + 1,
            std::cmp::Ordering::Equal => search.equal = true,
        }
        self.search_on(search)
    }

    fn search_done(&mut self, search: &Search, place: u16) -> Answer {
        self.cpu.registers.pc = search.resume;
        self.cpu.registers.set_sp(search.sp);
        self.cpu.registers.d[0] = u32::from(place);
        Ok(())
    }
}

impl Engine {
    /// `Err DmGetNextDatabaseByTypeCreator(Boolean newSearch,
    /// DmSearchStatePtr stateInfoP, UInt32 type, UInt32 creator, Boolean
    /// onlyLatestVers, UInt16 *cardNoP, LocalID *dbIDP)`: the databases
    /// made, then the ROM's, in order, the next of both; the state the
    /// count passed. `dmErrCantFind` past the last. The Date Book finds
    /// itself so [measured: case:datebook#first]. A database the reset
    /// makes is there to be found.
    pub(super) fn dm_get_next_database_by_type_creator(&mut self) -> Answer {
        let sp = self.cpu.registers.sp();
        let new_search = self.byte(sp)? != 0;
        let (state, kind, creator) = (self.arg32(2)?, self.arg32(6)?, self.arg32(10)?);
        let (card, id_at) = (self.arg32(16)?, self.arg32(20)?);
        let from = if new_search {
            0
        } else {
            self.read32(state)? as usize
        };
        // A database the reset makes, made when first sought so: AddressDB
        // by the Address Book's lookup [measured: case:datelookup].
        if kind != 0
            && creator != 0
            && !self
                .dm
                .databases
                .iter()
                .any(|database| database.kind == kind && database.creator == creator)
        {
            self.default_database(|header| {
                header.kind.0 == kind.to_be_bytes() && header.creator.0 == creator.to_be_bytes()
            })?;
        }
        let all = self.search_order();
        let found =
            all.iter().enumerate().skip(from).find(|(_, (_, k, c))| {
                (kind == 0 || *k == kind) && (creator == 0 || *c == creator)
            });
        let found = found.map(|(index, &(id, _, _))| (index, id));
        // Of the latest versions only, every one gone through, found or
        // not, a search gone on with too (280,000 to 291,000 clocks, Find's
        // and those of the programs it asks, traced).
        let latest = self.byte(sp + 14)? != 0;
        if new_search || latest {
            let any = kind == 0 && creator == 0;
            let to = found.map(|(_, id)| id).filter(|_| !latest);
            self.cpu.cycles += self.search_clocks(to, any) as u64;
        } else {
            let to = found.map_or(all.len(), |(index, _)| index);
            self.cpu.cycles += self.gone_on_clocks(from, to, all.len()) as u64;
        }
        let Some((index, id)) = found else {
            // The card and the ID nought then [read out: +$E9F4; measured:
            // case:setinfo#nothing; case:corpus/appmanstop goes by them].
            self.out16(card, 0)?;
            self.out32(id_at, 0)?;
            return self.dm_error(ERR_CANT_FIND);
        };
        self.write32(state, index as u32 + 1)?;
        self.out16(card, 0)?;
        self.out32(id_at, id)?;
        self.dm_error(0)
    }

    /// What a new search by type and creator costs: 9,275 clocks to the
    /// first database, 9,310 for each of memory's more (the reset's eleven,
    /// the program's own and those made), 16,540 on to the ROM's and 4,950
    /// for each of its more, and 15,800 as one of memory's is found, 11,800
    /// one of the ROM's, 11,200 none (the calls of `DietLog`, `HitPoint`,
    /// `List` and `OnTap`, traced, and case:trapcost26). Of the reset's the
    /// Address Book's is the fifth; the others, their places not told here,
    /// are taken for the sixth. A search gone on with, but of the latest
    /// versions only, takes `gone_on_clocks`.
    fn search_clocks(&self, found: Option<u32>, any: bool) -> f64 {
        const MORE: f64 = 9_310.0;
        const ADDRESS: u32 = u32::from_be_bytes(*b"addr");
        let memory = 9_275.0 + MORE * (11.0 + self.made_databases());
        let Some(id) = found else {
            let rom = f64::from(u32::try_from(self.rom_databases.len()).unwrap_or(u32::MAX));
            return memory + 16_540.0 + 4_950.0 * (rom - 1.0) + 11_200.0;
        };
        if let Some(before) = self.rom_databases_before(id) {
            return memory + 16_540.0 + 4_950.0 * before + 11_800.0;
        }
        let before = if any {
            0.0
        } else if id == super::launched::SELF {
            11.0
        } else {
            let at = self.dm.databases.iter().find(|database| database.id == id);
            match at {
                Some(database) if database.program_made => {
                    12.0 + self.made_before(&database.name).unwrap_or(0.0)
                }
                Some(database) if database.creator == ADDRESS => 4.0,
                _ => 5.0,
            }
        };
        9_275.0 + MORE * before + 15_800.0
    }

    /// What a search by type and creator gone on with costs, from the
    /// `from`th database to the `to`th of `all`: 6,400 clocks to go on among
    /// memory's, 9,305 for each passed and 16,150 as one is found; 2,200
    /// among the ROM's, 4,934 and 11,610, or 6,100 where none is; and 12,470
    /// to go from the one to the other (the calls of 16 programs that look for
    /// every other, traced, each to within 10 but for the interrupt's;
    /// case:trapcost39).
    fn gone_on_clocks(&self, from: usize, to: usize, all: usize) -> f64 {
        let count = |n: usize| f64::from(u32::try_from(n).unwrap_or(u32::MAX));
        let memory = all - self.rom_databases.len();
        let passed = 9_305.0 * count(to.min(memory).saturating_sub(from)) + 4_934.0 * count(to.saturating_sub(from.max(memory)));
        let start = if from > memory {
            2_200.0
        } else if to < memory {
            6_400.0
        } else {
            12_470.0
        };
        let end = if to < memory {
            16_150.0
        } else if to < all {
            11_610.0
        } else {
            6_100.0
        };
        start + passed + end
    }

    /// A made database's name, version and `tAIN` 1000's handle, if it has
    /// one.
    pub(super) fn made_listed(&self, id: u32) -> Option<(Vec<u8>, u16, Option<u32>)> {
        let database = self.dm.databases.iter().find(|database| database.id == id)?;
        let called = database
            .resources
            .iter()
            .find(|resource| resource.kind == u32::from_be_bytes(*b"tAIN") && resource.id == 1000);
        Some((database.name.clone(), database.version, called.map(|resource| resource.handle)))
    }

    /// Every database, as `DmGetNextDatabaseByTypeCreator` goes through
    /// them: each one's ID, type and creator.
    pub(super) fn search_order(&self) -> Vec<(u32, u32, u32)> {
        let made = |by_program: bool| {
            self.dm
                .databases
                .iter()
                .filter(move |database| database.program_made == by_program)
                .map(|database| (database.id, database.kind, database.creator))
        };
        let rom = self.rom_databases.iter().map(|database| {
            let long = |at: usize| {
                database
                    .file
                    .get(at..at + 4)
                    .map_or(0, |b| u32::from_be_bytes([b[0], b[1], b[2], b[3]]))
            };
            (database.id, long(60), long(64))
        });
        // The program's own, in RAM as the others made are [measured:
        // case:launcher, the probe among the Launcher's programs]: after
        // the reset's, installed after them, and before those installed
        // with it or made since [measured: the corpus's Database, its
        // list "Sort by Default"].
        let own = (!self.dm.own_deleted).then(|| {
            let header = &self.own.0;
            (super::launched::SELF, u32::from_be_bytes(header.kind.0), u32::from_be_bytes(header.creator.0))
        });
        made(false).chain(own).chain(made(true)).chain(rom).collect()
    }

    /// `Err DmSetDatabaseInfo(UInt16 cardNo, LocalID dbID, const Char
    /// *nameP, UInt16 *attributesP, UInt16 *versionP, UInt32 *crDateP,
    /// UInt32 *modDateP, UInt32 *bckUpDateP, UInt32 *modNumP, LocalID
    /// *appInfoIDP, LocalID *sortInfoIDP, UInt32 *typeP, UInt32
    /// *creatorP)`: of a database made, what is given, and its
    /// modification number up by one.
    pub(super) fn dm_set_database_info(&mut self) -> Answer {
        let id = self.arg32(2)?;
        if id == 0 {
            return no_header();
        }
        let pointer = |engine: &Self, offset: u32| engine.arg32(offset);
        let name = match pointer(self, 6)? {
            0 => None,
            at => Some(self.string(at)?),
        };
        // A name empty or past 31 characters refused, and one a database
        // in RAM has, this one too, nothing set then [read out: Palm III ROM 3.0
        // +$EC84 to +$ECBC; measured: case:setinfo].
        if let Some(name) = &name {
            if name.is_empty() || name.len() >= NAME {
                return self.answer_number(ERR_INVALID_NAME as i32);
            }
            if self.dm.databases.iter().any(|database| database.name == *name)
                || self.default_database(|header| header.name == *name)?.is_some()
            {
                return self.answer_number(ERR_ALREADY_EXISTS as i32);
            }
        }
        // A database of the ROM's: written to, and as it was [measured:
        // case:setinfo#rom words, case:corpus/databasestop].
        if self.rom_database(id).is_some() {
            return self.dm_error(0);
        }
        let word = |engine: &Self, offset: u32| -> Result<Option<u16>, Stop> {
            match engine.arg32(offset)? {
                0 => Ok(None),
                at => engine.read16(at).map(Some),
            }
        };
        let long = |engine: &Self, offset: u32| -> Result<Option<u32>, Stop> {
            match engine.arg32(offset)? {
                0 => Ok(None),
                at => engine.read32(at).map(Some),
            }
        };
        let (attributes, version) = (word(self, 10)?, word(self, 14)?);
        let (modification, app_info) = (long(self, 30)?, long(self, 34)?);
        let sort_info = long(self, 38)?;
        let (kind, creator) = (long(self, 42)?, long(self, 46)?);
        let dates = [long(self, 18)?, long(self, 22)?, long(self, 26)?];
        let now = self.seconds_now();
        for local in [app_info, sort_info].into_iter().flatten() {
            if local != 0 && !self.dm.loose.contains(&(local & !1)) {
                return fault(format!(
                    "DmSetDatabaseInfo of an information block {local:08x}: no chunk of DmNewHandle's"
                ));
            }
            self.forget_loose(local & !1);
        }
        let Some(database) = self.database(id) else {
            return fault(format!("DmSetDatabaseInfo of {id:08x}: no database made"));
        };
        let named = name.is_some();
        if let Some(name) = name {
            database.name = name;
        }
        if let Some(attributes) = attributes {
            database.attributes = attributes & !OPEN;
        }
        if let Some(version) = version {
            database.version = version;
        }
        // A modification number given kept; else one more, where anything
        // but the modification and backup dates is set [read out: Palm III
        // ROM 3.0 +$EC5E; measured: case:dbsetinfo, case:dmedges].
        let changed = modification.is_none()
            && (named || attributes.is_some() || version.is_some() || dates[0].is_some()
                || app_info.is_some() || sort_info.is_some() || kind.is_some() || creator.is_some());
        database.modification = modification.unwrap_or(database.modification + u32::from(changed));
        // The dates given kept; the modification date, where none is
        // given and it is so changed, made now [measured: case:traps40,
        // the creation date alone set].
        for (index, date) in dates.into_iter().enumerate() {
            if let Some(date) = date {
                database.dates[index] = date;
            }
        }
        if changed && dates[1].is_none() {
            database.dates[1] = now;
        }
        if let Some(local) = app_info {
            database.app_info = (local != 0).then_some(local & !1);
        }
        if let Some(local) = sort_info {
            database.sort_info = (local != 0).then_some(local & !1);
        }
        if let Some(kind) = kind {
            database.kind = kind;
        }
        if let Some(creator) = creator {
            database.creator = creator;
        }
        self.dm_error(0)
    }

    /// `LocalID MemHandleToLocalID(MemHandle h)`: odd (`local_id`), of a
    /// handle not yet a database's, as an app info's is given, and of a
    /// record's [measured: case:traps40].
    pub(super) fn mem_handle_to_local_id(&mut self) -> Answer {
        let handle = self.arg32(0)?;
        // Nil, its ID no more than reckoned: the card's start taken away
        // [measured: case:pastcalls].
        if handle == 0 {
            self.cpu.registers.d[0] = 0xF000_0001;
            return Ok(());
        }
        if self.local_named(local_id(handle)).is_none() {
            return fault(format!("MemHandleToLocalID of {handle:08x}: no handle"));
        }
        self.cpu.registers.d[0] = local_id(handle);
        Ok(())
    }

    /// A database of resources made as the reset makes one.
    pub(super) fn made_resources(&mut self, made: Made<'_>) -> Result<u32, Stop> {
        let mut resources = Vec::new();
        for (kind, id, bytes) in made.resources {
            let Some(handle) = self.new_handle(STORAGE_HEAP, bytes.len() as u32)? else {
                return fault("no room for a system resource");
            };
            let (at, _) = self.handle_chunk(handle)?;
            self.write(at, &bytes)?;
            resources.push(Resource { kind, id, handle });
        }
        self.dm.made += 1;
        let id = self.dm.made * 2;
        self.dm.databases.push(Database {
            id,
            name: made.name.to_vec(),
            creator: made.kinds.1,
            kind: made.kinds.0,
            modification: made.modification,
            records: Vec::new(),
            opens: u16::from(made.kept_open),
            next_id: FIRST_ID,
            app_info: None,
            sort_info: None,
            attributes: made.attributes,
            version: made.version,
            dates: made.dates,
            resources,
            program_made: false,
            baseline: 0,
            header: None,
        });
        Ok(id)
    }

    /// A database's header as the reset leaves it: version, modification
    /// number and dates.
    pub(super) fn stamp(&mut self, id: u32, version: u16, modification: u32, dates: [u32; 3]) {
        if let Some(database) = self.database(id) {
            database.version = version;
            database.modification = modification;
            database.dates = dates;
        }
    }

    /// Bump a database's modification number, as the reset does after
    /// making some.
    pub(super) fn bump(&mut self, id: u32) {
        if let Some(database) = self.database(id) {
            database.modification += 1;
        }
    }

    /// The name of a database in RAM.
    pub(super) fn made_name(&self, id: u32) -> Option<&[u8]> {
        self.dm
            .databases
            .iter()
            .find(|database| database.id == id)
            .map(|database| database.name.as_slice())
    }

    /// An open database of resources in RAM, and its resources; one of
    /// records, the line of the routine's fatal error [measured:
    /// case:pastcalls; `DmAttachResource`'s read out: Palm III ROM 3.0
    /// +$12A86].
    fn resources_of(&mut self, reference: u32, line: u16) -> Result<&mut Vec<Resource>, Stop> {
        if self.dm.rom_open.contains_key(&reference) {
            return fault("a change to a ROM's database's resources: not measured");
        }
        let (database, _) = self.opened(reference)?;
        if database.attributes & RESOURCE_DATABASE == 0 {
            return fatal("DataMgr.c", line, "Not Rsrc DB");
        }
        Ok(&mut database.resources)
    }

    /// The resources, types and IDs in their order, of a database open that
    /// is a program's or the ROM's: None of one made in RAM.
    pub(super) fn kept_resources(&self, reference: u32) -> Option<Vec<([u8; 4], u16)>> {
        let id = self.rom_opened(reference)?;
        if id == self.running.unwrap_or(super::launched::SELF) {
            return Some(self.resources.iter().map(|&(kind, id, _)| (kind.0, id)).collect());
        }
        if id == super::launched::SELF {
            return Some(self.own.1.iter().map(|&(kind, id, _)| (kind.0, id)).collect());
        }
        let parsed = palmloom_pdb::Database::parse(&self.rom_database(id)?.file).ok()?;
        let palmloom_pdb::Entries::Resources(resources) = parsed.entries else {
            return None;
        };
        Some(resources.iter().map(|resource| (resource.kind.0, resource.id)).collect())
    }

    /// The handle of a resource `kept_resources` lists.
    fn kept_resource(&mut self, reference: u32, kind: [u8; 4], id: u16) -> Result<u32, Stop> {
        let database = self.rom_opened(reference).unwrap_or(0);
        let (source, data) = if database == self.running.unwrap_or(super::launched::SELF) {
            (0, self.resource(kind, id).map(<[u8]>::to_vec))
        } else {
            (database, self.rom_resource(database, kind, id))
        };
        let Some(data) = data else {
            return fault("a resource listed and not there");
        };
        self.resource_handle((kind, id, source), &data)
    }

    /// `UInt16 DmNumResources(DmOpenRef dbP)`: of one in RAM, the
    /// system's [measured: case:ramsystem]; of the ROM's and the
    /// program's own [measured: case:romopened].
    pub(super) fn dm_num_resources(&mut self) -> Answer {
        if let Some(kept) = self.kept_resources(self.arg32(0)?) {
            self.cpu.registers.d[0] = kept.len() as u32;
            return Ok(());
        }
        let count = self.resources_of(self.arg32(0)?, 5967)?.len();
        self.cpu.registers.d[0] = count as u32;
        Ok(())
    }

    /// `Err DmResourceInfo(DmOpenRef dbP, UInt16 index, DmResType
    /// *resTypeP, DmResID *resIDP, LocalID *chunkLocalIDP)`: of one in RAM,
    /// its type and ID [measured: case:ramsystem]. The chunk's ID is no
    /// `LocalID` here, and only told from nought.
    pub(super) fn dm_resource_info(&mut self) -> Answer {
        let (reference, index) = (self.arg32(0)?, usize::from(self.arg16(4)?));
        // Of the ROM's and the program's own too [measured:
        // case:romopened].
        let kept = self.kept_resources(reference);
        let resource = if let Some(kept) = kept {
            match kept.get(index) {
                Some(&(kind, id)) => {
                    let handle = self.kept_resource(reference, kind, id)?;
                    Some(Resource { kind: u32::from_be_bytes(kind), id, handle })
                }
                None => None,
            }
        } else {
            self.resources_of(reference, 6002)?.get(index).cloned()
        };
        let Some(resource) = resource else {
            return fatal("DataMgr.c", 6605, "Index out of range");
        };
        self.out32(self.arg32(6)?, resource.kind)?;
        self.out16(self.arg32(10)?, resource.id)?;
        self.out32(self.arg32(14)?, local_id(resource.handle))?;
        self.dm_error(0)
    }

    /// `MemHandle DmGetResourceIndex(DmOpenRef dbP, UInt16 index)`: of one
    /// in RAM, its handle [measured: case:ramsystem]; past the last, nil
    /// and `dmErrIndexOutOfRange` [measured: case:dmedges]. Of the
    /// program's own, the handle `DmGetResource` gives, and nil past the
    /// last [measured: case:romopened].
    pub(super) fn dm_get_resource_index(&mut self) -> Answer {
        let (reference, index) = (self.arg32(0)?, usize::from(self.arg16(4)?));
        if let Some(kept) = self.kept_resources(reference) {
            let Some(&(kind, id)) = kept.get(index) else {
                self.dm.last_error = ERR_INDEX_OUT_OF_RANGE;
                self.cpu.registers.a[0] = 0;
                return Ok(());
            };
            self.cpu.registers.a[0] = self.kept_resource(reference, kind, id)?;
            return Ok(());
        }
        let Some(resource) = self.resources_of(reference, 6385)?.get(index).cloned()
        else {
            self.dm.last_error = ERR_INDEX_OUT_OF_RANGE;
            self.cpu.registers.a[0] = 0;
            return Ok(());
        };
        self.cpu.registers.a[0] = resource.handle;
        Ok(())
    }

    /// `UInt16 DmFindResourceType(DmOpenRef dbP, DmResType resType,
    /// UInt16 typeIndex)`: of one in RAM, the index of that one of the
    /// type, else -1 [measured: case:prefdbopen].
    pub(super) fn dm_find_resource_type(&mut self) -> Answer {
        let (reference, kind, nth) = (self.arg32(0)?, self.arg32(4)?, self.arg16(8)?);
        let found = self
            .resources_of(reference, 5788)?
            .iter()
            .enumerate()
            .filter(|(_, resource)| resource.kind == kind)
            .nth(usize::from(nth))
            .map_or(0xFFFF, |(index, _)| index as u32);
        self.cpu.registers.d[0] = found;
        Ok(())
    }

    /// `UInt16 DmFindResource(DmOpenRef dbP, DmResType resType, DmResID
    /// resID, MemHandle resH)`: of one in RAM, by type and ID, the index,
    /// else -1 [measured: case:prefdbopen]; or by its handle, where one is
    /// given, whatever the type and ID [measured: case:dmedges].
    pub(super) fn dm_find_resource(&mut self) -> Answer {
        let (reference, kind, id) = (self.arg32(0)?, self.arg32(4)?, self.arg16(8)?);
        let handle = self.arg32(10)?;
        // Of the ROM's and the program's own [measured: case:romopened].
        if let Some(kept) = self.kept_resources(reference) {
            // By its handle, where one is given, as of one in RAM [measured:
            // case:declined].
            let source = self.rom_opened(reference).filter(|&id| id != self.running.unwrap_or(super::launched::SELF));
            let found = kept.iter().position(|&(of, at)| {
                if handle == 0 {
                    u32::from_be_bytes(of) == kind && at == id
                } else {
                    self.got.get(&handle) == Some(&(of, at, source.unwrap_or(0)))
                }
            });
            self.cpu.registers.d[0] = found.map_or(0xFFFF, |index| index as u32);
            return Ok(());
        }
        let found = self
            .resources_of(reference, 5841)?
            .iter()
            .position(|resource| match handle {
                0 => resource.kind == kind && resource.id == id,
                handle => resource.handle == handle,
            })
            .map_or(0xFFFF, |index| index as u32);
        self.cpu.registers.d[0] = found;
        Ok(())
    }

    /// `DmOpenRef PrefOpenPreferenceDB(Boolean saved)`: the reset's
    /// Unsaved Preferences or Saved Preferences opened to read and write,
    /// the caller's to close [measured: case:prefdbopen]. Opened twice at
    /// once stops the debug ROM; not measured.
    pub(super) fn pref_open_preference_db(&mut self) -> Answer {
        let saved = self.byte(self.cpu.registers.sp())? != 0;
        self.open_preferences(saved)
    }

    /// `DmOpenRef PrefOpenPreferenceDBV10(void)`: the Unsaved
    /// Preferences, as `PrefOpenPreferenceDB(false)` opens them [measured:
    /// case:traps36, its name, closed after].
    pub(super) fn pref_open_preference_db_v10(&mut self) -> Answer {
        self.open_preferences(false)
    }

    fn open_preferences(&mut self, saved: bool) -> Answer {
        let name = if saved { SAVED_PREFERENCES } else { UNSAVED_PREFERENCES };
        if self.preferences_set() {
            return fault("the preferences' database after a preference set: not measured");
        }
        let Some(database) = self.dm.databases.iter_mut().find(|database| database.name == name) else {
            return fault("PrefOpenPreferenceDB with no preferences' database: not measured");
        };
        if database.opens > 0 {
            return fault("PrefOpenPreferenceDB of one open: not measured");
        }
        database.opens += 1;
        let id = database.id;
        let Some(reference) = self.new_reference(id)? else {
            return fault("PrefOpenPreferenceDB with no room: not measured");
        };
        self.dm.open.insert(reference, (id, READ_WRITE));
        self.dm.order.push(reference);
        self.cpu.registers.a[0] = reference;
        Ok(())
    }

    /// The storage heap's bytes the databases' headers take beyond what it
    /// held at the start: a program's database's 84 and a chunk's 8, and
    /// in any database 8 for each record and 10 for each resource since
    /// [measured: case:dbheap, a program's of none and of one record;
    /// case:appprefsdb, the preferences' resources].
    pub(super) fn header_bytes(&self) -> u32 {
        self.dm
            .databases
            .iter()
            .map(|database| {
                if database.program_made {
                    return 0;
                }
                entry_bytes(database).saturating_sub(database.baseline)
            })
            .sum()
    }

    /// The headers of the databases programs have made, placed in the
    /// storage heap as they are now: each a chunk of 80 bytes and its
    /// list's entries, and 4 bytes each of the directory's [measured:
    /// case:storageholes, a database of records made taking 88 of a run
    /// and 4 of another, case:dbheap].
    pub(super) fn place_headers(&mut self) -> Answer {
        if self.lists_placed()? {
            return Ok(());
        }
        fault("a database's header: no room in the storage heap, not measured")
    }

    /// The same: whether there was room.
    fn lists_placed(&mut self) -> Result<bool, Stop> {
        let mut made = 0;
        for index in 0..self.dm.databases.len() {
            let database = &self.dm.databases[index];
            if !database.program_made {
                continue;
            }
            made += 1;
            let size = 80 + entry_bytes(database);
            let header = match database.header {
                None => self.new_header_chunk(size, true),
                Some(at) => self.resize_storage_held(at, size),
            };
            if header.is_none() {
                return Ok(false);
            }
            self.dm.databases[index].header = header;
        }
        self.size_directory(made)?;
        Ok(true)
    }

    /// The reset's databases' lists counted as the heap's at the start.
    pub(super) fn reset_baselines(&mut self) {
        for database in &mut self.dm.databases {
            database.baseline = entry_bytes(database);
        }
    }

    /// A preference of a program's in a preferences' database: its
    /// resource of the creator's type and the ID, its version then its
    /// bytes; None where it is not, or there is no such database.
    pub(super) fn app_preference(&self, saved: bool, creator: u32, id: u16) -> Result<Option<Vec<u8>>, Stop> {
        let Some(database) = self.preferences_database(saved) else {
            return Ok(None);
        };
        let Some(resource) = database.resources.iter().find(|resource| resource.kind == creator && resource.id == id) else {
            return Ok(None);
        };
        let (at, _) = self.handle_chunk(resource.handle)?;
        let size = self.handle_size(resource.handle)?;
        Ok(Some((0..size).map(|offset| self.byte(at + offset)).collect::<Result<_, _>>()?))
    }

    /// How many preferences a search for one passes: those kept before it,
    /// or all where it is not kept, past the ones there are from the reset.
    pub(super) fn preferences_passed(&self, saved: bool, creator: u32, id: u16) -> u64 {
        const FROM_RESET: usize = 2;
        self.preferences_database(saved).map_or(0, |database| {
            let all = &database.resources;
            let at = all.iter().position(|resource| resource.kind == creator && resource.id == id);
            at.unwrap_or(all.len()).saturating_sub(FROM_RESET) as u64
        })
    }

    /// A program's preference set in a preferences' database: its resource
    /// replaced where it is, else added after the last; a change counted
    /// either way [measured: case:appprefsdb]. False where there is no
    /// such database.
    pub(super) fn set_app_preference(&mut self, saved: bool, creator: u32, id: u16, bytes: &[u8]) -> Result<bool, Stop> {
        let Some(index) = self.dm.databases.iter().position(|database| {
            database.name == if saved { SAVED_PREFERENCES } else { UNSAVED_PREFERENCES }
        }) else {
            return Ok(false);
        };
        let found = self.dm.databases[index]
            .resources
            .iter()
            .position(|resource| resource.kind == creator && resource.id == id);
        let handle = if let Some(at) = found {
            let handle = self.dm.databases[index].resources[at].handle;
            // No room: as it was [read out: +$1DD32].
            let error = self.resize_handle(handle, bytes.len() as u32)?;
            if error != 0 {
                self.dm.last_error = error;
                return Ok(true);
            }
            handle
        } else {
            let Some(handle) = self.new_handle(STORAGE_HEAP, bytes.len() as u32)? else {
                // Not kept [read out: +$1DD34; measured:
                // case:unrun6#full, a preference].
                self.dm.last_error = ERR_MEMORY;
                return Ok(true);
            };
            self.dm.databases[index].resources.push(Resource { kind: creator, id, handle });
            self.preference_listed(saved, true);
            handle
        };
        let (at, _) = self.handle_chunk(handle)?;
        self.write(at, bytes)?;
        self.dm.databases[index].modification += 1;
        Ok(true)
    }

    /// A program's preference taken out of a preferences' database, if it
    /// is there, and a change counted, as `DmRemoveResource` does.
    pub(super) fn remove_app_preference(&mut self, saved: bool, creator: u32, id: u16) -> Answer {
        let name = if saved { SAVED_PREFERENCES } else { UNSAVED_PREFERENCES };
        let Some(database) = self.dm.databases.iter_mut().find(|database| database.name == name) else {
            return Ok(());
        };
        let found = (database.resources.iter()).position(|resource| resource.kind == creator && resource.id == id);
        let Some(at) = found else {
            return Ok(());
        };
        let handle = database.resources.remove(at).handle;
        database.modification += 1;
        self.preference_listed(saved, false);
        self.free_handle(handle)
    }

    /// Bytes of the system's preferences written over Saved Preferences'
    /// `psys` 0 from an offset, in place, no change counted; nothing where
    /// there is none.
    pub(super) fn write_saved_system(&mut self, offset: usize, bytes: &[u8]) -> Answer {
        match self.saved_system() {
            Some(at) => self.write(at + offset as u32, bytes),
            None => Ok(()),
        }
    }

    /// Where Saved Preferences' `psys` 0 is.
    pub(super) fn saved_system(&self) -> Option<u32> {
        let resources = &self.preferences_database(true)?.resources;
        let found = resources.iter().find(|resource| resource.kind == u32::from_be_bytes(*b"psys") && resource.id == 0)?;
        self.handle_chunk(found.handle).ok().map(|(at, _)| at)
    }

    fn preferences_database(&self, saved: bool) -> Option<&Database> {
        let name = if saved { SAVED_PREFERENCES } else { UNSAVED_PREFERENCES };
        self.dm.databases.iter().find(|database| database.name == name)
    }

    /// The resources of an open database of resources in RAM: None where
    /// the reference is not of one.
    pub(super) fn open_resources(&self, reference: u32) -> Option<Vec<(u32, u16, u32)>> {
        let &(database, _) = self.dm.open.get(&reference)?;
        let database = self.dm.databases.iter().find(|made| made.id == database)?;
        (database.attributes & RESOURCE_DATABASE != 0).then(|| {
            database
                .resources
                .iter()
                .map(|resource| (resource.kind, resource.id, resource.handle))
                .collect()
        })
    }

    /// `MemHandle DmNewResource(DmOpenRef dbP, DmResType resType, DmResID
    /// resID, UInt32 size)`: of one in RAM, a new resource after the last,
    /// its handle given, to be released; a change counted [measured:
    /// case:resedit].
    pub(super) fn dm_new_resource(&mut self) -> Answer {
        let (reference, kind, id, size) =
            (self.arg32(0)?, self.arg32(4)?, self.arg16(8)?, self.arg32(10)?);
        self.resources_of(reference, 6281)?;
        // Its error left as the last, and no alert [read out: +$12DB8].
        if self.opened(reference)?.1 & 0x0002 == 0 {
            self.dm.last_error = ERR_READ_ONLY;
            self.cpu.registers.a[0] = 0;
            return Ok(());
        }
        // As `DmNewRecord`'s [read out: +$12D7A; measured:
        // case:unrun6#full, #0 bytes].
        let made = if size == 0 { None } else { self.new_handle(STORAGE_HEAP, size)? };
        let Some(handle) = made else {
            self.dm.last_error = ERR_MEMORY;
            self.cpu.registers.a[0] = 0;
            return Ok(());
        };
        let (database, _) = self.opened(reference)?;
        database.resources.push(Resource { kind, id, handle });
        if !self.lists_placed()? {
            self.opened(reference)?.0.resources.pop();
            self.free_handle(handle)?;
            self.dm.last_error = ERR_MEMORY;
            self.cpu.registers.a[0] = 0;
            return Ok(());
        }
        let (database, _) = self.opened(reference)?;
        database.modification += 1;
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    /// `Err DmRemoveResource(DmOpenRef dbP, UInt16 index)`: of one in RAM,
    /// the resource gone and its chunk freed; a change counted [measured:
    /// case:resedit].
    pub(super) fn dm_remove_resource(&mut self) -> Answer {
        let (reference, index) = (self.arg32(0)?, usize::from(self.arg16(4)?));
        self.resources_of(reference, 6338)?;
        // Open to read only: refused, the last error left [read out:
        // +$12E1E; measured: case:unrun2#to read].
        if self.opened(reference)?.1 & 0x0002 == 0 {
            self.cpu.registers.d[0] = ERR_READ_ONLY;
            return Ok(());
        }
        let resources = self.resources_of(reference, 6338)?;
        if index >= resources.len() {
            return fatal("DataMgr.c", 6240, "Err detaching rsrc");
        }
        let removed = resources.remove(index);
        self.opened(reference)?.0.modification += 1;
        self.free_handle(removed.handle)?;
        self.dm_error(0)
    }

    /// One of the running program's own resources given another type or ID,
    /// its handle the same [measured: case:ownresources#to write].
    fn rename_own(&mut self, index: usize, kind: Option<u32>, id: Option<u16>) -> Answer {
        let Some((of, at, _)) = self.resources.get_mut(index) else {
            self.cpu.registers.d[0] = ERR_INDEX_OUT_OF_RANGE;
            return Ok(());
        };
        let was = (of.0, *at, 0);
        of.0 = kind.map_or(of.0, u32::to_be_bytes);
        *at = id.unwrap_or(*at);
        let now = (of.0, *at, 0);
        if let Some(held) = self.got.values_mut().find(|held| **held == was) {
            *held = now;
        }
        if self.running.is_none()
            && let Some((of, at, _)) = self.own.1.get_mut(index)
        {
            (of.0, *at) = (now.0, now.1);
        }
        self.dm_error(0)
    }

    /// `Err DmSetResourceInfo(DmOpenRef dbP, UInt16 index, DmResType
    /// *resTypeP, DmResID *resIDP)`: the type and ID set, those given; a
    /// change counted. Past the last, `dmErrIndexOutOfRange`, not kept as
    /// the last error [read out: +$12994; measured:
    /// case:dmothers#resources].
    pub(super) fn dm_set_resource_info(&mut self) -> Answer {
        let (reference, index) = (self.arg32(0)?, usize::from(self.arg16(4)?));
        let (kind, id) = (self.arg32(6)?, self.arg32(10)?);
        let kind = if kind == 0 { None } else { Some(self.read32(kind)?) };
        let id = if id == 0 { None } else { Some(self.read16(id)?) };
        // A database open to read only refused, before its index is looked
        // at [read out: +$129DC; measured: case:ownresources].
        if let Some(database) = self.rom_opened(reference) {
            if self.dm.rom_modes.get(&reference).is_none_or(|mode| mode & 0x0002 == 0) {
                self.cpu.registers.d[0] = ERR_READ_ONLY;
                return Ok(());
            }
            if database != self.running.unwrap_or(super::launched::SELF) {
                return fault("DmSetResourceInfo of a program's that is not running: not measured");
            }
            return self.rename_own(index, kind, id);
        }
        if self.opened(reference)?.1 & 0x0002 == 0 {
            self.cpu.registers.d[0] = ERR_READ_ONLY;
            return Ok(());
        }
        let Some(resource) = self.resources_of(reference, 6052)?.get_mut(index)
        else {
            self.cpu.registers.d[0] = ERR_INDEX_OUT_OF_RANGE;
            return Ok(());
        };
        resource.kind = kind.unwrap_or(resource.kind);
        resource.id = id.unwrap_or(resource.id);
        self.opened(reference)?.0.modification += 1;
        self.dm_error(0)
    }

    /// `MemHandle DmResizeResource(MemHandle resourceH, UInt32 newSize)`:
    /// of an open database's in RAM, the same handle; a change counted
    /// [read out: +$1246C; measured: case:dmothers#resources]. Of a handle no
    /// open database has, or of one open to read only, the device's error
    /// [measured: case:declined].
    pub(super) fn dm_resize_resource(&mut self) -> Answer {
        let (handle, size) = (self.arg32(0)?, self.arg32(4)?);
        // The last error cleared first [read out: +$1245C; measured:
        // case:reszoo].
        self.dm.last_error = 0;
        let holder = self.dm.order.iter().rev().copied().find(|&reference| {
            self.open_resources(reference)
                .is_some_and(|resources| resources.iter().any(|&(.., held)| held == handle))
        });
        let writable = match holder {
            Some(reference) => self.opened(reference)?.1 & 0x0002 != 0,
            None => false,
        };
        let holding = self.dm.databases.iter().position(|database| {
            database.opens > 0 && database.resources.iter().any(|resource| resource.handle == handle)
        });
        let Some(at) = holding.filter(|_| writable) else {
            return fatal("DataMgr.c", 5672, "Err resizing rsrc");
        };
        // More than a chunk holds, none [measured: case:refused].
        if size > super::memory::MOST_IN_CHUNK {
            self.cpu.registers.a[0] = 0;
            self.dm.last_error = ERR_CHUNK_SIZE;
            return Ok(());
        }
        // As `DmResizeRecord`'s [read out: +$124D6; measured:
        // case:unrun6#grown].
        match self.resize_handle(handle, size)? {
            0 => {}
            super::memory::ERR_CHUNK_LOCKED => return fatal("DataMgr.c", 5672, "Err resizing rsrc"),
            error => {
                self.cpu.registers.a[0] = 0;
                self.dm.last_error = error;
                return Ok(());
            }
        }
        self.dm.databases[at].modification += 1;
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    /// `Err DmDetachResource(DmOpenRef dbP, UInt16 index, MemHandle
    /// *oldHP)`: the resource taken out, its handle given; a change
    /// counted. Past the last, a fatal alert [seen: the device stopped;
    /// read out: +$12BE4; measured: case:dmothers#resources].
    pub(super) fn dm_detach_resource(&mut self) -> Answer {
        let (reference, index, out) = (self.arg32(0)?, usize::from(self.arg16(4)?), self.arg32(6)?);
        let writable = self.opened(reference)?.1 & 0x0002 != 0;
        let resources = self.resources_of(reference, 6206)?;
        if !writable || index >= resources.len() {
            return fatal("DataMgr.c", 6240, "Err detaching rsrc");
        }
        let taken = resources.remove(index);
        self.opened(reference)?.0.modification += 1;
        self.dm.loose.push(taken.handle);
        self.write32(out, taken.handle)?;
        self.dm_error(0)
    }

    /// `Err DmAttachResource(DmOpenRef dbP, MemHandle newH, DmResType
    /// resType, DmResID resID)`: the chunk a resource after the last; a
    /// change counted [read out: +$12A60; measured:
    /// case:dmothers#resources].
    pub(super) fn dm_attach_resource(&mut self) -> Answer {
        let (reference, handle) = (self.arg32(0)?, self.arg32(4)?);
        let (kind, id) = (self.arg32(8)?, self.arg16(12)?);
        self.resources_of(reference, 6110)?;
        if self.opened(reference)?.1 & 0x0002 == 0 {
            return fatal("DataMgr.c", 6158, "Err adding rsrc");
        }
        self.resources_of(reference, 6110)?.push(Resource { kind, id, handle });
        if !self.lists_placed()? {
            self.opened(reference)?.0.resources.pop();
            return self.dm_error(ERR_MEMORY);
        }
        self.opened(reference)?.0.modification += 1;
        self.dm.loose.retain(|&loose| loose != handle);
        self.dm_error(0)
    }

    /// Whether a handle is a resource's of a database in RAM.
    pub(super) fn is_made_resource(&self, handle: u32) -> bool {
        self.dm
            .databases
            .iter()
            .any(|database| database.resources.iter().any(|resource| resource.handle == handle))
    }

    /// A database made as the system makes one when the device starts:
    /// its records' attributes and bytes, in order, each ID the next.
    pub(super) fn system_database(
        &mut self,
        name: &[u8],
        (kind, creator): (u32, u32),
        attributes: u16,
        records: &[(u8, Vec<u8>)],
    ) -> Result<u32, Stop> {
        let mut made = Vec::new();
        let mut next_id = FIRST_ID;
        for (attributes, bytes) in records {
            let Some(handle) = self.new_handle(STORAGE_HEAP, bytes.len() as u32)? else {
                return fault("no room for a system record");
            };
            let (at, _) = self.handle_chunk(handle)?;
            self.write(at, bytes)?;
            made.push(Record {
                attributes: *attributes,
                unique: next_id,
                handle: Some(handle),
            });
            next_id += 1;
        }
        self.dm.made += 1;
        let id = self.dm.made * 2;
        self.dm.databases.push(Database {
            id,
            name: name.to_vec(),
            creator,
            kind,
            modification: 0,
            records: made,
            opens: 0,
            next_id,
            app_info: None,
            sort_info: None,
            attributes,
            version: 0,
            dates: [0; 3],
            resources: Vec::new(),
            program_made: false,
            baseline: 0,
            header: None,
        });
        Ok(id)
    }

    /// The records of the databases of a type and creator, any creator for
    /// nought, in the order made: each database's ID, and each record's
    /// unique ID and chunk. Only the first database's unless `multiple`.
    pub(super) fn records_of(
        &self,
        kind: u32,
        creator: u32,
        multiple: bool,
    ) -> Result<Vec<(u32, u32, u32)>, Stop> {
        let mut found = Vec::new();
        let databases = self
            .dm
            .databases
            .iter()
            .filter(|database| database.kind == kind && (creator == 0 || database.creator == creator));
        for database in databases.take(if multiple { usize::MAX } else { 1 }) {
            for record in &database.records {
                if let Some(handle) = record.handle {
                    found.push((database.id, record.unique, self.read32(handle)?));
                }
            }
        }
        Ok(found)
    }
}
