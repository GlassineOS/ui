/* glassine-ui-hand.h: lines as a hand draws them (glassine-ui-hand.c), the same geometry as
 * python/glassine_ui/_hand.py. Each call fills the line with the context's source. Not installed,
 * but python/glassine_ui/_pencil.py calls these four by name: their arguments stay as they are.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef GLASSINE_UI_HAND_H
#define GLASSINE_UI_HAND_H

#include <cairo.h>
#include <stdint.h>

uint32_t ui_hand_seed(double x, double w, double h);
void ui_hand_outline(cairo_t *cr, double x, double y, double w, double h, const double r[4], double lw, uint32_t seed);
void ui_hand_line(cairo_t *cr, double x, double y, double w, double lw, uint32_t seed);
void ui_hand_squiggle(cairo_t *cr, double x, double y, double w, double lw, uint32_t seed);
#endif
