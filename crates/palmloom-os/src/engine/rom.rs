//! The ROM's own databases, read from a person's ROM when PalmLoom runs, as
//! its fonts are: its programs, Memo Pad first, run from there. Nothing of
//! them is committed (`oracle/README.md`, "Text").
//!
//! The ROM is a card: a card header, at 0x100 after it the storage header,
//! whose directory lists the databases by local ID. A local ID is an
//! offset in the card, which the ROM's image begins inside of: the card
//! header says where (`bigROMOffset`). A database's header is a `.pdb`
//! file's, its entries local IDs of chunks, each with a header of eight
//! bytes before it saying its size. Each database is made a `.prc` or
//! `.pdb` file here, so it is read as any other.

use super::{Answer, Engine, fault};

/// A database listed: its name, ID, creator, type and version.
type Listed = (Vec<u8>, u32, [u8; 4], [u8; 4], u16);

/// The card header's `bigROMOffset`: where in the card the image begins.
const BIG_ROM_OFFSET: usize = 104;
/// The storage header, after the card header's 0x100 bytes.
const STORAGE: usize = 0x100;
const STORAGE_SIGNATURE: u32 = 0xFEED_FACE;
/// The storage header's `databaseDirID`.
const DIRECTORY: usize = STORAGE + 0x3C;
/// A database header's fields before its entries, as in a file.
const HEADER: usize = 72;
const RESOURCE: u16 = 0x0001;

/// A database of the ROM: its local ID and itself as a file.
#[derive(Debug, Clone)]
pub struct RomDatabase {
    pub id: u32,
    pub name: Vec<u8>,
    pub file: Vec<u8>,
}

fn long(rom: &[u8], at: usize) -> Option<u32> {
    Some(u32::from_be_bytes(rom.get(at..at + 4)?.try_into().ok()?))
}

fn word(rom: &[u8], at: usize) -> Option<u16> {
    Some(u16::from_be_bytes(rom.get(at..at + 2)?.try_into().ok()?))
}

/// The ROM's databases: None where it is not a card as above.
pub fn databases_in(rom: &[u8]) -> Option<Vec<RomDatabase>> {
    let base = long(rom, BIG_ROM_OFFSET)? as usize;
    if long(rom, STORAGE)? != STORAGE_SIGNATURE {
        return None;
    }
    let at = |local: u32| (local as usize).checked_sub(base);
    let directory = at(long(rom, DIRECTORY)?)?;
    let count = word(rom, directory + 4)?;
    (0..usize::from(count))
        .map(|index| {
            let id = long(rom, directory + 6 + index * 4)?;
            let header = at(id)?;
            database(rom, header, &at).map(|(name, file)| RomDatabase { id, name, file })
        })
        .collect()
}

/// The card header's names, the card's and its maker's, 32 bytes each, its
/// version and when it was made.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct Card {
    pub name: Vec<u8>,
    pub maker: Vec<u8>,
    pub version: u16,
    pub made: u32,
}

/// The card as its header tells of it [read out: Palm III ROM 3.0 +$90A0;
/// measured: case:cardinfo].
pub fn card_in(rom: &[u8]) -> Option<Card> {
    let text = |at: usize| Some(rom.get(at..at + 32)?.split(|&b| b == 0).next()?.to_vec());
    Some(Card { name: text(16)?, maker: text(48)?, version: word(rom, 80)?, made: long(rom, 82)? })
}

/// The card header's `checksumBytes`.
const CHECKSUM_BYTES: usize = 108;
/// The storage header's `heapListOffset`.
const HEAP_LIST: usize = STORAGE + 0x30;

/// The ROM's size as `MemCardInfo` answers it, four bytes fewer than the
/// card header's `checksumBytes`, and its heap's, as its header says
/// [measured: case:dbdirectory, both ROMs]; and where its heap is, as its
/// heap list says [measured: case:heapplace#heap 2].
pub fn sizes_in(rom: &[u8]) -> Option<(u32, u32, u32)> {
    let base = long(rom, BIG_ROM_OFFSET)? as usize;
    let list = long(rom, HEAP_LIST)? as usize;
    let heap = long(rom, list.checked_sub(base)? + 2)?;
    let heap_size = long(rom, (heap as usize).checked_sub(base)? + 2)?;
    Some((long(rom, CHECKSUM_BYTES)?.checked_sub(4)?, heap_size, heap))
}

/// A chunk's bytes, by its local ID: its size from its header, less the
/// header and what the size was rounded up by.
fn chunk(rom: &[u8], start: usize) -> Option<&[u8]> {
    let size_word = long(rom, start.checked_sub(8)?)?;
    let size = (size_word & 0x00FF_FFFF) as usize;
    let adjust = (size_word >> 24 & 0x0F) as usize;
    rom.get(start..start + size.checked_sub(8 + adjust)?)
}

fn database(
    rom: &[u8],
    header: usize,
    at: &dyn Fn(u32) -> Option<usize>,
) -> Option<(Vec<u8>, Vec<u8>)> {
    let fields = rom.get(header..header + HEADER)?;
    let name = fields[..32].split(|&b| b == 0).next()?.to_vec();
    let resource = word(rom, header + 32)? & RESOURCE != 0;
    let count = usize::from(word(rom, header + HEADER + 4)?);
    let entries = header + HEADER + 6;
    let size = if resource { 10 } else { 8 };
    let mut file = fields.to_vec();
    // No app info or sort info: their local IDs are not offsets here.
    file[52..60].fill(0);
    file.extend_from_slice(&[0; 4]);
    file.extend_from_slice(&(count as u16).to_be_bytes());
    let mut data_at = file.len() + count * size + 2;
    let mut bodies = Vec::new();
    for index in 0..count {
        let entry = rom.get(entries + index * size..entries + (index + 1) * size)?;
        let (local, head) = if resource {
            (long(entry, 6)?, &entry[..6])
        } else {
            (long(entry, 0)?, &entry[4..8])
        };
        let body = chunk(rom, at(local)?)?;
        if resource {
            file.extend_from_slice(head);
            file.extend_from_slice(&(data_at as u32).to_be_bytes());
        } else {
            file.extend_from_slice(&(data_at as u32).to_be_bytes());
            file.extend_from_slice(head);
        }
        data_at += body.len();
        bodies.push(body);
    }
    file.extend_from_slice(&[0; 2]);
    for body in bodies {
        file.extend_from_slice(body);
    }
    Some((name, file))
}

impl Engine {
    /// The ROM's database of a local ID, if it is one.
    pub(super) fn rom_database(&self, id: u32) -> Option<&RomDatabase> {
        self.rom_databases.iter().find(|database| database.id == id)
    }

    /// `Boolean SysCreatePanelList(UInt16 *panelCount, MemHandle
    /// *panelIDs)`: the ROM's panels, its databases of type `panl`, in
    /// their names' order, as `list_databases` makes them [measured:
    /// case:panellist].
    pub(super) fn sys_create_panel_list(&mut self) -> Answer {
        let (count_at, handle_at) = (self.arg32(0)?, self.arg32(4)?);
        let mut panels = self.listed_databases(*b"panl", None, false)?;
        panels.sort_by(|one, other| one.0.cmp(&other.0));
        self.list_databases(&panels, count_at, handle_at)
    }

    /// `Boolean SysCreateDataBaseList(UInt32 type, UInt32 creator, UInt16
    /// *dbCount, MemHandle *dbIDs, Boolean lookupName)`, its names looked
    /// up: each database of the type, and of the creator unless it is
    /// nought, named by its `tAIN` 1000 where it has one -- Calc, Prefs,
    /// Applications -- and in the order `StrCompare` gives the names, the
    /// program installed among them [measured: case:dblist#named], whatever
    /// runs, as Preferences lists it for a button [measured:
    /// `case:corpus/spacetraderkeys`]. Not looked
    /// up, of one, as HotSync's of 'htal' [measured: case:dblist#htal];
    /// of more, their order is not measured. Of none, not so, the count
    /// nought and the list a handle already freed [read out: Palm III ROM
    /// 3.0 +$886A; measured: case:smalledges#none].
    pub(super) fn sys_create_data_base_list(&mut self) -> Answer {
        let (kind, creator) = (self.arg32(0)?.to_be_bytes(), self.arg32(4)?);
        let (count_at, handle_at) = (self.arg32(8)?, self.arg32(12)?);
        let lookup = self.byte(self.cpu.registers.sp() + 16)? != 0;
        if self.made_of_kind(u32::from_be_bytes(kind)) {
            return fault("SysCreateDataBaseList with a database made among them: not measured");
        }
        let creator = (creator != 0).then_some(creator.to_be_bytes());
        let mut found = self.listed_databases(kind, creator, lookup)?;
        let (own, resources) = &*self.own;
        if own.kind.0 == kind && creator.is_none_or(|creator| own.creator.0 == creator) {
            let called = resources.iter().find(|(kind, id, _)| lookup && kind.0 == *b"tAIN" && *id == 1000);
            let name = called.map_or_else(
                || own.name.clone(),
                |(.., text)| text.split(|&byte| byte == 0).next().unwrap_or(&[]).to_vec(),
            );
            found.push((name, super::launched::SELF, own.creator.0, own.kind.0, own.version));
        }
        let value = |text: &[u8], at: usize| {
            text.get(at).map_or(0, |byte| crate::collation::VALUE[usize::from(*byte)])
        };
        found.sort_by(|(one, ..), (other, ..)| {
            (0..=one.len().max(other.len()))
                .map(|at| value(one, at).cmp(&value(other, at)))
                .find(|order| order.is_ne())
                .unwrap_or(std::cmp::Ordering::Equal)
        });
        if found.is_empty() {
            const ROOM: u32 = 16 * 52;
            let Some(handle) = self.new_handle(super::memory::DYNAMIC, ROOM)? else {
                return fault("no room for a list of databases");
            };
            self.write16(count_at, 0)?;
            self.write32(handle_at, handle)?;
            self.free_handle(handle)?;
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        if !lookup && found.len() > 1 {
            // Of 'panl', eight, not in the directory's order nor their
            // names' nor their headers': not understood.
            return fault("SysCreateDataBaseList, not looked up, of more than one: not measured");
        }
        self.list_databases(&found, count_at, handle_at)
    }

    /// The ROM's databases of a type, and of a creator where one is given:
    /// each one's name -- its `tAIN` 1000's where `named` and it has one
    /// -- ID, creator, type and version.
    fn listed_databases(
        &self,
        kind: [u8; 4],
        creator: Option<[u8; 4]>,
        named: bool,
    ) -> Result<Vec<Listed>, super::Stop> {
        let mut found = Vec::new();
        for database in &self.rom_databases {
            let Some(header) = database.file.get(..72) else {
                continue;
            };
            let four = |at: usize| [header[at], header[at + 1], header[at + 2], header[at + 3]];
            if four(60) != kind || creator.is_some_and(|creator| four(64) != creator) {
                continue;
            }
            let mut name = database.name.clone();
            if named {
                let Ok(parsed) = palmloom_pdb::Database::parse(&database.file) else {
                    return fault("a ROM's database that does not read");
                };
                if let palmloom_pdb::Entries::Resources(resources) = &parsed.entries
                    && let Some(text) = resources
                        .iter()
                        .find(|resource| resource.kind.0 == *b"tAIN" && resource.id == 1000)
                {
                    name = text.data.split(|&byte| byte == 0).next().unwrap_or(&[]).to_vec();
                }
            }
            let version = u16::from_be_bytes([header[34], header[35]]);
            found.push((name, database.id, four(64), four(60), version));
        }
        Ok(found)
    }

    /// A list of databases in a handle of its own, each a
    /// `SysDBListItemType` of 52 bytes: the name, the creator, the type,
    /// the version, the ID, card 0 and no icon; its count written, and
    /// true [measured: case:panellist, case:dblist].
    fn list_databases(&mut self, found: &[Listed], count_at: u32, handle_at: u32) -> Answer {
        const ITEM: u32 = 52;
        let size = found.len() as u32 * ITEM;
        let Some(handle) = self.new_handle(super::memory::DYNAMIC, size)? else {
            return fault("no room for a list of databases");
        };
        let at = self.read32(handle)?;
        self.write(at, &vec![0; size as usize])?;
        for (index, (name, id, creator, kind, version)) in found.iter().enumerate() {
            let item = at + index as u32 * ITEM;
            self.write(item, name)?;
            self.write(item + 32, creator)?;
            self.write(item + 36, kind)?;
            self.write16(item + 40, *version)?;
            self.write32(item + 42, *id)?;
        }
        self.write16(count_at, found.len() as u16)?;
        self.write32(handle_at, handle)?;
        self.cpu.registers.d[0] = 1;
        Ok(())
    }

    /// `UInt16 DmNumDatabases(UInt16 cardNo)`: the ROM's, then those in
    /// RAM, the probe among them.
    pub(super) fn dm_num_databases(&mut self) -> Answer {
        // None on a card that is not there [measured: case:cardinfo].
        let there = self.arg16(0)? == 0;
        self.cpu.registers.d[0] = if there { self.directory().len() as u32 } else { 0 };
        Ok(())
    }

    /// `LocalID DmGetDatabase(UInt16 cardNo, UInt16 index)`: the ROM's
    /// first, in its directory's order [measured: case:dbdirectory]; then
    /// those in RAM, in an order not measured, the probe's last; past
    /// them, none [measured: case:smalledges#past the last].
    pub(super) fn dm_get_database(&mut self) -> Answer {
        let index = usize::from(self.arg16(2)?);
        // None on a card that is not there [measured: case:cardinfo].
        let there = self.arg16(0)? == 0;
        let id = self.directory().get(index).copied().filter(|_| there).unwrap_or(0);
        self.cpu.registers.d[0] = id;
        Ok(())
    }

    /// Every database's local ID, as `DmGetDatabase` gives them.
    fn directory(&self) -> Vec<u32> {
        let rom = self.rom_databases.iter().map(|database| database.id);
        rom.chain(self.dm.made_ids()).chain((!self.dm.own_deleted).then_some(super::launched::SELF)).collect()
    }

    fn card_zero(&mut self, trap: &str) -> Answer {
        match self.arg16(0)? {
            0 => Ok(()),
            card => fault(format!("{trap} on card {card}: there is one card")),
        }
    }

    /// The probe's own database's bytes, as `DmDatabaseSize` gives them.
    pub(super) fn own_database_size(&self) -> u32 {
        if self.dm.own_deleted {
            return 0;
        }
        let count = self.own.1.len() as u32;
        let data: u32 = self.own.1.iter().map(|(.., bytes)| bytes.len() as u32).sum();
        data + 84 + 22 * count
    }

    /// `Err DmDatabaseSize(UInt16 cardNo, LocalID dbID, UInt32
    /// *numRecordsP, UInt32 *totalBytesP, UInt32 *dataBytesP)`: its
    /// entries; the bytes of their contents, the app info's not counted;
    /// and those with its header's and each entry's. A ROM's database's
    /// header is 80 bytes and each resource 18, its entry and its chunk's
    /// header [measured: case:dbdirectory, every one]; in RAM the header
    /// is 84, a record 20 and a resource 22 [measured: case:dbsize, the
    /// probe's own among them].
    pub(super) fn dm_database_size(&mut self) -> Answer {
        self.card_zero("DmDatabaseSize")?;
        let id = self.arg32(2)?;
        let (count, data, total) = if let Some(database) = self.rom_database(id) {
            let Ok(parsed) = palmloom_pdb::Database::parse(&database.file) else {
                return fault("a ROM's database that does not read");
            };
            let palmloom_pdb::Entries::Resources(resources) = &parsed.entries else {
                return fault("DmDatabaseSize of a ROM's database of records: not measured");
            };
            let count = resources.len() as u32;
            let data: u32 = resources.iter().map(|resource| resource.data.len() as u32).sum();
            (count, data, data + 80 + 18 * count)
        } else if id == super::launched::SELF {
            let count = self.own.1.len() as u32;
            let data: u32 = self.own.1.iter().map(|(.., bytes)| bytes.len() as u32).sum();
            (count, data, self.own_database_size())
        } else {
            let (sizes, resources) = self.made_record_sizes(id)?;
            let count = sizes.len() as u32;
            let data: u32 = sizes.iter().sum();
            let entry = if resources { 22 } else { 20 };
            (count, data, data + 84 + entry * count)
        };
        self.out32(self.arg32(6)?, count)?;
        self.out32(self.arg32(10)?, total)?;
        self.out32(self.arg32(14)?, data)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `LocalIDKind MemLocalIDKind(LocalID local)` of a database: a
    /// pointer's for the ROM's, a handle's for those in RAM [measured:
    /// case:dbdirectory].
    pub(super) fn mem_local_id_kind(&mut self) -> Answer {
        let local = self.arg32(0)?;
        let kind = if self.rom_database(local).is_some() {
            0
        } else if self.directory().contains(&local) {
            1
        } else if let Some((handle, _)) = self.local_named(local) {
            // A chunk's: a handle's, odd, or a pointer's [measured:
            // case:traps40].
            u32::from(handle)
        } else {
            return fault(format!("MemLocalIDKind of {local:08x}, not a database's: not measured"));
        };
        self.cpu.registers.d[0] = kind;
        Ok(())
    }

    /// The ROM's database of a name.
    pub(super) fn rom_database_named(&self, name: &[u8]) -> Option<u32> {
        self.rom_databases
            .iter()
            .find(|database| database.name == name)
            .map(|database| database.id)
    }

    /// How many of the ROM's databases are before the one of an ID, in the
    /// order they are looked through.
    pub(super) fn rom_databases_before(&self, id: u32) -> Option<f64> {
        let at = self.rom_databases.iter().position(|database| database.id == id)?;
        Some(f64::from(u32::try_from(at).unwrap_or(u32::MAX)))
    }

    /// `DmDatabaseInfo` of a ROM's database: its header's fields, as
    /// `case:memopad#find` read Memo Pad's.
    pub(super) fn rom_database_info(&mut self, id: u32) -> Answer {
        let Some(database) = self.rom_database(id) else {
            return fault(format!("DmDatabaseInfo of {id:08x}: no such database"));
        };
        let Ok(parsed) = palmloom_pdb::Database::parse(&database.file) else {
            return fault("a ROM's database that does not read");
        };
        let header = parsed.header;
        let name = self.arg32(6)?;
        if name != 0 {
            self.write(name, &header.name)?;
            self.write(name + header.name.len() as u32, &[0])?;
        }
        self.out16(self.arg32(10)?, header.attributes)?;
        self.out16(self.arg32(14)?, header.version)?;
        let longs = [
            header.created,
            header.modified,
            header.backed_up,
            header.modification_number,
            header.app_info,
            header.sort_info,
            u32::from_be_bytes(header.kind.0),
            u32::from_be_bytes(header.creator.0),
        ];
        for (index, long) in longs.into_iter().enumerate() {
            self.out32(self.arg32(18 + index as u32 * 4)?, long)?;
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }
}
