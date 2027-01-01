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
--                      "install", the same, the probe and PALMLOOM_WITH
--                      put on the device a resource or a record at a time
--                      by install.lua in place of DmCreateDatabaseFromImage;
--                      or "tap:X:Y", by a tap of the pen on Applications
--                      and then on its icon, at X,Y of the screen
--   PALMLOOM_WITH      the files put on the device after it, a program's
--                      own, their paths joined by ":"; only with "install"
--   PALMLOOM_TIMELINE  a program case's timeline, as JSON: where it has
--                      steps, the stimulus is a program that writes no
--                      records, and the host's are its records. Each step
--                      is at AT seconds after the program is launched:
--                      {"at", "picture"} has a picture taken, as a probe's
--                      "picture" asks; {"at", "tap": [X, Y], "hold"} the
--                      pen put down and lifted HOLD seconds later, 0.3 if
--                      none is said; {"at", "button", "hold"} a button
--                      held; {"at", "keys"} keys typed. The end marker
--                      follows the last step.
--   PALMLOOM_SNAP      for looking: emulated seconds at which to take a
--                      screen, as "12,14.5"
--   PALMLOOM_TRACE     for looking: a file to write every system call to,
--                      by its trap number, between the probe's records
--   PALMLOOM_INSTRUCTIONS for looking: "FILE FROM TO", every instruction
--                      the processor runs from FROM to TO emulated seconds,
--                      written to FILE by MAME's debugger (mame.sh);
--                      "FILE FROM TO registers", each after the data
--                      registers as it begins; more windows after, as
--                      "FROM TO", each to FILE.N, N counted from 1
--
-- A probe may ask for the pen: a record "pen <TAB> tap X Y <TAB> MS" has it
-- put down at X,Y of the screen as the record is written, and lifted MS
-- emulated milliseconds later, at the end of the frame that passes them.
-- The record is the probe's like any other, and a replay reads it as this
-- does. "tap X Y after D" puts it down D milliseconds later instead: for a
-- tap into a dialog that waits inside a call, where the probe cannot ask.
--
-- A probe may ask for a stroke of the pen likewise: a record "pen <TAB>
-- stroke X,Y X,Y ... after D <TAB> MS" has it put down at the first point D
-- milliseconds later, moved along the points at an even speed, a step each
-- frame, and lifted at the last MS milliseconds after it went down: for
-- Graffiti, in the silkscreen's writing area, y to 220. A stroke over the
-- display, its first point's y under 160, a drag, is held at its first
-- point 100 milliseconds before it moves and at its last 300 after, so
-- that the OS's samples, and a program slow to look, find where it
-- begins and ends.
--
-- A probe may ask for a hard button likewise: a record "button <TAB> press
-- N after D <TAB> MS" has button N, 1 to 4 from the left (the machine's
-- PORTD "Button N"), or "up" or "down", the scroll button's halves (its
-- "Up" and "Down"), held down D milliseconds later, and let go MS
-- milliseconds after that, at the end of the frame that passes them.
--
-- A probe may ask for keys likewise: a record "key <TAB> type TEXT after D
-- <TAB> 0" has TEXT's characters queued, D milliseconds later, by the OS's
-- own EvtEnqueueKey, as a program would queue them: at the next call of
-- EvtGetEvent or of InsPtCheckBlink, which the OS makes as the insertion
-- point blinks while a program waits, the processor's fetch of the
-- routine's first instruction is answered with a jump to code that exists
-- only here, which queues them, puts the registers back, and jumps to the
-- routine as if it had never been away.
--
-- A probe may ask for a picture of the screen while it waits inside a call
-- likewise: a record "picture <TAB> NAME <TAB> D" has this write, D
-- milliseconds later, the record "drawn <TAB> NAME <TAB> ..." that
-- picture.h's picture(NAME) would; "picture rows" writes its rows too, as
-- picture.h does built with PROBE_PICTURES, never to be committed. The
-- display is taken to be one bit a pixel, where the LCD controller's
-- start address register says it is.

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
assert(launch == "inject" or launch == "install" or icon_x, "PALMLOOM_LAUNCH is " .. launch)
local with = {}
for path in (os.getenv("PALMLOOM_WITH") or ""):gmatch("[^:]+") do
  with[#with + 1] = assert(io.open(path, "rb")):read("a")
end
assert(#with == 0 or launch == "install", "files to put on the device with the probe need \"install\"")

-- JSON, as much as a timeline is: objects, arrays, strings, numbers.
local function decode(text)
  local at = 1
  local value
  local function space() at = text:find("[^ \t\r\n]", at) or #text + 1 end
  local function string_()
    local out = {}
    at = at + 1
    while true do
      local c = text:sub(at, at)
      assert(c ~= "", "a string in the timeline is not closed")
      if c == '"' then at = at + 1; return table.concat(out) end
      if c == "\\" then
        local e = text:sub(at + 1, at + 1)
        out[#out + 1] = ({ n = "\n", t = "\t", b = "\b", ['"'] = '"', ["\\"] = "\\", ["/"] = "/" })[e]
          or error("the timeline's string has \\" .. e)
        at = at + 2
      else
        out[#out + 1] = c
        at = at + 1
      end
    end
  end
  function value()
    space()
    local c = text:sub(at, at)
    if c == "{" then
      local object = {}
      at = at + 1
      space()
      if text:sub(at, at) == "}" then at = at + 1; return object end
      while true do
        space()
        local key = string_()
        space()
        assert(text:sub(at, at) == ":", "the timeline's object wants a colon")
        at = at + 1
        object[key] = value()
        space()
        local next = text:sub(at, at)
        at = at + 1
        if next == "}" then return object end
        assert(next == ",", "the timeline's object wants a comma")
      end
    elseif c == "[" then
      local array = {}
      at = at + 1
      space()
      if text:sub(at, at) == "]" then at = at + 1; return array end
      while true do
        array[#array + 1] = value()
        space()
        local next = text:sub(at, at)
        at = at + 1
        if next == "]" then return array end
        assert(next == ",", "the timeline's array wants a comma")
      end
    elseif c == '"' then
      return string_()
    else
      local number = text:match("^-?[%d.eE+-]+", at)
      assert(number, "the timeline has what is not JSON at " .. at)
      at = at + #number
      return tonumber(number)
    end
  end
  return value()
end
local program_steps = decode(os.getenv("PALMLOOM_TIMELINE") or "[]")
-- A program case: its records are the host's, and the UART is not read.
local program = #program_steps > 0
local snaps = {}
for at in (os.getenv("PALMLOOM_SNAP") or ""):gmatch("[%d.]+") do snaps[#snaps + 1] = tonumber(at) end
local function log(...)
  print(string.format(...))
end

-- The bus is 24 bits wide: the ROM's 0x10Cxxxxx is 0xCxxxxx to a tap.
local BUS = 0xFFFFFF
-- The UART's transmit register, UTX: its low byte is the character.
local UTX = 0xFFF906
-- The LCD controller's screen starting address, and the display's size.
local LSSA = 0xFFFA00
local LVPW = 0xFFFA05
local ROWS = 160
-- Where nothing is mapped: the injected code, and what it reports to.
local CODE = 0x800000
local NAME = 0x800080
local REPORT = { chunk = 0x800100, created = 0x800104, found = 0x800108, switched = 0x80010C,
  ticks = 0x800110 }
-- Each typing's place, its own: its code, one copy for each routine it may
-- be entered from, and what it reports to when it begins.
local TYPING, TYPING_SIZE = 0x801000, 0x1000
local TYPING_AT = { EvtGetEvent = 0x000, InsPtCheckBlink = 0x400 }
local TYPED_AT = 0x800
-- install.lua's code, and what it copies.
local INSTALL, SERVED = 0x840000, 0x900000

-- System traps, by their selectors (Palm's SDK 3.5, CoreTraps.h).
local TRAP = {
  MemChunkFree = 0xA012,
  MemPtrNew = 0xA013,
  DmFindDatabase = 0xA045,
  DmCreateDatabaseFromImage = 0xA07F,
  SysUIAppSwitch = 0xA0A7,
  EvtGetEvent = 0xA11D,
  EvtEnqueueKey = 0xA12D,
  InsPtCheckBlink = 0xA1AF,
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
-- The records the host writes, waiting for the probe to be between lines.
local pending = {}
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

  if launch == "install" then
    -- install.lua has put them on the device, and found the first: d0.
    emit(0x4A80)                              -- tst.l d0
    emit(0x6700, 0)                           -- beq.w done
    local branch = #code
    emit(0x42A7, 0x4267, 0x2F00, 0x4267)      -- as below
    trap(TRAP.SysUIAppSwitch)
    emit(0x4FEF, 0x000C)
    emit(0x33C0, hi(REPORT.switched), lo(REPORT.switched))
    local done = #code
    emit(0x4EF9, hi(entry), lo(entry))
    code[branch] = (done - branch + 1) * 2
    for index, word in ipairs(code) do phantom[CODE + (index - 1) * 2] = word end
    return
  end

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

  local start = CODE
  if launch == "install" then
    local here = env("PALMLOOM_HOST")
    local images = { prc }
    for _, image in ipairs(with) do images[#images + 1] = image end
    local made = dofile(here .. "/install.lua")(images, INSTALL, SERVED, REPORT, CODE, log)
    local code, served = made.code, made.served
    log("install: %d words of code, %d bytes served", #code, #served)
    keep.install = mem:install_read_tap(INSTALL, INSTALL + #code * 2 + 1, "installer", function(offset)
      return code[(offset - INSTALL) // 2 + 1] or 0x4E71
    end)
    keep.served = mem:install_read_tap(SERVED, SERVED + #served + #served % 2 + 1, "served", function(offset)
      local i = (offset & ~1) - SERVED + 1
      return ((served:byte(i) or 0) << 8) | (served:byte(i + 1) or 0)
    end)
    start = INSTALL
  end

  local at = entry & BUS
  local jump = { [at] = 0x4EF9, [at + 2] = hi(start), [at + 4] = lo(start) }
  keep.entry = mem:install_read_tap(at, at + 5, "EvtGetEvent's entry", function(offset)
    return jump[offset]
  end)

  keep.report = mem:install_write_tap(REPORT.chunk, REPORT.ticks + 3, "reports", function(offset, data)
    if offset == REPORT.chunk then
      -- The code has begun: EvtGetEvent is itself again.
      keep.entry:remove()
      local chunk = cpu.state["A0"].value
      log("inject: MemPtrNew answered %08x", chunk)
      if launch ~= "install" then
        for index = 1, #prc do mem:write_u8((chunk & BUS) + index - 1, prc:byte(index)) end
      end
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
    elseif offset == REPORT.ticks then
      local ticks = cpu.state["D0"].value
      log("install: TimGetTicks answered %d, at %.3fs", ticks, machine.time:as_double())
      -- The first record: what a replay launches it by. A probe's come
      -- after it, as it is launched after.
      pending[#pending + 1] = string.format("installed\t\t%d\n", ticks)
    elseif offset == REPORT.switched then
      local now = machine.time:as_double()
      log("inject: SysUIAppSwitch answered %04x at %.3fs", data, now)
      -- A program case's timeline, from now.
      local last = now
      for _, step in ipairs(program_steps) do
        local at = now + assert(tonumber(step.at), "a step of the timeline has no time")
        last = math.max(last, at)
        if step.picture then
          schedule({ at = at, picture = step.picture, rows = step.rows })
        elseif step.tap then
          schedule({ at = at, tap = { step.tap[1], step.tap[2] }, hold = step.hold })
        elseif step.button then
          schedule({ at = at, button = step.button, hold = step.hold or 0.3 })
        elseif step.keys then
          schedule({ at = at, keys = step.keys })
        elseif step.stroke then
          assert(#step.stroke >= 2, "a stroke of fewer than two points")
          schedule({ at = at, stroke = step.stroke, duration = step.over or 1 })
        else
          error("a step of the timeline that does nothing this host knows")
        end
      end
      if program then schedule({ at = last + 0.05, finish = true }) end
    end
  end)
end

-- Keys typed: the code, in 68000 machine code, for each routine, and the
-- routines' entries answered with jumps to it until it begins. Keys asked
-- for while others wait, the program asleep and calling nothing, wait for
-- those to be queued.
local typings = 0
local typing = nil
local waiting = {}
local type_keys
function type_keys(text)
  if typing then
    waiting[#waiting + 1] = text
    return
  end
  local base = TYPING + typings * TYPING_SIZE
  local typed = base + TYPED_AT
  typings = typings + 1
  typing = {}
  local codes = {}
  for routine, offset in pairs(TYPING_AT) do
    local place = base + offset
    local entry = mem:read_u32(mem:read_u32(DISPATCH_TABLE) + (TRAP[routine] & 0xFFF) * 4)
    local code = {
      0x48E7, 0xE0C0,                                -- movem.l d0-d2/a0-a1,-(sp)
      0x33FC, 0x0001, hi(typed), lo(typed),          -- move.w #1,(typed).l
    }
    for index = 1, #text do
      for _, word in ipairs({
        0x4267,                                      -- clr.w -(sp): no modifiers
        0x4267,                                      -- clr.w -(sp): no key code
        0x3F3C, text:byte(index),                    -- move.w #char,-(sp)
        0x4E4F, TRAP.EvtEnqueueKey,                  -- trap #15
        0x5C8F,                                      -- addq.l #6,sp
      }) do code[#code + 1] = word end
    end
    for _, word in ipairs({
      0x4CDF, 0x0307,                                -- movem.l (sp)+,d0-d2/a0-a1
      0x4EF9, hi(entry), lo(entry),                  -- jmp (routine).l
    }) do code[#code + 1] = word end
    assert(#code * 2 <= 0x400, "too many keys at once")
    for index, word in ipairs(code) do codes[place + (index - 1) * 2] = word end
    local at = entry & BUS
    local jump = { [at] = 0x4EF9, [at + 2] = hi(place), [at + 4] = lo(place) }
    typing[#typing + 1] = mem:install_read_tap(at, at + 5, routine .. "'s entry", function(offset)
      return jump[offset]
    end)
  end
  local entries = #typing
  keep[#keep + 1] = mem:install_read_tap(base, base + TYPED_AT - 1, "typing's code", function(offset)
    return codes[offset] or 0x4E71
  end)
  keep[#keep + 1] = mem:install_write_tap(typed, typed + 1, "typing's report", function()
    -- The code has begun: the routines are themselves again.
    for index = 1, entries do typing[index]:remove() end
    typing = nil
    log("keys: %q queued, at %.3fs", text, machine.time:as_double())
    if #waiting > 0 then type_keys(table.remove(waiting, 1)) end
  end)
end

local function field(tag)
  for _, found in pairs(machine.ioport.ports[tag].fields) do return found end
end
local pen = { x = field(":PENX"), y = field(":PENY"), down = field(":PENB") }

-- The hard buttons, "1" to "4", "up" and "down", by their names in the
-- machine's PORTD.
local buttons = {}
for name, found in pairs(machine.ioport.ports[":PORTD"].fields) do
  local number = name:match("^Button (%d)$")
  if number then buttons[number] = found end
  if name == "Up" or name == "Down" then buttons[name:lower()] = found end
end
-- The button held, and when it is let go.
local held_button = nil

local function press(x, y)
  pen.x:set_value(x)
  pen.y:set_value(y * PEN_STEPS // DIGITIZER_HEIGHT)
  pen.down:set_value(1)
end

local lift = nil
-- A stroke being drawn: its points, when it began, how long it takes.
local stroking = nil

-- Where along a stroke the pen is, a fraction of the way along it.
local function along(points, fraction)
  local lengths, total = {}, 0
  for index = 2, #points do
    local dx, dy = points[index][1] - points[index - 1][1], points[index][2] - points[index - 1][2]
    lengths[index] = math.sqrt(dx * dx + dy * dy)
    total = total + lengths[index]
  end
  local left = fraction * total
  for index = 2, #points do
    if left <= lengths[index] or index == #points then
      local part = lengths[index] > 0 and math.min(left / lengths[index], 1) or 1
      local from, to = points[index - 1], points[index]
      return math.floor(from[1] + (to[1] - from[1]) * part + 0.5),
        math.floor(from[2] + (to[2] - from[2]) * part + 0.5)
    end
    left = left - lengths[index]
  end
  return points[1][1], points[1][2]
end

local function crc32(bytes)
  local crc = 0xFFFFFFFF
  for index = 1, #bytes do
    crc = crc ~ bytes[index]
    for _ = 1, 8 do
      crc = (crc >> 1) ~ (0xEDB88320 & -(crc & 1))
    end
  end
  return (~crc) & 0xFFFFFFFF
end

-- What picture.h records of the display now, and its rows if asked.
local function picture(name, rows)
  local base = mem:read_u32(LSSA)
  -- The rows are as long as the LCD controller has them, LVPW in words:
  -- twice as long where the display has four grays.
  local row_bytes = mem:read_u8(LVPW) * 2
  local bytes = {}
  local count, left, top, right, bottom = 0, 999, 999, -1, -1
  for y = 0, ROWS - 1 do
    for x = 0, row_bytes - 1 do
      local byte = mem:read_u8(base + y * row_bytes + x)
      bytes[#bytes + 1] = byte
      for bit = 0, 7 do
        if (byte >> (7 - bit)) & 1 == 1 then
          local px = x * 8 + bit
          count = count + 1
          if px < left then left = px end
          if px > right then right = px end
          if y < top then top = y end
          bottom = y
        end
      end
    end
  end
  local result = string.format("%08X %d", crc32(bytes), count)
  if count > 0 then
    result = result .. string.format(" %d %d %d %d", left, top, right, bottom)
  end
  local lines = { "drawn\t" .. name .. "\t" .. result .. "\n" }
  if rows then
    for y = 0, ROWS - 1 do
      local hex, any = {}, false
      for x = 1, row_bytes do
        local byte = bytes[y * row_bytes + x]
        any = any or byte ~= 0
        hex[#hex + 1] = string.format("%02X", byte)
      end
      if any then
        lines[#lines + 1] = "screen\t" .. name .. " " .. y .. "\t" .. table.concat(hex) .. "\n"
      end
    end
  end
  return table.concat(lines)
end
-- MAME 0.264's DragonBall raises the processor's interrupt for a source
-- pending though masked when another of its level is not masked
-- (mc68328_base_device::update_ipr_state tests the level's mask, not the
-- source's). The OS reads the pen over the SPI master with its interrupt
-- enabled and masked, polling SPIMIRQ: as the exchange ends, level 4 is
-- taken over and over, its handler finding nothing, the poll going on an
-- instruction at a time; while the pen is down a program waiting is never
-- run. A Palm III takes no such interrupt. So as SPIMIRQ is read set, the
-- reading is given it, and it is cleared at once, which lowers the line.
local SPIMCONT = 0xFFF802
local clearing = false
keep.spim = mem:install_read_tap(SPIMCONT, SPIMCONT + 1, "SPIMCONT", function(offset, data, mask)
  if not clearing and data & 0x0080 ~= 0 then
    clearing = true
    mem:write_u16(SPIMCONT, data & ~0x0180)
    clearing = false
  end
  return data
end)

-- MAME leaves port C's line 4 low. The OS reads it as it is woken, and
-- where it is low sleeps again (HwrWake, ROM +$4F9E; HwrSleep, +$4F2A): no
-- button nor alarm ever woke the device. It is high on a Palm III, or none
-- would. Nothing else reads the port. But a scroll button, which the OS
-- takes out of those that wake it (KeySleep, +$1E3CA), interrupts here all
-- the same, down and let go: so the line is high only where a hard button
-- is down or the clock has an interrupt of its own enabled and pending as
-- HwrWake, always the first to read it, does; HwrSleep's own reading after
-- is given the same, however long an alarm's interrupts kept it from it.
local PCDATA, RTCISR, RTCIENR = 0xFFF410, 0xFFFB0E, 0xFFFB10
local hwr_wake, woken = nil, false
keep.portc = mem:install_read_tap(PCDATA, PCDATA + 1, "PCDATA", function(offset, data, mask)
  local pc = cpu.state["CURPC"].value
  hwr_wake = hwr_wake or pc
  if pc == hwr_wake then
    local hard = tonumber(held_button and held_button.number or "")
    woken = hard ~= nil or mem:read_u16(RTCISR) & mem:read_u16(RTCIENR) ~= 0
  end
  return woken and data | 0x0010 or data
end)

-- HwrWake then looks whether the clock's interrupt alone is what the status
-- register has, and where it is, no alarm due, has the device sleep on
-- (+$4FD4): so a minute turns unseen. MAME keeps in that register those
-- that are masked too, the PWM's here, and every minute turned the device
-- on. HwrWake's own readings are given it without them; no others, which
-- would be to time anew all that is recorded.
local ISR, IMR = 0xFFF30E, 0xFFF306
keep.isr = mem:install_read_tap(ISR, ISR + 1, "ISR", function(offset, data, mask)
  local past = hwr_wake and cpu.state["CURPC"].value - hwr_wake or -1
  if past >= 0 and past < 0x60 then return data & ~mem:read_u16(IMR) & 0xFFFF end
  return data
end)

-- Every instruction the processor runs between two emulated times, for
-- looking: PALMLOOM_INSTRUCTIONS, "FILE FROM TO", with MAME run with its
-- debugger (mame.sh), which stops at the start until told to go.
local instructions = nil
do
  local asked = os.getenv("PALMLOOM_INSTRUCTIONS") or ""
  local file, from, to, registers, more = asked:match("^(%S+) ([%d.]+) ([%d.]+) ?(%a*)(.*)$")
  if file then
    instructions = { file = file, from = tonumber(from), to = tonumber(to), on = false,
                     registers = registers == "registers", more = {}, count = 0 }
    for a, b in more:gmatch("([%d.]+) ([%d.]+)") do
      instructions.more[#instructions.more + 1] = { tonumber(a), tonumber(b) }
    end
    machine.debugger:command("go")
  end
end

-- For looking, every system call: TRAP #15's vector read, the selector
-- the word after the instruction, whose address the exception has stacked,
-- the emulated seconds it was called at, and the long its arguments start
-- with.
local trace = os.getenv("PALMLOOM_TRACE")
trace = trace and assert(io.open(trace, "w"))
if trace then
  keep.trace = mem:install_read_tap(0xBC, 0xBF, "TRAP #15", function(offset)
    if offset ~= 0xBC then return end
    local sp = cpu.state["SP"].value
    local pc = mem:read_u32(sp + 2) & BUS
    trace:write(string.format("trap\t%04X\t%06X\t%.7f\t%08X\n", mem:read_u16(pc), pc,
      machine.time:as_double(), mem:read_u32(sp + 6)))
  end)
end

-- The records, a byte at a time, as they are written.
local line = {}
keep.utx = mem:install_write_tap(UTX, UTX + 1, "UTX", function(offset, data, mask)
  if mask & 0x00FF == 0 or program then return end
  local byte = data & 0xFF
  out:write(string.char(byte))
  if byte == 0x0A then
    out:flush()
    local record = table.concat(line)
    if trace then trace:write("record\t", record, "\n") end
    local now = machine.time:as_double()
    local later_x, later_y, after, held = record:match("^pen\ttap (%d+) (%d+) after (%d+)\t(%d+)$")
    if later_x then
      schedule({ at = now + tonumber(after) / 1000, tap = { tonumber(later_x), tonumber(later_y) },
        hold = tonumber(held) / 1000 })
    end
    local stroke, stroke_after, stroke_ms = record:match("^pen\tstroke (.-) after (%d+)\t(%d+)$")
    if stroke then
      local points = {}
      for px, py in stroke:gmatch("(%d+),(%d+)") do points[#points + 1] = { tonumber(px), tonumber(py) } end
      assert(#points >= 2, "a stroke of fewer than two points")
      schedule({ at = now + tonumber(stroke_after) / 1000, stroke = points, duration = tonumber(stroke_ms) / 1000 })
    end
    local button, button_after, button_ms = record:match("^button\tpress (%w+) after (%d+)\t(%d+)$")
    if button then
      assert(buttons[button], "no such button")
      schedule({ at = now + tonumber(button_after) / 1000, button = button,
        hold = tonumber(button_ms) / 1000 })
    end
    local text, typed_after = record:match("^key\ttype (.-) after (%d+)\t%d+$")
    if text then
      schedule({ at = now + tonumber(typed_after) / 1000, keys = text })
    end
    local kind, name, delay = record:match("^(picture[ rows]*)\t([^\t]*)\t(%d+)$")
    if kind then
      schedule({ at = now + tonumber(delay) / 1000, picture = name, rows = kind == "picture rows" })
    end
    local x, y, ms = record:match("^pen\ttap (%d+) (%d+)\t(%d+)$")
    if x then
      press(tonumber(x), tonumber(y))
      lift = machine.time:as_double() + tonumber(ms) / 1000
      log("pen: down at %s,%s for %sms, at %.3fs", x, y, ms, machine.time:as_double())
    end
    if table.concat(line) == "#end\t\tok" then
      out:close()
      if trace then trace:close() end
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
  if instructions then
    if not instructions.on and now >= instructions.from and now < instructions.to then
      local action = ""
      if instructions.registers then
        action = ',{tracelog "%08X %08X %08X %08X %08X %08X %08X %08X ",d0,d1,d2,d3,d4,d5,d6,d7}'
      end
      local name = instructions.file
      if instructions.count > 0 then name = name .. "." .. instructions.count end
      machine.debugger:command("trace " .. name .. ",:maincpu,noloop" .. action)
      instructions.on = true
      log("instructions: traced from %.3fs", now)
    elseif instructions.on and now >= instructions.to then
      machine.debugger:command("trace off,:maincpu")
      instructions.on = false
      log("instructions: no longer, at %.3fs", now)
      local next_window = table.remove(instructions.more, 1)
      if next_window then
        instructions.from, instructions.to = next_window[1], next_window[2]
        instructions.count = instructions.count + 1
      end
    end
  end
  if #pending > 0 and #line == 0 then
    out:write(table.concat(pending))
    out:flush()
    pending = {}
  end
  if held_button and now >= held_button.release then
    buttons[held_button.number]:set_value(0)
    log("button: %s up, at %.3fs", held_button.number, now)
    held_button = nil
  end
  if lift and now >= lift then
    pen.down:set_value(0)
    lift = nil
  end
  if stroking then
    local fraction = (now - stroking.began) / stroking.duration
    if fraction >= 1 then
      local last = stroking.points[#stroking.points]
      press(last[1], last[2])
      lift = now + stroking.dwell * 3
      stroking = nil
    else
      press(along(stroking.points, math.max(fraction, 0)))
    end
  end
  while timeline[1] and now >= timeline[1].at do
    local step = table.remove(timeline, 1)
    if step.picture then
      pending[#pending + 1] = picture(step.picture, step.rows)
      log("picture: %s, at %.3fs", step.picture, now)
    elseif step.tap then
      press(step.tap[1], step.tap[2])
      lift = now + (step.hold or 0.3)
    elseif step.button then
      assert(not held_button, "a button asked for while another is held")
      buttons[step.button]:set_value(1)
      held_button = { number = step.button, release = now + step.hold }
      log("button: %s down, at %.3fs", step.button, now)
    elseif step.inject then
      inject()
    elseif step.stroke then
      assert(not stroking, "a stroke asked for while another is drawn")
      press(step.stroke[1][1], step.stroke[1][2])
      local dwell = step.stroke[1][2] < 160 and 0.1 or 0
      stroking = { points = step.stroke, began = now + dwell, duration = step.duration, dwell = dwell }
    elseif step.keys then
      type_keys(step.keys)
    elseif step.snap then
      machine.video:snapshot()
    elseif step.finish then
      out:write(table.concat(pending))
      pending = {}
      out:write("#end\t\tok\n")
      out:close()
      if trace then trace:close() end
      log("the timeline's end, at %.3fs", now)
      machine:exit()
    end
  end
end)
