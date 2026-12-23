// Alerts, indicator lights, soft keys, charts.
#include "rmui/instruments.hpp"

namespace rmui {

// Warning: dark text on a lit field. Caution: framed. Advisory: plain text.
// The three stay distinguishable without colour.
static void alert_cell(Canvas& c, const Style& s, Rect b, const Alert& a, float th, bool phase, Role own = Role::Background, Look look = Look::Level, bool unlit = true) {
    int f = iround(max(1.0f, s.arc(4)));
    if (look == Look::Level) look = a.level == Level::Warning ? Look::Filled : a.level == Level::Caution ? Look::Framed : Look::Plain;
    th = fit_text(th, Canvas::text_width(a.text, th), float(b.w - 2 * f), look == Look::Framed ? float(b.h - 2 * f) * 1.1f : float(b.h));   // the frame itself keeps the letters apart from the neighbours
    if (!a.active) {
        if (!unlit) return;
        if (!s.mono) c.frame(b, 1, Role::Secondary);   // a 1 bit panel has no dim level: dark means off
        if (!s.shape) c.text({b.cx(), b.cy()}, a.text, th, Role::Secondary);
        return;
    }
    Role r = own != Role::Background ? own : a.level == Level::Warning ? Role::Warning : a.level == Level::Caution ? Role::Caution : Role::Advisory;
    if (look == Look::Filled) {
        if (phase) c.fill(b, r); else c.frame(b, f, r);
        c.text({b.cx(), b.cy()}, a.text, th, phase ? Role::OnAlert : r);
        return;
    }
    if (look == Look::Framed && phase) c.frame(b, f, r);
    c.text({b.cx(), b.cy()}, a.text, th, r);
}
static bool flash_phase(uint32_t now, float hz) {  // on-time = off-time, all displays share the clock
    uint64_t mhz = uint64_t(hz * 1000);
    return (uint64_t(now) * mhz) % 1000000u < 500000u;
}
static bool phase_for(const Style& s, uint32_t now, Level l) {
    if (!s.opt->flash_alerts || l == Level::Advisory) return true;
    return flash_phase(now, l == Level::Warning ? s.opt->flash_fast_hz : s.opt->flash_slow_hz);
}
static void check_flash(const Style& s, Report& r) {
    const Options& o = *s.opt;
    if (!o.flash_alerts) return;
    if (o.context != Context::Ground) r.add(Rule::FlashAlert, o.flash_fast_hz, 0);
    if (o.flash_fast_hz < 3 || o.flash_fast_hz > 5) r.add(Rule::FlashRates, o.flash_fast_hz, 5);
    if (o.flash_slow_hz < 1 || o.flash_slow_hz > 2) r.add(Rule::FlashRates, o.flash_slow_hz, 2);
    if (o.flash_fast_hz - o.flash_slow_hz < 2) r.add(Rule::FlashSpacing, o.flash_fast_hz - o.flash_slow_hz, 2);
}
static float widest(const Alerts& a, float th) {
    float w = 0;
    for (int i = 0; i < a.count(); ++i) w = max(w, Canvas::text_width(a[i].text, th));
    return w;
}

static const char* master_text(Level l) { return l == Level::Warning ? "MASTER WARN" : l == Level::Caution ? "MASTER CAUT" : "ADVISORY"; }
const char* MasterLight::words() const { return text_ ? text_ : master_text(level_); }
void MasterLight::layout(const Style& s, Report& r) {
    common_checks(s, r);
    check_flash(s, r);
    float w = Canvas::text_width(words(), text_px(s)) + s.arc(12);
    float h = text_px(s) * text_block(1);
    if (w > float(bounds.w) || h > float(bounds.h)) r.add(Rule::DoesNotFit, max(w / float(bounds.w), h / float(bounds.h)) * 100, 100);
}
void MasterLight::latch(uint32_t now, const Style& s) {
    on_ = a_->master(level_);
    phase_ = phase_for(s, now, level_);
}
void MasterLight::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    Alert a{0, level_, words(), on_, false, 0};
    if (on_ && level_ == Level::Caution && !s.shape && look_ == Look::Level && role_ == Role::Background) {   // master lights are filled in both colours
        c.fill(bounds, Role::Caution);
        c.text({bounds.cx(), bounds.cy()}, a.text, fit_text(text_px(s), Canvas::text_width(a.text, text_px(s)), float(bounds.w), float(bounds.h)), Role::OnAlert);
        return;
    }
    alert_cell(c, s, bounds, a, text_px(s), phase_, role_, look_);
}

void AlertList::layout(const Style& s, Report& r) {
    common_checks(s, r);
    check_flash(s, r);
    th_ = text_px(s);
    rh_ = th_ * 1.6f;
    rows_ = clamp(ifloor(float(bounds.h) / rh_), 1, clamp(most_, 1, kRows));
    float w = widest(*a_, th_) + th_;
    if (w > float(bounds.w)) r.add(Rule::DoesNotFit, w / float(bounds.w) * 100, 100);
}
void AlertList::latch(uint32_t, const Style&) {
    const Alert* p[kRows];
    active_ = a_->active();
    n_ = a_->sorted(p, rows_);
    for (int i = 0; i < n_; ++i) row_[i] = *p[i];
}
void AlertList::draw(Canvas& c, const Style& s) const {
    bool more = active_ > n_;
    for (int i = 0; i < n_; ++i) {
        Rect b{bounds.x, bounds.y + iround(rh_ * float(i)), bounds.w, iround(rh_) - 2};
        if (more && i == n_ - 1 && n_ > 1) {   // never hide the fact that messages are missing
            char t[20] = "+";
            int k = 1 + format(t + 1, float(active_ - n_ + 1));
            const char* m = " MORE";
            for (int j = 0; j < 6; ++j) t[k + j] = m[j];
            c.text({b.cx(), b.cy()}, t, th_, Role::Primary);
        } else {
            alert_cell(c, s, b, row_[i], th_, true);
        }
    }
}

const Alert* AlertPanel::find(int i) const {
    if (!shown_) return i < a_->count() ? &(*a_)[i] : nullptr;
    for (int k = 0; k < a_->count(); ++k) if ((*a_)[k].id == pick_[i].id) return &(*a_)[k];
    return nullptr;
}
const char* AlertPanel::words(int i) const {
    const Alert* a = find(i);
    return shown_ && pick_[i].text ? pick_[i].text : a && a->text ? a->text : "?";
}
float AlertPanel::widest(float th) const {
    float w = shown_ ? 0 : 4 * th;
    for (int i = 0; i < count(); ++i) w = max(w, Canvas::text_width(words(i), th));
    return w;
}
void AlertPanel::layout(const Style& s, Report& r) {
    common_checks(s, r);
    check_flash(s, r);
    int n = max(1, count()), rows = (n + cols_ - 1) / cols_;
    float w = (widest(text_px(s)) + s.arc(12)) * float(cols_), h = text_px(s) * 1.6f * float(rows);
    if (w > float(bounds.w) || h > float(bounds.h)) r.add(Rule::DoesNotFit, max(w / float(bounds.w), h / float(bounds.h)) * 100, 100);
}
void AlertPanel::latch(uint32_t now, const Style& s) {
    n_ = count();
    for (int i = 0; i < n_; ++i) {
        const Alert* a = find(i);
        cell_[i] = a ? *a : Alert{0, Level::Advisory, nullptr, false, false, 0};
        cell_[i].text = words(i);
        // Reuse `acked` as "draw steady": acknowledged alerts stop flashing.
        cell_[i].acked = cell_[i].acked || phase_for(s, now, cell_[i].level);
    }
}
void AlertPanel::draw(Canvas& c, const Style& s) const {
    int rows = max(1, (n_ + cols_ - 1) / cols_);
    float th = text_px(s), f = float(2 * iround(max(1.0f, s.arc(4))));   // the same lettering in all cells, as small as the tightest one needs it
    for (int i = 0; i < n_; ++i) { Rect b = bounds.cell(cols_, rows, i % cols_, i / cols_).inset(2); th = min(th, fit_text(text_px(s), Canvas::text_width(cell_[i].text, text_px(s)), float(b.w) - f, (float(b.h) - f) * 1.1f)); }
    for (int i = 0; i < n_; ++i) alert_cell(c, s, bounds.cell(cols_, rows, i % cols_, i / cols_).inset(2), cell_[i], th, cell_[i].acked, shown_ ? pick_[i].role : Role::Background, look_, unlit_);
}

void IndicatorLight::layout(const Style& s, Report& r) { common_checks(s, r); }
void IndicatorLight::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), r = th * 0.55f;
    Vec o{float(bounds.x) + r + 1, bounds.cy()};
    c.circle(o, r, max(1.0f, s.hair), Role::Primary);
    if (on_) c.disc(o, r - max(1.0f, s.hair), role_);
    if (label) c.text({o.x + r + th * 0.4f, o.y}, label, th, Role::Primary, HAlign::Left);
}

void TextField::layout(const Style& s, Report& r) {
    common_checks(s, r);
    if (seg_ && text_px(s) / s.ppa < 15.9f) r.add(Rule::SegmentSize, text_px(s) / s.ppa, 16);
    if (now() && Canvas::text_width(now(), text_px(s)) > float(bounds.w)) r.add(Rule::DoesNotFit, Canvas::text_width(now(), text_px(s)) / float(bounds.w) * 100, 100);
}
void TextField::draw(Canvas& c, const Style& s) const {
    if (!cur_ || !*cur_ || !c.visible(float(bounds.y), float(bounds.bottom()))) return;
    if (framed_) c.frame(bounds, iround(max(1.0f, s.hair)), role_);
    float x = al_ == HAlign::Left ? float(bounds.x) + 2 : al_ == HAlign::Right ? float(bounds.right()) - 2 : bounds.cx();
    float th = text_px(s);
    th = fit_text(th, Canvas::text_width(cur_, th), float(bounds.w) - (framed_ ? 2 * s.hair + 2 : 0), float(bounds.h) * (framed_ ? 1.0f : 1.2f));   // without a frame the letters may fill the height
    if (seg_) c.segments14({x, bounds.cy()}, cur_, th, role_, al_); else c.text({x, bounds.cy()}, cur_, th, role_, al_);
}

void SoftKeys::layout(const Style& s, Report& r) {
    common_checks(s, r);
    bool v = edge_ == Edge::Left || edge_ == Edge::Right;
    float w = 0;
    for (int i = 0; i < n_; ++i) w = max(w, Canvas::text_width(t_[i], text_px(s)));
    float room = float(v ? bounds.w : bounds.w / max(1, n_)) - s.arc(8);
    if (w > room) r.add(Rule::DoesNotFit, w / max(1.0f, room) * 100, 100);
}
void SoftKeys::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    bool v = edge_ == Edge::Left || edge_ == Edge::Right;
    float full = text_px(s);
    for (int i = 0; i < n_; ++i) {
        float th = fit_text(full, Canvas::text_width(t_[i], full), float(v ? bounds.w : bounds.w / n_) - s.arc(8), float(v ? bounds.h / n_ : bounds.h) * 0.85f);
        Rect b = v ? bounds.cell(1, n_, 0, i) : bounds.cell(n_, 1, i, 0);
        float w = Canvas::text_width(t_[i], th), x = edge_ == Edge::Left ? float(b.x) + s.arc(4) + w / 2 : edge_ == Edge::Right ? float(b.right()) - s.arc(4) - w / 2 : b.cx();
        c.text({x, b.cy()}, t_[i], th, Role::Primary);
        if (i == cur_) c.frame({iround(x - w / 2 - s.arc(4)), iround(b.cy() - th * 0.75f), iround(w + s.arc(8)), iround(th * 1.5f)}, iround(max(1.0f, s.hair)), Role::Primary);
    }
}

// ---- Charts ------------------------------------------------------------------------

static void solve_axis(Scale& sc, float L, float th, const Style& s, Report& r) {
    float st;
    if (sc.step > 0) sc.apply(sc.step);
    else for (int i = 0; sc.candidate(i, st); ++i) {
        if ((sc.hi - sc.lo) / st > 60) continue;
        sc.apply(st);
        float g = L / float(sc.majors());
        if ((g >= s.arc(86) * min(1.0f, s.opt->mark_scale) && g >= th * 1.3f) || st >= sc.hi - sc.lo) break;
    }
    sc.subdivide(L / float(sc.majors()), s);
    sc.check(L / float(sc.majors()), s, r);
}
static void draw_axis(Canvas& c, const Style& s, const Scale& sc, Rect p, float th) {
    for (int i = 0; i <= sc.majors(); ++i) {
        float v = sc.a + sc.major * float(i), y = float(p.bottom()) - sc.fraction(v) * float(p.h);
        char t[20];
        format(t, v, sc.decimals);
        c.line({float(p.x) - s.minor_len, y}, {float(p.x), y}, s.major_w, Role::Primary);
        c.text({float(p.x) - s.minor_len - s.gap, y}, t, th, Role::Primary, HAlign::Right);
    }
    c.line({float(p.x), float(p.y)}, {float(p.x), float(p.bottom())}, s.hair, Role::Primary);
}

void BarChart::layout(const Style& s, Report& r) {
    common_checks(s, r);
    th_ = text_px(s);
    for (int i = 0; i < n_; ++i) in_[i].check(r);
    if (normal_ > 0) { sc_.lo = -absf(sc_.hi); if (2 * normal_ > 0.1f * 2 * sc_.hi + 1e-4f) r.add(Rule::DeviationNormal, normal_ / sc_.hi * 100, 10); }
    int top = bounds.y + iround(th_ * (label ? 2.1f : 0.6f)), bot = bounds.bottom() - iround(th_ * 1.5f);
    plot_ = {bounds.x, top, bounds.w, max(4, bot - top)};
    solve_axis(sc_, float(plot_.h), th_, s, r);
    int left = iround(sc_.widest_label(th_) + s.gap + s.minor_len + 2);
    plot_.x += left; plot_.w -= left;
    float w = 0;
    for (int i = 0; i < n_; ++i) w = max(w, Canvas::text_width(name_[i], th_));
    int cols = stacked_ ? 2 : n_;
    if ((w + th_ * 0.4f) * float(cols) > float(plot_.w)) r.add(Rule::DoesNotFit, (w + th_ * 0.4f) * float(cols) / float(max(1, plot_.w)) * 100, 100);
}
void BarChart::latch(uint32_t now, const Style&) { for (int i = 0; i < n_; ++i) in_[i].latch(now); }
void BarChart::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom())) || !n_) return;
    if (label) c.text({bounds.cx(), float(bounds.y) + th_ * 0.6f}, label, th_, Role::Primary);
    auto Y = [&](float v) { return iround(float(plot_.bottom()) - sc_.fraction(v) * float(plot_.h)); };
    for (int i = 0; i < sc_.zones; ++i) {   // reference levels as lines across the plot
        int y = Y(sc_.zone[i].from <= sc_.a ? sc_.zone[i].to : sc_.zone[i].from);
        c.dashed({float(plot_.x), float(y)}, {float(plot_.right()), float(y)}, s.minor_w, s.arc(12), s.arc(6), sc_.zone[i].role);
    }
    if (normal_ > 0) {
        c.line({float(plot_.x), float(Y(normal_))}, {float(plot_.right()), float(Y(normal_))}, s.hair, Role::Normal);
        c.line({float(plot_.x), float(Y(-normal_))}, {float(plot_.right()), float(Y(-normal_))}, s.hair, Role::Normal);
    }
    draw_axis(c, s, sc_, plot_, th_);
    if (stacked_) {   // least variable part first, at the bottom
        float sum = 0;
        int w = plot_.w * 2 / 5, x = plot_.x + w / 4;
        static const Role fill[3] = {Role::Primary, Role::Secondary, Role::Command};
        for (int i = 0; i < n_; ++i) {
            if (!in_[i].ok()) continue;
            int y0 = Y(sum), y1 = Y(sum + in_[i].value());
            sum += in_[i].value();
            if (s.mono && i % 2) c.frame({x, y1, w, y0 - y1}, 1, Role::Primary); else c.fill({x, y1, w, max(1, y0 - y1 - 1)}, fill[i % 3]);
            c.text({float(x + w) + s.gap * 2, float(y0 + y1) / 2}, name_[i], th_, Role::Primary, HAlign::Left);
        }
        return;
    }
    int z = Y(clamp(0.0f, sc_.a, sc_.b));
    for (int i = 0; i < n_; ++i) {
        Rect col = plot_.cell(n_, 1, i, 0);
        int w = joined_ ? max(3, col.w - 1) : max(3, col.w * 11 / 20), x = iround(col.cx()) - w / 2;    // gap smaller than the bar (NUREG 1.2.4-3)
        c.text({col.cx(), float(bounds.bottom()) - th_ * 0.6f}, name_[i], th_, Role::Primary);
        if (!in_[i].ok()) { draw_failure(c, s, {x, plot_.cell(1, 3, 0, 1).y, w, plot_.h / 3}, in_[i].v.state, th_); continue; }
        int y = Y(in_[i].value());
        Role ro = Role::Primary;
        for (int k = 0; k < sc_.zones; ++k) if (sc_.zone[k].role != Role::Normal && in_[i].value() >= sc_.zone[k].from && in_[i].value() <= sc_.zone[k].to) ro = sc_.zone[k].role;
        if (normal_ > 0 && absf(in_[i].value()) > normal_) ro = Role::Caution;
        c.fill({x, min(y, z), w, max(1, y < z ? z - y : y - z)}, ro);
        if (s.shape && ro == Role::Warning) c.frame({x - 3, plot_.y, w + 6, plot_.h}, 1, ro);
    }
    c.line({float(plot_.x), float(z)}, {float(plot_.right()), float(z)}, s.hair, Role::Primary);
}

void TrendGraph::layout(const Style& s, Report& r) {
    common_checks(s, r);
    in_.check(r);
    th_ = text_px(s);
    int top = bounds.y + iround(th_ * (label ? 2.1f : 0.6f)), bot = bounds.bottom() - iround(th_ * 1.6f);
    plot_ = {bounds.x, top, bounds.w, max(4, bot - top)};
    solve_axis(sc_, float(plot_.h), th_, s, r);
    int left = iround(sc_.widest_label(th_) + s.gap + s.minor_len + 2);
    plot_.x += left; plot_.w -= left + 2;
    if (plot_.w < iround(s.arc(60))) r.add(Rule::DoesNotFit, float(plot_.w) / s.ppa, 60);
}
void TrendGraph::latch(uint32_t now, const Style&) {
    in_.latch(now);
    uint32_t dt = uint32_t(span_ * 1000 / float(kPoints));
    if (count_ && now - last_ < dt) return;
    last_ = now;
    h_[head_] = in_.ok() ? in_.value() : kGap;
    head_ = (head_ + 1) % kPoints;
    if (count_ < kPoints) ++count_;
}
void TrendGraph::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    if (label) c.text({bounds.cx(), float(bounds.y) + th_ * 0.6f}, label, th_, Role::Primary);
    auto Y = [&](float v) { return float(plot_.bottom()) - sc_.fraction(v) * float(plot_.h); };
    for (int i = 1; i <= sc_.majors(); ++i) c.fill({plot_.x, iround(Y(sc_.a + sc_.major * float(i))), s.mono ? 0 : plot_.w, 1}, Role::Secondary);
    draw_axis(c, s, sc_, plot_, th_);
    c.line({float(plot_.x), float(plot_.bottom())}, {float(plot_.right()), float(plot_.bottom())}, s.hair, Role::Primary);
    float dx = float(plot_.w) / float(kPoints - 1);
    for (int i = 0; i + 1 < count_; ++i) {
        float a = h_[(head_ - count_ + i + kPoints) % kPoints], b = h_[(head_ - count_ + i + 1 + kPoints) % kPoints];
        if (a == kGap || b == kGap) continue;       // gaps stay visible
        float x = float(plot_.right()) - dx * float(count_ - 1 - i);
        if (filled_) {
            Vec q[4] = {{x, Y(a)}, {x + dx, Y(b)}, {x + dx, float(plot_.bottom())}, {x, float(plot_.bottom())}};
            if (!s.mono) c.polygon(q, 4, Role::Secondary);
        }
        c.line({x, Y(a)}, {x + dx, Y(b)}, max(1.0f, s.minor_w), Role::Primary);
    }
    if (has_limit_) c.dashed({float(plot_.x), Y(limit_)}, {float(plot_.right()), Y(limit_)}, s.major_w, s.arc(14), s.arc(7), Role::Warning);
    char t[24];
    int k = format(t, -span_);
    t[k] = ' '; t[k + 1] = 'S'; t[k + 2] = 0;
    float y = float(bounds.bottom()) - th_ * 0.6f;
    c.text({float(plot_.x), y}, t, th_, Role::Primary, HAlign::Left);
    c.text({float(plot_.right()), y}, "NOW", th_, Role::Primary, HAlign::Right);
    if (!in_.ok()) draw_failure(c, s, plot_, in_.v.state, th_);
}

void ScatterPlot::layout(const Style& s, Report& r) {
    common_checks(s, r);
    x_.check(r); y_.check(r);
    th_ = text_px(s);
    int top = bounds.y + iround(th_ * (label ? 2.1f : 0.6f)), bot = bounds.bottom() - iround(th_ * 1.6f + s.minor_len);
    plot_ = {bounds.x, top, bounds.w, max(4, bot - top)};
    solve_axis(sy_, float(plot_.h), th_, s, r);
    int left = iround(sy_.widest_label(th_) + s.gap + s.minor_len + 2);
    plot_.x += left; plot_.w = max(4, plot_.w - left - iround(th_ * 1.5f));
    solve_axis(sx_, float(plot_.w), sx_.widest_label(th_) + th_ * 0.5f, s, r);
}
void ScatterPlot::latch(uint32_t now, const Style&) {
    x_.latch(now); y_.latch(now);
    if (!x_.ok() || !y_.ok() || (count_ && now - last_ < uint32_t(period_ * 1000))) return;
    last_ = now;
    p_[head_] = {x_.value(), y_.value()};
    head_ = (head_ + 1) % kPoints;
    if (count_ < kPoints) ++count_;
}
void ScatterPlot::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    if (label) c.text({bounds.cx(), float(bounds.y) + th_ * 0.6f}, label, th_, Role::Primary);
    draw_axis(c, s, sy_, plot_, th_);
    float yb = float(plot_.bottom()), dot = max(1.0f, s.arc(3));
    c.line({float(plot_.x), yb}, {float(plot_.right()), yb}, s.hair, Role::Primary);
    for (int i = 0; i <= sx_.majors(); ++i) {
        float v = sx_.a + sx_.major * float(i), x = float(plot_.x) + sx_.fraction(v) * float(plot_.w);
        char t[20];
        format(t, v, sx_.decimals);
        c.line({x, yb}, {x, yb + s.minor_len}, s.major_w, Role::Primary);
        c.text({x, yb + s.minor_len + s.gap + th_ * 0.5f}, t, th_, Role::Primary);
    }
    auto at = [&](Vec v) { return Vec{float(plot_.x) + sx_.fraction(v.x) * float(plot_.w), yb - sy_.fraction(v.y) * float(plot_.h)}; };
    for (int i = 0; i < count_; ++i) c.disc(at(p_[i]), dot, Role::Secondary);
    if (x_.ok() && y_.ok()) c.disc(at({x_.value(), y_.value()}), dot * 1.8f, Role::Primary);
    else draw_failure(c, s, plot_, x_.ok() ? y_.v.state : x_.v.state, th_);
}

void PieChart::layout(const Style& s, Report& r) {
    common_checks(s, r);
    if (float(min(bounds.w, bounds.h)) < text_px(s) * 5) r.add(Rule::DoesNotFit, float(min(bounds.w, bounds.h)) / s.ppa, text_px(s) * 5 / s.ppa);
}
void PieChart::latch(uint32_t now, const Style&) { for (int i = 0; i < n_; ++i) in_[i].latch(now); }
void PieChart::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), sum = 0;
    if (label) c.text({bounds.cx(), float(bounds.y) + th * 0.6f}, label, th, Role::Primary);
    for (int i = 0; i < n_; ++i) {
        if (!in_[i].ok()) { draw_failure(c, s, bounds, in_[i].v.state, th); return; }
        sum += max(0.0f, in_[i].value());
    }
    if (sum <= 0) return;
    float top = label ? th * 1.5f : 0, R = min(float(bounds.h) - top, float(bounds.w) * 0.5f) / 2 - 2;
    Vec o{float(bounds.x) + R + 2, float(bounds.y) + top + (float(bounds.h) - top) / 2};
    static const Role fill[5] = {Role::Primary, Role::Secondary, Role::Command, Role::Normal, Role::Advisory};
    float a = 0;
    for (int i = 0; i < n_; ++i) {
        float e = a + max(0.0f, in_[i].value()) / sum * 360;
        if (!s.shape) c.ring(o, 0, R, a, e, fill[i % 5]);
        c.line(o, polar(o, R, a), max(1.0f, s.major_w), s.shape ? Role::Primary : Role::Background);
        Vec m = polar(o, R * 0.62f, (a + e) / 2);
        char t[4] = {char('1' + i), 0};
        c.text(m, t, th, s.shape ? Role::Primary : i == 1 ? Role::Primary : Role::OnAlert);
        a = e;
        float y = o.y + (float(i) - float(n_ - 1) / 2) * th * 1.6f, x = o.x + R + th * 0.7f;
        char q[32];
        int k = 0;
        q[k++] = char('1' + i); q[k++] = ' ';
        for (const char* p = name_[i]; *p && k < 18; ++p) q[k++] = *p;
        q[k++] = ' ';
        Digits d;
        d.shown = d.live = in_[i].value() / sum * 100;
        if (s.roll == Roll::Smooth) {
            float gap = th * 0.15f;
            Number f;
            f.room = 0.78f;
            q[k] = 0;
            c.text({x, y}, q, th, Role::Primary, HAlign::Left);
            x += Canvas::text_width(q, th) + gap;
            x += draw_number(c, s, {x, y}, d, th, Role::Primary, HAlign::Left, f) + gap;
            c.text({x, y}, "%", th, Role::Primary, HAlign::Left);
        } else {
            k += format(q + k, d.shown);
            q[k++] = '%'; q[k] = 0;
            c.text({x, y}, q, th, Role::Primary, HAlign::Left);
        }
    }
    c.circle(o, R, s.hair, Role::Primary);
}

void PolarProfile::layout(const Style& s, Report& r) {
    common_checks(s, r);
    float w = 0;
    for (int i = 0; i < n_; ++i) { w = max(w, Canvas::text_width(name_[i], text_px(s))); in_[i].check(r); }
    r_ = min(float(bounds.w) / 2 - w - s.gap, float(bounds.h) / 2 - text_px(s) * 1.3f);
    if (r_ < s.arc(40)) r.add(Rule::DoesNotFit, r_ / s.ppa, 40);
}
void PolarProfile::latch(uint32_t now, const Style&) { for (int i = 0; i < n_; ++i) in_[i].latch(now); }
void PolarProfile::draw(Canvas& c, const Style& s) const {
    if (n_ < 3 || !c.visible(float(bounds.y), float(bounds.bottom()))) return;
    Vec o{bounds.cx(), bounds.cy()};
    float th = text_px(s), half = r_ * 0.6f, st = 360.0f / float(n_);
    auto R = [&](int i) { return clamp(in_[i].value() / norm_[i], 0.0f, 1.6f) * half; };
    for (int i = 0; i < n_; ++i) {
        float a = st * float(i), b = a + st;
        int j = (i + 1) % n_;
        c.line(o, polar(o, r_, a), s.hair, Role::Secondary);
        c.dashed(polar(o, half, a), polar(o, half, b), s.hair, s.arc(6), s.arc(4), Role::Normal);     // reference figure
        if (in_[i].ok() && in_[j].ok()) c.line(polar(o, R(i), a), polar(o, R(j), b), s.major_w * 1.4f, Role::Primary);
        float e = Canvas::text_width(name_[i], th) / 2 * absf(sin_deg(a)) + th / 2 * absf(cos_deg(a));
        c.text(polar(o, r_ + s.gap + e, a), in_[i].ok() ? name_[i] : "FAIL", th, in_[i].ok() ? Role::Primary : Role::Warning);
    }
}

}  // namespace rmui
