/* glassine-ui-motifs.h: the drawings of the underlays and decorations (specs/005-decorations),
 * from interleaf/motifs.json by tools/gen-voices. The library's own: not installed.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef GLASSINE_UI_MOTIFS_H
#define GLASSINE_UI_MOTIFS_H

enum { UI_ROLE_BACK, UI_ROLE_FILL, UI_ROLE_FILL2, UI_ROLE_LINE, UI_ROLE_RULE, UI_ROLE_HUE };
typedef struct {
    int role;           /* UI_ROLE_*: its colour; from UI_ROLE_HUE on, decorHue's */
    float stroke;       /* a line this thick with round caps and joins; 0: an area */
    int underlay;       /* what an underlay does with it: 1 draws it, -1 cuts it out, 0 neither */
    const float *p;     /* the path: 0 move x y, 1 line x y, 2 curve (6), 3 close */
    int n;              /* how many numbers */
} UiMotifLayer;
typedef struct {
    float w, h;         /* its size */
    int repeat;         /* a divider's line: tiles, or one stretched tile */
    const UiMotifLayer *layer; int nlayer;
} UiMotif;
/* what a program can ask for, in the order of tools/gen-interleaf's REQUESTS */
enum { UI_ASK_ACCENT, UI_ASK_FASTENER = 3, UI_ASK_DIVIDER, UI_ASK_UNDERLAY, UI_NASK = 8 };
#define UI_MAX_PICKS 12
typedef struct UiMotifs {
    const UiMotif *m;   /* a divider is three in a row: start, ornament, end */
    struct { short i[UI_MAX_PICKS]; int n; } ask[UI_NASK];   /* the drawings that answer it; 0: the voice declines */
} UiMotifs;

extern const UiMotifs ui_motifs_white, ui_motifs_editorial, ui_motifs_stationery, ui_motifs_scrapbook;
#endif
