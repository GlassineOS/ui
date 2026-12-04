# Feature Specification: Fluid layout and arranging

**Feature Branch**: `spec-ui-fluid-layout`
**Created**: 2026-12-04
**Status**: Draft
**Input**: The planner's fluid grid and template editor (GlassineOS/planner spec 001, FR-041 to FR-048) and the approved Home boards
(designs/shell: home2.page, home2.arrange, home2.add, home2.widget.*), which arrange Home's page "like the planner's editor".

## Context

Two programs let a person lay out a page of widgets by hand: the planner (its templates) and Home (its pages).
Both promise the same thing: the widgets share the page without overlapping or shrinking below their least
size, and the person changes the arrangement with the same gestures and the same controls. A promise kept by two
copies of the code is kept only until one of them changes, so the layout and the arranging interaction are one
component of this repository, in the C library, built on the voices. A program supplies what is its own: the
widgets (what they draw, how large they want to be, their settings), where the arrangement is stored, and what
Done does with it.

## User scenarios

### Scenario 1 – The same page in both programs (Priority: P1)

**Given** a tree of rows and columns and the same widget sizes in the planner and in Home,
**When** each program lays it out on a page of the same size,
**Then** every widget has the same place and size in both.

### Scenario 2 – Arranging looks and works the same (Priority: P1)

**Given** a page being arranged in the planner and in Home, in any of the voices,
**When** the person taps a widget, drags it onto another widget's edge, drags its own edge, or taps the controls in
its tag and in the bar,
**Then** the same thing happens in both, and the selection, the tag, the drop marker, the bar and the message
that it doesn't fit look the same in the voice (apart from the program's own words and the size of its taps).

### Scenario 3 – Nothing is lost on Cancel (Priority: P1)

**Given** a person has changed an arrangement and not finished,
**When** they choose Cancel,
**Then** they are asked once before the changes are dropped; and when nothing was changed, Cancel closes at
once. Nothing changed in the stored arrangement until Done.

### Scenario 4 – It doesn't fit (Priority: P1)

**Given** an arrangement whose widgets can't all get their least size on the page, upright or turned,
**When** the person looks at it,
**Then** the page says by how much and in which orientation, and Done is refused until it fits.

### Scenario 5 – A drag is quiet (Priority: P2)

**Given** a person drags a widget or its edge,
**When** the pointer moves,
**Then** the layout doesn't move under the finger; only a marker shows where the widget would land, and the page
changes once, when the finger lifts.

### Scenario 6 – A program that is not a planner (Priority: P2)

**Given** a program with its own widgets and its own storage,
**When** it uses the component,
**Then** it needs no planner data and no planner code: it describes its tree, declares each widget's size, and
draws each widget's content.

## Requirements

**Layout**
- **FR-001**: An arrangement is a tree of rows and columns whose leaves are widgets (items). A row places its
  children side by side, a column one under the other, with a fixed gap between neighbours. A row or column may
  be the other kind when the screen is turned; the page follows the orientation of the screen.
- **FR-002**: Each item declares its size along each axis: the least it is given and what its content needs
  (at least the least). A row or column's least and need along its axis are the sums of its children's plus the
  gaps, across it the largest of its children's.
- **FR-003**: Space along each axis is shared in three steps: every child gets its least; then the children grow
  towards what they need, by weight (a child's weight is 1 when not set; the sharing repeats while space and
  unmet need remain); then what is left goes to the children that take it: across a row every child, down a
  column those that hold an item or a part that is marked to grow.
- **FR-004**: Every item gets at least its least size. When the page can't give that, the layout says so and by how
  much: the shortfall is the largest of the shortfalls of any row or column and of the root against its widest
  or highest child's least. The places given are whole pixels.
- **FR-005**: The layout reads the tree only through the program's description of it and the sizes the program
  declares; it holds no state and draws nothing.
- **FR-006**: A layout holds at most 32 items; a row or column at most the program's limit (8 for the plain tree).

**Arranging**
- **FR-010**: Arranging works on a copy of the tree; the program's stored arrangement is changed only by Done.
- **FR-011**: A tap on an item selects it (a tap elsewhere selects none). The selected item shows a heavy edge, bars on
  its right, lower and left edges, and a tag with its name and weight.
- **FR-012**: The tag has a tap target for each of: before (the item swaps with its neighbour ahead), after,
  less and more (the item's weight by one, 1 to 9; no change at either end), and settings (the program's: the
  component only gives the control).
- **FR-013**: The bar at the foot has Add (the program's: it makes the item, the component puts it into the tree
  next to the selected item, in the same row or column after it, or at the end of the root, and selects it),
  Remove (the selected item leaves the tree; a row or column left with one child gives way to it and an empty one
  goes; Remove is off with nothing selected), and Turned/Upright (preview the other orientation), then
  the program's own buttons, then a line saying what to do.
- **FR-014**: Dragging the selected item onto another item moves it to that item's nearest edge: beside it in the
  same row or column when that runs the way the edge asks, else in a new row or column in its place. While it
  is dragged a marker shows the edge; letting go over no item, or over itself, drops nothing.
- **FR-015**: A drag starts on the selected item or just past it and is an edge drag when it starts within 14 px of its
  right or lower border: the weight changes by one step per 60 px along the longer axis of the drag, applied
  when the finger lifts (a step never takes the weight outside 1 to 9).
- **FR-016**: A movement of less than 24 px in both axes is no drag: no marker, no change, and the release is a tap.
- **FR-017**: There is no relayout while a drag is in progress except the marker; the layout settles once, on release.
- **FR-018**: An item can be set to take leftover space, and a row or column to be the other kind when the screen
  is turned.
- **FR-019**: Done is refused while the arrangement doesn't fit (FR-004) in the shown orientation or in the other;
  the page says by how much and, when it is the other orientation, so. Cancel closes at once when nothing was
  changed since opening, else it is to be asked first (the program shows the question; Discard closes, Keep
  editing returns); a second Cancel while asked closes.
- **FR-020**: Every operation is a function of the arranging state and the tree, so a program's tests drive it
  without a screen. The component takes the pointer's positions and returns what to do: it reads no input.

**Chrome**
- **FR-030**: The component draws the arranging chrome in each voice: the others' dashed edges, the selection, its tag,
  the drop marker, the empty page (a dashed field that asks to add), the message that it doesn't fit, the bar, a
  button (plain, primary, off, quiet; with or without an icon), and a bottom sheet's frame with its title, Close
  and lead. The program draws the widgets' content and the header, and the sheets' and dialogs' content.
- **FR-031**: Every control's tap target is given to the program in the layout pass, in the order drawn, with the
  operation it stands for and an argument. The sizes of the tag's buttons (each is a target of its pitch wide
  and the tag's height high) and of the bar's and the sheet's buttons come from the look and are the program's to
  set: the planner's are 36 × 38 and 40 high, Home's rule is 48 for all; the bar and the sheet follow.
- **FR-032**: A program supplies its words (the buttons' labels, the line at the foot, the empty page, the message)
  and the name of each item for its tag; the defaults are the planner's.
- **FR-033**: At a fractional scale the chrome's boxes and rules lie on whole device pixels, like the library's other
  drawing.
- **FR-034**: The component never animates or redraws by itself; a drawing call draws once.

**Contract and use**
- **FR-040**: The component is offered in the C library, with its own contract version, and is usable from a program
  that has no other use of the library's drawing beyond the voices.
- **FR-041**: A program says how its tree is read and changed (a node's kind, weight, children, and how each is set
  and a child put in or taken out) and the sizes its widgets declare; the tree and the widgets stay the program's. A
  plain tree is offered for programs that keep nothing of their own in a node.
- **FR-042**: A program that has a layout and an arranging of its own and takes this one up keeps what it drew and
  did: the same arrangement is laid out in the same places and is arranged by the same gestures, and what it draws
  of the chrome is the pixels it drew.
- **FR-043**: There is no relayout while the person writes: the pen being down on a widget's content, and a short
  time after it lifts, hold the layout as it is; it settles once. This is the program's, since only it knows what is
  written (the planner's FR-046); the component's part is that no operation of arranging moves a widget except the
  one asked for, and that a drag changes the layout only on release (FR-017). The settle is also a guarantee of
  the component's tree: the places it gives for an unchanged tree and page are the same every time, so a program
  may keep the last ones.

## Contracts

| Contract | Owned / consumed | Version | Spec location |
|---|---|---|---|
| Fluid layout and arranging, C API (`glassine-ui-flex.h`, `GLASSINE_UI_FLEX_API`) | owned | 1 | this spec, README "Fluid layout and arranging" |
| Icon path drawing (`ui_icon_path`, part of the C drawing API) | owned | 1 (additive to C API 1) | spec 001, README "C API" |

## Device scope and risk

Device-neutral. No device risk: nothing flashes or touches boot, recovery or user data.

## Acceptance

- Host: the layout tests of the component: the three steps with weights, the least sizes kept and the shortfall said,
  a column narrower than its widest child, turned kinds, leftover space only to the growing.
- Host: every arranging operation on a tree (select, move, weight steps and their ends, grow, turned kind, drop onto each
  edge, add, remove with the tree collapsing), the drag by hand (item, edge, short drag, marker once), the fit in both
  orientations, Done and Cancel.
- Host: the chrome in each voice: the targets it gives in the order drawn, none in the paint pass, the selection's edge drawn.
- Host: the planner's tests and its renders (all voices, scales and text sizes) are identical before and after it uses the
  component.
- By eye (the user): arranging a page in Home and in the planner feels the same.

## Out of scope

- Home's and the planner's widgets, their settings and their storage.
- Dialogs and sheets other than the sheet's frame: their content is the program's.
- The pointer: a program feeds the component positions.

## Success criteria

- **SC-001**: The planner and Home arrange with the same code: neither has a copy of the layout, the arranging state or the chrome.
- **SC-002**: A program other than the planner uses the component with its own tree and no planner type.
