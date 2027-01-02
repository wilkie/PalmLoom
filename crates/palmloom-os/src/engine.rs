//! The engine: a program's own code on the 68000, and the system's calls
//! answered.
//!
//! This is the smallest engine a probe replays on (`ROADMAP.md`, phase 2).
//! What is not the real thing yet, and says so:
//!
//! - **The heap is not laid out as the real one is** (`memory`): what a
//!   program can ask of a chunk agrees; what is in the bytes before one
//!   does not. The program's own code, stack and globals are outside it.
//! - **One program**, launched once, with the launch code and flags the
//!   `launch` probe recorded a program being given.

use macloom_m68k::{Cpu, Exit, Registers};
use palmloom_machine::{ADDRESS_MASK, Machine};
use palmloom_pdb::{Database, Entries, FourCc};

use crate::{collation, traps};
use system::Semaphore;

mod alarms;
mod alerts;
mod chars;
mod copy_clocks;
mod datamgr;
mod encrypt;
mod library;
mod events;
mod exgdb;
mod imc;
pub use events::Step;
mod features;
mod find;
mod fields;
mod fatal;
mod float;
mod float_clocks;
mod fpl;
mod font;
mod form_clocks;
mod frame_clocks;
mod forms;
mod graffiti;
mod inspt;
mod launched;
mod lookup;
mod memory;
mod menus;
mod modem;
mod prefs;
mod progress;
mod printf;
mod cost;
mod reset;
mod rom;
mod save_clocks;
mod scroll;
mod serial;
mod serial_link;
mod small_clocks;
mod sounds;
mod streams;
mod strings;
mod system;
mod tables;
mod text_clocks;
mod time;
mod window;

/// The 68000's clocks a program has of a tick: the processor's 16,580,608 a
/// second, 165,804 between one tick and the next, less the 1,158 the
/// system's interrupt takes, and 1,298 more each second the clock's
/// (`Engine::interrupted`; 5,900 and 58 of them in four loops, traced)
/// [measured: case:trapcost, `StrLen`, `MemSet`
/// and `FntCharsWidth` for up to 1,677 ticks, traced; case:trapcost2,
/// case:trapcost9, case:trapcost11, case:trapcost13, case:trapcost24, 64
/// loops whose calls are read out to the clock, each a like part longer on
/// the reference than at the 164,700 counted before; and case:cpuspeed,
/// loops of 26.2 and 57.7 million clocks in 159 and 350 ticks, from
/// 164,306 to 164,776 a tick].
const CYCLES_PER_TICK: u64 = 164_646;
/// The same, for costs reckoned in parts of a tick.
const TICK: f64 = 164_646.0;
/// A Palm III's RAM, as the reference configuration has it.
const RAM: usize = 2 << 20;
/// What the bus answers: as much again past the device's RAM, for those of
/// the engine's own chunks the RAM has no room left for (`chunk`).
const ANSWERED: usize = 2 * RAM;
/// Where the card's RAM is in the 32 bits of an address, its storage heap's
/// chunks and the ROM's addressed in it [measured: case:heapplace, heap 1,
/// heap 2 and code 1]; the bus sees 24, so RAM's start as well.
const CARD: u32 = 0x1000_0000;
/// Where the engine's own chunks are handed out down from -- the program's
/// code, its screen, what the system tells it of itself: the device's RAM's
/// end, in the card's addresses, the storage heap's last (`memory`), for
/// programs look whether an address is in RAM [measured: case:appinfo]. On
/// the reference the code is in the storage heap [measured:
/// case:heapplace#code 1], and the rest in the dynamic one.
const RAM_END: u32 = CARD | RAM as u32;
/// The ROM's place in the 32 bits of an address; the bus sees 24.
const ROM: u32 = 0x10C0_0000;
/// The engine's words at `ENGINE_BASE`: where `TRAP #15` arrives, and where
/// a program returns to when `PilotMain`'s caller does.
/// After them, a word for each trap of the table: the routine's address,
/// as the table has it.
const TRAP_ENTRY: u32 = ROM;
const RETURNED: u32 = ROM + 2;
const ROUTINES: u32 = ROM + 4;
/// Where the program's own code the engine calls returns to: the last of
/// the engine's words.
const CALLED_BACK: u32 = ROM + 2 * (TRAPS as u32 + 2);
/// Where the program's own code the engine runs to its end returns to
/// (`call_now`).
const NESTED: u32 = ROM + 2 * (TRAPS as u32 + 3);
/// `FrmDoDialog`'s loop, for a form whose own code has a part in it, the
/// engine's to be interrupted by that code at any of its calls.
const DIALOG_LOOP: u32 = ROM + 2 * (TRAPS as u32 + 4);
/// The loop, a function of the form: `FrmDrawForm`, where it is not shown,
/// and `FrmSetFocus`; then each event `EvtGetEvent` gives, waited for, to
/// the form's handler, where it has one, and unless that takes it to
/// `SysHandleEvent`, `MenuHandleEvent` and `FrmHandleEvent`, the first that
/// takes it. A button's `ctlSelectEvent` ends it, the button's id its
/// answer; an `appStopEvent`, queued again, with the default button's
/// [read out: Palm III ROM 3.0 +$3F21A, what it does; measured:
/// case:dialoghandler].
const DIALOG_LOOP_CODE: [u16; 83] = [
    0x4E56, 0xFFE4, 0x48E7, 0x1030, 0x246E, 0x0008, 0x47EE, 0xFFE8, 0x082A, 0x0005,
    0x002A, 0x6608, 0x2F0A, 0x4E4F, 0xA171, 0x588F, 0x3F2A, 0x0036, 0x2F0A, 0x4E4F,
    0xA179, 0x5C8F, 0x4878, 0xFFFF, 0x2F0B, 0x4E4F, 0xA11D, 0x508F, 0x202A, 0x0032,
    0x670C, 0x2F0B, 0x2040, 0x4E90, 0x588F, 0x4A00, 0x66E2, 0x2F0B, 0x4E4F, 0xA0A9,
    0x588F, 0x4A00, 0x661E, 0x486E, 0xFFE4, 0x2F0B, 0x42A7, 0x4E4F, 0xA1BF, 0x4FEF,
    0x000C, 0x4A00, 0x660A, 0x2F0B, 0x2F0A, 0x4E4F, 0xA17A, 0x508F, 0x0C53, 0x0016,
    0x6716, 0x0C53, 0x0009, 0x66AC, 0x206B, 0x000A, 0x4A28, 0x0010, 0x66A2, 0x362B,
    0x0008, 0x600C, 0x362A, 0x0038, 0x2F0B, 0x4E4F, 0xA11B, 0x588F, 0x3003, 0x4CDF,
    0x0C08, 0x4E5E, 0x4E75,
];

/// Where low memory keeps the trap table's address, and where the table is
/// [measured: oracle/README.md, "Launching a probe"].
const TRAP_TABLE_POINTER: u32 = 0x122;
const TRAP_TABLE: u32 = 0x722;
/// The traps Palm OS 3.0's table has, `A000` on
/// [measured: case:trapsurv#end/table].
const TRAPS: u16 = 0x34A;
/// `SysUnimplemented`, and the traps whose routine it is
/// [measured: case:trapsurv#trap].
const SYS_UNIMPLEMENTED: u16 = 0xA08A;
const UNIMPLEMENTED: [u16; 10] = [
    0xA029, 0xA10B, 0xA18D, 0xA1A5, 0xA2AB, 0xA328, 0xA346, 0xA347, 0xA348, 0xA349,
];

/// Traps a program may patch, the system's own calls of them followed.
const WIN_ADD_WINDOW: u16 = 0xA1FA;
pub(super) const SYS_UI_APP_SWITCH: u16 = 0xA0A7;
/// `SysAppLauncherDialog`, which nothing PalmLoom does calls: patched, as
/// Kids Pilot patches it, nothing follows.
const SYS_APP_LAUNCHER_DIALOG: u16 = 0xA0B4;
/// `SysReset`, which a fatal error ends in.
pub(super) const SYS_RESET: u16 = 0xA08C;
/// `ErrDisplayFileLineMsg`, by which the system's routines tell of their
/// fatal errors.
pub(super) const ERR_DISPLAY: u16 = 0xA084;

/// A program to be run next: its database, the command and the block.
type Switch = (u32, u16, u32);

/// The address the table has for a trap that is the system's own.
fn routine(selector: u16) -> u32 {
    ROUTINES + u32::from(selector - traps::SYSTEM_BASE) * 2
}
/// `netErrNotOpen`, and the PPP interface's as it is brought up, nothing
/// set up.
const NET_NOT_OPEN: u16 = 0x1202;
const NET_NOT_UP: u16 = 0x120C;
/// The Net library's interfaces, by creator.
const PPP: u32 = u32::from_be_bytes(*b"ppp_");
const LOOPBACK: u32 = u32::from_be_bytes(*b"loop");
/// `TRAP #15`'s vector.
const VECTOR_TRAP_15: u32 = 47 * 4;
/// What the other vectors hold, those that are not nought or the system's
/// own words [measured: case:lowmem#vector].
const VECTORS: [(u32, u32); 25] = [
    (0, 0xFFFF_FFFF), (1, 0x10C0_8226), (2, 0x10C0_92D4), (3, 0x10C0_92F2),
    (4, 0x10C0_9310), (5, 0x10C0_9318), (6, 0x10C0_9320), (7, 0x10C0_9328),
    (8, 0x10C0_9330), (9, 0x10C0_9338), (10, 0x10C0_9340), (11, 0x10C0_9348),
    (12, 0x10C0_9350), (13, 0x2043_6F6D), (14, 0x7075_7469), (15, 0x6E67_0000),
    (25, 0x10C6_BE32), (26, 0x10C6_BE60), (27, 0x10C6_BE8E), (28, 0x10C6_BEBC),
    (29, 0x10C6_BEEA), (30, 0x10C6_BF18), (31, 0x10C0_D1E2), (32, 0x10C0_92CA),
    (40, 0x10C0_92C0),
];

/// What `PilotMain` is given: a normal launch, no parameter block, and the
/// flags of a new stack, new globals, a UI application, its data relocated
/// [measured: case:launch#PilotMain].
const LAUNCH_FLAGS: u16 = 0x008E;
/// The stack a program gets where its `pref` 0 does not say, and the least
/// one with a user interface does [read out: Palm III ROM 3.0 +$F57E and
/// +$F5A8; measured: case:corpus/fpsutpr3keys, the memory it says is used].
const DEFAULT_STACK: u32 = 0x0D00;

/// Why a run stopped.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Stop {
    /// The probe wrote its end marker.
    Ended,
    /// The program returned from its entry point.
    Returned,
    /// The budget of instructions was spent.
    Budget,
    /// The device reset, by the program or a fatal error.
    Reset,
    /// `ErrLongJump` out of code a routine called, to be gone on with where
    /// that is run; never what `run` answers.
    Jumped,
    /// A fatal error of the system's own, raised in a routine: shown as
    /// one, and never what `run` answers.
    Fatal {
        file: &'static str,
        line: u16,
        message: &'static str,
    },
    /// A trap that is not kept.
    Unimplemented { selector: u16, pc: u32 },
    /// Something the engine does not model, in words.
    Fault(String),
}

type Answer = Result<(), Stop>;

/// A program's resources: type, id, bytes.
type Resources = Vec<(FourCc, u16, Vec<u8>)>;

#[derive(Debug)]
pub struct Engine {
    pub cpu: Cpu,
    pub machine: Machine,
    /// Where the next chunk is handed out from.
    next: u32,
    /// The next past the RAM.
    spilt: u32,
    heaps: [memory::Heap; 2],
    dm: datamgr::DataManager,
    /// The floating-point emulator's FPSCR.
    fpscr: u32,
    /// The running program's resources: type, id, bytes.
    resources: Vec<(FourCc, u16, Vec<u8>)>,
    /// The program's database's header.
    header: palmloom_pdb::Header,
    /// The header and resources of the program launched first, the probe,
    /// whatever program it has launched in turn: its database, `SELF`.
    own: Box<(palmloom_pdb::Header, Resources)>,
    /// The resources a handle has been given for: the handle, and which,
    /// with the ROM's database it is of, or nought for the program's or
    /// the system's.
    got: std::collections::BTreeMap<u32, ([u8; 4], u16, u32)>,
    /// The locks of resources got and since locked or unlocked, by
    /// handle; one never locked has those `Engine::resource_locks` gives.
    resource_locks: std::collections::BTreeMap<u32, u32>,
    /// The windows `save_bits` made and not yet deleted, by handle, with,
    /// where the device keeps their bits compressed, how many of their
    /// lines, and the bytes of those that differ from the line above.
    saved: std::collections::BTreeMap<u32, Option<(i32, i32)>>,
    /// Room to expand a window's compressed bits in, and its size.
    expansion: (u32, u32),
    /// The command, parameter block and flags the running program was
    /// launched with, as `SysAppStartup` gives them.
    launch: (u16, u32, u16),
    /// The ROM's database `SysAppLaunch` is running, where it is one.
    running: Option<u32>,
    /// The ROM's program `SysUIAppSwitch` asked for, run when the one
    /// running returns.
    switching: Option<Switch>,
    /// The program the last switch left, which is run again where one
    /// returns with none named.
    left: Option<u32>,
    /// Whether the program was installed and launched, not a probe
    /// injected: the program before it follows it.
    installed: bool,
    /// The device's storage heap under it, for its searches' clocks.
    ledger: Option<memory::Ledger>,
    /// The ROM's databases, from a person's ROM.
    rom_databases: Vec<rom::RomDatabase>,
    /// The libraries loaded, by reference number.
    libraries: library::Libraries,
    /// The serial port, where it is open.
    serial: Option<serial::Port>,
    /// The resource semaphores made: each one's ID, and whether it is
    /// reserved.
    semaphores: Vec<(u32, bool)>,
    /// The alarms set and gone off.
    alarms: alarms::Alarms,
    /// The Serial Link Manager and the timers made for it.
    link: serial_link::Link,
    /// Where the running program's code begins, its `PilotMain`'s caller.
    own_entry: u32,
    /// What the running program's start made in the dynamic heap
    /// (`make_start_chunks`).
    start_chunks: Vec<u32>,
    /// The open references `DmSearchResource` gives the program's own
    /// database and the system's, made when first given.
    search_refs: [u32; 2],
    /// The processor's clocks already turned into ticks (`spent`).
    cycles_counted: u64,
    /// The tick the clock's interrupt, one a second, was last counted in.
    second_in: u32,
    /// The tick a hard button's interrupt was last counted in.
    button_in: u32,
    /// The tick the pen's interrupt was last taken in.
    pen_in: u32,
    /// What the program has made and not let go of (`cost.rs`).
    live: cost::Live,
    /// The program's stack's size, from its `pref` 0.
    stack_size: u32,
    /// The chunk an open program of the ROM's has for its resources'
    /// handles, nought for one in RAM.
    resource_table: u32,
    /// The program's stack's end, past its last byte.
    stack_top: u32,
    /// Where `ErrExceptionList` keeps the head of `ErrTry`'s list, made the
    /// first time it is asked.
    exceptions: u32,
    /// The program's `SysAppInfoType`, as `SysAppStartup` made it.
    app_info: u32,
    /// The colours `WinSetColors` keeps, foreground and background, each
    /// an `RGBColorType` as four bytes.
    colors: [u32; 2],
    /// Where the probe's own code begins, whatever program runs.
    probe_entry: u32,
    /// The ROM's size and its heap's, from a person's ROM.
    rom_sizes: (u32, u32, u32),
    prefs: prefs::Prefs,
    /// Where the character attributes are, once asked for.
    char_attributes: Option<u32>,
    /// Where `GetCharCaselessValue`'s table is, once it is asked for.
    char_caseless: Option<u32>,
    /// And `GetCharSortValue`\'s.
    char_sort: Option<u32>,
    /// Where the silkscreen's buttons are, once asked for.
    pen_buttons: Option<u32>,
    /// How many times the Net library is open, and whether its one socket
    /// is.
    net_open: (u16, bool),
    /// The hard keys that make key events, `KeySetMask`'s.
    key_mask: u8,
    /// The buttons down as the Key Manager's globals last had them.
    keys_kept: u8,
    /// Graffiti's caps lock, num lock and upper shift.
    graffiti: [bool; 3],
    /// Whether Graffiti's shift was set by `GrfSetState`, or a field,
    /// and not by its own stroke since (`GrfGetState`'s `autoShifted`).
    graffiti_auto: bool,
    /// For looking: each trap answered written to standard error, where
    /// `PALMLOOM_TRAPS` is set.
    trace: bool,
    /// The Feature Manager's table in RAM.
    features: Vec<features::Feature>,
    /// The display's window.
    display: u32,
    /// The font text is measured in, and where the fonts' headers are,
    /// once a program has asked.
    font: u8,
    font_headers: u32,
    /// The fonts programs defined, by id, where each program keeps its
    /// own.
    defined_fonts: Vec<(u8, u32)>,
    /// How many places a program's own fonts have [read out: $1E4 of
    /// a program's start].
    font_places: u8,
    /// The fonts' glyphs, from a person's ROM, and the underline mode.
    glyphs: Option<Vec<font::Glyphs>>,
    /// The System's MIDI sounds, their names and tracks, from a person's
    /// ROM, once looked for.
    midi: sounds::Midi,
    underline: u8,
    /// The display's bits a pixel: one, or two.
    depth: i32,
    events: events::Events,
    forms: forms::Forms,
    fields: fields::Fields,
    inspt: inspt::InsPt,
    menus: menus::Menus,
    /// The display's bits.
    screen: u32,
    /// The windows, the display's first, and the one drawn in.
    windows: Vec<window::Window>,
    draw: u32,
    /// The pattern `WinFillRectangle` and `WinFillLine` fill with.
    pattern: [u8; 8],
}

fn fault<T>(what: impl Into<String>) -> Result<T, Stop> {
    Err(Stop::Fault(what.into()))
}

/// A fatal error of the system's own, its file, line and words as the ROM
/// passes them to `ErrDisplayFileLineMsg` [read out: Palm III ROM 3.0, each
/// caller of it].
fn fatal<T>(file: &'static str, line: u16, message: &'static str) -> Result<T, Stop> {
    Err(Stop::Fatal { file, line, message })
}

impl Engine {
    /// Launches a `.prc`: its `code` 1 in memory, its stack, and the
    /// processor at its first instruction, as the system leaves it.
    pub fn launch(prc: &[u8]) -> Result<Self, Stop> {
        let database = Database::parse(prc).or_else(|e| fault(format!("not a database: {e}")))?;
        let Entries::Resources(found) = &database.entries else {
            return fault("a database of records, not a program");
        };
        let resources: Vec<_> = found
            .iter()
            .map(|resource| (resource.kind, resource.id, resource.data.to_vec()))
            .collect();

        let mut engine = Self {
            cpu: Cpu::default(),
            machine: Machine::new(ANSWERED, (0..TRAPS + 4).map(|word| 0xA000 | word).chain(DIALOG_LOOP_CODE).collect()),
            next: RAM_END,
            spilt: RAM_END,
            heaps: memory::heaps(),
            dm: datamgr::DataManager::default(),
            fpscr: float::AT_LAUNCH,
            header: database.header.clone(),
            own: Box::new((database.header.clone(), resources.clone())),
            got: std::collections::BTreeMap::new(),
            resource_locks: std::collections::BTreeMap::new(),
            saved: std::collections::BTreeMap::new(),
            expansion: (0, 0),
            running: None, switching: None, left: None, installed: false, ledger: None,
            display: 0,
            screen: 0,
            font: 0,
            font_headers: 0,
            defined_fonts: Vec::new(),
            font_places: 4,
            glyphs: None,
            midi: sounds::Midi::default(),
            underline: 0,
            depth: 1,
            events: events::Events::default(),
            forms: forms::Forms::default(),
            fields: fields::Fields::default(), inspt: inspt::InsPt::default(),
            menus: menus::Menus::default(),
            windows: Vec::new(),
            draw: 0,
            pattern: window::GRAY,
            features: features::at_launch(),
            resources,
            launch: (0, 0, LAUNCH_FLAGS),
            rom_databases: Vec::new(),
            rom_sizes: (0, 0, 0),
            semaphores: Vec::new(),
            alarms: alarms::Alarms::default(),
            own_entry: 0,
            start_chunks: Vec::new(),
            stack_size: 0,
            resource_table: 0,
            stack_top: 0,
            cycles_counted: 0,
            second_in: 0,
            button_in: 0,
            pen_in: 0,
            live: cost::Live::default(),
            search_refs: [0; 2],
            app_info: 0, exceptions: 0,
            colors: window::DEFAULT_COLORS,
            probe_entry: 0,
            libraries: library::Libraries::new(), serial: None, link: serial_link::Link::default(),
            prefs: prefs::Prefs::default(),
            char_attributes: None,
            char_caseless: None,
            char_sort: None,
            pen_buttons: None,
            net_open: (0, false),
            key_mask: u8::MAX,
            keys_kept: 0,
            graffiti: [false; 3],
            graffiti_auto: false,
            trace: std::env::var_os("PALMLOOM_TRAPS").is_some(),
        };
        (engine.events.ticks, engine.cpu.cycles) = time::launch_ticks(prc.len(), time::odd_bytes(prc), engine.resources.len());
        engine.events.clock = time::BOOT_SECONDS;
        engine.low_memory()?;
        engine.resources_hold(engine.resources.len());
        engine.make_display()?;

        let Some(code) = engine.resource(*b"code", 1).map(<[u8]>::to_vec) else {
            return fault("no code 1");
        };
        let entry = engine.chunk(code.len() as u32)?;
        engine.write(entry, &code)?;
        engine.own_entry = entry;
        engine.probe_entry = entry;

        engine.leave_system_chunks()?;
        engine.leave_key_globals()?;
        engine.make_stack()?;
        let top = engine.stack_top;

        // Palm OS runs programs in supervisor mode [measured: SR is $2000
        // inside an application's call of EvtGetEvent, oracle/README.md].
        engine.cpu.address_mask = ADDRESS_MASK;
        engine.cpu.line_a_exits = true;
        engine.cpu.registers.sr = Registers::SUPERVISOR;
        // A long more on it than the return, as the reference has
        // [measured: case:appinfo, a local's place between the stack's
        // ends].
        engine.cpu.registers.set_sp(top - 8);
        engine.write32(top - 8, RETURNED)?;
        engine.cpu.registers.pc = entry;
        Ok(engine)
    }

    /// The stack of the program launched, its size by its `pref` 0: the
    /// priority, the stack's size, the heap's least.
    fn make_stack(&mut self) -> Answer {
        let size = match self.resource(*b"pref", 0) {
            Some(pref) if pref.len() >= 6 => {
                u32::from_be_bytes([pref[2], pref[3], pref[4], pref[5]]).max(DEFAULT_STACK)
            }
            _ => DEFAULT_STACK,
        };
        (self.stack_size, self.stack_top) = (size, self.new_stack(size)?);
        Ok(())
    }

    /// The program launched as the host's installer launches it, at the
    /// tick it told (`oracle/host/install.lua`), not as a probe injected.
    pub fn launched_installed(&mut self, installed: u32) {
        self.installed = true;
        let held = self.resource(*b"pref", 0).is_some();
        let looked = time::launch_lookups(
            held,
            self.own_position(*b"pref", 0),
            self.own_position(*b"code", 1),
        );
        let (ticks, past) = time::installed_launch_ticks(installed, looked);
        self.events.ticks = ticks;
        // The clocks into that tick already spent, so the program's own
        // calls reach the next tick when the device's do.
        self.cycles_counted = self.cpu.cycles;
        self.cpu.cycles += past;
        // Its database made then by the installer's calls, one counted for
        // each resource and one for its header set, not as its file has it
        // [measured: case:installeddb].
        let (now, resources) = (self.seconds_now(), self.own.1.len() as u32);
        let header = &mut self.own.0;
        (header.created, header.modified, header.backed_up) = (now, now, 0);
        header.modification_number = resources + 1;
        self.launch_registers(0x00D1_EFE8);
    }

    /// The registers as the system leaves them to an installed program it
    /// launches, a stack's size and base among them: alike for six
    /// programs as they first start, and for four come back to from the
    /// Launcher but for D6 [read out: Palm III ROM 3.0 +$10256, `jsr
    /// (A1)`, traced there; measured: `case:corpus/pairkeys2`, a card's
    /// row divided out of a D4 it sets half of].
    fn launch_registers(&mut self, d6: u32) {
        let (size, base) = (self.stack_size, self.stack_top - self.stack_size);
        let entry = self.own_entry;
        let registers = &mut self.cpu.registers;
        registers.d = [size, 0x1001_0244, 0x18, 0xE, 0x0001_4B0C, base, d6, 0x0001_5164];
        registers.a[..5].copy_from_slice(&[self.stack_top - 4, entry, 0x0001_4FA4, 0x0001_5114, entry]);
    }

    /// A step of a program case's timeline, played as the host plays it:
    /// whether it is one played here.
    pub fn play(&mut self, step: Step) -> bool {
        self.timeline_step(step)
    }

    /// The tick the program was launched at.
    pub fn ticks(&self) -> u32 {
        self.events.ticks
    }

    /// A database of the program's own, put on the device after it by the
    /// host's installer: after the reset's, so after `read_fonts`.
    pub fn install(&mut self, image: &[u8]) -> Result<(), Stop> {
        // Past this one too the program's launch looks five times for the
        // saved preferences: 147,534 clocks each alone and 152,210 with one
        // beside it (case:launchinstall and case:trapcost40, traced); and
        // some 4,700 more to its first call (eighteen pairs, traced).
        const PASSED: u64 = 5 * 4_676 + 4_700;
        self.cpu.cycles += PASSED;
        self.installed_database(image).map(|_| ())
    }

    /// Low memory as a program finds it: the processor's vectors, all ones
    /// at address 0 and the ROM's handlers' addresses after it, and
    /// TRAP #15's the dispatcher; and the trap table. A program that takes a nil pointer for a
    /// text reads them: 62 bytes to the first nought [measured:
    /// case:lowmem].
    fn low_memory(&mut self) -> Answer {
        for (vector, holds) in VECTORS {
            self.write32(vector * 4, holds)?;
        }
        self.write32(VECTOR_TRAP_15, TRAP_ENTRY)?;
        self.write32(TRAP_TABLE_POINTER, TRAP_TABLE)?;
        // Where the Event Manager's queue is, from a System before where
        // the pen last was: read as that by YP File [measured:
        // case:lowmem#globals 448; case:corpus/ypfilekeys].
        self.write32(0x1C0, 0x00FF_FFFF)?;
        self.write32(0x1C4, 0x0001_3864)?;
        for index in 0..TRAPS {
            let selector = traps::SYSTEM_BASE + index;
            let is = if UNIMPLEMENTED.contains(&selector) { SYS_UNIMPLEMENTED } else { selector };
            self.write32(TRAP_TABLE + u32::from(index) * 4, routine(is))?;
        }
        // What follows the table is not the table, and SysGetTrapAddress
        // answers with it all the same. On the reference it is no address
        // in ROM or RAM [measured: case:trapsurv#end/table]; here, all ones.
        self.write32(TRAP_TABLE + u32::from(TRAPS) * 4, 0xFFFF_FFFF)
    }

    /// Runs until the probe ends, the program returns, something is not
    /// modelled, or `budget` instructions are spent.
    pub fn run(&mut self, budget: u64) -> Stop {
        match self.run_on(budget) {
            Stop::Fatal { file, line, message } => match self.system_error(file, line, message) {
                Err(stop) => stop,
                Ok(()) => Stop::Reset,
            },
            stop => stop,
        }
    }

    fn run_on(&mut self, budget: u64) -> Stop {
        const SLICE: u64 = 500;
        // With a line of the probe's begun, stopped soon after its end.
        const WRITING: u64 = 20;
        // As with a picture to be taken this tick.
        let until = self.cpu.instructions + budget;
        while self.cpu.instructions < until {
            if let Err(stop) = self.keep_key_globals() {
                return stop;
            }
            let pc = self.cpu.registers.pc;
            let writing = self.machine.sent.len() > self.events.read || self.picture_now();
            let exit = self.cpu.run(&mut self.machine, if writing { WRITING } else { SLICE });
            let tick = self.events.ticks;
            self.spent();
            if matches!(exit, Exit::Budget)
                && let Err(stop) = self.timer_interrupts(tick)
            {
                return stop;
            }
            // What the probe has asked the host for, read as it is written,
            // as the host reads it: its times are from then
            // (oracle/host/record.lua).
            if self.machine.sent.len() > self.events.read {
                self.read_pen_requests();
            }
            if let Err(stop) = self.pictures_meanwhile() {
                return stop;
            }
            match exit {
                Exit::Budget => {}
                Exit::ALine(_) if self.cpu.registers.pc == TRAP_ENTRY => match self.trap() {
                    Ok(()) | Err(Stop::Jumped) => {}
                    Err(stop) => return stop,
                },
                Exit::ALine(_) if self.cpu.registers.pc == RETURNED => {
                    let next = if let Some(next) = self.switching.take() {
                        self.left = Some(self.running.unwrap_or(launched::SELF));
                        next
                    } else if let Some(next) = self.before() {
                        next
                    } else {
                        return Stop::Returned;
                    };
                    if let Err(stop) = self.switch_program(next) {
                        return stop;
                    }
                }
                Exit::ALine(_) if self.cpu.registers.pc == CALLED_BACK => {
                    if let Err(stop) = self.returned_to_engine() {
                        return stop;
                    }
                }
                // A routine's word is its selector and two, the engine's
                // first two words before them.
                Exit::ALine(word) if self.cpu.registers.pc == routine(word.wrapping_sub(2)) => {
                    if let Err(stop) = self.routine_called(word.wrapping_sub(2)) {
                        return stop;
                    }
                }
                // An exception of the processor's the system has no use
                // for, a division by nought: "Fatal Exception" [read out:
                // +$9318, +$9378; measured: case:corpus/sbattlezero].
                Exit::Host(_) if VECTORS[2..13].iter().any(|&(_, at)| at == self.cpu.registers.pc) => {
                    return Stop::Fatal { file: "", line: 0, message: "Fatal Exception" };
                }
                exit => {
                    let at = self.cpu.registers.pc;
                    return Stop::Fault(format!("{exit:?} at {at:08x}, in a run from {pc:08x}"));
                }
            }
            if self.machine.sent.ends_with(b"#end\t\tok\n") {
                return Stop::Ended;
            }
        }
        Stop::Budget
    }

    /// The program's own clocks pass as ticks: `CYCLES_PER_TICK`
    /// of the 68000's a tick, its RAM and ROM read with no wait. The system's calls
    /// take no clocks here, though they take them on the reference.
    ///
    /// The system's interrupt takes some 60,000 clocks more of the tick it
    /// converts the battery at, where it sums a block of memory too (from
    /// 56,000 to 63,000), and 54,300 where the pen is looked at in that
    /// tick, the digitizer read once for both (a control's wait for the
    /// pen, the same calls in a tick with it and one without:
    /// case:corpus/alcalckeys2, traced; at ticks 1,110 to 3,110: case:trapcost12,
    /// case:trapcost13, case:trapcost24, traced, the tick placed by
    /// case:launchticks), a program woken by that tick waiting for it as
    /// well (BM at ticks 1,110 and, as the pen is lifted, 1,648: traced).
    ///
    /// The pen down, its interrupt reads the digitizer every second tick,
    /// which takes some 51,380, held or moved (160 reads of a steady loop,
    /// case:pollpen, traced): a program's loop of 79.6 ticks 94.3, the pen
    /// held, and 94.7, dragged [measured: case:penload, traced].
    ///
    /// A hard button pressed or let go, its interrupt looks at the keys at
    /// this tick and the four after, 6,662 each and 5,555 the last, which
    /// starts no timer again (Pocket Racer's, fourteen traced, each within
    /// 25).
    fn spent(&mut self) {
        const KEYS_READ: [u64; 5] = [6_662, 6_662, 6_662, 6_662, 5_555];
        self.interrupted();
        while self.cpu.cycles - self.cycles_counted >= CYCLES_PER_TICK {
            self.cycles_counted += CYCLES_PER_TICK;
            self.events.ticks += 1;
            self.cycles_counted -= self.checked();
            let ticks = self.events.ticks;
            let looked = self.button_keys().iter().filter_map(|&at| ticks.checked_sub(at)).min();
            if let Some(read) = looked.and_then(|since| KEYS_READ.get(since as usize)) {
                self.cycles_counted -= read;
            }
            if self.digitizer_read() {
                self.cycles_counted -= self.read_clocks();
            } else {
                self.cycles_counted -= self.pen_noticed(false);
            }
            self.interrupted();
        }
    }

    /// The interrupts that come within a tick, taken where the program has
    /// come to them.
    ///
    /// A hard button's as it goes down and as it is let go, its key put in
    /// the queue: 5,640 clocks, before the five reads of the keys [measured:
    /// case:corpus/pocketrakeys, case:corpus/blockskeys2, each one of some
    /// 35, traced].
    ///
    /// The clock's, each second of the device's power on: 1,298 clocks [measured:
    /// case:waitwake, its one tick of 515 polls and not 519, traced; 58 of
    /// four loops, each within two].
    ///
    /// The pen's, as it is put down: 3,256 clocks, whatever the program does
    /// then (eleven of seven programs, each within two, traced).
    fn interrupted(&mut self) {
        const TAKEN: u64 = 1_298;
        const BUTTON: u64 = 5_640;
        const PEN: u64 = 3_256;
        let tick = self.events.ticks;
        let come = events::second_within(self.clock_ticks()).is_some_and(|at| self.cpu.cycles.saturating_sub(self.cycles_counted) >= at);
        if come && self.second_in != tick {
            self.second_in = tick;
            self.cycles_counted = self.cycles_counted.saturating_sub(TAKEN);
        }
        let into = self.cpu.cycles.saturating_sub(self.cycles_counted);
        if self.button_in != tick && self.button_struck(tick, into) {
            self.button_in = tick;
            self.cycles_counted = self.cycles_counted.saturating_sub(BUTTON);
        }
        let into = self.cpu.cycles.saturating_sub(self.cycles_counted);
        if self.pen_in != tick && self.pen_struck(tick, into) {
            self.pen_in = tick;
            self.cycles_counted = self.cycles_counted.saturating_sub(PEN);
        }
    }

    /// Timer 2's interrupt, a tick's end, where the program has put a
    /// routine of its own in the level's vector, as Galax does, which
    /// counts its frames by it: taken where neither IMR nor SR masks it,
    /// and kept till then. The system's own is `spent`'s. The timer's
    /// 55,269 counts of three clocks are a tick (case:timer2).
    ///
    /// Port D has the hard buttons then, as the ROM reads them there [read
    /// out: Palm III ROM 3.0 +$261AE]. The reference's shows none, and the
    /// pen as the power button's bit (case:portbuttons): its emulator's
    /// doing, it is thought, and not followed, for the game to be playable.
    fn timer_interrupts(&mut self, since: u32) -> Answer {
        const VECTOR: u8 = 28;
        const LEVEL: u16 = 4 << 8;
        const MASK: u16 = 7 << 8;
        let routine = self.read32(u32::from(VECTOR) * 4)?;
        if VECTORS.contains(&(u32::from(VECTOR), routine)) {
            self.machine.timer_due = false;
            return Ok(());
        }
        self.machine.ports[palmloom_machine::PORT_D] = self.key_state().unwrap_or(0);
        let ticks = self.events.ticks;
        self.machine.pen_down =
            self.pen_down_now() || self.pen_waiting().any(|(down, up)| (down..up).contains(&ticks));
        if self.events.ticks != since {
            self.machine.timer_due = true;
        }
        if self.machine.timer_due && self.machine.timer_unmasked() && self.cpu.registers.sr & MASK < LEVEL {
            let pc = self.cpu.registers.pc;
            if let Err(exit) = self.cpu.take_exception(&mut self.machine, VECTOR, pc) {
                return fault(format!("{exit:?} as timer 2's interrupt is taken"));
            }
            self.cpu.registers.sr = self.cpu.registers.sr & !MASK | LEVEL;
        }
        Ok(())
    }

    /// The clocks the system's own check takes of this tick.
    fn checked(&self) -> u64 {
        const TAKEN: u64 = 60_000;
        const WITH_PEN: u64 = 54_300;
        if self.battery_reads().last() != Some(&self.events.ticks) {
            0
        } else if self.digitizer_read() || self.pen_noticed(false) > 0 {
            WITH_PEN
        } else {
            TAKEN
        }
    }

    /// A routine called at its address, the table's or one
    /// `SysGetTrapAddress` gave: it returns as any does.
    fn routine_called(&mut self, selector: u16) -> Answer {
        let from = self.cpu.registers.sp();
        let back = self.read32(from)?;
        self.cpu.registers.set_sp(from + 4);
        self.cpu.registers.pc = back;
        self.answer(selector, back)?;
        self.place_headers()
    }

    /// Calls the program's own code and runs it to its return, inside a
    /// trap: its arguments, as they are on the stack, and its answer, D0.
    /// The trap's place and stack are as they were after. What it calls
    /// may call the program back, and be finished when it returns.
    fn call_now(&mut self, function: u32, arguments: &[u8]) -> Result<u32, Stop> {
        const SLICE: u64 = 20_000;
        const BUDGET: u64 = 10_000_000;
        let (pc, sp) = (self.cpu.registers.pc, self.cpu.registers.sp());
        let frame = (sp - arguments.len() as u32) & !1;
        self.write(frame, arguments)?;
        self.write32(frame - 4, NESTED)?;
        self.cpu.registers.set_sp(frame - 4);
        self.cpu.registers.pc = function;
        let until = self.cpu.instructions + BUDGET;
        loop {
            self.keep_key_globals()?;
            let exit = self.cpu.run(&mut self.machine, SLICE);
            self.spent();
            match exit {
                Exit::Budget => {}
                Exit::ALine(_) if self.cpu.registers.pc == NESTED => break,
                Exit::ALine(_) if self.cpu.registers.pc == TRAP_ENTRY => match self.trap() {
                    // Jumped to within this call: gone on with here.
                    Err(Stop::Jumped) if self.cpu.registers.sp() < frame - 4 => {}
                    other => other?,
                },
                // A trap that called the program back, as `FrmSaveAllForms`
                // calls each form's handler, finished as at the top.
                Exit::ALine(_) if self.cpu.registers.pc == CALLED_BACK => self.returned_to_engine()?,
                Exit::ALine(word) if self.cpu.registers.pc == routine(word.wrapping_sub(2)) => {
                    self.routine_called(word.wrapping_sub(2))?;
                }
                exit => {
                    let at = self.cpu.registers.pc;
                    return fault(format!("{exit:?} at {at:08x}, in the program's code called from {pc:08x}"));
                }
            }
            if self.cpu.instructions > until {
                return fault(format!("the program's code at {function:08x} did not return"));
            }
        }
        let answer = self.cpu.registers.d[0];
        self.cpu.registers.pc = pc;
        self.cpu.registers.set_sp(sp);
        Ok(answer)
    }

    /// Calls the program's own code, a function of these long arguments,
    /// to return to the engine (`returned_to_engine`); what waits on it is
    /// the caller's to keep.
    fn call(&mut self, function: u32, arguments: &[u32]) -> Answer {
        let mut sp = self.cpu.registers.sp();
        for &argument in arguments.iter().rev() {
            sp -= 4;
            self.write32(sp, argument)?;
        }
        sp -= 4;
        self.write32(sp, CALLED_BACK)?;
        self.cpu.registers.set_sp(sp);
        self.cpu.registers.pc = function;
        Ok(())
    }

    /// The code `call` called has returned: its arguments off the stack,
    /// and the trap that waited on it finished.
    fn returned_to_engine(&mut self) -> Answer {
        if self.forms.waiting.is_empty() {
            return fault("returned to the engine, and nothing waits");
        }
        let sp = self.cpu.registers.sp() + 4;
        self.cpu.registers.set_sp(sp);
        self.called_back()
    }

    /// Answers a system call. The processor has taken `TRAP #15`'s
    /// exception: on its stack are the status register and the address of
    /// the selector, the word after the instruction. The routine is run
    /// here and the program resumed past the selector, its arguments still
    /// on its stack, as the ROM's dispatcher and routine would leave it.
    fn trap(&mut self) -> Answer {
        let frame = self.cpu.registers.sp();
        let status = self.read16(frame)?;
        let at = self.read32(frame + 2)?;
        // The word after the trap, its low twelve bits alone: a library's
        // where bit 11 is set, else the table's; the top four not looked
        // at, so 0x0306 is 0xA306, as Micro Trek calls it [read out: Palm
        // III ROM 3.0 +$88A, `TrapDispatcher`].
        // The engine's own loop's traps are in its words, not RAM.
        let own = at.checked_sub(ROM).and_then(|past| self.machine.engine.get(past as usize / 2)).copied();
        let word = own.map_or_else(|| self.read16(at), Ok)?;
        let selector = 0xA000 | (word & 0x0FFF);
        self.cpu.registers.set_sp(frame + 6);
        self.cpu.registers.sr = status;
        self.cpu.registers.pc = at + 2;

        // The routine is the table's, which a program may have changed
        // (`SysSetTrapAddress`).
        if selector >= LIBRARY_BASE {
            return self.library_trap(selector, at - 2);
        }
        let index = selector.wrapping_sub(traps::SYSTEM_BASE);
        if index >= TRAPS {
            return fault(format!(
                "trap {selector:04X}, called from {:08x}: past the table",
                at - 2
            ));
        }
        // The dispatcher's own work in D1's low word, four times the call's
        // number, which most calls leave there: a program that keeps
        // something in it over a call has lost it, as Jigsaw Puzzle its
        // event's type over MenuHandleEvent [read out: Palm III ROM 3.0
        // +$888E to +$88B6; measured: case:corpus/puzzlekeys2].
        let d1 = &mut self.cpu.registers.d[1];
        *d1 = *d1 & 0xFFFF_0000 | u32::from(index) << 2;
        let address = self.read32(TRAP_TABLE + u32::from(index) * 4)?;
        let own = address.wrapping_sub(ROUTINES) / 2;
        if address < ROUTINES || own >= u32::from(TRAPS) {
            // Code of the program's own: called as the dispatcher calls
            // it, to return past the selector.
            let sp = self.cpu.registers.sp() - 4;
            self.cpu.registers.set_sp(sp);
            self.write32(sp, at + 2)?;
            self.cpu.registers.pc = address;
            return Ok(());
        }
        let answered = self.answer(traps::SYSTEM_BASE + own as u16, at - 2);
        if answered.is_ok() {
            self.leave_scratch(traps::SYSTEM_BASE + own as u16);
        }
        match answered {
            Err(Stop::Fatal { file, line, message }) if !file.is_empty() => {
                return Err(self.patched_error(file, line, message));
            }
            other => other?,
        }
        self.place_headers()
    }

    /// What a traced trap's line says past its time, that its cost may turn
    /// on: its arguments; a form's objects' kinds; and, of a resource, how
    /// many of the program's own are passed to find it, and how many it has.
    fn told(&mut self, selector: u16) -> String {
        use std::fmt::Write as _;

        let sp = self.cpu.registers.sp();
        let [first, second, third] = [0, 4, 8].map(|at| self.read32(sp + at).unwrap_or(0));
        let mut more = format!(" args {first:08X} {second:08X} {third:08X}");
        // The event given: its type, its pen and what it tells.
        if selector == 0xA0A9 {
            let [kind, x, y, told] = [0, 4, 6, 8].map(|at| self.read16(first + at).unwrap_or(0));
            let _ = write!(more, " event {kind} {x} {y} {told:X}");
        }
        if matches!(selector, 0xA171 | 0xA174 | 0xA180) {
            let count = self.object_count(first).unwrap_or(0);
            let kinds: Vec<String> = (0..count)
                .filter_map(|index| self.object(first, index).ok())
                .map(|object| object.0.to_string())
                .collect();
            let _ = write!(more, " objects {}", kinds.join(","));
            for (_, at) in (0..count).filter_map(|index| self.object(first, index).ok()).filter(|object| object.0 == 2) {
                let held = [2, 4, 6, 8, 10, 16, 18, 20].map(|from| self.read16(at + from).unwrap_or(0) as i16);
                let _ = write!(more, " list {held:?}");
            }
        }
        if matches!(selector, 0xA055 | 0xA05C | 0xA05E | 0xA2B4) {
            let held = self.records_held(first);
            let _ = write!(more, " records {held}");
        }
        if matches!(selector, 0xA21B | 0xA21D)
            && let Ok((left, top, width, height)) = self.arg32(2).and_then(|at| self.plain_rectangle(at))
        {
            let shown = self.line_shown((left, top), (left + width - 1, top + height - 1));
            let _ = write!(more, " framed {left} {top} {width} {height} {}", shown.map_or(0, |shown| shown.0));
        }
        if selector == 0xA209 {
            let [left, top, width, height] = [0, 2, 4, 6].map(|at| self.read16(third + at).unwrap_or(0) as i16);
            let [across, down, how] = [12, 14, 16].map(|at| self.read16(sp + at).unwrap_or(0) as i16);
            let _ = write!(more, " copied {left} {top} {width} {height} to {across} {down} mode {}", how >> 8);
        }
        if matches!(selector, 0xA218..=0xA21A) {
            let [left, top, width, height] = [0, 2, 4, 6].map(|at| self.read16(first + at).unwrap_or(0));
            let corner = self.read16(sp + 4).unwrap_or(0);
            let off = self.drawing_offscreen().unwrap_or(false);
            let _ = write!(more, " rectangle {left} {top} {width} {height} {corner} {off}");
        }
        if selector == 0xA226 {
            let [width, height, bytes, flags] = [0, 2, 4, 6].map(|at| self.read16(first + at).unwrap_or(0));
            let _ = write!(more, " sp {sp:08X} bitmap {width} {height} {bytes} {flags:X}");
        }
        if selector == 0xA180 {
            let index = self.object_index(first, (second >> 16) as u16).unwrap_or(u16::MAX);
            let _ = write!(more, " index {index}");
        }
        if matches!(selector, 0xA05F | 0xA060) {
            let passed = self.own_position(first.to_be_bytes(), (second >> 16) as u16);
            let _ = write!(more, " passed {passed} of {}", self.resources.len());
        }
        more
    }

    /// D1 as a routine leaves it, of those that leave the same whatever
    /// they are asked: the status register put back by the memory calls,
    /// the base `StrIToA` divides by. The others that work in it, by their
    /// arguments, are not modelled [measured: case:scratchregs].
    fn leave_scratch(&mut self, selector: u16) {
        let left = match selector {
            0xA0F5 => 0x3C,
            0xA0C2 | 0xA027 => 0x10,
            0xA026 => 0x0001_0000,
            0xA0C9 => 0x0A,
            0xA011 | 0xA012 | 0xA013 | 0xA01E | 0xA021 | 0xA022 | 0xA02B | 0xA27B => 0x2000,
            0xA0A0 => 0x2008,
            _ => return,
        };
        self.cpu.registers.d[1] = left;
    }

    /// Runs a routine of the system's: its arguments are at the top of the
    /// stack, and the processor is already where it returns to.
    // A table, a line a trap: long as there are traps.
    #[allow(clippy::too_many_lines)]
    fn answer(&mut self, selector: u16, from: u32) -> Answer {
        if self.trace {
            let name = traps::kept(selector).map_or("?", |kept| kept.name);
            let ticks = f64::from(self.events.ticks)
                + f64::from(u32::try_from(self.cpu.cycles - self.cycles_counted).unwrap_or(u32::MAX))
                    / TICK;
            let first = self.read32(self.cpu.registers.sp()).unwrap_or(0);
            let more = self.told(selector);
            eprintln!("trap {selector:04X} {name} from {from:08x} {first:08X} at {ticks:.6}{more}");
        }
        self.table_checks(selector)?;
        self.charge(selector)?;
        if selector == SYS_UNIMPLEMENTED {
            // [read out: Palm III ROM 3.0 +$5ACC; measured: case:validate]
            return fatal("SystemMgr.c", 103, "Unimplemented");
        }
        if traps::kept(selector).is_none() {
            return Err(Stop::Unimplemented { selector, pc: from });
        }
        match selector {
            0xA007 => self.mem_num_heaps(),
            0xA004 => self.mem_card_info(),
            0xA008 => self.mem_num_ram_heaps(),
            0xA009 => self.mem_heap_id_of(),
            0xA00A => self.mem_heap_ptr(),
            0xA00B => self.mem_heap_free_bytes(),
            0xA00E => self.mem_heap_compact(),
            0xA066 => self.dm_search_resource(),
            0xA00C => self.mem_heap_size(),
            0xA00D => self.mem_heap_flags(),
            0xA011 => self.mem_chunk_new(),
            0xA012 => self.mem_chunk_free(),
            0xA013 => self.mem_ptr_new(),
            0xA014 => self.mem_ptr_recover_handle(),
            0xA016 => self.mem_ptr_size(),
            0xA018 => self.mem_heap_id(false),
            0xA01C => self.mem_ptr_resize(),
            0xA01E => self.mem_handle_new(),
            0xA01F => self.mem_handle_lock_count(),
            0xA021 => self.mem_handle_lock(),
            0xA022 => self.mem_handle_unlock(),
            0xA024 => self.mem_local_id_kind(),
            0xA026 => self.mem_move(),
            0xA027 => self.mem_set(),
            0xA02B => self.mem_handle_free(),
            0xA02D => self.mem_handle_size(),
            0xA02F => self.mem_heap_id(true),
            0xA030 => self.mem_handle_data_storage(),
            0xA032 => self.mem_handle_set_owner(),
            0xA015 => self.mem_chunk_flags(false),
            0xA017 => self.mem_chunk_owner(false),
            0xA019 => self.mem_chunk_card(false),
            0xA01B => self.mem_ptr_set_owner(),
            0xA01D => self.mem_chunk_reset_lock(false),
            0xA02C => self.mem_chunk_flags(true),
            0xA02E => self.mem_chunk_owner(true),
            0xA031 => self.mem_chunk_card(true),
            0xA034 => self.mem_chunk_reset_lock(true),
            0xA033 => self.mem_handle_resize(),
            0xA035 => self.mem_ptr_unlock(),
            0xA03A => self.mem_num_cards(),
            0xA233 => self.snd_do_cmd(),
            0xA1BD => self.menu_init(),
            0xA10F => self.ctl_hide_control(),
            0xA110 => self.ctl_show_control(),
            0xA1BE => self.menu_dispose(),
            0xA03C | 0xA03D => self.mem_semaphore(),
            0xA03E => self.mem_heap_dynamic(),
            0xA2D7 => self.mem_cmp(),
            0xA041 => self.dm_create_database(),
            0xA042 => self.dm_delete_database(),
            0xA043 => self.dm_num_databases(),
            0xA044 => self.dm_get_database(),
            0xA048 => self.dm_database_size(),
            0xA045 => self.dm_find_database(),
            0xA046 => self.dm_database_info(),
            0xA049 => self.dm_open_database(),
            0xA04A => self.dm_close_database(),
            0xA04C => self.dm_open_database_info(),
            0xA04E => self.dm_get_last_err(),
            0xA04D => self.dm_reset_record_states(),
            0xA04F => self.dm_num_records(),
            0xA050 => self.dm_record_info(),
            0xA051 => self.dm_set_record_info(),
            0xA054 => self.dm_move_record(),
            0xA055 => self.dm_new_record(),
            0xA056 => self.dm_remove_record(),
            0xA057 => self.dm_delete_record(),
            0xA05B => self.dm_query_record(),
            0xA05C => self.dm_get_record(),
            0xA05D => self.dm_resize_record(),
            0xA05E => self.dm_release_record(),
            0xA071 => self.dm_num_records_in_category(),
            0xA076 => self.dm_write(),
            0xA077 => self.dm_str_copy(),
            0xA079 => self.dm_write_check(),
            0xA07B => self.dm_find_record_by_id(),
            0xA07E => self.dm_set(),
            // DmGetResource looks in the program's own first, as
            // DmGet1Resource does only.
            0xA05F => self.dm_get_resource(),
            0xA060 => self.dm_get_1_resource(),
            0xA061 => self.dm_release_resource(),
            0xA064 => self.dm_find_resource_type(),
            0xA065 => self.dm_find_resource(),
            0xA067 => self.dm_num_resources(),
            0xA068 => self.dm_resource_info(),
            0xA06C => self.dm_new_resource(),
            0xA06D => self.dm_remove_resource(),
            0xA06E => self.dm_get_resource_index(),
            0xA0A7 => self.sys_ui_app_switch(),
            0xA0AC => self.sys_cur_app_database(),
            0xA0AE => self.sys_res_semaphore_create(),
            0xA0B8 => self.sys_lib_remove(),
            0xA0BE => self.sys_launch_console(),
            0xA0B9 => self.sys_lib_tbl_entry(),
            0xA0AF => self.sys_res_semaphore(Semaphore::Delete),
            0xA0B0 => self.sys_res_semaphore(Semaphore::Reserve),
            0xA0B1 => self.sys_res_semaphore(Semaphore::Release),
            0xA0B2 => self.sys_sleep(),
            0xA0F6 => self.tim_set_seconds(),
            0xA0BA => self.sys_lib_find(),
            0xA0BB => self.sys_battery_dialog(),
            0xA0C0 => self.sys_set_auto_off_time(),
            0xA238 => self.alm_set_alarm(),
            0xA239 => self.alm_get_alarm(),
            0xA23B => self.alm_enable_notification(),
            0xA099 => self.sys_timer_create(),
            0xA09A => self.sys_timer_write(),
            0xA0BF => self.sys_timer_delete(),
            0xA0D1 => self.slk_open(),
            0xA0D2 => self.slk_close(),
            0xA0D3 => self.slk_open_socket(),
            0xA0D4 => self.slk_close_socket(),
            0xA0D5 => self.slk_socket_ref_num(),
            0xA0D6 => self.slk_socket_set_timeout(),
            0xA0D7 => self.slk_flush_socket(),
            0xA0D8 => self.slk_set_socket_listener(),
            0xA0D9 => self.slk_send_packet(),
            0xA0DA => self.slk_receive_packet(),
            0xA2B0 => self.mdm_dial(),
            0xA2B1 => self.mdm_hang_up(),
            0xA231 => self.snd_set_default_volume(),
            0xA232 => self.snd_get_default_volume(),
            0xA0C1 => self.sys_form_pointer_array_to_strings(),
            0xA0FC => self.tim_seconds_to_date_time(),
            0xA0FD => self.tim_date_time_to_seconds(),
            0xA0FE => self.tim_adjust(),
            0xA11D => self.evt_get_event_asked(),
            0xA11B => self.evt_add_event_to_queue(),
            0xA11C => self.evt_copy_event(),
            0xA11E => self.evt_get_pen(),
            0xA124 => self.evt_pen_queue_size(),
            0xA12B => self.evt_key_queue_size(),
            0xA12C => self.evt_flush_key_queue(),
            0xA12D => self.evt_enqueue_key(),
            0xA130 => self.evt_reset_auto_off_timer(),
            0xA131 => self.evt_key_queue_empty(),
            0xA2CC => self.evt_event_avail(),
            0xA2CD => self.evt_sys_event_avail(),
            0xA2F6 => self.evt_add_unique_event_to_queue(),
            0xA0F7 => self.tim_get_ticks(),
            0xA25F => self.day_of(false),
            0xA260 => self.days_in_month(),
            0xA261 => self.day_of(true),
            0xA262 => self.date_days_to_date(),
            0xA263 => self.date_to_days(),
            0xA264 => self.date_adjust(),
            0xA265 => self.date_seconds_to_date(),
            0xA27A => self.ftr_unregister(),
            0xA27B => self.ftr_get(),
            0xA27C => self.ftr_set(),
            0xA27D => self.ftr_get_by_index(),
            0xA2E9 => self.sys_ticks_per_second(),
            0xA323 => self.sys_get_os_version_string(),
            0xA340 => self.hwr_get_rom_token(),
            0xA324 => self.sys_battery_info(true),
            0xA0B6 => self.sys_battery_info(false),
            0xA304 => self.win_set_colors(),
            0xA259 => self.crc16_calc_block(),
            0xA2C7 => self.dm_delete_category(),
            0xA22B => self.pref_open_preference_db_v10(),
            0xA1B2 => self.lst_erase_list(),
            0xA15C => self.fld_set_usable(),
            0xA088 => self.err_exception_list(),
            0xA1D6 => self.tbl_set_row_selectable(),
            0xA084 => self.err_display_file_line_msg(),
            0xA089 => self.sys_broadcast_action_code(),
            0xA08C => self.sys_reset(),
            0xA0AD => self.sys_fatal_alert(),
            0xA085 => self.err_set_jump(),
            0xA086 => self.err_long_jump(),
            0xA087 => self.err_throw(),
            0xA32B => self.frm_new_form(),
            0xA32C => self.ctl_new_control(),
            0xA32D => self.fld_new_field(),
            0xA32E => self.lst_new_list(),
            0xA32F => self.frm_new_label(),
            0xA330 => self.frm_new_bitmap(),
            0xA331 => self.frm_new_gadget(),
            0xA342 => self.exg_db_read(),
            0xA343 => self.exg_db_write(),
            0xA345 => self.frm_remove_object(),
            0xA312 => self.prg_start_dialog(),
            0xA313 => self.prg_stop_dialog(),
            0xA314 => self.prg_update_dialog(),
            0xA315 => self.prg_handle_event(),
            0xA316 => self.imc_read_no_semicolon(),
            0xA317 => self.imc_read_quotable(),
            0xA318 => self.imc_read_parameter(),
            0xA319 => self.imc_skip_parameters(),
            0xA31A => self.imc_read_white_space(),
            0xA31B => self.imc_write_quoted(),
            0xA31C => self.imc_write_no_semicolon(),
            0xA31D => self.imc_string_is_ascii(),
            0xA326 => self.win_validate_handle(),
            0xA327 => self.frm_validate_ptr(),
            0xA33D => self.sys_get_stack_info(),
            0xA33F => self.hwr_lcd_get_depth(),
            0xA332 => self.file_open(),
            0xA333 => self.file_close(),
            0xA334 => self.file_delete(),
            0xA335 => self.file_read_low(),
            0xA336 => self.file_write(),
            0xA337 => self.file_seek(),
            0xA338 => self.file_tell(),
            0xA339 => self.file_truncate(),
            0xA33A => self.file_control(),
            0xA33B => self.frm_active_state(),
            0xA33C => self.sys_get_app_info(),
            0xA305 => self.flp_dispatch(),
            0xA306 => self.flp_em_dispatch(),
            0xA163 => self.fnt_get_font(),
            0xA22D => self.pref_set_preferences(),
            0xA220 => self.win_draw_chars(),
            0xA33E => self.scr_display_mode(),
            0xA221 => self.win_erase_chars(),
            0xA222 => self.win_invert_chars(),
            0xA225 => self.win_set_underline_mode(),
            0xA22A => self.win_draw_inverted_chars(),
            0xA164 => self.fnt_set_font(),
            0xA165 => self.fnt_get_font_ptr(),
            0xA166 => self.fnt_base_line(),
            0xA167 => self.fnt_char_height(),
            0xA168 => self.fnt_line_height(),
            0xA169 => self.fnt_average_char_width(),
            0xA16A => self.fnt_char_width(),
            0xA16B => self.fnt_chars_width(),
            0xA16C => self.fnt_descender_height(),
            0xA16D => self.fnt_chars_in_width(),
            0xA16E => self.fnt_line_width(),
            0xA2D9 => self.fnt_word_wrap(),
            0xA2E3 => self.fnt_word_wrap_reverse_n_lines(),
            0xA2E4 => self.fnt_get_scroll_values(),
            0xA1C2 => self.menu_get_active_menu(),
            0xA1BF => self.menu_handle_event(),
            0xA1C0 => self.menu_draw_menu(),
            0xA111 => self.ctl_get_value(),
            0xA112 => self.ctl_set_value(),
            0xA113 => self.ctl_get_label(),
            0xA114 => self.ctl_set_label(),
            0xA117 => self.ctl_set_enabled(),
            0xA118 => self.ctl_set_usable(),
            0xA119 => self.ctl_enabled(),
            0xA16F => self.frm_init_form(),
            0xA170 => self.frm_delete_form(),
            0xA171 => self.frm_draw_form(),
            0xA172 => self.frm_erase_form(),
            0xA173 => self.frm_get_active_form(),
            0xA174 => self.frm_set_active_form(),
            0xA175 => self.frm_get_active_form_id(),
            0xA17A => self.frm_handle_event(),
            0xA17B => self.frm_get_form_bounds(),
            0xA17C => self.frm_get_window_handle(),
            0xA17D => self.frm_get_form_id(),
            0xA17F => self.frm_get_number_of_objects(),
            0xA180 => self.frm_get_object_index(),
            0xA181 => self.frm_get_object_id(),
            0xA182 => self.frm_get_object_type(),
            0xA183 => self.frm_get_object_ptr(),
            0xA184 => self.frm_hide_object(),
            0xA185 => self.frm_show_object(),
            0xA188 => self.frm_get_control_value(),
            0xA189 => self.frm_set_control_value(),
            0xA18A => self.frm_get_control_group_selection(),
            0xA18B => self.frm_set_control_group_selection(),
            0xA190 => self.frm_get_title(),
            0xA197 => self.frm_get_first_form(),
            0xA198 => self.frm_visible(),
            0xA199 => self.frm_get_object_bounds(),
            0xA19B => self.frm_goto_form(),
            0xA192 => self.frm_alert(),
            0xA194 => self.frm_custom_alert(),
            0xA19C => self.frm_popup_form(),
            0xA19E => self.frm_return_to_form(),
            0xA19F => self.frm_set_event_handler(),
            0xA1A0 => self.frm_dispatch_event(),
            0xA1A1 => self.frm_close_all_forms(),
            0xA1FF => self.win_get_active_window(),
            0xA1B1 => self.lst_draw_list(),
            0xA1B9 => self.lst_make_item_visible(),
            0xA2DC => self.sys_create_panel_list(),
            0xA2DB => self.sys_create_data_base_list(),
            0xA010 => self.mem_heap_free_by_owner_id(),
            0xA07F => self.dm_create_database_from_image(),
            0xA0B3 => self.with_arguments(&[0, 0], Self::sys_keyboard_dialog),
            0xA101 => self.made_later(&[], 12, &[1, 0, 1, 0, 0, 0, 0, 0, 1, 0], Self::category_create_list),
            0xA102 => self.made_later(&[], 8, &[0; 6], Self::category_free_list),
            0xA105 => self.category_edit_asked(false, false),
            0xA2C5 => self.category_edit_asked(true, false),
            0xA322 => self.category_edit_asked(true, true),
            0xA106 => self.made_later(&[], 22, &[1, 0, 0, 0, 0, 0], Self::category_select),
            0xA227 => {
                let modal = self.window_modal(self.arg32(0)?)?;
                self.answer_number(i32::from(modal))
            }
            0xA25A => self.made_later(&[0, 0], 16, &[], Self::select_day),
            0xA29A => self.pwd_remove(),
            0xA03B => self.mem_debug_mode(),
            0xA091 => self.sys_set_a5(),
            // A kernel's address, the same on both ROMs [measured:
            // case:hwrcalls].
            0xA09E => self.answer_number(96_512),
            0xA0A3 => self.sys_new_owner_id(),
            0xA0A5 => self.sys_disable_ints(),
            0xA0A6 => self.sys_restore_status(),
            0xA0FA => self.tim_get_alarm(),
            0xA248 => self.hwr_battery_level(),
            0xA249 => self.hwr_delay(),
            0xA257 => self.hwr_dock_signals(),
            // Plugged in, and a key's double taps are not kept [measured:
            // case:hwrcalls].
            0xA258 => self.answer_number(1),
            0xA273 => self.pen_screen_to_raw(),
            // `KeyResetDoubleTap`; and `HwrBacklight`, asked or set, of a
            // device with none [measured: case:hwrcalls].
            0xA2A3 | 0xA2EA | 0xA341 | 0xA344 => self.answer_number(0),
            0xA128 => self.evt_dequeue_pen_point(),
            0xA129 => self.evt_flush_next_pen_stroke(),
            0xA12F => self.evt_wakeup(),
            0xA132 => self.evt_enable_graffiti(),
            0xA292 => self.grf_process_stroke(),
            0xA282 => self.grf_flush_points(),
            0xA283 => self.grf_add_point(),
            0xA289 => self.grf_get_num_points(),
            0xA28A => self.grf_get_point(),
            0xA287 => self.grf_get_macro(),
            0xA28E => self.grf_get_macro_name(),
            0xA28F => self.grf_delete_macro(),
            0xA290 => self.grf_add_macro(),
            0xA291 => self.grf_get_and_expand_macro(),
            0xA2D2 => self.pref_set_preference(),
            0xA1B3 => self.lst_get_selection(),
            0xA1BB => self.lst_popup_list(),
            0xA08E => self.sys_app_launch(),
            0xA0A0 => self.sys_task_delay(),
            0xA325 => self.sys_ui_busy(),
            0xA125 => self.evt_flush_pen_queue(),
            0xA269 => self.find_trap(),
            0xA26A => self.find_str_in_str(),
            0xA26B => self.find_save_match(),
            0xA26C => self.find_get_line_bounds(),
            0xA26D => self.find_draw_header(),
            0xA271 => self.pen_calibrate(),
            0xA274 => self.pen_reset_calibration(),
            0xA2E0 => self.pref_open_preference_db(),
            0xA2E1 => self.sys_graffiti_reference_dialog(),
            0xA2E2 => self.sys_keyboard_dialog(),
            0xA0A9 => self.sys_handle_event(),
            0xA14F => self.fld_get_attributes(),
            0xA13B => self.fld_handle_event(),
            0xA13C => self.fld_paste(),
            0xA150 => self.fld_set_attributes(),
            0xA158 => self.fld_set_text_handle(),
            0xA13D => self.fld_recalculate_field(),
            0xA161 => self.fld_send_height_change_notification(),
            0xA147 => self.fld_set_scroll_position(),
            0xA144 => self.fld_release_focus(),
            0xA154 => self.fld_compact_text(),
            0xA17E => self.frm_get_form_ptr(),
            0xA193 => self.frm_do_dialog(),
            0xA195 => self.frm_help(),
            0xA320 => self.font_select(),
            0xA18E => self.frm_get_label(),
            0xA2D0 => self.select_day(),
            0xA2A7 => self.dlk_control(),
            0xA187 => self.frm_set_object_position(),
            0xA2A9 => self.dlk_get_sync_info(),
            0xA2AC => self.sys_lib_load(),
            0xA2F0 => self.frm_set_menu(),
            0xA2AE => self.snd_create_midi_list(),
            0xA1B0 => self.lst_set_draw_function(),
            0xA109 => self.category_truncate_name(),
            0xA186 => self.frm_get_object_position(),
            0xA10E => self.ctl_erase_control(),
            0xA10D => self.ctl_draw_control(),
            0xA2B4 => self.dm_insertion_sort(),
            0xA06F => self.dm_quick_sort(),
            0xA2EF => self.phone_number_lookup(),
            0xA303 => self.frm_set_object_bounds(),
            0xA25B => self.select_time(),
            0xA2AF => self.abt_show_about(),
            0xA18C => self.frm_copy_label(),
            0xA1A4 => self.frm_set_gadget_data(),
            0xA1A3 => self.frm_get_gadget_data(),
            0xA267 => self.date_to_dow_dm_format(),
            0xA31E => self.tbl_get_item_font(),
            0xA13F => self.fld_set_text(),
            0xA1B7 => self.lst_set_selection(),
            0xA1B4 => self.lst_get_selection_text(),
            0xA1B8 => self.lst_set_list_choices(),
            0xA1B6 => self.lst_set_height(),
            0xA137 => self.fld_free_memory(),
            0xA296 => self.get_char_caseless_value(),
            0xA297 => self.pwd_exists(),
            0xA298 => self.pwd_verify(),
            0xA299 => self.pwd_set(),
            0xA1CE => self.tbl_select_item(),
            0xA1E2 => self.tbl_insert_row(),
            0xA1ED => self.tbl_grab_focus(),
            0xA1E9 => self.tbl_get_current_field(),
            0xA1E7 => self.tbl_release_focus(),
            0xA143 => self.fld_grab_focus(),
            0xA2B3 => self.sys_insertion_sort(),
            0xA0AB => self.sys_q_sort(),
            0xA078 => self.dm_get_next_database_by_type_creator(),
            0xA047 => self.dm_set_database_info(),
            0xA020 => self.mem_handle_to_local_id(),
            0xA266 => self.date_to_ascii(),
            0xA268 => self.time_to_ascii(),
            0xA270 => self.pen_get_raw_pen(),
            0xA272 => self.pen_raw_to_screen(),
            0xA191 => self.frm_set_title(),
            0xA2D8 => self.tbl_set_column_edit_indicator(),
            0xA18F => self.frm_set_category_label(),
            0xA2A2 => self.key_current_state(),
            0xA2CF => self.key_set_mask(),
            0xA1D2 => self.tbl_unhighlight_selection(),
            0xA1EC => self.tbl_set_column_width(),
            0xA1F5 => self.tbl_set_column_spacing(),
            0xA1D8 => self.tbl_set_load_data_procedure(),
            0xA1D9 => self.tbl_set_save_data_procedure(),
            0xA196 => self.frm_update_scrollers(),
            0xA1A2 => self.frm_save_all_forms(),
            0xA0F5 => self.tim_get_seconds(),
            0xA0DF => self.fpl_init(),
            0xA0E0 => self.fpl_free(),
            0xA0E1 => self.fpl_f_to_a(),
            0xA0E2 => self.fpl_a_to_f(),
            0xA0E3 => self.fpl_base10_info(),
            0xA0E4 => self.fpl_long_to_float(),
            0xA0E5 => self.fpl_float_to_long(),
            0xA0E6 => self.fpl_float_to_ulong(),
            0xA0E7 => self.fpl_mul(),
            0xA0E8 => self.fpl_add(),
            0xA0E9 => self.fpl_sub(),
            0xA0EA => self.fpl_div(),
            0xA1C1 => self.menu_erase_status(),
            0xA234 => self.snd_play_system_sound(),
            0xA2AD => self.snd_play_smf(),
            0xA2EB => self.dm_database_protect(),
            0xA2F1 => self.enc_digest_md5(),
            0xA2FD => self.enc_digest_md4(),
            0xA2FE => self.enc_des(),
            0xA2D1 => self.pref_get_preference(),
            0xA2F9 => self.loc_get_number_separators(),
            0xA19D => self.frm_update_form(),
            0xA122 => self.evt_get_pen_btn_list(),
            0xA058 => self.dm_archive_record(),
            0xA19A => self.frm_copy_title(),
            0xA280 => self.grf_get_state(),
            0xA281 => self.grf_set_state(),
            0xA023 => self.mem_local_id_to_global(),
            0xA025 => self.mem_local_id_to_ptr(),
            0xA01A => self.mem_ptr_to_local_id(),
            0xA052 => self.dm_attach_record(),
            0xA053 => self.dm_detach_record(),
            0xA2F2 => self.dm_find_sort_position(),
            0xA059 => self.dm_new_handle(),
            0xA295 => self.get_char_attr(),
            0xA108 => self.category_set_trigger_label(),
            0xA2B6 => self.scl_set_scroll_bar(),
            0xA039 => self.mem_heap_check(),
            0xA107 => self.category_get_next(),
            0xA1A8 => self.ins_pt_initialize(),
            0xA294 => self.get_char_sort_value(),
            0xA2B7 => self.scl_draw_scroll_bar(),
            0xA2B8 => self.scl_handle_event(),
            0xA2E7 => self.scl_get_scroll_bar(),
            0xA22C => self.pref_get_preferences(),
            0xA2D3 => self.pref_get_app_preferences(),
            0xA0C2 => self.sys_random(),
            0xA321 => self.fnt_define_font(),
            0xA2DE => self.str_printf(),
            0xA2DF => self.str_v_printf(),
            0xA2A4 => self.key_rates(),
            0xA22E => self.pref_get_app_preferences_v10(),
            0xA22F => self.pref_set_app_preferences_v10(),
            0xA2D4 => self.pref_set_app_preferences(),
            0xA308 | 0xA309 | 0xA30B => self.exg_put(),
            0xA30A => self.exg_get(),
            0xA30D | 0xA30E => self.exg_moved(),
            0xA30C => self.exg_disconnect(),
            0xA30F => self.exg_register_data(),
            0xA301 => self.category_set_name(),
            0xA075 => self.dm_open_database_by_type_creator(),
            0xA036 => self.mem_local_id_to_locked_ptr(),
            0xA070 => self.dm_query_next_in_category(),
            0xA073 => self.dm_seek_record_in_category(),
            0xA072 => self.dm_position_in_category(),
            0xA103 => self.category_find(),
            0xA104 => self.category_get_name(),
            0xA2C3 => self.category_create_list(),
            0xA2C4 => self.category_free_list(),
            0xA2C6 => self.category_select(),
            0xA1BA => self.lst_get_number_of_items(),
            0xA1BC => self.lst_set_position(),
            0xA212 => self.win_clip_rectangle(),
            0xA2FC => self.category_initialize(),
            0xA2F5 => self.sys_string_by_index(),
            0xA2D5 => self.frm_point_in_title(),
            0xA25C => self.day_draw_day_selector(),
            0xA25D => self.day_handle_event(),
            0xA25E => self.day_draw_days(),
            0xA2E5 => self.tbl_set_row_static_height(),
            0xA2F3 => self.sys_binary_search(),
            0xA2F4 => self.sys_err_string(),
            0xA2F7 => self.str_localize_number(),
            0xA2F8 => self.str_delocalize_number(),
            0xA2FA => self.menu_set_active_menu_rsc_id(),
            0xA2FB => self.lst_scroll_list(),
            0xA2FF => self.lst_get_visible_items(),
            0xA300 => self.win_set_window_bounds(),
            0xA2EC => self.tbl_set_bounds(),
            0xA2E6 => self.tbl_has_scroll_bar(),
            0xA15B => self.fld_set_max_chars(),
            0xA162 => self.fld_make_fully_visible(),
            0xA1CA => self.tbl_draw_table(),
            0xA1CB => self.tbl_erase_table(),
            0xA1CD => self.tbl_get_item_bounds(),
            0xA1CF => self.tbl_get_item_int(),
            0xA1D0 => self.tbl_set_item_int(),
            0xA1D1 => self.tbl_set_item_style(),
            0xA31F => self.tbl_set_item_font(),
            0xA1DB => self.tbl_set_row_height(),
            0xA1D3 => self.tbl_set_row_usable(),
            0xA1D4 => self.tbl_get_number_of_rows(),
            0xA1D5 => self.tbl_set_custom_draw_procedure(),
            0xA1D7 => self.tbl_row_selectable(),
            0xA1DA => self.tbl_get_bounds(),
            0xA1DC => self.tbl_get_column_width(),
            0xA1DD => self.tbl_get_row_id(),
            0xA1DE => self.tbl_set_row_id(),
            0xA1DF => self.tbl_mark_row_invalid(),
            0xA1E0 => self.tbl_mark_table_invalid(),
            0xA1E1 => self.tbl_get_selection(),
            0xA1E3 => self.tbl_remove_row(),
            0xA1E4 => self.tbl_row_invalid(),
            0xA1E5 => self.tbl_redraw_table(),
            0xA1E6 => self.tbl_row_usable(),
            0xA1E8 => self.tbl_editing(),
            0xA1EA => self.tbl_set_column_usable(),
            0xA1EB => self.tbl_get_row_height(),
            0xA1EE => self.tbl_set_item_ptr(),
            0xA1EF => self.tbl_find_row_id(),
            0xA1F0 => self.tbl_get_last_usable_row(),
            0xA1F1 => self.tbl_get_column_spacing(),
            0xA1F2 => self.tbl_find_row_data(),
            0xA1F3 => self.tbl_get_row_data(),
            0xA1F4 => self.tbl_set_row_data(),
            0xA115 => self.ctl_handle_event(),
            0xA1B5 => self.lst_handle_event(),
            0xA116 => self.ctl_hit_control(),
            0xA151 => self.fld_send_change_notification(),
            0xA157 => self.fld_set_text_allocated_size(),
            0xA176 => self.frm_get_user_modified_state(),
            0xA177 => self.frm_set_not_user_modified(),
            0xA04B => self.dm_next_open_database(),
            0xA05A => self.dm_remove_secret_records(),
            0xA062 => self.dm_resize_resource(),
            0xA063 => self.dm_next_open_res_database(),
            0xA069 => self.dm_set_resource_info(),
            0xA06A => self.dm_attach_resource(),
            0xA06B => self.dm_detach_resource(),
            0xA074 => self.dm_move_category(),
            0xA2B2 => self.dm_search_record(),
            0xA133 => self.fld_copy(),
            0xA134 => self.fld_cut(),
            0xA135 => self.fld_draw_field(),
            0xA136 => self.fld_erase_field(),
            0xA138 => self.fld_get_bounds(),
            0xA13E => self.fld_set_bounds(),
            0xA1CC => self.tbl_handle_event(),
            0xA139 => self.fld_get_text_ptr(),
            0xA13A => self.fld_get_selection(),
            0xA140 => self.fld_get_font(),
            0xA141 => self.fld_set_font(),
            0xA142 => self.fld_set_selection(),
            0xA145 => self.fld_get_ins_pt_position(),
            0xA146 => self.fld_set_ins_pt_position(),
            0xA302 => self.fld_set_insertion_point(),
            0xA148 => self.fld_get_scroll_position(),
            0xA149 => self.fld_get_text_height(),
            0xA14A => self.fld_get_text_allocated_size(),
            0xA14B => self.fld_get_text_length(),
            0xA14C => self.fld_scroll_field(),
            0xA14D => self.fld_scrollable(),
            0xA14E => self.fld_get_visible_lines(),
            0xA152 => self.fld_calc_field_height(),
            0xA153 => self.fld_get_text_handle(),
            0xA155 => self.fld_dirty(),
            0xA156 => self.fld_word_wrap(),
            0xA159 => self.fld_set_text_ptr(),
            0xA15A => self.fld_get_max_chars(),
            0xA15D => self.fld_insert(),
            0xA10A => self.clipboard_add_item(),
            0xA10C => self.clipboard_get_item(),
            0xA15E => self.fld_delete(),
            0xA15F => self.fld_undo(),
            0xA160 => self.fld_set_dirty(),
            0xA2DA => self.fld_get_scroll_values(),
            0xA2E8 => self.fld_get_number_of_blank_lines(),
            0xA178 => self.frm_get_focus(),
            0xA179 => self.frm_set_focus(),
            0xA1A9 => self.ins_pt_set_location(),
            0xA1AA => self.ins_pt_get_location(),
            0xA1AB => self.ins_pt_enable(),
            0xA1AC => self.ins_pt_enabled(),
            0xA1AD => self.ins_pt_set_height(),
            0xA1AE => self.ins_pt_get_height(),
            0xA1AF => self.ins_pt_check_blink(),
            0xA200 => self.display_window(),
            0xA201 => self.win_get_first_window(),
            0xA1FE => self.win_get_draw_window(),
            0xA1F6 => self.win_create_window(),
            0xA1F7 => self.win_create_offscreen_window(),
            0xA1F8 => self.win_delete_window(),
            0xA202 => self.win_enable_window(true),
            0xA203 => self.win_enable_window(false),
            0xA1C3 => self.menu_set_active_menu(),
            0xA1FC => self.win_set_active_window(),
            0xA1FD => self.win_set_draw_window(),
            0xA204 => self.win_get_window_frame_rect(),
            0xA205 => self.win_draw_window_frame(),
            0xA207 => self.win_save_bits(),
            0xA208 => self.win_restore_bits(),
            0xA209 => self.win_copy_rectangle(),
            0xA20A => self.win_scroll_rectangle(),
            0xA20D => self.win_point(false),
            0xA20E => self.win_point(true),
            0xA226 => self.win_draw_bitmap(),
            0xA20F => self.win_get_clip(),
            0xA206 => self.win_erase_window(),
            0xA20B => self.win_get_display_extent(),
            0xA20C => self.win_get_window_extent(),
            0xA210 => self.win_set_clip(),
            0xA211 => self.win_reset_clip(),
            0xA1F9 => self.win_initialize_window(),
            0xA213 => self.win_draw_line(),
            0xA214 => self.win_draw_gray_line(),
            0xA215 => self.win_erase_line(),
            0xA216 => self.win_invert_line(),
            0xA217 => self.win_fill_line(),
            0xA218 => self.win_draw_rectangle(),
            0xA219 => self.win_erase_rectangle(),
            0xA21A => self.win_invert_rectangle(),
            0xA21B => self.win_draw_rectangle_frame(),
            0xA21C => self.win_draw_gray_rectangle_frame(),
            0xA21D => self.win_erase_rectangle_frame(),
            0xA21E => self.win_invert_rectangle_frame(),
            0xA29B => self.gsi_initialize(),
            0xA29C => self.gsi_set_location(),
            0xA29D => self.gsi_enable(),
            0xA29E => self.gsi_enabled(),
            0xA29F => self.gsi_set_shift_state(),
            0xA21F => self.win_get_frames_rectangle(),
            0xA223 => self.win_get_pattern(),
            0xA224 => self.win_set_pattern(),
            0xA228 => self.win_get_window_bounds(),
            0xA229 => self.win_fill_rectangle(),
            0xA08F => self.sys_app_startup(),
            0xA0C5 => self.str_copy(),
            0xA0BC => self.sys_copy_string_resource(),
            0xA0C6 => self.str_cat(),
            0xA0C7 => self.str_len(),
            0xA0C8 => self.str_compare(&collation::VALUE, None),
            0xA0C9 => self.str_i_to_a(),
            0xA0CA => self.str_compare(&collation::CASELESS, None),
            0xA0CB => self.str_i_to_h(),
            0xA0CC => self.str_chr(),
            0xA0CD => self.str_str(),
            0xA0CE => self.str_a_to_i(),
            0xA0CF => self.str_to_lower(),
            0xA2CE => self.str_n_copy(),
            0xA2D6 => self.str_n_cat(),
            0xA2ED => self.str_compare(&collation::VALUE, Some(8)),
            0xA2EE => self.str_compare(&collation::CASELESS, Some(8)),
            0xA090 => self.sys_app_exit(),
            0xA093 => self.sys_get_trap_address(),
            0xA092 => self.sys_set_trap_address(),
            0xA037 => self.mem_set_debug_mode(),
            0xA07C => self.dm_get_app_info_id(),
            0xA07D => self.dm_find_sort_position_v10(),
            0xA2B5 => self.lst_set_top_item(),
            WIN_ADD_WINDOW => self.win_add_window(),
            0xA1C4 => self.rct_set_rectangle(),
            0xA1C5 => self.rct_copy_rectangle(),
            0xA1C6 => self.rct_inset_rectangle(),
            0xA1C7 => self.rct_offset_rectangle(),
            0xA1C8 => self.rct_pt_in_rectangle(),
            0xA1C9 => self.rct_get_intersection(),
            _ => fault(format!("{selector:04X} is kept and nothing answers it")),
        }
    }

    // --- memory, as the engine reads and writes it -----------------------

    fn read16(&self, address: u32) -> Result<u16, Stop> {
        let read = self.machine.memory.read16(address & ADDRESS_MASK);
        read.ok_or_else(|| Stop::Fault(format!("a word read at {address:08x}, which is not RAM")))
    }

    fn read32(&self, address: u32) -> Result<u32, Stop> {
        let read = self.machine.memory.read32(address & ADDRESS_MASK);
        read.ok_or_else(|| Stop::Fault(format!("a long read at {address:08x}, which is not RAM")))
    }

    /// A long as the bus gives it, nought where nothing is.
    fn read32_or_nothing(&self, address: u32) -> u32 {
        self.machine.memory.read32(address & ADDRESS_MASK).unwrap_or(0)
    }

    fn write(&mut self, address: u32, bytes: &[u8]) -> Answer {
        let written = self.machine.memory.write(address & ADDRESS_MASK, bytes);
        written.ok_or_else(|| Stop::Fault(format!("a write at {address:08x}, which is not RAM")))
    }

    fn write16(&mut self, address: u32, value: u16) -> Answer {
        self.write(address, &value.to_be_bytes())
    }

    fn write32(&mut self, address: u32, value: u32) -> Answer {
        self.write(address, &value.to_be_bytes())
    }

    /// A chunk of noughts, at an even address: below those before it, or
    /// past the RAM where the storage heap's are in the way. Never taken
    /// back.
    fn chunk(&mut self, size: u32) -> Result<u32, Stop> {
        let size = size.next_multiple_of(2);
        if size > self.next - self.storage_used() {
            let at = self.spilt;
            if size as usize > ANSWERED - (at - CARD) as usize {
                return fault(format!("no room for a chunk of {size} bytes"));
            }
            self.spilt += size;
            return Ok(at);
        }
        self.next -= size;
        self.write(self.next, &vec![0; size as usize])?;
        Ok(self.next)
    }

    fn resource(&self, kind: [u8; 4], id: u16) -> Option<&[u8]> {
        let found = self
            .resources
            .iter()
            .find(|(k, i, _)| *k == FourCc(kind) && *i == id);
        found.map(|(_, _, data)| data.as_slice())
    }

    // --- arguments: C's convention, on the stack, the first lowest -------

    /// A call of the system's made with these arguments, as another of
    /// its own makes it.
    fn with_arguments(&mut self, arguments: &[u8], call: impl FnOnce(&mut Self) -> Answer) -> Answer {
        let sp = self.cpu.registers.sp();
        let at = (sp - arguments.len() as u32) & !1;
        self.write(at, arguments)?;
        self.cpu.registers.set_sp(at);
        let answer = call(self);
        self.cpu.registers.set_sp(sp);
        answer
    }

    /// A call as the first system had it, made as the later one: the first
    /// bytes of its arguments between what goes before them and after
    /// [read out: Palm III ROM 3.0 +$32890, +$328D2, +$32914, +$4954A;
    /// measured: case:v10calls].
    fn made_later(
        &mut self,
        before: &[u8],
        kept: u32,
        after: &[u8],
        call: impl FnOnce(&mut Self) -> Answer,
    ) -> Answer {
        let sp = self.cpu.registers.sp();
        let mut arguments = before.to_vec();
        for offset in 0..kept {
            arguments.push(self.byte(sp + offset)?);
        }
        arguments.extend_from_slice(after);
        self.with_arguments(&arguments, call)
    }

    fn arg16(&self, offset: u32) -> Result<u16, Stop> {
        self.read16(self.cpu.registers.sp() + offset)
    }

    fn arg32(&self, offset: u32) -> Result<u32, Stop> {
        self.read32(self.cpu.registers.sp() + offset)
    }

    // --- the system ------------------------------------------------------

    /// `SysAppInfoPtr SysGetAppInfo(SysAppInfoPtr *uiAppPP, SysAppInfoPtr
    /// *actionCodeAppPP)`, a trap of later Palm OS that the 3.0 ROM's table
    /// already answers, as Vexed calls it: the program's own info, as
    /// `SysAppStartup` made it, answered and written for the program with
    /// the user interface, and nil for the one launched by a command
    /// [measured: case:traps35]. Asked of a program launched by a command
    /// without globals: not measured.
    fn sys_get_app_info(&mut self) -> Answer {
        if self.app_info == 0 {
            return fault("SysGetAppInfo without a program started with globals: not measured");
        }
        let info = self.own_info()?;
        let (ui, action) = (self.arg32(0)?, self.arg32(4)?);
        if ui != 0 {
            self.write32(ui, info)?;
        }
        if action != 0 {
            self.write32(action, 0)?;
        }
        self.cpu.registers.a[0] = info;
        Ok(())
    }

    /// The program's `SysAppInfoType`, by the long at A5, in its globals,
    /// where the system keeps it: every look at the resources and the
    /// databases open starts there, and a program that has written over it
    /// ends in a fatal exception, an address error, at the next [read out:
    /// Palm III ROM 3.0's `SysGetAppInfo` and what calls it; measured:
    /// case:appinfoptr, case:corpus/rot13ckeys, traced]. Of an even
    /// address where nothing is, not measured.
    pub(super) fn own_info(&self) -> Result<u32, Stop> {
        if self.app_info == 0 {
            return Ok(0);
        }
        let info = self.read32(self.cpu.registers.a[5] & 0x7FFF_FFFF)?;
        if info & 1 != 0 {
            return Err(Stop::Fatal { file: "", line: 0, message: "Fatal Exception" });
        }
        self.read32(info + 52).map(|_| info)
    }

    /// `Err SysAppStartup(SysAppInfoPtr *appInfoPP, MemPtr *prevGlobalsP,
    /// MemPtr *globalsPtrP)`: what a program's start-up code calls first.
    /// It makes the program's globals -- `code` 0 says how many bytes below
    /// and above A5, `data` 0 holds what they start as -- and points A5 at
    /// them.
    fn sys_app_startup(&mut self) -> Answer {
        let (info_out, previous_out, globals_out) =
            (self.arg32(0)?, self.arg32(4)?, self.arg32(8)?);
        let (command, block, flags) = self.launch;
        if flags & NEW_GLOBALS == 0 {
            // Launched with no globals of its own, as a lookup is: none
            // made, A5 the caller's [measured: case:datelookup].
            let info = self.chunk(64)?;
            self.write16(info, command)?;
            self.write32(info + 2, block)?;
            self.write16(info + 6, flags)?;
            self.write32(info_out, info)?;
            self.write32(previous_out, self.cpu.registers.a[5])?;
            self.write32(globals_out, 0)?;
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }

        let Some(sizes) = self.resource(*b"code", 0).filter(|code| code.len() >= 8) else {
            return fault("no code 0");
        };
        let above = u32::from_be_bytes([sizes[0], sizes[1], sizes[2], sizes[3]]);
        let below = u32::from_be_bytes([sizes[4], sizes[5], sizes[6], sizes[7]]);
        // A chunk of the dynamic heap by pointer, from the top [measured:
        // case:heapplace#globals; case:dynheap, its chunk eight bytes more
        // than they].
        let Some(globals) = self.new_chunk(memory::DYNAMIC, below + above, None) else {
            return fault(format!("globals of {} bytes: no room in the dynamic heap", below + above));
        };
        self.set_owner(globals, 0)?;
        // Cleared, whatever a program before left there [read out: Palm III
        // ROM 3.0 +$7A04; measured: case:corpus/buttonsround, traced].
        self.write(globals, &vec![0; (below + above) as usize])?;
        let a5 = globals + below;
        if let Some(data) = self.resource(*b"data", 0).map(<[u8]>::to_vec) {
            self.unpack_data(&data, a5)?;
        }

        // The SysAppInfoType a program reads its launch from: the command,
        // the parameter block, the flags, as the start-up code reads them;
        // code 1's handle, as `DmGet1Resource` gives it, its stack's start
        // and end, its owner, its globals' chunk, A5 and its globals' end,
        // as Space Trader's start-up code reads them to load the rest of
        // its code [measured: case:appinfo]. The task, the database open
        // and the root, not modelled: nought.
        let info = self.chunk(64)?;
        self.write16(info, command)?;
        self.write32(info + 2, block)?;
        self.write16(info + 6, flags)?;
        if let Some(code) = self.resource(*b"code", 1).map(<[u8]>::to_vec) {
            let handle = self.resource_handle((*b"code", 1, 0), &code)?;
            self.write32(info + 12, handle)?;
        }
        self.write32(info + 20, self.stack_top - self.stack_size)?;
        self.write16(info + 28, 2)?;
        self.write32(info + 24, globals)?;
        self.write32(info + 40, a5)?;
        // The stack's end and the globals', each its last byte.
        self.write32(info + 44, self.stack_top - 1)?;
        self.write32(info + 48, a5 + above - 1)?;

        let previous = self.cpu.registers.a[5];
        self.write32(info_out, info)?;
        self.write32(previous_out, previous)?;
        self.write32(globals_out, globals)?;
        self.make_start_chunks(globals)?;
        self.app_info = info;
        self.write32(a5, info)?;
        self.cpu.registers.a[5] = a5;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `data` 0: a long (where `code` 1's relocations begin), then three
    /// runs of packed bytes, each for an offset from A5; then its
    /// relocations, as `relocate` makes them.
    ///
    /// It costs the device 47 clocks and 30 a byte for each run of bytes
    /// copied, 100 for one of a byte repeated, 760 for a pattern of eight,
    /// and 114 a relocation; and 11,500 where the data goes on past its
    /// runs, `code` 1 locked for the relocations there may be [read out:
    /// Palm III ROM 3.0 +$7A5A, `SysAppStartup`]: the first calls of 77
    /// programs of the corpus, traced, half of them within 300 of it and
    /// the worst 3,100.
    fn unpack_data(&mut self, data: &[u8], a5: u32) -> Answer {
        let at = self.unpack_runs(data, a5)?;
        if at < data.len() {
            self.cpu.cycles += 11_500;
        }
        let at = self.relocate(data, at, a5, a5)?;
        self.relocate(data, at, a5, self.own_entry).map(|_| ())
    }

    /// A table of `data` 0's relocations, at an offset: a long, how many;
    /// then for each the long at an offset from A5 that has a base added,
    /// the offset as the previous one's and a difference of seven bits or
    /// fourteen, or a new one of thirty, each in units of two, as the
    /// prc-tools start-up code reads them. The first table's base is A5,
    /// the second's `code` 1's [documented: Solitaire's start-up code,
    /// which relocates only where the launch says the system has not; the
    /// system does, case:corpus/solitaire]. Where the next table is.
    fn relocate(&mut self, data: &[u8], mut at: usize, a5: u32, base: u32) -> Result<usize, Stop> {
        let mut next = || {
            let byte = data.get(at).copied();
            at += 1;
            byte.ok_or_else(|| Stop::Fault("data 0 ends inside its relocations".into()))
        };
        let Some(count) = (0..4).try_fold(0u32, |count, _| next().map(|byte| count << 8 | u32::from(byte))).ok() else {
            // None: data 0 ends after its runs, as some do.
            return Ok(data.len());
        };
        self.cpu.cycles += 114 * u64::from(count);
        let mut offset = 0i32;
        for _ in 0..count {
            let byte = next()?;
            if byte & 0x80 != 0 {
                offset += i32::from((byte << 1) as i8);
            } else if byte & 0x40 != 0 {
                let word = u16::from_be_bytes([byte, next()?]);
                offset += i32::from(((word << 2) as i16) >> 1);
            } else {
                let long = u32::from_be_bytes([byte, next()?, next()?, next()?]);
                offset = ((long << 2) as i32) >> 1;
            }
            let to = a5.wrapping_add_signed(offset);
            let value = self.read32(to)?;
            self.write32(to, value.wrapping_add(base))?;
        }
        Ok(at)
    }

    /// `data` 0's three runs of packed bytes, each for an offset from A5,
    /// unpacked: where they end.
    fn unpack_runs(&mut self, data: &[u8], a5: u32) -> Result<usize, Stop> {
        let mut at = 4;
        let next = |at: &mut usize| {
            let byte = data.get(*at).copied();
            *at += 1;
            byte.ok_or_else(|| Stop::Fault("data 0 ends inside its packed bytes".into()))
        };
        for _ in 0..3 {
            let mut offset = [0; 4];
            for byte in &mut offset {
                *byte = next(&mut at)?;
            }
            let mut to = a5.wrapping_add(u32::from_be_bytes(offset));
            loop {
                let op = next(&mut at)?;
                let (count, value) = match op {
                    0 => break,
                    0x80..=0xFF => {
                        self.cpu.cycles += 47 + 30 * (u64::from(op & 0x7F) + 1);
                        for _ in 0..=(op & 0x7F) {
                            let byte = next(&mut at)?;
                            self.write(to, &[byte])?;
                            to += 1;
                        }
                        continue;
                    }
                    0x40..=0x7F => (u32::from(op & 0x3F) + 1, 0),
                    0x20..=0x3F => (u32::from(op & 0x1F) + 2, next(&mut at)?),
                    0x10..=0x1F => (u32::from(op & 0x0F) + 1, 0xFF),
                    // Four patterns of eight bytes, some taken from the
                    // data [documented: the format as prc-tools' obj-res
                    // describes it]. Not measured: prc-tools never packs
                    // so, so a probe cannot; Galax's globals are packed
                    // so, and it starts.
                    1..=4 => {
                        self.cpu.cycles += 760;
                        let (pattern, taken): (&[u8], &[usize]) = match op {
                            1 => (&[0, 0, 0, 0, 0xFF, 0xFF, 0, 0], &[6, 7]),
                            2 => (&[0, 0, 0, 0, 0xFF, 0, 0, 0], &[5, 6, 7]),
                            3 => (&[0xA9, 0xF0, 0, 0, 0, 0, 0, 0], &[4, 5, 7]),
                            _ => (&[0xA9, 0xF0, 0, 0, 0, 0, 0, 0], &[3, 4, 5, 7]),
                        };
                        let mut bytes = [0; 8];
                        bytes.copy_from_slice(pattern);
                        for &index in taken {
                            bytes[index] = next(&mut at)?;
                        }
                        self.write(to, &bytes)?;
                        to += 8;
                        continue;
                    }
                    _ => {
                        return fault(format!("data 0 is packed with {op:#04x}, which is no op"));
                    }
                };
                self.cpu.cycles += 100;
                for _ in 0..count {
                    self.write(to, &[value])?;
                    to += 1;
                }
            }
        }
        Ok(at)
    }

    /// `Err SysAppExit(SysAppInfoPtr appInfoP, MemPtr prevGlobalsP, MemPtr
    /// globalsP)`.
    fn sys_app_exit(&mut self) -> Answer {
        self.cpu.registers.a[5] = self.arg32(4)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `void *SysGetTrapAddress(UInt16 trapNum)`: the table's long for the
    /// trap. A trap past the table's end is refused nothing: what follows
    /// the table is answered [measured: case:trapsurv#end/table].
    /// `Err SysSetTrapAddress(UInt16 trapNum, void *procP)`: the table's
    /// entry the routine given, `SysGetTrapAddress` answering it, nought
    /// answered [measured: case:trappatch]. The system's own calls go to
    /// it as the program's do: `WinAddWindow`'s as each window is made
    /// (`patched_window`); its switching programs by `SysUIAppSwitch`
    /// patched, not measured (`system_switch`); its fatal errors' by
    /// `ErrDisplayFileLineMsg` (`patched_error`). Of other traps, not
    /// measured.
    fn sys_set_trap_address(&mut self) -> Answer {
        let (selector, routine) = (self.arg16(0)?, self.arg32(2)?);
        if !matches!(selector, WIN_ADD_WINDOW | SYS_UI_APP_SWITCH | SYS_APP_LAUNCHER_DIALOG | SYS_RESET | ERR_DISPLAY) {
            return fault(format!("SysSetTrapAddress of {selector:04X}: not measured"));
        }
        let index = selector.wrapping_sub(traps::SYSTEM_BASE);
        self.write32(TRAP_TABLE + u32::from(index) * 4, routine)?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// The routine the trap table has for a trap a program has patched,
    /// none where it is the system's own.
    pub(super) fn patched(&self, selector: u16) -> Result<Option<u32>, Stop> {
        let index = selector.wrapping_sub(traps::SYSTEM_BASE);
        let address = self.read32(TRAP_TABLE + u32::from(index) * 4)?;
        Ok((address != routine(selector)).then_some(address))
    }

    /// A window made: a patch of `WinAddWindow` called with it, as the
    /// system adds every window it makes, the form's, one made or one
    /// off the screen, and the bits a form saves [measured:
    /// case:trappatch, once each].
    pub(super) fn patched_window(&mut self, window: u32) -> Answer {
        if let Some(patch) = self.patched(WIN_ADD_WINDOW)? {
            self.call_now(patch, &window.to_be_bytes())?;
        }
        Ok(())
    }

    fn sys_get_trap_address(&mut self) -> Answer {
        let index = self.arg16(0)?.wrapping_sub(traps::SYSTEM_BASE);
        self.cpu.registers.a[0] = self.read32(TRAP_TABLE + u32::from(index) * 4)?;
        Ok(())
    }

    // --- rectangles: a corner and an extent, four words ------------------

    fn rectangle(&self, at: u32) -> Result<[i16; 4], Stop> {
        let mut rectangle = [0; 4];
        for (index, word) in rectangle.iter_mut().enumerate() {
            *word = self.read16(at + index as u32 * 2)? as i16;
        }
        Ok(rectangle)
    }

    fn set_rectangle(&mut self, at: u32, rectangle: [i16; 4]) -> Answer {
        for (index, word) in rectangle.iter().enumerate() {
            self.write16(at + index as u32 * 2, *word as u16)?;
        }
        Ok(())
    }

    /// `void RctSetRectangle(RectangleType *rP, Coord left, Coord top,
    /// Coord width, Coord height)`.
    fn rct_set_rectangle(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let rectangle = [
            self.arg16(4)?,
            self.arg16(6)?,
            self.arg16(8)?,
            self.arg16(10)?,
        ];
        self.set_rectangle(at, rectangle.map(|word| word as i16))
    }

    /// `void RctCopyRectangle(const RectangleType *srcRectP, RectangleType
    /// *dstRectP)`.
    fn rct_copy_rectangle(&mut self) -> Answer {
        let rectangle = self.rectangle(self.arg32(0)?)?;
        self.set_rectangle(self.arg32(4)?, rectangle)
    }

    /// `void RctInsetRectangle(RectangleType *rP, Coord insetAmt)`. An
    /// inset past nothing leaves an extent below nought
    /// [measured: case:rectops#inset/past nothing].
    fn rct_inset_rectangle(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let by = self.arg16(4)? as i16;
        let [x, y, width, height] = self.rectangle(at)?;
        let twice = by.wrapping_mul(2);
        let inset = [
            x.wrapping_add(by),
            y.wrapping_add(by),
            width.wrapping_sub(twice),
            height.wrapping_sub(twice),
        ];
        self.set_rectangle(at, inset)
    }

    /// `void RctOffsetRectangle(RectangleType *rP, Coord deltaX, Coord
    /// deltaY)`. It wraps [measured: case:rectops#offset/past 32767].
    fn rct_offset_rectangle(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let (dx, dy) = (self.arg16(4)? as i16, self.arg16(6)? as i16);
        let [x, y, width, height] = self.rectangle(at)?;
        self.set_rectangle(at, [x.wrapping_add(dx), y.wrapping_add(dy), width, height])
    }

    /// `Boolean RctPtInRectangle(Coord x, Coord y, const RectangleType
    /// *rP)`: the right and bottom edges are outside
    /// [measured: case:rectops#ptin/right edge].
    fn rct_pt_in_rectangle(&mut self) -> Answer {
        let (x, y) = (
            i32::from(self.arg16(0)? as i16),
            i32::from(self.arg16(2)? as i16),
        );
        let [left, top, width, height] = self.rectangle(self.arg32(4)?)?.map(i32::from);
        let inside = x >= left && x < left + width && y >= top && y < top + height;
        self.cpu.registers.d[0] = u32::from(inside);
        Ok(())
    }

    /// `void RctGetIntersection(const RectangleType *r1P, const
    /// RectangleType *r2P, RectangleType *r3P)`. Rectangles that do not
    /// overlap, or only touch, give all noughts
    /// [measured: case:rectops#sect/touching].
    fn rct_get_intersection(&mut self) -> Answer {
        let a = self.rectangle(self.arg32(0)?)?.map(i32::from);
        let b = self.rectangle(self.arg32(4)?)?.map(i32::from);
        let (left, top) = (a[0].max(b[0]), a[1].max(b[1]));
        let right = (a[0] + a[2]).min(b[0] + b[2]);
        let bottom = (a[1] + a[3]).min(b[1] + b[3]);
        let meet = if right > left && bottom > top {
            [left, top, right - left, bottom - top].map(|word| word as i16)
        } else {
            [0; 4]
        };
        self.set_rectangle(self.arg32(8)?, meet)
    }
}

/// A program's header and its resources.
pub(super) type OwnProgram = (palmloom_pdb::Header, Vec<(FourCc, u16, Vec<u8>)>);

/// A program's own: what `SysAppLaunch` puts aside for the one it runs.
#[derive(Debug, Clone, PartialEq, Eq)]
pub(super) struct Program {
    resources: Vec<(FourCc, u16, Vec<u8>)>,
    header: palmloom_pdb::Header,
    got: std::collections::BTreeMap<u32, ([u8; 4], u16, u32)>,
    launch: (u16, u32, u16),
    running: Option<u32>,
    /// D3 to D7 and A2 to A6, which `SysAppLaunch` keeps for its caller,
    /// whatever the program leaves in them [read out: Palm III ROM 3.0
    /// +$73B4, +$78D6; measured: case:twiceplay].
    kept: ([u32; 5], [u32; 5]),
    /// The databases it has open.
    open: Vec<u32>,
    /// Where its code begins.
    entry: u32,
    /// What its start made in the dynamic heap.
    start_chunks: Vec<u32>,
}

/// `sysAppLaunchFlagNewGlobals`, and the flag the system adds that the
/// program's data is where it is to be.
const NEW_GLOBALS: u16 = 0x0004;

/// `sysLibTrapBase`; `exgLibTrapControl`; the reference number of the
/// library `"IrDA Library"` (case:syslib); `irGetScanningMode`.
const LIBRARY_BASE: u16 = 0xA800;
const EXG_LIB_CONTROL: u16 = 0xA80D;
const IRDA_LIBRARY: u16 = 2;
/// The reference number of the library `"Net.lib"` [measured: case:netopen].
const NET_LIBRARY: u16 = 3;
const IR_GET_SCANNING_MODE: u16 = 0x8001;
const IR_SET_SCANNING_MODE: u16 = 0x8002;
const DATA_RELOCATED: u16 = 0x0080;

impl Engine {
    /// `Err SysAppLaunch(UInt16 cardNo, LocalID dbID, UInt16 launchFlags,
    /// UInt16 cmd, MemPtr cmdPBP, UInt32 *resultP)`: a program of the ROM
    /// run to its end, with globals of its own, on the caller's stack,
    /// what it answers written [measured: case:memopad#launch]. Its
    /// resources are its own while it runs.
    fn sys_app_launch(&mut self) -> Answer {
        let (card, id, flags) = (self.arg16(0)?, self.arg32(2)?, self.arg16(6)?);
        let (command, block, result) = (self.arg16(8)?, self.arg32(10)?, self.arg32(14)?);
        if card != 0 || (flags != NEW_GLOBALS && flags != 0) {
            return fault(format!(
                "SysAppLaunch on card {card}, flags {flags:04x}: not measured"
            ));
        }
        // Without globals, as a panel launches Preferences with its own
        // command to make itself the one shown: none made, as for a lookup
        // [measured: case:prefgeneral#launch, the General panel].
        if flags == 0 {
            return self.launch_program(id, (command, block, 0), result, None);
        }
        // What the launch costs before the program's own first call: 178,000
        // to 251,000 clocks for eight of the ROM's, traced, by its code and
        // its place among them, the mean taken; of a program installed
        // beside the case's own, what its resources say (`launch_cost`).
        let beside = self.rom_database(id).is_none();
        if !beside {
            self.cpu.cycles += 208_000;
        }
        self.launch_program(id, (command, block, flags | DATA_RELOCATED), result, None)?;
        if beside {
            self.cpu.cycles += self.launch_cost() as u64;
        }
        Ok(())
    }

    /// `Err SysLibFind(const Char *nameP, UInt16 *refNumP)`: the IR
    /// library, `"IrDA Library"`, loaded, its reference 2; the Net
    /// library, `"Net.lib"`, its reference 3 [measured: case:netopen]; of any
    /// other name, the error `sysErrLibNotFound` and the reference -1, as
    /// Sony's two and a game pad's driver, which Lode Runner asks for
    /// [measured: case:syslib, case:pastcalls]. A name while a library is
    /// loaded is not measured.
    fn sys_lib_find(&mut self) -> Answer {
        let (name, reference) = (self.string(self.arg32(0)?)?, self.arg32(4)?);
        let (error, number) = match name.as_slice() {
            // [measured: case:seriallib]
            b"Serial Library" => (0, serial::SERIAL_LIBRARY),
            b"IrDA Library" => (0, 2),
            b"Net.lib" => (0, NET_LIBRARY),
            // Not its database's name, loaded or not [measured: case:htal].
            b"PADHTAL Library" => (0x050A, 0xFFFF),
            // One loaded may be called so by its own code.
            _ if self.libraries.is_empty() => (0x050A, 0xFFFF),
            _ => {
                return fault(format!(
                    "SysLibFind({:?}): not measured",
                    String::from_utf8_lossy(&name)
                ));
            }
        };
        self.write16(reference, number)?;
        self.cpu.registers.d[0] = error;
        Ok(())
    }

    /// The Net library's sockets and hosts, no interface up: a socket
    /// opens, sends nothing and connects to nothing, each its error, reads
    /// nothing, no error, and closes; a host is not found by name, but is
    /// by its four numbers, no fewer and nothing about them. None of it
    /// waits [measured: case:netlibopen; case:corpus/tgtelnetstop].
    fn net_socket_trap(&mut self, selector: u16) -> Answer {
        const SOCKET_OPEN: u16 = 0xA807;
        const SOCKET_CLOSE: u16 = 0xA808;
        const CONNECT: u16 = 0xA80C;
        const SEND: u16 = 0xA811;
        const RECEIVE: u16 = 0xA813;
        const HOST_BY_NAME: u16 = 0xA81B;
        const NOT_CONNECTED: u16 = 0x120B;
        const NO_HOST: u16 = 0x1250;
        const FAILED: u32 = 0xFFFF;
        let (count, socket) = self.net_open;
        let refused = || fault(format!("the Net library's trap {selector:04X}: not measured"));
        let ours = !matches!(selector, SOCKET_OPEN | HOST_BY_NAME);
        if ours && !(socket && self.arg16(2)? == 1) {
            return refused();
        }
        let (error, at, answer) = match selector {
            SOCKET_OPEN if count == 0 => (NET_NOT_OPEN, 12, FAILED),
            SOCKET_OPEN if !socket => {
                self.net_open.1 = true;
                (0, 12, 1)
            }
            SOCKET_CLOSE => {
                self.net_open.1 = false;
                (0, 8, 0)
            }
            CONNECT => (NET_NOT_UP, 14, FAILED),
            SEND => (NOT_CONNECTED, 22, FAILED),
            RECEIVE => (0, 24, 0),
            HOST_BY_NAME => {
                let name = self.string(self.arg32(2)?)?;
                let address = std::str::from_utf8(&name).ok().and_then(|text| text.parse::<std::net::Ipv4Addr>().ok());
                let (error, host) = match address {
                    _ if count == 0 => (NET_NOT_OPEN, 0),
                    Some(address) => (0, self.net_host_told(&name, address.octets())?),
                    None => (NO_HOST, 0),
                };
                self.cpu.registers.a[0] = host;
                (error, 14, host)
            }
            _ => return refused(),
        };
        self.write16(self.arg32(at)?, error)?;
        self.cpu.registers.d[0] = answer;
        Ok(())
    }

    /// A host's `NetHostInfoBufType` filled, of an address by its numbers:
    /// the `NetHostInfoType`, its name, the list of its aliases, the name
    /// again the only one, and the list of its addresses, that one; the
    /// rest left as it was [measured: case:netlibopen#first].
    fn net_host_told(&mut self, name: &[u8], address: [u8; 4]) -> Result<u32, Stop> {
        const INTERNET: u16 = 2;
        let host = self.arg32(6)?;
        let [named, aliases, alias, addresses, at] = [16, 272, 280, 536, 552].map(|offset| host + offset);
        let text = [name, &[0]].concat();
        for (to, value) in [(0, named), (4, aliases), (12, addresses), (272, alias), (276, 0), (536, at), (540, 0)] {
            self.write32(host + to, value)?;
        }
        self.write16(host + 8, INTERNET)?;
        self.write16(host + 10, address.len() as u16)?;
        self.write(named, &text)?;
        self.write(alias, &text)?;
        self.write(at, &address)?;
        Ok(host)
    }

    /// `NetLibIFSettingSet`, as told of `net_library_trap`.
    fn net_interface_setting(&mut self) -> Answer {
        const NO_INTERFACE: u32 = 0x121C;
        /// The loopback's, of the PPP interface's baud.
        const NO_SETTING: u32 = 0x1218;
        const WRONG_LENGTH: u32 = 0x121E;
        let (interface, instance, setting) = (self.arg32(2)?, self.arg16(6)?, self.arg16(8)?);
        if !matches!(interface, 0 | PPP | LOOPBACK) && instance == 0 {
            self.cpu.registers.d[0] = NO_INTERFACE;
            return Ok(());
        }
        let length = self.arg16(14)?;
        let wrong = match setting {
            0x11 | 0x12 | 0x1C => length != 1,
            0x17 => length != 4,
            0x1D => length == 4,
            _ => false,
        };
        if interface == LOOPBACK && setting == 0x1C {
            self.cpu.registers.d[0] = NO_SETTING;
            return Ok(());
        }
        if interface != LOOPBACK && wrong {
            self.cpu.registers.d[0] = WRONG_LENGTH;
            return Ok(());
        }
        if !matches!(interface, 0 | PPP) || instance != 0 || !matches!(setting, 0 | 0x0C | 0x0D | 0x10 | 0x11 | 0x12 | 0x17 | 0x1C | 0x23 | 0x1004) {
            return fault(format!("NetLibIFSettingSet of {interface:08x} {instance} {setting:04x}: not measured"));
        }
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// The Net library's trap. `NetLibOpenCount`, no error and how many
    /// times it is open; `NetLibOpenIfCloseWait`, `netErrNotOpen` where it
    /// is not, for closed it is closed, no wait kept [measured:
    /// case:netopen, as the Network panel asks on launch;
    /// case:netlibopen#opened again].
    ///
    /// `NetLibOpen` opens it, no error, though the PPP interface, nothing
    /// being set up, answers 0x120C; again, one more, and
    /// `netErrAlreadyOpen`, no interface's error. `NetLibClose`, at once
    /// or not, one less: `netErrStillOpen` till the last [measured:
    /// case:netlibopen; case:corpus/directlistop, its error told].
    ///
    /// What the panel sets on leaving, `NetLibSettingSet` of 0, 1, 2 and
    /// 9, `NetLibIFSettingSet` of its settings of the PPP interface and
    /// `NetLibIFAttach` of it and the loopback, each no error [measured:
    /// case:netsettings]; an interface of no creator is the first, the PPP
    /// one, one not attached refused, and a setting of a wrong length too
    /// [measured: case:netlibopen#none 1C]. The reference keeps them in
    /// Net Prefs, five records; PalmLoom keeps nothing of them
    /// (`oracle/gaps.toml`). The rest are not measured.
    fn net_library_trap(&mut self, selector: u16) -> Answer {
        const OPEN: u16 = 0xA801;
        const CLOSE: u16 = 0xA802;
        const OPEN_COUNT: u16 = 0xA82E;
        const OPEN_IF_CLOSE_WAIT: u16 = 0xA831;
        const ALREADY_OPEN: u32 = 0x1201;
        const NOT_OPEN: u32 = NET_NOT_OPEN as u32;
        const STILL_OPEN: u32 = 0x1203;
        const SETTING_SET: u16 = 0xA81D;
        const IF_ATTACH: u16 = 0xA81E;
        const IF_SETTING_SET: u16 = 0xA822;
        let (count, socket) = self.net_open;
        match selector {
            OPEN_COUNT => {
                self.write16(self.arg32(2)?, count)?;
                self.cpu.registers.d[0] = 0;
            }
            OPEN_IF_CLOSE_WAIT if count == 0 => self.cpu.registers.d[0] = NOT_OPEN,
            OPEN => {
                let first = count == 0;
                self.write16(self.arg32(2)?, if first { NET_NOT_UP } else { 0 })?;
                self.net_open.0 = count + 1;
                // Its task made, and the interface tried (DirectLink's two
                // and tgtelnet's, traced: 2,265,000 to 2,345,000 clocks).
                self.cpu.cycles += if first { 2_330_000 } else { 0 };
                self.cpu.registers.d[0] = if first { 0 } else { ALREADY_OPEN };
            }
            CLOSE => {
                // (DirectLink's two, traced.)
                self.cpu.cycles += if count == 1 { 830_000 } else { 0 };
                self.net_open = (count.saturating_sub(1), socket && count > 1);
                self.cpu.registers.d[0] = match count {
                    0 => NOT_OPEN,
                    1 => 0,
                    _ => STILL_OPEN,
                };
            }
            SETTING_SET => {
                let setting = self.arg16(2)?;
                if !matches!(setting, 0 | 1 | 2 | 9) {
                    return fault(format!("NetLibSettingSet of {setting}: not measured"));
                }
                self.cpu.registers.d[0] = 0;
            }
            IF_SETTING_SET => return self.net_interface_setting(),
            IF_ATTACH => {
                let (interface, instance) = (self.arg32(2)?, self.arg16(6)?);
                if !matches!(interface, PPP | LOOPBACK) || instance != 0 {
                    return fault(format!("NetLibIFAttach of {interface:08x} {instance}: not measured"));
                }
                self.cpu.registers.d[0] = 0;
            }
            _ => return self.net_socket_trap(selector),
        }
        Ok(())
    }

    /// A library's trap, `sysLibTrapBase` and after, its reference number
    /// the first argument. Of the IR library, `ExgLibControl(UInt16
    /// libRefNum, UInt16 op, void *valueP, UInt16 *valueLenP)` of
    /// `irGetScanningMode`: no error, Beam Receive off, its byte nought and
    /// the length left [measured: case:syslib]. Nothing else is measured.
    fn library_trap(&mut self, selector: u16, from: u32) -> Answer {
        if self.trace {
            eprintln!("trap {selector:04X} library from {from:08x}");
        }
        if self.loaded_library_trap(selector, from + 4)? {
            return Ok(());
        }
        let (reference, op) = (self.arg16(0)?, self.arg16(2)?);
        if reference == serial::SERIAL_LIBRARY {
            return self.serial_trap(selector);
        }
        if reference == NET_LIBRARY {
            return self.net_library_trap(selector);
        }
        if (selector, reference, op) == (EXG_LIB_CONTROL, IRDA_LIBRARY, IR_GET_SCANNING_MODE) {
            self.write(self.arg32(4)?, &[0])?;
            self.cpu.registers.d[0] = 0;
            return Ok(());
        }
        // The reference has no infrared: its alert says so, and nothing is
        // changed [read out: Palm III ROM 3.0 +$67FAC to +$67FDA;
        // measured: case:corpus/beamreceive].
        if (selector, reference, op) == (EXG_LIB_CONTROL, IRDA_LIBRARY, IR_SET_SCANNING_MODE) && self.arg32(4)? != 0 {
            self.ask(0xA192, &streams::pushed().word(prefs::NO_INFRARED))?;
            self.cpu.registers.d[0] = 5383;
            return Ok(());
        }
        fault(format!(
            "library trap {selector:04X} of library {reference}, called from {from:08x}: not measured"
        ))
    }

    /// A program of the ROM run to its end on the caller's stack, its
    /// launch the command, block and flags given; where it returns, its
    /// answer written to `result`, then what waits on it done.
    fn launch_program(
        &mut self,
        id: u32,
        launch: (u16, u32, u16),
        result: u32,
        lookup: Option<lookup::Lookup>,
    ) -> Answer {
        let (program, entry) = self.enter_program(id, launch)?;
        let (resume, sp) = (self.cpu.registers.pc, self.cpu.registers.sp());
        self.forms.waiting.push(forms::Waiting::Launched {
            resume,
            sp,
            result,
            program: Box::new(program),
            lookup: lookup.map(Box::new),
        });
        self.call(entry, &[])
    }

    /// The header and the resources of a program of the ROM's, or of
    /// another installed beside the one a case is of [measured:
    /// case:offplay].
    fn program_of(&self, id: u32) -> Result<OwnProgram, Stop> {
        let Some(file) = self.rom_database(id).map(|database| &database.file) else {
            return match self.ram_program(id)? {
                Some(program) => Ok(program),
                None => fault(format!("SysAppLaunch of {id:08x}: no program")),
            };
        };
        let Ok(parsed) = Database::parse(file) else {
            return fault("a ROM's program that does not read");
        };
        let Entries::Resources(found) = &parsed.entries else {
            return fault("SysAppLaunch of a database of records");
        };
        let resources = found.iter().map(|resource| (resource.kind, resource.id, resource.data.to_vec()));
        Ok((parsed.header.clone(), resources.collect()))
    }

    /// The registers `SysAppLaunch` keeps for its caller.
    fn registers_kept(&self) -> ([u32; 5], [u32; 5]) {
        let registers = &self.cpu.registers;
        let mut kept = ([0; 5], [0; 5]);
        kept.0.copy_from_slice(&registers.d[3..8]);
        kept.1.copy_from_slice(&registers.a[2..7]);
        kept
    }

    /// A program made the one running, its launch the one
    /// given, its code put in a chunk: what it puts aside, and where its
    /// code begins.
    fn enter_program(&mut self, id: u32, launch: (u16, u32, u16)) -> Result<(Program, u32), Stop> {
        let (header, resources) = self.program_of(id)?;
        let program = Program {
            resources: std::mem::replace(&mut self.resources, resources),
            header: std::mem::replace(&mut self.header, header),
            got: std::mem::take(&mut self.got),
            launch: std::mem::replace(&mut self.launch, launch),
            running: self.running.replace(id),
            kept: self.registers_kept(),
            open: self.databases_open(),
            entry: self.own_entry,
            start_chunks: std::mem::take(&mut self.start_chunks),
        };
        if launch.2 & NEW_GLOBALS != 0 {
            let table = self.rom_database(id).map(|_| self.resources.len());
            self.make_launch_chunks(table)?;
        }
        let Some(code) = self.resource(*b"code", 1).map(<[u8]>::to_vec) else {
            return fault("a program with no code 1");
        };
        let entry = self.chunk(code.len() as u32)?;
        self.write(entry, &code)?;
        self.own_entry = entry;
        Ok((program, entry))
    }

    /// The program run when one returns with none named after it: the one
    /// the last switch left, launched normally, or by command 14 where it
    /// is a panel [read out: Palm III ROM 3.0 +$64D32 to +$64DA6]. Before a
    /// program installed that is the General panel, which the device starts
    /// with [measured: case:corpus/notabenequits]. A probe's end is its
    /// recording's.
    fn before(&self) -> Option<Switch> {
        const PANEL_CALLED: u16 = 14;
        if !self.installed {
            return None;
        }
        let kind = |database: &rom::RomDatabase| database.file.get(60..64).map(<[u8]>::to_vec);
        let general = (self.rom_databases.iter())
            .find(|database| database.file.get(60..68) == Some(b"panlgnrl".as_slice()));
        let id = self.left.or(general.map(|database| database.id))?;
        let panel = self.rom_database(id).and_then(kind).as_deref() == Some(b"panl".as_slice());
        Some((id, if panel { PANEL_CALLED } else { 0 }, 0))
    }

    /// `UIReset`, which `SysAppStartup` calls for a program launched for
    /// its screen: the last one's windows, forms, menu, insertion point,
    /// events and keys forgotten, and the display drawn in and erased
    /// [read out: Palm III ROM 3.0 +$46470 to +$464DE]. The clipboard
    /// stays [measured: case:corpus/clipround].
    fn ui_reset(&mut self) -> Answer {
        self.events.reset();
        self.forms = forms::Forms::default();
        self.fields.reset();
        self.inspt = inspt::InsPt::default();
        self.menus = menus::Menus::default();
        self.key_mask = u8::MAX;
        // What is drawn with, too: a font the last one left set is not the
        // next one's [read out: +$4A302 to +$4A3AA; measured:
        // case:corpus/tialarm, an alert as high as the standard font has it].
        self.font = 0;
        self.underline = 0;
        // The display is the first of them.
        self.windows.truncate(1);
        self.draw = self.display;
        self.win_reset_clip()?;
        self.win_erase_window()
    }

    /// The program `SysUIAppSwitch` named, run as the one before it has
    /// returned: launched normally, as the system launches a program,
    /// on a stack of its own, returning where the one before did.
    /// The events the one before left are not the new one's: its
    /// `appStopEvent`, never read, does not stop it.
    /// The one installed is run again as at first, its globals new.
    /// The block of the one before is freed once it is done with, and this
    /// one's kept till it is.
    fn switch_program(&mut self, (id, command, block): Switch) -> Answer {
        const REPLACED_CLOCKS: f64 = 593_000.0;
        let done = self.launch.1;
        let globals = if self.app_info == 0 { 0 } else { self.read32(self.app_info + 24)? };
        let table = std::mem::take(&mut self.resource_table);
        self.start_chunks.clear();
        self.free_program(table, globals, self.stack_top - self.stack_size)?;
        if done != 0 && self.is_chunk(done) {
            self.free(done, "a launch's block")?;
        }
        // From `SysAppExit` to the program's own first call, but for what
        // `SysAppStartup` is charged: the last one's database closed, this
        // one's opened, `UIReset`; and its resources looked through (43
        // launches of 8 programs, traced, within a tenth of a tick).
        let looked = if id == launched::SELF { 785.0 * f64::from(u32::try_from(self.own.1.len()).unwrap_or(0)) } else { self.opened_cost(id) - 11_300.0 };
        self.cpu.cycles += (REPLACED_CLOCKS + looked) as u64;
        self.ui_reset()?;
        let launch = (command, block, LAUNCH_FLAGS);
        let entry = if id == launched::SELF {
            self.enter_own(launch);
            if self.installed {
                self.launch_registers(0x00D1_FA98);
            }
            self.probe_entry
        } else {
            let entry = self.enter_program(id, launch)?.1;
            self.resource_table = self.new_resource_table(self.resources.len())?;
            if self.installed && self.rom_database(id).is_none() {
                self.launch_registers(0x00D1_FA98);
            }
            entry
        };
        self.make_stack()?;
        let top = self.stack_top;
        self.cpu.registers.set_sp(top - 8);
        self.write32(top - 8, RETURNED)?;
        self.cpu.registers.pc = entry;
        Ok(())
    }

    /// The probe's own program made the one running, as another runs, its
    /// launch the one given and no globals of its own.
    fn enter_own(&mut self, launch: (u16, u32, u16)) -> Program {
        let (header, resources) = (*self.own).clone();
        Program {
            resources: std::mem::replace(&mut self.resources, resources),
            header: std::mem::replace(&mut self.header, header),
            got: std::mem::take(&mut self.got),
            launch: std::mem::replace(&mut self.launch, launch),
            running: self.running.take(),
            kept: self.registers_kept(),
            open: self.databases_open(),
            entry: std::mem::replace(&mut self.own_entry, self.probe_entry),
            start_chunks: std::mem::take(&mut self.start_chunks),
        }
    }

    /// A program launched on the spot and run to its end, its command and
    /// block those given: the one running as a subcall, with its globals;
    /// another, the ROM's or the probe's own, without globals of its own,
    /// its flags nought. What it answers.
    pub(super) fn launch_now(&mut self, db: u32, command: u16, block: u32) -> Result<u32, Stop> {
        let running = match self.running {
            Some(id) => id == db,
            None => db == launched::SELF,
        };
        let flags = if running { alarms::SUB_CALL } else { 0 };
        let mut arguments = command.to_be_bytes().to_vec();
        arguments.extend_from_slice(&block.to_be_bytes());
        arguments.extend_from_slice(&flags.to_be_bytes());
        if running {
            // The start-up code reads its launch from `SysAppStartup`.
            let was = std::mem::replace(&mut self.launch, (command, block, flags));
            let called = self.call_now(self.own_entry, &arguments);
            self.launch = was;
            return called;
        }
        let program = if db == launched::SELF {
            self.enter_own((command, block, flags))
        } else {
            self.enter_program(db, (command, block, flags))?.0
        };
        let entry = self.own_entry;
        let called = self.call_now(entry, &arguments);
        self.leave_program(program);
        called
    }

    /// The program put aside the one running again.
    fn leave_program(&mut self, program: Program) {
        self.resources = program.resources;
        self.header = program.header;
        self.got = program.got;
        self.launch = program.launch;
        self.running = program.running;
        self.own_entry = program.entry;
        self.start_chunks = program.start_chunks;
        self.cpu.registers.d[3..8].copy_from_slice(&program.kept.0);
        self.cpu.registers.a[2..7].copy_from_slice(&program.kept.1);
    }

    /// A program `SysAppLaunch` ran has returned: the caller's own again,
    /// and its answer written.
    fn launched_returned(
        &mut self,
        resume: u32,
        sp: u32,
        result: u32,
        program: Program,
        lookup: Option<lookup::Lookup>,
    ) -> Answer {
        let answer = self.cpu.registers.d[0];
        // With globals of its own, by `SysAppExit`.
        if self.launch.2 & NEW_GLOBALS != 0 {
            // 35,700 to 38,200 clocks from that to what the launcher of it
            // calls next (12 of 16 programs, traced; 55,000 and 96,000 of two
            // that leave chunks behind).
            self.cpu.cycles += 36_300;
            self.close_left_open(&program.open)?;
            self.free_launched()?;
        }
        self.leave_program(program);
        self.cpu.registers.pc = resume;
        self.cpu.registers.set_sp(sp);
        self.out32(result, answer)?;
        self.cpu.registers.d[0] = 0;
        match lookup {
            Some(lookup) => self.lookup_returned(lookup),
            None => Ok(()),
        }
    }
}
