# GlassineOS/ui

The look of GlassineOS in one place: the Interleaf design system, the four voices (White, Editorial,
Stationery, Scrapbook) as data, and the drawing code built on them, for every program that draws itself (the
shell's bar and panels, Settings, the first-run setup, Home).

- **Interleaf:** `interleaf/`, the design system's only source: the tokens, the guidelines and the
  components. Its web form (`web/`: the CSS variables of every theme and the component styles) and
  the voices' scheme tokens are generated from it (`tools/gen-interleaf`); `make check` fails when
  they are out of date.
- **Voice data:** `voices/voices.json`: the voices' two schemes, greys for e-ink and colours for a colour
  screen (generated from Interleaf's E-ink and Paper themes), and the drawn programs' own values (kept here by hand). The C table and the Python module are
  generated from it (`tools/gen-voices`); `make check` fails when they are out of date. The GTK themes and the on-screen keyboard's look,
  for the programs that do not draw with this repository, are generated from it too
  (`tools/gen-apps`, into GlassineOS/shell's `rootfs/`; the shell's `make check` fails when its
  copy is out of date).
- **C library:** `libglassine-ui` (pkg-config `glassine-ui`): cairo + pango + librsvg drawing in the
  voices (boxes, rules, text, icons), for native programs such as the shell and Home.
- **Python package:** `glassine_ui` (`voices`, `paint`): the same for the GTK/cairo programs, such as
  Settings and the first-run setup.

GlassineOS is a hobby project, written largely with AI coding agents and not reviewed by experts.
Verified so far: the host tests below. Nothing has been checked on hardware from this repository yet.

## Build and test

```
make                     # out/libglassine-ui.so, out/glassine-ui.pc
make install             # PREFIX=/usr/local DESTDIR= PYTHONDIR=<site-packages under PREFIX>
make check               # generated forms current, the library, the tests
make check-forms         # the tokens, the voice data and their generated forms only (python3, seconds)
make check-lib           # the library build and its tests (the sample sheet takes most of the time)
make check-boards        # the design-board tools under node (no browser)
make check-rust          # the Rust binding (see "Rust API"; needs cargo and network for the crates)
make designs-check       # every design under designs/ (Chromium; see "Boards")
make contrast-check      # the contrast check of every component (Chromium; see "Contrast check")
make contrast-test       # its self-test and the known failures it must catch (Chromium)
make generate            # write the generated forms (tools/gen-interleaf, then tools/gen-voices)
make reference           # the Interleaf reference in out/reference/ (see "Reference")
make serve-reference     # build it and serve it on http://127.0.0.1:8000/
make site                # the published site: the reference and the design boards (see "Published boards")
make references          # rendered images against their references (Chromium; see "References")
make references-update   # write them after an intended change: tools/in-alpine make references-update
```

Needs cairo, pango, librsvg, glib (dev), python3, PyGObject (Gtk 3 or Gtk 4, Pango), pycairo, and node 24 or later
(the board tests); `cargo` and `rust` for the Rust binding (`make check` skips it, with a message, where there is no `cargo`). CI runs `make check` in `alpine:3.24` (`.github/workflows/build.yml` lists the packages).

CI runs `make check` on main. On a pull request, `tools/ci-scope` reads the changed paths: when
none of them can reach the library (`src/`, `python/`, `voices/`, the build files, the library
tests), it runs `make check-forms` alone. A token change that reaches the library rewrites
`voices/voices.json`, so it always gets the full run. The boards job runs `make check-boards`,
`make boards-check`, `make designs-check` and `make references` on every change, in Alpine with the
pinned Chromium and without network; when it fails, the reports and the images of the differences are
uploaded as the `references` artifact. On a pull request that changes files under `designs/`, it also
renders the boards changed and keeps the images as the `design-shots` artifact (never in the repository). The contrast job runs `make contrast-check contrast-test` (its report,
`out/contrast.json`, is kept as the run's artifact).

`make check` runs:

- `tools/gen-interleaf --check`: the voices' scheme in `voices/voices.json` and the web form match
  the tokens.
- `tools/gen-voices --check`: the generated C table, `glassine-ui-scheme.h` and the Python module
  match the data, and the C icon map matches `glassine_ui.paint.ICONS`.
- `tools/ladder --check`: spec 002 FR-021: every E-ink colour is one of the 16 ladder greys and no
  style that applies on e-ink has a gradient or a blur (see "Interleaf", "The ladder").
- `test/test_ladder.py`: the ladder's mapping rule, and a known failure of each kind (a token, a
  shadow, a shared or voice style, the voice data, a GTK rule, a keyboard colour) refused.
- `test/test_voices.py`: sections, the fallback to White, a changed value (and a changed scheme token)
  reaching every form, `tools/gen-apps` (into a temporary tree).
- `test/test_interleaf.py`: aliases and theme fallbacks, the voices' scheme from the E-ink themes, a
  changed token reaching the voices' scheme and the web form, the stale-form check, the 36
  combinations and the variables the component styles read, the coverage check.
- `test/test_reference.py`: the reference builds (twice, the same), every token, type style,
  family and component appears, every preview loads the web form, the picker offers all 36
  combinations, every link and source resolves. No browser.
- `test/test_size.py`: the interface size in Python (see "Interface size"): the factor, the files, the
  text size and the minimums, against `test/size-vectors.json`. python3 alone.
- `test/ci-scope.sh`: which changed paths `tools/ci-scope` sends to the library checks.
- `test/test_paint.py`: the Python drawing API call by call.
- `test/test_ink.py`: the `glassine_ink_v1` client against a fake compositor; `test/test_gtk4.py`: the GTK 4 repaint rules, icons under both toolkits, the area arithmetic on a window (skipped without a display).
- `test/test_content.py`: what importing the package asks of the session's GTK module, and `content.say`.
- `test/test_penstyle.py`: `glassine_ui.penstyle`: the `eink.conf` keys, the daemon's widths, taper and charcoal mask, and that painting leaves the points alone.
- `test/c-api.sh`: a separate program built with `pkg-config glassine-ui` against an installed copy.
- `test/pc-prefix.sh`: the installed `.pc` names the prefix it was installed with.
- `test/contrast/*.test.js` (node): the contrast check's arithmetic (WCAG ratios and targets, the
  PNG decoder, the worst colour beneath, the focus-ring measure). See "Contrast check".
- `test/boards/*.test.js` (node): the board reader (holes, attributes, props, the subset checks, the
  renderer without a DOM), the preview server and the import tool (see "Boards"), and the
  reference checks without a browser: PNG, the comparison, the store and the report (see
  "References").
- `test/sheet.sh`: the sample sheet (every box, rule, text style, ornament and an icon in the four voices) drawn
  by the C library and by the Python module, compared cell by cell in every colour channel (one grey
  step = 255/15). The known differences are listed in `test/compare.py` with their cause (see "Where C
  and Python differ"), each bounded: a shape by how many pixels may differ, text by a mask (the
  differences within its ink, the same darkest grey, ink within 3x). So FR-012's one grey step holds
  for the cells not listed; the listed ones are held to these bounds, and
  `test/compare-selftest.py` checks that a regression in one fails.
- `test/size.sh`: the interface size on the built library. `test/test_size.py` again, now through the
  C library too (`test/size-cli.c`): the same vectors and cases, and what one writes the other reads.
  The sample sheet with the metrics of Default on a display of 8.943 px/mm, byte for byte the sheet
  without metrics. The sample sheet at the factors 0.8, 1.6, 1.8 and 2.4 (`test/scale.py`): rules of
  whole device pixels, box edges on the pixel grid, text grown by the text size. It keeps the list of
  the elements that reach a minimum in `out/test/size-minimums-{c,python}.txt`.

## Interleaf

Contract: Interleaf tokens, version 1 (`"version": 1` in `interleaf/tokens.json`).

Interleaf is the design system of GlassineOS: four voices (White, Editorial, Stationery, Scrapbook), each in
three schemes (Paper, Night, E-ink), with three pens. `interleaf/` holds it:

| Path | What |
|---|---|
| `interleaf/tokens.json` | the tokens: `color` (the themes and a value per theme), `type` (families, type styles per voice), `spacing`, `radius`, `shadow` (a value per theme), `layout`, `stroke`; each with its `usage` |
| `interleaf/motifs.json` | the drawings of the underlays and decorations, and which request each voice answers with which (see "Ornaments") |
| `interleaf/README.md` | the guidelines: the three layers, themes, colour rules, accessibility targets, type, edges |
| `interleaf/components/bundle.css` | the component styles (`.il-*`); they read the tokens' variables and the voice from the theme id's prefix |
| `interleaf/fonts/` | the text fonts, vendored (woff2, `fonts.css`, each licence; see "Fonts") |
| `interleaf/components/NAME/` | a component's guidelines (`README.md`; `Cover` has none yet) and live preview (`preview.html`, its first line the card marker `@dsCard`: group, height, subtitle) |

A theme is a voice and a scheme: `white-paper`, `white-night`, `editorial-paper`, `editorial-night`,
`stationery-paper`, `stationery-night`, `scrapbook-paper`, `scrapbook-night`, `eink` (White and
Editorial), `stationery-eink` and `scrapbook-eink`. A token's
value is one value for every theme, or one per theme (which values a theme must have: below). A
value `{name}` is an alias of another token in the same theme.

The voices' scheme (`voices/voices.json`, section `scheme`) is generated from the E-ink themes:
White and Editorial from `eink`, Stationery from `stationery-eink`, Scrapbook from `scrapbook-eink`, with every alias resolved and
shadow lists joined by `,` alone. Its keys are fixed (`SCHEME_COLOURS`, `SCHEME_SHADOWS` in
`tools/gen-interleaf`); a key without a value in the voice's E-ink theme (or `eink`, its fallback)
is an error, never the Paper value.

Changing a token: edit `interleaf/tokens.json`, run `make generate`, commit the tokens and the
generated files together.

A theme without a value of its own takes only its fallback's (`stationery-eink` and `scrapbook-eink` take `eink`'s),
never the first theme's. Every colour token has a value in every theme. A shadow token needs a value
only in the themes whose component styles read it: White reads `keycap`, Editorial `offset` and
`passe-partout`, Stationery `card-stack` and `sheet-stack`, Scrapbook none. `tools/gen-interleaf` works this out from
`bundle.css` (a rule under `[data-theme^="VOICE"]` or `[data-theme="THEME"]` replaces the same
property of the same selector without it) and fails on a value that is missing.

### Ornaments

A page asks for a use and a size, never for a picture (spec 005). `interleaf/motifs.json` has, per voice,
the list of drawings that answer each request: `accent` (`small`, `medium`, `large`), `fastener`, `divider`
and `underlay` (`corner`, `centre`, `pattern`). An empty list declines. A request's pick chooses from the
list, modulo its length (at most 12). Adding a drawing to a list changes no page and no program.

A drawing has its `size` (a fastener 120 x 44, an underlay square, an accent any shape) and its layers: path
data (`d`: M, L, C and Z, absolute) filled, or with `stroke` drawn that wide, in a colour role. The roles
are the tokens `decor-back`, `decor-fill`, `decor-fill-2`, `decor-line` (drawn in that order) and
`decor-rule` (the divider); `colours` gives a role of the drawing one of the hues `decor-rose`, `-sun`,
`-leaf`, `-sky`, `-clay`, `-plum`, `-light`, or a divider the pen `accent-2` or `accent-3`. A divider is an
`ornament` between a `start` and an `end`, each cut off at the column's end (`"repeat": false`:
stretched). An underlay shows a drawing's areas in the token `underlay` with its lines cut out;
`underlay` on a layer changes that (`area`: a line it draws, `none`: an area it leaves out).

`make generate` makes the web form's rules (one per drawing, its selectors the requests it answers), the C
table and the Python data from it, and fails on a request without a list, an unknown drawing and a
drawing nothing shows. `test/test_interleaf.py` measures every text colour of paper on the underlay's
tone in every theme.

### The pencil

Scrapbook's edges and rules are drawn by hand: `python/glassine_ui/_hand.py` (and the same in
`src/glassine-ui-hand.c`) turns a box or a rule into one line that drifts and thickens. The
line comes from a seed made of the box's size and its place across, so it is the same each time it is
drawn, and a list that scrolls keeps its lines. A line is worked out once and kept, in both. Python programs
draw it with the library (`python/glassine_ui/_pencil.py` finds `libglassine-ui.so.1`, or the file that
`GLASSINE_UI_LIB` names) and without it from Python: the same pixels, held by `test/test_pencil.py`, whose
`--time` says what each costs. `tools/gen-interleaf` draws the web form's `--pencil-*`
pictures with it; the component styles slice them with `border-image`.

### The ladder

On e-ink every colour is exactly one of the 16 ladder greys (`#000000`, `#111111` … `#ffffff`) and no
style uses a gradient or a blur (spec 002 FR-021). `tools/ladder --check` (in `make check`) holds the
E-ink themes' tokens, the declarations of `bundle.css` that apply in an E-ink theme (the same cascade
as above: a rule under `[data-theme="stationery-eink"]` replaces the same property of the same
selector without it; the E-ink rules sit at the end of the file) and the voice data to it. A value
that waits for a design decision can be listed in its `PENDING` with its reason (none is now); it
prints them on every run and fails when one is no longer there.

The panel shows a grey at the level of its top nibble after the desktop's grey curve (gamma 1.8 by
default), so a grey off the ladder goes to the ladder grey on the same panel level (the voice's ink
where the ink is on it), or the nearest level (of two equally near, the higher) where no ladder grey
has it: `tools/ladder --map HEX`, `tools/ladder --map-apps` (the `apps` section; a translucent
keyboard colour first over the key face it is drawn on). The curve is `epd_grey_luma_lut`'s; the
desktop's default grey mode is luminance (`epd_grey_lum_lut`, `grey_lum = 1`), which gives the same
level for all 256 neutral greys. The gamma can be changed at runtime (`gamma=`, `eink.conf`) and the
ladder holds only at 1.8; `test/test_ladder.py` pins it.

## Web form

Contract: web form, version 1.

`web/` holds the generated web form, for pages that look like GlassineOS (the documentation site,
the hub, the design boards):

| File | What |
|---|---|
| `web/tokens.css` | the tokens as CSS custom properties: colours and shadows per theme, the pen selection, then spacing, radius, layout, stroke, the greys and the font families (`--font-plex`, ...) on `:root`, and a class per type style (`.il-type-display`, `.il-type-ed-body`, ...) |
| `web/bundle.css` | the component styles, as `interleaf/components/bundle.css` |
| `web/combinations.json` | the 36 combinations: `voice`, `scheme`, `pen` and the `attributes` that select each |
| `web/fonts/` | the fonts, as `interleaf/fonts/` (`fonts.css`, the woff2 files, their licences) |

Load `tokens.css`, then `bundle.css`. Two attributes choose the look:

- `data-theme`: the voice and scheme. Paper and Night are the tokens' theme ids
  (`white-paper`, ..., `scrapbook-night`). E-ink is `white-eink`, `editorial-eink`,
  `stationery-eink` and `scrapbook-eink`: White and Editorial share the tokens' `eink` theme (`eink` itself is White), and
  the component styles take the voice from the id's prefix.
- `data-pen`: `1` (or no attribute: the house pen), `2` or `3`: `accent` and `highlight` become
  `accent-N` and `highlight-N`, and the tokens that alias them (`pen`, `wax`, `focus`, ...) follow.
  It goes on the element that has `data-theme` (or on `<html>`, for the page's default theme), not on
  an ancestor of it: a pen is not inherited, so a `data-theme` element without its own `data-pen` has
  pen 1, and a nested `data-theme` element with `data-pen="1|2|3"` has that pen whatever its
  ancestors have. A `data-pen` on an element with no `data-theme` does nothing. On e-ink the three
  pens are the same greys.

`bundle.css` also sets, per voice, the variables its components are built from, and a page can use
them for its own parts so that they follow the voice: type (`--v-text`, `--v-body`, `--v-head`,
`--v-lh`, `--v-h1`, `--v-h1-w`, `--v-h1-ls`, `--v-h1-style`, `--v-h2`, `--v-h2-w`, `--v-h2-ls`,
`--v-h2-variant`, `--v-h2-pad`, `--v-h2-rule`, `--v-label`, `--v-label-size`, `--v-label-w`,
`--v-label-ls`, `--v-label-case`, `--v-label-variant`, `--v-label-color`, `--v-note`, `--v-note-size`,
`--v-note-style`, `--v-note-tilt`), surfaces and edges (`--v-desk`, `--v-bar-bg`, `--v-bar-fg`,
`--v-bar-rule`, `--v-card-edge`, `--v-card-radius`, `--v-ui-edge`, `--v-ui-radius`, `--v-title-rule`,
`--v-row-rule`, `--v-table-head`, `--v-num-color`) and links (`--v-link-bg`, `--v-link-deco`,
`--v-link-deco-color`). They are part of this contract: renaming or removing one is a new version.

Without either attribute a page gets `white-paper` and pen 1. The fonts come with it: `bundle.css`
imports `web/fonts/fonts.css` (one `@font-face` per file), so a page that loads the web form loads
nothing from another site. Serve `web/` as a whole.

### Fonts

`interleaf/fonts/` holds the text fonts the component styles use, as woff2, each family with its
licence (`OFL.txt`, SIL Open Font License 1.1): IBM Plex Sans and IBM Plex Mono (White), Source Serif
4 (Editorial), EB Garamond (Stationery), Shantell Sans (Scrapbook), Kalam (White's hand). `tools/fetch-fonts` writes them.

- **IBM Plex** reserves the font name "Plex", and the OFL forbids that name on a modified version, so
  these files are IBM's web builds, byte for byte: `fonts/complete/woff2/` of the npm releases
  `@ibm/plex-sans` 1.1.0 and `@ibm/plex-mono` 2.5.0, with the licence from the same release, each
  checked by sha256. They are never cut or converted; `make check-forms` compares them with the
  release's checksums.
- **The others** have no reserved name. They come from a pinned google/fonts commit (checked by
  sha256), cut to what the styles use: the weights and styles (variable fonts to that weight range),
  the Latin letters with their extensions, punctuation, arrows and symbols, and every OpenType feature
  (small caps). `tools/fetch-fonts` refuses to cut a family whose licence reserves a name.

The output is the same on every run. Characters a font lacks come from the system's fallback fonts.
`tools/gen-interleaf` copies the folder to `web/fonts/`, and `make check-forms` fails when the copy
differs.

Changing the fonts: edit the list in `tools/fetch-fonts`, run `tools/in-alpine tools/fetch-fonts`
(fontTools and brotli are in that image) and `make generate`, then regenerate the references
(README "References").

### Reference

`tools/gen-reference` builds a browsable reference of Interleaf from this repository (spec 002
FR-030, FR-031): the guidelines, every token (usage, the value in each theme, a swatch or sample),
every component with its guidelines and a live preview, and a voice, scheme and pen picker that
offers the combinations of `web/combinations.json` and sets them on the page and in every preview.
It is styled with the web form itself and needs python3 alone.

```
make reference           # write out/reference/ (open out/reference/index.html, or:)
make serve-reference     # serve it on 127.0.0.1:8000 (REFERENCE_HOST=, REFERENCE_PORT=)
```

The picker remembers the choice in the browser; `?voice=editorial&scheme=eink&pen=2` on any page
picks one. Every link is relative, so the same files work from disk, the local server and a
sub-path. `.github/workflows/reference.yml` builds it with the design boards (`make site`, see
"Published boards") on every push to main and publishes it to GitHub Pages
(https://glassineos.github.io/ui/ once Pages uses GitHub Actions as its source).

## Contrast check

Spec 002 FR-020. `tools/contrast` (or `make contrast-check`, in Alpine: `tools/in-alpine make
contrast-check`) renders every component preview of `interleaf/components/` with the web form, in
all 36 combinations of `web/combinations.json`, at desktop (1280px) and phone (390px) width, in
headless Chromium, and measures it against the guidelines' targets (WCAG 2.2 AA):

- **Text**, 4.5:1 (3:1 at 24px, or 18.66px at weight 700): every visible text node, and the text the
  styles generate (`::before` and `::after` content such as the section numerals, list markers,
  `::first-letter`, placeholders). The text's colour is its computed colour (alpha and opacity
  included). The colour beneath is read from a render with all text and text decorations made
  transparent, over the box of the text's glyphs; of its darkest and lightest pixel the one with
  the lower ratio counts. So patterns, highlighter bands, tabs and images count with their worst
  colour. Text is read 2px inside the edges of every ancestor whose `overflow` is not `visible`,
  scrolling or not, so a frame's keyline does not count as beneath the letters cut off at it; what
  is left of a text under 2px wide or high there is not measured.
- **Focus rings**, 3:1: every link, button, field and summary is rendered with `:focus` and
  `:focus-visible` forced (CDP), and `:focus-within` on its ancestors, and without. Each pixel that
  changes has the ratio of its focused to its unfocused colour; the ring's ratio is the best one
  that as many pixels reach as a 1px line around the element has. A ring in the colour of what it
  covers measures 1:1, and a neighbour lying under part of a 2px ring does not hide it. The changed
  pixels are pooled: every pixel within 40px of the element that focus changes counts, the ring,
  its offset, a halo, a fill or a text colour alike. So a passing ring means that focus changes
  enough pixels by 3:1, not that a drawn ring does.
- **States**: default; hover (forced) and focus on every interactive element, in every pen; text
  inside an `aria-current` element is reported as `current`; every closed `<details>` is opened
  (`open`).
- **Disabled controls** (`:disabled`, `aria-disabled="true"`, the `dim` token) are exempt from WCAG:
  their cases are `info`, never failures.
- **E-ink** is measured on the token values as rendered; how the display engine turns them into
  panel levels is not part of the check.
- Requests that leave the local server are blocked; the web form's fonts are local.

The report (`--json FILE`) has one case per measurement: `result` (`pass`, `fail`, `open`, `info`),
`ratio`, `target`, `fg` and `bg` (the worst pair), `kind` (`text`, `generated`, `focus-ring`),
`pseudo`, `element`, `text`, `control` (the hovered or focused element), `state`, `component`,
`voice`, `scheme`, `pen`, `theme`, `width`. A short summary groups the failures. Options narrow the
run: `--component NAME`, `--theme ID|VOICE|SCHEME`, `--width desktop|phone`, `--jobs N`.

Known open failures on main are listed in `test/contrast/open.json`, each with its measurement and a
proposed fix: they are reported as `open` and do not fail the check. An entry that no longer fails is
stale and fails the check, so it goes with its fix.

Coverage: a page that measures nothing cannot fail, so the check also fails when a page measures
too little. Every page must measure at least one text case, and `test/contrast/coverage.json`
(`--coverage FILE`) gives each component the least number of text cases and focus rings each of its
pages must measure (the lowest counts on main). A preview whose stylesheets did not load, or loaded
empty, is an error. When a preview loses text or controls on purpose, its floor goes down with it.

`make contrast-test` runs `test/contrast/selftest.js` (a page of known answers: patterns, bands,
generated text, large text, the disabled exemption, rings, hover, current, open) and
`test/contrast/known-failures.js`: the acceptance set of known failures (spec 002 SC-002), one fixture
each in `test/contrast/known/` (listed in `known.json`, how each was built in its comment). Each is
injected on its own (`--inject`). A case is caught when it fails with the fixture and passes without
it, and every case the fixture's `expect` lists must be caught: its kind, theme, text, element and
state, its colours, and a ratio at most the one measured. The test prints the case that matched
each expectation.

Known limits of the measure (follow-ups):

- **The worst colour is the darker or the lighter extreme** of the backdrop under the glyphs. When
  the text's luminance lies between the two, a mid-tone between them (a mid-grey stripe, a
  gradient step) can be nearer to it than either, and is not found. At 4.5:1 that needs both
  extremes to pass with the text between them; at the 3:1 of large text the window is wider.
- **Generated text is found at the default state only.** `::before`, `::after` and `::marker` are
  read from the document tree once per page, so generated text that exists only on hover or focus,
  or only inside a `<details>` once it is opened, is probably not measured.
- **Text is read where it lies at scroll position 0.** Text scrolled out of a scroller's clip (the
  code block's long lines at phone width, and what lies under them on the highlighted line) is not
  measured.
- **`currentColor` drawings leave the backdrop with the text.** The backdrop makes all text
  transparent, so a border, outline, shadow or background drawn in `currentColor` disappears from
  it too, and a dark shape beneath text can drop out of the extremes. For focus rings that makes a
  false failure, not a false pass. Today the bundle's one use is the summary's chevron
  (`.il-details > summary::before`), which lies beside the text.
- **The colour is the computed `color`.** A style with `-webkit-text-fill-color` or a blend mode
  would paint another colour than the one measured; the bundle has none.

## Voices

Contract: voice data, version 2 (`"contract": 2` in the file).

`voices/voices.json` has `voices.white`, `voices.editorial`, `voices.stationery`, `voices.scrapbook`, in that order. A voice
is chosen by name; unknown names give White (in C and in Python). Each voice has:

| Section | What |
|---|---|
| `title` | the name shown to people: White, Editorial, Stationery, Scrapbook |
| `type` | generated from Interleaf's type styles: `body`, the size of the voice's running text (the `body` style of the type group called as the voice) |
| `scheme` | generated from Interleaf's E-ink themes (see "Interleaf"), for e-ink: the 16-grey ladder by role (`paper`, `sheet`, `ink`, `ink-soft`, `rule`, `shade`, `highlight`, `dim`, `accent`, `on-accent`, ...), the Stationery extras (`leather-dark`, `gilt`, `gold`, `wax`), the focus colours and the named shadows (`offset`, `keycap`, `card-stack`, `passe-partout`) |
| `schemePaper` | generated from Interleaf's Paper themes, for a colour screen: the same roles in colour |
| `shell` | the desktop shell's surfaces: bar, plates, cards, buttons, toggles, slider, trays, segments, power button, pads, folders, app tiles, tabs, rules, fonts, and the voice's own words (`qsTitle`, `oTitle`, ...) |
| `c` | the few values the C table takes instead of the CSS value: `"field.part": value`, with `_why` |
| `card` | the settings card (rows, heads, tabs, segments, keyboard) |
| `setup` | the first-run setup (header, steps, fields, keycaps, packs) |
| `inline` | the values the designs write in their components' code: the keyboard's focus ring (`focusW`, `focusOff`, `focusR`: the outer radius), setup's voice miniatures (`mini*`), setup's chosen network row (`netOnBg`) |
| `apps` | the look of the programs that do not draw with this repository, for `tools/gen-apps`: the GTK text face (`gtkFont`), the GTK 3 theme (`gtk3` colours, `gtk3Note`, `gtk3Rules`), the GTK 4 / libadwaita colours (`gtk4`, into `voices/gtk4.css.in`), the on-screen keyboard (`wvkbd`: its options), and `paper`: the same three for a colour screen (the files with `-paper` in their names) |

Values are the design's CSS with every `var(--il-*)` named as the role it stands for: `{ink}`, `{paper}`,
`{accent}` ... (spec 006). The generator fills them in from each scheme, so both have the same shapes, sizes and
fonts; a colour that is no role is `#rrggbb` in both. `box-shadow` lists (hard edges only: a blur fails the generator), borders (`1.5px solid
{ink}`, `dotted`, `dashed`, `double`; a rule can be `wavy`, a squiggle; a rule, a border and an inset ring (`inset pencil 0 0 0 2px {ink}`) can be `pencil`: drawn by hand), font shorthands (`italic 500 22px/1.1 'EB Garamond',serif`)
with `*Var` (small-caps), `*Ls` (letter spacing, em) and `*Case`, radii in px or `50%`.

The same key can mean different things in `shell`, `card` and `setup`: each is its own surface in the
design (`headH`, `cardR`, `sep`, ...), so they are kept apart, not merged. `shell` also has the C
table's own keys (`gripGap`, `gripLip` for glassine-swayd's drag handles).

The `apps` values for e-ink are the GTK and keyboard themes' own greys, not the scheme's roles: each is on the
ladder (`tools/ladder --map-apps` put them on the ladder grey of their panel level). The keyboard's
swipe trail is opaque: the grey the translucent trail showed over the key face.

Changing a voice: a scheme token or the body size is changed in `interleaf/tokens.json`; every other
section is edited in `voices/voices.json`. Then run `make generate` and commit the data and the generated files
together.

### The screen's colours

A voice asked for by name comes in the scheme of the machine's display (spec 006): `paper`, colour, when
`/etc/glassine/display.conf` says `kind=drm`, else `eink`, also without that file. `GLASSINE_UI_SCHEME`
(`eink` or `paper`) says it instead and `GLASSINE_DISPLAY_CONF` names another file, for tests and renders. No
program asks what kind of screen it is on to pick a colour.

### The person's font

`$XDG_CONFIG_HOME/glassine/font`: one word, `voice` (the voice's own fonts; also without the file or with any
other content) or `autograph`, the font the handwriting service (GlassineOS/handwriting) makes from the person's
writing. GlassineOS/shell's Settings writes it. With Autograph chosen and installed every text call sets its
text in it, at a size at which its small letters are as high as those of the font it stands in for; text in the
fixed-width font stays. `ui_metrics_voice` (C) and `set_voice_metrics` (Python) read the file again: a program
watches it as it watches `text-size`, and both answer a change the same way.

## C API

Contract: C API, version 1 (`GLASSINE_UI_API` in `glassine-ui.h`). `#include <glassine-ui.h>`,
`pkg-config --cflags --libs glassine-ui`, soname `libglassine-ui.so.1`.

- Types: `ui_col` (0xAARRGGBB, 0 = transparent; `UI_RGB(0xrrggbb)`), `UiRing` (x, y, spread, colour,
  inset), `UiBox` (background, border width/colour/dashed, four radii with `UI_HALF` = 50%, up to
  `UI_NRING` rings in CSS order), `UiFont` (family, weight, italic, px, small caps, letter spacing in
  em, case `UI_CASE_*`), `UiVoice` (one voice: the fields of the `shell` section, the focus ring of
  `inline`, the drag handles, and the text sizes `bodyPx`, `rowPx`, `subPx`; see the header),
  `UiGc` (cairo context, paint or layout pass, voice).
- Voices: `ui_voice_find(name)` (unknown names and NULL give White) in the scheme of the machine's display,
  `ui_voice_in(name, scheme)` in the one named, `ui_scheme()` (see "The screen's colours"), `ui_voices[]` and
  `ui_nvoices` for the names and titles. A program takes every colour from the voice: `paper`, `sheet`, `rule`,
  `shade`, `dim` (disabled), `highlight`, `accent`, `onAccent`, ... The fixed greys `UI_RULE`, `UI_DIM`, `UI_PAPER`
  and `UI_HIGHLIGHT` are there for programs built before that.
- The person's font (see "The person's font"): `ui_font_file`, `ui_font_read`, `ui_font_write`,
  `ui_font_installed`, `ui_font_set`, `ui_font_get`.
- Drawing (logical px; the caller's cairo matrix carries the device scale): `ui_draw_init()` once
  (the first text or icon call does it if the caller didn't), then `ui_box`, `ui_box_bg`, `ui_fill_rect`, `ui_rrect`, `ui_stroke_rrect` (solid, dashed or drawn by hand),
  `ui_hline` (solid, dashed, dotted, wavy, pencil), `ui_text` (placed, aligned, elided), `ui_text_w` (measured),
  `ui_text_wrap` (wrapped, at most n lines), `ui_icon` (an icon of glassine-mono, Adwaita, hicolor, the
  Flatpak exports or pixmaps at a pixel size; line art and `-symbolic` icons recoloured; rasterized once
  and cached), `ui_icon_material` (an icon named as the design names it, in Material Symbols, through
  the same map as the Python `ICONS`/`ISCALE`, generated into `src/glassine-ui-icons.c`), `ui_hatch`
  (parallel lines inside a rounded rect: the design's hatched outlines), `ui_font_with`, `ui_font_px`.
- Underlays and decorations (spec 005, see "Ornaments"), in the voice of the `UiGc`: `ui_decoration_size` and
  `ui_decoration` (`UI_ACCENT_SMALL`, `_MEDIUM`, `_LARGE`, `UI_FASTENER`), `ui_divider` (as wide as asked,
  `UI_DIVIDER_H` high) and `ui_underlay` (`UI_UNDERLAY_CORNER`, `_CENTRE`, `_PATTERN`; drawn after the
  surface's background and before anything on it). Each takes a pick and answers 0 when the voice
  declines: leave no room then.
- The interface size (see "Interface size"): `ui_size_plausible`, `ui_density`, `ui_factor`,
  `ui_mm_per_px`, `ui_output_key`, the files (`ui_size_read`, `ui_size_write`, `ui_text_size_read`,
  `ui_text_size_write`, `ui_output_density_read`, `ui_output_scale_read`, `ui_output_scale_find`,
  `ui_output_scale_write`), the text size and the minimums (`ui_metrics_set`, `ui_metrics_voice`,
  `ui_text_px`, `ui_grown_px`, `ui_text_px_at`, `ui_grow`, `ui_min_tap`), whole device pixels
  (`ui_dev_scale`, `ui_snap_x`, `ui_snap_y`, `ui_snap_len`, `ui_device_px`).
- What a frame is (`UiContent`: `ui_content_page`, `ui_content_step`, `ui_content_end`,
  `ui_content_frame`; `UI_CONTENT_NONE`, `_PAGE`, `_MOTION`): the rule a program follows to tell an
  e-ink panel what its next frame is, so the panel does not have to find out by watching. The answer
  to a tap is a page, a step of a drag or a scroll is motion, each for one frame, a page wins, and a
  frame that is not sent drops it. The library has no surface and sees no input: the program calls
  it from its own input code and sends the answer with the frame (the values are those of
  `glassine_ink_surface_v1.set_content`, GlassineOS/protocols).
- Nothing animates or redraws by itself: a call draws once. In the layout pass (`paint = 0`) the
  calls only measure, and `ui_icon` answers as in the paint pass. The calls leave the context's line
  width and dash as they were.

## Fluid layout and arranging

Contract: fluid layout and arranging, C API version 2 (`GLASSINE_UI_FLEX_API` in `glassine-ui-flex.h`;
spec `specs/004-fluid-layout`). `#include <glassine-ui-flex.h>`, the same pkg-config name and soname as the
rest of the C API. One component for the programs that let a person place widgets on a page (the planner's
templates, Home's pages), so both lay out and arrange the same.

- **The tree is the program's.** `UiFlexOps` is a table of functions that read and change it (`kind`, `land`,
  `weight`, `grow`, `nkids`, `kid`, `set_*`, `insert`, `remove`, `make`, `drop`, `root`/`set_root`) and give an
  item's declared size (`size(ctx, item, width, &min, &need)`); a node is an opaque pointer. A plain node
  (`UiFlexNode`, `ui_flex_node_new`, `_free`, `_clone`) and its table (`ui_flex_plain_ops`) are included.
- **Layout:** `ui_flex_solve(ops, tree, w, h, turned, ctx, &grid)` shares the space (every child its minimum,
  then its need by weight, then the rest to those that grow) and says by how much it does not fit (`short_`,
  `deficit`). It reads, it never changes the tree.
- **Arranging:** `UiFlexArrange` is the state of one session on a working copy: selection, target, turned,
  dirty, the drop marker, the divider of a gap, the fit, the drag. `ui_flex_act` does select, remove, turn,
  grow, land and drop; `ui_flex_add` puts a new item in; `ui_flex_press`, `_motion`, `_release` are the drag by
  hand: an item onto an edge, or the gap between two neighbours (a grab zone 48 px wide centred on the gap, no
  selection needed) as the pair's new weights, the divider shown at the snapped position while the finger moves
  and everything applied once on release (the grid passed in is the one `ui_flex_solve` gave: it carries the
  sizes the weights are tried against); `ui_flex_drag_cancel` drops a drag; `ui_flex_gaps` lists the gaps;
  there are no buttons for weight or move; `ui_flex_fit` checks both orientations;
  `ui_flex_done`/`ui_flex_cancel` are the transaction (Done refused while it doesn't fit, Cancel asks once).
- **Chrome in the voices:** `ui_flex_look(voice, &look)`, then `ui_flex_marks` (selection, tag with its settings
  control only for an item the `options` callback says has options, the grips in the gaps and the divider of a gap
  being dragged with both weights, drop marker, empty page, the message that it doesn't fit), `ui_flex_footbar`, `ui_flex_btn`, `ui_flex_sheet`. Their tap
  targets go to a `UiFlexSink` in the layout pass, in the order drawn; the words (`UiFlexWords`) are the
  program's, the defaults the planner's.
- Operations that are the program's (settings, add, a sheet's close) have numbers in the same list
  (`UI_FLEX_SETTINGS`, `UI_FLEX_ADD`, `UI_FLEX_CLOSE`); the program's own start at `UI_FLEX_APP`.
- Nothing reads input, animates or redraws by itself; `test/flex.c` drives it all without a screen.

## Python API

Contract: Python API, version 1 (`glassine_ui.API`).

- `glassine_ui.voices`: `NAMES`, `scheme()`, `voice(name, scheme=None)` (in the display's scheme, or the one named; a dict: `name`, `title`, `scheme`, `type`, `shell`, `c`,
  `card`, `setup`, `inline`, `apps`; unknown names give White), `title(name)`, `CONTRACT`. The section dicts are shared:
  copy one before changing it.
- `glassine_ui.paint` (needs PyGObject with Pango, and pycairo; icons use the Gtk 3 or Gtk 4 the program has loaded): the CSS readers `color`,
  `px`, `radii`, `shadows`, `border`, `font`; `box(cr, x, y, w, h, radius, bg, shadow, border)`,
  `rule(cr, x, y, w, border)` (its lower edge at y), `fill`, `rrect`; `layout`, `size`, `baseline`,
  `text`, `measure`, `ls_em`; `icon(cr, name, size, cx, cy, colour)` (the design's Material names,
  mapped to icon-theme names in `ICONS`, or a theme name). A transparent colour (`None`,
  `'transparent'`) draws nothing, as 0 does in C: `text` still measures, `icon` still says whether
  there is such an icon. `box` draws nothing for a width or height <= 0, as in C; `box`, `rule` and
  `icon` leave the context's line width, cap, join and dash as they were; `font` raises `ValueError`
  for anything that isn't a CSS font shorthand, as `tools/gen-voices` does. `font` answers with the
  size the style is drawn at (`font(s, grow=False)`: the design's size); `dev_scale`, `snap_x`,
  `snap_y`, `snap_len` (see "Interface size"). `autograph_installed()`, and `gtk_font(s)`: a GTK font setting
  (`"Shantell Sans 11"`) as the person chose it, for GTK's own programs (see "The person's font").
- `glassine_ui.size` (python3 alone): the interface size, the same as the C calls (see "Interface
  size").

- `glassine_ui.content`: importing `glassine_ui` asks the session's GTK module (GlassineOS/shell) to
  name this process's repaints for an e-ink panel: the repaint that answers a tap is a page, a
  repaint while a finger or the pen drags is motion. A program drawn with this package needs no code
  for it; `content.say(widget, 'page' | 'motion' | 'none')` names the next repaint of the widget's
  window itself. `GLASSINE_CONTENT=off` in the environment keeps it off. Programs that do not import
  the package are left as they are.
- `glassine_ui.ink` (GTK 4 programs; spec 008): the pen's ink areas a program announces itself over `glassine_ink_v1` on GTK's own Wayland connection (libwayland-client through ctypes): `ink.Areas(window)` + `add(widget)`; and `content.Hints(window)`, the repaint names (page / motion) the session's GTK 3 module gives GTK 3 programs. Both do nothing without the compositor's protocol; `GLASSINE_INK_LOG=1` logs what is sent.
- `glassine_ui.penstyle` (python3 and pycairo; specs/007): the person's pen ink (Settings > Pen: pen, brush,
  charcoal, calligraphy) for a program that draws the strokes a pen made, so a finished stroke keeps the look of
  the panel daemon's preview. `penstyle.load()` reads the `@pen*` globals of `eink.conf` as the daemon does (None:
  nothing chosen, draw as before); `penstyle.stroke(cr, style, ppm, points, color, final)` draws one stroke
  (`ppm`: the canvas's pixels per millimetre; `final=False` while the pen is down: no end taper);
  `penstyle.Ink(style, ppm, color).paint(cr, strokes, live=...)` repaints a page of strokes, each finished one
  drawn once. Display only: the points are read, never changed.

### Where C and Python differ

The two drawing codes came from two programs and are kept as they were, so that no program's pixels
change in the move. `test/compare.py` lists what differs by more than one grey step, and why:

- Text: C draws on its own Pango context (grey antialias, slight hinting, metrics off,
  `PANGO_VARIANT_SMALL_CAPS`); Python uses the surface's options, the font features `lnum`/`smcp`
  and the CSS line height (half-leading).
- Outer rings: C clips them out from under the box, Python paints them below it. They show through a
  transparent box (Editorial's toggle and power button); elsewhere they leave an antialiased seam at
  round corners.
- Rules: dotted is 1:1 square dots in C, round dots in Python; dashed is 3:2 in C, 3:3 in Python.

Making them agree changes the pixels of the programs that use them, so it is a separate change.

## Rust API

Contract: Rust API, version 1 (`glassine_ui::API`); it follows the C API's major version (`GLASSINE_UI_API`), and the
spec is `specs/007-rust-binding`. Two crates in the Cargo workspace `rust/` (not published to a registry):

- `glassine-ui-sys`: the C API one to one, under its C names (`ui_box`, `UiVoice`, `UI_FASTENER`, ...). The layouts are
  the C structs'; a test compiles the header and compares every size and field offset, every constant and the list of
  functions. `build.rs` finds the library by its pkg-config name `glassine-ui` and fails the build against a header that
  declares another `GLASSINE_UI_API`.
- `glassine-ui`: the safe layer. It draws through the library, on a `cairo::Context` of the `cairo-rs` crate (so it
  works with any toolkit or surface that gives one); callers need no `unsafe`.

Use: build and install the library (`make install`), then in `Cargo.toml` (a path or git dependency on the crate)
`glassine-ui = { path = "…/ui/rust/glassine-ui" }`; cargo finds the library with `pkg-config glassine-ui`
(`PKG_CONFIG_PATH` for one that is not installed, `LD_LIBRARY_PATH` to run). A card in a voice:

```rust
use glassine_ui::{voice, Align, Draw, Layout, Paint};
let v = voice("editorial");                          // in the display's scheme; voice_in(name, "paper") names one
let h = Layout::new(&cr, v).text_wrap(&v.n_body_font(), text, 0.0, 0.0, 300.0, 3, 1.4, v.ink()); // layout pass: draws nothing
let p = Paint::new(&cr, v);                          // paint pass
p.draw_box(0.0, 0.0, 332.0, h + 32.0, &v.card());
p.text_wrap(&v.n_body_font(), text, 16.0, 16.0, 300.0, 3, 1.4, v.ink());
```

- Voices: `voice(name)`, `voice_in(name, scheme)`, `voices()`, `scheme()`. A `Voice` is an immutable, `Copy` view of
  the library's table. Every field of the C `UiVoice` has a reader named like the C field in snake case: `screenBg` is
  `screen_bg()`, `lblC` `lbl_c()`, `nTitleFont` `n_title_font()`, `ngrooveRing` `ngroove_ring()`; the rule is "an
  underscore before each capital, in lower case". Colours are `u32`, 0xAARRGGBB, 0 = transparent. Fonts come as `Font`,
  boxes as `BoxStyle` (with `rings()`, a slice of `Ring`), text fields as `&'static str` (NULL reads as `""`); only
  `motifs`, which the drawing calls read, has no reader. The accessors and the struct are generated by
  `rust/tools/gen-voice-fields` from `src/glassine-ui.h`: a field added to the C struct makes the Rust tests fail until it
  is run (and the generated files committed).
- Passes: `Layout` and `Paint` are two kinds of drawing context on a cairo context and a voice. The calls that are right
  in both passes are the methods of the trait `Draw`, which both implement: `text` (returns the width and line height),
  `text_size`, `text_wrap` (the height), `icon`, `icon_material`, `decoration`, `divider`, `underlay` (they say whether
  the voice answered), so one function of `D: Draw` serves the layout and the paint. The calls that only draw
  (`draw_box`, `draw_box_bg`, `fill_rect`, `rrect`, `stroke_rrect`, `hline`, `hatch`, `icon_path`) are methods of `Paint`
  alone, so painting in the layout pass does not compile. `decoration_size(voice, use, pick)` is `Option<(w, h)>`.
  `init()` is `ui_draw_init`. Text goes in as `&str` (an interior NUL ends it, as in C; `""` is the empty text).
- The size of the interface, whole device pixels, the person's font, the metrics and the content pacing are free
  functions and `Content`, named as the C calls without the `ui_` prefix: `density`, `factor`, `mm_per_px`,
  `size_plausible`, `output_key`, `size_read`/`size_write`, `text_size_read`/`text_size_write`, `output_scale_read`/
  `_find`/`_write` (`OutputScale`), `font_read`/`font_write`/`font_set`/`font_get`/`font_installed`, `metrics_set`/
  `metrics_voice`/`metrics` (`Metrics`), `text_px_at`, `grown_px`, `grow`, `min_tap`, `dev_scale`, `snap_x`/`snap_y`/
  `snap_len`, `device_px`. Calls that fill a buffer (`size_file`, `output_key`, ...) return an `Option<String>` or a
  `String`; paths are `Option<&Path>` (`None`: the file's own place); a write that fails is `Err(Error)`.
- The fluid layout API (`glassine-ui-flex.h`) is its own contract and not part of this one.

`cargo run --example cards -- DIR` (in `rust/`) draws a settings-style card of every voice in both schemes to PNG files;
`rust/glassine-ui/examples/common/card.rs` is that card in about 20 lines. `make check-rust` installs the library into
`out/test-rust/stage`, then runs `cargo test` there against it (`make check` does so when `cargo` is present): the
cards of every voice and scheme, at scale 1 and 1.6, are compared byte for byte with the same calls made by
`rust/glassine-ui/tests/reference.c` against the library; the layout pass leaves a clean surface clean and answers
what the paint pass does; the size, density, snapping, metrics and file calls equal C for a table of cases; and a build
against a library declaring C API 2 must fail.

## Interface size

The design pixel has a length, so a control is as large on one display as on another, and a person
picks how large the interface is on each display (GlassineOS/shell spec 012, on the density of its
spec 011). This repository has the arithmetic, the files' readers and writers and the drawing side,
once in C and once in Python, for every program that draws with it. It is part of the C and the
Python API of version 1.

| | C (`glassine-ui.h`) | Python (`glassine_ui.size`) |
|---|---|---|
| a design pixel at Default: 0.224 mm | `UI_MM_PER_PX` | `MM_PER_PX` |
| the steps 80, 90, 100, 120 % | `ui_size_steps[]`, `ui_nsize_steps`, `ui_size_step_ok(percent)` | `STEPS`, `step_ok(percent)` |
| the text sizes 100 to 150 % in steps of 5 | `ui_text_size_ok(percent)` | `text_size_ok(percent)` |
| does a reported size count? | `ui_size_plausible(w_px, h_px, w_mm, h_mm)` | `plausible(...)` |
| an output's density and its source | `ui_density(w_px, h_px, w_mm, h_mm, kept, &source)`, `UI_DENSITY_REPORTED`, `_MEASURED`, `_FALLBACK`, `ui_density_source_name` | `density(w_px, h_px, w_mm, h_mm, kept)` → `(density, 'reported' \| 'measured' \| 'fallback')` |
| the density of an output of unknown size: 1 / 0.224 = 4.464 | `UI_FALLBACK_DENSITY` | `FALLBACK_DENSITY` |
| device pixels per design pixel | `ui_factor(density, percent)` | `factor(density, percent)` |
| the millimetres of a design pixel on the glass | `ui_mm_per_px(factor, density)` | `mm_per_px(factor, density)` |
| an output's key | `ui_output_key(make, model, serial, name, buf, len)` | `output_key(make, model, serial, name)` |
| a logical length in device pixels | `ui_device_px(logical, factor)` | `device_px(logical, factor)` |

- **Density:** the pixels of the output's mode (not turned, not scaled) per millimetre: from the
  size the output reports when that is plausible (width in pixels over width in millimetres), else
  the density kept for it, else the fallback. A reported size is plausible when width and height
  both give 1 to 100 pixels per millimetre and it is not the aspect ratio in centimetres: 16 × 9,
  16 × 10, 160 × 90 and 160 × 100 mm, either way up, are refused.
- **Factor:** density × 0.224 × percent / 100. A factor within 3 % of a whole number (1 or more) is
  that number: 8.943 px/mm at Default is 2.0032, so 2. A design pixel on the glass is then
  factor / density millimetres.
- **Output key:** make, model and serial joined by single spaces, a missing part as `Unknown`; the
  connector name when all three are unknown.

### The files

(The font is in "The person's font".)

A path of NULL (`None`) is the file's own place; `XDG_CONFIG_HOME` and `XDG_RUNTIME_DIR` count when
absolute, `~/.config` otherwise, and there is no runtime file without `XDG_RUNTIME_DIR`. Numbers are
written with a dot in every locale. A write makes the directory when it is missing, writes
`FILE.tmp` beside the file and renames it over the file, so a reader never sees half a file; when it
fails, the file stays as it was and no temporary file is left. The C writes return 0 or -1; the
Python ones raise `OSError` or `ValueError`.

| File | Lines | C | Python |
|---|---|---|---|
| `$XDG_CONFIG_HOME/glassine/ui-size` | `PERCENT OUTPUT-KEY` | `ui_size_file`, `ui_size_read(path, key)`, `ui_size_write(path, key, percent)` | `ui_size_path()`, `read_ui_size(path)` → `{key: percent}`, `ui_size(key, path)`, `write_ui_size(key, percent, path)` |
| `$XDG_CONFIG_HOME/glassine/text-size` | `PERCENT` | `ui_text_size_file`, `ui_text_size_read(path)`, `ui_text_size_write(path, percent)` | `text_size_path()`, `read_text_size(path)`, `write_text_size(percent, path)` |
| `$XDG_CONFIG_HOME/glassine/output-density` (read only) | `DENSITY OUTPUT-KEY` | `ui_output_density_file`, `ui_output_density_read(path, key)` (0: none) | `output_density_path()`, `read_output_density(path)` → `{key: density}` |
| `$XDG_RUNTIME_DIR/glassine/output-scale` | `FACTOR DENSITY SOURCE OUTPUT-KEY` | `ui_output_scale_file`, `ui_output_scale_read(path, out, max)`, `ui_output_scale_find(path, key, &out)`, `ui_output_scale_write(path, outputs, n)` with `UiOutputScale` | `output_scale_path()`, `read_output_scale(path)` → `{key: (factor, density, source)}`, `write_output_scale([(factor, density, source, key)], path)` |

- **`ui-size`:** the step's percentage as a whole number, one space, the output key to the end of the
  line. Lines starting with `#` and blank lines are comments; a line whose number is not a step is
  ignored; of two lines for one key the later counts; an output without a line is at 100. A write
  keeps every other line as it is, replaces the output's line where it stands (or adds one at the
  end) and removes it for 100.
- **`text-size`:** one line, a whole number from 100 to 150 that is a multiple of 5. No file or any
  other content is 100.
- **`output-scale`:** what the session applied to each output: the factor and the density as decimals
  (at most six places), `reported`, `measured` or `fallback`, then the output key. A write replaces
  the whole file with the outputs given.

### Text size and minimums

One state for the process, read by every text call: `ui_metrics_set(mm_per_px, text_factor, body_px,
row_px)` or `ui_metrics_voice(voice, mm_per_px, text_factor)` (`ui_metrics_get` reads it back); in
Python `size.set_metrics(mm, text_factor, body, row)`, `size.set_voice_metrics(voice, mm,
text_factor)`, `size.metrics()`. `mm_per_px` is the millimetres of a design pixel on the glass (0:
unknown, no minimums), `text_factor` 1.0 to 1.5. A program that draws for outputs of different factors
sets it before it draws for each. Until it is set, nothing changes: no minimums, text at 100 %.

A type style of S design pixels is drawn at

    S × (1 + (T − 1) × min(1, B / S)), and at least its minimum

with T the text factor and B the voice's body size: the body and anything smaller grows by the full
factor, a heading twice the body by half of it. The minimum is 2.8 mm for a style of at least the
voice's row label size and 2.0 mm for a smaller one (for every style while the row size is 0), in
design pixels at `mm_per_px`, after both the interface size and the text size.

- `ui_text`, `ui_text_w` and `ui_text_wrap` draw and measure every `UiFont` at that size, with its
  letter spacing; in Python `paint.font` answers with it, so `text`, `measure` and `layout` do the
  same and a CSS line height stays a factor of the drawn size. A program's calls stay as they are.
- For layouts: `ui_text_px(font)` (`f->px` itself when nothing applies), `ui_grown_px(px)`,
  `ui_text_px_at(px, text_factor, body_px, row_px, mm_per_px)` (no state); `size.text_px(font)`,
  `size.text_px_at(...)`, `size.font_px(font)` (the design size). In Python a font is a size in
  design pixels or a CSS font shorthand of the voice data. Never put the result back into a font: it
  would grow twice.
- A box that holds text: `ui_grow(h, font, lines, lh)` = h + lines × lh × (drawn size − design size),
  `lh` the line height as a factor of the font size (`size.grow(h, font, lines, lh)`; without `lh`,
  the shorthand's own line height, else 1). Spacing and icons keep their size.
- A control that takes a tap: `ui_min_tap()` (`size.min_tap()`), 7 mm in design pixels; 0 while
  `mm_per_px` is unknown.
- The voices' sizes: `UiVoice.bodyPx` (Interleaf's body style of the voice: 17, 18.5, 20), `rowPx`
  and `subPx` (the smaller of the settings card's and the setup's `row` and `sub`: 16, 17.5, 19 and
  13.5, 14.5, 16); `size.body_px(voice)`, `size.row_px(voice)`, `size.sub_px(voice)`.

At Default on a display of 8.943 px/mm and a text size of 100 % no style of the voice data reaches a
minimum, and every sheet is byte for byte the one drawn without metrics (`test/size.sh`). No
Interleaf type style, row label or secondary text reaches one at any step; at Smaller and Small the
smallest labels of the voice data do (`out/test/size-minimums-*.txt` lists them).

### Whole device pixels

At a fractional factor (1.6, 1.8, 2.4; 0.8 on a display of unknown size) a design value is not a
whole number of device pixels. When the context's scale (its matrix times its target's device scale)
is fractional, the shapes do it themselves: `ui_fill_rect`, `ui_rrect`, `ui_box`, `ui_box_bg`,
`ui_stroke_rrect` and `ui_hline` (Python: `fill`, `box`, `rule`) put their outer edges on the nearest
device pixel edge, and every border, ring, shadow offset and rule is a whole number of device pixels,
never under one; `ui_hatch`'s lines are at least one device pixel thick; icons are drawn at the
device resolution on whole device pixels. At a whole scale, and under a matrix that turns or shears,
every call draws the values as given, so a keyline of 1.5 design pixels at a scale of 1 or 3 is
antialiased.

A program that is given only a whole scale N for an output of factor F (a GTK 3 program) scales its
context by F / N; the target's device scale N counts, so its shapes land on the output's device
pixels too.

For a program's own shapes: `ui_dev_scale(cr)`, `ui_snap_x(cr, x)`, `ui_snap_y(cr, y)`,
`ui_snap_len(cr, len)` (a whole number of device pixels, at least one; 0 stays 0); in Python
`paint.dev_scale`, `paint.snap_x`, `paint.snap_y`, `paint.snap_len`. A surface that is `logical`
pixels wide has a buffer of `ui_device_px(logical, factor)` device pixels.

### Test vectors

`test/size-vectors.json` (`"contract": 1`) has the cases of the factor (plausible sizes, densities,
factors with the snap, output keys), of the text size (`text_px`) and of the files' reading
(`ui_size_file`, `text_size_file`, `output_scale_file`: a file's text and what it means). The C and
the Python tests here read the same file; another implementation of these rules can be tested
against it. Numbers agree within 1e-9.

## Boards

The design boards of the shell and the hub (spec 003) are files in claude.ai's design-component format
(`*.dc.html` with a `canvas.json`), kept here under `designs/<project>/` (see `designs/README.md`). This
repository renders, previews and checks them without claude.ai, against this checkout's Interleaf, so a
design session works in one place.

### Supported subset

Contract: board subset, version 2 (`SUBSET_VERSION` in `boards/runtime/template.js`; `tools/boards
version`). A board that uses anything else fails visibly: the board shows a red box naming the board,
the line and the feature, and the check reports it as `unsupported`.

- The file: `<html>` with a `<head>` of `<meta>`, `<title>` and `<script src>` (local; `./support.js` is
  where the runtime comes in, the others, such as `data/fixtures.js`, run before the logic class), and a
  `<body>` holding one `<x-dc>` template and one `<script type="text/x-dc" data-dc-script>`.
- `<helmet>` at the top of the template: `<link>`, `<style>`, `<meta>`, moved into the page's head.
- Holes `{{ dotted.path }}` (whitespace inside the braces allowed), `{{ $index }}` and the literals
  `true`, `false`, `null`, `undefined` and numbers; no expressions. In text: strings and numbers are
  shown, `null`, `undefined` and booleans show nothing, an object is a render error.
- Attributes: a literal is a string; one whole hole passes the raw value (function, number, object);
  text with holes is an interpolated string (also inside `style="…"`). `class` and `for` (and
  `className`, `htmlFor`) set the class and the label target. `value`, `checked`, `disabled`, `aria-*`,
  `data-*` and the other attributes take holes. `<textarea>`'s text (with holes) is its initial value.
- Events: JSX camelCase attributes bound to one hole: `onClick`, `onDoubleClick`, `onChange` (every
  edit for text inputs and textareas, as in React), `onInput`, `onSubmit`, `onKeyDown`/`Up`/`Press`,
  `onFocus`/`onBlur` (bubbling), the mouse, pointer, touch, drag and clipboard events, `onWheel`,
  `onScroll`, `onContextMenu`, `onToggle`, `onLoad`, `onError`.
- `ref="{{ fn }}"` (a callback or a ref object).
- `<sc-if value="{{ x }}" hint-placeholder-val="…">` and `<sc-for list="{{ xs }}" as="x"
  hint-placeholder-count="…">`, nested; a loop's `as` name and `$index` are in scope inside it.
- The template is read as HTML is, with the implied end tags of `li`, `option`, `dt`/`dd`, table
  rows and cells, and `p` (closed by a block start tag); an end tag left over after that is reported.
- `<dc-import name="X" …>` mounts `X.dc.html` beside the importing board (so `history/A.dc.html`
  imports `history/X.dc.html`); every other attribute is a prop, kebab-case to camelCase
  (`on-fit` → `onFit`); `style` styles the block that holds the child (`position: relative` unless the
  style says otherwise); `hint-size="W,H"` sizes it until the child has loaded. An imported board gets
  only the props written on the tag. A board that ends up importing itself (`A` → `B` → `A`) is
  unsupported; the report names the `<dc-import>` line that closes the cycle, and a missing board
  names the line that imports it.
- The logic: `class Component extends DCLogic` (plain JavaScript, no `import`/`export`, no
  `render()`), with `renderVals()`, `this.props`, `state` as a class field or set in the constructor,
  `setState` (object or function), `forceUpdate()`, `componentDidMount`/`DidUpdate`/`WillUnmount`,
  static members, and the browser's own APIs (timers, `fetch`, `matchMedia`, `ResizeObserver`, ...).
  The class is evaluated once per board file, so its static members are shared by every copy of it.
- `data-props` (single- or double-quoted; entities are decoded before the JSON is read): per-prop
  `editor`, `default`, `options`; `$preview: {width, height}`. The board opened on its own gets the
  `default`s as props, as an editor seeds them.
- `$states` in `data-props`: the board's named states, an array of `{"id", "name", "props", "from"}`.
  `id` is of `a-z`, `0-9`, `.`, `_`, `-` (starting with a letter or digit) and used once; `name` is a
  string; `props` holds values of the board's own declared props, each one of that prop's `options`
  when it has some (matched exactly: `1` is not `"1"`); `from` (optional) lists the steps that lead
  here, `{"state": ID, "label": TEXT}`, from another state of the same board. Anything else is an issue
  (`feature` `$states`) on the `data-props` line, and the board does not render. `BOARD.dc.html?state=ID`
  opens the board in that state: its `props` over the defaults, then the preview's voice, scheme and pen,
  then `p.NAME=` parameters; an unknown id is an error (`kind` `state`, `feature` `unknown state`, the id
  as `detail`) and the board shows its defaults. `window.__boards.state` is the state shown, or `null`.
- Links `<a href="Other.dc.html">` move to that board (relative to the board that holds the link; a
  leading `/` is the design folder); the preview's voice, scheme and pen go along. `#id` scrolls; `http`
  and `https` links to other sites open a new tab, other schemes (`javascript:`, `data:`) do nothing.
- `fetch('ds/interleaf/…')` reads Interleaf from this repository, and `ds/web/tokens.css` and
  `ds/web/bundle.css` load its web form (see below), so a board and a real page use the same names.

### Commands

```
tools/boards preview DESIGN_DIR [--port 4790] [--host 127.0.0.1] [--allow-host NAME]... [--interleaf DIR] [--web DIR]
tools/boards check   DESIGN_DIR [--interleaf DIR] [--json out/boards-check.json|-] [--board FILE]...
tools/boards shot   BOARD_FILE [--state ID] [--voice V] [--scheme S] [--pen P] [--size WxH] [--click SELECTOR]... [--out FILE]
                    [--interleaf DIR] [--timeout MS] [--chromium PATH]
tools/boards shots  [--out out/shots] [--root DIR] [--jobs N] [--interleaf DIR] [--timeout MS] [--chromium PATH] < CHANGED_PATHS
tools/boards references DESIGN_DIR [--update] [--refs DIR] [--out DIR] [--json FILE|-] [--board FILE]... [--allow-empty]
tools/boards export  DESIGN_DIR OUT_DIR [--interleaf DIR] [--web DIR]
tools/boards stream DESIGN_DIR [--interleaf DIR] [--web DIR] [--size WxH] [--chromium PATH]   # JSON lines on stdin/stdout
tools/boards import  CANVAS_EXPORT_DIR DEST_DIR [--force]
tools/boards version        # the supported subset: "boards subset 2"
tools/in-alpine CMD...      # CMD in alpine:3.24 with the pinned Chromium and node, as the calling user
```

- `preview` serves the design folder at `/` and the canvas at `/_boards/`: the pages of `canvas.json`
  with every board at its place and size, the notes, interactive boards marked, boards not on the
  canvas listed below it, and live thumbnails on request. With "Use boards" the live boards take
  clicks and keys on the canvas and a board's title opens it in the board view; otherwise the whole
  tile does. The middle button drags the canvas, and ctrl+wheel or a pinch zooms it around the pointer
  (over a board in use too), with the zoom slider following. A board opens in a view with its own size
  (shrunk to fit, or filling the window for `"expand": "fill"`), a voice, scheme and pen picker (it
  sets the board's `voice` or `theme`, `scheme` and `pen` props when the board has them), and the
  board's own enum and boolean props. Every file a board loads as `support.js` is the runtime;
  `ds/interleaf/*` at any depth comes from Interleaf (default: this checkout's `interleaf/`;
  `--interleaf DIR` serves another copy as it is), never from a copy in the design folder. The tokens
  are served as `interleaf/tokens.json` has them: a board that reads a theme's value applies the
  theme fallback itself (`stationery-eink` and `scrapbook-eink` take `eink`'s value where they have none). Saving a board,
  the canvas or Interleaf reloads the page. `ds/web/*` at any depth is this checkout's web form
  (`web/`, see "Web form"), also never a copy in the design folder. Node only, no npm packages.
- The preview serves only files below the design folder (and Interleaf, the web form, and its own pages): no names
  starting with `.`, no symbolic link that leads outside, no NUL in a path. It listens on 127.0.0.1;
  `--host 0.0.0.0` lets the hub reach it. It answers only requests whose `Host` (and `Origin`, when
  sent) is localhost, the bound address (every local address when bound to all), or a name given
  with `--allow-host` (the hub's name for this machine, for example).
- The canvas data (`/_boards/api/canvas.json`, also in an export) has `subset` and, per board, the
  canvas entry, `props`, `preview`, `size`, `issues`, and: `states` (the board's `$states`, `from`
  always a list), `links` (each `<a>` whose literal `href` names a board: `to`, the board as a path in
  the folder, resolved as the runtime does, `text`, the link's literal words, and `line`; links with a
  hole are left out), `imports` (the boards its `<dc-import>`s name, as paths), `loads` (the folder's
  files it loads by a literal relative URL: head scripts and the helmet's `<link href>`, without
  `support.js`, `ds/…` and absolute or remote URLs) and `hash`: sha256 over the board's bytes, then,
  sorted by path, each loaded file's path and bytes and each imported board's path and hash
  (recursively; a missing file and an import that closes a cycle add their path only). Boards with the
  same inputs have the same hash in any folder; a change to a board, a file it loads or a board it
  imports changes it. A board on the canvas but missing has empty lists and `hash` `null`.
- `check` renders every board of the folder in headless Chromium at its canvas size (else its
  `$preview` size), once as it opens and once in each of its named states, and writes a JSON report
  (`--json -` for stdout) and a summary: per render (`board`, `state`: the id or `null`) the render,
  script and load errors (`errors`), the features outside the subset (`unsupported`), console errors
  and uncaught exceptions (`console`), failed requests to the preview (`requests`) and requests to
  other sites (`external`). Boards render without network (see "References"), so every request to
  another site is refused and fails the board, except a Google Fonts stylesheet for a vendored family.
  `summary` counts `boards`, `renders`, `clean` and `failing` renders and `failingBoards`; the text
  names a failing render as `FILE#state`. It exits 1 when a render fails or a board on the canvas is
  missing. It needs Chromium and `puppeteer-core` (`npm ci`; the version is pinned in
  `package.json` and `package-lock.json`); `tools/in-alpine tools/boards check …` provides both.
  Chromium runs with its sandbox, except as root or in a container, where it can't start
  (`BOARDS_NO_SANDBOX=1` turns it off elsewhere).
- `shot` is how a design session sees its change: one board as an image, without a display, and every
  error it raised (`tools/in-alpine tools/boards shot designs/shell/Main.dc.html`, a few seconds). The
  design folder is the nearest ancestor holding `canvas.json` (else the board's directory). The default
  size is the board's declared one (canvas size, else its `$preview` size); a voice, scheme or pen not
  given stays the board's own, named by its default or else the web form's first combination (white,
  paper, 1). `--state ID` renders the board in that named state (the state's props stand in for the
  defaults, so a state that sets the scheme names it); an unknown id is a usage error naming the
  states. `--click SELECTOR`, in order, each followed by the same settling as the first render, and
  a link to another board is followed; a click that finds no target is an error, ends the series, and
  the image holds what was reached. The image goes to
  `out/shots/<board>[-<state>]-<voice>-<scheme>-<pen>-<WxH>.png` (or `--out`), and one JSON object to
  stdout: `ok`, `image`, `board`, `state` (the id or `null`), `design`, `voice`, `scheme`, `pen`, `size`, `clicks` (per selector `ok`, and
  `error` or `skipped`), `notApplied` (settings asked for that the board has no prop for), `ms` and
  `errors`: everything `check` reports, in one list, each entry with `board`, `kind`, `feature`,
  `detail`, `line`, `message` (`kind` also `unsupported`, `console`, `request`, `external` with `url`,
  `font`, `click`). Exit 0 when ok, 1 when not, 2 on a usage error (the voices, schemes and pens are
  named when one is unknown).
- `shots` reads changed paths from stdin (`git diff --name-only`) and renders the boards they touch,
  each as `out/shots/<project>/<board>.png`, with a `report.json`: a changed board, or every board of a
  folder when anything else in it changed. `make designs-shots` is what CI runs for FR-015.
- `export` writes the preview of a design folder as static files (spec 003 FR-016): the folder's files
  under the same rules as the preview (no dotfiles, no link leading outside, a link inside copied as
  its file, no `ds/` or `support.js` of its own), the preview's pages at `_boards/` with the canvas
  data as `_boards/api/canvas.json` (no live reload) and Interleaf's fonts at `_boards/fonts/`, and in
  every folder that holds a board its `support.js` (the runtime, told where the design folder is),
  `ds/interleaf/` and `ds/web/` (the web form). A board's links to `fonts.googleapis.com` and
  `fonts.gstatic.com` are rewritten to `_boards/fonts/google.css` (Interleaf's faces and the design's
  `references.json` `fonts`) and `data:,` (no connection); the design folder itself is not changed. Every URL is relative, so `OUT_DIR` works from any sub-path; its `index.html` opens
  the canvas. It replaces `OUT_DIR` only if it is empty or an earlier export (`.boards-export`).
- `stream` is the live picture for another program (FR-013; the hub's design view): one headless
  Chromium on the preview of the folder, with live reload. Contract: live picture, version 1. It reads
  one JSON command per line on stdin and writes one JSON event per line on stdout; the end of stdin
  ends it. Commands (`op`): `open` (`board`, and `voice`, `scheme`, `pen`, `width`, `height` if wanted:
  the board alone at that size, default its size on the canvas, rendered as `shot` renders it),
  `canvas` (`page`), `viewport` (`width`, `height`), `mouse` (`type` `mousePressed`, `mouseReleased` or
  `mouseMoved`, `x`, `y`, `button`, `buttons`, `clickCount`, `modifiers`), `wheel` (`x`, `y`, `deltaX`,
  `deltaY`, `modifiers`), `touch` (`type` `touchStart`, `touchMove`, `touchEnd` or `touchCancel`,
  `points` of `{x, y, id}`), `key` (`type` `keyDown`, `keyUp`, `rawKeyDown` or `char`, `key`, `code`,
  `text`, `keyCode`, `modifiers`), `state` and `frame`. Events (`ev`): `ready` (`url`); `frame`
  (`seq`, `width`, `height`, `png`: base64), a lossless PNG whenever the picture changes, the same
  pixels as a `shot` of the same board; `state` (`view` `canvas`, `board`, `view` or `other`, `board`,
  `voice`, `scheme`, `pen`, `page`, `width`, `height`, `url`) whenever what is shown changes; `blocked`
  (`url`, `error`) for a request elsewhere; `error` (`message`, `op`) for a command it could not do,
  after which it goes on; `crashed` (`message`). Coordinates are the frame's pixels. A board outside the
  folder, an unknown voice, scheme or pen and a size over 4096 are errors. The page loads only from the
  preview; with `BOARDS_NETWORK=none`, `tools/in-alpine` also runs it without network.
  `--interleaf DIR` and `--web DIR` (also on `preview`) serve another checkout's Interleaf and web form
  as they are, so the tools can come from one checkout and the design from another.
- `import` copies a canvas exported from claude.ai into a design folder: boards, `canvas.json` and the
  sample data. It leaves out claude.ai's own files (`artifact-type/`, `SKILL.md`, `index.html`, any
  `support.js`), the embedded `ds/` copy (in any folder) and symbolic links (never followed), removes
  `designSystems` from `canvas.json`, and lists what it left out.

### Preview

The pages at `_boards/` (spec 003 FR-010, FR-051..FR-054, FR-058, FR-061), the same from `tools/boards
preview` and from an export under any sub-path, drawn with Interleaf's web form in White paper or night
(`T`; kept in `localStorage` `boards.chrome`), whatever voice the boards are shown in. Every page has the
bar: the design, `main` or the proposal (`#N`, from `api/review.json`), the views Canvas, Flow, Matrix (and
Review when there is a proposal), the render picker (voice, scheme and pen, each by a picture; "Own" keeps
each board's own) and search (`⌘K` or `/`: boards by title and file, states by name, pages). The render
is in the address of every view and remembered in `localStorage` `boards.render`; one board can differ in
its own view.

| Page | Address (every parameter optional) | Shows |
|---|---|---|
| canvas | `index.html?page=ID&board=FILE&state=ID&voice=&scheme=&pen=&p.NAME=` | the pages in a rail with the boards of the page by name and a filter (`F`), the boards at their places with their marks, the title notes as section heads, a map, fit (`1`), 1:1 (`0`), zoom; the inspector of the chosen board: size, states, its own props, links in and out, issues, the `tools/boards shot` line |
| board | `view.html?board=FILE&state=ID&voice=&scheme=&pen=&look=sheet\|device&size=WxH\|fill&p.NAME=` | the board on the desk with rulers, the previous and next board of its page (`K`/`J`), its states as a filmstrip, the render, props and sizes on the right; `look=device` frames it in the E-ink scheme (`D`) |
| matrix | `matrix.html?board=FILE&rows=voice\|scheme\|pen\|state&cols=…&at=R,C` | the board in every combination of two axes, each a live frame, a cell where it raised an error marked "!", the chosen cell large (arrow keys, `⏎` opens it) |
| flow | `flow.html?page=ID&from=FILE[#STATE]&step=N` | the page as a map: an arrow for each link (solid) and each state step (dashed), labelled; the boards no arrow touches under "Not reached"; a walk from a board (`J`/`K`, `⏎` opens the step) |

Marks differ by shape: interactive ▶, picture only ○, changed ◉, added ⊞ (a filled +), removed ⊟, a
named state ▭, errors "!" with their count. Keys: `⌘K` or `/` search, `J`/`K` next and previous, `⏎`
open, `M` matrix, `1` fit, `0` actual size, `Esc` close. On the canvas a click chooses a board, a double
click or its title opens it (a middle click opens it in a new tab), "Use in place" lets the live boards
take clicks and keys, "Live" switches the frames for names (`L`, kept in `boards.live`; zoom in
`boards.zoom`); the middle button drags, ctrl+wheel or a pinch zooms around the pointer. Frames load
lazily, and only the boards of one page are drawn. A page that is not in a proposal's export (`…/pr-N/…`)
and whose canvas data names no `review` does not ask for `api/review.json`.

`Boards.bar(mode)` in `preview-common.js` gives another page (the review) the same bar; the same file
holds the pure logic the node tests use (`test/boards/preview.test.js`), the browser tests are
`test/boards/preview-e2e.js`.

### Published boards

The site (`make site`, published by `.github/workflows/reference.yml` with the reference, one
deployment) holds every design folder as `tools/boards export` writes it, at
`designs/PROJECT/` (the canvas at `designs/PROJECT/_boards/`, a board's view at
`designs/PROJECT/_boards/view.html?board=FILE&voice=V&scheme=S&pen=P`), listed on `designs.html`,
which every reference page links (spec 003 FR-016). Boards render in the viewer's browser, and a
visitor's browser asks no other site: a board's Google Fonts links name
`_boards/fonts/google.css` in the export (Interleaf's vendored faces and the design's own, from
`references.json` `fonts`, as the checks answer them; a family in neither is not loaded). The only
rendered images on the site are the difference images of the proposals' reviews (below), made when
the site is built; none is stored in the repository.

Each open pull request of this repository that changes `designs/` is on the site too, at
`designs/pr-N/` (`designs/pr-N/PROJECT/_boards/`), with the boards of its latest commit (FR-017):

- `.github/workflows/design-pr.yml` runs when such a pull request opens, gets a push, reopens or
  closes, and starts `reference.yml` on main (`gh workflow run`); it deploys nothing and runs nothing
  of the pull request. The Pages environment takes main only, and so does the build.
- That build lists the open pull requests (`tools/fetch-design-prs`: not from forks, whose boards
  would run on the site; only those whose files include `designs/`), reads each one's `designs/` at
  its head with `git archive` (files only), and exports them with main's tools and main's Interleaf
  (`tools/site-designs`; one that fails to export is left out with a warning). Its `pr.json` holds
  the number, title, address and head, and `checks` (`passed` or `failed`) once every check run of
  the head has finished. A closed pull request is no longer listed, so its copy is gone from that
  publication.
- The build runs in Alpine with the pinned Chromium, without network, without the token and without
  the checkout's `.git`: rendering the difference images runs the boards' JavaScript of main and of
  the pull requests in that browser. No tool or script of a pull request runs.
- A published pull request's boards run their JavaScript on the organization's github.io origin,
  next to the reference. That is acceptable only because a pull request from this repository comes
  from someone with write access to it already; this is why pull requests from forks are never
  published. Do not relax that rule.
- After the deployment, each published pull request gets one comment (marked `<!-- boards-pages -->`)
  with the links to each design's canvas and review, edited in place on every publish; on close it
  says the copy is gone.

`designs.html` lists the open proposals first, each with the number of boards it changes (added,
changed and removed, over its designs), its check result when `pr.json` has one, and per design the
canvas and the review; then the designs on main (FR-060).

**The review** of a proposal (FR-055..FR-057), per design, at `designs/pr-N/PROJECT/_boards/review.html`
(`?board=FILE&compare=side|slider|overlay|changes&state=ID&voice=V&scheme=S&pen=P`, every parameter
optional). `tools/site-designs` writes its data with `boards/lib/review.js` (contract: review,
version 1):

- `_boards/api/review.json`: `pr` (`number`, `title`, `url`, `head`, `checks` when known), `base` (the
  main line's export of the same design, relative to `_boards/`: `../../../PROJECT/`; `null` when
  main has no such design, and then every board is added), `boards` (per board `file`, `title`,
  `page`, `change`: `added`, `changed` or `removed`, `issues`: its check issues, and `hash`), and
  `diffs` (`_boards/diffs/`, or `null` without difference images).
- A board is changed when its hash (`hash` in `_boards/api/canvas.json`) differs from main's: the hash covers its own file, every file it
  loads by a literal relative URL (the head's scripts, the helmet's links and scripts, not
  `support.js` or `ds/`) and the hash of every board it imports, so a change to `viewer.css` or to an
  imported board marks every board that uses it. The comparison is with main as it is when the site
  is built, not with the commit the proposal started from.
- `_boards/diffs/index.json` and the images: for each changed board, both sides rendered as the
  checks render them, in every voice × scheme at pen 1, in the default state and in each named
  state both sides have (a state only one side has is listed in `missingStates`). Per combination
  (`white-paper-1`, `white-paper-1@STATE`): `differing` pixels of `total`, the `regions` (the
  differing pixels grouped by nearness, each a box `x`, `y`, `width`, `height` with its `pixels`;
  every differing pixel is in one, none is empty), the `image` (the reference faded, differing
  pixels red, an area only one side has blue, named by a hash of its bytes) and each side's render
  `errors`. The default combinations of all boards come first; past `SITE_DIFF_BUDGET` renders (400
  per pull request and design) the rest are listed as not computed. Five changed boards of the shell
  (90 renders) take about 45 s with four workers. `SITE_DIFFS=0` leaves the images out, `1` (CI)
  requires Chromium, `auto` (the default) makes them when Chromium and `puppeteer-core` are there; a
  rendering that fails leaves them out with a warning, and the review says so.
- The page: the changed boards with their marks (⊞ added, ◉ changed, ⊟ removed, the number of check
  issues), side by side (main's board from `base`, the proposal's from this export; a board one side
  lacks shows that side as absent), a slider, an overlay with a fade, and the changes: the proposal's
  board with the regions of the chosen voice, scheme, pen and state marked, numbered and counted (a
  combination that was not computed says so). A board's state picker offers its named states.
- "Seen" marks are kept in the reviewer's browser only, in `localStorage` `boards.seen.<the
  proposal's export path>` as `{file: hash}`; a mark whose hash is no longer the board's shows as
  changed since. The page sends nothing anywhere and asks no other site. Keys: N marks the board and
  opens the next one not seen, S marks or clears, J/K next and previous, C the next comparison, T the
  next state, ←/→ the divider or the fade. Comments go to the pull request: the page links it, and
  each board's address can be copied to quote there.

```
make site                          # out/reference/ with designs.html and designs/ (needs node)
make site SITE_PRS=DIR             # and the pull requests of DIR (DIR/N/pr.json, DIR/N/designs/), with reviews
make site SITE_PRS=DIR SITE_DIFFS=0   # reviews without difference images (no Chromium needed)
GITHUB_REPOSITORY=OWNER/ui tools/fetch-design-prs DIR   # what CI does to fill DIR (gh, jq, git)
```

What a board can do: its logic is JavaScript from the export, and `preview` and `check` run it as it
is, so open only boards you would run anyway. A board page has the same origin as the preview's own
pages and API (`/_boards/`), so it can script them and read everything the server serves: the design
folder and Interleaf, nothing outside them. It can also load from and send to other sites. The
preview has no login: with `--host`, anyone who can reach the port can read the design folder.

`make boards-check` renders the samples in `boards/samples/` (every feature of the subset, against
this checkout's `interleaf/`; `BOARDS_INTERLEAF=DIR` for another copy) and clicks
through them (`test/boards/samples-e2e.js`: state, branches, links, the preview pages, and the boards
in `test/boards/unsupported/` failing with the right features); CI runs it in Alpine
(`tools/in-alpine make boards-check` locally).

Code: `boards/runtime/` (the reader `template.js`, shared with node; the browser runtime
`runtime.js`; Preact 10.29.8 under `vendor/`, MIT), `boards/lib/` (`server.js`, `import.js`,
`browser.js`: open Chromium, render one board and collect its errors, keeping the page open for
callers that take screenshots, `isolate()` (no network, Google Fonts from the vendored fonts) and
`steady()` (no motion, fonts loaded) for any page; `check.js`; `png.js`: PNG and the pixel
comparison; `references.js`: the reference store, the runner and the board references;
`previews.js`: the component previews; `review.js`: the review of a proposal),
`boards/preview/` (the preview pages and the review, see "Preview").

- `references` renders every board at its declared sizes in the combinations the design folder lists
  and compares each with its reference image (see "References"); `--update` writes the references.

## References

Contract: references, version 1 (the store's `index.json` `"contract"`, and the report's).

Rendered images compared with stored ones, for Interleaf's components (002 FR-022, FR-023) and for
this repository's sample boards, which guard the board renderer (003 FR-011):

```
make references              # both, below; tools/in-alpine make references for the pinned Chromium
make previews-check          # tools/previews: every component, 36 combinations, desktop and phone
make boards-references       # tools/boards references boards/samples
make references-update       # write all of them (previews-update, boards-references-update)
tools/previews [--update] [--component NAME]... [--width desktop|phone]... [--combination THEME-PEN]...
               [--refs DIR] [--out DIR] [--json FILE|-] [--jobs N]
```

- **Components:** each `interleaf/components/NAME/preview.html`, with the web form loaded as a page
  that uses it does (`web/tokens.css`, `web/bundle.css`, and through it `web/fonts/`) and the
  combination's `data-theme` and `data-pen` on `<html>`, in all 36 combinations
  (`web/combinations.json`), at desktop width (1280px) and phone width (390px): 702 cases. A
  render is as tall as its content. References: `test/references/components/`.
- **Boards:** every board of a design folder at its declared size (the canvas size, else its
  `$preview` size), in the combinations the folder lists in `references.json` (default: one per board,
  the board's own props), each as the board opens and in each of its named states (case id ending
  `#STATE`). References: `references/` in the design folder. Only the samples
  (`boards/samples/`) have them: the designs under `designs/` store no images (003 FR-011); a design's
  `references.json` holds at most `fonts`.

  ```json
  {
   "references": "references",
   "combinations": ["own"],
   "fonts": "fonts/fonts.css",
   "boards": {
    "Main.dc.html": { "combinations": ["own", "stationery-eink-1", "all"], "sizes": [{ "width": 390, "height": 760 }] },
    "Wip.dc.html": { "skip": true }
   }
  }
  ```

  A combination is `"own"` (the board's own props), `"all"` (the 36), a name from the web form
  (`VOICE-SCHEME-PEN`: `white-paper-1` … `scrapbook-eink-3`; it sets the board's `voice` or `theme`,
  `scheme` and `pen` props as the preview's picker does) or `{"name", "voice", "scheme", "pen",
  "props"}`. `fonts` names more vendored fonts (`@font-face` rules, URLs relative to that file), for
  families Interleaf does not ship (an icon font, for one).
- **No network.** A render may load only from the local server (and `data:`, `blob:`); every other
  request is refused and is an error of that case. A Google Fonts stylesheet is answered from the
  vendored fonts (Interleaf's, and the design's `fonts`), since boards from claude.ai link them; a
  family that is not vendored is an error naming it. A web font that fails to load is an error. CI
  runs these checks in a container without network.
- **Steady renders.** Reduced motion, animations and transitions at their end, no caret, focus
  dropped, device scale 1, Chromium's font hinting off, one raster thread and no CPU-specific Skia
  paths. Before the screenshot: every font and image loaded, none of the page's timers of up to 10 s
  pending (a board that fills itself in after a delay), and no change to the document for 250 ms,
  waiting at most 10 s. Each worker has its own browser with one tab: a tab that is not in front may
  get no frames, and its screenshot then never returns.
- **The report** (`out/references/components/report.json`, `out/references/boards/report.json`, or
  `--json`): per case its `status` (`pass`, `differs`, `no reference`, `bad reference`, `error`, or `updated` with
  `--update`), `differing` (pixels), `maxDelta` (the largest channel difference), `box` (where the
  differences are), the `reference`, the `actual` render and the `diff` image (paths, the last two
  below `out/references/` for failing cases), and `errors` (load and script errors, refused requests,
  fonts); a `summary` with `ok`; `stale`: references of cases that no longer exist (a full run only;
  `--update` removes them); `chromium`: the version of the references and the running one. The diff
  image shows the reference faded, the differing pixels red, and an area only one image has blue.
  The command exits 1 unless every case passes.
- **The store:** `index.json` (`contract`, `kind`, `chromium`, `tolerance`, and per case the file and
  its size) and the PNGs, each named by a hash of its pixels, so identical renders are stored once
  (the three pens of an E-ink scheme, for one). The PNGs are lossless and written small (greyscale or
  a palette where the colours allow, the best filter per row); `boards/lib/png.js` reads and writes
  them, no npm package. The components' 702 cases are 412 images, 7.5 MB.
- **Tolerance: none.** A pixel differs when any colour channel differs at all (threshold 0), and a
  case fails at one differing pixel. With the fonts vendored, the Chromium version pinned, the
  same fonts for fallback (DejaVu in Alpine), software rendering and device scale 1, renders are
  pixel-identical run to run. Measured on Chromium 156.0.8078.79 with six renders in parallel: all
  702 component cases, the 11 sample boards, and a second run against the first over the 65 boards
  of the hub's canvas and the 123 of the shell's matched exactly (the shell's with Material Symbols
  supplied through `fonts`). A tolerance would hide what these checks are
  for: a one-step grey change of an E-ink token moves a channel by 17, a token's hex typo by 1. If a
  case ever turns out unstable, fix the cause (an animation, a timer, a font) rather than widening
  the threshold.
- **Chromium is part of the contract.** References are valid for one Chromium build: the version in
  `tools/chromium.pin`, Alpine 3.24's package (`chromium=158.0.8127.107-r0`), installed by
  `tools/in-alpine` and by CI. A run with another version reports `chromiumMismatch` and fails, even
  when the pixels agree. Alpine updates Chromium in 3.24 every few weeks and drops the old package;
  then `tools/in-alpine` and CI fail to install the pin. Bumping it: set the new version in
  `tools/chromium.pin`, run `tools/in-alpine make references-update` (and the same in each
  repository with board references when it moves to this ui version), look at what changed, and
  commit the pin and the references together. `tools/chromium-bump` does all but the looking: it
  takes the newest `chromium` of the Alpine release, moves the pin and this README, renders every
  reference, runs the boards checks, and says which cases changed (exit 0: none, 3: some, 4: the
  pin is the newest). The `chromium-bump` workflow runs it every Monday (and by hand) and opens or
  updates one pull request from the branch `chromium-bump`: the pin alone when every reference
  renders pixel-identical, the pin and the new references, with the changed cases listed and the
  differences as a run artifact, when not.
- **The text packages are recorded, not pinned.** Alpine's Chromium draws text with the system's
  freetype, harfbuzz and fontconfig, and falls back to font-dejavu and font-opensans. These float
  within 3.24, and old versions disappear from the mirrors, so a pin would break CI on its own. The
  store records their versions (`libraries` in `index.json`) and the report gives both (`libraries`:
  `references`, `running`, `differ`). A difference alone is no failure: pixels decide. When a run
  fails and the versions differ, the report sets `summary.librariesDiffer` and the summary names each
  package, so a failure in many cases explains itself; regenerate with the command below after
  looking at the differences. `tools/in-alpine` names its image after the pin and a hash of what
  Alpine ships today, so a cached image can't stand in for what CI installs; without network it
  uses the newest local image of the pin and says so.
- **A check that compares nothing fails:** an unknown `--board` or `--component` is an error, and no
  cases at all (a design folder with no boards, or every board `skip`) is a failure unless
  `--allow-empty` says it is intended.
- **Damaged stores:** a reference that can't be read is that case's failure (`bad reference`), and
  `--update` writes it again; an `index.json` that can't be read is reported (`storeError`), and
  `--update` writes a new one. PNGs that no case names are reported as `orphans` and fail the check.
  An update where a render fails while the Chromium or the text packages changed writes nothing
  (`summary.written` is false), so a store never mixes two sets.
- **Regenerating after an intended change** (a token, a component style, a font, a preview): one
  command, `tools/in-alpine make references-update`, then review the changed images
  (`git status test/references boards/samples/references`) and commit them with the change.
  `--component`, `--width`, `--combination` and `--board` narrow a run; a narrowed update keeps the
  other references. A full component run takes two to three minutes.

## Licence

GPL-2.0-or-later (`LICENSE`).
