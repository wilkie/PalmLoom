//! Says what is in a `.prc` or `.pdb`: its header, and each resource or
//! record.
//!
//! ```text
//! cargo run -q -p palmloom-pdb --example describe -- oracle/build/cases/rectops.prc
//! ```

use std::process::ExitCode;

use palmloom_pdb::{Database, EPOCH_TO_UNIX, Entries};

fn main() -> ExitCode {
    let Some(path) = std::env::args().nth(1) else {
        eprintln!("describe FILE");
        return ExitCode::from(2);
    };
    let file = match std::fs::read(&path) {
        Ok(file) => file,
        Err(error) => {
            eprintln!("{path}: {error}");
            return ExitCode::from(2);
        }
    };
    let database = match Database::parse(&file) {
        Ok(database) => database,
        Err(error) => {
            eprintln!("{path}: {error:?}");
            return ExitCode::FAILURE;
        }
    };

    let header = &database.header;
    println!("name      {}", String::from_utf8_lossy(&header.name));
    println!("type      {}", header.kind);
    println!("creator   {}", header.creator);
    println!("version   {}", header.version);
    println!("attributes {:#06x}", header.attributes);
    // Seconds from 1904, and from 1970 beside them.
    let unix = i64::from(header.created) - i64::from(EPOCH_TO_UNIX);
    println!("created   {} ({unix} from 1970)", header.created);
    println!("modified  {}", header.modified);
    match &database.entries {
        Entries::Resources(resources) => {
            for resource in resources {
                let (kind, id, len) = (resource.kind, resource.id, resource.data.len());
                println!("resource  {kind} {id}: {len} bytes");
            }
        }
        Entries::Records(records) => {
            for (index, record) in records.iter().enumerate() {
                let (attributes, len) = (record.attributes, record.data.len());
                println!("record    {index}: {len} bytes, attributes {attributes:#04x}");
            }
        }
    }
    ExitCode::SUCCESS
}
