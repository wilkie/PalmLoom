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
    /// their names' order, each a `SysDBListItemType` of 52 bytes in a
    /// handle of their own -- the name, the creator, the type, the
    /// version, the ID, card 0 and no icon; true [measured:
    /// case:panellist].
    pub(super) fn sys_create_panel_list(&mut self) -> Answer {
        const ITEM: u32 = 52;
        let (count_at, handle_at) = (self.arg32(0)?, self.arg32(4)?);
        let mut panels: Vec<(Vec<u8>, u32, Vec<u8>)> = self
            .rom_databases
            .iter()
            .filter(|database| database.file.get(60..64) == Some(b"panl"))
            .filter_map(|database| {
                let header = database.file.get(..72)?.to_vec();
                Some((database.name.clone(), database.id, header))
            })
            .collect();
        panels.sort();
        if panels.is_empty() {
            return fault("SysCreatePanelList with no panels: not measured");
        }
        let size = panels.len() as u32 * ITEM;
        let Some(handle) = self.new_handle(super::memory::DYNAMIC, size)? else {
            return fault("no room for the panel list");
        };
        let at = self.read32(handle)?;
        self.write(at, &vec![0; size as usize])?;
        for (index, (name, id, header)) in panels.iter().enumerate() {
            let item = at + index as u32 * ITEM;
            self.write(item, name)?;
            self.write(item + 32, &header[64..68])?;
            self.write(item + 36, &header[60..64])?;
            self.write(item + 40, &header[34..36])?;
            self.write32(item + 42, *id)?;
        }
        self.write16(count_at, panels.len() as u16)?;
        self.write32(handle_at, handle)?;
        self.cpu.registers.d[0] = 1;
        Ok(())
    }

    /// The ROM's database of a name.
    pub(super) fn rom_database_named(&self, name: &[u8]) -> Option<u32> {
        self.rom_databases
            .iter()
            .find(|database| database.name == name)
            .map(|database| database.id)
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
