/* glassine-ui-flex-draw.c: the chrome of arranging, in the voices (glassine-ui-flex.h). The
 * values are the planner's boards' (designs/planner: planner.css .pl-btn, .pl-ed-tag, .pl-sheet,
 * the template editor's marks): changing a look here changes every program that arranges.
 * ui_flex_look keeps those boards' values here, by voice name, apart from voices/voices.json (so
 * that the planner's pixels stay as they were): moving them into the voice data is a follow-up
 * that must keep the renders of the planner and Home. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "glassine-ui-flex.h"

#define RGB(x) (0xff000000u | (x))

static const char *const IC_TRASH = "M5 7h14 M9 7V4h6v3 M7 7l1 13h8l1-13";
static const char *const IC_ROTATE = "M4 9h11v11H4z M14 3a7 7 0 0 1 6 6 M20 5v4h-4";
static const char *const IC_PLUS = "M12 5v14 M5 12h14";
static const char *const IC_INFO = "M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18z M12 11v6 M12 7.5h.01";

static UiFont fam(const char *family, int w, int it, float px)
{
    return (UiFont){ family, w, it, px, 0, 0, UI_CASE_NONE };
}

void ui_flex_look(const UiVoice *v, UiFlexLook *k)
{
    memset(k, 0, sizeof *k);
    int ed = v && !strcmp(v->name, "editorial"), st = v && !strcmp(v->name, "stationery"),
        sb = v && !strcmp(v->name, "scrapbook");
    k->paper = RGB(0xffffff);
    k->ink = RGB(0x111111);
    k->soft = RGB(0x444444);
    k->mono = "IBM Plex Mono";
    k->tag_pitch = 36;
    k->tag_h = 38;
    k->btn_h = 40;
    if (ed) {
        k->text = "Source Serif 4";
        k->btn = (UiFont){ k->text, 400, 0, 16, 1, 0.1f, UI_CASE_LOWER };
        k->head = (UiFont){ k->text, 600, 0, 22, 0, -0.01f, UI_CASE_NONE };
        k->edge = 1;
    } else if (st) {
        k->text = "EB Garamond";
        k->btn = (UiFont){ k->text, 400, 0, 17, 1, 0.1f, UI_CASE_LOWER };
        k->head = (UiFont){ k->text, 500, 1, 22, 0, 0, UI_CASE_NONE };
        k->ui_r = 6;
        k->wg_r = 3;
        k->edge = 1;
    } else if (sb) {
        k->text = "Nunito";
        k->btn = (UiFont){ "Shantell Sans", 600, 0, 14.5f, 0, 0.01f, UI_CASE_NONE };
        k->head = (UiFont){ "Shantell Sans", 700, 0, 22, 0, 0, UI_CASE_NONE };
        k->ui_r = 13;
        k->wg_r = 18;
        k->edge = 2;
    } else {
        k->text = "IBM Plex Sans";
        k->btn = (UiFont){ k->mono, 600, 0, 11.5f, 0, 0.08f, UI_CASE_UPPER };
        k->head = (UiFont){ k->text, 600, 0, 22, 0, -0.02f, UI_CASE_NONE };
        k->ui_r = 12;
        k->wg_r = 16;
        k->edge = 1.5;
    }
}

double ui_flex_bar_h(const UiFlexLook *k)
{
    return k->btn_h + 17;
}

const UiFlexWords ui_flex_words_default = {
    .add = "Add widget", .remove = "Remove", .turned = "Turned", .upright = "Upright", .close = "Close",
    .note_idle = "tap a widget to select it \xc2\xb7 drag it, or the gap between two",
    .note_empty = "empty: Add widget puts the first one in",
    .note_drop = "release over a widget\xe2\x80\x99s edge to put it there",
    .note_gap = "release to set the sizes where the divider is",
    .note_turned = "previewing turned",
    .empty = "A new template starts empty: Add widget puts the first one here.",
    .fit = "These widgets need %.0f px more than the page has%s.",
    .fit_turned = " when the screen is turned",
    .fit_sub = "Every widget keeps its minimum, so the template can\xe2\x80\x99t be saved like this: remove a widget or put two side by side.",
};

/* ---- the drawing helpers: at a fractional scale the boxes and rules have their edges on whole
 * device pixels and a whole number of them as their line width; a whole scale draws the values
 * as given ---- */

static void src(cairo_t *cr, ui_col c)
{
    cairo_set_source_rgba(cr, (c >> 16 & 255) / 255.0, (c >> 8 & 255) / 255.0, (c & 255) / 255.0, (c >> 24 & 255) / 255.0);
}

static int fractional(cairo_t *cr)
{
    double s = ui_dev_scale(cr);
    return fabs(s - round(s)) > 1e-6;
}

static void snap_box(cairo_t *cr, double *x, double *y, double *w, double *h)
{
    double x1 = ui_snap_x(cr, *x + *w), y1 = ui_snap_y(cr, *y + *h);
    *x = ui_snap_x(cr, *x), *y = ui_snap_y(cr, *y);
    *w = x1 - *x, *h = y1 - *y;
}

static void rect(cairo_t *cr, double x, double y, double w, double h, double r)
{
    if (r > w / 2)
        r = w / 2;
    if (r > h / 2)
        r = h / 2;
    cairo_new_sub_path(cr);
    if (r <= 0) {
        cairo_rectangle(cr, x, y, w, h);
        return;
    }
    cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2);
    cairo_arc(cr, x + r, y + h - r, r, M_PI / 2, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

static void lk_rect(cairo_t *cr, double x, double y, double w, double h, double r)
{
    if (fractional(cr))
        snap_box(cr, &x, &y, &w, &h);
    rect(cr, x, y, w, h, r);
}

static void lk_fill(cairo_t *cr, ui_col c)
{
    src(cr, c);
    cairo_fill(cr);
}

/* an inset keyline: lw inside the box */
static void lk_stroke_box(cairo_t *cr, double x, double y, double w, double h, double r, double lw, ui_col c)
{
    cairo_save(cr);
    if (fractional(cr)) {
        snap_box(cr, &x, &y, &w, &h);
        lw = ui_snap_len(cr, lw);
    }
    rect(cr, x + lw / 2, y + lw / 2, w - lw, h - lw, r > lw / 2 ? r - lw / 2 : 0);
    src(cr, c);
    cairo_set_line_width(cr, lw);
    cairo_stroke(cr);
    cairo_restore(cr);
}

static void lk_rule(cairo_t *cr, double x, double y, double w, double lw, ui_col c)
{
    if (lw <= 0 || w <= 0)
        return;
    cairo_save(cr);
    src(cr, c);
    if (fractional(cr)) {
        double h = lw;
        snap_box(cr, &x, &y, &w, &h);
        lw = ui_snap_len(cr, lw);
    }
    cairo_rectangle(cr, x, y, w, lw);
    cairo_fill(cr);
    cairo_restore(cr);
}

static void dashed_edge(cairo_t *cr, ui_col c, double lw, double on, double off)
{
    cairo_set_dash(cr, (double[]){ on, off }, 2, 0);
    cairo_set_line_width(cr, lw);
    src(cr, c);
    cairo_stroke(cr);
    cairo_set_dash(cr, NULL, 0, 0);
}

static void box(UiGc *g, double x, double y, double w, double h, double r, double lw, ui_col edge, ui_col bg)
{
    if (!g->paint)
        return;
    if (bg) {
        lk_rect(g->cr, x, y, w, h, r);
        lk_fill(g->cr, bg);
    }
    if (lw > 0 && g->t && g->t->card.dashed == 2)       /* a voice that draws its edges by hand */
        ui_stroke_rrect(g, x, y, w, h, r, lw, edge, 2);
    else if (lw > 0)
        lk_stroke_box(g->cr, x, y, w, h, r, lw, edge);
}

static double tw(UiGc *g, const UiFont *f, const char *s)
{
    double h;
    return ui_text_w(g, f, s, &h);
}

/* text with its vertical centre at cy */
static double tc(UiGc *g, const UiFont *f, const char *s, double x, double cy, int align, double maxw, ui_col cl)
{
    double h;
    double w = ui_text_w(g, f, s, &h);
    if (g->paint)
        ui_text(g, f, s, x, cy - h / 2, align, maxw, cl, &h);
    return w;
}

static void icon(UiGc *g, const char *d, double cx, double cy, double px, ui_col cl)
{
    if (g->paint)
        ui_icon_path(g->cr, d, cx - px / 2, cy - px / 2, px, cl, 1.6);
}

static void hit(const UiFlexSink *s, UiGc *g, double x, double y, double w, double h, int op, int arg)
{
    if (!g->paint && s && s->hit)
        s->hit(s->ud, x, y, w, h, op, arg);
}

/* ---- a button ---- */

double ui_flex_btn(UiGc *g, const UiFlexLook *k, double x, double y, const char *label, const char *ic, int style,
                   ui_col fg, ui_col bg, int op, int arg, int align, const UiFlexSink *s)
{
    UiFont bf = k->btn;
    double bh = k->btn_h;
    double w = tw(g, &bf, label) + (ic ? 50 : 28);
    if (align == 2)
        x -= w;
    if (style == 1)
        box(g, x, y, w, bh, k->ui_r, 0, 0, fg);
    else if (style == 2) {
        if (g->paint) {
            lk_rect(g->cr, x + 0.75, y + 0.75, w - 1.5, bh - 1.5, k->ui_r);
            dashed_edge(g->cr, k->soft, 1.5, 4, 3);
        }
    } else if (style == 0)
        box(g, x, y, w, bh, k->ui_r, k->edge, fg, bg);
    ui_col tc_ = style == 1 ? bg : style == 2 ? k->soft : fg;
    double tx = x + w / 2;
    if (ic) {
        icon(g, ic, x + 14 + 9, y + bh / 2, 18, tc_);
        tx += 11;
    }
    tc(g, &bf, label, tx, y + bh / 2, 1, 0, tc_);
    if (style == 3 && g->paint)
        lk_rule(g->cr, x + 14, y + bh / 2 + 8, w - 28, 1, tc_);
    if (style != 2)
        hit(s, g, x, y, w, bh, op, arg);
    return w;
}

/* ---- the bar at the foot ---- */

void ui_flex_footbar(UiGc *g, const UiFlexLook *k, const UiFlexWords *w, const UiFlexArrange *a, double W, double y,
                     const char *notice, const UiFlexExtra *extra, int nextra, const UiFlexSink *s)
{
    if (g->paint) {
        cairo_rectangle(g->cr, 0, y, W, ui_flex_bar_h(k));
        lk_fill(g->cr, k->paper);
        lk_rule(g->cr, 0, y, W, 1.5, k->ink);
    }
    double x = 12;
    x += ui_flex_btn(g, k, x, y + 8.5, w->add, IC_PLUS, 0, k->ink, k->paper, UI_FLEX_ADD, 0, 0, s) + 8;
    x += ui_flex_btn(g, k, x, y + 8.5, w->remove, IC_TRASH, a->sel ? 0 : 2, k->ink, k->paper, UI_FLEX_REMOVE, 0, 0, s) + 8;
    x += ui_flex_btn(g, k, x, y + 8.5, a->turned ? w->upright : w->turned, IC_ROTATE, 0, k->ink, k->paper, UI_FLEX_TURN, 0, 0, s) + 8;
    for (int i = 0; i < nextra; i++)
        x += ui_flex_btn(g, k, x, y + 8.5, extra[i].label, extra[i].icon, 0, k->ink, k->paper, extra[i].op, extra[i].arg, 0, s) + 8;
    x += 4;
    int has = notice && notice[0];
    UiFont nf = fam(k->mono, has ? 600 : 400, 0, 12);
    const char *note = has ? notice : a->drop_target ? w->note_drop
                       : a->drag == UI_FLEX_DRAG_GAP && a->gap.shown ? (w->note_gap ? w->note_gap : ui_flex_words_default.note_gap)
                       : a->turned ? w->note_turned
                       : !ui_flex_items(a->o, a->o->root(a->tree)) ? w->note_empty : w->note_idle;
    if (g->paint)
        ui_text_wrap(g, &nf, note, x, y + 14, W - x - 12, 2, 1.3, k->soft);
}

/* ---- the marks over the items ---- */

static void tag(UiGc *g, const UiFlexLook *k, const UiFlexPlaced *p, double ox, double oy, double W, const char *title,
                double weight, int options, const UiFlexSink *s)
{
    char t[96];
    snprintf(t, sizeof t, "%s \xc2\xb7 weight %g", title, weight);
    UiFont tf = fam(k->mono, 500, 0, 12);
    double x = ox + p->x + 10, y = oy + p->y + 42, tww = tw(g, &tf, t), th = k->tag_h, pitch = k->tag_pitch, pad = (pitch - 36) / 2;
    double w = options ? 10 + tww + 6 + pitch + 2 : 10 + tww + 12;
    if (x + w > W - 4)
        x = W - 4 - w;
    box(g, x, y, w, th, th / 2, 0, 0, k->ink);
    tc(g, &tf, t, x + 10, y + th / 2, 0, 0, k->paper);
    if (!options)
        return;
    double bx = x + 10 + tww + 6;
    UiFont bf = fam(k->text, 500, 0, 16);
    if (g->paint)
        lk_stroke_box(g->cr, bx + pad, y + (th - 30) / 2, 30, 30, 15, 1.5, k->paper);
    tc(g, &bf, "\xe2\x8b\xaf", bx + pad + 15, y + th / 2, 1, 0, k->paper);
    hit(s, g, bx + pad + 15 - pitch / 2, y, pitch, th, UI_FLEX_SETTINGS, 0);
}

/* a neighbour's weight while its gap is dragged, where the tag shows it */
static void weight_pill(UiGc *g, const UiFlexLook *k, const double b[4], double ox, double oy, double wt)
{
    char t[32];
    snprintf(t, sizeof t, "weight %g", wt);
    UiFont tf = fam(k->mono, 500, 0, 12);
    double th = k->tag_h, x = ox + b[0] + 10, y = oy + b[1] + 42;
    if (y > oy + b[1] + b[3] - th - 4)
        y = oy + b[1] + b[3] - th - 4;
    if (y < oy + b[1] + 4)
        y = oy + b[1] + 4;
    box(g, x, y, 10 + tw(g, &tf, t) + 10, th, th / 2, 0, 0, k->ink);
    tc(g, &tf, t, x + 10, y + th / 2, 0, 0, k->paper);
}

void ui_flex_marks(UiGc *g, const UiFlexLook *k, const UiFlexWords *w, const UiFlexArrange *a, const UiFlexGrid *grid,
                   double ox, double oy, double W, const char *(*title)(const void *item, void *ud),
                   int (*options)(const void *item, void *ud), void *tud, const UiFlexSink *s)
{
    const UiFlexOps *o = a->o;
    const UiFlexPlaced *sel = NULL;
    for (int i = 0; i < grid->n; i++) {
        const UiFlexPlaced *p = &grid->p[i];
        if (p->n == a->sel) {
            sel = p;
            continue;
        }
        if (g->paint) {
            lk_rect(g->cr, ox + p->x + 1, oy + p->y + 1, p->w - 2, p->h - 2, k->wg_r);
            dashed_edge(g->cr, k->soft, 1.5, 4, 3);
        }
    }
    if (sel && g->paint) {
        double x = ox + sel->x, y = oy + sel->y;
        lk_stroke_box(g->cr, x + 1.75, y + 1.75, sel->w - 3.5, sel->h - 3.5, k->wg_r, 3.5, k->ink);
    }
    const UiFlexGapDrag *gd = &a->gap;
    int dragging = a->drag == UI_FLEX_DRAG_GAP && gd->shown;
    if (sel && !a->drop_target && !dragging) {
        double wt = o->weight(sel->n) > 0 ? o->weight(sel->n) : 1;
        tag(g, k, sel, ox, oy, W, title ? title(sel->n, tud) : "", wt, options && options(sel->n, tud), s);
    }
    /* the grips in the gaps (the one being dragged is replaced by its divider) */
    UiFlexGapZone zn[UI_FLEX_MAX * 2];
    int nz = ui_flex_gaps(a, grid, zn, UI_FLEX_MAX * 2);
    for (int i = 0; i < nz && g->paint; i++) {
        const UiFlexGapZone *z = &zn[i];
        if (a->drag == UI_FLEX_DRAG_GAP && z->vertical == gd->vertical && fabs(z->c - gd->pos[gd->start]) < 1.5 &&
            fabs(z->c0 - gd->c0) < 1.5 && fabs(z->c1 - gd->c1) < 1.5)
            continue;
        double len = fmin(44, z->c1 - z->c0 - 8), gw = 6;
        if (len < 12)
            continue;
        double m = (z->c0 + z->c1) / 2;
        if (z->vertical)
            lk_rect(g->cr, ox + z->c - gw / 2, oy + m - len / 2, gw, len, 3);
        else
            lk_rect(g->cr, ox + m - len / 2, oy + z->c - gw / 2, len, gw, 3);
        lk_fill(g->cr, k->ink);
    }
    if (dragging) { /* the divider where the weights would put it, and both weights */
        double c = gd->pos[gd->cur], dw = 8;
        if (g->paint) {
            if (gd->vertical)
                lk_rect(g->cr, ox + c - dw / 2, oy + gd->c0, dw, gd->c1 - gd->c0, 4);
            else
                lk_rect(g->cr, ox + gd->c0, oy + c - dw / 2, gd->c1 - gd->c0, dw, 4);
            lk_fill(g->cr, k->ink);
        }
        weight_pill(g, k, gd->abox, ox, oy, gd->wa[gd->cur]);
        weight_pill(g, k, gd->bbox, ox, oy, gd->wb[gd->cur]);
    }
    for (int i = 0; a->drop_target && i < grid->n; i++) { /* where it lands */
        const UiFlexPlaced *p = &grid->p[i];
        if (p->n != a->drop_target)
            continue;
        double x = ox + p->x, y = oy + p->y, mw = 8;
        double r[4][4] = { { x - mw / 2 - 2, y, mw, p->h }, { x + p->w - mw / 2 + 2, y, mw, p->h },
                           { x, y - mw / 2 - 2, p->w, mw }, { x, y + p->h - mw / 2 + 2, p->w, mw } };
        double *q = r[a->drop_side & 3];
        if (g->paint) {
            lk_stroke_box(g->cr, x + 1.75, y + 1.75, p->w - 3.5, p->h - 3.5, k->wg_r, 2, k->ink);
            cairo_rectangle(g->cr, q[0], q[1], q[2], q[3]);
            lk_fill(g->cr, k->ink);
        }
    }
    if (!grid->n) {
        double ww = W - 2 * ox;
        if (g->paint) {
            lk_rect(g->cr, ox, oy, ww, 220, 0);
            dashed_edge(g->cr, k->ink, 2, 6, 4);
        }
        UiFont nf = fam(k->text, 400, 0, 15);
        tc(g, &nf, w->empty, ox + ww / 2, oy + 110, 1, ww - 40, k->soft);
        hit(s, g, ox, oy, ww, 220, UI_FLEX_ADD, 0);
    }
    if (a->short_) {
        char t[200];
        snprintf(t, sizeof t, w->fit, a->deficit, a->short_turned ? w->fit_turned : "");
        const char *sub = w->fit_sub;
        double x = ox, y = oy, ww = W - 2 * ox;
        UiFont bf = fam(k->text, 600, 0, 14), sf = fam(k->text, 400, 0, 14);
        UiGc mg = *g;
        mg.paint = 0;
        double h = 10 + ui_text_wrap(&mg, &bf, t, 0, 0, ww - 54, 2, 1.35, k->ink) + ui_text_wrap(&mg, &sf, sub, 0, 0, ww - 54, 3, 1.35, k->ink) + 10;
        box(g, x, y, ww, h, k->ui_r, 2.5, k->ink, k->paper);
        icon(g, IC_INFO, x + 22, y + 20, 20, k->ink);
        if (g->paint) {
            double hh = ui_text_wrap(g, &bf, t, x + 42, y + 10, ww - 54, 2, 1.35, k->ink);
            ui_text_wrap(g, &sf, sub, x + 42, y + 10 + hh, ww - 54, 3, 1.35, k->ink);
        }
    }
}

double ui_flex_sheet(UiGc *g, const UiFlexLook *k, const UiFlexWords *w, double W, double H, double sh,
                     const char *title, const char *lead, const UiFlexSink *s)
{
    double y = H - ui_flex_bar_h(k) - sh, bh = k->btn_h;
    if (g->paint) {
        cairo_rectangle(g->cr, 0, y, W, sh);
        lk_fill(g->cr, k->paper);
        lk_rule(g->cr, 0, y, W, 1.5, k->ink);
    }
    UiFont h2 = k->head;
    h2.px = 21;
    tc(g, &h2, title, 16, y + 14 + bh / 2, 0, W - 140, k->ink);
    ui_flex_btn(g, k, W - 16, y + 14, w->close, NULL, 0, k->ink, k->paper, UI_FLEX_CLOSE, 0, 2, s);
    UiFont lf = fam(k->text, 400, 0, 14);
    double lh = ui_text_wrap(g, &lf, lead, 16, y + 26 + bh, W - 32, 3, 1.4, k->soft);
    return y + 26 + bh + lh + 12;
}
