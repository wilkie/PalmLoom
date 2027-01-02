# Roadmap

In the order the other Looms' histories suggest: the oracle early, before the
implementation has habits to unlearn; the CPU held to vectors from the start;
one machine and one OS until a real program runs, then widen.

Nothing below is done. The repository is a scaffold (`README.md`, "Status").

## Scope

In, and in this order:

| Stage | Reference | Why |
| --- | --- | --- |
| First | Palm III, Palm OS 3.0, one and two bits | One machine and one OS until a real program runs |
| Then | Palm OS 3.3, 2.0 and 1.0 on the same machine | MAME's one driver takes all four by a switch |
| Then | Palm IIIc, Palm OS 4.0, colour | The large change: colour, new bitmaps, new window structures |
| Later | Palm OS 4.1, the m500s | Needs a second host for the oracle (`oracle/README.md`, "Hosts") |
| Last | 68000 programs written for Palm OS 5 | The programs are still 68000 code; the OS under them differs |

Out:

- ARM-native code on Palm OS 5, and Palm OS 6.
- Recognising Graffiti strokes (`ARCHITECTURE.md`, "Events and input").
- What one maker added: Handspring's Springboard, Sony's high resolution and
  jog dial, the Palm VII's radio.
- The desktop's side of HotSync: conduits, Palm Desktop.
- Emulating the hardware.

## Phase 0 -- the oracle runs once

**Done.** `rectops` is recorded on a Palm III's ROM and
Palm OS 3.0 under MAME, by `retroracle record`: twice with the same bytes to
be written, and a third time, by `reproduce`, to agree. The debug ROM
answers the same 26 records, and complains of nothing.

What it settled (`oracle/README.md`):

- **A probe gets onto the device**, by injection at idle: the ROM's own
  calls make the database and launch it, and nothing is written to the
  device but the probe's image. The `launch` probe, launched that way and
  by a tap on its icon in the Launcher, finds the same but for the pen's
  lifting in its event queue.
- **Records come out** through the UART's register, and the end marker
  stops the host: 12 seconds from power-on.
- **A run is the same each time**, from a cold boot. Not from a save state:
  the MAME installed crashes loading one.

`lowmem`, low memory as an application finds it, is recorded: the
processor's vectors, which PalmLoom holds, and the system's words after
them, of which it holds those programs are known to read.

`trapsurv`, the survey of the trap table that `KEPT` is to be held to, is
recorded: 842 traps, `A000` to `A349`, 11 of them unimplemented.

Built on retroracle, as its first consumer.

## Phase 1 -- the 68000, held to vectors

**Done**, by depending on MacLoom's core (`macloom-m68k`) where it is: it
is held to its vectors there, once. Nothing new was needed: the
DragonBall's core is a 68000's.

To come: the dependency by revision, not by path, once MacLoom's
repository has published the core as it is now; and AmiLoom on the same
crate, which needs the 68020 its own core decodes.

## Phase 2 -- a probe replays

**Done but for one thing.** `rectops`' own binary runs on PalmLoom and all
26 records agree; the trap table is in guest memory, where the real one
is, and `trapsurv` replays against it. Gaps are `oracle/gaps.toml`, held by the conformance test. Not yet: the report (every other probe is reported, and gates nothing). The smallest
engine that does it:

- the launch: `code` 1, the globals from `code` 0 and `data` 0, `PilotMain`;
- the trap table in guest memory, the stubs and the dispatcher;
- as little of the Memory Manager as the probe's start-up code needs;
- the rectangle traps;
- the UART's register, taking the records;
- the conformance test: every recording a trial, the gaps, the report.

## Phase 3 -- memory and data

**Done but for files.** `strings`, `collate`, `memory`, `features`, `time`,
`datamgr` and `float` replay. Not yet: databases written out as files. The heap answers as the reference's does and is not yet
laid out as it is: what is in a chunk's header is still to measure. The
heaps are the real layout. A database made by the same calls on the
reference and on PalmLoom is the same file, but for its dates.

## Phase 4 -- pixels

`drawing` and `text` replay bit for bit, at one bit and at two: rectangles,
lines, patterns, copies and their modes, the fonts' metrics and glyphs, word
wrap.

Done: `draw`, `corners` and `copy` replay, at one bit: lines, rectangles
and their rounded corners, frames, shadows, patterns and the clip; windows
on and off the screen, copies in every mode, scrolling, saved bits and
bitmaps, every picture read back from the display's own bits; `text`, the
fonts' metrics and widths and where text wraps; `glyphs`, text drawn with
the ROM's own glyphs, in every font, mode and underline; `gray`, the
display's modes and drawing at two bits a pixel, which is as deep as Palm
OS 3.0 goes.

Text is drawn with the glyphs of a person's own ROM, read when PalmLoom
runs: what the fonts measure is recorded and committed, what their glyphs
look like never is (`oracle/README.md`, "Text").

## Phase 5 -- forms and events

`forms`, `events`, `fields`, `menus`, `lists`, `tables` and `alerts` replay:
every screen, and every order of events. The system's own dialogs.

Begun: `events` replays: the queue of ten, events copied whole, unique
events in place and not, keys and the events they make, the pen, and nil
events waiting out their ticks; `forms` replays: going to a form and
popping one up, the events and window events that brings, what a form
says of its objects, controls' values and labels, objects hidden and
shown, and every screen drawn, pixel for pixel, by hash; `taps` replays:
the pen on each kind of control, a list and the title, and every event that
comes of it; `fields` replays: text put in, selected, deleted and held to
its limit, a field's font, lines wrapped and scrolled, the focus, keys
typed and the pen putting the insertion point; `menus` replays: a form's
menu opened by its key, its items chosen with the pen and by command
strokes, the status those show, one pull-down left for another, and the
window events of all of it; `popups` replays: a popup trigger's list
popped up and an item chosen or none, and `LstPopupList`, each pictured
while it waits inside the call; `alerts` replays: each type of alert,
`FrmAlert` and `FrmCustomAlert`, its icon the ROM's own, and a button
tapped, after a tap on none or not; `tables` replays: a table's items of
five styles drawn, one by the program's own routine, called from inside the
drawing, the table traps' answers, rows drawn again and hidden, and the pen
on each kind of item. `tapsrepeat` holds a repeating button: a
`ctlRepeatEvent` at once, timed 22 ticks on, then one nine ticks after
each's time while the pen is down, the pen held five ticks less than
asked; `scrollpen` taps and holds each part of a scroll bar: its arrows
move the value one, its track a page, its car nothing, a
`sclRepeatEvent` of the value before and after each move, one every ten
ticks while the pen is down and the value moves, then `sclExitEvent`;
PalmLoom does both. `pendrag` drags the pen over the display: a
`penMoveEvent` every second tick, each further along the stroke, the
`penUpEvent` where it ends; the host holds a drag at its first point
100 ms and at its last 300, so that where it begins and ends is found
whatever the frames, and the probes record what does not hang on where
the moves between fall. `scrolldrag` drags a scroll bar's car: its value
is where the pen puts the car's top, less how far down the car the pen
took it, through the track as the value through the range, rounded
down; off the bar, the value it was taken at; a repeat for each change,
then the exit. PalmLoom does both. `fieldselect` drags over a field's
text: the field takes the pen itself, no moves reaching the program,
and selects from the nearer edge of the character where the pen went
down to that where it is lifted, the insertion point at the end that
moved; a row past the text's last line is its end. PalmLoom does it.
`tabledrag` lifts the pen off a table's item it went down on: a
`tblExitEvent` instead of the select, nothing left selected, a selection
before taken away too, a checkbox as it was; back on the item before it
is lifted, the select as a tap gives. `datedrag` drags in the Date
Book's day view: Palm OS 3.0's moves no appointment, its time dragged
off is the table's exit, no Set Time. PalmLoom does both. `formhelp`
taps an alert's and a dialog's "i": `FrmHelp` opens the System's Tips
form, 10400, its field given the help string, drawn, then its arrows set,
hidden where there is nothing to scroll; its own loop takes the window
events waiting; the scroll button pages it, Done puts back what was
under it, the alert or dialog waiting on as before. PalmLoom does it.
`tabletime` gives a table time items: Palm OS 3.0 draws nothing for
them, whatever the time and its format; tapped, one takes away the
selection and queues nothing after its `tblEnterEvent`. PalmLoom does
it. The Tips' own arrows page as its scroll button does, a gray one
doing nothing (`formhelp`); PalmLoom does that too. `tododrag` drags
over a To Do description, a table's field: its text selected as a
field's own; another row tapped, the selection let go of, the row drawn
without it. PalmLoom does it, and so for the Address Book's edit view
(`addrdrag`) and Memo Pad's memo (`memodrag`).

Until now the reference itself could not drag, nor repeat, nor scroll by
a bar: while the pen was down, a program waiting in `EvtGetEvent` got no
time at all, and a stroke reached it only once it was over, as one
`penDownEvent` and its `penUpEvent`. A trace by instruction
(`PALMLOOM_INSTRUCTIONS`, `host/record.lua`, MAME's debugger) found
why: the OS reads the pen's ADC over the SPI master, setting its
interrupt enable and polling its interrupt bit with interrupts on, and
MAME 0.264's `mc68328_base_device::update_ipr_state` raises a level's
interrupt when any source of that level is unmasked, not the one that
changed: the SPI master's, masked, raised level 4 with timer 2's, and
the handler, finding nothing of its own, returned to it again and again
for as long as the pen was down. The host now clears the SPI master's
interrupt bit as the OS reads it (`host/record.lua`), and every probe
was recorded again. The reference now gives the pen's moves as it goes,
a repeating button's repeats and a scroll bar's, and it reads its
battery as MAME has it, from what the pen's ADC left (`batterypen`,
below). Recorded again, some screens moved: the blinking insertion point
timed again in the Address Book's edit view (`addrtype`, `addrlabel`,
`addrshow`), the Date Book's alarm (`dateprefs`), HotSync's log
(`hotsynclog`), Mail's draft (`maildraft`) and Memo Pad's paste
(`memoundo2`); the Address Book's record leaves out its first byte,
whatever was in its memory, as `findtable`'s did; some of Graffiti's
odd strokes read otherwise, `punctuation4` keeping those the two ROMs
read alike.

## Phase 6 -- the first real program

The first screen is done: `memopad` sub-launches the ROM's Memo Pad with
`SysAppLaunch` and pictures its first screen, the host's picture and a tap
on Applications doing what the probe cannot while Memo Pad runs, and
PalmLoom replays it whole. PalmLoom reads the ROM's databases from a
person's own ROM, makes MemoDB from Memo Pad's default image when it is
first asked for, as the reset makes it on the reference, launches Memo Pad
from the ROM, draws its list -- the table's rows by Memo Pad's own
callback, the category trigger, the "New" button -- and stops it through
`SysHandleEvent` when Applications is tapped. The host's trace of system
calls (`PALMLOOM_TRACE`) said what Memo Pad calls; `memodb` measured the
preferences, MemoDB and the routines by category on their own, and
`category` the trigger's label.

A memo written and saved is done too: `memoedit` queues keys before
launching Memo Pad, whose list takes the first as the start of a new memo;
the host pictures the memo being written, taps Done, pictures the list and
taps Applications. PalmLoom replays it whole: the record made, written in
the field by handle, moved to its sorted place by `DmDetachRecord`,
`DmFindSortPosition` -- which calls Memo Pad's comparator -- and
`DmAttachRecord`, MemoDB's records, IDs and modification number after,
and Memo Pad's preferences. `charattr`, `sorting` and `texthandle`
measured the character attributes, the search and the attaching, and a
field's text by handle on their own.

A memo opened and deleted is done as well: `memodelete` taps the first
memo, Details..., Delete... and OK, picturing each screen. PalmLoom
replays it whole: Memo Pad following the pen itself in its list, the
memo's scroll bar (measured on its own by `scrollbar`), the Details dialog
with its help icon and checkbox, `FrmDoDialog`'s confirmation with its
bitmap, and the memo archived and moved to the end.

Memo Pad's menus are done too: `memomenu` taps the silkscreen's Menu,
the Options title, a place outside the menu, Menu again, and Applications
with the menu open. The silkscreen's buttons are as `EvtGetPenBtnList`
gives them (`silkscreen`). Measured on the way: a pull-down's erasing and
the bits kept behind it reach a column and a row past its frame and
shadow; the shortcuts' letters line up by the widest of them; and a form
deleted with its menu open puts the menu's bits back after its erasing.

A menu item chosen is done: `memofont` picks Options, Font..., the bold
font and OK. `FontSelect` is the System's form 11900 done as a dialog;
`FrmDoDialog` turns push buttons on as they are tapped and erases the
dialog before it returns; `FrmUpdateForm` has Memo Pad draw its list
again in bold. A control's label is clipped to it, and centered rounding
down: the large bold "A" begins a row above its push button.

A memo changed is done: `memoclip` opens the first memo and, from the
Edit menu, selects all, cuts, and pastes twice, then taps Done. The form
does the system's Edit commands on the field with the focus, with a
clipboard; a selection inverts each line's linefeed too; an emptied field
turns Graffiti's shift up, and the form's indicator shows it. MemoDB after
is the device's. The pictures are timed for when the reference's blinking
insertion point is off, which PalmLoom does not draw. `memoundo` types
into a memo and undoes: keys typed leave nothing to undo, and a key that
scrolls the field queues `fldChangedEvent` for the scroll bar; then Undo of
a Cut puts the clipboard's text back, after which there is nothing to undo.
`memoundo2` undoes a Paste, taken out again, and two backspaces, put back
together; a Paste that ends a line turns Graffiti's shift up, and a tap
within a line turns it down. `scrollvalues` measures what
`FldGetScrollValues` answers: one more than the top line where that line
follows a linefeed, which Memo Pad's scroll bar shows.

A second program from the ROM: `calculator` launches the Calculator,
taps 45, times, 6 and equals, and pictures each step; PalmLoom replays it
whole. It wanted `PrefGetPreference` and `LocGetNumberSeparators`
(`preference` measures them, an enumeration passed as a byte), bitmaps
compressed by scan line, a right-justified single-line field in the LED
font taller than it, and buttons without a frame that leave what is under
them. `calcmenu` goes on into its menus: Copy and Paste, which want
`ClipboardAddItem` and `ClipboardGetItem`, the text in a chunk of the
clipboard's own; Recent Calculations; and About Calculator, which a menu
opened after a dialog reaches by its title again, for it reopens on its
first pulldown. `calcmemory` takes its other keys: the point, +/-, the
memory's keys and its "m", C, CE, percent, and dividing by zero, "-e-";
all agree with nothing new.

A third: `todo` launches the To Do List, taps its one item's checkbox,
and records ToDoDB after; PalmLoom replays it whole. It wanted a table's
text items, loaded by the program's routine into the table's own field
and drawn there, with a note's glyph; column widths and spacing;
`FrmUpdateScrollers`; and the clock, which no probe records. A field's
gray underline has its dots on the window's even columns.

A fourth: `address` launches the Address Book, pictures its list, taps
the first address and pictures its record view; PalmLoom replays it
whole. It wanted the hard keys' state and mask; a seek that finds a
record clearing the last error; `FntCharsInWidth` ending at a string's
NUL; a bitmap found by its resource's ID and hidden; scroll arrows
enabled and gray; and `FrmSetCategoryLabel`, which moves the label to
end at the form's right.

A fifth: `datebook` launches the Date Book to its day view of the
clock's day, 1 January 1998 on both references and on PalmLoom; PalmLoom
replays it whole, and DatebookDB, which the Date Book makes with an app
info, after. It wanted `DateToAscii` and `TimeToAscii` (`timetext`
measures every format), the program's own database opened from the ROM,
`DmGetNextDatabaseByTypeCreator`, `DmSetDatabaseInfo`, `FrmSetTitle`, a
table's empty text items underlined, and push buttons that, drawn the
first time, erase nothing under them.

The four programs of the hard buttons and the Calculator now start as on
the device.

Editing in them has begun: `dateedit` types "Lunch" into the Date Book's
day view, which makes an appointment of the first key and takes the rest
in its description, a table's text item edited in the table's own field;
stopped, it saves it. PalmLoom replays it whole, the record's bytes too.
It wanted `TblGrabFocus`, `TblGetCurrentField` and `TblReleaseFocus`, which
call the program's load and save routines, `FldGrabFocus`, a field whose
text begins inside its chunk, `FrmSaveAllForms` sending its event,
`SysInsertionSort` calling the program's comparator, and the columns that
show editing inverted.

`todoedit` types "Call" into the To Do List the same way, which also
wanted `TblInsertRow`, the indicator columns inverted as one, and a
default database's records dirty, as a program's are.

`addredit` types "Pa" into the Address Book's look-up, which selects the
address it finds, then taps New and Applications: an address begun, its
last name's field with the focus and Graffiti's shift up, then deleted,
left empty, as the program closes. It wanted `GetCharCaselessValue`,
`TblSelectItem`, `LstSetListChoices`, `LstSetHeight`, `FldFreeMemory`,
a table's popup trigger items, and `FrmCloseAllForms` sending each form
its `frmCloseEvent`.

The host can now type into a program after it starts: a probe asks, as
it asks for the pen, and at the time asked the host has the OS's own
`EvtEnqueueKey` queue the keys, from code entered at the next call of
`EvtGetEvent` or `InsPtCheckBlink`. `addrtype` types "Smith" into a new
address, and the Address Book keeps it. Keys so queued leave Graffiti's
shift as it was.

Graffiti has begun: the host draws strokes of the pen in the writing
area, and `graffiti` records the keys the system makes of them. The
ROM's recognizer is not PalmLoom's to have, and none is written in its
stead: PalmLoom keeps a table of the strokes measured, by their lines'
directions and the half of the area they were drawn in, and faults on any
other. The stroke's `penDownEvent` comes once it is drawn, its
`penUpEvent` next, then the key.

`memograffiti` writes "Nil" into Memo Pad in three strokes, and Memo
Pad saves it: PalmLoom replays it whole with nothing new. Its pictures
also measured the insertion point's blink: a key typed turns it on for
half a second, then off for half.

The insertion point is not drawn, and pictures are taken while it is
off. Drawing it in each picture where the blink is on, from the tick it
was placed, was tried: `memograffiti` agreed, its key's time being the
host's, and seven other cases did not. The blink restarts when the
insertion point is placed, so its phase is set by how long the device took
to get there -- launching a program, drawing a form -- and PalmLoom's
ticks pass only while a program waits, not while code runs. Fifty ticks
a half is finer than that. It waits on a clock that counts the device's
time spent running, and that clock is not near.

`todocheck` checks off To Do's to-do, which agreed with nothing new.
`todocomplete` checks it off with Record Completion Date, which dates
it today, then hides it with Show Completed Items cleared; it agreed
with nothing new.
`todopurge` purges it, then a new to-do, Call, checked off and purged
without its archive copy: both leave a deleted record. Call's place,
after the deleted one, wanted `DmFindSortPosition` among deleted records
at the start, which `sortdeleted` measures: none but deleted from the
middle down, the first is the place; greater than a record below
deleted ones to the end, just past it.
`tododetails` taps its description, then Details..., priority 3 and OK.
It wanted a table's text item begun by the pen -- the program's load
routine called, the focus the table's, the insertion point where the pen
went down -- its editing ended when a control is tapped, `FldSetText`,
`LstSetSelection`, `LstGetSelectionText`, and `FrmSaveAllForms` sending
each open form its event, each made active.

`datedetails` types an appointment in the Date Book, taps Details...,
Private and OK, and the alert's OK. It wanted `DateToDOWDMFormat`,
`TblGetItemFont`, the shift set when a table's empty text item is begun
by the pen, a selector trigger's width made odd, an alert's message
wrapped at 122 and its frame's corners erased, alerts found in the
running program, `FrmEraseForm` leaving a form already erased, and a
dialog's pictures taken only up to its next tap. `daterepeat` goes on
to Repeat: Change Repeat, weekly on Monday and Thursday, ending on a
date chosen in Ending On, then OK twice; it agreed from the first. The
repeat's two reserved bytes, like the flags' low byte, are what the Date
Book's stack had, and are not recorded. `daterepeatmonth` takes Day,
Year, then Month by day, and types into Every; it agreed from the first.
`daterepeatcurrent` and `daterepeatall` go on from `daterepeat` to
Delete Event...: the Date Book asks whether to apply it to the current
occurrence or all. Current deletes this one alone, an exception in the
record; All asks Delete Event's archive question, and OK archives the
record. The first alert's buttons are wider than ours were: `alertwide` measures a button
as its label and 9, never less than 36, each 6 past the last. `datealarm` gives the
appointment an alarm, 5 hours before; on OK the Date Book asks the Alarm
Manager for its alarm and sets the next, which wanted `AlmGetAlarm` and
`AlmSetAlarm`: one alarm a database, as `alarm` measures them.
`alarmoff` lets the probe's own alarms go off while it waits: the
program launched as a subcall with `sysAppLaunchCmdAlarmTriggered`, the
alarm taken away, then the alarm key, `vchrAlarm`, which `SysHandleEvent`
shows with `sysAppLaunchCmdDisplayAlarm`; an alarm the program purges
gives neither. `datealarmoff` lets the Date Book's go off: a 10:00
appointment, its alarm 5 minutes before, the clock set to just before;
while the Date Book waits for ever, the alarm comes before the next tap,
the Date Book is launched for it and shows its Reminder, and OK goes
back to the day. It wanted `MemHandleSetOwner`, giving the system the
Date Book's list of alarms, and chunks resized to no bytes, as
`memresize` measures. `datealarmmemo` stops the Date Book before its
alarm and runs Memo Pad: the alarm launches the Date Book, not running,
to its end without globals, and its Reminder shows over Memo Pad and
goes back to it. Over the probe, which has no form, the debug ROM's
Reminder ends in a fatal error, "NULL form", so a program with forms
waits. An installed program's goes off so too (`corpus/tialarm`).

`addrdetails` types an address in the Address Book, taps Details...,
Private and OK, and the alert's OK. It wanted only a field's text kept
when it is compacted in a chunk the program locked itself.
`addrlabel` changes its phone labels, popup items of the edit view's
table: the list pops up at the label, a pixel in from the screen's edges
at least and raised only to stay on it, whatever the label's own item
(`addrlabeltop`); the item chosen is the label, a tap away leaves it. Giving up the last name's editing erases the Graffiti shift
indicator, as `FldReleaseFocus` lets the shift go. `addrshow` types two
phones and chooses in Details which the list shows; it agreed from the
first. `addrcard` makes a new address the business card from the edit
view's Record menu, its alert's Yes. As the alert opens, the form left
lets its table's field go, and Graffiti's shift with it, the indicator
erased before the alert is drawn, the table still editing: the device's
trace shows `FrmSetActiveForm` calling `TblGetCurrentField` and
`FldReleaseFocus`. Ours does it for an alert and a dialog alike; a
form's own field, not a table's, keeps its focus as before, not
measured. `addrview` types an address of three fields, Work's item
tapped again while it is edited: nothing is loaded or inverted, the
`tblSelectEvent` is queued and the field given the pen, its insertion
point where it went down. Its record view's Font draws the view again
on `frmUpdateEvent`, setting the category's label on the form drawn:
`labeldrawn` measures `FrmSetCategoryLabel` there erasing the old
label's text and drawing the new, ending at the form's right, any
label, not only one there. `addrviewpage` pages the ROM's first
address in its record view with the scroll button, on through its note
to the next address and back; it agreed from the first. Taps on the
view's own arrows did nothing on either ROM, before the host's fix of
the pen (Phase 5).
`addrviewnote` opens that address's note from the record view's menu,
pages it with the scroll button, and deletes it with Delete Note...;
it agreed from the first, its pictures timed for the note's blinking
insertion point to be off.

`todofont` opens To Do's menu: Phone Lookup's alert, then Font..., the
bold font and OK. It wanted only a popup trigger erased without the
pixel round it that a framed control's erase takes.

`fontstop` taps Applications while To Do's Phone Lookup alert, then its
Select Font dialog, waits. Each ends as its default button, the pen's
lifting taken by the dialog's own loop, and the `appStopEvent` queued for
the program, which stops; a picture asked for while a dialog waits is
read before the dialog takes its pictures.

`alphabet` draws a stroke for each letter: the 25 not measured before
and the return stroke, read alike by both references. K is a "<" whose
corner is a small loop, round clockwise; with a plain corner it is a
"c". Q is an O with a line off to the right at its top. X is two
strokes: a line down and right, which makes nothing, then the return's
line down and left, which makes the X. The shapes kept are the probe's polylines; the reference
reads strokes by their timing too, so a shape in the table is one drawn
as the probes draw it.

`numbers` draws each digit in the numbers' half: all nine guesses were
read as meant by both references.

`capitals` draws the shift: a line up, no key; once, the next letter a
capital; twice, caps lock; a third time, neither. It wanted
`FrmSetFocus` on a field to set the shift as `FldGrabFocus` does, and
down where the field is not empty: Memo Pad begins a memo with its
capital, and the next letter is small.

`punctuation` taps the writing area, the punctuation shift, then taps
again for a period, or draws a line down, down and left, right, or up
and down, for an apostrophe, a comma, a hyphen and a caret. It wanted a
tap in the writing area read when the pen is lifted, and taps begun, as
strokes were, while a program waits with a timeout. `punctuation2` draws
sixteen more strokes after the shift: slashes either way, `!`, `(` and
`)`, `?`, `#`, `"`, `=`, `:`, `_`, a tab and `}`; a line left makes
nothing, and the shift goes all the same. `punctuation3` adds `{`, `<`,
`>`, `*`, `$` and the grave accent. The reference does not read a stroke
by its directions alone, as PalmLoom's table does: down, up and down is
a number sign drawn apart and an apostrophe on one line.
`punctuation4` adds loops, waves, a cross and mirrored strokes: a loop
round to the left is `{`, round to the right `&`, a wave begun down `-`,
a cross `&`, a mirrored Z `$` and a mirrored S `=`; two more make
nothing. `@ % + ; [ ] | ~` are not found yet.

`freememory` gives a field text at the start of a chunk and inside it,
filling it and not, by `FldSetText`, and `FldFreeMemory` frees the chunk
each way, the field left with no text.

`dateviews` taps the Date Book's week and month views. It wanted
FrmGetLabel, FrmCopyLabel, a gadget's data, DmGetResource finding the
system's resources as well as the program's, and WinDrawGrayLine
drawing white between its dots, over the lines already there.

`datenav` taps the month's next arrow, a day in it, the week view and
its next arrow; it agreed from the first. So did `dateweek`: a timed
event a block in the week, tapped for its times and text in a box, the
box tapped away. The day view's insertion point there blinks slowly and
unevenly, on for a hundred ticks and more; the day is pictured when it
is off.

`dategoto` opens the Date Book's Go To, the System's `SelectDay`, from
the week and day views: its months, its year's arrow, days tapped, This
Week and Today. The dialog is the System's form 10100 with the days
drawn in its gadget. A day tapped is counted from where the first falls
in the month the date chosen is in, not the month shown, and choosing a
week keeps the weekday of the date before. The later year's arrow comes
to nothing. It also wanted `FrmCopyTitle` and `FrmCopyLabel` on a form
drawn, and controls set to what they were drawing nothing.
`dategotomore` taps where it does nothing: the weekdays' initials, the
row below the month's last week, and right of Today; and its earlier
year's arrow, a year back, the day chosen not shown in it. PalmLoom
does them all.

`datemenus` taps the Date Book's menus: the open pull-down's title,
which closes it and leaves the bar, so that the menu opens again on the
bar alone; Purge, whose label breaks its line at a carriage return; and
About, the System's `AbtShowAbout`. An alert, as a dialog does, lets go
of the menu, which opens again on its first pull-down.

`datetime` opens New Event's Set Time, the System's `SelectTimeV33`:
its hours' and minutes' lists, drawn by the dialog itself, with the
symbol font's arrows; an hour and a minute tapped move the start and
keep the event's length; End Time shows the end; OK makes the event.
`datetimepage` and `datetimeend` take it further: the hours' arrows
page by a page less a row, and a tap where no arrow is left does
nothing; No Time of an event with none changes nothing; Cancel; End
Time tapped first gives the event its times and shows the end, whose
hour and minute then set it; Start Time shows the start again.
`datenotime` takes an event's time away with No Time: both times empty,
neither button on, nothing chosen, and OK makes the event untimed.
`datetimeup` pages the hours up to midnight, "12A", and taps an hour
before the start for the end, which becomes the start. `datetimeup24`
does the same in 24 hours: midnight is "0", and an end of 8:45 given the
hour 7, before the 8:00 start, becomes the start, minutes and all.
`datetimelate` starts a new event at 11 pm: its end, an hour after,
stops at 11:55 pm. A tap on none of the dialog's controls, and one
where the up arrow was with the hours at midnight, do nothing.
PalmLoom does it all.

`midilist` measures the System's MIDI sounds, which the Date Book's
Preferences lists for its alarm: the database the system makes when the
device starts, and `SndCreateMidiList`. Its names and tracks are the
ROM's, found in a person's ROM by their lengths and CRC-32s, as the
fonts are by their headers.

`dateprefs` opens the Date Book's Preferences: its start and end
arrows, the alarm preset, the alarm sound's popup, whose items the Date
Book draws itself, a sound chosen and OK. A program's drawing function
is called inside the trap that draws, run to its return (`call_now`).
`preference` now reads choices to 36, where the debug ROM stops.

`todoshow` opens To Do's Show dialog and About: the dialog sorts the
records again with `DmInsertionSort`, whose comparisons `insertsort`
measures one by one; About takes the database's name where a program has
no `tAIN`. `todonote` attaches a note to a new to-do and writes it: the
form's closing lets the table's editing go first, its text compacted, as
the reference does, or the record keeps the room the typing took.
`tododelete` deletes a to-do without its backup copy, and
`tododeletenote` its note, from the Record menu's Delete Note...; it
agreed from the first, and so did `datedeletenote`, the Date Book's.

`find` taps the silkscreen's Find in Memo Pad: the System's Find form,
10500, as a dialog, its field focused, a word typed, and Cancel, the
list under it as it was. `findmemo` taps OK instead: the program
running is launched to save its data and the results form, 10600,
drawn; Memo Pad searched first, as a subcall, then every other program,
without globals, in `DmGetNextDatabaseByTypeCreator`'s order, each
drawing its heading and its matches; "Matches for" the word in quotes,
Cancel in Stop's place, and Cancel puts back the list. `findcalls` has
the probe call Find and search itself: the parameters it is given, the
word in `StrCaselessCompare`'s values; `FindStrInStr`, which finds the
word only where one begins, after anything but a letter or a digit as
`GetCharAttr` classes them; `FindDrawHeader`, `FindSaveMatch` and
`FindGetLineBounds`. Each program is searched from its first record:
Memo Pad still finds its record 0 after the probe saved a match of its
record 3. `findgoto` taps the probe's own match: the probe, which
called Find, is launched with `sysAppLaunchCmdGoTo` as a subcall, given
the word's length and the match as saved; Find writes the same into the
block it was given; and the events left after are the results'
`winExitEvent` and the tap's `penUpEvent`, Find's own loop having taken
the rest. Tapping Memo Pad's match, when the probe has launched Memo Pad
itself, ends on the device in a Fatal Exception, so a match in a ROM's
program is not probed that way. `findnothing` finds nothing: "No
matches for" the word, every program's heading, and Cancel.
`findmore` fills a page: on the line after the last, `FindSaveMatch`
answers true, sets `more` and keeps the record to go on from, without
counting the match; no other program is searched; Find More shows
beside Cancel. Find More erases the lines and launches the same program
again, continuing, given the record kept, no matches and line nought,
as the program that called Find. `findsaved` lists Saved Preferences
around three Finds: after each search the word is kept there as `psys`
2, 17 bytes, added the first time and written over after, a change
counted each time; a dialog cancelled keeps nothing. The probe, with no
form, is not given it back; `findmemo` opens Find again over Memo
Pad's list, and the dialog shows the word, chosen. `findselected` opens
Find over a memo being edited: with nothing chosen, the word kept;
with the memo all chosen (Edit, Select All), as much of it as Find
keeps, "Entering text in". Searching that, the results' label cuts the
word to fit the window, three full stops after it: "Entering tex...".
`findtable` does the same over the Address Book's edit view, whose
focus is its table: the field the table edits is taken as a field with
the focus, the word kept with nothing chosen, the name after Select
All. The Address Book saves its data with `FrmSaveAllForms`, calling
its list's handler from inside Find's launch, which ours now finishes
there. The new address's first byte, the reserved byte of its options,
is whatever was in the program's memory, and the probe leaves it out.
`findcont` draws a heading on a page's last line, drawn as any and
answering not full, and one on a continued page: the title and
" (cont.)", "Probe (cont.)". Not yet: a match of a program other than
the one that called Find, a heading past the page's last line, and Find
over a form whose focus is neither a field's nor a table's.
`addrnote` and
`addrdelete` do the Address Book's Record menu: a note attached, written
and deleted, and an address deleted, after which the list it goes back
to is drawn with the row the program selected before drawing it.
`memorecord` does Memo Pad's: New Memo, and Delete Memo without its
backup copy, which deletes the memo while Memo Pad has it, and it stays
busy, as an archived one does. `memocategory` chooses Business from
Memo Pad's category list and then All again, which wanted the System's
`CategorySelect`: the form's list given "All", the editable categories
sorted, the uneditable ones and the System's editing item, popped up,
and the trigger labelled with the category chosen. `memocatedit` adds
the category Work with its Edit Categories: the System's forms 10000 and
11100, its title the editing item's text, New asking for a name as
`FrmDoDialog` asks with the host's keys typed into its field, and the
name given to the first free category, its unique ID the last one's two
after. `memocatrename` renames Business to Work and deletes Personal:
a tap on the list selects, Rename asks with the name there selected,
and Delete, with no records in the category, asks nothing.
`memocatdelete` deletes Business with a memo in it: the System's alert
10015 asks first, and its Yes moves the memo to Unfiled; New's Cancel
changes nothing. `memocaterrors` takes the ways it refuses: Rename or
Delete with none selected (the System's alert 10000), Rename's Cancel,
Remove Category's No, a new name had already (alert 10012, the name in
it), and a new name of nothing, each leaving all as it was.
`memocatmerge` renames: Rename's OK on the name as it was, or on none,
leaves all as it was; on another category's name, the System's alert
10005 asks whether to merge them, and its Yes moves the category's
memos into the other, it gone, the other selected. Taps past the list's
items, or on nothing, do nothing. A backspace that empties the name
turns Graffiti's shift on, but only where no key waits after it
(`EvtKeyQueueEmpty`, in the trace); PalmLoom does it all.
`memocatfull` names every free category before Memo Pad starts. Its
popup then shows 14 of 18 items, `CategorySelect` having put its list
at 2 from the top (`LstSetHeight` after `WinGetDisplayExtent`, in the
trace), and the scroll button pages it to its end. Edit Categories opens on its list's last
page, none selected, with an arrow up, its frame drawn over the arrow's
blank column. New says at once that all categories are used (the
System's alert 10014), and a merge answered No leaves all as it was.
PalmLoom does it all. `memocatpage` deletes one of them, the list made
again on its last page with none selected, then pages it with its
arrows: up to its top, down to its end, and a tap where the arrow up
would be, at its top, doing nothing. PalmLoom does that too.
`todocategory` takes the To Do List through the same System code:
Business chosen, Home added in Edit Categories and chosen. It found that
Edit Categories opens with the current category selected.
`addrcategory` does the same in the Address Book, with its QuickList,
and agreed with nothing new. `expense` launches Expense, which makes
ExpenseDB on its first run: it wanted `CategoryInitialize`, naming the
categories from the program's `tAIS`, and `SysQSort` on Expense's own
comparator; and `dbsetinfo` found that every `DmSetDatabaseInfo` puts
the modification number up by one. `expensenew` adds an expense and
types Lunch, which chooses its type by its letters: it wanted
`WinClipRectangle` and `LstGetNumberOfItems`, and showed that
`GetCharCaselessValue` takes no argument and answers its table's
address, which Expense looks in itself. `expensedetails` opens its
Details dialog and each popup there: a popup list with items below
those shown draws the symbol font's arrow at its bottom right, Expense
places its currencies with `LstSetPosition`, and `TblReleaseFocus` does
nothing where the item edited is not text, as Expense's amount is not.
`expensetype` changes an item's type and date from the list: its types
pop up from the item's own, which `LstMakeItemVisible` makes the first,
with the symbol font's arrow up, and the current row is inverted after
the arrows are drawn. `expenseamount` types an amount: Expense gives
its own field the `fldEnterEvent`, and `FldHandleEvent` takes the focus
and puts the insertion point where the pen went down. `expensewho` takes its Attendees, Note and Show Options: it wanted
`SysStringByIndex` for the note's title, `FrmReturnToForm` giving the
focused field the focus again, with Graffiti's shift, and `FrmDrawForm`
of a form already shown drawing over it, not erasing it.
`expensemenus` takes its menus: Purge Categories wanted
`CategoryCreateList`, `CategoryFreeList`, `CategoryFind`, `LstDrawList`,
and `LstSetSelection` letting go of a shown list's selection; it goes
on to make a custom currency. `expensedelete` takes About Expense and
Delete Item, with and without a record selected; both wanted nothing
new. `security` takes the Security program: `PwdExists`, `PwdSet`,
`PwdVerify` and `PrefSetPreferences`; an alert's help "i"; a field
drawn again after a key erasing only its whole lines; and a selector
trigger relabelled narrower erasing its old frame; it goes on to delete
the password, which wanted `PwdSet` over one, measured with `PwdVerify`
by `pwdset`: the old one given rightly, the new set or, empty, none;
given wrongly, nothing changed. `mail` takes Mail:
`TblSetBounds`, `TblHasScrollBar`, `FldSetMaxChars`,
`FldMakeFullyVisible`, `TblHandleEvent` of a `tblEnterEvent`; a scroll
bar with nothing to scroll not erasing; a push button tapped inverted,
not drawn again; the pen on another item of a table editing ending its
editing first; and a field of dynamic size with fewer lines than it
shows queuing nothing. `mailreply` and `mailshow` take its Reply, its
Outbox and its Show Options: `TblEraseTable` letting go of the
selection, and `TblSetBounds` of a table shown drawing nothing.
`maildetails`, `mailmenus` and `mailsync` take its Details, menus,
Font, Preferences and HotSync Options: the pen on the menu bar past its
titles closing the pull-down open, and `FrmHideObject` of a label shown
erasing its lines. `prefgeneral` and `prefformats` run two of the
Preferences panels, General and Formats, each launched on its own: the
panel launches Preferences with no globals and a command of its own,
finds the IrDA Library with `SysLibFind` and asks it whether Beam
Receive is on (`ExgLibControl`, the one library trap answered), lists
the panels with `SysCreatePanelList` -- 52-byte `SysDBListItemType`s in
name order, as `panellist` measures -- and finds itself in the list by
`SysCurAppDatabase`, now the launched program's own. The panel keeps its
clock with a timeout, so a picture is taken when its time has passed,
not only when the program waits for ever; the probes set the clock to
midnight with `TimSetSeconds`, the two references' clocks being their
own. A popup list near the screen's right is moved left so its frame
and shadow stay on it, as one near the bottom is raised. `prefbuttons`,
`prefowner` and `prefshortcuts` run three more. Buttons lists the
applications with `SysCreateDataBaseList`, by their `tAIN` names in
`StrCompare`'s order, the probe among them (`dblist`). Owner focuses its
empty field before its form is drawn, and the form's Graffiti indicator
shows the shift as it is drawn; the shift goes with a field's focus, and
a form deleted lets go of its field's. ShortCuts lists the Graffiti
shortcuts by `GrfGetMacroName`: the fifteen of the System's default
image (`dflt` 10000, `macr` 10000) and three the reset adds, `.t`, `.i`
and `.s`, found by their sizes and CRCs (`macros`); its list is drawn by
its own function, and drawn again the current row is inverted whole.
Modem reads its settings from the preferences' database itself, and
runs now that PalmLoom keeps that database (`prefmodem`): its Speed
popup, 28,800 bps and Rotary agree, and on leaving it writes its
settings back, `psys` 7 removed by `DmRemoveResource` and made again
after the rest by `DmNewResource`, its own preference `modm` 2 before it,
the bytes the reference's. A program's preferences are kept there as the
reference keeps them (`appprefsdb`): `PrefSetAppPreferences` a resource
of the creator's type and the ID, the version then the bytes, added
after the last or replaced where it is, a change each; `PrefGetAppPreferences`
reads it back. `resedit` measures `DmNewResource` and `DmRemoveResource`
in a database of the probe's: added after the last, a change each, the
heap given back removed. A resource of 5 or 6 bytes takes 2 bytes more of
the reference's heap than PalmLoom's even chunks do, where one of 3 or
4 and a record of 10 take none more, which is not found
(`oracle/gaps.toml`). Digitizer (`prefdigitizer`) asks for three taps,
each target's centre, top left, bottom right and the middle, and every
screen agrees: it marks the system busy by `SysUIBusy`, a flag set and
read back (`pencalib`); resets the pen's calibration, takes the first
two taps as they come and calls `PenCalibrate`, which answers nought
for points that increase and -1 for ones that decrease; and flushes the
pen's queue after the third. PalmLoom's taps are the screen's points,
calibrated or not; the reference's raw points, which `PenScreenToRaw`
gives as 255 less x and some 255 less 0.73 y before and 256 less either
after a reset, PalmLoom does not keep. Network (`prefnetwork`) finds the Net library, reference 3, and on
launch asks `NetLibOpenIfCloseWait`, which answers `netErrNotOpen` with
the library never opened (`netopen`); its screen agrees. Its fields
take their text by `FldSetTextHandle`, then `FldRecalculateField`, which
for a field of one line does nothing and for one of more, not scrolled,
draws it when asked (`fieldrecalc`; scrolled, the reference moves the
insertion point to the first line shown, which is not modelled), and
`FldSendHeightChangeNotification`, which queues the height's event, the
lines times the font's line, in place of one that waits
(`fieldheight`). Its labels come from `SysCopyStringResource`, the
string and its nought (`copystring`). Leaving, it sets its settings:
`NetLibSettingSet` of 0, 9, 1 and 2, `NetLibIFSettingSet` of the PPP
interface's, `NetLibIFAttach` of it and the loopback, each answering
nought (`netsettings`). The reference's library keeps them in Net Prefs,
five records, one added the first time each group is set; what they
hold does not read through the Memory Manager, and PalmLoom keeps
nothing of them (`oracle/gaps.toml`). `prefclock` sets the
time and the date in the General panel's own dialogs, which needed
nothing new; `prefautooff` changes its Auto-off, which `PrefSetPreference`
keeps, the system preferences' byte 8 with it, and `SysSetAutoOffTime`
answers the seconds before (`prefset`). `maildelete` and `mailfile`
delete a message in Mail, show the Deleted folder and purge it, and file
one, moving it out of the inbox: both agree with nothing new, MailDB after
included -- the purged message left a deleted header, the filed one in
category 3. `prefformatset` changes the Formats panel's time, date and
number formats and the week's first day; `prefset` measures each as
`PrefSetPreference` keeps it, choice n being byte n+1 of the system's
preferences, D/M/Y setting the long date format too. `SelectDay` and
`SelectTime` lay out by the week's first day and the time format:
`prefmonday` measures the calendar with weeks beginning on Monday, its
columns and taps moved, and `prefhours` the time dialog in 24 hours, its
hours as they are with no P at noon; other formats are refused, not
measured. `prefbuttonset` gives the Date Book's button to HotSync: the
panel keeps it as `PrefSetPreference` of the button's choice, which
`prefset` measures for each of the choices 20 to 26, none of them of the
eighteen bytes, and shows it so when launched again. The host now presses
the hard buttons (`button`, `press N after D`, MS, in
`oracle/host/record.lua`), and `buttonpress` presses the first: its key,
`vchrHard1` with the command modifier, comes as it goes down and again
as it is let go, the second with auto-repeat's too, and the first too
where the button pressed last was this one; `SysHandleEvent` leaves it
to the program whose button it is, and otherwise asks the program to
stop, for each of the two. Where the system then goes is not measured.
The scroll button's halves come likewise, `vchrPageUp` and
`vchrPageDown`, left to the program. Buttons 2 to 4 cannot be measured
so: in MAME each stops the machine in its debugger. `memopage` pages
Memo Pad with the scroll button: its list, and a memo of thirty lines,
past its end to the next memo and back. `FldScrollField` turned out to
stop at the last full page, but for a single line, which goes on until
the top line is the text's end (`fieldscroll`); `FldSetScrollPosition`
stops there too, and draws the field again where `FldSetTextHandle`
has given it text, the line the same. `addrpage` and `todopage` page the
Address Book's list and an address's view, and the To Do List, with the
scroll button: they agreed as they were, their paging their own; so did
`datepage`, the Date Book's day, week and month views, each press two
days, weeks or months, a step for each of its keys. `addreditpage` pages
the Address Book's edit view, its last name's field with the focus: the
page turns, and the focus goes, keys typed after it going nowhere.
`addrlookup` types into the list's Look Up: z selects Zeta 01, "eta 1"
scrolls to Zeta 10, and x, matching nothing, is taken back with
`FldDelete` and the field given the `fldChangedEvent` after, which
`fldchanged` measures `FldHandleEvent` not handling, nothing changed.
`fieldscroll` measures `insPtVisible` with the focus: set exactly when the
insertion point's line is shown, after scrolling, typing or text given;
a key typed scrolls back to the insertion point. `FldSetTextHandle`
clears the dirty attribute. The To Do List's note seemed to take a key
typed with its insertion point out of sight without scrolling to it,
which no field the probe made does. It does scroll: `todonotekey` shows
the key never reached it. The host queues keys as the program next
calls `EvtGetEvent` or `InsPtCheckBlink`; with the insertion point out
of sight nothing blinks, and To Do, waiting for ever, takes the key
only as the next event wakes it, here the scroll button, which then
finds nothing more to scroll. The cases tried on the way, text given
before the form is drawn, from a record, with `autoShift`, after
`FldSetFont`, each scrolling, show that a form's field is not `visible`
until drawn, that `FldSetFont` sets `insPtVisible` and `FldSetText`
clears it, and that the attribute keeps what it was as the focus goes.
`expensepage` pages Expense's list of twenty items with the scroll button,
down to its end and back. Its amounts' gray lines, drawn by
`WinDrawGrayLine` on odd rows, showed that a gray row has its dots on
even columns and a gray column on even rows, whatever the other; only a
slope keeps the dots where column and row add to an even number.
`mailpage` pages Mail's Inbox of twenty-one messages the same way, and
`mailreadpage` the welcome message in Mail's message view; both agree as
they stand, and so does `mailreadfont`, the message view's menus and
its Font, the message laid out again in bold. `maildraft` writes a new
message, opens To's own view and its Lookup, and keeps the message as a
draft, then edits it again: Done from To's view wanted
`FldSetInsertionPoint`, which `fldinsertion` measures beside
`FldSetInsPtPosition`: the point put as given, past the text's end too,
not scrolled to, the selection made empty there. The Launcher, run as a program, asks `SysBatteryInfo` first:
`battery` measures it, 3.26 volts and full. Then it sorts its programs
with `SysQSort`, all of one category: `qsortties` shows the ROM's
`SysQSort` is no quicksort but a stable binary insertion sort, and
records every comparison it makes, which PalmLoom now makes too. 
`launcher` runs the Launcher to its screen, its menu, and its stopping.
`DmGet1Resource` looks in the database opened last, as the Launcher reads
each program's name and icon; the probe's own database is the probe's
whatever program runs, and among the Launcher's. Its battery gauge drew
what the emulator's battery reads once it is first read, 125 ticks or so
into a probe: `battery` measures both. A program waiting in `EvtGetEvent`
with a timeout now has the taps asked for and the pen's lifting when
they come, and the Calculator's button stops the program running as
Applications' does. The Launcher's Info dialog walks the database
directory: `dbdirectory` measures it, the ROM's databases first in its
own order, their sizes by `DmDatabaseSize`, the card's and the heaps'
sizes; `dbsize` the sizes of databases in RAM, each record twenty bytes
more than its contents. The dialog's free memory is the reference's
storage heap's, which PalmLoom's does not hold the same of, so the dialog
waits. It lists the databases in RAM, which the reset makes before
anything runs: `ramcontents` measures the programs', AddressDB,
LauncherDB, MemoDB, ToDoDB, MailDB and NetworkDB, made from the ROM's
programs' default images in the ROM's order, programs before panels,
with the images' attributes and dates but modified then; the Network
panel changes NetworkDB once more. PalmLoom now makes them so at its
start, where it made each when first asked for, and every case agrees
as before. `ramsystem` measures the system's, made around them: Unsaved
Preferences and Saved Preferences first, their resources' bytes those
of the reset; Graffiti ShortCuts, the System's default image with the
three stamp shortcuts added to its table, a change for each, and kept
open; Net Prefs, empty; and, after `NetworkDB`, System MIDI Sounds,
version one and fifteen changes. PalmLoom makes them all so, with
`DmNumResources`, `DmResourceInfo` and `DmGetResourceIndex` of a database
of resources in RAM, and `DmDatabaseSize` of one, as `dbsize` measured
the probe's own. `prefsysdb` sets the system's preferences: each change
is written at once over Saved Preferences' `psys` 0, whose first
eighteen bytes are those `PrefGetPreferences` gives, in place, no change
counted; Unsaved Preferences is left. PalmLoom does that too.
`prefsysdb2` sets the rest: the first hard button's program is written
over that resource's bytes 28 to 31, and the system's volume over 62 and
63 with its level at 9; `SndSetDefaultVolume` and `SysSetAutoOffTime`
change neither database. PalmLoom writes the hard buttons' and volumes'
slots so, the others' placed where the reset's values lie. A password
adds a resource of 32 bytes made of it to Unsaved Preferences, which
PalmLoom does not make, so a preferences' database opened after one is
set still stops. `ramheaps` measures the storage
heap's free bytes as a probe starts, the same on both ROMs: PalmLoom's
chunks, less the probe's own database by its size, one for one as a
copy of the probe a thousand bytes bigger shows, less 1,120 bytes of the
reference's own, with a free run of 366 apart from the last. With them
and the databases, `launcherinfo` opens the Launcher's Info, "Free
Memory: 1939K of 1952K", and its Version and Records views, and every
screen agrees. The Version view asks `SysGetOSVersionString`, "v. 3.0" in
a new chunk each call (`osversion`), and `HwrGetROMToken`, which finds no
token on either ROM, the serial number's among them: -1 on card 0, -3
on another, the data and size nought (`romtoken`). `launcherdelete`
opens the App menu's Delete, its one row the probe, selects it and asks
Delete..., and every screen agrees: the dialog sets its scroll bar's
bounds (`FrmGetObjectBounds` and `FrmSetObjectBounds` of a scroll bar,
its bounds first). The silkscreen's Applications while its alert asks
leaves the alert there and the key gone, the Launcher's own key, where in
To Do's alert it ends it (`fontstop`); No and Done leave the Launcher in
the category it was. `launcherdeleteyes` answers Yes: the probe, which
runs, is not deleted, "Unable to delete", and every screen agrees. The
Launcher asks `DmDeleteDatabase`, which of the running probe's own
answers `dmErrDatabaseOpen` and leaves it, found still by its name
(`deleteself`); then it opens each preferences' database by
`PrefOpenPreferenceDB`, read and write, for the program's preferences by
`DmFindResourceType`: Unsaved Preferences has `memo` at 3, `memo` 65533
by `DmFindResource` there too, Saved Preferences none (`prefdbopen`).
Opened twice at once, the debug ROM stops. `launcherdeleteother` makes a
program's database first, "Victim", of resources and none in it: Delete
lists it by its database's name, `DmGet1Resource` of its name resource
nil there, Yes deletes it, the free memory a K more, and every screen
agrees. `dbheap` measures what a program's database takes of the storage
heap: 92 bytes made, of resources or records, its 84 and a chunk's 8; a
record of 10 bytes 26 more; all of it given back deleted. PalmLoom counts
them so. Where the reference puts each chunk, and so its largest free
run once a program makes one, PalmLoom does not model; and with the
records' database deleted before the resources' one made before it, the
reference has 4 bytes fewer free until that one goes too (`oracle/gaps.toml`). The Info
list's scroll bar took no tap on the reference, before the host's fix
of the pen (Phase 5); the scroll button pages it (`launcherscroll`). Paged to the
probe's own row, which has no version resource, the Launcher reads the
version from the database's header, its ID locked by
`MemLocalIDToLockedPtr`: the header, open, its version 1 (`dbheader`). The emulator
has no battery: a read of it is answered with what the pen's ADC left,
2.24 volts and 19 percent after the pen, 3.27 and full after a read with
no pen since. It is read first some 136 ticks after the start, or just
after the pen is first lifted, then 500 ticks after each read, or 501
after the pen is lifted if it was down before then (`batteryagain`,
waiting in `SysTaskDelay`, which PalmLoom now passes; `batterypen`); the
Launcher's gauge, a fifth full before, is full after
(`launcherbattery`), as PalmLoom's now is. `launcherprefs` goes on through the Launcher's categories, its
Preferences and its list view, all of which agree with two changes: the
Applications button is the Launcher's own key while it runs, its next
category, and `CategoryCreateList` makes its list as tall as its items
when asked to. The emulator's battery does not read steadily: 3.27 volts
and full on a probe left alone some ten seconds in, less after taps. Its
gauge drawn again then is not what PalmLoom draws, so the probe's taps
come close together. `launchercat` puts the probe in Games with the
Launcher's Category dialog and shows Games: the dialog's table
unhighlights its trigger's item with `TblUnhighlightSelection` before its
list pops up. The Launcher works out the free memory for each of its
dialogs, with `MemNumRAMHeaps` and `MemHeapFreeBytes`: PalmLoom answers
its own storage heap's, made as big as the reference's, not the
reference's bytes. The Launcher's Delete shows them and waits with Info.
The reference shows "Please wait" for more than 400 ticks while the
Launcher makes its Category dialog; PalmLoom takes no time.
`hotsync` runs HotSync to its screen, its Options menu and its Conduit
Setup. On the way it makes a resource semaphore (`semaphore`) and loads
its transport, the PADHTAL Library, from the ROM, which `htal` measures:
`SysLibLoad` now runs a library's own install code, and a library's
traps go through its dispatch table to its code. HotSync asks the
Desktop Link Manager whether LAN sync is on, for the last sync's
details and for its conduits' filter table, none on a device never
synced; it moves its objects with `FrmSetObjectPosition` and shows
"Enter phone #" with `CtlSetUsable`, which makes a control usable though
it does not make one not. A chunk of no bytes is nil (`memzero`), as
for the empty filter table. `SysCreateDataBaseList` not looked up, of
HotSync's one transport, agrees; of the eight panels it gives an order
not yet understood. `hotsyncmodem`, `hotsyncabout` and `hotsynclog` go
through the rest of HotSync: Modem Setup switches to the Modem panel
with `SysUIAppSwitch`, which asks HotSync to stop; the Calculator's
button ends a modal dialog as Applications' does; the Log and Phone
Setup agree as they stand, the latter pictured when the reference's
insertion point blinks off. `prefsound` changes the
General panel's sounds: it sets the default volumes with
`SndSetDefaultVolume`, which `SndGetDefaultVolume` gives back, and on
leaving the volumes' choices, each of which sets its level too -- off
for a volume of nought, the system preferences' bytes 9 to 11. `memoundo3` undoes a Paste over a
selection and a key typed over one, each taken out and what it replaced
put back; the menu opened again shows the item chosen last inverted. A
key typed while text is selected waits for the next event, there being no
insertion point to blink, so the probe taps nothing after it.
`memoundo4` pastes over a whole memo, a selection too long to keep for
Undo, and Memo Pad asks first with the System's alert, "This editing
operation cannot be undone": Cancel leaves the memo, OK pastes and leaves
nothing to undo. `pastelimit` measures how long is too long, with
`FldPaste` of its own: 99 characters are kept, 100 are asked about.
`keylimit` does the same with a key and a backspace through
`FldHandleEvent`, which ask alike, and `FldUndo` after, which puts back
what a short selection was. `tododue` gives the to-do a due date in Details,
shows due dates and categories, and changes both from the list's own
popups, the date by the System's Due Date; it agreed from the first.

`memoprefs` and `addrmenu` open Memo Pad's Preferences and About and the
Address Book's Edit and Options menus, which agree with nothing new but
Undo of a field never changed, which does nothing. `memosort` adds memos
sorted alphabetically, Apple first and Zebra last, then by hand, Mango
last; it agrees with nothing new. `addrprefs` goes on
into the Address Book's Font, Preferences and Rename Custom Fields
dialogs; its Preferences sort the records again with `DmQuickSort`,
which on Palm OS 3.0 is, `quicksort` measures, the insertion sort with
its ties taken otherwise. `expensesort` sorts Expense's list by type
from its Show Options: the sort puts the modification number up by one
for each record it moves, as `sortmod` measures for both sorts.
`quicksort2` sorts 11 to 93 records: up to twelve the insertion sort
again, past twelve a true quicksort. Its pivot is the median of three
records about the middle, `(n / 16) | 1` apart, exchanged with the
first; two searches from the ends exchange records until they cross.
The pivot then goes to the last record found below either by an
exchange, where more than a quarter of the records were exchanged or
that is where it came from, or by a move to just before it, the
records between shifting up one; which of the two it does took 120
sorts of thirteen, each watched from inside the comparator, to settle.
The smaller part is sorted first, and every exchange or move counts a
change, the median's own exchange included. `sortgone` sorts both ways
with records deleted and archived at the start, the middle and the end:
any record marked deleted is, to both sorts, greater than every other
and equal to another so marked, the comparator never called for it, so
the sorts carry such records to the end as their own steps move them,
in whatever order those leave them. `sortdeleted2` finishes
`DmFindSortPosition` among deleted records: a deleted record ends a run
of records equal to the one sought, and is the place; greater than the
record below a deleted middle, the place is just past it whatever is
after; and the walk down from a deleted middle never goes below the
search's low, ending there with nothing asked.

Programs of others' were first tried here: nineteen freeware games of
the day that draw in black and white on Palm OS 3.0, installed on the
reference resource by resource and launched, and each run on PalmLoom
alone. Their first stops were calls no probe had asked: `sysrandom`
measures `SysRandom`, the old generator of seed times 0x015A4E35 plus
one, its bits 16 to 30 the number; `keyrates` the key rates the reset
leaves, 50, 12 and 200 ticks; `prefv10` Palm OS 1.0's preferences calls,
whose getter finds nothing on 3.0 whatever is set and whose setter keeps
them as the later call keeps saved ones; `gotoregs` what `FrmGotoForm`
leaves in D0, which Tank! takes for its own answer: 0. After them
JStones, Pikoban and Pilot Go draw their first screens as the reference
does, pixel for pixel.

`copyclip` copies from rectangles past their window's edges, before
them and from a source whose clip is set smaller: only what is within
the source's clip is copied, each pixel to its place, and the rest of
the destination is left as it was. `buttontop` draws buttons on a
titled form's first rows, as Reversi has its New Game: a button's label
is kept within it, so a font a row taller than the button leaves the
frame's top above it. Reversi then draws as the reference does.

Tank! does not yet: it divides by the ticks passed between its frames,
and PalmLoom's ticks pass only while a program waits, so none have, and
the division by nought sends it to address 0. It waits on the clock
that counts the device's time spent running.

`strprintf` measures `StrPrintF` and `StrVPrintF`, the arguments laid
out by the probe byte by byte: `%d` and `%i` widen a word with its sign,
`%u` without, and all print with a sign, so `%lu` of 0x80000000 is `-(`
as `StrIToA` has it; `%x` is eight capital digits at least, a word
widened with its sign; `%c` a word's low byte, `l` or not; flags `-`,
`0`, `+` and space and widths, `*` among them, but no precision; zeros
go before a sign, -42 in five being `00-42`. `strprintfodd`, on the
retail ROM alone since the debug ROM stops at them, has a letter that is
no conversion be itself, its width not kept and no argument taken, and a
`%` at the end end the text. SFCave then draws as the reference does.
`fontdefine` defines a font of the probe's own: its widths are its own
table's, a character it has not its missing glyph's, its metrics its
header's, `FntGetFontPtr` the program's pointer, and text drawn in it is
as wide as its table says or its glyphs are, the less. iRogue then plays:
its first message is bold on the reference only because the font it
draws in is a stack byte it never set, when the default font's feature,
Palm OS 3.5's, is not found.

`memsemaphore` has `MemSemaphoreReserve` and `MemSemaphoreRelease`
answer nought, nested or not, and a record written directly while
reserved keep what was written, no modification counted. `lcdaddress`
reads the display controller's screen start address, LSSA, which is the
display's bits; PalmLoom's bus answers it. MineSweeper reads the
controller's other registers after it, to change the screen's depth,
which PalmLoom does not model. `snddocmd` has a tone hold its program as
long as it sounds, in ticks rounded up, waited for or not, and one of no
pitch, no length or loudness below 2 take no time; Invaders then plays.
`menuinit` has `MenuInit` load a menu as a form's is, not made active,
and `MenuHandleEvent` handle a menu given it; Daleks keeps its own so.
`ctlshow` has `CtlShowControl` and `CtlHideControl` draw and erase at
once, drawn form or not, and `CtlSetUsable` set the usable bit alone, a
form drawn passing over a control not usable; Patience hides its Cancel
so. `keyrates` reads and sets the rates without the queue-ahead flag, its
pointer nil, as PAC does: the flag is passed over. `handlernil` has
`FrmSetEventHandler` given a nil form write the handler where a form's
field would be from nought, on the retail ROM, which Patience does before
its New Game dialog. PAC and Patience then draw as the reference does.

`dynheap` and `dynheap2` measure the dynamic heap as a program finds it
first thing, as Pocket Life asks: its free bytes are 73,474 less its
globals' chunk, eight bytes more than they; its largest run 69,670,
less the chunk where it does not fit a run before it (between 2,308 and
4,308 bytes). Later, the heap is not modelled. `MemHeapCompact` answers
nought for each heap; the reference moves an unlocked handle, which
PalmLoom does not, its addresses never the reference's. Pocket Life then
draws as the reference does. Galax's globals are packed with the four
patterns of eight bytes, unpacked as prc-tools documents them, since
prc-tools never packs so and no probe can; `dmsearch` has
`DmSearchResource` find a resource by handle or by type and ID, the
program's first, then the system's. Galax then waits on `TimGetTicks`,
for the running clock Tank! wants. `syslib` has Sony's two libraries and
a game pad's driver not found, by name or loaded by type and creator, as
Lode Runner asks; it then reaches its welcome. The reference shows it
doubled, which is not understood yet.

`cpuspeed` times loops of known clocks against the ticks: some 164,650 of the
68000's clocks are a tick of the program's own time (from 164,306 to
164,776 fit; the processor's 16.58 MHz less the tick interrupt's own
time), RAM and ROM read with no wait. PalmLoom's ticks now pass as the
program's clocks are spent, and still jump while it waits; the system's
calls take no clocks here, which they do on the reference. Only `taps`
moved: its repeating button was lifted on the very tick a repeat was due,
and is held 40 ms longer, midway. Tank! then plays. Galax, with
`MemHandleSize` of a resource's handle its bytes (`dmsearch`), draws its
title and reads timer 2's counter, a register of the DragonBall's, which
PalmLoom does not model.

`trapcost` and `trapcost2` time many calls of the system's against the
ticks, at two sizes or three, and PalmLoom now charges those calls their
clocks (`engine/cost.rs`): `TimGetTicks` 250, `SysRandom` 669, `StrLen`
264 and 22 a character, `StrCopy` 381 and 30 a character, `MemSet` 773
and 7.6 a byte, `MemMove` 539 and 16 a byte, `FntCharsWidth` 498 and 188
a character, `WinDrawChars` some 9,200 for one and 5,440 a character more
(both read out since), `WinEraseRectangle` 5,436 and a row 176 and 1.06 a
column. A draw of seven characters takes a quarter of a tick.
`trapcost3` adds `WinCopyRectangle` (8,564, a row 118 and 12.4 a byte, a
shifted copy 322 a row more), `WinFillRectangle` (6,752, a row 486 and
1.24 a column), `WinDrawLine` (4,612, a pixel 2.6 across, 44 down, 896
aslant), `WinDrawBitmap` (12,242, a row 265 and 51 a byte), a handle
locked and unlocked (9,553) and 64 bytes taken and freed (13,670);
`trapcost4` the event loop's: `EvtGetPen` 44,411, for it reads the
digitizer, an event queued and taken back 6,423, `FrmGetObjectIndex`
3,566 and a few of some hundreds. `EvtGetPen` had passed a whole tick
each time it was asked with the pen down, standing for time that then
did not pass; it now costs what it does. A repeating button's first
repeat is timed from when its enter event is made, as the pen going down
is handled: `tapsrepeat` read it from the enter event's dispatch, and
the probe's own recording between the two crossed a tick on the device
in one hold and not another; it now reads it to a tick, and the later
repeats from the first. `trapcost5` adds `FrmDrawForm` (72,468 for a
form of a title alone, 93,056 a button more: other objects not measured),
`DmNumRecords` 264, `DmQueryRecord` 2,026, `DmWrite` 5,591 and 16 a byte,
a record got and released 10,211, and a resource of the system's got and
released 30,140. The other calls still cost nothing.

Galax reads timer 2's counter, and MineSweeper sets the LCD controller to
two bits a pixel itself. `timer2` reads the timers' registers: on the
reference both counters read 0 and never move, which is MAME's (it does
not count them between expiries), and PalmLoom answers the same.
`lcdregs` and `lcdgray` read the LCD controller's registers, as Palm OS
leaves them, as written and as `ScrDisplayMode` sets them, and PalmLoom
keeps them so. With `DmResetRecordStates` (`dmresetstates`), Galax,
MineSweeper and Lode Runner's welcome then draw as the reference does.
MAME shows a two-bit screen as one bit a pixel, twice as wide: Lode
Runner's "doubled" welcome was that. Programs cannot see it, so PalmLoom
does not do it; a game's screen is held to the reference's as MAME shows
it.

`launchticks` reads the ticks and seconds a program sees first thing: on
the release ROM tick 968 and 2:02:21 am on 1998's first day, the debug
ROM's eight ticks later. `launchticks2` and `launchticks3` show the host's
installing the program counted in them, a tick each 10,013 bytes (16
clocks a byte, as `MemMove` copies). PalmLoom now launches a program at
that tick and that time, where it had started both at nothing; the
battery's first read is then the same tick on both ROMs, 1,108, where it
had been two apart. Bridge and Daleks seed their deals from the ticks
partway through their start-up and still deal otherwise: they were
installed on the reference by a scratch installer, not as a probe is,
which a corpus of games will need first. Only `events` moved: its nil event of no
timeout took no tick or one as the probe's own time fell, and it now
starts on a tick's edge.

**The corpus begins.** Nineteen games of the Internet Archive's Palm
collection that run on Palm OS 3.0 in black and white are program cases
(`oracle/probes/corpus`, `corpus/README.md`): each fetched from its
published copy and held to its SHA-256, its first screen pictured ten
seconds after it is launched. retroracle gained program cases for them:
a program as media, the files it comes with, a timeline the host plays.
`DmCreateDatabaseFromImage` takes no program over 64 KB, so on
`iii-30-install` the host installs each a resource or a record at a time
through the ROM's own calls (`host/install.lua`), and tells the tick it
launches it at: installing takes as long as what is installed, each
resource more than the last, which the host's installer, not the OS, is
to blame for, so a replay launches from that tick. `launchinstall`,
`launchinstall2` and `launchinstall3` measure what follows, the OS's
launch, 11 ticks to 154 resources, 12 to 354, 13 at 404; and that the
clock was set as the system started and goes on with the ticks, where
PalmLoom had given every program 2:02:21. PalmLoom installs the files,
plays the timeline and pictures the screen where the LCD controller's
start address says, as the host does (MineSweeper moves it). Thirteen of
the nineteen first screens are the reference's: Galax, iLarn, JStones,
Pocket Life, Lode Runner, MineSweeper, PAC, Patience, Pikoban, Pilot Go,
Reversi, SFCave and SubSub. Bridge, Daleks and FreeCell deal otherwise,
Invaders and Tank! animate otherwise, their start-up and frames taking
other ticks while most of the system's calls cost no clocks here; iRogue
deals its dungeon otherwise and takes its font from a stack word it never
sets. Each is a gap that says so.

Then the start-up's calls were lined up, call by call, with the
reference's: the host's trace now tells each call's emulated time and
its first argument, and PalmLoom's its tick. `trapcost6` charges
`MemPtrNew` more for each chunk not yet freed, as a game's start-up
makes dozens; `trapcost7` off-screen windows; `trapcost8` bitmaps
compressed by rows, twice a plain one's cost, which FreeCell draws as it
starts. The trace showed what no loop had: a search of the program's
own resources costs 390 clocks a resource passed, so `DmGetResource` of
the system's, `PrefGetAppPreferencesV10` and `SysAppStartup`'s three
searches for `code` and `data` cost more in a program of 81 resources
(Bridge) than in a probe of 4; and `SysAppStartup` 7.47 clocks a byte of
globals (`launchinstall4`). A launch's clocks into its tick are now kept,
not dropped. FreeCell's deal is the reference's. `randomcreate` found
that `DmCreateDatabase` draws one of `SysRandom`'s numbers, as Daleks
draws its own; `graylines` that a gray column's dots are where x and y
add to an even number, not on even rows: Daleks' border at x 159 had
them on the wrong rows, and is now the reference's. Fifteen of nineteen
first screens agree. Bridge makes every call the reference makes, with
the same arguments and the same seed, and deals the same cards, but
another player deals: from no call either side traces, likely memory it
never sets. (Later found otherwise: the dealer's line has a tab in it,
which ours drew 2 pixels wide where a field's runs to its stop; with
`keyboardlayouts`' tab stops Bridge's first screen agrees.)

Invaders and Tank! were lined up the same way. `EvtGetEvent`'s timeout
ends on a tick's edge, counted from the tick it reads some 13,700 clocks
into the call, so a call in a tick's last twelfth waits a tick more; and
the program goes on 5,800 clocks past the edge (Invaders' 321 waits,
traced): PalmLoom had ended each wait the timeout's ticks after the
call. `trapcost9` found that `WinCopyRectangle` pays only for what lies
within its source window, Tank! copying 176 square from windows of 16,
and charges `FtrGet`, `PrefGetPreference`, `PrefSetAppPreferencesV10`
and opening a database; `trapcost10` that a bitmap at column 0 costs
half what it does elsewhere, and `DmReleaseResource` nothing. Invaders'
calls now each take the reference's time, but its launch starts it 0.12
of a tick late: the OS's launch before `SysAppStartup` differs from
program to program in a way neither its size, its resources nor its code
explain, and that much puts its first wait the other side of a tick.

The launch's time is two looks into the program, traced in four: for
its `pref` 0 and then its `code` 1, each walking its resources at 391
clocks apiece, through all of them where it holds no `pref` 0; and
`SysAppStartup` walks them all once more, with `code` 0 and `data` 0.
PalmLoom had spread a fitted 823 a resource over the launch. Invaders now
starts within 0.008 of a tick of the reference, and `EvtGetEvent`'s
reading of the ticks, from 321 waits, is 8,150 clocks into the call, not
13,700. It keeps in step for 500 frames, then parts where its shifted
copies cost a little less than the reference's: `trapcost12` finds no
cost of a few terms that fits every copy measured.

`trapcost13` and `trapcost14` show why: the device's copy goes by the
16-bit words its destination spans, not the bytes PalmLoom counted, and
costs more to or from any row but 0. No cost of a few terms fitted all
56 copies, so the copy is now read out instead. A trace by instruction,
with the data registers (`PALMLOOM_INSTRUCTIONS` takes `registers` and
more than one window), and a count of each instruction's 68000 clocks
that matches the device's traces to the clock, follow
`WinCopyRectangle` through its clipping into `ScrCopyRectangle`, its
setup's multiplies (38 and 2 a bit set of the multiplier), the way it
goes (forward, after the source, or backward within it, by where the
first words lie: the display's bits lie above a window's off the
screen), and its eight inner routines, each mode's middle words its
own. `engine/copy_clocks.rs` gives each copy its clocks from that, and
agrees with all 87 shapes traced in `trapcost3`, 9, 12, 13, 14 and 24.
The traces showed one thing more: every 500 ticks the system's interrupt
takes some 60,000 clocks of a tick, which the costs fitted before had
taken into themselves; they are refitted without it. What was left of
the copies was the tick itself: 64 loops of calls read out, copies and
text, each ran some 0.035% longer on the device than here, and
PalmLoom's tick is now 164,636 of the program's clocks, not 164,700,
which `trapcost`'s longest loops, of over a thousand ticks, settle.

The save behind a form is read out the same way (`engine/save_clocks.rs`).
`WinSaveBits` makes a window that keeps its bits compressed and copies
the display into it; the copy shifts each line into a buffer of the
window's words and compresses it against the line before with
`ScrCompressScanLine`, 128 clocks a byte, 14 more for one that differs,
until it gives up and copies the bits as they are, as any copy.
`WinRestoreBits` decompresses a line at a time. Sixteen traces of
`trapcost18` and nine of `savebeyond` hold every routine's path to the
clock, and what is the calls' own, the windows made and deleted, the
same to within 8 clocks in each. All of `trapcost18`'s 54 records now
agree, and 78 of `savebeyond`'s 79: the last turns on the bytes a line's
buffer keeps from the heap past the width, which PalmLoom does not hold.

`WinDrawChars` is read out too (`engine/text_clocks.rs`): it measures the
text with `FntCharsWidth`, 188 a character, tries it against each edge of
the clip, drops the characters wholly past either side one at a time, and
copies each glyph left from the font's bits with the copy's own routines,
so that what a character costs turns on where in the display's words it
lands. The calls traced in `trapcost2` and `trapcost11` agree to
the clock, and `trapcost25`'s, of characters the font has not and text
cut at its left, top or bottom, in every tick. `textedge` measures what
the reading showed: text that passes an edge of the clip and shows one
column or row of itself, at the clip's own edge, is not drawn at all.
Then what the calls real programs make cost: 72 of the corpus traced on
the reference and here, lined up call by call, and some forty calls
charged by what the differences turn on, records held, objects or
resources passed, a field's lines (oracle/README.md). Tank!, which had
agreed by errors that cancelled, keeps within 0.2 of a tick for its first
820 calls and then parts by a tick; HotSync's log is in the insertion
point's other phase. `FrmDrawForm` is charged by its objects, 650 of them
timed apart in the traces, and controls drawn alone as in a form. The
launch is charged for unpacking a program's initial data, some 30 clocks
a byte, and 77 programs traced then make their first call within 0.02 of
a tick of the device's; Sigma's dice are the device's. Probes start where
in their tick the device's do, and finding and launching a program of the
ROM is charged for.

Six of the games now go a step past their first screen: a tap on a
dialog's button, a stone, a move, cells and Step, and a picture after.
Pikoban, Pilot Go, Reversi, Pocket Life and Patience agree. Patience
seeds its deal from the ticks its dialog closes at, which showed that
the device takes a tap's first point 9.27 ticks after the host presses
and its lifting 5 or 6 after the host lifts (traced in four games);
JStones from the clock, which showed the clock turns 27 ticks before
the hundreds (`secondturn`). JStones then compares its numbers with a
table it never set, on its stack, and lays its board out otherwise: a
gap, like iRogue's.

Seven more games tap: Daleks, Free Cell, SubSub and SFCave agree after.
PAC spins in a loop of nil events, which showed what those calls cost
(`trapcost15`), that a nil SysHandleEvent costs five times as much from
tick 1,583 until the pen first goes down (traced in PAC, and a scout),
and what small bitmaps cost (`trapcost16`); its loop keeps the device's
pace to within a tick and a half over eleven seconds, but its game is
pictured some ticks apart, a gap. A wait that the pen's lifting ends now
gives the pen-up, not a nil event, and a tap whose time has come is down
for a program that reads the pen itself, as Galax does with
PenGetRawPen (`penraw`). Galax then takes an interrupt vector and reads
the DragonBall's registers itself, and MineSweeper's top-right counter
differs by a few pixels with every call alike: gaps.

More games, and memory laid out as the device's: Decider keeps its form's
pointer in sixteen bits, which works only because the device's dynamic
heap is low. `heapplace` measures where things are: the dynamic heap at
0x1480, after the trap table, to 0x18000; the storage heap at 0x1001810E,
in the card's addresses, its RAM the rest of the two megabytes; the ROM's
heap at 0x10C08212; handles with their top bit set; a program's forms
among its chunks by handle, from the heap's bottom; its globals and stack
fixed chunks from the top. PalmLoom now lays its heaps out so, `MemHeapPtr`
answering, its own workings' chunks in the card's addresses past the
storage heap it models; where each chunk falls is not the device's, as
the device's heap holds the system's own chunks: a gap. Decider now draws
as the device does (`corpus/decider`). A form's bitmap and gadget have
bounds (`objbounds`), as Plumb asks; a program's resources count their
locks (`reslocks`), as Solitaire's start-up asks before it relocates its
jump table. The system relocates a program's `data` 0 as it unpacks it,
by A5 and by code 1, as Solitaire's start-up leaves it to: its calls into
its first code segment now land. `WinSetActiveWindow` changes nothing
until the next events, a window exit and enter, the enter making the
window active and the one drawn in; the window already active, an enter
alone (`winactive`). Solitaire then draws as the device does
(`corpus/solitaire`).

Twenty-one more games from the same collection, their first screens
recorded: twenty were the device's at once. RollEm's differed in its
popup triggers alone, of the large font, their arrows two rows high: a
trigger's arrow is centered in its bounds, (height - 3) / 2 below their
top, whatever its font, as `popuparrow` measures of the four text fonts
in heights 9 to 22; the label's centering was right.

Cannon calls the Palm OS 1.0 floating point calls, `FplInit` and the
rest, kept in 3.0 for old programs. Their rounding is their own, and
measuring alone did not find it: a product of 16-bit partial products,
each rounded, begun again with halved mantissas when its middle
overflows; operands aligned by truncating; a quotient of halved
mantissas; a float made a long rounded only within 16 bits of the
point, all normalized mantissas rounding up at 16, through a mask made
in 16 bits and widened with its sign. So the routines were read out of
the ROM (+$1598A to +$16630), and `fpl` confirms the reading in every
one of its 708 records, of 48 pairs of operands and the edges: two
negatives' quotient negative, a difference with a subtrahend more than
31 places greater the subtrahend unturned. `FplInit` allocates its
table of powers of ten again each time. Cannon then retitles its form
once drawn: `FrmSetTitle` erases the old tab and draws the new, as the
form would be drawn with it (`settitle`), and its first screen is the
device's (`corpus/cannon`).

Neko draws its cat a frame each 48 ticks, waiting in `EvtGetEvent` for
the rest. Its picture was a frame late: a picture whose time came while
a program waited was taken at its next call, after the next frame was
drawn. It is taken in the wait now, of the screen as it waits
(`corpus/neko`). So too MineSweeper's counter after its tap, a gap whose
cause was not found, is the device's now. And the Launcher run by
`launcherprefs`, pictured in its wait, showed ours 59 ticks early: the
probe sets the clock first, and `TimSetSeconds` launches every program
to tell it the time has changed, 58.9 ticks to the time it is and 59.0
to another (`trapcost17`), which ours had charged nothing.

Think About It! sets the DragonBall's PWM, its sound, itself, and clears
the UART's enable bit, already clear. `pwmregs` reads the PWM's registers
as Palm OS 3.0 leaves them and as Think writes them: its control reads
back as written, with bit 7 set after the PWM is enabled, the first time
it is read on the release ROM and again on the slower debug ROM, whose
PWM period has come round. PalmLoom keeps them so, and Think's first
screen is the device's (`corpus/think`).

Seventeen more games of the Internet Archive's join the corpus, fifteen
of their first screens the device's at once. The Mad Balloon showed that
a form saved behind costs the device its screen compressed a line at a
time, 4.8 ticks for the whole screen, and PalmLoom had charged nothing:
`trapcost18` measures `WinSaveBits` and `WinRestoreBits` across widths
and heights of screens that compress and that do not, and PalmLoom now
charges a save and a restore their lines and bytes, `FrmDrawForm`'s own
cost taken from it again. Patience showed the other side: a dialog's
drawing, charged, was counted again after the tap it waited for, and a
tap waited for now ends the waiting as a timed wait does. `TimGetSeconds`
costs 2,273 clocks (`trapcost19`). The Mad Balloon and Dali Clock still
differ, their own instructions spending a little less in PalmLoom than on
the device, frame after frame (`oracle/gaps.toml`).

PocketChess calls `EvtResetAutoOffTimer`, which answers nought
(`autooffreset`). Puzzle takes `DmNewHandle`'s handle from D0, where the
device leaves it as well as in A0 (`newhandle`), and enables its form's
window: `winenable` reads `windowFlags` as `WinEnableWindow` and
`WinDisableWindow` set and clear its bit 0x0800, and as making a form
active sets it. Both first screens are the device's.

Where a program goes on after it waits is measured now (`waitwake`):
`TimGetTicks` called until the tick turns says how far into the tick it
is. After `EvtGetEvent`'s time out the device goes on 7,056 clocks past
the tick's edge, after `SysTaskDelay` 4,600 to 5,822; PalmLoom went on
at 5,800 after either, and after `SysTaskDelay` at what it had spent
before. Dali Clock's frames keep within 0.04 of a tick of the device's
now, and still cross a tick's edge the other side at one frame.

Thirty-eight more games are in the corpus, and thirty-seven of their first
screens are the device's. DicePro sets no menu active with
`MenuSetActiveMenu` (`menusetactive`). PocketRace throws when
`DmGetLastErr` is not nought after a `DmGetResource` that finds, which
leaves it nought, as a `DmOpenDatabaseByTypeCreator` that finds does
(`lasterr`); and draws its scores in a table's custom items, which are
drawn with the font the item before left and are not erased first
(`tablecustom`). Space Trader loads its code segments from
`SysAppStartup`'s `codeH` (`appinfo`). BattleShip's alert ends with a
newline, which adds no line, and an alert is no higher than the screen
(`alerttrail`). Klondike seeds its deal after erasing two windows off the
screen, `WinEraseWindow` costing as `WinEraseRectangle` (`trapcost20`).
Maze Madness seeds its maze some ticks sooner than the device: what
`FrmInitForm` and `FrmDrawForm` cost by their objects is not measured.
MazeWars writes into the Data Manager's own structures of its database
open, which PalmLoom does not make, and is left out.

Flytrap asks `MemPtrRecoverHandle` of its song's resource locked, which
answers the resource's handle (`resrecover`); Knight runs to its first
screen and faults hours later. Both first screens are the device's.
Ultima I's bitmaps are Palm OS 3.5's, of eight bits, and the device ends
in a fatal exception: it is left out.

Maze Madness's first screen is the device's now. Its `FrmDrawForm` of a
form of 161 by 161 saves the screen behind it clipped to the screen,
160 by 160 (`savebeyond`), and the device's time in it is a sum of parts
a trace of the reference times one by one: the save, the erase of the
frame's rectangle, the frame's lines and corners, the title's bar and
characters, the help's "i", a label's characters. Saving bits, the ROM
compresses a line at a time only the lines on the screen, from whole
words of the display's bits, and gives up where two lines more could not
fit in the bits' own size, keeping them as they are; from above the
screen or left of it, it compresses none. Each save's and restore's
clocks, read from the traces, fitted the cost to within 4,800 a call;
`FrmInitForm` is 37,000; deleting a saved window 11,990.

Fifty games more are in the corpus, and all their first screens are the
device's; Part 1 quits at once on the device too and is left out. On
the way: the dynamic heap's free bytes now follow the reference's
allocator, four free runs found first thing, chunks not to move from the
top of the run that holds them and handles' from the bottom
(`dynheap3`, `dynheap4`), as ChessGenius asks after its first chunks.
Traps 0xA304 and 0xA33C, WinSetColors and SysGetAppInfo in later Palm
OS, are answered by the 3.0 ROM already (`traps35`), and the colours
change drawing: rectangles, lines and erasing in the gray nearest each
colour, one-bit bitmaps at two bits in the foreground and background
(`wincolors`), which ChessGenius's and Backgammon's boards are drawn
with. `WinGetFirstWindow` is the latest window made, and a program's
`FrmSetActiveForm` makes its window active only by the enter the next
`EvtGetEvent` gives (`winfirst`), as Pilot Worm waits on. A field drawn
again erases only its whole lines' rows (`drawover`, Sums's lines under
its fields); a labelled push button on is filled and its label inverted,
and nothing under a button is erased the first time it is drawn
(`drawover2`, Star Battle); `FrmSetControlGroupSelection` inverts a push
button; `GrfSetState` draws the state indicator (`grfdraw`, Flip Five);
and a drawn bitmap hidden is erased and left usable (`hidebitmap`,
Salvo).

Sixty-eight programs more are in the corpus, games and the shareware of
the day beside them, and sixty-two of their first screens are the
device's. On the way: `Crc16CalcBlock` is CRC-CCITT from the seed given;
`DmDeleteCategory` deletes each record of a category as `DmDeleteRecord`
would; `PrefOpenPreferenceDBV10` opens the Unsaved Preferences;
`LstEraseList` erases a list and its frame; `FldSetUsable` sets the bit
alone; `ErrExceptionList` answers where `ErrTry`'s list is kept (all
`traps36`); `ErrSetJump` keeps twelve longs, D3 to D7, its return, A2 to
A6 and the stack, and `ErrLongJump` and `ErrThrow` go back to them
(`errjump`), as P_Note's, ScratchPad's and the ToDo programs' `ErrTry`
does. `LstGetSelectionText` answers nil past a list's items, address 0
holds all ones, and `TblSetRowSelectable` sets a row's flag (`traps37`).
Buttons have bold and rectangle frames (`buttonframes`, DietLog's and
WeightLog's Register!); the program's own database comes after the
reset's in `DmGetNextDatabaseByTypeCreator`'s order (Database's list);
the first `DlkGetSyncInfo` adds the Desktop Link's `psys` 4 to the Unsaved
Preferences (`dlkprefs`, the `unsavedinstall` cases). A list of no items
no rows high draws nothing, of no rows its current row is inverted below
its frame, and `LstSetListChoices` of none selects none (`listzero`,
`listzero2`, LookAtMe and Learn Alpha). `TblRedrawTable` of a table not
shown draws nothing, and a check box item leaves the font as it was
(`tablecheck`, Mass Transit). A check box's mark is placed by its own
font's line, its label kept within its bounds (`checkshort`,
Palmtration). `DateToDays` past December reads months' starts from past
its table, as To Do PLUS's of no date does (`datetodays`), and
`DmCreateDatabase` dates the database now (`createdates`, Alog's check
of its own). Image Viewer patches `WinAddWindow`, which the system calls
itself, and stops; PilHack's dump of low memory, List's check box from a
buffer never set, BPM2Delay's countdown, DietLog's blinking insertion
point and Sort's switch to the Memo Pad are gaps.

Sixty-seven programs more are in the corpus, and sixty-three of their
first screens are the device's. On the way, from the ROM and probes:
`SysSetTrapAddress` of `WinAddWindow`, which the system's own windows
then call (`trappatch`, Image Viewer), and of `SysUIAppSwitch` and
`SysAppLauncherDialog`; `MemSetDebugMode`, `DmGetAppInfoID`,
`DmFindSortPositionV10`, `LstSetTopItem` and `FplAToF` (`traps38`);
`FplFToA`, `FplBase10Info` and `WinInitializeWindow` (`traps39`); the
local IDs of handles, records and pointers (`traps40`); and a heap's
table of handles grown by fifty when its pointers are all held, a chunk
of 206 bytes (`handletable`, Power Converter Pro). Read out of the ROM
and seen in the programs' screens: a single line's underline clipped to
its field (HMaki); a scroll bar's arrows and car sized by its width
(Diapason); a field's gray dots on the display's even columns, not the
window's (Palm Error); a popup trigger labelled when `FrmHandleEvent`
gets its `popSelectEvent`, as Morse Code queues its own; a control's
label centred by its font's ascent and descent, rounded toward nought
(TIPU); a field drawn the first time erasing nothing (PintCalc); a
control erased by its frame, and relabelled with only its bounds erased
(PIMC, Power Converter Pro); the form's window left the draw window by
`FrmDrawForm` (QMate); a list drawn over without erasing, and
`LstSetListChoices` erasing it; and a line clipped to its window before
it is drawn, as the ROM's Cohen-Sutherland does, dividing toward nought
(Memo Search). ExerLog's and Memo Search's blinking insertion points
are gaps.

A program `SysUIAppSwitch` names, one of the ROM's, now runs when the one
that asked returns, launched with the command given, the events left
behind dropped: Sort goes on to the Memo Pad, and Alarm Bee to
Preferences, which goes on to its General panel. On the way,
`DmGetResource` looks first in a database of resources in RAM opened
last, as `DmGet1Resource` does, then in the program's and the system's:
so Preferences finds the digitizer's calibration, `psys` 3, in the
unsaved preferences, and opens its last panel, not the Digitizer's. A
switch with a parameter block, or to a program not the ROM's, is not
measured.

The insertion point now blinks, as the ROM's `InsPt` routines have it,
read out: two columns wide and its line high, drawn over the bits it
saves, turned every 50 ticks by `EvtGetEvent` and `InsPtCheckBlink`,
and its blink begun again each time it is turned on. A field with the
focus puts it before the character it is at, a column left, in its
window. A field drawn, a menu, a popup list, an alert, a dialog and the
keyboard take it away while they show and put it back after; a form
erased, or made active with nothing focused, takes it away; a selection,
or its line scrolled out of sight, keeps it off. The system's own
dialogs wait in `EvtGetEvent` too, so it blinks under the keyboard,
whose opening (22 ticks), relabelling (7) and closing (some ticks, more
for each line of the field's) are charged as traced. The pen going down
in a field puts it there at once, so its blink is counted from the pen's
going down, not its lifting. A program's waits and the probes' pictures
see it as the reference's do: a picture's tick before or after a turn
decides whether it shows, and so DietLog's, ExerLog's and Memo Search's
first screens are the reference's now.

That made the host's timing matter to the tick. The host schedules
what a probe asks for from when its record is written, so PalmLoom now
reads each request as it is written, not at the next call that looks.
The reference sees a tap or a stroke ten ticks after it is asked for;
keys typed, at the next `EvtGetEvent` or `InsPtCheckBlink` after, so
they do not end a wait. `DmFindDatabase` is charged as `trapcost21`
times it: 303,000 clocks and 10,600 for each database the program has
made when it finds none, and 144,900 and 10,700 for each made before
when it finds one of them; `PrefGetPreferences` 306,300,
`PrefGetAppPreferences` finding none 339,300 and `CategoryInitialize`
148,200. `DmDeleteDatabase`'s fitted part falls by `DmFindDatabase`'s
own. Twenty-five pictures in twenty-one probes still catch the blink in
the other phase, PalmLoom's showing it a turn early or late, and are
gaps: what makes the reference's turn come other ticks before them (a
Graffiti stroke's recognition, the Phone Lookup's Address Book) is not
found yet.

Most of the blink's other phases were time PalmLoom did not spend.
`EvtGetPen` waits for an event, a tick at most: with nothing queued and
the pen up, each call lasts to the tick's end (read out, and traced in
`trapcost4`, whose own loop the reference's low battery key, queued 63
seconds after it boots, stops waiting; that battery check is not
modelled, and is a gap). A field's drawing costs as `trapcost22` times
it, by its lines and characters and more underlined; `FldInsert` draws
the field whole, `FldDelete` its line, or the lines after where a line
goes (`trapcost23`), and a paste then scrolls the field to its insertion
point a line at a time. A menu follows the pen until it is lifted before
it closes, and a tap is seen lifted four ticks sooner after it is seen
down than the host holds it. The pen held right of its line's text puts
the insertion point there again at each sample, so its blink begins as
it is lifted. Fourteen pictures in twelve probes still catch the blink
in the other phase.

`FldSetTextPtr` sets only the text and its length: a field of more
than one line keeps the lines it had, until `FldSetText`,
`FldSetTextHandle`, `FldSetFont` or `FldRecalculateField` drawing lays
it out again (`fieldtextptr`). A form drawn makes no lines for a field
with no text, so such a field is drawn empty, and its text height and
blank lines count every line; one laid out before draws the new text in
the old lines' lengths. Anything else such a field is asked is not
measured.

The storage heap's chunks are placed as the ROM's allocator places
them: a chunk takes the size asked and its header's 8, even, in the
first free run it fits (the last, for one not to move), and takes the
run whole where no more than 8 bytes would be left (read out). Chunks
of 2 and of 4 bytes made one after another as a probe starts map the
reference's free runs below its largest: 16, 10, 36, 30, 42, 10, 12, 20,
36 and 138 bytes, PalmLoom leaving them after the reset's databases
(`storageholes`), so a resource of 5 or 6 bytes takes 16 of them, as
`resedit` and `appprefsdb` measured. `MemChunkNew` makes chunks in the
dynamic and storage heaps. A database a program makes puts its header,
80 bytes and its list's entries, first-fit in those runs, and grows the
directory in place into the run of 42 by its entry of 4. A chunk
resized grows into the run after it, or moves to the first it fits,
and keeps what is over where fewer than 8 bytes, as a database deleted
leaves 4 of the directory's taken (read out; `storageholes`, `dbheap`).
The reset's own databases' headers are not placed.

Back to the ROM's programs: Graffiti's state indicator now shows the
punctuation shift (the symbol font's dot, 16) and caps lock (its arrow
over a line, 13) as a memo's writing turns them on, and erases them as
they go (`memoshift`). Under the shift, a digit is typed as it is and
the shift goes, and a tap trades the shift for the punctuation shift
(`memoshift2`); under caps lock, the punctuation shift is not measured.
The writing area's halves meet between x 89 and 90, and after the
punctuation shift a stroke in the numbers' half is a number, the shift
gone (`graffitimiddle`). A match of another program tapped in Find's
results asks the program that called Find to stop (`findother`); the
other program going to its match after is not measured. The writing
area's "abc" and "123" make their keys (`silkbuttons`), and "abc" opens
the System's keyboard, its letters drawn from the ROM's layouts and Done
closing it (`keyboard`); its letters, shift, cap, backspace and space
type as the device's (`keyboardtype`), as do its tab and return keys and
its "123" and "Int'l" layouts (`keyboardlayouts`); a field draws a tab to
its stop. "123" below the screen opens it on the numbers, and "abc" with
no field focused does nothing (`keyboardnumbers`). A layout's own push
button again, and switching under the shift or cap, are not yet
measured; taps on its field, title and empty space are
(`keyboardtaps`).

Seeded random runs of taps and strokes through the ROM's programs, on
ours alone, find stops a user can reach: the keyboard's field, and a
panic where the Calculator shortens its display's text itself under a
selection (`calcrandom`, recorded on the device). A stroke needs about a
second and a half before the next step, or the host's pen runs on from
the writing area into the screen, which the device takes as asking for
Graffiti's help. Of what they found, these are now measured: N's stroke
under the punctuation shift, "abc" under it, ClipboardGetItem with the
clipboard empty, PwdSet's other cases (`punctuationkeys`,
`clipboardempty`, `pwdset2`); a letter written with a menu open
(`menukey`); Graffiti written in a dialog, into its field
(`memocatwrite`), and while the keyboard is open, which does nothing
(`keyboardwrite`). The keyboard's help and its push buttons are measured too
(`keyboardhelp`, `keyboardswitch`); the Tips tapped and dragged over
elsewhere than Done (`tipstaps`), a drag in a dialog now followed as
one; and the keyboard's arrows, which the "control not a button" stop
was (`keyboardscroll`). A third batch of 216 runs, 187 to their end,
found the keyboard tapped outside its window and on its hidden arrows
(`keyboardedges`), a backspace and "abc" with a menu open (`menuback`),
and "abc" and "123" in a dialog (`dialogkeyboard`). Following one of
them on the device found more: the punctuation shift in the numbers'
half, and dropped as a field takes the focus (`graffitihalves`,
`addrpunct`); a table's selection let go of whenever the pen goes down
on it, which was the stop "a table's pen down while it edits with a
selection" (`addrlabeltap`); and a selection's highlight the standard
font's height from its row's top, whatever the row's height
(`tabletall`), or of its item's font when it has one, a label drawn in
the standard font all the same (`tablefonts`), with every usable row
drawn, past the table's foot too (`tablepartial`); and the keyboard's
shift and cap keys together (`keyboardshiftcap`); and the keyboard
tapped at the display's sides, a pixel left of its window its row's
first key (`keyboardsides`). A fourth batch of 216, 184 to their end,
found items of other fonts and rows past a table's foot (`tablefonts`,
`tablepartial`), Graffiti in a dialog with no field, dropped
(`memodetailswrite`), the keyboard tapped by its corners, and Memo Pad's
Beam Memo: with no infrared hardware, ExgPut's alert and 0x1502, and
ExgDisconnect's asking whether to turn receiving on (`exgput`,
`memobeam`). A fifth batch of 216, 199 to their end, found "abc" and
"123" written in a dialog with no field, dropped (`memodetailswrite`);
and, followed on the device, a popup list left open as the pen writes,
what is written dropped (`popupwrite`), and a table's item tapped below
its highlight ignored, the selection before kept (`tablelabeltap`). A
sixth batch of 216, 201 to their end, found "abc" written over a popup
list, which closes it (`popupwrite`), and the keyboard's title tapped
beside its "i", whose place answers a row deeper than a form's
(`keyboardhelpedge`). Runs of 120 steps, with more strokes, found a t
and an e drawn otherwise (`graffitistrokes`), "123" over a popup list
(`popupwrite`), CategorySetName (`categorysetname`), and the keyboard's
arrows gray and held (`keyboardarrows`). The command stroke, followed
on the device, shows "Command:" over the form's foot, erased about it,
and both it and a shortcut's name go after a while (`graffiticommand`).
A tap outside a modal form, followed in Mail, leaves it active and is
its own (`mailreplyoutside`); ours had changed windows as for a menu.
The command stroke in a dialog with a field shows "Command:" too, the
dialog having no menu to take a letter after it, and Find's OK with
nothing typed closes it (`findcommand`, `findcommand2`); a tap outside
a menu opened after the command stroke closes both (`addrcommandmenu`);
a tap where a short tip's hidden arrow would be does nothing
(`formhelp`); a heading or an empty line of Find's results tapped
does nothing (`findheading`). A batch of 144 runs after found no more;
one of 216 runs of 200 steps found a match tapped in Find's results
opened by the silkscreen, which launches the program as Find called with
a block does, writing nothing (`findsilk`, a probe with its own event
loop, the match its own). 216 runs of 300 steps found a dialog's popup
trigger, FrmDoDialog's, in the Date Book's Purge, its list chosen from
and labelling it (`datepurgepopup`), and the pen down in a menu opened
after the command stroke, which takes "Command:" away and is the
menu's as ever (`addrcommandmenu2`). 216 runs of 200 steps, their
strokes taken from every Graffiti probe, found strokes in the other
half, after the punctuation shift in either half, and after a line down
and right, which is not the first of an X but the extended shift, its X
a line down and left after it (`graffitiswap1` to `graffitiswap4`,
`graffitipunct1` to `graffitipunct6`, `graffitipunctnum1` to
`graffitipunctnum6`, `graffitiafterx1` to `graffitiafterx6`), and the
marks' strokes in the letters' half with no shift
(`graffitiplain1` to `graffitiplain4`). A line across and back up left
and down is the shortcut stroke, 0x9e: letters after it that begin a
shortcut's name are kept, and one that begins none is taken back with
them and the stroke, a backspace each; a whole name is taken back so
and its expansion typed, the date for ds (`graffitishortcut`,
`graffitishortcut2`). The stamps but the date, and the shortcuts whose
expansions are keys, .t's 0x115 handled by `SysHandleEvent`, are not
measured. The next batch, 192 of 216 to their end, found the hard
buttons' up and down under the keyboard, six lines each (`keyboardpage`). The one after, 192 too, found strokes after Graffiti's shifts: one
making nothing lets the shift go, the numbers' half is as ever after the
extended shift, and the command character the command stroke makes has
no modifier (`graffitishifts`). Near the field's ends the page keys move as far as there is
(`keyboardpage2`). A popup list takes page up as it does down, to its top at most
(`memocatpage2`); a dialog drops both page keys (`findpage`); and the
shortcuts ts and dts stamp the time, and the date and the time
(`graffitishortcut3`). Date Book's hard button closes a popup list, a dialog and the
keyboard, and goes on to launch Date Book (`memocatbutton`,
`findbutton`, `keyboardbutton`). A shift set by `GrfSetState`, or a field, is marked as
set by itself; the shift stroke then only takes the mark away, and any
key Graffiti makes clears it (`grfstate`, `grfstate2`, `memoshift3`,
`memoautoshift`). Keys not characters close a menu as letters do
(`menukeys`). A keyboard button's key in a shortcut goes as ever, the
shortcut going on (`graffitishortcut4`, `graffitishortcut5`); SelectDay
by month chooses a month by its push button (`datemonthgoto`); and
WinClipRectangle of one outside the clip is measured (`clipoutside`). Find
tapped over a dialog does nothing (`datepurgefind`). A form
bitmap's bounds are its picture's size (`objbounds`). A program's
resources have their locks counted, its code 1 locked once (`reslocks`), as
Solitaire asks.
Still found and not measured: `TblRemoveRow`, once, in Mail; and
dialogs waiting for a tap no step gives.

`dateoptions` opens the Date Book's Font, Display Options and Phone
Lookup; `datelookup` looks up an appointment's word: `PhoneNumberLookup`
launches the Address Book inside the Date Book, with no globals, as one
program launches another, and puts the Date Book back after.
`datepaste` finds a number and pastes it: the appointment grows a line,
with `fldHeightChangedEvent` and the table making room for it;
`datechoose` chooses one from the Address Book's list and adds it.
`datearchive`, `datedelete` and `datenote` delete an appointment, with
and without its backup copy, and open its note. `datewrite` writes the
note, typed in, and the appointment's row narrows for the Date Book's
note icon, which its own routine draws.

Next: more punctuation, as
programs need it; more of each program's
dialogs and menus.

**Memo Pad, from the ROM, to its first screen, the same every pixel.** Memo
Pad is the TeachText of Palm OS: small, in every ROM, and made of forms,
fields, lists, menus and the Data Manager. Then a memo written, and
`MemoDB.pdb` the same as the real device's.

## Phase 7 -- in a page

The WebAssembly build; the mirror and the text map for screen readers; the
free asset bundle, so that PalmLoom runs with no ROM. A phone runs it.

## Phase 8 -- widen

Palm OS 3.3, 2.0 and 1.0; the IIIc's colour; shared libraries; hacks; sound;
4.1 on a second host; Palm OS 5's 68000 programs. The corpus's survey, run
from phase 6 on, decides the order.

The dynamic heap is now the device's own. `heapwalk` walks it by its
chunks' headers: forty handles, four of the system's chunks to move at
its bottom, 31 not to at its top, and three free runs with a program's
stack and globals between. PalmLoom begins with those and keeps the heap
by the ROM's rules: a chunk freed is one with the free runs after it and
not with the one before, one that cannot grow moves to the first run it
fits, and with no room the heap is compacted. Every chunk is then where
the device has it, header and all, through 2,000 random calls and more
(`memcalls`, `memcalls2`, `memcalls3`). The storage heap follows the same
rules, but does not hold the databases the device's does.

What the system keeps there is there too (`heapcalls`): two chunks for a
database open, and a reference more for each other open of it; the table of
features, which grows as they are set; windows, and those off the screen
with their bits; and the bits saved behind menus, dialogs and the insertion
point, compressed as the device compresses them (`savedbits`). Saved bits
less than sixteen across are never compressed, so the insertion point's
turns take less than they were charged. Bits past a saved width not of whole
words are the device's stack's, and not modelled.

A field's memory is as well (`fieldheap`): a block for its text that grows
by sixteen bytes or a fifth as it is typed in, a chunk for its lines, made
and freed when the device does, though not what is in it, and the insertion
point's saved bits, taken away and made again in the device's order. That
order showed where the insertion point was wrong on the screen too: only
taking the focus and setting the font change its height, a selection set
draws it again, and in a field of one line it always shows. A form deleted
frees its fields' text, which PalmLoom had left, and not the bits it saved
behind it, which PalmLoom had freed. A field too short for one line reads
past its lines on the device, and is not modelled.

Then menus and scroll bars, by the same random calls (`menucalls`,
`menucalls2`, `sclcalls2`). A menu bar is now a chunk of the program's heap,
freed as it is disposed of, its windows with it, where PalmLoom kept it for
ever. Each bar has a status of its own, taken away by `MenuHandleEvent` at a
nil event, not by the wait for one, and `MenuEraseStatus` erases it, which
did nothing. What a pull-down covers is saved from a row higher, and the
status a column narrower. A scroll bar's car whose event comes with the pen
already up goes back to where it was last taken. Not modelled: a pull-down
wide enough to start left of the screen, whose text the device writes on the
rows above's right end.

Then the sorts, read against the ROM's code. `SysQSort` had been taken for an
insertion sort, as its probe (`qsortties`) stopped at twelve elements: past
that it is a quicksort, and equal elements change places (`sysqsort`).
`SysInsertionSort` finds each place by halves, where PalmLoom exchanged
neighbours. And both quicksorts give up a partition that exchanged only a few
and sort it by insertion, so 32 records or more nearly in order come out as
the device has them (`quicksort3`).

Then calls PalmLoom had not at all, that shareware makes: `EncDigestMD4`,
`EncDigestMD5` and `EncDES`, by their standards (`encrypt`), and
`DmDatabaseProtect` (`dbprotect`). The last told what the system's chunk of 18
bytes is: the three databases it protects itself. A ROM's database deleted
answers that it is the ROM's, where PalmLoom could not find it. The clipboard's
and the category trigger's calls of the later systems' headers are not in this
ROM.

What programs gathered from the archive call that PalmLoom had not was counted
in their code: of 282, 228 can call `ErrDisplayFileLineMsg` and 12 `SysReset`.
Both are kept, and `SysFatalAlert` between them (`errdisplay`, `fatalalert`): a
program that finds something wrong shows the device's "Fatal Error" with its
own words, and Reset ends the run as a reset, not as a trap not kept. What the
Launcher does after a reset is not run. The debug ROM's dialog is another, not
modelled. Next by that count are the beaming calls, `ExgAccept`, `ExgReceive`
and `ExgSend`, in five programs; most others are later systems' calls, which a
program asks the version before making.

The 282 gathered programs, each tapped at random, stopped short in 28. Thirteen
of those were replayed on the device, and what it does there was measured:
an error thrown out of code the system called (`errjumpout`), a record asked of
no database (`dmnil`), a resource looked for by its handle among databases open
(`dmsearchopen`), floating-point answers read through A0 (`floatpointer`), and
the interrupt registers (`intregs`), whose mask is kept but masks nothing. The
system's own fatal errors, where known, are shown as the device shows them.
Not modelled: the fatal dialog's first look at a pen just down can find its last
place, so that a tap on Reset is not taken, or one elsewhere is for a moment.
That is the device's own: `EvtGetPen` copies the point, makes it the screen's,
and only then reads whether the pen is down [read out: Palm III ROM 3.0
+$17518], and the digitizer's interrupt may come between. Rulings' dialog did so
at two taps of four, `fatalalert`'s at none. It hangs on where in a loop of 0.018
of a tick the interrupt falls.

Spirals, a program that draws one by floating-point sums, showed what those
cost: 43,156 calls of `FlpEmDispatch`, six seconds of the device's, which had
cost PalmLoom nothing. The routine calls nothing else, so it was run by itself,
over thousands of operands, on the same processor's model, which agrees with
the device's clocks for the 57 measured (`trapcost29`), and its cost fitted to
that (`float_clocks`): the whole curve now takes 608 ticks to the device's 610.
A picture due while a program works on is taken then, half a curve and all, not
when the program next waits; with it the first screens of The Mad Balloon,
BPM2Delay and Tank! are the device's too. The port registers are kept
(`portregs`, `portwrites`), and Froggy goes on; Galax does too, but waits for an
interrupt by a vector of its own, which PalmLoom does not send.

Programs that stopped with an error of PalmLoom's own gave the next
round. `gomoku` and `reptoid1` make no form active once theirs is
deleted, which lets go of the form and leaves the windows alone
(`activenone`). `duel` opens its own database by type and creator, and
`mazewars` renames resources of its own: refused with `dmErrReadOnly`
through the reference the system has, done through one opened to write
(`romopened`, `ownresources`). `dsdemona` gives a field a string resource
for its text (`fieldresource`). `ship` deletes a form in the handler that
is told of a tap and says the tap not handled: the device goes on to test
the tap against the form's freed memory, and even queues the title's event
if it was there (`formgone`); its replayed game now agrees picture for
picture. `mazewars` asks for the ID of no form, and gets the top of the
trap vector (`nilform`). An object's index of no form stops the device
itself, and stays a stop here.

Twelve of the gathered programs use the Serial Library. It is there now,
as on a device with nothing plugged in: it opens, keeps its settings, says
CTS is on, sends what it is given nowhere, and times out where a byte is
waited for (`seriallib`). In the reference the port is the one the probes'
records leave by, so what the library sends is a record itself, and its
writes to the transmit register's upper half are seen as bytes of nought.
The wakeup handler, the receive window, loopback and infrared are not
measured. `GrfProcessStroke`, which Alarm Bee calls at each lifting of the
pen, reads a stroke over the display as the letters' half would, wherever
it is, and asked for the upper shift takes that stroke's place
(`processstroke`).

Random taps replayed on the device and in ours found two more. A list that
pops up takes the events queued before it, so a form asked for just before
never comes (`popupqueue`; Add Assistant). And a program that returns with
none named after it is followed by the one that ran before it, on a screen,
windows and events reset: for one installed, the General panel
(`corpus/notabenequits`). The program before one of the ROM's own is not
kept. Battery's voltage drifts on the device: each read is answered with the
column the pen left, and smoothed (`batteryplace`, `batterytaps`,
`batterylevel`); its replay is the same now.

`SysSleep` turns the device off, its screen left as it is, and the pen does
not wake it (`corpus/lockmeoff`); what a button or an alarm does is
`wakeup`'s, below.

The replays' taps and pictures come at the host's frames now, not at
offsets the same for every tap: a hold of 0.3 seconds is 18 of its frames
or 19 by the rounding of its doubles, and the device looks at the pen every
second tick (80 taps traced; `corpus/nekotaps`). Invaders' first picture is
the reference's with that, though its frames are still timed a hair short
(`trapcost12`).

Waits end where the device's do with the pen down: the digitizer's read,
every second tick, is charged to a program woken by it as to one running
(`waitpen`), and not once the pen is up, before the system says so. The
battery's check, some 0.36 of a tick, is charged where the system makes
it, as the pen is lifted if it was down when the check was due. BM's
animation, a frame a tick, keeps the device's time through fourteen taps,
its trace's calls within a third of a tick. Not yet: a picture taken at a
point within a tick.

A character typed in a field costs what the device's does, within 0.02 of
a tick, over twelve bursts of 35 (`todonotekey`, traced), and
`FldGetScrollValues` its wrapping of every line. A tap in a field costs
`GrfFieldChange`, 0.24 of a tick, once more where another field had the
focus, and the insertion point's blink is counted from when it is first
shown there (`corpus/fiveohontaps`).

A program that comes late to a tap, others made since, finds the pen where
the last of them was: a button is not pressed by the first
(`corpus/bj11utaps`, from 1 of 10 pictures to 9). A tone is waited out to
the tick's edge, as `SysTaskDelay` waits (`corpus/invaderstaps`), and
`SclSetScrollBar` costs by the rows of gray and of car it draws
(`trapcost28`, `todonotekey`).

`WinEraseChars`, `WinInvertChars` and `WinDrawInvertedChars` cost what the
device's do, and `WinFillRectangle` its round corners (`trapcost30`);
`MemPtrNew` a part for every chunk and free run of the heap, not the
program's own alone; and an alert half a tick more to put away. An alarm
set further off than there are ticks goes off never, not a fault
(`corpus/al-v15taps`). Not yet: the game reddog's shuffle, seeded from the
ticks again and again as they turn, comes out the device's only where the
two keep within some hundredths of a tick.

A tap a program comes to late, in the middle of a frame, is lifted when
the pen is, not as long after it is come to, and the digitizer read on the
same ticks (`corpus/sabtaps`, from 3 of 10 pictures to all).

`HwrDelay` waits on a timer that turns by itself every 249 clocks, so that
a delay ends as it turns, and the system's interrupts take of a program
what they do as the pen is noticed and as it is found lifted, and convert
the battery then, whether or not the program has come to the tap. A
picture is taken at the host's own moment within a tick, not as the tick
is over: BM's and Spirals' all agree for it (`corpus/bmtaps`,
`corpus/spiralstaps`), and the game tj's from 1 of 10 to 5
(`corpus/tjtaps`). Not yet: tj's loop of delays gains on the device's some
0.05 of a tick in twenty.

A form's handler is called with the registers as the device has them, A2
the form and A3 the event (`handlerregs`): Form 1.2b never sets A2, and
has its form from it (`corpus/form12btaps`, which stopped at the first
button and now runs as the device's does).

A record asked of a database of resources is what the device makes of the
first resource's type (`queryresource`), and locking it a fatal error made
with the memory's semaphore held: the system's timers stop, and the
dialog's button is never pressed (`corpus/databasetaps`). `FrmHelp` of a
string that is not there shows its dialog empty (`corpus/rallytaps`). Not
yet: a record after the first asked so.

The fatal dialog asks `EvtGetPen` in a loop, which never turns the insertion
point: it stays as the dialog found it, shown or not, where PalmLoom had it
blink on beside the error (`corpus/rulingstaps`).

The system's alarm sound holds a program for its three times two tones, 180
ticks (`systemsound`): `alosbig` shows its alert only then
(`corpus/alosbigtaps`). A pen come down on none of a form's objects is looked
for among them all, and its title measured, a tenth of a tick for a dozen
(`trapcost31`); with that, a pen's event given at once charged as a poll is, and
a field a pixel too short for its line charged for the line it shows, Tank!
keeps the device's ticks (`corpus/tanktaps`). Not measured: what an object the
pen is on then costs, and a table's, a scroll bar's, a dialog's title's and
the help's own part of the search.

A program case's timeline plays keys and the hard buttons measured too, as the
host does. Keys it types are queued as the system next calls `EvtGetEvent` or
`InsPtCheckBlink`: in a dialog with no insertion point turning, once the next
tap is taken, so one that ends the dialog leaves them to the program, and any
other has the dialog drop them (`dialogkeys`); with the device asleep and nothing
to wake it, never. The window made active again as the Tips closes has its exit
and enter given to the program (`corpus/tinylifekeys`). Typed while a program
sleeps, they come after the event of what wakes it (`corpus/calconvekeys`). A
field taking the focus lets go of any shift, a program's own too, unless it
shifts itself and is empty (`corpus/gemhuntkeys`). A hard button's key ends a
wait where it falls within a tick; `KeyCurrentState` has the button down for
five ticks as it is pressed and five more as it is let go, the emulator's port
reading as up between (`corpus/gravkeys`); and the press has the battery
converted and costs its interrupts (`corpus/balloonkeys`). The category editor
types what it is given, and pages its list at the scroll buttons
(`memocatkeys`).

A bitmap of eight bits a pixel, made for later devices, ends Palm OS 3.0: its
copying knows one bit and two, and traps at any other, a "Fatal Exception"
(read out; `corpus/loderunnerserial`, whose serial number form has one). One
outside the clip is copied nowhere, and costs about three fifths of one shown
(`trapcost32`).

Only a bitmap's rows on the display cost anything, and a small one costs by
the words of the display its rows span (`trapcost33`). `FldSetText` costs by
the lines a field has room for and the characters it shows, and more the first
time (`trapcost34`); it was charged one figure whatever it was given. A game
that draws its road off the screen and a score a second is held to them, nine
pictures of ten (`corpus/pocketrakeys`).

A menu costs what loading, framing, writing and closing it do, by its size and
its words; only the bits saved behind it did before (the menus of 90 traced
runs). `SysHandleEvent` follows a pen on the silkscreen's buttons till it is
lifted, as `corpus/pilowormkeys` shows. Scrolling a field to its last page
costs the wrapping back to it, and `PhoneNumberLookup` its way to the Address
Book (`corpus/sortkeys`, nine pictures of ten); a hard button a dialog or a
menu took still has the battery read when it was pressed.

Check boxes of a group, one tapped, have their boxes drawn again, not their
bounds inverted as push buttons' are (`corpus/bmickeys`).

A form's field given the focus by a tap sets Graffiti's shift, as one given it
any other way does, so a caps lock the program had set goes off
(`corpus/flipfivekeys`).

`PrefSetPreferences` changes the country, the formats and Auto-off as well,
and `PrefGetPreference` answers them so, though not the sound levels it sets
(`prefsetall`); a clock of the corpus stopped at it before.

Keys asked for twice while a program sleeps are both typed on the device now:
the host lost the second (`corpus/tareaplskeys`).

Three more programs tapped and typed at agree: a negative timeout but -1 has
`EvtGetEvent` wait with the insertion point still (`corpus/scribkeys`);
`FrmDeleteForm` leaves Graffiti's shift, which the form beneath shows
(`corpus/checkkeys`); and a tap taken late in a field is a tap, wherever the
pen has been since (`corpus/pconvkeys`).

A nil pointer read as text is 62 bytes, the processor's vectors, which
PalmLoom's low memory now holds (`lowmem`); `FldCalcFieldHeight` of nil is a
line. BoulderMan, BombRun and Impactor read the buttons down from the Key
Manager's globals, by low memory's pointer to them at 0x188: they are kept
where the device has them, and as it does (`keyglobals`), and
`KeyCurrentState` knows the first hard button.

The long at A5 is the system's pointer to the program's `SysAppInfoType`, and
every look for a resource goes by it (`appinfoptr`). PalmLoom kept it outside
the guest; it is there now, so Rot13 Code, which encodes an empty field's nil
text over its own globals, stops at its next menu as the device does
(`corpus/rot13ckeys`). PiMC, tapped and typed at, agrees
(`corpus/pimckeys`), and so does text whose characters show one column or row
at the clip's edges, or in a clip that small (`textedge2`).

Twenty-two programs of the corpus that had only their first screen held have
been tapped and typed at too, by a seeded play of taps, menus, keys and
buttons (`corpus/bmkeys`, `corpus/highwaykeys` and those beside them). Two
differences came of it. The table routines check the column and row they are
given and stop at a fatal alert, which Highway runs into with a row of -1;
their lines of `Table.c` are read out of the ROM. And a menu left with its bar
alone, no pull-down open, stays when the pen goes down anywhere else: it
closed (`corpus/bmeterkeys`). Of the others, Bridge's case ends before its
second deal, seeded from the ticks: PalmLoom reached it a tick early. Impactor
has no such case: paused, its gate is an animation's frame apart from the
device's, as PAC is.

Twenty-nine more agree, Cribbage to EEToolKit. The Applications button, the
Calculator's and the Date Book's now go to their own programs, by the
preferences that name them, where every one had gone to the General panel
(`corpus/ct1_4b2keys`, `corpus/buttonsround`); buttons 2 to 4 crash the
reference's emulator, and stay refused. A program that has returned leaves
nothing of its own in the dynamic heap, and the next one's globals start
cleared. An odd pointer given `MenuEraseStatus` is a fatal exception
(`corpus/deciderkeys`). `WinScrollRectangle` was free, and Erace ran at twice
its pace: it costs what its copy does (`trapcost35`). Direct Link opens the
Net library for a call, which PalmLoom does not, and has no such case; nor
have Eight Ball and Erace, an animation's frame and a clock's second apart.

Seventy-six more, Euchre to Overload, are tapped and typed at, and seventy-four
agree throughout. Each play is now the one of twenty that shows the most
pictures in PalmLoom, as some earlier ones never left an alert; six recorded
before were played again so. `EvtFlushPenQueue` throws away a tap made and
lifted while the program was busy (`corpus/finlinekeys`). A tap in a
right-justified field finds its place from where the text begins
(`corpus/offsettokeys`). Keys typed while a program waits with a negative
timeout that is not -1 stay untyped, its insertion point not turning, and
`FrmDrawForm` begins that point's blink as it draws the field, not as it ends
(`corpus/ms_v15keys`). List's check box and FPS Utility's memory used, 65K for
our 66K, are gaps. Fire Escape, Galax 2.2, Froggy and Missile Command have no
such case: moving games, and Froggy waits, as Galax does, for an interrupt
PalmLoom does not send.

Thirty-five more agree, PocketNote to Reversi, and two plays that stopped here
and not on the device: a form's memory is still read once it is deleted, by
Patience's rules (`corpus/patienceabout`) and Pikoban's options
(`corpus/pikobanoptions`). A form closed gives its focus to none, and
Graffiti's shift goes with it (`corpus/pbcigarkeys`). `FrmDoDialog` draws only
a form not shown already, and a field that has the focus keeps the shift its
program set (`corpus/qmat131dkeys`). PocketNote, Pipe, Plumb and Puzzle leave
out one picture each, of an animation or a deal the tick seeds. Pong,
Reptoids and Red Dog have no such case, for the same reason, nor has
PilotHack, which shows the system's own memory.

Thirty-two more agree, Revmaster to Tronic, and Palm Angle with them, and
three plays that stopped here and not on the device. A scroll button held as
the Tips opened pages them once and does not end them
(`corpus/pa_v10keys`, `corpus/ti_v20keys`). An alert's message begins below a
line of the font set as it is asked for (`corpus/tenpinkeys`).
`FrmDispatchEvent` gives only an open or a go-to event to the form it names,
all others to the active form (`corpus/scratchppopup`). `CategoryEdit` is
there in its three forms, and says whether the category it was given changed
(`corpus/todoplusedit`). A table's text is drawn in the bounds its load
routine leaves its field (`corpus/todopluskeys`). Preferences lists the
program installed among those a button may start
(`corpus/spacetraderkeys`). A program that divides by zero, or takes any
other exception it has no vector of its own for, shows "Fatal Exception"
(`corpus/sbattlezero`). Road, StarBattle and TimeZone leave out the pictures of an
animation and of an insertion point that moves between fields; StockCalc's
title is drawn at random, and it has no such case.

Seventeen more agree, Tyranny to ZipCoder, and two plays that stopped here and
not on the device. A field of a single line, drawn again, erases that line's
rows alone, however tall it is (`corpus/zdockeys`). Low memory has the Event
Manager's queue at `$1C4`, where a program written for an older System looks
for the pen (`corpus/ypfilekeys`). Keys the reference's host types while a
program sleeps for a time come after the tap that wakes it
(`corpus/wtskeys`). A nil handle locked is "Invalid handle"
(`corpus/zipcodernil`), and the Serial Library takes a buffer once closed
(`corpus/vt100closed`). Tyranny leaves out a picture of a missile's flight;
YahtC shakes its dice as many times as the tick says, and U-Boat shows two
pictures in every play: neither has such a case.

The last sixteen on the list agree, 3D Demo to Dali Clock, and Caviste, which
stopped here in every play; with them, two plays that stopped here and not on
the device. A list a program draws has its own font set for each item
(`corpus/biotablekeys`). `DmWrite` writes any chunk with a handle, the dynamic
heap's too (`corpus/cavist-ekeys`), a nil chunk freed is "Nil Ptr"
(`corpus/apphacknil`), and the scroll buttons do not wake a device turned off
(`corpus/appmanoff`). Left out are pictures of what moves by the tick (AlphaQ's
ships, Big Clip's marquee, Dali Clock's digits, a page of BackGammon
being wiped in), and Caviste's form showing memory it never set. AppMan
switches to a program it never found, by what is on the stack, and is not
modelled.

Of three thousand plays replayed here alone, a few dozen stop short, and those
not of the Net Library are measured now. `FrmGetFormId` reads the word where a
form has its id, whatever it is given (`corpus/dinkypadclosed`);
`DmNumRecords` of nil is none (`corpus/mtchstatnil`); a field whose text is one
of the program's own resources is typed into, the resource growing
(`corpus/patiencetyped`); `SysLaunchConsole` opens the serial port for the
debugger's console (`corpus/fpsutpr3console`); and a table asked for an item
past its columns is the same alert (`corpus/todoplustable`). PilHack, which
looks at all of memory, still stops where it asks for what is not modelled.

Three thousand more plays stop short in eleven, all run on the device since.
`WinDrawBitmap` draws the bitmap of a family that is as deep as the window, and
text's gray underline at two bits is one light gray line
(`corpus/loderunnerstate`, whose program keeps the active form's state with the
trap at `A33B`). A table's row that is not selectable takes no pen
(`corpus/jfileclosed`). `PrefSetPreference` hides private records
(`corpus/lockmehidden`) and takes the older levels of sound
(`corpus/plumbquiet`); `PenCalibrate` refuses points that do not increase both
ways (`corpus/spacetradercalib`); the object with the focus of a form with none
is a pointer that cannot be read (`corpus/ipcalcfocus`); and an alarm for later
does not matter to a device turned off (`corpus/lockmebuttons`). Three alerts
were the device's already (`corpus/rulingsassert`, `corpus/highwayrow`,
`corpus/pconvlitindex`).

A second play of the programs that show the most, for what differs and not for
what stops. Keys typed while a popup list waits are all kept for the program
(`corpus/bmickeys2`); the pen is followed on a menu's bar until it lifts, and
`SysHandleEvent` takes the low battery's key (`corpus/alcalckeys2`); and
`FldSetFont` of a single line's field looks through 64 KB for a linefeed, as
the ROM's reads its lines through a nil pointer (`corpus/calconvekeys2`). Of
thirty-two programs played so, the second sixteen show nothing new.

Then what was refused for not being measured, the calls given what is not
there. A probe that patches `ErrDisplayFileLineMsg` to record the error and
throw (`oracle/probes/alerts.h`) asks after dozens of fatal errors in one run
where each took a case of its own; a program's patch is given the system's own
errors here too. A record or a resource past the last, the resources of a
database of records, nil for a handle, a pointer or a local ID, a heap or a
library there is none of (`pastends`, `pastcalls`).

Forms made at run time: `FrmNewForm`, the seven calls that add an object to
one and `FrmRemoveObject`, the form's bytes the device's after each, and its
pictures (`newforms`). An object added to a form made with no title, which the
device writes over low memory, is still refused.

Two hundred of the ROM's traps have no routine here, most of them the system's
own; of the corpus's 292 programs few ask for any. File streams, 3.0's own and
public, are done: `FileOpen` and the eight calls after it, over a database of
blocks as the ROM keeps them (`filestream`). Still to do, commonest in the
corpus first: the Exchange Manager's receiving (`ExgAccept`, `ExgReceive`,
`ExgSend`), and what vexed22 asks of a stream sent as a database
(`ExgDBRead`).

`ExgDBWrite` and `ExgDBRead` are done (`exgdb`): a database written as a file's
image through a program's routine and read back, call for call as the ROM does
it, one that only sorts losing its block on the way as it does there. The probe
found three things of the Data Manager's: a database's information blocks are
freed with it, one changed is dated when it is closed, and one of no name is
refused. The sort information block is kept now too. Next the Exchange
Manager's receiving.

The Exchange Manager's `ExgConnect`, `ExgAccept`, `ExgGet`, `ExgSend` and
`ExgReceive` answer as a Palm III with no infrared hardware does (`exgcalls`):
the alert that says so, or nothing moved. `ExgControl` is not to be done: 3.0's
table has `ExgNotifyReceive` in its place. Of the calls from `ExgInit` to the
table's end, what is left is the `Imc` calls (text of vCards), the `Prg`
progress dialogs, and the small ones: `WinValidateHandle`, `FrmValidatePtr`,
`WinMoveWindowAddr`, `FrmAddSpaceForObject`, `SysGetStackInfo`,
`HwrLCDGetDepth`; the reserved ones end in a fatal error, SystemMgr.c line 103.

The `Imc` calls are done, all eight (`imc`), and with them `WinValidateHandle`,
`FrmValidatePtr`, `SysGetStackInfo`, `HwrLCDGetDepth`, `DbgControl` and
`HostControl` (`validate`). A trap with no routine in the ROM is the alert the
device shows, no longer a refusal. Of the table's end there are left the `Prg`
progress dialogs, `ExgInit` and `ExgNotifyReceive`, and two the form's own code
alone calls.

The progress dialogs are done (`progress`): `PrgStartDialog`,
`PrgUpdateDialog`, `PrgHandleEvent` and `PrgStopDialog`, with the program's own
text routine called for each stage. The probe found one thing of the windows':
a deleted window that was the active one leaves none active, and its exit
event, still to come, names whichever is made active next. Next the older
public traps still missing, then the refusals not measured.

The Graffiti shortcuts can be changed (`macrocalls`): `GrfAddMacro`,
`GrfDeleteMacro` and `GrfGetAndExpandMacro`, the table read from and kept in
`Graffiti ShortCuts` as the ROM keeps it, to the byte. `GrfGetMacro` cuts an
expansion to its room, and has an error of its own for a name that only begins
another's. `SysBatteryInfo` sets its thresholds and counts its ticks down, and
`SysBatteryDialog` is done; so is what follows from them (`lowbattery`): a
minute after the start the system queues the low battery's key, whatever the
battery. Of the public traps there are left `WinRemoveWindow` and
`EvtEnqueuePenPoint`, which the system alone calls. Next the refusals not
measured.

The first of what is left of the refusals not measured (`refused`): alarms of
another card, chunks made with an owner or at either end of a heap, one locked
past its count, heaps there are not, the memory debugging flags, `DlkControl`'s
other operations, `SndPlaySmf`'s other commands and errors, the owners' numbers
used up, and records and resources resized past what a chunk holds. A storage
chunk's header is written before it as the dynamic heap's are. `ErrThrow` with
no `ErrTry` and `FrmReturnToForm` with no form end in their alerts, read from
the ROM. Next more of the same.

The system's preferences are one block now, Saved Preferences' `psys` 0, and
every choice a place in it (`prefall`): `PrefGetPreference` and
`PrefSetPreference` read and write there, for all thirty-seven, so a program
that changes the block itself changes them too. A number format there is none
of has the first's separators. An alarm come due in `SysTaskDelay` waits for
the next `EvtGetEvent` (`alarmdelay`).

What a person does in the system's own dialogs is refused less. The phone
lookup takes its word as the ROM does, to the space, control or mark either
side, none at the text's start, one character alone without what follows, a
selection whole, and eleven characters of any (`phonewords`). The keyboard
opens on the numbers for a numeric field or under num lock, on the
international layout asked for, and with its cap on under caps lock, and its
field has the attributes of the one it is for (`keyboards`). Date Book's button
ends the Tips, Graffiti Help and Edit Categories as it does the other dialogs,
the program asked to stop at once and the button's second key left to it
(`helpbutton`).

Shortcuts do all the ROM's do but `.1` and `.2`, the debugger's
(`dotshortcuts`): `.3` turns Auto-off off, `.4` shows the user's name, `.5`
forgets it, `.6` types the ROM's date and `.7` turns the battery's kind; a
name that begins another's is taken, and the shortcut or the command stroke
after a letter does as the ROM does. Set Time opens in every time format, of
an end before its start and any start of day, and keeps how long the event was
where its end is cut short at midnight (`formats`), as ours did not.

A stroke from the writing area up the display is the key the preferences name,
Graffiti Help as the device leaves the reset, and one that stays in a lower
corner opens the keyboard, over a dialog too (`syskeys`, `dialogup`).
`SysHandleEvent` takes the rest of its keys: the backlight's, power's, the
lock's and HotSync's, an application's by its creator, and a library's. Power's
and the lock's own ends are read, not recorded. The keyboard's key is `0x0109`;
the batch of the keyboards had it as `0x010F`, which is Graffiti Help's.

The program installed is run again from the Launcher, where the run ended
(`openedagain`, and ten more of the corpus named `...again`): left and opened
twice in PalmLoom alone, 286 of the 288 programs go on. The two that stop are
App Man, whose windows it deletes itself, and iRogue, which frees what it never
set. Applications or the Calculator's button tapped over a dialog goes to its
program, where it went to the General panel (`dialogleft`), a match of another
program's in Find's results to that program (`findelsewhere`), and a program
that returns with none named after it to the one last left. A database's
reference is read after it is closed, as Jail and To Do Plus do, and Kids
Pilot's patch of `SysUIAppSwitch` is called. Next more of the refusals.

Random walks through the system's own programs, some 1,600 of them, taps
and keys and menus from one to the next, found what a list of refusals
would not have. HotSync opened a second time stopped, its transport library
loaded already: a load takes the first entry free in the library table, or
one more. The low battery's alert, come up as a menu was open, put back
the window drawn in before it, the menu's, which was gone: the form active
before is drawn in, and the window only where there was none. Set Time and
the keyboard are left with their Tips, where the Applications button is
tapped in those. And Preferences' Beam Receive, turned the other way,
says that there is no infrared, and changes nothing.

HotSync's Local Sync waits for a desktop as the device does: the ROM's own
transport library is run, and what was wanted was the Serial Link Manager
under it, its packets sent and none ever coming, two seconds waited for
each; Cancel is taken between two of them, and Applications is not. Its
Modem Sync has the Modem Manager set up a modem that is not there, tells
of it for eleven seconds, and gives up with "modem not found". Of 400 more
walks through the system's programs none stops but where the device does.

Whole walks were then recorded on the device, their pictures compared and
not only their ends. The low battery's alert, and an alarm's reminder, come
up over any dialog that waits, and it goes on when they are left; an alarm
goes off as the clock's second turns, 27 ticks before the hundreds, where
ours had it at the hundreds and lost one waited for between the two. The
battery is asked about as the pen touches, before the touch is seen, by
what was read of it last, so that its alert takes the tap. The twelve walks
agree in every picture.

A program case's timeline draws strokes of the pen too (`stroke`, `over` so
many seconds), so that a walk writes Graffiti, gives commands, drags over
text and scroll bars, and makes records. Ten such walks agree
(`corpus/wwalk301` to `wwalk311`), four of which did not at first: a menu's
bar left alone over a dialog closes with a tap off it, the pen entering the
window under it as `EvtGetEvent` has it; the silkscreen's Find tapped over
the time or date picker is done with there, where ours opened Find once the
picker closed; and a low battery's key that a hard button sets off comes
after the button's, the alert in the program it opens and not over the
dialog it closes.

Graffiti is taken from strokes of half a second up, where it was a second:
the sixty-nine strokes of `graffitiplain1` to `4`, drawn so in the letters'
half, the numbers' and after the punctuation shift (`graffitifast500a` to
`graffitifastpunct500b`), make what they make in a second, but for two, each
the same every time. In 350 ms some make others, not the same ones each
time, and are refused. The low battery's key comes at any tick the pen is
down, not at its touch and its lift alone (traced).

Walks with a purpose found more than twelve by chance. The Launcher's own
menus (`launchermenus`, `launcherinfo`, `launcherdelete`,
`launchercategory`, `launcherbeam`, `launcherlist`), a button given to the
installed program (`buttonspanel`) and a password (`securityset`,
`securitylock`): the installed program, left for the Launcher, was still
taken as open, and could not be deleted. It can be now, and is gone from
every list; a probe whose Launcher is its subcall is still open
(`launcherdeleteyes`). The system's timer does not read the battery from
the pen's touch on, rather than from when the pen is seen. And of the
twelve chance walks with quicker writing ten agreed at once, one falls on
the insertion point's turn, and `wwalk411` found that `FrmHandleEvent`
opens the keyboard and Graffiti's strokes itself for the Edit menu's last
two items, where ours did so in the system's dialogs alone.

Rounds of the built-in programs agreed at the first attempt: a memo given a
category, made private and hidden (`memoround`), deleted and beamed
(`memomenus`), an address (`addrround`), items to do and Purge
(`todoround`), an event repeated by the week (`dateround`), and the Formats,
Owner and ShortCuts panels (`panelformats`).

Longer rounds of them found two things more. Find gave every program the
mode that shows secret records, so that a private memo was found though
private records were hidden (`findhidden`): the preference is asked now.
And Security's Forgotten Password, once the password and the private records
are gone, tells every application and panel so with
`SysBroadcastActionCode`, which was not there (`forgotten`). An event
repeated each day and one day of it deleted (`daterepeat`), categories made,
renamed and deleted (`editcats`), Expense (`expenseround`) and Mail
(`mailround`) agree.
So did nine more at the first attempt: `datenote`, `dateprefs`,
`addrmenus`, `todoprefs`, `shortcuts`, `networkpanel`, `memofont`,
`mailprefs` and `calcmenus`.

What one program leaves another was next. The clipboard went with the fields
as another program was run, so that a sum copied in the Calculator could not
be pasted in Memo Pad (`clipround`): it stays, as `UIReset` leaves it. A tap
that closed a popup list from the silkscreen, or was made in the writing
area over one, was not among the presses the battery is read by, and the
Launcher's gauge after it was the one of the tap before (`formatsround`).
Agreed at once: `findgoto`, `lookupround`, `buttonscalc`, `archivepurge`,
`weekstart`, and of longer rounds `todolong`, `volumes`, `catmerge`,
`addrlong`, `dayscroll`, `memolong` and `securityhide`; and of one program
giving way to another `undoacross`, `deletedbutton`, `reopened`, `menuleft`,
`catacross` and `homeagain`. `dialogsleft` did not: a hard button that sets
off the low battery's key has its own key first, and the battery's is left
in the key queue, which a program's start does not empty, for the program
the button runs. Ours had the alert come up in the program left.

Back to what was refused as not measured. `SysCreateDataBaseList` of more
than one database, its names not looked up, gave an order nothing explained:
it is `SysQSort`'s by the difference of two creators, of which the comparator
answers the low word alone. Of a type and no creator, only one of two
neighbours with the same creator is listed, the later version, or of two
alike in RAM the first (`dblistall`, all of it at the first attempt).

Reading what a scroll bar wider than high would need found what every bar
lacked: its arrow is black while the pen holds it, and was not here. No probe
had pictured one so. `barheld` does, on the arrow, off it and past the last
value; and bars wider than high, which the ROM half knows: both arrows point
down, the lines beside the car are erased above and below it, and an empty
stretch of the track, four columns less than none, is filled leftwards over
what is there. Pictures due while a car is dragged are taken before it moves
on.

The built-in programs pictured while the pen is still down, seven walks and
245 pictures (`heldlauncher` to `heldcalc`), found the system's own dialogs
showing nothing of it: a button, a day or an hour did its work and the picture
came after. They follow the pen now as a form does: what is under it inverted,
and nothing done till it lifts. The end time's button scrolls the hours to its
hour. A menu dragged through is pictured on the way, the item under the pen
inverted. That undid a case that had agreed by luck: AlphaQ, coming late to
taps on its menu, finds the pen where the last tap was, off the menu, and
chooses nothing; ours had chosen Pause.

Seven more walks with the pen held (`heldexpense` to `heldtime`) went through
Expense, Mail, Security, Preferences, HotSync, the keyboard, Find and the time
picker. A list's scroll arrow is inverted while the pen is on it, and the list
scrolls only as it lifts there; so with the hours of the time picker, which are
no list here. A match of Find's is inverted while held, and the keyboard's
buttons are. The keyboard's own layout tapped again puts its cap off. One
difference was a tie and no fault: the pen lifted five hundred ticks to the
tick after the battery was last read, and the device read it a hair too soon to
count. The walk was moved by a fifth of a second.

Two more (`heldbelow`, `heldrows`) held the pen on the buttons below the screen
and dragged it off them and onto others, and did the same over To Do's and the
Date Book's rows. A button there is pressed only where the pen comes up on the
one it went down on; ours had asked only where it went down. The rows were
right already: what differed was a checkbox turned over at the picture's own
tick and the insertion point's blink, which the device flickers while a field
is held. A probe, `declined`, asked for calls refused till now: what kind of
local ID a number is, a program's own resource found by its handle, a resource
resized that is no open database's or is open to read only (the device's "Err
resizing rsrc"), and the categories of a database with no app info.

Another probe, `prefversion`, set the system preferences' version to one the
system does not know. It makes the block anew by steps, one from each older
version: from below 2 nearly all of it as the reset leaves it, and the
country's and language's features set; from 2 the volumes; from 3 the last six
bytes; a later version is only put back to 4. A library removed twice answers
no error, and one of the reference -1 a parameter error.

And `numlock` set Graffiti's state with num lock on. The ROM has a glyph for
it, and `GrfSetState` never shows it: num lock puts caps lock off, the shift
puts both off, and the indicator is blank for num lock alone. The pen's queue
read with no stroke in it ends in the device's "Pen q out of sync".

Four walks (`crossdialog`, `crossfind`, `crosslist`, `crossmenu`) dragged the
pen between the buttons below the screen, and on and off them, with Memo Pad's
Details, Find, a category list and a menu open. All but Find agreed at once. In
the system's own dialogs ours knew no stroke begun on one of those buttons: it
passed it over and took the tap after it before its time. The device waits it
out, the insertion point's turn put off till the pen lifts, and nothing comes
of it unless it ends on the button it began on.

The same strokes over the time picker, the date picker, the keyboard, Tips and
Graffiti Help (`crosstime`, `crossdate`, `crosskeyboard`, `crosshelp`,
`crossstrokes`) found two things more. The picker's hours, held below or above,
scroll an hour at a time as any list does, and stay scrolled. And the keyboard
has a menu of its own, Edit's without the keyboard and Graffiti's help, which
the button below the screen opens and a tap elsewhere closes; ours had taken
that tap for Done.

That menu walked through (`kbmenuitems`, `kbmenuother`, `kbmenuwrite`,
`kbmenufind`): its items are numbered from 100, not as the system's Edit menu.
A dialog's menu opens and closes as the pen is lifted from the Menu button, not
as it is put down; a scroll button closes the keyboard's, and pages its text
still; and where the pen put down elsewhere closes one, the insertion point
goes on turning under the pen held.

The Date Book's alarm going off over something open, sixteen walks: its menu and
Memo Pad's, the Launcher's list, the keyboard, Find, Details, Set Time, Go to
Date, Tips and Graffiti Help (`almenu` to `alhelp`), and the pen held, a stroke
written or a command waiting as it does (`alheldicon` to `alcommand`). One
difference: over a popup list the Reminder comes at once, and the list closes
after it with nothing chosen, as for any command key but the scroll buttons';
ours had kept it till the list was closed. The low battery's alert is the same
by the ROM's code, and not recorded.

Taps quick after one another, nine walks (`quickicons` to `quickdetails`): on
icons, lists, menus, the keyboard's keys, the Date Book's arrows and pickers,
the To Do List's boxes, the Calculator and Find, down to a tap of a tenth of a
second every fifth of one. No difference was found. A tap in a timeline is held
0.3 s unless it says otherwise, so closer ones than that are one stroke.

An installed program's alarm goes off while another program runs: TJ-Countdown's
thirty seconds run out over Memo Pad (`corpus/tialarm`), refused until now. The
walk showed two things more. A font the last program left set is not the next
one's: `UIReset` clears it, and an alert, whose height begins with the current
font's line, was eight rows too tall. And `PrefGetAppPreferencesV10`, thought
to find nothing on 3.0, does find what is kept where both its version and its
size are just those asked for; `prefv10` had asked with neither right at once.
Find's OK with nothing typed closes Find (`corpus/findempty`), as ours did.

The corpus's programs are played, left for the Launcher and the Memo Pad, and
come back to: 230 such walks are made, and of the first forty 32 agreed. What
the others showed: one program replacing another takes four ticks more than ours
counted, the system's looking up which program a button names five, and opening
a database of the ROM's more by each of its resources, so the Launcher's clock
ran a sixth of a second late. A tap made while a program is busy waits for the
next program, however long that is in asking (`corpus/bpm2dlyback`).
`FrmDrawForm` of a nil form shows nothing and goes on (`corpus/phonelogback`).
The low battery's key comes before keys queued after it, and its alert drops
the running program's own button's (`corpus/wwalk305`, once the launch took its
time). Left out: FPS Utility (the memory gap), and Star Battle, Go Moku,
Balloon and ChessGenius, whose pictures follow a tick or a clock's second.

Of the next 120 such walks 106 agreed. Four showed two faults. A tap a busy
program came to late was entered as pressed and lifted late, and the system
reads the battery as the pen is lifted, so the Launcher's gauge stood at
another level (`corpus/diapasonback`, `corpus/roadback`,
`corpus/alphashwback`). `FrmHelp` with an `appStopEvent` queued draws the Tips
and leaves them at once; ours waited for Done (`corpus/duelback`). Of the ten
others, four are a picture within three hundredths of a second of a blink or an
animation's step; two are dealt at random from the
tick, one follows a chess program's thinking and one a clock's melting digits;
and two show memory the program never set.

The last 75 walks agreed but one, a calculator that shows an undo buffer it
never filled. That makes 235 programs left and come back to.

Every dialog of the system's called by a program already asked to stop leaves
at once, the stop still queued: the Tips, Graffiti Help, the keyboard, Set
Time, Set Date and Edit Categories, an alert by its default button, and a popup
list with nothing chosen (`stopcalls`). `SysTaskDelay` of no ticks, or of
fewer, never ends on the device, whatever is tapped or pressed; ours returned
from the first and now stands still too. In a dialog, return and the stroke to
the field before take "Command:" away as a letter does (`findcommand3`).

Then the programs' menus: every item opened, pictured and put away, the 40
richest first. 37 agreed at once. A calculator gives `FrmGetObjectPtr` an
object's id for its index, and the ROM, which checks no count, reads past the
list: ours stopped, and now reads what lies there (`pintcalcbases`). A wine
cellar's first screen came 0.4 s too soon (`cavist-emenu`): some 140 system
calls were charged no time. The traces of 140 programs, each call there and
here lined up one by one, gave all of them (`small_clocks.rs`), and a probe the
shortcuts' and `StrPrintF`'s (`trapcost36`). Cavist's other pictures, and all
of Tiny Life's, show memory never set.

Of the next 80 programs' menus 75 agree. iRogue and JStones show what a stack
word they never set held, Erace and Pong what the ticks seed, and one the
memory in use, 65K for 66K, as before. `FldSetTextHandle` was charged one
figure for every field: one of a single line is never laid out, and one of
more costs by its text, as `FldSetText` does.

The last 74 agree but Reptoids and Tank!, live games a frame apart. Twelve
more show no menu until played a while (`corpus/spacetradermenu`), and were
opened from inside their recorded plays: eleven agree, and PalmJongg plays at
random and pictures a bar as it moves. That makes 206 programs' menus, item by
item, and two faults found by them.

The system calls 294 recorded plays make themselves were then set beside ours,
in order: 235 of 282 new ones make the very same outside their event loops,
and most of the rest part by a tick. Three did not. A table is editing already
as its load routine is called for a text to edit, so that `JFile` finds the
field there and sets how much it takes (`tbleditload`). `SysHandleEvent`,
given a pen put down below the display, waits for the pen to be up as it is
now, though that is a later tap's; a menu's title handled late finds the pen
where the last tap was, and queues a pen event on its pull-down there; and
`EvtGetPen` looks at the pen without taking the taps still to be told
(`latesilk`: Sigma, busy as it draws its board, had its menu's item missed).
Money 92 writes records again by a register it never set. And letters typed
while a popup list waits, asleep, are the list's own where a silkscreen button
ends the wait, not the program's (`popuptyped`, found by World Time).

Thirty of the played programs were traced again for what their calls cost, and
nineteen calls charged nothing, too little or too much are fitted
(oracle/README.md, "What the calls of real programs cost"): `FplFToA` takes
393,000 clocks and was charged none, `FrmSetFocus` of the field that has it
already 2,700 and not 35,900, and `DmFindSortPosition` 12,450 for each record
compared. `GrfSetState` with the upper shift is charged a middle value only,
as `TblRedrawTable` and `FldScrollField` were until loops timed them
(`trapcost37`). Two pictures of `moonmankeys` are taken
out: its ghosts go by random draws, as many as the ticks let it make, and the
device itself, run by hand three times, drew others than its recording has.

What was furthest off then was one program's drawing: `bgv1_3b1` sets the
screen to two bits a pixel, where a copy was charged by a law fitted at one.
The law read out of the ROM holds there with its columns counted in bits, and
a bitmap drawn is that copy and its widening. `FldInsert` was a fifth of a
tick too little in a field whose text has no block yet (`timezone`), and
`FldRecalculateField` was charged nothing where it lays the lines again; one
of one line it leaves. `FrmCopyLabel` looked the furthest off then, and timed
by itself is within two in a hundred (`trapcost37`).

Second plays of twenty-five programs were recorded next, those whose random
plays show the most pictures. Two differences were real. A scroll button
pages a popup list twice, once as it goes down and once as it is let go
(`popuppages`, found by piMC). And a letter typed before others on its line
costs the whole line drawn again, 195,000 clocks for a line of 37
characters, so that a memo typed into fell behind by a few ticks a word
(`sortkeys2`). The other pictures that differed were an animation's frame or
the insertion point's turn, and are moved or taken out. Three plays are left
out: Tiny Life shows what memory held before its window was made
(`cornersoff`); PiloWorm's worms are a frame apart, 9,525 pieces drawn for the
device's 9,520; and in SBattle a pen lifted within a tick of the game's
turn, one every fifty ticks, is taken before it by ours and after it by the
device, and its energy differs from there.

Every program was then played at twenty new seeds, and fourteen more second
plays recorded. One found what several gaps had been put down to: a program
starts with the registers the system leaves it, and four programs, traced
instruction by instruction as they start, find the same there but for their
stack's size and base. Pick-A-Pair works out a card's row from a D4 it sets
the low half of, and takes no tap on the device; ours, whose registers were
nought, played on. They are set so now for an installed program, and iRogue's
opening message and the check box of List come out as the device's: three
gaps fewer. What the system's calls leave on the stack is still
not modelled (JStones), nor what lies past its globals (Pick-A-Pair, later in
that play). Add Assist's fatal alert was the device's already
(`corpus/addassisreset`); a second tap at it may be lost there, by a race in
`EvtGetPen` that is not modelled. DicePro's rolls are seeded by the tick, and
its play is left out.

A program come back to from the Launcher finds the same registers but for D6,
by four plays traced, and has them now; the address registers too. The stack
below a program's own is alike as well as it starts, to two bytes in six
programs, and was laid in ours to see: no case changed, the system's own
calls writing over it before a program reads there, so it is left out.

Galax plays. It puts a routine of its own in the level-4 interrupt's vector,
masks all but timer 2, and counts its frames by the interrupts; PalmLoom sends
them now, one a tick, with the timer's status, the pen's bit in ISR and the
buttons in port D for the routine to read. Its eleven pictures over forty
seconds are the reference's (`corpus/galaxkeys`), and its gap is gone. On the
reference a tap ends the game: the pen shows there as port D's lowest bit, the
power button's, and no button shows at all (`portbuttons`). The ROM reads the
buttons from those bits, so this is taken for the emulator's doing and is a
gap, not followed. Galax 2.2 takes its frames from `TimGetTicks`, and its stars
are a matter of the tick: its play is left out.

A picture was 160 rows of twenty bytes on both sides, whatever the display:
of a program in four grays, whose rows are forty, only the upper half was
compared, Galax's eleven above among them. The host and PalmLoom read rows as
long as the LCD controller has them now, and the thirty-two such cases were
recorded again. Twenty-nine agreed whole, Galax's too; Balloon's two gaps
stand; and ChessGenius showed a difference in the lower half: at two bits a
pixel, a field's gray underline is a light gray with no dots under its text,
dots only past it. Froggy, on Galax's engine, plays by the same interrupt
(`corpus/froggykeys`). The host tells a timeline's picture row by row where
its `rows` is set, which finds such pixels.

Six programs in four grays were played a second time: MineSweeper,
ChessGenius, Backgammon and Image Viewer agreed whole at once. Jigsaw Puzzle turned its
display back to grays where the device left it: it keeps an event's type in D1
over `MenuHandleEvent`. The ROM's trap dispatcher works in D1, and leaves four
times the call's number in its low word; so does ours now, for every call by
the table. Puzzle's calls are then the device's, its 27,000 before that
within a tick and a half; two of its pictures and one of PilotCE's, taken half
way through a drawing, are left out or moved. LodeRunner's plays that end in a
fatal alert here end in the same reset there.

What 45 of the commonest calls leave in D1 and D2 is measured
(`scratchregs`). Those that leave the same whatever they are asked, the memory
calls the status register, `StrIToA` its ten, do so in ours too; what turns on
the arguments, of the drawing calls and `EvtGetEvent` above all, is a gap. No
case of the corpus changed by it: JStones reads what is left on the stack.

FPS Utility said 66K of memory was used for the device's 65K. The dynamic heap
as each has it when it asks, chunk by chunk, differs in one: the program's
stack, 3,328 bytes on the device and 4,096 here. That is what the ROM gives a
program with no `pref` 0, as 137 of the 292 fetched are, and the least it gives
one with a user interface. Two gaps are gone. Eight walks through the system's
programs (`corpus/wwalk307` to `wwalk409`), set aside when they differed, had
come to agree by other work and are cases again. Of the corpus, Galax and
Froggy alone take the interrupts themselves.

The dynamic heap was then set beside the device's at each picture of every
program's first play, 2,206 of them, chunk by chunk (`oracle/build`'s
`heapcmp.py`, not a case: the program cannot look while a dialog waits). 1,569
were alike. Two causes made more than half of the rest. An alert's chunks are
made as the ROM makes them: its message, its form with the title alone, grown
by each object and so moved, and ten lines for the message's field. The Tips
show the string's own resource, and no copy of it. Of the 637 that
differed, 299 did still. A third cause made a hundred of those: every call of
the preferences opens and closes their database, whose reference and open record, made and freed, leave two free runs
that are not joined, and a program's start does so once itself
(`prefheap`). 191 differed still, a third of them after another program was
gone to: its stack is its own, made by its own `pref` once the last one's is
freed, below a table of its resources where it is the ROM's. So is it here now,
and a program that names itself to `SysUIAppSwitch` is run again
(`switchheap`). 134 differed then.

The bits kept behind a dialog, unpacked on both sides, show what a program drew
between pictures. ZDoc's had another database's name: `DmGetDatabase` gives
those in RAM in the order they were made, the program's own among them and not
last (`dborder`). `DlkGetSyncInfo` and `PwdExists` open the preferences too, as
iRogue's heap told. 117 of the 2,206 differ now, and those looked into are
memory never set: the bytes past a saved row's width, which are the ROM's stack
(Duel, Senso), and a collector in the program that reads its stack for pointers
(Push).

`DmGetDatabase`'s order had been marked not measured in the code that answered
it, and was wrong. Eighty-eight comments say so of something; those a program
can see are being asked of the device. `oddargs` and `oddargs2` are the first:
`FntSetFont` of a font there is none of sets the standard one, a program's own
place with none defined draws in it, and a font defined past the four places
cannot be set itself; a 3D frame wider than one has each line begin further
back, and no shadow; `FlpCorrectedAdd` counts from the smaller operand, not the
larger, and to 48 where given 0; a resource semaphore can be reserved again and
deleted while reserved. What `PrefGetAppPreferences` does with too little room,
`SysFormPointerArrayToStrings` and the flags a NaN compared raises were right.

More that was marked not measured, `playsmf2` and `tableboxtap`. A tap or a key
stops a tune, unless its options say not, and is still there after; ours played
on. A tune is stopped by its blocking callback's answer too, its completion's
is called at the end, a record is taken whole, and a range of channels is
checked. In a table every item but a text's is tapped only within the bold
font's height, a checkbox's too. The probe's first picture showed two things
nobody had marked: a table's date that has come has a bold "!" after it, and
only a number leaves the font bold for the item a program draws next.

Asked next, and right already: a field with its insertion point put past its
end (`fldpast`), and taps inside a tab's gap (`tabtap`). Read out of the ROM,
and right: `frmUpdateEvent` handled, `TblSetRowHeight`, `LstGetSelectionText` of
a list drawn by its own routine, `MemHeapFlags`. Still refused: a field
recalculated after its text was changed underneath it, not drawn or scrolled,
which shows the lines of the text before; ours does not keep them.

Forms made at random, of objects in every kind, font, size and state rather
than calls in every order: `ctlzoo` and `lstzoo` agreed at once, and the tables
and fields did not. A table's popup item is a popup trigger the ROM makes on its
stack, as wide as its column, in the standard font whatever the item's, and
empty for a number past its list, where ours refused; a field narrower than a
character has empty lines, where ours drew the text whole; a field too short for
a line keeps its insertion point at its start and does not scroll; and
`FldGetTextHeight` counts lines by the font the program has set, not the
field's, reading past the field's lines where that is the smaller.
A field that must grow for text a program puts in is told so and its insertion
point left where it was; one without the focus lets go of nothing; one with no
lines takes no scroll position. And a tap made while a program waits in
`SysTaskDelay`, lost by ours, is there when it next asks for events.

The same of forms: `frmzoo` to `frmzoo5`, thirty pairs of forms of every size,
modal or not, one over another, of labels, bitmaps, buttons and gadgets, hidden,
placed, moved and tapped. Most agreed at once. A modal form's title tapped and
let go of before it is followed is not selected, where another's is: the ROM
looks at its event's point, the form's corner. The pen down in the form beneath
makes that one's window the one drawn in, not only the active one; and a form
deleted, or made active again, after that gives no exit of a window that was
not the active one.

And of what is tapped: `tapzoo` to `tapzoo4`, twenty forms of lists, popup
triggers, scroll bars and menus made at random and tapped at random. Lists and
popups agreed at once. The menu's bar tapped so that its open pull-down closes
and none opens gives a `winEnterEvent` alone, where ours gave an exit too; and a
scroll bar's part tapped scrolls once however short the tap.

And of what is drawn: `drawzoo` to `drawzoo7`, some two hundred calls each of
lines, rectangles, frames, text, bitmaps, copies and scrolls, with clips and
patterns, in the display, a window on it and one off it. All but the copies
agreed at once. A copy over itself, to a place after the one it is from, the ROM
makes from its last word to its first, and only `winPaint` is right there: three
modes draw nothing, and three slip a word to the right with every row. Ours does
as it does.

And of strings: `strzoo` to `strzoo4`, three hundred calls each of the String
Manager, of the measuring of text and of the dates' and times' routines, their
arguments made at random. All agreed but `StrPrintF`, whose flags the ROM does
not put back at each `%`: a `0` fills with zeros every number after it.

And of numbers: `fltzoo` to `fltzoo4`, three hundred calls each of the
floating-point managers. One in seven of the first disagreed: rounding downward
was taken for upward, from a recording where `_fp_round`, which cannot take a
mode back, had left it so; text to a number and back rounded otherwise in the
last digit, and flags were not raised. The arithmetic is now done in integers,
exactly, and rounded once, and the text as the ROM does it.

And the corpus's programs a second time: a second play each of taps, menus,
keys and buttons, for those that had one, the one of twenty that shows the most.
Most agreed as they were, and those that did not told of what no probe had:

- `CategorySelect` puts and sizes its list as `LstSetHeight` does, which it
  calls; ours went by a rule of its own from one sample (`masstrankeys2`).
- Memory is asked for by the program's `SysAppInfoType`, so a program that has
  written over the pointer to it stops there too, or when its insertion point
  is next drawn (`rot13ckeys2`).
- `WinRestoreBits` puts them in the draw window, within its clip, not over the
  display (`bridgekeys2`).
- A popup list paged by a button is scrolled, its rows moved and not drawn
  again, so one that an arrow was over stays cut (`mcslkeys2`).
- The pen put down below the line of a field of a single line is in that line,
  not past its end (`ipcalckeys2`).
- A tap on a dialog's button that the program comes to late, another having
  been made elsewhere since, presses the button and lets it go; and a tap
  lifted before a dialog comes to it is not waited for (`di27keys2`).

Left out, for a seed or an animation's frame: `decider`, `froggy`, `galax`,
`sbattle` and `tinylife`; and the end of `microtre`, whose insertion point's
blink hangs, after a tap in a field with no text, on what the ROM's stack held.

And what the second plays had found in passing looked for on purpose, by
probes made at random: taps and buttons made while a program sleeps, then
an alert, a dialog, a popup list or the form's own events come late to
them (`latezoo`); lists of categories and of 1 to 30 items popped up
anywhere, paged and tapped (`catzoo`); bits saved and put back under clips
in one window or another (`savezoo`). What they showed, mended:
`WinSaveBits` saves from the draw window, by its clip, not from the
display; bits it kept compressed cannot be cut on the left or above, and
the ROM stops with "Invalid Params" where a clip does (`savedcut`); a
loop come late reads the keys and the buttons before the taps, whichever
were first; the pen put down with no window active makes the one under it
so; and `CategorySelect` leaves the trigger and the name it was given
where the item chosen is the one selected already. One row of bits saved
runs past its chunk on the device and spoils its heap: not modelled, and
the probes save two at least. Then drags, typed text, the menu's key and
buttons come late to by a form of a table, a field of lines, a popup
trigger, a scroll bar and a menu, by a form popped up over it and by a
dialog (`busyzoo`): a drag over before the program comes to it is the pen
down and up at once, and nothing follows it; the pen is found where the
last drag or tap made since left it, whichever is handled; and a tap
waits for as long as keys go before it. A tap below the last row a field
has room for is on that row; and a menu's item come to with the pen since
on the bar gives the bar the tap, the menu left open. And bits
saved and put back with a dialog drawn and erased among them (`dlgzoo`):
what a form or a popup list saves, erases and frames is what the display's
clip leaves of it, put back at the corner the clip leaves then; where that
is nothing, or 4,000 bytes or fewer are free, it saves nothing. Two rows of
sixteen across spoil the device's heap as one row does. Not modelled: a
form erased with nothing saved, over another that would be drawn again. In a field of several lines, text inserted with its NUL counted
hangs the device (`fieldnul` has a field of one): not modelled.

File streams (`filezoo`, three seeds: opened in every mode, written, read,
sought, truncated and used up across a block's end) agreed at the first
comparison. Resources of two databases open at once (`reszoo`, four seeds)
did not: `DmGetResource` looks through every open database of resources,
the last opened first, where PalmLoom asked the last alone, and
`DmGet1Resource` passes over databases of records opened since. Both set
the last error each time. What every other call of the data manager leaves
of the last error was asked then (`lasterr2`): those that open a database,
find one or ask for a record set it, a sort among them, and the rest leave
it be. Events and keys queued, replaced, flushed and taken with no form
shown (`evtzoo`, three seeds) agreed at once, and programs' preferences
and the system's (`prefzoo`, three seeds) in all but the last error: each
call opens the preferences' database, which clears it, and looks for a
resource, which sets it where there is none yet.

A program of five forms, gone to, popped up, returned from, drawn again,
saved and closed by an event loop, its menus changed and opened
(`flowzoo`, five seeds), drew every picture alike, and its windows' events
apart: the device keeps one window to be left and one to be entered, and
`FrmSaveAllForms` and `FrmCloseAllForms` make each form the active one with
no window made active; a menu showing as its form goes, or as the form's
menu is changed, leaves no window active. A form whose handler answers that
it handled `frmCloseEvent` is left open by `FrmCloseAllForms`
(`closekept`), and each window leads by its `nextWindow` to the one made
before it.

The same program with fields, taps, keys, and alerts and dialogs opened by
its handlers (`livezoo`, eight seeds) parted in one thing, in the first
four: a character typed at the end of its line is drawn alone, and a label
under the rest of the field stays, where ours drew the line again.

Fields of several lines over labels (`underzoo`, eight seeds), typed in,
changed, selected, scrolled and moved through by the arrows, tell which
lines are drawn again: those alone that a key, a backspace or `FldDelete`
changed; a line scrolled moves the pixels there and draws the one come in,
which ours did not draw at all for an arrow. Found with them: where the
field is scrolled to as the insertion point goes above it, as a word goes
up from its first line, and as a key is typed with it out of sight.

The same fields tapped and dragged over (`penzoo`, four seeds): what the pen
selects is inverted alone, a drag out of the field that scrolls it moving
its pixels, where ours drew it all again. Not modelled: a field scrolled by
`FldScrollField` past its last line, where `FldScrollable` says it cannot
be, and then typed in, breaks its lines from there.

A program of a table of records as To Do's, a tick box, a number or a popup
trigger, and a text edited in place, tapped, typed in and paged (`tabzoo`,
eight seeds), parted in two things: a key that scrolled a field with no
scroll bar told of it by a `fldChangedEvent`, and the insertion point was
moved with the rows as one grew past the table's foot. And the pen held
still in a drag was said to move every second tick (`penwait`): a
`penMoveEvent` comes only where it has.

A program as Memo Pad's edit view, a long text with a scroll bar, a category
popup, menus and their shortcuts over lines of its own (`memozoo`, twenty
seeds), parted in two things: a character typed over a selection that began
above what was shown left the field showing lines its text no longer had, and
the next one stopped PalmLoom; and a character too wide for the last line
shown, at its end, tells of a change as a scrolling does.

The calls no random probe had made (`leftzoo`, eight seeds: a form's arrows,
gadgets' data, the insertion point's height, a table's scroll bar, bounds and
fonts, the keys' mask, the active state) parted where a Boolean is neither
nought nor one: twelve setters take its lowest bit, and an arrow given two is
drawn able to scroll and is not. `KeySetMask` keeps a byte. And arrows shown
on a form that is not are drawn. An insertion point of a height below nought
is not measured, and stops a program.

Programs as the Address Book's list (`addrzoo`, eight seeds: rows the program
draws, a field that looks a name up, arrows that repeat) and the Date Book's
day view (`datezoo`, ten: texts edited in place, rows put in and taken out)
parted in one thing: a text in a table's last row, less than a line of it
above the table's foot, is not drawn at all.

Of what stopped a program here as not measured, most needs memory to run out
in the middle of a call. One that a program comes to by showing an alert is
measured (`lowsave`): with 4,000 bytes or fewer of the dynamic heap free
nothing is saved behind a dialog, and as it goes each form it covered is given
a `frmUpdateEvent` straight to its handler, the clip what was covered, and
`FrmHandleEvent` if that does not take it. A hard button masked by
`KeySetMask` gives no key, as it goes down or is let go, though
`KeyCurrentState` tells it (`keyhard`); `FrmDoDialog` with a table whose rows
the program draws or loads (`dlgtable`) agreed as it was.

Every program of the corpus played at random sixteen times more, in PalmLoom
alone: seven stopped it. Five of those sessions, recorded, agree now
(`corpus/5x5stop`, `appmanstop`, `databasestop`, `directlistop`,
`tgtelnetstop`). A search for a database that finds none leaves the card and
the ID nought, which AppMan goes by; `DmSetDatabaseInfo` refuses a name taken,
empty or too long, and leaves a database of the ROM's as it was (`setinfo`);
an odd handle is the processor's address error, "Fatal Exception". The Net
library opens, counts how often, and with no interface up finds no host by
name, connects to none and sends nothing, each its own error (`netlibopen`).
Not done: the Network panel's Connect, which wants the PPP interface's
settings kept; PilHack, which shows low memory.

Third plays of the corpus's programs, those with the most different pictures
of seventeen seeds, recorded (`corpus/NAMEkeys3`): of the first forty
thirty-one agree, none of the rest by a fault found. Left out: BigClip, which
scrolls a step each time the insertion point is due to turn, a menu opened as
one was due; AlphaQ, Balloon, Maze Race, PiloWorm, Plumb, PocketRace and
RingTris, which move by themselves; Caviste, which shows memory never set.

A button `KeySetMask` has masked is given to nothing that waits inside a call
either: it pages no help and no popup list, and the first hard button ends no
alert (`maskdlg`).

A full replay with its lines counted (LLVM's source coverage) ran 96.7% of
`palmloom-os`; of the rest, refusals aside, what a program can reach is being
probed. The first of it found three faults (`unrun`, `openmodes`). A database
open to write is opened to write by no other, and one open exclusively by
none; what a program leaves open is closed as it ends, or Connect 4 could not
open its own again. A tune's step is a beat's part, rounded, so many times,
so that tunes are some hundredths of a second shorter; and a tune with a note
of no status, or a system message begun by 0xF7, is none. Right as they were:
a file opened twice but for that, `FrmActiveState` with no form active, a
field's and a table's events handed on, a repeating button left and come back
to, and a dialog's check box, popup trigger and push buttons.

The next of it found three more (`unrun2`). A database no one has open to
write was changed all the same: on the device each call on its records is
fatal, in its own words, but for the sorts, which answer 516, as removing or
renaming a resource does; a new resource is nil. `FntWordWrapReverseNLines`
came back to the position where it was asked for no lines, and not to a line's
start. A character typed that needs a line more than a field shows was scrolled to,
and the field drawn whole once it had grown; the device scrolls nothing, hides
the insertion point till the field has grown, and then draws the new lines
alone; so does the keyboard's Done where its text takes more lines or fewer.
It shows where a table's row is edited till it is taller than its
table: that erases a rectangle of negative height, which is the rows above it,
and the foot of the line before is not drawn again. Right as they were: files read
by negative sizes and destructively, a window off the screen there is no room
for, a bitmap with a table of colours, and the memory calls of chunks they are
not for.

And the next, 96.8% run, found three small ones (`unrun3`, `macrokeys`). In a
shortcut's expansion a byte 2 and the one after it type nothing, where they
were typed. A table not to be edited takes no height's event from the form
whose focus it has; such a program was stopped. And `ErrLongJump` with nought
answers 1. Right as they were: text dragged over and back to where the drag
began, a table's label left while another is selected, a row grown till rows
are taken off the table's top and made shorter again, a shortcut's key in
hexadecimal digits, and what is fatal of a table with the focus, a form with
no handler or none to return to, `FrmActiveState`, the clipboard's formats and
a full event queue.

Two more came of the next (`unrun4`): a menu's item with the bit that hides it
from Palm OS 3.5 on was not shown, where 3.0 never looks at the bit; and a
packet waited for on a serial link's socket that is not open is fatal, "Can't
find refNum", and not an error. The link is open
once as a program starts, by the system, and three calls of its sockets were
not there. Its other errors were right, and so was what `MdmHangUp` sends, seen among the records, which go out by the same
port: a space, `+++` and `ATQ0H0`.

The next (`unrun5`) filled the storage, and PalmLoom's was full after eight
records of 60,000 bytes where the device's takes 32: its heap told of two
megabytes and had half of one, the program's code and the engine's other chunks
after it. Those go down from the RAM's end now, where the device's heap has the
program's own database, and the heap is the device's size. A record there is no room for, or of no bytes, is nil and an error, as is
one that cannot grow; one locked that would have to move is fatal. And a file
stream keeps hold of the block it is at, busy where it is written, till it goes
to another or is closed, flushed or truncated. The program's `code` 1, asked
for, is the code that runs, where PalmLoom had made a copy; and the display's bits are
in the dynamic heap, in the chunk of 6,400 bytes the heap's walk had shown.

What else a program meets with the storage full (`unrun6`) stopped PalmLoom,
and answers as the device does now: a database, a resource or an entry of a
database's list there is no room for is `dmErrMemError`, a resource that cannot
grow nil with the memory manager's error, a preference not kept, or left as it
was. And a handle or a resource of no bytes is never made, full or not.

The dynamic heap full (`unrun7`) showed a worse fault: a field's text that could
not grow was written all the same, over what came after it. It is fatal on the
device, as are a window, a form, the clipboard and an array of pointers with no
room, each in its own words; a database is not opened, and told of by an error.
`FtrSet` with no room is fatal by a fault of the ROM's own, its chunk unlocked
twice. A field whose text is a record's, as Memo Pad's is, with the storage
full (`unrun8`) brings the system's alert, and the text is refused with the
selection as it was; the change that failed is counted in the database's
modification number all the same.

An installed database (`installeddb`) had its next record given an ID from the
start again, where the device's seed has moved on by a record for each put in
it: a program that finds its records by ID could have found another's. The seed
itself is read out of the ROM now, `SysRandom`'s number, the ticks and the
seconds, one against the other; and a database installed beside a program draws
one of `SysRandom`'s numbers, so a game with a file of its own had another
game dealt than the device's. An installed program's own database is dated as it
was installed, not as its file says.

Nothing woke the device once off, here or on the reference: MAME leaves low the
line of port C that the ROM reads as it wakes, and sleeps again by. The
recorder holds it high now, but for the scroll button, which the ROM takes out
of what wakes it and MAME does not (`host/record.lua`). Off by `SysSleep`, the
first hard button wakes it (`wakeup`): its ticks stood still and its clock went
on, and the button's key has the modifier of one that turned it on. An alarm
on a whole minute, as the Date Book's are, wakes it too. One within a minute
does not till the next minute turns: the seconds the ROM counts stand still
while it is off but as a minute does. (Held to MAME alone it woke at once and
waited as long again: MAME shows a masked interrupt in the register the ROM
looks at, by which every minute woke it. The recorder leaves that out, for the
routine that wakes the device alone.) The other hard buttons stop the
reference's emulator.

Auto-off is done now (`autooff`): with nothing done for as long as it is set to,
two minutes as the device comes, the system's timer, which runs every 500 ticks,
queues the key `0x0114`, and each tick after till something is; `SysHandleEvent`
turns the device off by it. The pen, the buttons, an alarm and
`EvtResetAutoOffTimer` count it again; a program's own keys do not.

It turns itself off while a call of the system's waits as well (`offdialog`):
Tips, a popup list, an alert and a dialog are there still when the first hard
button turns it on, where that button is the running program's or is masked by
`KeySetMask`, which does not keep it from turning the device on. Where it is
another program's, the dialog ends as the device comes on. The popup list closes
by the key that turns the device off, nothing chosen.

`EvtFlushPenQueue` with the pen down lets go of its stroke so far, as games call
it at a `penDownEvent` (`penflush`): the pen goes down again where it is at the
next sample, every second tick, and if it is lifted before one no `penUpEvent`
comes. Ours left the stroke whole, and refused one in the writing area. A stroke
there is followed now as one over the display is: a program that does not give
its `penDownEvent` to `SysHandleEvent` has its moves and its points, where ours
passed its time first. `SysHandleEvent` given a `penUpEvent` whose queue was
flushed since is not measured. In the built-in applications the device turns
itself off and on as it does elsewhere, a menu open too (`offapps`, `offapps2`:
nothing to mend).

`SysQSort` of a comparator that answers at random, as games shuffle by, runs up
to the array's end as the ROM's does (`shuffles`), where ours stopped the program
at once. Further, or past the beginning, some one in a hundred of them, the ROM
moves memory by less than nothing and does not come back: ours stops there. The
day of the week is the ROM's own sum now, for days there are not and years before
1904 and from 2100, and a year of one digit is two. Beam receiving turned on from
`ExgDisconnect`'s alert says there is no infrared hardware, and changes nothing
(`exgyes`).

Another program installed can be started. Ours knew only the ROM's
programs and the case's own: `SysAppLaunch` of any other stopped the run,
and `SysUIAppSwitch` to one, which is how the Launcher starts what is
tapped, was let pass, the run ending where the program returned. Both now
take a program's header and resources from its database in RAM (cases
`offplay` and `offplay2`; `corpus/twoprograms` and `corpus/twoprograms2`, a
game left for the Launcher and another tapped there). The same probe was
played over the collection's 288 programs, each turned off by the auto-off
time, woken, tapped and left: 276 could be recorded, and 247 of them agree
in every picture. Of the others, three were looked at and are the insertion
point's blink within half a tick of the picture, and two tick boxes from
what they never set, `List` from its stack and ` ALARM` from a register;
21 of the other 24 call `SysRandom`, and were not looked at one by one;
Knight shows the time, a digit apart; PilotHack reads low memory ours does
not fill, and TinyLife memory it never set.

Alarms go off as the ROM has them. Its `TimSetAlarm` lets one not two
seconds ahead go off at once, and one going off takes with it every other
due within two seconds, one key queued for them all; ours had each wait for
its own second and queue its own key. And the key comes from the same call
of `EvtGetEvent` the programs were launched in, before the window event of a
dialog shown by one: ours gave that first. An alarm of a program installed
that does not run was refused before the last change and is measured now,
its alert shown over the program that waits (cases `almsoon`,
`almtogether`, `almother1`, `almother2`). One that looks for its database's
ID where it never kept it stops the device; ours stops for two of the three
met, and goes on for one.

An alarm goes off in a program that asks for events with no time to wait,
as a game does over and over: ours looked for one only as it waited, and
there it never came (case `almpoll`). And the Launcher's Info reads the
header of every program installed, not the first alone: ours stopped at the
second's (case `corpus/launcherinfotwo`; its Delete and its Category with
two installed agree, `corpus/launcherdeletetwo`,
`corpus/launchercategorytwo`).

Two programs installed agree further, with nothing to mend: Find over both
(cases `corpus/findtwo1` and `corpus/findtwo2`), one listed, sized, opened
and launched without globals by the other and given a hard button (`other1`,
`other2`), and a program that lists the others (`corpus/appmantwo`; eleven
more such played once and not kept). Records shuffled by `DmQuickSort` with
a comparator answering at random agree too (`dmshuffle`, `dmshuffle2`), but
for about one sort in sixty, where the device stops, and ours.

An alarm come due as the pen is dragged goes off between two of its moves;
ours had it wait for the pen's lifting (case `alarmpen`). It agrees come due
with the pen held still, as a stroke is written, as a button is held, during
the system's alarm sound, and in a program that only looks at the pen and
the keys, which is told of it once it asks for an event (`alarmstroke`,
`alarmsound`). A program that polls with no time to wait agrees as keys, a
button, the pen, the auto-off time and the low battery come (`pollkeys`,
`pollpen`, `polloff`, `pollbattery`). And Find cancelled with no form up
left the program the window event of its opening, which its own loop takes
(`findleft`); dialogs with a form up agree (`dialogleft`).

An alarm whose alert comes up over a menu, the keyboard, or a button, a
list, a scroll bar or a field held agrees (`alarmmenu`, `alarmkeyb`,
`alarmheld`). Over a popup list, which closes with it, ours left the program
window events too many where the form's own enter was still to come
(`alarmlist`, `alarmlist2`). The Tips and Graffiti Help left the pen's point
in the display's coordinates, not their window's, in the window events after
them (`dialogsleft`, `dialogsleft2`).

The first hard button, the auto-off time and the low battery's key agree
over a menu, a popup list, the keyboard, Graffiti Help and (but for the
auto-off time) a button held (`buttonover`, `offover`, `offover2`,
`batteryover1` to `batteryover5`), now that the window events after say
where the pen last was in the window that closed. A button's key was said a
double tap however long after the last; it is one within `KeyRates`' delay,
two seconds, the pen not down between (`buttontwice`). The keyboard closed
some six ticks late, what is under it put back being charged twice
(`keyboardclosed`); the events after Set Time, About, the keyboard and the
Phone Lookup agree (`dialogsleft3`, `dialogsleft4`). Not followed: a button
let go while the pen is down gives no second key under MAME, whose interrupt
as it is let go is what makes that key at all.

Set Date and Set Time left the program the window events of an alarm's
alert shown over them, which their own loop takes, and said the pen was at
0,0 where a key ended them (`alarmover1`, `buttonover2`). An alarm over the
Tips, About and an alert agrees, and hard button 1 over all five
(`alarmover2`); so do the scroll buttons' double tap (`scrolltwice`) and the
events left after a category is chosen, none is, or Edit Categories is left
(`categoryleft`).

Graffiti written and a key typed over the Tips, Set Date, About and an alert
agree, and they and a scroll button with a menu open (`writeover`,
`writeover2`); so do the auto-off time over Set Date, Set Time, About and an
alert (`offover3`, `offover4`), the low battery over the first three
(`batteryover6` to `batteryover8`), and an alert, the Tips, Graffiti Help,
the keyboard and Set Date over a program's own dialog, from its handler
(`dialogover`).

The programs of the collection were each run twice by a program of the
probe's, with Europe's formats and the clock at the end of 28 February 2004,
and left by Applications. Of the 270 whose recording came to its end 63
parted; six causes were the system's. A program that launches another has its
own registers again after (`twiceplay`), and the databases the other left open
are closed (`twiceplay2`). What adding an event leaves in D0 is how far down
the draw window is: programs that take `FrmGotoForm`'s for an answer quit at
once when run again with a menu left open (`gotoregs2`, `twiceplay3`). The
insertion point is in the field with the focus after an alert, wherever text
was inserted before it (`insptalert`, `twiceplay4`). A form's handler finds
nought in D3 as all forms are closed or saved (`handlerregs2`, `twiceplay5`).
A dialog whose form a close event left over has deleted goes on to its end
(`twiceplay6`).

Much that looked like games dealt by chance was ours being early. Setting the
clock wakes what waits, begins the auto-off time again and never sets the
first second of a minute, the next instead (`clockwakes`); setting a
preference takes 1.34 ticks, the clock 3.9 more for each program installed,
and a search for programs its time for each (`trapcost39`, `trapcost40`). With
those, and the seconds where the device has them (`clockwakes2`), programs
that take a seed from the clock play the same game, and 25 of the 270 part,
not all explained. BJ11's and PalmJongg's second runs part by
midnight: the ROM's interrupt then waits for the clock's second to turn twice
(+$19464), and no tick passes for two seconds (followed since: `midnight`).

Lining up the calls of a program as the device makes them with ours, and
looking where the time between them parts (`oracle/build/drift.py`), found
four things charged wrongly or not at all: launching an installed program by
`SysAppLaunch`, 130,500 clocks and not the 208,000 of the ROM's own
(`launchbeside`); `SysQSort` and `SysInsertionSort` past their comparators
(`trapcost41`); the Tips, which take 8.6 to 19.6 ticks to open, a tap made
meanwhile waiting (`trapcost42`, `launchbeside2`); and `FrmShowObject` and
`FrmHideObject` of a label, a field or a bitmap, which draw and erase
(`trapcost43`). 21 of the 270 programs part now.

The system's handlers were charged for nil events alone. Of a key, a pen's
event or a control's they cost as much or more (`trapcost44`), as do the
keys' queue and its keys (`trapcost45`), and a pen lifted ends a wait 0.03 of
a tick later than its time's end does: Maze Race's moves are the device's
again. A picture asked for some way into the tick that ends a `SysTaskDelay`
was taken before the program drew in that tick, and now is not (Fin Line). A
tick's edge at the start of `HwrDelay` counted as a turn of its timer, and no
longer does; the game tj, of 25,000 such delays, still falls 0.04 per cent
behind, which earlier errors had hidden, and is a gap.
With these right, two games that had agreed by luck parted, each for a cause
of its own: a button given a tap lifted already waits for the tick's end, as
`EvtGetPen` does, before it sees so (Road); and `MenuHandleEvent` with a menu
loaded goes past each of its tests, 108 clocks more of a nil event, which a
game that times its falls by its turns feels (Blocks).
A character typed cost 16,500 clocks too much, and twice that in a plain
field of one line (`trapcost46`); a button let go took nothing, and one
followed kept its place in the tick where the device wakes at each. And
`WinDrawBitmap`, traced step by step, is one rule where eight were fitted: a
part, a part a row, 340 below the top row and 347 less of a bitmap above the
display in memory, with 117 by where the stack is, which is what made the two
halves of `trapcost32` differ. PAC, drawn in tiles, was four ticks behind in
500 and is within half a tick.
Seven more older cases parted as these came right, each for its own:
`FrmEraseForm`, `LstDrawList` and `LstEraseList` cost nothing when a program
called them; a tap on a silkscreen button kept its place in the tick, where
the device is woken at the next; each `FlpEmDispatch` was some clocks short,
0.6 of a tick in Spirals' first hundred and thirty; and the preferences'
calls walk the heap twice, 25,000 clocks in a game of 177 blocks; and
Find's form was charged its drawing twice, 2.6 ticks. Four pictures taken as the insertion point turned, or in the midst of a drawing,
are taken a moment from it.
`EvtEnqueuePenPoint`, called by a program, is not answered yet.

The sweep of the 270 programs, traced call by call, gave two faults. The
`nilEvent` that `EvtWakeup` has coming (and `TimSetSeconds`, which calls it)
is taken by the next wait of any kind, a dialog's or a popup list's own too;
ours kept it for the program, which drew itself once more (`wakeinside`,
FPSUTPR3). And `WinDrawLine`'s cost was fitted to a dot and two long lines:
short ones down were 691 clocks too dear, and ones aslant by their longer side
only. It is now by rows, words or steps, with what its clip leaves out
(`trapcost47`). Maze Race then parts at one picture, its walls' sort 0.22 of a
tick short by the program's own comparison: a gap.

`WinDrawBitmap`'s cost is no longer fitted. Not compressed, it is 7,494 clocks
and the ROM's own copy loops, counted as they already were for
`WinCopyRectangle`: 86 shapes at sixteen columns each to within 2 clocks
(`trapcost48`), and every older probe with the same figure. Compressed, a row
has one rule, by its bytes, those that change, and whether it reaches a word
of the window's more than its own (`trapcost49`), counted from the display's
edge and not the form's. A resource of the system's costs by its place there,
or by a pass through all 125 where it has none. Three gaps closed by it
(`trapcost32`, `trapcost33`, one picture of `tjtaps`), and Pocket Racer's race
keeps time.

Midnight is followed. As the clock's day turns the ROM's interrupt lets no
other in until the second has turned twice: two seconds pass, one tick is
counted, and the clock goes from 23:59:59 to two seconds past (`midnight`).
PalmJongg's and BPM2Delay's second runs, which pass it, agree for it. A program
launched beside another left its globals and three chunks behind it in the
dynamic heap, some 1,700 bytes each time; they are freed as it exits, and are
the sizes `SysAppLaunch` makes, not the first program's (`launchleaves`,
FPSUTPR3). A form it leaves open stays, as on the device. What a list costs to
draw no longer reads its choices as texts where the program draws its rows.

A program launched beside another costs what its file says: the launch and the
start-up look for its `pref` 0, `code` 1, `code` 0 and `data` 0 one resource at
a time, and clear and unpack its globals (sixteen programs traced call by call).
The same for each program `TimSetSeconds` tells of the time, which takes longer
the second time and the third. A search for databases gone on with costs by
where it is, among memory's or the ROM's or from the one to the other, and an
application's preference by whether it is kept and how many are kept before it
(`trapcost50`, `trapcost51`). Programs installed with another keep within 0.03
ticks of the device from their start through a launch, and Bridge, which deals
by the ticks, deals the device's hand.

Returning from a form costs by the objects of both forms, the closed one's menu
and its fields' texts, where it was a flat figure; the chunk that keeps the bits
behind a form is looked for through the heap; and `MenuInit` was charged twice.
Bridge and Match-12, run twice with the clock moved between, agree in full
(`twicebridge`, `twicematch`).

A tap asked for by a probe falls at a frame of the host's display, and a few
hundredths of a tick in when it is asked decide which, and so whether the
digitizer is read on even ticks or odd: Invaders and its like, woken every third
tick, wait for the reads or not by it. `PrefSetPreference`, the launch and
`DmOpenDatabaseByTypeCreator`, by the databases there are, are nearer for it.

Setting the clock tells every program: the one that runs, as a subcall, and
those installed beside it are run with `sysAppLaunchCmdTimeChange`, three ticks
on and two and a half apart (`timetold`); the ROM's own are charged for and not
run. Space Trader, told so while Preferences shows, sets the screen's depth to
what it is, which wiped the screen and on the device does nothing.

A tick is 165,804 clocks, not a hundredth of a second's 165,806, and its edge is
where its interrupt falls, 2,790 clocks before the digitizer's read is traced:
over ninety seconds the host's frames move by a tenth of a tick against the
device's. Every cost fitted from a trace by the edge taken before was up to
3,000 clocks out. By the true one the start of 205 traced cases, the waits of
`EvtGetEvent`, the pen's going down and lifting, `TimSetSeconds`, `AlmSetAlarm`,
`FtrSet`, `EvtFlushPenQueue` and a program launched for an alarm are charged
anew, and a wait called in a tick's last 7,600 clocks is a tick longer (1,186
waits, the edge known to some five clocks).

By the true edge each call's clocks in fifty programs' traces were set beside
PalmLoom's, call by call, and where every one parted by the same amount, its
cost was mended: some sixty calls, `MemHandleLock` 128 too dear in each of 4,800
and `MemPtrUnlock` 186 too cheap in each of 3,500. What `EvtGetEvent` and
`SysHandleEvent` cost of each kind of event was read out of the ROM and is now
within a few clocks of it: a window's change, one from the queue, the pen's, a
key's, the click of a system's key. A rectangle erased or filled costs by the
words of 16 pixels its rows touch and only as its clip shows it; the insertion
point's turn, a menu not yet loaded, the digitizer's short reads as the pen comes
and goes, and a button's tap are counted. An insertion point due a tick before a
wait called late ends is no longer turned in that wait. Blocks, Pocket Racer and
a maze race now keep the device's pace closely enough to agree throughout their
recordings; PAC's game and two of the road's pictures, gaps till now, agree.

What the pen does in a control, a field and the silkscreen was then set beside
205 programs' traces. A control let go of takes what its turning back takes, by
its style, its frame and its size, from 15,000 clocks to 45,000, where all took
20,000; a field or a control looks at the pen by what has the focus; the
silkscreen's button gives the program back 10,700 clocks past the tick it is let
go of at, not 20,000. `FrmInitForm` is charged by its resource's place, its size,
its objects by kind and each list's items, 173 of 197 forms within 600 clocks.
The battery's check shares the digitizer's read with the pen's: 54,300 clocks of
a tick the pen is looked at in, 60,000 of any other. PAC's loop, 1,260 ticks of
it and its game, keeps within a hundredth of a tick of the device's.

The interrupts within a tick are counted where they fall: the clock's, 1,298
clocks at each second of the device's power on, and a hard button's, 5,640 as
it goes down and as it is let go; the tick's own takes 1,158. The pen followed
by a menu, a field or a form's title is found lifted 14,100 clocks into its
tick, and `SysTaskDelay` comes back 4,233 into its last. A menu closed with
its item chosen costs what the device's does, most within a few clocks, and a
field tapped within some 2,000. `MemHandleNew` and `MemHandleFree` are counted
from the heap's own loops, and some thirty calls more by the whole clock, from
the means of their repeats in 205 programs' traces. A key typed while
`EvtGetEvent` turns the insertion point waits for its next call, as on the
device. Balloon's and BigClip's gaps closed; `trapcost4` has one more, the
battery's check falling in another of its loops. Of the sweep's 270 programs 14
still part.

`TimGetSeconds` is told the clock's second as the device's turns, within its
tick, and costs 2 clocks a bit set in the hours since 1904 and the minutes,
which it multiplies: Dali Clock's loop, half a tick off in 60 before, keeps
within 0.003 of a tick for its 5,800 calls and ends at the device's read. An
alarm goes off as its second turns (`almtogether`). The time set has the next
event asked for look through the alarms, 33,360 clocks, and `DmDatabaseInfo`
copies the name it is asked for, 30 a letter. The sweep's 270 programs still
part in 14. What making a database costs is known to come of where the storage
heap has room for its header and its directory; PalmLoom has an average of it,
within some 6,000 clocks in most programs and up to 16,000 in others.

The pen put down interrupts the program at that moment, 3,256 clocks in every
call it came in the middle of (eleven of seven programs, each within two), and
7,558 more at the next tick; PalmLoom took 9,900 at the tick. EightBall counts
the rounds of its shaking by the clock, and went round once more here than on
the device: it agrees now, and the sweep's programs part in 13. Hiding a
control costs what erasing it does, up to 32,500 clocks that were not counted;
setting one, what its mark or its inverting does; and choosing one of a group,
the objects looked through for the one that was on. A round corner of four
pixels costs 20,300, not the 15,800 taken from those beside it.

**What a form takes to draw, object by object (2027-01-01).** Every object of 300 forms drawn by some 190 programs was paired with the same one on the device, by the call each kind of object begins with. Titles, labels, controls and bitmaps are now charged by their letters as well as their frames, most within a few hundred clocks; a field is drawn a line at a time as the ROM draws it: measured, its rest erased where it was shown, drawn within its clip, underlined. `FldSetText` of a field of one line lays nothing out (18,000 clocks less), and of one with no text before makes a handle for its lines, by `MemHandleNew`'s own steps. `FrmGotoForm` queues a third event where a form is open. A tap that is over before the program next asks, after a wait the pen ended with a `nilEvent`, was lost: it is given now (Tank!, whose shells are aimed by taps). The digitizer's reads before the pen is said to be down take their own time; a field tapped with the pen lifted already waits a tick; forms closed, and a form left with its menu made, and the keys to the Launcher and the Calculator take what they were traced to. Of the 270 programs swept, 13 part: `bm` agrees now, and MazeRace's second maze, drawn by the tick it is asked at, does not.

**The device's storage heap, followed for its costs (2027-01-02).** A new record or database costs what finding room for it does: 1,545 clocks, 64 for each handle held, 70 for each chunk passed, 84 for each free run too small and 155 to part the one taken, read out of the ROM and exact in the heaps of six programs dumped. The heap before a program is installed is the same for every one, so PalmLoom now keeps a copy of it beside its own (`memory/ledger.rs`), puts the program in as the installer does, and follows it after: of 160 first records of some 50 programs, 131 searches come within 20 clocks of the device, where an average had been taken. Nothing a program can ask is answered from it, and it is let go where the heap is compacted. A database's name is compared with each there is, by the letter. Also: the pen looked for on a silkscreen button once lifted waits out the tick, and a tap a program comes to late is not read from the digitizer after its lifting. Pac makes all its 50,847 calls in the device's order to the end of its run; three of its pictures part still, one looked at by its rows and that one ghost half drawn.

**Preferences, handles and menus by the device's heap and pen (2027-01-02).** The copy of the storage heap now has the preferences' two lists in it, and the header of a program installed beside another once, not twice. Its search is the device's in all of 19 preferences kept for the first time, which are charged within some 3,000 clocks where they were up to 20,600 out; `DmNewHandle` is its search and 6,580 (77 calls, all but a few within ten of one another). A record's list is asked whether it must move after the record's own chunk is made, which may take the room behind it. A pull-down closed under the pen has its title turned back and the bar made active, and an item chosen its event queued: 8,100 and 3,200 clocks not counted before (200 of them; what is left is where in its loop the pen is found lifted). FreeCell, which deals by the tick, now parts in the sweep: it asks for the ticks 3,300 clocks from an edge, and agreed by two errors against one another.

What a form costs to draw was wrong wherever it held a list, a table or a scroll
bar. A list was charged 25,000 clocks and a table 49,200 whatever was in them,
and a scroll bar nothing, where the one of `offover3`'s form takes the device
106,000. A list now costs its frame, its rows' texts and the row chosen; a
table's rows, and the strip erased below them, are charged as they are drawn;
and where a program draws the rows itself, what comes after them in the form is
charged after it has. Of nine forms with tables looked at again, seven are
within 5,200 clocks of the device up to the program's first row, and the others
8,400 and 15,600 out; many such had been some 50,000 out. An arrow of a list is a guess, and what the system's own table items cost
is only roughly known.

`offover3`, which had agreed, then parted by a tick, and had agreed by errors
that cancelled. A probe is put on the device a byte at a time where its
resources begin at an odd place, at twice the clocks, which ours did not know
(53,000 of `offover3`'s launch), and each resource past the fourth costs 55,000,
or 78,000 past the tenth (fifteen probes traced). And the recorder holds a button
of 300 milliseconds for 18 of its frames or 19 as its own sum rounds: ours now
makes the same sum, which tells all 2,124 presses in the logs.

Drawing in two bits a pixel was timed as if in one. Chess Genius's and Lode
Runner's forms were drawn 61,000 to 364,000 clocks too soon. Each letter goes
through a path of its own there, read out of the ROM and counted: of 104 texts
the two programs draw, 103 are within 2 clocks of the device. Titles, inverted,
go a slower way still, each row widened by a call. Of a bitmap that comes in both
depths, the one of two bits is drawn, where ours reckoned the other. The screen
saved behind a dialog and a rectangle erased have twice the words a row. The
forms are now 1,400 to 24,500 too quick, and Lode Runner's under 12,000.
Rectangles inverted in two bits a pixel have not been looked at.

A form closed through its `frmCloseEvent`, as `FrmGotoForm` has it closed, was
charged for its deleting and never for its erasing, 62,000 to 70,000 clocks of a
whole screen. `corpus/plumbkeys` then parted, its tiles a tick late: it had
agreed because calls that cost too much made up for it. Those were a frame about
the whole window, charged for the sides that do not show, and the erasing of a
single column. `AlmSetAlarm` taking away an alarm the program has not is 21,160
and not 50,200; `DmSet` goes by its length (20,000 more for Tipu's 2,944 bytes).
A hard button a play presses is held for as many frames as the host holds it.
Most closings of a whole screen are now within 5,000, a few 13,000 out.

The same closings looked at call by call: a field's text freed is 11,300 clocks
and where its lines start 4,900 more, where every field was charged 16,100; a
menu let go of is 6,700, and the focus given up what `FldReleaseFocus` takes,
neither charged before; and the erasing's own steps had been counted twice. All
63 closings of 30 cases are within 1,650 clocks, 58 of them within 700. It
showed in `corpus/pocketrakeys`, where the reference reads the clock a
three-hundredth of a tick before its edge: the keys looked at after a hard
button are 6,662 clocks a tick and 5,555 at the fifth, not 7,000.

A tap that was still down as a program flushed the pen's queue, and was lifted
before the program asked for an event, was lost: the device finds the pen again
at its next sample and says its going down and its lifting after all, a stroke's
too. Tank, run again with a tap on Applications left over, went on where the
device's ends (`flushbusy`). Returning from a form was up to 55,000 clocks out: a
field that takes no focus is let be at once, and was charged for taking it; the
text and lines of its fields are freed as in a form closed; and the indicator
drawn again was charged to nobody. Of 46 returns, two are more than 4,000 out.

`WinInvertRectangle` was charged as if its corners were square and all of it
showed: a round one was up to 21,000 clocks too quick, one off the display up to
75,000 too dear. It goes now by what its clip leaves, a row by the words it
touches, one column by its rows, and its corners as a rectangle drawn. Of 78
programs' calls, the square ones are within about 150 clocks, but for a few.

A list in a form was charged for a frame off the screen, and, where the program
draws its rows, for its arrows and its current row before the first of them
was asked for: forms up to 39,600 clocks too dear are within 8,000. That showed
To Do PLUS's insertion point three ticks early, by calls charged too little:
`FldGrabFocus` sets Graffiti's shift (39,450 clocks, or 137,750 where it sets it
up), which had been made up for in `FldReleaseFocus`; `CategoryGetName` and
`SysCopyStringResource` look through the program's own resources first;
`DmInsertionSort` locks and lets go of every record; and `TimAdjust` was free.

Every call of 238 programs was set beside the device's, by call
(`oracle/build/callsum.py`): most used are within a few clocks, and some thirty
were wrong every time, most of them charged nothing. A date in words looks its
month up through the program's own resources (62,000 and 80,500), a category's
label shown is drawn again (55,000 to 98,000), a table erased is its rectangle's
(48,000); the rest are flat amounts of 230 to 27,400. `FtrGet` of a feature of a
program's is 244 less than of the system's.

`FrmSetFocus` is charged as the `FldGrabFocus` it calls, in place of a number
of its own: from as much as 121,500 clocks out to within about 1,000 for most,
nothing of it where the form is not the active one. `DmAttachRecord`,
`DmResizeRecord` and `DmNewResource` were all but free: they are charged now as
`DmNewRecord`, a list or a record made longer where it is or moved.

The dearer focus moved the insertion point's blink in four recordings, and each
move led to a fault the cheap one had hidden. Graffiti's shift is set after the
point is put up, so the blink is counted from before it; a field drawn with its
form has 80,400 clocks of its own left once its point is up; Graffiti's
indicator, drawn as a form first is, had cost nothing (11,350); and the first
character typed in a field of one line makes one chunk, not two. In Mail's
reply, a table's field given text was marked shown even where the table was only
to draw it, so that Mail's `FldSetScrollPosition` drew it once and the table
again: six ticks late. It is shown now only where it is to be edited, as the ROM
has it.

The ROM's own applications are now compared call by call as the programs are,
over eighteen probes of Mail, To Do, Memo Pad, the Date Book, the Address Book,
Expense, Security, the Calculator and the Launcher. The first round charged
what had cost nothing: the system's preferences sought by `PwdExists`, `PwdSet`
and `PrefSetPreferences` (207,000 to 641,000), `FntGetScrollValues`, and what
`TblGrabFocus` and `TblReleaseFocus` do after a table's own load and save
routines. `FrmShowObject` in a form not drawn draws nothing and costs 1,800,
`ExgRegisterData` is 105,000 less for the ROM's own, and a category's label is
made to fit though it is not shown.

A form the system draws itself now takes the time `FrmDrawForm` does: for a
`frmUpdateEvent` no program handles, and for the Edit Categories dialog. In
tables, an invalid row's erasing is spent as that row is come to rather than
all at the start, an item without text costs 10,000 where it cost as one with
text, a popup item costs what its trigger does, and a field made ready 4,950.
A label set on a control not shown has its width taken all the same.

## Risks


| Risk | Why it matters | What retires it |
| --- | --- | --- |
| Injection changes what a program finds | Every recording would carry the difference | Measured, by `launch`: it changes the first event and nothing else. The test stays, for every OS version taken up |
| MAME's Palm III is wrong somewhere | The reference is an emulator of the hardware | The same probes on two drivers where their ROMs overlap; a real device where one is to hand |
| ROMs cannot be handed out | The oracle fetches the reference's from the Internet Archive, which may not keep them; nothing built here may carry one | Each is held to its hash, so another copy serves; the free bundle; committed recordings; a replay that needs no ROM for most cases |
| Structures differ between versions | A program built for one misreads another | One configuration until phase 8; a page per layout per version |
| Programs touch the hardware | Each needs a register modelled | Unmodelled accesses logged; the corpus ranks them |
| No unpatched host for 4.1 | The m500s were the commonest late devices | Establish whether Mu qualifies; otherwise 4.0 on the IIIc is the ceiling |
| The OS's own controls must be drawn | More to write than MacLoom, which ran the System's | Begin at one-bit 3.0; whole-screen probes of every control's states |
| The save state takes the host's time | MAME sets the clock from the host | The clock pinned; what cannot be pinned masked, by the probe |

## Open decisions

| Decision | Proposal | Why |
| --- | --- | --- |
| The reference OS | 3.0 on the Palm III | What the device shipped with, one bit by default, and one driver reaches three other versions |
| The 68000 core | **Decided**: MacLoom's crate, depended on. AmiLoom to follow | A third copy would drift; all three want the same vectors and baseline |
| How records leave | The UART's register; a block of memory, as MacLoom's, if that disturbs the OS | Nothing of the OS under test is in the way, and it says when a run is done |
| The oracle's tooling | retroracle, from the first recording | Nothing to convert later |
| Licence | As WinLoom's: AGPL-3.0-or-later for the code, CC BY-SA for `kb/` | To confirm |
