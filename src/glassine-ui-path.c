/* glassine-ui-path.c: the design's line icons given as SVG path data (24-unit square,
 * M L H V C S Q A Z, absolute and relative), stroked with round caps (glassine-ui.h
 * ui_icon_path). */
#include <ctype.h>
#include <math.h>
#include <stdlib.h>

#include "glassine-ui.h"

static void src(cairo_t *cr, ui_col c)
{
    cairo_set_source_rgba(cr, (c >> 16 & 255) / 255.0, (c >> 8 & 255) / 255.0, (c & 255) / 255.0, (c >> 24 & 255) / 255.0);
}

/* ---- the design's icons: SVG path data (M L H V C S Q A Z, absolute and relative) ---- */

static void arc_seg(cairo_t *cr, double x0, double y0, double rx, double ry, double phi, int large, int sweep, double x,
            double y)
{
    if (rx == 0 || ry == 0) {
        cairo_line_to(cr, x, y);
        return;
    }
    double cp = cos(phi), sp = sin(phi);
    double dx = (x0 - x) / 2, dy = (y0 - y) / 2;
    double x1 = cp * dx + sp * dy, y1 = -sp * dx + cp * dy;
    rx = fabs(rx), ry = fabs(ry);
    double l = x1 * x1 / (rx * rx) + y1 * y1 / (ry * ry);
    if (l > 1)
        rx *= sqrt(l), ry *= sqrt(l);
    double num = rx * rx * ry * ry - rx * rx * y1 * y1 - ry * ry * x1 * x1;
    double den = rx * rx * y1 * y1 + ry * ry * x1 * x1;
    double co = sqrt(fmax(0, num / den)) * (large == sweep ? -1 : 1);
    double cx1 = co * rx * y1 / ry, cy1 = -co * ry * x1 / rx;
    double cx = cp * cx1 - sp * cy1 + (x0 + x) / 2, cy = sp * cx1 + cp * cy1 + (y0 + y) / 2;
    double t1 = atan2((y1 - cy1) / ry, (x1 - cx1) / rx), t2 = atan2((-y1 - cy1) / ry, (-x1 - cx1) / rx);
    double dt = t2 - t1;
    if (sweep && dt < 0)
        dt += 2 * M_PI;
    else if (!sweep && dt > 0)
        dt -= 2 * M_PI;
    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    cairo_rotate(cr, phi);
    cairo_scale(cr, rx, ry);
    if (dt > 0)
        cairo_arc(cr, 0, 0, 1, t1, t1 + dt);
    else
        cairo_arc_negative(cr, 0, 0, 1, t1, t1 + dt);
    cairo_restore(cr);
}

static int num(const char **p, double *v)
{
    const char *s = *p;
    while (*s == ' ' || *s == ',')
        s++;
    char *e;
    *v = strtod(s, &e);
    if (e == s)
        return 0;
    *p = e;
    return 1;
}

static int flag(const char **p, int *v)
{
    const char *s = *p;
    while (*s == ' ' || *s == ',')
        s++;
    if (*s != '0' && *s != '1')
        return 0;
    *v = *s - '0';
    *p = s + 1;
    return 1;
}

static void path(cairo_t *cr, const char *d)
{
    double cx = 0, cy = 0, sx = 0, sy = 0, lx = 0, ly = 0;
    char cmd = 0;
    const char *p = d;
    cairo_new_path(cr);
    for (;;) {
        while (*p == ' ' || *p == ',')
            p++;
        if (!*p)
            break;
        if (isalpha((unsigned char)*p))
            cmd = *p++;
        int rel = islower((unsigned char)cmd);
        double a, b, c, e, f, g;
        int fl, fs;
        switch (toupper((unsigned char)cmd)) {
        case 'M':
            if (!num(&p, &a) || !num(&p, &b))
                return;
            if (rel)
                a += cx, b += cy;
            cairo_move_to(cr, a, b);
            cx = sx = lx = a, cy = sy = ly = b;
            cmd = rel ? 'l' : 'L';
            break;
        case 'L':
            if (!num(&p, &a) || !num(&p, &b))
                return;
            if (rel)
                a += cx, b += cy;
            if (a == cx && b == cy)
                a += 0.01; /* a dot: a round cap draws it */
            cairo_line_to(cr, a, b);
            cx = lx = a, cy = ly = b;
            break;
        case 'H':
            if (!num(&p, &a))
                return;
            if (rel)
                a += cx;
            cairo_line_to(cr, a, cy);
            cx = lx = a;
            break;
        case 'V':
            if (!num(&p, &a))
                return;
            if (rel)
                a += cy;
            cairo_line_to(cr, cx, a);
            cy = ly = a;
            break;
        case 'C':
            if (!num(&p, &a) || !num(&p, &b) || !num(&p, &c) || !num(&p, &e) || !num(&p, &f) || !num(&p, &g))
                return;
            if (rel)
                a += cx, b += cy, c += cx, e += cy, f += cx, g += cy;
            cairo_curve_to(cr, a, b, c, e, f, g);
            lx = c, ly = e, cx = f, cy = g;
            break;
        case 'S':
            if (!num(&p, &c) || !num(&p, &e) || !num(&p, &f) || !num(&p, &g))
                return;
            if (rel)
                c += cx, e += cy, f += cx, g += cy;
            a = 2 * cx - lx, b = 2 * cy - ly;
            cairo_curve_to(cr, a, b, c, e, f, g);
            lx = c, ly = e, cx = f, cy = g;
            break;
        case 'Q':
            if (!num(&p, &a) || !num(&p, &b) || !num(&p, &f) || !num(&p, &g))
                return;
            if (rel)
                a += cx, b += cy, f += cx, g += cy;
            cairo_curve_to(cr, cx + 2.0 / 3 * (a - cx), cy + 2.0 / 3 * (b - cy), f + 2.0 / 3 * (a - f),
                       g + 2.0 / 3 * (b - g), f, g);
            lx = a, ly = b, cx = f, cy = g;
            break;
        case 'A':
            if (!num(&p, &a) || !num(&p, &b) || !num(&p, &c) || !flag(&p, &fl) || !flag(&p, &fs) || !num(&p, &f) ||
                !num(&p, &g))
                return;
            if (rel)
                f += cx, g += cy;
            arc_seg(cr, cx, cy, a, b, c * M_PI / 180, fl, fs, f, g);
            cx = lx = f, cy = ly = g;
            break;
        case 'Z':
            cairo_close_path(cr);
            cx = lx = sx, cy = ly = sy;
            break;
        default:
            return;
        }
    }
}

void ui_icon_path(cairo_t *cr, const char *d, double x, double y, double px, ui_col c, double sw)
{
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_scale(cr, px / 24, px / 24);
    path(cr, d);
    src(cr, c);
    cairo_set_line_width(cr, sw > 0 ? sw : 1.6);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_stroke(cr);
    cairo_restore(cr);
}

