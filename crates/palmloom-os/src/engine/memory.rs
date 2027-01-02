//! The Memory Manager, as `memory` recorded it.
//!
//! What agrees with the reference is what a program can ask: sizes, locks,
//! error codes, a handle being the address of its chunk's pointer, chunks
//! by handle made from the bottom of the heap up with eight bytes between
//! them and chunks by pointer from the top down
//! [measured: case:memory#handle apart]. The dynamic heap begins as the
//! reference's does, with the system's own chunks where they are
//! [measured: case:heapwalk], and is kept as its allocator keeps it, free
//! runs beside one another apart [read out: Palm III ROM 3.0 +$B31E, a
//! chunk made; +$B64E, freed; +$B866, resized; +$C03E, the heap
//! compacted]. The chunks are kept here, in Rust; their headers are
//! written to the guest's memory too, for the dynamic heap.

mod ledger;

use std::collections::{BTreeMap, BTreeSet};

use super::fatal::{ERRORS, ERRORS_AT_START};
use super::{Answer, Engine, Stop, fatal, fault};
pub(super) use ledger::Ledger;

/// Where the dynamic heap is, as `MemHeapPtr` answers [measured:
/// case:heapplace#heap 0, after the trap table], and its size as
/// `MemHeapSize` answers [measured: case:memory#heap/heap 0's size]: it
/// ends at 0x18000.
const HEAP: u32 = 0x0000_1480;
const HEAP_SIZE: u32 = 93_056;
/// The storage heap the Data Manager's records are in: heap 1, where
/// `MemHeapPtr` says, in the card's addresses, its RAM just after the
/// dynamic heap's [measured: case:heapplace#heap 1], and its size, as
/// `MemHeapSize` answers [measured: case:dbdirectory]: the rest of the RAM.
const STORAGE: u32 = super::CARD | 0x0001_810E;
const STORAGE_SIZE: u32 = 1_998_578;
/// What the reference's storage heap holds as a probe starts that
/// PalmLoom's does not, but the probe's own database: its own workings,
/// and its databases' headers [measured: case:ramheaps], less what
/// PalmLoom holds between its free runs for them (`RUNS`), and the free
/// bytes it leaves no run for.
const UNHELD: u32 = 1_120 - RUNS.len() as u32 * (HEADER + BETWEEN) + UNPLACED;
/// The reference's storage heap's free bytes apart from its largest run,
/// as a probe starts [measured: case:ramheaps, case:storageholes#not
/// largest].
const HOLE: u32 = 366;
/// Its free runs below its largest, lowest first: chunks of two bytes
/// made one after another take ten bytes each, or a run whole where it
/// is no more than eighteen, and of four bytes twelve or a run of twenty
/// or less, as these runs give and no others of no more than 366 bytes
/// [measured: case:storageholes, `MemChunkNew` in heap 1]. PalmLoom
/// leaves them after the reset's databases, a chunk of `BETWEEN` bytes
/// after each for the system's that are there.
const RUNS: [u32; 10] = [16, 10, 36, 30, 42, 10, 12, 20, 36, 138];
const BETWEEN: u32 = 2;
/// The rest of `HOLE`, past the runs: free, where it is not found.
const UNPLACED: u32 = HOLE - 350;
/// The handles' pointers, after a heap's header: four bytes each
/// [measured: case:memory#handle apart, the handles]: 40 in the dynamic
/// heap [measured: case:heapwalk#header]; in the storage heap 256 in the
/// span they are kept in, its table the span's last
/// 182, 144 of them free as a probe starts, as the reference's are
/// [measured: case:handletable, its 144th record's handle the first of
/// a table made].
const DYNAMIC_HANDLES: u32 = 40;
const HANDLES: u32 = 256;
const STORAGE_HANDLES: u32 = 182;
/// The dynamic heap's header before its handles' pointers: its flags,
/// four bytes not told of here, the pointers' count and the offset of the
/// next table of them [measured: case:heapwalk#header]; and what ends its
/// chunks, a header of no size. The storage heap's is not modelled: its
/// free bytes are the reference's without one.
const HEAP_HEADER: u32 = 12;
const HEAP_END: u32 = 4;
/// The system's chunks to move that the dynamic heap holds as a program
/// starts, from its first: each's size and its handle's place among the
/// pointers. None is locked [measured: case:heapwalk].
const SYSTEM_MOVABLE: [(u32, u32); 4] = [(30, 1), (18, 3), (1_110, 2), (56, 0)];
/// Where the free run after them ends and another begins, from the heap's
/// start.
const SYSTEM_SPLIT: u32 = 71_096;
/// The system's chunks not to move, from the lowest, by where each's
/// header is and its size; what is not theirs is free, 24 bytes after the
/// fourth [measured: case:heapwalk].
const SYSTEM_FIXED: [(u32, u32); 30] = [
    (79_416, 60),
    (79_484, 56),
    (79_548, 1_536),
    (81_116, 60),
    (81_184, 36),
    (81_228, 16),
    (81_260, 20),
    (81_288, 2),
    (81_304, 32),
    (81_348, 14),
    (81_370, 22),
    (81_400, 110),
    (81_518, 64),
    (81_590, 256),
    (81_854, 38),
    (81_900, 6_400),
    (88_308, 46),
    (88_362, 46),
    (88_416, 44),
    (88_468, 192),
    (88_668, 12),
    (88_688, 24),
    (88_720, 3_576),
    (92_304, 12),
    (92_328, 36),
    (92_372, 14),
    (92_394, 60),
    (92_462, 8),
    (92_478, 500),
    (92_986, 36),
];
/// The display's bits, room for them at two a pixel: the sixteenth of them
/// [measured: case:unrun5#from heap 0].
pub(super) const SCREEN_BITS: u32 = HEAP + SYSTEM_FIXED[15].0 + HEADER;
/// The last of them.
const SYSTEM_LAST: (u32, u32) = (93_030, 14);
/// What a program's start makes after its globals, not to move, before it
/// opens the preferences [measured: case:heapwalk, below the globals].
const START_CHUNKS: [u32; 3] = [280, 100, 40];
/// What an open database has there, in the order made: its reference and
/// its open record.
const OPEN_CHUNKS: [u32; 2] = [14, 36];
/// What a handle is besides its pointer's address: its top bit
/// [measured: case:heapplace#MemHandleNew, case:heapplace#code 1's
/// handle]. The bus sees 24 bits, so the handle reads as its pointer.
pub(super) const HANDLE_BIT: u32 = 0x8000_0000;
/// What is before each chunk.
const HEADER: u32 = 8;
/// A free run made a chunk is taken whole where fewer bytes than these
/// would be left of it: more than eight split off as a chunk is made, and
/// eight or more as one is resized [read out: +$B4A6, +$B8D4, +$BA60].
const MADE_KEPT: u32 = HEADER + 2;
const RESIZE_KEPT: u32 = HEADER;

/// `memErrChunkLocked`: a chunk that cannot grow where it is and may not
/// move [measured: case:memory#resize/locked, a chunk after it, 6 to 200].
pub(super) const ERR_CHUNK_LOCKED: u32 = 0x0101;
/// The most bytes a chunk holds [read out: Palm III ROM 3.0 +$B334].
pub(super) const MOST_IN_CHUNK: u32 = 65_505;
/// `memErrNotEnoughSpace`.
const ERR_NOT_ENOUGH_SPACE: u32 = 0x0102;
/// `memErrInvalidParam`.
const ERR_INVALID_PARAM: u32 = 0x0103;

#[derive(Debug, Clone, Copy)]
pub(super) struct Chunk {
    /// As it was asked for.
    size: u32,
    locks: u32,
    /// The address of its pointer, where it has a handle.
    handle: Option<u32>,
    /// The bytes past its room it took: a free run of no more than eight
    /// after it is not left, but taken whole [read out: +$B4A6, +$B5AA,
    /// the free chunk split only where more than eight bytes are over].
    spare: u32,
    /// The owner ID it carries: a program's `OWNER` until it is set.
    owner: u8,
}

/// The owner ID of what a program makes, by handle, by pointer or as a
/// record [measured: case:memflags]. What the system itself makes is
/// given it here too: not measured.
const OWNER: u8 = 2;

impl Chunk {
    /// The bytes it takes up: an even number, and never none.
    fn room(size: u32) -> u32 {
        size.next_multiple_of(2).max(2)
    }

    /// Where it ends, by where it is.
    fn end(&self, at: u32) -> u32 {
        at + Self::room(self.size) + self.spare
    }
}

/// A heap's chunks, by the address of their contents.
#[derive(Debug, Clone)]
pub(super) struct Heap {
    id: u16,
    base: u32,
    /// The bytes before its handles' pointers.
    header: u32,
    size: u32,
    /// What of its size is past its last chunk.
    end: u32,
    /// The pointers of its first table.
    count: u32,
    /// Those of them a program's own resources hold, as it is installed.
    taken: u32,
    chunks: BTreeMap<u32, Chunk>,
    /// Where a free run begins that another ends at: the two are apart
    /// until the first is made one with those after it.
    splits: BTreeSet<u32>,
    /// The tables of handles' pointers made as its first filled: where
    /// each's first pointer is.
    tables: Vec<u32>,
    /// The storage heap's directory of databases, the chunk PalmLoom holds
    /// before its run of 42 (`RUNS`): a database made grows it in place
    /// into that run by its entry of 4 [measured: case:storageholes, the
    /// run of 42 left 38].
    directory: Option<u32>,
}

/// A table of handles' pointers made where a heap's are all held: a
/// chunk not to move, a header of six bytes and fifty pointers, the
/// first made high in the heap and each after it below the last
/// [measured: case:handletable, the storage heap's after its 144th
/// record, then every fiftieth, 214 bytes apart].
const TABLE_HANDLES: u32 = 50;
const TABLE_HEADER: u32 = 6;

/// The dynamic heap and the storage heap, by their IDs.
pub(super) fn heaps() -> [Heap; 2] {
    let heap = |id, base, header, (size, end), count| Heap {
        id,
        base,
        header,
        size,
        end,
        count,
        taken: 0,
        chunks: BTreeMap::new(),
        splits: BTreeSet::new(),
        tables: Vec::new(),
        directory: None,
    };
    let unused = (HANDLES - STORAGE_HANDLES) * 4;
    [
        heap(0, HEAP, HEAP_HEADER, (HEAP_SIZE, HEAP_END), DYNAMIC_HANDLES),
        heap(1, STORAGE, unused, (STORAGE_SIZE, UNHELD), STORAGE_HANDLES),
    ]
}

/// The heap a program's own chunks are in, and the Data Manager's.
pub(super) const DYNAMIC: usize = 0;
pub(super) const STORAGE_HEAP: usize = 1;

impl Heap {
    /// Where its handles' pointers begin.
    fn handles(&self) -> u32 {
        self.base + self.header
    }

    fn first(&self) -> u32 {
        self.handles() + self.count * 4
    }

    fn after(&self) -> u32 {
        self.base + self.size - self.end
    }

    fn contains(&self, address: u32) -> bool {
        (self.base..self.after()).contains(&address)
    }

    fn is_handle(&self, handle: u32) -> bool {
        let pointer = handle & !HANDLE_BIT;
        let within = |first: u32, count: u32| {
            (first..first + count * 4).contains(&pointer) && (pointer - first).is_multiple_of(4)
        };
        handle & HANDLE_BIT != 0
            && (within(self.handles(), self.count)
                || self.tables.iter().any(|&first| within(first, TABLE_HANDLES)))
    }

    /// The free runs of the heap, lowest first: where each begins and ends.
    fn holes(&self) -> Vec<(u32, u32)> {
        let mut holes = Vec::new();
        let mut free = |mut from: u32, to: u32| {
            if from < to {
                for &split in self.splits.range(from + 1..to) {
                    holes.push((from, split));
                    from = split;
                }
                holes.push((from, to));
            }
        };
        let mut from = self.first();
        for (at, chunk) in &self.chunks {
            free(from, at - HEADER);
            from = chunk.end(*at);
        }
        free(from, self.after());
        holes
    }

    /// Its chunks and free runs, all of which are passed to find a fixed
    /// one's place from its top: with fewer than four runs the reference
    /// takes as long as with four, why not known (the game reddog's
    /// calls, traced).
    pub(super) fn walked(&self) -> usize {
        self.chunks.len() + self.holes().len().max(4)
    }

    /// What is passed to find a movable chunk's room from the bottom: the
    /// chunks, the free runs too small for it, and whether the run it takes
    /// is parted [read out: Palm III ROM 3.0 +$B428 to +$B5E8].
    fn passed(&self, size: u32) -> (usize, usize, bool) {
        let needs = HEADER.saturating_add(Chunk::room(size));
        let holes = self.holes();
        let small = holes.iter().take_while(|hole| hole.1 - hole.0 < needs).count();
        let Some(&(from, to)) = holes.get(small) else {
            return (self.chunks.len(), holes.len(), false);
        };
        (self.chunks.range(..from).count(), small, to - from > needs + HEADER)
    }

    /// Whether a free run ends where this address is.
    fn free_before(&self, at: u32) -> bool {
        let used = self.chunks.range(..at).next_back();
        at > used.map_or(self.first(), |(&before, chunk)| chunk.end(before))
    }

    /// The free runs from an address to the chunk after it made one.
    fn join(&mut self, from: u32) {
        let to = self.limit(from);
        self.splits.retain(|split| !(from..=to).contains(split));
    }

    /// A chunk put in a free run.
    fn put(&mut self, at: u32, chunk: Chunk) {
        self.splits.remove(&(at - HEADER));
        self.splits.remove(&chunk.end(at));
        self.chunks.insert(at, chunk);
    }

    /// A chunk's run made free, apart from those before and after it.
    fn leave(&mut self, at: u32) -> Option<Chunk> {
        let chunk = self.chunks.remove(&at)?;
        let (from, to) = (at - HEADER, chunk.end(at));
        if self.free_before(from) {
            self.splits.insert(from);
        }
        if self.limit(from) > to {
            self.splits.insert(to);
        }
        Some(chunk)
    }

    /// A chunk freed: one with the free runs after it, and not with the one
    /// before it [read out: Palm III ROM 3.0 +$B6E6].
    fn release(&mut self, at: u32) -> Option<Chunk> {
        let chunk = self.leave(at)?;
        self.join(chunk.end(at));
        Some(chunk)
    }

    /// Finds room for a chunk: from the bottom, or from the top [read
    /// out: +$B442, the first free chunk that fits, or the last]; and the
    /// bytes it takes past its room, the whole run where fewer than
    /// `kept` would be left.
    fn place(&self, size: u32, low: bool, kept: u32) -> Option<(u32, u32)> {
        let needs = HEADER.checked_add(Chunk::room(size))?;
        let holes = self.holes();
        let fits = |hole: &&(u32, u32)| hole.1 - hole.0 >= needs;
        let hole = if low {
            holes.iter().find(fits)
        } else {
            holes.iter().rev().find(fits)
        }?;
        let over = hole.1 - hole.0 - needs;
        Some(if over < kept {
            (hole.0 + HEADER, over)
        } else if low {
            (hole.0 + HEADER, 0)
        } else {
            (hole.1 - Chunk::room(size), 0)
        })
    }

    /// A chunk made a size where it is, as the ROM resizes one: smaller,
    /// what it leaves freed where it is eight bytes or more, else kept in
    /// it; bigger, into the free run after it, the rest of the run kept in
    /// it where fewer than eight would be left [read out: +$B8CC to
    /// +$B90A, +$BA56 to +$BAB8]. False where the run after is too small.
    fn resize_here(&mut self, at: u32, size: u32) -> bool {
        let chunk = self.chunks[&at];
        let (had, room) = (Chunk::room(chunk.size) + chunk.spare, Chunk::room(size));
        if room < had {
            let over = had - room;
            let spare = if over < RESIZE_KEPT { over } else { 0 };
            if spare != over && self.limit(at) > at + had {
                self.splits.insert(at + had);
            }
            self.chunks.insert(at, Chunk { size, spare, ..chunk });
            return true;
        }
        // The free runs after it are made one, though it be no use.
        self.join(at + had);
        let Some(over) = (self.limit(at) - at).checked_sub(room) else {
            return false;
        };
        let spare = if over < RESIZE_KEPT { over } else { 0 };
        self.chunks.insert(at, Chunk { size, spare, ..chunk });
        true
    }

    /// A chunk PalmLoom holds without a handle made a size: where it is,
    /// or moved to the first run it fits, as a chunk by handle is: where
    /// it is now.
    fn resize_held(&mut self, at: u32, size: u32) -> Option<u32> {
        if self.resize_here(at, size) {
            return Some(at);
        }
        let (to, spare) = self.place(size, true, RESIZE_KEPT)?;
        let chunk = self.leave(at)?;
        self.put(to, Chunk { size, spare, ..chunk });
        Some(to)
    }

    /// Where the chunk after this one begins, header and all, or the heap
    /// ends.
    fn limit(&self, at: u32) -> u32 {
        let after = self.chunks.range(at + 1..).next();
        after.map_or(self.after(), |(next, _)| next - HEADER)
    }
}

/// The bus between the two megabytes of RAM and the ROM: nothing there.
const NOTHING: std::ops::Range<u32> = 0x20_0000..0xC0_0000;

/// A heap there is none of, asked after [measured: case:pastends].
fn no_such_heap() -> Answer {
    fatal("MemoryMgrNew.c", 1341, "Invalid heapID")
}

impl Engine {
    /// The index of the heap an address is in.
    pub(super) fn heap_of(&self, address: u32) -> Option<usize> {
        self.heaps.iter().position(|heap| heap.contains(address))
    }

    fn heap_at(&mut self, at: u32) -> &mut Heap {
        let index = self.heap_of(at).expect("a chunk found is in a heap");
        &mut self.heaps[index]
    }

    pub(super) fn is_chunk(&self, at: u32) -> bool {
        self.heap_of(at).is_some_and(|index| self.heaps[index].chunks.contains_key(&at))
    }

    fn chunk_at(&self, at: u32, asked: &str) -> Result<Chunk, Stop> {
        // [measured: case:pastcalls, each that is given a pointer]
        if at == 0 {
            return Err(Stop::Fatal { file: "MemoryMgrNew.c", line: 4000, message: "Nil Ptr" });
        }
        let heap = self.heap_of(at).map(|index| &self.heaps[index]);
        let found = heap.and_then(|heap| heap.chunks.get(&at).copied());
        found.ok_or_else(|| Stop::Fault(format!("{asked} of {at:08x}, which is no chunk")))
    }

    /// The size of the chunk at a pointer, where it has a handle.
    pub(super) fn movable_chunk_size(&self, at: u32) -> Option<u32> {
        let chunk = self.chunk_at(at, "").ok()?;
        chunk.handle.map(|_| chunk.size)
    }

    /// What a local ID names: a handle, where it is odd, and a chunk's
    /// pointer, where it is even and the chunk is of no handle; whether it
    /// is a handle, and the handle or pointer [measured: case:traps40].
    pub(super) fn local_named(&self, local: u32) -> Option<(bool, u32)> {
        if local & 1 != 0 {
            let handle = local & !1;
            return self.handle(handle, "").is_ok().then_some((true, handle));
        }
        let chunk = self.chunk_at(local, "").ok()?;
        chunk.handle.is_none().then_some((false, local))
    }

    /// The chunk a handle is of: where it is, and what it is.
    pub(super) fn handle(&self, handle: u32, asked: &str) -> Result<(u32, Chunk), Stop> {
        // [measured: case:pastcalls, each that is given a handle]
        if handle == 0 {
            return Err(Stop::Fatal { file: "MemoryMgrNew.c", line: 3970, message: "Invalid handle" });
        }
        // Its top bit not looked at; an odd one the processor's address
        // error [read out: Palm III ROM 3.0 +$B1CA; measured:
        // case:setinfo#top bit, case:corpus/5x5stop].
        if handle & 1 != 0 {
            return Err(Stop::Fatal { file: "", line: 0, message: "Fatal Exception" });
        }
        let other = handle ^ 0x8000_0000;
        let handle = if self.heaps.iter().any(|heap| heap.is_handle(other)) { other } else { handle };
        if !self.heaps.iter().any(|heap| heap.is_handle(handle)) {
            return fault(format!("{asked} of {handle:08x}, which is no handle"));
        }
        let at = self.read32(handle)?;
        let chunk = self.chunk_at(at, asked)?;
        if chunk.handle != Some(handle) {
            return fault(format!("{asked} of {handle:08x}, a handle that is free"));
        }
        Ok((at, chunk))
    }

    /// A chunk in a heap: by handle, from the bottom; by pointer, from the
    /// top.
    pub(super) fn new_chunk(&mut self, heap: usize, size: u32, handle: Option<u32>) -> Option<u32> {
        self.new_chunk_at(heap, size, handle, handle.is_some())
    }

    /// The storage heap's end, before what the reference's holds and
    /// PalmLoom's does not: the program's own database, and the system's
    /// (`UNHELD`) as they have grown. So it is full when the reference's is
    /// [measured: case:unrun5#filled]. The engine's own chunks are in that
    /// room: how much more they take than there is of it.
    fn keep_storage_end(&mut self) -> u32 {
        let kept = self.own_database_room() + UNHELD + self.header_bytes();
        let taken = super::RAM_END - self.next;
        let most = super::RAM_END - self.storage_used();
        self.heaps[STORAGE_HEAP].end = kept.max(taken).min(most);
        taken.saturating_sub(kept)
    }

    /// Where the storage heap's last chunk ends.
    pub(super) fn storage_used(&self) -> u32 {
        let heap = &self.heaps[STORAGE_HEAP];
        heap.chunks.last_key_value().map_or(heap.first(), |(&at, chunk)| chunk.end(at))
    }

    /// The same, from the bottom or from the top.
    fn new_chunk_at(&mut self, heap: usize, size: u32, handle: Option<u32>, low: bool) -> Option<u32> {
        if heap == STORAGE_HEAP {
            self.keep_storage_end();
        }
        let (at, spare) = if let Some(found) = self.heaps[heap].place(size, low, MADE_KEPT) {
            found
        } else {
            self.compact(heap).ok()?;
            self.heaps[heap].place(size, low, MADE_KEPT)?
        };
        let chunk = Chunk {
            size,
            locks: 0,
            handle,
            spare,
            owner: OWNER,
        };
        self.heaps[heap].put(at, chunk);
        self.in_ledger(heap, |ledger| ledger.made(at, size));
        self.write_headers(heap).ok()?;
        // The storage heap's as it is made [measured: case:refused].
        if heap == STORAGE_HEAP {
            self.write_header(at, &chunk).ok()?;
        }
        Some(at)
    }

    /// Makes a chunk a size. One that cannot grow where it is moves if it
    /// may: if it has a handle and is not locked. No bytes is a size as
    /// another, the handle's still locking to a pointer [measured:
    /// case:memresize].
    fn resize(&mut self, at: u32, size: u32, asked: &str) -> Result<u32, Stop> {
        let chunk = self.chunk_at(at, asked)?;
        let index = self.heap_of(at).expect("a chunk found is in a heap");
        if index == STORAGE_HEAP {
            self.keep_storage_end();
        }
        if self.heaps[index].resize_here(at, size) {
            self.in_ledger(index, |ledger| ledger.resized(at, at, size));
            self.write_headers(index)?;
            return Ok(0);
        }
        let Some(handle) = chunk.handle.filter(|_| chunk.locks == 0) else {
            self.write_headers(index)?;
            return Ok(ERR_CHUNK_LOCKED);
        };
        // The first run it fits, it held where it is as it is looked for,
        // or the first once the heap is compacted [read out: +$B9D8]; none,
        // `memErrNotEnoughSpace` [read out: +$BAE4].
        let mut at = at;
        let mut found = self.heaps[index].place(size, true, RESIZE_KEPT);
        if found.is_none() {
            self.compact(index)?;
            at = self.read32(handle)?;
            found = self.heaps[index].place(size, true, RESIZE_KEPT);
        }
        let Some((to, spare)) = found else {
            return Ok(ERR_NOT_ENOUGH_SPACE);
        };
        let bytes = self.chunk_bytes(at, Chunk::room(chunk.size), asked)?;
        self.heaps[index].leave(at);
        self.heaps[index].put(to, Chunk { size, spare, ..chunk });
        self.in_ledger(index, |ledger| ledger.resized(at, to, size));
        self.write(to, &bytes)?;
        self.write32(handle, to)?;
        self.write_headers(index)?;
        Ok(0)
    }

    fn chunk_bytes(&self, at: u32, size: u32, asked: &str) -> Result<Vec<u8>, Stop> {
        let bytes = self.machine.memory.bytes(at & palmloom_machine::ADDRESS_MASK, size as usize);
        bytes.map(<[u8]>::to_vec).ok_or_else(|| Stop::Fault(format!("{asked}: a chunk that is not in RAM")))
    }

    /// A chunk to move put in the free run that begins at `hole`, which it
    /// fits or is just after, its handle's pointer with it; the rest of
    /// the run free, or its own where fewer than eight bytes; and what it
    /// had free, one with the rest where it was just after [read out: Palm
    /// III ROM 3.0 +$C22C].
    fn move_chunk(&mut self, heap: usize, at: u32, hole: u32) -> Answer {
        let chunk = self.heaps[heap].chunks[&at];
        let room = Chunk::room(chunk.size);
        let bytes = self.chunk_bytes(at, room, "a chunk moved")?;
        let to = hole + HEADER;
        let run = self.heaps[heap].holes().into_iter().find(|&(from, _)| from == hole);
        let run_end = run.map_or(hole, |(_, to)| to);
        self.heaps[heap].leave(at);
        let spare = if at - HEADER == run_end && chunk.end(at) - at + HEADER > run_end - hole {
            self.heaps[heap].splits.remove(&run_end);
            0
        } else {
            let over = run_end - (to + room);
            if over < RESIZE_KEPT { over } else { 0 }
        };
        self.heaps[heap].put(to, Chunk { spare, ..chunk });
        self.write(to, &bytes)?;
        if let Some(handle) = chunk.handle {
            self.write32(handle, to)?;
        }
        Ok(())
    }

    /// A heap compacted: its tables of handles' pointers that hold none
    /// freed but the first; then, from the first free run, each made one
    /// with those after it, and the chunk after it moved down into it; or
    /// where that one is locked, the biggest after it that is not and fits,
    /// the first of them [read out: Palm III ROM 3.0 +$C03E, +$C1AA].
    fn compact(&mut self, heap: usize) -> Answer {
        // Not followed there.
        if heap == STORAGE_HEAP {
            self.ledger = None;
        }
        self.free_empty_tables(heap);
        let mut from = self.heaps[heap].first();
        while let Some((hole, _)) = self.heaps[heap].holes().into_iter().find(|&(hole, _)| hole >= from) {
            self.heaps[heap].join(hole + 1);
            let end = self.heaps[heap].limit(hole);
            let size = end - hole;
            let may = |chunk: &Chunk| chunk.locks == 0 && chunk.handle.is_some();
            let mut after = self.heaps[heap].chunks.range(end..);
            let Some((&next, chunk)) = after.next() else {
                break;
            };
            let moved = if may(chunk) {
                Some(next)
            } else {
                let mut best = None;
                let mut most = 0;
                for (&at, chunk) in after {
                    let takes = chunk.end(at) - at + HEADER;
                    if may(chunk) && takes <= size && takes > most {
                        (best, most) = (Some(at), takes);
                    }
                }
                best
            };
            from = if let Some(at) = moved {
                self.move_chunk(heap, at, hole)?;
                self.heaps[heap].chunks[&(hole + HEADER)].end(hole + HEADER)
            } else {
                end
            };
        }
        self.write_headers(heap)
    }

    fn free_empty_tables(&mut self, heap: usize) {
        let mut kept = false;
        for table in self.heaps[heap].tables.clone() {
            let held = (0..TABLE_HANDLES).any(|index| self.read32(table + index * 4) != Ok(0));
            if held {
                continue;
            }
            if kept {
                self.heaps[heap].release(table - TABLE_HEADER);
                self.heaps[heap].tables.retain(|&first| first != table);
            }
            kept = true;
        }
    }

    /// The dynamic heap's chunks' headers written where a program may read
    /// them: eight bytes before each, its flags, the bytes over what was
    /// asked for, its size with the header, its locks, its owner and how
    /// far back its handle's pointer is in words [measured: case:heapwalk].
    fn write_headers(&mut self, heap: usize) -> Answer {
        if heap != DYNAMIC {
            return Ok(());
        }
        let chunks: Vec<(u32, Chunk)> = self.heaps[heap].chunks.iter().map(|(&at, &chunk)| (at, chunk)).collect();
        for (at, chunk) in chunks {
            self.write_header(at, &chunk)?;
        }
        for (from, to) in self.heaps[heap].holes() {
            self.write32(from, 0x8000_0000 | (to - from))?;
        }
        Ok(())
    }

    fn write_header(&mut self, at: u32, chunk: &Chunk) -> Answer {
        let from = at - HEADER;
        let whole = chunk.end(at) - from;
        self.write32(from, (whole - HEADER - chunk.size) << 24 | whole)?;
        let back = chunk.handle.map_or(0, |handle| from.wrapping_sub(handle & !HANDLE_BIT) >> 1 & 0x00FF_FFFF);
        let locks = if chunk.handle.is_some() { chunk.locks.min(15) } else { 15 };
        self.write32(from + 4, locks << 28 | u32::from(chunk.owner) << 24 | back)
    }

    /// The dynamic heap as a program finds it, its stack yet to be made:
    /// the system's chunks where they are; and its flags of errors.
    pub(super) fn leave_system_chunks(&mut self) -> Answer {
        let held = |size, handle| Chunk { size, locks: 0, handle, spare: 0, owner: 0 };
        self.write16(HEAP, 0x8000)?;
        self.write16(ERRORS, ERRORS_AT_START)?;
        self.write16(HEAP + 6, DYNAMIC_HANDLES as u16)?;
        let mut from = self.heaps[DYNAMIC].first();
        for (size, place) in SYSTEM_MOVABLE {
            let handle = self.system_handle(place);
            self.heaps[DYNAMIC].put(from + HEADER, held(size, Some(handle)));
            self.write32(handle, from + HEADER)?;
            from += HEADER + size;
        }
        for (index, (place, size)) in SYSTEM_FIXED.into_iter().chain([SYSTEM_LAST]).enumerate() {
            let at = HEAP + place + HEADER;
            self.heaps[DYNAMIC].put(at, held(size, None));
            // The bytes over, where they are not free.
            let next = SYSTEM_FIXED.get(index + 1).map_or(SYSTEM_LAST.0, |next| next.0);
            if place != SYSTEM_LAST.0 && index != 2 && HEAP + next > at + size {
                let spare = HEAP + next - (at + size);
                self.heaps[DYNAMIC].put(at, Chunk { spare, ..held(size, None) });
            }
        }
        self.heaps[DYNAMIC].splits.insert(HEAP + SYSTEM_SPLIT);
        self.write_headers(DYNAMIC)
    }

    /// The dynamic heap's handle at a place among its first table's.
    pub(super) fn system_handle(&self, place: u32) -> u32 {
        (self.heaps[DYNAMIC].handles() + place * 4) | HANDLE_BIT
    }

    /// The preferences' database opened and closed, as each call of theirs
    /// does: its reference and its open record made, and freed, the record
    /// first, which leaves the two free apart from each other and from the
    /// free run before them, so that the program's next chunk is made below
    /// [read out: Palm III ROM 3.0 +$251C2, +$17266, +$1733A, +$17820,
    /// +$1787C; measured: case:prefheap]. The last error gone with it, as
    /// `DmOpenDatabaseByTypeCreator` leaves none [read out: +$1D1EE;
    /// measured: case:prefzoo].
    pub(super) fn preferences_opened(&mut self) -> Answer {
        self.set_last_error(0);
        let made = OPEN_CHUNKS.map(|size| self.new_chunk(DYNAMIC, size, None));
        for at in made.into_iter().rev().flatten() {
            self.heaps[DYNAMIC].release(at);
        }
        self.write_headers(DYNAMIC)
    }

    /// What a program's start makes in the dynamic heap once its globals
    /// are: kept with them, to be freed as it exits (`free_launched`).
    pub(super) fn make_start_chunks(&mut self, globals: u32) -> Answer {
        if !self.start_chunks.is_empty() {
            self.start_chunks.push(globals);
            return Ok(());
        }
        let made = START_CHUNKS.map(|size| self.new_chunk(DYNAMIC, size, None));
        self.start_chunks = made.into_iter().rev().flatten().chain([globals]).collect();
        self.preferences_opened()
    }

    /// What `SysAppLaunch` makes for a program with globals of its own, before
    /// them: what it tells it of its launch, and its database open, one of
    /// the ROM's with its table [read out: Palm III ROM 3.0 +$73EA, +$F25A,
    /// +$F32E; measured: case:launchleaves].
    pub(super) fn make_launch_chunks(&mut self, table: Option<usize>) -> Answer {
        const INFO: u32 = 60;
        for size in [INFO, OPEN_CHUNKS[0], OPEN_CHUNKS[1]] {
            if let Some(at) = self.new_chunk(DYNAMIC, size, None) {
                self.set_owner(at, 0)?;
                self.start_chunks.push(at);
            }
        }
        if let Some(resources) = table {
            let table = self.new_resource_table(resources)?;
            self.start_chunks.push(table);
        }
        Ok(())
    }

    /// What the start of a program `SysAppLaunch` ran made, its globals
    /// last, freed as it exits; a form or a chunk of its own it leaves
    /// stays its caller's [read out: Palm III ROM 3.0's `SysAppExit`,
    /// +$7B20 to +$7C0C; measured: case:launchleaves].
    pub(super) fn free_launched(&mut self) -> Answer {
        for at in std::mem::take(&mut self.start_chunks) {
            if self.heaps[DYNAMIC].chunks.contains_key(&at) {
                self.free(at, "SysAppExit")?;
            }
        }
        Ok(())
    }

    pub(super) fn free(&mut self, at: u32, asked: &str) -> Answer {
        let chunk = self.chunk_at(at, asked)?;
        let index = self.heap_of(at).expect("a chunk found is in a heap");
        self.heaps[index].release(at);
        self.in_ledger(index, |ledger| ledger.freed(at));
        if let Some(handle) = chunk.handle {
            self.write32(handle, 0)?;
        }
        self.write_headers(index)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// A chunk made a size, that never grows.
    pub(super) fn resize_chunk(&mut self, at: u32, size: u32) -> Result<u32, Stop> {
        self.resize(at, size, "a chunk's resize")
    }

    /// The handle of the chunk at a pointer, if it has one.
    pub(super) fn handle_of(&self, at: u32) -> Result<Option<u32>, Stop> {
        Ok(self.chunk_at(at, "a chunk's handle")?.handle)
    }

    /// The features' chunk made a size, the first of the heap's handles'.
    pub(super) fn resize_system_features(&mut self, size: u32) -> Result<u32, Stop> {
        let handle = self.heaps[DYNAMIC].handles() | HANDLE_BIT;
        self.resize_handle(handle, size)
    }

    /// A handle's chunk unlocked once.
    pub(super) fn unlock_handle(&mut self, handle: u32) -> Answer {
        if self.resource_pointer(handle).is_some() {
            self.lock_resource(handle, false);
            return Ok(());
        }
        let (at, _) = self.handle_chunk(handle)?;
        self.unlock(at, "an unlock")
    }

    fn unlock(&mut self, at: u32, asked: &str) -> Answer {
        let chunk = self.chunk_at(at, asked)?;
        let Some(locks) = chunk.locks.checked_sub(1) else {
            // [measured: case:pastcalls]
            return fatal("MemoryMgrNew.c", 4498, "Chunk under-locked");
        };
        self.set_chunk(at, Chunk { locks, ..chunk })?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    // --- by pointer ------------------------------------------------------

    /// `MemPtr MemPtrNew(UInt32 size)`: nil where there is no room
    /// [measured: case:memory#heap/a pointer of a million bytes is nil];
    /// nil of no bytes [measured: case:memzero].
    pub(super) fn mem_ptr_new(&mut self) -> Answer {
        self.own_info()?;
        let size = self.arg32(0)?;
        if size == 0 {
            self.cpu.registers.a[0] = 0;
            return Ok(());
        }
        let at = self.new_chunk(DYNAMIC, size, None).unwrap_or(0);
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// The storage heap's free runs below its largest, as the reset
    /// leaves them (`RUNS`): made in its largest, from its start.
    pub(super) fn leave_storage_runs(&mut self) {
        let heap = &mut self.heaps[STORAGE_HEAP];
        let Some(&(mut from, _)) = heap.holes().iter().max_by_key(|(from, to)| to - from) else {
            return;
        };
        for (index, run) in RUNS.into_iter().enumerate() {
            let at = from + run + HEADER;
            let held = Chunk {
                size: BETWEEN,
                locks: 1,
                handle: None,
                spare: 0,
                owner: OWNER,
            };
            heap.put(at, held);
            if RUNS.get(index + 1) == Some(&42) {
                heap.directory = Some(at);
            }
            from = at + BETWEEN;
        }
    }

    /// A chunk the storage heap holds for a database's header, made the
    /// first it fits from the bottom [measured: case:storageholes, the run
    /// of 138 left 50]; none where there is no room.
    pub(super) fn new_header_chunk(&mut self, size: u32, installed: bool) -> Option<u32> {
        self.keep_storage_end();
        if self.heaps[STORAGE_HEAP].place(size, true, MADE_KEPT).is_none() {
            self.compact(STORAGE_HEAP).ok()?;
        }
        let heap = &mut self.heaps[STORAGE_HEAP];
        let (at, spare) = heap.place(size, true, MADE_KEPT)?;
        let chunk = Chunk {
            size,
            locks: 1,
            handle: None,
            spare,
            owner: OWNER,
        };
        heap.put(at, chunk);
        // One installed beside the program has its there already.
        self.in_ledger(STORAGE_HEAP, |ledger| if installed { ledger.header_beside(at, size) } else { ledger.made(at, size) });
        Some(at)
    }

    /// A chunk of the storage heap's held without a handle made a size:
    /// where it is after. None where there is no room.
    pub(super) fn resize_storage_held(&mut self, at: u32, size: u32) -> Option<u32> {
        let heap = &mut self.heaps[STORAGE_HEAP];
        if heap.chunks.get(&at)?.size == size {
            return Some(at);
        }
        let to = heap.resize_held(at, size)?;
        self.in_ledger(STORAGE_HEAP, |ledger| ledger.resized(at, to, size));
        Some(to)
    }

    /// A chunk of the storage heap's held without a handle freed.
    pub(super) fn free_storage_held(&mut self, at: u32) {
        self.heaps[STORAGE_HEAP].release(at);
        self.in_ledger(STORAGE_HEAP, |ledger| ledger.freed(at));
    }

    /// The storage heap's directory made as big as the databases made
    /// since the reset need: 4 bytes each, past what it held.
    pub(super) fn size_directory(&mut self, made: u32) -> Answer {
        let Some(at) = self.heaps[STORAGE_HEAP].directory else {
            return Ok(());
        };
        let Some(to) = self.resize_storage_held(at, BETWEEN + 4 * made) else {
            return fault("the storage heap's directory grown: no room, not measured");
        };
        self.heaps[STORAGE_HEAP].directory = Some(to);
        self.in_ledger(STORAGE_HEAP, |ledger| ledger.directory_of(made));
        Ok(())
    }

    /// `MemPtr MemChunkNew(UInt16 heapID, UInt32 size, UInt16 attr)`, in the
    /// dynamic heap or the storage heap: one not to move where its
    /// attributes say so, its pointer; else one to move, its handle [read
    /// out: +$992E]. None of no bytes or more than 65,505 [read out:
    /// +$B32E]. Its owner is the attributes' low four bits, nought without;
    /// from the bottom or the top of the heap where they say so [read out:
    /// +$B368 to +$B39E; measured: case:refused]. One made locked is not
    /// measured: the device's answer is no use to a program.
    pub(super) fn mem_chunk_new(&mut self) -> Answer {
        const NOT_MOVABLE: u16 = 0x0200;
        const AT_START: u16 = 0x0400;
        const AT_END: u16 = 0x0800;
        const LARGE: u16 = 0x1000;
        const OWNER: u16 = 0x000F;
        let (heap, size, attr) = (self.arg16(0)?, self.arg32(2)?, self.arg16(6)?);
        let heap = match heap {
            0 => DYNAMIC,
            1 => STORAGE_HEAP,
            2 => return fault("MemChunkNew in the ROM's heap: not measured"),
            _ => return no_such_heap(),
        };
        if attr & !(NOT_MOVABLE | AT_START | AT_END | LARGE | OWNER) != 0 {
            return fault(format!("MemChunkNew of attributes {attr:04x}: not measured"));
        }
        if size == 0 || size > MOST_IN_CHUNK {
            self.cpu.registers.a[0] = 0;
            return Ok(());
        }
        let owner = attr & OWNER;
        let at = if attr & NOT_MOVABLE != 0 {
            let at = self.new_chunk_at(heap, size, None, attr & AT_START != 0).unwrap_or(0);
            if at != 0 {
                self.set_owner(at, owner)?;
            }
            at
        } else {
            let handle = self.new_handle_at(heap, size, attr & AT_END == 0)?.unwrap_or(0);
            if handle != 0 {
                let (at, _) = self.handle_chunk(handle)?;
                self.set_owner(at, owner)?;
            }
            handle
        };
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// `Err MemChunkFree(MemPtr chunkDataP)`, which `MemPtrFree` is.
    pub(super) fn mem_chunk_free(&mut self) -> Answer {
        let at = self.arg32(0)?;
        // [measured: case:corpus/apphacknil]
        if at == 0 {
            return fatal("MemoryMgrNew.c", 4000, "Nil Ptr");
        }
        self.free(at, "MemChunkFree")?;
        Ok(())
    }

    /// `Err MemHeapFreeByOwnerID(UInt16 heapID, UInt16 ownerID)`: every
    /// chunk of the dynamic heap's of that owner freed, locked or not
    /// [read out: Palm III ROM 3.0 +$9838; measured: case:v10calls]. The
    /// storage heap's, not measured.
    pub(super) fn mem_heap_free_by_owner_id(&mut self) -> Answer {
        let (heap, owner) = (self.arg16(0)?, self.arg16(2)?);
        if heap > 2 {
            return no_such_heap();
        }
        if heap == 0 {
            self.free_owned(owner)?;
        } else if heap != 1 || self.heaps[STORAGE_HEAP].chunks.values().any(|chunk| u16::from(chunk.owner) == owner) {
            return fault(format!("MemHeapFreeByOwnerID of heap {heap}: not measured"));
        }
        self.with_arguments(&heap.to_be_bytes(), Self::mem_heap_compact)
    }

    fn free_owned(&mut self, owner: u16) -> Answer {
        let freed: Vec<u32> = self.heaps[DYNAMIC]
            .chunks
            .iter()
            .filter(|(_, chunk)| u16::from(chunk.owner) == owner)
            .map(|(&at, _)| at)
            .collect();
        for at in freed {
            self.free(at, "MemHeapFreeByOwnerID")?;
        }
        Ok(())
    }

    /// What a program that has returned leaves in the dynamic heap taken
    /// away before another is run: all it owned, the heap made compact, the
    /// databases it left open closed, its resources' table and its globals where it has them, and its stack
    /// [read out: Palm III ROM 3.0's `SysAppExit`, +$7AD2 to +$7BD4, and
    /// `SysAppLaunch`, +$F814; measured: case:corpus/buttonsround, traced].
    pub(super) fn free_program(&mut self, table: u32, globals: u32, stack: u32) -> Answer {
        self.free_owned(u16::from(OWNER))?;
        self.compact(DYNAMIC)?;
        self.close_left_open(&[])?;
        for (at, asked) in [(table, "a program's table"), (globals, "a program's globals"), (stack, "a stack")] {
            if at != 0 {
                self.free(at, asked)?;
            }
        }
        Ok(())
    }

    /// The table `DmOpenDatabase` makes for a database of the ROM's, which
    /// has no room for its resources' handles: a long for each [read out:
    /// Palm III ROM 3.0 +$1745E to +$17470].
    pub(super) fn new_resource_table(&mut self, resources: usize) -> Result<u32, Stop> {
        let Some(at) = self.new_chunk(DYNAMIC, 4 * resources as u32, None) else {
            return fault("a program's table: no room in the dynamic heap");
        };
        self.set_owner(at, 0)?;
        Ok(at)
    }

    /// `UInt32 MemPtrSize(MemPtr p)`: as it was asked for, not as it was
    /// rounded [measured: case:memory#ptr size].
    pub(super) fn mem_ptr_size(&mut self) -> Answer {
        let at = self.arg32(0)?;
        // A resource's, locked: its size [measured: case:prefformats#launch,
        // the Formats panel sizing its country list].
        if let Some(size) = self.resource_size_at(at)? {
            self.cpu.registers.d[0] = size;
            return Ok(());
        }
        self.cpu.registers.d[0] = self.chunk_at(at, "MemPtrSize")?.size;
        Ok(())
    }

    /// `MemHandle MemPtrRecoverHandle(MemPtr p)`. Of a chunk that has no
    /// handle it is a fatal error on the reference, "Not a Handle".
    pub(super) fn mem_ptr_recover_handle(&mut self) -> Answer {
        let at = self.arg32(0)?;
        // A resource of the program's own, locked: the handle
        // `DmGetResource` gave [measured: case:resrecover]. One of the
        // ROM's is no chunk, and fatal on the reference, "Not a Handle".
        if let Some(handle) = self.resource_handle_at(at) {
            if !self.own_resource_handle(handle) {
                return fatal("MemoryMgrNew.c", 1812, "Not a Handle");
            }
            self.cpu.registers.a[0] = handle;
            return Ok(());
        }
        match self.chunk_at(at, "MemPtrRecoverHandle")?.handle {
            Some(handle) => {
                self.cpu.registers.a[0] = handle;
                Ok(())
            }
            None => fatal("MemoryMgrNew.c", 1812, "Not a Handle"),
        }
    }

    /// `Err MemPtrResize(MemPtr p, UInt32 newSize)`.
    pub(super) fn mem_ptr_resize(&mut self) -> Answer {
        self.cpu.registers.d[0] = self.resize(self.arg32(0)?, self.arg32(4)?, "MemPtrResize")?;
        Ok(())
    }

    /// `Err MemPtrUnlock(MemPtr p)`.
    pub(super) fn mem_ptr_unlock(&mut self) -> Answer {
        // A resource's chunk: its locks counted [measured: case:reslocks].
        if let Some(handle) = self.resource_handle_at(self.arg32(0)?) {
            self.lock_resource(handle, false);
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        if self.is_resource_data(self.arg32(0)?) {
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        self.unlock(self.arg32(0)?, "MemPtrUnlock")
    }

    /// The heap a chunk asked of by pointer or by handle is in.
    fn heap_asked(&self, asked: u32, of_handle: bool, what: &str) -> Result<&Heap, Stop> {
        let at = if of_handle {
            self.handle(asked, what)?.0
        } else {
            asked
        };
        self.chunk_at(at, what)?;
        Ok(&self.heaps[self.heap_of(at).expect("a chunk is in a heap")])
    }

    /// `UInt16 MemPtrHeapID(MemPtr p)` and `MemHandleHeapID`: the dynamic
    /// heap is heap 0 [measured: case:memory#ptr/heap id], and its
    /// forms' [measured: case:heapplace#FrmInitForm]; the program's own
    /// resource's handle is the storage heap's, 1 [measured:
    /// case:heapplace#code 1's handle]. Another's, not measured.
    pub(super) fn mem_heap_id(&mut self, of_handle: bool) -> Answer {
        let asked = self.arg32(0)?;
        if of_handle && self.resource_pointer(asked).is_some() {
            if !self.is_own_resource(asked) {
                return fault("the heap ID of a resource not the program's own: not measured");
            }
            self.cpu.registers.d[0] = 1;
            return Ok(());
        }
        let id = self
            .heap_asked(self.arg32(0)?, of_handle, "the heap ID")?
            .id;
        self.cpu.registers.d[0] = u32::from(id);
        Ok(())
    }

    // --- by handle -------------------------------------------------------

    /// `MemHandle MemHandleNew(UInt32 size)`: the address of the chunk's
    /// pointer [measured: case:memory#handle/the pointer is what the handle
    /// holds]; nil of no bytes, as HotSync's Conduit Setup asks for
    /// [measured: case:memzero].
    pub(super) fn mem_handle_new(&mut self) -> Answer {
        // Whose the chunk is, by the program's `SysAppInfoType`, as
        // `MemPtrNew` looks too [read out: Palm III ROM 3.0 +$9F5E, +$99FE].
        self.own_info()?;
        let size = self.arg32(0)?;
        if size == 0 {
            self.cpu.registers.a[0] = 0;
            return Ok(());
        }
        let handle = self.new_handle(DYNAMIC, size)?.unwrap_or(0);
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    /// The steps of `MemHandleNew`'s two searches in the dynamic heap: the
    /// handles' pointers held before the first free, and what is passed to
    /// find its room.
    pub(super) fn handle_new_steps(&self, size: u32) -> (u32, u32, u32, bool) {
        self.handle_steps_in(DYNAMIC, size)
    }

    /// The same in a heap.
    pub(super) fn handle_steps_in(&self, heap: usize, size: u32) -> (u32, u32, u32, bool) {
        let heap = &self.heaps[heap];
        let held = (0..heap.count).take_while(|index| self.read32(heap.handles() + index * 4) != Ok(0)).count();
        let (chunks, small, parted) = heap.passed(size);
        let count = |of: usize| u32::try_from(of).unwrap_or(u32::MAX);
        (count(held), count(chunks), count(small), parted)
    }

    /// The free runs after a handle's chunk, which freeing it makes one
    /// with it, 230 clocks each (`MemHandleFree`, 182 calls of 48 programs,
    /// traced, each within ten).
    pub(super) fn handle_joins(&self, handle: u32) -> f64 {
        let Ok((at, chunk)) = self.handle(handle, "MemHandleFree") else {
            return 0.0;
        };
        let (end, heap) = (chunk.end(at), &self.heaps[DYNAMIC]);
        let limit = heap.limit(end);
        f64::from(heap.holes().iter().filter(|hole| (end..limit).contains(&hole.0)).fold(0, |runs, _| runs + 1))
    }

    /// A chunk by handle in a heap: the handle, or none where there is no
    /// room.
    pub(super) fn new_handle(&mut self, heap: usize, size: u32) -> Result<Option<u32>, Stop> {
        self.new_handle_at(heap, size, true)
    }

    fn new_handle_at(&mut self, heap: usize, size: u32, low: bool) -> Result<Option<u32>, Stop> {
        let base = self.heaps[heap].handles() | HANDLE_BIT;
        let tables = self.heaps[heap].tables.clone();
        let count = self.heaps[heap].count;
        let taken = self.heaps[heap].taken;
        let mut free = (0..count - taken).map(|index| base + index * 4).chain(
            tables
                .iter()
                .flat_map(|&first| (0..TABLE_HANDLES).map(move |index| (first + index * 4) | HANDLE_BIT)),
        );
        let handle = if let Some(handle) = free.find(|handle| self.read32(*handle) == Ok(0)) {
            handle
        } else {
            let Some(table) = self.new_chunk(heap, TABLE_HEADER + TABLE_HANDLES * 4, None) else {
                return Ok(None);
            };
            self.write(table, &[0; (TABLE_HEADER + TABLE_HANDLES * 4) as usize])?;
            // Its room found past the chunks made (PConvPro's nine tables,
            // each within 1,500 clocks: traced).
            if heap == STORAGE_HEAP {
                self.cpu.cycles += 10_300 + 65 * self.heaps[heap].chunks.len() as u64;
            }
            self.heaps[heap].tables.push(table + TABLE_HEADER);
            (table + TABLE_HEADER) | HANDLE_BIT
        };
        let at = self.new_chunk_at(heap, size, Some(handle), low);
        if let Some(at) = at {
            self.write32(handle, at)?;
        }
        Ok(at.map(|_| handle))
    }

    /// The storage heap's pointers a program's own resources hold, one
    /// each: 144 of the first table's are free with a probe's four, and 129
    /// with `PConvPro`'s nineteen [measured: case:handletable; its 130th
    /// record and each fiftieth after, traced].
    pub(super) fn resources_hold(&mut self, resources: usize) {
        let more = u32::try_from(resources.saturating_sub(4)).unwrap_or(u32::MAX);
        let heap = &mut self.heaps[STORAGE_HEAP];
        heap.taken = more.min(heap.count);
    }

    /// Frees a form's chunk, by where it is, and its handle.
    pub(super) fn form_handle(&self, at: u32) -> Result<Option<u32>, Stop> {
        Ok(self.chunk_at(at, "a form")?.handle)
    }

    /// A chunk's lock taken off, answering nothing.
    pub(super) fn unlock_chunk(&mut self, at: u32) -> Answer {
        let chunk = self.chunk_at(at, "a form's unlocking")?;
        self.set_chunk(at, Chunk { locks: chunk.locks.saturating_sub(1), ..chunk })
    }

    pub(super) fn free_form_chunk(&mut self, at: u32) -> Answer {
        let Some(handle) = self.chunk_at(at, "a form deleted")?.handle else {
            return fault(format!("a form at {at:08x} with no handle"));
        };
        self.free_handle(handle)
    }

    /// A program's stack, by its size: a chunk of the dynamic heap by
    /// pointer, from the top, as the reference's stack is in the dynamic
    /// heap [measured: case:heapplace#stack]. Where it ends.
    pub(super) fn new_stack(&mut self, size: u32) -> Result<u32, Stop> {
        let Some(bottom) = self.new_chunk(DYNAMIC, size, None) else {
            return fault(format!("a stack of {size} bytes: no room in the dynamic heap"));
        };
        self.set_owner(bottom, 0)?;
        Ok(bottom + size)
    }

    /// Frees a chunk by its handle, answering nothing.
    pub(super) fn free_handle(&mut self, handle: u32) -> Answer {
        let (at, _) = self.handle(handle, "freeing")?;
        let index = self.heap_of(at).expect("a chunk found is in a heap");
        self.heaps[index].release(at);
        self.in_ledger(index, |ledger| ledger.freed(at));
        self.write32(handle, 0)?;
        self.write_headers(index)
    }

    /// A handle's chunk: where it is and its size.
    pub(super) fn handle_chunk(&self, handle: u32) -> Result<(u32, u32), Stop> {
        if self.resource_pointer(handle).is_some() {
            let at = self.read32(handle)?;
            return Ok((at, self.resource_size_at(at)?.unwrap_or(0)));
        }
        let (at, chunk) = self.handle(handle, "a record's chunk")?;
        Ok((at, chunk.size))
    }

    /// Resizes a chunk by its handle: the error, as `MemHandleResize`'s.
    pub(super) fn resize_handle(&mut self, handle: u32, size: u32) -> Result<u32, Stop> {
        if self.is_own_resource(handle) {
            return self.resize_own_resource(handle, size).map(|()| 0);
        }
        let (at, _) = self.handle(handle, "resizing")?;
        self.resize(at, size, "resizing")
    }

    /// `Err MemHandleFree(MemHandle h)`.
    pub(super) fn mem_handle_free(&mut self) -> Answer {
        self.forget_loose(self.arg32(0)?);
        let (at, _) = self.handle(self.arg32(0)?, "MemHandleFree")?;
        self.free(at, "MemHandleFree")?;
        Ok(())
    }

    /// `UInt32 MemHandleSize(MemHandle h)`: a chunk's size as asked for;
    /// a resource's that `DmGetResource` gave, its bytes [measured:
    /// case:dmsearch, as Galax asks].
    pub(super) fn mem_handle_size(&mut self) -> Answer {
        let handle = self.arg32(0)?;
        if self.got.contains_key(&handle)
            && let Some(size) = self.resource_size_at(self.read32(handle)?)?
        {
            self.cpu.registers.d[0] = size;
            return Ok(());
        }
        self.cpu.registers.d[0] = self.handle_size(handle)?;
        Ok(())
    }

    /// The size a handle's chunk was asked for.
    pub(super) fn handle_size(&self, handle: u32) -> Result<u32, Stop> {
        Ok(self.handle(handle, "MemHandleSize")?.1.size)
    }

    /// `UInt16 MemHandleLockCount(MemHandle h)`: a resource's too, as
    /// `Engine::resource_locks` counts them [measured: case:reslocks].
    pub(super) fn mem_handle_lock_count(&mut self) -> Answer {
        if self.resource_pointer(self.arg32(0)?).is_some() {
            self.cpu.registers.d[0] = self.resource_locks(self.arg32(0)?);
            return Ok(());
        }
        self.cpu.registers.d[0] = self.handle(self.arg32(0)?, "MemHandleLockCount")?.1.locks;
        Ok(())
    }

    /// `MemPtr MemHandleLock(MemHandle h)`. A chunk takes fourteen locks,
    /// and the next is fatal [measured: case:refused].
    pub(super) fn mem_handle_lock(&mut self) -> Answer {
        // A resource's handle: its chunk is not the dynamic heap's; its
        // locks counted [measured: case:reslocks].
        if let Some(at) = self.resource_pointer(self.arg32(0)?) {
            self.lock_resource(self.arg32(0)?, true);
            self.cpu.registers.a[0] = at;
            return Ok(());
        }
        // What is no handle, and nothing on the bus: read as nought, and a
        // fatal error [read out: Palm III ROM 3.0 +$B1BC; measured:
        // case:corpus/databasetaps]; nil too, whose ones at address 0 are
        // no chunk's [measured: case:corpus/zipcodernil].
        if self.arg32(0)? == 0 || NOTHING.contains(&(self.arg32(0)? & palmloom_machine::ADDRESS_MASK)) {
            return fatal("MemoryMgrNew.c", 3970, "Invalid handle");
        }
        let at = self.lock_handle(self.arg32(0)?)?;
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// A handle's chunk locked once more, and where it is.
    pub(super) fn lock_handle(&mut self, handle: u32) -> Result<u32, Stop> {
        if self.resource_pointer(handle).is_some() {
            self.lock_resource(handle, true);
            return self.read32(handle);
        }
        let (at, chunk) = self.handle(handle, "MemHandleLock")?;
        // The fifteenth is one too many, and counted all the same: the
        // next has none [measured: case:refused].
        let locks = (chunk.locks + 1) & 15;
        self.set_chunk(at, Chunk { locks, ..chunk })?;
        if locks == 15 {
            return Err(Stop::Fatal { file: "MemoryMgrNew.c", line: 2773, message: "Chunk over-locked" });
        }
        Ok(at)
    }

    /// `Err MemHandleUnlock(MemHandle h)`.
    pub(super) fn mem_handle_unlock(&mut self) -> Answer {
        if self.resource_pointer(self.arg32(0)?).is_some() {
            self.lock_resource(self.arg32(0)?, false);
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        let (at, _) = self.handle(self.arg32(0)?, "MemHandleUnlock")?;
        self.unlock(at, "MemHandleUnlock")
    }

    /// `Err MemHandleSetOwner(MemHandle h, UInt16 owner)`: the owner's low
    /// four bits kept. The device sets no answer, and what the program had
    /// in D3 is given for one [read out: +$A38A; measured:
    /// case:memflags#set]. The chunks are not freed by owner here, so a
    /// chunk given to the system is only marked, as the Date Book's
    /// alarms' list is [measured: case:datealarmoff, the alarm shown
    /// after].
    pub(super) fn mem_handle_set_owner(&mut self) -> Answer {
        let (handle, owner) = (self.arg32(0)?, self.arg16(4)?);
        if self.resource_pointer(handle).is_none() {
            let (at, _) = self.handle(handle, "MemHandleSetOwner")?;
            self.set_owner(at, owner)?;
        } else if owner != 0 {
            return fault(format!("MemHandleSetOwner of a resource to {owner}: not measured"));
        }
        self.cpu.registers.d[0] = self.cpu.registers.d[3] & 0xFFFF;
        Ok(())
    }

    /// `Err MemPtrSetOwner(MemPtr p, UInt16 owner)`: past 14,
    /// `memErrInvalidParam` [read out: +$9D08; measured:
    /// case:memflags#set pointer].
    pub(super) fn mem_ptr_set_owner(&mut self) -> Answer {
        let (at, owner) = (self.arg32(0)?, self.arg16(4)?);
        self.chunk_at(at, "MemPtrSetOwner")?;
        self.cpu.registers.d[0] = if owner > 14 {
            ERR_INVALID_PARAM
        } else {
            self.set_owner(at, owner)?;
            0
        };
        Ok(())
    }

    /// What a chunk is changed, where it is, its header with it.
    fn set_chunk(&mut self, at: u32, chunk: Chunk) -> Answer {
        self.heap_at(at).chunks.insert(at, chunk);
        self.write_header(at, &chunk)
    }

    pub(super) fn set_owner(&mut self, at: u32, owner: u16) -> Answer {
        let chunk = self.chunk_at(at, "a chunk's owner")?;
        let owner = owner.to_be_bytes()[1] & 0x0F;
        self.set_chunk(at, Chunk { owner, ..chunk })
    }

    /// The chunk asked of, by handle or by pointer, and where it is.
    fn asked_chunk(&self, of_handle: bool, what: &str) -> Result<(u32, Chunk), Stop> {
        let asked = self.arg32(0)?;
        if of_handle {
            return self.handle(asked, what);
        }
        Ok((asked, self.chunk_at(asked, what)?))
    }

    /// `UInt16 MemHandleFlags(MemHandle h)` and `MemPtrFlags`: of a
    /// handle the whole first byte of the chunk's header, the bytes it has
    /// past those asked for with it; of a pointer without them, nought of
    /// any chunk that is not free [read out: +$A072, +$9B20; measured:
    /// case:memflags].
    pub(super) fn mem_chunk_flags(&mut self, of_handle: bool) -> Answer {
        let (_, chunk) = self.asked_chunk(of_handle, "a chunk's flags")?;
        self.cpu.registers.d[0] = if of_handle {
            Chunk::room(chunk.size) - chunk.size + chunk.spare
        } else {
            0
        };
        Ok(())
    }

    /// `UInt16 MemHandleOwner(MemHandle h)` and `MemPtrOwner` [measured:
    /// case:memflags].
    pub(super) fn mem_chunk_owner(&mut self, of_handle: bool) -> Answer {
        let (_, chunk) = self.asked_chunk(of_handle, "a chunk's owner")?;
        self.cpu.registers.d[0] = u32::from(chunk.owner);
        Ok(())
    }

    /// `UInt16 MemHandleCardNo(MemHandle h)` and `MemPtrCardNo`: card 0 of
    /// a record's [measured: case:memflags#card]. The dynamic heap is
    /// below the card's addresses, and asking of its chunks is fatal on
    /// the device, "Invalid Chunk Ptr" [read out: +$9C62].
    pub(super) fn mem_chunk_card(&mut self, of_handle: bool) -> Answer {
        let (at, _) = self.asked_chunk(of_handle, "a chunk's card")?;
        if self.heap_of(at) == Some(DYNAMIC) {
            return fatal("MemoryMgrNew.c", 2021, "Invalid Chunk Ptr");
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err MemHandleResetLock(MemHandle h)` and `MemPtrResetLock`: no
    /// locks left, however many there were [measured:
    /// case:memflags#reset].
    pub(super) fn mem_chunk_reset_lock(&mut self, of_handle: bool) -> Answer {
        let (at, chunk) = self.asked_chunk(of_handle, "a chunk's locks reset")?;
        self.set_chunk(at, Chunk { locks: 0, ..chunk })?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err MemHandleResize(MemHandle h, UInt32 newSize)`.
    pub(super) fn mem_handle_resize(&mut self) -> Answer {
        let (at, _) = self.handle(self.arg32(0)?, "MemHandleResize")?;
        self.cpu.registers.d[0] = self.resize(at, self.arg32(4)?, "MemHandleResize")?;
        // 5,540 where it stays, and some 6,800 more moved (691 calls of
        // seven programs, traced).
        let moved = self.handle(self.arg32(0)?, "MemHandleResize")?.0 != at;
        self.cpu.cycles += if moved { 12_340 } else { 5_540 };
        Ok(())
    }

    /// `Boolean MemHandleDataStorage(MemHandle h)`: a chunk of the dynamic
    /// heap is not storage [measured: case:memory#handle/data storage]; a
    /// record's is [measured: case:datamgr#records/new, in a storage heap].
    pub(super) fn mem_handle_data_storage(&mut self) -> Answer {
        let id = self
            .heap_asked(self.arg32(0)?, true, "MemHandleDataStorage")?
            .id;
        self.cpu.registers.d[0] = u32::from(id != 0);
        Ok(())
    }

    // --- heaps -----------------------------------------------------------

    /// `Err MemSemaphoreReserve(Boolean writeAccess)` and `Err
    /// MemSemaphoreRelease(Boolean writeAccess)`: nothing refused, for
    /// writing or reading, nested; a record written directly while
    /// reserved keeps what was written, and no modification is counted
    /// [measured: case:memsemaphore]. Nothing here keeps a program from
    /// writing a database's memory, reserved or not.
    #[allow(clippy::unnecessary_wraps)]
    pub(super) fn mem_semaphore(&mut self) -> Answer {
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `UInt16 MemNumCards(void)`.
    #[allow(clippy::unnecessary_wraps)]
    pub(super) fn mem_num_cards(&mut self) -> Answer {
        self.cpu.registers.d[0] = 1;
        Ok(())
    }

    /// `UInt16 MemNumHeaps(UInt16 cardNo)`: three on the one card
    /// [measured: case:memory#heap/heaps on card 0].
    pub(super) fn mem_num_heaps(&mut self) -> Answer {
        match self.arg16(0)? {
            0 => self.cpu.registers.d[0] = 3,
            // [measured: case:cardinfo].
            _ => self.cpu.registers.d[0] = 0,
        }
        Ok(())
    }

    /// `Boolean MemHeapDynamic(UInt16 heapID)`: the first heap's only of
    /// the three [measured: case:dynheap].
    pub(super) fn mem_heap_dynamic(&mut self) -> Answer {
        match self.arg16(0)? {
            0 => self.cpu.registers.d[0] = 1,
            // The others', and one there is none of [measured:
            // case:pastends].
            _ => self.cpu.registers.d[0] = 0,
        }
        Ok(())
    }

    /// `UInt32 MemHeapSize(UInt16 heapID)`: the dynamic heap's; the
    /// storage heap's as the reference's is, though PalmLoom's holds less;
    /// the ROM's, as its header says [measured: case:dbdirectory].
    pub(super) fn mem_heap_size(&mut self) -> Answer {
        self.cpu.registers.d[0] = match self.arg16(0)? {
            0 => HEAP_SIZE,
            1 => STORAGE_SIZE,
            2 => self.rom_sizes.1,
            _ => return no_such_heap(),
        };
        Ok(())
    }

    /// `UInt16 MemNumRAMHeaps(UInt16 cardNo)`: the dynamic heap and the
    /// storage heap [measured: case:dbdirectory].
    pub(super) fn mem_num_ram_heaps(&mut self) -> Answer {
        match self.arg16(0)? {
            0 => self.cpu.registers.d[0] = 2,
            // [measured: case:cardinfo].
            _ => self.cpu.registers.d[0] = 0,
        }
        Ok(())
    }

    /// `UInt16 MemDebugMode(void)`: the flags set [measured:
    /// case:hwrcalls].
    pub(super) fn mem_debug_mode(&mut self) -> Answer {
        self.answer_number(i32::from(self.events.small.memory_debugged))
    }

    /// `Err MemSetDebugMode(UInt16 flags)`: kept, and nought answered, the
    /// heaps sound [measured: case:traps38, case:hwrcalls, case:refused].
    /// What the flags would have the system check is not done;
    /// `memDebugModeScrambleOnChange`, which moves the chunks, not
    /// measured.
    pub(super) fn mem_set_debug_mode(&mut self) -> Answer {
        const SCRAMBLE: u16 = 0x0010;
        let flags = self.arg16(0)?;
        if flags & SCRAMBLE != 0 {
            return fault(format!("MemSetDebugMode of {flags:04X}: not measured"));
        }
        self.events.small.memory_debugged = flags;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err MemHeapFreeBytes(UInt16 heapID, UInt32 *freeP, UInt32 *maxP)`
    /// of the storage heap: its free bytes and its largest run of them,
    /// the heap as big as the reference's (`MemHeapSize`) with PalmLoom's
    /// chunks in it, and what the reference's holds besides: the probe's
    /// own database, its bytes as `DmDatabaseSize` gives them, the free
    /// bytes one for one less as it is bigger, and `UNHELD` more, in
    /// which a free run of `HOLE` bytes apart [measured: case:ramheaps, a
    /// copy of the probe a thousand bytes bigger]. Past the reset's
    /// databases what the reference's heap holds of a database made or
    /// deleted is not measured. The other heaps': not measured.
    pub(super) fn mem_heap_free_bytes(&mut self) -> Answer {
        let (free, largest) = match self.arg16(0)? {
            0 => self.dynamic_free_bytes(),
            1 => self.storage_free_bytes(),
            // The ROM's own [measured: case:refused].
            2 => (40_988, 40_980),
            _ => return no_such_heap(),
        };
        self.out32(self.arg32(2)?, free)?;
        self.out32(self.arg32(6)?, largest)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// The same of the storage heap.
    fn storage_free_bytes(&mut self) -> (u32, u32) {
        let more = self.keep_storage_end();
        let after = self.heaps[STORAGE_HEAP].after();
        let runs = self.heaps[STORAGE_HEAP].holes();
        let free: u32 = runs.iter().map(|(from, to)| to - from).sum();
        // The last with what the engine's chunks take of it.
        let size = |&(from, to): &(u32, u32)| to - from + if to == after { more } else { 0 };
        let largest = runs.iter().map(size).max().unwrap_or(0);
        (free + more + UNPLACED, largest)
    }

    /// `MemHeapFreeBytes` of the dynamic heap: its free runs' bytes, their
    /// headers with them, and the largest less its header [read out: Palm
    /// III ROM 3.0 +$9676; measured: case:dynheap3, case:dynheap4].
    pub(super) fn dynamic_free_bytes(&self) -> (u32, u32) {
        let runs = self.heaps[DYNAMIC].holes();
        let free = runs.iter().map(|(from, to)| to - from).sum();
        let largest = runs.iter().map(|(from, to)| (to - from).saturating_sub(HEADER)).max().unwrap_or(0);
        (free, largest)
    }

    /// `Err MemHeapCompact(UInt16 heapID)`: nought, each heap [measured:
    /// case:dynheap]; the dynamic heap's chunks moved (`compact`)
    /// [measured: case:memcalls]. What it moves in the storage heap is not
    /// measured, and nothing is.
    pub(super) fn mem_heap_compact(&mut self) -> Answer {
        let heap = self.arg16(0)?;
        if heap > 2 {
            return no_such_heap();
        }
        if heap == 0 {
            self.compact(DYNAMIC)?;
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `MemPtr MemHeapPtr(UInt16 heapID)`: where each heap begins, the
    /// ROM's as its card's heap list has it [measured: case:heapplace].
    pub(super) fn mem_heap_ptr(&mut self) -> Answer {
        self.cpu.registers.a[0] = match self.arg16(0)? {
            heap @ 0..=1 => self.heaps[usize::from(heap)].base,
            2 => super::CARD | self.rom_sizes.2,
            _ => return no_such_heap(),
        };
        Ok(())
    }

    /// `UInt16 MemHeapID(UInt16 cardNo, UInt16 heapIndex)`: the index's
    /// own [measured: case:dbdirectory], one there is none of too, and of
    /// another card its high bit set [read out: Palm III ROM 3.0 +$950E;
    /// measured: case:pastends].
    pub(super) fn mem_heap_id_of(&mut self) -> Answer {
        let (card, index) = (self.arg16(0)?, u32::from(self.arg16(2)?));
        self.cpu.registers.d[0] = if card == 0 { index } else { index | 0x8000 };
        Ok(())
    }

    /// `Err MemHeapCheck(UInt16 heapID)`: nothing wrong with a heap: what
    /// is here is never corrupt [measured: case:smallcalls].
    pub(super) fn mem_heap_check(&mut self) -> Answer {
        match self.arg16(0)? {
            0..=2 => self.cpu.registers.d[0] = 0,
            _ => return no_such_heap(),
        }
        Ok(())
    }

    /// `UInt16 MemHeapFlags(UInt16 heapID)`: its header's first word [read
    /// out: Palm III ROM 3.0 +$970A]: the ROM's heap's read-only, the
    /// others' none [measured: case:dbdirectory].
    pub(super) fn mem_heap_flags(&mut self) -> Answer {
        self.cpu.registers.d[0] = match self.arg16(0)? {
            0 | 1 => 0,
            2 => 1,
            _ => return no_such_heap(),
        };
        Ok(())
    }

    /// `Err MemCardInfo(UInt16 cardNo, Char *cardNameP, Char *manufNameP,
    /// UInt16 *versionP, UInt32 *crDateP, UInt32 *romSizeP, UInt32
    /// *ramSizeP, UInt32 *freeBytesP)`: the ROM's size and the RAM's, two
    /// megabytes [measured: case:dbdirectory]; the names, version and date
    /// of the ROM's card, and what is free in both of the RAM's heaps
    /// [measured: case:cardinfo].
    pub(super) fn mem_card_info(&mut self) -> Answer {
        if self.arg16(0)? != 0 {
            // [read out: +$C492].
            return fatal("MemoryMgrNew.c", 5689, "Invalid Card #");
        }
        let Some(card) = self.events.small.card.clone() else {
            return fault("MemCardInfo, and no ROM's card to tell of");
        };
        for (at, text) in [(2, card.name), (6, card.maker)] {
            let to = self.arg32(at)?;
            if to != 0 {
                self.write(to, &[text, vec![0]].concat())?;
            }
        }
        let version = self.arg32(10)?;
        if version != 0 {
            self.write16(version, card.version)?;
        }
        self.out32(self.arg32(14)?, card.made)?;
        self.out32(self.arg32(18)?, self.rom_sizes.0)?;
        self.out32(self.arg32(22)?, super::RAM as u32)?;
        let free = self.dynamic_free_bytes().0 + self.storage_free_bytes().0;
        self.out32(self.arg32(26)?, free)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    // --- bytes -----------------------------------------------------------

    /// `Err MemMove(void *dstP, const void *sP, Int32 numBytes)`: as if
    /// through a copy, whichever way they overlap
    /// [measured: case:memory#bytes].
    pub(super) fn mem_move(&mut self) -> Answer {
        let (to, from) = (self.arg32(0)?, self.arg32(4)?);
        let count = usize::try_from(self.arg32(8)? as i32).unwrap_or(0);
        // [measured: case:pastcalls]
        if count == 0 {
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        if to == 0 {
            return fatal("MemoryMgrNew.c", 3215, "MemMove to NULL");
        }
        let from = from & palmloom_machine::ADDRESS_MASK;
        let Some(bytes) = self.machine.memory.bytes(from, count).map(<[u8]>::to_vec) else {
            return fault(format!("MemMove from {from:08x}, which is not RAM"));
        };
        self.write(to, &bytes)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err MemSet(void *dstP, Int32 numBytes, UInt8 value)`: the count
    /// before the value.
    pub(super) fn mem_set(&mut self) -> Answer {
        let to = self.arg32(0)?;
        let count = usize::try_from(self.arg32(4)? as i32).unwrap_or(0);
        // A byte is pushed as a word, and is the first byte of it.
        let value = self.byte(self.cpu.registers.sp() + 8)?;
        if to == 0 && count != 0 {
            // [measured: case:pastcalls]
            return fatal("MemoryMgrNew.c", 3346, "MemSet to NULL");
        }
        self.write(to, &vec![value; count])?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Int16 MemCmp(const void *s1, const void *s2, Int32 numBytes)`: the
    /// difference of the first two bytes that differ, as a byte, never
    /// below nought: `abc` against `abd` is 255
    /// [measured: case:memory#bytes/cmp abc, abd].
    pub(super) fn mem_cmp(&mut self) -> Answer {
        let (one, other) = (self.arg32(0)?, self.arg32(4)?);
        let count = u32::try_from(self.arg32(8)? as i32).unwrap_or(0);
        let mut answer = 0;
        for offset in 0..count {
            let (a, b) = (self.byte(one + offset)?, self.byte(other + offset)?);
            if a != b {
                answer = a.wrapping_sub(b);
                break;
            }
        }
        self.cpu.registers.d[0] = u32::from(answer);
        Ok(())
    }
}
