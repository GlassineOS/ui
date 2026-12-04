/* The fluid layout and its arranging (spec 004-fluid-layout) through the installed header, on
 * the plain tree: every guarantee of the layout, every arranging operation, the drag, the fit
 * check and the chrome's targets. No screen: the chrome is painted on an image surface. */
#include <glassine-ui-flex.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define NEAR(a, b) CHECK(fabs((a) - (b)) < 0.5)

static UiFlexNode *item(double mw, double nw, double mh, double nh)
{
    UiFlexNode *n = ui_flex_node_new(UI_FLEX_ITEM);
    n->min_w = mw, n->need_w = nw, n->min_h = mh, n->need_h = nh;
    return n;
}

static UiFlexNode *box(int kind, UiFlexNode *a, UiFlexNode *b, UiFlexNode *c)
{
    UiFlexNode *n = ui_flex_node_new(kind);
    n->c[n->nc++] = a;
    if (b)
        n->c[n->nc++] = b;
    if (c)
        n->c[n->nc++] = c;
    return n;
}

static const UiFlexPlaced *find(const UiFlexGrid *g, const void *n)
{
    for (int i = 0; i < g->n; i++)
        if (g->p[i].n == n)
            return &g->p[i];
    return NULL;
}

static void layout(void)
{
    /* three steps: minimum, then need by weight, then leftover to the growing */
    UiFlexNode *a = item(100, 300, 50, 50), *b = item(100, 200, 50, 50), *c = item(100, 100, 50, 50);
    UiFlexPlain t = { box(UI_FLEX_ROW, a, b, c) };
    UiFlexGrid g;
    ui_flex_solve(&ui_flex_plain_ops, &t, 320, 100, 0, NULL, &g);
    CHECK(g.n == 3 && !g.short_);
    NEAR(find(&g, a)->w + find(&g, b)->w + find(&g, c)->w + 20, 320);
    CHECK(find(&g, a)->w >= 100 && find(&g, b)->w >= 100 && find(&g, c)->w >= 100);
    /* enough for everything's need: each its need, the rest to all (a row) */
    ui_flex_solve(&ui_flex_plain_ops, &t, 800, 100, 0, NULL, &g);
    CHECK(!g.short_);
    NEAR(find(&g, a)->w + find(&g, b)->w + find(&g, c)->w + 20, 800);
    CHECK(find(&g, a)->w > 300 && find(&g, c)->w > 100);
    /* weight: b twice as heavy gets more of the middle step */
    t.root->c[1]->weight = 4;
    ui_flex_solve(&ui_flex_plain_ops, &t, 440, 100, 0, NULL, &g);
    CHECK(find(&g, b)->w - 100 > find(&g, a)->w - 100);
    /* too narrow: every minimum is kept and the shortfall said */
    ui_flex_solve(&ui_flex_plain_ops, &t, 250, 100, 0, NULL, &g);
    CHECK(g.short_);
    NEAR(g.deficit, 100 * 3 + 20 - 250);
    CHECK(find(&g, a)->w == 100 && find(&g, b)->w == 100);
    /* a column narrower than its widest child's minimum shows at the root */
    UiFlexPlain u = { box(UI_FLEX_COL, item(200, 200, 20, 20), item(50, 50, 20, 20), NULL) };
    ui_flex_solve(&ui_flex_plain_ops, &u, 150, 100, 0, NULL, &g);
    CHECK(g.short_ && g.deficit == 50);
    /* turned: a row that is a column when turned */
    UiFlexNode *r = box(UI_FLEX_ROW, item(50, 50, 30, 30), item(50, 50, 30, 30), NULL);
    r->land = UI_FLEX_COL;
    UiFlexPlain v = { r };
    ui_flex_solve(&ui_flex_plain_ops, &v, 400, 200, 0, NULL, &g);
    CHECK(g.p[0].y == g.p[1].y);
    ui_flex_solve(&ui_flex_plain_ops, &v, 400, 200, 1, NULL, &g);
    CHECK(g.p[0].x == g.p[1].x && g.p[1].y > g.p[0].y);
    /* a column gives leftover height only to the parts that grow */
    UiFlexNode *x = item(50, 50, 40, 40), *y = item(50, 50, 40, 40);
    y->grow = 1;
    UiFlexPlain w = { box(UI_FLEX_COL, x, y, NULL) };
    ui_flex_solve(&ui_flex_plain_ops, &w, 100, 300, 0, NULL, &g);
    NEAR(find(&g, x)->h, 40);
    NEAR(find(&g, y)->h, 250);
    ui_flex_node_free(t.root);
    ui_flex_node_free(u.root);
    ui_flex_node_free(r);
    ui_flex_node_free(w.root);
}

/* no solved rectangle leaves the page when the layout fits, for odd sizes and weights, both orientations */
static void no_overflow(void)
{
    for (int variant = 0; variant < 3; variant++) {
        UiFlexNode *a = item(101, 333, 57, 91), *b = item(73, 211, 63, 133), *c = item(89, 157, 41, 77), *d = item(67, 123, 59, 101);
        UiFlexNode *r = box(UI_FLEX_ROW, b, c, NULL), *root;
        r->land = UI_FLEX_COL;
        r->weight = 3;
        a->weight = 2, b->weight = 5, c->weight = 7, d->weight = variant + 1, d->grow = 1, a->grow = variant & 1;
        root = box(UI_FLEX_COL, a, r, d);
        root->land = UI_FLEX_ROW;
        UiFlexPlain t = { root };
        for (int land = 0; land < 2; land++)
            for (double w = 300; w < 1100; w += 13.37)
                for (double h = 330; h < 900; h += 17.71) {
                    UiFlexGrid g;
                    ui_flex_solve(&ui_flex_plain_ops, &t, w, h, land, NULL, &g);
                    if (g.short_)
                        continue;
                    for (int i = 0; i < g.n; i++)
                        CHECK(g.p[i].x >= 0 && g.p[i].y >= 0 && g.p[i].x + g.p[i].w <= w + 1e-9 && g.p[i].y + g.p[i].h <= h + 1e-9);
                }
        ui_flex_node_free(root);
    }
}

static int count(UiFlexPlain *t) { return ui_flex_items(&ui_flex_plain_ops, t->root); }

static void arranging(void)
{
    UiFlexNode *a = item(100, 100, 50, 50), *b = item(100, 100, 50, 50), *c = item(100, 100, 50, 50);
    UiFlexPlain t = { box(UI_FLEX_COL, box(UI_FLEX_ROW, a, b, NULL), c, NULL) };
    UiFlexArrange e;
    ui_flex_arrange_init(&e, &ui_flex_plain_ops, &t);
    CHECK(!e.dirty && e.drop_side == -1 && !e.sel);
    /* select an item; a row is no selection */
    e.target = t.root->c[0];
    ui_flex_act(&e, UI_FLEX_SELECT, 0);
    CHECK(e.sel == NULL);
    e.target = a;
    ui_flex_act(&e, UI_FLEX_SELECT, 0);
    CHECK(e.sel == a && !e.dirty);
    /* move: before the first does nothing, after swaps */
    CHECK(!ui_flex_act(&e, UI_FLEX_BEFORE, 0));
    CHECK(ui_flex_act(&e, UI_FLEX_AFTER, 0) && t.root->c[0]->c[0] == b && t.root->c[0]->c[1] == a && e.dirty);
    /* weight steps, 1..9 */
    CHECK(!ui_flex_act(&e, UI_FLEX_LESS, 0));
    for (int i = 0; i < 8; i++)
        CHECK(ui_flex_act(&e, UI_FLEX_MORE, 0));
    CHECK(a->weight == 9 && !ui_flex_act(&e, UI_FLEX_MORE, 0));
    /* grow, land, turn */
    ui_flex_act(&e, UI_FLEX_GROW, 0);
    CHECK(a->grow == 1);
    ui_flex_act(&e, UI_FLEX_LAND, 0);
    CHECK(t.root->c[0]->land == UI_FLEX_COL);
    ui_flex_act(&e, UI_FLEX_TURN, 0);
    CHECK(e.turned);
    ui_flex_act(&e, UI_FLEX_TURN, 0);
    /* drop a onto the right edge of c: a new row beside c, the old row is left with one */
    e.target = c;
    CHECK(ui_flex_act(&e, UI_FLEX_DROP, 1));
    CHECK(count(&t) == 3 && t.root->c[0] == b && t.root->c[1]->kind == UI_FLEX_ROW);
    CHECK(t.root->c[1]->c[0] == c && t.root->c[1]->c[1] == a);
    /* the drop onto itself and an unknown side do nothing */
    e.target = a;
    CHECK(!ui_flex_act(&e, UI_FLEX_DROP, 1));
    e.target = c;
    CHECK(!ui_flex_act(&e, UI_FLEX_DROP, 7));
    /* add next to the selection; the item is selected */
    UiFlexNode *d = item(50, 50, 20, 20);
    CHECK(ui_flex_add(&e, d) && e.sel == d && count(&t) == 4);
    CHECK(t.root->c[1]->c[2] == d);
    /* remove: the row with one left gives way, the selection goes */
    CHECK(ui_flex_act(&e, UI_FLEX_REMOVE, 0) && !e.sel && count(&t) == 3);
    e.sel = a;
    ui_flex_act(&e, UI_FLEX_REMOVE, 0);
    e.sel = c;
    ui_flex_act(&e, UI_FLEX_REMOVE, 0);
    CHECK(count(&t) == 1 && t.root->nc == 1 && t.root->c[0] == b);   /* the root stays a column of one item */
    ui_flex_node_free(t.root);

    /* done and cancel */
    UiFlexPlain u = { box(UI_FLEX_COL, item(300, 300, 50, 50), item(300, 300, 50, 50), NULL) };
    ui_flex_arrange_init(&e, &ui_flex_plain_ops, &u);
    CHECK(!ui_flex_cancel(&e, 0));              /* nothing changed: close */
    e.dirty = 1;
    CHECK(ui_flex_cancel(&e, 0) && !ui_flex_cancel(&e, 1));
    ui_flex_fit(&e, NULL, 200, 400, 400, 200, 0);
    CHECK(e.short_ && !e.short_turned && !ui_flex_done(&e));
    ui_flex_fit(&e, NULL, 400, 400, 400, 400, 0);
    CHECK(!e.short_ && ui_flex_done(&e));
    /* it fits upright but not turned: the message says so */
    ui_flex_fit(&e, NULL, 400, 400, 400, 80, 0);
    CHECK(e.short_ && e.short_turned);
    ui_flex_node_free(u.root);
}

static void dragging(void)
{
    UiFlexNode *a = item(100, 100, 50, 50), *b = item(100, 100, 50, 50);
    UiFlexPlain t = { box(UI_FLEX_ROW, a, b, NULL) };
    UiFlexArrange e;
    ui_flex_arrange_init(&e, &ui_flex_plain_ops, &t);
    UiFlexGrid g;
    ui_flex_solve(&ui_flex_plain_ops, &t, 410, 100, 0, NULL, &g);
    e.sel = a;
    const double ox = 12, oy = 72;
    const UiFlexPlaced *pa = find(&g, a), *pb = find(&g, b);
    CHECK(ui_flex_drop_at(&g, a, pb->x + 5, pb->y + 50, NULL) == 0);
    CHECK(ui_flex_drop_at(&g, a, pb->x + pb->w - 3, pb->y + 50, NULL) == 1);
    CHECK(ui_flex_drop_at(&g, a, 1000, 1000, NULL) == -1);
    CHECK(ui_flex_edge_steps(130, 10) == 2 && ui_flex_edge_steps(-70, 0) == -1 && ui_flex_edge_steps(20, 0) == 0);
    /* press in the middle: the item; at its lower right: the edge; outside: none */
    CHECK(ui_flex_press(&e, &g, ox + pa->x + 40, oy + pa->y + 40, ox, oy) == 1);
    CHECK(ui_flex_press(&e, &g, ox + pa->x + pa->w - 5, oy + pa->y + 40, ox, oy) == 2);
    CHECK(ui_flex_press(&e, &g, ox + 500, oy + 500, ox, oy) == 0);
    /* a short move: no marker; past the slop: a marker where it would land, once */
    ui_flex_press(&e, &g, ox + pa->x + 40, oy + pa->y + 40, ox, oy);
    CHECK(!ui_flex_motion(&e, &g, ox + pa->x + 50, oy + pa->y + 40, ox, oy) && !e.drop_target);
    double mx = ox + pb->x + pb->w - 3, my = oy + pb->y + 50;
    CHECK(ui_flex_motion(&e, &g, mx, my, ox, oy) && e.drop_target == b && e.drop_side == 1);
    CHECK(!ui_flex_motion(&e, &g, mx, my, ox, oy));
    /* released over it: applied, the item lands after b, the marker is gone */
    CHECK(ui_flex_release(&e, &g, mx, my, ox, oy) == (UI_FLEX_R_APPLIED | UI_FLEX_R_ACTED));
    CHECK(!e.drop_target && t.root->c[0] == b && t.root->c[1] == a && e.dirty);
    /* a short drag released: its marker goes, a tap follows */
    ui_flex_solve(&ui_flex_plain_ops, &t, 410, 100, 0, NULL, &g);
    pa = find(&g, a);
    ui_flex_press(&e, &g, ox + pa->x + 40, oy + pa->y + 40, ox, oy);
    e.drop_target = b;
    CHECK(ui_flex_release(&e, &g, ox + pa->x + 41, oy + pa->y + 40, ox, oy) == UI_FLEX_R_CLEARED && !e.drop_target);
    CHECK(ui_flex_release(&e, &g, 0, 0, ox, oy) == UI_FLEX_R_NONE);
    /* an edge dragged 130 px: two weight steps, applied when it lets go */
    ui_flex_press(&e, &g, ox + pa->x + pa->w - 5, oy + pa->y + 40, ox, oy);
    CHECK(e.drag == 2);
    CHECK(ui_flex_release(&e, &g, ox + pa->x + pa->w - 5 + 130, oy + pa->y + 40, ox, oy) == (UI_FLEX_R_APPLIED | UI_FLEX_R_ACTED));
    CHECK(a->weight == 3);
    /* a drag that runs nothing (an edge moved under a step, a drop onto no item) is applied, not acted */
    ui_flex_solve(&ui_flex_plain_ops, &t, 410, 100, 0, NULL, &g);
    pa = find(&g, a);
    ui_flex_press(&e, &g, ox + pa->x + pa->w - 5, oy + pa->y + 40, ox, oy);
    CHECK(ui_flex_release(&e, &g, ox + pa->x + pa->w - 5 + 25, oy + pa->y + 40, ox, oy) == UI_FLEX_R_APPLIED);
    CHECK(a->weight == 3);
    ui_flex_press(&e, &g, ox + pa->x + 40, oy + pa->y + 40, ox, oy);
    CHECK(ui_flex_release(&e, &g, ox + 800, oy + 800, ox, oy) == UI_FLEX_R_APPLIED);
    ui_flex_node_free(t.root);
}

struct hits { int n; struct { int op, arg; double x, y, w, h; } h[64]; };
static void sink(void *ud, double x, double y, double w, double h, int op, int arg)
{
    struct hits *s = ud;
    if (s->n < 64)
        s->h[s->n++] = (typeof(s->h[0])){ op, arg, x, y, w, h };
}
static const char *title(const void *n, void *ud) { return "Item"; }

static int dark(cairo_surface_t *sf, int x, int y)
{
    cairo_surface_flush(sf);
    const unsigned *p = (const unsigned *)(cairo_image_surface_get_data(sf) + y * cairo_image_surface_get_stride(sf) + x * 4);
    return (*p & 255) < 0x80;
}

static void chrome(void)
{
    static const char *const names[] = { "white", "editorial", "stationery" };
    for (int vi = 0; vi < 3; vi++) {
        const UiVoice *v = ui_voice_find(names[vi]);
        UiFlexLook k;
        ui_flex_look(v, &k);
        CHECK(k.paper == UI_RGB(0xffffff) && k.ink == UI_RGB(0x111111) && k.btn.px > 0);
        UiFlexNode *a = item(100, 100, 50, 50), *b = item(100, 100, 50, 50);
        UiFlexPlain t = { box(UI_FLEX_ROW, a, b, NULL) };
        UiFlexArrange e;
        ui_flex_arrange_init(&e, &ui_flex_plain_ops, &t);
        e.sel = a;
        UiFlexGrid grid;
        ui_flex_solve(&ui_flex_plain_ops, &t, 400, 200, 0, NULL, &grid);
        cairo_surface_t *sf = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 420, 400);
        cairo_t *cr = cairo_create(sf);
        cairo_set_source_rgb(cr, 1, 1, 1);
        cairo_paint(cr);
        for (int pass = 0; pass < 2; pass++) {
            UiGc g = { cr, pass, v };
            struct hits hs = { 0 };
            UiFlexSink s = { sink, &hs };
            ui_flex_marks(&g, &k, &ui_flex_words_default, &e, &grid, 10, 10, 420, title, NULL, &s);
            ui_flex_footbar(&g, &k, &ui_flex_words_default, &e, 420, 400 - UI_FLEX_BAR, NULL, NULL, 0, &s);
            if (pass == 0) {
                /* the layout pass gives the targets, in order: the tag's five, the bar's Add,
                 * Remove, Turned; none in the paint pass */
                CHECK(hs.n == 8);
                CHECK(hs.h[0].op == UI_FLEX_BEFORE && hs.h[4].op == UI_FLEX_SETTINGS && hs.h[5].op == UI_FLEX_ADD &&
                      hs.h[6].op == UI_FLEX_REMOVE && hs.h[7].op == UI_FLEX_TURN);
                /* the default look: the planner's sizes exactly */
                for (int i = 0; i < 5; i++)
                    CHECK(hs.h[i].w == 36 && hs.h[i].h == 38);
                for (int i = 5; i < hs.n; i++)
                    CHECK(hs.h[i].h == 40);
                CHECK(ui_flex_bar_h(&k) == UI_FLEX_BAR);
            } else
                CHECK(hs.n == 0);
        }
        /* the selected item's edge is drawn: ink at its border, white inside */
        CHECK(dark(sf, 10 + 1, 10 + 100));
        CHECK(!dark(sf, 10 + 60, 10 + 150));
        /* no item selected: Remove is off (no target); an empty page asks to add; a layout that
         * doesn't fit says so */
        e.sel = NULL;
        e.short_ = 1, e.deficit = 40;
        UiGc g0 = { cr, 0, v };
        struct hits hs = { 0 };
        UiFlexSink s = { sink, &hs };
        UiFlexGrid none = { .n = 0 };
        ui_flex_marks(&g0, &k, &ui_flex_words_default, &e, &none, 10, 10, 420, title, NULL, &s);
        CHECK(hs.n == 1 && hs.h[0].op == UI_FLEX_ADD && hs.h[0].h == 220);
        hs.n = 0;
        ui_flex_footbar(&g0, &k, &ui_flex_words_default, &e, 420, 343, NULL, NULL, 0, &s);
        CHECK(hs.n == 2 && hs.h[1].op == UI_FLEX_TURN);
        hs.n = 0;
        UiFlexExtra ex = { "Shipped", "M9 14L4 9", 70, 0 };
        ui_flex_footbar(&g0, &k, &ui_flex_words_default, &e, 420, 343, "Notes stay.", &ex, 1, &s);
        CHECK(hs.n == 3 && hs.h[2].op == 70);   /* Remove is off: no target */
        hs.n = 0;
        double top = ui_flex_sheet(&g0, &k, &ui_flex_words_default, 420, 400, 200, "A sheet", "What it does.", &s);
        CHECK(hs.n == 1 && hs.h[0].op == UI_FLEX_CLOSE && top > 400 - UI_FLEX_BAR - 200 + 66);
        /* a larger touch rule (48): every target of the tag, the bar and the sheet follows the look */
        UiFlexLook big = k;
        big.tag_pitch = 48, big.tag_h = 48, big.btn_h = 48;
        e.sel = a;
        e.short_ = 0;
        hs.n = 0;
        ui_flex_marks(&g0, &big, &ui_flex_words_default, &e, &grid, 10, 10, 420, title, NULL, &s);
        ui_flex_footbar(&g0, &big, &ui_flex_words_default, &e, 420, 400 - ui_flex_bar_h(&big), NULL, NULL, 0, &s);
        CHECK(hs.n == 8 && ui_flex_bar_h(&big) == 65);
        for (int i = 0; i < hs.n; i++)
            CHECK(hs.h[i].w >= 48 && hs.h[i].h == 48);
        for (int i = 1; i < 5; i++)
            CHECK(hs.h[i].x - hs.h[i - 1].x == 48);   /* the tag's buttons 48 apart */
        hs.n = 0;
        double top2 = ui_flex_sheet(&g0, &big, &ui_flex_words_default, 420, 400, 200, "A sheet", "What it does.", &s);
        CHECK(hs.n == 1 && hs.h[0].h == 48 && top2 > 0);
        cairo_destroy(cr);
        cairo_surface_destroy(sf);
        ui_flex_node_free(t.root);
    }
}

int main(void)
{
    layout();
    no_overflow();
    arranging();
    dragging();
    chrome();
    printf("flex       %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
