//! PalmLoom held to the recordings of real Palm OS (`oracle/recordings`).
//!
//! Every recording of the default configuration is a trial: the probe's own
//! binary, as the reference was given it, is launched on the engine, and
//! what it writes to the UART is compared with what the reference wrote,
//! record by record.
//!
//! Every case must run to its end, and every record agree or be a gap named
//! in `oracle/gaps.toml`; a gap that has come to agree fails too, so the
//! list only shrinks. A case a gap covers whole, a program not yet run to
//! its end, may stop short, its count held by the gap.
//!
//! The probes are built by `pnpm oracle:build`; where one is not built, or
//! is not the build that was recorded, the test says so and skips it.
//!
//!   cargo test -p palmloom-os --test conformance -- --nocapture

use std::collections::BTreeMap;
use std::fs;
use std::path::{Path, PathBuf};

use palmloom_os::engine::{Engine, Stop};
use palmloom_os::traps;
use retroracle::compare;
use retroracle::gaps::{Gaps, Where};
use retroracle::hash::CaseHash;
use retroracle::recording::{Observation, Recording};
use retroracle::wire::{self, Encoding};

const CONFIGURATION: &str = "iii-30";
const BUDGET: u64 = 500_000_000;

fn oracle() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("../../oracle")
}

fn recording(case: &str) -> Option<Recording> {
    let path = oracle().join(format!("recordings/{CONFIGURATION}/{case}.json"));
    let text = fs::read_to_string(path).ok()?;
    Some(Recording::from_json(&text).expect("a recording reads"))
}

#[test]
fn recordings_replay() {
    let directory = oracle().join(format!("recordings/{CONFIGURATION}"));
    let mut cases: Vec<String> = fs::read_dir(&directory)
        .expect("the recordings are there")
        .filter_map(|entry| Some(entry.ok()?.path().file_stem()?.to_str()?.to_string()))
        .collect();
    cases.sort();
    // PALMLOOM_CASE=<name> replays that case alone.
    if let Ok(only) = std::env::var("PALMLOOM_CASE") {
        cases.retain(|case| *case == only);
    }
    let gaps = fs::read_to_string(oracle().join("gaps.toml")).expect("gaps.toml is there");
    let gaps = Gaps::parse(&gaps).expect("gaps.toml reads");
    let mut failures = Vec::new();
    // Text is drawn with the ROM's own glyphs, where the ROM is here.
    let rom = fs::read(oracle().join(format!(".cache/media/rom-{CONFIGURATION}"))).ok();

    for case in &cases {
        let recording = recording(case).expect("a recording listed is there");
        let Ok(prc) = fs::read(oracle().join(format!("build/cases/{case}.prc"))) else {
            println!("{case}: not built (pnpm oracle:build); skipped");
            continue;
        };
        if CaseHash::new().part("stimulus", &prc).finish() != recording.case_hash {
            println!("{case}: built, and not the build that was recorded; skipped");
            continue;
        }

        let (stop, sent) = match Engine::launch(&prc) {
            Ok(mut engine) => {
                if let Some(rom) = &rom {
                    engine.read_fonts(rom);
                }
                (engine.run(BUDGET), engine.machine.sent)
            }
            Err(stop) => (stop, Vec::new()),
        };
        if rom.is_none() && matches!(&stop, Stop::Fault(what) if what.contains("no ROM's fonts")) {
            println!(
                "{case}: draws text, and the ROM is not here (pnpm retroracle media --fetch); skipped"
            );
            continue;
        }
        // What was written before a stop is still records, less the line
        // it stopped in.
        let whole = sent
            .iter()
            .rposition(|byte| *byte == b'\n')
            .map_or(0, |at| at + 1);
        let records = wire::parse(&sent[..whole], Encoding::Latin1)
            .or_else(|_| {
                wire::parse(
                    &[&sent[..whole], wire::end().as_bytes()].concat(),
                    Encoding::Latin1,
                )
            })
            .unwrap_or_default();
        let subject = BTreeMap::from([("records".to_string(), Observation::records(&records))]);
        let comparison = compare::compare(&recording, &subject);
        let agreed: usize = comparison
            .observations
            .iter()
            .map(compare::Observed::agreed)
            .sum();
        let differences: Vec<_> = comparison.differences().collect();
        let total = agreed + differences.len();

        let stopped = match &stop {
            Stop::Ended => "ended".to_string(),
            Stop::Unimplemented { selector, pc } => {
                format!("stopped at trap {selector:04X}, called from {pc:08x}")
            }
            other => format!("{other:?}"),
        };
        println!("{case}: {agreed} of {total} records agree; {stopped}");
        // A case a gap covers whole may stop short: its gap says why, and
        // its count of what agrees still holds it.
        let covered_whole = gaps
            .gaps
            .iter()
            .any(|gap| gap.case == *case && gap.covers == Where::default());
        if stop != Stop::Ended && !covered_whole {
            failures.push(format!("{case}: {stopped}"));
        }
        for problem in gaps.judge(&comparison) {
            failures.push(format!("{case}: {problem}"));
        }
        // PALMLOOM_SHOW=all shows every difference, not the first ten.
        let shown = if std::env::var("PALMLOOM_SHOW").is_ok_and(|show| show == "all") {
            usize::MAX
        } else {
            10
        };
        for (_, entry) in differences.iter().take(shown) {
            println!(
                "  {}({}): {:?}, the reference {:?}",
                entry.function.as_deref().unwrap_or(""),
                entry.args.as_deref().unwrap_or(""),
                entry.actual,
                entry.expected
            );
        }
    }
    assert!(failures.is_empty(), "{failures:#?}");
}

/// No trap is kept that the reference lacks: each is in the ROM's table, by
/// the survey.
#[test]
fn kept_traps_are_the_references() {
    let Some(survey) = recording("trapsurv") else {
        println!("no survey of the trap table; skipped");
        return;
    };
    let records = survey.observations["records"]
        .as_records()
        .expect("the survey is records");
    let mut before = 0;
    for trap in traps::KEPT {
        assert!(
            trap.selector > before,
            "{}: KEPT is in order of selector",
            trap.name
        );
        before = trap.selector;
        let selector = format!("{:04X}", trap.selector);
        let found = records
            .iter()
            .find(|record| record.function == "trap" && record.args == selector);
        assert_eq!(
            found.map(|record| record.result.as_str()),
            Some("rom"),
            "{} ({selector}) is kept, and the reference's table has no routine for it",
            trap.name
        );
    }
}
