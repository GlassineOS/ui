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
**When** the person taps a widget, drags it onto another widget's edge, drags the gap between two widgets, or taps
the controls in its tag and in the bar,
**Then** the same thing happens in both, and the selection, the tag, the grips in the gaps, the divider, the drop
marker, the bar and the message that it doesn't fit look the same in the voice (apart from the program's own words
and the size of its taps).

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

**Given** a person drags a widget, or the gap between two widgets,
**When** the pointer moves,
**Then** the layout doesn't move under the finger; only a marker shows where the widget would land, or a divider
shows where the gap would be with both widgets' weights, and the page changes once, when the finger lifts.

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
- **FR-011**: A tap on an item selects it (a tap elsewhere selects none). The selected item shows a heavy edge and a
  tag with its name and weight. Every gap between two neighbours of a row or a column shows a grip, selection or not.
- **FR-012**: The tag has one tap target, settings (the program's: the component only gives the control), and it has
  it only for an item that has options: the program says so for each item (the options callback of
  `ui_flex_marks`; without the callback no item has any). An item without options has a tag with its name and weight
  and no control. A weight is changed only by dragging a gap (FR-015); an item is moved only by dragging it (FR-014).
  There is no button for either.
- **FR-013**: The bar at the foot has Add (the program's: it makes the item, the component puts it into the tree
  next to the selected item, in the same row or column after it, or at the end of the root, and selects it),
  Remove (the selected item leaves the tree; a row or column left with one child gives way to it and an empty one
  goes; Remove is off with nothing selected), and Turned/Upright (preview the other orientation), then
  the program's own buttons, then a line saying what to do.
- **FR-014**: Dragging the selected item onto another item moves it to that item's nearest edge: beside it in the
  same row or column when that runs the way the edge asks, else in a new row or column in its place. While it
  is dragged a marker shows the edge; letting go over no item, or over itself, drops nothing.
- **FR-015**: The gap between two neighbouring children of a row or a column is the handle that resizes them,
  whichever pair of items, rows or columns they are, in a nested tree as in a flat one (the gap between the rows of
  a column resizes those rows). Its grab zone is 48 px wide centred on the gap, so it overlaps both neighbours'
  borders, and as long as the gap itself; it is active whether or not anything is selected, and it wins over the
  selected item's own drag where they overlap. Where two zones cross, the one whose centre line is nearer wins. The
  outer edges of the page are no gaps and are not draggable.
  A drag of a gap moves the split between exactly those two neighbours: their weights are redistributed, their sum
  kept, each between 1 and 9. The weights are shares of each other (the layout reads only their ratios), so the
  gap's weights and those of its siblings are first expressed with the same ratios on the scale that gives the
  pair the most positions (the siblings' weights are multiplied by one whole factor, none above 9; a pair whose
  weights add up to 10 has nine). The split snaps: it takes the position, among those the weights allow, at which
  the layout would put the divider nearest the pointer; a position the layout can't tell apart from the start
  (the neighbours already at their least, or a column that nothing in it grows) is the start, and a drag that ends
  there changes nothing. Nothing is applied before the finger lifts; then the pair's weights and, when the scale
  changed, their siblings' are set, once.
- **FR-016**: A movement of less than 24 px in both axes is no drag: no divider, no change, and the release is a tap
  (also when the press was in a gap's zone: the tap goes to what is under the finger).
- **FR-017**: There is no relayout of content while a drag is in progress: the layout and the tree stay as they are.
  A dragged item shows its marker; a dragged gap shows its divider, a heavy bar across the gap's extent, at the
  snapped position, and in each neighbour, where the tag shows the weight, its weight as it will be. The layout
  settles once, on release.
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
  the grips in the gaps, the divider of a gap being dragged, the drop marker, the empty page (a dashed field that asks to add), the message that it doesn't fit, the bar, a
  button (plain, primary, off, quiet; with or without an icon), and a bottom sheet's frame with its title, Close
  and lead. The program draws the widgets' content and the header, and the sheets' and dialogs' content.
- **FR-031**: Every control's tap target is given to the program in the layout pass, in the order drawn, with the
  operation it stands for and an argument. The sizes of the tag's button (a target of its pitch wide
  and the tag's height high) and of the bar's and the sheet's buttons come from the look and are the program's to
  set: the planner's are 36 × 38 and 40 high, Home's rule is 48 for all; the bar and the sheet follow. The gap's
  grab zone is the component's and is not a control: a program passes it the pointer's positions (FR-020).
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
- **FR-042**: A program that has a layout of its own and takes this one up keeps what it had: the same arrangement is
  laid out in the same places, and what it draws outside the arranging chrome is the pixels it drew.
- **FR-043**: There is no relayout while the person writes: the pen being down on a widget's content, and a short
  time after it lifts, hold the layout as it is; it settles once. This is the program's, since only it knows what is
  written (the planner's FR-046); the component's part is that no operation of arranging moves a widget except the
  one asked for, and that a drag changes the layout only on release (FR-017). The settle is also a guarantee of
  the component's tree: the places it gives for an unchanged tree and page are the same every time, so a program
  may keep the last ones.

## Contracts

| Contract | Owned / consumed | Version | Spec location |
|---|---|---|---|
| Fluid layout and arranging, C API (`glassine-ui-flex.h`, `GLASSINE_UI_FLEX_API`) | owned | 2 | this spec, README "Fluid layout and arranging" |
| Icon path drawing (`ui_icon_path`, part of the C drawing API) | owned | 1 (additive to C API 1) | spec 001, README "C API" |

## Device scope and risk

Device-neutral. No device risk: nothing flashes or touches boot, recovery or user data.

## Acceptance

- Host: the layout tests of the component: the three steps with weights, the least sizes kept and the shortfall said,
  a column narrower than its widest child, turned kinds, leftover space only to the growing.
- Host: every arranging operation on a tree (select, grow, turned kind, drop onto each edge, add, remove with the tree
  collapsing), the drag by hand (item, gap, short drag, marker once), the fit in both orientations, Done and Cancel.
- Host: the gap drag: the 48 px zones (both neighbours' sides, none outside, none at the page's edge) in a flat and in
  a nested tree and where two cross; the redistribution (sum kept, 1 to 9, the siblings' scale); the snapping steps
  and the divider's position equal to the boundary the layout gives after release; nothing in the tree or the layout
  changes during the drag; a gap that can't move changes nothing; a press in a zone that ends as a tap.
- Host: the chrome in each voice: the targets it gives in the order drawn, none in the paint pass, the selection's edge
  drawn, the grips, the divider and the weights in the neighbours, the tag's settings control present only for an item
  with options.
- Host: the planner's tests and its renders outside the arranging chrome (all voices, scales and text sizes) are identical
  before and after it uses the component.
- By eye (the user): arranging a page in Home and in the planner feels the same.

## Out of scope

- Home's and the planner's widgets, their settings and their storage.
- Dialogs and sheets other than the sheet's frame: their content is the program's.
- The pointer: a program feeds the component positions.

## Success criteria

- **SC-001**: The planner and Home arrange with the same code: neither has a copy of the layout, the arranging state or the chrome.
- **SC-002**: A program other than the planner uses the component with its own tree and no planner type.
