//! What a program finds when it is launched, as `launch` recorded it: its
//! own database, its resources, and a user interface with nothing in it.
//!
//! Most of this is the answer before anything has been made -- no form, no
//! active window, no menu, no event -- and is all that is here until forms,
//! windows and events are (`ROADMAP.md`, phases 4 to 6). Each routine says
//! what it does not yet do.

// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use super::{Answer, Engine, Stop, fault};

/// The running program's database, as `SysCurAppDatabase` names it. The
/// reference's is an address in a storage heap; this is no address, and
/// only told from nought.
pub(super) const SELF: u32 = 0x0000_0001;
/// A database that is open has this attribute, with the header's own
/// [measured: case:launch#DmDatabaseInfo/attributes].
const ATTRIBUTE_OPEN: u16 = 0x8000;
impl Engine {
    /// Writes through a pointer a program may have left nil.
    pub(super) fn out16(&mut self, pointer: u32, value: u16) -> Answer {
        if pointer == 0 {
            Ok(())
        } else {
            self.write16(pointer, value)
        }
    }

    pub(super) fn out32(&mut self, pointer: u32, value: u32) -> Answer {
        if pointer == 0 {
            Ok(())
        } else {
            self.write32(pointer, value)
        }
    }

    fn nil(&mut self) -> Answer {
        self.cpu.registers.a[0] = 0;
        Ok(())
    }

    pub(super) fn nought(&mut self) -> Answer {
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    // --- the program's own database --------------------------------------

    /// `Err SysCurAppDatabase(UInt16 *cardNoP, LocalID *dbIDP)`.
    pub(super) fn sys_cur_app_database(&mut self) -> Answer {
        let (card, id) = (self.arg32(0)?, self.arg32(4)?);
        self.out16(card, 0)?;
        // A program of the ROM's that `SysAppLaunch` runs, its own
        // [measured: case:prefgeneral#panels, the General panel finding
        // itself in the list of panels].
        self.out32(id, self.running.unwrap_or(SELF))?;
        self.nought()
    }

    /// `Err DmDatabaseInfo(UInt16 cardNo, LocalID dbID, Char *nameP, ...)`:
    /// the header of the program's own database, which is the file's but
    /// for being open [measured: case:launch#DmDatabaseInfo]. No other
    /// database is known.
    pub(super) fn dm_database_info(&mut self) -> Answer {
        let (card, id) = (self.arg16(0)?, self.arg32(2)?);
        if card != 0 {
            return fault(format!("DmDatabaseInfo on card {card}: there is one card"));
        }
        if id != SELF {
            return self.made_database_info(id);
        }
        // The probe's, whatever program is running [measured:
        // case:launcher, the Launcher passing over its own].
        let header = self.own.0.clone();
        let name = self.arg32(6)?;
        if name != 0 {
            self.write(name, &header.name)?;
            self.write(name + header.name.len() as u32, &[0])?;
        }
        self.out16(self.arg32(10)?, header.attributes | ATTRIBUTE_OPEN)?;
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
        self.nought()
    }

    /// `MemHandle DmGet1Resource(DmResType type, DmResID id)`: of the
    /// database opened last, where that is one of the ROM's, as the
    /// Launcher gets each program's name and icon [measured:
    /// case:launcher]; else of the program's own resources; nil where it
    /// has none such. The same handle each time. On the reference the chunk is in a storage heap;
    /// here it is the engine's own, and only locking and unlocking it are
    /// answered.
    pub(super) fn dm_get_1_resource(&mut self) -> Answer {
        self.get_resource(false)
    }

    /// `MemHandle DmGetResource(DmResType type, DmResID resID)`: of a
    /// database of resources in RAM opened last, then the program's, or
    /// else the system's, as the Date Book's month view gets a string of
    /// the system's [measured: case:dateviews#month].
    pub(super) fn dm_get_resource(&mut self) -> Answer {
        self.get_resource(true)
    }

    /// `Int16 DmSearchResource(DmResType resType, DmResID resID, MemHandle
    /// resH, DmOpenRef *dbPP)`: by a handle `DmGetResource` gave, or by
    /// type and ID, the program's own first, then the system's: the
    /// index in its database, and that database's open reference, one
    /// and the same each time; else -1 and nil [measured: case:dmsearch,
    /// as Galax asks]. The references are PalmLoom's own, for telling
    /// apart only: one handed to another call is not measured.
    pub(super) fn dm_search_resource(&mut self) -> Answer {
        let (mut kind, mut id) = (self.arg32(0)?.to_be_bytes(), self.arg16(4)?);
        let handle = self.arg32(6)?;
        // A database of resources open looked in first, the last opened
        // before the others [measured: case:dmsearchopen].
        let wanted = u32::from_be_bytes(kind);
        let opened = self.dm.order.iter().rev().find_map(|&reference| {
            let resources = self.open_resources(reference)?;
            let index = resources.iter().position(|&(of, at, held)| {
                if handle == 0 { (of, at) == (wanted, id) } else { held == handle }
            })?;
            Some((index as u32, reference))
        });
        if let Some((index, reference)) = opened {
            self.out32(self.arg32(10)?, reference)?;
            self.cpu.registers.d[0] = index;
            return Ok(());
        }
        if handle != 0 {
            match self.got.get(&handle) {
                Some(&(of, at, 0)) => (kind, id) = (of, at),
                _ => return fault("DmSearchResource of a handle not got from the program's or the system's: not measured"),
            }
        }
        let own = self.resources.iter().position(|(k, i, _)| k.0 == kind && *i == id);
        let found = match own {
            Some(index) => Some((0, index)),
            None => self.system_resource_index(kind, id).map(|index| (1, index)),
        };
        let (index, reference) = match found {
            Some((which, index)) => {
                if self.search_refs[which] == 0 {
                    self.search_refs[which] = self.chunk(8)?;
                }
                (index as u32, self.search_refs[which])
            }
            None => (0xFFFF, 0),
        };
        self.out32(self.arg32(10)?, reference)?;
        self.cpu.registers.d[0] = index;
        Ok(())
    }

    fn get_resource(&mut self, system_too: bool) -> Answer {
        self.own_info()?;
        let kind = self.arg32(0)?.to_be_bytes();
        let id = self.arg16(4)?;
        // Of the database of resources opened last, others of records opened
        // since passed over, its own only: its handle, as the Modem panel
        // reads its settings from the unsaved preferences [measured:
        // case:prefmodem]; one with none such gives nil, as the Launcher
        // names a program without a name resource by its database's
        // [measured: case:launcherdeleteother]. `DmGetResource` looks
        // through them all, the last opened first, and then the program's
        // and the system's, as the Preferences program finds the
        // digitizer's calibration in the unsaved preferences and so opens
        // its last panel, not the Digitizer's [read out: +$1236E, +$1282E,
        // +$123CA; measured: case:corpus/alarmbee#first, case:reszoo].
        let wanted = u32::from_be_bytes(kind);
        let running = self.running.unwrap_or(SELF);
        let mut found = None;
        for reference in self.dm.order.iter().rev().copied().collect::<Vec<_>>() {
            if let Some(resources) = self.open_resources(reference) {
                if let Some(&(.., handle)) = resources.iter().find(|&&(of, at, _)| of == wanted && at == id) {
                    self.set_last_error(0);
                    self.cpu.registers.a[0] = handle;
                    return Ok(());
                }
            } else if self.kept_resources(reference).is_some() {
                // The running program's own opened again is no other: its
                // handles are the same [measured: case:ownresources#to
                // write].
                let Some(database) = self.rom_opened(reference).filter(|&database| database != running) else {
                    break;
                };
                found = self.rom_resource(database, kind, id).map(|data| (database, data));
            } else {
                continue;
            }
            if found.is_some() {
                break;
            }
            if !system_too {
                self.set_last_error(super::datamgr::ERR_RESOURCE_NOT_FOUND);
                return self.nil();
            }
        }
        if found.is_none() {
            found = match self.resource(kind, id) {
                Some(data) => Some((0, data.to_vec())),
                None if system_too => self.any_resource(kind, id).map(|data| (0, data)),
                None => None,
            };
        }
        // The last error: nought where found, else
        // `dmErrResourceNotFound`, whatever it was before [read out:
        // +$1235C, +$12380, +$123C4, +$12408; measured: case:lasterr,
        // case:reszoo].
        let error = if found.is_some() { 0 } else { super::datamgr::ERR_RESOURCE_NOT_FOUND };
        self.set_last_error(error);
        let Some((source, data)) = found else {
            return self.nil();
        };
        let handle = self.resource_handle((kind, id, source), &data)?;
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    /// A resource's handle, the one given before, or one made of its data.
    pub(super) fn resource_handle(&mut self, key: ([u8; 4], u16, u32), data: &[u8]) -> Result<u32, Stop> {
        if let Some((handle, _)) = self.got.iter().find(|(_, of)| **of == key) {
            return Ok(*handle);
        }
        // The running program's code is where it runs [measured:
        // case:unrun5#within code 1].
        let at = if key == (*b"code", 1, 0) && self.own_entry != 0 {
            self.own_entry
        } else {
            let at = self.chunk(data.len() as u32)?;
            self.write(at, data)?;
            at
        };
        // Its top bit set, as a handle's is [measured:
        // case:heapplace#code 1's handle, the program's own].
        let handle = self.chunk(4)? | super::memory::HANDLE_BIT;
        self.write32(handle, at)?;
        self.got.insert(handle, key);
        Ok(handle)
    }

    /// The size of the resource whose data is at that address, where a
    /// handle `DmGetResource` gave holds it.
    pub(super) fn resource_size_at(&self, at: u32) -> Result<Option<u32>, Stop> {
        for (&handle, &(kind, id, database)) in &self.got {
            if self.read32(handle)? == at {
                let size = match self.resource(kind, id) {
                    _ if database != 0 => self.rom_resource(database, kind, id).map_or(0, |data| data.len()),
                    Some(data) => data.len(),
                    None => self.any_resource(kind, id).map_or(0, |data| data.len()),
                };
                return Ok(Some(size as u32));
            }
        }
        Ok(None)
    }

    /// `Err DmReleaseResource(MemHandle resourceH)`: nought, of nil too
    /// [measured: case:pastcalls].
    pub(super) fn dm_release_resource(&mut self) -> Answer {
        let handle = self.arg32(0)?;
        if handle != 0 && !self.got.contains_key(&handle) && !self.is_made_resource(handle) {
            return fault(format!(
                "DmReleaseResource of {handle:08x}, which is no resource's handle"
            ));
        }
        self.nought()
    }

    /// Where a resource's handle points, if this is one.
    pub(super) fn resource_pointer(&self, handle: u32) -> Option<u32> {
        self.got
            .contains_key(&handle)
            .then(|| self.read32(handle).ok())
            .flatten()
    }

    /// A resource's locks, by its handle: as locked and unlocked; one
    /// never locked, none but the running program's code 1, which is
    /// locked once [measured: case:reslocks].
    pub(super) fn resource_locks(&self, handle: u32) -> u32 {
        if let Some(&locks) = self.resource_locks.get(&handle) {
            return locks;
        }
        u32::from(self.got.get(&handle) == Some(&(*b"code", 1, 0)))
    }

    /// One of the program's own resources made another size, as a field
    /// whose text it is grows it: the same handle, what it held kept
    /// [measured: case:corpus/patiencetyped].
    pub(super) fn resize_own_resource(&mut self, handle: u32, size: u32) -> Answer {
        let Some(&(kind, id, _)) = self.got.get(&handle) else {
            return fault("a resource's resize, not got");
        };
        let from = self.read32(handle)?;
        let held = self.resource(kind, id).map_or(0, <[u8]>::len);
        let mut data = (0..held as u32).map(|at| self.byte(from + at)).collect::<Result<Vec<u8>, Stop>>()?;
        data.resize(size as usize, 0);
        let to = if size as usize > held { self.chunk(size)? } else { from };
        self.write(to, &data)?;
        self.write32(handle, to)?;
        if let Some((.., kept)) = self.resources.iter_mut().find(|(k, i, _)| k.0 == kind && *i == id) {
            *kept = data;
        }
        Ok(())
    }

    /// A resource locked once more, or unlocked once, by its handle
    /// [measured: case:reslocks]. One unlocked with no lock counted, as
    /// those PalmLoom's own workings lock are, is kept at nought: not
    /// measured.
    pub(super) fn lock_resource(&mut self, handle: u32, lock: bool) {
        let locks = self.resource_locks(handle);
        let locks = if lock { locks + 1 } else { locks.saturating_sub(1) };
        self.resource_locks.insert(handle, locks);
    }

    /// Whether a resource's handle is of the program's own resources.
    pub(super) fn is_own_resource(&self, handle: u32) -> bool {
        self.got.get(&handle).is_some_and(|&(kind, id, database)| {
            database == 0 && self.resource(kind, id).is_some()
        })
    }

    /// The handle a resource got is held by, by where it is.
    pub(super) fn resource_handle_at(&self, at: u32) -> Option<u32> {
        self.got.keys().copied().find(|&handle| self.read32(handle).ok() == Some(at))
    }

    /// Whether a handle `DmGetResource` gave is of one of the program's
    /// own resources, in RAM, not one of the ROM's.
    pub(super) fn own_resource_handle(&self, handle: u32) -> bool {
        self.got
            .get(&handle)
            .is_some_and(|&(kind, id, source)| source == 0 && self.resource(kind, id).is_some())
    }

    /// Whether an address is where a resource got is.
    /// The header of the probe's database, or of another in RAM, a chunk of
    /// its own made the first time it is asked for: its name, its attributes, open where it is, its version,
    /// dates, modification number, app info and sort info, type and
    /// creator [measured: case:dbheader], in the 78 bytes of a database's
    /// header; the rest nought. Kept as a resource's is, its unlocking
    /// answered.
    pub(super) fn header_chunk(&mut self, id: u32) -> Result<u32, Stop> {
        const HEADER: [u8; 4] = *b"\0hdr";
        let key = (HEADER, 0, id);
        let kept = self.got.iter().find(|(_, of)| **of == key).map(|(&handle, _)| handle);
        let (header, open) = match self.ram_header(id) {
            Some(header) => (header, self.running == Some(id)),
            None => (self.own.0.clone(), true),
        };
        if let Some(handle) = kept
            && id == SELF
        {
            return self.read32(handle);
        }
        let mut bytes = vec![0; 78];
        bytes[..header.name.len().min(31)].copy_from_slice(&header.name[..header.name.len().min(31)]);
        bytes[32..34].copy_from_slice(&(header.attributes | if open { ATTRIBUTE_OPEN } else { 0 }).to_be_bytes());
        bytes[34..36].copy_from_slice(&header.version.to_be_bytes());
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
            bytes[36 + index * 4..40 + index * 4].copy_from_slice(&long.to_be_bytes());
        }
        // Another's may have changed since: written again.
        if let Some(handle) = kept {
            let at = self.read32(handle)?;
            self.write(at, &bytes)?;
            return Ok(at);
        }
        let at = self.chunk(bytes.len() as u32)?;
        self.write(at, &bytes)?;
        let handle = self.chunk(4)? | super::memory::HANDLE_BIT;
        self.write32(handle, at)?;
        self.got.insert(handle, key);
        Ok(at)
    }

    pub(super) fn is_resource_data(&self, at: u32) -> bool {
        self.got
            .keys()
            .any(|&handle| self.read32(handle).ok() == Some(at))
    }

    // --- a user interface with nothing in it -----------------------------

    /// `WinGetDisplayWindow`, and `WinGetDrawWindow`, which is it at launch
    /// [measured: case:launch].
    pub(super) fn display_window(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.display;
        Ok(())
    }
}
