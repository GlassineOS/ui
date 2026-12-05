/* glassine-ui-flex.h: the fluid layout and the arranging of it (spec 004-fluid-layout), for
 * programs that let a person place widgets on a page: a tree of rows and columns whose leaves
 * are items, the space shared between them, and the interaction that edits the tree (select,
 * move, resize by dragging the gap between two items, drop onto an edge, Done / Cancel), with its
 * chrome drawn in the voices.
 * Contract: C API v1, part "flex" (GLASSINE_UI_FLEX_API; README "Fluid layout"). `#include
 * <glassine-ui-flex.h>`, the same library, pkg-config glassine-ui.
 *
 * The library knows nothing of the program's data. The tree is the program's: it describes
 * how to read and change it with a UiFlexOps table, and an item is one of its nodes (an
 * opaque pointer) that declares its size. A plain node and its ops are included
 * (ui_flex_plain_*) for programs that keep nothing of their own in a node.
 *
 * Nothing here animates, redraws or reads input by itself, and nothing calls Wayland: a
 * program passes the pointer positions in and draws what it is told to.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef GLASSINE_UI_FLEX_H
#define GLASSINE_UI_FLEX_H
#include "glassine-ui.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GLASSINE_UI_FLEX_API 2          /* this part's contract version */
#define UI_FLEX_MAX 32                  /* items in one layout */
#define UI_FLEX_BAR 57                  /* the arranging bar's height at the foot with the default look (ui_flex_bar_h) */

enum { UI_FLEX_ROW, UI_FLEX_COL, UI_FLEX_ITEM };

/* ---- the tree -----------------------------------------------------------------
 * A node is a row (its children side by side), a column (one under the other) or an
 * item. A row or column may be the other kind when the screen is turned (land; for an
 * item and for a node that stays the same, land answers the node's own kind or
 * UI_FLEX_ITEM). Every call gets the pointers the table's own calls gave. */
typedef struct UiFlexOps {
    int max_kids;                       /* children of one row or column */
    double gap;                         /* between neighbours, both axes */
    void *(*root)(const void *tree);
    void (*set_root)(void *tree, void *node);
    int (*kind)(const void *n);         /* UI_FLEX_ROW, _COL, _ITEM */
    int (*land)(const void *n);         /* its kind when turned (ITEM: the same) */
    double (*weight)(const void *n);    /* 0: 1 */
    int (*grow)(const void *n);         /* takes leftover space */
    int (*nkids)(const void *n);
    void *(*kid)(const void *n, int i);
    void (*set_weight)(void *n, double w);
    void (*set_grow)(void *n, int g);
    void (*set_land)(void *n, int kind);
    void (*set_kid)(void *n, int i, void *kid);     /* replace the child at i */
    void (*insert)(void *n, int i, void *kid);      /* put kid in at i (room checked) */
    void (*remove)(void *n, int i);                 /* take the child at i out, not freed */
    void *(*make)(void *tree, int kind);            /* a new empty row or column, land = kind; NULL: none */
    void (*drop)(void *n);                          /* free a node taken out, its children already out */
    /* the size an item declares along one axis (width: 1 across, 0 down), in px: the least it
     * is given, and what its content needs; ctx is what the caller of the layout passed */
    void (*size)(void *ctx, const void *item, int width, double *min, double *need);
} UiFlexOps;

/* ---- the layout (spec FR-001 to FR-006) --------------------------------------------
 * Space along each axis is shared in three steps: every child its minimum; then the
 * children grow towards what they need, by weight; then what is left goes to the children
 * that take it (across a row: all of them; down a column: those holding an item or a
 * part that grows). No child gets less than its minimum: when they don't fit, the layout
 * says so and by how much (short_, deficit; also when a column is narrower than its
 * widest child's minimum or a row lower than its highest). */
typedef struct {
    const void *n;
    double x, y, w, h;
    double min_w, need_w, min_h, need_h;    /* what the item declared for this layout (a gap drag re-lays out with them) */
} UiFlexPlaced;
typedef struct {
    UiFlexPlaced p[UI_FLEX_MAX];
    int n;
    int short_;
    double deficit;
    double w, h;                /* the area it was laid out in, and */
    int land;                   /* the orientation (ui_flex_solve sets them; a program that copies a grid keeps them) */
} UiFlexGrid;

void ui_flex_solve(const UiFlexOps *o, const void *tree, double w, double h, int land, void *ctx, UiFlexGrid *out);

/* ---- the tree's helpers ---- */
void *ui_flex_parent(const UiFlexOps *o, const void *tree, const void *n, int *idx);
int ui_flex_items(const UiFlexOps *o, const void *n);       /* items under n */

/* ---- arranging (spec FR-010 to FR-024) -------------------------------------------------
 * The state of one arranging session on a copy of the tree. Every call is a plain function of
 * it, so a test drives it without a screen. */
enum {
    UI_FLEX_SELECT,     /* arg: unused; the node is a->target */
    UI_FLEX_SETTINGS,   /* the program's: the library only draws its button (for an item with options) */
    UI_FLEX_REMOVE,
    UI_FLEX_ADD,        /* the program's (it makes the item, then ui_flex_add) */
    UI_FLEX_TURN,       /* preview the other orientation */
    UI_FLEX_GROW,       /* takes leftover space, on or off */
    UI_FLEX_LAND,       /* its row or column, when turned: the other kind */
    UI_FLEX_DROP,       /* arg: side (0 left, 1 right, 2 above, 3 below) of a->target */
    UI_FLEX_CLOSE,      /* a sheet's Close: the program's */
    UI_FLEX_APP = 32    /* the program's own operations start here */
};

/* A gap being dragged (the two neighbours' weights as they would be; nothing in the tree changes before
 * release). Candidates are the splits the weights allow: pair weights wa[k], wb[k], and where the layout
 * would put the divider for them (pos[k], grid coordinates along the axis). */
#define UI_FLEX_CAND 9
typedef struct UiFlexGapDrag {
    int shown;                  /* past the slop: the divider is drawn at pos[cur] */
    int vertical;               /* the divider is a vertical line (the neighbours side by side) */
    double c0, c1;              /* its extent across, grid coordinates */
    double abox[4], bbox[4];    /* the two neighbours as laid out: x, y, w, h */
    int n, start, cur;          /* candidates, the one at the start, the one now */
    double wa[UI_FLEX_CAND], wb[UI_FLEX_CAND], pos[UI_FLEX_CAND];
    double scale;               /* the siblings' weights are multiplied by it when the drag is applied */
    void *parent;
    int idx;                    /* the pair is the children idx and idx + 1 of parent */
} UiFlexGapDrag;

typedef struct UiFlexArrange {
    const UiFlexOps *o;
    void *tree;                 /* the working copy: ops' root(tree) */
    void *sel;                  /* the selected item (NULL: none) */
    void *target;               /* the item a select or a drop is about */
    int turned;                 /* previewing the other orientation */
    int dirty;                  /* changed since it opened */
    /* an item dragged: where it would land (no target: none) */
    const void *drop_target;
    int drop_side;              /* -1: none */
    /* the fit check (ui_flex_fit): the layout can't give every item its minimum */
    int short_;
    double deficit;
    int short_turned;           /* the shortfall is in the other orientation */
    /* a drag in progress (ui_flex_press): UI_FLEX_DRAG_* */
    int drag;
    double x0, y0;
    UiFlexGapDrag gap;
} UiFlexArrange;

void ui_flex_arrange_init(UiFlexArrange *a, const UiFlexOps *o, void *tree);
/* is n an item of the tree */
int ui_flex_is_item(const UiFlexArrange *a, const void *n);
/* one operation of the list above that the library does itself; 1: the tree or the state
 * changed, 0: nothing did (a move past the end, a weight past 1..9, no selection). SELECT
 * selects a->target when that is an item, else nothing. The others are the program's. */
int ui_flex_act(UiFlexArrange *a, int op, int arg);
/* put a new item (the program made it) next to the selected one (in its row or column,
 * after it), else at the end of the root; it becomes the selection. 0: no room (the item is
 * not taken: the caller frees it) */
int ui_flex_add(UiFlexArrange *a, void *item);
/* Done is refused while the layout doesn't fit (a->short_); 1: go ahead */
int ui_flex_done(const UiFlexArrange *a);
/* Cancel: 1 when the person must be asked first (changed, and not asking yet), else 0: close */
int ui_flex_cancel(const UiFlexArrange *a, int asking);
/* the item under x, y and the nearest of its four sides, or -1 (grid coordinates) */
int ui_flex_drop_at(const UiFlexGrid *g, const void *sel, double x, double y, const void **target);
/* the window when the screen is turned: the system's bar of height sysbar stays on top, so
 * the window gains its height across and loses it down */
void ui_flex_turned_size(double W, double H, double sysbar, double *tw, double *th);
/* the fit check in both orientations: the layout in the area w x h as it is shown, and in
 * tw x th turned; sets short_, deficit, short_turned */
void ui_flex_fit(UiFlexArrange *a, void *ctx, double w, double h, double tw, double th, int land);

/* The drag by hand. All positions are the pointer's; (ox, oy) is where the grid's origin lies. The
 * grid is the one ui_flex_solve gave for the tree as it is (it carries the sizes and the area a gap
 * drag needs).
 *   press: in the grab zone of a gap (UI_FLEX_GAP_ZONE wide, centred on the gap between two
 *          neighbours, selection or not) it starts a gap drag; else on the selected item it starts
 *          an item drag. Returns the drag (UI_FLEX_DRAG_*; 0 none); a program calls it when no
 *          sheet is open and the press is not on one of its controls.
 *   motion: once the pointer has moved UI_FLEX_SLOP, a dragged item shows where it would land and a
 *          dragged gap its divider at the position the weights allow nearest the pointer; returns 1
 *          when what is shown changed (the program draws the marks again; it does not lay out the
 *          tree anew: it is unchanged).
 *   release: after UI_FLEX_SLOP of movement the drag is applied: an item dropped onto the nearest
 *          edge of the item under it, a gap as the pair's new weights; returns UI_FLEX_R_*.
 *   ui_flex_drag_cancel: the pointer was taken away: what is shown goes, nothing is applied. */
#define UI_FLEX_SLOP 24
#define UI_FLEX_GAP_ZONE 48
enum { UI_FLEX_DRAG_NONE, UI_FLEX_DRAG_ITEM, UI_FLEX_DRAG_GAP };
enum { UI_FLEX_R_NONE = 0, UI_FLEX_R_APPLIED = 1, UI_FLEX_R_CLEARED = 2, UI_FLEX_R_ACTED = 4 };
int ui_flex_press(UiFlexArrange *a, const UiFlexGrid *g, double x, double y, double ox, double oy);
int ui_flex_motion(UiFlexArrange *a, const UiFlexGrid *g, double x, double y, double ox, double oy);
/* flags: APPLIED: a drag was applied (the tap is not one); CLEARED: a short drag, its marker
 * went (a tap follows); both ask for a new layout. ACTED (with APPLIED): it ran operations
 * (weight steps, a drop onto an item), so the program's own per-action state (a notice of the
 * last action) is stale; a drag that ran none (a drop over no item, no step) leaves it. */
int ui_flex_release(UiFlexArrange *a, const UiFlexGrid *g, double x, double y, double ox, double oy);
void ui_flex_drag_cancel(UiFlexArrange *a);
/* the gaps of a laid-out grid: where each lies and its grab zone, in grid coordinates (the chrome draws a
 * grip in each; a test or a program's own hit map may want them); returns how many (at most max) */
typedef struct {
    double x, y, w, h;          /* the grab zone */
    int vertical;               /* the divider is a vertical line (the neighbours lie side by side) */
    double c;                   /* its centre line across the axis */
    double c0, c1;              /* its extent along it */
} UiFlexGapZone;
int ui_flex_gaps(const UiFlexArrange *a, const UiFlexGrid *g, UiFlexGapZone *out, int max);

/* ---- the chrome (spec FR-030 to FR-036) ----------------------------------------------
 * Drawn in the voice: the selected item's edge and handles, its tag with the buttons for
 * settings (when the item has options), the grips in the gaps and the divider of a gap being
 * dragged with the weights of its two neighbours, the dashed edges of the others, the marker of a
 * drop, the empty page, the message that it doesn't fit, the bar at the foot, a button, a
 * bottom sheet's frame. Every control's tap target is given to a sink, in the layout pass
 * (paint = 0), in the order the controls are drawn. */
typedef struct UiFlexLook {
    ui_col ink, paper, soft;
    const char *text, *mono;            /* the font families */
    UiFont btn;                         /* a button's label */
    UiFont head;                        /* a sheet's title (drawn at 21 px) */
    double ui_r, wg_r, edge;            /* a control's radius, an item's, a control's keyline */
    /* the sizes of the controls, which are also their tap targets: the tag's button is tag_pitch
     * wide and the tag tag_h high, a button of the bar and of a sheet btn_h high. The defaults
     * (36, 38, 40) are the planner's; a program with a larger touch rule (Home: 48) sets them
     * after ui_flex_look and its look follows (the bar is btn_h + 17 high). */
    double tag_pitch, tag_h, btn_h;
} UiFlexLook;
void ui_flex_look(const UiVoice *v, UiFlexLook *out);
double ui_flex_bar_h(const UiFlexLook *k);      /* the bar's height: UI_FLEX_BAR by default */

typedef struct UiFlexWords {
    const char *add, *remove, *turned, *upright, *close;
    const char *note_idle, *note_empty, *note_drop, *note_gap, *note_turned;   /* beside the bar's buttons (note_gap NULL: the default) */
    const char *empty;                  /* the empty page */
    const char *fit, *fit_turned, *fit_sub;     /* "... need %.0f px more ...%s.", the turned part, the rest */
} UiFlexWords;
extern const UiFlexWords ui_flex_words_default;

/* a program's own button in the bar */
typedef struct { const char *label, *icon; int op, arg; } UiFlexExtra;

typedef struct UiFlexSink {
    void (*hit)(void *ud, double x, double y, double w, double h, int op, int arg);
    void *ud;
} UiFlexSink;

/* a button (style 0 plain, 1 primary, 2 off, 3 quiet; align 0 left edge at x, 2 right edge
 * at x); icon: SVG path data of the 24-unit icons or NULL. Returns its width. */
double ui_flex_btn(UiGc *g, const UiFlexLook *k, double x, double y, const char *label, const char *icon, int style,
                   ui_col fg, ui_col bg, int op, int arg, int align, const UiFlexSink *s);
/* the bar at y (UI_FLEX_BAR high): Add, Remove, Turned/Upright, the program's extras, and a line
 * of what to do (notice, in bold, when not NULL or empty) */
void ui_flex_footbar(UiGc *g, const UiFlexLook *k, const UiFlexWords *w, const UiFlexArrange *a, double W, double y,
                     const char *notice, const UiFlexExtra *extra, int nextra, const UiFlexSink *s);
/* the marks over the laid-out items (grid placed at ox, oy on a page W wide): title(n) is
 * the selected item's name in its tag; options(n) says whether the item has anything to set: only then
 * does its tag have the settings control (NULL: no item has any) */
void ui_flex_marks(UiGc *g, const UiFlexLook *k, const UiFlexWords *w, const UiFlexArrange *a, const UiFlexGrid *grid,
                   double ox, double oy, double W, const char *(*title)(const void *item, void *ud),
                   int (*options)(const void *item, void *ud), void *tud, const UiFlexSink *s);
/* a bottom sheet of height sh above the bar: its frame, title, Close and lead; returns the y
 * where its content starts */
double ui_flex_sheet(UiGc *g, const UiFlexLook *k, const UiFlexWords *w, double W, double H, double sh,
                     const char *title, const char *lead, const UiFlexSink *s);

/* ---- a plain tree, for programs with nothing of their own in a node ---- */
typedef struct UiFlexPlain UiFlexPlain;
typedef struct UiFlexNode UiFlexNode;
struct UiFlexNode {
    int kind, land;
    double weight;
    int grow;
    UiFlexNode *c[8];
    int nc;
    void *item;                 /* an item's own: the program's id or data (not freed) */
    double min_w, need_w, min_h, need_h;    /* an item's declared size */
};
struct UiFlexPlain {
    UiFlexNode *root;
};
extern const UiFlexOps ui_flex_plain_ops;      /* gap 10, 8 children */
UiFlexNode *ui_flex_node_new(int kind);
void ui_flex_node_free(UiFlexNode *n);          /* and its children */
UiFlexNode *ui_flex_node_clone(const UiFlexNode *n);

#ifdef __cplusplus
}
#endif
#endif
