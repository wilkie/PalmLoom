//! Preferences, the system's and a program's, and the exchange manager's
//! registry, as far as Memo Pad asks of them [measured: case:memodb].

// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use std::collections::BTreeMap;

use super::{Answer, Engine, fatal, fault};

/// What `PrefGetPreferences` writes after a reset: version 4, the United
/// States, and the formats and settings of a new device; eighteen bytes,
/// the rest of a later structure left [measured: case:memodb#preferences].
const SYSTEM: [u8; 18] = [
    0x00, 0x04, 0x17, 0x00, 0x07, 0x00, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00,
];

/// The time format, 1 for "8:00 am", of the system's preferences.
pub(super) const TIME_FORMAT: u8 = SYSTEM[6];

/// `noPreferenceFound`.
const NONE_FOUND: u32 = 0xFFFF_FFFF;

/// A program's preferences set: by creator, id and whether saved, the
/// version and bytes.
#[derive(Debug, Default)]
pub(super) struct Prefs {
    set: BTreeMap<(u32, u16, bool), (u16, Vec<u8>)>,
    /// The password, where one is set.
    password: Option<Vec<u8>>,
    /// The system's preferences, where a program has set them.
    system: Option<[u8; 18]>,
    /// The choices `PrefSetPreference` has changed.
    choices: BTreeMap<u8, u32>,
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
const RANDOM_AT_RESET: u32 = 0x6E64_08E2;

/// `KeyRates`' rates as the reset leaves them: 50, 12 and 200 ticks, keys
/// not queued ahead [measured: case:keyrates].
const KEY_RATES: ([u16; 3], bool) = ([50, 12, 200], false);

/// The default volumes after the reset, alarm, system and master
/// [measured: case:prefset].
const VOLUMES: [u16; 3] = [64; 3];

/// The volumes' choices, the system's, the game's and the alarm's, which
/// are not of the eighteen bytes: changed, read back so, and each one's
/// level -- choices 8, 9 and 10, bytes 9, 10 and 11 -- off, 1, for a
/// volume of nought, else on, nought [measured: case:prefset].
const VOLUME_CHOICES: [u8; 3] = [30, 31, 32];

/// The hard buttons' applications' creators, choices 20 to 26 -- the
/// four buttons, the calculator's, the cradle's and the launcher's --
/// which are not of the eighteen bytes: changed, read back so [measured:
/// case:prefset].
const CREATOR_CHOICES: std::ops::RangeInclusive<u8> = 20..=26;

/// The seconds before the device turns itself off, after the reset: the
/// two minutes Auto-off shows [measured: case:prefset].
const AUTO_OFF_SECONDS: u16 = 120;

/// The choices `PrefSetPreference` is measured changing, each with its
/// byte of the system's preferences: `prefAutoOffDuration`, byte 8;
/// `prefWeekStartDay`, byte 5; the date, long date, time and number
/// formats, bytes 3, 4, 6 and 7 [measured: case:prefset]; private records
/// hidden and the device locked, bytes 12 and 13 [read out: Palm III ROM
/// 3.0 +$1D9E8; measured: case:corpus/lockmehidden].
const CHANGED: [(u8, usize); 8] = [(7, 8), (4, 5), (2, 3), (3, 4), (5, 6), (6, 7), (11, 12), (12, 13)];

/// The country's choice, `prefCountry`, byte 2.
const COUNTRY: u8 = 1;

impl Engine {
    /// Whether a program has set any preference that the preferences'
    /// databases do not follow. The system's eighteen bytes, the hard
    /// buttons' applications and the volumes' choices they do
    /// (`set_system`, `pref_set_preference`); the default volumes and the
    /// time before turning off are not in them [measured:
    /// case:prefsysdb2, `SndSetDefaultVolume` and `SysSetAutoOffTime`
    /// changing nothing there]. The password, a resource of Unsaved
    /// Preferences' made of it, not measured, they do not.
    pub(super) fn preferences_set(&self) -> bool {
        let followed = |choice: &u8| {
            CHANGED.iter().any(|(changed, _)| changed == choice)
                || CREATOR_CHOICES.contains(choice)
                || VOLUME_CHOICES.contains(choice)
                || (8..=10).contains(choice)
                || *choice == COUNTRY
        };
        self.prefs.password.is_some() || !self.prefs.choices.keys().all(followed)
    }

    /// `void PrefGetPreferences(SystemPreferencesPtr p)`: 213,100 clocks,
    /// and 4,660 for each database the program has made (case:trapcost21,
    /// twenty made; 11 programs that made none, traced).
    pub(super) fn pref_get_preferences(&mut self) -> Answer {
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
        let format = self.system_preferences()[7];
        let Some(&[_, point]) = SEPARATORS.get(usize::from(format)) else {
            return fault(format!("number format {format}: not measured"));
        };
        Ok(point)
    }

    /// The system's preferences' eighteen bytes, as set or as the reset
    /// leaves them.
    pub(super) fn system_preferences(&self) -> [u8; 18] {
        self.prefs.system.unwrap_or(SYSTEM)
    }

    /// `void PrefSetPreferences(SystemPreferencesPtr p)`: the eighteen
    /// bytes `PrefGetPreferences` gives, kept for it to give again
    /// [measured: case:security, the Security program's private records
    /// shown and hidden]. The country, the formats and Auto-off changed,
    /// `PrefGetPreference` answers them so; the sound levels, it does not,
    /// nor is `SysSetAutoOffTime`'s time changed [measured:
    /// case:prefsetall]. The version changed is not measured.
    pub(super) fn pref_set_preferences(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let mut system = [0; 18];
        for (index, byte) in system.iter_mut().enumerate() {
            *byte = self.byte(at + index as u32)?;
        }
        if system[..2] != self.system_preferences()[..2] {
            return fault("PrefSetPreferences changing the version: not measured");
        }
        for (choice, at) in [(COUNTRY, 2)].into_iter().chain(CHANGED) {
            let value = u32::from(system[at]);
            if self.choice(choice) != Some(value) {
                self.prefs.choices.insert(choice, value);
            }
        }
        self.set_system(system)
    }

    /// The system's preferences kept, and written over the first eighteen
    /// bytes of Saved Preferences' `psys` 0, in place, no change counted
    /// [measured: case:prefsysdb, the time format, the week's start and
    /// private records hidden].
    fn set_system(&mut self, system: [u8; 18]) -> Answer {
        self.prefs.system = Some(system);
        self.write_saved_system(0, &system)
    }

    /// `Int16 PrefGetAppPreferences(UInt32 creator, UInt16 id, void
    /// *prefs, UInt16 *prefsSize, Boolean saved)`: none set,
    /// `noPreferenceFound`, nothing written [measured:
    /// case:memodb#preferences]; set, as many bytes as there is room for
    /// and their size, and the version (not measured).
    pub(super) fn pref_get_app_preferences(&mut self) -> Answer {
        let (creator, id, prefs, size_at) = (
            self.arg32(0)?,
            self.arg16(4)?,
            self.arg32(6)?,
            self.arg32(10)?,
        );
        let saved = self.byte(self.cpu.registers.sp() + 14)? != 0;
        let kept = match self.app_preference(saved, creator, id)? {
            Some(kept) => Some(kept),
            None => self.prefs.set.get(&(creator, id, saved)).map(|(version, bytes)| {
                let mut kept = version.to_be_bytes().to_vec();
                kept.extend_from_slice(bytes);
                kept
            }),
        };
        let Some(kept) = kept.filter(|kept| kept.len() >= 2) else {
            // 245,050 clocks, saved or not, 391 for each of the program's
            // resources, looked through first, and 4,680 for each database
            // it has made (case:trapcost21, twenty made; 9 of 10 programs
            // traced within 4,000); found, not measured, and nothing
            // charged.
            self.cpu.cycles += 245_050 + 391 * self.resources.len() as u64 + 4_680 * self.made_databases() as u64;
            self.cpu.registers.d[0] = NONE_FOUND;
            return Ok(());
        };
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
        // 232,100 clocks set again, and 110,000 more the first time (Lode
        // Runner's two and Weight Log's, traced).
        let again = self.preference_kept(saved, creator, id)?;
        self.cpu.cycles += if again { 232_100 } else { 342_100 };
        if !self.set_app_preference(saved, creator, id, &kept)? {
            self.prefs.set.insert((creator, id, saved), (version, bytes));
        }
        Ok(())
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
    /// *prefs, UInt16 prefsSize)`: on Palm OS 3.0, false, nothing written,
    /// whatever is set: none, set by `PrefSetAppPreferencesV10` at its
    /// version or another, or by `PrefSetAppPreferences` saved or not
    /// [measured: case:prefv10].
    pub(super) fn pref_get_app_preferences_v10(&mut self) -> Answer {
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `void PrefSetAppPreferencesV10(UInt32 creator, Int16 version, void
    /// *prefs, UInt16 prefsSize)`: as `PrefSetAppPreferences` of ID 0,
    /// saved: the version and the bytes, resource `creator` 0 of the
    /// saved preferences, set again in place [measured: case:prefv10].
    pub(super) fn pref_set_app_preferences_v10(&mut self) -> Answer {
        let (creator, version) = (self.arg32(0)?, self.arg16(4)?);
        let (prefs, size) = (self.arg32(6)?, self.arg16(10)?);
        let bytes = (0..u32::from(size))
            .map(|index| self.byte(prefs + index))
            .collect::<Result<Vec<_>, _>>()?;
        let mut kept = version.to_be_bytes().to_vec();
        kept.extend_from_slice(&bytes);
        // The first time, 89,000 clocks more than `cost.rs` has of one set
        // again (Tank!'s and Salvo's, traced).
        if !self.preference_kept(true, creator, 0)? {
            self.cpu.cycles += 89_000;
        }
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
    /// whether to turn beam receiving on; No, and its error answered
    /// [measured: case:exgput, case:exgcalls]. Yes, not measured. With no
    /// error, a fatal one [measured: case:exgcalls].
    pub(super) fn exg_disconnect(&mut self) -> Answer {
        self.exg_socket()?;
        let error = self.arg16(4)?;
        if error == 0 {
            return fatal("OBEXMain.c", 82, "No OBEX Globals");
        }
        self.alert(RECEIVE_OFF, [0; 3])?;
        if self.cpu.registers.d[0] & 0xFFFF != 1 {
            return fault("ExgDisconnect's alert answered Yes: not measured");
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
const NO_INFRARED: u16 = 11740;
const RECEIVE_OFF: u16 = 11730;

/// What `PrefGetPreference` answers of each choice after a reset, 0 to 36:
/// the version, the country, the formats, the hard buttons' creators, the
/// sound volumes... [measured: case:preference]. The debug ROM stops at
/// 37; past 36, not measured.
const CHOICES: [u32; 37] = [
    4,
    23,
    0,
    7,
    0,
    1,
    0,
    2,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    1140,
    1,
    271,
    0x6461_7465,
    0x6164_6472,
    0x746F_646F,
    0x6D65_6D6F,
    0x6361_6C63,
    0x7379_6E63,
    0x6C6E_6368,
    0,
    0x7379_6E63,
    1,
    64,
    64,
    64,
    1,
    0,
    10000,
    0x7533_3238,
];

/// Each number format's thousands separator and decimal point
/// [measured: case:preference].
const SEPARATORS: [[u8; 2]; 5] = [*b",.", *b".,", *b" ,", *b"'.", *b"',"];

impl Engine {
    /// `Boolean PwdExists(void)`: whether a password is set; after a
    /// reset, none [measured: case:security#launch, the Security
    /// program's -Unassigned-].
    pub(super) fn pwd_exists(&mut self) -> Answer {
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
    /// value)`: set to what it is, nothing changed [measured:
    /// case:prefgeneral#launch, the General panel setting the auto-off
    /// it shows; case:prefformats#launch, the Formats panel its time
    /// format]. Auto-off, the week's first day or a format changed is
    /// read back so, and is its byte of the system's preferences
    /// [measured: case:prefset]; a volume or a hard button's application,
    /// read back so. Any other changed is not measured.
    pub(super) fn pref_set_preference(&mut self) -> Answer {
        let choice = self.byte(self.cpu.registers.sp())?;
        let value = self.arg32(2)?;
        if self.choice(choice) == Some(value) {
            return Ok(());
        }
        // A hard button's application, written over its four bytes of
        // Saved Preferences' `psys` 0, from 28 [measured: case:prefsysdb2,
        // the first's; the others', the slots after it, where the reset's
        // creators lie in its bytes].
        if CREATOR_CHOICES.contains(&choice) {
            self.prefs.choices.insert(choice, value);
            let at = 28 + 4 * u32::from(choice - CREATOR_CHOICES.start());
            return self.write_saved_system(at, &value.to_be_bytes());
        }
        // A volume, written over its two bytes, from 62 [measured:
        // case:prefsysdb2, the system's; the game's and the alarm's, the
        // slots after it, where the reset's lie], and its level.
        if let Some(index) = VOLUME_CHOICES.iter().position(|&volume| volume == choice) {
            let Ok(amplitude) = u16::try_from(value) else {
                return fault(format!("PrefSetPreference({choice}, {value}): not measured"));
            };
            self.prefs.choices.insert(choice, value);
            let level = u8::from(value == 0);
            self.prefs.choices.insert(8 + index as u8, u32::from(level));
            self.write_saved_system(62 + 2 * index as u32, &amplitude.to_be_bytes())?;
            let mut system = self.system_preferences();
            system[9 + index] = level;
            return self.set_system(system);
        }
        // A level of an older System's: its volume, 64 where the level is
        // nought and else none, the level's own byte left [read out: Palm
        // III ROM 3.0 +$1D9A6; measured: case:corpus/plumbquiet].
        if let 8..=10 = choice {
            let index = choice - 8;
            let amplitude = if value as u8 == 0 { 64_u16 } else { 0 };
            self.prefs.choices.insert(VOLUME_CHOICES[usize::from(index)], u32::from(amplitude));
            self.prefs.choices.insert(choice, u32::from(amplitude == 0));
            return self.write_saved_system(62 + 2 * u32::from(index), &amplitude.to_be_bytes());
        }
        let Ok(byte) = u8::try_from(value) else {
            return fault(format!("PrefSetPreference({choice}, {value}): not measured"));
        };
        let Some(&(_, at)) = CHANGED.iter().find(|(changed, _)| *changed == choice) else {
            return fault(format!("PrefSetPreference({choice}, {value}): not measured"));
        };
        self.prefs.choices.insert(choice, value);
        let mut system = self.system_preferences();
        system[at] = byte;
        self.set_system(system)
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
    /// those before answered [measured: case:prefset]. PalmLoom does not
    /// turn itself off.
    pub(super) fn sys_set_auto_off_time(&mut self) -> Answer {
        let seconds = self.arg16(0)?;
        let before = self.prefs.auto_off.replace(seconds).unwrap_or(AUTO_OFF_SECONDS);
        self.cpu.registers.d[0] = u32::from(before);
        Ok(())
    }

    /// A choice's value: as `PrefSetPreference` changed it, or as the
    /// reset leaves it.
    pub(super) fn choice(&self, choice: u8) -> Option<u32> {
        self.prefs
            .choices
            .get(&choice)
            .or_else(|| CHOICES.get(usize::from(choice)))
            .copied()
    }

    /// `UInt32 PrefGetPreference(SystemPreferencesChoice choice)`.
    pub(super) fn pref_get_preference(&mut self) -> Answer {
        // An enumeration of a byte, pushed as a word's first.
        let choice = self.byte(self.cpu.registers.sp())?;
        let Some(value) = self.choice(choice) else {
            return fault(format!(
                "PrefGetPreference of choice {choice}: not measured"
            ));
        };
        self.cpu.registers.d[0] = value;
        Ok(())
    }

    /// `void LocGetNumberSeparators(NumberFormatType numberFormat, Char
    /// *thousandSeparator, Char *decimalSeparator)`: a character each.
    pub(super) fn loc_get_number_separators(&mut self) -> Answer {
        let format = self.byte(self.cpu.registers.sp())?;
        let Some(&[thousands, decimal]) = SEPARATORS.get(usize::from(format)) else {
            return fault(format!("number format {format}: not measured"));
        };
        let (to_thousands, to_decimal) = (self.arg32(2)?, self.arg32(6)?);
        self.write(to_thousands, &[thousands])?;
        self.write(to_decimal, &[decimal])
    }
}
