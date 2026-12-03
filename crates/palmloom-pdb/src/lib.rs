//! Palm databases read from their files.
//!
//! Palm OS has no file system: everything is a database in the storage heap,
//! and a `.prc` or `.pdb` file is one database written out flat. A resource
//! database (a program, usually) holds typed, numbered resources; a record
//! database holds a list of records. The two share a header and differ in
//! their entries (`ARCHITECTURE.md`, "Databases").
//!
//! The layout here is the documented one. Nothing in it is measured yet:
//! the first database exported from the real ROM will be this reader's test.

use std::fmt;

/// The header's length: everything before the entries.
pub const HEADER_LEN: usize = 78;
/// The header attribute that says the entries are resources, not records.
pub const ATTR_RESOURCE: u16 = 0x0001;
/// Seconds from the Palm's epoch, 1904-01-01, to Unix's, 1970-01-01.
pub const EPOCH_TO_UNIX: u32 = 2_082_844_800;

const RESOURCE_ENTRY_LEN: usize = 10;
const RECORD_ENTRY_LEN: usize = 8;

/// Why a file was not read as a database.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Error {
    /// The file ends before its header or its entries do.
    Truncated,
    /// An entry's data begins past the file's end, or before the entry
    /// that precedes it.
    BadOffset { entry: usize, offset: u32 },
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Truncated => write!(f, "the file ends before its header or entries do"),
            Self::BadOffset { entry, offset } => {
                write!(
                    f,
                    "entry {entry} begins at {offset:#x}, which is not in order or not in the file"
                )
            }
        }
    }
}

impl std::error::Error for Error {}

/// Four characters, as a type or creator is: `appl`, `code`, `tFRM`.
#[derive(Clone, Copy, PartialEq, Eq, Hash)]
pub struct FourCc(pub [u8; 4]);

impl fmt::Display for FourCc {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        for &byte in &self.0 {
            if byte.is_ascii_graphic() || byte == b' ' {
                write!(f, "{}", byte as char)?;
            } else {
                write!(f, "\\x{byte:02x}")?;
            }
        }
        Ok(())
    }
}

impl fmt::Debug for FourCc {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "'{self}'")
    }
}

/// A database's header, field for field.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Header {
    /// The name's bytes up to its NUL: at most 31, in the device's encoding.
    pub name: Vec<u8>,
    pub attributes: u16,
    pub version: u16,
    /// Dates are seconds since 1904-01-01.
    pub created: u32,
    pub modified: u32,
    pub backed_up: u32,
    pub modification_number: u32,
    pub app_info: u32,
    pub sort_info: u32,
    pub kind: FourCc,
    pub creator: FourCc,
    pub unique_id_seed: u32,
}

impl Header {
    /// Whether the entries are resources.
    pub fn is_resource(&self) -> bool {
        self.attributes & ATTR_RESOURCE != 0
    }
}

/// One resource of a resource database.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Resource<'a> {
    pub kind: FourCc,
    pub id: u16,
    pub data: &'a [u8],
}

/// One record of a record database.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Record<'a> {
    /// The record's attribute bits and, in the low four, its category.
    pub attributes: u8,
    pub unique_id: u32,
    pub data: &'a [u8],
}

/// A database's entries: one kind or the other.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Entries<'a> {
    Resources(Vec<Resource<'a>>),
    Records(Vec<Record<'a>>),
}

/// A database, borrowed from its file's bytes.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Database<'a> {
    pub header: Header,
    pub entries: Entries<'a>,
}

impl<'a> Database<'a> {
    /// Reads a `.prc` or `.pdb` file.
    pub fn parse(file: &'a [u8]) -> Result<Self, Error> {
        if file.len() < HEADER_LEN {
            return Err(Error::Truncated);
        }
        let name_len = file[..32].iter().position(|&b| b == 0).unwrap_or(32);
        let header = Header {
            name: file[..name_len].to_vec(),
            attributes: word(file, 32),
            version: word(file, 34),
            created: long(file, 36),
            modified: long(file, 40),
            backed_up: long(file, 44),
            modification_number: long(file, 48),
            app_info: long(file, 52),
            sort_info: long(file, 56),
            kind: four(file, 60),
            creator: four(file, 64),
            unique_id_seed: long(file, 68),
        };
        // 72: the next record list, nought in a file. 76: the count.
        let count = usize::from(word(file, 76));
        let entry_len = if header.is_resource() {
            RESOURCE_ENTRY_LEN
        } else {
            RECORD_ENTRY_LEN
        };
        let table = file
            .get(HEADER_LEN..HEADER_LEN + count * entry_len)
            .ok_or(Error::Truncated)?;

        // Each entry's data runs to the next entry's, and the last one's to
        // the file's end.
        let offset_at = |index: usize| {
            let at = index * entry_len + if header.is_resource() { 6 } else { 0 };
            long(table, at)
        };
        let data_of = |index: usize| -> Result<&'a [u8], Error> {
            let start = offset_at(index);
            let end = if index + 1 < count {
                offset_at(index + 1)
            } else {
                file.len() as u32
            };
            file.get(start as usize..end as usize)
                .ok_or(Error::BadOffset {
                    entry: index,
                    offset: start,
                })
        };

        let entries = if header.is_resource() {
            let mut resources = Vec::with_capacity(count);
            for index in 0..count {
                let at = index * entry_len;
                resources.push(Resource {
                    kind: four(table, at),
                    id: word(table, at + 4),
                    data: data_of(index)?,
                });
            }
            Entries::Resources(resources)
        } else {
            let mut records = Vec::with_capacity(count);
            for index in 0..count {
                let at = index * entry_len;
                records.push(Record {
                    attributes: table[at + 4],
                    unique_id: long(table, at + 4) & 0x00FF_FFFF,
                    data: data_of(index)?,
                });
            }
            Entries::Records(records)
        };
        Ok(Self { header, entries })
    }

    /// The resource of a kind and number, in a resource database.
    pub fn resource(&self, kind: FourCc, id: u16) -> Option<&Resource<'a>> {
        match &self.entries {
            Entries::Resources(resources) => {
                resources.iter().find(|r| r.kind == kind && r.id == id)
            }
            Entries::Records(_) => None,
        }
    }
}

fn word(bytes: &[u8], at: usize) -> u16 {
    u16::from_be_bytes([bytes[at], bytes[at + 1]])
}

fn long(bytes: &[u8], at: usize) -> u32 {
    u32::from_be_bytes([bytes[at], bytes[at + 1], bytes[at + 2], bytes[at + 3]])
}

fn four(bytes: &[u8], at: usize) -> FourCc {
    FourCc([bytes[at], bytes[at + 1], bytes[at + 2], bytes[at + 3]])
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A header for a database of `count` entries, written by hand.
    fn header(
        name: &[u8],
        attributes: u16,
        kind: [u8; 4],
        creator: [u8; 4],
        count: u16,
    ) -> Vec<u8> {
        let mut file = vec![0; HEADER_LEN];
        file[..name.len()].copy_from_slice(name);
        file[32..34].copy_from_slice(&attributes.to_be_bytes());
        file[34..36].copy_from_slice(&1u16.to_be_bytes());
        file[36..40].copy_from_slice(&EPOCH_TO_UNIX.to_be_bytes());
        file[60..64].copy_from_slice(&kind);
        file[64..68].copy_from_slice(&creator);
        file[76..78].copy_from_slice(&count.to_be_bytes());
        file
    }

    #[test]
    fn a_resource_database() {
        let mut file = header(b"Probe", ATTR_RESOURCE, *b"appl", *b"PRBE", 2);
        let first = (HEADER_LEN + 2 * RESOURCE_ENTRY_LEN) as u32;
        file.extend_from_slice(b"code");
        file.extend_from_slice(&1u16.to_be_bytes());
        file.extend_from_slice(&first.to_be_bytes());
        file.extend_from_slice(b"tver");
        file.extend_from_slice(&1000u16.to_be_bytes());
        file.extend_from_slice(&(first + 4).to_be_bytes());
        file.extend_from_slice(&[0x4E, 0x75, 0x4E, 0x71]);
        file.extend_from_slice(b"1.0\0");

        let database = Database::parse(&file).unwrap();
        assert_eq!(database.header.name, b"Probe");
        assert!(database.header.is_resource());
        assert_eq!(database.header.kind.to_string(), "appl");
        assert_eq!(database.header.creator, FourCc(*b"PRBE"));
        assert_eq!(database.header.created, EPOCH_TO_UNIX);
        assert_eq!(
            database.resource(FourCc(*b"code"), 1).unwrap().data,
            [0x4E, 0x75, 0x4E, 0x71]
        );
        assert_eq!(
            database.resource(FourCc(*b"tver"), 1000).unwrap().data,
            b"1.0\0"
        );
        assert!(database.resource(FourCc(*b"tFRM"), 1000).is_none());
    }

    #[test]
    fn a_record_database() {
        let mut file = header(b"MemoDB", 0, *b"DATA", *b"memo", 2);
        let first = (HEADER_LEN + 2 * RECORD_ENTRY_LEN) as u32;
        file.extend_from_slice(&first.to_be_bytes());
        file.extend_from_slice(&[0x40, 0x00, 0x00, 0x01]);
        file.extend_from_slice(&(first + 6).to_be_bytes());
        file.extend_from_slice(&[0x02, 0x12, 0x34, 0x56]);
        file.extend_from_slice(b"hello\0");
        file.extend_from_slice(b"bye\0");

        let database = Database::parse(&file).unwrap();
        assert!(!database.header.is_resource());
        let Entries::Records(records) = &database.entries else {
            panic!("records")
        };
        assert_eq!(records.len(), 2);
        assert_eq!(
            (records[0].attributes, records[0].unique_id, records[0].data),
            (0x40, 1, &b"hello\0"[..])
        );
        assert_eq!(
            (records[1].attributes, records[1].unique_id, records[1].data),
            (0x02, 0x12_3456, &b"bye\0"[..])
        );
    }

    #[test]
    fn an_empty_database_and_a_full_name() {
        let file = header(&[b'n'; 32], 0, *b"DATA", *b"test", 0);
        let database = Database::parse(&file).unwrap();
        assert_eq!(database.header.name.len(), 32);
        assert_eq!(database.entries, Entries::Records(Vec::new()));
    }

    #[test]
    fn what_is_refused() {
        assert_eq!(Database::parse(&[0; 77]), Err(Error::Truncated));
        // Two entries promised, none there.
        assert_eq!(
            Database::parse(&header(b"x", 0, *b"DATA", *b"test", 2)),
            Err(Error::Truncated)
        );
        // An entry whose data begins past the file's end.
        let mut file = header(b"x", 0, *b"DATA", *b"test", 1);
        file.extend_from_slice(&0x1000u32.to_be_bytes());
        file.extend_from_slice(&[0; 4]);
        assert_eq!(
            Database::parse(&file),
            Err(Error::BadOffset {
                entry: 0,
                offset: 0x1000
            })
        );
    }

    #[test]
    fn a_type_that_is_not_text() {
        assert_eq!(FourCc([b'a', 0, b'b', 0xFF]).to_string(), "a\\x00b\\xff");
    }
}
