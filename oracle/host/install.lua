-- The installer: databases put on the device a resource or a record at a
-- time, as a HotSync would put them, for those DmCreateDatabaseFromImage
-- cannot take: a program over the 64 KB a chunk can hold, and the files
-- of its own beside it. record.lua runs it in place of the injection's
-- DmCreateDatabaseFromImage when PALMLOOM_LAUNCH is "install".
--
-- It is 68000 machine code made here, run from an address nothing is
-- mapped to: the bytes it copies are served beside it, there, and DmWrite
-- reads them as it would any. For each database:
--
--     DmCreateDatabase, DmFindDatabase and DmOpenDatabase;
--     each resource, DmNewResource, MemHandleLock, DmWrite,
--     MemHandleUnlock and DmReleaseResource;
--     each record, DmNewRecord, the same, DmReleaseRecord, and
--     DmSetRecordInfo with its attributes and unique ID;
--     an application or sort information block, DmNewHandle, the same,
--     and MemHandleToLocalID;
--     DmSetDatabaseInfo with its attributes, version and blocks, and
--     DmCloseDatabase.
--
-- An entry of no bytes cannot be made, and is left out, and said so.
--
-- Then the first is found, for the launch, a tick's edge waited for, and
-- TimGetTicks reported:
-- the tick it is launched at depends on how much was put on the device,
-- not as a probe injected, which a replay cannot know but from this.

local TRAP = {
  MemChunkFree = 0xA012,
  MemPtrNew = 0xA013,
  MemHandleToLocalID = 0xA020,
  MemHandleLock = 0xA021,
  MemHandleUnlock = 0xA022,
  DmCreateDatabase = 0xA041,
  DmFindDatabase = 0xA045,
  DmSetDatabaseInfo = 0xA047,
  DmOpenDatabase = 0xA049,
  DmCloseDatabase = 0xA04A,
  DmSetRecordInfo = 0xA051,
  DmNewRecord = 0xA055,
  DmNewHandle = 0xA059,
  DmReleaseRecord = 0xA05E,
  DmReleaseResource = 0xA061,
  DmNewResource = 0xA06C,
  DmWrite = 0xA076,
  TimGetTicks = 0xA0F7,
}

local function u16(s, at) return (s:byte(at + 1) << 8) | s:byte(at + 2) end
local function u32(s, at) return (u16(s, at) << 16) | u16(s, at + 2) end
local function hi(x) return (x >> 16) & 0xFFFF end
local function lo(x) return x & 0xFFFF end

-- A database's image read: its header, and its entries with their bytes.
local function parse(image)
  assert(#image >= 78, "a database's image is 78 bytes at least")
  local db = {
    name = image:sub(1, 32):match("^[^%z]*"),
    attributes = u16(image, 32),
    version = u16(image, 34),
    app_info = u32(image, 52),
    sort_info = u32(image, 56),
    type = u32(image, 60),
    creator = u32(image, 64),
    entries = {},
  }
  db.resources = db.attributes & 0x0001 ~= 0
  local count = u16(image, 76)
  local size = db.resources and 10 or 8
  local offsets = {}
  for index = 0, count - 1 do
    local at = 78 + index * size
    local entry = {}
    if db.resources then
      entry.type, entry.id, entry.offset = u32(image, at), u16(image, at + 4), u32(image, at + 6)
    else
      entry.offset = u32(image, at)
      entry.attributes = image:byte(at + 5)
      entry.unique = (image:byte(at + 6) << 16) | u16(image, at + 6)
    end
    db.entries[#db.entries + 1] = entry
    offsets[#offsets + 1] = entry.offset
  end
  -- Each part runs to the next that begins after it, or to the end.
  local starts = { #image }
  for _, at in ipairs(offsets) do starts[#starts + 1] = at end
  if db.app_info ~= 0 then starts[#starts + 1] = db.app_info end
  if db.sort_info ~= 0 then starts[#starts + 1] = db.sort_info end
  local function after(at)
    local best = #image
    for _, start in ipairs(starts) do
      if start > at and start < best then best = start end
    end
    return best
  end
  for _, entry in ipairs(db.entries) do
    entry.bytes = image:sub(entry.offset + 1, after(entry.offset))
  end
  if db.app_info ~= 0 then db.app_info_bytes = image:sub(db.app_info + 1, after(db.app_info)) end
  if db.sort_info ~= 0 then db.sort_info_bytes = image:sub(db.sort_info + 1, after(db.sort_info)) end
  return db
end

-- The code and what it reads, for images in the order they are put on
-- the device, the first to be launched: { code = words, served = bytes }
-- at the addresses code_at and served_at; then a jump to `done`.
return function(images, code_at, served_at, report, done, log)
  local code, served = {}, {}
  local served_length = 0
  local function emit(...)
    for _, word in ipairs({ ... }) do code[#code + 1] = word end
  end
  local function trap(selector) emit(0x4E4F, selector) end
  local function long(x) return hi(x), lo(x) end
  -- Bytes served at an even address, which is answered.
  local function serve(bytes)
    if served_length % 2 == 1 then
      served[#served + 1] = "\0"
      served_length = served_length + 1
    end
    local at = served_at + served_length
    served[#served + 1] = bytes
    served_length = served_length + #bytes
    return at
  end

  -- a2 the scratch, a3 the open database, a4 the handle, d3 its LocalID.
  emit(0x48E7, 0x1F38)                        -- movem.l d3-d7/a2-a4,-(sp)
  emit(0x2F3C, long(32))                      -- move.l #32,-(sp)
  trap(TRAP.MemPtrNew)
  emit(0x588F)                                -- addq.l #4,sp
  emit(0x23C8, long(report.chunk))            -- move.l a0,(chunk).l: begun
  emit(0x2448)                                -- movea.l a0,a2

  -- The handle in a4 locked, the bytes written into it, and unlocked.
  local function fill(bytes)
    local source = serve(bytes)
    emit(0x2F0C)                              -- move.l a4,-(sp)
    trap(TRAP.MemHandleLock)                  -- a0 = where it is
    emit(0x588F)
    emit(0x2F3C, long(#bytes))                -- move.l #bytes,-(sp)
    emit(0x4879, long(source))                -- pea (source).l
    emit(0x42A7)                              -- clr.l -(sp): at 0
    emit(0x2F08)                              -- move.l a0,-(sp)
    trap(TRAP.DmWrite)
    emit(0x4FEF, 0x0010)                      -- lea 16(sp),sp
    emit(0x2F0C)
    trap(TRAP.MemHandleUnlock)
    emit(0x588F)
  end

  local first
  for number, image in ipairs(images) do
    local db = parse(image)
    first = first or db
    local name = serve(db.name .. "\0")
    local made, skipped = 0, 0
    -- A Boolean is the high byte of the word it is pushed as.
    emit(0x3F3C, db.resources and 0x0100 or 0) -- move.w #resDB,-(sp)
    emit(0x2F3C, long(db.type))               -- move.l #type,-(sp)
    emit(0x2F3C, long(db.creator))            -- move.l #creator,-(sp)
    emit(0x4879, long(name))                  -- pea (name).l
    emit(0x4267)                              -- clr.w -(sp): card 0
    trap(TRAP.DmCreateDatabase)
    emit(0x4FEF, 0x0010)                      -- lea 16(sp),sp
    emit(0x33C0, long(report.created))        -- move.w d0,(created).l
    emit(0x4879, long(name))
    emit(0x4267)
    trap(TRAP.DmFindDatabase)
    emit(0x5C8F)                              -- addq.l #6,sp
    emit(0x2600)                              -- move.l d0,d3
    emit(0x3F3C, 0x0003)                      -- move.w #dmModeReadWrite,-(sp)
    emit(0x2F03)                              -- move.l d3,-(sp)
    emit(0x4267)
    trap(TRAP.DmOpenDatabase)
    emit(0x508F)                              -- addq.l #8,sp
    emit(0x2648)                              -- movea.l a0,a3

    for _, entry in ipairs(db.entries) do
      if #entry.bytes == 0 then
        skipped = skipped + 1
      elseif db.resources then
        emit(0x2F3C, long(#entry.bytes))      -- move.l #size,-(sp)
        emit(0x3F3C, entry.id)                -- move.w #id,-(sp)
        emit(0x2F3C, long(entry.type))        -- move.l #type,-(sp)
        emit(0x2F0B)                          -- move.l a3,-(sp)
        trap(TRAP.DmNewResource)
        emit(0x4FEF, 0x000E)
        emit(0x2848)                          -- movea.l a0,a4
        fill(entry.bytes)
        emit(0x2F0C)
        trap(TRAP.DmReleaseResource)
        emit(0x588F)
        made = made + 1
      else
        emit(0x34BC, 0xFFFF)                  -- move.w #dmMaxRecordIndex,(a2)
        emit(0x2F3C, long(#entry.bytes))
        emit(0x2F0A)                          -- move.l a2,-(sp): &index
        emit(0x2F0B)
        trap(TRAP.DmNewRecord)
        emit(0x4FEF, 0x000C)                  -- lea 12(sp),sp
        emit(0x2848)
        fill(entry.bytes)
        emit(0x3F3C, 0x0100)                  -- move.w #true,-(sp): dirty
        emit(0x3F12)                          -- move.w (a2),-(sp)
        emit(0x2F0B)
        trap(TRAP.DmReleaseRecord)
        emit(0x508F)
        -- Its attributes but busy, and its unique ID.
        emit(0x357C, entry.attributes & 0xDF, 0x0002) -- move.w #attr,2(a2)
        emit(0x257C, hi(entry.unique), lo(entry.unique), 0x0004) -- move.l #unique,4(a2)
        emit(0x486A, 0x0004)                  -- pea 4(a2)
        emit(0x486A, 0x0002)                  -- pea 2(a2)
        emit(0x3F12)
        emit(0x2F0B)
        trap(TRAP.DmSetRecordInfo)
        emit(0x4FEF, 0x000E)
        made = made + 1
      end
    end

    -- A block of the database's own, its LocalID at OFFSET(a2).
    local function block(bytes, offset)
      emit(0x2F3C, long(#bytes))
      emit(0x2F0B)
      trap(TRAP.DmNewHandle)
      emit(0x508F)
      emit(0x2848)
      fill(bytes)
      emit(0x2F0C)
      trap(TRAP.MemHandleToLocalID)
      emit(0x588F)
      emit(0x2540, offset)                    -- move.l d0,OFFSET(a2)
    end
    local app_info = db.app_info_bytes and #db.app_info_bytes > 0
    local sort_info = db.sort_info_bytes and #db.sort_info_bytes > 0
    if app_info then block(db.app_info_bytes, 8) end
    if sort_info then block(db.sort_info_bytes, 12) end

    -- Its attributes, less open, and its version.
    emit(0x357C, db.attributes & 0x7FFF, 0x0010) -- move.w #attributes,16(a2)
    emit(0x357C, db.version, 0x0012)          -- move.w #version,18(a2)
    emit(0x42A7)                              -- creatorP
    emit(0x42A7)                              -- typeP
    if sort_info then emit(0x486A, 0x000C) else emit(0x42A7) end
    if app_info then emit(0x486A, 0x0008) else emit(0x42A7) end
    emit(0x42A7)                              -- modNumP
    emit(0x42A7)                              -- bckUpDateP
    emit(0x42A7)                              -- modDateP
    emit(0x42A7)                              -- crDateP
    emit(0x486A, 0x0012)                      -- versionP
    emit(0x486A, 0x0010)                      -- attributesP
    emit(0x42A7)                              -- nameP
    emit(0x2F03)                              -- move.l d3,-(sp)
    emit(0x4267)
    trap(TRAP.DmSetDatabaseInfo)
    emit(0x4FEF, 0x0032)                      -- lea 50(sp),sp
    emit(0x2F0B)
    trap(TRAP.DmCloseDatabase)
    emit(0x588F)
    log("install: %d, %s, %d of %d entries%s%s%s", number, db.name, made, #db.entries,
      skipped > 0 and string.format(", %d of no bytes left out", skipped) or "",
      app_info and ", an application information block" or "",
      sort_info and ", a sort information block" or "")
  end

  emit(0x2F0A)                                -- move.l a2,-(sp)
  trap(TRAP.MemChunkFree)
  emit(0x588F)
  -- The first found, for the launch, in d0.
  emit(0x4879, long(serve(first.name .. "\0")))
  emit(0x4267)
  trap(TRAP.DmFindDatabase)
  emit(0x5C8F)
  emit(0x23C0, long(report.found))            -- move.l d0,(found).l
  -- The ticks as it is launched, at the edge of one, so that what
  -- follows is the same time after it: told, for a replay to launch it
  -- then.
  emit(0x2600)                                -- move.l d0,d3
  trap(TRAP.TimGetTicks)
  emit(0x2800)                                -- move.l d0,d4
  trap(TRAP.TimGetTicks)                      -- again: d0
  emit(0xB084)                                -- cmp.l d4,d0
  emit(0x67F8)                                -- beq.s again
  emit(0x23C0, long(report.ticks))            -- move.l d0,(ticks).l
  emit(0x2003)                                -- move.l d3,d0
  emit(0x4CDF, 0x1CF8)                        -- movem.l (sp)+,d3-d7/a2-a4
  emit(0x4EF9, long(done))                    -- jmp (done).l

  return { code = code, served = table.concat(served), name = first.name }
end
