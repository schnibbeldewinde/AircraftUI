// Attitude, HUD ladder, HSI, hover symbology, slip.
#include "rmui/instruments.hpp"

namespace rmui {

// Earth-fixed frame on the screen: `u` right along the horizon, `v` up.
struct Tilt {
    Vec o;
    float cs, sn;
    Tilt(Vec origin, float roll) : o(origin), cs(cos_deg(roll)), sn(sin_deg(roll)) {}
    Vec operator()(float u, float v) const { return {o.x + u * cs - v * sn, o.y - u * sn - v * cs}; }
};

void Attitude::layout(const Style& s, Report& r) {
    common_checks(s, r);
    p_.check(r); r_.check(r);
    float d = float(round_ ? min(bounds.w, bounds.h) : bounds.h);
    float fov = fov_ > 0 ? fov_ : ladder_ ? 20.0f : 50.0f;
    ppd_ = d / fov;
    rad_ = float(min(bounds.w, bounds.h)) / 2 - 1;
    rb_ = rad_ - s.gap;
    step_ = ladder_ ? 5 : 10;
    if (ladder_ && fov / 5 > 4.01f) r.add(Rule::LadderLines, fov / 5, 4);
    float line = Canvas::text_width("-90", text_px(s)) * 2 + s.arc(60);
    if (line > float(bounds.w)) r.add(Rule::DoesNotFit, line / s.ppa, float(bounds.w) / s.ppa);
}
void Attitude::latch(uint32_t now, const Style&) {
    p_.latch(now); r_.latch(now); fpa_.latch(now); slip_.latch(now); fp_.latch(now); fr_.latch(now);
}

void Attitude::draw_bank(Canvas& c, const Style& s, Vec o) const {
    float roll = wrap180(r_.value());
    static const int mark[] = {0, 10, 20, 30, 45, 60};
    // HUD: at the lower edge, dial: on top. Marks beyond 30 degrees only when needed (USAF 3.0).
    float base = ladder_ ? 180.0f : 0.0f, r1 = ladder_ ? rad_ : rb_;
    for (int m : mark) {
        if (ladder_ && m > 30 && absf(roll) < 25) continue;
        float len = m % 30 == 0 ? s.major_len : s.minor_len, w = m % 30 == 0 ? s.major_w : s.minor_w;
        for (int sg = -1; sg <= 1; sg += 2) {
            float a = base + float(m * sg);
            c.line(polar(o, r1 - len, a), polar(o, r1, a), w, Role::Primary);
            if (!m) break;
        }
    }
    // Moving pointer, always towards true vertical.
    float a = base - roll, q = max(4.0f, s.arc(absf(roll) > 60 ? 26 : 15)), rt = r1 - s.major_len - 1;
    Vec p[3] = {polar(o, rt, a), polar(o, rt - q, a - q * 0.55f / rt * 57.3f), polar(o, rt - q, a + q * 0.55f / rt * 57.3f)};
    Role ro = Role::Primary;
    if (ladder_) for (int i = 0; i < 3; ++i) c.line(p[i], p[(i + 1) % 3], s.minor_w, ro);
    else c.polygon(p, 3, ro);
    if (slip_.ok()) {
        Vec t = polar({0, 0}, 1, a + 90);
        float off = clamp(slip_.value(), -1.0f, 1.0f) * q * 1.5f;
        Vec m0 = polar(o, rt - q - s.gap, a);
        float hw = q * 0.55f, k = off * (ladder_ ? -1.0f : 1.0f);
        c.line({m0.x + t.x * (k - hw), m0.y + t.y * (k - hw)}, {m0.x + t.x * (k + hw), m0.y + t.y * (k + hw)}, max(2.0f, s.major_w * 1.4f), ro);
    }
}

void Attitude::draw_filled(Canvas& c, const Style& s, Vec o) const {
    float pitch = clamp(p_.value(), -90.0f, 90.0f), roll = r_.value(), th = text_px(s);
    float D = float(bounds.w + bounds.h), hz = clamp(-pitch * ppd_, -D, D);
    Tilt T(o, roll);
    c.fill(bounds, Role::Sky);
    Vec g[4] = {T(-D, hz), T(D, hz), T(D, hz - 2 * D), T(-D, hz - 2 * D)};
    c.polygon(g, 4, Role::Ground);
    c.line(T(-D, hz), T(D, hz), max(1.0f, s.major_w), Role::Primary);
    float keep = rb_ - s.major_len - s.arc(20) - th * 0.6f;   // stay clear of the bank scale
    float far = rad_ - th * 0.7f;
    int n0 = ifloor((pitch - far / ppd_) / 5), n1 = iceil((pitch + far / ppd_) / 5);
    bool fives = ppd_ * 5 >= max(s.arc(9), 5.0f);
    for (int i = n0; i <= n1; ++i) {
        int p = i * 5;
        if (p == 0 || p > 90 || p < -90 || (p % 10 && !fives)) continue;
        float v = float(p) * ppd_ + (-pitch * ppd_);
        if (absf(v) > (bank_ && v * T.cs > 0.4f * absf(v) ? keep : far)) continue;
        bool ten = p % 10 == 0;
        float h = ten ? s.arc(30) : s.arc(14);
        c.line(T(-h, v), T(h, v), ten ? s.major_w : s.minor_w, Role::Primary);
        if (ten && (ppd_ * 10 >= th * 1.2f || p % 20 == 0)) {
            char t[8];
            format(t, float(p < 0 ? -p : p));
            float off = h + s.gap + Canvas::text_width(t, th) / 2;
            if (off + th < rad_) { c.text(T(-off, v), t, th, Role::Primary, HAlign::Center, -roll); c.text(T(off, v), t, th, Role::Primary, HAlign::Center, -roll); }
        }
    }
    if (fp_.ok() && fr_.ok()) {   // steer the aircraft symbol into the crossing of the bars
        float lim = rad_ * 0.55f, len = rad_ * 0.6f, wb = max(2.0f, s.arc(5));
        float dy = clamp((p_.value() - fp_.value()) * ppd_, -lim, lim), dx = clamp(wrap180(fr_.value() - roll) * rad_ / 40, -lim, lim);
        c.line({o.x - len, o.y + dy}, {o.x + len, o.y + dy}, wb, Role::Command);
        c.line({o.x + dx, o.y - len}, {o.x + dx, o.y + len}, wb, Role::Command);
    }
    // Fixed aircraft symbol with a dark edge for contrast.
    float a = s.arc(20), b = max(s.arc(52), rad_ * 0.45f), w = max(2.0f, s.arc(6)), e = max(1.0f, s.hair);
    for (int pass = 0; pass < 2; ++pass) {
        float ww = pass ? w : w + 2 * e;
        Role ro = pass ? Role::Primary : Role::Background;
        float x = pass ? 0 : e;
        c.line({o.x - b - x, o.y}, {o.x - a + x, o.y}, ww, ro);
        c.line({o.x + a - x, o.y}, {o.x + b + x, o.y}, ww, ro);
        c.line({o.x - a, o.y - ww / 2}, {o.x - a, o.y + w * 1.8f + x}, ww, ro);
        c.line({o.x + a, o.y - ww / 2}, {o.x + a, o.y + w * 1.8f + x}, ww, ro);
        c.disc(o, ww * 0.75f, ro);
    }
}

void Attitude::draw_ladder(Canvas& c, const Style& s, Vec o, float) const {
    float pitch = clamp(p_.value(), -90.0f, 90.0f), roll = r_.value(), th = text_px(s);
    Tilt T(o, roll);
    float lw = max(1.0f, s.minor_w), half = float(bounds.h) / 2, gap = s.arc(24);
    float full = min(float(bounds.w) * 0.36f, s.arc(150));
    int n0 = ifloor((pitch - half / ppd_) / 5) - 1, n1 = iceil((pitch + half / ppd_) / 5) + 1;
    for (int i = n0; i <= n1; ++i) {
        int p = i * 5, ap = p < 0 ? -p : p;
        if (ap > 85 || (ap > 30 && ap % 10)) continue;
        float v = (float(p) - pitch) * ppd_;
        if (bank_ && p && -v * T.cs > rad_ - s.major_len - s.arc(30)) continue;   // stay clear of the bank scale
        if (p == 0) {
            float h = float(bounds.w) * 0.48f;
            c.line(T(-h, v), T(-gap, v), lw, Role::Primary);
            c.line(T(gap, v), T(h, v), lw, Role::Primary);
            continue;
        }
        float len = full * (1 - 0.75f * float(ap - 5) / 80) - gap;      // taper 4:1 towards 85 degrees
        if (len < 4) len = 4;
        float tab = s.arc(10);
        char t[8];
        format(t, float(p));
        for (int sg = -1; sg <= 1; sg += 2) {
            float f = float(sg);
            if (p > 0) {          // climb: solid, parallel to the horizon, tab at the outer end
                c.line(T(f * gap, v), T(f * (gap + len), v), lw, Role::Primary);
                c.line(T(f * (gap + len), v + lw / 2), T(f * (gap + len), v - tab), lw, Role::Primary);
            } else {              // dive: dashed, slanted by half the angle, tab at the inner end
                float drop = len * sin_deg(float(ap) / 2) / cos_deg(float(ap) / 2);
                c.dashed(T(f * gap, v), T(f * (gap + len), v - drop), lw, len * 0.24f, len * 0.14f, Role::Primary);
                c.line(T(f * gap, v - lw / 2), T(f * gap, v + tab), lw, Role::Primary);
            }
        }
        // Numerals at the outer left end: below climb lines, above dive lines.
        float tw = Canvas::text_width(t, th);
        float drop = p < 0 ? len * sin_deg(float(ap) / 2) / cos_deg(float(ap) / 2) : 0;
        float tx = p > 0 ? -(gap + len) + tw / 2 + lw * 2 + s.gap : -(gap + len) - tw / 2 - s.gap;
        float ty = p > 0 ? v - th / 2 - s.gap : v - drop;
        c.text(T(tx, ty), t, th, Role::Primary, HAlign::Center, -roll);
    }
    // Climb/dive marker; without it the fuselage reference.
    float rr = s.arc(8);
    if (fpa_.ok()) {
        float y = clamp(o.y - (fpa_.value() - pitch) * ppd_, float(bounds.y) + rr * 3, float(bounds.bottom()) - rr * 3);
        bool limited = absf((fpa_.value() - pitch) * ppd_) > half - rr * 3;
        c.circle({o.x, y}, rr, s.major_w, Role::Primary);
        c.line({o.x - rr * 2.6f, y}, {o.x - rr, y}, s.major_w, Role::Primary);
        c.line({o.x + rr, y}, {o.x + rr * 2.6f, y}, s.major_w, Role::Primary);
        if (!limited) c.line({o.x, y - rr * 2.1f}, {o.x, y - rr}, s.major_w, Role::Primary);
    } else {
        Vec p[7] = {{-3, 0}, {-1.6f, 0}, {-0.8f, 1.3f}, {0, 0}, {0.8f, 1.3f}, {1.6f, 0}, {3, 0}};
        for (int i = 0; i < 6; ++i) c.line({o.x + p[i].x * rr, o.y + p[i].y * rr}, {o.x + p[i + 1].x * rr, o.y + p[i + 1].y * rr}, s.major_w, Role::Primary);
    }
}

void Attitude::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    Vec o{bounds.cx(), bounds.cy()};
    if (!p_.ok() || !r_.ok()) {
        if (round_) c.circle(o, rad_, s.hair, Role::Secondary); else if (!ladder_) c.frame(bounds, 1, Role::Secondary);
        draw_failure(c, s, bounds, p_.ok() ? r_.v.state : p_.v.state, text_px(s));
        return;
    }
    if (round_) c.clip_circle(o, rad_); else c.clip(bounds);
    if (ladder_) draw_ladder(c, s, o, 0); else draw_filled(c, s, o);
    if (bank_) draw_bank(c, s, o);
    c.no_clip();
}

// ---- HSI -------------------------------------------------------------------------

void Hsi::layout(const Style& s, Report& r) {
    common_checks(s, r);
    h_.check(r);
    float th = text_px(s), head = th * 1.7f;
    R_ = min(float(bounds.w) / 2, (float(bounds.h) - head) / 2) - s.arc(12);
    rm_ = R_ - s.major_len;
    float tw = Canvas::text_width("330", th);
    rn_ = rm_ - s.gap - tw * 0.4f - th * 0.2f;
    numeral_ = rn_ * 0.5236f >= tw * 0.85f + s.gap ? 30 : 90;
    if (numeral_ > 30) r.add(Rule::HeadingNumerals, 90, 30);
    if (s.opt->mark_scale < 0.99f) r.add(Rule::MarkSize, 27 * s.opt->mark_scale, 27);
    shift_.check(s, r, th);
    if (rn_ < th * 1.5f) r.add(Rule::DoesNotFit, rn_ / s.ppa, th * 1.5f / s.ppa);
}
void Hsi::latch(uint32_t now, const Style& s) {
    h_.latch(now); crs_.latch(now); dev_.latch(now); brg_.latch(now); bug_.latch(now);
    digits_.update(h_.v, now, s.hz(true));
}
void Hsi::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s);
    Vec o{bounds.cx(), float(bounds.bottom()) - R_ - s.arc(12)};
    if (!h_.ok()) { c.circle(o, R_, s.hair, Role::Secondary); draw_failure(c, s, bounds, h_.v.state, th); return; }
    float h = h_.value();
    int st = R_ * 0.0873f >= max(s.arc(9), s.minor_w + 2) ? 5 : 10;
    for (int d = 0; d < 360; d += st) {
        bool big = d % 30 == 0;
        float a = float(d) - h, len = big ? s.major_len : d % 10 == 0 ? s.mid_len : s.minor_len;
        c.line(polar(o, R_ - len, a), polar(o, R_, a), big ? s.major_w : s.minor_w, Role::Primary);
        if (d % numeral_ == 0) {
            char t[8];
            if (d % 90 == 0) { t[0] = "NESW"[d / 90]; t[1] = 0; } else format(t, float(d));
            c.text(polar(o, rn_, a), t, th, Role::Primary);   // software cards keep numerals upright (5.2.4.7.2)
        }
    }
    float in = rn_ - th * 0.9f, q = max(4.0f, s.arc(12));
    if (brg_.ok()) {
        float a = brg_.value() - h;
        Vec p[3] = {polar(o, in, a), polar(o, in - q * 1.6f, a - q / in * 45), polar(o, in - q * 1.6f, a + q / in * 45)};
        c.polygon(p, 3, Role::Advisory);
        c.dashed(polar(o, in - q * 1.6f, a), polar(o, in * 0.35f, a), s.minor_w, s.arc(9), s.arc(6), Role::Advisory);
    }
    if (crs_.ok()) {
        float a = crs_.value() - h, w = max(2.0f, s.arc(5)), mid = in * 0.42f, side = in * 0.62f;
        Vec d = polar({0, 0}, 1, a), n = polar({0, 0}, 1, a + 90);
        auto P = [&](float along, float across) { return Vec{o.x + d.x * along + n.x * across, o.y + d.y * along + n.y * across}; };
        c.line(P(mid + s.gap, 0), P(in - q, 0), w, Role::Command);
        c.line(P(-in, 0), P(-mid - s.gap, 0), w, Role::Command);
        Vec p[3] = {P(in, 0), P(in - q * 1.6f, -q * 0.8f), P(in - q * 1.6f, q * 0.8f)};
        c.polygon(p, 3, Role::Command);
        for (int i = -2; i <= 2; ++i) if (i) c.circle(P(0, float(i) * side / 2), max(2.0f, s.arc(3.5f)), s.hair, Role::Primary);
        if (dev_.ok()) { float x = clamp(dev_.value(), -2.2f, 2.2f) * side / 2; c.line(P(-mid, x), P(mid, x), w, Role::Command); }
        else c.text({o.x, o.y + in * 0.55f}, "FAIL", th, Role::Warning);
    }
    if (bug_.ok()) {
        float a = bug_.value() - h;
        Vec p[4] = {polar(o, R_ + 1, a - q / R_ * 50), polar(o, R_ + q * 0.8f, a - q / R_ * 50), polar(o, R_ + q * 0.8f, a + q / R_ * 50), polar(o, R_ + 1, a + q / R_ * 50)};
        c.polygon(p, 4, Role::Command);
    }
    // Aircraft symbol and lubber line.
    float k = s.arc(12);
    c.line({o.x, o.y - k}, {o.x, o.y + k}, s.major_w, Role::Primary);
    c.line({o.x - k, o.y - k * 0.1f}, {o.x + k, o.y - k * 0.1f}, s.major_w, Role::Primary);
    c.line({o.x - k * 0.4f, o.y + k * 0.8f}, {o.x + k * 0.4f, o.y + k * 0.8f}, s.major_w, Role::Primary);
    c.line({o.x, o.y - R_ - s.arc(8)}, {o.x, o.y - R_ + s.major_len}, s.major_w * 1.5f, Role::Command);
    if (shift_.hidden()) return;
    float bw = Canvas::text_width("360", th) + th * 0.8f, by = o.y - R_ - s.arc(10) - th * 0.75f;
    Rect b{iround(o.x - bw / 2), iround(by - th * 0.7f), iround(bw), iround(th * 1.4f)};
    if (shift_.any()) {
        float k;
        b = shift_.apply({b.cx(), b.cy()}, float(b.w), float(b.h), 0, bounds, k);
        th *= k;
    }
    if (solid_digits(s)) c.fill(b, Role::Background);
    if (framed_) c.frame(b, iround(max(1.0f, s.hair)), Role::Primary);
    Number f;
    f.wrap = true; f.room = 0.7f - (max(1.0f, s.hair) + 2) / th;
    Canvas::Clip old = c.clip_state();
    c.clip_more(b.inset(iround(max(1.0f, s.hair))));
    draw_number(c, s, {shift_.any() ? b.cx() : o.x, float(b.cy())}, digits_, th, Role::Primary, HAlign::Center, f);
    c.clip_state(old);
}

// ---- Hover ---------------------------------------------------------------------------

void HoverDisplay::layout(const Style& s, Report& r) {
    common_checks(s, r);
    vx_.check(r); vy_.check(r);
    if (float(min(bounds.w, bounds.h)) < s.arc(120)) r.add(Rule::DoesNotFit, float(min(bounds.w, bounds.h)) / s.ppa, 120);
}
void HoverDisplay::latch(uint32_t now, const Style&) {
    vx_.latch(now); vy_.latch(now); ax_.latch(now); ay_.latch(now); px_.latch(now); py_.latch(now);
}
void HoverDisplay::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    Vec o{bounds.cx(), bounds.cy()};
    float R = float(min(bounds.w, bounds.h)) / 2 - s.arc(8), g = s.arc(5), a = s.arc(14);
    // Helicopter reference: open cross at the centre of the display (1295A 4.1.3).
    c.line({o.x - a, o.y}, {o.x - g, o.y}, s.major_w, Role::Primary); c.line({o.x + g, o.y}, {o.x + a, o.y}, s.major_w, Role::Primary);
    c.line({o.x, o.y - a}, {o.x, o.y - g}, s.major_w, Role::Primary); c.line({o.x, o.y + g}, {o.x, o.y + a}, s.major_w, Role::Primary);
    if (!vx_.ok() || !vy_.ok()) { draw_failure(c, s, {bounds.x, iround(o.y + a), bounds.w, iround(float(bounds.bottom()) - o.y - a)}, vx_.ok() ? vy_.v.state : vx_.v.state, text_px(s)); return; }
    c.clip(bounds);
    auto lim = [&](Vec v) { float l = root(v.x * v.x + v.y * v.y); return l > R ? Vec{v.x * R / l, v.y * R / l} : v; };
    Vec v = lim({vy_.value() / kt_ * R, -vx_.value() / kt_ * R});
    Vec tip{o.x + v.x, o.y + v.y};
    c.line(o, tip, s.major_w, Role::Primary);
    if (ax_.ok() && ay_.ok()) {   // cue starts at the tip of the velocity vector (4.1.7)
        Vec q = lim({v.x + ay_.value() * R * 0.4f, v.y - ax_.value() * R * 0.4f});
        c.circle({o.x + q.x, o.y + q.y}, s.arc(7), s.minor_w, Role::Primary);
    }
    if (px_.ok() && py_.ok()) {   // ground reference moves against the drift (4.1.8)
        Vec q = lim({py_.value() / m_ * R, -px_.value() / m_ * R});
        int k = iround(s.arc(16));
        c.frame({iround(o.x + q.x) - k / 2, iround(o.y + q.y) - k / 2, k, k}, iround(s.minor_w), Role::Command);
    }
    c.no_clip();
}

void SlipIndicator::layout(const Style& s, Report& r) { common_checks(s, r); in_.check(r); }
void SlipIndicator::latch(uint32_t now, const Style&) { in_.latch(now); }
void SlipIndicator::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float r = min(float(bounds.h) * 0.42f, s.arc(12)), y = bounds.cy(), L = min(float(bounds.w) / 2 - r, r * 6);
    c.line({bounds.cx() - L - r, y + r + 1}, {bounds.cx() + L + r, y + r + 1}, s.hair, Role::Primary);
    for (int sg = -1; sg <= 1; sg += 2) c.line({bounds.cx() + float(sg) * (r + 2), y - r}, {bounds.cx() + float(sg) * (r + 2), y + r}, s.major_w, Role::Primary);
    if (in_.ok()) c.disc({bounds.cx() + clamp(in_.value(), -1.0f, 1.0f) * L, y}, r, Role::Primary);
    else draw_failure(c, s, bounds, in_.v.state, text_px(s));
}

}  // namespace rmui
