// Engine gauges, synoptics, action lists and other elements of airliner displays.
#include "rmui/airliner.hpp"

namespace rmui {

static const char kLost[] = "XX";   // value without a valid source


// Centred text, '\n' separates two lines. Returns the width; draws only with a canvas. Too long a text gets smaller to fit into `room`.
static float split_text(Canvas* c, Vec p, const char* t, float th, Role role, float room = 0, float high = 0) {
    char buf[2][24];
    int n = 0, k = 0;
    bool written = false;      // "~" counts for both lines
    for (; *t; ++t) {
        written = written || *t == '~';
        if (*t == '\n' && n == 0) { buf[0][k] = 0; n = 1; k = 0; if (written) buf[1][k++] = '~'; continue; }
        if (k < 23) buf[n][k++] = *t;
    }
    buf[n][k] = 0;
    float w = 0;
    if (room > 0) th = fit_text(th, max(Canvas::text_width(buf[0], th), n ? Canvas::text_width(buf[1], th) : 0.0f), room, high, n + 1);
    for (int i = 0; i <= n; ++i) {
        w = max(w, Canvas::text_width(buf[i], th));
        if (c) c->text({p.x, p.y + (float(i) - float(n) / 2) * th * 1.35f}, buf[i], th, role);
    }
    return w;
}

// k: 0 sharp ... 1000 fully round
static float corner_radius(Rect b, int k) { return float(min(b.w, b.h)) * float(k) / 2000; }

static int lines_of(const char* t) { for (; *t; ++t) if (*t == '\n') return 2; return 1; }

// ---- EngineGauge ----------------------------------------------------------------

void EngineGauge::layout(const Style& s, Report& r) {
    common_checks(s, r);
    in_.check(r);
    settle_zones(zone_, zones_, min(lo_, hi_), max(lo_, hi_));
    if (auto_ && hi_ > lo_) {
        Scale q;
        q.lo = lo_; q.hi = hi_;
        float big = hi_ - lo_, lead;
        for (int i = 0; q.candidate(i, big) && (hi_ - lo_) / big > 4.01f; ++i) {}
        for (lead = big; lead >= 9.99f; lead /= 10) {}
        for (; lead < 0.999f; lead *= 10) {}
        if (!fixed_) step_ = big / (absf(lead - 5) < 0.01f ? 5.0f : 2.0f);   // 5 = 5 x 1, 2 = 2 x 1, 1 = 2 x 0.5
        nums_ = 0;
        for (int i = 0; i < kNumerals && lo_ + big * float(i) <= hi_ + big * 0.01f; ++i) numeral(lo_ + big * float(i));
    }
    drum_.follow(s);
    if (box() && !has_drum_) check_digit_rate(s, r, true);
    float th = text_px(s);
    c_ = {float(bounds.x) + float(bounds.w) * float(cx_) / 1000, float(bounds.y) + float(bounds.h) * float(cy_) / 1000};
    R_ = max(2.0f, float(bounds.w) * float(cr_) / 1000);
    if (hi_ == lo_) hi_ = lo_ + 1;
    float a = wrap360(d0_), b = wrap360(d1_);
    if (a < 225 || a > 300 || b < 60 || b > 135 || absf(360 - a - b) > 1) r.add(Rule::DialSweep, a, 225);
    if (absf(d1_ - d0_) > 350) r.add(Rule::DialBreak, 360 - absf(d1_ - d0_), 10);
    if (lo_ > 0) r.add(Rule::ScaleOrigin, lo_, 0);
    if (s.opt->mark_scale < 0.99f && step_ > 0) r.add(Rule::MarkSize, 27 * s.opt->mark_scale, 27);
    ndec_ = 0;
    for (int i = 0; i < nums_; ++i) {
        float q = num_[i] / div_;
        while (ndec_ < 3) {
            float p = 1;
            for (int k = 0; k < ndec_; ++k) p *= 10;
            if (absf(q * p - float(iround(q * p))) < 0.01f) break;
            ++ndec_;
        }
        if (!i) continue;
        float m = absf(num_[i] - num_[i - 1]), arc = absf(angle(num_[i]) - angle(num_[i - 1])) * 0.01745f * R_ / s.ppa;
        if (arc < 85) r.add(Rule::MarkSpacing, arc, 86);
        for (int k = 0; k < 12 && m >= 9.99f; ++k) m /= 10;
        for (int k = 0; k < 12 && m < 0.999f; ++k) m *= 10;
        if (absf(m - 1) > 0.01f && absf(m - 2) > 0.01f && absf(m - 5) > 0.01f) r.add(Rule::Graduation, num_[i] - num_[i - 1], 0);
    }
    if (R_ < th * 1.5f) r.add(Rule::DoesNotFit, R_ / s.ppa, th * 1.5f / s.ppa);
    // The visible arc has to lie inside the bounds; otherwise it would be cut off.
    float cut = 0;
    for (float q = d0_; q <= d1_; q += 5) {
        Vec p = polar(c_, R_, q);
        cut = max(cut, max(max(float(bounds.x) - p.x, p.x - float(bounds.right())), max(float(bounds.y) - p.y, p.y - float(bounds.bottom()))));
    }
    if (cut > 1) r.add(Rule::DoesNotFit, cut / s.ppa, 0);
    if (box()) {
        float small = th;
        bool grown;
        design_box(s, small, grown);
        shift_.check(s, r, small);
        if (small < th * 0.99f) r.add(Rule::DoesNotFit, th / small * 100, 100);
    }
}
void EngineGauge::latch(uint32_t now, const Style& s) {
    in_.latch(now);
    digits_.update(in_.v, now, s.hz(true));
    if (has_drum_) drum_.update(in_.v, now, 2);
    for (int i = 0; i < marks_; ++i) mark_[i].in.latch(now);
}
// Pointer and value take the colour of the exceeded limit.
Role EngineGauge::state_role(Role normal) const {
    for (int i = 0; i < zones_; ++i)
        if ((zone_[i].role == Role::Warning || zone_[i].role == Role::Caution) && in_.value() >= zone_[i].from && in_.value() <= zone_[i].to) return zone_[i].role;
    return normal;
}
// The field given by readout() is the smallest one. A longer number, larger lettering or a greater range widen it to the left,
// then it moves back into the gauge; only a number wider than the whole gauge gets smaller.
float EngineGauge::number_width(const Style& s, float th) const {
    bool drums = has_drum_ && s.roll == Roll::Off && !s.roll_set;
    return (drums ? drum_.width(th) : widest_number(lo_, hi_, digits_, has_drum_ ? drum_.decimals() : dec_, false, th)) + th * 0.5f;
}
Rect EngineGauge::design_box(const Style& s, float& th, bool& grown) const {
    Rect b{iround(float(bounds.x) + float(bounds.w) * float(bx_) / 1000), iround(float(bounds.y) + float(bounds.h) * float(by_) / 1000), bounds.w * bw_ / 1000, bounds.h * bh_ / 1000};
    int fw = boxed_ ? iround(max(1.0f, s.arc(3))) : 0;
    float need = number_width(s, th) + float(2 * fw);
    grown = false;
    if (need > float(b.w) + 1) {
        grown = true;
        if (need > float(bounds.w)) { th *= float(bounds.w) / need; need = float(bounds.w); }
        int w = iceil(need), x = b.right() - w;
        b.x = clamp(x, bounds.x, max(bounds.x, bounds.right() - w)); b.w = w;
    }
    int high = iceil(th * 1.3f) + 2 * fw;
    if (boxed_ && high > b.h + 1) {
        grown = true;
        high = min(high, bounds.h);
        b.y = clamp(b.y - (high - b.h) / 2, bounds.y, bounds.bottom() - high); b.h = high;
    }
    return b;
}
// Moved or resized digits. A framed field keeps its proportions; without a frame only the digits themselves count,
// otherwise the empty rest of the field would keep them away from the edge.
Rect EngineGauge::value_box(const Style& s, float& th, bool& grown) const {
    Rect b = design_box(s, th, grown);
    if (!shift_.any()) return b;
    int fw = boxed_ ? iround(max(1.0f, s.arc(3))) : 0;
    float right = float(b.right()), w = float(b.w - 2 * fw), h = float(b.h - 2 * fw), k;
    if (!boxed_) {
        if (!grown) right -= th * 0.1f;              // the margin is 0.35 in the designed field, 0.25 in a tight one
        w = max(number_width(s, th), Canvas::text_width(kLost, th) + th * 0.5f);
        h = max(th * 1.4f, has_drum_ && s.roll == Roll::Off && !s.roll_set ? drum_.height(th) : 0.0f);
        grown = true;
    }
    b = shift_.apply({right - float(fw) - w / 2, b.cy()}, w, h, fw, bounds, k);
    th *= k;
    return b;
}
void EngineGauge::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), rw = max(1.5f, s.arc(4)), len = min(R_ * 0.2f, s.major_len);
    bool ok = in_.ok(), grown = false, moved = shift_.any();
    float bth = th;
    Rect b{0, 0, 0, 0};
    if (box()) b = value_box(s, bth, grown);
    c.clip(bounds);
    auto wedge = [&] {
        float a = angle(in_.value());
        if (ok && wedge_ && a > d0_ + 0.5f) c.ring(c_, -1, R_ - rw, d0_, a, Role::Shade);
    };
    if (!face_) wedge();
    if (face_) {   // the rim takes the place of the scale line; the dial ends with the field of the value
        int end = min(bounds.bottom(), box() ? max(b.bottom(), iround(c_.y)) : iround(c_.y + R_));
        c.clip_more({bounds.x, bounds.y, bounds.w, end - bounds.y});
        c.disc(c_, R_, Role::Background);
        c.ring(c_, R_ - rw * 0.6f, R_, 0, 360, Role::Secondary);
        float down = float(end) - c_.y, half = down < R_ ? root(R_ * R_ - down * down) : 0;
        if (half > 0) c.line({c_.x - half, float(end) - rw * 0.3f}, {c_.x + half, float(end) - rw * 0.3f}, rw * 0.6f, Role::Secondary);
        wedge();     // on the dial, not below it
        c.clip(bounds);
    } else
    c.ring(c_, R_ - rw, R_, d0_, d1_, ring_);
    float bw = absf(float(band_)) / 1000 * R_, outer = band_ < 0 ? R_ - rw : R_;   // of a coloured band
    float head = max(R_ * 0.26f, s.arc(14));           // length of the triangle; at least 14', so that it stays readable on small dials
    if (ok && shadow_ == Shadow::Trail && !wedge_) c.trail(c_, max(head_ ? outer - bw - head * 1.1f : outer - bw - R_ * 0.45f, R_ * float(p0_) / 1000), outer - bw, d0_, angle(in_.value()), state_role(prole_));
    for (int i = 0; i < zones_; ++i) {
        const Zone& z = zone_[i];
        float a0 = angle(z.from), a1 = angle(z.to);
        if (a1 <= a0) continue;
        if (s.shape && z.role != Role::Normal) { draw_zone_shape(c, c_, R_, max(3.0f, s.arc(9)), a0, a1, z.role); continue; }
        if (band_) { c.ring(c_, outer - max(bw, 2.0f), outer, a0, a1, z.role); continue; }
        c.ring(c_, R_ - rw * (z.role == Role::Normal ? 1.0f : 1.4f), R_, a0, a1, z.role);
        if (z.role == Role::Warning) c.line(polar(c_, R_ - len, a1), polar(c_, R_, a1), rw, z.role);
    }
    if (step_ > 0) {
        int n = min(60, ifloor((hi_ - lo_) / step_ + 0.01f));
        for (int i = 0; i <= n; ++i) {
            float v = lo_ + step_ * float(i), a = angle(v);
            Role ro = ring_;
            for (int k = 0; k < zones_; ++k) if (v > zone_[k].from && v <= zone_[k].to) ro = zone_[k].role;
            c.line(polar(c_, R_ - len, a), polar(c_, R_, a), rw, ro);
        }
    }
    for (int i = 0; i < nums_; ++i) {
        char t[20];
        float v = num_[i] / div_;
        format(t, v, absf(v - float(iround(v))) < 0.01f ? 0 : ndec_);
        float a = angle(num_[i]), e = Canvas::text_width(t, th) / 2 * absf(sin_deg(a)) + th / 2 * absf(cos_deg(a));
        Vec p = polar(c_, R_ - (step_ > 0 ? len : rw) - s.gap - e, a);
        if ((moved ? solid_digits(s) : grown) && covers(b, p, Canvas::text_width(t, th) / 2, th / 2)) continue;   // no half-hidden numerals behind the field
        c.text(p, t, th, Role::Primary);
    }
    for (int i = 0; i < marks_; ++i) {
        const Limit& m = mark_[i];
        if (m.role == Role::Background || (m.in && !m.in.ok())) continue;
        float a = angle(m.in ? m.in.value() : m.at), q = max(3.0f, R_ * 0.09f);
        switch (m.m) {
            case Mark::Tick: c.line(polar(c_, R_ - q * 0.6f, a), polar(c_, R_ + q * 1.6f, a), max(2.0f, q * 0.55f), m.role); break;
            case Mark::Inside: c.line(polar(c_, R_ - rw - max(bw, q) * 1.5f, a), polar(c_, R_, a), max(2.0f, q * 0.5f), m.role); break;
            case Mark::Block: c.line(polar(c_, R_ - q * 0.6f, a), polar(c_, R_ + q, a), q * 1.6f, m.role); break;
            case Mark::Dot: c.disc(polar(c_, R_ + q * 0.3f, a), q * 0.8f, m.role); break;
            case Mark::Vee:
                c.line(polar(c_, R_, a), polar(c_, R_ + q * 2.4f, a - 9), max(1.5f, rw * 0.8f), m.role);
                c.line(polar(c_, R_, a), polar(c_, R_ + q * 2.4f, a + 9), max(1.5f, rw * 0.8f), m.role);
                break;
        }
    }
    if (ok) {
        float a = angle(in_.value());
        if (head_) {
            float tip = tip_ > 0 ? min(R_ * float(tip_) / 1000, R_ - 1) : min(outer - bw * 0.8f, R_ - rw) - 1, q = head;
            Vec back = polar(c_, tip - q, a), side = polar({0, 0}, q * 0.42f, a + 90), p[3] = {polar(c_, tip, a), {back.x + side.x, back.y + side.y}, {back.x - side.x, back.y - side.y}};
            c.polygon(p, 3, state_role(prole_), shadow_, shadow_px(s));
        } else {
            float r0 = R_ * float(p0_) / 1000, r1 = R_ * float(p1_) / 1000, lw = max(2.0f, rw * 1.2f), e = shadow_px(s);
            Vec p = polar(c_, r0, a), q = polar(c_, r1, a);
            if (shadow_ == Shadow::Edge || shadow_ == Shadow::Trail) c.line(polar(c_, r0 - e, a), polar(c_, r1 + e, a), lw + 2 * e, Role::OnAlert);
            if (shadow_ == Shadow::Drop) c.line({p.x + e, p.y + e * 1.5f}, {q.x + e, q.y + e * 1.5f}, lw, Role::OnAlert);
            c.line(p, q, lw, state_role(prole_));
        }
    }
    if (box()) {
        int fw = iround(max(1.0f, s.arc(3)));
        float round = boxed_ ? corner_radius(b, corner_) : 0;
        if ((boxed_ || moved) && solid_digits(s)) c.round_rect(b, round, 0, Role::Background);      // moved digits may lie on the scale or the pointer
        if (boxed_) c.round_rect(b, round, float(fw), vrole_ == Role::Primary ? Role::Primary : Role::Secondary);
        float xr = float(b.right()) - (grown ? bth * 0.25f + float(boxed_ ? fw : 0) : bth * 0.35f);
        if (!ok) c.text({xr, b.cy()}, kLost, bth, Role::Caution, HAlign::Right);
        else if (has_drum_ && s.roll == Roll::Off && !s.roll_set) drum_.draw(c, s, xr, b.cy(), bth, state_role(vrole_), boxed_ ? b.inset(fw) : bounds, solid_digits(s));
        else if (digits_.init) {
            Number f;
            f.dec = has_drum_ ? drum_.decimals() : dec_;
            f.room = clamp((float(b.h) / 2 - (boxed_ ? float(fw) + 1 : 1)) / bth, 0.54f, 0.85f);
            draw_number(c, s, {xr, float(b.cy())}, digits_, bth, state_role(vrole_), HAlign::Right, f);
        }
    } else if (!ok) {
        draw_failure(c, s, bounds, in_.v.state, th);
    }
    c.clip(bounds);
    if (label && head_) {   // in the middle, above the field of the value
        float room = R_ * 1.15f, y = box() ? min(c_.y + th * 0.1f, float(b.y) - th * (lines_of(label) > 1 ? 1.35f : 0.75f)) : c_.y;
        split_text(&c, {c_.x, y}, label, th, Role::Label, room, R_ * 2);
    } else if (label) {
        // Below the dial; if the number is there, beside it on the side with more room.
        Vec p{bounds.cx(), float(bounds.bottom()) - th * 0.6f};
        float half = Canvas::text_width(label, th) / 2, W = float(bounds.w), H = float(bounds.h);
        auto beside = [&](Rect q) {
            Vec at = p;
            float x0 = float(q.x - bounds.x), x1 = float(q.right() - bounds.x), y0 = float(q.y - bounds.y), y1 = float(q.bottom() - bounds.y);
            if (box() && W / 2 + half > x0 && W / 2 - half < x1 && H - th * 1.1f < y1 && H - th * 0.1f > y0 && max(x0, W - x1) >= half * 2 + s.gap)
                at = {float(bounds.x) + (x0 >= W - x1 ? x0 - s.gap - half : x1 + s.gap + half), float(bounds.y) + (y0 + y1) / 2};
            return at;
        };
        Vec at = beside(b);
        if (box() && moved) {   // the name stays where the design has it, unless the digits have been moved onto it
            float dth = th;
            bool g;
            Vec old = beside(design_box(s, dth, g));
            at = covers(b, old, half, th / 2) ? dodge(b, at, half, th / 2, s.gap, bounds) : old;
        }
        p = at;
        c.text(p, label, th, Role::Label);
    }
    c.no_clip();
}

// ---- FlatGauge ---------------------------------------------------------------------

void FlatGauge::layout(const Style& s, Report& r) {
    common_checks(s, r);
    for (Input& i : in_) if (i) i.check(r);
    if (shown_) check_digit_rate(s, r, true);
    if (hi_ <= lo_) hi_ = lo_ + 1;
    settle_zones(zone_, zones_, lo_, hi_);
    if (step_ > 0) step_ = max(step_, (hi_ - lo_) / 20);
    float need = text_px(s) * natural().y;
    if (need > float(bounds.h) * 1.02f) r.add(Rule::DoesNotFit, need / float(max(1, bounds.h)) * 100, 100);
}
void FlatGauge::latch(uint32_t now, const Style& s) {
    for (int i = 0; i < 2; ++i) { in_[i].latch(now); digits_[i].update(in_[i].v, now, s.hz(true)); }
}
Role FlatGauge::state_role(float v) const {
    for (int i = 0; i < zones_; ++i)
        if ((zone_[i].role == Role::Warning || zone_[i].role == Role::Caution) && v >= zone_[i].from && v <= zone_[i].to) return zone_[i].role;
    return vrole_;
}
void FlatGauge::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = min(text_px(s), float(bounds.h) / natural().y), w = max(2.0f, s.arc(5)), q = th * 0.8f;   // q: height of a marker
    bool two = bool(in_[1]);
    Number f;
    f.dec = dec_; f.room = 0.62f;
    auto value = [&](int i, Vec p, HAlign al, float size) {
        if (in_[i].ok()) draw_number(c, s, p, digits_[i], size, state_role(in_[i].value()), al, f);
        else c.text(p, kLost, size, Role::Caution, al);
    };
    c.clip(bounds);
    float L = float(bounds.x) + th * 0.45f, R = float(bounds.right()) - th * 0.45f, y;
    if (two) {
        y = float(bounds.y) + th * 1.6f + q;
        if (shown_) { value(0, {float(bounds.x) + th * 0.2f, float(bounds.y) + th * 0.75f}, HAlign::Left, th); value(1, {float(bounds.right()) - th * 0.2f, float(bounds.y) + th * 0.75f}, HAlign::Right, th); }
        if (label) c.text({bounds.cx(), float(bounds.y) + th * 0.75f}, label, th, Role::Label);
    } else {
        y = float(bounds.y) + q + th * 0.35f;
        if (shown_) {   // the number is larger than the lettering
            float big = th * 1.25f, room = max(max(widest_number(lo_, hi_, digits_[0], dec_, false, big), Canvas::text_width(kLost, big)), Canvas::text_width(unit_, th)) + th * 0.3f;
            room = max(room, th * 3.7f);        // the scales of several gauges end at the same place
            float k = min(1.0f, float(bounds.w) * 0.45f / room), x = float(bounds.right()) - room * k;
            value(0, {x, float(bounds.y) + th * 0.95f}, HAlign::Left, big * k);
            c.text({x, float(bounds.y) + th * 2.4f}, unit_, th * k, Role::Secondary, HAlign::Left);
            R = x - th * 0.7f;
        }
        if (label) c.text({float(bounds.x) + th * 0.2f, float(bounds.y) + th * (step_ > 0 ? 3.4f : 2.4f)}, label, th, Role::Label, HAlign::Left);
    }
    auto X = [&](float v) { return L + (clamp(v, lo_, hi_) - lo_) / (hi_ - lo_) * (R - L); };
    float fat = max(0.1f, float(thick_) / 100);
    if (shadow_ == Shadow::Trail) for (int i = 0; i < (two ? 2 : 1); ++i)
        if (in_[i].ok()) c.trail({L, y}, {X(in_[i].value()), y}, i ? q * 1.1f : -q * 1.1f, prole_);
    c.line({L, y}, {R, y}, w * 0.7f * fat, Role::Primary);
    for (int i = 0; i < 2; ++i) { float x = i ? R : L; c.line({x, y - q * 0.35f}, {x, y + q * 0.35f}, w * 0.7f, Role::Primary); }
    for (int i = 0; i < zones_; ++i) {   // without colour the width tells the sections apart
        const Zone& z = zone_[i];
        if (z.role != Role::Background) c.line({X(z.from), y}, {X(z.to), y}, w * (!s.shape ? max(1.8f, 0.7f * fat) : z.role == Role::Warning ? 2.6f : z.role == Role::Caution ? 1.8f : 1.1f), z.role);
    }
    for (int i = 0; i < limits_; ++i) if (lim_[i].role != Role::Background) c.line({X(lim_[i].from), y - q * 0.45f}, {X(lim_[i].from), y + q * 0.45f}, w * 1.3f, lim_[i].role);
    float widest = widest_number(lo_, hi_, digits_[0], 0, false, th * 0.8f) * 1.15f;
    int every = step_ > 0 ? max(1, iceil(widest / max(1.0f, step_ / (hi_ - lo_) * (R - L)))) : 1;   // numerals that would touch are left out
    if (step_ > 0) for (int i = 0, n = ifloor((hi_ - lo_) / step_ + 0.01f); i <= n; ++i) {
        char t[20];
        float v = lo_ + step_ * float(i), x = X(v), small = th * 0.8f;
        c.line({x, y - q * 0.3f}, {x, y + q * 0.3f}, w * 0.5f, Role::Primary);
        if (i % every) continue;
        format(t, v, absf(step_ - float(iround(step_))) < 0.01f ? 0 : 1);
        float half = Canvas::text_width(t, small) / 2;
        c.text({clamp(x, float(bounds.x) + half, max(float(bounds.x) + half, float(bounds.right()) - half)), y + th * 0.85f + (two ? q : 0)}, t, small, Role::Primary);
    }
    for (int i = 0; i < (two ? 2 : 1); ++i) {
        if (!in_[i].ok()) continue;
        float x = X(in_[i].value()), up = i ? 1.0f : -1.0f, tip = y + up * w * 0.5f * max(1.0f, 0.7f * fat);
        if (!two) {
            Vec p[3] = {{x, tip}, {x - q * 0.5f, tip - q}, {x + q * 0.5f, tip - q}};
            c.polygon(p, 3, prole_, shadow_, shadow_px(s));
        } else {        // a small house with the letter of the side
            float a = q * 0.45f, foot = tip + up * q * 0.3f, end = tip + up * (q * 1.1f);
            Vec p[5] = {{x, tip}, {x + a, foot}, {x + a, end}, {x - a, end}, {x - a, foot}};
            c.polygon(p, 5, prole_, shadow_, shadow_px(s));
            c.text({x, (foot + end) / 2}, i ? "R" : "L", q * 0.7f, Role::OnAlert);
        }
    }
    c.no_clip();
}

// ---- CylinderBars ------------------------------------------------------------------

void CylinderBars::layout(const Style& s, Report& r) {
    common_checks(s, r);
    for (int i = 0; i < n_; ++i) for (Input& q : in_[i]) q.check(r);
    if (one_) one_.check(r);
    if (shown_) check_digit_rate(s, r, true);
    for (int k = 0; k < 2; ++k) if (hi_[k] <= lo_[k]) hi_[k] = lo_[k] + 1;
    float th = text_px(s), need = max(th * float(n_) * 1.2f / float(max(1, bounds.w)), th * (shown_ ? 8 : 5) / float(max(1, bounds.h)));
    if (need > 1) r.add(Rule::DoesNotFit, need * 100, 100);
}
void CylinderBars::latch(uint32_t now, const Style& s) {
    for (int k = 0; k < 2; ++k) {
        hot_[k] = -1;
        for (int i = 0; i < n_; ++i) {
            in_[i][k].latch(now);
            if (in_[i][k].ok() && (hot_[k] < 0 || in_[i][k].value() > in_[hot_[k]][k].value())) hot_[k] = i;
        }
        if (hot_[k] >= 0) digits_[k].update(in_[hot_[k]][k].v, now, s.hz(true));
    }
    one_.latch(now);
    digits_[2].update(one_.v, now, s.hz(true));
}
void CylinderBars::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom())) || !n_) return;
    float th = text_px(s), top = float(bounds.y) + (shown_ ? th * 3.6f : 2), bot = float(bounds.bottom()) - th * 2.5f, col = (float(bounds.w) - 2) / (float(n_) + (one_ ? 0.7f : 0));
    static const Role kind[3] = {Role::Normal, Role::Advisory, Role::Primary};
    c.clip(bounds);
    bool over = limit_ > 0 && hot_[0] >= 0 && in_[hot_[0]][0].value() >= limit_;
    if (shown_) {
        int fields = one_ ? 3 : 2;
        for (int k = 0; k < fields; ++k) {
            float x = float(bounds.x) + float(bounds.w) * (float(k) + 0.5f) / float(fields), room = float(bounds.w) / float(fields) * 0.94f;
            c.text({x, float(bounds.y) + th * 0.7f}, name_[k], fit_text(th, Canvas::text_width(name_[k], th), room * 0.93f), Role::Primary);
            Number f;
            f.room = 0.8f;
            float big = th * 1.3f, lo = lo_[k ? 1 : 0], hi = hi_[k ? 1 : 0];
            big = fit_text(big, widest_number(lo, hi, digits_[k], 0, false, big), room);
            if (k < 2 ? hot_[k] >= 0 : one_.ok()) draw_number(c, s, {x, float(bounds.y) + th * 2.2f}, digits_[k], big, k == 0 && over ? Role::Warning : kind[k], HAlign::Center, f);
            else c.text({x, float(bounds.y) + th * 2.2f}, kLost, big, Role::Caution);
        }
        c.line({float(bounds.x), float(bounds.y) + th * 3.25f}, {float(bounds.right()), float(bounds.y) + th * 3.25f}, s.hair, Role::Secondary);
    }
    auto Y = [&](int k, float v) { return iround(bot - (clamp(v, lo_[k], hi_[k]) - lo_[k]) / (hi_[k] - lo_[k]) * (bot - top)); };
    int foot = iround(bot), w = max(2, iround(col * 0.34f));
    auto bar = [&](int x, int k, const Input& q, Role r) {
        if (!q.ok()) { c.text({float(x) + float(w) / 2, bot - th * 0.7f}, "X", min(th, float(w) * 1.4f), Role::Caution); return; }
        int y = Y(k, q.value());
        c.fill({x, y, w, max(1, foot - y)}, r);
    };
    auto X = [&](int i) { return iround(float(bounds.x) + 1 + col * (float(i) + 0.5f)); };   // middle of a cylinder
    for (int i = 0; i < n_; ++i) {
        bar(X(i) - w - 1, 0, in_[i][0], limit_ > 0 && in_[i][0].ok() && in_[i][0].value() >= limit_ ? Role::Warning : kind[0]);
        bar(X(i) + 1, 1, in_[i][1], kind[1]);
        char t[2] = {char('1' + i), 0};
        c.text({float(X(i)), bot + th * 0.85f}, t, th, Role::Primary);
        if (limit_ > 0) c.line({float(X(i) - w - 2), float(Y(0, limit_))}, {float(X(i)), float(Y(0, limit_))}, max(1.5f, s.arc(3)), Role::Warning);
    }
    if (one_) {
        int x = iround(float(bounds.x) + 1 + col * (float(n_) + 0.35f));
        bar(x - w / 2, 1, one_, kind[2]);
        char t[2] = {name_[2][0], 0};
        c.text({float(x), bot + th * 0.85f}, t, th, Role::Primary);
    }
    c.line({float(bounds.x), bot + 1}, {float(bounds.right()), bot + 1}, s.hair, Role::Secondary);
    int mh = max(2, iround(th * 0.28f));
    for (int k = 0; k < 2; ++k) if (hot_[k] >= 0) c.fill({X(hot_[k]) - w - 1, iround(bot + th * (k ? 1.6f : 2.05f)), 2 * w + 2, mh}, kind[k]);
    c.no_clip();
}

// ---- StripGauge --------------------------------------------------------------------

void StripGauge::layout(const Style& s, Report& r) {
    common_checks(s, r);
    in_.check(r);
    if (where_ != Value::None) check_digit_rate(s, r, true);
    if (hi_ <= lo_) hi_ = lo_ + 1;
    settle_zones(zone_, zones_, lo_, hi_);
}
void StripGauge::latch(uint32_t now, const Style& s) { in_.latch(now); digits_.update(in_.v, now, s.hz(true)); }
void StripGauge::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), w = max(2.0f, s.arc(6)), q = max(5.0f, s.arc(14));
    float top = float(bounds.y) + (label ? th * 1.5f : 0) + w, bot = float(bounds.bottom()) - (where_ == Value::Below ? th * 1.7f : 0) - w;
    float x = where_ == Value::Left ? float(bounds.right()) - q * 1.2f : where_ == Value::Right ? float(bounds.x) + q * 1.2f : bounds.cx() - q * 0.6f;
    float side = where_ == Value::Left ? -1.0f : 1.0f;   // the pointer stands on the side of the value
    auto Y = [&](float v) { return bot - (clamp(v, lo_, hi_) - lo_) / (hi_ - lo_) * (bot - top); };
    if (label) c.text({bounds.cx(), float(bounds.y) + th * 0.6f}, label, th, Role::Label);
    if (shadow_ == Shadow::Trail && in_.ok()) c.trail({x, bot}, {x, Y(in_.value())}, side * (w + q), prole_);
    c.line({x, top}, {x, bot}, zones_ ? 1.0f : w * 0.6f, Role::Primary);
    Role ro = vrole_;
    for (int i = 0; i < zones_; ++i) {
        const Zone& z = zone_[i];
        // Without colour the width tells the sections apart.
        float zw = s.shape ? (z.role == Role::Warning ? w * 2.2f : z.role == Role::Caution ? w * 1.4f : w * 0.6f) : w;
        c.line({x, Y(z.to)}, {x, Y(z.from)}, zw, z.role);
        if (in_.ok() && in_.value() >= z.from && in_.value() <= z.to && (z.role == Role::Warning || z.role == Role::Caution)) ro = z.role;
    }
    for (int i = 0; i < limits_; ++i) if (lim_[i].role != Role::Background) c.line({x - q * 0.8f, Y(lim_[i].from)}, {x + q * 0.8f, Y(lim_[i].from)}, max(2.0f, w * 0.8f), lim_[i].role);
    if (in_.ok()) {
        float y = Y(in_.value()), x0 = x + side * w;
        Vec p[3] = {{x0, y}, {x0 + side * q * 0.8f, y - q * 0.55f}, {x0 + side * q * 0.8f, y + q * 0.55f}};
        if (arrow_) {
            float lw = max(1.2f, w * 0.4f);
            auto arrow = [&](float by, float width, Role r) {
                Vec to[3] = {{x0 + side * q * 1.7f, y}, p[1], p[2]};
                for (Vec v : to) c.line({x0 + by, y + by * 1.5f}, {v.x + by, v.y + by * 1.5f}, width, r);
            };
            float e = shadow_px(s);
            if (shadow_ == Shadow::Edge || shadow_ == Shadow::Trail) arrow(0, lw + 2 * e, Role::OnAlert);
            if (shadow_ == Shadow::Drop) arrow(e, lw, Role::OnAlert);
            arrow(0, lw, prole_);
        } else {
            c.polygon(p, 3, prole_, shadow_, shadow_px(s));
        }
    }
    if (where_ == Value::None) { if (!in_.ok()) draw_failure(c, s, bounds, in_.v.state, th); return; }
    Number f;
    f.dec = dec_;
    auto value = [&](Vec p, HAlign al) {
        if (in_.ok()) draw_number(c, s, p, digits_, th, ro, al, f);
        else c.text(p, kLost, th, Role::Caution, al);
    };
    float need = widest_number(lo_, hi_, digits_, dec_, false, th);
    if (where_ == Value::Below && boxed()) {
        float full = th;
        th = fit_text(th, need + th * 0.6f, float(bounds.w)); f.room = 0.64f;
        float bw = min(float(bounds.w), widest_number(lo_, hi_, digits_, dec_, false, th) + th * 0.6f);
        Rect b{iround(bounds.cx() - bw / 2), bounds.bottom() - iround(full * 1.5f), iround(bw), iround(full * 1.5f)};
        draw_window(c, s, b, true);
        value({bounds.cx(), b.cy()}, HAlign::Center);
        return;
    }
    if (where_ == Value::Below) { th = fit_text(th, need, float(bounds.w)); f.room = 0.8f; value({bounds.cx(), float(bounds.bottom()) - th * 0.6f}, HAlign::Center); return; }
    float bw = float(bounds.w) - q * 2.6f - w, full = th;
    th = fit_text(th, need + th * 0.5f, bw);     // the number has to stay inside its field
    f.room = 0.9f - (max(1.0f, s.arc(3)) + 1) / th;
    Rect b{where_ == Value::Left ? bounds.x : iround(float(bounds.right()) - bw), iround(bounds.cy() - full * 0.9f), iround(bw), iround(full * 1.8f)};
    if (boxed()) c.frame(b, iround(max(1.0f, s.arc(3))), Role::Primary);
    value({float(b.right()) - (th < full ? th * 0.25f : th * 0.4f), float(b.cy())}, HAlign::Right);
}

// ---- Sketch --------------------------------------------------------------------------

SketchCore::E& SketchCore::add(Kind k, int x, int y, int w, int h, Role r) {
    if (n_ < cap_) ++n_; else full_ = true;
    E& e = last();
    e = E{};
    e.k = k; e.role = r;
    e.x = int16_t(x); e.y = int16_t(y); e.w = int16_t(w); e.h = int16_t(h);
    return e;
}
void SketchCore::layout(const Style& s, Report& r) {
    E* const e_ = items();
    common_checks(s, r);
    if (full_) r.add(Rule::Capacity, cap_, cap_);
    float base = text_px(s);
    for (int i = 0; i < n_; ++i) {
        if (e_[i].k == Kind::Value || e_[i].k == Kind::Clock) e_[i].room = room(i, base);
        const E& e = e_[i];
        if (e.k == Kind::Value) { e.in.check(r); check_digit_rate(s, r, false); }
        if (e.size < 0.99f) r.add(Rule::TextHeight, base * e.size / s.ppa, base / s.ppa);
        if (e.size > 1.01f && e.size < 1.45f) r.add(Rule::SizeRatio, e.size * 100, 150);
        if (e.k == Kind::Tile) {
            float w = split_text(nullptr, {0, 0}, e.t, base, e.role), room = float(bounds.w) * float(e.w) / 1000;
            float h = base * text_block(lines_of(e.t)), high = float(bounds.h) * float(e.h) / 1000;
            if (w > room) r.add(Rule::DoesNotFit, w / s.ppa, room / s.ppa); else if (h > high) r.add(Rule::DoesNotFit, h / s.ppa, high / s.ppa);
        } else if (e.k == Kind::Text) {
            float w = Canvas::text_width(e.t, base * e.size), x = pt(e.x, 0).x - (e.al == HAlign::Left ? 0 : e.al == HAlign::Center ? w / 2 : w);
            if (x < float(bounds.x) - 1 || x + w > float(bounds.right()) + 1) r.add(Rule::DoesNotFit, w / s.ppa, float(bounds.w) / s.ppa);
        }
    }
}
// Height left for the last drum of a value before it would touch its neighbours above and below.
float SketchCore::room(int i, float base) const {
    const E* const e_ = items();
    const E& e = e_[i];
    float th = base * e.size, best = 0.85f, y = pt(0, e.y).y, w = th * 4.5f, x = pt(e.x, 0).x, x0 = x - (e.al == HAlign::Left ? 0 : e.al == HAlign::Center ? w / 2 : w);
    for (int k = 0; k < n_; ++k) {
        const E& o = e_[k];
        if (k == i) continue;
        Vec p = pt(o.x, o.y);
        bool value = o.k == Kind::Value || o.k == Kind::Clock;
        float a = p.x, b = p.x, d = 0;
        if (value || o.k == Kind::Text) {
            float ow = value ? base * o.size * 4 : Canvas::text_width(o.t, base * o.size);
            a -= o.al == HAlign::Left ? 0 : o.al == HAlign::Center ? ow / 2 : ow;
            b = a + ow;
            d = absf(p.y - y);
            if (d < th * 0.5f) continue;                 // same row
            d = value ? d / 2 - 1 : d - base * o.size * 0.55f;
        } else if (o.k == Kind::Line) {
            Vec q = pt(o.w, o.h);
            a = min(p.x, q.x); b = max(p.x, q.x);
            if (absf(p.y - q.y) > 2) continue;
            d = absf(p.y - y) - 2;
        } else if (o.k == Kind::Box) {
            float h = float(bounds.h) * float(o.h) / 1000;
            b = a + float(bounds.w) * float(o.w) / 1000;
            d = min(absf(p.y - y) - (o.t ? base * 0.6f : 0), absf(p.y + h - y)) - 2;
        } else continue;
        if (b > x0 && a < x0 + w) best = min(best, d / th);
    }
    return max(best, 0.62f);
}
void SketchCore::latch(uint32_t now, const Style& s) {
    E* const e_ = items();
    for (int i = 0; i < n_; ++i) {
        E& e = e_[i];
        e.in.latch(now);
        e.d.update(e.in.v, now, e.k == Kind::Clock ? 0 : s.hz(false));
        e.state = e.k == Kind::Valve ? !e.on || *e.on : (!e.on || *e.on) && (!e.cond || (e.in.ok() && e.in.value() < e.limit));
    }
}
void SketchCore::draw(Canvas& c, const Style& s) const {
    const E* const e_ = items();
    float base = text_px(s), hair = max(1.0f, s.arc(2)), q = max(5.0f, s.arc(18));
    for (int i = 0; i < n_; ++i) {
        const E& e = e_[i];
        if (!e.state && e.k != Kind::Valve) continue;
        Vec p = pt(e.x, e.y);
        Rect b{iround(p.x), iround(p.y), bounds.w * e.w / 1000, bounds.h * e.h / 1000};
        float th = base * e.size;
        switch (e.k) {
            case Kind::Text: c.text(p, e.t, th, e.role, e.al); break;
            case Kind::Value: case Kind::Clock: {
                if (!e.in.ok()) { c.text(p, kLost, th, Role::Caution, e.al); break; }
                Number f;
                f.dec = e.dec; f.plus = e.plus; f.room = e.room; f.clock = e.k == Kind::Clock;
                draw_number(c, s, p, e.d, th, e.low && e.in.value() < e.limit ? Role::Caution : e.role, e.al, f);
                break;
            }
            case Kind::Line: if (e.dec > 0) c.line(p, pt(e.w, e.h), hair * float(e.dec), e.role); break;
            case Kind::Box:
                if (!e.plus) c.round_rect(b, corner_radius(b, e.dec * 10), float(iround(hair)), e.role);
                if (e.t) {   // the title interrupts the upper edge
                    float w = Canvas::text_width(e.t, base) + base * 0.6f;
                    c.fill({iround(b.cx() - w / 2), b.y - 1, iround(w), iround(hair) + 2}, Role::Background);
                    c.text({b.cx(), float(b.y)}, e.t, base, e.role);
                }
                break;
            case Kind::Fill: c.surface(b, corner_radius(b, e.dec * 10), Finish(int(e.al)), e.role); break;
            case Kind::Tile:
                c.round_rect(b, corner_radius(b, e.dec * 10), 0, e.role);
                split_text(&c, {b.cx(), b.cy()}, e.t, base, Role::OnAlert, float(b.w) - 2, float(b.h));
                break;
            case Kind::Arrow: {
                Vec d = polar({0, 0}, q * 0.5f, float(e.w) * 90), n{-d.y, d.x};
                Vec t[3] = {{p.x + d.x, p.y + d.y}, {p.x - d.x + n.x, p.y - d.y + n.y}, {p.x - d.x - n.x, p.y - d.y - n.y}};
                for (int k = 0; k < 3; ++k) c.line(t[k], t[(k + 1) % 3], hair, e.role);
                break;
            }
            case Kind::Valve: {
                bool upright = (e.w != 0) == e.state;
                Role ro = e.state || s.shape ? e.role : Role::Caution;
                c.disc(p, q, Role::Background);
                c.circle(p, q, hair * 1.5f, ro);
                if (upright) c.line({p.x, p.y - q}, {p.x, p.y + q}, hair * 1.5f, ro);
                else c.line({p.x - q, p.y}, {p.x + q, p.y}, hair * 1.5f, ro);
                break;
            }
        }
    }
}

// ---- ValueField ------------------------------------------------------------------------

ValueField::Parts ValueField::parts(float th) const {
    char t[24];
    int n = min(places_ + (dec_ ? dec_ + 1 : 0), 20);
    for (int i = 0; i < n; ++i) t[i] = dec_ && i == places_ ? '.' : '0';
    t[n] = 0;
    float num = Canvas::text_width(t, th);
    if (thousands_ && places_ > 3) num += th * 0.4f;
    // One step further out, so that there is room for a digit that is just rolling in: 9 becomes 10.
    float next = digits_.live + (digits_.live < 0 ? -1.0f : 1.0f) * (dec_ == 0 ? 1.0f : dec_ == 1 ? 0.1f : dec_ == 2 ? 0.01f : 0.001f);
    if (digits_.init) num = max(num, widest_number(next, next, digits_, dec_, thousands_, th) + (plus_ && digits_.shown > 0 ? th * 0.8f : 0));
    Parts p{name_ && *name_ ? Canvas::text_width(name_, th) + th * 0.8f : 0, num, unit_ && *unit_ ? Canvas::text_width(unit_, th) + th * 0.4f : 0, 0};
    p.all = p.name + p.number + p.unit + th * 0.8f;
    return p;
}
void ValueField::layout(const Style& s, Report& r) {
    common_checks(s, r);
    in_.check(r);
    check_digit_rate(s, r, false);
    float w = parts(text_px(s)).all;
    if (w > float(bounds.w) + 2) r.add(Rule::DoesNotFit, w / float(bounds.w) * 100, 100);
}
void ValueField::latch(uint32_t now, const Style& s) {
    in_.latch(now);
    digits_.update(in_.v, now, s.hz(false));
    state_ = !on_ || *on_;
}
void ValueField::draw(Canvas& c, const Style& s) const {
    if (!state_ || !c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s);
    Parts p = parts(th);
    if (p.all > float(bounds.w) + 1) { th = fit_text(th, p.all, float(bounds.w)); p = parts(th); }
    if (float top = float(bounds.h) / (framed_ ? 1.4f : 1.0f); th > top) { th = top; p = parts(th); }
    float x = al_ == HAlign::Left ? float(bounds.x) : al_ == HAlign::Right ? float(bounds.right()) - p.all : bounds.cx() - p.all / 2, y = bounds.cy(), h = min(float(bounds.h), th * 2.2f);
    if (framed_) c.frame({iround(x), iround(y - h / 2), iround(p.all), iround(h)}, iround(max(1.0f, s.arc(2))), frame_role_);
    x += th * 0.4f;
    if (p.name > 0) c.text({x, y}, name_, th, namer_, HAlign::Left);
    float xr = x + p.name + p.number;
    if (!in_.ok()) c.text({xr, y}, kLost, th, Role::Caution, HAlign::Right);
    else {
        Number f;
        f.dec = dec_; f.plus = plus_; f.thousands = thousands_;
        f.room = clamp((h / 2 - (framed_ ? max(1.0f, s.arc(2)) + 1 : 0)) / th, 0.54f, 0.85f);
        draw_number(c, s, {xr, y}, digits_, th, low_ && in_.value() < below_ ? Role::Caution : value_, HAlign::Right, f);
    }
    if (p.unit > 0) c.text({xr + th * 0.4f, y}, unit_, th, unitr_, HAlign::Left);
}

// ---- ActionList ------------------------------------------------------------------------

void ActionList::layout(const Style& s, Report& r) {
    common_checks(s, r);
    float th = text_px(s), h = th * 1.55f * float(n_ + (title_ ? 1 : 0));
    if (h > float(bounds.h)) r.add(Rule::DoesNotFit, h / float(bounds.h) * 100, 100);
    float in = prefix_ ? Canvas::text_width(prefix_, th) + th * 0.6f : 0;
    for (int i = 0; i < n_; ++i) {
        float w = in + Canvas::text_width(row_[i].what, th) + (row_[i].action ? Canvas::text_width(row_[i].action, th) + th : 0);
        if (w > float(bounds.w)) r.add(Rule::DoesNotFit, w / float(bounds.w) * 100, 100);
    }
}
void ActionList::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), x = float(bounds.x), y = float(bounds.y) + th * 0.8f, st = th * 1.55f, hair = max(1.0f, s.arc(2));
    auto underline = [&](const char* t, Role ro) { c.line({x, y + th * 0.75f}, {x + Canvas::text_width(t, th), y + th * 0.75f}, hair, ro); };
    if (title_) { c.text({x, y}, title_, th, trole_, HAlign::Left); underline(title_, trole_); y += st; }
    if (prefix_) {
        c.text({x, y}, prefix_, th, Role::Normal, HAlign::Left);
        if (under_) underline(prefix_, Role::Normal);
        x += Canvas::text_width(prefix_, th) + th * 0.6f;
    }
    for (int i = 0; i < n_; ++i, y += st) {
        const Row& r = row_[i];
        if (r.state) { c.text({x, y}, r.result ? r.result : r.what, th, Role::Normal, HAlign::Left); continue; }
        c.text({x, y}, r.what, th, what_, HAlign::Left);
        if (!r.action) continue;
        float x0 = x + Canvas::text_width(r.what, th) + th * 0.45f, x1 = float(bounds.right()) - Canvas::text_width(r.action, th) - th * 0.3f;
        int d = max(1, iround(th * 0.12f));
        for (float q = x1 - th * 0.2f; q >= x0; q -= th * 0.55f) c.fill({iround(q), iround(y + th * 0.4f) - d, d, d}, what_);
        c.text({float(bounds.right()), y}, r.action, th, Role::Advisory, HAlign::Right);
    }
}

// ---- FlapIndicator ---------------------------------------------------------------------

void FlapIndicator::layout(const Style& s, Report& r) {
    common_checks(s, r);
    s_.check(r); f_.check(r);
    if (text_px(s) * 4 > float(bounds.h)) r.add(Rule::DoesNotFit, float(bounds.h) / s.ppa, text_px(s) * 4 / s.ppa);
}
void FlapIndicator::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), W = float(bounds.w), H = float(bounds.h), k = max(3.0f, W * 0.022f), hair = max(1.0f, s.arc(3));
    Vec o{bounds.cx(), float(bounds.y) + H * 0.28f};
    float hw = W * 0.07f, bh = H * 0.14f;
    static const float slat[] = {0, 0.67f, 0.81f, 1}, flap[] = {0, 0.25f, 0.375f, 0.5f, 1};
    auto P = [&](float f, float side) { return Vec{o.x + side * (hw + W * (0.09f + 0.27f * f)), o.y + H * (0.04f + (side < 0 ? 0.32f : 0.46f) * f * f + 0.10f * f)}; };
    Vec q[4] = {{o.x - hw * 0.8f, o.y - bh / 2}, {o.x + hw * 0.8f, o.y - bh / 2}, {o.x + hw, o.y + bh / 2}, {o.x - hw, o.y + bh / 2}};
    for (int i = 0; i < 4; ++i) c.line(q[i], q[(i + 1) % 4], hair, Role::Secondary);
    auto half = [&](const Input& in, float sg, const float* det, int n, const char* name) {
        c.text({o.x + sg * W * 0.3f, float(bounds.y) + th * 0.6f}, name, th, Role::Primary);
        for (int i = 0; i < n; ++i) {
            Vec p = P(det[i], sg);
            c.fill({iround(p.x - k * 0.5f), iround(p.y - k * 0.4f), max(2, iround(k)), max(2, iround(k * 0.8f))}, Role::Primary);
        }
        if (!in.ok()) { c.text({o.x + sg * W * 0.24f, o.y + H * 0.3f}, kLost, th, Role::Caution); return; }
        Vec a{o.x + sg * hw * 0.8f, o.y - bh / 2}, e = P(clamp(in.value() / 100, 0.0f, 1.0f), sg);
        Vec m[4] = {{e.x - sg * k, e.y - k}, {e.x + sg * k, e.y - k * 0.3f}, {e.x + sg * k, e.y + k * 1.3f}, {e.x - sg * k, e.y + k * 0.7f}};
        c.line(a, m[0], hair, Role::Normal);
        for (int i = 0; i < 4; ++i) c.line(m[i], m[(i + 1) % 4], hair, Role::Normal);
    };
    half(s_, -1, slat, 4, "S");
    half(f_, 1, flap, 5, "F");
    if (cur_) c.text({o.x, float(bounds.bottom()) - th * 0.7f}, cur_, th, Role::Normal);
}

// ---- VerticalSpeed -----------------------------------------------------------------------

static float climb_fraction(float fpm) {   // 1000, 2000 and 6000 ft/min at 50, 73 and 95 % of the way
    float a = absf(fpm) / 1000, f = a < 1 ? a * 0.5f : a < 2 ? 0.5f + (a - 1) * 0.23f : 0.73f + (min(a, 6.3f) - 2) * 0.055f;
    return fpm < 0 ? -f : f;
}
void VerticalSpeed::layout(const Style& s, Report& r) {
    common_checks(s, r);
    in_.check(r);
    r.add(Rule::NotStandardised);
}
void VerticalSpeed::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), x0 = float(bounds.x), x1 = float(bounds.right()), y0 = float(bounds.y), y1 = float(bounds.bottom());
    float m = bounds.cy(), h = float(bounds.h) / 2, sl = (x1 - x0) * 0.45f, hair = max(1.0f, s.arc(3)), sx = x0 + th * 1.1f;
    c.clip(bounds);
    Vec p[6] = {{x0, y0}, {x1 - sl, y0}, {x1, y0 + sl * 2}, {x1, y1 - sl * 2}, {x1 - sl, y1}, {x0, y1}};
    c.polygon(p, 6, Role::Shade);
    static const int mark[] = {1, 2, 6};
    for (int sg = -1; sg <= 1; sg += 2)
        for (int v : mark) {
            float y = m - climb_fraction(float(v * sg * 1000)) * h;
            char t[2] = {char('0' + v), 0};
            c.text({x0 + th * 0.55f, y}, t, th, Role::Primary);
            c.line({sx, y}, {sx + s.major_len * 0.7f, y}, hair, Role::Primary);
        }
    c.line({sx, m}, {sx + s.major_len, m}, hair, Role::Primary);
    if (in_.ok()) {   // the pivot lies far to the right, as on a dial
        float y = m - climb_fraction(in_.value()) * h;
        c.line({sx, y}, {x1, m + (y - m) * 0.55f}, max(2.0f, s.arc(4)), Role::Primary);
    } else {
        draw_failure(c, s, bounds, in_.v.state, th);
    }
    c.no_clip();
}

// ---- DeviationScale ------------------------------------------------------------------------

void DeviationScale::layout(const Style& s, Report& r) { common_checks(s, r); in_.check(r); }
void DeviationScale::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    bool v = bounds.h > bounds.w;
    Vec o{bounds.cx(), bounds.cy()};
    float q = max(4.0f, s.arc(11)), L = float(v ? bounds.h : bounds.w) / 2 - q - 1, hair = max(1.0f, s.arc(2.5f));
    auto at = [&](float d) { return v ? Vec{o.x, o.y - d * L / 2} : Vec{o.x + d * L / 2, o.y}; };
    for (int i = -2; i <= 2; ++i) if (i) c.circle(at(float(i)), max(2.0f, s.arc(5)), hair, Role::Primary);
    if (v) c.line({o.x - q, o.y}, {o.x + q, o.y}, hair, Role::Primary); else c.line({o.x, o.y - q}, {o.x, o.y + q}, hair, Role::Primary);
    if (!in_.ok()) { draw_failure(c, s, bounds, in_.v.state, text_px(s)); return; }
    Vec p = at(clamp(in_.value(), -2.0f, 2.0f));
    Vec d[4] = {{p.x, p.y - q}, {p.x + q * 0.7f, p.y}, {p.x, p.y + q}, {p.x - q * 0.7f, p.y}};
    c.polygon(d, 4, Role::Command);
}

// ---- CompassArc ----------------------------------------------------------------------------

void CompassArc::layout(const Style& s, Report& r) {
    common_checks(s, r);
    h_.check(r);
    r.add(Rule::MovingScale);
    float h = max(1.0f, float(bounds.h) - max(5.0f, s.arc(14))), w = float(bounds.w) / 2;
    R_ = max(h * 0.75f, (w * w + h * h) / (2 * h));   // the card runs through the lower corners
    float room = R_ * 0.5236f, need = Canvas::text_width("33", text_px(s)) * 1.3f;
    if (room < need) r.add(Rule::DoesNotFit, room / s.ppa, need / s.ppa);
}
void CompassArc::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), q = max(5.0f, s.arc(14)), hair = max(1.0f, s.arc(3));
    Vec o{bounds.cx(), float(bounds.y) + q + R_};
    c.clip(bounds);
    c.disc(o, R_, Role::Shade);
    if (h_.ok()) {
        float h = h_.value();
        for (int d = 0; d < 360; d += 5) {
            float a = wrap180(float(d) - h);
            if (absf(a) > 95) continue;
            c.line(polar(o, R_ - (d % 10 ? s.minor_len : s.major_len), a), polar(o, R_, a), hair, Role::Primary);
            if (d % 30) continue;
            char t[8];
            format(t, float(d / 10));
            c.text(polar(o, R_ - s.major_len - s.gap - th * 0.7f, a), t, th, Role::Primary);
        }
        if (b_.ok()) {
            float a = b_.value() - h, k = q * 0.6f / R_ * 57.3f;
            Vec p[4] = {polar(o, R_ - hair, a - k), polar(o, R_ + q * 0.7f, a - k), polar(o, R_ + q * 0.7f, a + k), polar(o, R_ - hair, a + k)};
            for (int i = 0; i < 4; ++i) c.line(p[i], p[(i + 1) % 4], hair, Role::Command);
        }
    }
    Vec t[3] = {{o.x, o.y - R_}, {o.x - q * 0.6f, o.y - R_ - q}, {o.x + q * 0.6f, o.y - R_ - q}};
    c.polygon(t, 3, Role::Primary);
    if (!h_.ok()) draw_failure(c, s, bounds, h_.v.state, th);
    c.no_clip();
}

// ---- KeyPanel ---------------------------------------------------------------------------------

void KeyPanel::layout(const Style& s, Report& r) {
    common_checks(s, r);
    for (int i = 0; i < n_; ++i) {
        float w = split_text(nullptr, {0, 0}, k_[i].t, text_px(s), Role::Primary), room = float(cap(k_[i]).w);
        float k = max(w / max(1.0f, room), text_px(s) * text_block(lines_of(k_[i].t)) / max(1.0f, float(cap(k_[i]).h)));
        if (k > 1) r.add(Rule::DoesNotFit, k * 100, 100);
    }
}
void KeyPanel::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s);
    int hair = iround(max(1.0f, s.arc(2)));
    for (int i = 0; i < n_; ++i) {
        const K& k = k_[i];
        Rect b = cap(k);
        float round = corner_radius(b, corner_);
        if (finish_ != Finish::Plain) c.surface(b, round, finish_, k.role == Role::Background ? Role::Key : k.role);
        else if (k.role != Role::Background) c.round_rect(b, round, 0, k.role);
        c.round_rect(b, round, float(hair), Role::Secondary);
        if (lamps_) {
            Rect l{b.x + b.w * 3 / 10, b.y + hair * 2, b.w * 4 / 10, max(2, b.h / 12)};
            if (k.v >= 0 && k.v == cur_) c.fill(l, Role::Primary); else c.frame(l, 1, Role::Secondary);
        }
        split_text(&c, {b.cx(), b.cy() + (lamps_ ? float(b.h) * 0.06f : 0)}, k.t, th, k.role == Role::Background || finish_ == Finish::Key ? Role::Primary : Role::OnAlert, float(b.w - 2 * hair), float(b.h) * (lamps_ ? 0.88f : 1.0f) - 2 * float(hair));
    }
}
bool KeyPanel::touch(Vec p) {
    for (int i = 0; i < n_; ++i) {
        Rect b = cap(k_[i]);
        if (p.x < float(b.x) || p.y < float(b.y) || p.x >= float(b.right()) || p.y >= float(b.bottom())) continue;
        if (k_[i].v >= 0) *target_ = k_[i].v;
        return true;
    }
    return false;
}

}  // namespace rmui
