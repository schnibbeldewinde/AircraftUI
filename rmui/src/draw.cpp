// Own graphics: shapes and paths that may follow a signal.
#include "rmui/draw.hpp"

namespace rmui {

void DrawCore::layout(const Style&, Report& r) {
    in_.check(r);
    settle_zones(zone_, zones_, min(lo_, hi_), max(lo_, hi_));
}
void DrawCore::latch(uint32_t now, const Style&) {
    in_.latch(now);
    state_ = !on_ || *on_;
}
Vec DrawCore::spot(int x, int y, const Vec& move, float cs, float sn) const {
    float W = float(bounds.w), H = float(bounds.h), px = W * float(cx_) / 1000, py = H * float(cy_) / 1000;
    float dx = W * float(x) / 1000 - px, dy = H * float(y) / 1000 - py;
    return {float(bounds.x) + px + dx * cs - dy * sn + move.x, float(bounds.y) + py + dx * sn + dy * cs + move.y};
}
// All straight pieces of a path in turn; a smooth one is a Catmull-Rom curve in eight steps per piece.
template <class F> void DrawCore::segments(const Vec& move, float cs, float sn, F f) const {
    const int16_t* p = points();
    if (!p || n_ < 2) return;
    auto at = [&](int i) { i = closed_ ? (i + n_) % n_ : clamp(i, 0, n_ - 1); return spot(p[i * 2], p[i * 2 + 1], move, cs, sn); };
    for (int i = 0; i < (closed_ && n_ > 2 ? n_ : n_ - 1); ++i) {
        Vec b = at(i), c = at(i + 1);
        if (!smooth_ || n_ < 3) { f(b, c); continue; }
        Vec a = at(i - 1), d = at(i + 2), q = b;
        for (int k = 1; k <= 8; ++k) {
            float t = float(k) / 8, t2 = t * t, t3 = t2 * t;
            auto mix = [&](float u, float v, float w, float x) { return 0.5f * (2 * v + (w - u) * t + (2 * u - 5 * v + 4 * w - x) * t2 + (3 * v - u - 3 * w + x) * t3); };
            Vec e = k == 8 ? c : Vec{mix(a.x, b.x, c.x, d.x), mix(a.y, b.y, c.y, d.y)};
            f(q, e);
            q = e;
        }
    }
}
void DrawCore::draw(Canvas& c, const Style& s) const {
    if (!state_ || !c.visible(float(bounds.y), float(bounds.bottom()))) return;
    bool live = bool(in_);
    if (live && !in_.ok()) {   // never a position or a level that nobody measured
        if (motion_ != Motion::None) { c.clip(bounds); draw_failure(c, s, bounds, in_.v.state, text_px(s)); c.no_clip(); return; }
        live = false;
    }
    float f = live && hi_ != lo_ ? clamp((in_.value() - lo_) / (hi_ - lo_), 0.0f, 1.0f) : 1, lw = max(1.0f, s.arc(2)) * max(0.1f, weight_), angle = turn_;
    Role fill = fill_, line = line_;
    if (live) for (int i = 0; i < zones_; ++i)
        if (zone_[i].role != Role::Background && in_.value() >= zone_[i].from && in_.value() <= zone_[i].to) fill = line = zone_[i].role;
    Motion m = live ? motion_ : Motion::None;
    if (m == Motion::Turn) angle += a0_ + f * (a1_ - a0_);
    Vec move{0, 0};
    float W = float(bounds.w), H = float(bounds.h), w = W * float(w_) / 1000, h = H * float(h_) / 1000;
    if (m == Motion::MoveX) move.x = (W - w) * f;
    if (m == Motion::MoveY) move.y = (H - h) * (1 - f);
    bool moves = m == Motion::MoveX || m == Motion::MoveY, turned = absf(wrap180(angle)) > 0.01f;
    if (!moves) { w = W; h = H; }
    float cs = turned ? cos_deg(angle) : 1, sn = turned ? sin_deg(angle) : 0;
    Rect b{iround(float(bounds.x) + move.x), iround(float(bounds.y) + move.y), iround(w), iround(h)};
    if (c.clear_black()) {   // a black shape is transparent as well
        if (fill == Role::OnAlert) fill = Role::Background;
        if (line == Role::OnAlert) line = Role::Background;
    }
    c.clip(bounds);
    Canvas::Clip all = c.clip_state();
    auto level = [&] {   // only the part below the value is filled
        if (m == Motion::Up) c.clip_more({bounds.x, bounds.bottom() - iround(H * f), bounds.w, iround(H * f)});
        if (m == Motion::Right) c.clip_more({bounds.x, bounds.y, iround(W * f), bounds.h});
    };
    Vec o = spot(500, 500, {move.x - (W - w) / 2, move.y - (H - h) / 2}, cs, sn);
    switch (form_) {
        case Form::Rect: {
            float r = min(w, h) / 2 * clamp(float(corner_) / 1000, 0.0f, 1.0f);
            if (!turned) {
                if (filled_) { level(); c.surface(b, r, finish_, fill); c.clip_state(all); }
                if (lined_ && dashed_) {
                    float x0 = float(b.x) + lw / 2, y0 = float(b.y) + lw / 2, x1 = float(b.right()) - lw / 2, y1 = float(b.bottom()) - lw / 2;
                    Vec q[4] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
                    for (int i = 0; i < 4; ++i) c.dashed(q[i], q[(i + 1) % 4], lw, lw * 4, lw * 3, line);
                } else if (lined_) c.round_rect(b, r, lw, line);
                break;
            }
            // Turned: the outline as a polygon, four pieces per corner. The second ring of points is the inner edge.
            Vec p[40];
            int k = r > 0.5f ? 4 : 0, n = 0;
            for (int in = 0; in < 2; ++in) {
                float g = in ? lw : 0, q = max(0.0f, r - g), hw = max(0.0f, w / 2 - g), hh = max(0.0f, h / 2 - g);
                for (int e = 0; e < 4; ++e) for (int i = 0; i <= k; ++i) {
                    float a = float(e) * 90 + (k ? 90.0f * float(i) / float(k) : 45.0f), x = (e == 0 || e == 1 ? hw - q : q - hw) + q * (k ? sin_deg(a) : 0), y = (e == 1 || e == 2 ? hh - q : q - hh) - q * (k ? cos_deg(a) : 0);
                    p[n++] = {o.x + x * cs - y * sn, o.y + x * sn + y * cs};
                }
            }
            n /= 2;
            auto cut = [&](float y, float* x, int from, int count, int used) {
                for (int i = 0; i < count; ++i) {
                    const Vec &u = p[from + i], &v = p[from + (i + 1) % count];
                    if ((u.y <= y) == (v.y <= y) || used >= Canvas::kCross) continue;
                    float at = u.x + (y - u.y) * (v.x - u.x) / (v.y - u.y);
                    int j = used++;
                    for (; j > 0 && x[j - 1] > at; --j) x[j] = x[j - 1];
                    x[j] = at;
                }
                return used;
            };
            float rr = root(w * w + h * h) / 2;
            if (filled_) { level(); c.area(o.y - rr, o.y + rr, fill, [&](float y, float* x) { return cut(y, x, 0, n, 0); }); c.clip_state(all); }
            if (lined_) c.area(o.y - rr, o.y + rr, line, [&](float y, float* x) { return cut(y, x, n, n, cut(y, x, 0, n, 0)); });
            break;
        }
        case Form::Oval:
            if (filled_) { level(); c.oval(o, w / 2, h / 2, angle, 0, fill); c.clip_state(all); }
            if (lined_) c.oval(o, w / 2, h / 2, angle, lw, line);
            break;
        case Form::Arc: {
            float R = min(w, h) / 2, a = angle, e = a1_;
            if (m == Motion::Turn) { a = turn_; e = a0_ + f * (a1_ - a0_); }
            if (m == Motion::Sweep) e = a0_ + f * (a1_ - a0_);
            float from = min(a0_, e) + a, to = max(a0_, e) + a;
            if (filled_) { level(); c.ring(o, -1, R, from, to, fill); c.clip_state(all); }
            if (lined_) c.ring(o, max(0.0f, R - lw), R, from, to, line);
            break;
        }
        case Form::Path: {
            if (filled_ && n_ > 2) {
                float top = 1e6f, bottom = -1e6f;
                segments(move, cs, sn, [&](Vec u, Vec v) { top = min(top, min(u.y, v.y)); bottom = max(bottom, max(u.y, v.y)); });
                level();
                c.area(top, bottom, fill, [&](float y, float* x) {
                    int used = 0;
                    Vec first{0, 0}, last{0, 0};
                    bool any = false;
                    auto cross = [&](Vec u, Vec v) {
                        if (!any) { first = u; any = true; }
                        last = v;
                        if ((u.y <= y) == (v.y <= y) || used >= Canvas::kCross) return;
                        float at = u.x + (y - u.y) * (v.x - u.x) / (v.y - u.y);
                        int j = used++;
                        for (; j > 0 && x[j - 1] > at; --j) x[j] = x[j - 1];
                        x[j] = at;
                    };
                    segments(move, cs, sn, cross);
                    if (!closed_) cross(last, first);       // an open path is filled as if it were closed
                    return used;
                });
                c.clip_state(all);
            }
            if (!lined_) break;
            Vec from{0, 0}, tip{0, 0};
            bool first = true;
            segments(move, cs, sn, [&](Vec u, Vec v) {
                float wd = c.mono() ? max(1.2f, lw) : lw;
                if (dashed_ && !smooth_) c.dashed(u, v, lw, lw * 4, lw * 3, line); else c.line(u, v, lw, line);
                if (lw > 1.8f && !dashed_ && (!first || closed_)) {   // joints; between axis-parallel lines a corner on the same pixels
                    bool crisp = (absf(u.x - v.x) < 0.01f || absf(u.y - v.y) < 0.01f) && (first || absf(u.x - from.x) < 0.01f || absf(u.y - from.y) < 0.01f);
                    if (crisp) { int q = iround(lw); c.fill({iround(u.x - float(q) * 0.5f), iround(u.y - float(q) * 0.5f), q, q}, line); }
                    else c.disc(u, wd / 2, line);
                }
                first = false; from = u; tip = v;
            });
            if (arrow_ && !first) {
                Vec d{tip.x - from.x, tip.y - from.y};
                float l = root(d.x * d.x + d.y * d.y), q = max(4.0f, s.arc(10)) + lw;
                if (l > 0.01f) {
                    d = {d.x / l, d.y / l};
                    Vec t[3] = {{tip.x + d.x * lw, tip.y + d.y * lw}, {tip.x - d.x * q - d.y * q * 0.5f, tip.y - d.y * q + d.x * q * 0.5f}, {tip.x - d.x * q + d.y * q * 0.5f, tip.y - d.y * q - d.x * q * 0.5f}};
                    c.polygon(t, 3, line);
                }
            }
            break;
        }
    }
    c.no_clip();
}

}  // namespace rmui
