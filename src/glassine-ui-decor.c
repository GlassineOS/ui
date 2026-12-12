/* glassine-ui-decor.c: underlays and decorations in the voices (glassine-ui.h,
 * specs/005-decorations). The geometry is the component styles' (.il-underlay, .il-decoration in
 * interleaf/components/bundle.css) and glassine_ui.paint's.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <math.h>
#include <string.h>

#include "glassine-ui.h"
#include "glassine-ui-motifs.h"

static void src(cairo_t *cr, ui_col c)
{
    cairo_set_source_rgba(cr, (c >> 16 & 255) / 255.0, (c >> 8 & 255) / 255.0, (c & 255) / 255.0, (c >> 24 & 255) / 255.0);
}

static const UiMotif *find(const UiGc *g, const char *name)
{
    const UiMotifs *s = g->t ? g->t->motifs : NULL;
    for (int i = 0; s && name && i < s->n; i++)
        if (!strcmp(s->m[i].name, name)) return &s->m[i];
    return NULL;
}

/* a layer filled or stroked with the context's source, in canvas units */
static void layer(cairo_t *cr, const UiMotifLayer *l)
{
    cairo_new_path(cr);
    for (const float *p = l->p, *end = p + l->n; p < end;) {
        switch ((int)*p++) {
        case 0: cairo_move_to(cr, p[0], p[1]); p += 2; break;
        case 1: cairo_line_to(cr, p[0], p[1]); p += 2; break;
        case 2: cairo_curve_to(cr, p[0], p[1], p[2], p[3], p[4], p[5]); p += 6; break;
        default: cairo_close_path(cr);
        }
    }
    if (l->stroke > 0) {
        cairo_set_line_width(cr, l->stroke);
        cairo_stroke(cr);
    } else {
        cairo_fill(cr);
    }
}

/* canvas units at x, y, sx and sy logical px each, with the line state the layers need */
static void enter(cairo_t *cr, double x, double y, double sx, double sy)
{
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_scale(cr, sx, sy);
    cairo_set_dash(cr, NULL, 0, 0);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
}

static void draw(UiGc *g, const UiMotif *m, double x, double y, double sx, double sy)
{
    const UiVoice *t = g->t;
    const ui_col col[] = { t->decorBack, t->decorFill, t->decorFill2, t->decorLine, t->decorRule };
    enter(g->cr, x, y, sx, sy);
    for (int i = 0; i < m->nlayer; i++) {
        src(g->cr, col[m->layer[i].role]);
        layer(g->cr, &m->layer[i]);
    }
    cairo_restore(g->cr);
}

int ui_decoration(UiGc *g, const char *motif, double x, double y, double w, double h)
{
    const UiMotif *m = find(g, motif);
    if (!m || !strncmp(m->name, "divider", 7)) return 0;
    if (!g->paint || w <= 0 || h <= 0) return 1;
    double s = fmin(w / m->w, h / m->h);
    draw(g, m, x + (w - s * m->w) / 2, y + (h - s * m->h) / 2, s, s);
    return 1;
}

void ui_divider(UiGc *g, double x, double y, double w)
{
    const UiMotif *o = find(g, "divider-ornament"), *l = find(g, "divider-line");
    if (!o || !l || !g->paint || w <= 0) return;
    const double gap = 8;
    double side = (w - o->w) / 2 - gap;
    if (side > 0) {
        int n = l->repeat ? (int)fmax(1, round(side / l->w)) : 1;
        double tw = side / n;
        for (int i = 0; i < n; i++) {
            draw(g, l, x + i * tw, y, tw / l->w, 1);
            draw(g, l, x + w - side + i * tw, y, tw / l->w, 1);
        }
    }
    draw(g, o, x + (w - o->w) / 2, y, 1, 1);
}

static void under(cairo_t *cr, const UiMotif *m, double x, double y, double size, int how)
{
    enter(cr, x, y, size / m->w, size / m->h);
    for (int i = 0; i < m->nlayer; i++)
        if (m->layer[i].underlay == how) layer(cr, &m->layer[i]);
    cairo_restore(cr);
}

/* where the pictures of a repeated underlay go along a side: as many as fit, the first and
 * the last at its ends, the space shared out between them */
static int spread(double len, double size, double *step)
{
    int n = (int)fmax(1, floor(len / size));
    *step = n > 1 ? (len - size) / (n - 1) : 0;
    return n;
}

int ui_underlay(UiGc *g, const char *motif, double x, double y, double w, double h, double r, int place)
{
    const UiMotif *m = find(g, motif);
    if (!m || m->w != m->h) return 0;       /* the pictures only */
    const double in = 3;                    /* inside the surface's drawn edge */
    x += in, y += in, w -= 2 * in, h -= 2 * in, r = fmax(0, r - in);
    if (!g->paint || w <= 0 || h <= 0) return 1;
    r = fmin(r, fmin(w, h) / 2);
    cairo_t *cr = g->cr;
    cairo_save(cr);
    cairo_new_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2);
    cairo_arc(cr, x + r, y + h - r, r, M_PI / 2, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, 1.5 * M_PI);
    cairo_close_path(cr);
    cairo_clip(cr);
    cairo_push_group(cr);
    for (int how = 1; how >= -1; how -= 2) {    /* the areas, then the lines cut out of them */
        src(cr, g->t->underlay);
        cairo_set_operator(cr, how > 0 ? CAIRO_OPERATOR_OVER : CAIRO_OPERATOR_DEST_OUT);
        if (place == UI_UNDERLAY_REPEAT) {
            const double size = 56;
            double dx, dy;
            int nx = spread(w, size, &dx), ny = spread(h, size, &dy);
            for (int j = 0; j < ny; j++)
                for (int i = 0; i < nx; i++) under(cr, m, x + i * dx, y + j * dy, size, how);
        } else if (place == UI_UNDERLAY_CENTRE) {
            double size = fmin(0.8 * w, 340);
            under(cr, m, x + (w - size) / 2, y + (h - size) / 2, size, how);
        } else {
            double size = fmin(0.62 * w, 300);
            under(cr, m, x + w + 28 - size, y + h + 36 - size, size, how);
        }
    }
    cairo_pop_group_to_source(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_paint(cr);
    cairo_restore(cr);
    return 1;
}
