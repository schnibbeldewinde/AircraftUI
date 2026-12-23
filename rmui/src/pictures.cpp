// Schematics, tactical map, sensor scopes.
#include "rmui/instruments.hpp"

namespace rmui {

// ---- Mimic -----------------------------------------------------------------------

Mimic::Part* Mimic::add(Kind k, const char* name, int x, int y, int w, int h) {
    if (n_ >= kParts) return nullptr;
    Part& p = p_[n_++];
    p.k = k; p.name = name;
    p.x = int16_t(x); p.y = int16_t(y); p.w = int16_t(w); p.h = int16_t(h);
    p.in = Input{}; p.full = 1; p.on = nullptr; p.state = false;
    return &p;
}
void Mimic::layout(const Style& s, Report& r) {
    common_checks(s, r);
    for (int i = 0; i < n_; ++i) {
        p_[i].in.check(r);
        if (p_[i].k == Kind::Tank && float(p_[i].w) * float(bounds.w) / 1000 < Canvas::text_width("8888", text_px(s)))
            r.add(Rule::DoesNotFit, float(p_[i].w) * float(bounds.w) / 1000 / s.ppa, Canvas::text_width("8888", text_px(s)) / s.ppa);
    }
}
void Mimic::latch(uint32_t now, const Style&) {
    for (int i = 0; i < n_; ++i) { p_[i].in.latch(now); if (p_[i].on) p_[i].state = *p_[i].on; }
}
void Mimic::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), w = max(1.0f, s.major_w), q = s.arc(13);
    for (int i = 0; i < n_; ++i) {   // pipes first, components on top
        const Part& p = p_[i];
        if (p.k != Kind::Pipe) continue;
        // Open/flowing solid, otherwise a thin dashed line: readable without colour.
        if (p.state) c.line(pt(p.x, p.y), pt(p.w, p.h), w * 1.6f, Role::Normal);
        else c.dashed(pt(p.x, p.y), pt(p.w, p.h), w * 0.7f, s.arc(8), s.arc(6), Role::Secondary);
    }
    for (int i = 0; i < n_; ++i) {
        const Part& p = p_[i];
        Vec o = pt(p.x, p.y);
        if (p.k == Kind::Tank) {
            Vec e = pt(p.x + p.w, p.y + p.h);
            Rect b{iround(o.x), iround(o.y), iround(e.x - o.x), iround(e.y - o.y)};
            c.fill(b, Role::Background);
            if (p.in.ok()) {
                int h = iround(float(b.h - 4) * clamp(p.in.value() / p.full, 0.0f, 1.0f));
                if (s.mono) c.fill({b.x + 2, b.bottom() - 2 - h, max(2, b.w / 6), h}, Role::Primary);
                else c.fill({b.x + 2, b.bottom() - 2 - h, b.w - 4, h}, Role::Secondary);
                char t[20];
                format(t, p.in.value());
                float bw = max(Canvas::text_width(t, th), p.name ? Canvas::text_width(p.name, th) : 0) + th * 0.6f;
                c.fill({iround(b.cx() - bw / 2), iround(b.cy() - th * 1.4f), iround(bw), iround(th * 2.8f)}, Role::Background);
                Number roll;
                roll.room = 0.75f;
                Digits d;
                d.shown = d.live = p.in.value();
                draw_number(c, s, {b.cx(), b.cy() + th * 0.7f}, d, th, Role::Primary, HAlign::Center, roll);
            } else {
                draw_failure(c, s, {b.x, b.y + b.h / 2, b.w, b.h / 2}, p.in.v.state, th);
            }
            c.frame(b, iround(max(1.0f, w)), Role::Primary);
            if (p.name) c.text({b.cx(), b.cy() - th * 0.7f}, p.name, th, Role::Primary);
        } else if (p.k == Kind::Valve) {   // bow tie; filled = open, outline = closed
            bool v = p.w != 0;
            c.fill({iround(o.x - q), iround(o.y - q), iround(2 * q), iround(2 * q)}, Role::Background);
            for (int sg = -1; sg <= 1; sg += 2) {
                float f = float(sg);
                Vec t[3] = {o, v ? Vec{o.x - q * 0.7f, o.y + f * q} : Vec{o.x + f * q, o.y - q * 0.7f}, v ? Vec{o.x + q * 0.7f, o.y + f * q} : Vec{o.x + f * q, o.y + q * 0.7f}};
                if (p.state) c.polygon(t, 3, Role::Normal);
                else for (int k = 0; k < 3; ++k) c.line(t[k], t[(k + 1) % 3], w * 0.8f, Role::Primary);
            }
            if (p.name) c.text(v ? Vec{o.x + q * 1.4f, o.y} : Vec{o.x, o.y - q - th * 0.6f}, p.name, th, Role::Primary, v ? HAlign::Left : HAlign::Center);
        } else if (p.k == Kind::Pump) {
            c.disc(o, q, Role::Background);
            c.circle(o, q, w, Role::Primary);
            Vec t[3] = {{o.x, o.y - q * 0.7f}, {o.x - q * 0.6f, o.y + q * 0.4f}, {o.x + q * 0.6f, o.y + q * 0.4f}};
            if (p.state) c.polygon(t, 3, Role::Normal);
            else for (int k = 0; k < 3; ++k) c.line(t[k], t[(k + 1) % 3], w * 0.8f, Role::Primary);
            if (p.name) c.text({o.x + q * 1.4f, o.y}, p.name, th, Role::Primary, HAlign::Left);
        }
    }
}

// ---- Tactical map ------------------------------------------------------------------

// Frames after MIL-STD-2525 / APP-6: shape carries the affiliation, colour only repeats it.
void draw_track_symbol(Canvas& c, Vec o, float q, float w, Affiliation a, Domain d) {
    Role ro = a == Affiliation::Hostile ? Role::Warning : a == Affiliation::Friend ? Role::Advisory : a == Affiliation::Neutral ? Role::Normal : Role::Caution;
    auto poly = [&](const Vec* p, int n, bool closed) {
        for (int i = 0; i + (closed ? 0 : 1) < n; ++i) c.line({o.x + p[i].x * q, o.y + p[i].y * q}, {o.x + p[(i + 1) % n].x * q, o.y + p[(i + 1) % n].y * q}, w, ro);
    };
    bool air = d == Domain::Air;   // air frames are open at the bottom
    switch (a) {
        case Affiliation::Friend:
            if (d == Domain::Land) { static const Vec p[] = {{-1.2f, -0.8f}, {1.2f, -0.8f}, {1.2f, 0.8f}, {-1.2f, 0.8f}}; poly(p, 4, true); }
            else if (air) { c.ring(o, q - w / 2, q + w / 2, -90, 90, ro); c.line({o.x - q, o.y}, {o.x - q, o.y + q * 0.7f}, w, ro); c.line({o.x + q, o.y}, {o.x + q, o.y + q * 0.7f}, w, ro); }
            else c.circle(o, q, w, ro);
            break;
        case Affiliation::Hostile:
            if (air) { static const Vec p[] = {{-1, 0.7f}, {-1, -0.2f}, {0, -1.2f}, {1, -0.2f}, {1, 0.7f}}; poly(p, 5, false); }
            else { static const Vec p[] = {{0, -1.3f}, {1.3f, 0}, {0, 1.3f}, {-1.3f, 0}}; poly(p, 4, true); }
            break;
        case Affiliation::Neutral: {
            static const Vec p[] = {{-1, 0.9f}, {-1, -0.9f}, {1, -0.9f}, {1, 0.9f}};
            poly(p, 4, !air);
            break;
        }
        case Affiliation::Unknown:   // clover leaf
            for (int k = air ? -1 : 0; k < (air ? 2 : 4); ++k) {
                float m = float(k) * 90;
                c.ring(polar(o, q * 0.62f, m), q * 0.62f - w / 2, q * 0.62f + w / 2, m - 100, m + 100, ro);
            }
            break;
    }
}

void TacticalMap::layout(const Style& s, Report& r) {
    common_checks(s, r);
    if (n_ > kMax) r.add(Rule::Capacity, float(n_), float(kMax));
}
void TacticalMap::latch(uint32_t now, const Style&) {
    h_.latch(now);
    for (int i = 0; i < min(n_, kMax); ++i) cur_[i] = t_[i];
}
void TacticalMap::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), rot = h_.ok() ? h_.value() : 0;
    Vec o{bounds.cx(), bounds.cy()};
    float ppm = float(min(bounds.w, bounds.h)) / 2 / range_;
    float cs = cos_deg(rot), sn = sin_deg(rot);
    auto P = [&](float e, float n) { return Vec{o.x + (e * cs - n * sn) * ppm, o.y - (e * sn + n * cs) * ppm}; };
    c.clip(bounds);
    // Grid step 1/2/5 with at least 86' between lines.
    float st = 1;
    static const float m[3] = {1, 2, 5};
    for (float p = 1, k = 0; k < 24; ++k) { st = m[int(k) % 3] * p; if (st * ppm >= max(s.arc(86), 24.0f)) break; if (int(k) % 3 == 2) p *= 10; }
    if (grid_) {
        float ext = float(bounds.w + bounds.h) / 2 / ppm;
        int n = min(20, iceil(ext / st));
        for (int i = -n; i <= n; ++i) {
            c.dashed(P(float(i) * st, -ext), P(float(i) * st, ext), 1, s.mono ? 1.0f : 1e5f, s.mono ? 5.0f : 0.0f, Role::Secondary);
            c.dashed(P(-ext, float(i) * st), P(ext, float(i) * st), 1, s.mono ? 1.0f : 1e5f, s.mono ? 5.0f : 0.0f, Role::Secondary);
        }
    }
    float q = max(5.0f, s.arc(14)), w = max(1.0f, s.major_w);
    for (int i = 0; i < min(n_, kMax); ++i) {
        const Track& t = cur_[i];
        if (!t.visible) continue;
        Vec p = P(t.x_m, t.y_m);
        if (t.speed > 0) {   // leader line: distance covered in one minute
            float a = t.course - rot, l = clamp(t.speed * 60 * ppm, q * 1.4f, q * 5);
            c.line(polar(p, q * 1.3f, a), polar(p, q * 1.3f + l, a), w, Role::Primary);
        }
        draw_track_symbol(c, p, q, w, t.who, t.domain);
        float side = sin_deg(t.course - rot) > 0 && t.speed > 0 ? -1.0f : 1.0f;   // away from the leader line
        if (t.name) c.text({p.x + side * q * 1.7f, p.y}, t.name, th, Role::Primary, side > 0 ? HAlign::Left : HAlign::Right);   // labels stay upright (5.17.21.1.11)
    }
    c.line({o.x - q, o.y}, {o.x + q, o.y}, w, Role::Primary);
    c.line({o.x, o.y - q}, {o.x, o.y + q}, w, Role::Primary);
    // Scale bar (1472H 5.17.21.1.12) and north arrow.
    float y = float(bounds.bottom()) - s.arc(6), x = float(bounds.x) + s.arc(6), l = st * ppm;
    char t[24];
    bool km = st >= 1000;
    int k = format(t, km ? st / 1000 : st);
    t[k++] = ' '; if (km) t[k++] = 'K'; t[k++] = 'M'; t[k] = 0;
    float tw = max(l, Canvas::text_width(t, th));
    c.fill({bounds.x, iround(y - th * 1.5f), iround(tw + s.arc(12)), bounds.bottom() - iround(y - th * 1.5f)}, Role::Background);
    c.line({x, y}, {x + l, y}, w, Role::Primary);
    c.line({x, y - s.arc(6)}, {x, y}, w, Role::Primary);
    c.line({x + l, y - s.arc(6)}, {x + l, y}, w, Role::Primary);
    c.text({x, y - th * 0.85f}, t, th, Role::Primary, HAlign::Left);
    Vec na{float(bounds.right()) - th * 2.1f, float(bounds.y) + th * 2.1f};
    c.disc(na, th * 2, Role::Background);
    c.text(polar(na, th * 1.3f, -rot), "N", th, Role::Primary);
    c.line(polar(na, th * 0.5f, -rot), polar(na, -th * 1.6f, -rot), w, Role::Primary);
    Vec hd[3] = {polar(na, th * 0.6f, -rot), polar(na, th * 0.35f, -rot - 120), polar(na, th * 0.35f, -rot + 120)};
    c.polygon(hd, 3, Role::Primary);
    c.no_clip();
    c.frame(bounds, 1, Role::Secondary);
}

// ---- Scopes ---------------------------------------------------------------------------

void SensorScope::layout(const Style& s, Report& r) {
    common_checks(s, r);
    r.add(Rule::NotStandardised);
}
void SensorScope::latch(uint32_t now, const Style&) {
    sw_.latch(now);
    for (int i = 0; i < min(n_, kMax); ++i) cur_[i] = src_[i];
}
void SensorScope::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), w = max(1.0f, s.minor_w), q = max(3.0f, s.arc(8));
    char t[24];
    int k = format(t, range_ / 1000);
    t[k++] = ' '; t[k++] = 'K'; t[k++] = 'M'; t[k] = 0;
    if (kind_ == Scope::B) {   // azimuth across, range upwards
        Rect p{bounds.x + 1, bounds.y + iround(th * 1.5f), bounds.w - 2, bounds.h - iround(th * 3)};
        c.frame(p, iround(w), Role::Primary);
        for (int i = 1; i < 4; ++i) {
            c.dashed({float(p.x), float(p.y + p.h * i / 4)}, {float(p.right()), float(p.y + p.h * i / 4)}, 1, s.arc(5), s.arc(10), Role::Secondary);
            c.dashed({float(p.x + p.w * i / 4), float(p.y)}, {float(p.x + p.w * i / 4), float(p.bottom())}, 1, s.arc(5), s.arc(10), Role::Secondary);
        }
        c.text({float(bounds.x) + 1, float(bounds.y) + th * 0.65f}, t, th, Role::Primary, HAlign::Left);
        float y = float(bounds.bottom()) - th * 0.65f;
        format(t, -az_); c.text({float(p.x), y}, t, th, Role::Primary, HAlign::Left);
        c.text({p.cx(), y}, "0", th, Role::Primary);
        format(t, az_); c.text({float(p.right()), y}, t, th, Role::Primary, HAlign::Right);
        c.clip(p.inset(1));
        if (sw_.ok()) { float x = p.cx() + sw_.value() / az_ * float(p.w) / 2; c.line({x, float(p.y)}, {x, float(p.bottom())}, w, Role::Secondary); }
        for (int i = 0; i < min(n_, kMax); ++i) {
            const Contact& e = cur_[i];
            if (!e.visible || absf(e.bearing) > az_ || e.range > range_) continue;
            Vec m{p.cx() + e.bearing / az_ * float(p.w) / 2, float(p.bottom()) - e.range / range_ * float(p.h)};
            c.fill({iround(m.x - q), iround(m.y - q / 2), iround(2 * q), iround(q)}, Role::Primary);
        }
        c.no_clip();
        return;
    }
    float R = float(min(bounds.w, bounds.h)) / 2 - 2;
    Vec o{bounds.cx(), bounds.cy()};
    for (int i = 1; i <= 2; ++i) c.circle(o, R * float(i) / 2, w, i == 2 ? Role::Primary : Role::Secondary);
    if (kind_ == Scope::Ppi) {
        for (int d = 0; d < 360; d += 30) c.line(polar(o, R - s.minor_len, float(d)), polar(o, R, float(d)), w, Role::Primary);
        if (sw_.ok()) c.line(o, polar(o, R, sw_.value()), w, Role::Primary);
        c.text({o.x, o.y + R * 0.5f + th * 0.8f}, t, th, Role::Primary);
    } else {
        c.line({o.x - q, o.y}, {o.x + q, o.y}, w, Role::Primary);
        c.line({o.x, o.y - q}, {o.x, o.y + q}, w, Role::Primary);
    }
    for (int i = 0; i < min(n_, kMax); ++i) {
        const Contact& e = cur_[i];
        if (!e.visible || e.range > range_) continue;
        Vec m = polar(o, e.range / range_ * R, e.bearing);
        if (kind_ == Scope::Ppi) c.disc(m, q * 0.7f, Role::Primary);
        else {   // threat ring: diamond, number = order of the list
            Vec d[4] = {{m.x, m.y - q * 1.9f}, {m.x + q * 1.9f, m.y}, {m.x, m.y + q * 1.9f}, {m.x - q * 1.9f, m.y}};
            for (int j = 0; j < 4; ++j) c.line(d[j], d[(j + 1) % 4], w, Role::Warning);
            format(t, float(i + 1));
            c.text({m.x, m.y + q * 1.9f + th * 0.7f}, t, th, Role::Primary);
        }
    }
}

}  // namespace rmui
