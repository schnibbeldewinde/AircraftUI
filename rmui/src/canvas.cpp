// Drawing with smoothed edges into one strip. Every function calculates, for each pixel, how much of it is covered (0 ... 1),
// and blend() mixes the colour accordingly. Whole runs of covered pixels take the fast way through span().
//
// Single precision only: the FPU of the Cortex-M33 has no double. A literal without "f" would be calculated in software.
#include "rmui/canvas.hpp"

#include <cstring>

namespace rmui {

namespace themes {
//                            Background Primary   Secondary Command   Normal    Caution   Warning   Advisory  OnAlert   Sky       Ground    Shade     Label     Key
const Theme HudGreen = {"HUD green", {0x000000, 0x30FF60, 0x188030, 0x30FF60, 0x30FF60, 0x30FF60, 0x30FF60, 0x30FF60, 0x000000, 0x000000, 0x0A3014, 0x0A3014, 0x30FF60, 0x188030}, true};
const Theme ColorMfd = {"Colour MFD", {0x000000, 0xF0F0F0, 0x808080, 0xFF40FF, 0x00C040, 0xFFC800, 0xFF2020, 0x40E0FF, 0x000000, 0x1060C0, 0x704018, 0x484850, 0xF0F0F0, 0x808080}, false};
// Colours in the manner of airliner displays: cyan units, green values, grey tapes (AC 25-11B table 11).
const Theme Airliner = {"Airliner", {0x000000, 0xF0F0F0, 0x808080, 0xFF40FF, 0x20E050, 0xFFB000, 0xFF2020, 0x40D0FF, 0x000000, 0x1878C8, 0x8C4E18, 0x505060, 0xF0F0F0, 0x808080}, false};
// Engine monitors of small aircraft: pale blue names, white numbers, keys with a blue sheen, grey panel.
const Theme GeneralAviation = {"General aviation", {0x000000, 0xF4F4F4, 0x8A8A90, 0xFF40FF, 0x30E020, 0xF0D820, 0xF01010, 0x48B8E0, 0x000000, 0x1878C8, 0x8C4E18, 0x40444A, 0xC4D2E6, 0x5C7088}, false};
const Theme Classic = {"Classic", {0x101010, 0xF4EFE0, 0x7C7868, 0xFF9020, 0x209848, 0xF0C000, 0xE02818, 0xF4EFE0, 0x000000, 0x3878A8, 0x5C3C20, 0x3C3A34, 0xF4EFE0, 0x7C7868}, false};
// NVIS green lies outside sRGB; these give the look, not the chromaticity (PLAN.md 2.2).
const Theme NvisA = {"NVIS A look", {0x000000, 0x40D090, 0x206848, 0x40D090, 0x40D090, 0xFFB800, 0xFFB800, 0x40D090, 0x000000, 0x08281C, 0x14402C, 0x14402C, 0x40D090, 0x206848}, false};
const Theme NvisB = {"NVIS B look", {0x000000, 0x74E62E, 0x3A7317, 0x74E62E, 0x74E62E, 0xFFB800, 0xFF2A2A, 0x74E62E, 0x000000, 0x10280A, 0x264A10, 0x264A10, 0x74E62E, 0x3A7317}, false};
#define RMUI_MONO(name, full, half) {name, {0x000000, full, half, full, full, full, full, full, 0x000000, 0x000000, half, half, full, half}, true}
const Theme MonoGreen = RMUI_MONO("Mono green", 0x40FF40, 0x1C701C);
const Theme MonoYellow = RMUI_MONO("Mono yellow", 0xFFE020, 0x70620E);
const Theme MonoOrange = RMUI_MONO("Mono orange", 0xFF9010, 0x703F07);
const Theme MonoRed = RMUI_MONO("Mono red", 0xFF3020, 0x70150E);
const Theme MonoWhite = RMUI_MONO("Mono white", 0xF4F8FF, 0x6B6D70);
const Theme MonoBlue = RMUI_MONO("Mono blue", 0x50A0FF, 0x234670);
#undef RMUI_MONO
}  // namespace themes

Canvas::Canvas(void* buffer, int width, PixelFormat f, const Theme& t)
    : buf_(buffer), w_(width), format_(f), color_(is_color(f)), theme_(&t) {
    for (int i = 0; i < int(Role::Count); ++i) {
        uint32_t c = t.rgb[i];
        int r = int(c >> 16) & 255, g = int(c >> 8) & 255, b = int(c) & 255;
        c565_[i] = uint16_t((r >> 3) << 11 | (g >> 2) << 5 | (b >> 3));
        // Panels without colour know two brightness levels only: full and secondary (1472H 5.17.26.2).
        Role ro = Role(i);
        lum_[i] = (ro == Role::Background || ro == Role::OnAlert || ro == Role::Sky) ? 0
                  : (ro == Role::Secondary || ro == Role::Ground || ro == Role::Shade || ro == Role::Key) ? 85
                                                                                     : 255;
        black_[i] = ro == Role::Background || (ro != Role::OnAlert && (color_ ? t.rgb[i] == t.rgb[0] : lum_[i] == 0));
    }
}
void Canvas::behind(void* copy) {
    behind_ = copy;
    if (copy) memcpy(copy, buf_, behind_size(w_, rows_, format_));
}

void Canvas::begin_strip(int y0, int rows) {
    y0_ = y0;
    rows_ = rows;
    no_clip();
    fill({0, y0, w_, rows}, Role::Background);
}
void Canvas::no_clip() {
    cx0_ = 0; cx1_ = w_; cy0_ = y0_; cy1_ = y0_ + rows_; cr_ = 0;
}
void Canvas::clip(Rect r) {
    no_clip();
    cx0_ = clamp(r.x, 0, w_); cx1_ = clamp(r.right(), 0, w_);
    cy0_ = max(cy0_, r.y); cy1_ = min(cy1_, r.bottom());
}
void Canvas::clip_more(Rect r) {
    cx0_ = max(cx0_, r.x); cx1_ = min(cx1_, r.right());
    cy0_ = max(cy0_, r.y); cy1_ = min(cy1_, r.bottom());
}
void Canvas::clip_circle(Vec c, float r) {
    no_clip();
    cc_ = c; cr_ = r;
    cy0_ = max(cy0_, ifloor(c.y - r)); cy1_ = min(cy1_, iceil(c.y + r));
}

bool Canvas::row_span(int y, int& x0, int& x1) const {
    if (y < cy0_ || y >= cy1_) return false;
    x0 = max(x0, cx0_); x1 = min(x1, cx1_);
    if (cr_ > 0) {
        float dy = float(y) + 0.5f - cc_.y, s = cr_ * cr_ - dy * dy;
        if (s <= 0) return false;
        s = root(s);
        x0 = max(x0, iround(cc_.x - s)); x1 = min(x1, iround(cc_.x + s));
    }
    return x0 < x1;
}

// Solid pixels [x0, x1), already clipped.
void Canvas::span(int y, int x0, int x1, Role role) {
    if (x0 >= x1) return;
    if (behind_ && black_[int(role)]) {
        size_t px = color_ ? 2 : 1, at = (size_t(y - y0_) * size_t(w_) + size_t(x0)) * px;
        memcpy(static_cast<uint8_t*>(buf_) + at, static_cast<const uint8_t*>(behind_) + at, size_t(x1 - x0) * px);
        return;
    }
    if (color_) {
        uint16_t* p = static_cast<uint16_t*>(buf_) + (y - y0_) * w_;
        uint16_t c = c565_[int(role)];
        for (int x = x0; x < x1; ++x) p[x] = c;
        return;
    }
    uint8_t* p = static_cast<uint8_t*>(buf_) + (y - y0_) * w_;
    if (mono() && (role == Role::Ground || role == Role::Shade)) {  // 1 bit has no second level: sparse pattern instead
        const uint8_t* q = behind_ ? static_cast<const uint8_t*>(behind_) + (y - y0_) * w_ : nullptr;
        for (int x = x0; x < x1; ++x) p[x] = ((x + 2 * y) & 3) == 0 ? 255 : q ? q[x] : 0;
        return;
    }
    uint8_t v = lum_[int(role)];
    if (mono() && v) v = 255;
    memset(p + x0, v, size_t(x1 - x0));
}

// cov = covered part of the pixel. The RGB565 way spreads the three colours over 32 bits, so that one multiplication mixes all of them.
void Canvas::blend(int x, int y, float cov, Role role) {
    if (cov <= 0) return;
    if (cov >= 1) { span(y, x, x + 1, role); return; }
    if (mono()) { if (cov >= 0.5f) span(y, x, x + 1, role); return; }
    int at = (y - y0_) * w_ + x;
    bool clear = behind_ && black_[int(role)];
    if (color_) {
        uint16_t& d = static_cast<uint16_t*>(buf_)[at];
        uint32_t a = uint32_t(cov * 32.0f + 0.5f), s = clear ? static_cast<const uint16_t*>(behind_)[at] : c565_[int(role)];
        uint32_t sx = (s | s << 16) & 0x07E0F81F, dx = (d | uint32_t(d) << 16) & 0x07E0F81F;
        uint32_t o = ((sx * a + dx * (32 - a)) >> 5) & 0x07E0F81F;
        d = uint16_t(o | o >> 16);
    } else {
        uint8_t& d = static_cast<uint8_t*>(buf_)[at];
        int a = int(cov * 256.0f), s = clear ? static_cast<const uint8_t*>(behind_)[at] : lum_[int(role)];
        d = uint8_t((s * a + d * (256 - a)) >> 8);
    }
}

void Canvas::fill(Rect r, Role role) {
    for (int y = max(r.y, cy0_); y < min(r.bottom(), cy1_); ++y) {
        int x0 = r.x, x1 = r.right();
        if (row_span(y, x0, x1)) span(y, x0, x1, role);
    }
}
void Canvas::frame(Rect r, int t, Role role) {
    fill({r.x, r.y, r.w, t}, role);
    fill({r.x, r.bottom() - t, r.w, t}, role);
    fill({r.x, r.y + t, t, r.h - 2 * t}, role);
    fill({r.right() - t, r.y + t, t, r.h - 2 * t}, role);
}

// Coverage = signed distance to the nearest edge + 1/2. Interior runs are filled without per-pixel work.
void Canvas::polygon(const Vec* p, int n, Role role) {
    if (n < 3 || n > 8) return;
    float ylo = p[0].y, yhi = ylo, xlo = p[0].x, xhi = xlo, area = 0;
    for (int i = 0; i < n; ++i) {
        const Vec &a = p[i], &b = p[(i + 1) % n];
        ylo = min(ylo, a.y); yhi = max(yhi, a.y); xlo = min(xlo, a.x); xhi = max(xhi, a.x);
        area += (a.x - p[0].x) * (b.y - p[0].y) - (b.x - p[0].x) * (a.y - p[0].y);
    }
    if (!finite(xlo) || !finite(xhi) || !finite(ylo) || !finite(yhi) || !visible(ylo - 1, yhi + 1)) return;
    float ea[8], eb[8], ec[8];
    int m = 0;
    for (int i = 0; i < n; ++i) {
        const Vec &a = p[i], &b = p[(i + 1) % n];
        float dx = b.x - a.x, dy = b.y - a.y, l = root(dx * dx + dy * dy);
        if (l < 1e-3f) continue;
        float s = (area > 0 ? 1.0f : -1.0f) / l;
        ea[m] = -dy * s; eb[m] = dx * s; ec[m] = -(ea[m] * a.x + eb[m] * a.y);
        ++m;
    }
    if (m < 3) return;
    int yb = max(cy0_, ifloor(ylo - 0.5f)), ye = min(cy1_, iceil(yhi + 0.5f));
    for (int y = yb; y < ye; ++y) {
        int x0 = ifloor(xlo - 0.5f), x1 = iceil(xhi + 0.5f);
        if (!row_span(y, x0, x1)) continue;
        float yc = float(y) + 0.5f, row[8];
        float in0 = float(x0), in1 = float(x1), out0 = in0, out1 = in1;
        bool full = true, any = true;
        for (int i = 0; i < m; ++i) {
            row[i] = eb[i] * yc + ec[i];
            if (absf(ea[i]) < 1e-5f) {
                if (row[i] <= -0.5f) any = false;
                if (row[i] < 0.5f) full = false;
                continue;
            }
            // Pixel x is fully covered by edge i from `hi`, touched from `lo` (mirrored for ea < 0).
            float hi = clamp((0.5f - row[i]) / ea[i] - 0.5f, -4000.0f, 8000.0f);
            float lo = clamp((-0.5f - row[i]) / ea[i] - 0.5f, -4000.0f, 8000.0f);
            if (ea[i] > 0) { in0 = max(in0, hi); out0 = max(out0, lo); }
            else { in1 = min(in1, hi + 1); out1 = min(out1, lo + 1); }
        }
        if (!any) continue;
        int o0 = max(x0, ifloor(out0)), o1 = min(x1, iceil(out1));
        if (o0 >= o1) continue;
        int f0 = o1, f1 = o1;
        if (full) {
            f0 = clamp(iceil(in0), o0, o1);
            f1 = clamp(ifloor(in1), f0, o1);
            if (f0 >= f1) f0 = f1 = o1;
        }
        auto edge = [&](int a, int b) {
            for (int x = a; x < b; ++x) {
                float xc = float(x) + 0.5f, d = 1;
                for (int i = 0; i < m; ++i) d = min(d, ea[i] * xc + row[i] + 0.5f);
                blend(x, y, d, role);
            }
        };
        edge(o0, f0);
        span(y, f0, f1, role);
        edge(f1, o1);
    }
}

// Black is written as OnAlert: the background may be another colour, and with transparent black it would not cover anything.
void Canvas::polygon(const Vec* p, int n, Role role, Shadow shadow, float size) {
    if (n < 3 || n > 8) return;
    if (shadow == Shadow::Edge || shadow == Shadow::Trail) {
        for (int i = 0; i < n; ++i) { line(p[i], p[(i + 1) % n], size * 2, Role::OnAlert); disc(p[i], size, Role::OnAlert); }
    } else if (shadow == Shadow::Drop) {
        Vec q[8];
        for (int i = 0; i < n; ++i) q[i] = {p[i].x + size, p[i].y + size * 1.5f};
        polygon(q, n, Role::OnAlert);
    }
    polygon(p, n, role);
}

void Canvas::line(Vec a, Vec b, float width, Role role) {
    width = max(width, 1.0f);
    float dx = b.x - a.x, dy = b.y - a.y, l = root(dx * dx + dy * dy);
    if (l < 1e-3f || !visible(min(a.y, b.y) - width, max(a.y, b.y) + width)) return;
    int w = iround(width);
    if (absf(dx) < 0.01f) {  // crisp axis-parallel lines
        int y0 = iround(min(a.y, b.y)), y1 = iround(max(a.y, b.y));
        fill({iround(a.x - float(w) * 0.5f), y0, w, max(1, y1 - y0)}, role);
        return;
    }
    if (absf(dy) < 0.01f) {
        int x0 = iround(min(a.x, b.x)), x1 = iround(max(a.x, b.x));
        fill({x0, iround(a.y - float(w) * 0.5f), max(1, x1 - x0), w}, role);
        return;
    }
    if (mono()) width = max(width, 1.2f);
    float nx = -dy / l * width * 0.5f, ny = dx / l * width * 0.5f;
    Vec q[4] = {{a.x + nx, a.y + ny}, {b.x + nx, b.y + ny}, {b.x - nx, b.y - ny}, {a.x - nx, a.y - ny}};
    polygon(q, 4, role);
}
void Canvas::dashed(Vec a, Vec b, float width, float on, float off, Role role) {
    float dx = b.x - a.x, dy = b.y - a.y, l = root(dx * dx + dy * dy);
    if (l < 1 || on < 0.5f) return;
    dx /= l; dy /= l;
    for (float s = 0; s < l; s += on + off) {
        float e = min(l, s + on);
        line({a.x + dx * s, a.y + dy * s}, {a.x + dx * e, a.y + dy * e}, width, role);
    }
}

void Canvas::ring(Vec c, float r0, float r1, float d0, float d1, Role role) {
    if (!(r1 > 0) || !visible(c.y - r1 - 1, c.y + r1 + 1)) return;
    if (mono() && r0 > 0 && r1 - r0 < 1.2f) { float m = (r0 + r1) / 2; r0 = m - 0.6f; r1 = m + 0.6f; }
    float sweep = d1 - d0;
    bool all = sweep >= 359.99f;
    if (sweep <= 0) return;
    // Half-planes through the centre: inside is clockwise of d0 and counter-clockwise of d1.
    float ax = cos_deg(d0), ay = sin_deg(d0), bx = -cos_deg(d1), by = -sin_deg(d1);
    int yb = max(cy0_, ifloor(c.y - r1 - 0.5f)), ye = min(cy1_, iceil(c.y + r1 + 0.5f));
    float ro = r1 + 0.5f, ri = r0 - 0.5f;
    bool solid = r0 < 0 && all;
    for (int y = yb; y < ye; ++y) {
        float dy = float(y) + 0.5f - c.y, s = ro * ro - dy * dy;
        if (s <= 0) continue;
        s = root(s);
        int x0 = ifloor(c.x - s), x1 = iceil(c.x + s);
        if (!row_span(y, x0, x1)) continue;
        int h0 = x1, h1 = x1;  // run that needs no per-pixel work: hole of a ring, inside of a disc
        float rr = solid ? r1 - 0.5f : ri;
        if (rr > 0 && rr * rr > dy * dy) {
            float q = root(rr * rr - dy * dy);
            h0 = clamp(iceil(c.x - q), x0, x1); h1 = clamp(ifloor(c.x + q), h0, x1);
            if (solid) span(y, h0, h1, role);
        }
        for (int x = x0; x < x1; ++x) {
            if (x == h0 && h1 > h0) { x = h1; if (x >= x1) break; }
            float dx = float(x) + 0.5f - c.x, d = root(dx * dx + dy * dy);
            float cov = min(r1 - d, r0 >= 0 ? d - r0 : 1.0f) + 0.5f;
            if (!all) {
                float a = dx * ax + dy * ay + 0.5f, b = dx * bx + dy * by + 0.5f;
                cov = min(cov, sweep <= 180 ? min(a, b) : max(a, b));
            }
            blend(x, y, cov, role);
        }
    }
}

// One pixel row of a free shape, sampled on four lines with exact horizontal coverage.
void Canvas::area_row(int y, const float (*x)[kCross], const int* n, Role role) {
    float lo = 1e6f, hi = -1e6f;
    bool even = true;
    for (int k = 0; k < 4; ++k) {
        if (n[k]) { lo = min(lo, x[k][0]); hi = max(hi, x[k][n[k] - 1]); }
        even = even && n[k] == n[0];
    }
    if (!(hi > lo)) return;
    int x0 = ifloor(max(lo, -4000.0f)), x1 = iceil(min(hi, 8000.0f));
    if (!row_span(y, x0, x1)) return;
    auto edge = [&](int a, int b) {
        for (int i = max(a, x0); i < min(b, x1); ++i) {
            float cov = 0;
            for (int k = 0; k < 4; ++k)
                for (int j = 0; j < n[k]; j += 2) cov += max(0.0f, min(x[k][j + 1], float(i + 1)) - max(x[k][j], float(i)));
            blend(i, y, cov / 4, role);
        }
    };
    if (!even) { edge(x0, x1); return; }
    int at = x0;   // everything left of it is done
    for (int j = 0; j < n[0]; ++j) {
        float a = x[0][j], b = a;
        for (int k = 1; k < 4; ++k) { a = min(a, x[k][j]); b = max(b, x[k][j]); }
        int e0 = clamp(ifloor(max(a, -4000.0f)), at, max(at, x1)), e1 = clamp(iceil(min(b, 8000.0f)), e0, max(e0, x1));
        if (j & 1) span(y, at, e0, role);
        edge(e0, e1);
        at = e1;
    }
}
void Canvas::round_rect(Rect r, float radius, float width, Role role) {
    if (r.w <= 0 || r.h <= 0) return;
    radius = clamp(radius, 0.0f, float(min(r.w, r.h)) / 2);
    if (radius < 0.5f) { if (width > 0) frame(r, max(1, iround(width)), role); else fill(r, role); return; }
    if (mono() && width > 0) width = max(width, 1.2f);
    auto inset = [](float y, float top, float bottom, float q) {   // how far the rounded corner lies inside at this height
        float d = y < top + q ? top + q - y : y > bottom - q ? y - bottom + q : 0;
        return d <= 0 ? 0.0f : q - root(max(0.0f, q * q - d * d));
    };
    float x0 = float(r.x), x1 = float(r.right()), y0 = float(r.y), y1 = float(r.bottom()), w = width;
    area(y0, y1, role, [&](float y, float* x) {
        float i = inset(y, y0, y1, radius);
        x[0] = x0 + i;
        if (w <= 0 || y < y0 + w || y > y1 - w) { x[1] = x1 - i; return 2; }
        float k = inset(y, y0 + w, y1 - w, max(0.0f, radius - w));
        x[1] = x0 + w + k; x[2] = x1 - w - k; x[3] = x1 - i;
        if (x[1] >= x[2]) { x[1] = x[3]; return 2; }
        return 4;
    });
}
// A whole run gets one colour, so it costs no more than a plain area.
void Canvas::tone(int y, int x0, int x1, Role base, Role over, int part) {
    if (!row_span(y, x0, x1) || part <= 0 || mono()) return;
    if (behind_ && black_[int(base)]) { for (int x = x0; x < x1; ++x) blend(x, y, float(part) / 32, over); return; }
    if (color_) {
        uint32_t s = c565_[int(over)], d = c565_[int(base)], a = uint32_t(min(part, 32));
        s = (s | s << 16) & 0x07E0F81F; d = (d | d << 16) & 0x07E0F81F;
        uint32_t o = ((s * a + d * (32 - a) + 0x02008010) >> 5) & 0x07E0F81F;     // rounded, otherwise every shade would turn darker
        uint16_t v = uint16_t(o | o >> 16), *p = static_cast<uint16_t*>(buf_) + (y - y0_) * w_;
        for (int x = x0; x < x1; ++x) p[x] = v;
        return;
    }
    int v = (lum_[int(over)] * part + lum_[int(base)] * (32 - part)) / 32;
    memset(static_cast<uint8_t*>(buf_) + (y - y0_) * w_ + x0, v, size_t(x1 - x0));
}
void Canvas::surface(Rect r, float radius, Finish f, Role role) {
    Role base = f == Finish::Key ? Role::Background : role;
    round_rect(r, radius, 0, mono() && f != Finish::Plain ? Role::Background : base);
    if (f == Finish::Plain || shape_coded()) return;
    radius = clamp(radius, 0.0f, float(min(r.w, r.h)) / 2);
    float deep = max(1.0f, float(r.h) * 0.45f);                                   // of the sheen on a key
    for (int y = max(r.y, cy0_); y < min(r.bottom(), cy1_); ++y) {
        float at = float(y - r.y) + 0.5f, d = max(radius - at, radius - (float(r.h) - at));
        int in = d > 0 ? iceil(radius - root(max(0.0f, radius * radius - d * d))) : 0, x0 = r.x + in, x1 = r.right() - in;
        if (f == Finish::Key) { if (at < deep) tone(y, x0, x1, base, role, iround(22 * (1 - at / deep))); continue; }
        // Brushed: every row has its own shade, broken into streaks. The pattern belongs to the area, not to the strip being drawn.
        uint32_t h = uint32_t(y - r.y) * 2654435761u;
        auto next = [&h] { h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return h; };
        int row = int(next() & 1);
        for (int x = r.x; x < r.right();) {
            int len = 24 + int(next() >> 8 & 127), part = (row + int(next() >> 8 & 1)) * 7 / 2;   // 0, 3, 7: on RGB565 red, green and blue step together, so grey stays grey
            tone(y, max(x, x0), min(x + len, x1), base, Role::Secondary, part);
            x += len;
        }
    }
}

// Clockwise from the top in degrees, 0 ... 360; at most 0.1 degrees off.
static float direction(float dx, float dy) {
    float a = absf(dx), b = absf(dy), q = max(a, b) > 0 ? min(a, b) / max(a, b) : 0;
    float d = q * (45 - (q - 1) * (14.02f + 3.8f * q));
    if (a > b) d = 90 - d;
    if (dy > 0) d = 180 - d;
    return dx < 0 ? 360 - d : d;
}
// One pixel of a trail. One bit knows no shades: a sparse pattern where it is strongest.
void Canvas::haze(int x, int y, float cov, Role role) {
    if (!mono()) blend(x, y, cov, role);
    else if (cov > 0.12f && ((x + 2 * y) & 3) == 0) span(y, x, x + 1, role);
}
static constexpr float kTrail = 0.6f;    // strength at the pointer
void Canvas::trail(Vec c, float r0, float r1, float start, float now, Role role) {
    float sweep = min(absf(now - start), 360.0f), from = min(start, now);
    r0 = max(r0, 0.0f);
    if (!(r1 > r0 + 1) || !(sweep > 0.5f) || !visible(c.y - r1 - 1, c.y + r1 + 1)) return;
    for (int y = max(cy0_, ifloor(c.y - r1)); y < min(cy1_, iceil(c.y + r1)); ++y) {
        float dy = float(y) + 0.5f - c.y, s = r1 * r1 - dy * dy, hole = r0 * r0 - dy * dy;
        if (s <= 0) continue;
        s = root(s); hole = root(hole);
        int x0 = ifloor(c.x - s), x1 = iceil(c.x + s), h0 = iceil(c.x - hole), h1 = ifloor(c.x + hole);
        if (!row_span(y, x0, x1)) continue;
        for (int x = x0; x < x1; ++x) {
            if (x == h0 && h1 > h0) { x = h1; if (x >= x1) break; }
            float dx = float(x) + 0.5f - c.x, a = wrap360(direction(dx, dy) - from);
            if (a > sweep) continue;
            float r = root(dx * dx + dy * dy), f = now > start ? a / sweep : 1 - a / sweep;
            haze(x, y, kTrail * (0.1f + 0.9f * f * f) * clamp((r - r0) / (r1 - r0), 0.0f, 1.0f) * clamp(r1 - r + 0.5f, 0.0f, 1.0f), role);
        }
    }
}
void Canvas::trail(Vec a, Vec b, float side, Role role) {
    bool up = absf(b.y - a.y) > absf(b.x - a.x);
    float from = up ? a.y : a.x, to = up ? b.y : b.x, edge = up ? a.x : a.y, wide = absf(side), len = absf(to - from);
    if (len < 1 || wide < 1) return;
    int u0 = iround(min(from, to)), u1 = iround(max(from, to)), v0 = iround(min(edge, edge + side)), v1 = iround(max(edge, edge + side));
    for (int y = max(cy0_, up ? u0 : v0); y < min(cy1_, up ? u1 : v1); ++y) {
        int x0 = up ? v0 : u0, x1 = up ? v1 : u1;
        if (!row_span(y, x0, x1)) continue;
        for (int x = x0; x < x1; ++x) {
            float u = float(up ? y : x) + 0.5f, v = float(up ? x : y) + 0.5f, f = clamp(absf(u - from) / len, 0.0f, 1.0f);
            haze(x, y, kTrail * (0.1f + 0.9f * f * f) * clamp(1 - absf(v - edge) / wide, 0.0f, 1.0f), role);
        }
    }
}
void Canvas::oval(Vec c, float a, float b, float rot, float width, Role role) {
    if (a < 0.5f || b < 0.5f || !finite(c.x) || !finite(c.y)) return;
    if (absf(a - b) < 0.01f) { ring(c, width > 0 ? max(0.0f, a - width) : -1, a, 0, 360, role); return; }
    if (mono() && width > 0) width = max(width, 1.2f);
    float cs = cos_deg(rot), sn = sin_deg(rot), h = root(a * a * sn * sn + b * b * cs * cs);
    auto cut = [&](float p, float q, float y, float& x0, float& x1) {
        if (p < 0.2f || q < 0.2f) return false;
        float A = cs * cs / (p * p) + sn * sn / (q * q), B = y * cs * sn * (1 / (p * p) - 1 / (q * q)), D = B * B - A * (y * y * (sn * sn / (p * p) + cs * cs / (q * q)) - 1);
        if (D <= 0) return false;
        D = root(D);
        x0 = c.x + (-B - D) / A; x1 = c.x + (-B + D) / A;
        return true;
    };
    area(c.y - h, c.y + h, role, [&](float y, float* x) {
        float l, r, m, n;
        if (!cut(a, b, y - c.y, l, r)) return 0;
        x[0] = l; x[1] = r;
        if (width <= 0 || !cut(a - width, b - width, y - c.y, m, n)) return 2;
        x[1] = max(l, m); x[2] = min(n, r); x[3] = r;
        return 4;
    });
}

// ---- Text ----------------------------------------------------------------
// Strokes on a grid 8 wide and 12 high, coordinates as hex digits "xy"; ';' lifts the pen.
static const char* glyph(char ch) {
    switch (ch) {
        case '0': case 'O': return "30507183897b5c3c1b09031130";
        case '1': return "404c";
        case '2': return "03113050718384760c8c";
        case '3': return "02113050718284755636;5677888a7b5c3c1b0a";
        case '4': return "400989;656c";
        case '5': return "80100625557688897b5c3c1b0a";
        case '6': return "60431608091b3c5c7b898876553516";
        case '7': return "00803c";
        case '8': return "30507182847556361504021130;3617080a1b3c5c7b8a887756";
        case '9': return "2c4976848371503011030416375776";
        case 'A': return "0c408c;1979";
        case 'B': return "00507172745606;5677888a7b5c0c00";
        case 'C': return "837150301103091b3c5c7b89";
        case 'D': return "00406183896b4c0c00";
        case 'E': return "70000c7c;0666";
        case 'F': return "70000c;0666";
        case 'G': return "837150301103091b3c5c7b898757";
        case 'H': return "000c;808c;0686";
        case 'I': return "000c";
        case 'J': return "60695b4c2c1b0a";
        case 'K': return "000c;8007;348c";
        case 'L': return "000c7c";
        case 'M': return "0c0048808c";
        case 'N': return "0c008c80";
        case 'P': return "0c0050718384765707";
        case 'Q': return "30507183897b5c3c1b09031130;598c";
        case 'R': return "0c0050718384765707;478c";
        case 'S': return "82715030110314365677897b5c3c1b0a";
        case 'T': return "0080;404c";
        case 'U': return "00091b3c5c7b8980";
        case 'V': return "004c80";
        case 'W': return "002c436c80";
        case 'X': return "008c;800c";
        case 'Y': return "004680;464c";
        case 'Z': return "00800c8c";
        case '-': return "0666";
        case '+': return "0666;3339";
        case '.': return "0c0c";
        case ',': return "1b0e";
        case ':': return "0404;0a0a";
        case '/': return "0c80";
        case '%': return "0020220200;800c;6a8a8c6c6a";
        case '\'': return "0003";
        case '^': return "102031322313020110";   // degree sign
        case ' ': return "";
        case 'a': return "646c;665414060a1c5c6a";   // small letters, only after "~"; those with a tail reach below the line
        case 'b': return "000c;061454666a5c1c0a";
        case 'c': return "665414060a1c5c6a";
        case 'd': return "606c;665414060a1c5c6a";
        case 'e': return "0868665414060a1c5c6a";
        case 'f': return "5030212c;0454";
        case 'g': return "665414060a1c5c6a;646e5f1f0e";
        case 'h': return "000c;061454666c";
        case 'i': return "040c;0101";
        case 'j': return "242e1f0f;2121";
        case 'k': return "000c;6409;276c";
        case 'l': return "000c";
        case 'm': return "040c;061434464c;465474868c";
        case 'n': return "040c;061454666c";
        case 'o': return "1454666a5c1c0a0614";
        case 'p': return "040f;061454666a5c1c0a";
        case 'q': return "646f;665414060a1c5c6a";
        case 'r': return "040c;072454";
        case 's': return "65541405071858696b5c1c0b";
        case 't': return "212b3c5c;0454";
        case 'u': return "040a1c5c6a;646c";
        case 'v': return "043c64";
        case 'w': return "042c466c84";
        case 'x': return "046c;640c";
        case 'y': return "043c;643c2e1f0f";
        case 'z': return "04640c6c";
        default: return "00808c0c00";
    }
}
static int hex(char c) { return c <= '9' ? c - '0' : c - 'a' + 10; }
static char upper(char c) { return c >= 'a' && c <= 'z' ? char(c - 32) : c; }
static bool digit(char c) { return c >= '0' && c <= '9'; }
static int glyph_width(char c) {
    if (digit(c)) return 8;  // tabular figures: readouts must not jitter
    if (c == ' ') return 4;
    int m = 0, k = 0;
    for (const char* p = glyph(c); *p; ++p)
        if (*p != ';' && !(k++ & 1)) m = max(m, hex(*p));
    return m;
}
static constexpr float kStroke = 0.125f;  // MS33558: height to line width 8:1
static constexpr float kAdvance = 2.2f;   // stroke itself + gap; minimum gap is one stroke (1472H 5.4.7.8)

float Canvas::text_width(const char* s, float h) {
    float sw = h * kStroke, u = (h - sw) / 12, w = 0;
    for (bool written = false; *s; ++s) {
        if (*s == '~') { written = true; continue; }
        w += float(glyph_width(written ? *s : upper(*s))) * u + kAdvance * sw;
    }
    return max(0.0f, w - (kAdvance - 1) * sw);
}

void Canvas::capsule_row(float* mask, int mx0, int mx1, float yc, Vec a, Vec b, float hw) {
    float r = hw + 0.5f;
    if (yc < min(a.y, b.y) - r || yc > max(a.y, b.y) + r) return;
    float dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy, inv = l2 > 1e-6f ? 1 / l2 : 0;
    float xa = min(a.x, b.x), xb = max(a.x, b.x);
    if (absf(dy) > 0.5f) {  // only the part of the stroke near this row
        // Points within r of the stroke project onto it at most r beyond the row band.
        float k = r * (1 + absf(dx) / absf(dy));
        float t = (yc - a.y) / dy, xm = a.x + dx * t, e = k + r;
        xa = max(xa, xm - e); xb = min(xb, xm + e);
    }
    int x0 = max(mx0, ifloor(xa - r)), x1 = min(mx1, iceil(xb + r));
    for (int x = x0; x < x1; ++x) {
        float px = float(x) + 0.5f - a.x, py = yc - a.y;
        float t = clamp((px * dx + py * dy) * inv, 0.0f, 1.0f);
        float ex = px - t * dx, ey = py - t * dy;
        float cov = r - root(ex * ex + ey * ey);
        if (cov > mask[x - mx0]) mask[x - mx0] = cov;
    }
}

void Canvas::text(Vec pos, const char* s, float h, Role role, HAlign al, float rot) {
    if (h < 2) return;
    float width = text_width(s, h), reach = rot != 0 ? width + h : h;
    if (!visible(pos.y - reach, pos.y + reach)) return;
    float x = al == HAlign::Left ? 0 : al == HAlign::Center ? -width / 2 : -width;
    float sw0 = h * kStroke, sw = mono() ? max(1.0f, float(iround(sw0))) : max(1.0f, sw0);
    bool snap = mono() && rot == 0;
    float u = (h - sw) / 12, y = -h / 2 + sw / 2, hw = sw / 2, r = hw + 0.5f;
    float cs = cos_deg(rot), sn = sin_deg(rot);
    constexpr int N = 96, P = 32;
    float mask[N];
    for (bool written = false; *s; ++s) {
        if (*s == '~') { written = true; continue; }
        char ch = written ? *s : upper(*s);
        float gx = x + sw0 / 2;
        x += float(glyph_width(ch)) * (h - sw0) / 12 + kAdvance * sw0;
        Vec v[P];
        bool pen[P];
        int n = 0, k = 0, hx = 0;
        bool up = true;
        float xlo = 1e8f, xhi = -1e8f, ylo = 1e8f, yhi = -1e8f;
        for (const char* p = glyph(ch); *p && n < P; ++p) {
            if (*p == ';') { up = true; continue; }
            if (!(k++ & 1)) { hx = hex(*p); continue; }
            float lx = gx + float(hx) * u, ly = y + float(hex(*p)) * u;
            Vec q{pos.x + lx * cs - ly * sn, pos.y + lx * sn + ly * cs};
            if (snap) {  // stroke centres on the pixel grid
                float o = (iround(sw) & 1) ? 0.5f : 0.0f;
                q.x = float(iround(q.x - o)) + o; q.y = float(iround(q.y - o)) + o;
            }
            v[n] = q; pen[n] = !up; up = false; ++n;
            xlo = min(xlo, q.x); xhi = max(xhi, q.x); ylo = min(ylo, q.y); yhi = max(yhi, q.y);
        }
        if (!n) continue;
        for (int yy = max(cy0_, ifloor(ylo - r)); yy < min(cy1_, iceil(yhi + r)); ++yy) {
            int x0 = ifloor(xlo - r), x1 = iceil(xhi + r);
            if (!row_span(yy, x0, x1)) continue;
            for (int xs = x0; xs < x1; xs += N) {
                int xe = min(x1, xs + N);
                for (int i = 0; i < xe - xs; ++i) mask[i] = 0;
                // The union of the strokes is blended once, so joints do not get heavier.
                for (int i = 1; i < n; ++i)
                    if (pen[i]) capsule_row(mask, xs, xe, float(yy) + 0.5f, v[i - 1], v[i], hw);
                for (int i = 0; i < xe - xs; ++i) blend(xs + i, yy, mask[i], role);
            }
        }
    }
}

float Canvas::segments_width(const char* s, float h) {
    float w = 0;
    for (; *s; ++s) w += *s == '.' ? h * 0.2f : h * 0.72f;
    return w;
}
void Canvas::segments(Vec pos, const char* s, float h, Role role, HAlign al) {
    if (!visible(pos.y - h, pos.y + h)) return;
    float width = segments_width(s, h), x = pos.x - (al == HAlign::Left ? 0 : al == HAlign::Center ? width / 2 : width);
    float t = max(1.0f, float(iround(h * 0.12f))), w = h * 0.5f, y = pos.y - h / 2;
    static const uint8_t code[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    for (; *s; ++s) {
        if (*s == '.') {
            fill({iround(x), iround(y + h - t), iround(t), iround(t)}, role);
            x += h * 0.2f;
            continue;
        }
        uint8_t m = digit(*s) ? code[*s - '0'] : *s == '-' ? 0x40 : 0;
        float x0 = x + h * 0.08f, x1 = x0 + w, g = max(0.5f, t * 0.12f), q = t / 2, yt = y + t / 2, yb = y + h - t / 2, ym = y + h / 2;
        auto hs = [&](float yy) {   // pointed ends, so that neighbours meet with a fine gap
            Vec p[6] = {{x0 + g, yy}, {x0 + g + q, yy - q}, {x1 - g - q, yy - q}, {x1 - g, yy}, {x1 - g - q, yy + q}, {x0 + g + q, yy + q}};
            polygon(p, 6, role);
        };
        auto vs = [&](float xx, float a, float b) {
            Vec p[6] = {{xx, a + g}, {xx + q, a + g + q}, {xx + q, b - g - q}, {xx, b - g}, {xx - q, b - g - q}, {xx - q, a + g + q}};
            polygon(p, 6, role);
        };
        if (m & 1) hs(yt);
        if (m & 2) vs(x1, yt, ym);
        if (m & 4) vs(x1, ym, yb);
        if (m & 8) hs(yb);
        if (m & 16) vs(x0, ym, yb);
        if (m & 32) vs(x0, yt, ym);
        if (m & 64) hs(ym);
        x += h * 0.72f;
    }
}

void Canvas::segments14(Vec pos, const char* s, float h, Role role, HAlign al) {
    if (!visible(pos.y - h, pos.y + h)) return;
    // Bits: a b c d e f g1 g2, then upper left, up, upper right, lower left, down, lower right.
    static const uint16_t letter[26] = {0x00F7, 0x128F, 0x0039, 0x120F, 0x00F9, 0x0071, 0x00BD, 0x00F6, 0x1209, 0x001E, 0x2470, 0x0038, 0x0536,
                                        0x2136, 0x003F, 0x00F3, 0x203F, 0x20F3, 0x00ED, 0x1201, 0x003E, 0x0C30, 0x2836, 0x2D00, 0x1500, 0x0C09};
    static const uint16_t number[10] = {0x003F, 0x0006, 0x00DB, 0x00CF, 0x00E6, 0x00ED, 0x00FD, 0x0007, 0x00FF, 0x00EF};
    float pitch = h * 0.78f, w = h * 0.56f, t = max(1.0f, float(iround(h * 0.11f))), width = pitch * float(text_length(s)) - (pitch - w);
    float x = pos.x - (al == HAlign::Left ? 0 : al == HAlign::Center ? width / 2 : width), y0 = pos.y - h / 2 + t / 2, y2 = pos.y + h / 2 - t / 2, y1 = pos.y;
    for (; *s; ++s, x += pitch) {
        char k = *s >= 'a' && *s <= 'z' ? char(*s - 32) : *s;
        if (k == '.') { fill({iround(x), iround(y2 - t / 2), iround(t), iround(t)}, role); continue; }
        uint16_t m = k >= 'A' && k <= 'Z' ? letter[k - 'A'] : digit(k) ? number[k - '0'] : k == '-' ? 0x00C0 : k == '+' ? 0x12C0 : k == '/' ? 0x0C00 : 0;
        float a = x + t / 2, b = x + w - t / 2, c = (a + b) / 2, g = t * 0.2f, d = t * 0.75f;
        const Vec seg[14][2] = {{{a + g, y0}, {b - g, y0}}, {{b, y0 + g}, {b, y1 - g}}, {{b, y1 + g}, {b, y2 - g}}, {{a + g, y2}, {b - g, y2}}, {{a, y1 + g}, {a, y2 - g}},
                                {{a, y0 + g}, {a, y1 - g}}, {{a + g, y1}, {c - g * 0.4f, y1}}, {{c + g * 0.4f, y1}, {b - g, y1}}, {{a + d, y0 + d}, {c - d * 0.6f, y1 - d}}, {{c, y0 + g}, {c, y1 - g}},
                                {{b - d, y0 + d}, {c + d * 0.6f, y1 - d}}, {{c - d * 0.6f, y1 + d}, {a + d, y2 - d}}, {{c, y1 + g}, {c, y2 - g}}, {{c + d * 0.6f, y1 + d}, {b - d, y2 - d}}};
        for (int i = 0; i < 14; ++i) if (m >> i & 1) line(seg[i][0], seg[i][1], t, role);
    }
}

// ---- Output formats --------------------------------------------------------
// In place: the output is never longer than what has been read so far. RGB666 (3 bytes from 2) therefore gets its
// working pixels at the end of the buffer, see DisplayBase::render().
size_t Canvas::pack(uint8_t* out, bool page_layout) const {
    size_t n = size_t(w_) * size_t(rows_), o = 0;
    const uint16_t* c = static_cast<const uint16_t*>(buf_);
    const uint8_t* g = static_cast<const uint8_t*>(buf_);
    switch (format_) {
        case PixelFormat::RGB565:  // high byte first
            for (size_t i = 0; i < n; ++i) { uint16_t v = c[i]; out[o++] = uint8_t(v >> 8); out[o++] = uint8_t(v); }
            break;
        case PixelFormat::RGB666:
            for (size_t i = 0; i < n; ++i) {
                uint16_t v = c[i];
                out[o++] = uint8_t((v >> 8) & 0xF8); out[o++] = uint8_t((v >> 3) & 0xFC); out[o++] = uint8_t(v << 3);
            }
            break;
        case PixelFormat::RGB332:
            for (size_t i = 0; i < n; ++i) { uint16_t v = c[i]; out[o++] = uint8_t(((v >> 8) & 0xE0) | ((v >> 6) & 0x1C) | ((v >> 3) & 3)); }
            break;
        case PixelFormat::Gray4:
            for (int y = 0; y < rows_; ++y, g += w_)
                for (int x = 0; x < w_; x += 2) { uint8_t b = uint8_t((g[x] & 0xF0) | (x + 1 < w_ ? g[x + 1] >> 4 : 0)); out[o++] = b; }
            break;
        case PixelFormat::Gray2:
            for (int y = 0; y < rows_; ++y, g += w_)
                for (int x = 0; x < w_; x += 4) {
                    uint8_t b = 0;
                    for (int k = 0; k < 4; ++k) b = uint8_t(b << 2 | (x + k < w_ ? g[x + k] >> 6 : 0));
                    out[o++] = b;
                }
            break;
        case PixelFormat::Mono1:
            if (page_layout) {  // SSD1306 style: one byte = 8 rows, bit 0 on top
                for (int p = 0; p < rows_; p += 8)
                    for (int x = 0; x < w_; ++x) {
                        uint8_t b = 0;
                        for (int k = 0; k < 8 && p + k < rows_; ++k)
                            if (g[(p + k) * w_ + x] >= 128) b = uint8_t(b | (1 << k));
                        out[o++] = b;
                    }
            } else {
                for (int y = 0; y < rows_; ++y, g += w_)
                    for (int x = 0; x < w_; x += 8) {
                        uint8_t b = 0;
                        for (int k = 0; k < 8; ++k) b = uint8_t(b << 1 | (x + k < w_ && g[x + k] >= 128 ? 1 : 0));
                        out[o++] = b;
                    }
            }
            break;
    }
    return o;
}

}  // namespace rmui
