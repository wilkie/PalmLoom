//! The Memory Manager, as `memory` recorded it.
//!
//! What agrees with the reference is what a program can ask: sizes, locks,
//! error codes, a handle being the address of its chunk's pointer, chunks
//! by handle made from the bottom of the heap up with eight bytes between
//! them and chunks by pointer from the top down
//! [measured: case:memory#handle apart]. **What is in those eight bytes is
//! not the reference's**: the chunks are kept here, in Rust, and the
//! guest's memory holds only their contents and the handles' pointers. A
//! program that reads a chunk's header finds noughts.

use std::collections::BTreeMap;

use super::{Answer, Engine, Stop, fault};

/// Where the dynamic heap is, as `MemHeapPtr` answers [measured:
/// case:heapplace#heap 0, after the trap table], and its size as
/// `MemHeapSize` answers [measured: case:memory#heap/heap 0's size]: it
/// ends at 0x18000.
const HEAP: u32 = 0x0000_1480;
const HEAP_SIZE: u32 = 93_056;
/// The storage heap the Data Manager's records are in: heap 1, where
/// `MemHeapPtr` says, in the card's addresses, its RAM just after the
/// dynamic heap's [measured: case:heapplace#heap 1]. As much of it as is
/// modelled: the reference's is the rest of the RAM.
const STORAGE: u32 = super::CARD | 0x0001_810E;
const STORAGE_SIZE: u32 = 0x0008_0000;
/// The reference's storage heap's size, as `MemHeapSize` answers
/// [measured: case:dbdirectory].
const REFERENCE_STORAGE_SIZE: u32 = 1_998_578;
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
/// [measured: case:memory#handle apart, the handles], 256 of them in the
/// span they are kept in. The storage heap's table is the span's last
/// 182, 144 of them free as a probe starts, as the reference's are
/// [measured: case:handletable, its 144th record's handle the first of
/// a table made].
const HANDLES: u32 = 256;
const STORAGE_HANDLES: u32 = 182;
/// The dynamic heap's header before its handles' pointers, as Palm OS
/// documents it: its flags, size, first free chunk, and the pointers'
/// count and next table. Not measured. The storage heap's is not
/// modelled: its free bytes are the reference's without one.
const HEAP_HEADER: u32 = 16;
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
const ERR_CHUNK_LOCKED: u32 = 0x0101;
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
}

/// A heap's chunks, by the address of their contents.
#[derive(Debug)]
pub(super) struct Heap {
    id: u16,
    base: u32,
    /// The bytes before its handles' pointers.
    header: u32,
    size: u32,
    /// The pointers of its first table.
    count: u32,
    /// Those of them a program's own resources hold, as it is installed.
    taken: u32,
    chunks: BTreeMap<u32, Chunk>,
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
    let heap = |id, base, header, size, count| Heap {
        id,
        base,
        header,
        size,
        count,
        taken: 0,
        chunks: BTreeMap::new(),
        tables: Vec::new(),
        directory: None,
    };
    let unused = (HANDLES - STORAGE_HANDLES) * 4;
    [
        heap(0, HEAP, HEAP_HEADER, HEAP_SIZE, HANDLES),
        heap(1, STORAGE, unused, STORAGE_SIZE, STORAGE_HANDLES),
    ]
}

/// A run of the dynamic heap as the reference's allocator has it, its
/// bytes with its header: free; a chunk made since the program started,
/// by its address and whether it is one not to move; or the system's.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum ReferenceRun {
    Free(u32),
    Made(u32, u32, bool),
    System,
}

/// What a program has done to the dynamic heap since it started, by a
/// trap: a chunk made not to move, by its address, and its size; one made
/// to move, by its handle; one freed; or another change.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum HeapStep {
    Fixed(u32, u32),
    Movable(u32, u32),
    Freed(u32),
    Other,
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
        self.base + self.size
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
        let mut from = self.first();
        for (at, chunk) in &self.chunks {
            if at - HEADER > from {
                holes.push((from, at - HEADER));
            }
            from = at + Chunk::room(chunk.size) + chunk.spare;
        }
        if self.after() > from {
            holes.push((from, self.after()));
        }
        holes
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
        let room_there = if room < had { had } else { self.limit(at) - at };
        if room > room_there {
            return false;
        }
        let over = room_there - room;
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
        let chunk = self.chunks.remove(&at)?;
        self.chunks.insert(to, Chunk { size, spare, ..chunk });
        Some(to)
    }

    /// Where the chunk after this one begins, header and all, or the heap
    /// ends.
    fn limit(&self, at: u32) -> u32 {
        let after = self.chunks.range(at + 1..).next();
        after.map_or(self.after(), |(next, _)| next - HEADER)
    }
}

impl Engine {
    /// The index of the heap an address is in.
    fn heap_of(&self, address: u32) -> Option<usize> {
        self.heaps.iter().position(|heap| heap.contains(address))
    }

    fn heap_at(&mut self, at: u32) -> &mut Heap {
        let index = self.heap_of(at).expect("a chunk found is in a heap");
        &mut self.heaps[index]
    }

    fn chunk_at(&self, at: u32, asked: &str) -> Result<Chunk, Stop> {
        let heap = self.heap_of(at).map(|index| &self.heaps[index]);
        let found = heap.and_then(|heap| heap.chunks.get(&at).copied());
        found.ok_or_else(|| Stop::Fault(format!("{asked} of {at:08x}, which is no chunk")))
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
        let (at, spare) = self.heaps[heap].place(size, handle.is_some(), MADE_KEPT)?;
        let chunk = Chunk {
            size,
            locks: 0,
            handle,
            spare,
            owner: OWNER,
        };
        self.heaps[heap].chunks.insert(at, chunk);
        Some(at)
    }

    /// Makes a chunk a size. One that cannot grow where it is moves if it
    /// may: if it has a handle and is not locked. No bytes is a size as
    /// another, the handle's still locking to a pointer [measured:
    /// case:memresize].
    fn resize(&mut self, at: u32, size: u32, asked: &str) -> Result<u32, Stop> {
        let chunk = self.chunk_at(at, asked)?;
        if self.heap_at(at).resize_here(at, size) {
            return Ok(0);
        }
        let Some(handle) = chunk.handle.filter(|_| chunk.locks == 0) else {
            return Ok(ERR_CHUNK_LOCKED);
        };
        let Some(bytes) = self
            .machine
            .memory
            .bytes(at & palmloom_machine::ADDRESS_MASK, chunk.size as usize)
            .map(<[u8]>::to_vec)
        else {
            return fault("a chunk that is not in RAM");
        };
        // The first run it fits, it held where it is as it is looked for
        // [read out: +$B9D8].
        let heap = self.heap_at(at);
        let Some((to, spare)) = heap.place(size, true, RESIZE_KEPT) else {
            return fault(format!(
                "{asked}: no room, and what the reference answers is not measured"
            ));
        };
        heap.chunks.remove(&at);
        self.heap_at(to).chunks.insert(to, Chunk { size, spare, ..chunk });
        self.write(to, &bytes)?;
        self.write32(handle, to)?;
        Ok(0)
    }

    pub(super) fn free(&mut self, at: u32, asked: &str) -> Answer {
        let chunk = self.chunk_at(at, asked)?;
        self.heap_at(at).chunks.remove(&at);
        if let Some(handle) = chunk.handle {
            self.write32(handle, 0)?;
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// A handle's chunk unlocked once.
    pub(super) fn unlock_handle(&mut self, handle: u32) -> Answer {
        let (at, _) = self.handle_chunk(handle)?;
        self.unlock(at, "an unlock")
    }

    fn unlock(&mut self, at: u32, asked: &str) -> Answer {
        let chunk = self.chunk_at(at, asked)?;
        let Some(locks) = chunk.locks.checked_sub(1) else {
            return fault(format!(
                "{asked} of a chunk that is not locked: not measured"
            ));
        };
        self.heap_at(at).chunks.insert(at, Chunk { locks, ..chunk });
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    // --- by pointer ------------------------------------------------------

    /// `MemPtr MemPtrNew(UInt32 size)`: nil where there is no room
    /// [measured: case:memory#heap/a pointer of a million bytes is nil];
    /// nil of no bytes [measured: case:memzero].
    pub(super) fn mem_ptr_new(&mut self) -> Answer {
        let size = self.arg32(0)?;
        if size == 0 {
            self.cpu.registers.a[0] = 0;
            return Ok(());
        }
        let at = self.new_chunk(DYNAMIC, size, None).unwrap_or(0);
        if at != 0 {
            self.heap_steps.push(HeapStep::Fixed(at, size));
        }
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
            heap.chunks.insert(at, held);
            if RUNS.get(index + 1) == Some(&42) {
                heap.directory = Some(at);
            }
            from = at + BETWEEN;
        }
    }

    /// A chunk the storage heap holds for a database's header, made the
    /// first it fits from the bottom [measured: case:storageholes, the run
    /// of 138 left 50]; none where there is no room.
    pub(super) fn new_header_chunk(&mut self, size: u32) -> Option<u32> {
        let heap = &mut self.heaps[STORAGE_HEAP];
        let (at, spare) = heap.place(size, true, MADE_KEPT)?;
        let chunk = Chunk {
            size,
            locks: 1,
            handle: None,
            spare,
            owner: OWNER,
        };
        heap.chunks.insert(at, chunk);
        Some(at)
    }

    /// A chunk of the storage heap's held without a handle made a size:
    /// where it is after. None where there is no room.
    pub(super) fn resize_storage_held(&mut self, at: u32, size: u32) -> Option<u32> {
        let heap = &mut self.heaps[STORAGE_HEAP];
        if heap.chunks.get(&at)?.size == size {
            return Some(at);
        }
        heap.resize_held(at, size)
    }

    /// A chunk of the storage heap's held without a handle freed.
    pub(super) fn free_storage_held(&mut self, at: u32) {
        self.heaps[STORAGE_HEAP].chunks.remove(&at);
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
        Ok(())
    }

    /// `MemPtr MemChunkNew(UInt16 heapID, UInt32 size, UInt16 attr)`, in the
    /// dynamic heap or the storage heap: one not to move where its
    /// attributes say so, its pointer; else one to move, its handle [read
    /// out: +$992E]. None of no bytes or more than 65,505 [read out:
    /// +$B32E]. Other attributes, an owner among them, are not measured.
    pub(super) fn mem_chunk_new(&mut self) -> Answer {
        const NOT_MOVABLE: u16 = 0x0200;
        let (heap, size, attr) = (self.arg16(0)?, self.arg32(2)?, self.arg16(6)?);
        let heap = match heap {
            0 => DYNAMIC,
            1 => STORAGE_HEAP,
            _ => return fault(format!("MemChunkNew in heap {heap}: not measured")),
        };
        if attr & !NOT_MOVABLE != 0 {
            return fault(format!("MemChunkNew of attributes {attr:04x}: not measured"));
        }
        if size == 0 || size > 65_505 {
            self.cpu.registers.a[0] = 0;
            return Ok(());
        }
        let at = if attr & NOT_MOVABLE != 0 {
            let at = self.new_chunk(heap, size, None).unwrap_or(0);
            if heap == DYNAMIC && at != 0 {
                self.heap_steps.push(HeapStep::Fixed(at, size));
            }
            at
        } else {
            let handle = self.new_handle(heap, size)?.unwrap_or(0);
            if heap == DYNAMIC && handle != 0 {
                self.heap_steps.push(HeapStep::Movable(handle, size));
            }
            handle
        };
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// `Err MemChunkFree(MemPtr chunkDataP)`, which `MemPtrFree` is.
    pub(super) fn mem_chunk_free(&mut self) -> Answer {
        let at = self.arg32(0)?;
        self.free(at, "MemChunkFree")?;
        self.heap_steps.push(HeapStep::Freed(at));
        Ok(())
    }

    /// `Err MemHeapFreeByOwnerID(UInt16 heapID, UInt16 ownerID)`: every
    /// chunk of the dynamic heap's of that owner freed, locked or not
    /// [read out: Palm III ROM 3.0 +$9838; measured: case:v10calls]. The
    /// storage heap's, not measured.
    pub(super) fn mem_heap_free_by_owner_id(&mut self) -> Answer {
        let (heap, owner) = (self.arg16(0)?, self.arg16(2)?);
        if heap != 0 {
            return fault(format!("MemHeapFreeByOwnerID of heap {heap}: not measured"));
        }
        let freed: Vec<u32> = self.heaps[DYNAMIC]
            .chunks
            .iter()
            .filter(|(_, chunk)| u16::from(chunk.owner) == owner)
            .map(|(&at, _)| at)
            .collect();
        for at in freed {
            self.free(at, "MemHeapFreeByOwnerID")?;
            self.heap_steps.push(HeapStep::Freed(at));
        }
        self.with_arguments(&heap.to_be_bytes(), Self::mem_heap_compact)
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
                return fault(format!("MemPtrRecoverHandle of {at:08x}, a ROM's resource: Not a Handle, fatal on the reference"));
            }
            self.cpu.registers.a[0] = handle;
            return Ok(());
        }
        match self.chunk_at(at, "MemPtrRecoverHandle")?.handle {
            Some(handle) => {
                self.cpu.registers.a[0] = handle;
                Ok(())
            }
            None => fault(format!(
                "MemPtrRecoverHandle of {at:08x}: Not a Handle, fatal on the reference"
            )),
        }
    }

    /// `Err MemPtrResize(MemPtr p, UInt32 newSize)`.
    pub(super) fn mem_ptr_resize(&mut self) -> Answer {
        self.cpu.registers.d[0] = self.resize(self.arg32(0)?, self.arg32(4)?, "MemPtrResize")?;
        self.heap_steps.push(HeapStep::Other);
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
        let size = self.arg32(0)?;
        if size == 0 {
            self.cpu.registers.a[0] = 0;
            return Ok(());
        }
        let handle = self.new_handle(DYNAMIC, size)?.unwrap_or(0);
        if handle != 0 {
            self.heap_steps.push(HeapStep::Movable(handle, size));
        }
        self.cpu.registers.a[0] = handle;
        Ok(())
    }

    /// A chunk by handle in a heap: the handle, or none where there is no
    /// room.
    pub(super) fn new_handle(&mut self, heap: usize, size: u32) -> Result<Option<u32>, Stop> {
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
        let at = self.new_chunk(heap, size, Some(handle));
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
        Ok(bottom + size)
    }

    /// Frees a chunk by its handle, answering nothing.
    pub(super) fn free_handle(&mut self, handle: u32) -> Answer {
        let (at, _) = self.handle(handle, "freeing")?;
        self.heap_at(at).chunks.remove(&at);
        self.write32(handle, 0)
    }

    /// A handle's chunk: where it is and its size.
    pub(super) fn handle_chunk(&self, handle: u32) -> Result<(u32, u32), Stop> {
        let (at, chunk) = self.handle(handle, "a record's chunk")?;
        Ok((at, chunk.size))
    }

    /// Resizes a chunk by its handle: the error, as `MemHandleResize`'s.
    pub(super) fn resize_handle(&mut self, handle: u32, size: u32) -> Result<u32, Stop> {
        let (at, _) = self.handle(handle, "resizing")?;
        self.resize(at, size, "resizing")
    }

    /// `Err MemHandleFree(MemHandle h)`.
    pub(super) fn mem_handle_free(&mut self) -> Answer {
        self.forget_loose(self.arg32(0)?);
        let (at, _) = self.handle(self.arg32(0)?, "MemHandleFree")?;
        self.free(at, "MemHandleFree")?;
        self.heap_steps.push(HeapStep::Freed(self.arg32(0)?));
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

    /// `MemPtr MemHandleLock(MemHandle h)`. How many locks a chunk takes
    /// is not measured: the documentation says 14, and more is refused
    /// here.
    pub(super) fn mem_handle_lock(&mut self) -> Answer {
        // A resource's handle: its chunk is not the dynamic heap's; its
        // locks counted [measured: case:reslocks].
        if let Some(at) = self.resource_pointer(self.arg32(0)?) {
            self.lock_resource(self.arg32(0)?, true);
            self.cpu.registers.a[0] = at;
            return Ok(());
        }
        let at = self.lock_handle(self.arg32(0)?)?;
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// A handle's chunk locked once more, and where it is.
    pub(super) fn lock_handle(&mut self, handle: u32) -> Result<u32, Stop> {
        let (at, chunk) = self.handle(handle, "MemHandleLock")?;
        if chunk.locks >= 14 {
            return fault("a chunk locked a fifteenth time: not measured");
        }
        let locks = chunk.locks + 1;
        self.heap_at(at).chunks.insert(at, Chunk { locks, ..chunk });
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

    fn set_owner(&mut self, at: u32, owner: u16) -> Answer {
        let chunk = self.chunk_at(at, "a chunk's owner")?;
        let owner = owner.to_be_bytes()[1] & 0x0F;
        self.heap_at(at).chunks.insert(at, Chunk { owner, ..chunk });
        Ok(())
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
            return fault("the card of a chunk of the dynamic heap: Invalid Chunk Ptr, fatal on the reference");
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err MemHandleResetLock(MemHandle h)` and `MemPtrResetLock`: no
    /// locks left, however many there were [measured:
    /// case:memflags#reset].
    pub(super) fn mem_chunk_reset_lock(&mut self, of_handle: bool) -> Answer {
        let (at, chunk) = self.asked_chunk(of_handle, "a chunk's locks reset")?;
        self.heap_at(at).chunks.insert(at, Chunk { locks: 0, ..chunk });
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err MemHandleResize(MemHandle h, UInt32 newSize)`.
    pub(super) fn mem_handle_resize(&mut self) -> Answer {
        let (at, _) = self.handle(self.arg32(0)?, "MemHandleResize")?;
        self.cpu.registers.d[0] = self.resize(at, self.arg32(4)?, "MemHandleResize")?;
        self.heap_steps.push(HeapStep::Other);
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
            card => return fault(format!("MemNumHeaps of card {card}: not measured")),
        }
        Ok(())
    }

    /// `Boolean MemHeapDynamic(UInt16 heapID)`: the first heap's only of
    /// the three [measured: case:dynheap].
    pub(super) fn mem_heap_dynamic(&mut self) -> Answer {
        match self.arg16(0)? {
            0 => self.cpu.registers.d[0] = 1,
            1 | 2 => self.cpu.registers.d[0] = 0,
            heap => return fault(format!("MemHeapDynamic of heap {heap}: not measured")),
        }
        Ok(())
    }

    /// `UInt32 MemHeapSize(UInt16 heapID)`: the dynamic heap's; the
    /// storage heap's as the reference's is, though PalmLoom's holds less;
    /// the ROM's, as its header says [measured: case:dbdirectory].
    pub(super) fn mem_heap_size(&mut self) -> Answer {
        self.cpu.registers.d[0] = match self.arg16(0)? {
            0 => HEAP_SIZE,
            1 => REFERENCE_STORAGE_SIZE,
            2 => self.rom_sizes.1,
            heap => return fault(format!("MemHeapSize of heap {heap}: no such heap")),
        };
        Ok(())
    }

    /// `UInt16 MemNumRAMHeaps(UInt16 cardNo)`: the dynamic heap and the
    /// storage heap [measured: case:dbdirectory].
    pub(super) fn mem_num_ram_heaps(&mut self) -> Answer {
        match self.arg16(0)? {
            0 => self.cpu.registers.d[0] = 2,
            card => return fault(format!("MemNumRAMHeaps of card {card}: there is one card")),
        }
        Ok(())
    }

    /// `UInt16 MemDebugMode(void)`: the flags set [measured:
    /// case:hwrcalls].
    pub(super) fn mem_debug_mode(&mut self) -> Answer {
        self.answer_number(i32::from(self.events.small.memory_checked))
    }

    /// `Err MemSetDebugMode(UInt16 flags)`: none set, nought answered
    /// [measured: case:traps38]; `memDebugModeCheckOnChange` set, which
    /// checks the heaps, kept and no more [measured: case:hwrcalls]. Other
    /// flags, not measured.
    pub(super) fn mem_set_debug_mode(&mut self) -> Answer {
        let flags = self.arg16(0)?;
        if flags > 1 {
            return fault(format!("MemSetDebugMode of {flags:04X}: not measured"));
        }
        self.events.small.memory_checked = flags == 1;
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
        let heap = self.arg16(0)?;
        if heap == 0 {
            return self.dynamic_free_bytes();
        }
        if heap != 1 {
            return fault(format!("MemHeapFreeBytes of heap {heap}: not measured"));
        }
        let own = self.own_database_size() + UNHELD + self.header_bytes();
        let more = REFERENCE_STORAGE_SIZE - STORAGE_SIZE - own;
        let holes = self.heaps[STORAGE_HEAP].holes();
        let mut free: u32 = holes.iter().map(|(from, to)| to - from).sum();
        free += more + UNPLACED;
        let last = holes.last().filter(|(_, to)| *to == self.heaps[STORAGE_HEAP].after());
        let largest = holes
            .iter()
            .map(|(from, to)| to - from)
            .chain(last.map(|(from, to)| to - from + more))
            .chain([more])
            .max()
            .unwrap_or(more);
        self.out32(self.arg32(2)?, free)?;
        self.out32(self.arg32(6)?, largest)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// The dynamic heap's chunks, by count and bytes.
    pub(super) fn dynamic_made(&self) -> (usize, u32) {
        let chunks = &self.heaps[DYNAMIC].chunks;
        (chunks.len(), chunks.values().map(|chunk| chunk.size).sum())
    }

    /// `MemHeapFreeBytes` of the dynamic heap: its free bytes and largest
    /// run as the reference's allocator has them, the program's own chunks
    /// since it started taken from and given back to the runs it finds
    /// (`ReferenceRun`, `reference_runs`).
    fn dynamic_free_bytes(&mut self) -> Answer {
        let runs = self.reference_runs()?;
        let free: u32 = runs.iter().map(|run| if let ReferenceRun::Free(bytes) = run { *bytes } else { 0 }).sum();
        let largest = runs
            .iter()
            .filter_map(|run| if let ReferenceRun::Free(bytes) = run { Some(bytes.saturating_sub(8)) } else { None })
            .max()
            .unwrap_or(0);
        self.out32(self.arg32(2)?, free)?;
        self.out32(self.arg32(6)?, largest)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// The dynamic heap's runs as the reference's allocator has them now,
    /// from its bottom to its top.
    ///
    /// A program finds, its stack of 4096 bytes made, four free runs apart,
    /// of 69,678, 3,728, 44 and 24 bytes from the bottom up, each its
    /// chunk's header of 8 with it: `MemHeapFreeBytes` counts those bytes
    /// free, and the largest run 8 less (each run taken whole by
    /// `MemPtrNew` in turn, 73,166 free first thing with globals of 300
    /// [measured: case:dynheap4]). A chunk is 8 bytes and its size made
    /// even. One not to move, its globals' first and then `MemPtrNew`'s, is
    /// taken from the top end of the first run from the top it fits, and
    /// one to move, `MemHandleNew`'s, from the bottom end of the first from
    /// the bottom; what is left of the run stays one where it is 14 bytes
    /// or more, and is the chunk's where it is 8 or less. Freed, a chunk
    /// not to move is a run of its own, not one with a run beside it
    /// [measured: case:dynheap3, `MemPtrNew` of 1, 2, 3, 100 and 14,848 and
    /// `MemHandleNew` of 10, and two freed]. A run left of 10 or 12 bytes, a
    /// chunk resized, a handle freed, another stack, and the system's own
    /// chunks made since: not measured.
    fn reference_runs(&self) -> Result<Vec<ReferenceRun>, Stop> {
        use ReferenceRun::{Free, Made, System};
        let Some((globals, made)) = self.started else {
            return fault("MemHeapFreeBytes of heap 0 without a program started: not measured");
        };
        if self.stack_size != 4096 {
            return fault("MemHeapFreeBytes of heap 0, a stack not of 4096 bytes: not measured");
        }
        let mut live: Vec<(u32, u32)> = Vec::new();
        for step in &self.heap_steps {
            match *step {
                HeapStep::Fixed(at, size) | HeapStep::Movable(at, size) => live.push((at, size)),
                HeapStep::Freed(at) => live.retain(|&(chunk, _)| chunk != at),
                HeapStep::Other => return fault("MemHeapFreeBytes of heap 0 after a chunk resized or a handle freed: not measured"),
            }
        }
        let (count, bytes) = self.dynamic_made();
        if (count, bytes) != (made.0 + live.len(), made.1 + live.iter().map(|&(_, size)| size).sum::<u32>()) {
            return fault("MemHeapFreeBytes of heap 0 after the system made chunks of its own: not measured");
        }
        let chunk = |size: u32| 8 + size + size % 2;
        let mut runs = vec![Free(69_678), System, Free(3_728), System, Free(44), System, Free(24)];
        let place = |runs: &mut Vec<ReferenceRun>, at: u32, size: u32, fixed: bool| -> Result<(), Stop> {
            let needed = chunk(size);
            let order: Vec<usize> = if fixed { (0..runs.len()).rev().collect() } else { (0..runs.len()).collect() };
            let Some(index) = order.into_iter().find(|&index| matches!(runs[index], Free(bytes) if bytes >= needed)) else {
                return fault("MemHeapFreeBytes of heap 0, a chunk no run holds: not measured");
            };
            let Free(bytes) = runs[index] else { unreachable!() };
            let left = bytes - needed;
            match left {
                ..=8 => runs[index] = Made(at, bytes, fixed),
                14.. if fixed => runs.splice(index..=index, [Free(left), Made(at, needed, true)]).for_each(drop),
                14.. => runs.splice(index..=index, [Made(at, needed, false), Free(left)]).for_each(drop),
                _ => return fault(format!("MemHeapFreeBytes of heap 0, a run left of {left} bytes: not measured")),
            }
            Ok(())
        };
        place(&mut runs, 0, globals, true)?;
        for step in &self.heap_steps {
            match *step {
                HeapStep::Fixed(at, size) => place(&mut runs, at, size, true)?,
                HeapStep::Movable(at, size) => place(&mut runs, at, size, false)?,
                HeapStep::Freed(at) => {
                    let Some(index) = runs.iter().position(|run| matches!(run, Made(chunk, _, _) if *chunk == at)) else {
                        continue;
                    };
                    match runs[index] {
                        Made(_, bytes, true) => runs[index] = Free(bytes),
                        _ => return fault("MemHeapFreeBytes of heap 0 after a handle freed: not measured"),
                    }
                }
                HeapStep::Other => {}
            }
        }
        Ok(runs)
    }

    /// `Err MemHeapCompact(UInt16 heapID)`: nought, each heap [measured:
    /// case:dynheap]. The reference moves an unlocked handle down past a
    /// chunk freed before it (a scout); PalmLoom moves nothing, its
    /// addresses never the reference's.
    pub(super) fn mem_heap_compact(&mut self) -> Answer {
        let heap = self.arg16(0)?;
        if heap > 2 {
            return fault(format!("MemHeapCompact of heap {heap}: not measured"));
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
            heap => return fault(format!("MemHeapPtr of heap {heap}: no such heap")),
        };
        Ok(())
    }

    /// `UInt16 MemHeapID(UInt16 cardNo, UInt16 heapIndex)`: the index's
    /// own, of the three [measured: case:dbdirectory].
    pub(super) fn mem_heap_id_of(&mut self) -> Answer {
        match (self.arg16(0)?, self.arg16(2)?) {
            (0, index @ 0..=2) => self.cpu.registers.d[0] = u32::from(index),
            (card, index) => {
                return fault(format!("MemHeapID of card {card}'s heap {index}: not measured"));
            }
        }
        Ok(())
    }

    /// `Err MemHeapCheck(UInt16 heapID)`: nothing wrong with a heap: what
    /// is here is never corrupt [measured: case:smallcalls].
    pub(super) fn mem_heap_check(&mut self) -> Answer {
        match self.arg16(0)? {
            0..=2 => self.cpu.registers.d[0] = 0,
            heap => return fault(format!("MemHeapCheck of heap {heap}: not measured")),
        }
        Ok(())
    }

    /// `UInt16 MemHeapFlags(UInt16 heapID)`: the ROM's heap's read-only,
    /// the others' not [measured: case:dbdirectory]. The other flags are
    /// not measured: PalmLoom answers none.
    pub(super) fn mem_heap_flags(&mut self) -> Answer {
        self.cpu.registers.d[0] = match self.arg16(0)? {
            0 | 1 => 0,
            2 => 1,
            heap => return fault(format!("MemHeapFlags of heap {heap}: no such heap")),
        };
        Ok(())
    }

    /// `Err MemCardInfo(UInt16 cardNo, Char *cardNameP, Char *manufNameP,
    /// UInt16 *versionP, UInt32 *crDateP, UInt32 *romSizeP, UInt32
    /// *ramSizeP, UInt32 *freeBytesP)`: the ROM's size and the RAM's, two
    /// megabytes [measured: case:dbdirectory]. The rest is not measured.
    pub(super) fn mem_card_info(&mut self) -> Answer {
        if self.arg16(0)? != 0 {
            return fault("MemCardInfo of a card not the first: there is one card");
        }
        for (at, what) in [(2, "name"), (6, "manufacturer"), (10, "version"), (14, "date"), (26, "free bytes")] {
            if self.arg32(at)? != 0 {
                return fault(format!("MemCardInfo's {what}: not measured"));
            }
        }
        self.out32(self.arg32(18)?, self.rom_sizes.0)?;
        self.out32(self.arg32(22)?, super::RAM as u32)?;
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
