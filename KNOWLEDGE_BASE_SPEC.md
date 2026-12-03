# Palm OS Knowledge Base — Design Spec

2026-12-03. Drafted from WinLoom's `KNOWLEDGE_BASE_SPEC.md` (2026-09-24), by
way of MacLoom's, whose design it takes whole; this says only what Palm OS
changes.

A static, versioned website that documents every trap PalmLoom implements --
each manager, routine, data structure, resource type and file format -- with
what Palm's own references documented, what the ROM was measured to do, and
where in it that behaviour lives, every claim cited to a reproducible probe.

## Audience and goals

The same readers as the other Looms': emulator authors, reverse engineers and
archivists, who need to know what a trap actually did, not only what the
reference said. Questions like:

- What does `RctGetIntersection` write where two rectangles do not meet?
- Which fields of a form did programs read for themselves, and where was
  each in 3.0, in 3.5 and in 4.0?
- When did a trap arrive, and what did a program built for a later version
  find on an earlier one?
- Which parts are documented, which measured, and which read out of the ROM?
- How complete is PalmLoom, and where does it still disagree?

Not a copy of Palm's references, a tutorial, or a mirror of disassembly.

## What Palm OS changes

| MacLoom | PalmLoom |
| --- | --- |
| A trap's manager and trap word (`$A8AA`) | A trap's manager and selector (`$A0xx`); a library trap's library and index |
| The convention: Pascal stack, registers, or selector | One convention; the bytes of arguments |
| Systems 6.0.8 to 7.5, on each machine's ROM | Palm OS 1.0, 2.0, 3.0, 3.3, 4.0: each a ROM, so a version and its device are one row |
| Per-machine and depth fixtures (`-plus`, `-iici-8`) | Per-configuration recordings (`iii-30`, `iiic-40`) |
| Inside Macintosh, by volume and page | The Palm OS Programmer's API Reference and Companion, by chapter; the SDK's headers, by version |
| "Read out": `Plus ROM $41A3C` | "Read out": `Palm III ROM 3.0 +$1A3C` |
| The survey of the trap tables (`trapsurv`) | The same, and the survey of the ROM's databases (`romdbs`) |
| A page per low-memory global | The same, each marked private: Palm did not document them |
| (none) | **A page per structure per version.** Programs read forms, fields, windows and bitmaps directly, and the layouts changed |

`versions:` matters more here than on the Mac. Many traps arrived in 2.0,
3.0, 3.5 and 4.0, and structures changed with them; each page says, for each
reference, whether the trap is there and what it does.

## Page anatomy, evidence, sources and build

Unchanged from MacLoom's: the same eight parts in the same order, with
"Inside the ROM"; the five labels -- **Documented**, **Measured**, **Read
out**, **Inferred**, **Refused** -- each with its required citation, and
refused alternatives published with their scores; the same four sources. The
build fails on a reference that does not resolve, a probe that does not
exist, or a status the conformance report contradicts.

The evidence is retroracle's: a case is cited as
`case:<name>[@<configuration>][#<function>]`, and the report the badges are
held to is its conformance report.

## Decisions to make

| Question | Proposal |
| --- | --- |
| Hosting | As the other Looms': GitHub Pages from this repository |
| Licence | As WinLoom's: CC BY-SA for `kb/` and published evidence |
| One site or several | Separate for now; one "Loom" site later, as the knowledge bases share a builder |
| Versions | 3.0 on the Palm III filled first; then 3.3, 2.0 and 1.0; then 4.0 on the IIIc |
| Stub pages | Every trap the survey finds gets a page, marked Stub, from the start |
