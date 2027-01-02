//! The Alarm Manager: an alarm set for a database, and its going off.

use std::collections::BTreeMap;

use super::{Answer, Engine, Stop, fatal, fault};

/// `sysAppLaunchCmdAlarmTriggered` and `sysAppLaunchCmdDisplayAlarm`.
const ALARM_TRIGGERED: u16 = 6;
const DISPLAY_ALARM: u16 = 7;
/// The flags of an alarm's launches: `sysAppLaunchFlagSubCall`
/// [measured: case:alarmoff].
pub(super) const SUB_CALL: u16 = 0x0010;
/// The key an alarm gone off queues, `vchrAlarm`, with `commandKeyMask`
/// [measured: case:alarmoff].
pub(super) const ALARM_KEY: u16 = 0x010D;
const COMMAND: u16 = 0x0008;

/// The alarms set, by database: each one's reference and when; and those
/// gone off and not yet shown.
#[derive(Debug, Default)]
pub(super) struct Alarms {
    /// By the database and its card.
    set: BTreeMap<(u32, u16), (u32, u32)>,
    shown: Vec<(u32, u32, u32)>,
    /// One told of to be gone off as the next event is waited for, before
    /// its second has come.
    rung: bool,
    /// The time set since they were last looked through.
    told: bool,
    /// How many times over they are kept from going off.
    held: u8,
}

impl Alarms {
    pub(super) fn any_set(&self) -> bool {
        !self.set.is_empty()
    }
}

impl Engine {
    /// `Err AlmSetAlarm(UInt16 cardNo, LocalID dbID, UInt32 ref, UInt32
    /// alarmSeconds, Boolean quiet)`: the database's one alarm set, the
    /// one before replaced, or taken away with nought; no error [measured:
    /// case:alarm]. One not ahead of now goes off as any does [measured:
    /// case:alarmpast].
    pub(in super::super) fn alm_set_alarm(&mut self) -> Answer {
        let (card, db) = (self.arg16(0)?, self.arg32(2)?);
        let (reference, seconds) = (self.arg32(6)?, self.arg32(10)?);
        // Another card's is one of its own, whether there is such a card
        // [measured: case:refused].
        if seconds == 0 {
            self.alarms.set.remove(&(db, card));
        } else {
            self.alarms.set.insert((db, card), (reference, seconds));
        }
        self.alarm_rung();
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// Whether `AlmSetAlarm` takes away an alarm the database has not.
    pub(in super::super) fn no_alarm_taken_away(&self) -> Result<bool, Stop> {
        Ok(self.arg32(10)? == 0 && !self.alarms.set.contains_key(&(self.arg32(2)?, self.arg16(0)?)))
    }

    /// `UInt32 AlmGetAlarm(UInt16 cardNo, LocalID dbID, UInt32 *refP)`:
    /// the database's alarm's seconds, its reference given; with none,
    /// nought, the reference left as it was [measured: case:alarm].
    pub(in super::super) fn alm_get_alarm(&mut self) -> Answer {
        let (card, db, at) = (self.arg16(0)?, self.arg32(2)?, self.arg32(6)?);
        let seconds = match self.alarms.set.get(&(db, card)).copied() {
            Some((reference, seconds)) => {
                self.write32(at, reference)?;
                seconds
            }
            None => 0,
        };
        self.cpu.registers.d[0] = seconds;
        Ok(())
    }

    /// The time set: they are looked through as the next event is asked for.
    pub(in super::super) fn alarms_told(&mut self) {
        self.alarms.told = true;
    }

    /// `TimSetAlarm`, called with the next alarm as one is set or has gone
    /// off: where it is not two seconds ahead it goes off now [read out:
    /// Palm III ROM 3.0 +$19710 to +$19722; measured: case:almother2].
    fn alarm_rung(&mut self) {
        let soon = self.seconds_now().saturating_add(1);
        self.alarms.rung |= self.alarms.set.values().any(|&(_, at)| at <= soon);
    }

    /// The alarms gone off as one's time has come, those due within two
    /// seconds with it, earliest first: each one taken away, its program
    /// launched with `sysAppLaunchCmdAlarmTriggered`, and, where any does
    /// not purge its own, the alarm key queued, once, for `SysHandleEvent`
    /// to show them [read out: Palm III ROM 3.0 +$17E10 to +$17F36;
    /// measured: case:alarmoff; of a program that does not run,
    /// case:almother1, case:almother2; two together, case:almtogether].
    /// Whether one went off.
    ///
    /// Looked through once as the time is set too, by the first event asked
    /// for with none there [read out: +$17E10; the twelve programs that set
    /// it, traced: each 0.2 of a tick].
    pub(in super::super) fn alarms_due(&mut self) -> Result<bool, Stop> {
        /// What looking through them takes where none goes off.
        const LOOKED: u64 = 33_360;
        if self.alarms.held != 0 {
            return Ok(false);
        }
        if std::mem::take(&mut self.alarms.told) {
            self.cpu.cycles += LOOKED;
        }
        let now = self.seconds_now();
        let set = &self.alarms.set;
        if !self.alarms.rung && set.values().all(|&(_, at)| at > now) {
            return Ok(false);
        }
        let mut due: Vec<_> = set.iter().filter(|(_, (_, at))| *at <= now.saturating_add(2)).map(|(&db, &(r, at))| (at, db, r)).collect();
        // One whose second is this tick's goes off as it turns.
        if !self.alarms.rung {
            self.cpu.cycles += self.to_second_turning();
        }
        self.alarms.rung = false;
        if due.is_empty() {
            return Ok(false);
        }
        let mut shows = false;
        due.sort_unstable();
        self.used_now();
        for (at, (db, card), reference) in due {
            self.alarms.set.remove(&(db, card));
            if card != 0 {
                return fault("an alarm of a card there is not going off: not measured");
            }
            let purge = self.alarm_launch(db, ALARM_TRIGGERED, reference, at)?;
            if !purge {
                self.alarms.shown.push((db, reference, at));
                shows = true;
            }
        }
        self.alarm_rung();
        if shows {
            self.enqueue_key([ALARM_KEY, 0, COMMAND]);
        }
        Ok(true)
    }

    /// `void AlmEnableNotification(Boolean enable)`: the alarms kept from
    /// going off, or let again, as many times over; those due by then going
    /// off [read out: Palm III ROM 3.0 +$17C2A; measured:
    /// case:corpus/hotsynclocal].
    pub(in super::super) fn alm_enable_notification(&mut self) -> Answer {
        let held = self.alarms.held;
        self.alarms.held = match (self.arg16(0)? >> 8 != 0, held) {
            (true, 0) => return fatal("AlarmMgr.c", 365, "disable underflow"),
            (true, _) => held - 1,
            (false, u8::MAX) => return fatal("AlarmMgr.c", 372, "disable overflow"),
            (false, _) => held + 1,
        };
        self.alarms_due().map(|_| ())
    }

    /// The next alarm's time to go off at, in seconds.
    pub(in super::super) fn next_alarm(&self) -> Option<u32> {
        self.alarms.set.values().map(|&(_, at)| at).min().filter(|_| self.alarms.held == 0)
    }

    /// The tick the next alarm goes off at, where one is set: none for one
    /// past the last tick there is, as the game al-v15 sets.
    pub(in super::super) fn next_alarm_tick(&self) -> Option<u32> {
        let at = self.next_alarm()?;
        let ahead = at.saturating_sub(self.seconds_now());
        if ahead == 0 || self.alarms.rung {
            return Some(self.events.ticks);
        }
        // As the clock's second turns, then a hundred ticks a second
        // [measured: case:dialogalarm, one set two seconds ahead late in
        // a second].
        let to_second = super::time::to_next_second(self.events.ticks);
        (ahead - 1).checked_mul(100)?.checked_add(self.events.ticks)?.checked_add(to_second)
    }

    /// Waiting for ever, an alarm due before the next tap gone off first
    /// [measured: case:datealarmoff#reminder]: whether one did.
    pub(in super::super) fn alarm_before_tap(&mut self) -> Result<bool, Stop> {
        match (self.next_alarm_tick(), self.next_coming()) {
            (Some(alarm), Some((_, tap))) if alarm < tap => {
                self.events.ticks = alarm;
                self.alarms_due()
            }
            _ => Ok(false),
        }
    }

    /// The alarm key handled: each alarm gone off launched with
    /// `sysAppLaunchCmdDisplayAlarm`, the sound's byte nought [measured:
    /// case:alarmoff].
    pub(in super::super) fn alarms_shown(&mut self) -> Answer {
        for (db, reference, at) in std::mem::take(&mut self.alarms.shown) {
            self.alarm_launch(db, DISPLAY_ALARM, reference, at)?;
        }
        Ok(())
    }

    /// The program of the database launched as a subcall with an alarm's
    /// block, the reference, the seconds and a byte nought: whether it
    /// left the byte set.
    fn alarm_launch(&mut self, db: u32, command: u16, reference: u32, at: u32) -> Result<bool, Stop> {
        // The running program's: the probe's own, or the ROM's it
        // launched [measured: case:datealarmoff, the Date Book's], a
        // subcall. A ROM program not running is run to its end without
        // globals of its own, as another program waits [measured:
        // case:datealarmmemo, the Date Book's Reminder over Memo Pad];
        // its flags, nought here, are not seen by any probe.
        let running = match self.running {
            Some(id) => id == db,
            None => db == super::launched::SELF,
        };
        if !running && db != super::launched::SELF && self.rom_database(db).is_none() && self.ram_program(db)?.is_none() {
            return fault("an alarm going off for a program that is neither installed nor the ROM's: not measured");
        }
        let sp = self.cpu.registers.sp();
        let block = (sp - 16) & !1;
        self.write32(block, reference)?;
        self.write32(block + 4, at)?;
        self.write16(block + 8, 0)?;
        self.cpu.registers.set_sp(block);
        // Found due and the program launched, as `SysAppLaunch` does, and
        // the event gone on with after it (fourteen traced, case:alarmheld
        // and case:alarmpen); a ROM program's own, not measured.
        let (before, after) = if command == ALARM_TRIGGERED { (26_700, 52_400) } else { (9_900, 17_050) };
        if running {
            self.cpu.cycles += before + self.launch_cost() as u64;
            self.spent();
        }
        let called = self.launch_now(db, command, block);
        self.cpu.cycles += if running { after } else { 0 };
        self.cpu.registers.set_sp(sp);
        called?;
        Ok(self.byte(block + 8)? != 0)
    }
}
