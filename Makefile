# glassine-ui: Interleaf (interleaf/), the voices (voices/voices.json) and the drawing built on them.
#   make                 the C library and the pkg-config file (out/)
#   make install         PREFIX=/usr/local DESTDIR=; PYTHONDIR= for the Python package
#   make generate        the generated forms of the tokens (tools/gen-interleaf: the voices'
#                        scheme, web/) and of voices/voices.json (tools/gen-voices)
#   make check           the generated forms are current, the E-ink colours are on the ladder
#                        (tools/ladder), the library builds, the tests pass:
#                        check-forms (python3 alone, seconds), check-lib, check-boards (node)
#   make check-rust      the Rust binding (rust/, needs cargo): its crates built against the library, tests,
#                        and the example; make check runs it when cargo is present
#   make boards-check    the design-board samples in headless Chromium (in Alpine: tools/in-alpine)
#   make designs-check   every design under designs/, each folder (Chromium; tools/in-alpine)
#   make designs-icons   rewrite the designs' icon fonts; designs-icons-check: fail when a board names an
#                        icon its folder's font lacks (tools/in-alpine; network for the source font)
#   make references      the component previews and the sample boards against their references
#                        (Chromium as pinned in tools/chromium.pin: tools/in-alpine make references)
#   make references-update   write those references (after a change that is meant to change pixels)
#   make contrast-check  the contrast check of every component (Chromium; tools/in-alpine)
#   make contrast-test   the contrast check's self-test and the known failures it must catch
#   make reference       the browsable Interleaf reference (tools/gen-reference) in out/reference/
#   make site            the reference and the design boards (tools/boards export) in out/reference/
#   make serve-reference build it and serve it on http://127.0.0.1:8000/ (REFERENCE_HOST, REFERENCE_PORT)
VERSION = 1.9.0
SOMAJOR = 1
PREFIX ?= /usr/local
LIBDIR ?= $(PREFIX)/lib
INCLUDEDIR ?= $(PREFIX)/include
DATADIR ?= $(PREFIX)/share
PYTHON ?= python3
NODE ?= node
PYTHONDIR ?= $(shell $(PYTHON) -c 'import sysconfig; print(sysconfig.get_path("purelib", vars={"base": "$(PREFIX)"}))' 2>/dev/null)
CC ?= cc
CFLAGS ?= -O2
# the library's own flags, kept apart so that make CFLAGS=... doesn't drop them; no fused
# multiply-add, so that the pencil gives Python's numbers on every architecture
UI_CFLAGS = -Wall -Wno-format-truncation -fPIC -ffp-contract=off
PKGS = pangocairo pangofc fontconfig librsvg-2.0 glib-2.0
O = out
LIB = $(O)/libglassine-ui.so.$(VERSION)
SRC = src/glassine-ui-draw.c src/glassine-ui-voices.c src/glassine-ui-icons.c src/glassine-ui-size.c src/glassine-ui-content.c src/glassine-ui-path.c \
    src/glassine-ui-flex.c src/glassine-ui-flex-draw.c src/glassine-ui-decor.c src/glassine-ui-motifs.c src/glassine-ui-hand.c
HDR = src/glassine-ui.h src/glassine-ui-scheme.h src/glassine-ui-flex.h

all: $(LIB) $(O)/glassine-ui.pc

$(LIB): $(SRC) $(HDR) src/glassine-ui-motifs.h src/glassine-ui-hand.h
	@mkdir -p $(O)
	$(CC) $(CFLAGS) $(UI_CFLAGS) -shared -Wl,-soname,libglassine-ui.so.$(SOMAJOR) -o $@ $(SRC) \
	    $$(pkg-config --cflags --libs $(PKGS)) -lm
	ln -sf libglassine-ui.so.$(VERSION) $(O)/libglassine-ui.so.$(SOMAJOR)
	ln -sf libglassine-ui.so.$(SOMAJOR) $(O)/libglassine-ui.so

# the paths the .pc names, kept in a stamp that changes only when they do: a
# make install PREFIX=/usr after a plain make writes the .pc again
PCVARS = $(PREFIX)|$(LIBDIR)|$(INCLUDEDIR)|$(VERSION)
$(O)/pc.vars: FORCE
	@mkdir -p $(O)
	@echo '$(PCVARS)' | cmp -s - $@ || echo '$(PCVARS)' > $@

$(O)/glassine-ui.pc: glassine-ui.pc.in Makefile $(O)/pc.vars
	@mkdir -p $(O)
	sed -e 's|@PREFIX@|$(PREFIX)|' -e 's|@LIBDIR@|$(LIBDIR)|' -e 's|@INCLUDEDIR@|$(INCLUDEDIR)|' \
	    -e 's|@VERSION@|$(VERSION)|' glassine-ui.pc.in > $@

generate:
	$(PYTHON) tools/gen-interleaf
	$(PYTHON) tools/gen-voices

install: all
	install -d $(DESTDIR)$(LIBDIR)/pkgconfig $(DESTDIR)$(INCLUDEDIR)/glassine-ui \
	    $(DESTDIR)$(DATADIR)/glassine-ui $(DESTDIR)$(PYTHONDIR)/glassine_ui
	install -m 755 $(LIB) $(DESTDIR)$(LIBDIR)/
	ln -sf libglassine-ui.so.$(VERSION) $(DESTDIR)$(LIBDIR)/libglassine-ui.so.$(SOMAJOR)
	ln -sf libglassine-ui.so.$(SOMAJOR) $(DESTDIR)$(LIBDIR)/libglassine-ui.so
	install -m 644 $(O)/glassine-ui.pc $(DESTDIR)$(LIBDIR)/pkgconfig/
	install -m 644 $(HDR) $(DESTDIR)$(INCLUDEDIR)/glassine-ui/
	install -m 644 voices/voices.json $(DESTDIR)$(DATADIR)/glassine-ui/
	install -m 644 python/glassine_ui/*.py $(DESTDIR)$(PYTHONDIR)/glassine_ui/

check: check-forms check-lib check-boards
	@if command -v cargo >/dev/null 2>&1; then $(MAKE) check-rust; else echo "check-rust skipped: no cargo (the Rust binding, spec 007, is not tested)"; fi

# the Rust binding (rust/): builds the library into a stage prefix, then cargo test against it
check-rust:
	sh test/rust.sh

# the tokens and the voice data and their generated forms; needs python3 only
check-forms:
	$(PYTHON) tools/gen-interleaf --check
	$(PYTHON) tools/gen-voices --check
	$(PYTHON) tools/ladder --check
	$(PYTHON) test/test_voices.py
	$(PYTHON) test/test_rules.py
	$(PYTHON) test/test_ladder.py
	$(PYTHON) test/test_interleaf.py
	$(PYTHON) test/test_reference.py
	$(PYTHON) test/test_size.py
	sh test/ci-scope.sh

# the library: the build, the drawing APIs, the sample sheet, the interface size
check-lib: all
	$(PYTHON) test/test_paint.py
	$(PYTHON) test/test_content.py
	$(PYTHON) test/test_ink.py
	$(PYTHON) test/test_gtk4.py
	$(PYTHON) test/test_penstyle.py
	$(PYTHON) test/test_pencil.py $(O)/libglassine-ui.so.1
	sh test/c-api.sh
	sh test/flex.sh
	sh test/pc-prefix.sh
	sh test/build-flags.sh
	sh test/sheet.sh
	sh test/size.sh

# the design-board tools under node (reader, renderer, server, import); no browser
check-boards:
	$(NODE) --test test/boards/*.test.js test/contrast/*.test.js

# the sample boards rendered and clicked through (needs Chromium; tools/in-alpine provides one)
# the samples read the real Interleaf (default); BOARDS_INTERLEAF=DIR serves another copy as is
BOARDS_INTERLEAF ?=
boards-check:
	tools/boards check boards/samples $(if $(BOARDS_INTERLEAF),--interleaf $(BOARDS_INTERLEAF)) --json $(O)/boards-check.json
	$(NODE) test/boards/samples-e2e.js
	$(NODE) test/boards/preview-e2e.js
	$(NODE) test/boards/stream-e2e.js
	$(NODE) test/boards/states-e2e.js
	$(NODE) test/boards/review-e2e.js

# Every design, one report per folder (out/designs-check/PROJECT.json); every folder is checked even
# when one fails. No folders is success.
DESIGNS = $(patsubst %/,%,$(wildcard designs/*/))
designs-check:
	@fail=0; for d in $(DESIGNS); do \
	    tools/boards check $$d $(if $(BOARDS_INTERLEAF),--interleaf $(BOARDS_INTERLEAF)) \
	        --json $(O)/designs-check/$$(basename $$d).json || fail=1; \
	done; exit $$fail

# the boards a proposed change touches, as images (003 FR-015). CHANGED holds the changed paths
# (git diff --name-only); the images go to out/shots/ and never into the repository
CHANGED ?= $(O)/designs-changed.txt
designs-shots:
	tools/boards shots --out $(O)/shots $(if $(BOARDS_INTERLEAF),--interleaf $(BOARDS_INTERLEAF)) < $(CHANGED)

# the icon font of each design that uses it (designs/PROJECT/fonts/): rewrite them, or fail when a
# board names an icon its folder's font lacks (tools/in-alpine provides fontTools; both need network
# for the source font)
designs-icons:
	$(PYTHON) tools/subset-icons
designs-icons-check:
	$(PYTHON) tools/subset-icons --check

# reference images (README "References"): the component previews (002 FR-022) and the sample
# boards (003 FR-011); reports and the images of differences in out/references/
references: previews-check boards-references
references-update: previews-update boards-references-update
previews-check:
	tools/previews
previews-update:
	tools/previews --update
boards-references:
	tools/boards references boards/samples $(if $(BOARDS_INTERLEAF),--interleaf $(BOARDS_INTERLEAF))
boards-references-update:
	tools/boards references boards/samples --update $(if $(BOARDS_INTERLEAF),--interleaf $(BOARDS_INTERLEAF))

# the contrast check (spec 002 FR-020): every component in all 36 combinations, desktop and phone
# width, hover, focus, current and open states, against WCAG 2.2 AA (needs Chromium: tools/in-alpine).
# Known open failures are listed in test/contrast/open.json, the least cases per page in
# test/contrast/coverage.json. contrast-test: the check's self-test, and the known failures of the
# acceptance set, each of which it must catch.
CONTRAST_JOBS ?= 8
contrast-check:
	$(NODE) tools/contrast --jobs $(CONTRAST_JOBS) --open test/contrast/open.json --coverage test/contrast/coverage.json --json $(O)/contrast.json
contrast-test:
	$(NODE) test/contrast/selftest.js
	CONTRAST_JOBS=$(CONTRAST_JOBS) $(NODE) test/contrast/known-failures.js

# the Interleaf reference (spec 002 FR-030, FR-031): static, every link relative; CI publishes it
# from main (.github/workflows/reference.yml)
REFERENCE_HOST ?= 127.0.0.1
REFERENCE_PORT ?= 8000
reference:
	$(PYTHON) tools/gen-reference --out $(O)/reference

# the published site (spec 002 FR-031, spec 003 FR-016, FR-017): the reference, and the boards of
# every design under designs/ (tools/boards export, beside the reference at designs/PROJECT/, listed
# on designs.html). SITE_PRS (tools/fetch-design-prs) adds the open pull requests' designs at
# designs/pr-N/PROJECT/, each with its review (boards/lib/review.js); SITE_DIFFS=1|0|auto (default
# auto) renders the difference images of its changed boards (Chromium, puppeteer-core). Needs node.
SITE_PRS ?=
site:
	sh tools/site-designs $(O)/site-designs $(SITE_PRS)
	$(PYTHON) tools/gen-reference --out $(O)/reference --designs $(O)/site-designs

serve-reference: reference
	@echo "Interleaf reference: http://$(REFERENCE_HOST):$(REFERENCE_PORT)/ (Ctrl-C stops it)"
	$(PYTHON) -m http.server --bind $(REFERENCE_HOST) --directory $(O)/reference $(REFERENCE_PORT)

clean:
	rm -f $(O)/libglassine-ui.so* $(O)/glassine-ui.pc $(O)/pc.vars
	rm -rf $(O)/test $(O)/reference $(O)/site-designs

.PHONY: all generate install check check-forms check-lib check-boards check-rust boards-check designs-check designs-shots designs-icons designs-icons-check references references-update \
	previews-check previews-update boards-references boards-references-update contrast-check contrast-test reference site \
	serve-reference clean FORCE
FORCE:
