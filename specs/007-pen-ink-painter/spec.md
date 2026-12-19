# Feature Specification: The person's pen ink on the page

**Feature Branch**: `pen-defaults`
**Status**: Draft
**Input**: The user: the panel daemon previews the pen stroke in the ink chosen in Settings, but
when an app draws the finished stroke it turns into generic ink of one width. The finished stroke
must carry the same look.

## Context

On an e-ink panel the panel daemon draws a pen stroke itself, at once, in the person's chosen
ink (GlassineOS/shell spec 023: pen, brush, charcoal, calligraphy, with a width and a few
settings each). When the pen pauses, the app draws the stroke it received; apps that draw a stroke
as a line of one width lose the look. This library gives every program that draws the person's
strokes one painter for it.

## User scenarios

### Scenario 1 – The finished stroke looks like the preview (Priority: P1)

**Given** a program that draws the strokes a pen made, and a pen choice in `eink.conf`,
**When** it draws a finished stroke with the library,
**Then** the stroke has the width, the taper, the grain or the nib of the chosen ink, and the
same size in millimetres as the preview, on any canvas density.

### Scenario 2 – Nothing chosen, nothing changes (Priority: P1)

**Given** no pen choice (no `@pen=` line, or `@pen=default`), or no `eink.conf`,
**When** a program asks for the style,
**Then** it gets none, and draws as it did.

### Scenario 3 – A stroke still being written (Priority: P1)

**When** the end of a stroke is not known (the pen is down),
**Then** the stroke is drawn without the end taper and is drawn again with it when the pen lifts.

### Scenario 4 – The points are the program's (Priority: P1)

**When** a program paints strokes with the library,
**Then** the points it holds (position, pressure, time, tilt) are the same afterwards: the
library only reads them. Display only.

## Requirements

- **FR-001**: The style is read from the global lines of `eink.conf` exactly as the panel daemon reads them: lines that
  start with `@`, whole-word keys `pen`, `pen_width`, `pen_soft`, `pen_density`, `pen_nib`, `pen_angle`, the last one
  winning, values clamped to the daemon's ranges, a word that is no number ignored.
- **FR-002**: Every size is the daemon's: the dab diameters from the width (millimetres) times the canvas's
  pixels per millimetre, a brush's taper of two and a half widths with a tenth of the size at the point, charcoal's
  mask of full-ink specks (the same bytes as the daemon's), a nib's ellipse at its slope on the page.
- **FR-003**: A dab never adds to the ink of the dab before it, and nothing is painted grey where the daemon paints
  full ink.
- **FR-003a**: Every pixel the painter sets is ink or paper (no antialiased grey, as the daemon's preview), also on a
  canvas at a GTK scale above 1 (strokes are drawn at the device's pixels, not enlarged).
- **FR-004**: The painter draws a page of two hundred finished strokes again in a fraction of a second: a finished
  stroke is drawn once and reused until its points or the style change.
- **FR-005**: The library works with python3 and pycairo only, and without a style it does nothing.

## Success criteria

- **SC-001**: A host test compares the library's widths along a brush stroke, charcoal's body ink at three densities and
  charcoal's mask with the figures of the panel daemon's own test, and shows that painting leaves the points unchanged.
