//! Preferences, the system's and a program's, and the exchange manager's
//! registry, as far as Memo Pad asks of them [measured: case:memodb].

// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use std::collections::BTreeMap;

use super::{Answer, Engine, fatal, fault};

/// `noPreferenceFound`.
const NONE_FOUND: u32 = 0xFFFF_FFFF;

/// A program's preferences set: by creator, id and whether saved, the
/// version and bytes.
#[derive(Debug, Default)]
pub(super) struct Prefs {
    set: BTreeMap<(u32, u16, bool), (u16, Vec<u8>)>,
    /// The password, where one is set.
    password: Option<Vec<u8>>,
    /// The seconds before the device turns itself off, where a program
    /// has set them.
    auto_off: Option<u16>,
    /// The default volumes, alarm, system and master, where a program has
    /// set them.
    volumes: Option<[u16; 3]>,
    /// `SysRandom`'s seed, where a call has moved it.
    random: Option<u32>,
    /// `KeyRates`' initial delay, period and double-tap delay in ticks,
    /// and whether keys queue ahead, where a program has set them.
    key_rates: Option<([u16; 3], bool)>,
}

/// `SysRandom`'s seed as the reset leaves it on the retail ROM: the one
/// its first nine numbers in the probe can come of. The debug ROM's
/// differs [measured: case:sysrandom, "as the reset leaves it"].
const RANDOM_AT_RESET: u32 = 0xEE64_08E2;

/// `KeyRates`' rates as the reset leaves them: 50, 12 and 200 ticks, keys
/// not queued ahead [measured: case:keyrates].
const KEY_RATES: ([u16; 3], bool) = ([50, 12, 200], false);

/// The default volumes after the reset, alarm, system and master
/// [measured: case:prefset].
const VOLUMES: [u16; 3] = [64; 3];

/// The seconds before the device turns itself off, after the reset: the
/// two minutes Auto-off shows [measured: case:prefset].
const AUTO_OFF_SECONDS: u16 = 120;

/// The bytes the system's preferences are kept in, Saved Preferences'
/// `psys` 0, the version first.
const BLOCK: usize = 76;

/// Where a choice of the system's preferences is in the block.
#[derive(Debug, Clone, Copy)]
enum Place {
    Byte(usize),
    Word(usize),
    Long(usize),
    /// The volume there: the choice, 1 for none and else nought; set, a
    /// volume of none or of 64.
    Level(usize),
    /// A volume, and the byte of its level, which follows it as it is set.
    Volume(usize, usize),
    /// A byte, or a word, set by nothing.
    ByteKept(usize),
    WordKept(usize),
    /// The bit of the word's that hides nothing more.
    Bit(usize),
}

/// Each choice's place [read out: Palm III ROM 3.0 +$1D6F8, +$1D91C;
/// measured: case:prefall].
const CHOICES: [Place; 37] = [
    Place::Word(0),
    Place::Byte(2),
    Place::Byte(3),
    Place::Byte(4),
    Place::Byte(5),
    Place::Byte(6),
    Place::Byte(7),
    Place::Byte(8),
    Place::Level(62),
    Place::Level(64),
    Place::Level(66),
    Place::Byte(12),
    Place::Byte(13),
    Place::ByteKept(14),
    Place::ByteKept(15),
    Place::Byte(18),
    Place::Bit(16),
    Place::Long(20),
    Place::Byte(24),
    Place::Word(26),
    Place::Long(28),
    Place::Long(32),
    Place::Long(36),
    Place::Long(40),
    Place::Long(44),
    Place::Long(48),
    Place::Long(52),
    Place::WordKept(16),
    Place::Long(56),
    Place::Byte(60),
    Place::Volume(62, 9),
    Place::Volume(64, 10),
    Place::Volume(66, 11),
    Place::Byte(68),
    Place::Byte(69),
    Place::Word(70),
    Place::Long(72),
];

/// What a program's preference that is kept takes to be got, in clocks:
/// 100 in 124 ticks (case:trapcost50; 57 calls traced, most within 6,000),
/// and 391 for each kept before it.
pub(super) const FOUND: f64 = 205_000.0;

impl Engine {
    /// Whether a program has set any preference that the preferences'
    /// databases do not follow: the password, a resource of Unsaved
    /// Preferences' made of it, not measured. The default volumes and the
    /// time before turning off are not in them [measured:
    /// case:prefsysdb2, `SndSetDefaultVolume` and `SysSetAutoOffTime`
    /// changing nothing there].
    pub(super) fn preferences_set(&self) -> bool {
        self.prefs.password.is_some()
    }

    /// `void PrefGetPreferences(SystemPreferencesPtr p)`: 213,100 clocks,
    /// and 4,660 for each database the program has made (case:trapcost21,
    /// twenty made; 11 programs that made none, traced).
    pub(super) fn pref_get_preferences(&mut self) -> Answer {
        self.preferences_opened()?;
        self.cpu.cycles += 213_100 + 4_660 * self.made_databases() as u64;
        let at = self.arg32(0)?;
        let system = self.system_preferences();
        self.write(at, &system)
    }

    /// The day weeks begin on, nought for Sunday: the system's
    /// preferences' byte 5, as set or as the reset leaves it.
    pub(super) fn week_start(&self) -> i64 {
        i64::from(self.system_preferences()[5])
    }

    /// The time format, a `TimeFormatType`: the system's preferences'
    /// byte 6, as set or as the reset leaves it.
    pub(super) fn time_format(&self) -> u8 {
        self.system_preferences()[6]
    }

    /// The decimal point of the number format the preferences choose.
    pub(super) fn decimal_point(&self) -> Result<u8, super::Stop> {
        Ok(separators_of(self.system_preferences()[7])[1])
    }

    /// The block the system's preferences are kept in: Saved Preferences'
    /// `psys` 0, or as the reset leaves it where there is none.
    fn preference_block(&self) -> [u8; BLOCK] {
        let kept = self.saved_system().and_then(|at| self.bytes(at, BLOCK as u32).ok());
        kept.unwrap_or_else(super::reset::saved_system).try_into().unwrap_or([0; BLOCK])
    }

    /// The system's preferences' first eighteen bytes.
    pub(super) fn system_preferences(&self) -> [u8; 18] {
        let block = self.preference_block();
        std::array::from_fn(|index| block[index])
    }

    /// `void PrefSetPreferences(SystemPreferencesPtr p)`: the eighteen
    /// bytes `PrefGetPreferences` gives, written over the first of the
    /// block, in place, no change counted [measured: case:security,
    /// case:prefsetall, case:prefsysdb, case:prefall]. The version changed,
    /// the block is made anew by it (`preferences_renewed`).
    pub(super) fn pref_set_preferences(&mut self) -> Answer {
        self.preferences_opened()?;
        let system = self.bytes(self.arg32(0)?, 18)?;
        self.write_saved_system(0, &system)?;
        self.preferences_renewed()
    }

    /// The preferences' block made version 4 again where another was set: of
    /// one below 2, all but a few bytes as the reset leaves it, and the
    /// country's and language's features set; below 3, the sounds' volumes
    /// and what follows them; below 4, the last six bytes; a later version,
    /// the number alone. The device does it as the block is next read [read
    /// out: Palm III ROM 3.0 +$1D320 to +$1D5DC; measured:
    /// case:prefversion].
    fn preferences_renewed(&mut self) -> Answer {
        const CURRENT: u16 = 4;
        const LAUNCHER: usize = 52;
        let block = self.preference_block();
        let version = u16::from_be_bytes([block[0], block[1]]);
        if version == CURRENT {
            return Ok(());
        }
        let reset = super::reset::saved_system();
        // Where each step begins to write, and past which it does not.
        let steps: &[(usize, usize)] = match version {
            0 | 1 => &[(2, 18), (20, 25), (26, 61), (62, 70), (70, 76)],
            2 => &[(62, 70), (70, 76)],
            3 => &[(70, 76)],
            _ => &[],
        };
        for &(from, to) in steps {
            self.write_saved_system(from, &reset[from..to])?;
        }
        if version == 2 && block[LAUNCHER..LAUNCHER + 4] == *b"0000" {
            self.write_saved_system(LAUNCHER, b"lnch")?;
        }
        if version < 2 {
            for (number, value) in [(5u16, u32::from(reset[2])), (6, 0)] {
                let mut arguments = b"psys".to_vec();
                arguments.extend_from_slice(&number.to_be_bytes());
                arguments.extend_from_slice(&value.to_be_bytes());
                self.with_arguments(&arguments, Self::ftr_set)?;
            }
        }
        self.write_saved_system(0, &CURRENT.to_be_bytes())
    }

    /// A program's preference, its version before it.
    pub(super) fn kept_app_preference(&self, saved: bool, creator: u32, id: u16) -> Result<Option<Vec<u8>>, super::Stop> {
        if let Some(kept) = self.app_preference(saved, creator, id)? {
            return Ok(Some(kept));
        }
        Ok(self.prefs.set.get(&(creator, id, saved)).map(|(version, bytes)| {
            let mut kept = version.to_be_bytes().to_vec();
            kept.extend_from_slice(bytes);
            kept
        }))
    }

    /// `Int16 PrefGetAppPreferences(UInt32 creator, UInt16 id, void
    /// *prefs, UInt16 *prefsSize, Boolean saved)`: none set,
    /// `noPreferenceFound`, nothing written [measured:
    /// case:memodb#preferences]; set, as many bytes as there is room for,
    /// the size of all, and the version [measured: case:oddargs#prefs].
    pub(super) fn pref_get_app_preferences(&mut self) -> Answer {
        self.preferences_opened()?;
        let (creator, id, prefs, size_at) = (
            self.arg32(0)?,
            self.arg16(4)?,
            self.arg32(6)?,
            self.arg32(10)?,
        );
        let saved = self.byte(self.cpu.registers.sp() + 14)? != 0;
        let kept = self.kept_app_preference(saved, creator, id)?;
        self.cpu.cycles += 391 * self.preferences_passed(saved, creator, id);
        let Some(kept) = kept.filter(|kept| kept.len() >= 2) else {
            // 243,600 clocks, saved or not, 391 for each of the program's
            // resources, looked through first, and 4,680 for each database
            // it has made (100 in 149 ticks, case:trapcost50; twenty made,
            // case:trapcost21; 9 of 10 programs traced within 4,000).
            self.cpu.cycles += 243_600 + 391 * self.resources.len() as u64 + 4_680 * self.made_databases() as u64;
            self.cpu.registers.d[0] = NONE_FOUND;
            self.set_last_error(super::datamgr::ERR_RESOURCE_NOT_FOUND);
            return Ok(());
        };
        // Found, the program's own are not looked through (13 traced).
        self.cpu.cycles += FOUND as u64 + 4_680 * self.made_databases() as u64;
        let (version, bytes) = (u16::from_be_bytes([kept[0], kept[1]]), kept[2..].to_vec());
        let room = usize::from(self.read16(size_at)?);
        if prefs != 0 {
            self.write(prefs, &bytes[..room.min(bytes.len())])?;
        }
        self.write16(size_at, bytes.len() as u16)?;
        self.cpu.registers.d[0] = u32::from(version);
        Ok(())
    }

    /// `void PrefSetAppPreferences(UInt32 creator, UInt16 id, Int16
    /// version, const void *prefs, UInt16 prefsSize, Boolean saved)`.
    pub(super) fn pref_set_app_preferences(&mut self) -> Answer {
        self.preferences_opened()?;
        let (creator, id, version) = (self.arg32(0)?, self.arg16(4)?, self.arg16(6)?);
        let (prefs, size) = (self.arg32(8)?, self.arg16(12)?);
        let saved = self.byte(self.cpu.registers.sp() + 14)? != 0;
        // None given, or no bytes: any kept taken away [read out: Palm III
        // ROM 3.0 +$1DCC6; measured: case:syscalls#PrefGetAppPreferences].
        if prefs == 0 || size == 0 {
            self.prefs.set.remove(&(creator, id, saved));
            return self.remove_app_preference(saved, creator, id);
        }
        let bytes = (0..u32::from(size))
            .map(|index| self.byte(prefs + index))
            .collect::<Result<Vec<_>, _>>()?;
        // Kept in the preferences' database, the version first [measured:
        // case:appprefsdb]; where the reset made none, here.
        let mut kept = version.to_be_bytes().to_vec();
        kept.extend_from_slice(&bytes);
        // 230,700 clocks set again, and the first time 306,400 and 391 for
        // each of the program's resources, looked through (100 in 140 ticks
        // and 20 in 37, case:trapcost50; 15 programs' first traced some
        // 8,000 dearer).
        let again = self.preference_kept(saved, creator, id)?;
        let first = match self.first_kept_clocks(saved, kept.len() as u32) {
            Some(clocks) => 229_000.0 + clocks + 2.0 * self.heap_walk().max(0.0),
            None => 306_400.0 + 391.0 * self.own_held(),
        };
        self.cpu.cycles += (if again { 230_700.0 } else { first } + 4_940.0 * self.made_databases()) as u64;
        self.preference_sought(again);
        if !self.set_app_preference(saved, creator, id, &kept)? {
            self.prefs.set.insert((creator, id, saved), (version, bytes));
        }
        Ok(())
    }

    /// What a preference kept the first time takes past one set again, in
    /// an installed program: looked for through the program's resources,
    /// its chunk found in the device's storage heap, and its list an entry
    /// longer, where it is or moved (22 of 20 programs, traced, most
    /// within 2,000).
    fn first_kept_clocks(&self, saved: bool, bytes: u32) -> Option<f64> {
        let search = self.storage_search(bytes)?;
        let moved = self.preference_moves(saved, bytes).map_or(0.0, |(found, _)| 1_170.0 + 1.6 * found);
        Some(67_000.0 + 377.0 * self.own_held() - 1_010.0 * self.made_databases() + search + moved)
    }

    /// The last error a program's preference leaves, looked for by
    /// `DmGetResource`: none of it, that none was found, though it be made
    /// then [read out: +$1DD06, +$1DB28; measured: case:prefzoo].
    fn preference_sought(&mut self, found: bool) {
        self.set_last_error(if found { 0 } else { super::datamgr::ERR_RESOURCE_NOT_FOUND });
    }

    /// Whether a program's preference is kept already.
    fn preference_kept(&mut self, saved: bool, creator: u32, id: u16) -> Result<bool, super::Stop> {
        Ok(self.prefs.set.contains_key(&(creator, id, saved))
            || self.app_preference(saved, creator, id)?.is_some())
    }

    /// `Int16 SysRandom(Int32 newSeed)`: the seed, `newSeed` where it is
    /// not 0, times 0x015A4E35 plus 1, kept; its bits 16 to 30 the number
    /// [measured: case:sysrandom, seeds of 1, 12345, -1 and 0x7FFFFFFF].
    pub(super) fn sys_random(&mut self) -> Answer {
        let seed = self.arg32(0)?;
        self.cpu.registers.d[0] = self.random_drawn(seed);
        Ok(())
    }

    /// The next of `SysRandom`'s numbers, from `seed`, or from the last
    /// where it is nought.
    pub(super) fn random_drawn(&mut self, seed: u32) -> u32 {
        let seed = if seed == 0 { self.prefs.random.unwrap_or(RANDOM_AT_RESET) } else { seed };
        let next = seed.wrapping_mul(0x015A_4E35).wrapping_add(1);
        self.prefs.random = Some(next);
        (next >> 16) & 0x7FFF
    }

    /// The ticks two presses of a button are a double tap within.
    pub(super) fn double_tap_delay(&self) -> u32 {
        u32::from(self.prefs.key_rates.unwrap_or(KEY_RATES).0[2])
    }

    /// `Err KeyRates(Boolean set, UInt16 *initDelayP, UInt16 *periodP,
    /// UInt16 *doubleTapDelayP, Boolean *queueAheadP)`: set, the four kept;
    /// else written; 0 either way [measured: case:keyrates]. How they
    /// change a key held is not measured, nor a null pointer.
    pub(super) fn key_rates(&mut self) -> Answer {
        let set = self.byte(self.cpu.registers.sp())? != 0;
        let pointers = [self.arg32(2)?, self.arg32(6)?, self.arg32(10)?, self.arg32(14)?];
        // The queue-ahead flag's nil is passed over, read or set, the
        // rates kept to [measured: case:keyrates#set 50 7 30, no queue
        // ahead given, as PAC asks]; another's nil is not measured.
        if pointers[..3].contains(&0) {
            return fault("KeyRates with a rate's pointer nil: not measured");
        }
        let (rates, ahead) = self.prefs.key_rates.unwrap_or(KEY_RATES);
        if set {
            let rates = [self.read16(pointers[0])?, self.read16(pointers[1])?, self.read16(pointers[2])?];
            let ahead = match pointers[3] {
                0 => ahead,
                at => self.byte(at)? != 0,
            };
            self.prefs.key_rates = Some((rates, ahead));
        } else {
            for (pointer, rate) in pointers.iter().zip(rates) {
                self.write16(*pointer, rate)?;
            }
            if pointers[3] != 0 {
                self.write(pointers[3], &[u8::from(ahead)])?;
            }
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Boolean PrefGetAppPreferencesV10(UInt32 type, Int16 version, void
    /// *prefs, UInt16 prefsSize)`: the saved preference of ID 0, where its
    /// version and its size are both just those asked for: true, and its
    /// bytes; else false, nothing written [read out: Palm III ROM 3.0
    /// +$1DB0E to +$1DB8E; measured: case:corpus/tialarm, kept and found;
    /// case:prefv10, of another version or size, none].
    pub(super) fn pref_get_app_preferences_v10(&mut self) -> Answer {
        self.preferences_opened()?;
        let (creator, version) = (self.arg32(0)?, self.arg16(4)?);
        let (prefs, size) = (self.arg32(6)?, self.arg16(10)?);
        let kept = self.kept_app_preference(true, creator, 0)?;
        self.cpu.cycles += 391 * self.preferences_passed(true, creator, 0);
        if kept.is_none() {
            // The program's own looked through after, and the ROM's: from a
            // probe of 4 resources 245,800 in all, 2,000 in 2,994 ticks
            // (case:prefv10), and 390 for each more.
            self.cpu.cycles += 39_240 + 390 * self.resources.len() as u64;
        }
        self.preference_sought(kept.is_some());
        let found = kept.filter(|kept| kept.len() == usize::from(size) + 2 && kept[..2] == version.to_be_bytes());
        if let Some(kept) = &found {
            self.write(prefs, &kept[2..])?;
        }
        self.cpu.registers.d[0] = u32::from(found.is_some());
        Ok(())
    }

    /// `void PrefSetAppPreferencesV10(UInt32 creator, Int16 version, void
    /// *prefs, UInt16 prefsSize)`: as `PrefSetAppPreferences` of ID 0,
    /// saved: the version and the bytes, resource `creator` 0 of the
    /// saved preferences, set again in place [measured: case:prefv10].
    pub(super) fn pref_set_app_preferences_v10(&mut self) -> Answer {
        self.preferences_opened()?;
        let (creator, version) = (self.arg32(0)?, self.arg16(4)?);
        let (prefs, size) = (self.arg32(6)?, self.arg16(10)?);
        let bytes = (0..u32::from(size))
            .map(|index| self.byte(prefs + index))
            .collect::<Result<Vec<_>, _>>()?;
        let mut kept = version.to_be_bytes().to_vec();
        kept.extend_from_slice(&bytes);
        // The first time, 84,600 clocks more than `cost.rs` has of one set
        // again, and 720 for each of the program's resources (nine programs
        // of 10 to 81, traced, within 10,000).
        let again = self.preference_kept(true, creator, 0)?;
        if !again {
            let of_probes = 84_600.0 + 720.0 * self.own_held();
            self.cpu.cycles += self.first_kept_clocks(true, kept.len() as u32).unwrap_or(of_probes) as u64;
        }
        // Each kept before it is passed, 1,410 in all (21 of them, 100 in
        // 158 ticks for 140, case:trapcost50).
        self.cpu.cycles += 1_410 * self.preferences_passed(true, creator, 0);
        self.preference_sought(again);
        if !self.set_app_preference(true, creator, 0, &kept)? {
            self.prefs.set.insert((creator, 0, true), (version, bytes));
        }
        Ok(())
    }

    /// `Err ExgRegisterData(UInt32 creatorID, UInt16 id, const Char
    /// *dataTypesP)`: answered 0, kept nowhere yet [measured:
    /// case:memodb#preferences].
    pub(super) fn exg_register_data(&mut self) -> Answer {
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err ExgPut(ExgSocketPtr socketP)`, on a Palm III with no infrared
    /// hardware: the socket's library 2, the alert that says so, Talt
    /// 11740, and when it is let go of, exgErrNotSupported's 0x1502
    /// [measured: case:exgput, its trace: `SysUIBusy`, `FrmAlert`].
    /// `ExgConnect` and `ExgAccept` the same [measured: case:exgcalls].
    pub(super) fn exg_put(&mut self) -> Answer {
        self.exg_socket()?;
        self.alert(NO_INFRARED, [0; 3])?;
        self.answer_number(EXG_NOT_SUPPORTED)
    }

    /// A socket of no library given the infrared one; one of another, not
    /// measured.
    fn exg_socket(&mut self) -> Answer {
        let socket = self.arg32(0)?;
        match self.read16(socket)? {
            0 => self.write16(socket, IR_LIBRARY),
            IR_LIBRARY => Ok(()),
            library => fault(format!("a socket of library {library}: not measured")),
        }
    }

    /// `Err ExgGet(ExgSocketPtr socketP)`, with no infrared hardware and
    /// nothing put: no error [measured: case:exgcalls].
    pub(super) fn exg_get(&mut self) -> Answer {
        self.exg_socket()?;
        self.answer_number(0)
    }

    /// `UInt32 ExgSend(ExgSocketPtr socketP, const void *bufP, const
    /// UInt32 bufLen, Err *err)` and `ExgReceive`, of a socket never
    /// connected: nothing moved, and exgMemError's 0x1501 [measured:
    /// case:exgcalls].
    pub(super) fn exg_moved(&mut self) -> Answer {
        self.exg_socket()?;
        self.write16(self.arg32(12)?, EXG_MEMORY)?;
        self.answer_number(0)
    }

    /// `Err ExgDisconnect(ExgSocketPtr socketP, Err error)` of a socket
    /// never connected, as after a failed `ExgPut`: Talt 11730, which asks
    /// whether to turn beam receiving on; and its error answered
    /// [measured: case:exgput, case:exgcalls]. Yes, the alert that there is
    /// no infrared hardware first, and nothing turned on [measured:
    /// case:exgyes]. With no error, a fatal one [measured: case:exgcalls].
    pub(super) fn exg_disconnect(&mut self) -> Answer {
        self.exg_socket()?;
        let error = self.arg16(4)?;
        if error == 0 {
            return fatal("OBEXMain.c", 82, "No OBEX Globals");
        }
        self.alert(RECEIVE_OFF, [0; 3])?;
        if self.cpu.registers.d[0] & 0xFFFF != 1 {
            self.alert(NO_INFRARED, [0; 3])?;
        }
        self.answer_number(i32::from(error))
    }
}

/// The infrared library's reference number, which `ExgPut` writes in a
/// socket [measured: case:exgput#after].
const IR_LIBRARY: u16 = 2;
/// `exgMemError`.
const EXG_MEMORY: u16 = 0x1501;
/// `exgErrNotSupported`.
const EXG_NOT_SUPPORTED: i32 = 0x1502;
/// The alerts of beaming with no infrared hardware, and of receiving off.
pub(super) const NO_INFRARED: u16 = 11740;
const RECEIVE_OFF: u16 = 11730;

/// Each number format's thousands separator and decimal point
/// [measured: case:preference].
const SEPARATORS: [[u8; 2]; 5] = [*b",.", *b".,", *b" ,", *b"'.", *b"',"];

fn separators_of(format: u8) -> [u8; 2] {
    SEPARATORS.get(usize::from(format)).copied().unwrap_or(SEPARATORS[0])
}

impl Engine {
    /// `Boolean PwdExists(void)`: whether a password is set; after a
    /// reset, none [measured: case:security#launch, the Security
    /// program's -Unassigned-].
    pub(super) fn pwd_exists(&mut self) -> Answer {
        self.preferences_opened()?;
        self.cpu.registers.d[0] = u32::from(self.prefs.password.is_some());
        Ok(())
    }

    /// `void PwdRemove(void)`: none set after [measured: case:v10calls].
    pub(super) fn pwd_remove(&mut self) -> Answer {
        self.prefs.password = None;
        Ok(())
    }

    /// `void PwdSet(Char *oldPassword, Char *newPassword)`: with none
    /// set, the new one set [measured: case:security#assigned]; over one,
    /// with the old given rightly, the new one set, or none where it is
    /// empty or NULL; with the old wrong, nothing changed [measured:
    /// case:pwdset]. Over one with the old NULL, and none set with an old
    /// given or none new, nothing changed [measured: case:pwdset2].
    pub(super) fn pwd_set(&mut self) -> Answer {
        let (old, new) = (self.arg32(0)?, self.arg32(4)?);
        let given = if old == 0 { None } else { Some(self.string(old)?) };
        let new = if new == 0 { Vec::new() } else { self.string(new)? };
        match (&self.prefs.password, given) {
            (Some(_), None) => Ok(()),
            (Some(password), Some(given)) => {
                if *password == given {
                    self.prefs.password = (!new.is_empty()).then_some(new);
                }
                Ok(())
            }
            (None, given) => {
                if given.is_some_and(|given| !given.is_empty()) || new.is_empty() {
                    return Ok(());
                }
                self.prefs.password = Some(new);
                Ok(())
            }
        }
    }

    /// `Boolean PwdVerify(Char *string)`: whether it is the password,
    /// letter for letter, capitals not matching small ones; none set,
    /// false, even of the empty string [measured: case:pwdset;
    /// case:security#assigned].
    pub(super) fn pwd_verify(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let given = if at == 0 { Vec::new() } else { self.string(at)? };
        self.cpu.registers.d[0] = u32::from(self.prefs.password.as_ref() == Some(&given));
        Ok(())
    }

    /// `void PrefSetPreference(SystemPreferencesChoice choice, UInt32
    /// value)`: as much of it as the choice's place holds, written there,
    /// no change counted; a choice there is none of, or that nothing sets,
    /// nothing [measured: case:prefset, case:prefsysdb2, case:prefall].
    pub(super) fn pref_set_preference(&mut self) -> Answer {
        self.preferences_opened()?;
        let choice = self.byte(self.cpu.registers.sp())?;
        let value = self.arg32(2)?;
        let Some(&place) = CHOICES.get(usize::from(choice)) else {
            return Ok(());
        };
        let (byte, word) = ([value as u8], (value as u16).to_be_bytes());
        match place {
            // The version: the system makes the block anew by it.
            Place::Word(0) => {
                self.write_saved_system(0, &word)?;
                self.preferences_renewed()
            }
            Place::Byte(at) => self.write_saved_system(at, &byte),
            Place::Word(at) => self.write_saved_system(at, &word),
            Place::Long(at) => self.write_saved_system(at, &value.to_be_bytes()),
            Place::Level(at) => self.write_saved_system(at, if byte[0] == 0 { &[0, 64] } else { &[0, 0] }),
            Place::Volume(at, level) => {
                self.write_saved_system(at, &word)?;
                self.write_saved_system(level, &[u8::from(value == 0)])
            }
            Place::Bit(at) => {
                let low = self.preference_block()[at + 1];
                self.write_saved_system(at + 1, &[low & !2 | if value == 0 { 0 } else { 2 }])
            }
            Place::ByteKept(_) | Place::WordKept(_) => Ok(()),
        }
    }

    /// `void SndSetDefaultVolume(UInt16 *alarmAmpP, UInt16 *sysAmpP,
    /// UInt16 *defAmpP)`: each given kept, each nil left [measured:
    /// case:prefset]. PalmLoom makes no sound.
    pub(super) fn snd_set_default_volume(&mut self) -> Answer {
        let mut volumes = self.prefs.volumes.unwrap_or(VOLUMES);
        for (index, volume) in volumes.iter_mut().enumerate() {
            let at = self.arg32(index as u32 * 4)?;
            if at != 0 {
                *volume = self.read16(at)?;
            }
        }
        self.prefs.volumes = Some(volumes);
        Ok(())
    }

    /// `void SndGetDefaultVolume(UInt16 *alarmAmpP, UInt16 *sysAmpP,
    /// UInt16 *masterAmpP)`: as set, or as the reset leaves them
    /// [measured: case:prefset].
    pub(super) fn snd_get_default_volume(&mut self) -> Answer {
        let volumes = self.prefs.volumes.unwrap_or(VOLUMES);
        for (index, volume) in volumes.into_iter().enumerate() {
            let at = self.arg32(index as u32 * 4)?;
            self.out16(at, volume)?;
        }
        Ok(())
    }

    /// The alarm's volume, as set or as the reset leaves it.
    pub(super) fn alarm_volume(&self) -> u16 {
        self.prefs.volumes.unwrap_or(VOLUMES)[0]
    }

    /// `UInt16 SysSetAutoOffTime(UInt16 seconds)`: the seconds kept, and
    /// those before answered [measured: case:prefset].
    pub(super) fn sys_set_auto_off_time(&mut self) -> Answer {
        let seconds = self.arg16(0)?;
        let before = self.prefs.auto_off.replace(seconds).unwrap_or(AUTO_OFF_SECONDS);
        self.cpu.registers.d[0] = u32::from(before);
        Ok(())
    }

    /// The seconds with nothing done the device turns itself off after;
    /// nought, never.
    pub(super) fn auto_off_seconds(&self) -> u16 {
        self.prefs.auto_off.unwrap_or(AUTO_OFF_SECONDS)
    }

    /// A choice of the system's preferences, nought for one there is none
    /// of [measured: case:preference, case:prefall].
    pub(super) fn choice(&self, choice: u8) -> u32 {
        let block = self.preference_block();
        let word = |at: usize| u32::from(u16::from_be_bytes([block[at], block[at + 1]]));
        match CHOICES.get(usize::from(choice)) {
            Some(&(Place::Byte(at) | Place::ByteKept(at))) => u32::from(block[at]),
            Some(&(Place::Word(at) | Place::WordKept(at) | Place::Volume(at, _))) => word(at),
            Some(&Place::Long(at)) => word(at) << 16 | word(at + 2),
            Some(&Place::Level(at)) => u32::from(word(at) == 0),
            Some(&Place::Bit(at)) => word(at) & 2,
            None => 0,
        }
    }

    /// `UInt32 PrefGetPreference(SystemPreferencesChoice choice)`.
    pub(super) fn pref_get_preference(&mut self) -> Answer {
        self.preferences_opened()?;
        // An enumeration of a byte, pushed as a word's first.
        let choice = self.byte(self.cpu.registers.sp())?;
        self.cpu.registers.d[0] = self.choice(choice);
        Ok(())
    }

    /// `void LocGetNumberSeparators(NumberFormatType numberFormat, Char
    /// *thousandSeparator, Char *decimalSeparator)`: a character each, the
    /// first format's for one there is none of [measured: case:prefall].
    pub(super) fn loc_get_number_separators(&mut self) -> Answer {
        let format = self.byte(self.cpu.registers.sp())?;
        let [thousands, decimal] = separators_of(format);
        let (to_thousands, to_decimal) = (self.arg32(2)?, self.arg32(6)?);
        self.write(to_thousands, &[thousands])?;
        self.write(to_decimal, &[decimal])
    }
}
