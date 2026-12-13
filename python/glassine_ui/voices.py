"""The voices as data (contract: voice data v2, README "Voices").

    NAMES                 ('white', 'editorial', 'stationery', 'scrapbook')
    voice(name)           the voice called name; unknown names give White:
                          {'name', 'title', 'scheme', 'type', 'shell', 'c', 'card',
                           'setup', 'inline', 'apps'}
    voice(name, scheme)   the same in a scheme: "eink" or "paper"
    scheme()              the scheme of this machine's display, which voice(name) has:
                          "paper" (colour) when /etc/glassine/display.conf says kind=drm, else
                          "eink" (specs/006-screen-and-font). GLASSINE_UI_SCHEME says it
                          instead, GLASSINE_DISPLAY_CONF names another file. Read once
    title(name)           'White' | 'Editorial' | 'Stationery' | 'Scrapbook'

Values are the design's CSS (colours '#rrggbb', box-shadow lists, borders,
font shorthands, radii) with the scheme's colours in them; glassine_ui.paint draws
them. The sections: scheme = the scheme's tokens, type = the voice's body
size (glassine_ui.size), shell = the desktop
shell's surfaces, card = the settings card, setup = the first-run setup, c = the
few values the C table takes instead of the CSS value. The dicts are shared:
copy one before changing it.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import functools
import os

from ._voices import CONTRACT, ORDER, VOICES

NAMES = ORDER


@functools.lru_cache(maxsize=None)
def scheme():
    e = os.environ.get("GLASSINE_UI_SCHEME")
    if e in VOICES:
        return e
    kind = ""
    try:
        with open(os.environ.get("GLASSINE_DISPLAY_CONF") or "/etc/glassine/display.conf", encoding="utf-8", errors="replace") as f:
            for ln in f:
                if ln.strip().startswith("kind="):
                    kind = ln.strip()[5:]           # the last one counts, as for the session
    except OSError:
        pass
    return "paper" if kind == "drm" else "eink"


_display = scheme


def voice(name, scheme=None):
    n = name if name in NAMES else "white"
    return dict(VOICES[scheme or _display()][n], name=n)


def title(name):
    return voice(name, "eink")["title"]


__all__ = ["CONTRACT", "NAMES", "scheme", "voice", "title"]
