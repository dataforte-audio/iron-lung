/*
 * Iron Lung - faceplate concept studies.
 *
 * Four competing full-bleed artworks for the compressor, drawn with the
 * same cairo vocabulary the plugin ships with (paths, gradients, no
 * bitmaps) at the real design size (340 x 540). One proposed control
 * layout in all four: four knobs in a row on the machine's plate at
 * y=300, the VCA lever below, the CHECK lamp as the machine's lamp, the
 * footswitch on the floor.
 *
 *   build:  g++ -O2 -std=c++17 -o build/concepts design/concepts.cpp \
 *                $(pkg-config --cflags --libs cairo)
 *   render: build/concepts design/concepts
 *
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "../plugins/IronLung/BrandPath.hpp"
#include "../plugins/IronLung/MakerPath.hpp"

#include <cairo.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace il_concept {

constexpr double W = 340.0, H = 540.0;

struct RGB { double r, g, b; };
inline void set(cairo_t* cr, const RGB& c, double a = 1.0)
{ cairo_set_source_rgba(cr, c.r, c.g, c.b, a); }

inline void rrect(cairo_t* cr, double x, double y, double w, double h, double r)
{
    cairo_new_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2);
    cairo_arc(cr, x + r, y + h - r, r, M_PI / 2, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

inline void ell(cairo_t* cr, double x, double y, double rx, double ry)
{
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_scale(cr, rx, ry);
    cairo_arc(cr, 0, 0, 1, 0, 2 * M_PI);
    cairo_restore(cr);
}

inline void ellf(cairo_t* cr, double x, double y, double rx, double ry,
                 const RGB& c, double a = 1.0)
{ ell(cr, x, y, rx, ry); set(cr, c, a); cairo_fill(cr); }

enum Align { kLeft, kCenter, kRight };
inline void text(cairo_t* cr, const char* s, double x, double y, double size,
                 const RGB& c, Align al = kCenter, bool bold = true,
                 const char* fam = "DejaVu Sans Condensed")
{
    cairo_save(cr);
    cairo_select_font_face(cr, fam, CAIRO_FONT_SLANT_NORMAL,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_text_extents_t e;
    cairo_text_extents(cr, s, &e);
    double x0 = x;
    if (al == kCenter) x0 = x - e.x_advance / 2;
    else if (al == kRight) x0 = x - e.x_advance;
    cairo_move_to(cr, x0, y);
    set(cr, c);
    cairo_show_text(cr, s);
    cairo_restore(cr);
    cairo_new_path(cr);
}

inline void spaced(cairo_t* cr, const char* s, double x, double y, double size,
                   double tr, const RGB& c)
{
    cairo_save(cr);
    cairo_select_font_face(cr, "DejaVu Sans", CAIRO_FONT_SLANT_NORMAL,
                           CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, size);
    cairo_text_extents_t e;
    cairo_text_extents(cr, s, &e);
    const double total = e.x_advance + tr * (std::strlen(s) - 1);
    double cx = x - total / 2;
    set(cr, c);
    for (const char* p = s; *p; ++p) {
        char b[2] = { *p, 0 };
        cairo_text_extents(cr, b, &e);
        cairo_move_to(cr, cx, y);
        cairo_show_text(cr, b);
        cx += e.x_advance + tr;
    }
    cairo_restore(cr);
    cairo_new_path(cr);
}

inline void vgrad(cairo_t* cr, double y0, double y1,
                  std::initializer_list<std::pair<double, RGB>> stops)
{
    cairo_pattern_t* g = cairo_pattern_create_linear(0, y0, 0, y1);
    for (const auto& s : stops)
        cairo_pattern_add_color_stop_rgb(g, s.first, s.second.r, s.second.g, s.second.b);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
}

inline void radial(cairo_t* cr, double x, double y, double r0, double r1,
                   const RGB& a, double a0, const RGB& b, double a1)
{
    cairo_pattern_t* g = cairo_pattern_create_radial(x, y, r0, x, y, r1);
    cairo_pattern_add_color_stop_rgba(g, 0, a.r, a.g, a.b, a0);
    cairo_pattern_add_color_stop_rgba(g, 1, b.r, b.g, b.b, a1);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
}

inline void rivet(cairo_t* cr, double x, double y, double r)
{
    cairo_pattern_t* g = cairo_pattern_create_radial(x - r * 0.35, y - r * 0.35,
                                                     r * 0.1, x, y, r);
    cairo_pattern_add_color_stop_rgb(g, 0, 0.72, 0.72, 0.68);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.22, 0.22, 0.20);
    cairo_new_path(cr);
    cairo_arc(cr, x, y, r, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
    cairo_new_path(cr);
}

inline void brass_ring(cairo_t* cr, double x, double y, double r, double w)
{
    cairo_set_line_width(cr, w);
    cairo_pattern_t* g = cairo_pattern_create_linear(x - r, y - r, x + r, y + r);
    cairo_pattern_add_color_stop_rgb(g, 0, 0.85, 0.70, 0.35);
    cairo_pattern_add_color_stop_rgb(g, 0.5, 0.55, 0.40, 0.16);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.92, 0.80, 0.48);
    cairo_new_path(cr);
    cairo_arc(cr, x, y, r, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_stroke(cr);
    cairo_pattern_destroy(g);
    cairo_new_path(cr);
}

// cream knob with a black pointer, the Iron Lung signature
inline void cream_knob(cairo_t* cr, double cx, double cy, double r, double norm)
{
    const double a = (-150.0 + 300.0 * norm - 90.0) * M_PI / 180.0;
    radial(cr, cx + r * 0.14, cy + r * 0.2, r * 0.75, r * 1.3,
           { 0, 0, 0 }, 0.45, { 0, 0, 0 }, 0.0);
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
    cairo_pattern_t* sk = cairo_pattern_create_linear(cx - r * 0.8, cy - r,
                                                      cx + r, cy + r);
    cairo_pattern_add_color_stop_rgb(sk, 0, 0.30, 0.30, 0.30);
    cairo_pattern_add_color_stop_rgb(sk, 0.5, 0.12, 0.12, 0.12);
    cairo_pattern_add_color_stop_rgb(sk, 1, 0.04, 0.04, 0.04);
    cairo_set_source(cr, sk);
    cairo_fill(cr);
    cairo_pattern_destroy(sk);
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r * 0.82, 0, 2 * M_PI);
    cairo_pattern_t* f = cairo_pattern_create_radial(cx - r * 0.32, cy - r * 0.4,
                                                     r * 0.05, cx, cy, r * 0.85);
    cairo_pattern_add_color_stop_rgb(f, 0, 0.97, 0.95, 0.90);
    cairo_pattern_add_color_stop_rgb(f, 0.6, 0.89, 0.86, 0.79);
    cairo_pattern_add_color_stop_rgb(f, 1, 0.72, 0.69, 0.62);
    cairo_set_source(cr, f);
    cairo_fill(cr);
    cairo_pattern_destroy(f);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, r * 0.11);
    cairo_set_source_rgb(cr, 0.08, 0.08, 0.09);
    cairo_move_to(cr, cx + r * 0.18 * std::cos(a), cy + r * 0.18 * std::sin(a));
    cairo_line_to(cr, cx + r * 0.72 * std::cos(a), cy + r * 0.72 * std::sin(a));
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
    cairo_new_path(cr);
}

inline void slide(cairo_t* cr, double cx, double cy, int pos, const RGB& thumb)
{
    const double w = 44, h = 16;
    rrect(cr, cx - w / 2, cy - h / 2, w, h, 3);
    cairo_set_source_rgb(cr, 0.08, 0.08, 0.09);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.3);
    cairo_set_line_width(cr, 0.8);
    rrect(cr, cx - w / 2, cy - h / 2, w, h, 3);
    cairo_stroke(cr);
    const double tw = 20, th = 13;
    const double tx = pos ? cx + w / 2 - tw - 1 : cx - w / 2 + 1;
    cairo_pattern_t* g = cairo_pattern_create_linear(tx, cy - th / 2, tx, cy + th / 2);
    cairo_pattern_add_color_stop_rgb(g, 0, thumb.r * 1.15, thumb.g * 1.15, thumb.b * 1.15);
    cairo_pattern_add_color_stop_rgb(g, 1, thumb.r * 0.7, thumb.g * 0.7, thumb.b * 0.7);
    rrect(cr, tx, cy - th / 2, tw, th, 2);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
    cairo_new_path(cr);
}

inline void footswitch(cairo_t* cr, double cx, double cy, double r,
                       const RGB& ring, const RGB& dome)
{
    radial(cr, cx, cy, r * 0.8, r * 1.35, { 0, 0, 0 }, 0.45, { 0, 0, 0 }, 0.0);
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r * 1.12, 0, 2 * M_PI);
    set(cr, ring);
    cairo_fill(cr);
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
    cairo_pattern_t* g = cairo_pattern_create_radial(cx - r * 0.3, cy - r * 0.35,
                                                     r * 0.1, cx, cy, r);
    cairo_pattern_add_color_stop_rgb(g, 0, dome.r * 1.4, dome.g * 1.4, dome.b * 1.4);
    cairo_pattern_add_color_stop_rgb(g, 0.55, dome.r, dome.g, dome.b);
    cairo_pattern_add_color_stop_rgb(g, 1, dome.r * 0.3, dome.g * 0.3, dome.b * 0.3);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
    cairo_new_path(cr);
}

inline void lamp_led(cairo_t* cr, double cx, double cy, bool lit)
{
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, 6.0, 0, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.18, 0.16, 0.12);
    cairo_fill(cr);
    if (lit) {
        cairo_pattern_t* glow = cairo_pattern_create_radial(cx, cy, 2, cx, cy, 20);
        cairo_pattern_add_color_stop_rgba(glow, 0, 1.0, 0.62, 0.22, 0.60);
        cairo_pattern_add_color_stop_rgba(glow, 1, 1.0, 0.62, 0.22, 0.0);
        cairo_arc(cr, cx, cy, 20, 0, 2 * M_PI);
        cairo_set_source(cr, glow);
        cairo_fill(cr);
    }
    cairo_pattern_t* g = cairo_pattern_create_radial(cx - 1.2, cy - 1.4, 0.5,
                                                     cx, cy, 4.6);
    if (lit) {
        cairo_pattern_add_color_stop_rgb(g, 0, 1.0, 0.97, 0.84);
        cairo_pattern_add_color_stop_rgb(g, 0.45, 1.0, 0.68, 0.24);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.55, 0.20, 0.02);
    } else {
        cairo_pattern_add_color_stop_rgb(g, 0, 0.45, 0.34, 0.20);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.16, 0.10, 0.04);
    }
    cairo_arc(cr, cx, cy, 4.6, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
    cairo_new_path(cr);
}

// ---- shared layout ---------------------------------------------------
constexpr double KNOB_Y = 300.0, KNOB_R = 27.0;
constexpr double KX[4] = { 52.5, 130.0, 207.5, 285.0 };
constexpr double LED_X = 170.0, LED_Y = 140.0;
constexpr double VCA_Y = 390.0;
constexpr double FOOT_Y = 478.0;

struct Style {
    RGB label;
    RGB pointer;     // knob pointer is always black; kept for future
    RGB footRing, footDome;
    RGB title, sub;
};

inline void frame(cairo_t* cr, double a = 0.28)
{
    cairo_new_path(cr);
    rrect(cr, 1.8, 1.8, W - 3.6, H - 3.6, 10);
    set(cr, { 0.95, 0.92, 0.84 }, a);
    cairo_set_line_width(cr, 0.9);
    cairo_stroke(cr);
    cairo_new_path(cr);
}

inline void title(cairo_t* cr, const Style& st)
{
    set(cr, { 0.02, 0.02, 0.02 }, 0.55);
    il_brand::draw(cr, W / 2 + 1.2, 77.0, 44.0);
    set(cr, st.title);
    il_brand::draw(cr, W / 2, 76.0, 44.0);
    spaced(cr, "COMPRESSION SUSTAINER", W / 2, 96.0, 8.0, 2.4, st.sub);
}

inline void controls(cairo_t* cr, const Style& st)
{
    const char* names[4] = { "LEVEL", "TONE", "ATTACK", "SUSTAIN" };
    for (int i = 0; i < 4; ++i) {
        text(cr, names[i], KX[i], 340.0, 9.0, st.label);
        cream_knob(cr, KX[i], KNOB_Y, KNOB_R, 0.5);
    }
    text(cr, "VCA", LED_X, VCA_Y - 18.0, 7.5, st.label);
    slide(cr, LED_X, VCA_Y, 0, { 0.80, 0.72, 0.52 });
    // a bolted tread plate for the footswitch
    cairo_new_path(cr);
    rrect(cr, 106, 436, 128, 80, 8);
    cairo_pattern_t* fp = cairo_pattern_create_linear(0, 436, 0, 516);
    cairo_pattern_add_color_stop_rgb(fp, 0, 0.16, 0.165, 0.17);
    cairo_pattern_add_color_stop_rgb(fp, 1, 0.07, 0.072, 0.075);
    cairo_set_source(cr, fp);
    cairo_fill(cr);
    cairo_pattern_destroy(fp);
    cairo_new_path(cr);
    rrect(cr, 106, 436, 128, 80, 8);
    set(cr, { 0.02, 0.02, 0.02 }, 0.8);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);
    for (int i = 0; i < 5; ++i) {
        rivet(cr, 118 + i * 26, 446, 1.9);
        rivet(cr, 118 + i * 26, 506, 1.9);
    }
    footswitch(cr, LED_X, 476.0, 27.0, st.footRing, st.footDome);
    lamp_led(cr, LED_X, LED_Y, true);
    set(cr, st.label, 0.65);
    il_maker::draw(cr, W / 2, H - 8, 10.0);
    cairo_new_path(cr);
}

// ======================================================================
//  1. THE BELLOWS - a forge breathing
// ======================================================================
inline void bellows(cairo_t* cr)
{
    cairo_save(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    cairo_clip(cr);

    cairo_new_path(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    vgrad(cr, 0, H, { { 0, { 0.085, 0.062, 0.052 } },
                      { 0.55, { 0.045, 0.032, 0.028 } },
                      { 1, { 0.030, 0.022, 0.018 } } });
    // forge glow from below
    cairo_new_path(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    radial(cr, 170, 500, 20, 260, { 1.0, 0.45, 0.10 }, 0.30,
           { 1.0, 0.45, 0.10 }, 0.0);

    // leather folds behind the plate
    for (int i = 0; i < 5; ++i) {
        cairo_new_path(cr);
        cairo_move_to(cr, 20, 170 + i * 22);
        cairo_curve_to(cr, 70, 140 + i * 22, 270, 140 + i * 22, 320, 170 + i * 22);
        cairo_line_to(cr, 320, 250);
        cairo_line_to(cr, 20, 250);
        cairo_close_path(cr);
        set(cr, { 0.34 - i * 0.045, 0.19 - i * 0.025, 0.11 - i * 0.012 }, 0.95);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        set(cr, { 0.12, 0.07, 0.045 }, 0.7);
        cairo_new_path(cr);
        cairo_move_to(cr, 20, 192 + i * 22);
        cairo_curve_to(cr, 70, 164 + i * 22, 270, 164 + i * 22, 320, 192 + i * 22);
        cairo_stroke(cr);
    }

    // the iron plate carrying the four valve wheels
    cairo_new_path(cr);
    rrect(cr, 16, 252, W - 32, 122, 10);
    cairo_pattern_t* pg = cairo_pattern_create_linear(0, 252, 0, 374);
    cairo_pattern_add_color_stop_rgb(pg, 0, 0.24, 0.25, 0.26);
    cairo_pattern_add_color_stop_rgb(pg, 0.5, 0.14, 0.145, 0.15);
    cairo_pattern_add_color_stop_rgb(pg, 1, 0.08, 0.082, 0.085);
    cairo_set_source(cr, pg);
    cairo_fill(cr);
    cairo_pattern_destroy(pg);
    cairo_new_path(cr);
    rrect(cr, 16, 252, W - 32, 122, 10);
    set(cr, { 0.03, 0.03, 0.03 }, 0.85);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);
    for (int i = 0; i < 11; ++i) {
        rivet(cr, 26 + i * 29, 262, 2.2);
        rivet(cr, 26 + i * 29, 364, 2.2);
    }
    // brass nozzles at the plate ends
    for (int d = -1; d <= 1; d += 2) {
        cairo_new_path(cr);
        rrect(cr, 170 + d * 152 - 7, 292, 14, 26, 4);
        cairo_pattern_t* ng = cairo_pattern_create_linear(170 + d * 152 - 7, 0,
                                                          170 + d * 152 + 7, 0);
        cairo_pattern_add_color_stop_rgb(ng, 0, 0.95, 0.78, 0.40);
        cairo_pattern_add_color_stop_rgb(ng, 0.5, 0.60, 0.44, 0.18);
        cairo_pattern_add_color_stop_rgb(ng, 1, 0.92, 0.76, 0.38);
        cairo_set_source(cr, ng);
        cairo_fill(cr);
        cairo_pattern_destroy(ng);
    }

    // hearth and coals
    cairo_new_path(cr);
    cairo_move_to(cr, 0, 470);
    cairo_line_to(cr, 44, 430);
    cairo_line_to(cr, 296, 430);
    cairo_line_to(cr, W, 470);
    cairo_line_to(cr, W, H);
    cairo_line_to(cr, 0, H);
    cairo_close_path(cr);
    set(cr, { 0.10, 0.075, 0.06 });
    cairo_fill(cr);
    radial(cr, 170, 500, 10, 130, { 1.0, 0.52, 0.12 }, 0.35,
           { 1.0, 0.52, 0.12 }, 0.0);
    for (int i = 0; i < 9; ++i) {
        const double x = 28 + i * 35;
        const double y = 462 + (i % 3) * 11;
        ellf(cr, x, y, 24 + (i % 4) * 4, 14 + (i % 2) * 3,
             { 0.10, 0.075, 0.06 }, 0.98);
        ellf(cr, x - 4, y - 3, 9, 4.5, { 1.0, 0.45, 0.08 }, 0.85);
        ellf(cr, x + 5, y, 5.5, 3, { 1.0, 0.82, 0.36 }, 0.8);
        ellf(cr, x - 1, y + 3, 3.0, 1.6, { 1.0, 0.95, 0.60 }, 0.7);
    }

    // anvil at the left
    cairo_new_path(cr);
    cairo_move_to(cr, 10, 400);
    cairo_line_to(cr, 92, 400);
    cairo_line_to(cr, 80, 414);
    cairo_line_to(cr, 58, 420);
    cairo_line_to(cr, 66, 444);
    cairo_line_to(cr, 38, 444);
    cairo_line_to(cr, 46, 420);
    cairo_line_to(cr, 22, 414);
    cairo_close_path(cr);
    set(cr, { 0.10, 0.105, 0.11 });
    cairo_fill(cr);
    cairo_new_path(cr);
    cairo_move_to(cr, 10, 400);
    cairo_line_to(cr, 92, 400);
    set(cr, { 0.55, 0.57, 0.58 }, 0.5);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    // the machine lamp on a bracket
    cairo_set_line_width(cr, 3.0);
    set(cr, { 0.22, 0.16, 0.10 });
    cairo_new_path(cr);
    cairo_move_to(cr, 170, 76);
    cairo_line_to(cr, 170, 112);
    cairo_stroke(cr);
    cairo_new_path(cr);
    cairo_arc(cr, 170, LED_Y, 16, 0, 2 * M_PI);
    set(cr, { 0.16, 0.11, 0.07 });
    cairo_fill(cr);
    brass_ring(cr, 170, LED_Y, 16, 3.0);

    title(cr, { { 0.95, 0.90, 0.78 }, { 1, 1, 1 }, { 0.80, 0.62, 0.32 },
                { 0.60, 0.55, 0.48 }, { 0.95, 0.90, 0.78 }, { 0.80, 0.62, 0.32 } });
    cairo_restore(cr);
}

// ======================================================================
//  2. THE BREATHING MACHINE - the iron lung
// ======================================================================
inline void machine(cairo_t* cr)
{
    cairo_save(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    cairo_clip(cr);

    cairo_new_path(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    vgrad(cr, 0, H, { { 0, { 0.055, 0.085, 0.105 } },
                      { 0.6, { 0.030, 0.050, 0.062 } },
                      { 1, { 0.020, 0.032, 0.040 } } });
    // tiles on the wall
    for (int r = 0; r < 6; ++r)
        for (int c = 0; c < 7; ++c) {
            cairo_new_path(cr);
            cairo_rectangle(cr, 6 + c * 48 + (r % 2) * 24, 6 + r * 40, 46, 38);
            set(cr, { 0.09, 0.13, 0.15 }, 0.35);
            cairo_set_line_width(cr, 0.7);
            cairo_stroke(cr);
        }

    // the cylinder
    cairo_new_path(cr);
    rrect(cr, 28, 150, W - 56, 244, 40);
    cairo_pattern_t* bg = cairo_pattern_create_linear(0, 150, 0, 394);
    cairo_pattern_add_color_stop_rgb(bg, 0, 0.30, 0.34, 0.38);
    cairo_pattern_add_color_stop_rgb(bg, 0.35, 0.20, 0.23, 0.26);
    cairo_pattern_add_color_stop_rgb(bg, 1, 0.10, 0.12, 0.14);
    cairo_set_source(cr, bg);
    cairo_fill(cr);
    cairo_pattern_destroy(bg);
    cairo_new_path(cr);
    rrect(cr, 28, 150, W - 56, 244, 40);
    set(cr, { 0.02, 0.03, 0.04 }, 0.9);
    cairo_set_line_width(cr, 1.6);
    cairo_stroke(cr);
    // rivet bands
    for (int i = 0; i < 12; ++i) {
        rivet(cr, 44 + i * 23, 166, 2.0);
        rivet(cr, 44 + i * 23, 380, 2.0);
    }
    for (int i = 0; i < 7; ++i) {
        rivet(cr, 40, 184 + i * 30, 2.0);
        rivet(cr, W - 40, 184 + i * 30, 2.0);
    }

    // porthole with pale lungs
    cairo_new_path(cr);
    cairo_arc(cr, 170, 210, 48, 0, 2 * M_PI);
    set(cr, { 0.06, 0.08, 0.09 });
    cairo_fill(cr);
    cairo_new_path(cr);
    cairo_arc(cr, 170, 210, 42, 0, 2 * M_PI);
    radial(cr, 170, 200, 4, 44, { 0.55, 0.62, 0.62 }, 0.9,
           { 0.20, 0.26, 0.27 }, 0.95);
    // lungs
    for (int d = -1; d <= 1; d += 2) {
        cairo_new_path(cr);
        cairo_move_to(cr, 170, 182);
        cairo_curve_to(cr, 170 + d * 30, 178, 170 + d * 40, 210, 170 + d * 26, 236);
        cairo_curve_to(cr, 170 + d * 12, 244, 170 + d * 4, 220, 170, 206);
        cairo_close_path(cr);
        set(cr, { 0.80, 0.66, 0.64 }, 0.9);
        cairo_fill(cr);
        cairo_new_path(cr);
        cairo_move_to(cr, 170, 196);
        cairo_line_to(cr, 170 + d * 20, 232);
        set(cr, { 0.55, 0.38, 0.38 }, 0.6);
        cairo_set_line_width(cr, 1.2);
        cairo_stroke(cr);
    }
    cairo_new_path(cr);
    cairo_arc(cr, 170, 210, 42, 0, 2 * M_PI);
    set(cr, { 0.02, 0.03, 0.03 }, 0.8);
    cairo_set_line_width(cr, 1.3);
    cairo_stroke(cr);
    brass_ring(cr, 170, 210, 48, 5.0);
    for (int i = 0; i < 10; ++i) {
        const double a = i * 2 * M_PI / 10;
        rivet(cr, 170 + std::cos(a) * 52, 210 + std::sin(a) * 52, 1.8);
    }

    // hoses from the right shoulder
    for (int k = 0; k < 2; ++k) {
        cairo_new_path(cr);
        cairo_move_to(cr, 300, 240 + k * 14);
        cairo_curve_to(cr, 330, 250 + k * 14, 340, 280 + k * 14, 336, 310 + k * 14);
        set(cr, { 0.12, 0.10, 0.08 });
        cairo_set_line_width(cr, 7.0);
        cairo_stroke(cr);
    }

    // a plinth and legs under the cylinder
    cairo_new_path(cr);
    rrect(cr, 60, 394, W - 120, 30, 5);
    set(cr, { 0.12, 0.14, 0.16 });
    cairo_fill(cr);
    for (int d = -1; d <= 1; d += 2) {
        cairo_new_path(cr);
        rrect(cr, 170 + d * 74 - 8, 420, 16, 26, 3);
        set(cr, { 0.10, 0.12, 0.14 });
        cairo_fill(cr);
    }

    // gauge rings around the four knobs
    for (int i = 0; i < 4; ++i)
        brass_ring(cr, KX[i], KNOB_Y, KNOB_R + 6, 5.0);

    // a lamp on the cylinder top
    cairo_new_path(cr);
    cairo_arc(cr, 170, LED_Y, 17, 0, 2 * M_PI);
    set(cr, { 0.10, 0.12, 0.14 });
    cairo_fill(cr);
    brass_ring(cr, 170, LED_Y, 17, 3.0);

    title(cr, { { 0.90, 0.93, 0.96 }, { 1, 1, 1 }, { 0.65, 0.67, 0.70 },
                { 0.55, 0.58, 0.62 }, { 0.92, 0.94, 0.96 }, { 0.62, 0.68, 0.74 } });
    cairo_restore(cr);
}

// ======================================================================
//  3. THE DIVING BELL
// ======================================================================
inline void diving(cairo_t* cr)
{
    cairo_save(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    cairo_clip(cr);

    cairo_new_path(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    vgrad(cr, 0, H, { { 0, { 0.030, 0.105, 0.155 } },
                      { 0.5, { 0.020, 0.070, 0.110 } },
                      { 1, { 0.010, 0.035, 0.060 } } });
    // light rays
    for (int i = 0; i < 5; ++i) {
        cairo_new_path(cr);
        cairo_move_to(cr, 60 + i * 55, -10);
        cairo_line_to(cr, 20 + i * 70, 420);
        cairo_line_to(cr, 60 + i * 70, 420);
        cairo_close_path(cr);
        set(cr, { 0.55, 0.85, 0.85 }, 0.05);
        cairo_fill(cr);
    }
    // bubbles
    for (int i = 0; i < 14; ++i) {
        const double x = 16 + (i * 67) % 310;
        const double y = 40 + (i * 53) % 380;
        cairo_new_path(cr);
        cairo_arc(cr, x, y, 1.5 + (i % 3), 0, 2 * M_PI);
        set(cr, { 0.75, 0.92, 0.95 }, 0.35);
        cairo_fill(cr);
    }

    // the helmet: dome and corselet
    cairo_new_path(cr);
    cairo_move_to(cr, 56, 330);
    cairo_curve_to(cr, 56, 200, 100, 150, 170, 150);
    cairo_curve_to(cr, 240, 150, 284, 200, 284, 330);
    cairo_line_to(cr, 300, 400);
    cairo_line_to(cr, 40, 400);
    cairo_close_path(cr);
    cairo_pattern_t* hg = cairo_pattern_create_linear(70, 150, 270, 400);
    cairo_pattern_add_color_stop_rgb(hg, 0, 0.88, 0.72, 0.36);
    cairo_pattern_add_color_stop_rgb(hg, 0.45, 0.58, 0.43, 0.17);
    cairo_pattern_add_color_stop_rgb(hg, 1, 0.34, 0.24, 0.09);
    cairo_set_source(cr, hg);
    cairo_fill(cr);
    cairo_pattern_destroy(hg);
    cairo_new_path(cr);
    cairo_move_to(cr, 56, 330);
    cairo_curve_to(cr, 56, 200, 100, 150, 170, 150);
    cairo_curve_to(cr, 240, 150, 284, 200, 284, 330);
    cairo_line_to(cr, 300, 400);
    cairo_line_to(cr, 40, 400);
    cairo_close_path(cr);
    set(cr, { 0.18, 0.12, 0.05 }, 0.8);
    cairo_set_line_width(cr, 1.6);
    cairo_stroke(cr);
    // rivets around the dome
    for (int i = 0; i < 12; ++i) {
        const double a = M_PI + i * M_PI / 11;
        rivet(cr, 170 + std::cos(a) * 116, 236 + std::sin(a) * 86, 2.0);
    }
    for (int i = 0; i < 11; ++i) rivet(cr, 56 + i * 23, 386, 2.0);

    // front porthole and side portholes
    cairo_new_path(cr);
    cairo_arc(cr, 170, 214, 38, 0, 2 * M_PI);
    set(cr, { 0.04, 0.09, 0.11 });
    cairo_fill(cr);
    cairo_new_path(cr);
    cairo_arc(cr, 170, 214, 33, 0, 2 * M_PI);
    radial(cr, 160, 200, 3, 34, { 0.30, 0.62, 0.66 }, 0.9,
           { 0.05, 0.16, 0.20 }, 0.95);
    for (int i = 0; i < 4; ++i) {
        cairo_new_path(cr);
        cairo_arc(cr, 150 + (i % 2) * 26, 202 + i * 12, 2.5, 0, 2 * M_PI);
        set(cr, { 0.8, 0.95, 0.95 }, 0.6);
        cairo_fill(cr);
    }
    cairo_new_path(cr);
    cairo_arc(cr, 170, 214, 33, 0, 2 * M_PI);
    set(cr, { 0.10, 0.07, 0.03 }, 0.9);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);
    brass_ring(cr, 170, 214, 38, 5.0);
    for (int d = -1; d <= 1; d += 2) {
        cairo_new_path(cr);
        cairo_arc(cr, 170 + d * 86, 290, 20, 0, 2 * M_PI);
        set(cr, { 0.05, 0.10, 0.12 });
        cairo_fill(cr);
        brass_ring(cr, 170 + d * 86, 290, 20, 4.0);
        for (int i = 0; i < 6; ++i) {
            const double a = i * M_PI / 3;
            rivet(cr, 170 + d * 86 + std::cos(a) * 25,
                  290 + std::sin(a) * 25, 1.6);
        }
    }

    // air hoses from the shoulders
    for (int d = -1; d <= 1; d += 2) {
        cairo_new_path(cr);
        cairo_move_to(cr, 170 + d * 112, 268);
        cairo_curve_to(cr, 170 + d * 150, 250, 170 + d * 158, 320,
                       170 + d * 150, 372);
        set(cr, { 0.08, 0.07, 0.05 });
        cairo_set_line_width(cr, 9.0);
        cairo_stroke(cr);
        cairo_new_path(cr);
        cairo_move_to(cr, 170 + d * 112, 268);
        cairo_curve_to(cr, 170 + d * 150, 250, 170 + d * 158, 320,
                       170 + d * 150, 372);
        set(cr, { 0.55, 0.42, 0.20 }, 0.45);
        cairo_set_line_width(cr, 2.0);
        cairo_stroke(cr);
    }

    // valve rings around the knobs
    for (int i = 0; i < 4; ++i)
        brass_ring(cr, KX[i], KNOB_Y, KNOB_R + 6, 5.0);

    // seabed
    cairo_new_path(cr);
    cairo_move_to(cr, 0, 470);
    for (int i = 1; i <= 12; ++i)
        cairo_line_to(cr, W * i / 12, 460 + 8 * std::sin(i * 1.3));
    cairo_line_to(cr, W, H);
    cairo_line_to(cr, 0, H);
    cairo_close_path(cr);
    set(cr, { 0.030, 0.060, 0.075 });
    cairo_fill(cr);

    // the headlamp
    cairo_new_path(cr);
    cairo_arc(cr, 170, LED_Y, 17, 0, 2 * M_PI);
    set(cr, { 0.10, 0.08, 0.04 });
    cairo_fill(cr);
    brass_ring(cr, 170, LED_Y, 17, 3.5);

    title(cr, { { 0.92, 0.90, 0.78 }, { 1, 1, 1 }, { 0.80, 0.64, 0.30 },
                { 0.58, 0.55, 0.46 }, { 0.96, 0.93, 0.80 }, { 0.78, 0.72, 0.52 } });
    cairo_restore(cr);
}

// ======================================================================
//  4. THE IRON HEART - the heart-lung apparatus
// ======================================================================
inline void heart(cairo_t* cr)
{
    cairo_save(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    cairo_clip(cr);

    cairo_new_path(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    vgrad(cr, 0, H, { { 0, { 0.095, 0.065, 0.055 } },
                      { 0.55, { 0.060, 0.042, 0.038 } },
                      { 1, { 0.040, 0.028, 0.026 } } });
    // wood grain
    for (int i = 0; i < 14; ++i) {
        cairo_new_path(cr);
        for (int k = 0; k <= 20; ++k) {
            const double x = W * k / 20;
            const double y = 20 + i * 38 + 3 * std::sin(k * 0.8 + i);
            if (k == 0) cairo_move_to(cr, x, y); else cairo_line_to(cr, x, y);
        }
        set(cr, { 0.16, 0.11, 0.09 }, 0.25);
        cairo_set_line_width(cr, 0.8);
        cairo_stroke(cr);
    }
    // lamp glow
    cairo_new_path(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    radial(cr, 170, 150, 10, 190, { 1.0, 0.68, 0.30 }, 0.22,
           { 1.0, 0.68, 0.30 }, 0.0);

    // brass bench manifold
    cairo_new_path(cr);
    rrect(cr, 18, 258, W - 36, 116, 8);
    cairo_pattern_t* mg = cairo_pattern_create_linear(0, 258, 0, 374);
    cairo_pattern_add_color_stop_rgb(mg, 0, 0.86, 0.72, 0.40);
    cairo_pattern_add_color_stop_rgb(mg, 0.45, 0.60, 0.44, 0.18);
    cairo_pattern_add_color_stop_rgb(mg, 1, 0.34, 0.23, 0.08);
    cairo_set_source(cr, mg);
    cairo_fill(cr);
    cairo_pattern_destroy(mg);
    cairo_new_path(cr);
    rrect(cr, 18, 258, W - 36, 116, 8);
    set(cr, { 0.16, 0.10, 0.03 }, 0.9);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);
    for (int i = 0; i < 8; ++i) {
        rivet(cr, 32 + i * 39, 270, 2.0);
        rivet(cr, 32 + i * 39, 360, 2.0);
    }

    // the glass lung on top
    cairo_new_path(cr);
    rrect(cr, 118, 108, 104, 156, 30);
    set(cr, { 0.55, 0.70, 0.72 }, 0.25);
    cairo_fill(cr);
    cairo_new_path(cr);
    rrect(cr, 118, 108, 104, 156, 30);
    set(cr, { 0.85, 0.92, 0.92 }, 0.55);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);
    // the heart inside
    cairo_new_path(cr);
    cairo_move_to(cr, 170, 132);
    cairo_curve_to(cr, 196, 118, 224, 150, 210, 196);
    cairo_curve_to(cr, 200, 232, 178, 248, 170, 254);
    cairo_curve_to(cr, 162, 248, 140, 232, 130, 196);
    cairo_curve_to(cr, 116, 150, 144, 118, 170, 132);
    cairo_close_path(cr);
    set(cr, { 0.52, 0.10, 0.12 }, 0.9);
    cairo_fill(cr);
    cairo_new_path(cr);
    cairo_move_to(cr, 170, 132);
    cairo_curve_to(cr, 196, 118, 224, 150, 210, 196);
    cairo_curve_to(cr, 200, 232, 178, 248, 170, 254);
    set(cr, { 0.84, 0.22, 0.20 }, 0.7);
    cairo_set_line_width(cr, 3.0);
    cairo_stroke(cr);
    // tubes
    for (int i = 0; i < 3; ++i) {
        cairo_new_path(cr);
        cairo_move_to(cr, 170 + (i - 1) * 26, 108);
        cairo_curve_to(cr, 170 + (i - 1) * 40, 70, 170 + (i - 1) * 70, 60,
                       170 + (i - 1) * 78, 40);
        set(cr, { 0.72, 0.55, 0.22 }, 0.9);
        cairo_set_line_width(cr, 6.0);
        cairo_stroke(cr);
        cairo_new_path(cr);
        cairo_move_to(cr, 170 + (i - 1) * 26, 108);
        cairo_curve_to(cr, 170 + (i - 1) * 40, 70, 170 + (i - 1) * 70, 60,
                       170 + (i - 1) * 78, 40);
        set(cr, { 0.20, 0.13, 0.05 }, 0.5);
        cairo_set_line_width(cr, 2.0);
        cairo_stroke(cr);
    }
    // glass reflections
    cairo_new_path(cr);
    cairo_move_to(cr, 132, 140);
    cairo_line_to(cr, 132, 216);
    set(cr, { 1, 1, 1 }, 0.35);
    cairo_set_line_width(cr, 4.0);
    cairo_stroke(cr);

    // bench front edge
    cairo_new_path(cr);
    cairo_rectangle(cr, 0, 448, W, H - 448);
    vgrad(cr, 448, H, { { 0, { 0.115, 0.080, 0.062 } },
                        { 1, { 0.060, 0.042, 0.034 } } });
    cairo_new_path(cr);
    cairo_move_to(cr, 0, 448);
    cairo_line_to(cr, W, 448);
    set(cr, { 0.42, 0.31, 0.20 }, 0.45);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);

    // brass rings around the knobs
    for (int i = 0; i < 4; ++i)
        brass_ring(cr, KX[i], KNOB_Y, KNOB_R + 6, 5.0);

    // the bench lamp
    cairo_set_line_width(cr, 3.0);
    set(cr, { 0.16, 0.11, 0.06 });
    cairo_new_path(cr);
    cairo_move_to(cr, 170, 66);
    cairo_line_to(cr, 170, 112);
    cairo_stroke(cr);
    cairo_new_path(cr);
    cairo_arc(cr, 170, LED_Y, 17, 0, 2 * M_PI);
    set(cr, { 0.14, 0.10, 0.05 });
    cairo_fill(cr);
    brass_ring(cr, 170, LED_Y, 17, 3.0);

    title(cr, { { 0.95, 0.90, 0.78 }, { 1, 1, 1 }, { 0.82, 0.64, 0.28 },
                { 0.55, 0.52, 0.44 }, { 0.96, 0.90, 0.76 }, { 0.80, 0.70, 0.46 } });
    cairo_restore(cr);
}

// ======================================================================
//  renderer
// ======================================================================
static bool save(cairo_surface_t* s, const std::string& path)
{
    if (cairo_surface_write_to_png(s, path.c_str()) != CAIRO_STATUS_SUCCESS) {
        std::fprintf(stderr, "cannot write %s\n", path.c_str());
        return false;
    }
    std::printf("wrote %s (%dx%d)\n", path.c_str(),
                cairo_image_surface_get_width(s),
                cairo_image_surface_get_height(s));
    return true;
}

static void pedal(cairo_t* cr, double x, double y, double scale,
                  void (*fn)(cairo_t*))
{
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_scale(cr, scale, scale);
    rrect(cr, 0, 0, W, H, 12);
    cairo_clip(cr);
    fn(cr);
    controls(cr, { { 0.94, 0.90, 0.82 }, { 1, 1, 1 }, { 0.78, 0.62, 0.32 },
                   { 0.58, 0.56, 0.50 }, { 0.95, 0.91, 0.82 }, { 0.78, 0.70, 0.52 } });
    frame(cr);
    cairo_restore(cr);
    cairo_new_path(cr);
}

static bool render_one(const std::string& path, void (*fn)(cairo_t*), double scale)
{
    cairo_surface_t* s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
        (int)std::lround(W * scale), (int)std::lround(H * scale));
    cairo_t* cr = cairo_create(s);
    cairo_set_source_rgb(cr, 0.08, 0.08, 0.09);
    cairo_paint(cr);
    pedal(cr, 0, 0, scale, fn);
    cairo_destroy(cr);
    const bool ok = save(s, path);
    cairo_surface_destroy(s);
    return ok;
}

} // namespace il_concept

int main(int argc, char** argv)
{
    using namespace il_concept;
    const std::string dir = argc > 1 ? argv[1] : "design/concepts";
    bool ok = true;
    ok &= render_one(dir + "/concept-1-bellows.png", bellows, 2.0);
    ok &= render_one(dir + "/concept-2-breathing-machine.png", machine, 2.0);
    ok &= render_one(dir + "/concept-3-diving-bell.png", diving, 2.0);
    ok &= render_one(dir + "/concept-4-iron-heart.png", heart, 2.0);

    // contact sheet 2x2 at 1.15x with captions
    const double sc = 1.15, gap = 24, cap = 26;
    const int cols = 2, rows = 2;
    const double cw = W * sc, ch = H * sc + cap;
    cairo_surface_t* s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
        (int)std::lround(cols * cw + (cols + 1) * gap),
        (int)std::lround(rows * ch + (rows + 1) * gap));
    cairo_t* cr = cairo_create(s);
    cairo_set_source_rgb(cr, 0.09, 0.09, 0.10);
    cairo_paint(cr);
    struct Item { const char* cap; void (*fn)(cairo_t*); };
    const Item items[] = {
        { "THE BELLOWS", bellows },
        { "THE BREATHING MACHINE", machine },
        { "THE DIVING BELL", diving },
        { "THE IRON HEART", heart },
    };
    for (int i = 0; i < 4; ++i) {
        const int cx = i % cols, cy = i / cols;
        const double x = gap + cx * (cw + gap);
        const double y = gap + cy * (ch + gap);
        pedal(cr, x, y, sc, items[i].fn);
        text(cr, items[i].cap, x + cw / 2, y + H * sc + 18, 12,
             { 0.85, 0.83, 0.76 }, kCenter, true);
    }
    cairo_destroy(cr);
    ok &= save(s, dir + "/concepts-sheet.png");
    cairo_surface_destroy(s);
    return ok ? 0 : 1;
}
