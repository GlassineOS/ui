# Feature Specification: Colour on a colour screen, and the person's font

**Feature Branch**: `scrapbook-warmer`
**Created**: 2026-12-13
**Status**: Draft
**Input**: The user: a computer with a colour screen shows no colour in any voice; the desktop can be set in Autograph,
the person's own handwriting.

## Context

Interleaf gives each voice three schemes: Paper, Night and E-ink. A program that draws with this repository uses the
scheme that suits the screen it is shown on. The person can also choose to read the whole desktop in Autograph, the
font the handwriting service makes from their writing.

## User scenarios

### Scenario 1 – A colour screen shows colour (Priority: P1)

**Given** a computer with an ordinary display,
**When** I choose Editorial, Stationery, Scrapbook or White,
**Then** the bar, the panels, Settings, setup, Home and the applications show the voice's paper, ink, accent and
highlight colours, not greys.

### Scenario 2 – An e-ink screen stays on the ladder (Priority: P1)

**Given** an e-ink device,
**When** I use any voice,
**Then** everything is drawn in the greys of the E-ink scheme.

### Scenario 3 – The desktop in my own hand (Priority: P2)

**Given** Autograph is installed and chosen as the font in Settings,
**When** I open the bar, Settings, Home or an application,
**Then** their text is set in my handwriting at a size as readable as the voice's own, and figures and code that need
a fixed width stay in the fixed-width font.

## Requirements

**The screen**
- **FR-001**: Every voice is available in the E-ink and the Paper scheme. A value of a voice names a role (paper, ink,
  accent, highlight ...), and each scheme gives the role its colour, so both schemes have the same shapes, sizes and
  fonts.
- **FR-002**: A voice asked for by name comes in the scheme of the machine's display: Paper when its display
  description says the kernel drives the screen, E-ink in every other case, also without a description. A program can
  ask for a scheme itself, and a test can set one from outside.
- **FR-003**: Both schemes keep the rule of hard edges: no blur, no translucency.
- **FR-004**: The looks for programs that do not draw with this repository (GTK themes, the on-screen keyboard) exist in
  both schemes.
- **FR-005**: The colours every program needs besides a voice's surfaces (paper, sheet, rule, disabled, highlight,
  accent and the text on it) are read from the voice, not from fixed greys.

**The font**
- **FR-010**: The person's font choice is one of: the voice's own fonts, or Autograph. It is kept per person, and a
  missing or unknown choice is the voice's own.
- **FR-011**: With Autograph chosen every text drawn with this repository is set in it, except text in the fixed-width
  font. Its size is adjusted so that its small letters are about as high as those of the fonts it stands in for.
- **FR-012**: Without an installed Autograph the voice's own fonts are used, whatever the choice says.
- **FR-013**: A character Autograph lacks is drawn from another font; no text is lost.
- **FR-014**: A change of the choice shows in a running program at its next drawing after it reads its sizes again; no
  program has to be restarted.

## Contracts

| Contract | Owned / consumed | Version | Spec location |
|---|---|---|---|
| Voice data | owned | 2 | spec 001, this spec FR-001 |
| C and Python drawing API (schemes, the font) | owned | 1 | spec 001, README |
| `~/.config/glassine/font` (`voice` or `autograph`) | owned (GlassineOS/shell's Settings writes it) | 1 | this spec FR-010, README |
| `/etc/glassine/display.conf` | consumed | 1 | GlassineOS/shell spec 016 |
| The family name `Autograph` | consumed | 1 | GlassineOS/handwriting spec 003 |

## Device scope and risk

Device-neutral. No device risk: nothing flashes or touches boot, recovery or user data.

## Acceptance

- Host: each voice's E-ink values lie on the ladder; its Paper values are the Paper theme's.
- Host: the scheme follows the display description, and the E-ink scheme is the answer without one.
- Host: C and Python draw the sample sheet the same in both schemes and with both font choices.
- By eye (the user): each voice on a colour screen; the desktop in Autograph on both kinds of screen.

## Out of scope

- The Night scheme and the pens 2 and 3 for drawn programs.
- A second display of another kind on the same machine.

## Success criteria

- **SC-001**: No program picks a colour by the kind of screen itself.
- **SC-002**: On an e-ink device nothing changes with the Paper scheme's arrival.
