//! PalmLoom held to the recordings of real Palm OS (`oracle/recordings`).
//!
//! Every recording of the default configuration is a trial: the probe's own
//! binary, as the reference was given it, is launched on the engine, and
//! what it writes to the UART is compared with what the reference wrote,
//! record by record.
//!
//! So is every recording of `iii-30-install`, where the host's installer
//! put the program on the device a resource at a time with its own files
//! (`oracle/host/install.lua`): its first record, the host's, is the tick
//! it launched the program at, and the engine launches it then and
//! installs the files. A program case's (`oracle/probes/corpus`) records
//! are all the host's, its pictures as its timeline asks: the engine
//! plays the timeline and takes them.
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
use std::fmt::Write as _;
use std::fs;
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicUsize, Ordering};

use palmloom_os::engine::{Engine, Step, Stop};
use palmloom_os::traps;
use retroracle::case::Case;
use retroracle::compare;
use retroracle::gaps::{Gaps, Where};
use retroracle::recording::{Observation, Recording};
use retroracle::record::Recorder;
use retroracle::wire::{self, Encoding};

const CONFIGURATION: &str = "iii-30";
/// The configuration whose host installs the program and its files.
const INSTALLED: &str = "iii-30-install";
const BUDGET: u64 = 500_000_000;
/// How much is run between looks at whether all is done: little, as a program
/// may then wait millions of ticks at a time, each wait but a few of its
/// instructions.
const RUN: u64 = 5_000;

fn oracle() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("../../oracle")
}

fn recording(case: &str) -> Option<Recording> {
    let path = oracle().join(format!("recordings/{CONFIGURATION}/{case}.json"));
    let text = fs::read_to_string(path).ok()?;
    Some(Recording::from_json(&text).expect("a recording reads"))
}

/// The tick the host's installer launched the program at: its first
/// record.
fn installed(recording: &Recording) -> Option<u32> {
    let records = recording.observations["records"].as_records()?;
    let first = records.first().filter(|record| record.function == "installed")?;
    first.result.parse().ok()
}

/// The seconds from the emulator's start to the device's tick zero, its
/// ticks' edges where their interrupts fall, and the seconds of a tick: 165,804 clocks of 16,580,608 a second (`behind`, in the
/// engine's events).
const FIRST_TICK: f64 = 2.269_232;
const TICK: f64 = 165_804.0 / 16_580_608.0;

/// The time the emulator's frame of that number ends, sixty a second, in
/// the double the host sees.
#[expect(clippy::cast_precision_loss, reason = "the host's times are doubles")]
fn frame_end(frame: u64) -> f64 {
    const SECOND: u128 = 1_000_000_000_000_000_000;
    let attoseconds = u128::from(frame) * 16_666_666_666_666_666;
    (attoseconds / SECOND) as f64 + (attoseconds % SECOND) as f64 * 1e-18
}

/// The frame at whose end the host does a step so many seconds after the
/// tick its program was launched at: the first past its time.
fn frame_of(launched: u32, after: f64) -> u64 {
    ((f64::from(launched) * TICK + FIRST_TICK + after) * 60.0).ceil() as u64
}

/// The device's tick at that frame's end.
fn tick_at(frame: u64) -> u32 {
    ((frame_end(frame) - FIRST_TICK) / TICK) as u32
}

/// The processor's clocks into that tick at that frame's end.
fn into_tick(frame: u64) -> u64 {
    const CLOCKS: f64 = 165_804.0;
    (((frame_end(frame) - FIRST_TICK) / TICK).fract() * CLOCKS) as u64
}

/// The first frame that passes a hold of so many seconds from one.
fn let_go(down: u64, hold: f64) -> u64 {
    let mut up = down + 1;
    while frame_end(up) < frame_end(down) + hold {
        up += 1;
    }
    up
}

/// When the device takes a tap of the host's, its pen down at the end of
/// that frame and held so many seconds: the tick, and for how many.
///
/// The host lifts it at the first frame that passes the hold: at 0.3
/// seconds, 18 frames, the times' rounding decides whether that is the
/// eighteenth or the nineteenth, so it is done here in the host's own
/// doubles. The device reads the digitizer every second tick from the first
/// after the pen goes down, the fifth read the first point it gives, and
/// the third that finds the pen up its lifting (traced: 108 taps in eight
/// programs' replays).
fn pen_seen(down: u64, hold: f64) -> (u32, u32) {
    let up = let_go(down, hold);
    let taken = tick_at(down) + 1 + 4 * 2;
    let reads = (tick_at(up) + 1).saturating_sub(taken).div_ceil(2);
    (taken, reads * 2 + 4)
}

/// A case run on the engine, as on a configuration: how it stopped, and
/// what it wrote, the host's records with it.
fn replay(case: &Case, recording: &Recording, rom: Option<&[u8]>) -> Result<(Stop, Vec<u8>), String> {
    let prc = fs::read(&case.stimulus).map_err(|e| format!("{}: {e}", case.stimulus.display()))?;
    let mut engine = match Engine::launch(&prc) {
        Ok(engine) => engine,
        Err(stop) => return Ok((stop, Vec::new())),
    };
    let installed = match recording.configuration.as_str() {
        INSTALLED => Some(installed(recording).ok_or("no tick the program was installed at")?),
        _ => None,
    };
    if let Some(installed) = installed {
        engine.launched_installed(installed);
    }
    if let Some(rom) = rom {
        engine.read_fonts(rom);
    }
    for path in &case.with {
        let image = fs::read(path).map_err(|e| format!("{}: {e}", path.display()))?;
        if let Err(stop) = engine.install(&image) {
            return Ok((stop, Vec::new()));
        }
    }
    let mut host = installed.map_or_else(String::new, |at| format!("installed\t\t{at}\n"));
    if !case.is_program() {
        let stop = engine.run(BUDGET);
        return Ok((stop, [host.into_bytes(), engine.machine.sent].concat()));
    }
    // A program case: its timeline played from the tick it was launched
    // at, as the host plays it, and its end once its pictures are taken.
    let at = installed.ok_or("a program case not installed")?;
    let mut pictures = 0;
    for step in &recording.timeline {
        let frame = frame_of(at, step["at"].as_f64().ok_or("a step with no time")?);
        // The device's tick at that frame's end, when a picture is taken.
        let tick = tick_at(frame);
        if let Some(name) = step["picture"].as_str() {
            engine.play(Step::Picture { name: name.to_string(), at: tick, into: into_tick(frame) });
            pictures += 1;
        } else if let Some(point) = step["tap"].as_array() {
            let x = point[0].as_i64().ok_or("a tap with no x")? as i16;
            let y = point[1].as_i64().ok_or("a tap with no y")? as i16;
            let (at, held) = pen_seen(frame, step["hold"].as_f64().unwrap_or(0.3));
            engine.play(Step::Tap { x, y, at, held, struck: (tick, into_tick(frame)) });
        } else if let Some(points) = step["stroke"].as_array() {
            let points: Option<Vec<_>> =
                points.iter().map(|point| Some((point[0].as_i64()? as i16, point[1].as_i64()? as i16))).collect();
            let points = points.filter(|points| points.len() >= 2).ok_or("a stroke of fewer than two points")?;
            let ms = (step["over"].as_f64().unwrap_or(1.0) * 1000.0).round() as u32;
            engine.play(Step::Stroke { points, at: pen_seen(frame, 0.3).0, ms, struck: (tick, into_tick(frame)) });
        } else if let Some(text) = step["keys"].as_str() {
            engine.play(Step::Keys { text: text.as_bytes().to_vec(), at: tick, into: into_tick(frame) });
        } else if let Some(name) = step["button"].as_str() {
            // Let go at the first frame that passes the hold, by the host's
            // own sum, as a probe's is (`frames_held`).
            let up = let_go(frame, step["hold"].as_f64().unwrap_or(0.3));
            let held = ((up - frame) as u32 * 5).div_ceil(3);
            if !engine.play(Step::Button { name: name.to_string(), at: tick + 1, early: 165_804 - into_tick(frame), held }) {
                return Err(format!("a hard button the engine does not press: {name}"));
            }
        } else {
            return Err(format!("a step of the timeline the engine does not play: {step}"));
        }
    }
    let mut spent = 0;
    let (mut seen, mut taken) = (0, 0);
    let stop = loop {
        let stop = engine.run(RUN);
        spent += RUN;
        if engine.machine.sent.len() != seen {
            seen = engine.machine.sent.len();
            taken = engine.machine.sent.windows(6).filter(|window| window == b"drawn\t").count();
        }
        if taken >= pictures {
            host.push_str(&String::from_utf8_lossy(&engine.machine.sent));
            host.push_str(&wire::end());
            break Stop::Ended;
        }
        if stop != Stop::Budget || spent >= BUDGET {
            host.push_str(&String::from_utf8_lossy(&engine.machine.sent));
            break stop;
        }
    };
    Ok((stop, host.into_bytes()))
}

/// Every case's recordings on the configurations replayed, or the one
/// `PALMLOOM_CASE` names.
fn trials() -> Vec<(Case, Recording)> {
    let recorder = Recorder::open(&oracle()).expect("oracle.toml reads");
    let mut trials: Vec<(Case, Recording)> = Vec::new();
    for case in recorder.cases().expect("the cases are there") {
        for configuration in [CONFIGURATION, INSTALLED] {
            let path = recorder.recording_path(&case.id, configuration);
            if let Ok(text) = fs::read_to_string(&path) {
                let recording = Recording::from_json(&text).expect("a recording reads");
                trials.push((case.clone(), recording));
            }
        }
    }
    if let Ok(only) = std::env::var("PALMLOOM_CASE") {
        trials.retain(|(case, _)| case.id == only);
    }
    trials
}

/// One case replayed and judged: what there is to say of it, and what
/// fails.
fn judge(case: &Case, recording: &Recording, gaps: &Gaps, rom: Option<&[u8]>) -> (String, Vec<String>) {
    let mut said = String::new();
    let mut failures = Vec::new();
    let case_id = &case.id;
    let name = match recording.configuration.as_str() {
        CONFIGURATION => case_id.clone(),
        other => format!("{case_id} on {other}"),
    };
    match case.hash() {
        Err(_) if case.is_program() => {
            let _ = writeln!(said, "{name}: not fetched (pnpm retroracle build {case_id}); skipped");
            return (said, failures);
        }
        Err(_) => {
            let _ = writeln!(said, "{name}: not built (pnpm oracle:build); skipped");
            return (said, failures);
        }
        Ok(hash) if hash != recording.case_hash => {
            let _ = writeln!(said, "{name}: built, and not the build that was recorded; skipped");
            return (said, failures);
        }
        Ok(_) => {}
    }

    let (stop, sent) = match replay(case, recording, rom) {
        Ok(ran) => ran,
        Err(why) => {
            failures.push(format!("{name}: {why}"));
            return (said, failures);
        }
    };
    if rom.is_none() && matches!(&stop, Stop::Fault(what) if what.contains("no ROM's fonts")) {
        let _ = writeln!(
            said,
            "{name}: draws text, and the ROM is not here (pnpm retroracle media --fetch); skipped"
        );
        return (said, failures);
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
    let comparison = compare::compare(recording, &subject);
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
    let _ = writeln!(said, "{name}: {agreed} of {total} records agree; {stopped}");
    // A case a gap covers whole may stop short: its gap says why, and
    // its count of what agrees still holds it.
    let covered_whole = gaps
        .gaps
        .iter()
        .any(|gap| gap.case == *case_id && gap.covers == Where::default());
    if stop != Stop::Ended && !covered_whole {
        failures.push(format!("{name}: {stopped}"));
    }
    for problem in gaps.judge(&comparison) {
        failures.push(format!("{name}: {problem}"));
    }
    // PALMLOOM_SHOW=all shows every difference, not the first ten.
    let shown = if std::env::var("PALMLOOM_SHOW").is_ok_and(|show| show == "all") {
        usize::MAX
    } else {
        10
    };
    for (_, entry) in differences.iter().take(shown) {
        let _ = writeln!(
            said,
            "  {}({}): {:?}, the reference {:?}",
            entry.function.as_deref().unwrap_or(""),
            entry.args.as_deref().unwrap_or(""),
            entry.actual,
            entry.expected
        );
    }
    (said, failures)
}

#[test]
fn recordings_replay() {
    let trials = trials();
    let gaps = fs::read_to_string(oracle().join("gaps.toml")).expect("gaps.toml is there");
    let gaps = Gaps::parse(&gaps).expect("gaps.toml reads");
    // Text is drawn with the ROM's own glyphs, where the ROM is here.
    let rom = fs::read(oracle().join(format!(".cache/media/rom-{CONFIGURATION}"))).ok();

    // Each case has an engine of its own, so they are shared out among
    // half the processors, each thread taking the next not begun; and what
    // is said of them is told in their order.
    let threads = std::thread::available_parallelism().map_or(1, |n| n.get().div_ceil(2));
    let next = AtomicUsize::new(0);
    let mut judged: Vec<(usize, (String, Vec<String>))> = std::thread::scope(|scope| {
        let workers: Vec<_> = (0..threads.min(trials.len()))
            .map(|_| {
                scope.spawn(|| {
                    let mut mine = Vec::new();
                    loop {
                        let index = next.fetch_add(1, Ordering::Relaxed);
                        let Some((case, recording)) = trials.get(index) else {
                            return mine;
                        };
                        mine.push((index, judge(case, recording, &gaps, rom.as_deref())));
                    }
                })
            })
            .collect();
        workers.into_iter().flat_map(|worker| worker.join().expect("a case panicked")).collect()
    });
    judged.sort_by_key(|(index, _)| *index);
    assert_eq!(judged.len(), trials.len(), "every case is judged");
    let mut failures = Vec::new();
    for (_, (said, failed)) in judged {
        print!("{said}");
        failures.extend(failed);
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
