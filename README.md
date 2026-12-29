# PalmLoom

A clean-room, high-level implementation of Palm OS -- versions 1.0 to 4, on
the 68000-family Palm handhelds -- held to the real thing by measurement. It
is the sibling of [WinLoom](https://github.com/wilkie/WinLoom),
[MacLoom](https://github.com/wilkie/MacLoom) and
[AmiLoom](https://github.com/wilkie/AmiLoom), and it is built on the same
ideas:

1. **Run the program's own code, answer its calls ourselves.** A 68000 core
   runs the application's machine code; every system call, each a `TRAP #15`
   and a selector, is answered by PalmLoom's implementation in Rust
   (`ARCHITECTURE.md`).
2. **The real system is the oracle.** Small probe applications call the OS
   with known inputs and record what comes back, on a real ROM under an
   emulator of the hardware; the same binaries are replayed on PalmLoom and
   every record is compared (`oracle/README.md`).
3. **No regressions.** What PalmLoom is known to get wrong is a list, each
   entry with its reason and count, that can only shrink.
4. **Read the ROM where measuring is not enough, and prove the reading.**
   Tables and subtle rules are read out of the ROM, cited by address, and
   confirmed by a probe whose records they reproduce.
5. **Write down what is known, and how.** A knowledge base, a page for every
   trap, every claim labelled Documented, Measured, Read out, Inferred or
   Refused (`KNOWLEDGE_BASE_SPEC.md`).
6. **Try it on real programs.** A corpus of Palm software, fetched from where
   it is published, surveyed on PalmLoom and on the real ROM
   (`corpus/README.md`).

The goals are the other Looms': compatibility with the programs of the day,
preservation quality, accessibility (a screen reader is given the form, its
controls and its text, not the pixels), and running in a browser. Palm adds
one: **a phone is the right size for it.** A 160 by 160 touch screen with a
few buttons is the one computer of its day a modern phone can stand in for
without compromise.

## Status

The oracle runs, and every probe recorded replays: the binaries of `rectops`,
`launch`, `strings`, `collate`, `memory`, `features`, `time`, `datamgr`,
`float`, `draw`, `corners`, `copy`, `clipoutside`, `textedge`, `text`, `glyphs`, `gray`, `events`, `forms`, `fpl`, `taps`, `fields`, `menus`, `popups`, `alerts`, `tables`, `memodb`, `category`, `memopad`, `charattr`, `sorting`, `texthandle`, `memoedit`, `scrollbar`, `memodelete`, `silkscreen`, `memomenu`, `memofont`, `memoclip`, `preference`, `calculator`, `todo`, `address`, `timetext`, `datebook`, `dateedit`, `todoedit`, `addredit`, `addrtype`, `graffiti`, `memograffiti`, `todocheck`, `tododetails`, `datedetails`, `addrdetails`, `todofont`, `fontstop`, `alphabet`, `numbers`, `objbounds`, `capitals`, `grfstate`, `grfstate2`, `punctuation`, `dateviews`, `datenav`, `dategoto`, `datemonthgoto`, `datemenus`, `datepurgefind`, `datetime`, `midilist`, `dateprefs`, `datetimepage`, `datetimeend`, `todoshow`, `insertsort`, `memoprefs`, `addrmenu`, `addrprefs`, `quicksort`, `dateoptions`, `datelookup`, `datepaste`, `datechoose`, `datearchive`, `datedelete`, `datenote`, `datewrite`, `memoundo`, `memoundo2`, `scrollvalues`, `punctuation2`, `punctuation3`, `todonote`, `tododelete`, `addrnote`, `addrdelete`, `memorecord`, `calcmenu`, `memoundo3`, `memoundo4`, `pastelimit`, `keylimit`, `punctuation4`, `freememory`, `memocategory`, `memocatedit`, `memocatrename`, `memocatdelete`, `memocaterrors`, `todocategory`, `addrcategory`, `expense`, `dbsetinfo`, `expensenew`, `expensedetails`, `expensewho`, `expensemenus`, `expensedelete`, `security`, `mail`, `mailreply`, `mailshow`, `maildetails`, `mailmenus`, `mailsync`, `syslib`, `panellist`, `prefgeneral`, `prefformats`, `dblist`, `macros`, `prefbuttons`, `prefowner`, `prefshortcuts`, `prefclock`, `prefset`, `prefautooff`, `maildelete`, `mailfile`, `prefformatset`, `prefsound`, `prefmonday`, `prefhours`, `prefbuttonset`, `buttonpress`, `fieldscroll`, `memopage`, `addrpage`, `todopage`, `datepage`, `addreditpage`, `expensepage`, `mailpage`, `mailreadpage`, `battery`, `qsortties`, `launcher`, `dbdirectory`, `dbsize`, `launcherprefs`, `launchercat`, `hotsync`, `hotsyncmodem`, `hotsyncabout`, `hotsynclog`, `htal`, `semaphore`, `settitle`, `memzero`, `datenotime`, `datetimeup`, `dateweek`, `dateweeknav`, `daterepeat`, `alarm`, `datealarm`, `alarmoff`, `datealarmoff`, `memresize`, `tododue`, `daterepeatmonth`, `datealarmmemo`, `addrlabel`, `addrshow`, `expensetype`, `expenseamount`, `pwdset`, `calcmemory`, `sortmod`, `expensesort`, `sortdeleted`, `todopurge`, `memosort`, `mailreadfont`, `fldchanged`, `addrlookup`, `alertwide`, `daterepeatcurrent`, `daterepeatall`, `fldinsertion`, `maildraft`, `todocomplete`, `ramcontents`, `ramsystem`, `ramheaps`, `osversion`, `romtoken`, `launcherinfo`, `launcherdelete`, `batteryagain`, `launcherbattery`, `launcherdeleteyes`, `prefdbopen`, `deleteself`, `launcherdeleteother`, `dbheap`, `prefmodem`, `appprefsdb`, `resedit`, `reslocks`, `prefdigitizer`, `pencalib`, `prefnetwork`, `netopen`, `netsettings`, `fieldrecalc`, `fieldheight`, `copystring`, `launcherscroll`, `dbheader`, `trapsurv`, `winactive`, `addrcard`, `addrview`, `labeldrawn`, `addrviewpage`, `addrviewnote`, `todonotekey`, `tododeletenote`, `datedeletenote`, `find`, `findcalls`, `findmemo`, `findgoto`, `findother`, `findnothing`, `findmore`, `findsaved`, `findselected`, `findtable`, `findcont`, `datetimeup24`, `tapsrepeat`, `scrollpen`, `batterypen`, `pendrag`, `scrolldrag`, `fieldselect`, `tabledrag`, `datedrag`, `formhelp`, `tabletime`, `tododrag`, `addrdrag`, `memodrag`, `memoshift`, `memoshift2`, `memoshift3`, `memoautoshift`, `graffitimiddle`, `silkbuttons`, `keyboard`, `keyboardtype`, `keyboardlayouts`, `keyboardnumbers`, `keyboardtaps`, `calcrandom`, `punctuationkeys`, `clipboardempty`, `pwdset2`, `menukey`, `menukeys`, `keyboardwrite`, `memocatwrite`, `keyboardhelp`, `keyboardswitch`, `tipstaps`, `keyboardscroll`, `keyboardedges`, `menuback`, `dialogkeyboard`, `graffitihalves`, `addrpunct`, `addrlabeltap`, `addrtitle`, `tabletall`, `tablefonts`, `tablepartial`, `keyboardshiftcap`, `keyboardsides`, `memodetailswrite`, `exgput`, `memobeam`, `tablelabeltap`, `popupwrite`, `keyboardhelpedge`, `graffitistrokes`, `categorysetname`, `keyboardarrows`, `graffiticommand`, `mailreplyoutside`, `findcommand`, `findcommand2`, `findpage`, `findbutton`, `addrcommandmenu`, `findheading`, `findsilk`, `datepurgepopup`, `addrcommandmenu2`, `graffitiswap1`, `graffitiswap2`, `graffitiswap3`, `graffitiswap4`, `graffitipunct1`, `graffitipunct2`, `graffitipunct3`, `graffitipunct4`, `graffitipunct5`, `graffitipunct6`, `graffitipunctnum1`, `graffitipunctnum2`, `graffitipunctnum3`, `graffitipunctnum4`, `graffitipunctnum5`, `graffitipunctnum6`, `graffitiafterx1`, `graffitiafterx2`, `graffitiafterx3`, `graffitiafterx4`, `graffitiafterx5`, `graffitiafterx6`, `graffitiplain1`, `graffitiplain2`, `graffitiplain3`, `graffitiplain4`, `graffitishortcut`, `graffitishortcut2`, `graffitishortcut3`, `graffitishortcut4`, `graffitishortcut5`, `keyboardpage`, `keyboardpage2`, `keyboardbutton`, `graffitishifts`, `memocatmerge`, `memocatfull`, `memocatpage`, `memocatpage2`, `memocatbutton`, `dategotomore`, `datetimelate`, `prefsysdb`, `prefsysdb2`, `quicksort2`, `sortgone`, `sortdeleted2`, `sysrandom`, `keyrates`, `prefv10`, `gotoregs`, `copyclip`, `buttontop`, `strprintf`, `strprintfodd`, `fontdefine`, `memsemaphore`, `lcdaddress`, `snddocmd`, `menuinit`, `ctlshow`, `handlernil`, `heapplace`, `dynheap`, `dynheap2`, `dmsearch`, `cpuspeed`, `trapcost`, `trapcost2`, `trapcost3`, `trapcost4`, `trapcost5`, `trapcost6`, `trapcost7`, `trapcost8`, `trapcost9`, `trapcost10`, `trapcost11`, `trapcost12`, `trapcost13`, `trapcost14`, `trapcost15`, `trapcost16`, `penraw`, `popuparrow`, `secondturn`, `randomcreate`, `graylines`, `timer2`, `lcdregs`, `lcdgray`, `dmresetstates`, `launchticks`, `launchticks2`, `launchticks3`, `launchinstall`, `launchinstall2`, `launchinstall3`, `launchinstall4`, `trappatch`, `traps38`, `traps39`, `traps40`, `handletable`, `trapcost21`, `trapcost22`, `trapcost23`, `fieldtextptr`, `storageholes`, `trapcost24`, `calctwice`, `findmenu`, `calcmenurow`, `pickerkeys`, `timetyped`, `findshortcut`, `extendedshift`, `extendedleft`, `timetapped`, `timetips`, `fieldtapshift`, `addrlabeltop`, `fieldkeys`, `graffitislope`, `indicatorleft`, `shiftbackspace`, `sentenceshift`, `timequeued`, `readonlykeys`, `menupage`, `calccommand`, `graffitidownup`, `graffitiupdown`, `tablefocus`, `linefeedblink`, `modalfind`, `calcabc`, `shiftleft`, `cedilla`, `shortcutfind`, `keyboardheight`, `calctap`, `todonoteedge`, `wrapedges`, `findsearching`, `scrollpress`, `tablepress`, `extendedhalves`, `titlefoot`, `memolinefeed`, `shiftstays`, `helpevent`, `tipsleft`, `dialogblink`, `shortcutbackspace`, `dialogfields`, `tablegrown`, `shiftbehind`, `shiftfield`, `memoretyped`, `fieldleft`, `dialogdrag`, `daydragged`, `datelinefeed`, `findpast`, `penrows`, `pensilk`, `titledrag`, `titlehold`, `sysavail`, `findstopped`, `timedrag`, `alertdrag`, `dateminute`, `menudrag`, `backspaceshift`, `dialogmenu`, `fielddragscroll`, `graffitiswallow`, `shortcutfields`, `datetitle`, `popupsilk`, `popupapps`, `dayplaces`, `statusdialog`, `statusclose`, `findmenuleft`, `alertcommand`, `graffitiswallow2`, `graffitiswallow3`, `trapcost28`, `penload`, `graffitihelp`, `graffitihelpcalls`, `finddrag`, `menudotleft`, `dragbusy`, `addrcommandcursor`, `calcextended`, `mailreturn`, `findbusy`, `wrapcursor`, `popupprevious`, `keyboarddrag`, `halfredraw`, `keysedge`, `emptyhold`, `labeldragoff`, `helpcontrol`, `cursorleft`, `graffitihelphold`, `yeardragoff`, `tipspages`, `keyboardhold`, `arrowkeys`, `findbusymatch`, `findbusydrag`, `timenextnone`, `timenextok`, `datealarmtap`, `datealarmbelow`, `undocutmoved`, `undobackmoved`, `cutlong`, `clipboardslots`, `uniqueevents`, `ctlhandle`, `scrollparts`, `dmothers`, `memflags`, `gsicalls`, `invertframe`, `sclcalls`, `smallcalls`, `menudraw`, `latecalls`, `lstscroll`, `latemenu`, `daycalls`, `tablestatic`, `fieldvisible`, `penpoints`, `hwrcalls`, `dbimage`, `v10calls`, `dmedges`, `alarmpast`, `objedges`, `lstselect`, `tblhandle`, `confirmkey`, `smalledges`, `delaytap`, `depthcopy`, `fieldagain`, `dialoghandler`, `menuwhile`, `titlecalls`, `categoryedges`, `popupkeys`, `fieldbounds`, `capsshifts`, `drawelsewhere`, `tableelsewhere`, `listarrowtap`, `popupdrag`, `memocatdrag`, `tableclip`, `ctldrag`, `tablehold`, `heldselect`, `heldscroll`, `setfocus`, `tapfocus`, `tblrelease`, `tblload`, `ctllabel`, `ctlover`, `listheight`, `aboutother`, `aboutnone`, `ctlhide`, `objhide`, `listover`, `popupodd`, `fieldcalls`, `fieldcalls2`, `fieldcalls3`, `fieldcalls4`, `tblcalls`, `tblcalls2`, `tblcalls3`, `tblcalls4`, `ctlunusable`, `wincalls`, `wincalls2`, `patternplace`, `patternleft`, `dmcalls`, `dmcalls2`, `txtcalls`, `frmcalls`, `frmcalls2`, `frmcalls3`, `heapwalk`, `memcalls`, `memcalls2`, `memcalls3`, `heapcalls`, `savedbits`, `syscalls`, `syscalls2`, `syscalls3`, `fieldheap`, `fieldheap2`, `fieldheap3`, `fieldheap4`, `fieldcalls5`, `menucalls`, `menucalls2`, `sclcalls2`, `quicksort3`, `sysqsort`, `encrypt`, `dbprotect`, `fatalalert`, `errdisplay`, `cardinfo`, `intregs`, `dmnil`, `floatpointer`, `errjumpout`, `dmsearchopen`, `portregs`, `portwrites`, `trapcost29`, `activenone`, `romopened`, `labelnot`,
`fieldresource`, `ownresources`, `formgone`, `nilform`, `seriallib`, `processstroke`, `popupqueue`, `batteryplace`, `batterytaps`, `batterylevel`, `waitpen`, `trapcost30`, `handlerregs`, `queryresource`, `systemsound`, `trapcost31`, `dialogkeys`, `memocatkeys`, `trapcost32`, `trapcost33`, `trapcost34` and `prefsetall` run on
PalmLoom and 41,331 of their 41,417 records agree with the real ROM's;
those that do not are named in `oracle/gaps.toml`. Two hundred and eighty-eight
programs of the day, games and others, are the corpus (`corpus/README.md`), installed on the reference
a resource at a time: two hundred and eighty-two first screens are the reference's, every
pixel, and the six that are not are named there too. `memopad` runs the ROM's own Memo Pad, read from a person's ROM, to its first screen, every pixel the same, and stops it; `memoedit` writes a memo in it and saves it, `memodelete` opens one and deletes it through its Details dialog, `memomenu` opens its menus with the silkscreen's Menu button, `memofont` chooses the bold font in its Font dialog, and `memoclip` changes a memo with its Edit menu's Select All, Cut and Paste, `memoundo` undoes a Cut, `memoundo2` a Paste and backspaces, `memoundo3` a Paste and a key over a selection, and `memoundo4` a Paste over one too long to undo, which asks first, `memorecord` its Record menu's New Memo and Delete Memo, `memocategory` a category chosen from its list, `memocatedit` a category added with Edit Categories, `memocatrename` one renamed and one deleted, `memocatdelete` one with a memo in it deleted, `memocaterrors` where it refuses; `todocategory` and `addrcategory` the To Do List's and the Address Book's category lists and Edit Categories; `expense` Expense launched, making its database, `expensenew` a new expense with its type typed, `expensedetails` its Details dialog and popups, `expensewho` its Attendees, Note and Show Options, `expensemenus` its menus' Purge, Preferences and Custom Currencies, `expensedelete` its About and Delete Item, `security` the Security program's hiding, password and showing, `mail` Mail's welcome read and a message sent, `mailreply` a reply and the Outbox, `mailshow` its Show Options, `maildetails` a message's Details, `mailmenus` its menus and Font, `mailsync` its Preferences and HotSync Options, `maildelete` a message deleted and purged, `mailfile` one filed; `prefgeneral` and `prefformats` the General and Formats panels of Preferences, each with its list of panels and a popup of its own; `prefbuttons`, `prefowner` and `prefshortcuts` the Buttons, Owner and ShortCuts panels, `prefclock` the General panel's Set Time and Set Date, `prefautooff` its Auto-off changed, `prefformatset` the Formats panel's formats and the week's first day changed, `prefsound` the General panel's sounds, `prefmonday` the System's date dialog with weeks beginning on Monday, `prefhours` its time dialog in 24 hours, `prefbuttonset` the Buttons panel giving a button to another application, `buttonpress` the hard buttons pressed, `fieldscroll` a field scrolled down near its end, `memopage`, `addrpage`, `todopage` and `datepage` the scroll button in Memo Pad, the Address Book, the To Do List and the Date Book, `addreditpage` in the Address Book's edit view; `prefset` `PrefSetPreference` and `SysSetAutoOffTime`; `syslib` `SysLibFind` and the IrDA Library's Beam Receive, `panellist` `SysCreatePanelList`, `dblist` `SysCreateDataBaseList`, `macros` the Graffiti shortcuts; `dbsetinfo` `DmSetDatabaseInfo`'s modification number; `calculator` runs the ROM's Calculator, 45 times 6 tapped and 270 shown, and `calcmenu` its Edit and Options menus; `todo` runs the ROM's To Do List and checks off its item; `address` runs the ROM's Address Book and opens its first address; `datebook` runs the ROM's Date Book to its day view, and `dateedit` types an appointment there, `datedetails` makes one private, `todoedit` a to-do in the To Do List, `todocheck` checks one off, `tododetails` changes its priority, `todofont` its font from the menu, `todoshow` its Show dialog and About, `todonote` a note attached and written, `tododelete` Delete Item, `memoprefs` Memo Pad's Preferences and About, `addrmenu` the Address Book's Edit and Options menus, `addrprefs` its Font, Preferences and Rename Custom Fields dialogs, `dateoptions` the Date Book's Font, Display Options and Phone Lookup, `datelookup` its Phone Lookup launching the Address Book, `datepaste` a number it finds pasted, `datechoose` one chosen from its list, `datearchive` and `datedelete` its Delete Event, `datenote` its Attach Note, `datewrite` a note written, `fontstop` stops it from inside its dialogs, `addredit` looks up an address and begins a new one, `addrtype` has the host type one in, `addrdetails` makes one private, `addrnote` attaches a note and deletes it, `addrdelete` deletes one, `graffiti` has it draw strokes, `alphabet` a stroke for each letter, `numbers` each digit, `capitals` the shift and caps lock, `punctuation`, `punctuation2`, `punctuation3` and `punctuation4` marks after its shift, `dateviews` the Date Book's week and month, `datenav` their arrows, `dategoto` the Go To dialog, `datemenus` its menus, Purge and About, `datetime`, `datetimepage` and `datetimeend` New Event's Set Time, `dateprefs` its Preferences, `memograffiti` writes a memo with them, MemoDB after each the same as the real device's (`ROADMAP.md`, phase 6). They are recorded on a real Palm OS 3.0 ROM under MAME
(`oracle/recordings`). Five hundred and eighty-two traps of Palm OS are
answered, each held to a recording.
What exists:

- this design, parallel to the other Looms' documents: `ARCHITECTURE.md`,
  `oracle/README.md`, `KNOWLEDGE_BASE_SPEC.md`, `kb/README.md`,
  `corpus/README.md`, and the plan in `ROADMAP.md`;
- a Rust workspace with the first boundaries in place: a reader of `.prc` and
  `.pdb` files (`crates/palmloom-pdb`), big-endian memory
  (`crates/palmloom-machine`), and how a selector decodes, with a `KEPT`
  table that is empty until something is measured (`crates/palmloom-os`);
- the table of Palm ROM dumps MAME's working drivers accept
  (`oracle/media/roms.json`, written from MAME itself), and
  `scripts/oracle/check-roms.mjs`, which says which of a person's own ROMs are
  which and what configurations they make possible;
- the probe harness (`oracle/probes/probe.h`) and the first probe,
  `rectops`, the counterpart of WinLoom's and MacLoom's: `retroracle build` makes `rectops.prc` in a pinned container
  (`oracle/toolchain`), the same bytes each time;
- the run itself (`oracle/host`): MAME with no window, the device calibrated,
  the probe injected, its records taken from the UART, all by
  `pnpm retroracle record`.

- the smallest engine (`crates/palmloom-os/src/engine.rs`): a program
  launched, `TRAP #15` answered, the rectangle traps; and the conformance
  test that holds it to the recordings and says, for each probe that does
  not replay yet, the trap it stopped at.

The 68000 is MacLoom's core, not a third copy: this workspace depends on
`../MacLoom/crates/macloom-m68k`, so **MacLoom's and retroracle's
repositories must be beside this one to build it**.

Nearly everything this repository says of Palm OS's insides is from its
documentation, and is marked so. It becomes Measured one probe at a time;
`rectops` is the first.

## Development

Rust 1.95 (`rust-toolchain.toml`), Node 22.12 or newer, pnpm.

| Command | What it does |
| --- | --- |
| `pnpm check` | Clippy with warnings refused, every Rust test, every script test |
| `pnpm test:rust` | `cargo test --workspace` |
| `pnpm test:scripts` | The oracle scripts' own tests; they need no ROM and no emulator |
| `pnpm oracle:roms` | Which ROMs are in `oracle/roms/`, and which configurations are ready |
| `pnpm oracle:roms:table` | Writes `oracle/media/roms.json` again from the MAME installed |
| `pnpm retroracle record --jobs 4` | Records every case on its configurations: about 15 seconds a run, four at once |
| `pnpm retroracle reproduce` | Asks the reference again and compares, writing nothing |
| `pnpm oracle:build` | Builds the probes to `.prc`s, in the toolchain's container (Docker) |
| `pnpm retroracle <command>` | retroracle, built from the repository beside this one: `status`, `record`, `cases` |
| `pnpm retroracle media --fetch` | Fetches the reference's ROMs into `oracle/.cache`, each held to its hash |

## The oracle, and retroracle

PalmLoom's oracle is to be the first built on retroracle (`../retroracle`,
a repository beside this one), the oracle tooling the Looms share: media pinned and fetched, the reference installed, the emulator run,
and what it answers captured, in one form across the projects. PalmLoom has
no recordings to convert, so it takes retroracle's formats from its first
(`oracle/README.md`). WinLoom is to follow.

## PalmLoom and MacLoom, side by side

| MacLoom | PalmLoom |
| --- | --- |
| 68000 core | The same core, shared |
| An A-line word, `$A8AA`, is a call | `TRAP #15` and a selector word, `$A0xx`, is a call |
| Three conventions: Pascal, registers, selectors | One: C's, arguments on the stack |
| Applications are resource forks: `CODE`, `DLOG`, `MENU` | Applications are resource databases: `code`, `tFRM`, `MBAR` |
| Files with two forks, on HFS volumes | Databases in the storage heap; no file system |
| The System's own `WDEF`s and `CDEF`s run as guest code | The OS draws its own controls; PalmLoom draws them, held to whole screens |
| Mouse and keyboard | A pen, a few buttons, and text that came from handwriting |
| Mac Plus ROM and System 6.0.8 under MAME | Palm III ROM, Palm OS 3.0, under MAME |
| Probes built by Retro68 | Probes built by GCC for Palm OS (to settle) |
| Records out through low memory | Records out through the UART's register |
| The probe booted from a floppy | The probe injected at idle, through the OS's own calls |
