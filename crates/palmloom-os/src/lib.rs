//! Palm OS itself: the launch, the trap dispatcher and, a manager at a time,
//! what each trap answers.
//!
//! A Palm program calls the system with `TRAP #15` and a selector word. The
//! processor takes that exception as the part does, through vector 47, to
//! one word of the engine's own; the core stops there and the call is
//! answered here, in Rust (`ARCHITECTURE.md`, "Taking control").
//!
//! Nothing is answered that a probe has not recorded the real ROM answering:
//! `traps::KEPT` is every trap kept, and each is held to a recording by the
//! conformance test (`tests/conformance.rs`).

pub mod collation;
pub mod corners;
pub mod engine;
pub mod fonts;
pub mod traps;
