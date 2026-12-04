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

/// Where the dynamic heap is, and its size as `MemHeapSize` answers
/// [measured: case:memory#heap/heap 0's size]. Where the reference's is has
/// not been measured.
const HEAP: u32 = 0x0001_0000;
const HEAP_SIZE: u32 = 93_056;
/// The handles' pointers, at the heap's start: four bytes each
/// [measured: case:memory#handle apart, the handles].
const HANDLES: u32 = 256;
const FIRST: u32 = HEAP + HANDLES * 4;
const AFTER: u32 = HEAP + HEAP_SIZE;
/// What is before each chunk.
const HEADER: u32 = 8;

/// `memErrChunkLocked`: a chunk that cannot grow where it is and may not
/// move [measured: case:memory#resize/locked, a chunk after it, 6 to 200].
const ERR_CHUNK_LOCKED: u32 = 0x0101;

#[derive(Debug, Clone, Copy)]
struct Chunk {
    /// As it was asked for.
    size: u32,
    locks: u32,
    /// The address of its pointer, where it has a handle.
    handle: Option<u32>,
}

impl Chunk {
    /// The bytes it takes up: an even number, and never none.
    fn room(size: u32) -> u32 {
        size.next_multiple_of(2).max(2)
    }
}

/// The dynamic heap's chunks, by the address of their contents.
#[derive(Debug, Default)]
pub(super) struct Heap {
    chunks: BTreeMap<u32, Chunk>,
}

impl Heap {
    /// The free runs of the heap, lowest first: where each begins and ends.
    fn holes(&self) -> Vec<(u32, u32)> {
        let mut holes = Vec::new();
        let mut from = FIRST;
        for (at, chunk) in &self.chunks {
            if at - HEADER > from {
                holes.push((from, at - HEADER));
            }
            from = at + Chunk::room(chunk.size);
        }
        if AFTER > from {
            holes.push((from, AFTER));
        }
        holes
    }

    /// Finds room for a chunk: from the bottom for one that can move, from
    /// the top for one that cannot.
    fn place(&self, size: u32, movable: bool) -> Option<u32> {
        let needs = HEADER.checked_add(Chunk::room(size))?;
        let holes = self.holes();
        let fits = |hole: &&(u32, u32)| hole.1 - hole.0 >= needs;
        if movable {
            holes.iter().find(fits).map(|hole| hole.0 + HEADER)
        } else {
            holes
                .iter()
                .rev()
                .find(fits)
                .map(|hole| hole.1 - Chunk::room(size))
        }
    }

    /// Where the chunk after this one begins, header and all, or the heap
    /// ends.
    fn limit(&self, at: u32) -> u32 {
        let after = self.chunks.range(at + 1..).next();
        after.map_or(AFTER, |(next, _)| next - HEADER)
    }
}

impl Engine {
    fn chunk_at(&self, at: u32, asked: &str) -> Result<Chunk, Stop> {
        let found = self.heap.chunks.get(&at).copied();
        found.ok_or_else(|| Stop::Fault(format!("{asked} of {at:08x}, which is no chunk")))
    }

    /// The chunk a handle is of: where it is, and what it is.
    fn handle(&self, handle: u32, asked: &str) -> Result<(u32, Chunk), Stop> {
        let table = HEAP..HEAP + HANDLES * 4;
        if !table.contains(&handle) || !handle.is_multiple_of(4) {
            return fault(format!("{asked} of {handle:08x}, which is no handle"));
        }
        let at = self.read32(handle)?;
        let chunk = self.chunk_at(at, asked)?;
        if chunk.handle != Some(handle) {
            return fault(format!("{asked} of {handle:08x}, a handle that is free"));
        }
        Ok((at, chunk))
    }

    fn new_chunk(&mut self, size: u32, handle: Option<u32>) -> Option<u32> {
        let at = self.heap.place(size, handle.is_some())?;
        let chunk = Chunk {
            size,
            locks: 0,
            handle,
        };
        self.heap.chunks.insert(at, chunk);
        Some(at)
    }

    /// Makes a chunk a size. One that cannot grow where it is moves if it
    /// may: if it has a handle and is not locked.
    fn resize(&mut self, at: u32, size: u32, asked: &str) -> Result<u32, Stop> {
        let chunk = self.chunk_at(at, asked)?;
        if size == 0 {
            return fault(format!("{asked} to no bytes: not measured"));
        }
        if at + Chunk::room(size) <= self.heap.limit(at) {
            self.heap.chunks.insert(at, Chunk { size, ..chunk });
            return Ok(0);
        }
        let Some(handle) = chunk.handle.filter(|_| chunk.locks == 0) else {
            return Ok(ERR_CHUNK_LOCKED);
        };
        let Some(bytes) = self
            .machine
            .memory
            .bytes(at, chunk.size as usize)
            .map(<[u8]>::to_vec)
        else {
            return fault("a chunk that is not in RAM");
        };
        self.heap.chunks.remove(&at);
        let Some(to) = self.heap.place(size, true) else {
            self.heap.chunks.insert(at, chunk);
            return fault(format!(
                "{asked}: no room, and what the reference answers is not measured"
            ));
        };
        self.heap.chunks.insert(to, Chunk { size, ..chunk });
        self.write(to, &bytes)?;
        self.write32(handle, to)?;
        Ok(0)
    }

    fn free(&mut self, at: u32, asked: &str) -> Answer {
        let chunk = self.chunk_at(at, asked)?;
        self.heap.chunks.remove(&at);
        if let Some(handle) = chunk.handle {
            self.write32(handle, 0)?;
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    fn unlock(&mut self, at: u32, asked: &str) -> Answer {
        let chunk = self.chunk_at(at, asked)?;
        let Some(locks) = chunk.locks.checked_sub(1) else {
            return fault(format!(
                "{asked} of a chunk that is not locked: not measured"
            ));
        };
        self.heap.chunks.insert(at, Chunk { locks, ..chunk });
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    // --- by pointer ------------------------------------------------------

    /// `MemPtr MemPtrNew(UInt32 size)`: nil where there is no room
    /// [measured: case:memory#heap/a pointer of a million bytes is nil].
    pub(super) fn mem_ptr_new(&mut self) -> Answer {
        let size = self.arg32(0)?;
        if size == 0 {
            return fault("MemPtrNew of no bytes: not measured");
        }
        self.cpu.registers.a[0] = self.new_chunk(size, None).unwrap_or(0);
        Ok(())
    }

    /// `Err MemChunkFree(MemPtr chunkDataP)`, which `MemPtrFree` is.
    pub(super) fn mem_chunk_free(&mut self) -> Answer {
        self.free(self.arg32(0)?, "MemChunkFree")
    }

    /// `UInt32 MemPtrSize(MemPtr p)`: as it was asked for, not as it was
    /// rounded [measured: case:memory#ptr size].
    pub(super) fn mem_ptr_size(&mut self) -> Answer {
        self.cpu.registers.d[0] = self.chunk_at(self.arg32(0)?, "MemPtrSize")?.size;
        Ok(())
    }

    /// `MemHandle MemPtrRecoverHandle(MemPtr p)`. Of a chunk that has no
    /// handle it is a fatal error on the reference, "Not a Handle".
    pub(super) fn mem_ptr_recover_handle(&mut self) -> Answer {
        let at = self.arg32(0)?;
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
        Ok(())
    }

    /// `Err MemPtrUnlock(MemPtr p)`.
    pub(super) fn mem_ptr_unlock(&mut self) -> Answer {
        self.unlock(self.arg32(0)?, "MemPtrUnlock")
    }

    /// `UInt16 MemPtrHeapID(MemPtr p)` and `MemHandleHeapID`: the dynamic
    /// heap is heap 0.
    pub(super) fn mem_heap_id(&mut self, of_handle: bool) -> Answer {
        let asked = self.arg32(0)?;
        if of_handle {
            self.handle(asked, "MemHandleHeapID")?;
        } else {
            self.chunk_at(asked, "MemPtrHeapID")?;
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    // --- by handle -------------------------------------------------------

    /// `MemHandle MemHandleNew(UInt32 size)`: the address of the chunk's
    /// pointer [measured: case:memory#handle/the pointer is what the handle
    /// holds].
    pub(super) fn mem_handle_new(&mut self) -> Answer {
        let size = self.arg32(0)?;
        if size == 0 {
            return fault("MemHandleNew of no bytes: not measured");
        }
        let mut free = (0..HANDLES).map(|index| HEAP + index * 4);
        let Some(handle) = free.find(|handle| self.read32(*handle) == Ok(0)) else {
            return fault("more handles than there are pointers for");
        };
        let at = self.new_chunk(size, Some(handle));
        if let Some(at) = at {
            self.write32(handle, at)?;
        }
        self.cpu.registers.a[0] = at.map_or(0, |_| handle);
        Ok(())
    }

    /// `Err MemHandleFree(MemHandle h)`.
    pub(super) fn mem_handle_free(&mut self) -> Answer {
        let (at, _) = self.handle(self.arg32(0)?, "MemHandleFree")?;
        self.free(at, "MemHandleFree")
    }

    /// `UInt32 MemHandleSize(MemHandle h)`.
    pub(super) fn mem_handle_size(&mut self) -> Answer {
        self.cpu.registers.d[0] = self.handle(self.arg32(0)?, "MemHandleSize")?.1.size;
        Ok(())
    }

    /// `UInt16 MemHandleLockCount(MemHandle h)`.
    pub(super) fn mem_handle_lock_count(&mut self) -> Answer {
        self.cpu.registers.d[0] = self.handle(self.arg32(0)?, "MemHandleLockCount")?.1.locks;
        Ok(())
    }

    /// `MemPtr MemHandleLock(MemHandle h)`. How many locks a chunk takes
    /// is not measured: the documentation says 14, and more is refused
    /// here.
    pub(super) fn mem_handle_lock(&mut self) -> Answer {
        // A resource's handle: its chunk is not the dynamic heap's, and
        // its locks are not counted yet.
        if let Some(at) = self.resource_pointer(self.arg32(0)?) {
            self.cpu.registers.a[0] = at;
            return Ok(());
        }
        let (at, chunk) = self.handle(self.arg32(0)?, "MemHandleLock")?;
        if chunk.locks >= 14 {
            return fault("a chunk locked a fifteenth time: not measured");
        }
        let locks = chunk.locks + 1;
        self.heap.chunks.insert(at, Chunk { locks, ..chunk });
        self.cpu.registers.a[0] = at;
        Ok(())
    }

    /// `Err MemHandleUnlock(MemHandle h)`.
    pub(super) fn mem_handle_unlock(&mut self) -> Answer {
        if self.resource_pointer(self.arg32(0)?).is_some() {
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        let (at, _) = self.handle(self.arg32(0)?, "MemHandleUnlock")?;
        self.unlock(at, "MemHandleUnlock")
    }

    /// `Err MemHandleResize(MemHandle h, UInt32 newSize)`.
    pub(super) fn mem_handle_resize(&mut self) -> Answer {
        let (at, _) = self.handle(self.arg32(0)?, "MemHandleResize")?;
        self.cpu.registers.d[0] = self.resize(at, self.arg32(4)?, "MemHandleResize")?;
        Ok(())
    }

    /// `Boolean MemHandleDataStorage(MemHandle h)`: a chunk of the dynamic
    /// heap is not storage.
    pub(super) fn mem_handle_data_storage(&mut self) -> Answer {
        self.handle(self.arg32(0)?, "MemHandleDataStorage")?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    // --- heaps -----------------------------------------------------------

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

    /// `Boolean MemHeapDynamic(UInt16 heapID)`.
    pub(super) fn mem_heap_dynamic(&mut self) -> Answer {
        match self.arg16(0)? {
            0 => self.cpu.registers.d[0] = 1,
            1 => self.cpu.registers.d[0] = 0,
            heap => return fault(format!("MemHeapDynamic of heap {heap}: not measured")),
        }
        Ok(())
    }

    /// `UInt32 MemHeapSize(UInt16 heapID)`.
    pub(super) fn mem_heap_size(&mut self) -> Answer {
        match self.arg16(0)? {
            0 => self.cpu.registers.d[0] = HEAP_SIZE,
            heap => return fault(format!("MemHeapSize of heap {heap}: not measured")),
        }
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
