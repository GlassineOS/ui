# Feature Specification: Underlays and decorations

**Feature Branch**: `voice-scrapbook`
**Created**: 2026-12-12
**Status**: Draft
**Input**: Two kinds of ornament for every voice: a faint one that text may lie on, and one with a physical
presence that takes up room. Scrapbook, the voice built on them, is part of Interleaf (spec 002).

## Context

Ornament has two jobs that must not be mixed up. An **underlay** is a watermark in the paper: it is there to be
written over. A **decoration** is a thing laid on the page (a sticker, a strip of tape, an ornamented break):
nothing is written over it, and the layout makes room for it. A page or a program says what it wants an ornament
for and how big. It never names a picture: the voice answers with a drawing of its own, or with none where its
style is better without.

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

**Given** a page that asks for a divider, small accents beside its notes, a fastener and an underlay,
**When** I switch the voice from Scrapbook to White,
**Then** the squiggle becomes a dotted rule, the washi tape a thumbtack and the watermark plain circles, the
stickers are gone without leaving a hole, and the page still reads well.

### Scenario 4 – A sheet of stickers (Priority: P2)

**Given** six cards in Scrapbook, each asking for an accent,
**When** I open the page,
**Then** the cards have different stickers in different colours, and they are the same ones when the page is drawn
again.

## Requirements

**Requests**
- **FR-001**: A request is a use with a size or a place: an accent (small, medium, large), a fastener (what holds a
  card to the page), a divider (a break between two parts), an underlay (corner, centre, pattern). No request names
  a picture, and no page or program can count on a certain one.
- **FR-002**: Each voice answers each request from its own set of drawings, of any number and subject, or declines
  it. A declined request takes no room and leaves no trace.
- **FR-003**: A request may carry a pick, any number, that chooses among the voice's drawings. The same pick gives
  the same drawing each time, so a page that wants a surprise picks at random once. On a web page, neighbours
  without a pick get different drawings.
- **FR-004**: Adding, changing or removing a drawing of a voice changes no page and no program.

**Drawings**
- **FR-005**: A drawing is made of flat areas and lines, each in a colour role or a named hue of the voice's palette. It
  has no gradient, no blur and no colour outside the palette, so it follows the scheme.
- **FR-006**: Each drawing is defined once; the web form, the C library and the Python package draw the same shape from
  it.

**Underlay**
- **FR-010**: An underlay is one drawing in one faint tone, behind the content of a surface in the paper
  colour. It sits in a corner, in the centre, or repeats over the whole surface.
- **FR-011**: It takes no room and no input, and is cut off at its surface's edge.
- **FR-012**: Every text colour meant for paper reaches 4.5:1 on the underlay's tone in every voice, scheme and
  pen, and the tone stays below 1.35:1 against the paper.
- **FR-013**: The tone belongs to the voice; a page or a program cannot make it stronger.

**Decoration**
- **FR-020**: A decoration takes room in the layout: an accent in one of three heights, on its own or with text
  flowing beside it; a fastener across the top edge of a card; a divider over the full width of the column.
- **FR-021**: No text lies on a decoration and a decoration never covers text.
- **FR-022**: On a narrow page an accent with text beside it stands on its own line.
- **FR-023**: In White, Editorial and Stationery decorations are as restrained as the voice, and White declines small
  ones; in Scrapbook they are the voice: many, and each in its own soft colours.

**Both**
- **FR-030**: They carry no meaning: a page says the same without them, and assistive technology does not
  announce them.
- **FR-031**: They never move, and drawing one never causes another redraw.

## Contracts

| Contract | Owned / consumed | Version | Spec location |
|---|---|---|---|
| Requests (uses, sizes, places, picks, declining) | owned | 1 | this spec |
| Web form | owned | 1 | spec 002 |
| C and Python drawing API | owned | 1 | spec 001 |

## Device scope and risk

Device-neutral. No device risk: nothing flashes or touches boot, recovery or user data.

## Acceptance

- Host: every voice answers or declines every request; a request a voice says nothing about fails the checks.
- Host: the underlay's tone is measured against every text colour of its theme in every pen, and as rendered
  beneath text (spec 002's contrast check).
- Host: C and Python draw every ornament within one grey step of each other, and agree on what is declined.
- By eye (the user): the drawings of each voice; on the device, supervised: the underlay's tone on the panel.

## Out of scope

- Which screens of the shell, Settings, Home or the applications use them.
- Stickers a person adds, and placing them by hand.

## Success criteria

- **SC-001**: A new sticker for Scrapbook is added without touching a page, a program or another voice.
- **SC-002**: No contrast failure is caused by an underlay in any of the combinations.
