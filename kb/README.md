# The Palm OS knowledge base

The pages the knowledge base site is built from; the design is in
`KNOWLEDGE_BASE_SPEC.md`. The conventions are WinLoom's `kb/README.md`, with
a selector where WinLoom has an ordinal. **No page is written yet**: a page
waits for a recording to cite.

| Kind | File | Built at |
| --- | --- | --- |
| A trap | `kb/<manager>/<name>.md`, lower case: `kb/rectangle/rctgetintersection.md` | `/rectangle/rctgetintersection/` |
| A structure | `kb/structures/<name>-<version>.md`: `kb/structures/formtype-3.0.md` | `/structures/<name>-<version>/` |
| A topic | `kb/topics/<slug>.md` | `/topics/<slug>/` |
| A format | `kb/formats/<slug>.md`: `kb/formats/prc.md` | `/formats/<slug>/` |
| A guide | `kb/guides/<slug>.md` | `/guides/<slug>/` |

A trap page's body is `## Observed behaviour`, `## Nuances`, `## Inside the
ROM`, `## Implementation`, with references (`[[trap:Rectangle.RctGetIntersection]]`,
`[[topic:…]]`, `[[format:…]]`, `[[probe:rectops]]`) and evidence labels
(`[[documented]]`, `[[measured]]`, `[[read out]]`, `[[inferred]]`,
`[[refused]]`) before each claim. A claim nothing has settled says so in
words: "Not yet measured".

Front matter:

```yaml
---
kind: trap
manager: Rectangle
name: RctGetIntersection
versions:
  '3.0': unrecorded
probes: [rectops]
source: crates/palmloom-os/src/rect.rs
---
```

The selector is not typed here: it comes from the survey of the real ROM's
trap table. A status is `exact`, `partial`, `stub` or `unrecorded`, held by
the build to the conformance report.
