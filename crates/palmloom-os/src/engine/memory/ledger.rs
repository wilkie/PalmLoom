//! The device's own storage heap under an installed program, for what its
//! searches cost: kept beside PalmLoom's, which holds what a program can
//! ask after but not the system's chunks where they are.
//!
//! It begins as the heap before the program is installed, the same for
//! every one (two dumped), has the program put in it as the host's
//! installer puts it, and follows the storage heap after. After the
//! installing, those of five programs are the device's to the byte
//! (dumped at their first `DmNewRecord`).

use std::collections::BTreeMap;

use super::{BTreeSet, Chunk, HEADER, Heap, MADE_KEPT, OWNER, STORAGE_HEAP};
use crate::engine::Engine;

/// The heap's chunks and free runs before a program is installed, lowest
/// first, headers and all; a run's below nought. The last is its largest.
const BEFORE: [i32; 63] = [
    14, 14, 12, 16, 18, 14, 22, 98, -16, 84, 108, -20, 158, -102, 88, -34, 96, -30, 646, 460, 96, 476, 104, 62, -46, 284,
    108, 96, -22, 290, 466, 504, 104, -128, 290, 402, 298, 938, 88, 68, 76, -20, 100, 68, -36, 156, 66, 70, 114, 144, -8,
    72, 160, 88, 86, 116, 320, 120, 106, 116, -138, 332, -1_988_330,
];
/// Which of them is the directory of databases, and what it holds.
const DIRECTORY: usize = 23;
const DIRECTORY_HELD: u32 = 54;
/// And which the headers of the saved and the unsaved preferences are, and
/// the preferences each holds.
const PREFERENCES: [(usize, u32); 2] = [(10, 2), (12, 7)];
/// The handles' pointers held before it.
const HANDLES_HELD: usize = 50;
/// A database's header's bytes, and a resource's in it.
const DATABASE: u32 = 80;
const ENTRY: u32 = 10;

#[derive(Debug, Clone)]
pub(in crate::engine) struct Ledger {
    heap: Heap,
    /// Where each chunk of PalmLoom's storage heap is here, by where it is
    /// there.
    places: BTreeMap<u32, u32>,
    directory: u32,
    /// The preferences' headers, and the entries each has.
    preferences: [(u32, u32); 2],
    /// The headers of the databases installed beside the program's own, each
    /// where it is and its size.
    beside: Vec<(u32, u32)>,
    /// The handles' pointers, each by the chunk here it is of.
    handles: Vec<Option<u32>>,
}

impl Ledger {
    /// A program's resources, of these sizes, put in by the installer: its
    /// header's chunk, the directory a database longer, and each resource's
    /// chunk, the header longer by it.
    fn installed(resources: impl Iterator<Item = u32>) -> Option<Self> {
        let mut heap = Heap {
            id: 1,
            base: 0,
            header: 0,
            size: BEFORE.iter().map(|size| size.unsigned_abs()).sum(),
            end: 0,
            count: 0,
            taken: 0,
            chunks: BTreeMap::new(),
            splits: BTreeSet::new(),
            tables: Vec::new(),
            directory: None,
        };
        let (mut from, mut directory) = (0, 0);
        let mut preferences = [(0, 0); 2];
        for (index, size) in BEFORE.into_iter().enumerate() {
            let at = from + HEADER;
            from += size.unsigned_abs();
            if size > 0 {
                let held = if index == DIRECTORY { DIRECTORY_HELD } else { size.unsigned_abs() - HEADER };
                heap.chunks.insert(at, Chunk { size: held, locks: 0, handle: None, spare: 0, owner: OWNER });
                if index == DIRECTORY {
                    directory = at;
                }
                for (list, (place, entries)) in preferences.iter_mut().zip(PREFERENCES) {
                    if place == index {
                        *list = (at, entries);
                    }
                }
            }
        }
        let mut ledger = Self { heap, places: BTreeMap::new(), directory, preferences, beside: Vec::new(), handles: vec![Some(0); HANDLES_HELD] };
        let mut header = ledger.put(DATABASE)?;
        ledger.directory_of(0);
        for (index, size) in resources.enumerate() {
            ledger.put(size)?;
            header = ledger.heap.resize_held(header, DATABASE + ENTRY * u32::try_from(index + 1).ok()?)?;
        }
        Some(ledger)
    }

    /// A chunk made, by handle.
    fn put(&mut self, size: u32) -> Option<u32> {
        let (at, spare) = self.heap.place(size, true, MADE_KEPT)?;
        self.heap.put(at, Chunk { size, locks: 0, handle: None, spare, owner: OWNER });
        match self.handles.iter_mut().find(|held| held.is_none()) {
            Some(free) => *free = Some(at),
            None => self.handles.push(Some(at)),
        }
        Some(at)
    }

    /// Another database begun by the installer: its header's chunk, and the
    /// directory a database longer.
    fn begin_beside(&mut self) {
        if let Some(at) = self.put(DATABASE) {
            self.beside.push((at, DATABASE));
            self.directory_of(u32::try_from(self.beside.len()).unwrap_or(u32::MAX));
        }
    }

    /// An entry of so many bytes more in its list, its chunk made.
    fn enter_beside(&mut self, bytes: u32) {
        if let Some(header) = self.beside.last_mut()
            && let Some(at) = self.heap.resize_held(header.0, header.1 + bytes)
        {
            *header = (at, header.1 + bytes);
        }
    }

    /// The header of the first of those not yet told of there, now it is.
    pub(super) fn header_beside(&mut self, there: u32, size: u32) {
        if self.beside.is_empty() {
            self.made(there, size);
        } else {
            self.places.insert(there, self.beside.remove(0).0);
        }
    }

    /// A chunk made in the storage heap.
    pub(super) fn made(&mut self, there: u32, size: u32) {
        if let Some(at) = self.put(size) {
            self.places.insert(there, at);
        }
    }

    /// One made another size, and where it then is there.
    pub(super) fn resized(&mut self, there: u32, now: u32, size: u32) {
        let Some(was) = self.places.remove(&there) else { return };
        let at = self.heap.resize_held(was, size).unwrap_or(was);
        self.moved(was, at);
        self.places.insert(now, at);
    }

    fn moved(&mut self, was: u32, at: u32) {
        for held in self.handles.iter_mut().filter(|held| **held == Some(was)) {
            *held = Some(at);
        }
    }

    pub(super) fn freed(&mut self, there: u32) {
        if let Some(at) = self.places.remove(&there) {
            self.heap.release(at);
            for held in self.handles.iter_mut().filter(|held| **held == Some(at)) {
                *held = None;
            }
        }
    }

    /// The directory, of the databases programs have made or were installed
    /// beside the program's, and its own.
    pub(super) fn directory_of(&mut self, made: u32) {
        if let Some(at) = self.heap.resize_held(self.directory, DIRECTORY_HELD + 4 + 4 * made) {
            self.directory = at;
        }
    }

    /// A preference more in its database's list, or one less.
    fn preference_listed(&mut self, saved: bool, more: bool) {
        let list = &mut self.preferences[usize::from(!saved)];
        let entries = if more { list.1 + 1 } else { list.1.saturating_sub(1) };
        if let Some(at) = self.heap.resize_held(list.0, DATABASE + ENTRY * entries) {
            *list = (at, entries);
        }
    }

    /// What finding a new chunk's handle and its room takes: 1,545 clocks,
    /// 64 a handle's pointer held, 70 a chunk passed and 84 a free run too
    /// small, and 155 to part the run it takes [read out: Palm III ROM 3.0
    /// +$B3A4, +$B442; six programs' first records, traced and dumped, each
    /// within 7].
    fn search_clocks(&self, size: u32) -> f64 {
        let held = self.handles.iter().take_while(|held| held.is_some()).count();
        1_545.0 + 64.0 * number(held) + self.room_clocks(size)
    }

    fn room_clocks(&self, size: u32) -> f64 {
        let (chunks, small, parted) = self.heap.passed(size);
        70.0 * number(chunks) + 84.0 * number(small) + if parted { 155.0 } else { 0.0 }
    }

    /// The same for a chunk made longer that has no room where it is, and
    /// the bytes to copy there; none where it has.
    fn move_clocks(&self, there: u32, size: u32) -> Option<(f64, u32)> {
        self.moves_from(*self.places.get(&there)?, size)
    }

    fn moves_from(&self, at: u32, size: u32) -> Option<(f64, u32)> {
        let chunk = self.heap.chunks.get(&at)?;
        let fits = self.heap.limit(at).checked_sub(at)? >= Chunk::room(size);
        (!fits).then(|| (self.room_clocks(size), chunk.size))
    }
}

fn number(of: usize) -> f64 {
    f64::from(u32::try_from(of).unwrap_or(u32::MAX))
}

impl Engine {
    /// The device's storage heap as it is after the program's installing.
    pub(in crate::engine) fn start_ledger(&mut self) {
        self.ledger = Ledger::installed(self.resources.iter().filter_map(|(_, _, bytes)| u32::try_from(bytes.len()).ok()));
    }

    /// A database put beside the program's by the installer: begun, and an
    /// entry of it made.
    pub(in crate::engine) fn beside_begun(&mut self) {
        self.in_ledger(STORAGE_HEAP, Ledger::begin_beside);
    }

    pub(in crate::engine) fn beside_entered(&mut self, bytes: u32) {
        self.in_ledger(STORAGE_HEAP, |ledger| ledger.enter_beside(bytes));
    }

    /// What is done in PalmLoom's storage heap done in the device's too.
    pub(super) fn in_ledger<F: FnOnce(&mut Ledger)>(&mut self, heap: usize, what: F) {
        if heap == STORAGE_HEAP
            && let Some(ledger) = &mut self.ledger
        {
            what(ledger);
        }
    }

    /// The clocks of finding a chunk's place in the device's storage heap,
    /// of an installed program.
    pub(in crate::engine) fn storage_search(&self, size: u32) -> Option<f64> {
        self.ledger.as_ref().map(|ledger| ledger.search_clocks(size))
    }

    /// The same of the directory of databases, a database made where there
    /// are so many a program has made, its header's chunk first: its room's
    /// search, where it moves.
    pub(in crate::engine) fn directory_moves(&self, made: u32) -> Option<f64> {
        let mut ledger = self.ledger.clone()?;
        ledger.put(DATABASE)?;
        ledger.moves_from(ledger.directory, DIRECTORY_HELD + 8 + 4 * made).map(|(found, _)| found)
    }

    /// The same of the saved or unsaved preferences' list, a preference of
    /// `bytes` new in it.
    pub(in crate::engine) fn preference_moves(&self, saved: bool, bytes: u32) -> Option<(f64, u32)> {
        let mut ledger = self.ledger.clone()?;
        ledger.put(bytes)?;
        let (at, entries) = ledger.preferences[usize::from(!saved)];
        ledger.moves_from(at, DATABASE + ENTRY * (entries + 1))
    }

    /// A preference listed, or no more.
    pub(in crate::engine) fn preference_listed(&mut self, saved: bool, more: bool) {
        self.in_ledger(STORAGE_HEAP, |ledger| ledger.preference_listed(saved, more));
    }

    /// The same of a chunk there made longer, where it has to move, one of
    /// `beside` bytes made first, which may take the room behind it.
    pub(in crate::engine) fn storage_move(&self, at: u32, size: u32, beside: u32) -> Option<(f64, u32)> {
        let mut ledger = self.ledger.clone()?;
        if beside != 0 {
            ledger.put(beside)?;
        }
        ledger.move_clocks(at, size)
    }
}
