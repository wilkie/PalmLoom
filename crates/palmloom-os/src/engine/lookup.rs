//! `PhoneNumberLookup`: the Address Book run to look up the word a field
//! has at its insertion point [measured: case:datelookup, the Date Book's
//! Phone Lookup].

use super::streams::pushed;
use super::{fault, Answer, Engine};

const FLD_INSERT: u16 = 0xA15D;
const FLD_DELETE: u16 = 0xA15E;

/// `sysAppLaunchCmdLookup`.
const LOOKUP: u16 = 15;

/// The System's strings a lookup is made of: its title, its paste
/// button's label and the format of what it pastes [measured:
/// case:datelookup, the title and button shown].
const TITLE: u16 = 10009;
const PASTE: u16 = 10010;
const FORMAT: u16 = 10011;

/// `addrLookupStringLength`: the word looked up, its nought counted.
const LOOKUP_LENGTH: usize = 12;

/// `addrLookupSortField` and `addrLookupListPhone`: the fields the
/// Address Book lists by and beside.
const SORT_FIELD: u8 = 22;
const LIST_PHONE: u8 = 23;

/// An `AddrLookupParamsType`'s size, and where its result handle is.
const PARAMS: u32 = 36;
const RESULT_HANDLE: u32 = 28;

/// What waits on the Address Book's lookup: the field, the word's place
/// in it, and the block the Address Book was given.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) struct Lookup {
    field: u32,
    word: (u16, u16),
    block: u32,
}

impl Engine {
    /// `void PhoneNumberLookup(FieldType *fldP)`: the word around the
    /// field's insertion point, its letters and digits, looked up by the
    /// Address Book, launched with `sysAppLaunchCmdLookup` and no globals
    /// of its own; its title, paste button and format the System's
    /// strings; listed by the sort field, beside the list's phone. The
    /// Address Book's own form shows over the caller's, and puts the
    /// caller's back when it ends [measured: case:datelookup, "Lunch"
    /// looked up and cancelled]. No word there, nothing looked up: the
    /// Address Book lists all [measured: case:datechoose#lookup], nor at the
    /// text's start, before a word; one character alone before the
    /// insertion point is looked up without what follows it. A selection,
    /// what is selected. The first eleven characters are looked up, and
    /// all of it pasted over [read out: Palm III ROM 3.0 +$50BB2;
    /// measured: case:phonewords].
    pub(super) fn phone_number_lookup(&mut self) -> Answer {
        let field = self.arg32(0)?;
        let (first, last) = self.selection(field)?;
        let text = self.field_text(field)?;
        let (start, end) = if first < last {
            (usize::from(first), usize::from(last).min(text.len()))
        } else {
            let at = usize::from(self.insertion(field)).min(text.len());
            let ends = |byte: &u8| super::chars::ends_a_looked_up_word(*byte);
            let start = text[..at].iter().rposition(ends).map_or(0, |index| index + 1);
            let end = text[at..].iter().position(ends).map_or(text.len(), |index| at + index);
            match at - start {
                _ if at == 0 => (0, 0),
                1 => (start, at),
                _ => (start, end),
            }
        };
        let looked = &text[start..end.min(start + LOOKUP_LENGTH - 1)];
        let Some(address) = self.address_book() else {
            return fault("PhoneNumberLookup with no Address Book");
        };

        let mut strings = [0; 3];
        for (string, id) in strings.iter_mut().zip([TITLE, PASTE, FORMAT]) {
            let Some(bytes) = self.any_resource(*b"tSTR", id) else {
                return fault(format!("PhoneNumberLookup without the System's string {id}"));
            };
            *string = self.chunk(bytes.len() as u32)?;
            self.write(*string, &bytes)?;
        }
        // To the Address Book's start: 3.4 ticks, the strings and it found
        // and launched (`Sort`'s one lookup, traced).
        self.cpu.cycles += 564_000;
        let block = self.chunk(PARAMS)?;
        let mut params = vec![0; PARAMS as usize];
        params[0..4].copy_from_slice(&strings[0].to_be_bytes());
        params[4..8].copy_from_slice(&strings[1].to_be_bytes());
        params[8..8 + looked.len()].copy_from_slice(looked);
        params[20] = SORT_FIELD;
        params[21] = LIST_PHONE;
        params[22] = 0;
        params[23] = 1;
        params[24..28].copy_from_slice(&strings[2].to_be_bytes());
        self.write(block, &params)?;
        let result = self.chunk(4)?;
        self.launch_program(address, (LOOKUP, block, 0), result, Some(Lookup {
                field,
                word: (start as u16, end as u16),
                block,
            }))
    }

    /// The Address Book's lookup has ended. Cancelled, nothing pasted,
    /// nothing changed [measured: case:datelookup, Cancel]. With a result,
    /// its text put on the clipboard and pasted over the word, and its
    /// handle let go [measured: case:datepaste#pasted, "Palm" found
    /// alone, so pasted with no form shown; case:datechoose#added, an
    /// address chosen from the list and added where no word was]. One past
    /// a thousand characters goes in by `FldDelete` and `FldInsert`, the
    /// clipboard left [read out: +$50D2A; measured: case:phonewords].
    pub(super) fn lookup_returned(&mut self, lookup: Lookup) -> Answer {
        let handle = self.read32(lookup.block + RESULT_HANDLE)?;
        if handle == 0 {
            return Ok(());
        }
        let (at, _) = self.handle_chunk(handle)?;
        let text = self.string(at)?;
        let (field, (from, to)) = (lookup.field, lookup.word);
        if text.len() <= 1000 {
            self.paste_over(field, &text, lookup.word)?;
        } else {
            if from != to {
                self.ask(FLD_DELETE, &pushed().long(field).word(from).word(to))?;
            }
            self.ask(FLD_INSERT, &pushed().long(field).long(at).word(text.len() as u16))?;
        }
        self.free_handle(handle)
    }

    /// The ROM's Address Book, its type `appl` and creator `addr`.
    fn address_book(&self) -> Option<u32> {
        self.rom_databases.iter().find_map(|database| {
            let long = |at: usize| {
                database
                    .file
                    .get(at..at + 4)
                    .map_or(0, |b| u32::from_be_bytes([b[0], b[1], b[2], b[3]]))
            };
            (long(60) == u32::from_be_bytes(*b"appl") && long(64) == u32::from_be_bytes(*b"addr"))
                .then_some(database.id)
        })
    }
}
