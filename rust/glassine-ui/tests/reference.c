/* reference.c: the C library drawing what tests/render.rs draw through the binding, and the C
 * values of the size, density and metrics calls. Run by the Rust tests; prints "key value" lines.
 *   reference cards DIR    DIR/NAME.raw: the surface bytes of every card; the numbers of the calls
 *   reference sizes        the size, density, snapping and metrics calls on a table of cases
 *   reference files DIR    reads the files the Rust test wrote in DIR
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glassine-ui.h>

#define NUM(k, v) printf("%s %.17g\n", k, (double)(v))
static const char *TEXT = "Warm light for reading at night, set by the clock and kept after a restart.";
static const char *LONG = "The quick brown fox jumps over the lazy dog, and then reads the long sentence once more to be sure.";

/* ---- examples/common/card.rs ---- */
static double content(UiGc *g, double x, double y, double w)
{
    const UiVoice *v = g->t;
    ui_icon(g, "weather-clear-symbolic", 20.0, x + 10.0, y + 12.0, v->ink);
    double h = 0;
    ui_text(g, &v->nameFont, "Frontlight", x + 28.0, y, 0, w - 28.0, v->ink, &h);
    y = y + fmax(h, 24.0) + 6.0;
    return y + ui_text_wrap(g, &v->nBodyFont, TEXT, x, y, w, 3, 1.4, v->sub);
}

static double settings_card(cairo_t *cr, const UiVoice *v, double x, double y, double w)
{
    double pad = 16.0, ix = x + pad, iw = w - 2.0 * pad;
    UiGc lay = { cr, 0, v };
    double h = content(&lay, ix, y + pad, iw) - y + pad + 40.0;
    UiGc p = { cr, 1, v };
    ui_box(&p, x, y, w, h, &v->card);
    double bottom = content(&p, ix, y + pad, iw);
    ui_hline(&p, ix, bottom + 8.0, iw, fmax((double)v->sepW, 1.0), v->sepC, 0);
    ui_text(&p, &v->nameFont, "Night mode", ix, bottom + 20.0, 0, 0.0, v->ink, NULL);
    ui_box(&p, x + w - pad - 48.0, bottom + 18.0, 48.0, 24.0, &v->togOn);
    return h;
}

static double settings_screen(cairo_t *cr, const UiVoice *v)
{
    UiGc p = { cr, 1, v };
    ui_fill_rect(&p, 0, 0, 360, 260, v->screenBg);
    return settings_card(cr, v, 12, 12, 336);
}

/* ---- tests/cards.rs: the coverage card ---- */
static int nrep;
static void rep(const char *what, double a, double b)
{
    printf("%s.%d %.17g %.17g\n", what, nrep++, a, b);
}

/* the calls that are right in both passes */
static void measure(UiGc *g)
{
    const UiVoice *v = g->t;
    double h = 0, w = ui_text(g, &v->nameFont, "Sample", 0, 0, 0, 0, v->ink, &h);
    rep("text", w, h);
    w = ui_text(g, &v->nameFont, LONG, 4, 4, 1, 40, v->ink, &h);
    rep("text-maxw", w, h);
    w = ui_text_w(g, &v->headFont, LONG, &h);
    rep("text_w", w, h);
    rep("wrap", ui_text_wrap(g, &v->nBodyFont, LONG, 0, 0, 150, 3, 1.4, v->ink), 0);
    rep("wrap0", ui_text_wrap(g, &v->nBodyFont, LONG, 0, 0, 100, 2, 0, v->ink), 0);
    rep("icon", ui_icon(g, "document-edit-symbolic", 24, 20, 20, v->ink), 0);
    rep("icon", ui_icon(g, "no-such-icon-xyz", 24, 20, 20, v->ink), 0);
    rep("icon_material", ui_icon_material(g, "star", 24, 60, 20, v->ink), 0);
    for (int use = UI_ACCENT_SMALL; use <= UI_FASTENER; use++)
        for (unsigned pick = 0; pick < 3; pick++) {
            double dw = -1, dh = -1;
            int ok = ui_decoration_size(v, use, pick, &dw, &dh);
            rep("decoration_size", ok ? dw : -1, ok ? dh : -1);
            rep("decoration", ui_decoration(g, use, pick, 40 + 60 * use, 100 + 20 * pick), ok);
        }
    for (unsigned pick = 0; pick < 3; pick++) rep("divider", ui_divider(g, pick, 8, 230 + pick, 200), 0);
    for (int pl = UI_UNDERLAY_CORNER; pl <= UI_UNDERLAY_PATTERN; pl++)
        rep("underlay", ui_underlay(g, pl, 1, 180, 60, 120, 80, 8), pl);
}

static void coverage_card(cairo_t *cr, const UiVoice *v)
{
    UiGc g = { cr, 1, v };
    nrep = 0;
    ui_fill_rect(&g, 0, 0, 360, 300, v->screenBg);
    ui_box(&g, 8, 8, 150, 60, &v->card);
    ui_box_bg(&g, 166, 8, 90, 60, &v->btn, v->accent);
    ui_rrect(&g, 264, 8, 40, 24, 6, v->ink);
    ui_stroke_rrect(&g, 264, 38, 40, 24, 6, 1.5, v->ink, 0);
    ui_stroke_rrect(&g, 310, 8, 40, 24, 6, 1.5, v->ink, 1);
    ui_stroke_rrect(&g, 310, 38, 40, 24, 6, 1.5, v->ink, 2);
    for (int i = 0; i < 5; i++) ui_hline(&g, 8, 76 + 14 * i, 160, 2, v->ink, i);
    ui_hatch(&g, 180, 76, 80, 60, 8, 135, 1.0, 6.0, v->ink);
    ui_text(&g, &v->nameFont, "Left", 8, 150, 0, 0, v->ink, NULL);
    ui_text(&g, &v->nameFont, "Centre", 180, 150, 1, 0, v->ink, NULL);
    ui_text(&g, &v->nameFont, "Right", 352, 150, 2, 0, v->ink, NULL);
    ui_text(&g, &v->nameFont, LONG, 8, 172, 0, 60, v->ink, NULL);
    ui_text_wrap(&g, &v->nBodyFont, LONG, 8, 196, 160, 3, 1.4, v->ink);
    ui_text_wrap(&g, &v->nBodyFont, LONG, 180, 196, 170, 2, 0, v->ink);
    UiFont bold = ui_font_with(&v->lbl, 700), big = ui_font_px(&v->lbl, 18);
    ui_text(&g, &bold, "Label", 8, 260, 0, 0, v->lblC, NULL);
    ui_text(&g, &big, "Label", 140, 260, 0, 0, v->lblC, NULL);
    ui_icon_path(cr, "M4 12 L20 12 M12 4 L12 20", 90, 273, 24, v->ink, 0);
    ui_icon_path(cr, "M4 4 h16 v16 H4 Z", 120, 273, 24, v->ink, 2.0);
    measure(&g);
    rep("font", ui_text_px(&bold), ui_text_px(&big));
}

static void layout_check(cairo_t *cr, cairo_surface_t *s, const UiVoice *v, const char *tag)
{
    UiGc lay = { cr, 0, v };
    nrep = 0;
    measure(&lay);
    cairo_surface_flush(s);
    const unsigned char *d = cairo_image_surface_get_data(s);
    size_t n = (size_t)cairo_image_surface_get_stride(s) * cairo_image_surface_get_height(s), nz = 0;
    for (size_t i = 0; i < n; i++) nz += d[i] != 0;
    printf("layout-untouched.%s %d\n", tag, nz == 0);
}

typedef void (*CardFn)(cairo_t *, const UiVoice *);

static void settings_fn(cairo_t *cr, const UiVoice *v) { printf("height %.17g\n", settings_screen(cr, v)); }

static void render(const char *dir, const char *card, const char *vname, const char *scheme, double scale, int w, int h, CardFn fn, int metrics)
{
    const UiVoice *v = ui_voice_in(vname, scheme);
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t *cr = cairo_create(s);
    cairo_scale(cr, scale, scale);
    if (metrics) ui_metrics_voice(v, 0.3, 1.25);
    char tag[200];
    snprintf(tag, sizeof tag, "%s-%s-%s", card, vname, scheme);
    printf("== %s\n", tag);
    fn(cr, v);
    if (metrics) ui_metrics_set(0, 1, 0, 0);
    cairo_destroy(cr);
    cairo_surface_flush(s);
    char path[400];
    snprintf(path, sizeof path, "%s/%s.raw", dir, tag);
    FILE *f = fopen(path, "wb");
    fwrite(cairo_image_surface_get_data(s), 1, (size_t)cairo_image_surface_get_stride(s) * h, f);
    fclose(f);
    cairo_surface_destroy(s);
}

static int cards(const char *dir)
{
    ui_draw_init();
    const char *schemes[] = { "eink", "paper" };
    for (int i = 0; i < ui_nvoices; i++)
        for (int k = 0; k < 2; k++) {
            const char *n = ui_voices[i]->name, *sc = schemes[k];
            render(dir, "settings", n, sc, 1, 360, 260, settings_fn, 0);
            render(dir, "settings-metrics", n, sc, 1, 360, 260, settings_fn, 1);
            render(dir, "settings-x1.6", n, sc, 1.6, 576, 416, settings_fn, 0);
            render(dir, "coverage", n, sc, 1, 360, 300, coverage_card, 0);
            render(dir, "coverage-x1.6", n, sc, 1.6, 576, 480, coverage_card, 0);
            /* the layout pass on a clean surface */
            const UiVoice *v = ui_voice_in(n, sc);
            cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 360, 300);
            cairo_t *cr = cairo_create(s);
            printf("== layout-%s-%s\n", n, sc);
            layout_check(cr, s, v, "x");
            cairo_destroy(cr);
            cairo_surface_destroy(s);
        }
    return 0;
}

/* ---- sizes ---- */
static int sizes(void)
{
    ui_draw_init();
    for (int p = 0; p <= 150; p += 5) printf("step_ok %d %d %d\n", p, ui_size_step_ok(p), ui_text_size_ok(p));
    const double pl[][4] = { { 1920, 1080, 508, 286 }, { 1872, 1404, 227, 170 }, { 1920, 1080, 160, 90 }, { 1920, 1080, 16, 9 },
        { 1920, 1080, 0, 0 }, { 3840, 2160, 600, 340 }, { 1404, 1872, 170, 227 }, { 100, 100, 1, 1 }, { 1000, 1000, 5, 5 }, { 800, 600, -1, 5 } };
    for (unsigned i = 0; i < sizeof pl / sizeof *pl; i++) {
        int src;
        double kept[] = { 0, 4.2, 120 };
        printf("plausible %u %d\n", i, ui_size_plausible(pl[i][0], pl[i][1], pl[i][2], pl[i][3]));
        for (int k = 0; k < 3; k++) {
            double d = ui_density(pl[i][0], pl[i][1], pl[i][2], pl[i][3], kept[k], &src);
            printf("density %u %d %.17g %d %s\n", i, k, d, src, ui_density_source_name(src));
        }
    }
    const double dens[] = { 4.464, 6.2, 8.2, 3.9, 10, 1.0, 12.34 };
    const int pct[] = { 80, 90, 100, 120, 110, 0 };
    for (unsigned i = 0; i < sizeof dens / sizeof *dens; i++)
        for (unsigned k = 0; k < sizeof pct / sizeof *pct; k++) {
            double f = ui_factor(dens[i], pct[k]);
            printf("factor %u %u %.17g %.17g\n", i, k, f, ui_mm_per_px(f, dens[i]));
        }
    char key[512];
    ui_output_key("Acme", "Panel 9", "SN1", "HDMI-A-1", key, sizeof key);
    printf("key %s\n", key);
    ui_output_key("Acme", NULL, "", "eDP-1", key, sizeof key);
    printf("key %s\n", key);
    ui_output_key(NULL, "Unknown", "", "DSI-1", key, sizeof key);
    printf("key %s\n", key);
    ui_output_key(NULL, NULL, NULL, NULL, key, sizeof key);
    printf("key %s\n", key);
    for (double px = 8; px <= 40; px += 4)
        printf("text_px_at %.17g %.17g %.17g\n", px, ui_text_px_at(px, 1.25, 16, 14, 0.3), ui_text_px_at(px, 1.5, 16, 0, 0));
    /* the process's metrics */
    double a, b, c, d;
    ui_metrics_get(&a, &b, &c, &d);
    printf("metrics0 %.17g %.17g %.17g %.17g %.17g\n", a, b, c, d, ui_min_tap());
    const UiVoice *v = ui_voice_in("editorial", "eink");
    ui_metrics_voice(v, 0.25, 1.3);
    ui_metrics_get(&a, &b, &c, &d);
    printf("metrics1 %.17g %.17g %.17g %.17g %.17g %.17g\n", a, b, c, d, ui_min_tap(), ui_grown_px(12));
    printf("grow %.17g %.17g %.17g %.17g\n", ui_grow(40, &v->nameFont, 1, 1.2), ui_grow(40, &v->nameFont, 2, 0), ui_grow(40, &v->nBodyFont, 0, 1.4), ui_text_px(&v->nBodyFont));
    ui_metrics_set(0.2, 1.1, 15, 13);
    ui_metrics_get(&a, &b, &c, &d);
    printf("metrics2 %.17g %.17g %.17g %.17g %.17g %.17g\n", a, b, c, d, ui_min_tap(), ui_grown_px(12));
    ui_metrics_set(0, 1, 0, 0);
    /* snapping */
    const double scales[] = { 1, 1.6, 1.8, 2.4, 2 };
    for (unsigned i = 0; i < sizeof scales / sizeof *scales; i++) {
        cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 10, 10);
        cairo_t *cr = cairo_create(s);
        cairo_scale(cr, scales[i], scales[i]);
        printf("snap %u %.17g %.17g %.17g %.17g %.17g %.17g %.17g\n", i, ui_dev_scale(cr), ui_snap_x(cr, 3.3), ui_snap_y(cr, 7.77),
               ui_snap_len(cr, 0.2), ui_snap_len(cr, -0.2), ui_snap_len(cr, 0), ui_snap_len(cr, 5.5));
        printf("device_px %u %d %d\n", i, ui_device_px(10.3, scales[i]), ui_device_px(0.4, scales[i]));
        cairo_destroy(cr);
        cairo_surface_destroy(s);
    }
    printf("scheme %s\n", ui_scheme());
    printf("find %s %s %s\n", ui_voice_find("nope")->name, ui_voice_find(NULL)->name, ui_voice_in("stationery", "x")->scheme);
    printf("fontinst %d %d\n", ui_font_installed(), ui_font_get());
    for (int i = 0; i < ui_nvoices; i++) printf("voice %s %s\n", ui_voices[i]->name, ui_voices[i]->title);
    for (int i = 0; i < ui_nsize_steps; i++) printf("size_step %d\n", ui_size_steps[i]);
    return 0;
}

/* ---- files ---- */
static int files(const char *dir)
{
    char p[600];
    snprintf(p, sizeof p, "%s/ui-size", dir);
    printf("size %d %d %d\n", ui_size_read(p, "HDMI-A-1"), ui_size_read(p, "DSI-1"), ui_size_read(p, "none"));
    snprintf(p, sizeof p, "%s/text-size", dir);
    printf("text %d\n", ui_text_size_read(p));
    snprintf(p, sizeof p, "%s/output-density", dir);
    printf("density %.17g %.17g\n", ui_output_density_read(p, "DSI-1"), ui_output_density_read(p, "none"));
    snprintf(p, sizeof p, "%s/font", dir);
    printf("font %d\n", ui_font_read(p));
    snprintf(p, sizeof p, "%s/output-scale", dir);
    UiOutputScale o[8];
    int n = ui_output_scale_read(p, o, 8);
    printf("scales %d\n", n);
    for (int i = 0; i < n && i < 8; i++) printf("scale %.17g %.17g %d %s\n", o[i].factor, o[i].density, o[i].source, o[i].key);
    UiOutputScale f;
    printf("find %d\n", ui_output_scale_find(p, "DSI-1", &f));
    printf("find %d\n", ui_output_scale_find(p, "none", &f));
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 2 && !strcmp(argv[1], "cards")) return cards(argv[2]);
    if (argc > 1 && !strcmp(argv[1], "sizes")) return sizes();
    if (argc > 2 && !strcmp(argv[1], "files")) return files(argv[2]);
    fprintf(stderr, "usage: reference cards DIR | sizes | files DIR\n");
    return 2;
}
