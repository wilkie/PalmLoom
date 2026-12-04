//! PalmLoom held to the recordings of real Palm OS (`oracle/recordings`).
//!
//! Every recording of the default configuration is a trial: the probe's own
//! binary, as the reference was given it, is launched on the engine, and
//! what it writes to the UART is compared with what the reference wrote,
//! record by record.
//!
//! A case in `REPLAYS` must agree on every record. Every other case is run
//! and reported -- how far it got, and the trap it stopped at -- and gates
//! nothing: it says what to build next. A case that agrees and is not in
//! `REPLAYS` fails the test, so the list cannot fall behind.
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
use retroracle::hash::CaseHash;
use retroracle::recording::{Observation, Recording};
use retroracle::wire::{self, Encoding};

/// The cases that replay whole.
const REPLAYS: &[&str] = &[
    "collate", "launch", "memory", "rectops", "strings", "trapsurv",
];
const CONFIGURATION: &str = "iii-30";
const BUDGET: u64 = 50_000_000;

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
    let mut failures = Vec::new();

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
            Ok(mut engine) => (engine.run(BUDGET), engine.machine.sent),
            Err(stop) => (stop, Vec::new()),
        };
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
        let whole = stop == Stop::Ended && differences.is_empty();

        let stopped = match &stop {
            Stop::Ended => "ended".to_string(),
            Stop::Unimplemented { selector, pc } => {
                format!("stopped at trap {selector:04X}, called from {pc:08x}")
            }
            other => format!("{other:?}"),
        };
        println!("{case}: {agreed} of {total} records agree; {stopped}");

        match (REPLAYS.contains(&case.as_str()), whole) {
            (true, false) => {
                for (_, entry) in differences.iter().take(10) {
                    println!(
                        "  {}({}): {:?}, the reference {:?}",
                        entry.function.as_deref().unwrap_or(""),
                        entry.args.as_deref().unwrap_or(""),
                        entry.actual,
                        entry.expected
                    );
                }
                failures.push(format!("{case} is to replay whole and does not"));
            }
            (false, true) => failures.push(format!("{case} replays whole: add it to REPLAYS")),
            _ => {}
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
