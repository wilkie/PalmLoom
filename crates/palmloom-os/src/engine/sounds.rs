//! The System's MIDI sounds: the database "System MIDI Sounds", which the
//! system makes in RAM when the device starts, and `SndCreateMidiList`,
//! which lists it, as the Date Book does for its alarm.
//!
//! Its records' names and tracks are the ROM's, and nothing of them is
//! committed (`oracle/README.md`, "Text"): each was measured by its length
//! and its CRC-32 [measured: case:midilist], and is found by them in a
//! person's ROM, as its fonts are by their headers. A name is a string of
//! its length followed by a terminator; a track begins `MThd`.

use std::sync::Arc;

use super::memory::DYNAMIC;
use super::{Answer, Engine, Stop, fatal, fault};
use crate::collation;

/// The database's name, its type `smfr` and creator `psys`, and its
/// attributes, backup [measured: case:midilist#database].
pub(super) const MIDI_DATABASE: &[u8] = b"System MIDI Sounds";
pub(super) const MIDI_KINDS: (u32, u32) = (u32::from_be_bytes(*b"smfr"), u32::from_be_bytes(*b"psys"));
const ATTRIBUTES: u16 = 0x0008;
/// Each record's attributes, dirty and busy, and its header: the
/// signature `PMrc`, the offset of its track, nought; its name and its
/// terminator follow, then its track [measured: case:midilist#database;
/// documented: `SoundMgr.h`].
const RECORD_ATTRIBUTES: u8 = 0x60;
const SIGNATURE: &[u8; 4] = b"PMrc";
const HEADER: usize = 6;
const TRACK: &[u8; 4] = b"MThd";
/// The records, in order: each name's length and CRC-32, and each
/// track's [measured: case:midilist#database, the same on the retail and
/// the debug ROM].
const SOUNDS: [((usize, u32), (usize, u32)); 7] = [
    ((5, 0xB55E_69D9), (68, 0x9925_8A29)),
    ((5, 0xD63C_69C5), (65, 0x07C6_55D9)),
    ((4, 0x0089_0130), (47, 0xED74_43E5)),
    ((8, 0x9E71_3EE8), (92, 0x09AE_9B78)),
    ((5, 0x858E_B8D9), (299, 0x5F1E_8F78)),
    ((6, 0x9438_AE80), (99, 0xBCB2_26D1)),
    ((7, 0x60AC_2FBA), (83, 0x1D07_0859)),
];
/// `SndMidiListItemType`: a name's room, its terminator counted, then the
/// record's unique ID, the database's ID and the card [documented:
/// `SoundMgr.h`].
const NAME: usize = 32;
const ITEM: usize = NAME + 10;

/// Where the sounds are: no ROM, a ROM not yet looked in, none found in
/// it, or the database made.
#[derive(Debug, Clone, Default)]
pub(super) enum Midi {
    #[default]
    None,
    Unread(Arc<[u8]>),
    Made(u32),
}

/// CRC-32, as the probes' pictures are hashed.
fn crc32(bytes: &[u8]) -> u32 {
    let mut crc = 0xFFFF_FFFF_u32;
    for byte in bytes {
        crc ^= u32::from(*byte);
        for _ in 0..8 {
            crc = (crc >> 1) ^ (0xEDB8_8320 & (crc & 1).wrapping_neg());
        }
    }
    !crc
}

/// Bytes of a length and CRC-32 in a ROM, where `starts` says one may
/// begin.
fn found(rom: &[u8], (length, crc): (usize, u32), starts: impl Fn(&[u8], usize) -> bool) -> Option<&[u8]> {
    (0..rom.len().saturating_sub(length))
        .filter(|&at| starts(rom, at))
        .map(|at| &rom[at..at + length])
        .find(|bytes| crc32(bytes) == crc)
}

/// The records' bytes, from a ROM: None where any is not in it.
fn records_in(rom: &[u8]) -> Option<Vec<(u8, Vec<u8>)>> {
    SOUNDS
        .iter()
        .map(|&(name, track)| {
            let name = found(rom, name, |rom, at| rom.get(at + name.0) == Some(&0))?;
            let track = found(rom, track, |rom, at| rom[at..].starts_with(TRACK))?;
            let mut bytes = SIGNATURE.to_vec();
            bytes.extend_from_slice(&[(HEADER + name.len() + 1) as u8, 0]);
            bytes.extend_from_slice(name);
            bytes.push(0);
            bytes.extend_from_slice(track);
            Some((RECORD_ATTRIBUTES, bytes))
        })
        .collect()
}

/// `sndErrBadParam`.
const ERR_BAD_PARAM: u32 = 0x0801;

const ERR_PARAM: i32 = 0x0801;
const ERR_INTERRUPTED: i32 = 0x0809;

/// An event of a tune's, and the tick of the tune it comes at.
struct SmfEvent {
    tick: u32,
    kind: SmfKind,
}

/// What of a tune's events its playing waits for: a note's beginning and
/// end, by channel and key, and the end of the track.
enum SmfKind {
    Begins(u8, u8),
    Ends(u8, u8),
    Last,
    Other,
}

impl Engine {
    /// The MIDI sounds' database, made the first time it is looked for:
    /// None without a ROM, or where it has not the sounds.
    pub(super) fn midi_sounds(&mut self) -> Result<Option<u32>, Stop> {
        let rom = match &self.midi {
            Midi::None => return Ok(None),
            Midi::Made(id) => return Ok(Some(*id)),
            Midi::Unread(rom) => Arc::clone(rom),
        };
        let Some(records) = records_in(&rom) else {
            self.midi = Midi::None;
            return Ok(None);
        };
        let id = self.system_database(MIDI_DATABASE, MIDI_KINDS, ATTRIBUTES, &records)?;
        self.midi = Midi::Made(id);
        Ok(Some(id))
    }

    /// `Err SndDoCmd(void *channelP, SndCommandPtr cmdP, Boolean
    /// noWait)`: a tone, `sndCmdFreqDurationAmp`, holds the program as
    /// long as it sounds, in ticks rounded up, waited for or not; one of
    /// no pitch, no length or of loudness below 2 does not sound and takes
    /// none. `sndCmdNoteOn` and `sndCmdFrqOn` are not waited for, and
    /// `sndCmdQuiet` takes none; another is an error [measured:
    /// case:cardinfo]. It is waited out as `SysTaskDelay` waits, to the
    /// tick's edge [read out: +$1AE5E; case:corpus/invaderstaps, traced]. Each answers nought [measured:
    /// case:snddocmd]. The tone itself is not heard: PalmLoom has no sound.
    pub(super) fn snd_do_cmd(&mut self) -> Answer {
        const FREQ_DURATION_AMP: u8 = 1;
        const NOTE_ON: u8 = 2;
        const FREQ_ON: u8 = 3;
        const QUIET: u8 = 4;
        let at = self.arg32(4)?;
        let command = self.byte(at)?;
        let (freq, ms, amp) = (self.read32(at + 2)? as i32, self.read16(at + 6)?, self.read16(at + 8)?);
        match command {
            FREQ_DURATION_AMP if freq > 0 && amp >= 2 => {
                self.sounded_for(u32::from(ms).div_ceil(10));
            }
            FREQ_DURATION_AMP | NOTE_ON | FREQ_ON | QUIET => {}
            _ => {
                self.cpu.registers.d[0] = ERR_BAD_PARAM;
                return Ok(());
            }
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `void SndPlaySystemSound(SndSysBeepType beepID)`: the alarm is three
    /// times a tone of 100 milliseconds and one of 400, at the alarm's
    /// volume, 15 ticks between, all waited out; the others are not waited
    /// for [read out: Palm III ROM 3.0 +$1ABB6; measured:
    /// case:systemsound]. None is heard.
    pub(super) fn snd_play_system_sound(&mut self) -> Answer {
        const ALARM: u8 = 5;
        const TIMES: u32 = 3;
        if (self.arg16(0)? >> 8) as u8 != ALARM {
            return Ok(());
        }
        let heard = self.alarm_volume() >= 2;
        for time in 0..TIMES {
            if time > 0 {
                self.wait_ticks(15)?;
            }
            if heard {
                self.sounded_for(10);
                self.sounded_for(40);
            }
        }
        Ok(())
    }

    /// `Err SndPlaySmf(void *chanP, SndSmfCmdEnum cmd, UInt8 *smfP,
    /// SndSmfOptionsType *selP, SndSmfChanRangeType *chanRangeP,
    /// SndSmfCallbacksType *callbacksP, Boolean bNoWait)`: the tune's
    /// length told, or the program held as long as it plays [measured:
    /// case:playsmf]; the tune or the record it is in; an error for a range
    /// of channels past 15 or backwards; the completion's routine called at
    /// the end, however it ended [read out: Palm III ROM 3.0 +$1B782 to
    /// +$1BC3E; measured: case:playsmf2]. The tune is not heard.
    pub(super) fn snd_play_smf(&mut self) -> Answer {
        const PLAY: u8 = 1;
        const DURATION: u8 = 2;
        let (command, tune, options) = (self.byte(self.cpu.registers.sp() + 4)?, self.arg32(6)?, self.arg32(10)?);
        let (range, callbacks) = (self.arg32(14)?, self.arg32(18)?);
        // A channel, or a command there is not [measured: case:refused].
        if self.arg32(0)? != 0 {
            return fatal("SoundMidi.c", 1194, "invalid channel");
        }
        match command {
            PLAY => {}
            DURATION if options != 0 => {
                self.write32(options, 0)?;
                self.write32(options + 4, 0)?;
                let error = match self.smf_events(tune)? {
                    Ok(events) => {
                        self.write32(options + 4, events.last().map_or(0, |event| event.tick * 10))?;
                        0
                    }
                    Err(error) => error,
                };
                return self.answer_number(error);
            }
            DURATION => return fatal("SoundMidi.c", 1060, "null param"),
            _ => return self.answer_number(ERR_PARAM),
        }
        let [completion, blocking] = if callbacks == 0 {
            [(0, 0); 2]
        } else {
            [
                (self.read32(callbacks)?, self.read32(callbacks + 4)?),
                (self.read32(callbacks + 8)?, self.read32(callbacks + 12)?),
            ]
        };
        let error = self.smf_played(tune, options, range, blocking)?;
        if completion.0 != 0 {
            let mut arguments = [0; 8];
            arguments[4..].copy_from_slice(&completion.1.to_be_bytes());
            self.call_now(completion.0, &arguments)?;
        }
        self.answer_number(error)
    }

    /// A tune played, and the error it ends with. It is waited for at each
    /// note begun, at the end of the one sounding, and at the tune's; from
    /// its start asked for, till one is past the end asked for.
    fn smf_played(&mut self, tune: u32, options: u32, range: u32, blocking: (u32, u32)) -> Result<i32, Stop> {
        let wrapped = self.read32(tune)?.to_be_bytes() == *SIGNATURE;
        let tune = if wrapped { tune + u32::from(self.byte(tune + 4)?) } else { tune };
        let channels = if range == 0 { (0, 15) } else { (self.byte(range)?, self.byte(range + 1)?) };
        if channels.1 > 15 || channels.0 > channels.1 {
            return Ok(ERR_PARAM);
        }
        let events = match self.smf_events(tune)? {
            Ok(events) => events,
            Err(error) => return Ok(error),
        };
        let (start, end, amplitude, stops) = if options == 0 {
            (0, u32::MAX, 64, true)
        } else {
            let tick = |ms: u32| if ms == u32::MAX { ms } else { ms / 10 + u32::from(ms % 10 >= 5) };
            (
                tick(self.read32(options)?),
                tick(self.read32(options + 4)?),
                self.read16(options + 8)?,
                self.byte(options + 10)? != 0,
            )
        };
        if amplitude == 0 {
            return Ok(0);
        }
        let (mut since, mut due, mut before, mut sounding) = (self.events.ticks, 0, 0, None);
        let mut started = false;
        for event in events {
            if before >= end {
                break;
            }
            if started {
                due += event.tick - before;
            } else if event.tick >= start {
                started = true;
                due = event.tick - start;
            }
            before = event.tick;
            let waited = match event.kind {
                SmfKind::Begins(channel, _) if !started || !(channels.0..=channels.1).contains(&channel) => false,
                SmfKind::Begins(channel, key) => {
                    sounding = Some((channel, key));
                    true
                }
                SmfKind::Ends(channel, key) => {
                    let its = started && sounding == Some((channel, key));
                    if its {
                        sounding = None;
                    }
                    its
                }
                SmfKind::Last => true,
                SmfKind::Other => false,
            };
            if waited {
                if self.smf_waited(since + due, stops, blocking)? {
                    return Ok(ERR_INTERRUPTED);
                }
                (since, due) = (self.events.ticks, 0);
            }
        }
        Ok(0)
    }

    /// Waited for a tick, a tune playing: before it, and each twelve ticks,
    /// stopped by an event that waits, if it may be, and by its routine's
    /// answering no. Whether it was.
    fn smf_waited(&mut self, until: u32, stops: bool, (routine, data): (u32, u32)) -> Result<bool, Stop> {
        let most = if stops || routine != 0 { 12 } else { 500 };
        loop {
            let left = until.saturating_sub(self.events.ticks);
            if left == 0 {
                return Ok(false);
            }
            if stops && self.system_event_waits() {
                return Ok(true);
            }
            if routine != 0 {
                let mut arguments = [0; 12];
                arguments[4..8].copy_from_slice(&data.to_be_bytes());
                arguments[8..].copy_from_slice(&left.to_be_bytes());
                if self.call_now(routine, &arguments)?.to_be_bytes()[3] == 0 {
                    return Ok(true);
                }
            }
            let delay = until.saturating_sub(self.events.ticks).min(most);
            if delay > 0 {
                self.pictures_taken(Some(self.events.ticks + delay - 1))?;
                self.wait_ticks(delay)?;
            }
        }
    }

    /// Each event of a tune's one track and the tick it comes at: each
    /// step cut to whole ticks as it is added [measured: case:playsmf, the
    /// System's seven tunes]. Or the error of one of another format, or of
    /// what is no tune [read out: Palm III ROM 3.0 +$1B140 to +$1B2F4;
    /// measured: case:refused]: a track that ends with no event to say so,
    /// a tempo of under three bytes, a note with no status since a message
    /// of the system's, and any of those but 0xF0, 0xF7 too, which the ROM
    /// means to take and asks for 0xF0 twice [read out: +$1B31A to
    /// +$1B5E2; measured: case:unrun].
    fn smf_events(&self, tune: u32) -> Result<Result<Vec<SmfEvent>, i32>, Stop> {
        const ERR_FORMAT: i32 = 0x0807;
        const ERR_DATA: i32 = 0x0808;
        let head = 8 + self.read32(tune + 4)?;
        let format = self.read16(tune + 8)?;
        if self.read32(tune)? != u32::from_be_bytes(*b"MThd") || head < 8 + 6 || format > 2 {
            return Ok(Err(ERR_DATA));
        }
        if format != 0 {
            return Ok(Err(ERR_FORMAT));
        }
        // By a beat, or by the frame: its frames a second, and the steps
        // of each.
        let time = self.read16(tune + 12)?;
        let division = u32::from(time);
        let by_frames = if time & 0x8000 != 0 {
            let frames: u32 = match time.to_be_bytes()[0].cast_signed() {
                -30 | -29 => 30,
                -25 => 25,
                -24 => 24,
                _ => return Ok(Err(ERR_DATA)),
            };
            Some(frames * u32::from(time & 0xFF))
        } else {
            None
        };
        if self.read32(tune + head)? != u32::from_be_bytes(*b"MTrk") || self.read32(tune + head + 4)? < 4 {
            return Ok(Err(ERR_DATA));
        }
        if division == 0 || by_frames == Some(0) {
            return fault("SndPlaySmf of a tune of no steps to the beat: not measured");
        }
        let mut at = tune + head + 8;
        let end = at + self.read32(tune + head + 4)?;
        let (mut tempo, mut status, mut tick, mut events) = (500_000_u32, 0, 0_u32, Vec::new());
        loop {
            // A beat's part first, and then so many of it; none shorter
            // than a tick but of no time at all.
            let step = self.smf_number(&mut at, end)?;
            let Some(step) = step.filter(|_| at < end) else {
                return Ok(Err(ERR_DATA));
            };
            let ticks = by_frames.map_or_else(
                || (tempo / division).wrapping_mul(step).wrapping_mul(100) / 1_000_000,
                |each| step.wrapping_mul(100) / each,
            );
            tick = tick.wrapping_add(if step == 0 { 0 } else { ticks.max(1) });
            let mut found = SmfKind::Other;
            let byte = self.byte(at)?;
            match byte {
                0xFF => {
                    status = 0;
                    let kind = self.byte(at + 1)?;
                    at += 2;
                    let Some(length) = self.smf_number(&mut at, end)? else {
                        return Ok(Err(ERR_DATA));
                    };
                    if kind == 0x51 {
                        if length < 3 {
                            return Ok(Err(ERR_DATA));
                        }
                        tempo = self.read32(at - 1)? & 0x00FF_FFFF;
                    }
                    if kind == 0x2F {
                        events.push(SmfEvent { tick, kind: SmfKind::Last });
                        break;
                    }
                    at += length;
                }
                0xF0 => {
                    status = 0;
                    at += 1;
                    let Some(length) = self.smf_number(&mut at, end)? else {
                        return Ok(Err(ERR_DATA));
                    };
                    at += length;
                }
                0xF1..=0xFE => return Ok(Err(ERR_DATA)),
                _ => {
                    if byte & 0x80 != 0 {
                        status = byte;
                        at += 1;
                    }
                    if status == 0 {
                        return Ok(Err(ERR_DATA));
                    }
                    let (channel, key) = (status & 15, self.byte(at)?);
                    found = match status >> 4 {
                        9 if self.byte(at + 1)? != 0 => SmfKind::Begins(channel, key),
                        8 | 9 => SmfKind::Ends(channel, key),
                        _ => SmfKind::Other,
                    };
                    at += if matches!(status >> 4, 0xC | 0xD) { 1 } else { 2 };
                }
            }
            events.push(SmfEvent { tick, kind: found });
        }
        Ok(Ok(events))
    }

    /// A number of a tune's, seven bits a byte, the last's top bit clear;
    /// none where the track ends first.
    fn smf_number(&self, at: &mut u32, end: u32) -> Result<Option<u32>, Stop> {
        let mut number = 0;
        while *at < end {
            let byte = self.byte(*at)?;
            *at += 1;
            number = number << 7 | u32::from(byte & 0x7F);
            if byte & 0x80 == 0 {
                return Ok(Some(number));
            }
        }
        Ok(None)
    }

    /// `Boolean SndCreateMidiList(UInt32 creator, Boolean multipleDBs,
    /// UInt16 *wCountP, MemHandle *entHP)`: the MIDI records of the `smfr`
    /// databases of the creator, or of any for nought, each its name, its
    /// unique ID, its database and card 0, sorted by name as `StrCompare`
    /// sorts, in a new handle; the count. None found answers false, the
    /// count nought and the handle nil [measured: case:midilist].
    pub(super) fn snd_create_midi_list(&mut self) -> Answer {
        let creator = self.arg32(0)?;
        let multiple = self.byte(self.cpu.registers.sp() + 4)? != 0;
        let (count_at, handle_at) = (self.arg32(6)?, self.arg32(10)?);
        if creator == 0 || creator == MIDI_KINDS.1 {
            self.midi_sounds()?;
        }
        let mut items = Vec::new();
        for (id, unique, at) in self.records_of(MIDI_KINDS.0, creator, multiple)? {
            if self.read32(at)?.to_be_bytes() != *SIGNATURE {
                continue;
            }
            let mut name = self.string(at + HEADER as u32)?;
            name.truncate(NAME - 1);
            items.push((name, unique, id));
        }
        let value = |text: &[u8], at: usize| {
            text.get(at)
                .map_or(0, |byte| collation::VALUE[usize::from(*byte)])
        };
        items.sort_by(|(one, ..), (other, ..)| {
            let longest = one.len().max(other.len()) + 1;
            (0..longest)
                .map(|at| value(one, at).cmp(&value(other, at)))
                .find(|order| order.is_ne())
                .unwrap_or(std::cmp::Ordering::Equal)
        });
        if items.is_empty() {
            self.out16(count_at, 0)?;
            self.out32(handle_at, 0)?;
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        let mut bytes = Vec::with_capacity(items.len() * ITEM);
        for (name, unique, id) in &items {
            let mut item = [0; ITEM];
            item[..name.len()].copy_from_slice(name);
            item[NAME..NAME + 4].copy_from_slice(&unique.to_be_bytes());
            item[NAME + 4..NAME + 8].copy_from_slice(&id.to_be_bytes());
            bytes.extend_from_slice(&item);
        }
        let Some(handle) = self.new_handle(DYNAMIC, bytes.len() as u32)? else {
            return fault("SndCreateMidiList without room");
        };
        let at = self.read32(handle)?;
        self.write(at, &bytes)?;
        self.out16(count_at, items.len() as u16)?;
        self.out32(handle_at, handle)?;
        self.cpu.registers.d[0] = 1;
        Ok(())
    }
}
