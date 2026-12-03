//! How a system call is written, and the table of those kept.
//!
//! A call is two words in the program's code:
//!
//! ```text
//! TRAP  #15          ; $4E4F
//! DC.W  $A0xx        ; the selector: which routine
//! ```
//!
//! The ROM's handler reads the selector, looks the routine up in a table in
//! RAM, and jumps to it; the routine returns past the selector. `PalmLoom`
//! keeps the table in the guest's memory too, since `SysGetTrapAddress` and
//! `SysSetTrapAddress` are how system extensions patch the OS.
//!
//! The numbers here are the documented ones. Which selectors a ROM has, and
//! where its table is, is the survey's to say (`oracle/README.md`,
//! "Surveys").

/// The instruction every system call begins with.
pub const TRAP_15: u16 = 0x4E4F;
/// The first system selector.
pub const SYSTEM_BASE: u16 = 0xA000;
/// The first shared-library selector: the call's first argument is the
/// library's reference number, and the routine is in that library's table.
pub const LIBRARY_BASE: u16 = 0xA800;

/// What a selector word asks for.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Call {
    /// A routine of the system's, by its place in the trap table.
    System(u16),
    /// A routine of a shared library's, by its place in the library's table.
    Library(u16),
}

/// Decodes the word after `TRAP #15`; `None` where it is no selector.
pub fn decode(selector: u16) -> Option<Call> {
    match selector {
        LIBRARY_BASE..=0xAFFF => Some(Call::Library(selector - LIBRARY_BASE)),
        SYSTEM_BASE..=0xA7FF => Some(Call::System(selector - SYSTEM_BASE)),
        _ => None,
    }
}

/// A trap `PalmLoom` answers.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Kept {
    pub selector: u16,
    pub name: &'static str,
    /// Bytes of arguments on the stack. The caller removes them (C's
    /// convention), so this is only for reading them.
    pub argument_bytes: u16,
    /// Whether only a stub answers: the call returns, and does nothing.
    pub stub: bool,
}

/// The traps kept: `MacLoom`'s `KEPT`, `WinLoom`'s `kept.rs`. To be held to
/// the survey of the real ROM's trap table, so that none is kept that the
/// reference lacks.
pub const KEPT: &[Kept] = &[];

/// The kept trap for a selector.
pub fn kept(selector: u16) -> Option<&'static Kept> {
    KEPT.iter().find(|trap| trap.selector == selector)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn selectors_decode() {
        assert_eq!(decode(0xA000), Some(Call::System(0)));
        assert_eq!(decode(0xA7FF), Some(Call::System(0x7FF)));
        assert_eq!(decode(0xA800), Some(Call::Library(0)));
        assert_eq!(decode(0xA805), Some(Call::Library(5)));
        assert_eq!(decode(0x9FFF), None);
        assert_eq!(decode(0xB000), None);
        assert_eq!(decode(TRAP_15), None);
    }

    #[test]
    fn kept_is_in_order_and_names_each_trap_once() {
        assert!(
            KEPT.windows(2)
                .all(|pair| pair[0].selector < pair[1].selector)
        );
        assert!(KEPT.iter().all(|trap| decode(trap.selector).is_some()));
        assert_eq!(
            kept(SYSTEM_BASE),
            None,
            "nothing is kept before it is measured"
        );
    }
}
