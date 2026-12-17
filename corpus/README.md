# The corpus

Palm programs PalmLoom is to be tried against, beyond the probes. They find
what the probes do not think to ask. As the other Looms' corpora, nothing of
theirs is stored here.

Each is a **program case** of the oracle (`oracle/README.md`, "Installing a
program a resource at a time"): media in `oracle/oracle.toml`, a `fetch`
from where it is published, held to the SHA-256 of what is fetched, a zip's
member fetched alone where the Internet Archive serves it so; and a sidecar
in `oracle/probes/corpus` naming the program, the files it comes `with`,
and what is taken: its first screen, ten seconds after it is launched.
`pnpm retroracle build corpus/` fetches them into `oracle/.cache`, which
is never committed. A recording holds the picture's checksum alone, never
its rows. Programs of your own go in sidecars and media of your own,
never committed.

Palm software came as a bare `.prc`, in a `.zip`, in a StuffIt archive for
those who synced from a Mac (`macloom-stuffit` reads those), or inside a
Windows installer.

## In order

1. **The ROM's own applications.** Memo Pad first: small, in every ROM, and
   made of forms, fields, lists, menus and the Data Manager. They are in the
   person's ROM, so nothing is fetched. These are probes (`ROADMAP.md`,
   phase 6).
2. **Programs under free licences**, which can be handed on, and so can ship
   with the free asset bundle as something that works with no ROM. Each
   licence is to be confirmed before a program is included.
3. **The freeware and shareware of the day**, surveyed many at a time for how
   far each gets and which trap it stopped at. The corpus begins here:
   games from the Internet Archive's Palm collection that run on Palm OS 3.0
   in black and white.

## What is compared

MacLoom's units: a program's **first screen**, pixel for pixel, on the real
ROM and on PalmLoom, after the same ticks and the same input; and **the
databases a session leaves**, record for record. The first screen is
taken now; the databases are not yet.
