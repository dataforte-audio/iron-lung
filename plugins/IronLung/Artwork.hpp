/*
 * Iron Lung - pedal artwork, drawn with cairo.
 *
 * Shared by the scalable plugin UI (UIIronLung.cpp) and by the modgui
 * renderer (tools/render_modgui.cpp), so the desktop GUI and the modgui
 * look the same. Everything is drawn in a fixed design space of W x H
 * units; callers scale the cairo context.
 *
 * "The Diving Bell": the face is a full-bleed deep-sea scene. A brass
 * diving helmet and corselet stand on the seabed, air hoses curling from
 * the shoulders, a lamp above the crown, the front porthole looking into
 * the water. The four knobs are valve wheels on the corselet, the VCA is
 * a brass slide, the CHECK lamp is the helmet lamp, and the footswitch is
 * a bolted hatch on the seabed. Names and branding are our own; the VCA
 * selector comes from the later production part.
 *
 * Copyright (C) 2026 Dataforte
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <cairo.h>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <utility>

#include "BrandPath.hpp"
#include "MakerPath.hpp"

namespace il_art {

constexpr double W = 340.0;
constexpr double H = 540.0;

// ---- palette ---------------------------------------------------------
struct RGB { double r, g, b; };
constexpr RGB kInk         { 0.925, 0.933, 0.941 };
constexpr RGB kSoft        { 0.66, 0.69, 0.73 };
constexpr RGB kCream       { 0.902, 0.875, 0.812 };
constexpr RGB kBrassDark   { 0.340, 0.240, 0.090 };
constexpr RGB kBrass       { 0.580, 0.430, 0.170 };
constexpr RGB kBrassLight  { 0.900, 0.750, 0.400 };
constexpr RGB kSeaTop      { 0.030, 0.105, 0.155 };
constexpr RGB kSeaBottom   { 0.010, 0.035, 0.060 };
constexpr RGB kGlass       { 0.300, 0.620, 0.660 };

// ---- control layout --------------------------------------------------
enum Kind { kKnob, kToggle, kFootswitch };

struct Control {
    int    param;      // DPF parameter index
    Kind   kind;
    double x, y;       // centre
    double r;          // hit radius (knobs)
    double w, h;       // hit box (toggles, footswitch), centred on x, y
    double min, max;
};

// parameter indices (mirrors DistrhoPluginInfo.h)
enum { P_LEVEL, P_TONE, P_ATTACK, P_SUSTAIN, P_VCA, P_BYPASS, P_COUNT };

// Positions are snapped so that every modgui element (centre minus half
// its film box) lands on a whole CSS pixel (1.25 design units): browsers
// place backgrounds at fractional offsets with sub-pixel blur otherwise.
// tools/render_modgui.cpp refuses to generate fractional positions.
constexpr double KNOB_Y = 300.0, KNOB_R = 27.0;
constexpr double KX[4] = { 52.5, 130.0, 207.5, 285.0 };
constexpr double SW_X = 170.0, SW_Y = 390.0;
constexpr double LED_X = 170.0, LED_Y = 140.0;
constexpr double FOOT_X = 170.0, FOOT_Y = 462.5, FOOT_W = 150.0, FOOT_H = 100.0;

constexpr Control kControls[] = {
    { P_LEVEL,   kKnob,       KX[0], KNOB_Y, KNOB_R, 0, 0, 0, 10 },
    { P_TONE,    kKnob,       KX[1], KNOB_Y, KNOB_R, 0, 0, 0, 10 },
    { P_ATTACK,  kKnob,       KX[2], KNOB_Y, KNOB_R, 0, 0, 0, 10 },
    { P_SUSTAIN, kKnob,       KX[3], KNOB_Y, KNOB_R, 0, 0, 0, 10 },
    { P_VCA,     kToggle,     SW_X,  SW_Y,   0,      44, 16, 0, 1 },
    { P_BYPASS,  kFootswitch, FOOT_X, FOOT_Y, 0, FOOT_W, FOOT_H, 0, 1 },
};
constexpr int kNumControls = sizeof(kControls) / sizeof(kControls[0]);

struct State {
    float value[P_COUNT] = { 5.0f, 5.0f, 5.0f, 5.0f, 0.0f, 0.0f };
};

// ---- helpers ---------------------------------------------------------
inline void set(cairo_t* cr, const RGB& c, double a = 1.0)
{
    cairo_set_source_rgba(cr, c.r, c.g, c.b, a);
}

inline void rounded_rect(cairo_t* cr, double x, double y, double w, double h, double r)
{
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2);
    cairo_arc(cr, x + r, y + h - r, r, M_PI / 2, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

inline void ellipse(cairo_t* cr, double x, double y, double rx, double ry)
{
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_scale(cr, rx, ry);
    cairo_arc(cr, 0, 0, 1, 0, 2 * M_PI);
    cairo_restore(cr);
}

enum Align { kLeft, kCenter, kRight };

inline void text(cairo_t* cr, const char* s, double x, double y, double size,
                 const RGB& c, Align align = kCenter, bool bold = true,
                 const char* family = "DejaVu Sans Condensed", double maxw = 0.0,
                 double spacing = 0.0)
{
    cairo_save(cr);
    cairo_select_font_face(cr, family, CAIRO_FONT_SLANT_NORMAL,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_text_extents_t e;
    cairo_text_extents(cr, s, &e);
    double sx = 1.0;
    if (maxw > 0.0 && e.x_advance > maxw)
        sx = maxw / e.x_advance;
    const double w = e.x_advance * sx + spacing * (std::strlen(s) - 1);
    double x0 = x;
    if (align == kCenter) x0 = x - w / 2;
    else if (align == kRight) x0 = x - w;
    cairo_translate(cr, x0, y);
    cairo_scale(cr, sx, 1.0);
    set(cr, c);
    double cx = 0;
    for (const char* p = s; *p; ++p) {
        char b[2] = { *p, 0 };
        cairo_text_extents(cr, b, &e);
        cairo_move_to(cr, cx, 0);
        cairo_show_text(cr, b);
        cx += e.x_advance + spacing;
    }
    cairo_restore(cr);
    cairo_new_path(cr);
}

inline double knob_angle(double norm)
{
    const double deg = -150.0 + 300.0 * norm;
    return (deg - 90.0) * M_PI / 180.0;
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

inline void radial_fill(cairo_t* cr, double x, double y, double r0, double r1,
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
    cairo_pattern_add_color_stop_rgb(g, 0, kBrassLight.r, kBrassLight.g, kBrassLight.b);
    cairo_pattern_add_color_stop_rgb(g, 0.5, kBrass.r, kBrass.g, kBrass.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kBrassDark.r, kBrassDark.g, kBrassDark.b);
    cairo_new_path(cr);
    cairo_arc(cr, x, y, r, 0, 2 * M_PI);
    cairo_set_source(cr, g);
    cairo_stroke(cr);
    cairo_pattern_destroy(g);
    cairo_new_path(cr);
}

// ---- parts -----------------------------------------------------------
inline void cream_knob(cairo_t* cr, double cx, double cy, double r, double norm)
{
    const double a = knob_angle(norm);
    cairo_new_path(cr);

    cairo_pattern_t* sh = cairo_pattern_create_radial(cx + r * 0.14, cy + r * 0.20, r * 0.75,
                                                      cx + r * 0.14, cy + r * 0.20, r * 1.3);
    cairo_pattern_add_color_stop_rgba(sh, 0, 0, 0, 0, 0.45);
    cairo_pattern_add_color_stop_rgba(sh, 1, 0, 0, 0, 0.0);
    cairo_arc(cr, cx + r * 0.14, cy + r * 0.20, r * 1.3, 0, 2 * M_PI);
    cairo_set_source(cr, sh);
    cairo_fill(cr);
    cairo_pattern_destroy(sh);

    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
    cairo_pattern_t* sk = cairo_pattern_create_linear(cx - r * 0.8, cy - r, cx + r, cy + r);
    cairo_pattern_add_color_stop_rgb(sk, 0, 0.30, 0.30, 0.30);
    cairo_pattern_add_color_stop_rgb(sk, 0.5, 0.12, 0.12, 0.12);
    cairo_pattern_add_color_stop_rgb(sk, 1, 0.04, 0.04, 0.04);
    cairo_set_source(cr, sk);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(sk);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.85);
    cairo_set_line_width(cr, r * 0.05);
    cairo_stroke(cr);

    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r * 0.82, 0, 2 * M_PI);
    cairo_pattern_t* f = cairo_pattern_create_radial(cx - r * 0.32, cy - r * 0.40, r * 0.05,
                                                     cx, cy, r * 0.85);
    cairo_pattern_add_color_stop_rgb(f, 0, 0.97, 0.95, 0.90);
    cairo_pattern_add_color_stop_rgb(f, 0.6, 0.89, 0.86, 0.79);
    cairo_pattern_add_color_stop_rgb(f, 1, 0.72, 0.69, 0.62);
    cairo_set_source(cr, f);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(f);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.55);
    cairo_set_line_width(cr, r * 0.03);
    cairo_stroke(cr);

    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_width(cr, r * 0.11);
    cairo_set_source_rgb(cr, 0.08, 0.08, 0.09);
    cairo_move_to(cr, cx + r * 0.18 * std::cos(a), cy + r * 0.18 * std::sin(a));
    cairo_line_to(cr, cx + r * 0.72 * std::cos(a), cy + r * 0.72 * std::sin(a));
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
    cairo_new_path(cr);
}

inline void slide_switch(cairo_t* cr, double cx, double cy, int pos)
{
    const double w = 38, h = 15;
    cairo_new_path(cr);
    rounded_rect(cr, cx - w / 2, cy - h / 2, w, h, 3);
    cairo_set_source_rgb(cr, 0.08, 0.08, 0.09);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.35);
    cairo_set_line_width(cr, 0.8);
    cairo_stroke(cr);
    const double tw = 17, th = 13;
    const double tx = pos ? cx + w / 2 - tw - 1 : cx - w / 2 + 1;
    cairo_pattern_t* g = cairo_pattern_create_linear(tx, cy - th / 2, tx, cy + th / 2);
    cairo_pattern_add_color_stop_rgb(g, 0, kBrassLight.r, kBrassLight.g, kBrassLight.b);
    cairo_pattern_add_color_stop_rgb(g, 1, kBrass.r, kBrass.g, kBrass.b);
    rounded_rect(cr, tx, cy - th / 2, tw, th, 2);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.45);
    cairo_set_line_width(cr, 0.8);
    for (int i = 0; i < 3; ++i) {
        const double lx = tx + 4.5 + i * 3.5;
        cairo_move_to(cr, lx, cy - th / 2 + 3);
        cairo_line_to(cr, lx, cy + th / 2 - 3);
    }
    cairo_stroke(cr);
}

// Black tread plate that is also the footswitch, now a bolted hatch.
inline void tread(cairo_t* cr, bool down)
{
    cairo_new_path(cr);
    const double x = FOOT_X - FOOT_W / 2, y = FOOT_Y - FOOT_H / 2;
    rounded_rect(cr, x, y + (down ? 1.0 : 0.0), FOOT_W, FOOT_H, 8);
    cairo_pattern_t* g = cairo_pattern_create_linear(x, y, x, y + FOOT_H);
    cairo_pattern_add_color_stop_rgb(g, 0, 0.11, 0.11, 0.12);
    cairo_pattern_add_color_stop_rgb(g, 1, 0.045, 0.045, 0.05);
    cairo_set_source(cr, g);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(g);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.7);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);
    rounded_rect(cr, x + 3, y + 3, FOOT_W - 6, FOOT_H - 6, 6);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.06);
    cairo_set_line_width(cr, 0.9);
    cairo_stroke(cr);
    cairo_save(cr);
    rounded_rect(cr, x + 3, y + 3, FOOT_W - 6, FOOT_H - 6, 6);
    cairo_clip(cr);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.045);
    cairo_set_line_width(cr, 0.7);
    for (double d = -FOOT_H; d < FOOT_W + FOOT_H; d += 7.0) {
        cairo_move_to(cr, x + d, y);
        cairo_line_to(cr, x + d + FOOT_H, y + FOOT_H);
        cairo_move_to(cr, x + d, y + FOOT_H);
        cairo_line_to(cr, x + d + FOOT_H, y);
    }
    cairo_stroke(cr);
    cairo_restore(cr);
    cairo_save(cr);
    cairo_translate(cr, 0, 2.0);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.14);
    il_maker::draw(cr, FOOT_X, FOOT_Y + 8, 24.0);
    cairo_restore(cr);
}

inline void led(cairo_t* cr, double cx, double cy, bool lit)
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

// ---- the scene -------------------------------------------------------
inline void scene(cairo_t* cr)
{
    cairo_new_path(cr);
    cairo_rectangle(cr, 0, 0, W, H);
    vgrad(cr, 0, H, { { 0, kSeaTop }, { 0.55, { 0.020, 0.070, 0.110 } },
                      { 1, kSeaBottom } });

    // light rays
    for (int i = 0; i < 5; ++i) {
        cairo_new_path(cr);
        cairo_move_to(cr, 60 + i * 55, -10);
        cairo_line_to(cr, 20 + i * 70, 430);
        cairo_line_to(cr, 60 + i * 70, 430);
        cairo_close_path(cr);
        set(cr, { 0.55, 0.85, 0.85 }, 0.05);
        cairo_fill(cr);
    }
    // bubbles
    for (int i = 0; i < 16; ++i) {
        const double x = 12 + (i * 67) % 316;
        const double y = 30 + (i * 53) % 400;
        cairo_new_path(cr);
        cairo_arc(cr, x, y, 1.4 + (i % 3), 0, 2 * M_PI);
        set(cr, { 0.75, 0.92, 0.95 }, 0.32);
        cairo_fill(cr);
    }

    // the bell: a wide domed brass chamber
    cairo_new_path(cr);
    cairo_move_to(cr, 18, 408);
    cairo_line_to(cr, 18, 246);
    cairo_curve_to(cr, 26, 182, 92, 150, 170, 148);
    cairo_curve_to(cr, 248, 150, 314, 182, 322, 246);
    cairo_line_to(cr, 322, 408);
    cairo_close_path(cr);
    cairo_pattern_t* hg = cairo_pattern_create_linear(36, 148, 304, 408);
    cairo_pattern_add_color_stop_rgb(hg, 0, 0.89, 0.73, 0.37);
    cairo_pattern_add_color_stop_rgb(hg, 0.45, 0.60, 0.45, 0.18);
    cairo_pattern_add_color_stop_rgb(hg, 1, 0.34, 0.24, 0.09);
    cairo_set_source(cr, hg);
    cairo_fill(cr);
    cairo_pattern_destroy(hg);
    cairo_new_path(cr);
    cairo_move_to(cr, 18, 408);
    cairo_line_to(cr, 18, 246);
    cairo_curve_to(cr, 26, 182, 92, 150, 170, 148);
    cairo_curve_to(cr, 248, 150, 314, 182, 322, 246);
    cairo_line_to(cr, 322, 408);
    cairo_close_path(cr);
    set(cr, { 0.18, 0.12, 0.05 }, 0.85);
    cairo_set_line_width(cr, 1.6);
    cairo_stroke(cr);

    // rivets along the dome and the rim band
    for (int i = 0; i < 13; ++i) {
        const double a = M_PI + i * M_PI / 12;
        rivet(cr, 170 + std::cos(a) * 140, 258 + std::sin(a) * 104, 2.0);
    }
    for (int i = 0; i < 12; ++i)
        rivet(cr, 28 + i * 26, 372, 2.0);
    cairo_new_path(cr);
    cairo_move_to(cr, 18, 362);
    cairo_line_to(cr, 322, 362);
    set(cr, { 0.20, 0.13, 0.05 }, 0.55);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    // front porthole
    cairo_new_path(cr);
    cairo_arc(cr, 170, 216, 40, 0, 2 * M_PI);
    set(cr, { 0.04, 0.09, 0.11 });
    cairo_fill(cr);
    cairo_new_path(cr);
    cairo_arc(cr, 170, 216, 35, 0, 2 * M_PI);
    radial_fill(cr, 160, 202, 3, 36, kGlass, 0.9, { 0.05, 0.16, 0.20 }, 0.95);
    for (int i = 0; i < 4; ++i) {
        cairo_new_path(cr);
        cairo_arc(cr, 152 + (i % 2) * 26, 204 + i * 12, 2.4, 0, 2 * M_PI);
        set(cr, { 0.8, 0.95, 0.95 }, 0.55);
        cairo_fill(cr);
    }
    cairo_new_path(cr);
    cairo_arc(cr, 170, 216, 35, 0, 2 * M_PI);
    set(cr, { 0.10, 0.07, 0.03 }, 0.9);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);
    brass_ring(cr, 170, 216, 40, 5.0);
    for (int i = 0; i < 10; ++i) {
        const double a = i * 2 * M_PI / 10;
        rivet(cr, 170 + std::cos(a) * 45, 216 + std::sin(a) * 45, 1.7);
    }

    // air hoses from the shoulders
    for (int d = -1; d <= 1; d += 2) {
        cairo_new_path(cr);
        cairo_move_to(cr, 170 + d * 146, 268);
        cairo_curve_to(cr, 170 + d * 182, 252, 170 + d * 190, 320,
                       170 + d * 182, 380);
        set(cr, { 0.08, 0.07, 0.05 });
        cairo_set_line_width(cr, 9.0);
        cairo_stroke(cr);
        cairo_new_path(cr);
        cairo_move_to(cr, 170 + d * 146, 268);
        cairo_curve_to(cr, 170 + d * 182, 252, 170 + d * 190, 320,
                       170 + d * 182, 380);
        set(cr, { 0.55, 0.42, 0.20 }, 0.45);
        cairo_set_line_width(cr, 2.0);
        cairo_stroke(cr);
    }

    // valve-wheel rings around the four knobs
    for (int i = 0; i < 4; ++i)
        brass_ring(cr, KX[i], KNOB_Y, KNOB_R + 6, 5.0);

    // the helmet lamp on its bracket
    cairo_set_line_width(cr, 3.0);
    set(cr, { 0.24, 0.17, 0.07 });
    cairo_new_path(cr);
    cairo_move_to(cr, 170, 150);
    cairo_line_to(cr, 170, 128);
    cairo_stroke(cr);
    cairo_new_path(cr);
    cairo_arc(cr, LED_X, LED_Y, 17, 0, 2 * M_PI);
    set(cr, { 0.10, 0.08, 0.04 });
    cairo_fill(cr);
    brass_ring(cr, LED_X, LED_Y, 17, 3.5);

    // seabed
    cairo_new_path(cr);
    cairo_move_to(cr, 0, 470);
    for (int i = 1; i <= 12; ++i)
        cairo_line_to(cr, W * i / 12, 462 + 8 * std::sin(i * 1.3));
    cairo_line_to(cr, W, H);
    cairo_line_to(cr, 0, H);
    cairo_close_path(cr);
    set(cr, { 0.030, 0.060, 0.075 });
    cairo_fill(cr);
    for (int i = 0; i < 7; ++i) {
        const double x = 16 + i * 46;
        const double y = 500 + (i % 3) * 12;
        ellipse(cr, x, y, 16 + (i % 3) * 5, 6);
        set(cr, { 0.06, 0.10, 0.11 }, 0.8);
        cairo_fill(cr);
    }

    // the bolted hatch frame for the footswitch
    cairo_new_path(cr);
    rounded_rect(cr, 92, 408, 156, 110, 10);
    cairo_pattern_t* fg = cairo_pattern_create_linear(0, 408, 0, 518);
    cairo_pattern_add_color_stop_rgb(fg, 0, kBrassLight.r, kBrassLight.g, kBrassLight.b);
    cairo_pattern_add_color_stop_rgb(fg, 0.5, kBrass.r, kBrass.g, kBrass.b);
    cairo_pattern_add_color_stop_rgb(fg, 1, kBrassDark.r, kBrassDark.g, kBrassDark.b);
    cairo_set_source(cr, fg);
    cairo_fill(cr);
    cairo_pattern_destroy(fg);
    cairo_new_path(cr);
    rounded_rect(cr, 92, 408, 156, 110, 10);
    set(cr, { 0.16, 0.10, 0.03 }, 0.9);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);
    for (int i = 0; i < 6; ++i) {
        rivet(cr, 104 + i * 27, 418, 2.0);
        rivet(cr, 104 + i * 27, 508, 2.0);
    }
}

// ---- title -----------------------------------------------------------
inline void title(cairo_t* cr)
{
    set(cr, { 0.02, 0.02, 0.02 }, 0.55);
    il_brand::draw(cr, W / 2 + 1.2, 77.0, 44.0);
    set(cr, kCream);
    il_brand::draw(cr, W / 2, 76.0, 44.0);
    text(cr, "COMPRESSION SUSTAINER", W / 2, 96.0, 8.0, kBrassLight, kCenter,
         true, "DejaVu Sans", W - 60, 2.2);
}

// ---- layers ----------------------------------------------------------
enum Layer {
    kLayerBody     = 1 << 0,   // enclosure, scene, print, tread, footswitch
    kLayerKnobs    = 1 << 1,   // LEVEL / TONE / ATTACK / SUSTAIN
    kLayerSwitch   = 1 << 2,   // VCA 1986 / LATER
    kLayerLed      = 1 << 3,
    kLayerAll      = 0xff
};

inline double norm(const State& s, int p)
{
    for (const Control& c : kControls)
        if (c.param == p)
            return (s.value[p] - c.min) / (c.max - c.min);
    return 0.0;
}

inline void draw(cairo_t* cr, const State& s, unsigned layers = kLayerAll)
{
    if (layers & kLayerBody) {
        // the scene is the face: clip it to the enclosure
        cairo_new_path(cr);
        rounded_rect(cr, 0, 0, W, H, 11);
        set(cr, { 0.03, 0.04, 0.05 });
        cairo_fill(cr);
        cairo_save(cr);
        rounded_rect(cr, 1.2, 1.2, W - 2.4, H - 2.4, 10);
        cairo_clip(cr);
        scene(cr);
        cairo_restore(cr);
        cairo_new_path(cr);
        rounded_rect(cr, 1.2, 1.2, W - 2.4, H - 2.4, 10);
        set(cr, kBrassLight, 0.35);
        cairo_set_line_width(cr, 0.9);
        cairo_stroke(cr);

        title(cr);

        // knob legends
        const char* names[4] = { "LEVEL", "TONE", "ATTACK", "SUSTAIN" };
        for (int i = 0; i < 4; ++i) {
            text(cr, names[i], KX[i], 340.0, 10.0, kCream, kCenter, true,
                 "DejaVu Sans Condensed", 62.0);

        }

        // VCA selector
        text(cr, "VCA", SW_X, SW_Y - 20.0, 10.0, kCream, kCenter, true,
             "DejaVu Sans Condensed", 34.0);
        text(cr, "1986", SW_X - 30, SW_Y + 4.0, 8.0, kSoft, kRight, false,
             "DejaVu Sans");
        text(cr, "LATER", SW_X + 30, SW_Y + 4.0, 8.0, kSoft, kLeft, false,
             "DejaVu Sans");

        // black tread plate (the footswitch) in its hatch
        tread(cr, s.value[P_BYPASS] > 0.5f);
    }

    if (layers & kLayerKnobs)
        for (int i = 0; i < 4; ++i)
            cream_knob(cr, KX[i], KNOB_Y, KNOB_R, norm(s, P_LEVEL + i));

    if (layers & kLayerSwitch)
        slide_switch(cr, SW_X, SW_Y, s.value[P_VCA] > 0.5f ? 1 : 0);

    if (layers & kLayerLed)
        led(cr, LED_X, LED_Y, s.value[P_BYPASS] < 0.5f);
}

} // namespace il_art
