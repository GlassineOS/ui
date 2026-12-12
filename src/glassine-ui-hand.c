/* glassine-ui-hand.c: lines as a hand draws them, the outlines, rules and squiggles of a voice
 * with "pencil" in its values (spec 001). The same geometry as python/glassine_ui/_hand.py, which
 * says how it works and is what tools/gen-interleaf draws the web form's pictures with.
 * A line is worked out once and kept (cached() below): the same box or rule, at any height on the
 * page, is only filled again.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <glib.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "glassine-ui-hand.h"

typedef struct { double x, y; } Pt;
typedef struct { Pt *p; int n, cap, bad; } Pts;

static void add(Pts *s, double x, double y)
{
    if (s->n == s->cap && !s->bad) {
        int cap = s->cap ? 2 * s->cap : 256;
        Pt *p = realloc(s->p, cap * sizeof *p);
        if (p)
            s->p = p, s->cap = cap;
        else
            s->bad = 1;
    }
    if (!s->bad) s->p[s->n++] = (Pt){ x, y };
}

/* a fixed number in -1..1 for the seed s and the index i */
static double hash(uint32_t s, int i)
{
    uint32_t x = s * 0x9E3779B1u + (uint32_t)i * 0x85EBCA77u;
    x ^= x >> 15;
    x *= 0x2C1B3C6Du;
    x ^= x >> 12;
    x *= 0x297A2D39u;
    x ^= x >> 15;
    return x / 4294967296.0 * 2 - 1;
}

static double noise(uint32_t s, double t)
{
    double i = floor(t), f = t - i;
    f = f * f * (3 - 2 * f);
    double a = hash(s, (int)i);
    return a + (hash(s, (int)i + 1) - a) * f;
}

/* the line through the points of s, lw thick on average, as a polygon of 2 x s->n points added to
 * out; empties s */
static void stroke(Pts *out, Pts *s, double lw, uint32_t seed, double wob, double rough)
{
    int n = s->bad || s->n < 2 ? 0 : s->n, first = out->n;
    double at = 0;
    for (int i = 0; i < 2 * n; i++) add(out, 0, 0);
    if (out->bad) n = 0;
    out->bad |= s->bad;
    for (int i = 0; i < n; i++) {
        Pt p = s->p[i], a = s->p[i ? i - 1 : 0], b = s->p[i < n - 1 ? i + 1 : n - 1];
        double dx = b.x - a.x, dy = b.y - a.y, d = sqrt(dx * dx + dy * dy);
        if (d == 0) d = 1;
        double nx = -dy / d, ny = dx / d;
        if (i) {
            double ex = p.x - a.x, ey = p.y - a.y;
            at += sqrt(ex * ex + ey * ey);
        }
        double o = wob * (1.3 * noise(seed, at / 74) + 0.42 * noise(seed + 1, at / 23));
        double w = lw * (1 + 0.36 * noise(seed + 3, at / 58) + 0.10 * noise(seed + 4, at / 13));
        w *= fmin(1, 0.25 + 0.125 * (i < n - 1 - i ? i : n - 1 - i));
        double le = w / 2 * (1 + rough * hash(seed + 5, i)), ri = w / 2 * (1 + rough * hash(seed + 6, i));
        out->p[first + i] = (Pt){ p.x + nx * (o + le), p.y + ny * (o + le) };
        out->p[first + 2 * n - 1 - i] = (Pt){ p.x + nx * (o - ri), p.y + ny * (o - ri) };
    }
    s->n = 0;
}

static void seg(Pts *s, double x0, double y0, double x1, double y1)
{
    double d = sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
    int k = (int)fmax(1, floor(d / 2 + 0.5));
    for (int i = 0; i < k; i++) add(s, x0 + (x1 - x0) * i / k, y0 + (y1 - y0) * i / k);
}

/* a quarter, clockwise: q 0 top right, 1 bottom right, 2 bottom left, 3 top left */
static void arc(Pts *s, double cx, double cy, double rx, double ry, int q)
{
    int k = (int)fmax(2, floor((rx + ry) * M_PI / 4 / 2 + 0.5));
    for (int i = 0; i < k; i++) {
        double a = (q - 1 + i / (double)k) * M_PI / 2;
        add(s, cx + rx * cos(a), cy + ry * sin(a));
    }
}

/* once round the box from a point on its top edge, and a little past the start */
static void loop(Pts *s, double x, double y, double w, double h, const double r[4], uint32_t seed)
{
    double m = fmin(w, h) / 2, c[8], j[9], jit = fmin(1.6, m / 12);
    for (int i = 0; i < 8; i++) c[i] = fmin(m, r[i / 2] * (1 + 0.28 * hash(seed + 20, i)));
    for (int i = 0; i < 9; i++) j[i] = jit * hash(seed + 30, i);
    double x0 = fmin(x + c[0] + fmin(18, w * 0.12), x + w - c[2]);
    seg(s, x0, y + j[0], x + w - c[2], y + j[1]);
    arc(s, x + w - c[2], y + c[3], c[2], c[3], 0);
    seg(s, x + w + j[2], y + c[3], x + w + j[3], y + h - c[5]);
    arc(s, x + w - c[4], y + h - c[5], c[4], c[5], 1);
    seg(s, x + w - c[4], y + h + j[4], x + c[6], y + h + j[5]);
    arc(s, x + c[6], y + h - c[7], c[6], c[7], 2);
    seg(s, x + j[6], y + h - c[7], x + j[7], y + c[1]);
    arc(s, x + c[0], y + c[1], c[0], c[1], 3);
    seg(s, x + c[0], y, fmin(x0 + 14, x + w * 0.7), y + fmin(3.4, m / 5) + j[8]);
}

/* ---- the three lines, at height 0 ---- */

/* what a line is made from. Its height on the page isn't part of it: the shape doesn't depend on
 * it (nor does ui_hand_seed), so a list that scrolls, or ten buttons of a column, find theirs */
enum { OUTLINE, LINE, SQUIGGLE };
typedef struct { double x, w, h, r[4], lw; uint32_t seed, kind; } Key;

static void outline(const Key *k, Pts *one, Pts *two)
{
    double in = k->lw / 2 + 0.2, x = k->x + in, y = in, w = k->w - 2 * in, h = k->h - 2 * in, q[4];
    if (w <= 2 || h <= 2) return;
    for (int i = 0; i < 4; i++) q[i] = fmax(0, k->r[i] - in);
    double side = fmin(w, h), wob = 1.35 * fmin(1, side / 40);
    Pts s = { 0 };
    loop(&s, x, y, w, h, q, k->seed);
    stroke(one, &s, k->lw, k->seed, wob, 0.15);
    if (side >= 22) {
        loop(&s, x + 1.1, y + 0.9, w - 1.8, h - 1.3, q, k->seed + 77);
        stroke(two, &s, k->lw * 0.6, k->seed + 77, 1.3 * wob, 0.15);
    }
    free(s.p);
}

static void line(const Key *k, Pts *out)
{
    Pts s = { 0 };
    double a = 0.5 * hash(k->seed + 30, 0), b = 0.5 * hash(k->seed + 30, 1);
    if (k->w <= 0) return;
    seg(&s, k->x, a, k->x + k->w, b);
    add(&s, k->x + k->w, b);
    stroke(out, &s, k->lw, k->seed, 0.6, 0.15);
    free(s.p);
}

static void squiggle(const Key *key, Pts *out)
{
    double x = key->x, w = key->w, lw = key->lw, amp = 1.8 * lw, length = 10.5 * lw, at = x;
    uint32_t seed = key->seed;
    Pts t = { 0 }, s = { 0 };
    if (w <= 0 || lw <= 0) return;
    add(&t, x, 0);
    for (int i = 0, up = 1; at < x + w; i++, up = -up) {
        double half = length / 2 * (1 + 0.34 * hash(seed + 9, i) + 0.16 * noise(seed + 12, i / 5.0));
        if (at + 1.5 * half > x + w) half = x + w - at;         /* the last one ends at the end */
        double a = amp * (1 + 0.38 * hash(seed + 10, i) + 0.25 * noise(seed + 13, i / 4.0));
        double base = 0.43 * amp * noise(seed + 11, (at - x) / 120);
        add(&t, at + half * (0.5 + 0.10 * hash(seed + 14, i)), base - up * a);
        if (t.bad || half <= 0) break;
        at += half;
    }
    add(&t, x + w, 0);
    for (int k = 0; !t.bad && k < t.n - 1; k++) {
        Pt a = t.p[k ? k - 1 : 0], b = t.p[k], c = t.p[k + 1], d = t.p[k + 2 < t.n ? k + 2 : t.n - 1];
        double ex = c.x - b.x, ey = c.y - b.y, c1 = b.x + (c.x - a.x) * 0.24, c2 = c.x - (d.x - b.x) * 0.24;
        int m = (int)fmax(3, floor(sqrt(ex * ex + ey * ey) / 1.8 + 0.5));
        for (int i = 0; i < m; i++) {
            double u = i / (double)m, v = 1 - u, f0 = v * v * v, f1 = 3 * v * v * u, f2 = 3 * v * u * u, f3 = u * u * u;
            add(&s, f0 * b.x + f1 * c1 + f2 * c2 + f3 * c.x, (f0 + f1) * b.y + (f2 + f3) * c.y);
        }
    }
    s.bad |= t.bad;
    add(&s, x + w, 0);
    stroke(out, &s, lw, seed, 0.2, 0.15);
    free(s.p);
    free(t.p);
}

/* ---- the lines drawn before ---- */

/* the polygons of one line: n points, the first n1 of them its first pass, all between lo and hi */
typedef struct Drawn { Key k; Pt *p, lo, hi; int n, n1; struct Drawn *newer, *older; } Drawn;

/* about 60 bytes for each pixel along a box's edge: a screen of rows and buttons is some 400 KB */
#define KEEP (4 << 20)

G_LOCK_DEFINE_STATIC(drawn);
static GHashTable *table;       /* Drawn by its key, all of it under the lock */
static Drawn *newest, *oldest;
static size_t kept;

static guint key_hash(gconstpointer v)
{
    uint32_t w[sizeof(Key) / 4], x = 2166136261u;
    memcpy(w, v, sizeof w);
    for (size_t i = 0; i < G_N_ELEMENTS(w); i++) x = (x ^ w[i]) * 16777619u, x ^= x >> 15;
    return x;
}

static gboolean key_equal(gconstpointer a, gconstpointer b) { return !memcmp(a, b, sizeof(Key)); }

static size_t size_of(const Drawn *d) { return sizeof *d + d->n * sizeof *d->p; }

static void unlink_drawn(Drawn *d)
{
    *(d->newer ? &d->newer->older : &newest) = d->older;
    *(d->older ? &d->older->newer : &oldest) = d->newer;
}

static void put_newest(Drawn *d)
{
    d->newer = NULL, d->older = newest;
    *(newest ? &newest->newer : &oldest) = d;
    newest = d;
}

/* the line for k, worked out the first time; NULL without memory. Under the lock */
static Drawn *cached(const Key *k)
{
    if (!table) table = g_hash_table_new(key_hash, key_equal);
    Drawn *d = g_hash_table_lookup(table, k);
    if (d) {
        unlink_drawn(d);
        put_newest(d);
        return d;
    }
    Pts one = { 0 }, two = { 0 };
    if (k->kind == OUTLINE) outline(k, &one, &two);
    else if (k->kind == LINE) line(k, &one);
    else squiggle(k, &one);
    int n1 = one.n;
    for (int i = 0; i < two.n; i++) add(&one, two.p[i].x, two.p[i].y);
    free(two.p);
    if (one.bad || two.bad || !(d = malloc(sizeof *d))) {
        free(one.p);
        return NULL;
    }
    Pt *p = one.n ? realloc(one.p, one.n * sizeof *p) : one.p;      /* no more than it needs */
    *d = (Drawn){ .k = *k, .p = p ? p : one.p, .n = one.n, .n1 = n1 };
    for (int i = 0; i < d->n; i++) {
        Pt q = d->p[i], *lo = &d->lo, *hi = &d->hi;
        *lo = i ? (Pt){ fmin(lo->x, q.x), fmin(lo->y, q.y) } : q;
        *hi = i ? (Pt){ fmax(hi->x, q.x), fmax(hi->y, q.y) } : q;
    }
    put_newest(d);
    g_hash_table_insert(table, &d->k, d);
    kept += size_of(d);
    while (kept > KEEP && oldest != d) {        /* the one drawn last stays, however long */
        Drawn *o = oldest;
        g_hash_table_remove(table, &o->k);
        unlink_drawn(o);
        kept -= size_of(o);
        free(o->p);
        free(o);
    }
    return d;
}

/* fill the line for k, y down the page, with the context's source; nothing to do where the clip
 * leaves none of it (a part of the page drawn again) */
static void draw(cairo_t *cr, const Key *k, double y)
{
    double x0, y0, x1, y1;
    cairo_new_path(cr);
    cairo_clip_extents(cr, &x0, &y0, &x1, &y1);
    G_LOCK(drawn);
    const Drawn *d = cached(k);
    if (d && (d->lo.x > x1 || d->hi.x < x0 || y + d->lo.y > y1 || y + d->hi.y < y0)) d = NULL;
    for (int i = 0; d && i < d->n; i++) {
        if (i == 0 || i == d->n1) {
            if (i) cairo_close_path(cr);
            cairo_move_to(cr, d->p[i].x, y + d->p[i].y);
        } else {
            cairo_line_to(cr, d->p[i].x, y + d->p[i].y);
        }
    }
    G_UNLOCK(drawn);
    cairo_close_path(cr);
    cairo_save(cr);
    cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
    cairo_fill(cr);
    cairo_restore(cr);
}

void ui_hand_outline(cairo_t *cr, double x, double y, double w, double h, const double r[4], double lw, uint32_t seed)
{
    draw(cr, &(Key){ x, w, h, { r[0], r[1], r[2], r[3] }, lw, seed, OUTLINE }, y);
}

void ui_hand_line(cairo_t *cr, double x, double y, double w, double lw, uint32_t seed)
{
    draw(cr, &(Key){ .x = x, .w = w, .lw = lw, .seed = seed, .kind = LINE }, y);
}

void ui_hand_squiggle(cairo_t *cr, double x, double y, double w, double lw, uint32_t seed)
{
    draw(cr, &(Key){ .x = x, .w = w, .lw = lw, .seed = seed, .kind = SQUIGGLE }, y);
}

uint32_t ui_hand_seed(double x, double w, double h)
{
    return (uint32_t)((int)floor(x + 0.5) * 31 + (int)floor(w + 0.5) * 7 + (int)floor(h + 0.5) * 13);
}
