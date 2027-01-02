# The oracle

PalmLoom's answers are held to a real Palm ROM's, so that the expected
answers come from the real thing, not from another implementation that might
share our misconceptions.

**It runs.** `pnpm retroracle record` builds each probe, runs it on the real
ROM under MAME, and writes what it answered to `oracle/recordings`. `rectops`
is the first, on both of the reference's ROMs. What is still only design
says so.

The oracle is built on **retroracle**, the tooling the Looms' oracles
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
| `popuparrow` | Where a popup trigger draws its arrow: in each text font, in bounds of the font's height, shorter and taller |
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
| `iii-30-install` | Palm III, 2 MB | 3.0, English | The corpus: the program installed a resource at a time, with its own files |
| `iii-33`, `iii-20`, `iii-10` | Palm III | 3.3, 2.0, 1.0 | Widening |
| `iiic-40` | Palm IIIc, 8 MB | 4.0, English | Colour |

There is no **installation** to keep: every run boots the ROM cold, as a
device with its memory empty, and answers its one first-run question. The
calibration screen is up 4 emulated seconds after power-on; three taps of the
pen on its targets, and Palm OS 3.0 leaves the device idle in Preferences.

MAME's pen has 160 steps each way, and the digitizer is 220 tall: the screen
and the silkscreen below it. The OS learns what the pen's numbers mean from
where the targets are tapped, so they are tapped where a pen that reached
all 220 would report them, and the silkscreen's buttons are in reach.
That is where every probe is injected, 11 seconds in, so every probe finds
the same machine.

It was to be a save state, taken once. **The MAME installed (0.264, Debian's
build) crashes loading a state of the Palm III**, inside zlib's `inflate`,
whether asked on its command line or from Lua. A cold boot costs each run
about 11 seconds, and has the virtue of resting on nothing kept. The Palm
III is emulated at about real speed on this machine, throttled or not.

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

`probe.h` and `rectops.c` are built and run.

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

**Measured** on the Palm III under MAME: a write tap on the register
(`0xFFF906` on the 24-bit bus) takes every byte, with the UART as Palm OS
leaves it, and `rectops` ends 0.15 emulated seconds after it is launched.
Still to measure: where the register is on the MC68EZ328 (the IIIc), and
that a real device is as undisturbed as MAME's.

### Getting a probe onto the device

The first thing to settle, and the one part with no counterpart in the other
Looms. A real Palm is given programs by HotSync, over a serial cradle; MAME's
Palm drivers have no serial port.

**Injection at idle, through the OS's own calls** (`host/record.lua`).

1. The device is idle: an application is asking for events.
2. At the next call of `EvtGetEvent`, the processor's fetch of that
   routine's first instruction is answered with a jump. The routine is
   found through the trap table, whose address is at `0x122` in low memory.
3. The jump is to code that exists only in the host, shown to the processor
   at an address nothing is mapped to (`0x800000`). It calls `MemPtrNew`,
   and the host writes the probe's `.prc` into the chunk it answers with.
4. It calls `DmCreateDatabaseFromImage` on those bytes -- the documented
   call that makes a database from a `.prc`'s image -- and frees the chunk.
5. It calls `DmFindDatabase` by the probe's name, and `SysUIAppSwitch` to
   launch what it finds.
6. It jumps to `EvtGetEvent`, which is itself again, and the application
   that called it is told to stop, as any is when another is launched.

The ROM's own code makes the database and launches it. **The ROM is not
patched, and nothing is written to the device's memory but the probe's
image**, into a chunk the OS allocated for it: the hook and the code are
only what the processor is shown when it reads. No trap is redirected.

Measured: every call answers success, and the probe is running 0.8 emulated
seconds after the hook is set (most of it Preferences waiting for an event).

Two things keep it honest:

- A recording says its probe was placed by injection (`placedBy`).
- **Measured: injection changes nothing a program finds.** See below.

### Injection, held to a tap on the icon

The `launch` probe records what a program finds when it is launched: what
`PilotMain` is given, what the system says of the running database, the
state of the interface, and its first six events. It is recorded on
`iii-30`, launched by the injected code's `SysUIAppSwitch` as every probe
is; and on `iii-30-tapped`, where the injected code only makes the database,
and the probe is then launched as a person would launch it: a tap of the pen
on Applications, and a tap on its icon in the Launcher.

**Of 35 records, 34 are the same.** The one that differs:

| Record | Injected | Tapped | Why |
| --- | --- | --- | --- |
| `EvtGetEvent(first)` | 0, `nilEvent` | 2, `penUpEvent` | The pen lifting from the icon. It is the tap's, not the launch's |

So a probe that reads its event queue starts with it empty, where a
program a person launched starts with the pen's lifting in it. Nothing else
a program is given, or finds, is changed by how it got there.
`scripts/oracle/launch.test.mjs` holds the two recordings to each other,
and fails on a difference that is not named in it.

What this does not show: that a database made by
`DmCreateDatabaseFromImage` is what HotSync would have made. Both
recordings make it the same way. `launch` records what the system says of
it (its dates are the image's, its attributes `0x8001`, open and of
resources) for when there is something to hold that to.

Refused: adding the probe to the ROM's image (a ROM so changed is not the
ROM), and building the storage heap on the host (the oracle would then rest
on our own understanding of the heap).

### Installing a program a resource at a time

`DmCreateDatabaseFromImage` takes the image in one chunk, and a chunk holds
less than 64 KB: Lode Runner is 90 KB, iRogue 117, and iLarn comes with a
database of its own. On `iii-30-install` the injected code is
`host/install.lua`'s instead, which puts each database on the device as a
HotSync would, through the ROM's own calls: `DmCreateDatabase`,
`DmOpenDatabase`; for each resource `DmNewResource`, and for each record
`DmNewRecord` and `DmSetRecordInfo`, each written with `DmWrite` from bytes
shown at an address nothing is mapped to; an application information block
by `DmNewHandle`; `DmSetDatabaseInfo` with the image's attributes and
version; `DmCloseDatabase`. Then it waits for a tick's edge, reports
`TimGetTicks`, and launches the first with `SysUIAppSwitch`, as the
injection does. Nothing is written to the device's memory by the host at
all.

How long that takes depends on what is installed: 100 resources more add
34 ticks, 400 add 190, each more than the last, and a record costs about
as a resource does. PalmLoom does not install as the reference's installer
does, so the host tells it: the reported tick is a recording's first
record, `installed`, and a replay launches the program from it. What
follows is the OS launching the program, measured, and PalmLoom's own to
answer: 11 ticks later to 154 resources, 12 from 204 to 354, 13 at 404
(`launchinstall`, `launchinstall2`, `launchinstall3`).

A **program case** (retroracle's `SPEC.md`, 6.5) is a sidecar in
`probes/corpus` that names its program, media in `oracle.toml` fetched
and held to its SHA-256, the files it comes `with`, and a timeline: its
pictures, its taps, keys typed, the scroll buttons and strokes of the pen (`stroke`, its points, drawn `over` so many seconds, 1 unless it says). The program writes no records; the host's are its
records, its pictures as the timeline asks them and taken by checksum
alone (a picture's rows would be the program's own art, and are not
committed), and its end once the last step is past.

### Input

- **Inside the guest, where it can be.** Palm OS has documented calls that
  put pen points and keys in the event queue (`EvtEnqueuePenPoint`,
  `EvtEnqueueKey`). A probe that needs input calls them itself, on a timeline
  compiled into it, as AmiLoom's write to `input.device`.
- **From the host**, for programs as they shipped: MAME's pen and button
  ports, on retroracle's timeline.

The host's pen is seen by the reference only when it is lifted. A probe
polling for the length of a stroke, or of a tap held two seconds, in the
screen or in the writing area, waiting in `EvtGetEvent` or not, saw nothing
while it was held: `EvtGetPen` the pen up where it was before,
`PenGetRawPen` an error; then, as it was lifted, the `penDownEvent` and the
`penUpEvent` together, both at its last point, and `PenGetRawPen` once
down at (-1, -1). A tap works, its point being its last; but a drag is
never followed, so a selection cannot be dragged out in a field, nor a
double tap make one (seen in Memo Pad): the probes select with Edit's
Select All instead. Why is MAME's, or how the host sets its ports, and is
not yet known; Graffiti's strokes, recognized by their shape, are read by
another way than these.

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
| `draw`, `corners` | Lines, rectangles, rounded corners, frames and shadows, patterns and the clip, on the display, read back from its own bits |
| `copy` | Windows made on and off the screen, copies between them in each mode, scrolling, saved bits, bitmaps |
| `text` | Widths, line heights, word wrap, text drawn |
| `forms` | A form of every kind of object, drawn: whole screens |
| `fpl` | The Palm OS 1.0 floating point calls: longs made floats, the four operations, floats made longs and unsigned longs, of 48 pairs and the edges -- infinity, exponents far apart, the rounding about 16 bits from the point; FplInit twice, FplFree twice |
| `events` | The order of events for each action of the pen and keys |
| `fields` | Typing, selecting, scrolling, the insertion point |
| `menus`, `lists`, `tables`, `alerts` | Each drawn, and each used by an enqueued pen |
| `alertwide` | Alerts of the probe's own whose buttons' labels are wide and narrow, the first button tapped |
| `memodb`, `category` | What Memo Pad asks before its first screen, asked on its own |
| `memoedit` | A memo written in Memo Pad and saved; MemoDB after |
| `charattr`, `sorting`, `texthandle` | What Memo Pad asks writing a memo, asked on its own |
| `sortdeleted` | DmFindSortPosition among one-letter records, some deleted with DmDeleteRecord, at the start or all: the positions found and what the comparator is asked |
| `memodelete` | A memo opened in Memo Pad and deleted; MemoDB after |
| `memomenu` | Memo Pad's menus opened, changed and closed, and Memo Pad stopped with them open |
| `memofont` | Memo Pad's Font dialog, `FontSelect`, and its list drawn again in the bold font |
| `memoclip` | A memo changed in Memo Pad by Select All, Cut and Paste twice; MemoDB after |
| `memoundo` | Undo in Memo Pad: of keys typed, which has none, and of a Cut, twice; MemoDB after |
| `memoundo2` | Undo in Memo Pad of a Paste and of backspaces; MemoDB after |
| `scrollvalues` | A field's scroll values: text inserted, the insertion point moved, scrolled |
| `preference` | `PrefGetPreference` of each choice to 36, and `LocGetNumberSeparators` of each number format |
| `calculator` | The ROM's Calculator launched, 45 times 6 tapped, and stopped |
| `todo` | The ROM's To Do List launched, its item checked, and stopped; ToDoDB after |
| `address` | The ROM's Address Book launched, its first address opened, and stopped; AddressDB after |
| `timetext` | `TimeToAscii` in each time format, and `DateToAscii` in each date format |
| `datebook` | The ROM's Date Book launched to its day view, and stopped; DatebookDB after |
| `dateedit` | An appointment typed in the ROM's Date Book, and saved; DatebookDB after |
| `datedetails` | An appointment made private in the ROM's Date Book's Details dialog; DatebookDB after |
| `daterepeatmonth` | Change Repeat's Day, Year, Month, Repeat by Day; 2 typed into Every; OK, OK |
| `daterepeat` | The Date Book's Details..., Repeat, Week, Monday, Choose Date..., the 31st, OK, OK |
| `daterepeatcurrent` | `daterepeat`, then Menu, Delete Event... of the weekly appointment, Current |
| `daterepeatall` | `daterepeat`, then Menu, Delete Event... of the weekly appointment, All, and OK |
| `todoedit` | A to-do typed in the ROM's To Do List, and saved; ToDoDB after |
| `todocheck` | A to-do checked off in the ROM's To Do List; ToDoDB after |
| `todocomplete` | To Do's Show: Record Completion Date and Show Due Dates; the to-do checked off; Show Completed Items cleared; ToDoDB after |
| `todopurge` | The To Do List's Purge with the archive copy, then of a new to-do without it; ToDoDB's attributes after |
| `tododetails` | A to-do's priority changed in the ROM's To Do List's Details dialog; ToDoDB after |
| `tododue` | The To Do List's Details..., Due Date, Tomorrow, OK; Show..., Show Due Dates and Categories, OK; the list's category and date popups, Choose date..., the 15th |
| `todofont` | The ROM's To Do List's font changed from its menu, after its Phone Lookup alert; ToDoDB and its preferences after |
| `fontstop` | Applications tapped while the ROM's To Do List's alert, then its Select Font dialog, waits |
| `addredit` | An address begun in the ROM's Address Book after a look-up, and left empty; AddressDB after |
| `addrtype` | An address typed by the host into the ROM's Address Book, and kept; AddressDB after |
| `addrdetails` | An address made private in the ROM's Address Book's Details dialog; AddressDB after |
| `addrlabel` | The Address Book's New, "Smith"; Work's label, Mobile; Home's label, away; Home's again, Fax; Done |
| `addrshow` | The Address Book's New, "Smith", 555 in Work, 777 in Home; Details..., Show in List, Home, OK; Done |
| `addrcard` | The Address Book's New, "Smith"; Menu, Select Business Card..., Yes; Done |
| `addrview` | The Address Book's New, "Smith"; Company, Acme; Work, 555; Work again, 777; Done; Smith's row, the record view; Menu, Options, Font..., the small font, OK |
| `addrviewpage` | The Address Book's first row, Palm III Accessories, its record view; the scroll button down, down again, up |
| `addrviewnote` | The Address Book's first row, its record view; Menu, Attach Note, its note; the scroll button down, down, up; Done; Menu, Delete Note..., Yes |
| `todonotekey` | To Do's new to-do "Call"; Menu, Attach Note; sixty words typed five at a time; the scroll button up; X; the scroll button down |
| `tododeletenote` | To Do's new to-do "Call"; Menu, Attach Note, "Bo", Done; Menu, Delete Note..., Yes |
| `datedeletenote` | The Date Book's "Lunch"; Menu, Attach Note, "Bo", Done; Menu, Delete Note..., Yes |
| `find` | Memo Pad; the silkscreen's Find, "Memo" typed, Cancel |
| `findcalls` | The probe calls Find; "memo" typed, OK; the probe's own search: its parameters, `FindStrInStr`, `FindDrawHeader`, `FindSaveMatch`, `FindGetLineBounds`; the results, Cancel |
| `findmemo` | Memo Pad; Find, "Memo" typed, OK; the results, Cancel; Find again, Cancel |
| `findnothing` | The probe calls Find; "zqzq" typed, OK; the probe's heading and no match; the results, Cancel |
| `findmore` | The probe calls Find; "memo", OK; matches saved until the page is full; the results; Find More, the search continued until full again; Cancel |
| `findsaved` | Saved Preferences listed; the probe calls Find with "memo", OK, Cancel; listed; "ab", OK, Cancel; listed; "xyz", the dialog cancelled; listed |
| `findselected` | Memo Pad; a search to keep "Memo"; the first memo opened, Find, Cancel; Edit, Select All, Find, OK, the results, Cancel |
| `findtable` | The Address Book; a search to keep "Memo"; New, "Smith", Find, Cancel; Edit, Select All, Find, Cancel |
| `findcont` | The probe calls Find; "memo", OK; its heading, matches, a heading on the last line, a match that fills the page; the results; Find More, its heading again, matches until full; Cancel |
| `findgoto` | The probe calls Find with a block; "memo", OK; its own match saved; the match tapped; its launch, the block, the events after |
| `labeldrawn` | A form drawn with a label at its right, "Unfiled"; `FrmSetCategoryLabel` of "Business", "QA", and of another label "Elsewhere"; the form drawn again |
| `addrnote` | The Address Book's Attach Note: a note typed and Done; then Delete Note, and Yes |
| `addrdelete` | The Address Book's Delete Address: a new address deleted without its backup copy |
| `memorecord` | Memo Pad's Record menu: New Memo, and Delete Memo without its backup copy; MemoDB after |
| `memocategory` | Memo Pad's category list: Business chosen, then All; MemoDB after |
| `memocatedit` | Memo Pad's Edit Categories: New, Work typed, OK, OK; the list again and a tap outside it; MemoDB after |
| `memocatrename` | Memo Pad's Edit Categories: Business renamed Work, Personal deleted; the list again and a tap outside it; MemoDB after |
| `memocatdelete` | Memo Pad's Edit Categories with a memo in Business: Business deleted, Yes; New, Cancel; the list again and a tap outside it; MemoDB after |
| `expense` | Expense launched, its list view pictured, and stopped; ExpenseDB, which it makes, after |
| `expensenew` | Expense: New, Lunch typed for the type, a tap away; ExpenseDB after |
| `expensedetails` | Expense's Details: category, type, payment and currency popups opened and chosen from, Cafe typed for the vendor, OK; ExpenseDB after |
| `expensetype` | Expense's New, Lunch; the type tapped twice, Mileage; the date, the 15th |
| `expenseamount` | Expense's New, Lunch; the amount tapped, 12.50 typed; a tap away |
| `expensewho` | Expense's Attendees (Ann and Bob typed, Done), Note (Taxi typed, Done), and Show Options (Show currency cleared, OK); ExpenseDB after |
| `expensemenus` | Expense's menus: Options shown and left; Purge Categories, Unfiled purged (Yes), Done; Preferences with its automatic fill cleared, OK; Custom Currencies, its Country 1 made Peru with the symbol S, OK, OK; ExpenseDB after |
| `expensedelete` | Expense's About Expense and OK; Delete Item with no record selected, its alert, OK; Lunch tapped and Delete Item, OK; ExpenseDB after |
| `security` | The Security program: Hide and its alert's Hide; a password, abc, assigned and verified; Show with it; Forgotten Password and No; the Password trigger again, abc, and Delete; the system's preferences after, and whether a password is set |
| `pwdset` | `PwdSet` with none set, over the password with the old right and wrong, with an empty new and none new; `PwdExists` and `PwdVerify` after each |
| `mail` | Mail: the welcome message read, scrolled, its full header shown, Done; New, To bob, Subj Hi, Body Hello, Send; MailDB after |
| `mailreply` | Mail's Reply: Comment original text checked, OK, Send; Done; the category popup, Outbox; MailDB after |
| `mailshow` | Mail's Show Options: Sort by Sender, OK; MailDB after |
| `maildetails` | Mail's Message Details: High priority, BCC checked, OK, the message to bob sent; MailDB after |
| `mailmenus` | Mail's menus: Options opened, then closed by the bar past its titles; Font, bold, OK; MailDB after |
| `mailsync` | Mail's Preferences, a signature typed, OK; HotSync Options, Filter, Truncate; MailDB after |
| `syslib` | `SysLibFind` of "IrDA Library", of a name there is none of, and of the libraries Lode Runner asks for, found and loaded by type and creator; `ExgLibControl` of the IrDA Library, `irGetScanningMode` |
| `panellist` | `SysCreatePanelList`: the count, the handle's size, each entry's name, creator, type, version, ID, card and icon |
| `prefgeneral` | The clock set to midnight; the General panel launched, its list of panels, Auto-off after; Applications |
| `prefformats` | The clock set to midnight; the Formats panel launched, its list of panels, Week starts; Applications |
| `dblist` | `SysCreateDataBaseList` of applications, their names looked up: the count, the size, each entry's name, creator, type, version, ID, card and icon. Then of HotSync's transports, `htal`, not looked up |
| `macros` | `GrfGetMacroName` of each index until it refuses, the name by size and CRC; `GrfGetMacro` of each, its expansion by size and CRC |
| `prefbuttons` | The Buttons panel launched; the Date Book button's list of applications; Applications |
| `prefowner` | The Owner panel launched; Applications |
| `prefmodem` | The Modem panel: the Speed popup, 28,800 bps, Rotary; then its settings in Unsaved Preferences |
| `prefdigitizer` | The Digitizer panel: each of its three targets tapped at its centre |
| `pencalib` | `SysUIBusy`, and the pen's calibration as the Digitizer panel sets it |
| `prefnetwork` | The Network panel: launched, and left |
| `netopen` | The Net library found, its open count, and `NetLibOpenIfCloseWait` |
| `netsettings` | The Net library's settings as the Network panel sets them, and Net Prefs |
| `fieldrecalc` | `FldRecalculateField` after `FldSetTextHandle` |
| `fieldtextptr` | `FldSetTextPtr` on fields of six, three and twelve lines, then `FldDrawField`, `FldGetTextHeight` and `FldGetNumberOfBlankLines`, before and after `FldRecalculateField` without drawing and with |
| `fieldheight` | `FldSendHeightChangeNotification`: the event it queues |
| `copystring` | `SysCopyStringResource` of a string of the probe's own |
| `appprefsdb` | `PrefSetAppPreferences` as the preferences' databases keep it, and `PrefGetAppPreferences` |
| `resedit` | `DmNewResource` and `DmRemoveResource` in a database of resources the probe makes |
| `storageholes` | The storage heap's small free runs as a probe starts: forty chunks of 2 bytes and forty of 4 made by `MemChunkNew` in heap 1, the bytes each takes; then forty of 2 by `DmNewHandle` after a database is made |
| `reslocks` | The lock counts of a program's own resources: its code 1 locked once as it runs, the others none, each lock and unlock counted |
| `prefshortcuts` | The ShortCuts panel launched; di chosen; Edit, its dialog; Cancel; Applications |
| `prefclock` | The General panel: Set Time, the hour's arrow up, OK; Set Date, the 15th; Applications |
| `prefset` | Auto-off read, set to 3, read, set back; the system preferences' 18 bytes each time; `SysSetAutoOffTime` of 180, then 120; the week's first day set to Monday and back; the four formats set as the Formats panel sets them, and back; the three volumes set and back; the default volumes set and read; each volume set to 0 and back, the levels after; the hard buttons' applications, choices 20 to 26, set to 'sync' and back |
| `prefformatset` | The Formats panel: HH:MM, D/M/Y, 1.000,00, Monday; Applications; the choices 1 to 7 after, the formats set back |
| `prefsound` | The General panel: System Sound Low, Alarm Sound Medium, Game Sound Off; Applications; the choices 8 to 36 after, the volumes set back |
| `prefmonday` | The week's first day set to Monday; the General panel: Set Date, the 15th; Applications; set back |
| `prefhours` | The time format set to 24 hours; the Date Book: New Event, 14, End Time, Cancel; Applications; set back; DatebookDB after |
| `prefbuttonset` | The Buttons panel: the Date Book button's popup, HotSync; Applications; launched again; the choices 20 to 28 after, the first set back |
| `prefautooff` | The General panel: Auto-off after, 3 minutes; Applications; Auto-off read after, set back |
| `maildelete` | Mail: the welcome opened, Delete, Yes; the Deleted folder; Purge Deleted, Yes; MailDB after |
| `mailfile` | Mail: the welcome opened, Menu, File, No; the Filed folder; MailDB after |
| `buttonpress` | The host presses the first hard button, 50 milliseconds, three times, the probe waiting in its own event loop: the button given to the probe, the Date Book's, no program's; then the scroll button up, down, up; each event and `SysHandleEvent`'s answer |
| `lowmem` | `StrLen` and `FldCalcFieldHeight` of a nil pointer; the processor's 48 vectors; what low memory holds after them, to the trap table |
| `keyglobals` | The Key Manager's globals, by low memory's 0x188: idle; then the scroll button's halves and the first hard button pressed, the byte of those down polled beside `KeyCurrentState` |
| `appinfoptr` | The long A5 points at beside what trap 0xA33C answers and writes; then the long made to point at a copy; DmGetResource with each |
| `fieldscroll` | A field of four lines: ten lines of linefeeds, and a text wrapping to six, scrolled down by three, by more than remains, by one, from tops reached in several ways; its lines after each. With the focus: scrolled by `FldSetScrollPosition` and `FldScrollField`, keys typed, text given by `FldSetText` at offsets 0 and 8, and to fields of forms not yet drawn, from a record, with `autoShift`, after `FldSetFont`; the attributes and lines |
| `memopage` | Fifteen memos added, the first of thirty lines; Memo Pad's list paged down, down, up with the scroll button; the long memo opened and paged down, down past its end, up |
| `addrpage` | Twenty addresses added, a name alone each; the Address Book's list paged down, down, up with the scroll button; the first address's view down and up |
| `addrlookup` | Twenty addresses added; the Look Up typed: z, eta 1, x |
| `todopage` | Twenty items added, priority 5, no due date; the To Do List paged down, down, up with the scroll button |
| `datepage` | The Date Book's day view with the scroll button down and up; its week view down; its month view down |
| `addreditpage` | The Address Book's edit view of the first address paged down, down, up with the scroll button; X typed; down, and Y typed |
| `expensepage` | Expense launched and stopped, so that it makes ExpenseDB; twenty items added, amounts "01" to "20"; Expense paged down, down, up with the scroll button |
| `mailpage` | Mail launched and stopped, so that it makes MailDB; twenty messages added, subjects "Note 01" to "Note 20"; the Inbox paged down, down, up with the scroll button |
| `mailreadpage` | The welcome message opened in Mail; paged down, down, up with the scroll button |
| `mailreadfont` | The welcome message in Mail: Menu, Options, Font..., bold and OK, then Done |
| `maildraft` | Mail's New: To, Subj and Body typed; To's view, Lookup, Done; Cancel and Yes; the Draft folder, the draft, Edit |
| `battery` | `SysBatteryInfo` read twice, with nil pointers, with only the percent's, and `SysBatteryInfoV20`; then 100 and 150 ticks after the start |
| `batteryagain` | `SysBatteryInfo` read again, either side of the battery's second read, waiting in `SysTaskDelay` |
| `batterypen` | `SysBatteryInfo` read around taps of the pen, between the emulator's reads of its battery |
| `qsortties` | `SysQSort` of two-byte elements compared by key only: all equal at sizes 2 to 12, and four patterns with ties; the order after and every comparison |
| `launcher` | The clock set; the Launcher launched; the silkscreen's Menu; the Calculator's button, which stops it |
| `launcherprefs` | The Launcher as `launcher` runs it: Applications pressed again, its category trigger, All; Options, Preferences, View By, List and OK; the Calculator's button. Taps 400 ticks apart |
| `launchercat` | The Launcher as `launcher` runs it: Menu, Category; the probe's own trigger, Games, Done; Applications; the Calculator's button. Taps 400 ticks apart, 800 for the dialog |
| `launcherinfo` | The Launcher's App menu, Info, then its Version and Records views and Done |
| `launcherscroll` | The Launcher's Info list paged by the scroll button |
| `dbheader` | `MemLocalIDToLockedPtr` of the probe's database's ID: its header |
| `launcherdelete` | The Launcher's App menu, Delete, the probe's row, Delete..., Applications, No and Done |
| `launcherbattery` | The Launcher left alone, pictured either side of the battery's second read |
| `launcherdeleteyes` | The Launcher's Delete of the probe, answered Yes, then OK |
| `prefdbopen` | `PrefOpenPreferenceDB`, unsaved and saved: what it opens, and resources found there |
| `deleteself` | `DmDeleteDatabase` of the running probe's own database |
| `launcherdeleteother` | The Launcher's Delete of a program's database the probe made, not running, answered Yes |
| `dbheap` | The storage heap's free bytes as a program makes and deletes databases and a record |
| `hotsync` | HotSync run as `launcher` runs the Launcher: launched; Menu; Conduit Setup; the Calculator's button |
| `datenotime` | The Date Book's Set Time as `datetimeend` opens it: End Time; No Time; OK |
| `datetimeup` | Set Time: End Time; the hours' up arrow; 7, before the start; OK |
| `datetimeup24` | The time format set to 24 hours; the Date Book; Menu, New Event, End Time; the hours' up arrow; the hour 7; the minute 45; the hour 7; OK; Applications |
| `hotsyncmodem` | HotSync as `hotsync` runs it: Menu, Modem Setup; the probe's picture asked for after |
| `hotsyncabout` | Menu, About HotSync; the Calculator's button |
| `hotsynclog` | Log; Done; "Enter phone #"; Cancel; the Calculator's button. The battery read only before |
| `alarm` | `AlmGetAlarm` and `AlmSetAlarm` of the probe's database and another: none, set, replaced, cleared |
| `alarmoff` | The probe's own alarms going off while it waits, each event given to `SysHandleEvent`; the second purged when triggered |
| `datealarmmemo` | As `datealarmoff`, the Date Book stopped before its alarm; Memo Pad launched, the Reminder over it, OK |
| `datealarmoff` | The clock at 9:54:52; the Date Book's 10:00 appointment given an alarm 5 minutes before; the Reminder when it goes off; OK |
| `memresize` | `MemPtrResize` and `MemHandleResize` to nought, then to 4; the handle locked while of no bytes |
| `datealarm` | The Date Book's Details..., Alarm, the units' popup, Hours, OK |
| `htal` | `SysLibFind`, `SysLibLoad`, `SysLibTblEntry` and `SysLibRemove` of the PADHTAL Library; `DlkControl`'s LAN sync and filter table; `DlkGetSyncInfo`, every pointer given |
| `semaphore` | Two resource semaphores made, one reserved and released, both deleted; one with a tag |
| `settitle` | FrmSetTitle on a form drawn and on a modal form drawn, shorter and longer |
| `memzero` | `MemHandleNew(0)` and `MemPtrNew(0)` |
| `dbdirectory` | Card 0's databases by `DmGetDatabase`, the ROM's: each one's name, attributes, type, creator, version and sizes; how many, and where those in RAM begin. `MemCardInfo`'s sizes; how many cards and RAM heaps; each heap's ID, flags and size |
| `dbsize` | `DmDatabaseSize` of a database made, empty, after records of 1, 2, 3, 4 and 10 bytes, an app info and a record removed; of the probe's own |
| `ramcontents` | The programs' databases in RAM as a probe starts: header, app info, and each record by size and CRC |
| `prefsysdb2` | The preferences' databases' resources by bytes, at the start, after the first hard button's program, the system's volume, the alarm's default volume and the auto-off time are set |
| `prefsysdb` | The preferences' databases' resources by bytes, at the start, after the time format and the week's start are set, and after private records are hidden |
| `ramsystem` | The system's databases in RAM as a probe starts: header, the preferences' resources by their bytes, others by size and CRC |
| `ramheaps` | The databases in RAM by size, and the storage heap's free bytes, as a probe starts |
| `osversion` | `SysGetOSVersionString`: its string and its chunk |
| `romtoken` | `SysGetROMToken` of several tokens on card 0, and of card 1 |
| `dbsetinfo` | A database made, its version, attributes and app info set with `DmSetDatabaseInfo`; its modification number after each |
| `addrcategory` | The Address Book's category list: Business chosen; Edit Categories, Home added; Home chosen; AddressDB after |
| `todocategory` | The To Do List's category list: Business chosen; Edit Categories, Home added; Home chosen; ToDoDB after |
| `memocatpage` | Memo Pad with every category named: Edit Categories, Cat 3 deleted, its list paged up, down, and up twice |
| `memocatfull` | Memo Pad with every category named: its category popup paged, Edit Categories, New, and Personal renamed as "Cat 3" and the merge refused |
| `memocatmerge` | Memo Pad's Edit Categories: taps past the list's items and on nothing; Business renamed as it was, as Personal and merged, then Personal renamed to nothing |
| `memocaterrors` | Memo Pad's Edit Categories where it refuses: Rename and Delete with none selected, Rename's Cancel, Delete's No, New with a name had, New with none; MemoDB after |
| `calcmenu` | The Calculator's Edit and Options menus: Copy, Paste, Recent Calculations and About Calculator |
| `calcmemory` | The Calculator's point, +/-, M+, C, a division by zero, MR, CE, MC and percent |
| `memoundo3` | Undo in Memo Pad of a Paste over a selection and of typing over one; MemoDB after |
| `memoundo4` | Pasting over a selection too long for Undo in Memo Pad: its alert, Cancel and OK; MemoDB after |
| `pastelimit` | How long a selection FldPaste keeps for Undo: its alert where it is longer |
| `keylimit` | A key over a selection too long to keep for Undo: FldHandleEvent of a character and a backspace |
| `fldchanged` | FldHandleEvent of a fldChangedEvent, a narrow field with and without the focus and a wide one |
| `fldinsertion` | FldSetInsertionPoint and FldSetInsPtPosition on a field of two lines: at 0, on its sixth line and past the end, with the focus and without |
| `graffiti` | Graffiti strokes drawn by the host, and the keys the system makes of them |
| `alphabet` | A Graffiti stroke for each letter, and the keys the reference makes of them |
| `numbers` | A Graffiti stroke for each digit, and the keys the reference makes of them |
| `objbounds` | FrmGetObjectBounds and FrmSetObjectBounds of a form's bitmap and its gadget: a bitmap's size is its picture's, and setting its bounds moves it only |
| `capitals` | Graffiti's shift and caps lock, and the keys the reference makes of letters under them |
| `punctuation` | Graffiti's punctuation shift, and the keys the reference makes of taps and strokes after it |
| `punctuation2` | Graffiti's punctuation: more strokes after the punctuation shift, and what each makes |
| `punctuation3` | Graffiti's punctuation: other strokes again after the punctuation shift, and what each makes |
| `freememory` | FldFreeMemory of a field whose text is a part of a chunk: whether the chunk is freed |
| `punctuation4` | Graffiti's punctuation: loops, waves, a cross and mirrored strokes after the punctuation shift, and what each makes |
| `dateviews` | The Date Book's week and month views, drawn |
| `dateweek` | The week view with an untimed and a 10:00 event: the block tapped, then its box |
| `datenav` | The Date Book's month and week views' arrows, and a day tapped in the month |
| `dategotomore` | The Date Book's Go To from the day view: taps on the weekdays' initials, below the month's last week, and right of Today; the earlier year's arrow; Cancel |
| `dategoto` | The Date Book's Go To: SelectDay's dialog, its months, its year's arrow, its days and its buttons |
| `datemenus` | The Date Book's menus: a pull-down's title tapped, Purge and About |
| `datetime` | The Date Book's Set Time dialog, SelectTimeV33: hours, minutes, the end, OK |
| `datetimelate` | The Date Book's Set Time of a new event: a tap on nothing, 7 pm, the hours paged down, 11 pm, the up arrow three times, OK |
| `datetimepage` | The Date Book's Set Time: the hours' arrows, No Time and Cancel |
| `datetimeend` | The Date Book's Set Time: the end first, its hour and minute, the start, OK |
| `midilist` | SndCreateMidiList: the System MIDI Sounds database, and its list by creator |
| `dateprefs` | The Date Book's Preferences: its arrows, the alarm preset, the sound popup drawn by the program, OK |
| `todoshow` | To Do's Show dialog, its sort chosen and the records sorted again, and About |
| `todonote` | To Do's Attach Note: a note typed into a new to-do's note view, and Done |
| `tododelete` | To Do's Delete Item: a new to-do deleted without its backup copy |
| `memoprefs` | Memo Pad's Preferences, its sort popup over the dialog, Alphabetic, OK, and About |
| `memosort` | Memo Pad's Preferences to Alphabetic, New Apple and Zebra; to Manual, New Mango |
| `addrmenu` | The Address Book's Edit menu, Undo of its empty Look Up, Options and About |
| `addrprefs` | The Address Book's Font, Preferences (sorted again) and Rename Custom Fields dialogs |
| `quicksort` | DmQuickSort by a comparator of the probe's: its calls, and the order after |
| `copyclip` | WinCopyRectangle from rectangles past their window's edges, before them, from a source clipped smaller, and a strip 176 wide onto the display, each onto stripes |
| `buttontop` | Buttons with rounded frames on a titled form's first rows, as Reversi's New Game |
| `strprintf` | StrVPrintF of each conversion, flag and width, the arguments laid out byte by byte, and StrPrintF once |
| `strprintfodd` | StrVPrintF of what is not listed: precisions, `#`, letters that are no conversion, a `%` at the end; on the retail ROM only |
| `fontdefine` | FntDefineFont of a font made by the probe: measured by each Font Manager call, drawn, defined again |
| `memsemaphore` | MemSemaphoreReserve and Release, nested and for reading, and a record written directly while reserved |
| `lcdaddress` | The display controller's screen start address register, read as a long and as two words |
| `lcdregs` | The LCD controller's other registers as Palm OS 3.0 leaves them, and those MineSweeper writes written and read back |
| `lcdgray` | The LCD controller's registers after WinScreenMode sets two bits deep and then one |
| `timer2` | The DragonBall's two timers' registers, and timer 2's counter read 200 times across a loop, as Galax reads it |
| `pwmregs` | The PWM's registers, the sound, and the UART's control register as Palm OS 3.0 leaves them, and the PWM written and read as Think does it |
| `autooffreset` | EvtResetAutoOffTimer, as PocketChess calls it: its answer, and 2,000 calls timed |
| `newhandle` | DmNewHandle, as Puzzle calls it, of four sizes: its handle, D0 and the error |
| `winenable` | WinEnableWindow and WinDisableWindow: a window's flags after each, off the screen, the display's, a form's and a modal form's |
| `waitwake` | Where in the tick a program goes on after EvtGetEvent and SysTaskDelay wait 1 to 12 ticks: TimGetTicks counted to the next tick |
| `trapcost20` | WinEraseWindow, as Klondike calls it: windows off the screen of 160 by 160 and 80 by 40, and the display |
| `trapcost21` | DmFindDatabase of a name none has, of the database made last and of the first made, with none, ten and twenty made; PrefGetAppPreferences finding none, saved and not; PrefGetPreferences; CategoryInitialize: as DietLog calls them at launch |
| `trapcost22` | FldDrawField of a field 160 wide and 12 lines high, underlined and not, with no text and 1, 5 and 10 lines of 10 and 30 characters, put in by FldInsert |
| `trapcost23` | FldInsert of a character and FldDelete of it at three places in 10 lines of 10 and of 30 characters, and FldDelete of a whole line and FldInsert of it back |
| `menusetactive` | MenuSetActiveMenu, as DicePro calls it with nil: what it answers, and the menu the menu key opens after |
| `lasterr` | DmGetLastErr after each Data Manager call PocketRace makes, a failed DmOpenDatabaseByTypeCreator first |
| `appinfo` | SysAppStartup's SysAppInfoType, as Space Trader reads it to load its code: each field, and how it stands to the program's code, stack and globals |
| `alerttrail` | An alert's height by how its message ends, as BattleShip's ends with a newline: none, one, two, ten lines and one, fourteen lines |
| `tablecustom` | The font and the clip a table's custom items are drawn with, after each other kind of item, and whether they are erased first, as PocketRace draws its scores |
| `resrecover` | MemPtrRecoverHandle of a resource's data locked, as Flytrap asks it of its song |
| `savebeyond` | WinSaveBits of rectangles reaching beyond the screen, and FrmDrawForm of forms saving behind that do |
| `dynheap3` | MemHeapFreeBytes of the dynamic heap after each of MemPtrNew of 1, 2, 3, 100 and 14,848 bytes, as ChessGenius asks, MemHandleNew of 10 and its lock, and two freed |
| `dynheap4` | The dynamic heap's free runs as a program finds them first thing: each largest run taken by MemPtrNew in turn |
| `traps35` | Traps 0xA304 and 0xA33C, WinSetColors and SysGetAppInfo in later Palm OS, as the 3.0 ROM answers them: what each writes and answers |
| `wincolors` | What WinSetColors changes of drawing on 3.0: rectangles drawn and erased, a line and a one-bit bitmap, in grays, red and indexes, at two bits and one |
| `winfirst` | WinGetFirstWindow and WinGetActiveWindow as forms, windows off the screen and windows made come and go |
| `drawover` | What fields and push buttons leave of what is drawn under them, as Sums and Star Battle draw theirs |
| `drawover2` | Push buttons with labels and a button drawn the first time over black, as Star Battle's Easy, Med and Hard |
| `grfdraw` | What GrfSetState draws of Graffiti's state indicator, as Flip Five sets caps lock |
| `hidebitmap` | A form's bitmap hidden once drawn, as Salvo hides its ships': the picture, its usable bit, the form drawn again |
| `traps36` | Crc16CalcBlock, DmDeleteCategory, PrefOpenPreferenceDBV10, LstEraseList, FldSetUsable and ErrExceptionList, as programs of the day call them |
| `errjump` | ErrSetJump's buffer, each long named by the register it holds; ErrTry with ErrThrow inside and without |
| `traps37` | LstGetSelectionText of a list with no texts and past its items, the long at address 0; TblSetRowSelectable |
| `buttonframes` | Buttons with bold, rectangle and plain frames, drawn |
| `unsavedinstall` | The preferences' databases' resources for a program installed a resource at a time |
| `unsavedinstall2` | The same after three seconds of events and a PrefSetAppPreferencesV10 |
| `unsavedinstall3` | DmDatabaseSize of each database in RAM for a program installed a resource at a time |
| `unsavedinstall4` | The preferences' counts after each of the calls the corpus's Database makes |
| `dlkprefs` | The Unsaved Preferences' resources and modification number before DlkGetSyncInfo and after it, twice |
| `listzero` | Lists of no rows, of no items, and of neither, drawn with their form and again |
| `listzero2` | The same lists' attributes, current and top items and counts as they are set up and drawn |
| `tablecheck` | A table of a check box and a custom item in each row, redrawn before its form is drawn, then drawn with it and again: each call's font |
| `checkshort` | Check boxes 8 to 12 high, one narrower than its label, in the standard, bold and large fonts |
| `todoreset` | The reset's ToDoDB: its record's attributes, unique ID and bytes, its application information |
| `prefv10b` | PrefGetAppPreferencesV10 of a creator with none: its buffer after |
| `datetodays` | DateToDays of months 0, 13 and 15, day 0 and the 31st of February, and DateDaysToDate of each answer |
| `createdates` | The dates DmCreateDatabase gives a database, beside TimGetSeconds, after a record and after it is closed |
| `trappatch` | SysSetTrapAddress of WinAddWindow, and the calls of the patch as forms, dialogs and windows on and off the screen are made |
| `traps38` | MemSetDebugMode; DmGetAppInfoID; DmFindSortPositionV10 and its comparator's calls; LstSetTopItem, and LstDrawList after; FplAToF of 44 texts |
| `traps39` | FplFToA and FplBase10Info of 37 floats, past the table of powers too; WinInitializeWindow of a form's window, its clip narrowed |
| `traps40` | The local IDs of a new handle, a record and a pointer, and what each is made again; DmSetDatabaseInfo of the dates |
| `handletable` | The storage heap's handles and free bytes as 400 records are made, past its table of pointers |
| `dmresetstates` | DmResetRecordStates of three records, one busy and one secret and dirty |
| `launchticks` | TimGetTicks and TimGetSeconds first thing as a program is launched |
| `launchticks2` | As launchticks, the program 30 KB longer |
| `launchticks3` | As launchticks, the program 15 KB longer; release ROM only |
| `launchinstall` | As launchticks, the program installed a resource at a time (`iii-30-install`) |
| `launchinstall2`, `launchinstall3` | As launchinstall, with 200 and 400 string resources more |
| `launchinstall4` | As launchinstall, with 30,000 bytes of globals more |
| `snddocmd` | SndDoCmd: tones of each loudness, length and pitch, waited for and not, and sndCmdQuiet; answers and ticks taken |
| `menuinit` | MenuInit on a form without a menu, the menu handed to MenuHandleEvent, opened, an item chosen, disposed |
| `ctlshow` | CtlShowControl and CtlHideControl before and after the form is drawn, and CtlSetUsable on a form drawn and not |
| `handlernil` | FrmSetEventHandler given a nil form, as Patience gives it; on the retail ROM only |
| `heapplace` | Where things a program is given are: each heap's start, chunks by pointer and by handle, a handle's top bit, a form, the globals, the stack, its code 1 and its handle |
| `prefheap` | Where chunks are made at a program's start, and after each call of the preferences |
| `switchheap` | Where the stack, the globals and new chunks are for a program switched to, twice, by itself |
| `dborder` | The order `DmGetDatabase` gives the databases in RAM in, as they are made, deleted, renamed and written |
| `oddargs` | What calls answer of arguments seldom given: a preference with too little room, strings to pointers, a font past the last, 3D frames wider than one |
| `oddargs2` | The flags a NaN compared raises, `FlpCorrectedAdd` just at its limit, resource semaphores used out of turn |
| `playsmf2` | What stops a tune `SndPlaySmf` plays: a key, a tap, a callback; its record given whole, and a range of channels |
| `tableboxtap` | A table's checkbox, date, own item and large label tapped below their highlight |
| `fldpast` | A field with its insertion point put past its text's end: typed in, backspaced, drawn |
| `tabtap` | A field's text with tabs in it, tapped along its line |
| `ctlzoo` | Forms of controls made at random drawn and changed |
| `lstzoo` | The same of lists |
| `tblzoo`, `tblzoo2`, `tblzoo3` | The same of tables, their items of every style; the debug ROM stops at a text item past the table's bottom, and is left out |
| `fldzoo`, `fldzoo2`, `fldzoo3` | The same of fields, written in, tapped, scrolled and given other bounds |
| `frmzoo`, `frmzoo2` to `frmzoo5` | Pairs of forms made at random, their size, frame and objects, one over the other, changed, moved and tapped |
| `tapzoo`, `tapzoo2` to `tapzoo4` | Forms of lists, popup triggers, scroll bars and menus made at random, tapped at random; keys not the probe's own are left out, the battery's coming by the clock |
| `drawzoo`, `drawzoo2` to `drawzoo7` | Lines, rectangles, frames, text, bitmaps, copies and scrolls made at random, with clips, patterns, fonts and underlines, in the display, a window on it and one off it |
| `strzoo`, `strzoo2` to `strzoo4` | The String Manager, the measuring of text and the dates' and times' routines called with arguments made at random: 300 calls each, what each answers and the text it leaves |
| `fltzoo`, `fltzoo2` to `fltzoo4` | The floating-point managers called with numbers made at random, near one another and far, in each rounding mode: 300 calls each, the answer's bits and the flags raised |
| `dynheap` | MemHeapFreeBytes of the dynamic heap first thing, MemNumHeaps, MemHeapDynamic and MemHeapCompact of each heap |
| `dynheap2` | As dynheap, with 8000 bytes more of globals |
| `dmsearch` | DmSearchResource by handle and by type and ID, of the program's own resource, the system's and none; MemHandleSize of their handles |
| `cpuspeed` | TimGetTicks about loops of DBRA, and of a long read of RAM or of the ROM with DBRA, each 2,621,440 passes |
| `trapcost` | TimGetTicks about 100,000 or 20,000 calls of TimGetTicks, SysRandom, StrLen, StrCopy, MemSet, MemMove and FntCharsWidth, at two or three sizes; retail ROM only |
| `trapcost2` | As trapcost, of WinDrawChars of 1, 7 and 28 characters and WinEraseRectangle of 40 by 20, 40 by 80 and 160 by 20; retail ROM only |
| `trapcost3` | As trapcost, of WinCopyRectangle, WinFillRectangle, WinDrawLine, WinDrawBitmap at three sizes or slopes, a handle locked and unlocked, and MemPtrNew with MemPtrFree; retail ROM only |
| `trapcost4` | As trapcost, of EvtGetPen, an event queued and taken back, EvtEventAvail, FrmGetActiveForm, FrmGetObjectIndex, FrmGetObjectPtr and KeyCurrentState; retail ROM only |
| `trapcost5` | As trapcost, of FrmDrawForm of a title and two buttons and of a title alone, DmNumRecords, DmQueryRecord, DmWrite of 16 and 160 bytes, DmGetRecord with DmReleaseRecord, and DmGetResource of the system's with DmReleaseResource; retail ROM only |
| `trapcost6` | As trapcost, of MemPtrNew and MemChunkFree apart, 200, 400 and 800 chunks made in a run and then freed, and PrefGetAppPreferencesV10 |
| `trapcost7` | As trapcost, of WinCreateOffscreenWindow and WinDeleteWindow apart, in a run and in turn, WinSetDrawWindow, WinGetDrawWindow and MemPtrUnlock |
| `trapcost8` | As trapcost, of WinDrawBitmap of bitmaps compressed by rows, 64 and 128 across and 16 and 64 down, every byte differing from the row above or none, and the same not compressed |
| `trapcost9` | As trapcost, of FtrGet, PrefGetPreference, PrefSetAppPreferencesV10, DmOpenDatabaseByTypeCreator with DmCloseDatabase, and WinCopyRectangle of 176 square from windows of 16 and 32, beside 16 and 32 square, at the display's corner, shifted and part off it |
| `trapcost10` | As trapcost, of WinDrawBitmap of 64 by 32 to the display at 0 0, 8 8 and 3 8 and off the screen at 0 0 and 3 0, and DmGetResource and DmReleaseResource of the probe's own code, timed apart |
| `trapcost11` | As trapcost, of WinDrawRectangle at three sizes, WinSetClip with WinResetClip, and WinDrawChars of ten characters clipped around all, half and none, and unclipped at columns 0 and 10 |
| `trapcost12` | As trapcost, of WinCopyRectangle of 17 by 16 from a window off the screen to the display, at shifts of 0, 1, 3, 5 and 7 within the byte and the other way |
| `trapcost13` | As trapcost, of WinCopyRectangle 16 rows high from off the screen to the display at widths 8 to 40, aligned, not shifted with parts of bytes, and shifted each way |
| `trapcost14` | As trapcost, of WinCopyRectangle of 16 by 16 from windows 16, 32 and 64 across, from rows 0 and 48, to the display's rows 0 and 40 |
| `trapcost24` | As trapcost, of WinCopyRectangle of the display onto itself each way, clipped past a window's left and top, with no window given, and in the other transfer modes, aligned and shifted |
| `trapcost25` | As trapcost, of WinDrawChars of ten characters cut at the display's left, top, bottom, right and two corners, and of characters the font has not, with FntCharsWidth of them; retail ROM only |
| `trapcost26` | As trapcost, of MemHeapCompact of the dynamic heap with no handles of the probe's, twenty, forty and those freed, and of the storage heap with and without twenty records made; and of DmGetNextDatabaseByTypeCreator of none, a program of the ROM, a database of the reset's, any, and one made |
| `trapcost27` | As trapcost, of WinDrawRectangleFrame of six frames, WinDrawGrayRectangleFrame, and WinDrawRectangle and WinEraseRectangle with corners of 3 and 6, each at three sizes |
| `trapcost28` | As trapcost, of FntLineWidth, FntWordWrap, FntWordWrapReverseNLines, WinInvertRectangle and SclSetScrollBar, as Mail draws its message with them |
| `penload` | A loop of the program's own timed with the pen up, held and dragged |
| `showfocus` | A form's fields hidden and shown again as its focus is on one of them, or on none: whether the insertion point is enabled and where, the form's focus, and the display |
| `playsmf` | SndPlaySmf of each of the System's MIDI sounds: the duration it gives and the ticks it holds the program, whole; the first again at other loudnesses and in part |
| `rightfield` | Where the insertion point is in a field of one line aligned right, one aligned left, and one narrower than its text |
| `trapcost15` | As trapcost, of a game's loop of nil events: EvtGetEvent with no wait, SysHandleEvent, MenuHandleEvent and FrmDispatchEvent, each 2,000 times |
| `trapcost16` | As trapcost, of WinDrawBitmap of 8 by 8, 16 by 8 and 8 by 16 to the display at columns within and across the display's words, at rows 0 and 68 |
| `trapcost17` | As trapcost, of TimSetSeconds of the time it is, and of a day later and back |
| `trapcost18` | As trapcost, of WinSaveBits and WinRestoreBits of screens that compress and that do not, across 16 to 160 and 20 to 160 lines high |
| `trapcost19` | As trapcost, of TimGetSeconds, as Dali Clock waits for the second to turn |
| `secondturn` | The ticks at which TimGetSeconds turns, three times |
| `randomcreate` | SysRandom first thing and after DmCreateDatabase, a database deleted and made again and a second made; and the ticks 30 made and deleted take, in turn and in a run |
| `graylines` | WinDrawGrayLine's black pixels along columns at even and odd x and rows at even and odd y, drawn from either end |
| `sysrandom` | SysRandom from the seed the reset leaves, and after seeds of 1, 12345, -1 and 0x7FFFFFFF |
| `keyrates` | KeyRates: the rates the reset leaves, rates set and read back |
| `prefv10` | PrefGetAppPreferencesV10 and PrefSetAppPreferencesV10: before any are set, set, read back at other versions and sizes, and as the later calls and the preferences databases see them |
| `gotoregs` | What FrmGotoForm leaves in D0, set beforehand to values of the probe's |
| `sortdeleted2` | DmFindSortPosition among one-letter records, some deleted: after a run of equal records, and after the record below a deleted middle with records not deleted beyond |
| `sortgone` | DmInsertionSort and DmQuickSort of 6 and 20 records, some deleted or archived at the start, the middle and the end: the calls, the changes counted and the order after |
| `quicksort2` | DmQuickSort of 11 to 93 records, keys with ties, equal, rising and falling: its calls, the changes counted and the order after |
| `sortmod` | DmInsertionSort and DmQuickSort of records in order, one moved, two moved and none: the modification number before and after |
| `expensesort` | Expense's New Taxi and Lunch; Show..., Sort by Type, Distance Kilometers, OK |
| `dateoptions` | The Date Book's Font, Display Options and Phone Lookup, from its day view |
| `datelookup` | The Date Book's Phone Lookup: the Address Book launched to look up a word, and cancelled |
| `datepaste` | The Date Book's Phone Lookup finding one address, pasted over the word, the appointment grown |
| `datechoose` | The Date Book's Phone Lookup listing addresses, one chosen and added at the insertion point |
| `datearchive` | The Date Book's Delete Event, its backup copy kept: the record archived |
| `datedelete` | The Date Book's Delete Event, its backup copy unchecked: the record deleted |
| `datenote` | The Date Book's Attach Note: its note view, and Done with the note empty |
| `datewrite` | The Date Book's note written: keys typed into its note view, and Done |
| `insertsort` | DmInsertionSort by a comparator of the probe's: its calls, and the order after |
| `memograffiti` | A memo written in Graffiti strokes drawn by the host in the ROM's Memo Pad |
| `silkscreen` | The silkscreen's buttons, as `EvtGetPenBtnList` gives them |
| `scrollbar` | Scroll bars drawn, of values, ranges and pages |
| `scrollpen` | A scroll bar under the pen: its arrows, its track and its car tapped, an arrow and the track held, the top's arrow at the top, and beside it |
| `tapsrepeat` | `taps`'s repeating button held 1,020, 2,460 and 300 ms, the time of each repeat |
| `pendrag` | The pen dragged across the display and down and right: its moves, and where it is lifted |
| `scrolldrag` | `scrollpen`'s bar, its car dragged down, up, off the bar, past its end and just past it |
| `fieldselect` | `fields`'s field of lines given two lines of text, dragged over along a line, across, back, below the field and off its side, and tapped |
| `tabledrag` | `tables`'s table, the pen put down on a label, the checkbox, the number and the custom item and lifted off them, or off and back |
| `datedrag` | The Date Book's day view, "Lunch" at 11:00, its time dragged down to 2:00, then 2:00's description dragged up |
| `formhelp` | An alert's and a dialog's "i" tapped: the Tips, short and long, the short one's hidden arrows' places tapped, the long one's arrows tapped and held, Done, and the alert's or dialog's OK |
| `tabletime` | `tables`'s table, its fourth column time items of six times, one none, drawn in 12 and 24 hours; a label tapped, then a time, then the time of none |
| `tododrag` | To Do's "Call Bob Smith now", its description dragged over twice, then the first row's tapped |
| `addrdrag` | The Address Book's new "Smithson", its last name dragged over, the first name tapped, Done |
| `memodrag` | Memo Pad's new memo dragged over into the empty line below, tapped, and dragged back before its start |
| `launch` | What each launch code gives a program; injection against a tap |

### What the first probes found

Recorded on Palm OS 3.0, on the retail ROM and the debug ROM. None of it is
in the documentation; all of it is what an engine has to do to agree.

| Probe | Found |
| --- | --- |
| `rectops` | `RctGetIntersection` of rectangles that only touch, or do not meet, writes a rectangle of all zeros. `RctInsetRectangle` past nothing leaves a negative extent. `RctOffsetRectangle` wraps at 32767 |
| `strings` | `StrIToA` of -2147483648 answers `-(`: it negates, and the digit it then finds is not one. `StrAToI` skips no leading space, and wraps past 2147483647. `StrStr` does not find the empty string. `StrCompare("abc", "ab")` is 152, not 99: it does not compare character codes. `StrToLower` leaves characters above 127 alone. `StrNCat`'s count is of the whole destination, terminator included |
| `strings`, the two ROMs | `StrNCopy` with room to spare writes one terminator on the retail ROM and leaves the rest; **the debug ROM fills the rest with `0xFE`**. The only record of any probe so far on which the two ROMs differ |
| `collate` | `StrCompare` is the difference of two values from a table, at the first place the strings differ; a string's end is nought. Lower case is before upper, and an accented letter after its plain one. `StrCaselessCompare` has a table of its own, in which case and accents are one value. The same on both ROMs |
| `memory` | A handle is the address of its chunk's pointer, and handles are four bytes apart. Chunks by handle are made from the bottom of the heap, eight bytes between them; chunks by pointer from the top, into whatever holes are there. A chunk's size is as asked, not as rounded. Growing a chunk that is locked, or has no handle, with another after it is `memErrChunkLocked` (257); unlocked, it moves. `MemCmp` answers the difference of two bytes as a byte: `abc` against `abd` is 255, never below nought. There are three heaps; the dynamic one is 93,056 bytes. The same on both ROMs |
| `memory`, by its failures | Three calls stop the device and are not in the probe. `MemPtrRecoverHandle` of a chunk with no handle is a fatal error, "MemoryMgrNew.c, Line:1812, Not a Handle" (seen on the screen, not recorded). `MemPtrCardNo` does not come back. `MemPtrDataStorage` is a trap of 3.5's, past 3.0's table |
| `features` | The ROM's table has two features, the ROM's version `03003000` and the processor `00010000`; the RAM table six, the country, language, encryption and display depth and the versions of the net and infrared libraries. No such feature is error 3074, and the value is left as it was. A feature of the ROM's cannot be unregistered: it is not found |
| `time` | Every fourth year is a leap year, 1900 and 2100 too. `TimDateTimeToSeconds` holds nothing to its range: month 13 is the year after, day 0 the day before, 24:60:60 a day and an hour and a minute on. `TimAdjust` and `DateAdjust` stop at the first day; `DateAdjust` at the last of 2031, where a `DateType`'s seven bits of year end, and a day past it by `DateDaysToDate` is 1904 again. `DayOfMonth` is the week of the month times seven and the day of the week |
| `datamgr` | A new record is busy and dirty, and stays dirty released clean. `DmSetRecordInfo` sets every attribute as given, busy too. `DmQueryRecord` of a record marked deleted is nil. `DmNumRecordsInCategory` counts no deleted record and no secret one, unless the database was opened to show them. `DmMoveRecord` puts a record before the one that was at the index asked. The modification number goes up by two for a record made or removed and by one for any other change, a dirty release among them. Record IDs begin with low bits 1 and the rest the system's, different on the two ROMs, so they are recorded from the first |
| `datamgr`, by its failures | Two calls are fatal errors on the retail ROM and are not in the probe: `DmWriteCheck` past a record's end ("DataMgr.c, Line:5206, DmWriteCheck failed") and `DmMoveRecord` from past the end ("Line:6503, Index out of range"), both seen on the screen |
| `float` | A routine that answers a double writes it through a pointer, its first argument: the SDK's declarations of `_d_add` and `FlpAToF`, which answer it, cannot be called from gcc. `FlpFToA` writes eight digits, `1.2345679e08`, nought as `0`, and refuses (1665) any number whose decimal exponent is not between -91 and 98. `FlpAToF` keeps its digits in thirty-two bits that wrap, reads two digits of exponent (`1e400` is `1e40`), knows no `E`, `+` or space, and starts the fraction's count again at each point (`1.2.3` is 12.3). An invalid operation's NaN is all ones; a NaN operand comes back quieted with its payload. `flpDownward` rounds up. The FPSCR has every flag raised when a program starts |
| `draw` | A probe can see the screen: the display window's `displayAddrV20` is its bits, a bit a pixel, and every picture is recorded a row at a time. A line is Bresenham's from the end with the lesser coordinate along its longer axis, its ends first brought inside the clip and rounded to the nearest pixel. A negative height draws the rectangle above. The pattern a program starts with is gray, `AA55AA55AA55AA55`. A gray line's checkerboard is the screen's; a gray frame's is counted from its rectangle |
| `corners` | A rounded corner is no circle that a formula of the diameter reproduced: the shapes are a table, every diameter from 0 to 40 measured. A frame's outside edge is another table, not the fill's of any diameter. A corner of diameter `d` needs a rectangle `2d - 1` wide, or its rows are not drawn; a rectangle too short for both corners draws the rows between them even past itself, so one pixel with corner 7 is four. A shadow is the same whatever the frame's width, two pixels out; a 3D frame with square corners is its right and bottom sides only |
| `cornersoff` | Rounded corners erased and drawn in a window off the screen, and copied to the display: the same corners as on it. A window just made holds what its memory held, so a pixel that a rounded erase spares there is told by no record |
| `copy` | A window on the screen says the display's size and bits in its structure, not its own, and its clipping bounds in its own coordinates; one off the screen its own, and flag `0x4000`. A created window is not drawn until `WinDrawWindowFrame`, and deleting it with erasing erases its frame. At one bit `winErase` and `winSwap` change nothing; `winMask` clears where the source is black. `WinScrollRectangle` leaves what it vacates as it was, and says it vacated as much as the distance, even past the rectangle. An enum argument is one byte |
| `clipoutside` | WinClipRectangle of rectangles wholly outside the clip, or touching it: across cut to nothing at the clip's edge, its left at most its last column; down its top at most its last row, one below one high and of no width |
| `textedge` | Text past an edge of the clip that shows one column or row of itself is not drawn, inverted or erased at all; showing two, it is |
| `textedge2` | Text that runs across an edge is drawn to it, a character showing one column too, in any of the three fonts; it is the whole text that is left out where it shows one. PalmLoom agreed with no change |
| `text` | Eight fonts; a character a font has not is as wide as its missing-character glyph, 5 in the standard font. `FntCharsWidth` counts a tab and a newline as wide as their glyphs and `FntLineWidth` takes a tab to the next stop of 20; `FntCharsInWidth` stops at a newline, drops spaces at the end, and says whether all of it fitted. `FntWordWrap` lets spaces run past the width, breaks a word that will not fit on a line of its own wherever it stops fitting, even before its first character, and then `FntGetScrollValues` and `FntWordWrapReverseNLines` do not come back; nor does the latter of an empty string |
| `forms` | A form resource is its `FormType` as in memory: a `WindowType`, the form's fields, then its list of objects (pointer nil) and each object, its text after it (pointer nil). `FrmGotoForm` queues `frmCloseEvent` to the active form, then `frmLoadEvent` and `frmOpenEvent`, their data the form's id and the rest nought; `FrmPopupForm` the last two. Making a window active brings a `winExitEvent` from the last, if any, and a `winEnterEvent`, whose exited window is the one last left even after it is gone. Points in events are in the active window's coordinates; window events give the last nil event's point again. A form deleted and another made is in the same chunk. `FrmDispatchEvent` to a form with no handler, and `FrmGetObjectIndex` of an id not in the form, are fatal errors. `CtlSetValue` of 7 is got as 1; a group's selection is the control's index. `CtlSetUsable(false)` and `FrmHideObject` of a list change nothing to be seen, even when the form is drawn again; `CtlSetEnabled(false)` draws no differently. Drawn: a title is a tab of bold text on a two-row bar, a modal form's a centred bar 12 rows deep; buttons have round frames, push buttons square ones, selector triggers gray ones with text 3 from the left; a popup trigger's arrow is four lines, not a glyph; a list inverts its current item's row the first time it is drawn and its text alone after |
| `fields` | `FldInsert` puts text at the insertion point, or over a selection, which is left empty where it began; it fails, changing nothing, where the text would pass the field's limit or the field cannot be edited, and otherwise queues a `fldChangedEvent`, one a field. A key typed into the focused field queues none, and leaves the selection as it was. `FldDelete` leaves the insertion point where the text went; `FldSetFont` puts it at the selection's start. `FldSetTextPtr` does not draw. A field's text height is its lines shown with text, one where none has; `FldScrollField` goes past the last line. The insertion point is on the last column of the text before it; whether it is showing is the time's, so the probe turns it off for each picture and records where it is. A field's underline's dots begin at its left on every line; its selection is inverted after the underline. A tap in a field queues `fldEnterEvent` and the pen's event is said not handled; the insertion point goes to the boundary nearest the pen. Where the pen lands is the digitizer's doing: two roundings, not one factor (`events.rs`, `read_pen_requests`; `tables`) |
| `menus` | A form's menu is loaded the first time the menu key or the command stroke asks for it; `MenuGetActiveMenu` is nil before. A letter with the command key's modifier is not a shortcut: the command stroke (`vchrCommand`) is, and shows "Command:" bottom left, then the item's name, and queues its `menuEvent`; an unknown letter takes the status away. The pull-downs' and titles' bounds are the compiler's, in the resource. The bar's frame and shadow are erased before it is drawn, a pull-down's are not. Items and titles are bold, a shortcut the bold font's command stroke and the letter. An item is chosen as the pen goes down, not when it is lifted. The pen down outside the active window makes the window under it active first: those window events say the pen's point made the draw window's, then made it again. A menu event's fields other than its type and item are the system's stack, which differs between the ROMs, and are not recorded. The menu's windows are named by its structure, not by address. A tap on the title gives `frmTitleSelectEvent` and opens nothing |
| `tables` | A table in a form's resource is its `TableType`, then its columns' attributes, rows' and items', the pointers nil; pilrc gives every column a space of one after it, every row a height of 11, usable and selectable. Rows are drawn from the top row, the usable ones only, each under the last while they fit, and the rest of the table erased; columns, the usable ones, each after the last and its space. A checkbox item is the checkbox glyph; a label its text and a colon, to the right; a number in bold, centered; a date its month and day, three in from the right, or, none, a line six wide; a custom item calls the column's routine with the table, row, column and the item's rectangle, the font bold while it runs and as it was after the table is drawn. `TblRedrawTable` draws the invalid rows; `TblGetLastUsableRow` is the last row placed. The pen on an item queues `tblEnterEvent`, handled; that turns a checkbox over, or inverts the item and puts back the one selected before, and queues `tblSelectEvent`, whose pen fields a checkbox's leaves as the stack was. Below the rows the pen is not handled. pilrc's package overruns its heap on a table of three columns or more on a 64-bit host, so the toolchain builds it from the same release with that mended (`toolchain/Dockerfile`) |
| `memopad` | The ROM's Memo Pad runs inside `SysAppLaunch` with globals of its own (`sysAppLaunchFlagNewGlobals`) and the probe's stack, to its first screen, and stops when Applications is tapped: `SysAppLaunch` answers 0, Memo Pad 0, and the screen is the probe's again, blank. MemoDB is there before, made at reset. What the screen looks like is the ROM's, and recorded by hash only. The ROM's forms are as pilrc's but for their pointers -- to the objects' list, to each object's text, to a table's rows -- which are addresses left by the tool that made them, not nil: they are placed after their fields whatever they say. A popup trigger's label and arrow are centered in its height, one row down in Memo Pad's, 13 high. Recorded with `PALMLOOM_TRACE`, the host writes every system call's trap and where it was called from, between the records: for finding what a program calls, never committed |
| `memodb` | After a reset the system preferences are eighteen bytes, version 4; Memo Pad has none (`noPreferenceFound`, nothing written); `ExgRegisterData` answers 0. MemoDB is Memo Pad's default image: two records of attribute 0x40 (dirty, category 0), their IDs and sizes the image's, its app info 282 bytes with the categories Unfiled, Business and Personal, and its modification number 65; bytes by CRC only. `DmQueryNextInCategory` finds the first of the category from the index on, and leaves the index where none is; `DmSeekRecordInCategory` moves to the first that way and then by the offset, `dmErrSeekFailed` and the index the last found where it runs out; `DmPositionInCategory` counts those before; `DmQueryRecord` past the end answers nil and `dmErrIndexOutOfRange`, where `DmPositionInCategory` past the end is fatal |
| `category` | `CategoryGetName` of all categories is "All". A popup trigger given a label is as wide as it and 17, its anchored edge kept. `CategorySetTriggerLabel` cuts a name wider than 54 in place to what fits with "..." after it, and makes it the label |
| `memoedit` | A key typed in Memo Pad's list starts a new memo of it, and the rest go into the memo; Done puts it in its sorted place, among the defaults. MemoDB after: three records, all dirty, the new one's ID the database's first (its low twelve bits 1: MemoDB's seed was the system's, as a new database's), its text the keys', and the modification number 76 from 65. The rest of an ID is the system's and differs between the ROMs, so only the low twelve bits are recorded, in Memo Pad's preferences too, whose two bytes of padding are left as the stack was and not recorded |
| `charattr` | `GetCharAttr`'s table, the same on both ROMs |
| `sorting` | `DmDetachRecord` takes a record out, `DmAttachRecord` puts a chunk in as a new record, dirty, with the next ID, at the index or the end, or in place of one, whose attributes and ID it keeps and whose chunk it gives back; each adds one to the modification number. `DmFindSortPosition` halves from the whole, high past the last: less, the middle is the new high; more, the new low is past it; equal, it goes on through the records after until one is not equal. A deleted middle is passed over for the nearest live record before it. The comparator is given the new record, the other, the number asked, the new record's information, the other's attributes and ID, and the app info |
| `sortdeleted` | `DmFindSortPosition` with deleted records before the middle: where every record from the middle to the first is deleted, the place is 0 and nothing is asked; "bDF", greater than b, the place 1, only b asked |
| `texthandle` | `FldSetTextHandle` locks the chunk while the field has it, and puts the insertion point and selection at the text's end; nil unlocks it. A key typed into a block too small grows it by sixteen. `FldCompactText` makes the block the text and its terminator |
| `memodelete` | Memo Pad follows a tapped row with `EvtGetPen` until the pen is lifted. Details is a modal form with help: at its title's right a round white place, and in it the symbol font's character 10. A checkbox, as a popup trigger, is as low as its text is centered in its height. `FrmDoDialog` draws the confirmation, whose bitmap object is a `Tbmp` of the System's, and answers the button tapped. A form's frame is erased whole, its round corners too. Deleted with its backup kept, the memo is archived -- deleted, dirty and still busy, its chunk kept -- and moved to the end, the modification number up by two |
| `memomenu` | The Menu button makes the menu key. A pull-down's erasing runs from its top row to the row under its shadow, from two columns left of it to its shadow, its corner pixels left; what is saved behind it is that and its frame. Its shortcuts' letters are as far in from its right as the widest of them and two more, the command stroke before them. `MBAR` 1000's pointer to its pull-downs is a stray one (0913341C): they follow the bar. Memo Pad stopped with its menu open: `FrmDeleteForm` calls `MenuDispose`, which puts back the pull-down's bits and then the bar's, after the form is erased. A tap waits for the pen before it to be lifted |
| `memofont` | `FontSelect` loads the System's form 11900, turns on the push button of its group 1 whose font is the one given (the buttons' fonts are 0, 1 and 7), and does it as a dialog. `FrmDoDialog` lets go of the active menu, turns a push button on as it is tapped and its group's others off, and on a button erases the dialog, putting the bits behind it back, before making the form before active again. A control's label is clipped to the control and centered rounding down, so the large bold font's 15 rows in a push button 14 high begin a row above it. Memo Pad then calls `FrmUpdateForm`, and draws its list again in the font chosen |
| `memoclip` | The form takes the system's Edit menu (10000 to 10004) for its field with the focus: Select All is `FldSetSelection` of the whole text, Cut `FldCut` (the clipboard, then `FldDelete`), Paste `FldPaste` (`FldInsert`), each change a `fldChangedEvent`. A selection's inverting takes in each line's linefeed, as wide as the font has it. A memo cut empty turns Graffiti's shift up, and the edit view's indicator shows the symbol font's character 15; pasting leaves it. The edit view's pull-downs: a separator's dots where the pull-down's column and row add to an even number; a pull-down's erasing takes a column past its shadow too, below its top row. The insertion point blinks, on about 14.7 to 15.0 seconds in and off at 15.3 to 15.6: the pictures are taken when it is off |
| `memoundo` | Screens by hash; MemoDB's bytes by CRC. `FldUndo` after keys typed sounds and changes nothing: typing leaves nothing to undo. A typed key that scrolls the field queues `fldChangedEvent`, and Memo Pad sets its scroll bar. Undo of a Cut is `FldInsert` of the clipboard's text where the cut was, the selection empty; Undo again sounds. The menu opens again on the menu last pulled down: the probe taps its items without its title |
| `memoundo2` | Screens by hash; MemoDB's bytes by CRC. Undo of a Paste over nothing selected is `FldDelete` of what went in, then `FldInsert` of what was selected, nothing; Undo of backspaces one after another `FldInsert` of the characters they took, all of them. A Paste whose text ends in a linefeed turns Graffiti's shift up; a tap within a line of a field that shifts by itself turns it down (`GrfFieldChange`) |
| `scrollvalues` | `FldGetScrollValues` answers the top line, one more where the top line follows a linefeed (not where it follows a line wrapped, `fields`); the lines of text counting the empty one after a linefeed at the end, which `FldGetTextHeight` does not count among the lines shown, nor `FldGetNumberOfBlankLines` among the blank. The insertion point after `FldSetScrollPosition` is what the field kept of a line that has moved: not recorded |
| `preference` | After a reset: version 4, country 23, and the hard buttons' creators `date`, `addr`, `todo` and `memo` for choices 20 to 23; the sound volumes, choices 30 to 32, 64; the debug ROM stops at choice 37; the five number formats' separators `,.` `.,` ` ,` `'.` `',`. ROM programs pass these enumerations as a byte, in the first of the word pushed |
| `calculator` | The Calculator's buttons are bitmaps compressed by scan line, and over them buttons without a frame, which erase nothing. Its display is a single-line field, right-justified, 18 high in the LED font's 19 rows: the line is drawn anyway, clipped to the field. A key's click is `SndPlaySystemSound`. Stopped, it leaves its screen |
| `todo` | To Do's description column is text items, with a note's glyph (the symbol font's 11) at the right of one that has a note. Each is loaded by To Do's routine into the table's own field, which the table makes usable, editable and underlined in gray before calling it, and is drawn there. A field's gray underline has its dots on the window's even columns, whatever the row. A table's number is centered rounding up. With nothing to scroll, `FrmUpdateScrollers` hides both arrows. Each reference's clock is fixed run to run but differs between the two (1998-01-01 at 02:02:21 and at 15:11:07 when a probe asks), so it is never recorded |
| `address` | `DmSeekRecordInCategory` that finds a record leaves no last error, where others keep the one before: the Address Book asks `DmGetLastErr` after each seek, a failed one first. `FntCharsInWidth` stops at the string's NUL, whatever length it is given. `FrmGetObjectIndex` finds a bitmap by its resource's ID (1710, the record view's), and `FrmHideObject` hides it. `FrmUpdateScrollers` with something to scroll shows both arrows, the symbol font of seven's 1 and 2 where each can scroll and the gray 3 and 4, disabled, where it cannot. `FrmSetCategoryLabel` moves the label to end at the form's right. The list's Look Up field blinks its insertion point, off 1.75 to 2.0 seconds after the launch |
| `timetext` | Times: the minutes two digits, the hour unpadded; the twelve-hour formats give midnight as 12, and "am" or "pm" after a space; format 6 is the hour and "am" or "pm", format 7 the hour alone. Dates: the short formats' year two digits, the long formats' four; month names in English, three letters but in format 10. `DateToAscii` has 15 formats in 3.0: in format 15 the release ROM writes nothing and the debug ROM fills the string with 0xFE |
| `datebook` | The Date Book finds its own database by `DmGetNextDatabaseByTypeCreator`, opens it for its resources, and makes DatebookDB, its app info by `DmNewHandle`, `MemHandleToLocalID` and `DmSetDatabaseInfo`, and the backup attribute (8) set. Its title is the clock's date, by `DateToAscii` and `FrmSetTitle`. A text item with no text is drawn all the same, its field's gray underline. A push button drawn the first time draws its frame and label and erases nothing under it, inverting its bounds when on, so the view buttons invert their bitmap's dots; drawn again it erases first |
| `dateedit` | `DmQueryRecord` that finds its record leaves no last error, as a seek does. `SysInsertionSort` calls the program's comparator. `TblGrabFocus` calls the column's load routine, editable, gives the table's own field the text, from its offset in the record's chunk, the item's bounds and font, 255 characters at most, and inverts the row's items in each other column that shows editing, corners of 3; every column shows editing until the program says not. Typing grows the chunk, the record's other bytes kept, by the 16 a field's text grows. `FrmSaveAllForms` sends the form's handler a `frmSaveEvent`. `TblReleaseFocus` compacts the text, calls the save routine, lets the field's focus go, puts the inversion back and lets go of the text. The appointment's flags have a reserved low byte that the Date Book leaves as its stack had it (0xFE on the reference): not recorded |
| `datedetails` | A tap on an empty text item that shifts itself sets Graffiti's shift, as `FldGrabFocus` does. `TblGetItemFont` answers an item's font. `DateToDOWDMFormat` is the day's three letters, a space and the date: "Thu 1/1/98". `CtlSetLabel` makes a selector trigger as wide as its label and 4, made odd: "Thu 1/1/98", 48, in 53, but "None", 21, in 25. An alert's message wraps at 122 or 123, a line of 122 kept whole; its framed rectangle is erased first, the frame's rounded corners white over what was behind; the Date Book's own alert is found in it. `FrmEraseForm` of a form erased already does nothing: the Date Book erases its dialog, then `FrmReturnToForm` erases it again, and the day view behind stays. OK on a private appointment shows the alert, then saves the record private (0x50) |
| `daterepeatmonth` | Screens by hash. Every day; January 1st every year; the 1st of every month, then by day the 1st Thursday; 2 typed after Every's 1, every 12th month. The record repeats monthly by day (03), no end (FFFF), every 12 (0C), on the first Thursday (04) |
| `daterepeat` | Screens by hash. Change Repeat, Week, Monday, End on, Ending On, the 31st, OK, OK all agree. The record repeats weekly (02), ends 1/31/98 (BC3F), every week (01), on Monday and Thursday (12); its reserved bytes not recorded |
| `daterepeatcurrent` | Screens by hash. Delete Event... of a repeating appointment asks Current, All or Cancel, its buttons as `alertwide` measures; Current deletes this occurrence, the day left empty, and the record has an exception of 1/1/98 |
| `daterepeatall` | Screens by hash. All, then Delete Event's alert with Save archive copy on PC checked; OK leaves the day empty and the record archived, attributes 192 |
| `todoedit` | `TblInsertRow` moves the rows from it down one and marks it invalid; To Do sets the rest. The columns that show editing are inverted as one box, from the first's left to the last's right, corners of 3. A database made from a default image has its records dirty, as `DmNewRecord`, `DmSetRecordInfo` and `DmReleaseRecord`, which make them on the device, leave them. To Do's own first record, the ROM's text, is recorded by size and hash |
| `todocheck` | A tap on a to-do's checkbox turns it over and sets the high bit of its priority byte, 0x81 after: nothing new |
| `todocomplete` | Screens by hash. Record Completion Date dates the to-do checked off today: its first three bytes BC 21 81, 1/1/98 and priority 1 done, and 1/1 shown with Show Due Dates; Show Completed Items cleared leaves the list empty |
| `todopurge` | Screens by hash. Purge's alert with Save archive copy on PC checked; OK empties the list, the to-do left deleted, attributes 192. Call purged with the box cleared is left so too |
| `tododetails` | A tap on a table's text item, not on its note's glyph, begins its editing: the column's load routine called, editable, the table's field given the text and the item's bounds, the other indicator columns inverted, a `tblSelectEvent` queued, the focus the table's and the insertion point where the pen went down; To Do, finding the table editing, does not open the note. A tap on a control while a table edits ends the editing first: the save routine called, the inversion put back. `FldSetText` gives a field text from an offset into a chunk, not drawn. `LstSetSelection` sets a list's item; `LstGetSelectionText` answers its text. `FrmSaveAllForms` sends `frmSaveEvent` to each open form, the topmost first, each made active: To Do's list, under the Details dialog, finds its own table in the active form. The priority push buttons and OK save priority 3 |
| `tododue` | Screens by hash. Agreed from the first: the Due Date popup, Tomorrow as Fri 1/2/98; Show Due Dates and Show Categories, the description wrapped beside them; the list's category popup and Personal; its date popup and Choose date..., the System's Due Date, the 15th as 1/15. The record: due BC2F, priority 1, attributes 0x42, category 2 |
| `todofont` | To Do's menus, its Phone Lookup alert with nothing edited, and `FontSelect` agree as they were. `CategorySetTriggerLabel` erases the popup trigger's own rectangle, not a pixel round it: the title's line under To Do's category trigger stays. To Do's preferences are 14 bytes, version 3; byte 13 is padding the stack leaves |
| `fontstop` | `FrmAlert` and `FontSelect` run `FrmDoDialog`, whose loop calls `SysHandleEvent`: the Applications button's key makes `SysUIAppSwitch` queue `appStopEvent`, and the dialog, given it, queues it again and ends as its default button -- the alert's OK, Select Font's Cancel, the font not changed. The pen's lifting is the dialog's: no `penUpEvent` after. To Do then stops as from its list |
| `addredit` | `GetCharCaselessValue` gives the table `StrCaselessCompare` compares by (case:expensenew found it takes no argument and answers the table's address). `TblSelectItem` selects as the pen does. A popup trigger item is its list's item and a colon, to the right, and four before it the triangle a popup trigger has. A text item whose load routine gives no text is edited with none. The inverted edit indicator is one line of its item's font tall, in a taller row. `FldGrabFocus` of an empty field that shifts itself puts Graffiti's shift up, drawn. `FrmCloseAllForms` makes each open form active and sends its handler a `frmCloseEvent`, then erases and deletes it; the Address Book deletes the empty address then, and moves it to the end. Its records are the ROM's: by size and hash |
| `addrtype` | A probe asks the host for keys as it asks for the pen: `key`, `type TEXT after D`, `0` has TEXT's characters queued D milliseconds later by the OS's own `EvtEnqueueKey`, from code the host has entered at the next call of `EvtGetEvent` or `InsPtCheckBlink`, which the OS makes as the insertion point blinks (`host/record.lua`); keys asked for while others still wait for that call are lost, where the replay queues them, so a program must have a turn between two askings; the replay queues them when the program next waits for ever, or once their time has passed. Keys so queued leave Graffiti's shift as it was: only its strokes take it down. The Address Book's own records, hundreds of bytes, are recorded by size and hash; the typed one, the probe's text, by its bytes |
| `addrdetails` | Details... ends the edit of the last name: the table's field compacted, its text, in a chunk the Address Book locked, kept where it is and still drawn. The private alert is the Date Book's. OK saves the address private (0x50) |
| `addrlabel` | Screens by hash. A popup item tapped: the table's own trigger followed, then its list a pixel right of the item, raised by the item's value's rows, chosen in place; the choice the item's value, drawn; a tap away, nothing. The shift indicator erased as the edit gives up its field. The record's labels: phone 1 Mobile (7), phone 2 Fax (2) |
| `addrshow` | Screens by hash. Agreed from the first: Details' Show in List, its five phones, Home; the list's row "777 H". The record shows phone 2, Home (the options' top nibble 1) |
| `addrcard` | Screens by hash. The Record menu and the alert agreed from the first; after Yes the device's edit view had no shift arrow where ours kept it. Its trace: the alert's `FrmSetActiveForm` lets the table's field go, `FldReleaseFocus`, `GrfSetState`, `GsiSetShiftState`, before the alert is drawn. The card's icon shows in the edit view's title |
| `addrview` | Screens by hash. Work tapped while edited faulted: its trace shows the table queue its `tblSelectEvent` and pass the pen to the field, nothing loaded. The Font's frmUpdateEvent wanted `FrmSetCategoryLabel` on a form drawn, which `labeldrawn` measures |
| `addrviewpage` | Screens by hash. Agreed from the first: down shows the note's last lines, down again the next address, Technical Support, from its top, and up the one before from its top. Taps on the view's arrows, at (153, 155) and (152, 152), did nothing on either ROM, before the host's fix of the pen |
| `addrviewnote` | Screens by hash. Agreed from the first. The note's insertion point, at its end, is on from 8.7 to 9.1 seconds and off at 9.2 to 9.4 on both ROMs: the paged pictures are taken at 9.3 and 11.3. AddressDB's first record, its note gone, by size and hash |
| `todonotekey` | Screens by hash. Keys queued a third of a second apart were dropped, and the probe types five words a second and a half apart. The X typed with the note at its top showed nothing until the scroll button: its trace has the host's `EvtEnqueueKey` only then, the X scrolling the note to its end and the button's `FldScrollable` finding nothing more. The note's insertion point is off at 23.0 and 28.9 seconds on both ROMs. The typed record's last bytes end "word60 X" |
| `tododeletenote` | Screens by hash. Agreed from the first: the alert "Are you sure you wish to delete the note?", and the list after without the note's glyph, pictured at 13.0 seconds, when the insertion point is off on both ROMs |
| `datedeletenote` | Screens by hash. Agreed from the first: the alert "Delete current note?", and the day view after without the note's glyph, pictured at 14.1 seconds, when Lunch's insertion point is off on both ROMs |
| `find` | Screens by hash. The Find button's key opens the System's form 10500 as a dialog, its field empty and focused, the shift's arrow shown; Cancel puts back what was under it. The insertion point is off at 3.0 and 5.1 seconds on both ROMs |
| `findcalls` | The probe is launched to save its data (10) and then to search (1), each a subcall (flags 16). Its parameters: mode 17, record 0, no matches, line 0, a new search; the word as typed and in `StrCaselessCompare`'s values (C1 A0 C1 C7). `FindStrInStr` finds the word where a word begins, after anything but a letter or a digit, and leaves the position alone otherwise. `FindDrawHeader` counts the line and answers false; `FindSaveMatch` keeps the match and the record, counts the match and not the line; `FindGetLineBounds` gives (3, 42, 150, 11) for line 1. The Find dialog's insertion point is off at 3.8 seconds on both ROMs |
| `findnothing` | Screens by hash. "No matches for “zqzq”", every program's heading, Cancel |
| `findmore` | `FindSaveMatch` on line 9 answers true, sets `more` and the record (108), and counts no match; no other program is searched; Cancel and Find More shown. Find More launches the probe again: record 108, no matches, line 0, continuing, not yet searched the caller; nine lines this time, the tenth full |
| `findsaved` | After a search Saved Preferences holds `psys` 2, 17 bytes, the word and its end first; the next search writes over it in place; each counts a change (3, 4, 5); a cancelled dialog changes nothing. The bytes after the word's end are leftovers and are not recorded |
| `findselected` | Screens by hash. Over a memo with the focus and nothing chosen, the dialog is given the word kept; with the memo all chosen, its first 16 characters, chosen. The results' label cuts the word with three full stops to fit the window: "Matches for “Entering tex...”". The word kept after: "Entering text in" |
| `findtable` | Screens by hash. Over the edit view's table with nothing chosen, the dialog is given the word kept; with "Smith" chosen, "Smith". The new address's bytes but its first, the reserved byte of its options |
| `findcont` | A heading on line 8, the last, is drawn and answers false, the line counted to 9; the save after it fills the page. Continuing, the probe's heading reads "Probe (cont.)" |
| `findgoto` | The probe is launched with `sysAppLaunchCmdGoTo` (2), a subcall (flags 16), its block the word's length (4), the card, the database, the record (3), position (5), field (2) and custom value (0x1234) as saved; Find's block filled the same. The events after: `winExitEvent`, then `penUpEvent` |
| `findmemo` | Screens by hash. Memo Pad's results: "Matches for “Memo”", Memos with "Palm III Basics", then Addresses, To Do Items and Mail Messages, and Cancel; Cancel puts back Memo Pad's list. Find again: "Memo" in the field, chosen, and no shift arrow |
| `labeldrawn` | Screens by hash. The old text's place erased and the new drawn, the label moved to end at the form's right: 131, 126, 148; "Elsewhere", at 40 before, at 120. Drawing the form again changes nothing |
| `addrnote` | Screens by hash; the ROM's own records by size and hash. The note view's empty field given the focus sets Graffiti's shift, already up, and its indicator draws it. As it stops, the Address Book saves the last name unchanged and calls `FldFreeMemory` on a text it set at the start of a chunk it fills: freed (`MemHandleFree`) |
| `addrdelete` | Screens by hash; the ROM's own records by size and hash. `TblSelectItem` before the list's form is drawn: the table drawn with the item inverted |
| `memocategory` | Screens by hash; MemoDB's application info by size and CRC. `CategorySelect` gives the form's list "All", where asked, then the editable categories sorted by `StrCompare` (`SysQSort`), then the uneditable ones by index, then the editing item: with an `editingStrID` of 0, as Memo Pad passes, the System's string 10005. The list is as tall as its items, the current category selected, and popped up as `LstPopupList` pops it; the category chosen is copied to the name given, found again by name (`CategoryFind`), and the trigger labelled by `CategorySetTriggerLabel`; then `CategoryFreeList` |
| `memocatedit` | Screens by hash; MemoDB's application info by size and CRC. Edit Categories, chosen from `CategorySelect`'s list, frees the list and runs `CategoryEdit` inside the call: the System's form 10000, titled with the editing item's text (ellipsis kept), its list the editable categories sorted, none selected. New opens the System's form 11100 as `FrmDoDialog` does, its field the focus with fifteen characters at most; `FrmDoDialog` gives the focus again after drawing, which draws Graffiti's shift arrow, and keys the host types go to that field. Its OK gives the name to the first category without one: renamed bit set, unique ID the last one's plus two, which becomes the last; Graffiti's shift is let go of after the dialog is erased, drawing nothing. A tap away from `CategorySelect`'s list leaves the category and trigger as they were |
| `memocatrename` | Screens by hash; MemoDB's application info by size and CRC. A tap on Edit Categories' list selects the item. Rename opens the name dialog with the category's name in its field, all selected; keys typed then wait for the next event, so the probe taps nothing after them. Its OK copies the new name over the old with its terminator, leaving the old name's tail past it; the renamed bit stays, and the unique ID becomes the last one's plus one (New's is plus two), which becomes the last. The list is made again, the renamed one selected. Delete, on a category with no records, asks nothing: the name's first byte is zeroed, the rest left; the renamed bit cleared, the unique ID kept; `DmMoveCategory` is called anyway and puts the modification number up by one; the list is made again with none selected |
| `memocatdelete` | Screens by hash; MemoDB's records' attributes and application info by size and CRC. The probe puts the first memo in Business with `DmSetRecordInfo` before Memo Pad runs. Delete on a category holding a record (`DmSeekRecordInCategory`) asks with the System's alert 10015, Remove Category, whose Yes is its first button; then `DmMoveCategory` moves the record to Unfiled, dirty, and the modification number goes up by one, as with nothing to move. New's Cancel leaves the categories and the list as they were. The name dialog's insertion point is off at 11.4 to 11.7 seconds and on at 11.8, so it is pictured at 11.5 |
| `memocaterrors` | Screens by hash; MemoDB's records' attributes and application info by size and CRC. Rename or Delete with no category selected asks for one with the System's alert 10000 (Select a category name), whose OK is its only button. Rename's Cancel and Remove Category's No (its second button) leave all as it was, the category still selected. New's OK with a name had already says so with the System's alert 10012, the name for ^1, then closes the name dialog and leaves all as it was; with no name, it leaves all as it was without a word. Taps away from an alert's buttons do nothing (seen by a local picture scout) |
| `memocatpage` | Screens by hash; MemoDB as `memocatfull` records it. A category holding no memo deleted, the list is made again on its last page, none selected. Its arrows page it to its top and to its end, a page of all its lines or one less not told apart; a tap where the arrow up would be, at its top, does nothing |
| `memocatpage2` | Memo Pad's category popup past a page given the page keys: down a page, up back to its top, up at its top nothing; a tap then on its fourth row, Cat 11 |
| `memocatbutton` | Date Book's hard button with Memo Pad's category popup open: the list closed, nothing chosen, and Memo Pad stopped, Date Book's launch asked |
| `memocatfull` | Screens by hash; MemoDB as `memocaterrors` records it. The category popup's list, too tall for the screen, is put at 2 from the top by `CategorySelect` with as many lines as fit below, 14 of 18; the scroll button pages it to its end, nothing then selected shown. Edit Categories, none selected, opens on its last page, an arrow up drawn as a popup's, its frame after. New with none free says so with the System's alert 10014 before asking a name. The merge alert's No leaves all as it was, the category selected |
| `memocatmerge` | Screens by hash; MemoDB as `memocaterrors` records it. Taps past the list's items, and on nothing, do nothing. Rename's OK on the name as it was, or on none, leaves all as it was, the category still selected. On another's name, the System's alert 10005 (Merge Category) asks, and its Yes puts the category's memos in the other, it gone, the other selected. A backspace emptying a field that shifts by itself turns Graffiti's shift on only where no key is queued after it |
| `expense` | Screens by hash; ExpenseDB's application info by size and CRC. ExpenseDB is not there before Expense's first run. Expense clears its app info, then `CategoryInitialize` names the categories from the program's `tAIS` (its strings one after another): each name copied with its terminator and its category marked renamed, every unique ID its index, and the last ID 15 (seen in a local dump of the bytes, not committed). Expense sorts with `SysQSort` on its own comparator; ours sorts as `SysInsertionSort` does, the same where no two elements are equal, and stops where two are |
| `expensenew` | Screens by hash; ExpenseDB's record by its bytes, Expense's own, but for its sixth byte, after the currency and before the strings, which Expense leaves as its stack was (0x70 on the reference). Expense draws its rows with its own routine, which calls `WinClipRectangle`; it matches a type to the letters typed with `LstGetNumberOfItems`, `LstGetSelectionText` and the table `GetCharCaselessValue` gives. The insertion point, which PalmLoom does not draw, is off on the reference at 4.6 and 4.7 seconds and on from 4.8 to 5.2, so it is pictured at 4.7 |
| `expensedetails` | Screens by hash; ExpenseDB's record by its bytes but the sixth, as in `expensenew`. A popup list with items below those it shows draws the symbol font's character 7, an arrow in an 11 by 10 cell, the cell a pixel past the list's right and on its bottom (found by searching the ROM's glyphs for the reference's pixels, locally). Expense places its currency list with `LstSetPosition`, the list's corner in its form's window. Tapping Details while Expense edits the amount, a custom item whose field Expense edits itself, the reference's `FrmHandleEvent` calls `TblReleaseFocus`, which calls nothing, and Expense's `TblGetCurrentField` after still gives the field: so a table editing an item that is not text keeps editing. Were it to stop, Expense skips its own saving and draws the row selected twice over |
| `expensetype` | Screens by hash. The type tapped selects the row, tapped again pops up the types: `LstSetSelection`, `LstMakeItemVisible`, which makes Lunch, below those shown, the first; an arrow up, the symbol font's 8, a pixel below the top, and the arrow down; Lunch's row inverted after them, the arrow white. Mileage in miles; the date by the System's Date, 1/15 |
| `expenseamount` | Screens by hash. Expense gives the amount's field a `fldEnterEvent` of its own, not focused: `FldHandleEvent` takes the focus, follows the pen, puts the insertion point there, and answers true. The record's amount "12.50" |
| `expensewho` | Screens by hash; ExpenseDB's record by its bytes but the sixth, as in `expensenew`. The Attendees and Note screens' Done is at the screen's bottom left, (16,152). `FrmReturnToForm` gives the field with the form's focus `FldGrabFocus` again, which sets Graffiti's shift and draws it, and `FrmDrawForm` of a form already shown, as Expense's Details on its update, draws its frame and objects over what is there, erasing nothing, so the shift's arrow stays. `SysStringByIndex` gives a `tSTL` string list's prefix and its string of the index, cut to the room given; Expense titles its note with it |
| `expensemenus` | Screens by hash; ExpenseDB by size and CRC. Expense's `CategoryCreateList` asks for no All, the uneditable Unfiled, no editing string (its id nought), and no resizing: the list New York, Paris, Unfiled, and with the current category All, which it does not show, none selected. `CategoryFind` gives Unfiled's index. After the purge, `LstSetSelection` of -1 on the list shown inverts the old item's row once, then `LstSetListChoices` and `LstDrawList`. Currency Properties' fields are each tapped before typing: typed into with neither tapped, the reference puts the keys in its Symbol, three of them, which PalmLoom does not; its trace shows `FrmHandleEvent` calling `FldHandleEvent` and that `FldGrabFocus`, with no `FrmSetFocus`, which is not understood, so not probed |
| `expensedelete` | Screens by hash; ExpenseDB by size and CRC. The Select Item and Delete Expense alerts, Expense's own, and the About form wanted nothing new |
| `security` | Screens by hash. After a reset `PwdExists` is false; `PwdSet` with none before sets one, `PwdVerify` of it is true, and it is still set after (the password's form in the preferences is not looked at). Security sets the system's preferences with `PrefSetPreferences`; their twelfth byte, private records hidden, 1 after Hide and 0 after Show. An alert whose `Talt` has a help id draws the "i" in its title, as a form does. Security's verifying form has a field twenty rows high of one line of eleven, its label just below the line inside the field's rectangle: typing into it the reference erases only the line, and the label stays. `CtlSetLabel` of a selector trigger drawn, made narrower, erases its old frame. The trigger with a password set asks for it, then offers a new one or Delete; Delete leaves -Unassigned- and no password |
| `pwdset` | `PwdSet` with the old password right sets the new; wrong, changes nothing; an empty or NULL new takes the password away, `PwdExists` false after. `PwdVerify` is true of the password only, letter for letter ("DEF" is not "def"), and false of anything, the empty string too, with none set |
| `mail` | Screens by hash; MailDB's records by size and CRC but for each one's last byte, which Mail never writes (0x55 in the welcome Mail rewrote, 0 in the message it made, on the reference; PalmLoom's memory held otherwise), found by dumping them locally. Mail's scroll bar, nothing to scroll, drawn after its list over the list's right leaves the date's last digit. Its header's buttons are push buttons without labels over a bitmap: tapped, the other's `CtlSetValue` and the tapped one's `CtlHandleEvent` each invert, nothing drawn again. Mail passes its new message table's taps to `TblHandleEvent` itself; the pen down on Subj while To is edited ends the editing first, `TblUnhighlightSelection` and the save routine, then queues the `tblEnterEvent`. Typing into its body, many lines high, queues no `fldHeightChangedEvent` |
| `mailreply` | Screens by hash; MailDB as in `mail`. The reply's picture is at 6600, the insertion point's blink off: at 6300 the reference shows it, which PalmLoom does not draw. Mail changes category with `TblEraseTable`, then sets its rows and draws: its message, selected in the Inbox, is not inverted in the Outbox, so `TblEraseTable` lets the selection go |
| `mailshow` | Screens by hash; MailDB as in `mail`. Sorted again, Mail calls `TblSetBounds` on its list shown, then `TblEraseTable` and `TblDrawTable` itself; `TblSetBounds` draws nothing |
| `maildetails` | Screens by hash; MailDB as in `mail`. Nothing new |
| `mailmenus` | Screens by hash; MailDB as in `mail`. The pen down on the menu bar past its titles closes the pull-down open and leaves the bar, no title chosen, as the pen on that pull-down's own title does |
| `mailsync` | Screens by hash; MailDB as in `mail`. Filter chosen, Mail hides the label explaining All with `FrmHideObject`, which erases the rectangle of its lines (as wide as the widest), and shows the filter's objects with `FrmShowObject`, each drawn |
| `syslib` | "IrDA Library" is found, reference 2; a library there is none of answers 1290 (`sysErrLibNotFound`) and the reference -1, as do Sony's two and a game pad's driver, found or loaded. `irGetScanningMode` answers no error, its byte 0 (Beam Receive off), the length left as given |
| `panellist` | Eight panels, Buttons to ShortCuts in name order, 416 bytes: each a whole 52-byte `SysDBListItemType`, version 1, card 0, no icon, its ID the one `DmFindDatabase` finds |
| `prefgeneral` | Screens by hash. The panel launches Preferences (flags 0, its own command), so the system is not reached otherwise; it waits with a timeout to keep its clock. `TimSetSeconds` read back at once is two seconds on, so the time is not recorded but pictured |
| `prefformats` | Screens by hash. The Formats panel sizes a resource with `MemPtrSize` and shows its country with `LstMakeItemVisible`; the list of panels, near the screen's right, is moved left so its frame and shadow stay on the screen |
| `dblist` | Twelve, 624 bytes, sorted by their `tAIN` names (Address, Applications, Calc, the probe, ... Prefs), case aside as `StrCompare` has it; no icons. Not looked up, of `htal`, the PADHTAL Library alone; of `panl`, not recorded, eight in an order neither the directory's, their names' nor their headers'. A type there is none of answers false and a count of nought, and the probe that asked it ended its run without its end marker, so it is not asked |
| `macros` | Eighteen: the fifteen of the System's `dflt` 10000 (`macr` 10000), in its table's order, then `.t`, `.i` and `.s`, which the reset adds; the nineteenth answers 4102 (`grfErrMacroNotFound`) |
| `prefbuttons` | Screens by hash. The probe is among the applications listed, by its name |
| `prefowner` | Screens by hash. The empty field is focused before the form is drawn: the shift is shown as the form's Graffiti indicator is drawn |
| `prefmodem` | Every screen agrees. Leaving, the panel adds `modm` 2 and writes its settings again, `psys` 7 at the end, 108 bytes, the debug ROM's unused ones 0xFE |
| `prefdigitizer` | Its three targets, top left, bottom right and middle, each with "Tap center of target", then the panel gone. Every screen agrees |
| `pencalib` | `SysUIBusy` 0, set 1 and read 1, cleared 0; `PenResetCalibration` 0; `PenCalibrate` 0 for increasing points, -1 (0xFFFF) for decreasing; `EvtFlushPenQueue` 0 |
| `prefnetwork` | Its screen, the service Aimnet, agrees; leaving, it sets the Net library's settings |
| `netopen` | "Net.lib" found, reference 3; `NetLibOpenCount` 0, count 0; `NetLibOpenIfCloseWait` 0x1202 (`netErrNotOpen`); the count still 0 |
| `netsettings` | Every call answers 0; Net Prefs from no records to 5, 102 bytes, 5 changes (PalmLoom: none, three gaps) |
| `fieldrecalc` | One line: nothing, not drawn; more lines: nothing changed, drawn when asked |
| `fieldtextptr` | Of more lines, the lines kept as they were: a field with none yet is drawn empty, every line counted in its height and blank; one laid out before draws the new text in the old lines' lengths; `FldRecalculateField` without drawing makes empty lines where there were none, and lays out only when it draws |
| `fieldheight` | `fldHeightChangedEvent`, its height lines times 11, its position as given; one sent while another waits takes its place |
| `copystring` | The string and its nought, nothing past; an empty one, its nought |
| `appprefsdb` | Each preference a resource in Unsaved or Saved Preferences of the creator's type and the ID, its version then its bytes; a new one after the last, one set again replaced where it is, a change each; read back, its version and size |
| `resedit` | `DmNewResource` adds after the last, `DmRemoveResource` takes one out and frees it, a change each; `DmWrite` into one, nought. 22 bytes of the heap for a resource of 3 or 4, 26 for one of 5 or 6 |
| `storageholes` | A chunk takes the size asked and 8, even, or a free run whole where no more than 8 would be left; below the largest, runs of 16, 10, 36, 30, 42, 10, 12, 20, 36 and 138 bytes, and 16 free bytes elsewhere; a database made takes 92, its header's 88 first-fit and its directory's 4 grown in place into the run of 42, which stay taken when it is deleted |
| `prefshortcuts` | Screens by hash. Only the shortcuts not beginning with a period are listed; drawn again after the dialog, the list's current row is inverted whole |
| `prefclock` | Screens by hash. Set Time is the panel's own dialog, Set Date the System's `SelectDay`; the panel sets the clock with `TimSetSeconds` |
| `prefset` | Auto-off is read back as set, and is byte 8 of the system preferences. `SysSetAutoOffTime` answers the seconds before: 120 after the reset. Each choice n of 2 to 10 is byte n+1 of the system preferences. A volume set to 0 sets its level off, 1; to another, on, 0. `SndSetDefaultVolume` leaves those it is given nil; all are 64 after the reset. The choices 20 to 26 read back as set, the eighteen bytes unchanged |
| `prefformatset` | Screens by hash. The panel's samples are drawn again in each format. After: date format 1, long date format 8 (D/M/Y sets both), the week starting on 1, Monday, time format 2, number format 1 |
| `prefsound` | Screens by hash. After: the system's volume 8, the alarm's 32, the game's 0 and its level off (1), the others on |
| `prefmonday` | Screens by hash. The calendar's columns begin with M; a tap finds its day in the moved columns |
| `prefhours` | Screens by hash. The hours listed 8 to 19, noon "12" with no P; the times "14:00" and "15:00" |
| `prefbuttonset` | Screens by hash. After: choice 20 'sync', the others as the reset leaves them; launched again, the panel shows HotSync |
| `prefautooff` | Screens by hash. The panel sets the preference as it is chosen and calls `SysSetAutoOffTime`; read after its exit, it is 3 |
| `maildelete` | Screens by hash. Deleted, the welcome is in category 2 (Deleted); purged, its record is left as a deleted header, attributes 0xC2 |
| `mailfile` | Screens by hash. No moves the message: its record's category is 3 (Filed), dirty |
| `buttonpress` | A probe asks the host for a hard button as for the pen: `button`, `press N after D`, `MS` holds button N, 1 to 4 from the left, D milliseconds later for MS (`host/record.lua`). Its key, 516 (`vchrHard1`), no key code, comes as it goes down and as it is let go: modifiers 8 as it goes down, 136 (auto-repeat too) as it is let go, and as it goes down where the button pressed last, a second before, was the same. Given to the probe, `SysHandleEvent` answers false; otherwise true, and an `appStopEvent` follows, for each key. The scroll button: 11 up, 12 down, likewise, `SysHandleEvent` false. Buttons 2 to 4 stop MAME's machine in the debugger ("cjksbreak"), on either ROM: not pressed |
| `lowmem` | `StrLen` of nil is 62, the vectors read as text; `FldCalcFieldHeight` of nil is 1; the vectors are the ROM's handlers; of the globals after them PalmLoom keeps those programs are known to read (a gap) |
| `keyglobals` | The byte at 4 is what `KeyCurrentState` says at every poll, the first button 8; the long at 0 the tick after it went down, nought when none is; the last such tick at 14 and button at 20 |
| `appinfoptr` | 0xA33C answers and writes the long at A5, the copy too: the pointer in the program's own globals is what the system goes by, and code 1 is found by either |
| `fieldscroll` | Down by more than a line, no further than the last full page, and nothing from there or past it; down by one, a line, past the last full page too, until the top is the text's end (position 111, every line blank, scroll value the last line's). The same from wherever the top was reached. With the focus, `insPtVisible` (0x0200) is set where the insertion point's line is shown and clear where not; a key typed scrolls to it from anywhere and sets it. `FldSetTextHandle` clears dirty (0x0100). A form's field is not visible (0x4000) until drawn; `FldSetFont` sets `insPtVisible`, `FldSetText` clears it, and it keeps its value as the focus goes |
| `memopage` | Screens by hash. A press is two keys, each a page: the list from its top to its last page; the memo from its first page to its last (Line 20 to 30), then to the next memo and the one after (Memo 3); up, back to the memo before and the long one, shown from its last page. `FldSetScrollPosition` draws the field though the line shown first is the same, after `FldSetTextHandle` |
| `addrpage` | Screens by hash. A press is two keys, each a page: the list to its last page; the view of the ROM's first address to its note's end and back |
| `addrlookup` | Screens by hash. z selects Zeta 01; "zeta 1" scrolls to Zeta 10 at the top and selects it; x matches nothing, is deleted again, and the list stays. The Address Book gives the field the `fldChangedEvent` that follows |
| `todopage` | Screens by hash. A press is two keys, each a page: the list to its last page, and back to its top |
| `datepage` | Screens by hash. A press is two keys, each a step: January 1st to the 3rd and back; week 1 to week 3; January to March |
| `addreditpage` | Screens by hash. The view's second page and back, the last name's label shown as the focus's before; after paging no field has the focus: X and Y show nowhere |
| `expensepage` | Screens by hash. Each press a page: the list to its last page, and back to its top. `WinDrawGrayLine` along a row dots even columns, along a column even rows, whatever the other |
| `mailpage` | Screens by hash. Each press a page: the Inbox to its last page, and back to its top |
| `mailreadpage` | Screens by hash. Each press a page of the message, and back to its top |
| `mailreadfont` | Screens by hash. The message view's Message and Options menus; Font's bold lays the header and the message out again in bold; Done back to the Inbox. All agree with nothing new |
| `maildraft` | Screens by hash. To's own view and its Lookup, which finds no bob; Cancel's Save Draft alert; Yes; the Draft folder, its message, and Edit back into the message's form |
| `battery` | 326 (3.26 volts) and 100 percent until the emulator's battery is first read, 140 or 130 ticks into the probe; then 224 and 19 percent. Warning 200, critical 79, kind 0, plugged in. Max ticks by whether written: the release ROM's 5036, the debug ROM's 5028 |
| `batteryagain` | 2.24 volts and 19 percent at the probe's tick 300; 3.27 and 100 at 700, 3,000 and 6,000: the battery read again 500 ticks after its first read, at the reference's ticks 640 and 630 |
| `batterypen` | 100 percent at tick 40; 19 at 200, 400 and 800, the pen down at 30 and 70; 100 at 1,300 and 1,800; 19 at 2,200, the pen down at 1,500; 100 at 2,700. By every fifth tick, the reads at 55, 591, 1,091, 2,021 and 2,521: the first just after the pen is first lifted, each after 501 after it is lifted or 500 after the last |
| `qsortties` | Stable. A scan comparing each element with the one before; one out of order binary-searched for among those before while the bounds are apart, then compared with the one at the lower bound |
| `launcher` | Screens by hash. Every program's name and icon, read with `DmGet1Resource` from its database as opened, the probe's among them; the Launcher passes over its own creator. Its gauge from the percent alone; its clock from the one set |
| `launcherprefs` | Screens by hash. Applications takes the Launcher to its next category, Main; its category list as tall as its seven items; its Preferences, and its programs listed with their small icons |
| `launchercat` | Screens by hash. The dialog lists every program and its category; the trigger's list without All; the probe in Games, and Games its only program |
| `launcherinfo` | Info: "Free Memory: 1939K of 1952K" and each database's size; Version: "System v. 3.0" and each program's; Records: each's count, N/A for a database of resources. Every screen agrees |
| `launcherscroll` | The scroll button pages the list twice, to the end; the probe's own row "v. 1". Every screen agrees |
| `dbheader` | A pointer to the header: its name, attributes 0x8001 (open, resources), version 1, no app info or sort info, `appl` `PLpb`; `MemPtrUnlock` 0 |
| `launcherdelete` | Delete: the free memory and the probe's row; its alert "Delete the … application and all data?", Yes and No; Applications while it asks leaves it there and the Launcher's category as it was. Every screen agrees |
| `launcherbattery` | Its gauge a fifth full at 2 and 4 seconds, full at 9, after the battery's second read. Every screen agrees |
| `launcherdeleteyes` | Yes: "Unable to delete" the running probe, then OK. Every screen agrees |
| `prefdbopen` | Unsaved Preferences, then Saved Preferences: open once, mode 3 (read and write), card 0, of resources; `DmFindResourceType` of `PLpb` -1 in both, of `memo` 3 in the unsaved and -1 in the saved, `DmFindResource` of `memo` 65533 the same; closed, nought |
| `deleteself` | `dmErrDatabaseOpen` (0x205); the database still found by its name |
| `launcherdeleteother` | Victim listed by its database's name, 1K; Yes deletes it, Free Memory 1939K to 1940K; DmFindDatabase finds it no more. Every screen agrees |
| `dbheap` | 92 bytes free fewer for each database made, of resources (attribute 1, size 84, none in it) or of records; 26 for a record of 10 (size 84 + 20 + 10); all given back deleted, but 4 bytes while the resources' database made first stays. The largest free run moves as chunks are placed |
| `hotsync` | Screens by hash. HotSync's welcome, its Options menu of its own, its Conduit Setup |
| `datenotime` | Screens by hash. No Time empties both times, turns both buttons off and leaves the lists as they were, nothing chosen; OK makes the event untimed, its row at the top |
| `datetimeup` | Screens by hash. Midnight "12A" at the top, no up arrow; the end tapped before the start is the start, 8:00 |
| `datetimeup24` | Screens by hash. In 24 hours, midnight is "0", no letter after it; an end of 8:45 given the hour 7, before the 8:00 start, becomes 8:00. The empty event deleted as the Date Book stops |
| `hotsyncmodem` | HotSync stopped by its switch to the Modem panel: the picture asked for is never taken, the screen after blank |
| `hotsyncabout` | Screens by hash. The About dialog, ended by the Calculator's button, HotSync stopped |
| `hotsynclog` | Screens by hash. "Never synchronized."; Phone Setup, its dial prefix and call waiting texts; HotSync again after Cancel |
| `alarm` | No error each. One alarm a database, the seconds as set and the reference given, replaced by the next set; another database's its own; nought clears it. With none, nought, and the reference left as it was |
| `alarmoff` | Inside `EvtGetEvent` the program is launched with `sysAppLaunchCmdAlarmTriggered` (6), flags `sysAppLaunchFlagSubCall` (0x10), its block the reference, the seconds set and `purgeAlarm` false; the alarm is taken away. Then the key `vchrAlarm` (0x10D) with `commandKeyMask`; `SysHandleEvent` takes it, true, and launches `sysAppLaunchCmdDisplayAlarm` (7), the same reference and seconds, `soundAlarm` false. Purged, no key and no display |
| `datealarmmemo` | Screens by hash. Memo Pad; the Date Book's Reminder over it, the same as over the Date Book; OK, Memo Pad again. The alarm 12 seconds on before, none after |
| `datealarmoff` | Screens by hash. The Reminder: the alarm clock, "Meet", "10:00 am - 11:00 am", "Thursday, 1/1/98", OK; OK back to the day view. No alarm set after. The program the alarm launches is the one running |
| `memresize` | No bytes is a size like another: no error, the size nought, the handle locking to a pointer; resized to 4 again, no error |
| `datealarm` | Screens by hash. The check box gives 5 Minutes; the popup's Minutes, Hours, Days; the day view's alarm clock at the appointment's right. The record's alarm: 5 (05) hours (01) |
| `htal` | Not found by its database's name, loaded or not; loaded as reference 4, no error; its entry, its dispatch table of 48 functions and no globals; the entry still there once removed. LAN sync off; no filter table, its size nought and the buffer left; no sync, no dates, the state nought, no name, no log |
| `semaphore` | Each made has an ID of its own, not nought; no errors; a tag left as it was |
| `memzero` | Both nil |
| `dbdirectory` | 41 databases, the ROM's 29 first, in its directory's order, read-only resource databases; their records and data bytes are their resources and contents, their total bytes those and 80, and 18 a resource. The ROM is 1,150,972 bytes, the RAM 2,097,152; one card, two RAM heaps; heaps 0 and 1 of RAM, 93,056 and 1,998,578 bytes, heap 2 the ROM, its size its heap header's |
| `dbsize` | In RAM: 84 bytes empty, each record its bytes and 20, the app info not counted; the probe's own each resource its bytes and 22 |
| `ramcontents` | The reset makes AddressDB, LauncherDB, MemoDB, ToDoDB, MailDB and NetworkDB from the ROM's programs' `dflt` images, in the ROM's order with programs before panels: each the image's records, dirty, their IDs, its app info, attributes but open, version and created and backed-up dates, modified at the reset. NetworkDB's modification number is one more than its image's |
| `prefsysdb2` | The first hard button's program, Memo Pad's, is written over Saved Preferences' `psys` 0 at 28 to 31; the system's volume, nought, over 62 and 63, its level, off, at 9; in place, no change counted. `SndSetDefaultVolume` of the alarm's and `SysSetAutoOffTime` change neither database |
| `prefsysdb` | Each change to the system's preferences, by `PrefSetPreference` or `PrefSetPreferences`, is written at once over Saved Preferences' `psys` 0, in place: its first eighteen bytes those `PrefGetPreferences` gives, version 4 first, the hiding of private records its byte 12. No change is counted, and Unsaved Preferences is left as it was |
| `ramsystem` | Before the programs' databases: Unsaved Preferences (`pref`/`psys`, resources, 7 resources, 7 changes) and Saved Preferences (`sprf`, backup, 2 resources, 3 changes), made at the reset; Graffiti ShortCuts, the System's `dflt` 10000 with `.t`, `.i` and `.s` added to its table, 34 changes, open; Net Prefs (`rsrc`/`netl`), empty. After them System MIDI Sounds, version 1, 15 changes. The debug ROM's modem preferences have 0xFE where the retail's have nought |
| `ramheaps` | Each RAM database's size as `DmDatabaseSize` gives it; the storage heap 1,986,708 bytes free, its largest run 1,986,342, on both ROMs; a probe 1,024 bytes bigger leaves 1,024 fewer |
| `osversion` | "v. 3.0", a new 7-byte chunk of the dynamic heap each call, freed with `MemPtrFree` |
| `romtoken` | No token on either ROM: `snum`, `irda`, `flex`, `cd01` to `cd03`, `hwid` and any other give -1 (0xFFFF) on card 0 and -3 on card 1, the size and the data pointer written nought |
| `dbsetinfo` | Every `DmSetDatabaseInfo` puts the modification number up by one, whatever it sets; `DmCreateDatabase`, `DmOpenDatabase`, `DmNewHandle` and `DmCloseDatabase` do not. One that sets the modification number itself is not measured |
| `addrcategory` | Screens by hash; AddressDB's records by size and CRC, its application info by size and CRC. The Address Book's list has QuickList among its categories, so Edit Categories is a row lower; it agreed with nothing added to PalmLoom |
| `todocategory` | Screens by hash; ToDoDB's records by size and CRC, its application info by size and CRC. The To Do List's trigger and list are where Memo Pad's are, and the same System code runs them. Edit Categories opens with the current category selected (Business here; with All current, as in the Memo Pad cases, none is) |
| `memorecord` | Screens by hash; the ROM's own memos by size and CRC. `DmDeleteRecord` of a record the program has keeps it busy, as `DmArchiveRecord` does |
| `calcmenu` | Screens by hash. `ClipboardAddItem` copies the text to a new chunk of its length, which `ClipboardGetItem` answers. A menu opened again after a dialog opens on its first pulldown |
| `calcmemory` | Screens by hash. 1.5, and -1.5 after +/-; M+ shows the memory's "m", MC takes it away; 9 divided by 0 shows "-e-"; MR gives -1.5 back, times 2 is -3.; CE and C show 0; 40 plus 10 percent shows 4., equals 44. All agree with nothing new |
| `memoundo3` | Screens by hash. Undo of a Paste or a key over a selection is `FldDelete` of what went in and `FldInsert` of what it replaced. A menu opened again on the pull-down it was closed from shows the item chosen last inverted, its line from the pull-down's top row. A key queued while text is selected waits for the next event: with no insertion point there is no `InsPtCheckBlink`. Pasting over a selection too long to keep for Undo asks first with an alert (`memoundo4`) |
| `memoundo4` | Screens by hash. `FldPaste` over a selection too long to keep for Undo asks with `FrmAlert` of the System's alert 10004, OK and Cancel: Cancel leaves all as it was, OK pastes and leaves nothing to undo. The menu opened after it opens on its first pull-down, as after any alert |
| `keylimit` | A character or a backspace over a selection of 100 or more asks with the same alert, `FldHandleEvent` answering true either way: Cancel leaves all, OK goes on and leaves nothing for `FldUndo`. Over 50, `FldUndo` puts the selection back, the insertion point after it, for a backspace as for a character |
| `fldchanged` | `FldHandleEvent` of a `fldChangedEvent` answers false and changes nothing: the scroll position and insertion point stay, the focus or not |
| `fldinsertion` | `FldSetInsertionPoint` puts the insertion point as given, 150 in a text of 96 too, scrolls nothing, makes the selection empty there and leaves the focus; `FldSetInsPtPosition` scrolls to it and keeps the selection |
| `pastelimit` | A selection of 99 characters is kept for Undo, one of 100 or more is asked about first. The host's taps wait for the alert that takes them: each Cancel |
| `graffiti` | A probe asks the host for a stroke as it asks for the pen: `pen`, `stroke X,Y X,Y ... after D`, `MS` puts the pen down at the first point D milliseconds later, moves it along the points at an even speed, a step a frame, and lifts it at the last MS milliseconds after (`host/record.lua`). In a second, in the letters' half of the writing area: down is `i`, down and right `l`, right a space, left a backspace, a V `u`, an N `n`; in the numbers' half, down is `1`. In 300 milliseconds an L, a V and an N make nothing and a line right makes `-`: not modelled, a fault. The stroke's points are all queued before its `penDownEvent`, which `SysHandleEvent` takes and gives to `GrfProcessStroke`, which queues the key; `penUpEvent` comes next, taken too, then the key, with no key code or modifiers |
| `alphabet` | Strokes the probe draws as polylines, each in a second, make a to z, and a line down and left makes a return (10). X is two strokes: a line down and right, which makes no key, then the return's line, which makes the x. Q is an O with a line off to the right at its top. A V drawn from its left is a U; from its right, a V. K is a "<" whose corner is a small loop, round clockwise -- one turning the other way is an "h" -- and a "<" with a plain corner is a "c". Earlier Q and X shapes came out as other letters (u, g, y, p), or differently on the two references; one circle made an "o" in one run and a "u" in another, so the references' reading depends on the stroke's timing |
| `numbers` | In the numbers' half, strokes drawn as the digits are written make 0 and 2 to 9: an oval from the top, counterclockwise, is 0; an L is 4; a 7 is a line right and one down to the left |
| `capitals` | A line up in the letters' half makes no key: the shift. The next letter is a capital, and the shift goes; two make caps lock, every letter a capital until a third. `FldGrabFocus`, and `FrmSetFocus` on a field, which calls it, set the shift of a field that shifts itself: up where it is empty, down where not (case:memograffiti's trace) |
| `grfstate` | `GrfSetState` and `GrfGetState`: the upper shift set is marked as set by itself; a line up then keeps it and takes the mark away; caps lock set and a line up, none; an I under the shift set, a capital, the state cleared |
| `grfstate2` | `GrfSetState` after `GrfSetState`: nothing, or caps lock, after the upper shift keeps its mark, and a line up then only takes it away |
| `punctuation` | A tap in the writing area makes no key: the punctuation shift. Then a tap is a period, its key after the second tap's `penUpEvent`; in the letters' half a line down is an apostrophe, down and left a comma, right a hyphen, up and down a caret. A line left after it made no key, not recorded |
| `punctuation2` | After the shift, in the letters' half: up and right `/`, down and right `\`, up `!`, down-left then down-right `(` as down-left then right does, its mirror `)`, a question mark's shape `?`, down, up, down `#`, a wave `"`, a Z `=`, down and up `:`, right and left `_`, an A with its bar `^`, up with a flag right a tab, a zigzag down `}`. A line left makes no key, and the shift is gone after it as after a mark: the next tap is the shift again |
| `punctuation3` | After the shift, in the letters' half: a `[` `(`, a `]` `?`, a zigzag begun left `{`, up-right then left `>`, down-right then left `)`, up-left then right `<`, an hourglass `*`, an S `$`, an a with a tail the grave accent; a `<` and a `>` are the parentheses of case:punctuation2, and a hump the caret. Right, then up and down, and a triangle, make no key. Down, up and down on one line, left out, is an apostrophe, the same directions apart a number sign (case:punctuation2) |
| `punctuation4` | After the shift, in the letters' half: a loop round to the left from the top right `{`, round to the right from the top left `&`, a wave begun up `"`, begun down `-`, down then up-left and right (a cross) `&`, a mirrored Z `$`, a mirrored S `=`, up then down-right a tab; an ampersand's shape and up-right, left and down nothing, the shift gone after them |
| `freememory` | `FldFreeMemory` frees the text's chunk wherever in it `FldSetText` put the text, at its start or inside, filling it or not; the field after has no handle and no text. Whether it was freed is told by a new chunk of the same size getting the same handle |
| `dateweek` | Screens by hash. The timed event's block in Thursday's column; tapped, a box at the top with the date, times and text, gone when tapped. DatebookDB after |
| `dateviews` | The week view and the month view, by hash. WinDrawGrayLine writes white between its black dots: the week's gray hour lines break its days' lines where they cross. The month view gets a string of the system's with DmGetResource |
| `datenav` | The month, the next month, the day view of a day tapped in it, its week, and the next week, by hash |
| `dategotomore` | Screens by hash. Taps on the weekdays' initials, on the row below the month's last week, and on none of its controls do nothing. The earlier year's arrow shows the year before, the day chosen not marked in it. Cancel leaves the day view as it was |
| `dategoto` | Screens by hash. The days: the weekdays' initials bold, each day 20 wide and each week 10 high, numbers right-aligned, today between marks, the week or day chosen inverted with round corners, only in its own month. A day tapped is counted in the month shown; one before the first is the month before's last; choosing a week keeps the weekday chosen before. The later year's arrow, a repeating button, held 600 ms, goes on four years, to 2002; a day tapped then is in it. After it, the Date Book's `FrmCopyLabel` on its form drawn only draws, and a push button set as it was draws nothing |
| `datemonthgoto` | Go To from the Date Book's month view, SelectDay by month: no day inverted; a month's push button chooses it, as a day does its month; This Month |
| `datemenus` | Screens by hash. The pull-down open's title closes it and leaves the bar; a tap below then closes the menu, and it opens again on the bar alone. Purge's label is two lines, broken at a carriage return. About is the System's form 11000, the program's `tAIN` 1000 in its title and first label and its `tver` 1 after "v. ". After a dialog the menu opens on its first pull-down |
| `datepurgefind` | The silkscreen's Find tapped over the Date Book's Purge: nothing, the dialog left as it is |
| `datetime` | Screens by hash. Set Time is the System's form 10200, its title the one given. The hours' list from the start of day, twelve rows of the bold font's height, each hour right-aligned 14 in, noon "12" and a bold P after it; its arrows the symbol font's 8 and 7, ten in from the right and a row down in its first and last rows. The minutes by fives, right-aligned 18 in, a square of three beside :00 and :30. The time shown inverted the list's width. An hour or a minute sets the start, the end kept as far after it; End Time's push button shows the end in the lists. The picture after OK is timed when the new event's insertion point is off |
| `datetimelate` | Screens by hash; DatebookDB's new event by its bytes. A tap on none of the controls does nothing. A start of 11 pm an hour long ends at 11:55 pm, not past midnight. The up arrow pages to 1 am, then midnight; a tap where it was, the hours at midnight, does nothing |
| `datetimepage` | Screens by hash. A new event has no time: neither push button has a label, nothing is chosen in the lists. The hours' arrows page by eleven, a page less a row, from 8 down to noon, the last page, and up to 1; a tap in the last row's right where no arrow is left does nothing. No Time of an event with none changes nothing; Cancel closes the dialog. The picture after it is timed when the new event's insertion point is off |
| `datetimeend` | Screens by hash. End Time tapped with no time gives both push buttons their times, 8:00 am and 9:00 am, and shows the end, chosen; an hour and a minute then set the end alone. Start Time shows the start, and an hour then moves the end as far after it. The picture after OK is timed when the new event's insertion point is off |
| `midilist` | The System MIDI Sounds database, made in RAM when the device starts: type `smfr`, creator `psys`, backup; seven records, each dirty and busy, `PMrc`, the offset of its track, nought, its name and terminator, then its track. Names and tracks are the ROM's, recorded by length and CRC-32, and the same on both ROMs; the unique IDs' low twelve bits count from 1. `SndCreateMidiList` lists them sorted by name, 42 bytes each, for `psys` or any creator, of one database or many; a creator with none answers false, a count of nought and a nil handle |
| `dateprefs` | Screens by hash. The dialog's alarm checkbox, without text, paints only its glyph, leaving the label it is drawn over. The alarm sound's popup list has the Date Book's own drawing function: each item drawn by it, given its number, its row 2 in and the list's texts, the current row inverted after. A popup list is placed in the active window: the dialog at (2, 2) moves it 2 right and down, and it is raised to stay on the screen with its frame and shadow. Choosing a sound plays it (`SndPlaySmf`, at choice 32's volume, 64). A key the Date Book hands its field without the focus is not handled. Another form made active disposes the menu, which then opens on its first pull-down. The picture after the alarm is checked is timed when its field's insertion point is off |
| `todoshow` | Screens by hash. To Do's Show dialog, a checkbox, its Sort by popup and OK, which calls `DmInsertionSort`; `MenuEraseStatus`, before About, with no command status shown, changes nothing. `AbtShowAbout` of a program without a `tAIN` 1000, as To Do has none, takes its database's name, "To Do List" |
| `todonote` | Screens by hash; To Do's own record by size and hash. Attach Note while the description is edited: `FrmGotoForm`'s `frmCloseEvent` has the form let the table's editing go, `TblReleaseFocus`, which compacts the field's text in the record, before it is erased and deleted. The note follows the description in the record |
| `tododelete` | Screens by hash; To Do's own record by size and hash. Delete Item's dialog, its checkbox unchecked: the record deleted, not archived |
| `memoprefs` | Screens by hash. Memo Pad's Preferences and About need nothing new: what `memomenu`, `memofont` and the popups measured draws them the same |
| `memosort` | Screens by hash. Sorted alphabetically, Apple goes first and Zebra last; sorted by hand again, Mango goes last. MemoDB after. All agree with nothing new |
| `addrmenu` | Screens by hash. Undo of a field never changed, the empty Look Up, does nothing. The Look Up's insertion point, which PalmLoom does not draw, is off between 0.8 and 1.2 seconds after a tap here, and on at 0.6 and 1.4: the pictures after Undo and OK are taken at 1 second |
| `addrprefs` | Screens by hash. The Preferences' OK sorts AddressDB again with `DmQuickSort`; the rest needs nothing new |
| `quicksort` | Ten records, keys 3 1 2 1 3 0 5 2 4 1. No quicksort: `DmInsertionSort`'s calls, its ties taken otherwise. A record not above the one before stays; one found equal to the middle of the search goes before it, the search ended; one equal to the record where the search ends goes before it. Records equal do not keep their order: keys 1 end j d b. Attributes and IDs unchanged |
| `copyclip` | Only what is within the source window's clip is copied, each pixel to its place; past it, before it or outside a smaller clip, the destination is left as it was |
| `buttontop` | A button's label is kept within its bounds: in a button 10 high, the standard font's label begins a row above and the frame's top line above it stays |
| `strprintf` | `%d` and `%i` a word widened with its sign, `%u` without, longs with `l`, all printed signed; `%x` eight capital digits at least; `%c` a word's low byte; `-`, `0`, `+`, space and widths, `*` too; zeros before a sign; the length answered |
| `strprintfodd` | A letter that is no conversion is itself, width not kept, no argument taken; a `%` at the end ends the text; `%c` of nought ends the length answered |
| `fontdefine` | Defined from 128 and again, 0 answered; widths from the font's own table, the missing glyph's where it has not the character; metrics from its header; text as wide as the table or the glyphs, the less |
| `memsemaphore` | Nought answered each time; the record keeps what was written directly; no modification counted |
| `lcdaddress` | LSSA is the display window's bits |
| `lcdregs` | LVPW 10, LXMAX and LYMAX 159, LCWCH 0x0101, LBLKC 127, LPICF 4, LCKCON 216, LLBAR 9, LOTCR 63, LFRCM 185, LGPMR 0x1073, the rest 0; written, each reads back, but LGPMR's high byte, which reads 0; LSSA written moves the screen |
| `lcdgray` | Two bits: LVPW 20, LPICF's gray bit, LLBAR 19; one: 10, not, 9; LGPMR 0x0073 after; LSSA does not move |
| `timer2` | Timer 1 the tick (control 3, compare 249); timer 2 running (control 0x33, prescaler 2, compare 55,268); both counters 0 and never moving on the reference, which does not count them between expiries |
| `pwmregs` | PWMC 0x8081, PWMP 10,362, PWMW 5,181, PWMCNT and USTCNT 0; PWMP and PWMW read back; PWMC written with its enable bit reads bit 7 too, once on the release ROM, again on the debug ROM |
| `autooffreset` | EvtResetAutoOffTimer answers nought, about 310 clocks a call |
| `newhandle` | DmNewHandle of 100 to 64,000 bytes made, its handle in D0 as well as A0; of 2,000,000 nought in both, DmGetLastErr nought |
| `winenable` | windowFlags' bit 0x0800 set by WinEnableWindow and a form made active, cleared by WinDisableWindow; the display's flags nought whatever is done |
| `waitwake` | After EvtGetEvent's time out the program goes on 7,056 clocks past the tick's edge; after SysTaskDelay 5,822 for a tick, 4,600 for 2 to 12 |
| `trapcost20` | WinEraseWindow 3,920 clocks and 1.0453 times WinEraseRectangle's rows of the window's size: 200 of 160 by 160 in 75 ticks, of 80 by 40 in 18 |
| `trapcost21` | DmFindDatabase of a name none has 1.84 ticks, and 0.064 more for each database the program has made; of the first it made 0.88, and 0.064 more for each made before the one found. PrefGetAppPreferences finding none 2.06, saved or not; PrefGetPreferences 1.86; CategoryInitialize of three categories 0.94 |
| `trapcost22` | FldDrawField with no text 0.9 ticks plain and 1.4 underlined, and 0.02 a line and 0.035 a character of the text shown (154,500 clocks, 3,250 a line and 5,700 a character plain; 236,500, 5,500 and 5,740 underlined) |
| `trapcost23` | FldInsert draws the field whole, as FldDrawField does, and 37,000 clocks and 290 a character of its text more; FldDelete within a line draws that line, and taking a line out draws the lines after it, 46,000 clocks and 27,000 a line and 5,740 a character drawn (traced: `WinDrawChars` each line) |
| `menusetactive` | MenuSetActiveMenu answers the menu active before; nil set, the menu key opens nothing, the form's menu not loaded again; a menu set, the key opens it |
| `lasterr` | DmGetLastErr: left by a failed DmOpenDatabaseByTypeCreator, kept by DmCreateDatabase, DmOpenDatabaseInfo, DmDatabaseInfo, DmNewHandle, DmSetDatabaseInfo, DmWrite, DmNumRecords and DmCloseDatabase; nought after a DmOpenDatabaseByTypeCreator or DmGetResource that finds, dmErrResourceNotFound after a DmGetResource that does not |
| `appinfo` | SysAppStartup's SysAppInfoType: codeH code 1's handle, stackP and stackEndP the stack's first and last bytes, globalsChunkP the globals' chunk, a5Ptr A5, globalEndP the globals' last byte, memOwnerID 2; a long more on the stack under PilotMain's frame than its return |
| `alerttrail` | No line after a newline that ends an alert's message; an alert no higher than the screen, ten lines of the standard bold shown at most |
| `tablecustom` | A custom item drawn with the font the item before left, the first with the font as set; each other item leaves it bold, and TblDrawTable leaves it so; the clip the whole screen; a custom item's bounds not erased first |
| `resrecover` | MemPtrRecoverHandle of a resource of the program's own, locked: the handle DmGetResource gave; of one of the ROM's, a fatal error, Not a Handle |
| `savebeyond` | WinSaveBits of rectangles reaching beyond the screen: the window as asked, the lines on the screen compressed, none from above or left of it; FrmDrawForm's save clipped to the screen; its parts' costs |
| `dynheap3` | 73,126 free first thing, the largest 69,670; each chunk 8 bytes more than its size made even; the 14,848 freed a run of its own, not one with the run beside it |
| `dynheap4` | Free runs of 69,678, 3,728, 44 and 24 bytes with their headers, each 8 less as its largest; a chunk under 64K |
| `prefheap` | Each call of the preferences opens and closes their database, and so leaves a free run of 36 bytes and one of 14 where the next chunk would have been, not joined; a program's start does the same once. The same on both ROMs |
| `switchheap` | A program that switches to itself is run again by the command it named. Its stack, globals and first chunks are where they were, all it left in the heap freed |
| `dborder` | The databases in RAM come after the ROM's in the order they were made: the reset's, the probe, those it makes. One deleted leaves no place, the next made is last, and one renamed and written keeps its own |
| `oddargs` | `PrefGetAppPreferences` writes what there is room for and gives the size of all. `FntSetFont` past the last font sets font 0; 128 to 131 can be set undefined, and draw as 0; 133 defined, 132 can be set and 133 cannot. A square 3D frame two or three wide draws its right and bottom sides, each line further out beginning further back, and no shadow |
| `oddargs2` | A NaN compared by order raises invalid, by equality not. `FlpCorrectedAdd` gives nought where the answer is more than the powers given below the smaller operand, 48 where given 0. A semaphore is reserved twice, and deleted while reserved, without error |
| `playsmf2` | A key waiting stops a tune at once and a tap within twelve ticks, with the error 0x0809 and the event left, unless the options say it is not to be interrupted. A record is played as its tune is; channels past 15 or backwards are an error. The blocking callback is asked every twelve ticks or less, with its data and the ticks left, and its no stops the tune; the completion callback is called once |
| `tableboxtap` | A checkbox, date, own item and label are tapped only in the bold font's 11 rows, though the label's font is the large. A date gone by has a bold `!` a pixel after it. An item a program draws has the font as the item before left it: only a number leaves it bold |
| `fldpast` | The insertion point put past the end is given back so, and the selection stays there; a letter or a backspace is taken as at the end, and the field drawn as ever. `FldInsert` there never returns, and is left out |
| `tabtap` | A tap in a tab's gap goes to its nearer end |
| `ctlzoo` | Seventy-two controls of random kind, frame, font, anchor and size, and forty changes to them: as the other cases have it |
| `lstzoo` | Thirty-two lists of random font, width, length and height, and sixty-four changes: as the other cases have it |
| `tblzoo`, `tblzoo2`, `tblzoo3` | A popup item is drawn as a popup trigger as wide as its column, in the standard font, and a colon at the column's end; a number past its list gives none. A text item narrower than a character shows nothing |
| `fldzoo`, `fldzoo2`, `fldzoo3` | A field shorter than a line of its font keeps its insertion point and scroll position at 0. `FldGetTextHeight` counts as many lines as the field would show in the font the program has set, those past its own too, and gives them in the field's font. `FldInsert` where the field must grow leaves its insertion point; `FldSetScrollPosition` of one with no lines does nothing. A tap during `SysTaskDelay` waits |
| `frmzoo`, `frmzoo2` to `frmzoo5` | A quick tap on a modal form's title enters it and does not select it; another's is selected. A tap in the form beneath makes its window the draw window too, and closing the one above then gives a `winEnterEvent` alone |
| `tapzoo`, `tapzoo2` to `tapzoo4` | The menu's bar tapped on the open pull-down's title, or beside the titles, closes it and gives a `winEnterEvent` alone, and beside the titles with none open, nothing; another title tapped, an exit before it. A scroll bar's part tapped scrolls once if the pen is down as it is entered |
| `drawzoo`, `drawzoo2` to `drawzoo7` | `WinCopyRectangle` onto a place at or after what it copies, in the same bits, goes backwards, and there only `winPaint` is right: `winErase`, `winPaintInverse` and `winSwap` draw nothing, and `winMask`, `winInvert` and `winOverlay`, where the bits are to be shifted, land each row a word further right than the row below it |
| `strzoo`, `strzoo2` to `strzoo4` | `StrPrintF`'s flag `0` holds for every conversion after it in the format, not its own alone, and a `+` or a space until the next number in decimal is printed; `%u` has its sign printed even before a long that prints as below nought. Everything else asked agreed at once |
| `fltzoo`, `fltzoo2` to `fltzoo4` | The four operations are exact in every rounding mode, downward too: `_fp_round` only adds the mode's bits to those there, so that downward after upward, as `float` asked for it, is upward still. `FlpAToF`, `FlpCorrectedAdd` and an integer made a float round in the mode and raise inexact. `FlpFToA` and `FlpBase10Info` divide by a power of ten to nine digits, cut the rest off, and round the ninth: the eighth is not always the nearest. A number below nought is 0 to an integer without a sign, no flag raised |
| `traps35` | 0xA304 writes the colours kept, black and white first, and keeps those given; 0xA33C answers and writes the program's SysAppInfoType, nil for the action code's |
| `wincolors` | Drawn, erased and lines in the gray nearest the colour by its red, green and blue, its index not looked at; a one-bit bitmap in the foreground and background at two bits, as it is at one |
| `winfirst` | WinGetFirstWindow the latest window made not deleted, the display with none; WinGetActiveWindow nil until EvtGetEvent's enter |
| `drawover` | A form drawn the first time erased whole; a field drawn again erases only its whole lines' rows; a push button turned on by FrmSetControlGroupSelection inverted |
| `drawover2` | A label's cells painted and nothing else erased, first time; a push button on with a label black and its label inverted |
| `grfdraw` | Caps lock's arrow, or the shift's; both set, or neither, nothing |
| `hidebitmap` | Hidden, erased, its usable bit left set: drawn again with the form |
| `traps36` | CRC-CCITT from the seed; the category's records deleted in place, their chunks gone; the Unsaved Preferences opened; a list's bounds and frame erased; the usable bit alone; a pointer to nil, the same each time |
| `errjump` | D3 to D7, the return, A2 to A6 and the stack pointer, the argument on it; the error caught, the code after the throw not run, the list empty after |
| `traps37` | Nil past the items and with no texts; all ones at address 0; the row's flag set and cleared, the others kept |
| `buttonframes` | Bold: corners of seven, two wide; a rectangle's: square, one wide |
| `unsavedinstall` | Seven unsaved and two saved, as the reset made them |
| `unsavedinstall2` | No more for the events; the preference set in the Saved Preferences |
| `unsavedinstall3` | Each database's records and bytes as the reset made them |
| `unsavedinstall4` | DlkGetSyncInfo adds one to the Unsaved Preferences, nothing else does |
| `dlkprefs` | psys 4, 44 bytes, added after the others the first time, the modification number up by one; not again |
| `listzero` | Of neither, nothing; of no rows, the frame and the current row inverted below it, again each time; of no items, the frame |
| `listzero2` | LstSetListChoices of none selects none; the others as set |
| `tablecheck` | Nothing redrawn before the form is; the custom items after a check box in the font as it was |
| `checkshort` | The box by its own font's line, the half divided toward nought; the label within the bounds |
| `todoreset` | One record, its due date 0xFFFF, none |
| `prefv10b` | Nothing written |
| `datetodays` | Month 13 a year in, month 15 426 days, month 0 1,998,816, a leap year's a day more |
| `createdates` | Created and modified now, never backed up; the same after a record and closed |
| `trappatch` | Nought answered and the patch the table's; it called once for each window made, the form's at FrmInitForm and FrmDrawForm, and put back |
| `traps38` | Nought; the app info's ID; the same search as DmFindSortPosition's; the top item no further than the last page, not drawn, and LstDrawList drawing over what was shown; the digits a long that wraps, `e` small only, two exponent digits, one `-` |
| `traps39` | Eight digits, a point after the first, `e` and two digits; out of range past 10^98 or below 10^-92, nothing written; the clip the whole window again |
| `traps40` | A handle's odd, a pointer's even; a record's chunk ID its handle's; the modification date made now where none is given |
| `handletable` | 144 pointers free, then a table of fifty made each time, a chunk of 206 bytes, 214 below the last |
| `dmresetstates` | Every record not busy, its other attributes kept; 0 answered |
| `launchticks` | Tick 968 and 1998-01-01 2:02:21 on the release ROM; 976 and 15:11:07 on the debug ROM |
| `launchticks2`, `launchticks3` | 971 and 969: a tick each 10,013 bytes of the program, the host installing it |
| `launchinstall`, `launchinstall2`, `launchinstall3`, `launchinstall4` | 11, 12 and 13 ticks after the installer's tick, with 4, 204 and 404 resources, and 12 with 30,000 bytes more of globals, which `SysAppStartup` takes 7.47 clocks a byte to make (traced); the clock's second turning as the ticks reach a hundred, 2:02:21 to 2:02:23 |
| `snddocmd` | A tone takes its length in ticks rounded up, waited for or not; no pitch, no length or loudness below 2 takes none; nought answered |
| `menuinit` | The menu loaded, none current, not showing and not made active; the menu key opens a menu given, and its item is chosen |
| `ctlshow` | Show and hide draw and erase at once, setting usable and visible; CtlSetUsable sets the usable bit alone, and a form drawn passes over a control not usable |
| `handlernil` | The handler written at 0x32, where the field would be from nought |
| `dynheap` | Free bytes 73,166 and largest run 69,670 with 300 bytes of globals; three heaps, the first only dynamic; nought compacting each |
| `dynheap2` | 8,000 bytes more of globals take 8,000 from the free bytes and 8,000 from the largest run |
| `dmsearch` | Own resource at its index in the program's database, the system's at its own, each with one and the same open database; -1 and nil for none. A resource's handle's size is its bytes: the system's tSTR 10000 29 |
| `cpuspeed` | 159 ticks for 26.2 million clocks, 350 for 57.7 million, RAM and ROM alike: 164,306 to 164,776 clocks a tick, no wait states |
| `trapcost` | Each call's clocks, the loop's taken away: TimGetTicks 250, SysRandom 669, StrLen 264 and 22 a character, StrCopy 381 and 30, MemSet 773 and 7.6 a byte, MemMove 539 and 16, FntCharsWidth 497 and 188 a character |
| `trapcost2` | WinDrawChars 9,184, 41,848 and 155,338 clocks for 1, 7 and 28 characters, traced: each glyph a copy from the font's bits, so its cost turns on where it lands (`engine/text_clocks.rs`); WinEraseRectangle 9,800, 22,893 and 12,353: 5,436 and a row 175.65 and 1.0638 a column |
| `trapcost3` | WinCopyRectangle 13,917 for 32 by 32 and 24,211 a pixel off; WinFillRectangle 17,458 for 40 by 20; WinDrawLine 4,612 a dot, 4,875 across 100, 9,058 down, 94,208 aslant; WinDrawBitmap 18,117 of 16 square; a lock and unlock 9,553; MemPtrNew and MemPtrFree 13,670 |
| `trapcost4` | EvtGetPen 44,411 with the pen up; EvtAddEventToQueue with EvtGetEvent 6,423; EvtEventAvail 296; FrmGetActiveForm 239; FrmGetObjectIndex of the second object 3,566; FrmGetObjectPtr 568; KeyCurrentState 288 |
| `trapcost5` | FrmDrawForm 258,579 for a title and two buttons and 72,468 for a title alone; DmNumRecords 264; DmQueryRecord 2,026; DmWrite 5,847 of 16 bytes and 8,153 of 160; DmGetRecord with DmReleaseRecord 10,211; DmGetResource with DmReleaseResource 30,140 |
| `trapcost6` | MemPtrNew 8,400 and 70.5 for each chunk made and not freed before it (18, 55 and 178 ticks for 200, 400 and 800 in a run); MemChunkFree 5,150; PrefGetAppPreferencesV10 about 1.5 ticks, and more the more resources the program holds |
| `trapcost7` | WinCreateOffscreenWindow 23,500 and 600 for each not yet deleted, the same at 16 and 160 square made and deleted in turn; WinDeleteWindow 13,900; fifty of 64 square in a run take 14 ticks, which no such cost fits (a gap) |
| `trapcost8` | A bitmap compressed by rows costs about twice a plain one: 11,970, a row 968 and 115.9 a byte, and 11.8 a byte differing from the row above |
| `trapcost9` | FtrGet 21,000; PrefGetPreference 213,200, over a tick; PrefSetAppPreferencesV10 232,200; DmOpenDatabaseByTypeCreator with DmCloseDatabase 188,600. A copy costs only what lies within its source's window: 176 square from a window of 16 as 16 square |
| `trapcost10` | A bitmap drawn at column 0 costs about half what it does at 8 or 3, to the display or off it; DmGetResource of the program's own 8,650, DmReleaseResource next to nothing |
| `trapcost11` | WinDrawRectangle 4,700 and a row 148.4 and 1.235 a column, less than a fill; WinSetClip and WinResetClip 1,400 each; of ten characters, traced, the clip hiding five 36,522 clocks, not 60,150, and hiding all 3,570: a character past the clip's edge is measured and left off |
| `trapcost12` | A copy's shift within the byte costs nearly the same whatever it is; an unshifted copy with a part of a byte at its edges 51 a row more |
| `trapcost13` | A copy's cost follows the 16-bit words its destination spans: one, two and three 64, 68 and 70 to 71 ticks a thousand not shifted, about 81, 93 to 95 and 102 to 103 shifted, shifted left a tick more than right |
| `trapcost14` | The source window's width does not count; a copy to or from a row other than 0 takes about 330 clocks more |
| `trapcost24` | A copy onto itself goes forward when its first word lies below the source's, backward when within it, and costs that way's; a copy clipped at the left or top of either window 52 or 56 clocks more; erase and swap copy nothing; the modes cost as paint but for their middle words. With trapcost3, 9, 12, 13 and 14, and an instruction trace of each, ScrCopyRectangle's clocks read out to the clock for all 87 shapes. Every 500 ticks the system's interrupt takes some 60,000 clocks more |
| `trapcost25` | A character below the font's first costs FntCharsWidth 106 clocks, one past its last 126, one it marks none 180, one it has 188; text cut at an edge costs what the ROM's code says, all 16 records agreeing |
| `trapcost28` | FntWordWrap looks at each character once to where the line is full, 234 clocks a letter, 230 a space and 399 a tab; FntLineWidth 18 a character more than FntCharsWidth, a tab 235; WinInvertRectangle 5,100, and a row 99.6 and 17.76 a byte; SclSetScrollBar 79,240 and 406 a row, and nothing where the bar is as it was |
| `penload` | The pen down, the digitizer is read every second tick, for some 51,000 clocks: a loop of 79 ticks takes 94, the pen held or dragged |
| `trapcost15` | A game's loop of nil events: EvtGetEvent with no wait 7,412 clocks, SysHandleEvent 494, MenuHandleEvent 576, FrmHandleEvent 741, FrmDispatchEvent 1,318 |
| `trapcost16` | WinDrawBitmap of 8 and 16 across: by the display's words a row spans and the shift, 330 more below row 0 |
| `trapcost17` | TimSetSeconds 58.9 ticks to the time it is, 59.0 to another: the system launches each program to tell it of the change |
| `trapcost18` | A save of the screen 4.84 ticks across 160, compressed or not; restored, 3.16 compressed and 0.40 kept as it is. Traced by instruction: a line compressed 128 clocks a byte, 14 more for each that differs, and the copy's own part a line by the words it writes; read out (`save_clocks`) |
| `trapcost19` | TimGetSeconds 2,272 clocks, the loop's own taken away (40,000 in 577 ticks) |
| `penraw` | PenGetRawPen: 0xFFF6 with the pen up; down, x 255 less the screen's and y 255 less the digitizer's step; PenRawToScreen back |
| `memoshift` | Graffiti's indicator in a memo: the punctuation shift a dot, caps lock an arrow over a line, each erased as it goes |
| `memoshift2` | Under the shift, a 7 is typed as it is and the shift goes; a tap shows the punctuation shift's dot in the arrow's place, the shift gone |
| `memoshift3` | Graffiti's shift in Memo Pad's new memo: the first line up only takes away the shift's mark of being set by itself, the second the shift; the punctuation shift takes the shift away, a period, then a small i |
| `memoautoshift` | A letter in Memo Pad's new memo, small, takes the shift's mark away: a line up after it is the shift, and the I after a capital |
| `graffitimiddle` | The writing area's halves meet between x 89 and 90; after the punctuation shift, a stroke in the numbers' half is a number, the shift gone |
| `findother` | Another program's match tapped in Find: nothing written or launched, the caller's appStopEvent queued between the window's exit and the pen's lifting |
| `silkbuttons` | The writing area's "abc" (x 27 to 44) and "123" (116 to 132) from y 207: a tap's key, 0x0110 or 0x0111 with the command modifier, the punctuation shift gone; strokes begun there Graffiti's; the pen's y no lower than 215 |
| `keyboard` | The System's keyboard over a memo: "abc" opens form 10300, the memo's text handed to its field, the letters' keys drawn from the layouts' resource; Done hands it back |
| `keyboardlayouts` | The keyboard's return and tab keys, given to the field as its keys; "123" and "Int'l": the push buttons switched, the layout before erased block by block and the other drawn, a key typed on each; a tab in a field drawn to its stop 20 pixels from the line's start |
| `keyboardnumbers` | "123" below the screen opens the keyboard on its numbers' layout, its push button on; "abc" with no field focused does nothing to the screen (the trace: a sound) |
| `keyboardtaps` | Taps on the keyboard's own field, which place the insertion point there as in any field, and on its title and the space between its controls, which do nothing |
| `calcrandom` | The Calculator given a seeded run of 45 random taps and strokes: its display's text changed by the Calculator itself while keys still reach its field, which made ours index past the text |
| `punctuationkeys` | Under the punctuation shift, N's stroke a double quote; "abc" with the shift's dot shown, the dot gone when the keyboard closes |
| `clipboardempty` | ClipboardGetItem before anything was added, of text, ink and bitmaps: none and a length of 0; ink none after text was added |
| `pwdset2` | PwdSet with no password set and an empty new one or an old one given, and over one with the old NULL: nothing changed |
| `menukey` | A letter written with Memo Pad's menu open: the menu closed, the bits behind it back, and the key Memo Pad's, a new memo made |
| `menukeys` | The linefeed and 0x1D written with Memo Pad's menu open: each closes the menu, the list as it was |
| `menudrag` | The menu follows the pen till it is lifted: from title to title along the bar, down from a title into its pull-down, up from there to the bar, and lifted off both, the pull-down closed and the bar left; a separator does nothing, and an item is the one lifted on. Menu with the menu open closes it |
| `dialogmenu` | Find's menu open over the Calculator: the command stroke closes it and does no more, and the dialog gone, Menu opens the Calculator's own |
| `popupsilk` | The silkscreen's buttons with a list popped up: Find, Menu and Calculator each close it, nothing chosen; Find and Menu open nothing, Calculator stops the program |
| `popuptyped` | Keys typed while a popup list waits, then a tap on Menu, on Find, beside the list or in the writing area: which the list looks up, and which the program is given |
| `popuppages` | The scroll buttons pressed while a popup list waits: it is paged as the button goes down and again as it is let go; a row tapped while the button is still down is chosen after one page, and the second key is the program's |
| `popupapps` | Applications with a list popped up closes it and stops the program |
| `dayplaces` | SelectDay's days in a month not the chosen date's: counted in the month shown, a place before the first in the month before, one after the last, in its week, in the month after |
| `statusdialog` | A dialog opened by a shortcut: the item's name gone from the screen's foot before it is drawn, and not put back over it after |
| `graffitiswallow` | A P after the punctuation shift makes nothing and takes the next tap or line in its half with it; an R makes nothing and leaves nothing. On both halves |
| `graffitiswallow2` | A stroke straight after that P makes nothing in its half and ends it, but a caret, which leaves it; one in the other half is its own |
| `graffitiswallow3` | `GrfSetState` ends what that P left: the next tap is the punctuation shift again |
| `statusclose` | A program stopped with "Command:" showing: nothing of the buttons under it left on the screen |
| `findmenuleft` | Applications with the menu open over Find: the dialog erased before its menu is let go of, so its top line comes back with what was under the menu |
| `alertcommand` | The command stroke in an alert, which has no menu: nothing shown |
| `graffitihelp` | Graffiti Help, from Find's menu: six pages, a picture each, its arrows and the scroll button turning them, the button two a press, one as it goes down and one as it is let go; Done, Find under it again |
| `graffitihelpcalls` | `SysGraffitiReferenceDialog` opens at the page it is given, the default's the first; it and `SysKeyboardDialog` leave a `winExitEvent` and a `winEnterEvent` for the program, and the keyboard called before they are taken does nothing |
| `finddrag` | A match of Find's is chosen where the pen is lifted on it: dragged off, or onto it from elsewhere, nothing |
| `menudotleft` | The punctuation shift's dot stays on the screen where a stroke is written with the menu open, the shift used up; through a tap in the text and the memo scrolled |
| `dragbusy` | A drag begun while the Address Book is opening its edit view: the pen moves on meanwhile, and what is selected is from where it is once the field follows it |
| `addrcommandcursor` | "Command:" drawn over the insertion point, the Address Book's Look Up line's, turns it off, and it is not on again as "Command:" goes, nor after Find |
| `calcextended` | The extended shift is kept through a tap in the Calculator's display, a field that cannot be edited: the command stroke's line after it is an x, not the command |
| `mailreturn` | A return in the To line of Mail's new message: the body's row, pushed past the table's foot, is no longer usable, `TblFindRowID` passes it over, and Mail puts it back shorter |
| `findbusy` | Find's search stopped by a tap as To Do's ends, before Mail's: how long each program takes to be asked, by its resources, its heading and the text it looks through; Find More goes on from To Do |
| `wrapcursor` | The insertion point where a line wraps: put there by an offset or a character typed, at the end of the line above; by the pen, on the line tapped |
| `popupprevious` | The stroke for the field before, with a popup list open: the list closed, nothing chosen, and the stroke dropped |
| `keyboarddrag` | A key of the on-screen keyboard dragged off: drawn plain as the pen leaves it, no other key inverted, and nothing typed; held, it stays inverted till the pen is lifted |
| `halfredraw` | The shift's arrow, left on the display by a stroke written with the menu open, goes when a stroke changes halves, letters to numbers or back, and not before |
| `keysedge` | The on-screen keyboard tapped on the lines between its keys: one at a key's left is its own, that at its right the next key's; one below it its own, a top row's above it too |
| `emptyhold` | The pen held in an empty line within a text, not its last: the insertion point's blink begun again till the pen is lifted, a line of a linefeed alone not being empty |
| `labeldragoff` | A table's popup, a phone label of the Address Book's, pressed and dragged off: no list; lifted on it, its list |
| `helpcontrol` | Arrows, a backspace and a return written while Graffiti Help is open: nothing |
| `cursorleft` | The stroke left and back, in either half: the insertion point a character left; and a point down and up, a u |
| `graffitihelphold` | Graffiti Help's arrows held, and dragged off and back: a page as each repeat's wait ends |
| `yeardragoff` | The year arrows of the dialog that picks a date, held, and dragged off and back |
| `tipspages` | The Tips dialog with a text of several pages: its arrows tapped, held and dragged off, the scroll button, a return and a backspace |
| `keyboardhold` | The keyboard's arrows held, and dragged off and back: a line for each repeat |
| `arrowkeys` | The arrow characters in a field of several lines, by row and column: over wraps, blank lines and either end, with text selected, and scrolled away |
| `findbusymatch` | Find's search stopped by a tap on a match it has found: gone to |
| `findbusydrag` | Find's search stopped by the pen put down on a match and dragged off: none chosen |
| `timenextnone` | Set Time's next field stroke with no time: the push buttons with empty labels, then an hour for the end |
| `timenextok` | The same stroke, then OK: the event given its times back |
| `datealarmtap` | The alarm clock beside a Date Book appointment tapped: its details |
| `datealarmbelow` | The space below the clock, beside the appointment's second line: nothing, tapped or dragged from |
| `undocutmoved` | Undo of a Cut after the insertion point is moved: by a tap, nothing; by arrows, put back where it is |
| `undobackmoved` | Undo of backspaces with arrows between; Cut and Copy of nothing; a Cut back to a sentence's end |
| `cutlong` | Cut and Copy of a thousand characters and more: refused with an alert |
| `clipboardslots` | The clipboard's items, one of each format, as a program finds them: its own, and what a field's Copy and Cut leave |
| `uniqueevents` | Events that take another's place in the queue, by type and id; a field's change notices, `CtlHitControl`, a form's user-modified state |
| `ctlhandle` | Controls and a list given their events by a form and by a program itself: a frame's edge, a push button in no group, a disabled button, the pen dragged off |
| `scrollparts` | A scroll bar's arrow or track pressed and the pen moved off it, back on it, or along it; the car held and the pen moved a little |
| `dmothers` | The data manager's calls programs make less often: categories moved, secret records removed, a handle's record found, the databases open, resources renamed, resized, detached and attached |
| `memflags` | A chunk's flags, owner and card, by handle and by pointer, its owner set and its locks reset |
| `gsicalls` | Graffiti's state indicator placed, set and turned on by a program, and a form's own after |
| `invertframe` | Frames of each kind inverted, over white and black, and again |
| `sclcalls` | A scroll bar drawn, set and given events by the program itself, over a black patch |
| `smallcalls` | `MemHeapCheck`, `GetCharSortValue`'s table, `CategoryGetNext` and `InsPtInitialize` |
| `menudraw` | A menu opened by the program itself, with `MenuDrawMenu`, tapped, closed and drawn again while it shows |
| `latecalls` | Numbers with a country's separators, `SysBinarySearch`'s every comparison, and errors' texts |
| `lstscroll` | A list scrolled by the program itself, by its lines, a page and more, one it draws itself too |
| `latemenu` | A menu made active by its resource's id, points in a form's title, and a window moved before it is drawn |
| `daycalls` | A month's days drawn by the program itself, by the day, the week and the month, and tapped and dragged over |
| `tablestatic` | A table's text items typed in past their lines' ends, one in a row of static height |
| `fieldvisible` | `FldMakeFullyVisible` of fields that show all their text and do not, and one tapped |
| `penpoints` | Strokes read point by point from the pen's queue, half read, unread and let go of; Graffiti's store of points, to its hundred; `EvtWakeup`; and Graffiti turned off and on |
| `hwrcalls` | Small calls to the hardware and the kernel: delays, the battery's level, interrupts masked, owners, the digitizer's points; and `EvtWakeup` before a button, a tap and a queued key |
| `dbimage` | `DmCreateDatabaseFromImage`: records, resources, application information, a read-only image, a name taken or too long |
| `v10calls` | The first system's category, day and keyboard calls; chunks freed by their owner; `PwdRemove`; `WinModal` |
| `dmedges` | The data manager asked for what is not there: past the last resource, deleted records, a modification number set, a category of no such name; `FindStrInStr` of nothing; the days of months there are none of |
| `alarmpast` | Alarms set for a time gone and for now |
| `objedges` | Bounds and positions of each type of a form's objects, read and set |
| `lstselect` | `LstSetSelection` of lists shown: in view, out of it, past the last, none, one the program draws, one erased |
| `tblhandle` | `TblHandleEvent` and `FldHandleEvent` called by a program that never calls its form; items selected in rows not shown |
| `confirmkey` | The confirming key given a form: nothing focused, a field, a table's text edited, a default button |
| `smalledges` | Dates out of range, `StrPrintF`'s odd forms, negative rectangles clipped, a feature the ROM has set, lists of no databases |
| `delaytap` | `SysTaskDelay` with a tap, keys or a button meanwhile, and what comes after |
| `depthcopy` | Copies and bitmaps between one bit a pixel and two, patterns and gray in set colours, and off-screen windows given other bounds |
| `fieldagain` | `FldRecalculateField` of a field scrolled or whose text changed under it, and fields centered and right-justified |
| `dialoghandler` | `FrmDoDialog` of a form with an event handler: every event it is given, one it takes, a button's too, going no further; a field typed in; and each kind of control tapped in a dialog with none |
| `menuwhile` | A menu drawn again, another set in its place by `MenuSetActiveMenu` and `MenuSetActiveMenuRscID`, and each disposed of, while they show |
| `titlecalls` | `FrmSetTitle`, `FrmCopyTitle` and `FrmGetTitle` of forms drawn: a tab, a bar, a dialog with a frame and without, none and an empty one; and `FrmSetCategoryLabel`, a name too long cut |
| `categoryedges` | Categories named "" and too long, their unique IDs past 127, names cut to a trigger's 70 pixels, a list of names not there, and records moved and deleted by category |
| `popupkeys` | Keys while a popup list waits: letters that look an item up in a `SEARCH` list, a backspace and a linefeed, the scroll buttons' and other commands |
| `fieldbounds` | Fields' bounds set while they show, by `FldSetBounds` and `FrmSetObjectBounds`: taller, shorter, wider, moved, scrolled, with no text, with the focus, and of one line |
| `capsshifts` | Graffiti under caps lock: the extended and punctuation shifts, the command stroke, the fields' strokes, a backspace and a number, with `GrfGetState` and the state indicator after each |
| `drawelsewhere` | A form's controls, list, field, labels and title drawn, erased and changed with drawing set to another window, and with no form active |
| `tableelsewhere` | A table and a scroll bar drawn and changed in another window, erased or black, and `LstHandleEvent` of one list with another's event |
| `listarrowtap` | A form's list taken by `LstHandleEvent`: its arrows tapped, the pen dragged to another item, beside the list, and below and above it, where it scrolls |
| `popupdrag` | `LstPopupList` with the pen: its arrows tapped, a drag from item to item and off the list, and held above and below it, where it scrolls |
| `memocatdrag` | Memo Pad's Edit Categories' list with the pen moved: to another item, off the list, held above and below it, off its arrow, and onto it from above |
| `tableclip` | `TblDrawTable` and `TblRedrawTable` of items that draw outside the table, with and without a clip the program set, and the clip a drawing routine is called with |
| `ctldrag` | A button, check box, push buttons, selector trigger and repeating button with the pen held on them, slid off and back: how they show, and the events they queue |
| `tablehold` | A table's check box, label, number, date, popup, custom item and note with the pen held on them, slid off and back: how they show, and the events queued |
| `heldselect` | Text dragged over in fields, one after another, and a form's title's "i", pictured while the pen is held |
| `heldscroll` | A field of ninety lines a drag scrolls, pictured while the pen is held below and above it and back within |
| `setfocus` | `FrmSetFocus` given a form's fields, button, list, label, table and none, one after another, and of a form not active: who has the focus, what is selected |
| `tapfocus` | A form's objects tapped after a field or a table's text has the focus: who has it, what is selected, the text saved; a button behind a table's empty part |
| `tblrelease` | A table's text edited and let go: the columns inverted beside it, what its save routine sees, and what its answer does |
| `tblload` | A table's text items whose load routine is none, fails, gives nothing or sets the field itself: drawn, grabbed and tapped |
| `tbleditload` | What a table's load routine finds of its table as it is called, to draw and to edit, grabbed and tapped; the most characters set there |
| `latesilk` | Taps made while the probe is busy, handled after: the silkscreen's Menu, a title and an item, the last still held or lifted, elsewhere, and in the writing area; each event, who took it and whether it waited |
| `ctllabel` | Controls of each kind given longer, shorter, empty and no labels, anchored at the left and at the right: their bounds and what is erased |
| `ctlover` | Controls of each kind and frame, on and off, drawn again over lines, with a label and with none |
| `listheight` | A list's height set to fit and past the screen: where it is moved, and the item it is scrolled to; and by CategoryCreateList |
| `aboutother` | AbtShowAbout of other programs, by their names or their databases, and of none, with a version of its own |
| `aboutnone` | AbtShowAbout of another program and of itself, by a program without a version, and the Graffiti indicator turned on with none placed |
| `ctlhide` | Controls of each kind erased, drawn, hidden, given a value and shown, usable or made not usable first |
| `objhide` | Objects of each kind hidden and shown, their form drawn or not, and a group with none, one or several on given a selection in it or past it |
| `listover` | Lists drawn over lines, once and again: with texts too wide, a height that is no number of rows, no texts, a draw function, the scroll bar attribute, scrolled past, and scrolled by LstScrollList |
| `popupodd` | Lists popped up as wide as the screen and nearly, past its edges, with texts too wide, no texts, the scroll bar attribute, a height no number of rows, and nothing current |
| `fieldcalls`, `fieldcalls2`, `fieldcalls3`, `fieldcalls4`, `fieldcalls5` | 60 field calls each in a pseudo-random order, on fields of several lines and of one: text put in, deleted, cut, pasted and undone, selected, scrolled, its font changed, the focus given and taken; what every one leaves, and the screen |
| `tblcalls`, `tblcalls2`, `tblcalls3`, `tblcalls4` | 50 table calls each in a pseudo-random order, on a table of five rows and five kinds of item: rows put in, taken out and marked, items selected and edited, columns and heights changed, the table drawn, redrawn and erased; what every one leaves, and the screen |
| `ctlunusable` | Controls of six kinds drawn and then made not usable: given another label, a value, drawn and erased |
| `wincalls`, `wincalls2` | 55 drawing calls each in a pseudo-random order: lines, rectangles, frames, text, copies, scrolls, clips, patterns, in the form's window, a framed one and one off the screen; and the screen after every one |
| `patternplace` | Where a pattern, a gray line and frame and an underline count their dots from, in windows at even and odd corners and off the screen; and text underlined over black |
| `patternleft` | The pattern that lines, frames, text, a field, selector triggers and a form drawn in gray leave for the next fill |
| `evtzoo`, `evtzoo2`, `evtzoo3` | 200 calls each in a pseudo-random order on the queues of events, keys and the pen, no form shown: added, added in place of their like, asked after, flushed and taken |
| `prefzoo`, `prefzoo2`, `prefzoo3` | 150 calls each in a pseudo-random order on two programs' preferences, by the calls of 3.0 and of 1.0, in every size and version, and on the system's choices; the last error after each |
| `flowzoo` to `flowzoo5` | 50 steps each in a pseudo-random order of a program of five forms made so too, by an event loop: gone to, popped up, returned from, updated, saved, closed, their menus set and opened; the events that came, what each form's handler was given, and a picture |
| `livezoo` to `livezoo8` | 45 steps each of `flowzoo`'s program with fields, and taps anywhere, keys typed, a menu's items tapped, and alerts and dialogs opened by a form's handler |
| `underzoo` to `underzoo8` | Five fields of several lines over labels, and 14 calls of each in a pseudo-random order: keys, arrows, `FldInsert`, `FldDelete`, `FldSetSelection`, `FldSetInsPtPosition`, `FldScrollField`; where it is scrolled to, and a picture |
| `penzoo` to `penzoo4` | `underzoo`'s fields, some of one line, tapped and dragged over and out of by the pen, with some keys, `FldSetSelection` and `FldScrollField` |
| `tabzoo` to `tabzoo8` | 50 steps each of a program of a table of records as To Do's, its texts edited in place by an event loop: taps, drags, keys, records paged, the focus let go; the events that came, the rows' heights, and a picture |
| `penwait` | `EvtGetEvent` by its timeout while the pen is down, held still or moved: the `nilEvent`s and `penMoveEvent`s till it is up |
| `memozoo1` to `memozoo20` | 36 to 50 steps each of a program as Memo Pad's edit view, by an event loop: keys, taps, drags, pages, the scroll bar, menus, shortcuts, a category popup, the alert before what cannot be undone, over lines the program draws; the events, the selection, the scrolling, and a picture |
| `leftzoo` to `leftzoo8` | 90 or 110 calls each of those no other random probe makes: `FrmUpdateScrollers`, `FrmSetGadgetData`, `InsPtSetHeight`, `TblHasScrollBar`, `TblSetBounds`, `TblGetItemFont`, `KeySetMask`, `GetCharCaselessValue`, `FrmActiveState`, with Booleans of 0 to 3 |
| `addrzoo1` to `addrzoo8` | 50 steps each of a program as the Address Book's list, by an event loop: rows it draws itself tapped and dragged over, a name looked up as it is typed, a category popup, arrows held; the rows drawn, the events, the selection, and a picture |
| `datezoo1` to `datezoo10` | 46 steps each of a program as the Date Book's day view: texts edited in place, rows put in, taken out, marked, kept from growing, the days' push buttons; the rows' IDs, heights and marks, the events, and a picture |
| `dlgtable` | `FrmDoDialog` of forms with a table whose rows the program draws, or loads the text of: each call, the windows and the insertion point then, a picture while it waits and after, and its answer, a row tapped or not |
| `keyhard` | `KeyCurrentState` asked over and over while the first hard button, or a half of the scroll button, is held, and the keys queued for it; then with `KeySetMask` masking two of the three |
| `lowsave` | A dialog and an alert shown with no more than 4,000 bytes of the dynamic heap free, over one form and two, with handlers that take the `frmUpdateEvent`, do not, or are not there: what each is told, and pictures after |
| `netlibopen` | The Net library opened and closed by a program with nothing set up: errors, the open count, ticks by eights, the screen; with it closed, open once and twice, a host by name and by numbers, and what is told of it, a socket opened, sent from, read, connected and closed; settings of wrong lengths and of other interfaces |
| `setinfo` | `DmSetDatabaseInfo` of names taken, empty and too long, and of a database in the ROM; a search that finds nothing; a handle with its top bit turned over |
| `maskdlg` | The scroll button's halves pressed while `FrmHelp`, a popup list, `FrmAlert` and `FrmDoDialog` wait, all buttons taken, all masked by `KeySetMask`, the lower half alone; the first hard button masked in an alert: pictured after each, the answers, the keys after |
| `unrun` | What no other recording reached: the length `SndPlaySmf` gives of tunes by frames, with tempos, system messages, running status and faults; a file opened twice; `FrmActiveState` with no form active; events handed to a table and a field; a repeating button left and come back to; a dialog's check box, popup trigger, push buttons and selector |
| `openmodes` | A database opened in eight modes while it is closed, open to read, to write, exclusively and twice, and marked not to be written; the ROM's, the shortcuts and the probe's own; and what `DmGetLastErr` says |
| `unrun2` | More that no other recording reached: a file read by negative sizes, by none and destructively; a window off the screen there is no room for; a bitmap with a table of colours; `FntWordWrapReverseNLines`; changes to records and resources of a database open only to read; a table's row edited till it outgrows the table; rectangles of negative size; memory calls of the wrong chunks |
| `unrun3` | More that no other recording reached: a drag over text back to its start; a table's label left while another is selected; a table not to be edited given a pen down and a height's event; a row grown by lines put in at once and shortened; `ErrLongJump`; and calls that are fatal, a full event queue among them |
| `macrokeys` | Shortcuts whose expansions hold keys in hexadecimal digits, a byte 2, and a byte 3 of no act, drawn as strokes |
| `unrun4` | More that no other recording reached: a menu's item with the bit that hides it from Palm OS 3.5 on; the serial link's sockets there are not, open already, all taken and not open |
| `unrun5` | More that no other recording reached: a list's items dragged past its ends at a leap; a repeating button left and come back to; a file stream with a block spoilt, its blocks' attributes as it is read and written; the storage filled, how many records it takes, and records and streams made and grown with it full; a locked record grown; an event dispatched to a form with no handler |
| `unrun6` | The storage full: a database, handles, a record, resources and a preference made, a resource and a preference grown, and of no bytes, each with its last error; all again with room; a locked resource grown |
| `unrun7` | The dynamic heap full: chunks, a database opened, windows off the screen, bits saved and the version's string, each again with room; and what is fatal of a window, an array of pointers, the clipboard, a form, a field's text grown and a feature set |
| `unrun8` | A field whose text is a record's, with the storage full: text put in, put in over a selection and typed, the system's alert each time, and what is left of the field, its record and the database's modification number; and again with room |
| `installeddb` | What installing a database leaves of it: SysRandom's numbers after, its header, its records, the unique IDs the next ones are given, and the program's own header; and the first ID of a database made, reckoned from SysRandom, the ticks and the seconds |
| `wakeup` | Off by SysSleep, woken by the first hard button, tapped and held, with the scroll button before it, by an alarm on the minute and within one, and by the button before an alarm: the clock, the ticks, the buttons down and the events then |
| `autooff` | The auto-off time set to seven seconds: the key that turns the device off, unhandled and come again each tick; held off by EvtResetAutoOffTimer; handled, the device off, a minute turning, and woken by the first hard button; and never, set to nought |
| `offdialog` | The device turning itself off while FrmHelp, a popup list, an alert and a dialog wait, and turned on by the first hard button: the running program's, masked by KeySetMask, and the Date Book's; pictured off and on |
| `penflush` | EvtFlushPenQueue with the pen down: at its going down, at every one, at a move, at its lifting and after the program was busy; strokes of several lengths and taps, over the display and in the writing area, whose events and points are told |
| `offapps`, `offapps2` | The device turning itself off in the Date Book, Memo Pad, To Do List, Address Book and Calculator, in the view each opens with and with its menu open, and on by the first hard button |
| `exgyes` | ExgDisconnect after a failed ExgPut, its alert answered Yes, twice, and No: what comes up, what it answers and the preferences after |
| `shuffles` | SysQSort and SysInsertionSort of a comparator answering at random, twenty that run to the array's end; DateToAscii, DateToDOWDMFormat, DayOfWeek and DayOfMonth of days there are not and years far off |
| `offplay`, `offplay2` | a game launched by `SysAppLaunch` with the auto-off time at three seconds: as it begins, off, woken by the first hard button, tapped, and left by Applications |
| `almsoon`, `almtogether` | an alarm set for now and each of the next four seconds; two alarms one to four seconds apart: when each is told of, and the keys |
| `almother1`, `almother2` | an alarm of another program installed, one that shows nothing and one that shows its alert, over the probe: what shows, and the events in order |
| `almpoll` | an alarm come due while the program polls for events with no time to wait, and while it only looks whether one is there |
| `other1`, `other2` | another program installed: its place among the applications, its database's information, size and resources, launched without globals by five commands, given the first hard button |
| `dmshuffle`, `dmshuffle2` | records shuffled by `DmQuickSort` with a comparator answering at random: the order each leaves, and the changes counted |
| `alarmpen`, `alarmstroke`, `alarmsound` | an alarm come due with the pen held or dragged, writing or on a button, and during a sound or a loop that only looks at the pen |
| `pollkeys`, `pollpen`, `polloff`, `pollbattery` | keys, a button, the pen, the auto-off time and the low battery's key, as the program asks for events with no time to wait |
| `findleft`, `dialogleft` | the events left after Find cancelled with no form up, and after Find and the program's own dialogs with one |
| `alarmmenu`, `alarmkeyb`, `alarmheld`, `alarmlist`, `alarmlist2` | an alarm's alert over a menu, the keyboard, controls held and a popup list, and the events after |
| `dialogsleft`, `dialogsleft2` | the events left after an alert, the Tips, Graffiti Help and Set Date, with no form up and with one |
| `buttonover`, `offover`, `offover2`, `batteryover1` to `batteryover5` | the first hard button, the auto-off time and the low battery's key over a menu, a popup list, the keyboard, Graffiti Help and a button held |
| `buttontwice` | when a hard button's key is a double tap: how long after the last, held, the pen down between, `KeyRates`' delay |
| `dialogsleft3`, `dialogsleft4` | the events left after Set Time, About, the keyboard and the Phone Lookup |
| `keyboardclosed` | how long the keyboard takes to close, by its field's text |
| `alarmover1`, `alarmover2`, `buttonover2` | an alarm's alert, and the first hard button, over the Tips, Set Date, Set Time, About and an alert |
| `scrolltwice` | when a scroll button's key is a double tap |
| `categoryleft` | the events left after a category's popup list and Edit Categories |
| `writeover`, `writeover2` | Graffiti and a key typed over the Tips, Set Date, About and an alert; they and a scroll button with a menu open |
| `offover3`, `offover4`, `batteryover6` to `batteryover8` | the auto-off time and the low battery's key over Set Date, Set Time, About and an alert |
| `dialogover` | an alert, the Tips, Graffiti Help, the keyboard and Set Date over a program's own dialog |
| `twiceplay` to `twiceplay6` | a program of the collection run twice, other formats set, over the end of 28 February 2004: registers, databases left open, `FrmGotoForm`'s D0, the insertion point after an alert, D3 in a handler, a dialog's form deleted under it |
| `gotoregs2` | what `FrmGotoForm`, `FrmPopupForm` and `EvtAddEventToQueue` leave in D0 with the draw window lower down, offscreen, and a form active |
| `handlerregs2` | what a form's handler finds in D3 to D7, dispatched to, saved and closed, and the caller after |
| `insptalert` | the insertion point after an alert, a dialog and `FrmActiveState`, moved before out of the field with the focus |
| `clockwakes`, `clockwakes2` | what setting the clock does besides: a nil event, the auto-off time begun again, no first second of a minute; and when the seconds turn after |
| `trapcost39`, `trapcost40` | setting preferences and the clock and the search for programs, timed, alone and with a program installed beside |
| `trapcost41`, `trapcost42`, `trapcost43` | the sorts past their comparators, the Tips opened and closed, and objects of a form shown and hidden, timed |
| `trapcost44`, `trapcost45` | the system's handlers given events that are not nil, and keys queued, taken and handled, timed |
| `trapcost46` | characters typed into fields of one line and many, underlined and not, at the end and before others, timed |
| `launchbeside`, `launchbeside2` | King and YahtC, which deal by the ticks, run twice: the same deal only where a launch, and the Tips, take the device's time |
| `wakeinside` | `EvtWakeup` before a wait of the system's own (an alert, a popup list, a button held, a menu): which wait takes its `nilEvent` |
| `trapcost47` | WinDrawLine and WinEraseLine timed: across, down and aslant, of several lengths and slopes, and cut by the display's edge |
| `trapcost48` | WinDrawBitmap of bitmaps not compressed: five widths at the sixteen columns of a word, and three heights |
| `trapcost49` | The same of bitmaps compressed by rows, every byte of a row changing, half, and none |
| `midnight` | The ticks and the seconds as each second turns, past midnight, by a loop that reads the clock and by waits, a tap and a key due after |
| `launchleaves` | What is free in the RAM's heaps as preferences and the clock are set and a program is launched and left, twice |
| `trapcost50`, `trapcost51` | application preferences kept and not, and the search for databases gone on with, timed, alone and with a program installed beside |
| `twicebridge`, `twicematch` | Bridge and Match-12 run, tapped, left and run again on what they saved, with other formats and the clock at the end of 28 February 2004: both deal by the ticks |
| `timetold` | A program told that the clock is set: the command, its block, the launch's flags and the time it sees, by `TimSetSeconds` and by `SysBroadcastActionCode` |
| `flushbusy` | EvtFlushPenQueue with the pen down and the program busy till after it is lifted: flushed early, late, as it is lifted and twice, taps and a stroke; whether the pen is said to go down and be lifted after |
| `closekept` | `FrmCloseAllForms` and `FrmGotoForm` where a form's handler answers that it has handled `frmCloseEvent` |
| `lasterr2` | What `DmGetLastErr` answers after each data manager call, an error left before it |
| `filezoo`, `filezoo2`, `filezoo3` | 150 calls each in a pseudo-random order on up to three file streams: opened in every mode, written, read, sought, truncated, used up as read, closed and deleted; where each then is, and its database's blocks |
| `reszoo`, `reszoo2`, `reszoo3`, `reszoo4` | 150 calls each in a pseudo-random order on the resources of two open databases: made, resized, renamed, moved between them, removed, and sought in one and in all; the last error and every resource after each |
| `dmcalls`, `dmcalls2` | 120 data manager calls each in a pseudo-random order on one database's records: made, removed, deleted, archived, moved, resized, sorted, sought by category; and every record after each |
| `txtcalls` | 300 string, font and date calls with pseudo-random arguments, and what each answers |
| `frmcalls`, `frmcalls2`, `frmcalls3` | 50 form calls each in a pseudo-random order on a form of twelve objects: hidden, shown, moved, given the focus, titled, erased and drawn; and the screen after each |
| `heapwalk` | The dynamic heap as a program finds it, walked by its chunks' headers: where each is, its size, flags, locks, owner and handle; and after a chunk is made |
| `memcalls`, `memcalls2`, `memcalls3` | 200, 200 and 400 memory manager calls in a pseudo-random order: chunks made, freed, locked, resized and the heap compacted; ten small ones, ten that fill the heap, and ninety, more than its handles; where the chunk is after each, and the heap's free bytes |
| `heapcalls` | What system calls make, change and free in the dynamic heap, chunk by chunk: databases opened and closed, features, the clipboard, preferences, windows and bits saved |
| `savedbits` | What `WinSaveBits` keeps of a blank and a drawn screen at ten places and sizes: its bitmap's fields, its bits' chunk's size and bytes |
| `syscalls`, `syscalls2`, `syscalls3` | 250 calls each in a pseudo-random order: preferences, features, the clipboard, a resource database, categories and the event queue; each answer, and the dynamic heap's free bytes after it |
| `fieldheap`, `fieldheap2`, `fieldheap3`, `fieldheap4` | 178 calls each in a pseudo-random order that change what three fields hold: after each, the field's block, its text's chunk and its lines', and every chunk of the dynamic heap gone or new; then the form deleted |
| `menucalls`, `menucalls2` | 60 menu calls each in a pseudo-random order, on two bars and a form's own: made, set active, drawn, disposed of, the status erased, keys, the command stroke and taps: the answer, the error, the `menuEvent`, the bar's flags, menu and item, the insertion point, the heap in use but the saved bits, whose compressed length depends on the stack, and the screen. A status goes at a nil event 150 ticks after "Command:" or 90 after an item's name; a separator tapped leaves item -2 |
| `sclcalls2` | As `sclcalls`, 60 in a pseudo-random order: the car's enter event with the pen up already moves the value to where the car was last taken, the minimum if never |
| `quicksort3` | DmQuickSort of 31 to 300 records nearly in order: where a partition exchanged a few, one to a thirty-second of the records, all of them are sorted by insertion instead of the two parts |
| `sysqsort` | SysQSort is a quicksort past twelve elements, `DmQuickSort`'s but for how the pivot is put in its place, so equal elements do not keep their order; SysInsertionSort finds each place by halves; elements none wide, or fewer than two, are left |
| `encrypt` | EncDigestMD4 and EncDigestMD5 are RFC 1320's and 1321's, EncDES FIPS 46's of one block, the key's parity ignored; no error from any |
| `dbprotect` | The system protects Net Prefs, Net Library and MS-CHAP Support itself, in a chunk of six bytes each at global 0x28A; DmDatabaseProtect counts who asks, by card and ID, there or not; one protected is not deleted, 539, one open 517 first, one in the ROM 526 |
| `fatalalert` | SysFatalAlert draws its dialog on the display's lower two thirds with no window made, in the bold font, which it leaves, the draw window the display; answers 0 as Reset is let go of where the pen came down on it; the dialog stays drawn; it looks at the pen and takes no event, so every stroke is the program's after, each lifting at the pen's last place, its own points the data. The retail ROM's: the debug one's dialog has more in it |
| `errdisplay` | ErrDisplayFileLineMsg gives SysFatalAlert the file, ", Line:", the number, ", " and the message, then calls SysReset, by the trap table; bit 0 of the word at 0x270, 0x40 before, is set meanwhile |
| `cardinfo` | MemCardInfo, MemHeapFreeBytes and the counts of heaps and databases, of card 0 and of a card 1 there is not |
| `intregs` | The DragonBall's interrupt registers as Palm OS leaves them, and which are read back as written: the mask is; the display's polarity too |
| `dmnil` | DmQueryRecord of no database: nil, the last error 514, whatever the index |
| `floatpointer` | The floating-point routines that answer a double through a pointer leave that pointer in A0, where CodeWarrior's code reads it |
| `errjumpout` | ErrThrow out of code the system called: a sort's comparator, a sort in one, a form's handler, and a sort in that; caught, and the same calls work after |
| `dmsearchopen` | DmSearchResource by type and ID, and by handle, with two databases of resources open: the last opened first, then the other, then the program's |
| `portregs` | The DragonBall's port registers as a program finds them, every byte, no button held; none changes in a tick |
| `scratchregs` | D1 and D2, set to known numbers, after 45 of the commonest calls: four times the call's number in D1's low word, or what the routine left there |
| `portbuttons` | Port D's data as the hard buttons and the pen are pressed: no button shows on the reference, and the pen is the lowest bit |
| `portwrites` | Port D's directions, pullups, polarity, interrupts and their edges are read back as written |
| `trapcost29` | What `FlpEmDispatch`'s arithmetic costs, 3,000 of each, by its operands: a nought least, a double's quotient of fractions with every bit used most, some 3,800 clocks |
| `activenone` | FrmSetActiveForm of none: no form active, the windows left as they were |
| `romopened` | A database of the ROM's opened to read and to write, and the program's own, its resources listed |
| `labelnot` | FrmCopyLabel over a button's label |
| `fieldresource` | A field given a string resource as its text |
| `ownresources` | The program's own resources renamed, its database open to read only and to write |
| `formgone` | A form deleted by its own handler during a tap it does not handle |
| `nilform` | The ID of no form, and how many objects it has |
| `seriallib` | The Serial Library's calls, with nothing on the port |
| `processstroke` | GrfProcessStroke of strokes and taps on the display |
| `popupqueue` | A form asked for, an event and a key queued before `LstPopupList`, `FrmAlert` and `FrmDoDialog`: each one's own loop takes them, and none is left for the program after |
| `batteryplace` | `SysBatteryInfo`'s volts after taps in six places: 255 less the column the pen left, as the emulator's battery is read, smoothed by the system where it moves little |
| `batterytaps` | The same with a tap every second and a half: read as the pen is lifted, once 500 ticks have passed since the last read |
| `batterylevel` | `HwrBatteryLevel` soon after a tap, before and after the system's own read, and what `SysBatteryInfo` says after |
| `waitpen` | How far into the tick a program goes on after `EvtGetEvent` waits with the pen held down |
| `trapcost30` | What text erased, inverted and drawn white on black costs beside the same drawn: some 440 clocks less a character with ink, the glyph's rows copied in their mode; and `WinFillRectangle`, 21.5 clocks a row for each word it is in, and its round corners a quarter more than those drawn |
| `handlerregs` | What a form's handler finds in the registers: A2 the form, A3 the event, A0 the handler, and by `FrmDispatchEvent` D0 the form too |
| `queryresource` | `DmQueryRecord` of a database of resources: the first resource's type taken for its record's place, a handle to nothing and no error; past the last, nil and `dmErrIndexOutOfRange` |
| `systemsound` | `SndPlaySystemSound` of each sound: the alarm holds the program 180 ticks, the others none |
| `trapcost31` | What `FrmHandleEvent` of a pen on none of a form's objects costs, by the objects' kinds and the title |
| `dialogkeys` | Keys the host types while an alert, the Tips, the Graffiti help, a popup list, Set Date and the keyboard wait: dropped, typed, or left to the program |
| `memocatkeys` | Keys the host types, the scroll button and writing while the category editor waits |
| `trapcost32` | What `WinDrawBitmap` costs by where the bitmap is in memory, and outside the clip, and `FntGetFont` |
| `trapcost33` | What `WinDrawBitmap` of small bitmaps costs, compressed and not, whole and partly off the display |
| `trapcost34` | What `FldSetText` and `FldDrawField` cost by a field's lines and its text's |
| `trapcost37` | What `FrmCopyLabel`, `FldScrollField`, `FldGrabFocus`, `FldReleaseFocus` and `TblRedrawTable` cost |
| `trapcost35` | What `WinScrollRectangle` costs each way, shifted and not, with nothing left to move, and clipped |
| `prefsetall` | `PrefSetPreferences` changing the country, the formats, Auto-off and the sound levels, and what `PrefGetPreference` then answers |
| `shortcutfields` | The next and previous field strokes in a shortcut: their keys, 0x103 with the command modifier and 0x10C with none, and the shortcut goes on |
| `datetitle` | The Date Book's title tapped shows the time, and the date again a second and a half after, for which it asks `EvtGetEvent` to wake it |
| `fielddragscroll` | A field of four lines given ninety, the pen dragged from within it to below it, twice, above it, below and back, and below by its last lines: the scroll position, the selection and the insertion point after each |
| `backspaceshift` | With no key waiting, a backspace shifts as a space or a linefeed does: the memo emptied, or back to where a sentence begins. A backspace written under the shift only takes the shift away |
| `keyboardwrite` | Graffiti written while the keyboard is open does nothing; Applications closes it and asks the program to stop |
| `memocatwrite` | A category's name written with Graffiti in Edit Categories' name dialog, its first letter a capital |
| `keyboardhelp` | The keyboard's title's "i": its Tips, and Done there back to the keyboard as it was |
| `keyboardswitch` | The keyboard's own push button does nothing; another, with the shift or cap on, puts it off, the layouts drawn plain |
| `tipstaps` | The Tips' text tapped and dragged over, a selection made as in a field; its title and the space by Done doing nothing |
| `keyboardscroll` | The keyboard's arrows on a long memo, a line each; after Done, a `fldChangedEvent` for the memo's field, Memo Pad's scroll bar set by it |
| `keyboardedges` | The keyboard tapped above and below its window and on its hidden arrows: nothing |
| `menuback` | A backspace written with Memo Pad's menu open closes it and erases; "abc" with the menu open leaves it open |
| `graffitihalves` | The punctuation shift in the numbers' half: a tap there turns it on, and a stroke there under it is punctuation; N in the letters' half an n, the shift gone; a letters'-half tap and a numbers'-half line down, a 1 |
| `addrpunct` | The punctuation shift dropped as the Address Book's edit view gives its field the focus: a tap after turns it on again, no period |
| `addrlabeltap` | The Address Book's edit view: a label tapped, selected; a field tapped, the label let go of as the pen goes down; another label, the field let go of |
| `tablefonts` | A table's items in the bold, large and large bold fonts: labels drawn in the standard font whatever theirs, a selection its item's font's height |
| `tablepartial` | Rows past a table's foot drawn and tapped, one under another; `TblGetItemBounds` of a row across the foot cut at it, of one under it whole |
| `addrtitle` | The Address Book's edit view: the label of an empty field tapped, the view drawn again around it, then another field, Last name selected |
| `tabletall` | A table's selection in rows of 11, 17, 24 and 8: the standard font's height from the row's top, whatever the row's |
| `keyboardshiftcap` | The keyboard's shift twice, off; shift under cap, both on, a letter plain and other keys shifted, cap kept after a key; cap under the shift, cap alone; under both, the shift leaves cap alone and cap leaves neither |
| `keyboardsides` | The keyboard tapped a pixel left of its window: the row's first key, q, tab, cap or shift; two pixels left, right of the window, or by its corners, nothing |
| `memodetailswrite` | Graffiti written in Memo Pad's Details, a dialog with no field: i and 1 dropped, "abc" and "123" opening no keyboard, the memo still "N" after Cancel |
| `popupwrite` | Graffiti written while Memo Pad's category list waits for the pen: the list left open, the i dropped; "abc" closes it, nothing chosen, and opens no keyboard; "123" after, the keyboard; "123" over the list opened again, closing it as "abc" does; the memo still "N" |
| `graffitistrokes` | Strokes others do not draw: across, back halfway and down, a t, and after the punctuation shift a ?; down and left then across, an e |
| `categorysetname` | CategorySetName in a standard app info: a name copied in and its renamed bit set, a category with no name before given a new unique id; an empty name its first byte 0; NULL its first byte 0 and the bit cleared |
| `graffiticommand` | The command stroke, a line up and right: the command key, "Command:" over the form's foot, erased about it first; N after it Memo Pad's New Memo, its name shown 0.9 seconds; an i after it, nothing; a tap after it, the status gone and the tap the form's; left alone, gone after 1.5 seconds |
| `mailreplyoutside` | A tap outside a modal form: Mail's Reply Options left open by taps on its title bar and above it, no window events, then closed by Cancel |
| `findcommand` | The command stroke in Find, a dialog with a field: "Command:" shown, the upper shift's arrow gone, and N after it dropped, the dialog having no menu; left alone, it goes; an i after typed; OK with nothing typed closes Find, nothing searched |
| `findcommand2` | After the command stroke in Find: a tap in the field takes "Command:" away and is a tap as any; a backspace after it is dropped; Cancel after it closes Find |
| `findpage` | The hard buttons' up and down in Find's dialog: dropped, nothing drawn |
| `findbutton` | Date Book's hard button in Find's dialog: the dialog ended, nothing searched, and Memo Pad stopped |
| `addrcommandmenu` | The silkscreen's Menu after the command stroke, in the Address Book's view: the menu opened, "Command:" still under it; a tap outside the menu before it times out closes both and is taken, the view left as it was; a tap after opens the record's edit view |
| `findheading` | Find's results tapped on a program's heading and on an empty line below the headings: nothing, the results left as they were; Cancel closes them |
| `findsilk` | Find opened by the silkscreen's button in a program's own event loop: the program saves its data and is searched, with its globals; its match tapped, it is launched with `sysAppLaunchCmdGoTo` as a subcall, flags 16, given the same block as when Find is called with one; then a `winExitEvent` |
| `datepurgepopup` | A popup trigger in a dialog FrmDoDialog runs, the Date Book's Purge: its list popped up, 1 Week to 1 Month; 3 Weeks chosen labels it so, the dialog left open; after Cancel, Purge opens again on 1 week |
| `addrcommandmenu2` | The pen down in a menu opened after the command stroke: on the bar's other title, that pull-down open and "Command:" gone; on an item, Font, its dialog, "Command:" gone too |
| `graffitiswap1` | Graffiti strokes in the other half, part 1 of 4: the numbers' strokes in the letters' half, letters mostly; the letters' and marks' in the numbers' half, numbers, nothing, a space or a backspace, and a line down and up the next field's key, 0x103 with the command key's modifier; 0x9e, the shortcut stroke's, for a line across and back up left and down |
| `graffitiswap2` | Graffiti strokes in the other half, part 2 of 4: the numbers' strokes in the letters' half, letters mostly; the letters' and marks' in the numbers' half, numbers, nothing, a space or a backspace, and a line down and up the next field's key, 0x103 with the command key's modifier; 0x9e, the shortcut stroke's, for a line across and back up left and down |
| `graffitiswap3` | Graffiti strokes in the other half, part 3 of 4: the numbers' strokes in the letters' half, letters mostly; the letters' and marks' in the numbers' half, numbers, nothing, a space or a backspace, and a line down and up the next field's key, 0x103 with the command key's modifier; 0x9e, the shortcut stroke's, for a line across and back up left and down |
| `graffitiswap4` | Graffiti strokes in the other half, part 4 of 4: the numbers' strokes in the letters' half, letters mostly; the letters' and marks' in the numbers' half, numbers, nothing, a space or a backspace, and a line down and up the next field's key, 0x103 with the command key's modifier; 0x9e, the shortcut stroke's, for a line across and back up left and down |
| `graffitipunct1` | Strokes after the punctuation shift in the letters' half, part 1 of 6: B a sharp s, O an at sign, K a plus, some nothing |
| `graffitipunct2` | Strokes after the punctuation shift in the letters' half, part 2 of 6: B a sharp s, O an at sign, K a plus, some nothing |
| `graffitipunct3` | Strokes after the punctuation shift in the letters' half, part 3 of 6: B a sharp s, O an at sign, K a plus, some nothing |
| `graffitipunct4` | Strokes after the punctuation shift in the letters' half, part 4 of 6: B a sharp s, O an at sign, K a plus, some nothing |
| `graffitipunct5` | Strokes after the punctuation shift in the letters' half, part 5 of 6: B a sharp s, O an at sign, K a plus, some nothing |
| `graffitipunct6` | Strokes after the punctuation shift in the letters' half, part 6 of 6: B a sharp s, O an at sign, K a plus, some nothing |
| `graffitipunctnum1` | Strokes after the punctuation shift in the numbers' half, part 1 of 6: as in the letters' half, and the numbers' strokes marks or nothing |
| `graffitipunctnum2` | Strokes after the punctuation shift in the numbers' half, part 2 of 6: as in the letters' half, and the numbers' strokes marks or nothing |
| `graffitipunctnum3` | Strokes after the punctuation shift in the numbers' half, part 3 of 6: as in the letters' half, and the numbers' strokes marks or nothing |
| `graffitipunctnum4` | Strokes after the punctuation shift in the numbers' half, part 4 of 6: as in the letters' half, and the numbers' strokes marks or nothing |
| `graffitipunctnum5` | Strokes after the punctuation shift in the numbers' half, part 5 of 6: as in the letters' half, and the numbers' strokes marks or nothing |
| `graffitipunctnum6` | Strokes after the punctuation shift in the numbers' half, part 6 of 6: as in the letters' half, and the numbers' strokes marks or nothing |
| `graffitiafterx1` | Strokes after a line down and right in the letters' half, the extended shift, part 1 of 6: a pound sign, a yen sign, a copyright sign, a sharp s and others, an x for a line down and left, down, or up and right, many nothing |
| `graffitiafterx2` | Strokes after a line down and right in the letters' half, the extended shift, part 2 of 6: a pound sign, a yen sign, a copyright sign, a sharp s and others, an x for a line down and left, down, or up and right, many nothing |
| `graffitiafterx3` | Strokes after a line down and right in the letters' half, the extended shift, part 3 of 6: a pound sign, a yen sign, a copyright sign, a sharp s and others, an x for a line down and left, down, or up and right, many nothing |
| `graffitiafterx4` | Strokes after a line down and right in the letters' half, the extended shift, part 4 of 6: a pound sign, a yen sign, a copyright sign, a sharp s and others, an x for a line down and left, down, or up and right, many nothing |
| `graffitiafterx5` | Strokes after a line down and right in the letters' half, the extended shift, part 5 of 6: a pound sign, a yen sign, a copyright sign, a sharp s and others, an x for a line down and left, down, or up and right, many nothing |
| `graffitiafterx6` | Strokes after a line down and right in the letters' half, the extended shift, part 6 of 6: a pound sign, a yen sign, a copyright sign, a sharp s and others, an x for a line down and left, down, or up and right, many nothing |
| `graffitiplain1` | The marks' and numbers' strokes in the letters' half with no shift before, part 1 of 4: letters mostly, a space, a right arrow, 0xe7, and 0x9e, the shortcut stroke's, after which a letter beginning no shortcut's name is followed by a backspace for each letter and the stroke |
| `graffitiplain2` | The marks' and numbers' strokes in the letters' half with no shift before, part 2 of 4: letters mostly, a space, a right arrow, 0xe7, and 0x9e, the shortcut stroke's, after which a letter beginning no shortcut's name is followed by a backspace for each letter and the stroke |
| `graffitiplain3` | The marks' and numbers' strokes in the letters' half with no shift before, part 3 of 4: letters mostly, a space, a right arrow, 0xe7, and 0x9e, the shortcut stroke's, after which a letter beginning no shortcut's name is followed by a backspace for each letter and the stroke |
| `graffitiplain4` | The marks' and numbers' strokes in the letters' half with no shift before, part 4 of 4: letters mostly, a space, a right arrow, 0xe7, and 0x9e, the shortcut stroke's, after which a letter beginning no shortcut's name is followed by a backspace for each letter and the stroke |
| `graffitishortcut` | After the shortcut stroke, a name written whole, lu, br, me and ds: its letters, a backspace for each and the stroke, then Lunch, Breakfast, Meeting and the date, 1/1/98; the shift then an m, an M, beginning no name |
| `graffitishortcut2` | After the shortcut stroke, the punctuation shift then a t, a ?; the extended shift then its x; a space; each beginning no name, two backspaces after; two taps then an m, a period kept, beginning .t's name, then three |
| `graffitishortcut3` | After the shortcut stroke, ts and dts: the backspaces, then the time in the preferences' format, and the date, a space and the time |
| `graffitishortcut4` | After the shortcut stroke, "abc" tapped: its key as ever, the shortcut going on; then lu, three backspaces and Lunch |
| `graffitishortcut5` | After the shortcut stroke and l, "123" tapped: its key as ever, the shortcut going on; then u, three backspaces and Lunch |
| `keyboardpage` | The hard buttons' up and down under the System's keyboard, its field at a memo's fifteenth line of eighteen: up twice and down, six lines each, where its arrows move one |
| `keyboardpage2` | The page keys under the System's keyboard at its field's ends: down at the end, nothing; up from the third line, two lines, to the top; up at the top, nothing |
| `keyboardbutton` | Date Book's hard button under the System's keyboard: the keyboard closed and Memo Pad stopped |
| `graffitishifts` | Graffiti's shifts and what follows: a stroke making nothing lets the shift go, caps lock kept; after the extended shift, the numbers' half as ever; under caps lock, a tap the punctuation shift; after the shortcut stroke, the command stroke a backspace then 0x106, with no modifier, and the shortcut stroke a shortcut begun again |
| `keyboardarrows` | The keyboard's down arrow tapped where it is gray, nothing; the up arrow held a second and a half, a line each repeat, as a repeating button's |
| `keyboardhelpedge` | The keyboard's title tapped beside its "i": right of it and left of it, nothing; at its columns 11 rows down, nothing, and 10 down, the Tips, a row deeper than a form's |
| `exgput` | ExgPut with no infrared hardware: its alert, the socket's library 2, 0x1502; ExgDisconnect after, which asks whether to turn beam receiving on, No, 0x1502. The debug ROM stops an ExgSend after a failed ExgPut |
| `tablelabeltap` | A table's label, number or popup item tapped in its row but below its highlight, the item's font's height from the row's top: nothing selected or popped up, nothing queued, and a selection before kept |
| `memobeam` | Memo Pad's Beam Memo with no infrared hardware: ExgPut's alert, OK, and the memo, with no question of receiving |
| `dialogkeyboard` | "abc" and "123" in a dialog open the keyboard over it, one line for a single-line field, shifted with Graffiti's shift, which it keeps |
| `keyboardtype` | Typing on the keyboard: a key inverted while the pen is down and its character given to the field on lifting; shift for one letter and cap until tapped again, each key inverted and every label drawn again; backspace and space |
| `dateweeknav` | The Date Book's weeks' arrows, a day's letter and a day of the month, each to its view |
| `secondturn` | The release ROM's clock turns at ticks 973, 1073 and 1173, the debug ROM's at 1072, 1172 and 1272, not on the hundreds |
| `randomcreate` | Each DmCreateDatabase draws one of SysRandom's numbers, as a call of 0 would; DmDeleteDatabase none. Thirty made and deleted in turn take 62 ticks, thirty made in a run 41 |
| `graylines` | A gray row's black on even columns, whatever its row and its ends; a gray column's where x and y add to an even number, whatever its ends (Daleks' column at x 159 is black on odd rows) |
| `sysrandom` | The seed times 0x015A4E35 plus 1, kept; the number its bits 16 to 30: seed 1 gives 346 130 10982. Seeds of -1 and 0x7FFFFFFF give the same numbers. The seed the reset leaves differs between the ROMs |
| `keyrates` | 50, 12 and 200 ticks, not queued ahead, after the reset; set, read back as set; 0 answered |
| `prefv10` | The getter answers false and writes nothing, whatever is set. The setter writes resource `creator` 0 of Saved Preferences, the version first, as `PrefSetAppPreferences` saved does, and again in place |
| `gotoregs` | 0 in D0, whatever was there |
| `sortdeleted2` | A deleted record ends a run of equal ones and is the place ("abbD" find b: 3, "abbDb": 3). Greater than the record below a deleted middle: just past it, though records after are not deleted ("aCe" find f: 1). A deleted middle with nothing but deleted records down to a low moved up: the low, nothing asked ("abbDe" find c: b e asked, 3). The same on both ROMs |
| `sortgone` | A record marked deleted, archived or not, is never given to the comparator: to both sorts it is greater than every live record and equal to another so marked, so it ends after the rest, those of 20 records by quicksort in no order of their own (I O D T). The same on both ROMs |
| `quicksort2` | Up to twelve records, the insertion sort of `quicksort`. Past twelve, a quicksort: the median of three, `n / 2` past the first and `(n / 16) \| 1` apart, by three comparisons, exchanged with the first; searches up while less than the pivot and down while the pivot is less, exchanging until they cross; the pivot exchanged with the last found below where more than a quarter were exchanged or it came from there, else moved to just before it; the smaller part first. Every exchange and move counts a change. The same on both ROMs |
| `sortmod` | Both sorts put the modification number up by one for each record moved: 0 for 1 2 3, 1 for 2 1 3, 2 for 3 2 1, 0 for no records |
| `expensesort` | Screens by hash. Show Options' Sort by and Distance popups; OK with Type sorts Lunch before Taxi, ExpenseDB's modification number up by one for the record moved |
| `dateoptions` | Screens by hash. Nothing new: with no appointment, Phone Lookup is an alert |
| `datelookup` | Screens by hash. `PhoneNumberLookup` takes the word at the insertion point and launches the Address Book with `sysAppLaunchCmdLookup` and no globals, its title, paste button and format the System's strings 10009 to 10011. The Address Book finds AddressDB by `DmGetNextDatabaseByTypeCreator`, which the reset made; sets its title's bounds to its window's with `FrmSetObjectBounds`, a title then drawn as a bar 13 high that wide, corners as a frame's of diameter 3, its text centred a row down; and, finding no "Lunch", takes the word out with `FldDelete`, each of which queues a `fldChangedEvent`, until the field is empty. Cancel puts the Date Book back as it was |
| `datepaste` | Screens by hash; the record by size and hash, as the ROM's address is in it. One address matching, the Address Book shows no form and answers its text; `PhoneNumberLookup` puts it on the clipboard, selects the word and pastes it over. The table's field, of dynamic size, now takes two lines: `FldInsert` queues a `fldChangedEvent` after a `fldHeightChangedEvent` of its new height and insertion point. The Date Book hands that to `TblHandleEvent`, which moves the rows below down by what the field grew (`WinScrollRectangle`), erases what they leave, sets the row's and field's height (`FldSetBounds`), and draws the field from its first line |
| `datechoose` | Screens by hash; the record by size and hash. With no word at the insertion point the Address Book lists both addresses; the first tapped and Add, its text is pasted where the insertion point was, and the appointment grows as in `datepaste`. The Look Up's insertion point is off 0.6 and 0.8 seconds after the tap, on at 1 to 1.4: the picture is taken at 0.7 |
| `datearchive` | Screens by hash. The alert from the Record menu, which the menu opens on; OK archives the record, deleted and dirty after |
| `datedelete` | Screens by hash. A checkbox in an alert's form, tapped in `FrmDoDialog`, turns over and is drawn again; the dialog goes on |
| `datenote` | Screens by hash. The Date Book draws the note view's title itself, then `FrmDrawForm`, which erases nothing first: only a form that saves what is behind it, as a dialog does, has its frame's rectangle erased |
| `datewrite` | Screens by hash. A note kept in the appointment's record; its row a narrow text item, its width less the item's number at the right, where the column's routine to draw, given the item's whole rectangle, draws the note icon after the text |
| `insertsort` | Six records, keys 3 1 2 1 3 0, sorted stably. Each is compared with the one before; where that is greater, its place is searched by halves among those before (low 0, high one before it; while low is below high, the middle: below it, high is one below the middle, else low one above), then compared with the record at low, and put before it or after. The comparator is given the record being placed first, `other`, both records' attributes and IDs, and the app info, nil here. The attributes and IDs are unchanged: records move, nothing is made dirty |
| `memograffiti` | Three strokes, N, I and L, write "Nil" into Memo Pad: the first, a key in its list, begins a new memo, and Memo Pad makes it a capital itself. Pictures every 50 milliseconds after the last stroke (not committed) measured the insertion point's blink: the key's character is drawn about 60 milliseconds after the stroke ends, the insertion point on with it for half a second, then off for half, then on. After the first key, which opens the edit form, its phase is otherwise, and not measured |
| `silkscreen` | Four buttons, each 27 by 28: Menu (0, 192), Applications (0, 164), Calculator (133, 164) and Find (133, 192); their keys 0105, 0108, 010B and 010A, the command modifier |
| `scrollbar` | A bar is drawn only with its maximum past its minimum, the value kept to the range. Arrows of rows 1, 3, 5 and 7 below its top row and above its bottom; between them, a row apart, a gray track twelve rows fewer than the bar and three wide, a dot on where x and y together are odd; on it the car, a row erased about it, the track as tall to the page and range as it is to the page, never fewer than ten rows, as far down the rest as the value is through the range, each rounded down. The arrows are drawn, not glyphs |
| `scrollpen` | `penDownEvent` on a bar showing gives `sclEnterEvent`, handled, its data the bar's id and pointer. An arrow moves the value one, the track above or below the car a page (10), the car nothing: the value set and the bar drawn again, and `sclRepeatEvent` queued, of the value before and after, one at once and one every ten ticks while the pen is down and the value moves: two in 200 ms, ten in 1,020. When the pen is lifted or the value cannot move, `sclExitEvent`, the value twice, not handled. Beside the bar, nothing |
| `tapsrepeat` | A repeating button: `ctlRepeatEvent` at once, its time 22 ticks on from the pen-down event's dispatch, to a tick (it is stamped as the pen going down is handled), then one each nine ticks after the last's time while the pen is down: nine in 1,020 ms, twenty-five in 2,460, one in 300; the last not handled. The pen is found down ten ticks after it is put down and up five after it is lifted |
| `pendrag` | A drag over the display gives `penDownEvent` where it begins, `penMoveEvent`s every second tick, each further along it and on its line, and `penUpEvent` where it ends, its start where it began; nothing else. The host holds a drag at its first point 100 ms and at its last 300, so that both are found |
| `scrolldrag` | The car taken: its value is where the pen puts its top, less how far down the car the pen took it, through the track as the value through the range, rounded down: down to y 101 is 16, up to 62 is 5. Off the bar, to its left or more than ten rows past its end, the value it was taken at; ten rows past, the end, 20. A repeat each change, then `sclExitEvent` of the value; a car taken and not moved, none |
| `fieldselect` | `fldEnterEvent`, handled; the field takes the pen, no `penMoveEvent` reaching the program. Selected: from the nearer edge of the character where the pen went down to that where it is lifted, 1 to 12 along the first line; the insertion point at the end that moved, 2 dragging back from 37; a row past the text's last line, or below the field, the text's end, 49. A tap takes the selection away. The focus the field's |
| `tabledrag` | The pen lifted off the item it went down on: `tblExitEvent`, its data the item's, as the select's would be, its pen and point what the queue held; nothing selected after, a selection before taken away too, the row and column kept; a checkbox not turned. Off and back before it is lifted: `tblSelectEvent` |
| `datedrag` | Palm OS 3.0's Date Book moves no appointment dragged: its time dragged off is the table's exit, no Set Time, the row no longer edited; a description dragged edits the row where the pen went down |
| `formhelp` | A title's "i" opens the Tips, the System's form 10400, over all, the string in bold, Done at its bottom left; its arrows only where the text runs past what it shows, each a page its way when tapped, a gray one nothing, and a tap where a hidden one would be nothing too, held no further than a tap where that takes it to the end; Done gives back the alert or dialog as it was, waiting. The window events waiting when it opens are its loop's; after, those of the alert's or dialog's closing only, saying the pen down while its lifting is still to come |
| `tabletime` | A time item draws nothing, in either format, none or not; tapped, `tblEnterEvent` and no select or exit, the selection before taken away, nothing selected, its row and column kept |
| `tododrag` | A table's field dragged over selects as a field does, "ob Smi", then "all B"; another row tapped, the field let go of, its selection no longer drawn |
| `addrdrag` | The Address Book's last name dragged over selects "hso", drawn in its bold; the first name tapped lets it go |
| `memodrag` | Memo Pad's memo dragged from its first line into the empty one below selects to its end; a tap takes the selection away; dragged back before its start, from there to where it went down |
| `alerts` | An alert is a dialog as wide as the screen but for its frame, on the screen's bottom: a title bar as a modal form's, the icon of its type at 8, 19, the message in the bold font at 32, 19, wrapped between 121 and 123 wide, and never less than two lines high; the buttons 13 high, each its label's width and 9 but never less than 36, 6 apart (`alertwide`), five rows from the bottom. `FrmCustomAlert` puts its three strings for `^1`, `^2` and `^3`. The pen is waited for until it goes down on a button, a tap elsewhere taken whole and nothing more; the answer is the button's place from the left, and the window events after say the pen's point in the alert's window, as a list popped up does. The icons are bitmaps 10004 to 10007 of the ROM, read from a person's own (below, "Text") |
| `alertwide` | Screens by hash. A button is its label's width and 9, never less than 36: Current 41, Remember 54, Forget it 44, "Wide as can be" 68, A to Dddd 36 each; each 6 past the last |
| `popups` | A dialog that waits for the pen inside a call can be neither pictured nor tapped by the probe, so the probe asks the host beforehand: `pen`, `tap X Y after D`, `MS` taps D milliseconds later, and `picture`, NAME, `D` has the host write, D milliseconds later, the `drawn` record `picture.h` would (`host/record.lua`); the replay writes it as the dialog waits. A popup trigger's `ctlSelectEvent` pops its list up and is said not handled; an item chosen labels the trigger and queues `popSelectEvent` with the selection before. The list is drawn in a window of its own with a popup frame, a pixel about it erased; the pen chooses as it goes down, and the `penDownEvent` is the list's; away, nothing is chosen. The window events after say the pen's point in the list's window. `LstPopupList` answers the item, or -1 |
| `taps` | A probe asks for the pen with a record (`pen`, `tap X Y`, `MS`), which the host acts on (`host/record.lua`); the record is compared like any other. y is found a little short by the digitizer: 140 is 138. `penDownEvent` sets the pen down and leaves the tap count as it was. A tap on a control gives `ctlEnterEvent` (the pen's event, its data the control) and, once the pen is lifted, `ctlSelectEvent`, saying whether it is on, then `penUpEvent` with where the pen went down and came up; on a list, `lstEnterEvent` and `lstSelectEvent` with the item, its row inverted; on the title, `frmTitleEnterEvent` and `frmTitleSelectEvent`, of the form's id and nought else. A checkbox turns over, a push button stays on. A repeating button's `ctlEnterEvent` gives a `ctlRepeatEvent` at once, and each repeat another while the pen is down, nine in 1,060 ms (`tapsrepeat`). A group with nothing on answers 255. What an event's type does not define is the system's stack, which differs between the ROMs, so the probe records each type's own fields |
| `events` | The queue holds ten events; an eleventh is a fatal error, "Event.c, Line:163, Event queue full". Events come back whole and in order, before any key. A key is a `keyDownEvent` whose data is the character, key code and modifiers; key and nil events say where the pen is (80, 59 at launch), not down, and leave the tap count and data as they were. `EvtAddUniqueEventToQueue` replaces an event of the same type where it is, in place, or else removes it and adds at the end. `EvtSysEventAvail` counts keys, not the queue's events. A nil event waits out its timeout to the tick. `EvtEnqueuePenPoint` takes the digitizer's points, which the emulator's calibration maps, so it is not probed |
| `gray` | `ScrDisplayMode` (`WinScreenMode` from 3.5) sets one bit or two, nothing deeper (error 0x0502); asking the depths there are, or whether there is color, answers 0x0502 too. Setting a mode leaves the display white, its window and bits where they were. At two bits black is 3: gray lines, frames and patterns are still black and white dots, a one-bit bitmap's black is 3, a two-bit bitmap's pixels are drawn as they are, and copies combine both bits. A window off the screen takes the display's depth |
| `glyphs` | The fonts are where their measured headers are, once each, in the ROM, laid out as the Macintosh's `NFNT`. `WinDrawChars` paints the text's rectangle, as wide as `FntCharsWidth` says, and draws the glyphs into it at the pen, ignoring the table's offsets and `kernMax`, moving as wide as each glyph is in the image; nothing past the rectangle is drawn, which cuts the symbol font's last glyph short. `WinEraseChars` and `WinInvertChars` touch the glyphs' pixels alone. Gray and solid underlines are the same: every other pixel of the last row, from the second |
| `trapsurv` | The table has 842 traps, `A000` to `A349`: 831 in ROM, none in RAM, 11 unimplemented. `SysGetTrapAddress` refuses nothing: past `A349` it answers with what follows the table in memory |
| `winactive` | WinSetActiveWindow: nothing changed until the next events, a window exit and enter, after which the window is active and drawn in; the active one again, an enter alone |
| `launch` | A program is launched with flags 142 (`0x8E`), no parameter block, no form, no active window, the draw window the display's, an empty event queue. A database made from an image keeps the image's dates |

### What the calls of real programs cost

A probe times a call by making it over and over; a program makes it once,
on its own forms and databases. So 72 programs of the corpus were run with
the reference's traps traced (`PALMLOOM_TRACE`) and with PalmLoom's
(`PALMLOOM_TRAPS`), the two lined up call by call until they part, and each
call's time there less its time here gathered by call. The first 33
programs gave the laws; 37 others then tried them, and those that did not
hold were fitted again over all. PalmLoom's trace gives each call's
arguments, and the objects, records or resources it goes through, which is
what most of the laws turn on. Clocks, of 16,580,608 a second:

| Call | Clocks |
| --- | --- |
| `DmGetResource`, `DmGet1Resource` | 404 for each of the program's own resources passed |
| `DmNewRecord` | 35,314, and 137 a record held |
| `FrmSetActiveForm` | 3,129, and 359 an object |
| `FrmGetObjectIndex` | 1,400, and 1,083 an object passed |
| `FrmInitForm` | 37,800, and 1,020 an object: half of 63 within 2,400, the worst 33,000 off |
| `MemHandleNew` | 6,200, and some 130 for each made before it |
| `FldDrawField` | Plain, 5,900 and 13,509 for each line it has room for past the first; underlined, 25,900 and 19,145; empty and plain, 34,100 and 10,945; then its lines and characters as `trapcost22` has them |
| `WinDrawGrayLine` | Across 6,570 and 1.4 a pixel; down 6,300 and 405; aslant 6,300 and 1,030 |
| `PrefSetAppPreferences` | 232,100 set again, 342,100 the first time; V10's, 230,400 and 319,400 |
| `FlpEmDispatch` | by its operands (`float_clocks`): a double's sum 1,000 to 2,000, product 1,000 to 3,300, quotient 1,000 to 3,850; `trapcost29` |
| `WinSetClip`, `WinResetClip` | 2,278 and 524, their sum `trapcost11`'s |
| `WinScrollRectangle` | 2,130, and `WinCopyRectangle`'s of what stays, within the draw window; `trapcost35` |
| `StrPrintF`, `StrVPrintF` | 950, and 136 a plain character; a number 2,520 and 790 a digit, a long 1,770 and 1,053; `trapcost36` |
| `MemHandleResize` | 5,540 where it stays, 12,340 moved |
| `DmDatabaseSize` | 6,750, and 6,087 a record or resource: 1 to 125 of them, within 1,200 |
| `FrmDeleteForm` | 7,200, and 360 an object, and 16,100 a field's text freed |
| `Crc16CalcBlock` | 120.5 a byte |
| `FldSetTextHandle` | A field of one line 19,330, and 24,900 where it had text; of more, as `FldSetText` and 2,600; given none, 2,810 and 12,900 |
| `DmDatabaseInfo` | 10,900; of a database of the ROM's 6,830 |
| `DmFindSortPosition` | 1,160, and 12,450 a record compared |
| `FntCharsInWidth` | 720, and 338 a character that fits |
| `FrmSetFocus` | In a form not drawn 1,220; to a field 55,000, to the one that has it 2,700, to no field 870 |
| `FrmSetTitle`, `FrmCopyTitle` | 430 an object; on a form drawn, 30,700 and the title's text besides |
| `FrmCopyLabel` | 2,900, 1,083 an object passed and 30 a character; on a form drawn, 2,620, 25 more a character and its text besides; `trapcost37` |
| `FldScrollField` | With nothing to scroll 3,400; by one line 65,000 and 5,740 a character of the line come into sight; by more, 3,600 a line moved, less 3,000, and as `FldDrawField`; `trapcost37` |
| `FldGrabFocus`, `FldReleaseFocus` | 2,000 to 5,000, and the insertion point and Graffiti's shift; 40,000, most of it `GrfFieldChange`'s; `trapcost37` |
| The insertion point | Drawn, `WinSaveBits`' and 8,500; taken away, `WinRestoreBits`' and 1,300 |
| `TblRedrawTable` | 6,700, and each invalid row's erasing and items; `trapcost37` |
| `RctPtInRectangle` | 336 to 524, by the side the point is past |
| `DateToDays` | 1,000, and 395 a month of the year passed |
| `FplLongToFloat` | 3,150; of nought, 600 |
| `WinFillLine` | 1,500, and `WinDrawLine`'s |
| `WinEraseRectangleFrame` | `WinDrawRectangleFrame`'s, and 1,000; a round one, 7,250 |
| `GrfSetState` | 38,700; with the upper shift 126,000 to 190,000, taken as 139,000: by what, not found |
| `WinCopyRectangle` at two bits a pixel | As at one, of twice the words: within 700 of 85,000 |
| `WinDrawBitmap` to two bits a pixel | 9,300 and that copy; compressed, a row 980 and 122.4 a byte besides, 165 more a word across: within 3,000 of 120,000 |
| `FplMul`, `FplDiv`, `FplAdd`, `FplSub`, `FplFloatToLong` | 2,850, 2,830, 1,080, 1,000, 950 |
| `DateAdjust` | 3,800 within a month; into another, up to 13,500, not told apart |
| `FldDelete` of all of a field's text | 41,500 |
| `FldInsert` in a field with no text's block | 30,000 more (24,000 to 37,000) |
| `FldRecalculateField` | 270 of one line; of more, 26,000 (22,900 to 29,300) |

Some 140 more cost nearly the same whatever they are given, from
`FrmSetEventHandler`'s 270 to `SysCopyStringResource`'s 33,000, and were charged nothing
until 140 programs' traces were lined up: `small_clocks.rs` has them, each the
mean of its calls with a sixth cut off at either end.

Those of one or a few programs (`FtrSet`, `SysLibLoad`, `DlkGetSyncInfo`,
`MenuInit` and others) are charged their median, whatever they turn on not
known.

`FrmDrawForm` draws its objects one by one, each kind from its own place
in the ROM, so the traces time each object apart: 650 of them, in the
forms of 60 programs. Past its text, which costs what `WinDrawChars`
does, an object of a kind costs nearly the same whatever it is:

| Object | Clocks past its text |
| --- | --- |
| The form itself | 3,880; saving what is behind it, 10,400 and the copy, and its erasing |
| Title | 30,700; a modal form's 16,000, and with help 40,000 more |
| Label | 370, and 2,000 a line |
| Button | No frame 10,900, a round one 71,300, a bold one 140,000 (three seen, 136,000 to 199,000) |
| Push button | 30,500; on, 46,300 |
| Checkbox, popup trigger | 24,000; 30,200 |
| Bitmap | As `DmGetResource`, a lock, an unlock and `WinDrawBitmap` |
| Field | As `FldDrawField`; empty and not drawn before, 18,650 underlined, 11,600 not |
| Table, list, with nothing in them | 49,200; 25,000 |
| Any not usable | 1,160, a label or bitmap nothing |

`CtlDrawControl` and `CtlShowControl` cost the same as in a form, and
`CtlSetLabel` of a control shown 17,600 more. Over 67 forms the median
error is 4,200 clocks, where it was more than 70,000, and the worst
115,000, where it was 3,000,000. What tables' cells and lists' items cost, selector
triggers, and buttons with a rectangle's frame are not measured.

A trace's times are from the saved state the reference starts at, and its
ticks keep one beat from there: the ticks nine programs seed `SysRandom`
with, and where their waits end, put the tick 226.91 ticks behind the
trace's time in all of them. So a program's first call can be held to the
device's own clock. Of 69 programs most came within a hundredth of a tick,
and the others late by the size of their `data` 0, Dali Clock's 18,684
bytes by 3.4 ticks: the system unpacks it as the program starts, 47 clocks
and 30 a byte for each run copied, 100 for one repeated, 760 for a pattern
and 114 a relocation. Where the data goes on past its runs, `code` 1 is
locked for the relocations there may be, 11,500 clocks more. Of 77
programs all are now within 0.02 of a tick, half within 0.002.

The probes, put on the device another way, keep the same beat: a probe of
1,598 bytes makes its first call 43,580 clocks into tick 968, and larger
ones later by their size (`launchticks`, `launchticks2`, `launchticks3`,
traced). From there two calls were short. `DmFindDatabase` looks through
the databases in turn: 12,836 clocks to the first name compared, 9,940
for each in memory, 13,074 from the last of those to the ROM's first and
5,569 for each of the ROM's, so Memo Pad, its sixteenth, is found in
231,000. And `SysAppLaunch` of a ROM program takes 178,000 to 251,000
before the program's own first call; PalmLoom takes the mean of eight,
208,000. With both, a blinking insertion point pictured in Memo Pad long
after the launch is where the device's is.

`DmGetNextDatabaseByTypeCreator` goes through the databases the same way,
9,310 clocks for each in memory and 4,950 for each of the ROM's, 276,000
to find none (`trapcost26`): List asks for its own twice as it starts.
`MemHeapCompact` with nothing to move takes 24,200 and 110 for each handle
of the dynamic heap, and 11,500 and 600 for each record made of the storage
heap; what it moves is not charged, and Galax's first of the storage heap,
430,600 clocks, is most of what PalmLoom is still early by there.
`FrmSetFocus` in a form not yet drawn takes 1,220 clocks, not the 35,900
of one drawn.

Rectangles' frames cost by their kind, a simple one 17,700 clocks and 96 a
row, a bold round one 119,500; a round corner adds by its radius alone,
11,100 at 3, 29,070 at 6 and 46,700 at 8 (`trapcost27`, and X Bombe's,
Pyramid's and 5x5's calls). `ScrDisplayMode` takes 21,550, and 1,677,200
more where it sets a depth the display is not at.

A loop of nil events is where a clock or two a call shows: Checkers makes
15,000 turns before its picture, and came out 17 ticks early for 190 clocks a
turn. `FldDrawField` of a plain field already shown erases it first, some
13,000 clocks; of a font 19 high, a character takes 3,840 more. The storage
heap's first table of handles has 148 places for a program's resources and
its records together, so PConvPro's nineteen resources leave 129; each table
of fifty made after takes 10,300 clocks and 65 a chunk.

A program's resources slow its own calls. One looked for along them takes 391
clocks each, so `PrefGetAppPreferences` that finds nothing takes 245,050 and
391 a resource, and `CategoryInitialize` 126,500, 391 for each before its
names and 6,470 a name; one made in the storage heap goes past them,
`DmNewHandle` 16,300 and 128 each, `DmCreateDatabase` 200 each. DietLog, of
211 resources, came out five ticks early for it.

An alert is a dialog: `FrmCustomAlert` makes a form of its resource and calls
`FrmDoDialog`, so what is written over it is dropped, the page keys do
nothing, and a hard button or the Calculator's ends it as its default button
does (`alertwrite`). The writing area begins four rows below the display, level
with the silkscreen's buttons: a tap or a stroke begun on rows 160 to 163 is
taken by `SysHandleEvent` and makes nothing (`writingedge`). Both were found by
random taps and strokes played to the device and to PalmLoom, a picture taken
every third.

So were these. A Graffiti shortcut begun ends where a field is tapped or loses
the focus, its stroke's character left and the next letter a letter
(`shortcutends`). The state indicator is drawn in whatever window is drawn in,
so the punctuation shift's dot, tapped on with a menu open, is never seen
(`todomenudot`). And a dialog follows the pen only on its controls: held
anywhere else, the insertion point goes on turning (`findoutside`).

And these. The Calculator's button is the Calculator's own while it runs, as a
hard button is its program's: nothing is stopped, in a dialog or out of one
(`calctwice`). Find's dialog has a menu, which the silkscreen's Menu opens
over it: its items are done to the field, Keyboard too, a letter written
closes it first, and Applications tapped under that keyboard ends both
(`findmenu`). The menu's bar saves and erases one row more than its frame,
seen over the Calculator's display (`calcmenurow`), and a pull-down's
separator has its dots on the display's even columns. Set Time drops the page
keys and letters written, Set Date turns a month for each of the button's two
keys, and a hard button's program asked for ends either (`pickerkeys`, on the
release ROM alone: the debug ROM stops at the probe having no form). Set
Time of an event with a time begins with its start's button on. The upper
shift's arrow, as the dot, is not erased where a letter uses the shift with a
menu open: it stays behind.

A time may be typed into Set Time: a character it makes a time with those
before moves the start, or the end where its button is on, a and p making it
morning or afternoon, and the hours' list shows it; backspace is No Time, the
next field's character the other button, the linefeed OK (`timetyped`, its
keys queued before the call: those the host types wait for a tap there). A
shortcut of Find's menu, written over it, is done as over a form, its name
shown (`findshortcut`).

The state indicator shows the extended shift's stroke, a second ending it; a
tap under it makes a bullet. A field left or tapped ends the shift and leaves
the mark, which goes as the state is next set, by a field taking the focus
(`extendedshift`, `extendedleft`). The punctuation shift tapped in one half
of the writing area and then the other begins again there, and makes no
period.

Set Time's hours' arrows take taps in nine pixels square of the list's
corners, the rest of their rows an hour's; a row or a button tapped begins
the typing again (`timetapped`), and its title's "i" opens its Tips, which
drop what is written (`timetips`). A field tapped that has the focus already
puts Graffiti's shift and caps lock off (`fieldtapshift`).

A line down and left and then across is an l where the first is steeper than
it is wide, and else an e (`graffitislope`); as much across as down, through
the same points, either, as if by how the pen is sampled. PalmLoom reads that
an e, as `graffitistrokes` has it.

Some fifty seconds into a run the emulated battery is low, and says so over
whatever is shown: a probe with pictures is best ended before then.

A field of one line, or a right-aligned one, takes no linefeed and no tab
typed, and a numeric one only digits and a first decimal point
(`fieldkeys`). The punctuation shift's dot goes as a field takes the focus,
and an alert, which has no state indicator, shows none (`indicatorleft`).

In a field that shifts by itself, a space or a linefeed typed after a period,
a ? or a !, any more of the same between, puts Graffiti's shift up, and caps
lock off for it (`sentenceshift`). A backspace written in the letters' half
under the shift only lets go of it; in the numbers' half, or under caps lock,
it takes a character (`shiftbackspace`).

Set Time's list of hours opens at eight, or with the start's hour in it,
whatever the start of day; and it takes a `keyDownEvent` left in the event
queue, as the Date Book leaves the digit it opens it for (`timequeued`).

A field that cannot be edited handles no key, the arrows among them, and one
that can none with the command key's modifier (`readonlykeys`): the
Calculator's display takes no backspace, and the box behind "Command:" is
erased with its corners kept (`calccommand`). A scroll button closes the menu
open, as it goes down, and leaves its key to the program or to Find; the
silkscreen's Find over Find's own dialog leaves the menu open (`menupage`).

A line down and as far back up in the letters' half is the next field's key
where it ends close by where it began, and a u where it ends a quarter of its
height to the right; up and back down, the field before's key and an a
(`graffitidownup`, `graffitiupdown`).

The pen on a table gives it the form's focus, a field that had it keeping its
insertion point, still turning; `FrmSetFocus` then lets go of the table alone,
and does nothing to a field that has the focus already (`tablefocus`). A key,
even a linefeed a field of one line does not take, has the insertion point
taken away and drawn again, lit (`linefeedblink`).

Strokes and keys take the system time: a stroke 2.5 ms for a dot, 8 for a
line, 20 for an N, from the pen lifted to its key; a character typed 7 to 8 ms,
and 22 to 35 the one that wraps its word to the next line. The insertion
point's turn due while the pen was down comes before the stroke is made out.

A field losing the focus clears Graffiti's shift only where a field set it: a
shift written, caps lock and the extended shift stay, till a field takes the
focus (`shiftleft`). A shortcut begun ends as a field loses the focus or is
tapped, not as one takes it. `FrmSetActiveForm` has the form before's field let
go of the focus, and the new form's, if it is drawn, take it (`shortcutfind`).
A c with a cedilla is a letter to the shift and caps lock (`cedilla`).

Find does nothing over a modal form a program runs itself, as Mail's Show
Options (`modalfind`), nor the keyboard where the focused field cannot be
edited, as the Calculator's (`calcabc`). The keyboard's Done, its text of
another number of lines, queues a `fldHeightChangedEvent` (`keyboardheight`).

`FntWordWrap` of text whose last word fits takes the spaces after it, and a
newline after those, past the width; a tab past it ends the line before it, and
the newline after goes on the next line (`wrapedges`). A table's text item with
a note has seven pixels less, and only the first eleven rows at its right are
the note's (`todonoteedge`). A tapped item's field has the insertion point as
the pen goes down (`tablepress`). A field that cannot be edited, as the
Calculator's, gets none from a tap (`calctap`).

A page scrolled takes the time its lines take to draw, before the insertion
point's next turn is set (`scrollpress`). Find shows "Searching..." and its
headings as it comes to each program, about three ticks for each, most of them
spent seeking the next; the program that called it, searched first, is sought
and passed over later in the order (`findsearching`).

A tap among the numbers after the extended shift's stroke is the punctuation
shift's, the extended shift gone; only among the letters is it a bullet
(`extendedhalves`). In a dialog the stroke to the field before does nothing
(`dialogfields`). A form's title takes taps fifteen rows down (`titlefoot`).

A table's field grown too tall for the room below its top has rows taken off the
table's top till it fits, and the rest scrolled up; one with room moves the
rows below down, those past the foot made unusable. Text taken out that leaves
lines empty queues a `fldHeightChangedEvent` too, and the rows below move up
(`tablegrown`).

A field with a scroll bar queues a `fldChangedEvent` when a key moves where the
text it shows begins or ends, but by the characters put in or taken out: a
linefeed in a memo does, a letter does not (`memolinefeed`).

The punctuation shift stays, and its dot, as a keyboard button opens no keyboard
and as a field is left, though the field had set the upper shift itself. With a
list popped up a stroke is still taken, and the shift goes, but its dot stays on
the form (`shiftstays`).

A form's title's "i" opens its Tips in `FrmHandleEvent` too, the form no dialog
of `FrmDoDialog`'s (`helpevent`). Applications tapped in the Tips closes them
and the dialog under them, and stops the program (`helpevent`, `tipsleft`).
`FrmDoDialog` takes as long to draw its form as `FrmDrawForm` does, which its
insertion point's first turn tells (`dialogblink`). A backspace in a shortcut's
name takes its last letter off, and with none left ends the shortcut
(`shortcutbackspace`). The next and previous field strokes in it make their keys
and leave it be (`shortcutfields`).

After the punctuation shift a P makes nothing, and the next tap in its half does
not begin the shift again: a line after it is an i, or a 1. A line with no tap
between makes nothing either (`graffitiswallow`), nor any other stroke there, and
a caret leaves the next tap taken still (`graffitiswallow2`). `GrfSetState` ends
it (`graffitiswallow3`).

A program can put a tick in low memory, at 0x1D2, by which `EvtGetEvent` returns
whatever its timeout; the Date Book does, to put the date back in its title
(`datetitle`).

A list popped up takes the silkscreen's buttons as its own: any closes it with
nothing chosen, and `Find` gives up, the list's window being modal (`popupsilk`,
`popupapps`). `FrmSetActiveForm` lets the menu of the form before go, and the
status it shows with it (`statusdialog`); a form closed erases the status before
itself (`statusclose`), but a dialog left by Applications goes before its open menu
does (`findmenuleft`).

A form active again behind an alert or a dialog has its state indicator drawn as
the shift now is, so the dot goes that a stroke in the dialog used up
(`shiftbehind`). The previous field's stroke lets the upper shift go
(`shiftfield`). A character written over a selection always queues a
`fldChangedEvent`, whatever the text's length (`memoretyped`).

A drag begun in a field counts only while it is level with it: above or below,
with no more text that way, the selection stays as it was, and the insertion
point's blink begins as the pen lifts (`fieldleft`). With more text that way, a
field of several lines scrolls a line at a time while the pen is there, some 1.2
lines a tick, the text selected to the first or last line shown; the insertion
point stays on its row, so it can end up within the selection
(`fielddragscroll`). A dialog's button is pressed
only where the pen both goes down and lifts on it (`dialogdrag`); `SelectDay`'s
day is the one lifted on, and off the days none is chosen (`daydragged`).

`TblRedrawTable` draws its text items with a field of its own on the stack, not
the table's, and when it draws the row edited it puts the table's field where
that row now is: the Date Book writes the row into the table as an event's row
moves (`datelinefeed`). `FindDrawHeader` on a full page draws nothing, and says
there is more and the page is full (`findpast`). Each row of the screen and of
the silkscreen was tapped to fit where the digitizer finds the pen (`penrows`,
`pensilk`).

A form's title follows the pen in a loop of its own: `frmTitleSelectEvent` comes
only if the pen was on the title still as it was lifted. A modal form's title
takes the pen across its whole width, from its second row, for as many rows as
a line of the font set then (`titledrag`). The insertion point stands still
while the pen is held on a dialog's title, and turns while it is held on a
blank place under it (`titlehold`).

`EvtSysEventAvail` says so of a key, and of the pen down, till an event has said
it is; then of its lifting to come, unless pen ups are ignored; and, that said
too, of what it wrote, till the next event is asked for (`sysavail`). Find asks
it after each program it searches: a tap anywhere stops it there, on Stop or
not, with Find More to go on from that program, its heading "(cont.)"
(`findstopped`). A match is chosen only where the pen both goes down and is lifted
on it (`finddrag`). Set Time's lists choose the row the pen is lifted on, and
nothing where that is off the list it went down on (`timedrag`). With
no time set, a minute does nothing but sound: an hour begins one
(`dateminute`).

An alert is a form made for it, 12000, done by `FrmDoDialog`: its message is a
field that cannot be edited, whose text the pen chooses all the same, a tap in
it choosing nothing again, and its buttons, from 12004, are let go of where the
pen is lifted off them (`alertdrag`).

`showfocus`: `FrmHideObject` of a field, its form drawn, erases it, and
takes the focus from it where the form's is on it, the form's staying;
`FrmShowObject` draws it and gives it the focus again. `FldGrabFocus` does
nothing to a field hidden or that cannot be edited: the insertion point
stays where it was. The Date Book's repeat dialog showed the difference,
its cursor blinking on the reference before a key was typed.

Keys the host types are queued as `EvtGetEvent` or `InsPtCheckBlink` is next
called, so while a program waits for ever they come as the insertion point
next turns, or where it is off, as a tap ends the wait. PalmLoom typed them
at once, and turned no insertion point in a dialog with nothing more asked
of it; most of the pictures recorded as gaps of the blink's phase were these
two. A field in a dialog tapped takes the pen as any form's does, and one
held outside the insertion point's box begins the blink again as it lifts.

`playsmf`: `SndPlaySmf` holds the program until the tune ends, ten
milliseconds a tick, each step of the tune cut to whole ticks as it is
added; at a loudness of nought it takes none. A part begins at the first
event from its start, none played where that is past its end, and ends at
the first event from its end.

### Text

What a font measures is recorded: its header, the width of each character,
where text wraps. What its glyphs look like is not: they are the ROM's, and a
recording is committed. PalmLoom reads them from a person's own ROM, held to
its hash, and a probe that draws text records what it drew by hash, not as
pictures: `glyphs` records each screen's CRC-32, its black pixels and their
box. Built with `PROBE_PICTURES` it records the rows too, for finding what
differs on one's own machine; such a build and its recording are never
committed. Without the ROM, the conformance test skips a case that draws
text.

The alerts' icons are the same: bitmaps of the ROM, found where its
resource directory says, by the standard font's entry and where its header
is found, and never committed.

## Surveys

Readings of the reference itself, committed as data, that `KEPT` is held to:

| Survey | What it records |
| --- | --- |
| `trapsurv` | Every selector's routine: in the ROM, in RAM, or unimplemented. **Recorded**, as a probe |
| `romdbs` | Every database in the ROM's image: name, type, creator, resources. Read from the file; no host |
| `lowmem` | The low-memory globals, as a launched application finds them. **Recorded**, as a probe |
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
- A probe's resources -- forms, menus, alerts -- are in `<name>.rcp`
  beside its `.c`, compiled by PilRC 3.2.91 (jichu4n's build, pinned by its
  SHA-256) and added to the `.prc`.
- What a probe draws with text in it pictures the ROM's glyphs, so it is
  recorded by hash (`probes/picture.h`), as `glyphs` records its own. A
  build with `PROBE_PICTURES` records the rows too, for finding what
  differs on one's own machine, and is never committed.

The SDK's headers are Palm's. They are fetched and pinned, never committed,
as AmiLoom treats the NDK; they say what the public interface is, and are
Documented in the knowledge base's sense.

`cargo run -q -p palmloom-pdb --example describe -- FILE` says what is in a
`.prc`, by PalmLoom's own reader: `rectops.prc` is `code` 0 and 1, `data` 0
and `pref` 0, as a Palm application is.
