# The corpus

Palm programs PalmLoom is to be tried against, beyond the probes. They find
what the probes do not think to ask. As the other Looms' corpora, nothing of
theirs is stored here. **The manifest is empty**: the corpus begins when a
real program can run (`ROADMAP.md`, phase 6).

`manifest.json` will say where each is published, with the SHA-256 of what is
fetched, how it is packed, the `.prc` and any `.pdb` files inside, the
configuration it wants, and what it exercises: enough to fetch the same
bytes again, anywhere. Programs of your own go in `manifest.local.json`,
never committed.

Palm software came as a bare `.prc`, in a `.zip`, in a StuffIt archive for
those who synced from a Mac (`macloom-stuffit` reads those), or inside a
Windows installer.

## In order

1. **The ROM's own applications.** Memo Pad first: small, in every ROM, and
   made of forms, fields, lists, menus and the Data Manager. They are in the
   person's ROM, so nothing is fetched.
2. **Programs under free licences**, which can be handed on, and so can ship
   with the free asset bundle as something that works with no ROM. Each
   licence is to be confirmed before a program is included.
3. **The freeware and shareware of the day**, surveyed many at a time for how
   far each gets and which trap it stopped at.

## What is compared

MacLoom's units: a program's **first screen**, pixel for pixel, on the real
ROM and on PalmLoom, after the same ticks and the same input; and **the
databases a session leaves**, record for record.
