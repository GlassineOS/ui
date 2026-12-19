# Feature Specification: Drawing from Rust

**Feature Branch**: `rust-binding`
**Created**: 2026-12-19
**Status**: Draft
**Input**: The user: build Rust bindings for the drawing library, so programs written in Rust
draw in the voices with this repository, like the C and Python programs do.

## Context

Programs that draw themselves take their look from this repository: C programs through the C
library, GTK programs written in Python through the Python package (spec 001). The assistant
app (GlassineOS/assistant spec 002) and later programs are written in Rust. Decision 0015 says
a new program uses an existing form of Interleaf rather than a new one, so a Rust program needs
the same drawing in its own language, not a toolkit look of its own.

The Rust binding is a third way into the same drawing: it draws with the C library itself, so a
Rust program draws exactly what a C program draws, and every change of the voices reaches it
with no work in the binding.

## User scenarios

### Scenario 1 – A Rust program draws a card in the person's voice (Priority: P1)

**Given** a Rust program with a cairo surface, **When** it asks for the person's voice and draws
a card with a title, wrapped text, a rule and an icon, **Then** the result is the same, pixel for
pixel, as a C program drawing the same calls.

### Scenario 2 – Layout before paint (Priority: P1)

**Given** a card whose height depends on its text, **When** the program runs the layout pass and
then the paint pass, **Then** the layout pass draws nothing and returns the same sizes the paint
pass then uses.

### Scenario 3 – Sizes and the person's choices (Priority: P2)

**Given** an output with a known or unknown physical size and the person's size step, **When**
the program asks for the density, the factor and the metrics, **Then** it gets the same numbers
as the C and Python forms.

### Scenario 4 – A new voice value (Priority: P2)

**Given** a value added to the voice data and to the C API, **When** the binding is built again,
**Then** the value is there in Rust without a hand-written change, or the build says it is
missing.

## Requirements

- **FR-001**: The binding offers every function, type and constant of the C API of version 1:
  the voices and the scheme, the drawing calls, the underlays and decorations, device-pixel
  snapping, the size and density calls, the person's font, the metrics, and the content pacing
  calls.
- **FR-002**: It draws through the C library; it reimplements none of the drawing.
- **FR-003**: It has two layers: a raw layer that mirrors the C API one to one, and a safe layer
  for programs, with no unsafe code needed in a program that draws. The safe layer draws on a
  cairo context from the usual Rust cairo bindings, so it works with any toolkit or surface
  that gives one.
- **FR-004**: In the safe layer, a voice is an immutable view of the library's voice, its fields
  readable by the names of the voice data; colours keep the library's form (0xAARRGGBB, 0 =
  transparent). Text goes in and out as Rust strings. Calls that fill a buffer (file paths, an
  output's key) return a string or nothing. The layout and paint passes are two kinds of drawing
  context, so a program can't paint in the layout pass by mistake.
- **FR-005**: It states the C API version it was made for and refuses to build against a library
  of another major version.
- **FR-006**: It finds the library the way C programs do (its pkg-config name).
- **FR-007**: It is documented with an example program that draws a card of every voice to an
  image.

## Contracts

| Contract | Owned / consumed | Version | Spec location |
|---|---|---|---|
| Rust drawing API (crates, types, functions) | owned | 1, follows the C API's major version | this spec, README "Rust API" |
| C drawing API | consumed (this repository) | 1 | spec 001, README "C API" |
| Rust cairo bindings | consumed | the versions the crates pin | — |

## Device scope and risk

Device-neutral. No device risk: nothing flashes or touches boot, recovery or user data.

## Acceptance

Host level:

- the example draws a card of every voice in both schemes, and each image is identical to the C
  library drawing the same calls;
- the layout pass of a card leaves its surface untouched and gives the heights the paint pass
  uses;
- the size, density and metrics functions return the C values for a table of cases;
- the build fails against a library that declares another major API version;
- the safe layer's public functions need no unsafe code in the caller;
- `make check` builds and tests the binding where a Rust toolchain is present.

## Out of scope

- A widget toolkit, windows or input: the binding draws on a cairo context a program gets from
  elsewhere.
- Publishing the crates to a public crate registry.

## Success criteria

- **SC-001**: A Rust program draws a settings-style card in under 40 lines with no unsafe code.
- **SC-002**: Every image of the acceptance test is identical, pixel for pixel, to the C
  library's.
