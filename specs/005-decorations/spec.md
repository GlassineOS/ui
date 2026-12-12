# Feature Specification: Underlays and decorations

**Feature Branch**: `voice-scrapbook`
**Created**: 2026-12-12
**Status**: Draft
**Input**: Two kinds of ornament for every voice: a faint one that text may lie on, and one with a physical
presence that takes up room. Scrapbook, the voice built on them, is part of Interleaf (spec 002).

## Context

Ornament has two jobs that must not be mixed up. An **underlay** is a watermark in the paper: it is there to be
written over. A **decoration** is a thing laid on the page (a sticker, a strip of tape, an ornamented break):
nothing is written over it, and the layout makes room for it. Both exist in every voice. A page says which
motif it wants and the voice draws it in its own hand, so a page does not change when the voice does.

## User scenarios

### Scenario 1 – A watermark that stays readable (Priority: P1)

**Given** a card with a large flower in the paper behind its text,
**When** I read it in any voice, scheme and pen,
**Then** every line is as legible as the guidelines ask of text on plain paper.

### Scenario 2 – A sticker with a place of its own (Priority: P1)

**Given** a note with a sticker beside its text and a strip of tape holding its top edge,
**When** the page gets narrow,
**Then** the text flows around or below the sticker, and neither the sticker nor the tape covers a word.

### Scenario 3 – One page, four hands (Priority: P1)

**Given** a page with a divider, a sticker, a fastener and an underlay,
**When** I switch the voice from Scrapbook to Editorial,
**Then** the squiggle becomes a ruled line with a printer's ornament, the washi tape a ribbon, the sticker an
engraving, and nothing on the page moves because of them.

## Requirements

**Motifs**
- **FR-001**: The motifs are `flower`, `heart`, `star` and `sprig` (the pictures), `fastener` (what holds a card to
  the page) and `divider` (a break between two parts). Every voice draws every one of them.
- **FR-002**: A motif has the same canvas in every voice: changing the voice never changes the layout.
- **FR-003**: A motif is drawn in flat areas and lines, each in a colour role of the voice. It has no gradient, no
  blur and no colour of its own, so it follows the scheme and the pen.
- **FR-004**: Each motif's drawing is defined once; the web form, the C library and the Python package draw the
  same shape from it.

**Underlay**
- **FR-010**: An underlay is one picture motif in one faint tone, behind the content of a surface in the paper
  colour. It can sit in a corner, in the centre, or repeat over the whole surface.
- **FR-011**: It takes no room and no input, and is cut off at its surface's edge.
- **FR-012**: Every text colour meant for paper reaches 4.5:1 on the underlay's tone in every voice, scheme and
  pen, and the tone stays below 1.35:1 against the paper.
- **FR-013**: The tone belongs to the voice; a page or a program cannot make it stronger.

**Decoration**
- **FR-020**: A decoration takes room in the layout: a picture motif in one of three sizes, on its own or with text
  flowing beside it; a fastener across the top edge of a card; a divider over the full width of the column.
- **FR-021**: No text lies on a decoration and a decoration never covers text.
- **FR-022**: On a narrow page a picture with text beside it stands on its own line.
- **FR-023**: In White, Editorial and Stationery decorations are as restrained as the voice; in Scrapbook they are
  the voice.

**Both**
- **FR-030**: They carry no meaning: a page says the same without them, and assistive technology does not
  announce them.
- **FR-031**: They never move, and drawing one never causes another redraw.

## Contracts

| Contract | Owned / consumed | Version | Spec location |
|---|---|---|---|
| Motifs (names, canvas sizes, colour roles) | owned | 1 | this spec |
| Web form | owned | 1 | spec 002 |
| C and Python drawing API | owned | 1 | spec 001 |

## Device scope and risk

Device-neutral. No device risk: nothing flashes or touches boot, recovery or user data.

## Acceptance

- Host: every voice has every motif on its canvas; a motif missing in one voice fails the checks.
- Host: the underlay's tone is measured against every text colour of its theme in every pen, and as rendered
  beneath text (spec 002's contrast check).
- Host: C and Python draw every motif, the divider and the underlay within one grey step of each other.
- By eye (the user): the motifs of each voice; on the device, supervised: the underlay's tone on the panel.

## Out of scope

- Which screens of the shell, Settings, Home or the applications use them.
- Stickers a person adds, and placing them by hand.

## Success criteria

- **SC-001**: A page with all motifs has the same element sizes and positions in two voices whose text has the
  same metrics.
- **SC-002**: No contrast failure is caused by an underlay in any of the combinations.
