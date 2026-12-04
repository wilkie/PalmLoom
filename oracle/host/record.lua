-- One run of a probe on the reference: MAME's side of the recorder.
--
-- The device is booted cold, its digitizer calibrated by three taps of the
-- pen, and left idle. The probe is then placed by injection, and what it
-- writes to the UART's transmit register is taken to a file, until the end
-- marker.
--
-- Injection (oracle/README.md, "Getting a probe onto the device"). The
-- ROM's own calls make the database and launch it; the host's part is to
-- have them made. Nothing is written to the ROM or to the device's memory
-- but the probe's own image, into a chunk the OS itself allocated:
--
--   * At the next call of EvtGetEvent -- an application asking for an
--     event, which is the system waiting -- the processor's fetch of that
--     routine's first instruction is answered with a jump instead.
--   * The jump is to code that exists only here, shown to the processor at
--     an address nothing is mapped to. It calls MemPtrNew,
--     DmCreateDatabaseFromImage, MemChunkFree, DmFindDatabase and
--     SysUIAppSwitch, and then jumps to EvtGetEvent as if it had never
--     been away.
--   * Each step reports by a write to another unmapped address.
--
-- From the environment:
--   PALMLOOM_STIMULUS  the probe's .prc
--   PALMLOOM_OUTPUT    where the records go
--   PALMLOOM_NAME      the database's name, as build-probe.sh gave it
--   PALMLOOM_LAUNCH    how the probe is launched once it is a database:
--                      "inject", by SysUIAppSwitch from the injected code;
--                      or "tap:X:Y", by a tap of the pen on Applications
--                      and then on its icon, at X,Y of the screen
--   PALMLOOM_SNAP      for looking: emulated seconds at which to take a
--                      screen, as "12,14.5"
--
-- A probe may ask for the pen: a record "pen <TAB> tap X Y <TAB> MS" has it
-- put down at X,Y of the screen as the record is written, and lifted MS
-- emulated milliseconds later, at the end of the frame that passes them.
-- The record is the probe's like any other, and a replay reads it as this
-- does.

local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local mem = cpu.spaces["program"]

local function env(name)
  return os.getenv(name) or error(name .. " is not set")
end
local prc = assert(io.open(env("PALMLOOM_STIMULUS"), "rb")):read("a")
local name = env("PALMLOOM_NAME")
local out = assert(io.open(env("PALMLOOM_OUTPUT"), "wb"))
local launch = os.getenv("PALMLOOM_LAUNCH") or "inject"
local icon_x, icon_y = launch:match("^tap:(%d+):(%d+)$")
assert(launch == "inject" or icon_x, "PALMLOOM_LAUNCH is " .. launch)
local snaps = {}
for at in (os.getenv("PALMLOOM_SNAP") or ""):gmatch("[%d.]+") do snaps[#snaps + 1] = tonumber(at) end
local function log(...)
  print(string.format(...))
end

-- The bus is 24 bits wide: the ROM's 0x10Cxxxxx is 0xCxxxxx to a tap.
local BUS = 0xFFFFFF
-- The UART's transmit register, UTX: its low byte is the character.
local UTX = 0xFFF906
-- Where nothing is mapped: the injected code, and what it reports to.
local CODE = 0x800000
local NAME = 0x800080
local REPORT = { chunk = 0x800100, created = 0x800104, found = 0x800108, switched = 0x80010C }

-- System traps, by their selectors (Palm's SDK 3.5, CoreTraps.h).
local TRAP = {
  MemChunkFree = 0xA012,
  MemPtrNew = 0xA013,
  DmFindDatabase = 0xA045,
  DmCreateDatabaseFromImage = 0xA07F,
  SysUIAppSwitch = 0xA0A7,
  EvtGetEvent = 0xA11D,
}
-- Low memory: the pointer to the table of the traps' routines.
local DISPATCH_TABLE = 0x122

-- The digitizer is the screen, 160 by 160, and the silkscreen below it, to
-- 220. MAME's pen has 160 steps each way, and the OS learns what they mean
-- from where the calibration's targets are tapped: so they are tapped where
-- a pen that reached all 220 would report them, and the silkscreen's
-- buttons are in reach.
local DIGITIZER_HEIGHT, PEN_STEPS = 220, 160
-- The silkscreen's Applications button.
local APPLICATIONS = { 14, 175 }

-- When each thing happens, in emulated seconds. Calibration's screen is up
-- 4 seconds after power-on; its three targets are where OS 3.0 draws them.
local timeline = {
  { at = 5.0, tap = { 10, 10 } },
  { at = 6.5, tap = { 150, 150 } },
  { at = 8.0, tap = { 80, 60 } },
  { at = 11.0, inject = true },
}
for _, at in ipairs(snaps) do timeline[#timeline + 1] = { at = at, snap = true } end
local function schedule(step)
  timeline[#timeline + 1] = step
  table.sort(timeline, function(a, b) return a.at < b.at end)
end
table.sort(timeline, function(a, b) return a.at < b.at end)

local keep = {} -- taps are removed when nothing holds them
local phantom = {} -- address -> word, for the unmapped region

local function hi(x) return (x >> 16) & 0xFFFF end
local function lo(x) return x & 0xFFFF end

-- The injected code, in 68000 machine code.
local function assemble(entry)
  local code = {}
  local function emit(...)
    for _, word in ipairs({ ... }) do code[#code + 1] = word end
  end
  local function trap(selector) emit(0x4E4F, selector) end

  emit(0x2F3C, hi(#prc), lo(#prc))            -- move.l #size,-(sp)
  trap(TRAP.MemPtrNew)                        -- a0 = the chunk
  emit(0x588F)                                -- addq.l #4,sp
  emit(0x23C8, hi(REPORT.chunk), lo(REPORT.chunk)) -- move.l a0,(chunk).l
  emit(0x2008)                                -- move.l a0,d0
  emit(0x6700, 0)                             -- beq.w done
  local branch = #code
  emit(0x2F08)                                -- move.l a0,-(sp)
  trap(TRAP.DmCreateDatabaseFromImage)
  emit(0x33C0, hi(REPORT.created), lo(REPORT.created)) -- move.w d0,(created).l
  trap(TRAP.MemChunkFree)                     -- the chunk is still on the stack
  emit(0x588F)                                -- addq.l #4,sp
  emit(0x4879, hi(NAME), lo(NAME))            -- pea (name).l
  emit(0x4267)                                -- clr.w -(sp): card 0
  trap(TRAP.DmFindDatabase)                   -- d0 = the database
  emit(0x5C8F)                                -- addq.l #6,sp
  emit(0x23C0, hi(REPORT.found), lo(REPORT.found)) -- move.l d0,(found).l
  emit(0x6700, 0)                             -- beq.w done
  local second = #code
  if launch == "inject" then
    emit(0x42A7)                              -- clr.l -(sp): no parameter block
    emit(0x4267)                              -- clr.w -(sp): a normal launch
    emit(0x2F00)                              -- move.l d0,-(sp): the database
    emit(0x4267)                              -- clr.w -(sp): card 0
    trap(TRAP.SysUIAppSwitch)
    emit(0x4FEF, 0x000C)                      -- lea 12(sp),sp
    emit(0x33C0, hi(REPORT.switched), lo(REPORT.switched)) -- move.w d0,(switched).l
  end
  local done = #code
  emit(0x4EF9, hi(entry), lo(entry))          -- done: jmp (EvtGetEvent).l

  -- A branch's displacement is from the word after its opcode.
  code[branch] = (done - branch + 1) * 2
  code[second] = (done - second + 1) * 2

  for index, word in ipairs(code) do phantom[CODE + (index - 1) * 2] = word end
  local text = name .. "\0\0"
  for index = 1, #text - 1, 2 do
    phantom[NAME + index - 1] = (text:byte(index) << 8) | text:byte(index + 1)
  end
end

local function inject()
  local entry = mem:read_u32(mem:read_u32(DISPATCH_TABLE) + (TRAP.EvtGetEvent & 0xFFF) * 4)
  assemble(entry)
  log("inject: EvtGetEvent is at %08x; the probe is %d bytes", entry, #prc)

  keep.phantom = mem:install_read_tap(CODE, CODE + 0xFF, "injected code", function(offset)
    return phantom[offset] or 0x4E71
  end)

  local at = entry & BUS
  local jump = { [at] = 0x4EF9, [at + 2] = hi(CODE), [at + 4] = lo(CODE) }
  keep.entry = mem:install_read_tap(at, at + 5, "EvtGetEvent's entry", function(offset)
    return jump[offset]
  end)

  keep.report = mem:install_write_tap(REPORT.chunk, REPORT.switched + 1, "reports", function(offset, data)
    if offset == REPORT.chunk then
      -- The code has begun: EvtGetEvent is itself again.
      keep.entry:remove()
      local chunk = cpu.state["A0"].value
      log("inject: MemPtrNew answered %08x", chunk)
      for index = 1, #prc do mem:write_u8((chunk & BUS) + index - 1, prc:byte(index)) end
    elseif offset == REPORT.created then
      log("inject: DmCreateDatabaseFromImage answered %04x", data)
    elseif offset == REPORT.found then
      log("inject: DmFindDatabase answered %08x", cpu.state["D0"].value)
      if icon_x then
        -- The database is made. The rest is a person's: Applications, and
        -- then its icon.
        local now = machine.time:as_double()
        schedule({ at = now + 0.5, tap = APPLICATIONS })
        schedule({ at = now + 2.5, tap = { tonumber(icon_x), tonumber(icon_y) } })
      end
    elseif offset == REPORT.switched then
      log("inject: SysUIAppSwitch answered %04x at %.3fs", data, machine.time:as_double())
    end
  end)
end

local function field(tag)
  for _, found in pairs(machine.ioport.ports[tag].fields) do return found end
end
local pen = { x = field(":PENX"), y = field(":PENY"), down = field(":PENB") }

local function press(x, y)
  pen.x:set_value(x)
  pen.y:set_value(y * PEN_STEPS // DIGITIZER_HEIGHT)
  pen.down:set_value(1)
end

local lift = nil
-- The records, a byte at a time, as they are written.
local line = {}
keep.utx = mem:install_write_tap(UTX, UTX + 1, "UTX", function(offset, data, mask)
  if mask & 0x00FF == 0 then return end
  local byte = data & 0xFF
  out:write(string.char(byte))
  if byte == 0x0A then
    out:flush()
    local x, y, ms = table.concat(line):match("^pen\ttap (%d+) (%d+)\t(%d+)$")
    if x then
      press(tonumber(x), tonumber(y))
      lift = machine.time:as_double() + tonumber(ms) / 1000
      log("pen: down at %s,%s for %sms, at %.3fs", x, y, ms, machine.time:as_double())
    end
    if table.concat(line) == "#end\t\tok" then
      out:close()
      log("the end marker, at %.3fs", machine.time:as_double())
      machine:exit()
    end
    line = {}
  else
    line[#line + 1] = string.char(byte)
  end
end)

keep.frame = emu.register_frame_done(function()
  local now = machine.time:as_double()
  if lift and now >= lift then
    pen.down:set_value(0)
    lift = nil
  end
  while timeline[1] and now >= timeline[1].at do
    local step = table.remove(timeline, 1)
    if step.tap then
      press(step.tap[1], step.tap[2])
      lift = now + 0.3
    elseif step.inject then
      inject()
    elseif step.snap then
      machine.video:snapshot()
    end
  end
end)
