//! The databases the reset makes in RAM, there before anything runs, in
//! the order the reference's directory lists them [measured:
//! case:ramsystem, case:ramcontents]: the preferences', unsaved then
//! saved; Graffiti's shortcuts; the Net library's preferences; the
//! programs' made from their default images; then the MIDI sounds.
//!
//! The preferences' bytes are the reset's, measured on the retail ROM,
//! where the debug ROM fills the modem's unused bytes with its 0xFE
//! instead of nought. PalmLoom keeps the preferences programs set
//! elsewhere (`prefs.rs`): these databases are as the reset leaves them,
//! and one opened after a program has set a preference stops.

use super::Engine;
use super::datamgr::{Made, SAVED_PREFERENCES, UNSAVED_PREFERENCES};
use super::graffiti::reset_shortcuts;

/// A four-character code's number.
const fn code(text: [u8; 4]) -> u32 {
    u32::from_be_bytes(text)
}

/// The system's creator, of the preferences' databases.
const SYSTEM: u32 = code(*b"psys");

/// The unsaved preferences: the exchange registrations of the Address
/// Book, the Date Book, the Launcher and Memo Pad, the modem's and the
/// serial port's, and the Preferences program's [measured:
/// case:ramsystem].
const UNSAVED: [(&[u8; 4], u16, &str); 7] = [
    (b"addr", 65533, "000076636600"),
    (b"date", 65533, "000076637300"),
    (b"lnch", 65533, "00007072630970646200"),
    (b"memo", 65533, "000074787400"),
    (
        b"psys",
        7,
        "00020000E10001000000000000000000000000000000000000000026465834003400\
         000000000000000000000000000000000000000000000000000000000000000000\
         000000000000000000000000000000000000000000000000000000000000000000\
         0000000000000000",
    ),
    (b"psys", 3, "0100015F00010001"),
    (b"pref", 1, "0001676E726C"),
];

/// The saved preferences: the system's and `IrDA`'s [measured:
/// case:ramsystem].
const SAVED: [(&[u8; 4], u16, &str); 2] = [
    (
        b"psys",
        0,
        "0004170007000100020000000000000000000000000004740100010F64617465\
         61646472746F646F6D656D6F63616C6373796E636C6E636873796E6301000040\
         004000400100271075333238",
    ),
    (b"irda", 0, "00008000"),
];

fn bytes(hex: &str) -> Vec<u8> {
    let digits: Vec<u8> = hex
        .bytes()
        .filter(u8::is_ascii_hexdigit)
        .map(|digit| char::from(digit).to_digit(16).expect("a hex digit") as u8)
        .collect();
    digits.chunks(2).map(|pair| pair[0] << 4 | pair[1]).collect()
}

/// The system's saved preferences as the reset leaves them.
pub(super) fn saved_system() -> Vec<u8> {
    bytes(SAVED[0].2)
}

fn resources(listed: &[(&[u8; 4], u16, &str)]) -> Vec<(u32, u16, Vec<u8>)> {
    listed
        .iter()
        .map(|&(kind, id, hex)| (code(*kind), id, bytes(hex)))
        .collect()
}

impl Engine {
    /// Make the reset's databases. Those made from the ROM need it to have
    /// them; any that does not answer is left to be made as before.
    pub(super) fn reset_databases(&mut self) {
        let now = self.seconds_now();
        let lately = [now, now, 0];
        // Each its modification number one for each resource written, the
        // system's after the reset's last [measured: case:ramsystem, 7 and
        // 3].
        let _ = self.made_resources(Made {
            name: UNSAVED_PREFERENCES,
            kinds: (code(*b"pref"), SYSTEM),
            attributes: 0x0001,
            version: 0,
            modification: 7,
            dates: lately,
            kept_open: false,
            resources: resources(&UNSAVED),
        });
        let _ = self.made_resources(Made {
            name: SAVED_PREFERENCES,
            kinds: (code(*b"sprf"), SYSTEM),
            attributes: 0x0009,
            version: 0,
            modification: 3,
            dates: lately,
            kept_open: false,
            resources: resources(&SAVED),
        });
        self.graffiti_shortcuts(now);
        let _ = self.made_resources(Made {
            name: b"Net Prefs",
            kinds: (code(*b"rsrc"), code(*b"netl")),
            attributes: 0x0001,
            version: 0,
            modification: 0,
            dates: lately,
            kept_open: false,
            resources: Vec::new(),
        });
        self.programs_databases();
        // The sounds' version one, and fifteen changes [measured:
        // case:ramsystem].
        if let Ok(Some(id)) = self.midi_sounds() {
            self.stamp(id, 1, 15, lately);
        }
        self.leave_storage_runs();
        if self.installed {
            self.start_ledger();
        }
        self.reset_baselines();
    }

    /// Graffiti's shortcuts, made from the System's default image 10000,
    /// a database of resources: its attributes, created date and
    /// resources, the table with the reset's three shortcuts added
    /// (`graffiti::reset_shortcuts`), kept open by the system, modified at
    /// the reset and a change more than the image's for each shortcut
    /// added [measured: case:ramsystem, 34 where the image has 31].
    fn graffiti_shortcuts(&mut self, now: u32) {
        let Some(image) = self.rom_databases.iter().find_map(|database| {
            let parsed = palmloom_pdb::Database::parse(&database.file).ok()?;
            if parsed.header.kind.0 != *b"rsrc" || parsed.header.creator.0 != *b"psys" {
                return None;
            }
            let palmloom_pdb::Entries::Resources(found) = &parsed.entries else {
                return None;
            };
            found
                .iter()
                .find(|resource| resource.kind.0 == *b"dflt" && resource.id == 10000)
                .map(|resource| resource.data.to_vec())
        }) else {
            return;
        };
        let Ok(parsed) = palmloom_pdb::Database::parse(&image) else {
            return;
        };
        let palmloom_pdb::Entries::Resources(found) = &parsed.entries else {
            return;
        };
        let header = &parsed.header;
        let _ = self.made_resources(Made {
            name: &header.name,
            kinds: (code(header.kind.0), code(header.creator.0)),
            attributes: header.attributes & !0x8000,
            version: header.version,
            modification: header.modification_number + 3,
            dates: [header.created, now, header.backed_up],
            kept_open: true,
            resources: found
                .iter()
                .map(|resource| {
                    let data = match (&resource.kind.0, resource.id) {
                        (b"macr", 10000) => reset_shortcuts(resource.data)
                            .unwrap_or_else(|| resource.data.to_vec()),
                        _ => resource.data.to_vec(),
                    };
                    (code(resource.kind.0), resource.id, data)
                })
                .collect(),
        });
    }

    /// The programs' databases, from the ROM's programs' default images,
    /// `dflt` 1: the programs' in the ROM's order, then the panels'
    /// [measured: case:ramcontents, `AddressDB`, `LauncherDB`, `MemoDB`,
    /// `ToDoDB`, `MailDB`, then `NetworkDB`].
    fn programs_databases(&mut self) {
        let mut images = Vec::new();
        for wanted in [*b"appl", *b"panl"] {
            for database in &self.rom_databases {
                let Ok(program) = palmloom_pdb::Database::parse(&database.file) else {
                    continue;
                };
                if program.header.kind.0 != wanted {
                    continue;
                }
                let palmloom_pdb::Entries::Resources(resources) = &program.entries else {
                    continue;
                };
                if let Some(found) =
                    resources.iter().find(|resource| resource.kind.0 == *b"dflt" && resource.id == 1)
                {
                    images.push(found.data.to_vec());
                }
            }
        }
        for image in images {
            let Ok(id) = self.database_from_image(&image) else {
                continue;
            };
            // The Network panel's reset changes NetworkDB once after it is
            // made: its modification number one more, its records the
            // image's [measured: case:ramcontents]. What it changes is not
            // known.
            if self.made_name(id) == Some(b"NetworkDB".as_slice()) {
                self.bump(id);
            }
        }
    }
}
