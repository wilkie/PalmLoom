# Architecture

PalmLoom is a **high-level emulator**, as the other Looms are. It does not
emulate a Palm's hardware. It emulates enough of a 68000 to run a Palm
program's own machine code, and it takes control the moment that program
calls into the OS, where PalmLoom's own implementation, in Rust, runs
instead.

Palm did this themselves: Palm OS 5 ran 68000 applications on ARM hardware by
emulating the processor and answering the calls natively. A well-behaved
program cannot tell.

Everything here about Palm OS's insides is **Documented**, not Measured: it
is what the SDK and the books say. Where a number or a layout matters, this
says "to measure", and the code must not depend on it before a probe has
settled it.

```
   Guest program (real 68000 machine code, from its code resources)
        |
        |  TRAP #15, then a selector word, $A0xx
        v
   Trap dispatcher  ...................................  palmloom-os, traps.rs
        |
        |  the trap table in guest memory: the address of the routine
        v
   PalmLoom's stub for the trap, in the ROM's space  ..  emulated 68000
        |
        |  an F-line word: the core stops
        v
   The run loop  ......................................  native or wasm
        |
        |  arguments off the stack, C's convention
        v
   The trap's function: at once (Sync), or a future (Async)
        |
        |  may call back into guest code: a form's event handler, a
        |  list's draw routine, a gadget, a sort's comparison
        v
   Callback thunk -> JSR -> guest code -> its RTS lands on a stop word
```

The crates, each the counterpart of MacLoom's:

| Crate | What it holds | MacLoom's |
| --- | --- | --- |
| `macloom-m68k` | The 68000 core: MacLoom's own crate, depended on | the same crate |
| `palmloom-machine` | Memory; the heaps; low-memory globals; the DragonBall registers kept; the clock | `macloom-machine` |
| `palmloom-pdb` | `.prc` and `.pdb` read and written; ROM images read | `macloom-rsrc`, `macloom-hfs` |
| `palmloom-raster` | The pixels: windows, bitmaps, patterns, bitmap fonts | `macloom-quickdraw` |
| `palmloom-os` | Palm OS itself: the trap dispatcher, and every manager | `macloom-toolbox` |
| `palmloom-web` | The engine built for WebAssembly, and the mirror for screen readers | `macloom-web` |
| `palmloom-native` | The engine in a window of the host's | `macloom-native` |

`palmloom-pdb`, `palmloom-machine` and `palmloom-os` exist, each only begun.
The core is not here: it is MacLoom's, which passes all 317,500 of
SingleStepTests' vectors there, and a third copy would drift. This
workspace depends on it by path, MacLoom's repository beside this one.
Its `Bus` is `palmloom-machine`'s `Machine`; `TRAP #15` is taken as the
part takes it, through its vector to a word of the engine's own, where the
core stops (`Exit::ALine`) and `palmloom-os` answers.

## Taking control

A Palm OS system call is two words:

```asm
TRAP  #15          ; $4E4F
DC.W  $A0xx        ; the selector: which routine
```

The ROM's handler reads the selector, looks the routine up in a trap table in
RAM, and jumps to it; the routine returns past the selector. PalmLoom's core
does not raise the exception; it stops, and the dispatcher is PalmLoom's.

It still keeps a **real trap table in the guest's memory**, where Palm OS
keeps it (to measure), because programs use it: `SysGetTrapAddress` and
`SysSetTrapAddress` are how system extensions -- "hacks" -- patch the OS, and
how a program asks whether a trap is there. So every kept trap's entry is the
address of a stub of PalmLoom's own, in the ROM's address range:

```asm
DC.W  $Fxxx        ; F-line: the core stops; xxx names the trap
RTS
```

Unpatched, the entry is PalmLoom's stub, and the run loop runs the trap's
function. Patched, the program's own code runs first, and calls on through
the address it saved -- PalmLoom's stub, reached exactly as it would reach the
ROM's routine. Each trap the reference lacks has the unimplemented trap's
stub as its entry, by the survey of the real ROM (`oracle/README.md`,
"Surveys").

`KEPT` (`crates/palmloom-os/src/traps.rs`) is the table of traps PalmLoom
answers: selector, name, the bytes of its arguments, and whether only a stub
answers it. It is empty, and is to be held to the survey.

## The calling conventions

One, where the Mac has three.

- **System traps** take C's convention: arguments pushed right to left, the
  caller removing them, the answer in D0, or in A0 where it is a pointer.
- **Library traps** are selectors from `$A800`. The first argument is a
  library's reference number, and the call goes through that library's own
  table. Shared libraries are 68000 code in databases of their own (MathLib
  is the common one), and run as guest code.
- **Selector traps**: a few traps take a second selector in a register (the
  floating-point and international managers). Each is a function of its own
  in the tables.

## Memory

As on the Mac, the memory model is the part a high-level emulator cannot
fudge, because programs look at it directly.

- **The map.** RAM from nought, the ROM high, the processor's own registers
  in the last page. Where each is, on each device, is to measure.
- **Low memory.** Palm OS keeps private globals at fixed low addresses.
  Programs were told not to read them, and some do. PalmLoom keeps them in
  the guest's memory and reads them from there: the memory is the truth, not
  a Rust field mirrored into it. A `lowmem` survey records what a launched
  application finds.
- **Heaps, chunks and handles.** The dynamic heap and the storage heap are
  laid out as the real ones lay them out: heap headers, chunk headers, tables
  of master pointers. A handle is a pointer to a master pointer. The format
  changed between versions (to measure). Which calls move memory, the largest
  chunk, and when compaction runs are measured.
- **The storage heap is protected.** A program changes a record only through
  `DmWrite`; a write of its own faults. PalmLoom reproduces the fault, since
  a program that trips on it should trip here.
- **The application's globals.** The launch builds them below A5 from the
  `code` 0 and `data` 0 resources. A program launched with any code but the
  normal one has no globals: documented, and it matters.

## Databases

Palm OS has no file system. Everything is a **database** in the storage
heap: a record database (data), or a resource database (a program, or
anything else with typed, numbered resources).

- A `.prc` or `.pdb` file is a database written out flat.
  `crates/palmloom-pdb` reads them; writing is to come. The two are to be
  held to each other: a database exported from the reference and one from
  PalmLoom after the same calls must be the same bytes, but for their dates.
- PalmLoom's "disk" is a folder of these files on the host.
- How much of a database's layout in the heap must be the real one is for
  measurement, and for what the corpus reads, to say. A record's chunk is a
  real chunk, because programs lock it and read its size.

## Windows, bitmaps and the screen

The screen is one bitmap in guest memory, at the address the LCD controller
is given, and programs may write to it directly (many games do). So
**PalmLoom's pixels live in guest memory**, as MacLoom's do; the host turns
the screen's bytes into colours once a frame.

Depth is one bit on the first versions, two and four bits of grey later, and
eight of colour from 3.5 (to measure, on each reference). Drawing goes
through windows: the screen's, a form's, or one off the screen. Rectangles,
lines, patterns, copies and their transfer modes, and text from the bitmap
fonts are each to be measured against drawing off the screen on the real
ROM, bit for bit. A window's, a bitmap's and a font's structures are kept
byte for byte, since programs read them.

## Forms

A Palm program's screen is a **form**, loaded from a `tFRM` resource: a list
of objects, each with a kind, a number and bounds.

- The objects: labels, buttons, push buttons, check boxes, popup triggers,
  selector triggers, repeating buttons, fields, lists, tables, scroll bars,
  bitmaps, the title, the Graffiti shift indicator, and **gadgets**, which the
  program draws itself.
- The form and its objects are real structures in guest memory. Before Palm
  OS 4 the SDK showed their fields, and programs read and wrote them; the
  layouts differ between versions. They are kept byte for byte, each version
  its own.
- Unlike the Mac, there are no definition procedures in resources: the OS
  draws its own controls. PalmLoom draws them in Rust, held to whole screens
  from the reference. That is more to write than running the System's `WDEF`s
  was, and it is why one-bit Palm OS 3.0 comes first: its controls are the
  simplest.
- The system's own screens -- alerts, the keyboard, the pickers of dates and
  times, the category editor, Find -- are the OS's own forms and code
  ("What comes from the ROM", below).

## Events and input

A program's loop calls `EvtGetEvent`, then offers the event to the system,
the menu and the form, in that order. The order of events after each action
is measured, as MacLoom measured the Mac's.

- **The pen** becomes pen-down, pen-move and pen-up events, and then whatever
  the object under it makes of them.
- **The silkscreen and the buttons** become key events with virtual
  characters.
- **Text** arrives as key events. On a device they came from Graffiti.
  PalmLoom takes them from the host's keyboard, the path the OS's own
  on-screen keyboard takes. **PalmLoom does not recognise Graffiti strokes**:
  it is a large part of the ROM that nothing else rests on, and a keyboard is
  the better input for nearly everyone.

## The hardware that is kept

Games write to the screen's memory and read the buttons from the processor's
ports; grayscale hacks on the first versions program the LCD controller. So
PalmLoom models the DragonBall registers programs are found to touch, and
logs every access to one it does not, so that the corpus says what to add:

- the LCD controller's screen address and depth;
- the port the buttons are read from;
- the real-time clock and the timer, whose interrupt goes to a program's own
  routine where it has put one in the vector (Galax);
- the UART's transmit register, which the oracle's probes write their
  records to (`oracle/README.md`, "Records through the UART").

## What comes from the ROM

A Palm ROM holds more than code: the system's fonts, its forms and alerts,
its strings, and the built-in applications, each a database. PalmLoom has
MacLoom's two answers:

1. **The person's ROM.** Where they have one, `palmloom-pdb` reads its
   databases: fonts and the system's resources come from it, and the built-in
   applications run from it as guest code. The look is then Palm's own.
2. **PalmLoom's own**, for the free asset bundle: free fonts held to the real
   ones' metrics where the rules are the same, PalmLoom's own system forms,
   and its own launcher, never claiming the real pixels.

**The OS's own code is never run from the ROM.** The managers are
PalmLoom's. That is the line between a high-level emulator and an emulator of
the hardware, and it is what lets PalmLoom run with no ROM at all.

## Time, sound and the rest

Time is the machine's clock: virtual -- instructions run at a fixed rate, and
the tick count advanced from it -- so that a run is the same whatever the
host's speed, as the replay and the corpus need; or real. The rate of ticks
and the cost of an instruction are measured.

Sound is tones first (`SndDoCmd`), then standard MIDI files, from 3.0.
Serial, infrared and the network answer "not connected" at first. A program
is launched with a code that says why -- normally, for an alarm, for Find,
after a reset, after a sync -- and each is measured, since programs do
different things for each.

## The engine in a page, and for screen readers

As the other Looms': the engine built for WebAssembly, run a step at a time
between the page's frames, handing over the screen's bytes and taking the pen
and keys; and a native front end.

Beside the canvas, a **mirror of the current form** in real HTML elements,
which Palm OS makes easier than any of the others, since nearly every screen
is a form of typed objects:

| Palm OS | HTML |
| --- | --- |
| Form | A region, or a dialog when modal, named by its title |
| Label | Text |
| Button, repeating button | `button` |
| Push buttons of a group | Radio group |
| Check box | Check box |
| Popup trigger and its list | A select |
| Selector trigger | A button that names its value |
| Field | A text input or text area, read-only where the field is |
| List | List box |
| Table | Grid |
| Menu bar | Menu bar and menus |
| Alert | Alert dialog, with its message and buttons |
| Silkscreen and hardware buttons | Named buttons |
| Gadget | A named region; what is in it comes from the text map |

Using a mirrored element puts in the queue the pen or key events a tap would
have made, so the program sees ordinary input.

And a **text map**: programs that draw their own screens still draw their
text through the OS. PalmLoom keeps each string drawn, where, and in what
font, and drops it when it is drawn over, so a screen reader can review the
screen as it would a terminal. A game that draws only bitmaps stays opaque,
and the mirror says so.

The mirror is made from the same structures the probes measure -- a form's
objects, kinds, bounds and labels are records of the `forms` probe -- so it
is held by the conformance run, not apart from it.

## State is a set of files

Everything a session changes is in databases. So a session's state is its
changed `.pdb` files -- what a HotSync backup was -- and a program and a state
can be handed over as one link. With the virtual clock and a recorded
timeline of input, a session replays exactly.
