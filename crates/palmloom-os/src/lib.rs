//! Palm OS itself: the trap dispatcher and, to come, every manager.
//!
//! A Palm program calls the system with `TRAP #15` and a selector word; the
//! core stops there and the call is answered here, in Rust
//! (`ARCHITECTURE.md`, "Taking control"). For now this holds only how a
//! selector decodes and the table of traps kept, which is empty: nothing is
//! answered until a probe has recorded what the real ROM answers.

pub mod traps;
