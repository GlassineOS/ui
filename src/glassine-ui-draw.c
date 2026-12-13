/* glassine-ui-draw.c: drawing in the voices (glassine-ui.h): boxes with the
 * design's hard-edged rings, Pango text, icons from the installed icon themes.
 *
 * Every call works in two passes (UiGc.paint): the layout pass only measures
 * (text sizes) so a card knows its height before its background is drawn; the
 * paint pass draws. Coordinates are logical px; the cairo context carries the
 * device scale.
 *
 * Icons: an index of /usr/share/icons/{glassine-mono,Adwaita,hicolor}, the Flatpak
 * exports' hicolor (system + user) and /usr/share/pixmaps built once (name -> best
 * file: theme order first, then SVG over the largest PNG). Each (icon, pixel size)
 * is rasterized once with librsvg and kept: an e-ink popup redraws often but with
 * the same few icons. Line art (glassine-mono) and -symbolic icons are used as a
 * mask and painted in the requested colour, so pressed (inverted) buttons invert
 * their icons too.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <glib.h>
#include <librsvg/rsvg.h>
#include <pango/pangocairo.h>
#include <pango/pangofc-fontmap.h>
#include <fontconfig/fontconfig.h>
#include "glassine-ui.h"
#include "glassine-ui-hand.h"

static PangoContext *pctx;
static GHashTable *icon_index;          /* name -> struct icon_file */
static GHashTable *icon_cache;          /* "name@devpx#mono" -> cairo_surface_t (or NULL: none) */

struct icon_file { char *path; int rank; int mono; };

static const char *const ICON_THEMES[] = { "glassine-mono", "Adwaita", "hicolor" };

/* rank: lower is better. theme * 10000, then SVG (0) before PNG (1000 - size) */
static void index_dir(const char *dir, int theme)
{
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        char p[1024];
        snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        struct stat s;
        if (stat(p, &s)) continue;
        if (S_ISDIR(s.st_mode)) { index_dir(p, theme); continue; }
        const char *dot = strrchr(e->d_name, '.');
        if (!dot || (strcmp(dot, ".svg") && strcmp(dot, ".png"))) continue;
        int size = 48, a, b;            /* .../NNxNN/... or .../NNxNN@2/... */
        for (const char *t = p; (t = strchr(t, '/')); t++)
            if (sscanf(t + 1, "%dx%d", &a, &b) == 2) size = a;
        int rank = theme * 10000 + (!strcmp(dot, ".svg") ? 0 : 1000 - (size > 999 ? 999 : size));
        char *name = g_strndup(e->d_name, dot - e->d_name);
        struct icon_file *old = g_hash_table_lookup(icon_index, name);
        if (old && old->rank <= rank) { g_free(name); continue; }
        struct icon_file *f = g_new(struct icon_file, 1);
        f->path = g_strdup(p);
        f->rank = rank;
        f->mono = theme == 0 || g_str_has_suffix(name, "-symbolic");
        g_hash_table_replace(icon_index, name, f);
    }
    closedir(d);
}

void ui_draw_init(void)
{
    if (pctx) return;                   /* once: a second call keeps the first's tables */
    PangoFontMap *fm = pango_cairo_font_map_get_default();
    pctx = pango_font_map_create_context(fm);
    cairo_font_options_t *o = cairo_font_options_create();
    cairo_font_options_set_antialias(o, CAIRO_ANTIALIAS_GRAY);      /* e-ink: no subpixel colour */
    cairo_font_options_set_hint_style(o, CAIRO_HINT_STYLE_SLIGHT);
    cairo_font_options_set_hint_metrics(o, CAIRO_HINT_METRICS_OFF);
    pango_cairo_context_set_font_options(pctx, o);
    cairo_font_options_destroy(o);

    icon_index = g_hash_table_new(g_str_hash, g_str_equal);
    icon_cache = g_hash_table_new(g_str_hash, g_str_equal);
    for (unsigned i = 0; i < sizeof ICON_THEMES / sizeof *ICON_THEMES; i++) {
        char p[256];
        snprintf(p, sizeof p, "/usr/share/icons/%s", ICON_THEMES[i]);
        index_dir(p, i);
    }
    /* Flatpak apps export their icons beside the system themes, not in them
     * (Chromium, LocalSend: PNG only, no glassine-mono icon -> none in the drawer,
     * ): hicolor's rank, after the system's own */
    index_dir("/var/lib/flatpak/exports/share/icons/hicolor", 2);
    const char *home = g_get_home_dir();
    if (home) {
        char p[512];
        snprintf(p, sizeof p, "%s/.local/share/flatpak/exports/share/icons/hicolor", home);
        index_dir(p, 2);
    }
    index_dir("/usr/share/pixmaps", 3);
}

static void src(cairo_t *cr, ui_col c)
{
    cairo_set_source_rgba(cr, ((c >> 16) & 255) / 255.0, ((c >> 8) & 255) / 255.0, (c & 255) / 255.0, (c >> 24) / 255.0);
}

static double rad(float r, double w, double h)
{
    double m = (w < h ? w : h) / 2;
    if (r == UI_HALF) return m;
    return r > m ? m : r < 0 ? 0 : r;
}

static void path_rr4(cairo_t *cr, double x, double y, double w, double h, const float r4[4], double grow)
{
    if (w <= 0 || h <= 0) return;
    double r[4];
    for (int i = 0; i < 4; i++) {
        double v = r4[i] > 0 ? r4[i] + grow : 0;
        r[i] = r4[i] == UI_HALF ? (w < h ? w : h) / 2 : rad(v < 0 ? 0 : v, w, h);   /* (v = -1 is not UI_HALF) */
    }
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r[1], y + r[1], r[1], -M_PI / 2, 0);
    cairo_arc(cr, x + w - r[2], y + h - r[2], r[2], 0, M_PI / 2);
    cairo_arc(cr, x + r[3], y + h - r[3], r[3], M_PI / 2, M_PI);
    cairo_arc(cr, x + r[0], y + r[0], r[0], M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

/* ---- whole device pixels ---------------------------------------------------------
 * Device px = logical x s + t, for a context that only scales (by the same factor
 * both ways) and moves; s includes the target's device scale. */
typedef struct { double s, tx, ty; } Snap;

static int snap_of(cairo_t *cr, Snap *n)
{
    cairo_matrix_t m;
    double dx = 1, dy = 1;
    cairo_get_matrix(cr, &m);
    cairo_surface_get_device_scale(cairo_get_target(cr), &dx, &dy);
    if (m.xy || m.yx || m.xx <= 0 || m.xx != m.yy || dx != dy || dx <= 0) return 0;
    n->s = m.xx * dx;
    n->tx = m.x0 * dx;
    n->ty = m.y0 * dy;
    return 1;
}

/* the same, only at a fractional scale: a whole scale draws the values as given */
static int snap_frac(cairo_t *cr, Snap *n)
{
    return snap_of(cr, n) && fabs(n->s - round(n->s)) > 1e-6;
}

static double snap_x(const Snap *n, double x) { return (round(x * n->s + n->tx) - n->tx) / n->s; }
static double snap_y(const Snap *n, double y) { return (round(y * n->s + n->ty) - n->ty) / n->s; }

static double snap_len(const Snap *n, double len)
{
    if (len == 0) return 0;
    double d = round(fabs(len) * n->s);
    return (len < 0 ? -1 : 1) * (d < 1 ? 1 : d) / n->s;
}

/* a rect's edges on device pixel edges; a side that had a length keeps at least one pixel */
static void snap_rect(const Snap *n, double *x, double *y, double *w, double *h)
{
    double x0 = snap_x(n, *x), x1 = snap_x(n, *x + *w), y0 = snap_y(n, *y), y1 = snap_y(n, *y + *h);
    if (*w > 0 && x1 - x0 < 0.5 / n->s) x1 = x0 + 1 / n->s;
    if (*h > 0 && y1 - y0 < 0.5 / n->s) y1 = y0 + 1 / n->s;
    *x = x0; *y = y0; *w = x1 - x0; *h = y1 - y0;
}

double ui_dev_scale(cairo_t *cr)
{
    double ux = 1, uy = 0, dx = 1, dy = 1;
    cairo_user_to_device_distance(cr, &ux, &uy);
    cairo_surface_get_device_scale(cairo_get_target(cr), &dx, &dy);
    return hypot(ux, uy) * dx;
}

double ui_snap_x(cairo_t *cr, double x) { Snap n; return snap_of(cr, &n) ? snap_x(&n, x) : x; }
double ui_snap_y(cairo_t *cr, double y) { Snap n; return snap_of(cr, &n) ? snap_y(&n, y) : y; }
double ui_snap_len(cairo_t *cr, double len) { Snap n; return snap_of(cr, &n) ? snap_len(&n, len) : len; }

/* a line round the box, drawn by hand, lw thick inside its edge */
static void pencil_box(cairo_t *cr, double x, double y, double w, double h, const float r4[4], double lw, ui_col c)
{
    double r[4];
    for (int i = 0; i < 4; i++) r[i] = rad(r4[i], w, h);
    src(cr, c);
    ui_hand_outline(cr, x, y, w, h, r, lw, ui_hand_seed(x, w, h));
}

void ui_box_bg(UiGc *g, double x, double y, double w, double h, const UiBox *b, ui_col bg)
{
    if (!g->paint || w <= 0 || h <= 0) return;
    cairo_t *cr = g->cr;
    Snap n;
    UiBox sb;
    if (snap_frac(cr, &n)) {            /* edges, border and rings on whole device pixels */
        snap_rect(&n, &x, &y, &w, &h);
        sb = *b;
        sb.bw = snap_len(&n, sb.bw);
        for (int i = 0; i < sb.nring; i++) {
            sb.ring[i].x = snap_len(&n, sb.ring[i].x);
            sb.ring[i].y = snap_len(&n, sb.ring[i].y);
            sb.ring[i].spread = snap_len(&n, sb.ring[i].spread);
        }
        b = &sb;
    }
    /* outer rings, bottom-most (last) first, never under the box itself */
    for (int i = b->nring - 1; i >= 0; i--) {
        const UiRing *r = &b->ring[i];
        if (r->inset || !r->c) continue;
        cairo_save(cr);
        cairo_set_fill_rule(cr, CAIRO_FILL_RULE_EVEN_ODD);
        cairo_rectangle(cr, x - 100, y - 100, w + 200, h + 200);
        path_rr4(cr, x, y, w, h, b->r, 0);
        cairo_clip(cr);
        path_rr4(cr, x + r->x - r->spread, y + r->y - r->spread, w + 2 * r->spread, h + 2 * r->spread, b->r, r->spread);
        src(cr, r->c);
        cairo_fill(cr);
        cairo_restore(cr);
    }
    if (bg) {
        path_rr4(cr, x, y, w, h, b->r, 0);
        src(cr, bg);
        cairo_fill(cr);
    }
    for (int i = b->nring - 1; i >= 0; i--) {
        const UiRing *r = &b->ring[i];
        if (!r->inset || !r->c) continue;
        if (r->inset == 2) {
            pencil_box(cr, x, y, w, h, b->r, r->spread, r->c);
            continue;
        }
        cairo_save(cr);
        path_rr4(cr, x, y, w, h, b->r, 0);
        cairo_clip(cr);
        cairo_set_fill_rule(cr, CAIRO_FILL_RULE_EVEN_ODD);
        path_rr4(cr, x, y, w, h, b->r, 0);
        path_rr4(cr, x + r->x + r->spread, y + r->y + r->spread, w - 2 * r->spread, h - 2 * r->spread, b->r, -r->spread);
        src(cr, r->c);
        cairo_fill(cr);
        cairo_restore(cr);
    }
    if (b->bw > 0 && b->bc) {
        if (b->dashed == 2) {
            pencil_box(cr, x, y, w, h, b->r, b->bw, b->bc);
        } else if (b->dashed) {
            cairo_save(cr);             /* the caller's line width and dash stay */
            path_rr4(cr, x + b->bw / 2, y + b->bw / 2, w - b->bw, h - b->bw, b->r, -b->bw / 2);
            double d[2] = { 3 * b->bw, 2 * b->bw };
            cairo_set_dash(cr, d, 2, 0);
            cairo_set_line_width(cr, b->bw);
            src(cr, b->bc);
            cairo_stroke(cr);
            cairo_restore(cr);
        } else {
            cairo_save(cr);
            cairo_set_fill_rule(cr, CAIRO_FILL_RULE_EVEN_ODD);
            path_rr4(cr, x, y, w, h, b->r, 0);
            path_rr4(cr, x + b->bw, y + b->bw, w - 2 * b->bw, h - 2 * b->bw, b->r, -b->bw);
            src(cr, b->bc);
            cairo_fill(cr);
            cairo_restore(cr);
        }
    }
}

void ui_box(UiGc *g, double x, double y, double w, double h, const UiBox *b) { ui_box_bg(g, x, y, w, h, b, b->bg); }

void ui_fill_rect(UiGc *g, double x, double y, double w, double h, ui_col c)
{
    if (!g->paint || !c) return;
    Snap n;
    if (snap_frac(g->cr, &n)) snap_rect(&n, &x, &y, &w, &h);
    cairo_rectangle(g->cr, x, y, w, h);
    src(g->cr, c);
    cairo_fill(g->cr);
}

void ui_rrect(UiGc *g, double x, double y, double w, double h, double r, ui_col c)
{
    if (!g->paint || !c) return;
    Snap n;
    if (snap_frac(g->cr, &n) && w > 0 && h > 0) snap_rect(&n, &x, &y, &w, &h);
    float r4[4] = { r, r, r, r };
    path_rr4(g->cr, x, y, w, h, r4, 0);
    src(g->cr, c);
    cairo_fill(g->cr);
}

void ui_stroke_rrect(UiGc *g, double x, double y, double w, double h, double r, double lw, ui_col c, int dashed)
{
    /* lw <= 0: nothing to stroke, and a { 0, 0 } dash would put cr in an error state */
    if (!g->paint || !c || lw <= 0) return;
    Snap n;
    if (snap_frac(g->cr, &n) && w > 0 && h > 0) {
        snap_rect(&n, &x, &y, &w, &h);
        lw = snap_len(&n, lw);
    }
    float r4[4] = { r, r, r, r };
    if (dashed == 2) {
        pencil_box(g->cr, x, y, w, h, r4, lw, c);
        return;
    }
    cairo_save(g->cr);                  /* the caller's line width and dash stay */
    path_rr4(g->cr, x + lw / 2, y + lw / 2, w - lw, h - lw, r4, -lw / 2);
    double d[2] = { 3 * lw, 2 * lw };
    cairo_set_dash(g->cr, d, dashed ? 2 : 0, 0);
    cairo_set_line_width(g->cr, lw);
    src(g->cr, c);
    cairo_stroke(g->cr);
    cairo_restore(g->cr);
}

/* dashed: 1 dashes (3:2), 2 dots (1:1, CSS "dotted" for thin rules), 3 a squiggle, 4 the pencil */
void ui_hline(UiGc *g, double x, double y, double w, double lw, ui_col c, int dashed)
{
    if (!g->paint || !c || lw <= 0) return;
    Snap n;
    if (snap_frac(g->cr, &n)) {         /* whole device pixels thick, its top on a pixel edge */
        lw = snap_len(&n, lw);
        y = snap_y(&n, y);
        if (dashed) {
            double x1 = snap_x(&n, x + w);
            x = snap_x(&n, x);
            w = x1 - x;
        }
    }
    if (!dashed) { ui_fill_rect(g, x, y, w, lw, c); return; }
    if (dashed >= 3) {                  /* drawn by hand */
        src(g->cr, c);
        (dashed == 3 ? ui_hand_squiggle : ui_hand_line)(g->cr, x, y + lw / 2, w, lw, ui_hand_seed(x, w, lw));
        return;
    }
    double d[2] = { dashed == 2 ? lw : 3 * lw, dashed == 2 ? lw : 2 * lw };
    cairo_save(g->cr);                  /* the caller's line width and dash stay */
    cairo_set_line_width(g->cr, lw);
    cairo_move_to(g->cr, x, y + lw / 2);
    cairo_set_dash(g->cr, d, 2, 0);
    cairo_line_to(g->cr, x + w, y + lw / 2);
    src(g->cr, c);
    cairo_stroke(g->cr);
    cairo_restore(g->cr);
}

void ui_hatch(UiGc *g, double x, double y, double w, double h, double r, double angle, double lw, double step, ui_col c)
{
    if (!g->paint || !c || w <= 0 || h <= 0 || step <= 0) return;
    cairo_t *cr = g->cr;
    cairo_save(cr);
    float r4[4] = { r, r, r, r };
    path_rr4(cr, x, y, w, h, r4, 0);
    cairo_clip(cr);
    /* CSS: 0deg points up, angles turn clockwise; the stripes run across that direction */
    double a = angle * M_PI / 180, dx = sin(a), dy = -cos(a);   /* the gradient's direction */
    double cx = x + w / 2, cy = y + h / 2, half = (fabs(w * dx) + fabs(h * dy)) / 2;
    Snap n;
    if (snap_frac(cr, &n) && lw > 0 && lw * n.s < 1) lw = 1 / n.s;
    cairo_set_line_width(cr, lw);
    for (double t = -half; t <= half + step; t += step) {
        double px_ = cx + dx * t, py = cy + dy * t, L = w + h;
        cairo_move_to(cr, px_ - dy * L, py + dx * L);
        cairo_line_to(cr, px_ + dy * L, py - dx * L);
    }
    src(cr, c);
    cairo_stroke(cr);
    cairo_restore(cr);
}

UiFont ui_font_with(const UiFont *f, int weight) { UiFont n = *f; n.weight = weight; return n; }
UiFont ui_font_px(const UiFont *f, float px) { UiFont n = *f; n.px = px; return n; }

/* ---- the person's font (spec 006) -------------------------------------------------- */

#define AUTOGRAPH "Autograph"
static int font_choice, font_there;
static struct { char family[64]; double ratio; } ratios[16];
static int nratios;

/* the mean height of five small letters of family at 100 px */
static double small_height(const char *family)
{
    static const char *const letter[] = { "x", "n", "o", "e", "a" };
    PangoContext *c = pango_font_map_create_context(pango_cairo_font_map_get_default());
    PangoLayout *l = pango_layout_new(c);
    PangoFontDescription *d = pango_font_description_new();
    pango_font_description_set_family(d, family);
    pango_font_description_set_absolute_size(d, 100 * PANGO_SCALE);
    pango_layout_set_font_description(l, d);
    double sum = 0;
    for (size_t i = 0; i < G_N_ELEMENTS(letter); i++) {
        PangoRectangle ink;
        pango_layout_set_text(l, letter[i], -1);
        pango_layout_get_extents(l, &ink, NULL);
        sum += ink.height;
    }
    pango_font_description_free(d);
    g_object_unref(l);
    g_object_unref(c);
    return sum / G_N_ELEMENTS(letter) / PANGO_SCALE;
}

/* Autograph's size for a text in family: 1 is the family's own */
static double autograph_ratio(const char *family)
{
    for (int i = 0; i < nratios; i++) if (!strcmp(ratios[i].family, family)) return ratios[i].ratio;
    double a = small_height(AUTOGRAPH), b = small_height(family), r = a > 0 && b > 0 ? b / a : 1;
    r = fmax(0.8, fmin(1.5, r));
    if (nratios < (int)G_N_ELEMENTS(ratios)) {
        snprintf(ratios[nratios].family, sizeof ratios[0].family, "%s", family);
        ratios[nratios++].ratio = r;
    }
    return r;
}

int ui_font_installed(void)
{
    /* Autograph is made anew as the person writes: its files get a new name, and the directory
     * a new time. The fonts are looked up again then, or the old file would be missed */
    static struct timespec seen;
    static int there = -1;
    struct stat st = { 0 };
    const char *x = getenv("XDG_DATA_HOME"), *h = getenv("HOME");
    char *dir = x && *x == '/' ? g_strdup_printf("%s/fonts/glassine-handwriting", x)
                               : g_strdup_printf("%s/.local/share/fonts/glassine-handwriting", h ? h : "");
    if (stat(dir, &st)) memset(&st, 0, sizeof st);
    g_free(dir);
    if (there >= 0 && st.st_mtim.tv_sec == seen.tv_sec && st.st_mtim.tv_nsec == seen.tv_nsec) return there;
    PangoFontMap *fm = pango_cairo_font_map_get_default();
    if (there >= 0 && PANGO_IS_FC_FONT_MAP(fm)) {
        FcInitReinitialize();
        pango_fc_font_map_set_config(PANGO_FC_FONT_MAP(fm), NULL);
        pango_fc_font_map_config_changed(PANGO_FC_FONT_MAP(fm));
    }
    seen = st.st_mtim;
    nratios = 0;
    there = 0;
    PangoFontFamily **fam = NULL;
    int n = 0;
    pango_font_map_list_families(fm, &fam, &n);
    for (int i = 0; i < n && !there; i++) there = !strcmp(pango_font_family_get_name(fam[i]), AUTOGRAPH);
    g_free(fam);
    return there;
}

void ui_font_set(int choice)
{
    font_choice = choice == UI_FONT_AUTOGRAPH;
    font_there = font_choice && ui_font_installed();
}

int ui_font_get(void) { return font_choice ? UI_FONT_AUTOGRAPH : UI_FONT_VOICE; }

/* is a text in family set in Autograph now? Never one that counts on a fixed width */
static int autograph(const char *family)
{
    return font_there && family && !strstr(family, "Mono") && !strstr(family, "mono");
}

static PangoLayout *layout(UiGc *g, const UiFont *f, const char *s, double maxw)
{
    ui_draw_init();                     /* if the caller didn't */
    if (!s) s = "";
    pango_cairo_update_context(g->cr, pctx);
    PangoLayout *l = pango_layout_new(pctx);
    PangoFontDescription *d = pango_font_description_new();
    int own = autograph(f->family);     /* it has no italic: a hand's slant is its own */
    pango_font_description_set_family(d, own ? AUTOGRAPH : f->family);
    int weight = f->weight ? f->weight : 400;   /* Autograph's one weight is thickened from bold on */
    pango_font_description_set_weight(d, own && weight > 500 ? 700 : weight);
    pango_font_description_set_style(d, f->italic && !own ? PANGO_STYLE_ITALIC : PANGO_STYLE_NORMAL);
    float px = ui_text_px(f);          /* the text size and the minimums; f->px itself otherwise */
    if (own) px *= autograph_ratio(f->family);
    pango_font_description_set_absolute_size(d, px * PANGO_SCALE);
    if (f->smallcaps) pango_font_description_set_variant(d, PANGO_VARIANT_SMALL_CAPS);
    pango_layout_set_font_description(l, d);
    pango_font_description_free(d);
    PangoAttrList *al = pango_attr_list_new();
    if (f->ls) pango_attr_list_insert(al, pango_attr_letter_spacing_new((int)(f->ls * px * PANGO_SCALE)));
    if (f->tcase == UI_CASE_UPPER) pango_attr_list_insert(al, pango_attr_text_transform_new(PANGO_TEXT_TRANSFORM_UPPERCASE));
    if (f->tcase == UI_CASE_LOWER) pango_attr_list_insert(al, pango_attr_text_transform_new(PANGO_TEXT_TRANSFORM_LOWERCASE));
    pango_layout_set_attributes(l, al);
    pango_attr_list_unref(al);
    pango_layout_set_text(l, s, -1);
    if (maxw > 0) {
        pango_layout_set_width(l, (int)(maxw * PANGO_SCALE));
        pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
    }
    return l;
}

double ui_text_w(UiGc *g, const UiFont *f, const char *s, double *h)
{
    PangoLayout *l = layout(g, f, s, 0);
    PangoRectangle lr;
    pango_layout_get_extents(l, NULL, &lr);
    g_object_unref(l);
    if (h) *h = lr.height / (double)PANGO_SCALE;
    return lr.width / (double)PANGO_SCALE;
}

double ui_text(UiGc *g, const UiFont *f, const char *s, double x, double y, int align, double maxw, ui_col c, double *h)
{
    PangoLayout *l = layout(g, f, s, maxw);
    PangoRectangle lr;
    pango_layout_get_extents(l, NULL, &lr);
    double w = lr.width / (double)PANGO_SCALE;
    if (h) *h = lr.height / (double)PANGO_SCALE;
    if (g->paint && c) {
        double ox = align == 1 ? x - w / 2 : align == 2 ? x - w : x;
        cairo_move_to(g->cr, ox - lr.x / (double)PANGO_SCALE, y);
        src(g->cr, c);
        pango_cairo_show_layout(g->cr, l);
    }
    g_object_unref(l);
    return w;
}

/* Pango spaces the lines of a layout on a scaled cairo context by the line-spacing factor
 * times the line's height in device pixels, not in the context's units: at scale 2 a factor
 * of 1.45 put the next line 2.9 lines down (an empty line in a wrapped paragraph). The
 * spacing of two lines is measured once per font, factor and scale, and pango is given
 * the factor that spaces them as at scale 1 (the same factor where pango does) */
static double lh_at(UiGc *g, const UiFont *f, double lh)
{
    static struct { double xx, yy, px, lh, out; int weight, italic, smallcaps; char family[64]; } memo[32];
    static int nmemo, next;
    cairo_matrix_t m;
    cairo_get_matrix(g->cr, &m);
    const char *fam = autograph(f->family) ? AUTOGRAPH : f->family ? f->family : "";
    double px = ui_text_px(f) * (fam == f->family || !*fam ? 1 : autograph_ratio(f->family));
    for (int i = 0; i < nmemo; i++)
        if (memo[i].xx == m.xx && memo[i].yy == m.yy && memo[i].px == px && memo[i].lh == lh && memo[i].weight == f->weight
            && memo[i].italic == f->italic && memo[i].smallcaps == f->smallcaps && !strcmp(memo[i].family, fam))
            return memo[i].out;
    PangoLayout *l = layout(g, f, "Ag\nAg", 0);
    PangoLayoutIter *it = pango_layout_get_iter(l);
    PangoRectangle a, b;
    pango_layout_iter_get_line_extents(it, NULL, &a);
    int two = pango_layout_iter_next_line(it);
    pango_layout_iter_free(it);
    pango_layout_set_line_spacing(l, lh);
    it = pango_layout_get_iter(l);
    pango_layout_iter_next_line(it);
    pango_layout_iter_get_line_extents(it, NULL, &b);
    pango_layout_iter_free(it);
    g_object_unref(l);
    double step = b.y / (double)PANGO_SCALE, want = lh * a.height / (double)PANGO_SCALE, out = lh;
    if (two && step > 0 && want > 0 && fabs(step / want - 1) > 0.02) out = lh * want / step;
    int i = nmemo < 32 ? nmemo++ : next++ % 32;
    memo[i].xx = m.xx, memo[i].yy = m.yy, memo[i].px = px, memo[i].lh = lh, memo[i].out = out;
    memo[i].weight = f->weight, memo[i].italic = f->italic, memo[i].smallcaps = f->smallcaps;
    snprintf(memo[i].family, sizeof memo[i].family, "%s", fam);
    return out;
}

double ui_text_wrap(UiGc *g, const UiFont *f, const char *s, double x, double y, double w, int maxlines, double lh, ui_col c)
{
    if (lh > 0) lh = lh_at(g, f, lh);
    PangoLayout *l = layout(g, f, s, 0);
    pango_layout_set_width(l, (int)(w * PANGO_SCALE));
    pango_layout_set_wrap(l, PANGO_WRAP_WORD_CHAR);
    pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
    pango_layout_set_height(l, -maxlines);
    if (lh > 0) pango_layout_set_line_spacing(l, lh);
    PangoRectangle lr;
    pango_layout_get_extents(l, NULL, &lr);
    double h = lr.height / (double)PANGO_SCALE;
    if (g->paint && c) {
        cairo_move_to(g->cr, x, y);
        src(g->cr, c);
        pango_cairo_show_layout(g->cr, l);
    }
    g_object_unref(l);
    return h;
}

/* rasterize an icon file at dev x dev device pixels */
static cairo_surface_t *raster(const char *path, int dev)
{
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, dev, dev);
    cairo_t *cr = cairo_create(s);
    int ok = 0;
    if (g_str_has_suffix(path, ".svg")) {
        RsvgHandle *h = rsvg_handle_new_from_file(path, NULL);
        if (h) {
            RsvgRectangle vp = { 0, 0, dev, dev };
            ok = rsvg_handle_render_document(h, cr, &vp, NULL);
            g_object_unref(h);
        }
    } else {
        cairo_surface_t *png = cairo_image_surface_create_from_png(path);
        if (cairo_surface_status(png) == CAIRO_STATUS_SUCCESS) {
            int pw = cairo_image_surface_get_width(png), ph = cairo_image_surface_get_height(png);
            double sc = (double)dev / (pw > ph ? pw : ph);
            cairo_scale(cr, sc, sc);
            cairo_set_source_surface(cr, png, 0, 0);
            cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
            cairo_paint(cr);
            ok = 1;
        }
        cairo_surface_destroy(png);
    }
    cairo_destroy(cr);
    if (!ok) { cairo_surface_destroy(s); return NULL; }
    return s;
}

int ui_icon(UiGc *g, const char *name, double px, double cx, double cy, ui_col c)
{
    if (!name || !*name) return 0;
    ui_draw_init();                     /* if the caller didn't */
    double sx = 1, sy = 0;
    cairo_user_to_device_distance(g->cr, &sx, &sy);   /* device px per logical px */
    int dev = (int)lround(px * sx);
    const char *path = NULL;
    int mono = 0;
    if (name[0] == '/') {
        path = name;
        mono = strstr(name, "/glassine-mono/") || strstr(name, "-symbolic");
    } else {
        struct icon_file *f = g_hash_table_lookup(icon_index, name);
        if (!f) return 0;
        path = f->path;
        mono = f->mono;
    }
    /* rasterized (and kept) in the layout pass too, so that both passes agree
     * on a file that is missing or doesn't render */
    char key[1100];
    snprintf(key, sizeof key, "%s@%d", path, dev);
    cairo_surface_t *s;
    if (!g_hash_table_lookup_extended(icon_cache, key, NULL, (gpointer *)&s)) {
        s = raster(path, dev);
        g_hash_table_insert(icon_cache, g_strdup(key), s);
    }
    if (!s) return 0;
    if (!g->paint) return 1;
    cairo_t *cr = g->cr;
    cairo_save(cr);
    /* snap to whole device pixels: crisp line art */
    double dx = cx - px / 2, dy = cy - px / 2;
    cairo_user_to_device(cr, &dx, &dy);
    cairo_identity_matrix(cr);
    dx = round(dx); dy = round(dy);
    if (mono) {
        src(cr, c);
        cairo_mask_surface(cr, s, dx, dy);
    } else {
        cairo_set_source_surface(cr, s, dx, dy);
        cairo_paint(cr);
    }
    cairo_restore(cr);
    return 1;
}
