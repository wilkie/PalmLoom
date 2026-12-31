//! The ROM's shared libraries, loaded and run: `SysLibLoad` makes one's
//! code a chunk of its own, gives it an entry in the library table and
//! calls its install entry, which says where its dispatch table is; a
//! library's trap goes through that table to its code, as the reference's
//! dispatcher sends it. HotSync loads its transport so, the PADHTAL
//! Library.

use std::collections::BTreeMap;

use super::{Answer, Engine, fatal, fault};

/// The first reference number a library loaded is given: those before
/// are the system's [measured: case:htal, the PADHTAL Library's 4].
const FIRST_LOADED: u16 = 4;
/// A library table entry, `SysLibTblEntryType`: its dispatch table, its
/// globals, its database and its code's handle.
const ENTRY: u32 = 16;

/// A library loaded: its table entry, and whether it is still loaded.
#[derive(Debug, Clone, Copy)]
pub(super) struct Loaded {
    entry: u32,
    removed: bool,
}

/// The libraries loaded, by reference number.
pub(super) type Libraries = BTreeMap<u16, Loaded>;

impl Engine {
    /// `Err SysLibLoad(UInt32 libType, UInt32 libCreator, UInt16
    /// *refNumP)` of a library of the ROM: its code, `libr` 0, installed,
    /// the reference 4 written and no error; its install entry sets no
    /// globals [measured: case:htal]. One there is no database of, the
    /// error `sysErrLibNotFound` and the reference -1, as Sony's, which
    /// Lode Runner loads [measured: case:syslib]. Each load takes
    /// the first entry free, one removed being so, and else one more,
    /// loaded already or not [read out: Palm III ROM 3.0 +$7D44 to
    /// +$7DEE; measured: case:corpus/hotsyncthrice]. One in RAM is not
    /// measured.
    pub(super) fn sys_lib_load(&mut self) -> Answer {
        let (kind, creator, reference_at) = (self.arg32(0)?, self.arg32(4)?, self.arg32(8)?);
        let database = self.rom_databases.iter().find(|database| {
            let header = |at: usize| database.file.get(at..at + 4).map(|bytes| u32::from_be_bytes(bytes.try_into().unwrap_or_default()));
            header(60) == Some(kind) && header(64) == Some(creator)
        });
        let Some(database) = database.map(|database| database.id) else {
            if self.ram_database_of(kind, creator) {
                return fault(format!("SysLibLoad of {kind:08x} {creator:08x}, in RAM: not measured"));
            }
            self.write16(reference_at, 0xFFFF)?;
            self.cpu.registers.d[0] = 0x050A;
            return Ok(());
        };
        let Some(code) = self.rom_resource(database, *b"libr", 0) else {
            return fault("SysLibLoad of a library without its code: not measured");
        };
        let at = self.chunk(code.len() as u32)?;
        self.write(at, &code)?;
        let free = self.libraries.iter().find(|(_, loaded)| loaded.removed);
        let (reference, entry) = match free.map(|(&reference, loaded)| (reference, loaded.entry)) {
            Some(place) => place,
            None => (FIRST_LOADED + self.libraries.len() as u16, self.chunk(ENTRY)?),
        };
        self.write(entry, &[0; ENTRY as usize])?;
        self.write32(entry + 8, database)?;
        let mut arguments = reference.to_be_bytes().to_vec();
        arguments.extend_from_slice(&entry.to_be_bytes());
        let error = self.call_now(at, &arguments)?;
        if error != 0 {
            return fault(format!("a library's install entry answering {error:04x}: not measured"));
        }
        self.libraries.insert(reference, Loaded { entry, removed: false });
        self.write16(reference_at, reference)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `SysLibTblEntryPtr SysLibTblEntry(UInt16 refNum)` of a library
    /// loaded: its entry, removed or not [measured: case:htal]. Of the
    /// system's, not measured.
    pub(super) fn sys_lib_tbl_entry(&mut self) -> Answer {
        let reference = self.arg16(0)?;
        let Some(loaded) = self.libraries.get(&reference) else {
            return fault(format!("SysLibTblEntry of {reference}, not loaded: not measured"));
        };
        self.cpu.registers.a[0] = loaded.entry;
        Ok(())
    }

    /// `Err SysLibRemove(UInt16 refNum)` of a library loaded: no error,
    /// its entry still there [measured: case:htal]; removed already, the
    /// same; of the reference -1, `sysErrParamErr` [read out: +$7FDA;
    /// measured: case:prefversion].
    pub(super) fn sys_lib_remove(&mut self) -> Answer {
        const PARAMETER: u32 = 0x0502;
        let reference = self.arg16(0)?;
        if reference == 0xFFFF {
            self.cpu.registers.d[0] = PARAMETER;
            return Ok(());
        }
        match self.libraries.get_mut(&reference) {
            Some(loaded) => loaded.removed = true,
            // [measured: case:pastcalls]
            None => return fatal("MemoryMgrNew.c", 3970, "Invalid handle"),
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// A library loaded's trap: its code at the dispatch table's offset of
    /// the trap's number, called as the dispatcher calls it, to return
    /// past the selector. None where the library is not one loaded.
    pub(super) fn loaded_library_trap(&mut self, selector: u16, back: u32) -> Result<bool, super::Stop> {
        let reference = self.arg16(0)?;
        let Some(loaded) = self.libraries.get(&reference).copied() else {
            return Ok(false);
        };
        let index = u32::from(selector - super::LIBRARY_BASE);
        if loaded.removed || index == 0 {
            return fault(format!("library trap {selector:04X} of library {reference}: not measured"));
        }
        let table = self.read32(loaded.entry)?;
        let offset = self.read16(table + index * 2)?;
        let sp = self.cpu.registers.sp() - 4;
        self.cpu.registers.set_sp(sp);
        self.write32(sp, back)?;
        self.cpu.registers.pc = table + u32::from(offset);
        Ok(true)
    }
}

impl Engine {
    /// `Err DlkControl(DlkCtlEnum op, void *param1P, void *param2P)`, its
    /// op a byte: what each that gets gives, as the reset leaves it: the
    /// second none, a byte and its text empty; the filter table, none, its
    /// size nought and its buffer left; LAN Sync, off; the server's
    /// address, nought. Each that sets, no error; op nought, one [measured:
    /// case:htal, as HotSync asks; case:refused]. What is set is not kept.
    pub(super) fn dlk_control(&mut self) -> Answer {
        const NONE: u8 = 0;
        const GET_TEXT: u8 = 1;
        const GET_FILTER_TABLE: u8 = 3;
        const GET_LAN_SYNC: u8 = 5;
        const GET_ADDRESS: u8 = 7;
        const ERR_PARAM: i32 = 0x0E01;
        let op = self.byte(self.cpu.registers.sp())?;
        match op {
            NONE => return self.answer_number(ERR_PARAM),
            GET_TEXT => {
                self.write(self.arg32(2)?, &[0])?;
                self.write16(self.arg32(6)?, 0)?;
            }
            GET_LAN_SYNC => self.write16(self.arg32(2)?, 0)?,
            GET_FILTER_TABLE => self.write16(self.arg32(6)?, 0)?,
            GET_ADDRESS => self.write32(self.arg32(2)?, 0)?,
            2 | 4 | 6 | 8 => {}
            _ => return fault(format!("DlkControl {op}: not measured")),
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }
}

impl Engine {
    /// `Err DlkGetSyncInfo(UInt32 *succSyncDateP, UInt32 *lastSyncDateP,
    /// DlkSyncStateType *syncStateP, Char *nameBufP, Char *logBufP, Int32
    /// *logLenP)` of a device never synced: no dates, the state nought, no
    /// user name, no log and its length nought, and no error [measured:
    /// case:htal]. Each given or not. The first time, the Desktop Link's
    /// preferences, `psys` 4, put in the Unsaved Preferences after the
    /// others, a change counted; not again [measured: case:dlkprefs].
    pub(super) fn dlk_get_sync_info(&mut self) -> Answer {
        const SYSTEM: u32 = u32::from_be_bytes(*b"psys");
        self.preferences_opened()?;
        if self.app_preference(false, SYSTEM, 4)?.is_none() {
            let mut prefs = [0u8; 44];
            prefs[..2].copy_from_slice(&[1, 2]);
            prefs[38] = 1;
            prefs[41] = 1;
            self.set_app_preference(false, SYSTEM, 4, &prefs)?;
        }
        self.out32(self.arg32(0)?, 0)?;
        self.out32(self.arg32(4)?, 0)?;
        for at in [8, 12, 16] {
            let pointer = self.arg32(at)?;
            if pointer != 0 {
                self.write(pointer, &[0])?;
            }
        }
        self.out32(self.arg32(20)?, 0)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }
}
