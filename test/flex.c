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
    /* press in the middle of the selected item: the item; outside everything: none */
    CHECK(ui_flex_press(&e, &g, ox + pa->x + 40, oy + pa->y + 40, ox, oy) == UI_FLEX_DRAG_ITEM);
    CHECK(ui_flex_press(&e, &g, ox + 500, oy + 500, ox, oy) == UI_FLEX_DRAG_NONE);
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
    /* a drop onto no item is applied, not acted */
    ui_flex_press(&e, &g, ox + pa->x + 40, oy + pa->y + 40, ox, oy);
    CHECK(ui_flex_release(&e, &g, ox + 800, oy + 800, ox, oy) == UI_FLEX_R_APPLIED);
    /* the pointer taken away: nothing shown, nothing applied */
    ui_flex_press(&e, &g, ox + pa->x + 40, oy + pa->y + 40, ox, oy);
    ui_flex_motion(&e, &g, mx, my, ox, oy);
    ui_flex_drag_cancel(&e);
    CHECK(!e.drag && !e.drop_target && ui_flex_release(&e, &g, mx, my, ox, oy) == UI_FLEX_R_NONE);
    ui_flex_node_free(t.root);
}

/* a row of two items whose content wants more than the page gives: the weights share what is left */
static UiFlexNode *wide(void) { return item(100, 600, 50, 50); }

static void relayout(UiFlexPlain *t, double w, double h, UiFlexGrid *g)
{
    ui_flex_solve(&ui_flex_plain_ops, t, w, h, 0, NULL, g);
}

static void gaps(void)
{
    const double ox = 12, oy = 72;
    UiFlexNode *a = wide(), *b = wide();
    UiFlexPlain t = { box(UI_FLEX_ROW, a, b, NULL) };
    UiFlexArrange e;
    ui_flex_arrange_init(&e, &ui_flex_plain_ops, &t);
    UiFlexGrid g;
    relayout(&t, 410, 200, &g);
    const UiFlexPlaced *pa = find(&g, a), *pb = find(&g, b);
    double c = (pa->x + pa->w + pb->x) / 2;     /* the gap's centre line */
    double my = oy + 100;
    UiFlexGapZone z[8];
    CHECK(ui_flex_gaps(&e, &g, z, 8) == 1 && z[0].vertical && fabs(z[0].w - UI_FLEX_GAP_ZONE) < 1e-9);
    NEAR(z[0].x + z[0].w / 2, c);
    /* the zone is 48 wide, centred on the gap, over both neighbours' borders, with nothing selected */
    CHECK(!e.sel);
    CHECK(ui_flex_press(&e, &g, ox + c - 23, my, ox, oy) == UI_FLEX_DRAG_GAP);
    CHECK(ui_flex_press(&e, &g, ox + c + 23, my, ox, oy) == UI_FLEX_DRAG_GAP);
    CHECK(ui_flex_press(&e, &g, ox + c - 25, my, ox, oy) == UI_FLEX_DRAG_NONE);
    CHECK(ui_flex_press(&e, &g, ox + c + 25, my, ox, oy) == UI_FLEX_DRAG_NONE);
    CHECK(ui_flex_press(&e, &g, ox + c, oy - 5, ox, oy) == UI_FLEX_DRAG_NONE);     /* above the page */
    CHECK(ui_flex_press(&e, &g, ox + 2, my, ox, oy) == UI_FLEX_DRAG_NONE);          /* the outer edge is no gap */
    CHECK(ui_flex_press(&e, &g, ox + 408, my, ox, oy) == UI_FLEX_DRAG_NONE);
    /* where the selected item's drag and the gap's zone overlap, the gap wins; outside it, the item's drag stays */
    e.sel = a;
    CHECK(ui_flex_press(&e, &g, ox + c - 20, my, ox, oy) == UI_FLEX_DRAG_GAP);
    CHECK(ui_flex_press(&e, &g, ox + c - 40, my, ox, oy) == UI_FLEX_DRAG_ITEM);
    e.sel = NULL;

    /* default weights have a scale: 1 : 1 is 5 : 5, nine positions, and the layout is unchanged by it */
    UiFlexGrid g5;
    a->weight = b->weight = 5;
    relayout(&t, 410, 200, &g5);
    NEAR(find(&g5, a)->w, pa->w);
    a->weight = b->weight = 0;
    CHECK(ui_flex_press(&e, &g, ox + c, my, ox, oy) == UI_FLEX_DRAG_GAP);
    CHECK(e.gap.n == 9 && e.gap.start == 4 && e.gap.cur == 4 && e.gap.wa[4] == 5 && e.gap.wb[4] == 5 && e.gap.scale == 5);
    for (int k = 0; k < 9; k++)
        CHECK(e.gap.wa[k] + e.gap.wb[k] == 10 && e.gap.wa[k] >= 1 && e.gap.wb[k] >= 1 && e.gap.wa[k] <= 9 && e.gap.wb[k] <= 9);
    for (int k = 1; k < 9; k++)
        CHECK(e.gap.pos[k] > e.gap.pos[k - 1]);
    CHECK(a->weight == 0 && b->weight == 0);   /* asking the layout changed nothing */
    /* under the slop: no divider, no change, the release is a tap */
    CHECK(!ui_flex_motion(&e, &g, ox + c + 10, my, ox, oy) && !e.gap.shown);
    CHECK(ui_flex_release(&e, &g, ox + c + 10, my, ox, oy) == UI_FLEX_R_NONE && !e.dirty);
    /* past the slop: the divider is shown at a snapped position, the tree and the layout stay */
    ui_flex_press(&e, &g, ox + c, my, ox, oy);
    UiFlexGrid before = g;
    CHECK(ui_flex_motion(&e, &g, ox + c + 60, my, ox, oy) && e.gap.shown);
    int cur = e.gap.cur;
    CHECK(cur > 4);
    CHECK(a->weight == 0 && b->weight == 0 && !e.dirty);
    relayout(&t, 410, 200, &g);
    CHECK(g.n == before.n);
    for (int i = 0; i < g.n; i++)
        CHECK(g.p[i].x == before.p[i].x && g.p[i].w == before.p[i].w);
    CHECK(!ui_flex_motion(&e, &g, ox + c + 61, my, ox, oy));       /* the same snapped position: nothing new to draw */
    /* the nearest position to where the pointer is: a pixel short of the next boundary stays */
    double want = e.gap.pos[4] + 60;
    for (int k = 0; k < 9; k++)
        CHECK(fabs(e.gap.pos[cur] - want) <= fabs(e.gap.pos[k] - want) + 1e-9);
    /* released: the pair's weights and the siblings' scale are set, once; the layout puts the divider where it was shown */
    double shown = e.gap.pos[cur];
    CHECK(ui_flex_release(&e, &g, ox + c + 60, my, ox, oy) == (UI_FLEX_R_APPLIED | UI_FLEX_R_ACTED) && e.dirty);
    CHECK(a->weight + b->weight == 10 && a->weight == e.gap.wa[cur] && !e.gap.shown);
    relayout(&t, 410, 200, &g);
    NEAR((find(&g, a)->x + find(&g, a)->w + find(&g, b)->x) / 2, shown);
    /* far past either end: the limits, 1 and 9, the sum kept */
    ui_flex_press(&e, &g, ox + c, my, ox, oy);
    pa = find(&g, a), pb = find(&g, b);
    double c2 = (pa->x + pa->w + pb->x) / 2;
    ui_flex_press(&e, &g, ox + c2, my, ox, oy);
    ui_flex_release(&e, &g, ox + c2 + 400, my, ox, oy);
    CHECK(a->weight == 9 && b->weight == 1);
    relayout(&t, 410, 200, &g);
    pa = find(&g, a), pb = find(&g, b);
    c2 = (pa->x + pa->w + pb->x) / 2;
    ui_flex_press(&e, &g, ox + c2, my, ox, oy);
    ui_flex_release(&e, &g, ox + c2 - 400, my, ox, oy);
    CHECK(a->weight == 1 && b->weight == 9);
    ui_flex_node_free(t.root);

    /* three siblings: the third is scaled with the pair, and at 9 nothing may scale */
    UiFlexNode *x = wide(), *y = wide(), *w3 = wide();
    UiFlexPlain t3 = { box(UI_FLEX_ROW, x, y, w3) };
    ui_flex_arrange_init(&e, &ui_flex_plain_ops, &t3);
    relayout(&t3, 800, 200, &g);
    pa = find(&g, x), pb = find(&g, y);
    c2 = (pa->x + pa->w + pb->x) / 2;
    ui_flex_press(&e, &g, ox + c2, my, ox, oy);
    ui_flex_release(&e, &g, ox + c2 + 400, my, ox, oy);
    CHECK(x->weight == 9 && y->weight == 1 && w3->weight == 5);
    x->weight = 2, y->weight = 3, w3->weight = 9;
    relayout(&t3, 800, 200, &g);
    pa = find(&g, x), pb = find(&g, y);
    c2 = (pa->x + pa->w + pb->x) / 2;
    ui_flex_press(&e, &g, ox + c2, my, ox, oy);
    CHECK(e.gap.scale == 1 && e.gap.n == 4);
    ui_flex_release(&e, &g, ox + c2 + 400, my, ox, oy);
    CHECK(x->weight == 4 && y->weight == 1 && w3->weight == 9);
    ui_flex_press(&e, &g, ox + c2, my, ox, oy);
    ui_flex_release(&e, &g, ox + c2 - 600, my, ox, oy);
    CHECK(x->weight == 1 && y->weight == 4 && w3->weight == 9);
    ui_flex_node_free(t3.root);

    /* a pair that is already at nine and nine has one position: it can't move */
    UiFlexNode *n1 = wide(), *n2 = wide();
    n1->weight = n2->weight = 9;
    UiFlexPlain t9 = { box(UI_FLEX_ROW, n1, n2, NULL) };
    ui_flex_arrange_init(&e, &ui_flex_plain_ops, &t9);
    relayout(&t9, 410, 200, &g);
    pa = find(&g, n1), pb = find(&g, n2);
    c2 = (pa->x + pa->w + pb->x) / 2;
    ui_flex_press(&e, &g, ox + c2, my, ox, oy);
    CHECK(e.gap.n == 1);
    CHECK(ui_flex_release(&e, &g, ox + c2 + 200, my, ox, oy) == UI_FLEX_R_APPLIED && !e.dirty && n1->weight == 9);
    ui_flex_node_free(t9.root);

    /* a column in which nothing grows: the weights change nothing, so the drag changes nothing */
    UiFlexNode *u = item(100, 100, 60, 60), *v = item(100, 100, 60, 60);
    UiFlexPlain tc = { box(UI_FLEX_COL, u, v, NULL) };
    ui_flex_arrange_init(&e, &ui_flex_plain_ops, &tc);
    relayout(&tc, 200, 400, &g);
    pa = find(&g, u), pb = find(&g, v);
    c2 = (pa->y + pa->h + pb->y) / 2;
    CHECK(ui_flex_press(&e, &g, ox + 100, oy + c2, ox, oy) == UI_FLEX_DRAG_GAP && !e.gap.vertical);
    CHECK(!ui_flex_motion(&e, &g, ox + 100, oy + c2 + 90, ox, oy) || e.gap.cur == e.gap.start);
    CHECK(ui_flex_release(&e, &g, ox + 100, oy + c2 + 90, ox, oy) == UI_FLEX_R_APPLIED && !e.dirty && u->weight == 0 && v->weight == 0);
    ui_flex_node_free(tc.root);
}

/* turned: a row that is a column when the screen is turned has a horizontal divider, and the grid's own orientation
 * is what the candidates are laid out in */
static void turned(void)
{
    const double ox = 12, oy = 72;
    UiFlexNode *a = item(60, 600, 60, 600), *b = item(60, 600, 60, 600);
    UiFlexNode *r = box(UI_FLEX_ROW, a, b, NULL);
    r->land = UI_FLEX_COL;
    UiFlexPlain t = { r };
    UiFlexArrange e;
    ui_flex_arrange_init(&e, &ui_flex_plain_ops, &t);
    UiFlexGrid g;
    ui_flex_solve(&ui_flex_plain_ops, &t, 300, 500, 1, NULL, &g);
    CHECK(g.land == 1 && g.w == 300 && g.h == 500);
    const UiFlexPlaced *pa = find(&g, a), *pb = find(&g, b);
    double c = (pa->y + pa->h + pb->y) / 2;
    CHECK(ui_flex_press(&e, &g, ox + 100, oy + c, ox, oy) == UI_FLEX_DRAG_GAP && !e.gap.vertical);
    ui_flex_motion(&e, &g, ox + 100, oy + c + 70, ox, oy);
    double shown = e.gap.pos[e.gap.cur];
    CHECK(e.gap.cur > e.gap.start);
    CHECK(ui_flex_release(&e, &g, ox + 100, oy + c + 70, ox, oy) & UI_FLEX_R_ACTED);
    ui_flex_solve(&ui_flex_plain_ops, &t, 300, 500, 1, NULL, &g);
    NEAR((find(&g, a)->y + find(&g, a)->h + find(&g, b)->y) / 2, shown);
    ui_flex_node_free(r);
}

/* nested trees: the gap of a column inside a row, the gap between two rows of a column, and where zones cross */
static void nested(void)
{
    const double ox = 12, oy = 72;
    UiFlexNode *a = wide(), *b = item(60, 400, 60, 400), *c = item(60, 400, 60, 400);
    UiFlexNode *col = box(UI_FLEX_COL, b, c, NULL);
    UiFlexPlain t = { box(UI_FLEX_ROW, a, col, NULL) };
    UiFlexArrange e;
    ui_flex_arrange_init(&e, &ui_flex_plain_ops, &t);
    UiFlexGrid g;
    relayout(&t, 700, 500, &g);
    UiFlexGapZone z[8];
    CHECK(ui_flex_gaps(&e, &g, z, 8) == 2);
    const UiFlexPlaced *pa = find(&g, a), *pb = find(&g, b), *pc = find(&g, c);
    double cv = (pa->x + pa->w + pb->x) / 2, ch = (pb->y + pb->h + pc->y) / 2;
    /* the column's own gap resizes its two items, over the column's width only */
    CHECK(ui_flex_press(&e, &g, ox + pb->x + 100, oy + ch, ox, oy) == UI_FLEX_DRAG_GAP && !e.gap.vertical && e.gap.parent == col);
    CHECK(ui_flex_press(&e, &g, ox + pb->x + 100, oy + ch + 30, ox, oy) == UI_FLEX_DRAG_NONE);
    /* the row's gap runs the whole height, past the column's gap */
    CHECK(ui_flex_press(&e, &g, ox + cv, oy + 10, ox, oy) == UI_FLEX_DRAG_GAP && e.gap.vertical && e.gap.parent == t.root);
    CHECK(ui_flex_press(&e, &g, ox + cv, oy + ch, ox, oy) == UI_FLEX_DRAG_GAP && e.gap.vertical);
    /* where the zones cross, the nearer centre line wins */
    CHECK(ui_flex_press(&e, &g, ox + pb->x + 2, oy + ch, ox, oy) == UI_FLEX_DRAG_GAP && !e.gap.vertical);
    CHECK(ui_flex_press(&e, &g, ox + cv + 1, oy + ch + 14, ox, oy) == UI_FLEX_DRAG_GAP && e.gap.vertical);
    /* dragging the column's gap changes b and c only */
    ui_flex_press(&e, &g, ox + pb->x + 100, oy + ch, ox, oy);
    ui_flex_release(&e, &g, ox + pb->x + 100, oy + ch + 200, ox, oy);
    CHECK(b->weight > c->weight && b->weight + c->weight == 10 && a->weight == 0 && col->weight == 0);
    CHECK(e.dirty);
    ui_flex_node_free(t.root);

    /* the gap between two rows of a column resizes those rows (their weights, the items keep theirs) */
    UiFlexNode *p = item(60, 400, 60, 400), *q = item(60, 400, 60, 400), *r = item(60, 400, 60, 400), *s = item(60, 400, 60, 400);
    UiFlexNode *r1 = box(UI_FLEX_ROW, p, q, NULL), *r2 = box(UI_FLEX_ROW, r, s, NULL);
    UiFlexPlain t2 = { box(UI_FLEX_COL, r1, r2, NULL) };
    ui_flex_arrange_init(&e, &ui_flex_plain_ops, &t2);
    r1->grow = r2->grow = 1;
    relayout(&t2, 500, 500, &g);
    UiFlexGapZone z2[8];
    CHECK(ui_flex_gaps(&e, &g, z2, 8) == 3);
    const UiFlexPlaced *pp = find(&g, p), *pr = find(&g, r);
    double cm = (pp->y + pp->h + pr->y) / 2;
    CHECK(ui_flex_press(&e, &g, ox + 250, oy + cm, ox, oy) == UI_FLEX_DRAG_GAP && e.gap.parent == t2.root && !e.gap.vertical);
    ui_flex_release(&e, &g, ox + 250, oy + cm - 150, ox, oy);
    CHECK(r1->weight < r2->weight && r1->weight + r2->weight == 10 && p->weight == 0 && q->weight == 0);
    relayout(&t2, 500, 500, &g);
    CHECK(find(&g, p)->h < find(&g, r)->h);
    ui_flex_node_free(t2.root);
}

struct hits { int n; struct { int op, arg; double x, y, w, h; } h[64]; };
static void sink(void *ud, double x, double y, double w, double h, int op, int arg)
{
    struct hits *s = ud;
    if (s->n < 64)
        s->h[s->n++] = (typeof(s->h[0])){ op, arg, x, y, w, h };
}
static const char *title(const void *n, void *ud) { return "Item"; }
static int has_opts(const void *n, void *ud) { return 1; }
static int no_opts(const void *n, void *ud) { return 0; }
/* an item has options when the program says so: here only the first of two */
static int first_opts(const void *n, void *ud) { return n == ud; }

static int dark(cairo_surface_t *sf, int x, int y)
{
    cairo_surface_flush(sf);
    const unsigned *p = (const unsigned *)(cairo_image_surface_get_data(sf) + y * cairo_image_surface_get_stride(sf) + x * 4);
    return (*p & 255) < 0x80;
}

static void chrome(void)
{
    static const char *const names[] = { "white", "editorial", "stationery", "scrapbook" };
    for (int vi = 0; vi < 4; vi++) {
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
            ui_flex_marks(&g, &k, &ui_flex_words_default, &e, &grid, 10, 10, 420, title, has_opts, NULL, &s);
            ui_flex_footbar(&g, &k, &ui_flex_words_default, &e, 420, 400 - UI_FLEX_BAR, NULL, NULL, 0, &s);
            if (pass == 0) {
                /* the layout pass gives the targets, in order: the tag's settings (the item has options), the
                 * bar's Add, Remove, Turned; none in the paint pass */
                CHECK(hs.n == 4);
                CHECK(hs.h[0].op == UI_FLEX_SETTINGS && hs.h[1].op == UI_FLEX_ADD && hs.h[2].op == UI_FLEX_REMOVE &&
                      hs.h[3].op == UI_FLEX_TURN);
                /* the default look: the planner's sizes exactly */
                CHECK(hs.h[0].w == 36 && hs.h[0].h == 38);
                for (int i = 1; i < hs.n; i++)
                    CHECK(hs.h[i].h == 40);
                CHECK(ui_flex_bar_h(&k) == UI_FLEX_BAR);
            } else
                CHECK(hs.n == 0);
        }
        /* the selected item's edge is drawn: ink at its border, white inside */
        CHECK(dark(sf, 10 + 3, 10 + 100));
        CHECK(!dark(sf, 10 + 60, 10 + 150));
        /* no item selected: Remove is off (no target); an empty page asks to add; a layout that
         * doesn't fit says so */
        e.sel = NULL;
        e.short_ = 1, e.deficit = 40;
        UiGc g0 = { cr, 0, v };
        struct hits hs = { 0 };
        UiFlexSink s = { sink, &hs };
        UiFlexGrid none = { .n = 0 };
        ui_flex_marks(&g0, &k, &ui_flex_words_default, &e, &none, 10, 10, 420, title, has_opts, NULL, &s);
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
        ui_flex_marks(&g0, &big, &ui_flex_words_default, &e, &grid, 10, 10, 420, title, has_opts, NULL, &s);
        ui_flex_footbar(&g0, &big, &ui_flex_words_default, &e, 420, 400 - ui_flex_bar_h(&big), NULL, NULL, 0, &s);
        CHECK(hs.n == 4 && ui_flex_bar_h(&big) == 65);
        for (int i = 0; i < hs.n; i++)
            CHECK(hs.h[i].w >= 48 && hs.h[i].h == 48);
        hs.n = 0;
        double top2 = ui_flex_sheet(&g0, &big, &ui_flex_words_default, 420, 400, 200, "A sheet", "What it does.", &s);
        CHECK(hs.n == 1 && hs.h[0].h == 48 && top2 > 0);
        /* "..." only for an item that has options: the program answers; without the callback no item has any */
        e.sel = a;
        e.drag = 0;
        const struct { int (*fn)(const void *, void *); void *ud; int want; } cases[] = {
            { NULL, NULL, 0 }, { no_opts, NULL, 0 }, { has_opts, NULL, 1 }, { first_opts, a, 1 }, { first_opts, b, 0 } };
        for (int ci = 0; ci < 5; ci++) {
            hs.n = 0;
            ui_flex_marks(&g0, &k, &ui_flex_words_default, &e, &grid, 10, 10, 420, title, cases[ci].fn, cases[ci].ud, &s);
            CHECK(hs.n == cases[ci].want && (!hs.n || hs.h[0].op == UI_FLEX_SETTINGS));
        }
        /* the grip of the gap is drawn when nothing is selected, a dragged gap shows its divider at the snapped
         * position, both weights where the tag shows them, and no tag */
        e.sel = NULL;
        e.short_ = 0;
        const UiFlexPlaced *ga = find(&grid, a), *gb = find(&grid, b);
        double gc = (ga->x + ga->w + gb->x) / 2;
        cairo_set_source_rgb(cr, 1, 1, 1);
        cairo_paint(cr);
        UiGc gp = { cr, 1, v };
        ui_flex_marks(&gp, &k, &ui_flex_words_default, &e, &grid, 10, 10, 420, title, has_opts, NULL, NULL);
        CHECK(dark(sf, (int)(10 + gc), 10 + (int)(ga->h / 2)));
        UiFlexGrid sg = grid;
        a->weight = b->weight = 0;
        e.sel = NULL;
        ui_flex_press(&e, &sg, 10 + gc, 10 + 100, 10, 10);
        ui_flex_motion(&e, &sg, 10 + gc + 60, 10 + 100, 10, 10);
        CHECK(e.gap.shown && e.gap.cur > e.gap.start);
        cairo_set_source_rgb(cr, 1, 1, 1);
        cairo_paint(cr);
        hs.n = 0;
        UiGc gl = { cr, 0, v };
        ui_flex_marks(&gl, &k, &ui_flex_words_default, &e, &sg, 10, 10, 420, title, has_opts, NULL, &s);
        CHECK(hs.n == 0);
        ui_flex_marks(&gp, &k, &ui_flex_words_default, &e, &sg, 10, 10, 420, title, has_opts, NULL, NULL);
        CHECK(dark(sf, (int)(10 + e.gap.pos[e.gap.cur]), 10 + 100));
        CHECK(!dark(sf, (int)(10 + gc), 10 + 100));         /* not at the old gap */
        char wa[32];
        snprintf(wa, sizeof wa, "%g", e.gap.wa[e.gap.cur]);
        CHECK(e.gap.wa[e.gap.cur] + e.gap.wb[e.gap.cur] == 10);
        ui_flex_release(&e, &sg, 10 + gc, 10 + 100, 10, 10);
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
    gaps();
    nested();
    turned();
    chrome();
    printf("flex       %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
