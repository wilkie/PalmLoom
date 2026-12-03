# The oracle

PalmLoom's answers are held to a real Palm ROM's, so that the expected
answers come from the real thing, not from another implementation that might
share our misconceptions.

**No probe has run yet.** The ROMs are fetched, MAME boots them, and the
probes build; the rest is the design. What was checked on a real
installation of MAME says so.

The oracle is to be built on **retroracle**, the tooling the Looms' oracles
share, and PalmLoom is its first consumer. The words here are retroracle's:
a *reference* (the real system), a *configuration* (one complete reference),
a *case* (one question), a *recording* (the reference's answer to it), a
*gap* (an excused difference).

## The reference

A real Palm ROM, as it was dumped, on an emulator of the hardware.

**An emulator that patches the ROM is not an oracle**, as MacLoom says of
the Mac. Palm's own emulator, POSE, patches the OS's traps for its own
features, and so does what is derived from it; they are for looking at a
program by hand, not for recording.

## Hosts

MAME, the host of MacLoom's oracle. Its Palm drivers, as MAME 0.264 lists
them (`mame -listxml`; `oracle/media/roms.json` holds the working ones'):

| Driver | Device | Processor, as MAME has it | Palm OS ROMs | MAME's status |
| --- | --- | --- | --- | --- |
| `pilot1k`, `pilot5k` | Pilot 1000, 5000 | MC68328 | 1.0 to 3.3 | good |
| `palmpers`, `palmpro` | PalmPilot | MC68328 | 1.0 to 3.3 | good |
| `palmiii` | Palm III | MC68328 | 1.0, 2.0, 3.0, 3.3 | good; save states |
| `palmiiic` | Palm IIIc | MC68EZ328 | 3.5 (a beta, and Chinese), 4.0 | good; save states |
| `palmm100` | Palm m100 | MC68EZ328 | 3.5.1 | imperfect |
| `palmv`, `palmvx` | Palm V, Vx | MC68328 | 3.1; 3.3 to 4.1 | preliminary |
| `palmm505`, `palmm515` | Palm m505, m515 | MC68328 | 4.0, 4.1 | preliminary |

What follows from it:

- **The Palm III and the IIIc are usable**, and between them reach 1.0 to
  4.0. The only English 3.5 MAME lists for the IIIc is a beta, so the IIIc's
  configuration is 4.0.
- The Palm V's and the m500s' drivers are preliminary, and are given a
  processor those devices did not have. **Palm OS 4.1 needs another host.**
  Mu emulates the m515; whether it leaves the ROM as it is has to be
  established before it can be a reference.
- **None of the drivers has a slot for media or a serial port.** Nothing can
  be loaded through MAME's own interface ("Getting a probe onto the device").
- The pen and the buttons are input ports: `:PENX`, `:PENY`, `:PENB`, and
  `:ROW0` to `:ROW2`.
- Debug ROMs are among those listed. A debug ROM checks what its callers
  pass, so recording every probe on one as well is a cheap way to find a
  probe that misuses the OS.

"Good" is MAME's word, and MAME is an emulator. As MacLoom says of its Plus:
where MAME is wrong, PalmLoom is wrong with it.

## ROMs

A Palm ROM is Palm's, and is never committed. The reference's two are
fetched, by `oracle.toml`, from the Internet Archive's copy of MAME 0.221's
ROM set, into `oracle/.cache`, and held to a SHA-256:

```shell
pnpm retroracle media --fetch
```

They are the dumps MAME's Palm drivers list as `palmos30-en.rom` and
`palmos30-en-dbg.rom`: each one's SHA-1 was checked against
`oracle/media/roms.json` when its SHA-256 was pinned. **MAME 0.264 boots the
Palm III from the first**, with no window, to Palm OS's first screen: "Tap
center of target".

A person's own dumps, of these or of other versions, go in `oracle/roms/`
under any name. `pnpm oracle:roms` (`scripts/oracle/check-roms.mjs`) tells
each apart by its size and SHA-1 against `oracle/media/roms.json`, and says
which configurations it would make ready. A file that is none of the known
dumps is named and not used.

`oracle/media/roms.json` is written by `scripts/oracle/mame-roms.mjs` from
MAME's own list -- names, sizes, CRC-32s and SHA-1s, nothing of Palm's -- and
never by hand. Run it again when MAME is updated; the diff is the record of
what MAME changed.

## oracle.toml

`oracle/oracle.toml` is what retroracle reads: the media (MAME by its
version, each ROM by where it is fetched from and its SHA-256), the host,
the cases and the configurations.
So far it holds the reference and its debug ROM; the others join it as they
are taken up.

```shell
retroracle media            # what media is to hand
retroracle configurations   # which references are ready
```

`check-roms.mjs` answers the same question from MAME's whole list, and names
a ROM that is none of the configurations'. It stays until retroracle can say
as much.

## Configurations

| Configuration | Device | Palm OS | For |
| --- | --- | --- | --- |
| `iii-30` | Palm III, 2 MB | 3.0, English | The reference |
| `iii-30-debug` | Palm III, 2 MB | 3.0, English, the debug ROM | Checking the probes |
| `iii-33`, `iii-20`, `iii-10` | Palm III | 3.3, 2.0, 1.0 | Widening |
| `iiic-40` | Palm IIIc, 8 MB | 4.0, English | Colour |

An **installation** is small here: the ROM booted once to an idle Launcher,
its first-run set-up answered, kept as a save state of MAME's. Every
recording starts from it, so every probe finds the same machine. The answers
given to the set-up, and the clock, are pinned.

## Probes

A probe is a real Palm application, in C, that calls part of the OS with
known inputs and writes down what came back. The same binary runs twice: on
the real ROM, to record, and on PalmLoom, to see whether we agree.

`probes/probe.h` is the harness, the counterpart of MacLoom's:
`probeOpen`, `probe(function, args, result)`, `probeNote`, `probeEnd`, and
numbers formatted with no library behind them. The rules are the other
Looms':

- **The probe must not be a plausible place for a discrepancy to begin.**
- **Silence is the failure.** If what a probe needs is broken, it writes
  nothing; it never writes something wrong.
- **`args` says which record it is**, and carries everything that was varied.
- **Nothing the OS is free to choose is recorded**: no handle, no pointer, no
  clock. What can be derived from it is recorded instead.
- **A probe whose records are not the same each time is not yet an oracle.**

A record is one line, as every Loom's is:

```
function <TAB> arguments <TAB> result <LF>
```

with `\\`, `\t`, `\r` and `\n` escaped, a function of `#` a note, and the
last line the end marker, `#end <TAB> <TAB> ok`.

`probe.h` and `rectops.c` are **built, and have not been run**: what they
say of the UART is still to measure.

### Records through the UART

The probe writes each byte of each record to the DragonBall's UART transmit
register itself, not through the Serial Manager.

- Nothing of the OS under test is between the probe and the host. If the OS
  is broken, the records still arrive.
- A crash leaves every record before it.
- On the reference, a write tap in MAME's Lua on that address takes the
  bytes (MacLoom's Lua has a write tap already, for another purpose). On
  PalmLoom, the register itself takes them.
- The end marker stops the host at once. MacLoom's probes run for a fixed
  budget of seconds because nothing tells the host they are done.

To measure: that writing the register with the UART off disturbs nothing,
and where the register is on each processor. If it does disturb the OS, the
other way is MacLoom's: a block of the probe's memory, found by a tag.

### Getting a probe onto the device

The first thing to settle, and the one part with no counterpart in the other
Looms. A real Palm is given programs by HotSync, over a serial cradle; MAME's
Palm drivers have no serial port.

**Proposed: injection at idle, through the OS's own calls.**

1. The save state is loaded: the device is idle in the Launcher.
2. The host has the guest call `MemPtrNew`, and writes the probe's `.prc`
   into the memory it answers with.
3. It has the guest call `DmCreateDatabaseFromImage` on those bytes -- the
   documented call that makes a database from a `.prc`'s image.
4. It has the guest call `SysUIAppSwitch`, to launch the new database.

The ROM's own code makes the database and launches it. The host's part is to
make those calls happen, at a point where the system is waiting for an
event. The ROM is not patched.

Two things keep it honest:

- A recording says its probe was placed by injection.
- The `launch` probe is recorded twice: once injected and launched so, and
  once launched by a scripted tap of the pen on its icon in the Launcher. The
  two recordings must be the same. If they are not, the difference is what
  injection changes, and it is named.

Refused: adding the probe to the ROM's image (a ROM so changed is not the
ROM), and building the storage heap on the host (the oracle would then rest
on our own understanding of the heap).

### Input

- **Inside the guest, where it can be.** Palm OS has documented calls that
  put pen points and keys in the event queue (`EvtEnqueuePenPoint`,
  `EvtEnqueueKey`). A probe that needs input calls them itself, on a timeline
  compiled into it, as AmiLoom's write to `input.device`.
- **From the host**, for programs as they shipped: MAME's pen and button
  ports, on retroracle's timeline.

### The first probes

In the order that builds an engine:

| Probe | What it asks |
| --- | --- |
| `rectops` | `Rct*`: rectangle arithmetic at its edges. The counterpart of WinLoom's and MacLoom's first |
| `strings` | `Str*`: copying, comparing, numbers to text and back |
| `memory` | Chunks and handles: sizes, alignment, limits, what moves |
| `features` | `Ftr*` |
| `datamgr` | Databases made, records added, sorted, found, deleted |
| `time` | Seconds to dates and back; dates as text |
| `float` | The floating-point manager |
| `drawing` | Rectangles, lines, patterns and copies, into a window off the screen |
| `text` | Widths, line heights, word wrap, text drawn |
| `forms` | A form of every kind of object, drawn: whole screens |
| `events` | The order of events for each action of the pen and keys |
| `fields` | Typing, selecting, scrolling, the insertion point |
| `menus`, `lists`, `tables`, `alerts` | Each drawn, and each used by an enqueued pen |
| `launch` | What each launch code gives a program; injection against a tap |

## Surveys

Readings of the reference itself, committed as data, that `KEPT` is held to:

| Survey | What it records |
| --- | --- |
| `trapsurv` | Every selector's routine: in the ROM, in RAM, or unimplemented |
| `romdbs` | Every database in the ROM's image: name, type, creator, resources. Read from the file; no host |
| `lowmem` | The low-memory globals, as a launched application finds them |
| `features` | The feature table: the OS's version, the processor, the screen's depths |
| `fonts` | Each system font's metrics and glyphs |

## Recordings, gaps and the gate

retroracle's, from the first recording:

- `oracle/recordings/<configuration>/<case>.json`: one case on one
  configuration, with the case's hash and the reference it came from, so a
  recording gone stale is found.
- `oracle/gaps.toml`: what PalmLoom is known to get wrong, each entry with
  its kind, its reason and its count. An entry whose records all agree fails
  the run, and so does one whose count has changed, so the list only shrinks.
- A case that could not be run is counted and named, never passed.

## The toolchain

prc-tools 2.3 -- GCC 2.95 for Palm OS, with the real start-up code -- as
prc-tools-remix patches it to build on current systems, and Palm's SDK 3.5
for headers. Both are in a container, `oracle/toolchain/Dockerfile`, where
everything is pinned: the base image by its digest, the toolchain's package
by its SHA-256, the SDK by its commit.

```shell
pnpm oracle:build           # retroracle build: every probe to its .prc
```

`toolchain/build-probe.sh` builds one probe, and retroracle runs it for each
case (`oracle.toml`, `[cases]`). The image is built the first time, which
fetches about 30 MB of SDKs.

- **The same source gives the same bytes.** `build-prc` dates a database
  with the time it was made, so the two dates in its header are set to a
  constant after it. A recording holds its probe's hash, so a probe that
  builds differently is found before it is replayed (`retroracle status`).
- Every probe is the same application to the device: type `appl`, creator
  `PLpb`, named for its case.
- PilRC, for resources, is not in the image yet: no probe has a form.

The SDK's headers are Palm's. They are fetched and pinned, never committed,
as AmiLoom treats the NDK; they say what the public interface is, and are
Documented in the knowledge base's sense.

`cargo run -q -p palmloom-pdb --example describe -- FILE` says what is in a
`.prc`, by PalmLoom's own reader: `rectops.prc` is `code` 0 and 1, `data` 0
and `pref` 0, as a Palm application is.
