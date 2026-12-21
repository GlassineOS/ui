# Feature Specification: The Python package for GTK 4 programs

**Feature Branch**: `gtk4-python`
**Created**: 2026-12-19
**Status**: Draft
**Input**: The owner: programs that draw themselves in one window must draw pixel-exact at
the fractional display scales the session uses (Interface size 80 % gives 1.608333). A GTK 3
program draws at the next whole scale and the compositor shrinks the picture, which blurs ink
and text. GTK 4 reports the fractional scale and draws on its pixels. The Settings app and the
handwriting app move to GTK 4; this feature is what they take from this package.

## Context

The package serves GTK 3 programs through the session's GTK module (`glassine-ink`, shell
spec 003): the module tells the compositor where a canvas is (`glassine_ink_v1.set_areas`)
and what a repaint is (`set_content`). GTK 4 has no modules, so a GTK 4 program says both
itself, through the same Wayland protocol, with the same rules.

## User scenarios

### Scenario 1 – The drawing works under either toolkit (Priority: P1)

**Given** a program with GTK 3 or GTK 4, or none (a render to a file),
**When** it draws with `paint` (text, shapes, icons),
**Then** the drawing is the same pixels; icons come from the icon theme of whichever toolkit
the program has loaded, and a program without a display still renders.

### Scenario 2 – A canvas says where the pen draws (Priority: P1)

**Given** a GTK 4 window with a drawing widget the program registers as an ink area,
**When** the window is shown, resized, or the widget moves or is hidden,
**Then** the compositor's ink area of the window is exactly the visible part of that widget
(clipped by the widgets around it), sent once per relayout and only when it changed; a window
that has shown a canvas and now shows none has an empty area; with several registered widgets
the area is their union.

### Scenario 3 – A repaint is named as the module names it (Priority: P1)

**Given** a GTK 4 window of a program that draws itself,
**When** the person taps and the program answers with a new picture,
**Then** the first repaint within 150 ms of the end of the tap's handling is a page; a repaint
after a finger, the pen or the pointer moved 8 px or more while down is motion; every other
repaint, and the one after the drag ends, says nothing. A program can name the next repaint
itself ("page", "motion", "none") with `content.say`.

### Scenario 4 – Anywhere else nothing happens (Priority: P1)

**Given** a compositor without `glassine_ink_manager_v1` (stock sway, X11, no display),
**When** a program asks for ink areas or content hints,
**Then** the calls do nothing and raise nothing; a compositor whose protocol is older than
version 4 gets no content hints.

## Requirements

- **FR-001**: `glassine_ui.paint` loads without choosing a GTK version; icons use the Gtk
  already loaded (3 or 4), else GTK 4, else GTK 3.
- **FR-002**: `glassine_ui.ink` speaks `glassine_ink_v1` on the toolkit's own Wayland
  connection with a private event queue (the toolkit's dispatching never sees its objects),
  with python3's standard library and libwayland-client alone; it binds the manager at
  version 4 or the compositor's lower one.
- **FR-003**: `ink.Areas(window)` takes widgets (`add`, `remove`) and keeps the window's areas as
  in Scenario 2; areas are in surface coordinates (the window's decoration offset included).
  Updates follow the frame clock's layout phase and never wake the clock by themselves.
- **FR-004**: `content.Hints(window)` names repaints as in Scenario 3, and sends
  `set_content` before the frame's commit.
- **FR-005**: The ink object of a window is destroyed when the window is unmapped and made
  again when it is mapped.
- **FR-006**: `GLASSINE_INK_LOG=1` logs every region and content kind sent, in the module's words
  (`glassine-ink: areas "TITLE" X,Y,W,H ...`, `glassine-ink: content KIND "TITLE"`).
- **FR-007**: A program that is GTK 3 keeps working unchanged (the module serves it).

## Acceptance

Host tests: the protocol client against a fake compositor that decodes the requests it
receives (names, arguments, versions, destructors); the area arithmetic and the hint rules
without a compositor; `paint` under both toolkits where installed.
