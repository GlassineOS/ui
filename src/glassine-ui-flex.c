/* glassine-ui-flex.c: the fluid layout and the arranging of it (glassine-ui-flex.h). */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "glassine-ui-flex.h"

/* ---- the layout ---- */

typedef struct { double min, need; } Mm;

/* what the solver reads an item's size from: the program's size() with its ctx, or the sizes a
 * layout already recorded in its grid (a gap drag asks what other weights would do without asking the
 * program again) */
typedef struct { void *ctx; const UiFlexGrid *cache; } Env;

static void item_size(const UiFlexOps *o, const Env *e, const void *n, int width, double *min, double *need)
{
    if (e->cache) {
        for (int i = 0; i < e->cache->n; i++) {
            const UiFlexPlaced *p = &e->cache->p[i];
            if (p->n == n) {
                *min = width ? p->min_w : p->min_h;
                *need = width ? p->need_w : p->need_h;
                return;
            }
        }
        *min = *need = 0;
        return;
    }
    o->size(e->ctx, n, width, min, need);
}

static int kind_of(const UiFlexOps *o, const void *n, int land)
{
    if (land) {
        int l = o->land(n);
        if (l != UI_FLEX_ITEM)
            return l;
    }
    return o->kind(n);
}

static Mm measure(const UiFlexOps *o, const void *n, int axis_w, int land, const Env *ctx)
{
    if (o->kind(n) == UI_FLEX_ITEM) {
        Mm r = { 0, 0 };
        item_size(o, ctx, n, axis_w, &r.min, &r.need);
        return r;
    }
    int along = (kind_of(o, n, land) == UI_FLEX_ROW) == (axis_w != 0);
    int nc = o->nkids(n);
    Mm r = { 0, 0 };
    for (int i = 0; i < nc; i++) {
        Mm k = measure(o, o->kid(n, i), axis_w, land, ctx);
        if (along) {
            r.min += k.min;
            r.need += k.need;
        } else {
            if (k.min > r.min)
                r.min = k.min;
            if (k.need > r.need)
                r.need = k.need;
        }
    }
    if (along && nc > 1) {
        r.min += o->gap * (nc - 1);
        r.need += o->gap * (nc - 1);
    }
    return r;
}

static int has_grow(const UiFlexOps *o, const void *n)
{
    if (o->grow(n))
        return 1;
    for (int i = 0, nc = o->nkids(n); i < nc; i++)
        if (has_grow(o, o->kid(n, i)))
            return 1;
    return 0;
}

#define MAXKIDS 16

static void place(const UiFlexOps *o, const void *n, double x, double y, double w, double h, int land, const Env *ctx,
                  UiFlexGrid *out)
{
    if (o->kind(n) == UI_FLEX_ITEM) {
        if (out->n < UI_FLEX_MAX) {
            UiFlexPlaced *p = &out->p[out->n++];
            *p = (UiFlexPlaced){ .n = n, .x = x, .y = y, .w = w, .h = h };
            item_size(o, ctx, n, 1, &p->min_w, &p->need_w);
            item_size(o, ctx, n, 0, &p->min_h, &p->need_h);
        }
        return;
    }
    int nc = o->nkids(n);
    if (nc > MAXKIDS)
        nc = MAXKIDS;
    int axis_w = kind_of(o, n, land) == UI_FLEX_ROW;
    double total = (axis_w ? w : h) - o->gap * (nc - 1);
    Mm it[MAXKIDS];
    double wt[MAXKIDS], s[MAXKIDS];
    int gr[MAXKIDS];
    double R = total;
    for (int i = 0; i < nc; i++) {
        const void *c = o->kid(n, i);
        it[i] = measure(o, c, axis_w, land, ctx);
        double cw = o->weight(c);
        wt[i] = cw > 0 ? cw : 1;
        gr[i] = axis_w ? 1 : has_grow(o, c);
        s[i] = it[i].min;
        R -= s[i];
    }
    if (R < 0) {
        out->short_ = 1;
        if (-R > out->deficit)
            out->deficit = round(-R);
    }
    for (int pass = 0; pass < 8 && R > 0.5; pass++) {
        double W = 0, used = 0;
        for (int i = 0; i < nc; i++)
            if (s[i] < it[i].need)
                W += wt[i];
        if (W <= 0)
            break;
        for (int i = 0; i < nc; i++)
            if (s[i] < it[i].need) {
                double add = R * wt[i] / W;
                if (add > it[i].need - s[i])
                    add = it[i].need - s[i];
                s[i] += add;
                used += add;
            }
        R -= used;
    }
    if (R > 0.5) {
        double W = 0;
        for (int i = 0; i < nc; i++)
            if (gr[i])
                W += wt[i];
        for (int i = 0; i < nc && W > 0; i++)
            if (gr[i])
                s[i] += R * wt[i] / W;
    }
    double p = axis_w ? x : y, need_all = o->gap * (nc > 0 ? nc - 1 : 0);
    for (int i = 0; i < nc; i++)
        need_all += s[i] > it[i].min ? s[i] : it[i].min;
    int fits = need_all <= (axis_w ? w : h) + 1e-9; /* short: the minimums are kept, past the end */
    for (int i = 0; i < nc; i++) {
        double sz = s[i] > it[i].min ? s[i] : it[i].min;
        const void *c = o->kid(n, i);
        /* start and size are rounded apart; when everything fits, a child ends no later than the
         * parent does (the rounded sizes could add up to a px or two more) */
        double end = axis_w ? x + w : y + h, a = round(p), l = round(sz);
        if (fits && a + l > end)
            l = a > end ? 0 : end - a;
        if (axis_w)
            place(o, c, a, y, l, h, land, ctx, out);
        else
            place(o, c, x, a, w, l, land, ctx, out);
        p += sz + o->gap;
    }
}

static void solve_env(const UiFlexOps *o, const void *tree, double w, double h, int land, const Env *ctx, UiFlexGrid *out)
{
    memset(out, 0, sizeof *out);
    out->w = w, out->h = h, out->land = land;
    const void *root = o->root(tree);
    if (!root)
        return;
    place(o, root, 0, 0, w, h, land, ctx, out);
    /* across both axes: a column narrower than its widest child's minimum, or a row lower
     * than its highest child's, shows at the root */
    Mm a = measure(o, root, 1, land, ctx), b = measure(o, root, 0, land, ctx);
    double dw = a.min - w, dh = b.min - h;
    if (dw > 0.5 || dh > 0.5) {
        out->short_ = 1;
        double d = round(dw > dh ? dw : dh);
        if (d > out->deficit)
            out->deficit = d;
    }
}

void ui_flex_solve(const UiFlexOps *o, const void *tree, double w, double h, int land, void *ctx, UiFlexGrid *out)
{
    Env e = { ctx, NULL };
    solve_env(o, tree, w, h, land, &e, out);
}

/* the layout of the tree as it is now, from the sizes `from` recorded: what other weights would give */
static void solve_again(const UiFlexOps *o, const void *tree, const UiFlexGrid *from, UiFlexGrid *out)
{
    Env e = { NULL, from };
    solve_env(o, tree, from->w, from->h, from->land, &e, out);
}

/* ---- the tree ---- */

static void *parent_in(const UiFlexOps *o, const void *root, const void *n, int *idx)
{
    if (!root || root == n)
        return NULL;
    for (int i = 0, nc = o->nkids(root); i < nc; i++) {
        void *c = o->kid(root, i);
        if (c == n) {
            if (idx)
                *idx = i;
            return (void *)root;
        }
        void *p = parent_in(o, c, n, idx);
        if (p)
            return p;
    }
    return NULL;
}

void *ui_flex_parent(const UiFlexOps *o, const void *tree, const void *n, int *idx)
{
    return parent_in(o, o->root(tree), n, idx);
}

int ui_flex_items(const UiFlexOps *o, const void *n)
{
    if (!n)
        return 0;
    if (o->kind(n) == UI_FLEX_ITEM)
        return 1;
    int k = 0;
    for (int i = 0, nc = o->nkids(n); i < nc; i++)
        k += ui_flex_items(o, o->kid(n, i));
    return k;
}

/* ---- arranging ---- */

void ui_flex_arrange_init(UiFlexArrange *a, const UiFlexOps *o, void *tree)
{
    memset(a, 0, sizeof *a);
    a->o = o;
    a->tree = tree;
    a->drop_side = -1;
}

int ui_flex_is_item(const UiFlexArrange *a, const void *n)
{
    return n && a->o->kind(n) == UI_FLEX_ITEM && ui_flex_parent(a->o, a->tree, n, NULL);
}

/* n leaves the tree; a row or column left with one child gives way to it, an empty one goes */
static void detach(UiFlexArrange *a, void *n)
{
    const UiFlexOps *o = a->o;
    void *tree = a->tree;
    int i;
    void *p = ui_flex_parent(o, tree, n, &i);
    if (!p)
        return;
    o->remove(p, i);
    while (p != o->root(tree) && o->nkids(p) <= 1) {
        int j;
        void *g = ui_flex_parent(o, tree, p, &j);
        if (!g)
            break;
        if (o->nkids(p) == 1) {
            void *only = o->kid(p, 0);
            if (!(o->weight(only) > 0))
                o->set_weight(only, o->weight(p));
            if (o->grow(p))
                o->set_grow(only, 1);
            o->set_kid(g, j, only);
            o->remove(p, 0);
            o->drop(p);
            break;
        }
        o->remove(g, j);
        o->drop(p);
        p = g;
    }
    /* a root with one row or column under it takes its place */
    void *root = o->root(tree);
    if (o->nkids(root) == 1 && o->kind(o->kid(root, 0)) != UI_FLEX_ITEM) {
        void *only = o->kid(root, 0);
        o->remove(root, 0);
        o->drop(root);
        o->set_weight(only, 0);
        o->set_root(tree, only);
    }
}

/* put n beside target: along target's parent when that runs the way asked, else in a new row
 * or column in target's place */
static int insert_by(UiFlexArrange *a, void *n, void *target, int side, int land)
{
    const UiFlexOps *o = a->o;
    int axis = side < 2 ? UI_FLEX_ROW : UI_FLEX_COL;
    int after = side == 1 || side == 3;
    int i;
    void *p = ui_flex_parent(o, a->tree, target, &i);
    if (!p)
        return 0;
    if (kind_of(o, p, land) == axis && o->nkids(p) < o->max_kids) {
        o->insert(p, after ? i + 1 : i, n);
        return 1;
    }
    void *w = o->make(a->tree, axis);
    if (!w)
        return 0;
    o->set_land(w, axis); /* stays the same kind when turned */
    o->set_weight(w, o->weight(target));
    o->set_grow(w, o->grow(target));
    o->set_weight(target, 0);
    o->insert(w, 0, after ? target : n);
    o->insert(w, 1, after ? n : target);
    o->set_kid(p, i, w);
    return 1;
}

int ui_flex_add(UiFlexArrange *a, void *item)
{
    const UiFlexOps *o = a->o;
    void *root = o->root(a->tree);
    if (ui_flex_items(o, root) >= UI_FLEX_MAX)
        return 0;
    int ok = 0;
    if (a->sel && ui_flex_parent(o, a->tree, a->sel, NULL)) {
        int i;
        void *p = ui_flex_parent(o, a->tree, a->sel, &i);
        if (o->nkids(p) < o->max_kids) {
            o->insert(p, i + 1, item);
            ok = 1;
        } else
            ok = insert_by(a, item, a->sel, kind_of(o, p, a->turned) == UI_FLEX_ROW ? 3 : 1, a->turned);
    } else if (o->nkids(root) < o->max_kids) {
        o->insert(root, o->nkids(root), item);
        ok = 1;
    }
    if (!ok)
        return 0;
    a->sel = item;
    a->dirty = 1;
    return 1;
}

int ui_flex_act(UiFlexArrange *a, int op, int arg)
{
    const UiFlexOps *o = a->o;
    void *s = ui_flex_is_item(a, a->sel) ? a->sel : NULL;
    switch (op) {
    case UI_FLEX_SELECT:
        a->sel = ui_flex_is_item(a, a->target) ? a->target : NULL;
        return 1;
    case UI_FLEX_REMOVE:
        if (!s)
            return 0;
        detach(a, s);
        o->drop(s);
        a->sel = NULL;
        a->dirty = 1;
        return 1;
    case UI_FLEX_TURN:
        a->turned = !a->turned;
        return 1;
    case UI_FLEX_GROW:
        if (!s)
            return 0;
        o->set_grow(s, !o->grow(s));
        a->dirty = 1;
        return 1;
    case UI_FLEX_LAND: {
        void *p = s ? ui_flex_parent(o, a->tree, s, NULL) : NULL;
        if (!p)
            return 0;
        int cur = o->land(p) == UI_FLEX_ITEM ? o->kind(p) : o->land(p);
        o->set_land(p, cur == UI_FLEX_ROW ? UI_FLEX_COL : UI_FLEX_ROW);
        a->dirty = 1;
        return 1;
    }
    case UI_FLEX_DROP: {
        if (!s || !ui_flex_is_item(a, a->target) || a->target == s || arg < 0 || arg > 3)
            return 0;
        void *t = a->target;
        detach(a, s);
        if (!insert_by(a, s, t, arg, a->turned)) {
            /* nowhere to put it: back at the end of the root */
            void *root = o->root(a->tree);
            if (o->nkids(root) < o->max_kids)
                o->insert(root, o->nkids(root), s);
            else {
                o->drop(s);
                a->sel = NULL;
            }
        }
        a->dirty = 1;
        return 1;
    }
    }
    return 0;
}

int ui_flex_done(const UiFlexArrange *a)
{
    return !a->short_;
}

int ui_flex_cancel(const UiFlexArrange *a, int asking)
{
    return a->dirty && !asking;
}

int ui_flex_drop_at(const UiFlexGrid *g, const void *sel, double x, double y, const void **target)
{
    for (int i = 0; i < g->n; i++) {
        const UiFlexPlaced *p = &g->p[i];
        if (p->n == sel || x < p->x || x >= p->x + p->w || y < p->y || y >= p->y + p->h)
            continue;
        double d[4] = { x - p->x, p->x + p->w - x, y - p->y, p->y + p->h - y };
        int side = 0;
        for (int k = 1; k < 4; k++)
            if (d[k] < d[side])
                side = k;
        if (target)
            *target = p->n;
        return side;
    }
    if (target)
        *target = NULL;
    return -1;
}

void ui_flex_turned_size(double W, double H, double sysbar, double *tw, double *th)
{
    *tw = H + sysbar;
    *th = W - sysbar;
}

void ui_flex_fit(UiFlexArrange *a, void *ctx, double w, double h, double tw, double th, int land)
{
    UiFlexGrid g;
    ui_flex_solve(a->o, a->tree, w, h, land, ctx, &g);
    a->short_ = g.short_;
    a->deficit = g.deficit;
    a->short_turned = 0;
    ui_flex_solve(a->o, a->tree, tw, th, !land, ctx, &g);
    if (g.short_ && !a->short_) {
        a->short_ = 1;
        a->deficit = g.deficit;
        a->short_turned = 1;
    }
}

/* ---- the gaps ----
 * The gap between two neighbouring children of a row or a column is the handle that resizes them. The
 * boxes of children that are rows or columns are those of the items under them, as laid out; which way
 * a pair lies (side by side or one under the other) is read from those boxes, so the program's
 * orientation needs no say. */

typedef struct { double x0, y0, x1, y1; int ok; } Box;

static void box_add(Box *b, const UiFlexPlaced *p)
{
    if (!b->ok) {
        *b = (Box){ p->x, p->y, p->x + p->w, p->y + p->h, 1 };
        return;
    }
    b->x0 = fmin(b->x0, p->x), b->y0 = fmin(b->y0, p->y);
    b->x1 = fmax(b->x1, p->x + p->w), b->y1 = fmax(b->y1, p->y + p->h);
}

static Box node_box(const UiFlexOps *o, const UiFlexGrid *g, const void *n)
{
    Box b = { 0 };
    if (o->kind(n) == UI_FLEX_ITEM) {
        for (int i = 0; i < g->n; i++)
            if (g->p[i].n == n)
                box_add(&b, &g->p[i]);
        return b;
    }
    for (int i = 0, nc = o->nkids(n); i < nc; i++) {
        Box k = node_box(o, g, o->kid(n, i));
        if (!k.ok)
            continue;
        if (!b.ok)
            b = k;
        else {
            b.x0 = fmin(b.x0, k.x0), b.y0 = fmin(b.y0, k.y0);
            b.x1 = fmax(b.x1, k.x1), b.y1 = fmax(b.y1, k.y1);
        }
    }
    return b;
}

typedef struct {
    void *parent;
    int idx;
    int vertical;               /* the divider is a vertical line: the neighbours lie side by side */
    double c, c0, c1;           /* its position across the axis, its extent along it */
    Box a, b;
} Gap;

static int collect_gaps(const UiFlexOps *o, const UiFlexGrid *g, void *n, Gap *out, int max, int cnt)
{
    if (o->kind(n) == UI_FLEX_ITEM)
        return cnt;
    int nc = o->nkids(n);
    if (nc > MAXKIDS)
        nc = MAXKIDS;
    Box bx[MAXKIDS];
    for (int i = 0; i < nc; i++)
        bx[i] = node_box(o, g, o->kid(n, i));
    for (int i = 0; i + 1 < nc && cnt < max; i++) {
        Box A = bx[i], B = bx[i + 1];
        if (!A.ok || !B.ok)
            continue;
        Gap *z = &out[cnt++];
        z->parent = n, z->idx = i, z->a = A, z->b = B;
        z->vertical = B.x0 - A.x1 > B.y0 - A.y1;
        if (z->vertical) {
            z->c = (A.x1 + B.x0) / 2;
            z->c0 = fmin(A.y0, B.y0), z->c1 = fmax(A.y1, B.y1);
        } else {
            z->c = (A.y1 + B.y0) / 2;
            z->c0 = fmin(A.x0, B.x0), z->c1 = fmax(A.x1, B.x1);
        }
    }
    for (int i = 0; i < nc; i++)
        cnt = collect_gaps(o, g, o->kid(n, i), out, max, cnt);
    return cnt;
}

int ui_flex_gaps(const UiFlexArrange *a, const UiFlexGrid *g, UiFlexGapZone *out, int max)
{
    Gap gp[UI_FLEX_MAX * 2];
    void *root = a->o->root(a->tree);
    int n = root ? collect_gaps(a->o, g, root, gp, UI_FLEX_MAX * 2, 0) : 0;
    for (int i = 0; i < n && i < max; i++) {
        const Gap *z = &gp[i];
        double h = UI_FLEX_GAP_ZONE / 2.0;
        out[i] = z->vertical ? (UiFlexGapZone){ z->c - h, z->c0, 2 * h, z->c1 - z->c0, 1, z->c, z->c0, z->c1 }
                             : (UiFlexGapZone){ z->c0, z->c - h, z->c1 - z->c0, 2 * h, 0, z->c, z->c0, z->c1 };
    }
    return n < max ? n : max;
}

/* the gap whose zone holds (px, py) (grid coordinates); where zones cross, the nearer centre line */
static const Gap *gap_at(const Gap *gp, int n, double px, double py)
{
    const Gap *best = NULL;
    double bd = 1e9;
    for (int i = 0; i < n; i++) {
        const Gap *z = &gp[i];
        double along = z->vertical ? px : py, across = z->vertical ? py : px;
        double d = fabs(along - z->c);
        if (d > UI_FLEX_GAP_ZONE / 2.0 || across < z->c0 || across > z->c1)
            continue;
        if (d < bd) {
            bd = d;
            best = z;
        }
    }
    return best;
}

static double eff_weight(const UiFlexOps *o, const void *n)
{
    double w = o->weight(n);
    return w > 0 ? w : 1;
}

/* the divider's position between the two neighbours in a layout */
static double divider_in(const UiFlexOps *o, const UiFlexGrid *g, const Gap *z)
{
    Box A = node_box(o, g, o->kid(z->parent, z->idx)), B = node_box(o, g, o->kid(z->parent, z->idx + 1));
    if (!A.ok || !B.ok)
        return z->c;
    return z->vertical ? (A.x1 + B.x0) / 2 : (A.y1 + B.y0) / 2;
}

/* A gap drag begins: the weights the pair may take and, for each, where the layout would put the
 * divider. Weights are shares of each other, so the siblings' weights are first multiplied by one whole
 * factor (none above 9) that gives the pair the most positions; the tree is changed only by the
 * release, and what is set here to ask the layout is put back. */
static void gap_begin(UiFlexArrange *a, const UiFlexGrid *g, const Gap *z)
{
    const UiFlexOps *o = a->o;
    UiFlexGapDrag *d = &a->gap;
    void *p = z->parent;
    int nc = o->nkids(p), i = z->idx;
    if (nc > MAXKIDS)
        nc = MAXKIDS;
    double raw[MAXKIDS], eff[MAXKIDS], maxw = 1;
    for (int j = 0; j < nc; j++) {
        raw[j] = o->weight(o->kid(p, j));
        eff[j] = eff_weight(o, o->kid(p, j));
        maxw = fmax(maxw, eff[j]);
    }
    double S = eff[i] + eff[i + 1];
    int fmax_ = (int)floor(9 / maxw + 1e-9), bestf = 1, bestn = 0;
    if (fmax_ < 1)
        fmax_ = 1;
    for (int f = 1; f <= fmax_; f++) {
        int sp = (int)lround(f * S);
        int lo = sp - 9 > 1 ? sp - 9 : 1, hi = sp - 1 < 9 ? sp - 1 : 9;
        if (hi - lo + 1 > bestn) {
            bestn = hi - lo + 1;
            bestf = f;
        }
    }
    int sp = (int)lround(bestf * S);
    if (sp < 2)
        sp = 2;
    int lo = sp - 9 > 1 ? sp - 9 : 1, hi = sp - 1 < 9 ? sp - 1 : 9;
    if (hi < lo)
        hi = lo;
    memset(d, 0, sizeof *d);
    d->vertical = z->vertical;
    d->c0 = z->c0, d->c1 = z->c1;
    memcpy(d->abox, (double[4]){ z->a.x0, z->a.y0, z->a.x1 - z->a.x0, z->a.y1 - z->a.y0 }, sizeof d->abox);
    memcpy(d->bbox, (double[4]){ z->b.x0, z->b.y0, z->b.x1 - z->b.x0, z->b.y1 - z->b.y0 }, sizeof d->bbox);
    d->n = hi - lo + 1;
    if (d->n > UI_FLEX_CAND)
        d->n = UI_FLEX_CAND;
    d->scale = bestf;
    d->parent = p;
    d->idx = i;
    int a0 = (int)lround(bestf * eff[i]);
    d->start = a0 < lo ? 0 : a0 > lo + d->n - 1 ? d->n - 1 : a0 - lo;
    for (int k = 0; k < d->n; k++) {
        d->wa[k] = lo + k;
        d->wb[k] = sp - (lo + k);
        if (k == d->start) {
            d->pos[k] = z->c;
            continue;
        }
        for (int j = 0; j < nc; j++)
            o->set_weight(o->kid(p, j), j == i ? d->wa[k] : j == i + 1 ? d->wb[k] : eff[j] * bestf);
        UiFlexGrid t;
        solve_again(o, a->tree, g, &t);
        d->pos[k] = divider_in(o, &t, z);
    }
    for (int j = 0; j < nc; j++)
        o->set_weight(o->kid(p, j), raw[j]);
    d->cur = d->start;
}

/* the candidate whose divider lies nearest where the pointer has taken it; at equal distance the one
 * that changes least, so a gap that can't move stays at the start */
static int gap_pick(const UiFlexGapDrag *d, double dx, double dy)
{
    double want = d->pos[d->start] + (d->vertical ? dx : dy);
    int best = d->start;
    for (int k = 0; k < d->n; k++) {
        double e = fabs(d->pos[k] - want), eb = fabs(d->pos[best] - want);
        if (e < eb - 1e-9 || (fabs(e - eb) <= 1e-9 && abs(k - d->start) < abs(best - d->start)))
            best = k;
    }
    return best;
}

int ui_flex_press(UiFlexArrange *a, const UiFlexGrid *g, double x, double y, double ox, double oy)
{
    a->drag = UI_FLEX_DRAG_NONE;
    a->gap.shown = 0;
    a->x0 = x;
    a->y0 = y;
    void *root = a->o->root(a->tree);
    Gap gp[UI_FLEX_MAX * 2];
    int ng = root ? collect_gaps(a->o, g, root, gp, UI_FLEX_MAX * 2, 0) : 0;
    const Gap *z = gap_at(gp, ng, x - ox, y - oy);
    if (z) {
        gap_begin(a, g, z);
        return a->drag = UI_FLEX_DRAG_GAP;
    }
    for (int i = 0; a->sel && i < g->n; i++) {
        const UiFlexPlaced *p = &g->p[i];
        if (p->n != a->sel)
            continue;
        double px = ox + p->x, py = oy + p->y;
        if (x >= px && x < px + p->w && y >= py && y < py + p->h)
            a->drag = UI_FLEX_DRAG_ITEM;
    }
    return a->drag;
}

int ui_flex_motion(UiFlexArrange *a, const UiFlexGrid *g, double x, double y, double ox, double oy)
{
    int moved = fabs(x - a->x0) >= UI_FLEX_SLOP || fabs(y - a->y0) >= UI_FLEX_SLOP;
    if (a->drag == UI_FLEX_DRAG_GAP) {
        UiFlexGapDrag *d = &a->gap;
        int shown = moved, cur = moved ? gap_pick(d, x - a->x0, y - a->y0) : d->start;
        if (shown == d->shown && cur == d->cur)
            return 0;
        d->shown = shown, d->cur = cur;
        return 1;
    }
    if (a->drag != UI_FLEX_DRAG_ITEM || !moved)
        return 0;
    const void *t = NULL;
    int side = ui_flex_drop_at(g, a->sel, x - ox, y - oy, &t);
    if (t == a->drop_target && side == a->drop_side)
        return 0;
    a->drop_target = t;
    a->drop_side = side;
    return 1;
}

void ui_flex_drag_cancel(UiFlexArrange *a)
{
    a->drag = UI_FLEX_DRAG_NONE;
    a->drop_target = NULL;
    a->drop_side = -1;
    a->gap.shown = 0;
}

int ui_flex_release(UiFlexArrange *a, const UiFlexGrid *g, double x, double y, double ox, double oy)
{
    int d = a->drag;
    a->drag = UI_FLEX_DRAG_NONE;
    int moved = fabs(x - a->x0) >= UI_FLEX_SLOP || fabs(y - a->y0) >= UI_FLEX_SLOP;
    if (d == UI_FLEX_DRAG_GAP) {
        UiFlexGapDrag *gd = &a->gap;
        int shown = gd->shown, acted = 0;
        gd->shown = 0;
        if (!moved)
            return shown ? UI_FLEX_R_CLEARED : UI_FLEX_R_NONE;
        int cur = gap_pick(gd, x - a->x0, y - a->y0);
        if (cur != gd->start) { /* the pair's weights, and the siblings' on the same scale */
            const UiFlexOps *o = a->o;
            void *p = gd->parent;
            int nc = o->nkids(p);
            if (nc > MAXKIDS)
                nc = MAXKIDS;
            double eff[MAXKIDS];
            for (int j = 0; j < nc; j++)
                eff[j] = eff_weight(o, o->kid(p, j));
            for (int j = 0; j < nc; j++)
                o->set_weight(o->kid(p, j), j == gd->idx ? gd->wa[cur] : j == gd->idx + 1 ? gd->wb[cur] : eff[j] * gd->scale);
            a->dirty = 1;
            acted = 1;
        }
        return UI_FLEX_R_APPLIED | (acted ? UI_FLEX_R_ACTED : 0);
    }
    if (d == UI_FLEX_DRAG_ITEM && moved) {
        a->drop_target = NULL;
        a->drop_side = -1;
        const void *t = NULL; /* the item: onto the nearest edge of the one under the pointer */
        int side = ui_flex_drop_at(g, a->sel, x - ox, y - oy, &t);
        if (side >= 0) {
            a->target = (void *)t;
            ui_flex_act(a, UI_FLEX_DROP, side);
        }
        return UI_FLEX_R_APPLIED | (side >= 0 ? UI_FLEX_R_ACTED : 0);
    }
    if (a->drop_target) { /* a short drag: no drop, the marker goes */
        a->drop_target = NULL;
        return UI_FLEX_R_CLEARED;
    }
    return UI_FLEX_R_NONE;
}

/* ---- the plain tree ---- */

UiFlexNode *ui_flex_node_new(int kind)
{
    UiFlexNode *n = calloc(1, sizeof *n);
    if (n) {
        n->kind = kind;
        n->land = kind;
    }
    return n;
}

void ui_flex_node_free(UiFlexNode *n)
{
    if (!n)
        return;
    for (int i = 0; i < n->nc; i++)
        ui_flex_node_free(n->c[i]);
    free(n);
}

UiFlexNode *ui_flex_node_clone(const UiFlexNode *n)
{
    UiFlexNode *c = n ? malloc(sizeof *c) : NULL;
    if (!c)
        return NULL;
    *c = *n;
    c->nc = 0;
    for (int i = 0; i < n->nc; i++) {
        UiFlexNode *k = ui_flex_node_clone(n->c[i]);
        if (k)
            c->c[c->nc++] = k;
    }
    return c;
}

static void *p_root(const void *t) { return ((const UiFlexPlain *)t)->root; }
static void p_set_root(void *t, void *n) { ((UiFlexPlain *)t)->root = n; }
static int p_kind(const void *n) { return ((const UiFlexNode *)n)->kind; }
static int p_land(const void *n) { return ((const UiFlexNode *)n)->land; }
static double p_weight(const void *n) { return ((const UiFlexNode *)n)->weight; }
static int p_grow(const void *n) { return ((const UiFlexNode *)n)->grow; }
static int p_nkids(const void *n) { return ((const UiFlexNode *)n)->nc; }
static void *p_kid(const void *n, int i) { return ((const UiFlexNode *)n)->c[i]; }
static void p_set_weight(void *n, double w) { ((UiFlexNode *)n)->weight = w; }
static void p_set_grow(void *n, int g) { ((UiFlexNode *)n)->grow = g; }
static void p_set_land(void *n, int k) { ((UiFlexNode *)n)->land = k; }
static void p_set_kid(void *n, int i, void *k) { ((UiFlexNode *)n)->c[i] = k; }

static void p_insert(void *n, int i, void *k)
{
    UiFlexNode *p = n;
    memmove(&p->c[i + 1], &p->c[i], (p->nc - i) * sizeof *p->c);
    p->c[i] = k;
    p->nc++;
}

static void p_remove(void *n, int i)
{
    UiFlexNode *p = n;
    memmove(&p->c[i], &p->c[i + 1], (p->nc - i - 1) * sizeof *p->c);
    p->nc--;
}

static void *p_make(void *t, int kind) { return ui_flex_node_new(kind); }
static void p_drop(void *n) { ui_flex_node_free(n); }

static void p_size(void *ctx, const void *item, int width, double *min, double *need)
{
    const UiFlexNode *n = item;
    *min = width ? n->min_w : n->min_h;
    *need = width ? n->need_w : n->need_h;
    if (*need < *min)
        *need = *min;
}

const UiFlexOps ui_flex_plain_ops = {
    .max_kids = 8, .gap = 10,
    .root = p_root, .set_root = p_set_root, .kind = p_kind, .land = p_land, .weight = p_weight, .grow = p_grow,
    .nkids = p_nkids, .kid = p_kid, .set_weight = p_set_weight, .set_grow = p_set_grow, .set_land = p_set_land,
    .set_kid = p_set_kid, .insert = p_insert, .remove = p_remove, .make = p_make, .drop = p_drop, .size = p_size,
};
