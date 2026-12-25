// Dials, linear scales, tapes, counter-pointers, readouts.
#include "rmui/instruments.hpp"

namespace rmui {

// ---- shared helpers ---------------------------------------------------------

void Instrument::common_checks(const Style& s, Report& r) const {
    float limit = text_arcmin_min(s.opt->context), got = text_px(s) / s.ppa;
    if (got < limit * 0.99f) r.add(Rule::TextHeight, got, limit);
    if (bounds.w < 8 || bounds.h < 8) r.add(Rule::DoesNotFit, float(min(bounds.w, bounds.h)), 8);
}
void Input::check(Report& r) const {
    if (s && s->bound()) r.add(Rule::DataAge);
}
void Digits::update(const Sample& v, uint32_t now, float hz) {
    if (!v.ok()) { init = false; return; }
    live = v.value;
    if (!init) { shown = before = v.value; t = now; way = 1; init = true; }
    else if (hz <= 0 ? ifloor(v.value) != ifloor(shown) : now - t >= uint32_t(1000.0f / hz + 0.5f)) { before = shown; shown = v.value; t = now; }
    float x = min(1.0f, float(now - t) / 200);
    way = x * x * (3 - 2 * x);
}
static int number_text(char* t, float v, const Number& f) {
    if (f.clock) {
        int q = ifloor(clamp(v, 0.0f, 359999.0f)), a[3] = {q / 3600, q / 60 % 60, q % 60};
        for (int k = 0; k < 3; ++k) { t[k * 3] = char('0' + a[k] / 10); t[k * 3 + 1] = char('0' + a[k] % 10); t[k * 3 + 2] = k < 2 ? ':' : char(0); }
        return 8;
    }
    if (f.wrap) { int d = iround(v) % 360; return format(t, float(d <= 0 ? d + 360 : d)); }   // north reads 360 (AC 25-11B 5.7.2.3)
    int k = f.plus && v > 0 ? 1 : 0;
    t[0] = '+';
    return k + format(t + k, v, f.dec, f.thousands);
}
#ifdef RMUI_TRACE_NUMBERS
void trace_number(Rect r, Canvas& c);   // tests/collide.cpp
#endif
float draw_number(Canvas& c, const Style& s, Vec pos, const Digits& d, float th, Role role, HAlign al, Number f) {
    float p = 1, st = float(max(1, f.step));
    for (int i = 0; i < f.dec; ++i) p *= 10;
    float x = d.live * p / st;
    bool snap = s.roll == Roll::Snap && d.way < 1, down = f.wrap ? wrap180(d.shown - d.before) < 0 : d.shown < d.before;
    if ((s.roll != Roll::Smooth && !snap) || !(absf(x) < 8e6f)) {
        char t[24];
        number_text(t, d.shown, f);
        c.text(pos, t, th, role, al);
        return Canvas::text_width(t, th);
    }
    // 0.85 hides the neighbours while the drum rests: without a frame their edges would look like dirt.
    // Never beyond the upper edge of the display.
    f.room = clamp(pos.y / th, 0.5f, min(f.room, 0.85f));
    // Four consecutive numbers, right-aligned. The last drum always turns and shows its neighbours; a higher
    // one turns only while its character differs between the two numbers in the middle, i.e. during the
    // carry. The same rule covers the sign, commas, 23:59:59 and the step from 360 to 1.
    int lo = ifloor(x), tail = f.step >= 10 ? 2 : 1, n[4];
    float up = snap ? (down ? 1 - d.way : d.way) : x - float(lo), w[2];
    char t[4][24];
    if (snap) tail = 1;
    for (int k = 0; k < 4; ++k) {
        n[k] = number_text(t[k], snap ? ((k == 1) == down ? d.shown : d.before) : float(lo + k - 1) * st / p, f);   // snap: from the old to the new number
        if (n[k] < tail) { t[k][1] = t[k][0]; t[k][0] = '0'; t[k][2] = 0; n[k] = 2; }
    }
    for (int k = 0; k < 2; ++k) w[k] = Canvas::text_width(t[k + 1], th);
    float width = w[0] + (w[1] - w[0]) * up, gap = Canvas::text_width("00", th) - 2 * Canvas::text_width("0", th);
    float xr = al == HAlign::Right ? pos.x : al == HAlign::Left ? pos.x + width : pos.x + width / 2;
    if (!c.visible(pos.y - th * f.room, pos.y + th * f.room)) return width;
    Canvas::Clip old = c.clip_state();
    for (int i = 0; i < max(n[1], n[2]); ) {
        bool last = i == 0;
        int m = last ? tail : 1;
        char q[4][3];
        for (int k = 0; k < 4; ++k) {
            int from = n[k] - i - m;
            for (int j = 0; j < m; ++j) q[k][j] = from + j >= 0 ? t[k][from + j] : char(0);
            q[k][m] = 0;
        }
        float wa = Canvas::text_width(q[1], th), wb = Canvas::text_width(q[2], th), cell = !q[1][0] ? wb : !q[2][0] ? wa : wa + (wb - wa) * up;
        float xc = xr - cell / 2, h = th * (last ? f.room : min(f.room, 0.8f));
        Rect window{iround(xc - cell), iround(pos.y - h), iround(2 * cell), iround(2 * h)};
#ifdef RMUI_TRACE_NUMBERS
        trace_number({iround(xc - cell / 2), window.y, iround(cell), window.h}, c);
        xr -= cell + gap; i += m;
        continue;
#endif
        c.clip_more(window);
        bool turns = (last && !snap) || q[1][0] != q[2][0], all = last && !snap;
        for (int k = all ? 0 : 1; k < (all ? 4 : 3); ++k) {
            if (!turns && k == 2) break;
            if (k == 0 && lo == 0) continue;            // nothing below zero
            float off = turns ? (up - float(k - 1)) * 36 : 0;
            if (absf(off) < 80) c.text({xc, pos.y + sin_deg(off) * th * 2.25f}, q[k], th * cos_deg(off), role);
        }
        c.clip_state(old);
        xr -= cell + gap;
        i += m;
    }
    return width;
}
// ---- moved digits ----------------------------------------------------------------

Rect DigitShift::apply(Vec p, float w, float h, int border, Rect room, float& k) const {
    k = max(0.05f, 1 + size / 100);
    k = min(k, min(float(room.w - 2 * border) / max(1.0f, w), float(room.h - 2 * border) / max(1.0f, h)));
    k = max(k, 0.01f);
    int W = iround(w * k) + 2 * border, H = iround(h * k) + 2 * border;
    return {clamp(iround(p.x + float(room.w) * x / 100 - float(W) / 2), room.x, max(room.x, room.right() - W)),
            clamp(iround(p.y + float(room.h) * y / 100 - float(H) / 2), room.y, max(room.y, room.bottom() - H)), W, H};
}
void DigitShift::check(const Style& s, Report& r, float text_px) const {
    if (size == 0 || hidden()) return;
    float k = 1 + size / 100, limit = text_arcmin_min(s.opt->context), got = text_px * k / s.ppa, ratio = k < 1 ? 1 / k : k;
    if (k < 1 && got < limit * 0.99f) r.add(Rule::TextHeight, got, limit);
    if (ratio < 1.45f) r.add(Rule::SizeRatio, ratio * 100, 150);
}
Vec dodge(Rect b, Vec p, float hw, float hh, float gap, Rect room) {
    if (!covers(b, p, hw, hh)) return p;
    const Vec to[4] = {{float(b.x) - gap - hw, p.y}, {float(b.right()) + gap + hw, p.y}, {p.x, float(b.y) - gap - hh}, {p.x, float(b.bottom()) + gap + hh}};
    Vec best = p;
    float way = 1e9f;
    for (Vec q : to) {
        float d = absf(q.x - p.x) + absf(q.y - p.y);
        if (d < way && q.x - hw >= float(room.x) && q.x + hw <= float(room.right()) && q.y - hh >= float(room.y) && q.y + hh <= float(room.bottom())) { best = q; way = d; }
    }
    return best;   // no free place: where it was, partly covered
}
void draw_window(Canvas& c, const Style& s, Rect b, bool framed) {
    if (solid_digits(s)) c.fill(b, Role::Background);
    if (framed) c.frame(b, iround(max(1.0f, s.hair)), s.mono ? Role::Primary : Role::Secondary);   // 1 bit has no dim level
}

// ---- Drum -----------------------------------------------------------------------

static int32_t floor_div(int32_t a, int32_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
void Drum::update(const Sample& v, uint32_t now, float hz) {
    if (!v.ok()) { init_ = false; return; }
    float k = 1;
    for (int i = 0; i < dec_; ++i) k *= 10;
    v_ = clamp(v.value * k, -9999999.0f, 9999999.0f);
    int32_t want = iround(absf(v_) / float(step_)) * step_;
    if (v_ < 0) want = -want;
    if (!init_) { init_ = true; from_ = to_ = want; t_ = now - 100000; }
    if (want != to_ && now - t_ >= uint32_t(1000 / clamp(hz, 0.2f, 2.0f))) { from_ = to_; to_ = want; t_ = now; }
    float x = jump_ ? 1.0f : min(1.0f, float(now - t_) / 200);
    f_ = x * x * (3 - 2 * x);   // starts and stops softly
}
void Drum::check(const Style&, Report& r) const {
    if (k_ != 1 && k_ < 1.45f) r.add(k_ < 1 ? Rule::TextHeight : Rule::SizeRatio, k_ * 100, k_ < 1 ? 100.0f : 150.0f);
}
float Drum::width(float th) const { return th * k_ * (0.9f * float(places_ + dec_) + (dec_ ? 0.3f : 0)); }

void Drum::draw(Canvas& c, const Style& s, float right, float yc, float th, Role role, Rect lim, bool solid) const {
    if (!init_ || !c.visible(yc - th * k_ * 1.3f, yc + th * k_ * 1.3f)) return;
    float wide = width(th), high = height(th);
    th *= k_;
    float cw = th * 0.9f, x = right;
    int32_t p = 1, unit = 1;
    for (int i = 0; i < dec_; ++i) unit *= 10;
    bool neg = runs() ? v_ < 0 : (f_ < 0.5f ? from_ : to_) < 0;
    float mag = absf(v_);
    int32_t a0 = from_ < 0 ? -from_ : from_, b0 = to_ < 0 ? -to_ : to_;
    int line = iround(max(1.0f, s.hair));
    auto cut = [&](Rect r) {
        int x0 = max(r.x, lim.x), y0 = max(r.y, lim.y), x1 = min(r.right(), lim.right()), y1 = min(r.bottom(), lim.bottom());
        return Rect{x0, y0, max(0, x1 - x0), max(0, y1 - y0)};
    };
    auto window = [&](float x0, float x1, float h) { return Rect{iround(x0), iround(yc - h / 2), iround(x1) - iround(x0), iround(h)}; };
    float tailw = cw * float(tail()), lead = right;
    Rect low = window(right - tailw, right, high), all = window(right - wide, right, th * 1.6f);
    if (glass_ && solid) {
        c.clip(cut(all)); c.fill(all, Role::Background);
        c.clip(cut(low)); c.fill(low, Role::Background);
    }
    int digits = places_ + dec_;
    for (int i = 0; i < digits; ) {
        bool last = i == 0;
        int nd = last ? min(tail(), digits) : 1;
        int32_t st = last ? step_ : p, mod = last ? (nd == 2 ? 100 : 10) / max<int32_t>(1, min<int32_t>(step_, nd == 2 ? 50 : 10)) : 10;
        int32_t blank = 0;   // numbers up to this one are blank on the higher drums
        float pos;   // number on this drum counted without wrapping; its fraction is the roll
        if (runs()) {
            float q = mag / float(st), whole = float(ifloor(q));
            pos = last ? q : whole + max(0.0f, (mag - whole * float(st) - float(st - step_)) / float(step_));
        } else {
            int32_t A = floor_div(a0, st), B = floor_div(b0, st), d = (B - A) % mod;
            if (b0 > a0 && d < 0) d += mod;
            if (b0 < a0 && d > 0) d -= mod;
            pos = float(B) - float(d) * (1 - f_);
            if (A == 0 && d > 0) blank = B - d;
        }
        float w = cw * float(nd), x0 = x - w;
        Rect r = window(x0, x, last ? high : th * 1.6f);
        if (!glass_) { r.w -= 1; c.clip(cut(r)); if (solid) c.fill(r, Role::Background); }
        Rect in = glass_ ? Rect{r.x, r.y + line, r.w, r.h - 2 * line} : r;
        c.clip(cut(in));
        int32_t base = ifloor(pos);
        for (int k = -1; k <= 2; ++k) {
            int32_t n = base + k;
            if (n < 0 || (n <= blank && p > unit)) continue;   // blank instead of leading zeros (Fig. 10 f; 1472H 5.17.18.10.6)
            float off = (pos - float(n)) * (nd == 2 ? 24.0f : 36.0f);
            if (absf(off) > 80) continue;
            // Perspective of a drum; flat on electronic displays.
            float y = glass_ ? (pos - float(n)) * th * 1.35f : sin_deg(off) * th * (nd == 2 ? 3.2f : 2.25f), h = glass_ ? th : th * cos_deg(off);
            int32_t g = (n % mod) * (last ? step_ : 1);
            char t[3] = {char('0' + g % 10), 0, 0};
            if (nd == 2) { t[0] = char('0' + g / 10 % 10); t[1] = char('0' + g % 10); }
            c.text({(x0 + x) / 2, yc + y}, t, h, role);
        }
        if (pos >= float(blank) + 0.5f || p <= unit) lead = x0;
        if (!glass_ && !bare_) { c.clip(cut(r)); c.frame(r, line, Role::Secondary); }
        x = x0;
        i += nd;
        for (int k = 0; k < nd; ++k) p *= 10;
        if (dec_ && i == dec_) { x -= th * 0.3f; c.clip(lim); c.text({x + th * 0.15f, yc}, ".", th, role); }
    }
    c.clip(lim);
    if (neg) c.text({lead - th * 0.25f, yc}, "-", th, role, HAlign::Center);
    if (glass_ && !bare_) {   // one outline around both window heights
        c.frame(all, line, Role::Primary);
        if (low.h > all.h && !solid) {   // the same outline without wiping out the line between the windows
            int top = all.y + line - low.y;
            c.fill({low.x, low.y, low.w, line}, Role::Primary);
            c.fill({low.x, low.bottom() - line, low.w, line}, Role::Primary);
            c.fill({low.right() - line, low.y, line, low.h}, Role::Primary);
            c.fill({low.x, low.y, line, top}, Role::Primary);
            c.fill({low.x, all.bottom() - line, line, low.bottom() - all.bottom() + line}, Role::Primary);
        } else if (low.h > all.h) {
            c.fill({low.x, all.y, line, all.h}, Role::Primary);
            c.frame(low, line, Role::Primary);
            c.fill({low.x, all.y + line, line, all.h - 2 * line}, Role::Background);
        }
    }
    c.no_clip();
}

static void check_hz(const Style& s, Report& r, bool gross) {
    if (gross) {
        if (s.opt->gross_hz < 3 || s.opt->gross_hz > 4) r.add(Rule::GrossRate, s.opt->gross_hz, 4);
    } else if (s.opt->digit_hz > 1.001f) {
        r.add(Rule::DigitRate, s.opt->digit_hz, 1);
    }
}
void check_digit_rate(const Style& s, Report& r, bool gross) {
    if (s.roll == Roll::Off) check_hz(s, r, gross);
    else if (!gross && s.roll == Roll::Smooth) r.add(Rule::DigitRate, s.opt->target_fps, 1);   // moves with every picture: fine beside a pointer or tape, not for exact reading
}
static bool feet(const char* unit) { return unit[0] == 'F' && (unit[1] == 'T' || unit[1] == 'P'); }   // FT, FPM; any other unit is the user's own
// Rolling altitudes count in steps of 20 ft, as on an altimeter; single feet would only blur.
static int coarse(const char* unit, float span) { return unit[0] == 'F' && unit[1] == 'T' && span >= 400 ? 20 : 1; }
float widest_number(float lo, float hi, const Digits& d, int dec, bool thousands, float th) {
    float w = 0, v[4] = {lo, hi, d.init ? d.shown : hi, d.init ? d.live : hi};   // rolling digits show the live value
    for (float x : v) {
        char t[24];
        format(t, x, dec, thousands);
        for (char* c = t; *c; ++c) if (*c >= '1' && *c <= '9') *c = '0';   // all digits as wide as the widest
        w = max(w, Canvas::text_width(t, th));
    }
    return w;
}
static const char* state_text(State st) {
    return st == State::NoData ? "NO DATA" : st == State::Stale ? "OLD" : "FAIL";
}
void draw_failure(Canvas& c, const Style& s, Rect r, State st, float th) {
    const char* t = state_text(st);
    float w = Canvas::text_width(t, th) + th;
    if (w > float(r.w)) {  // no room for the word: crossed out field
        c.line({float(r.x), float(r.y)}, {float(r.right()), float(r.bottom())}, s.major_w, Role::Warning);
        c.line({float(r.right()), float(r.y)}, {float(r.x), float(r.bottom())}, s.major_w, Role::Warning);
        return;
    }
    Rect b{iround(r.cx() - w / 2), iround(r.cy() - th * 0.8f), iround(w), iround(th * 1.6f)};
    c.fill(b, Role::Warning);
    c.text({r.cx(), b.cy()}, t, th, Role::OnAlert);
}
// Zones by shape after 1472H Fig. 28: danger serrated, caution hatched, normal a plain thin band.
void draw_zone_shape(Canvas& c, Vec o, float r, float w, float d0, float d1, Role role) {
    if (role == Role::Normal) { c.ring(o, r, r + max(1.0f, w * 0.35f), d0, d1, role); return; }
    float step = clamp(w / max(r, 1.0f) * 57.3f * 1.1f, 1.5f, 20.0f);
    int n = max(1, iround((d1 - d0) / step));
    step = (d1 - d0) / float(n);
    for (int i = 0; i < n; ++i) {
        float a = d0 + step * float(i);
        if (role == Role::Warning) {
            Vec p[3] = {polar(o, r + w, a), polar(o, r + w, a + step), polar(o, r, a + step / 2)};
            c.polygon(p, 3, role);
        } else {
            Vec p[4] = {polar(o, r + w, a + step * 0.5f), polar(o, r + w, a + step), polar(o, r, a + step * 0.5f), polar(o, r, a)};
            c.polygon(p, 4, role);
        }
    }
}
static void straight_zone(Canvas& c, const Style& s, Rect r, bool vert, Role role) {
    if (!s.shape) { c.fill(r, role); return; }
    if (role == Role::Normal) {
        if (vert) c.fill({r.x, r.y, max(1, r.w / 3), r.h}, role); else c.fill({r.x, r.bottom() - max(1, r.h / 3), r.w, max(1, r.h / 3)}, role);
        return;
    }
    float w = float(max(3, vert ? r.w : r.h)), len = float(vert ? r.h : r.w);
    int n = max(1, iround(len / w));
    float st = len / float(n), x = float(r.x), y = float(r.y);
    for (int i = 0; i < n; ++i) {
        float a = st * float(i), b = a + st, m = a + st / 2;
        Vec p[4];
        if (role == Role::Warning) {
            if (vert) { p[0] = {x, y + a}; p[1] = {x, y + b}; p[2] = {x + w, y + m}; }
            else { p[0] = {x + a, y}; p[1] = {x + b, y}; p[2] = {x + m, y + w}; }
            c.polygon(p, 3, role);
        } else {
            if (vert) { p[0] = {x, y + a}; p[1] = {x, y + m}; p[2] = {x + w, y + b}; p[3] = {x + w, y + m}; }
            else { p[0] = {x + a, y}; p[1] = {x + m, y}; p[2] = {x + b, y + w}; p[3] = {x + m, y + w}; }
            c.polygon(p, 4, role);
        }
    }
}
static float label_extent(const char* t, float th, float deg) {
    return Canvas::text_width(t, th) / 2 * absf(sin_deg(deg)) + th / 2 * absf(cos_deg(deg));
}

// ---- Dial ---------------------------------------------------------------------

float Dial::angle(float v) const {
    switch (kind_) {
        case Kind::Turns: return v / turn_ * 360;
        case Kind::Azimuth: return v;
        case Kind::Card: return v - in_.value();
        case Kind::PlusMinus: {
            float m = max(absf(sc_.a), absf(sc_.b));
            return (zero_ == Clock::Nine ? 270.0f : 0.0f) + clamp(v / m, -1.0f, 1.0f) * 150;
        }
        default: return d0_ + sc_.fraction(v) * (d1_ - d0_);
    }
}

// Largest radius of the mark base circle for which every numeral stays inside the instrument.
float Dial::mark_radius(float th, float step, bool inside) const {
    (void)step;
    if (inside) return R_;
    float rm = R_;
    for (int i = 0; i <= sc_.majors(); ++i) {
        char t[20];
        float v = sc_.a + sc_.major * float(i);
        format(t, kind_ == Kind::Turns ? float(i % 10) : v, sc_.decimals);
        rm = min(rm, R_ - 2 * label_extent(t, th, kind_ == Kind::Card ? 45 : angle(v)));
    }
    return rm;
}

void Dial::layout(const Style& s, Report& r) {
    common_checks(s, r);
    in_.check(r); in2_.check(r);
    drum_.follow(s);
    if (readout_ && !has_drum_) check_digit_rate(s, r, true);
    float th = text_px(s);
    if (kind_ == Kind::Arc) {
        if (!custom_) { d0_ = 300; d1_ = 420; }
        float below = (label || readout_) ? th * 1.5f : 0;
        R_ = min(float(bounds.w) / 2 / 0.95f, (float(bounds.h) - below) / 0.72f) - 1;
        c_ = {bounds.cx(), float(bounds.y) + (float(bounds.h) - below - R_ * 0.72f) / 2 + R_};
    } else {
        R_ = float(min(bounds.w, bounds.h)) / 2 - 1;
        c_ = {bounds.cx(), bounds.cy()};
    }
    if (custom_ && kind_ == Kind::Part) {
        float a = wrap360(d0_), b = wrap360(d1_);
        if (a < 225 || a > 300 || b < 60 || b > 135 || absf(360 - a - b) > 1) r.add(Rule::DialSweep, a, 225);
        if (d1_ - d0_ > 350) r.add(Rule::DialBreak, 360 - (d1_ - d0_), 10);
    }
    if (kind_ == Kind::Card) r.add(Rule::MovingScale);

    auto fit = [&](bool inside) {  // sets the scale; returns the spacing of the major marks
        float sweep = kind_ == Kind::PlusMinus ? 0 : cyclic() ? 360 : d1_ - d0_;
        auto geometry = [&]() {
            float rm = mark_radius(th, sc_.major, inside);
            rm_ = inside ? R_ - s.major_len : rm - s.gap - s.major_len;
            float base = inside ? R_ : max(rm_, 1.0f);
            float sw = sweep;
            if (kind_ == Kind::PlusMinus) sw = angle(sc_.b) - angle(sc_.a);
            return base * sw * 0.0174533f / float(max(1, sc_.majors()));
        };
        if (kind_ == Kind::Turns) { sc_.lo = 0; sc_.hi = turn_; sc_.apply(turn_ / 10); sc_.decimals = 0; return geometry(); }
        if (kind_ == Kind::Azimuth || kind_ == Kind::Card) {
            sc_.lo = 0; sc_.hi = 360; sc_.angular = true; sc_.apply(30);
            float g = geometry();
            float at_text = g * (inside ? (R_ - s.major_len - th) / R_ : (R_ - th * 0.6f) / max(1.0f, rm_));
            if (at_text < 0.9f * Canvas::text_width("330", th) + s.gap) { sc_.apply(90); g = geometry(); }
            return g;
        }
        if (sc_.step > 0) { sc_.apply(sc_.step); return geometry(); }
        float need = s.arc(86) * min(1.0f, s.opt->mark_scale), st, g = 0;
        for (int i = 0; sc_.candidate(i, st); ++i) {
            if ((sc_.hi - sc_.lo) / st > 60) continue;
            sc_.apply(st);
            g = geometry();
            float at_text = inside ? g * max(0.1f, (R_ - s.major_len - th) / R_) : g * (R_ - th / 2) / max(1.0f, rm_);
            float half = sc_.widest_label(th) * (inside ? 1.0f : 0.75f) + th * 0.35f;
            if (rm_ > 4 && g >= need && at_text >= half) break;
            if (st >= sc_.hi - sc_.lo) break;
        }
        return g;
    };
    inside_ = inside_pref_;
    float g = fit(inside_);
    if (!inside_ && !inside_pref_ && (rm_ < R_ * 0.3f || rm_ < th) && kind_ != Kind::Arc) {
        inside_ = true;  // no room outside: numerals inside the scale (1472H 5.2.4.8.2.2)
        g = fit(true);
    }
    if (kind_ == Kind::Azimuth || kind_ == Kind::Card) {
        float pitch = max(s.arc(9) * min(1.0f, s.opt->mark_scale), s.minor_w + 2);
        bool q = sc_.major > 80;
        if (q) r.add(Rule::HeadingNumerals, 90, 30);
        sc_.sub = q ? 9 : g / 6 >= pitch ? 6 : g / 3 >= pitch ? 3 : 1;
    } else if (kind_ == Kind::Turns) {
        sc_.sub = g / 5 >= s.arc(9) * min(1.0f, s.opt->mark_scale) ? 5 : g / 2 >= s.arc(9) * min(1.0f, s.opt->mark_scale) ? 2 : 1;
        if (sc_.minor > 0) sc_.sub = sc_.minor;
    } else {
        sc_.subdivide(g, s);
    }
    settle_zones(sc_.zone, sc_.zones, sc_.a, sc_.b);
    sc_.check(g, s, r);
    // Numerals inside: the pointer ends before them so that it never covers one (1472H Fig. 27).
    sweep_ = inside_ ? R_ - s.major_len - 2 * s.gap - max(sc_.widest_label(th), th) : rm_;
    if (has_drum_) drum_.check(s, r);
    if (readout_) shift_.check(s, r, th);
    if (has_drum_ && drum_.width(th) > sweep_ * 1.7f) r.add(Rule::DoesNotFit, drum_.width(th) / s.ppa, sweep_ * 1.7f / s.ppa);
    if (rm_ < s.major_len * 0.8f || sweep_ < th * 0.8f) r.add(Rule::DoesNotFit, rm_ / s.ppa, th / s.ppa);
}

void Dial::latch(uint32_t now, const Style& s) {
    in_.latch(now); in2_.latch(now); bug_.latch(now);
    if (extremes_ && in_.ok()) { lowest_ = min(lowest_, in_.value()); highest_ = max(highest_, in_.value()); }
    if (has_drum_) drum_.update(in_.v, now, 2);
    digits_.update(in_.v, now, s.hz(true));
}

// Tapered tip of 40 degrees, flat end as wide as a minor mark (1472H 5.2.4.8.8), body after MS33585.
void Dial::pointer(Canvas& c, const Style& s, float deg, float tip, float from, float body, float tip_w, Role role) const {
    float sh = tip - (body - tip_w) / 2 / 0.364f;
    if (sh < from) { sh = from + (tip - from) * 0.5f; }
    Vec d = polar({0, 0}, 1, deg), n{-d.y, d.x};
    auto at = [&](float r, float w) { return Vec{c_.x + d.x * r + n.x * w / 2, c_.y + d.y * r + n.y * w / 2}; };
    float bw = body * 0.6f;
    Vec p[6] = {at(tip, tip_w), at(sh, body), at(from, bw), at(from, -bw), at(sh, -body), at(tip, -tip_w)};
    c.polygon(p, 6, role, shadow_, shadow_px(s));
}

// Texts keep to the free lower gap of a part circle, otherwise above and below the hub.
Dial::Spot Dial::spot(const Style& s, float th) const {
    float base = max(sweep_, s.arc(12)), yl, yr, xl = c_.x;
    if (kind_ == Kind::Arc) { yl = yr = min(float(bounds.bottom()) - th * 0.6f, c_.y - R_ * 0.28f + th * 0.8f); }
    else if (kind_ == Kind::Part && !custom_) { yr = c_.y + R_ - th * (label ? 1.95f : 0.7f); yl = c_.y + R_ - th * 0.6f; }
    else if (kind_ == Kind::PlusMinus) {   // the free sector lies opposite the zero
        float f = readout_ && label ? th * 0.7f : 0;
        if (zero_ == Clock::Nine) { xl = c_.x + s.arc(12) + base * 0.55f; yl = c_.y - f; yr = c_.y + f; }
        else { yl = c_.y + base * 0.75f - f; yr = yl + 2 * f; }
    }
    else { float f = max(th * 1.2f, base * 0.45f); yl = c_.y - f; yr = c_.y + f; }
    return {{xl, yl}, {xl, yr}, kind_ == Kind::Arc && label && readout_};
}

void Dial::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s);
    bool ok = in_.ok();
    c.clip(bounds);
    float base = max(sweep_, s.arc(12));   // circle reached by the pointer tip
    // The number: where the design puts it, or moved, resized and framed in a window of its own.
    Spot at = spot(s, th);
    bool number = ok && readout_ && !shift_.hidden() && (has_drum_ || digits_.init), own = number && (shift_.any() || (framed_ && !has_drum_));
    Number f;
    f.dec = dec_; f.step = coarse(unit_, kind_ == Kind::Turns ? turn_ : (sc_.hi - sc_.lo) / 2);
    f.wrap = s.roll != Roll::Off && (kind_ == Kind::Azimuth || kind_ == Kind::Card);
    if (own) f.room = 0.66f; else if (kind_ == Kind::Part && label) f.room = 0.65f;
    float nth = th;
    Rect window{0, 0, 0, 0};
    if (number && (own || has_drum_)) {
        float w = has_drum_ ? drum_.width(th) : widest_number(sc_.lo, sc_.hi, digits_, dec_, false, th) + th * 0.6f, h = has_drum_ ? drum_.height(th) : th * 1.32f, k = 1;
        if (at.pair) at.number.x = c_.x + th * (has_drum_ ? 0.5f : 0.2f) + w / 2;
        if (has_drum_) at.number.y = min(at.number.y, float(bounds.bottom()) - h / 2);
        if (own) {
            window = shift_.apply(at.number, w, h, framed_ && !has_drum_ ? iround(max(1.0f, s.hair)) + 1 : 0, bounds, k);
            at.number = {window.cx(), window.cy()};
            nth = th * k;
        }
    }
    auto mark = [&](float deg, float len, float w) {
        float r0 = inside_ ? R_ - len : rm_, r1 = inside_ ? R_ : rm_ + len;
        c.line(polar(c_, r0, deg), polar(c_, r1, deg), w, Role::Primary);
    };
    bool card_dead = kind_ == Kind::Card && !ok;
    if (!card_dead) {
        float zw = max(3.0f, s.arc(9)), zr = inside_ ? R_ - zw : rm_;
        if (shadow_ == Shadow::Trail && ok && kind_ != Kind::Card) {   // from the start of the scale, on a scale to both sides from zero
            float a = angle(kind_ == Kind::Azimuth || kind_ == Kind::Turns ? 0.0f : clamp(0.0f, sc_.a, sc_.b)), b = angle(in_.value());
            c.trail(c_, base * 0.45f, base, a, cyclic() ? a + wrap360(b - a) : b, Role::Primary);
        }
        for (int i = 0; i < sc_.zones; ++i) {
            const Zone& z = sc_.zone[i];
            float a0 = angle(clamp(z.from, sc_.a, sc_.b)), a1 = angle(clamp(z.to, sc_.a, sc_.b));
            if (a1 <= a0) continue;
            if (s.shape) draw_zone_shape(c, c_, zr, zw, a0, a1, z.role);
            else c.ring(c_, zr, zr + zw, a0, a1, z.role);
        }
        int n = sc_.majors();
        float st = sc_.major / float(sc_.sub);
        for (int i = 0; i < n; ++i)
            for (int k = 1; k < sc_.sub; ++k) {
                bool mid = sc_.sub == 10 && k == 5;
                mark(angle(sc_.a + sc_.major * float(i) + st * float(k)), mid ? s.mid_len : s.minor_len, mid ? s.major_w : s.minor_w);
            }
        for (int i = 0; i <= n - (cyclic() ? 1 : 0); ++i) {
            float v = sc_.a + sc_.major * float(i), deg = angle(v);
            mark(deg, s.major_len, s.major_w);
            if (inside_ && sweep_ < th * 0.8f) continue;   // reported as FIT-01; piled-up numerals would mislead
            char t[20];
            if (kind_ == Kind::Azimuth || kind_ == Kind::Card) {
                int d = iround(v);
                if (d % 90 == 0) { t[0] = "NESW"[d / 90 % 4]; t[1] = 0; } else format(t, v);
            } else {
                format(t, kind_ == Kind::Turns ? float(i) : v, sc_.decimals);
            }
            float e = label_extent(t, th, deg);
            Vec p = polar(c_, inside_ ? R_ - s.major_len - s.gap - e : rm_ + s.major_len + s.gap + e, deg);
            if (own && solid_digits(s) && covers(window, p, Canvas::text_width(t, th) / 2, th / 2)) continue;   // no half-hidden numerals behind the digits
            c.text(p, t, th, Role::Primary);
        }
        if (has_red_) c.line(polar(c_, base, angle(red_)), polar(c_, inside_ ? R_ : rm_ + s.major_len, angle(red_)), s.major_w * 1.6f, Role::Warning);
        if (extremes_ && highest_ >= lowest_) for (int i = 0; i < 2; ++i) {
            float a = angle(i ? highest_ : lowest_), q = s.arc(9), rr = inside_ ? R_ : rm_ + s.major_len;
            Vec p[3] = {polar(c_, rr - q * 1.4f, a), polar(c_, rr, a - q / rr * 40), polar(c_, rr, a + q / rr * 40)};
            c.polygon(p, 3, Role::Secondary);
        }
        if (bug_.ok()) {  // command mark outside the pointer circle
            float a = angle(bug_.value()), q = s.arc(12), rr = inside_ ? R_ : rm_ + s.major_len;
            Vec p[3] = {polar(c_, rr - q * 1.4f, a), polar(c_, rr, a - q / rr * 40), polar(c_, rr, a + q / rr * 40)};
            c.polygon(p, 3, Role::Command);
        }
    }
    if (label) {
        float half = Canvas::text_width(label, th) / 2;
        if (own) c.text(dodge(window, at.pair ? Vec{c_.x - th * 0.5f - half, at.label.y} : at.label, half, th / 2, s.gap, bounds), label, th, Role::Label);
        else if (at.pair) c.text({c_.x - th * 0.5f, at.label.y}, label, th, Role::Label, HAlign::Right);
        else c.text(at.label, label, th, Role::Label);
    }
    float hub = max(2.0f, s.arc(7)), body = max(3.0f, s.arc(9)), tip = base - max(1.0f, s.arc(2)), tw = max(1.0f, s.minor_w);
    float from = kind_ == Kind::Arc ? rm_ * 0.55f : hub * 0.8f;
    if (ok) {
        if (kind_ == Kind::Card) {
            float q = max(4.0f, s.arc(14));
            Vec p[3] = {{c_.x, c_.y - base + q * 1.2f}, {c_.x - q * 0.6f, c_.y - base + q * 2.2f}, {c_.x + q * 0.6f, c_.y - base + q * 2.2f}};
            c.polygon(p, 3, Role::Command);
        } else {
            if (turn2_ > 0) pointer(c, s, in_.value() / turn2_ * 360, tip * 0.6f, from, body * 1.9f, tw * 1.5f, Role::Primary);
            if (in2_.ok()) pointer(c, s, angle(in2_.value()), tip * 0.72f, from, body * 1.7f, tw, Role::Command);
            pointer(c, s, angle(in_.value()), tip, from, body, tw, Role::Primary);
            if (kind_ != Kind::Arc) c.disc(c_, hub, Role::Primary);
        }
        if (number && has_drum_) {
            drum_.draw(c, s, at.number.x + drum_.width(nth) / 2, at.number.y, nth, Role::Primary, bounds, solid_digits(s));
        } else if (own) {
            draw_window(c, s, window, framed_);
            draw_number(c, s, at.number, digits_, nth, Role::Primary, HAlign::Center, f);
        } else if (number && kind_ == Kind::Arc) {
            draw_number(c, s, {at.pair ? c_.x + th * 0.5f : c_.x, at.number.y}, digits_, th, Role::Primary, at.pair ? HAlign::Left : HAlign::Center, f);
        } else if (number) {
            char t[20];
            format(t, digits_.shown, dec_);
            float w = Canvas::text_width(t, th) + th * 0.6f, h = s.roll != Roll::Off ? 2 * f.room : 1.4f;
            if (kind_ != Kind::Part && solid_digits(s)) c.fill({iround(at.number.x - w / 2), iround(at.number.y - th * h / 2), iround(w), iround(th * h)}, Role::Background);
            draw_number(c, s, at.number, digits_, th, Role::Primary, HAlign::Center, f);
        }
    } else {
        Rect f = bounds;
        if (kind_ == Kind::Arc) f.h = iround(R_ * 0.9f);
        draw_failure(c, s, f, in_.v.state, th);
    }
    c.no_clip();
}

// ---- LinearScale -----------------------------------------------------------------

void LinearScale::layout(const Style& s, Report& r) {
    common_checks(s, r);
    in_.check(r);
    if (readout_) check_digit_rate(s, r, true);
    float th = th_ = text_px(s), pw = max(6.0f, s.arc(20));
    float need = s.arc(86) * min(1.0f, s.opt->mark_scale), L, st;
    auto solve = [&](bool vertical_text) {
        if (sc_.step > 0) { sc_.apply(sc_.step); return; }
        for (int i = 0; sc_.candidate(i, st); ++i) {
            if ((sc_.hi - sc_.lo) / st > 60) continue;
            sc_.apply(st);
            float g = L / float(sc_.majors());
            if (g >= need && g >= (vertical_text ? th * 1.3f : sc_.widest_label(th) + th * 0.5f)) return;
            if (st >= sc_.hi - sc_.lo) return;
        }
    };
    if (vert_) {
        float top = float(bounds.y) + (label ? th * 1.5f : 0) + th * 0.6f;
        float bot = float(bounds.bottom()) - (readout_ ? th * 1.7f : 0) - th * 0.6f;
        L = max(1.0f, bot - top);
        solve(true);
        float tw = sc_.widest_label(th), w = tw + s.gap + s.major_len + pw + s.gap;
        if (w > float(bounds.w)) r.add(Rule::DoesNotFit, w / s.ppa, float(bounds.w) / s.ppa);
        float x = bounds.cx() - w / 2 + tw + s.gap + s.major_len;
        line_ = {iround(x), iround(top), 0, iround(L)};
    } else {
        float head = (label || readout_) ? th * 1.5f : 0, tw = 0;
        for (int pass = 0; pass < 2; ++pass) {
            L = max(1.0f, float(bounds.w) - tw - 4);
            solve(false);
            tw = sc_.widest_label(th);
        }
        float h = head + th + s.gap + s.major_len + pw + s.gap;
        if (h > float(bounds.h)) r.add(Rule::DoesNotFit, h / s.ppa, float(bounds.h) / s.ppa);
        float y = bounds.cy() - h / 2 + head + th + s.gap + s.major_len;
        line_ = {iround(bounds.cx() - L / 2), iround(y), iround(L), 0};
    }
    float g = L / float(sc_.majors());
    sc_.subdivide(g, s);
    settle_zones(sc_.zone, sc_.zones, sc_.a, sc_.b);
    sc_.check(g, s, r);
}
void LinearScale::latch(uint32_t now, const Style& s) {
    in_.latch(now);
    digits_.update(in_.v, now, s.hz(true));
}
void LinearScale::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = th_, pw = max(6.0f, s.arc(20));
    int zw = max(3, iround(s.arc(9)));
    float ax = float(line_.x), ay = float(line_.y), L = float(vert_ ? line_.h : line_.w);
    auto pos = [&](float v) { float f = sc_.fraction(v); return vert_ ? ay + L * (1 - f) : ax + L * f; };
    for (int i = 0; i < sc_.zones; ++i) {
        float p = pos(sc_.zone[i].from), q = pos(sc_.zone[i].to);
        if (vert_) straight_zone(c, s, {line_.x - zw, iround(q), zw, iround(p) - iround(q)}, true, sc_.zone[i].role);
        else straight_zone(c, s, {iround(p), line_.y - zw, iround(q) - iround(p), zw}, false, sc_.zone[i].role);
    }
    if (shadow_ == Shadow::Trail && !bar_ && in_.ok()) {
        float a = pos(clamp(0.0f, sc_.a, sc_.b)), b = pos(in_.value());
        c.trail(vert_ ? Vec{ax, a} : Vec{a, ay}, vert_ ? Vec{ax, b} : Vec{b, ay}, pw, Role::Primary);
    }
    int n = sc_.majors();
    for (int i = 0; i <= n; ++i) {
        for (int k = 0; k < (i < n ? sc_.sub : 1); ++k) {
            float v = sc_.a + sc_.major * (float(i) + float(k) / float(sc_.sub)), p = pos(v);
            bool mid = sc_.sub == 10 && k == 5;
            float len = k == 0 ? s.major_len : mid ? s.mid_len : s.minor_len, w = k == 0 || mid ? s.major_w : s.minor_w;
            if (vert_) c.line({ax - len, p}, {ax, p}, w, Role::Primary);
            else c.line({p, ay - len}, {p, ay}, w, Role::Primary);
        }
        char t[20];
        float v = sc_.a + sc_.major * float(i);
        format(t, v, sc_.decimals);
        if (vert_) c.text({ax - s.major_len - s.gap, pos(v)}, t, th, Role::Primary, HAlign::Right);
        else c.text({pos(v), ay - s.major_len - s.gap - th / 2}, t, th, Role::Primary);
    }
    if (label) {
        if (vert_) c.text({bounds.cx(), float(bounds.y) + th * 0.6f}, label, th, Role::Label);
        else c.text({ax, ay - s.major_len - s.gap - th * 2}, label, th, Role::Label, HAlign::Left);
    }
    if (!in_.ok()) {
        Rect f = vert_ ? Rect{bounds.x, line_.y, bounds.w, line_.h} : Rect{bounds.x, line_.y - iround(th * 2), bounds.w, iround(th * 3)};
        draw_failure(c, s, f, in_.v.state, th);
        return;
    }
    float p = pos(in_.value()), g = max(1.0f, s.arc(2));
    if (bar_) {
        float z = pos(clamp(0.0f, sc_.a, sc_.b));
        if (vert_) { c.frame({line_.x + iround(g), line_.y, iround(pw * 0.8f), line_.h}, 1, Role::Secondary); c.fill({line_.x + iround(g), iround(min(p, z)), iround(pw * 0.8f), max(1, iround(absf(p - z)))}, Role::Primary); }
        else { c.frame({line_.x, line_.y + iround(g), line_.w, iround(pw * 0.8f)}, 1, Role::Secondary); c.fill({iround(min(p, z)), line_.y + iround(g), max(1, iround(absf(p - z))), iround(pw * 0.8f)}, Role::Primary); }
    } else {
        float hw = pw * 0.36f, t = s.minor_w / 2;  // 40 degrees included angle
        if (vert_) { Vec q[5] = {{ax + g, p - t}, {ax + pw, p - hw}, {ax + pw, p + hw}, {ax + g, p + t}, {ax + g, p}}; c.polygon(q, 4, Role::Primary, shadow_, shadow_px(s)); }
        else { Vec q[4] = {{p - t, ay + g}, {p - hw, ay + pw}, {p + hw, ay + pw}, {p + t, ay + g}}; c.polygon(q, 4, Role::Primary, shadow_, shadow_px(s)); }
    }
    if (readout_ && digits_.init) {
        Number f;
        f.room = 0.8f;
        f.dec = dec_; f.step = coarse(unit_, (sc_.hi - sc_.lo) / 2);
        if (framed_) {
            float w = min(float(bounds.w), widest_number(sc_.lo, sc_.hi, digits_, dec_, false, th) + th * 0.6f), h = th * (vert_ ? 1.5f : 1.3f);
            Rect b = vert_ ? Rect{iround(bounds.cx() - w / 2), bounds.bottom() - iround(h), iround(w), iround(h)}
                           : Rect{iround(ax + L - w), max(bounds.y, iround(ay - s.major_len - s.gap - th * 2.45f)), iround(w), iround(h)};
            f.room = vert_ ? 0.66f : 0.58f;
            draw_window(c, s, b, true);
            draw_number(c, s, {b.cx(), b.cy()}, digits_, th, Role::Primary, HAlign::Center, f);
        }
        else if (vert_) draw_number(c, s, {bounds.cx(), float(bounds.bottom()) - th * 0.7f}, digits_, th, Role::Primary, HAlign::Center, f);
        else draw_number(c, s, {ax + L, ay - s.major_len - s.gap - th * 2}, digits_, th, Role::Primary, HAlign::Right, f);
    }
}

// ---- Tape ---------------------------------------------------------------------------

void Tape::layout(const Style& s, Report& r) {
    common_checks(s, r);
    if (own_drum_) has_drum_ = own_drum_ = false;
    if (s.roll != Roll::Off && !has_drum_ && vert_) {
        drum_ = Drum{feet(unit_) ? 5 : 3}.step(coarse(unit_, win_ > 0 ? win_ : 1000)).glass().outline(framed_);
        has_drum_ = own_drum_ = true;
    }
    drum_.follow(s);
    in_.check(r);
    if (!has_drum_) check_digit_rate(s, r, true);
    th_ = text_px(s);
    win_px_ = float(vert_ ? bounds.h : bounds.w);
    float w = win_;
    if (w <= 0) w = wrap_ ? 90.0f : in_.s && feet(unit_) ? 1000.0f : 100.0f;
    if (wrap_ && w < 89.9f) r.add(Rule::HeadingWindow, w, 90);
    win_ = w;
    float need = s.arc(86) * min(1.0f, s.opt->mark_scale), st = 10;
    if (wrap_) {
        float sp10 = win_px_ * 10 / w, tw = Canvas::text_width("330", th_) + th_ * 0.6f;
        sc_.major = sp10 >= need && sp10 >= tw ? 10.0f : 30.0f;
        sc_.decimals = 0;
        float g = win_px_ * sc_.major / w;
        float pitch = s.arc(9);
        sc_.sub = sc_.major > 20 ? (g / 6 >= pitch ? 6 : 3) : (g / 10 >= pitch ? 10 : g / 2 >= pitch ? 2 : 1);
        if (g < tw) r.add(Rule::DoesNotFit, g / s.ppa, tw / s.ppa);
    } else {
        for (int i = 0; sc_.candidate(i, st); ++i) {
            float g = win_px_ * st / w;
            if (g >= need && g >= th_ * 1.6f) break;
        }
        sc_.lo = 0; sc_.hi = st; sc_.apply(st);
        sc_.subdivide(win_px_ * st / w, s);
        settle_zones(sc_.zone, sc_.zones, lo_, hi_);
        Scale m = sc_;
        m.zones = 0;   // zones of a tape may lie anywhere
        m.check(win_px_ * st / w, s, r);
    }
    bw_ = has_drum_ ? drum_.width(th_) : Canvas::text_width(feet(unit_) ? "88,888" : "888", th_) + th_ * 0.8f;
    float need_w = vert_ ? bw_ + s.gap * 2 : th_ * 1.4f + th_ + s.gap * 2 + s.major_len;
    if (need_w > float(vert_ ? bounds.w : bounds.h)) r.add(Rule::DoesNotFit, need_w / s.ppa, float(vert_ ? bounds.w : bounds.h) / s.ppa);
}
void Tape::latch(uint32_t now, const Style& s) {
    in_.latch(now); bug_.latch(now); trend_.latch(now);
    if (has_drum_) drum_.update(in_.v, now, 2);
    digits_.update(in_.v, now, s.hz(true));
}
static void heading_label(char* t, int d) {
    d = ((d % 360) + 360) % 360;
    if (d % 90 == 0) { t[0] = "NESW"[d / 90]; t[1] = 0; return; }
    format(t, float(d));
}
void Tape::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    if (!in_.ok()) {
        c.frame(bounds, iround(s.hair), Role::Secondary);
        draw_failure(c, s, bounds, in_.v.state, th_);
        return;
    }
    float v = in_.value(), ppu = win_px_ / win_, th = th_;
    Number value;
    value.thousands = thousands_; value.wrap = wrap_; value.room = 0.7f - (max(1.0f, s.hair) + 2) / th_;
    char t[20];
    c.clip(bounds);
    if (shaded_) c.fill(bounds, Role::Shade);
    float keep = has_drum_ ? drum_.height(th) / 2 + th * 0.6f : th * 1.35f;
    int first = ifloor((v - win_ / 2) / sc_.major) - 1, last = iceil((v + win_ / 2) / sc_.major) + 1;
    if (vert_) {
        float ax = mirror_ ? float(bounds.x) + s.hair : float(bounds.right()) - s.hair, d = mirror_ ? 1.0f : -1.0f;
        auto pos = [&](float q) { return bounds.cy() - (q - v) * ppu; };
        int zw = max(3, iround(s.arc(9)));
        for (int i = 0; i < sc_.zones; ++i) {
            int p = clamp(iround(pos(sc_.zone[i].to)), bounds.y, bounds.bottom()), q = clamp(iround(pos(sc_.zone[i].from)), bounds.y, bounds.bottom());
            if (q > p) straight_zone(c, s, {mirror_ ? bounds.x : bounds.right() - zw, p, zw, q - p}, true, sc_.zone[i].role);
        }
        for (int i = first; i <= last; ++i)
            for (int k = 0; k < sc_.sub; ++k) {
                float q = sc_.major * (float(i) + float(k) / float(sc_.sub));
                if (q < lo_ - 0.001f || q > hi_ + 0.001f) continue;
                bool mid = sc_.sub == 10 && k == 5;
                float len = k == 0 ? s.major_len : mid ? s.mid_len : s.minor_len;
                c.line({ax, pos(q)}, {ax + d * len, pos(q)}, k == 0 || mid ? s.major_w : s.minor_w, Role::Primary);
                if (k == 0 && absf(pos(q) - bounds.cy()) > keep && absf(pos(q) - bounds.cy()) < float(bounds.h) / 2 - th * 0.55f) {   // no half-hidden numerals behind the window
                    format(t, q, sc_.decimals);
                    c.text({ax + d * (s.major_len + s.gap), pos(q)}, t, th, Role::Primary, mirror_ ? HAlign::Left : HAlign::Right);
                }
            }
        c.line({ax, float(bounds.y)}, {ax, float(bounds.bottom())}, s.hair, Role::Primary);
        if (bug_.ok()) {
            float y = clamp(pos(bug_.value()), float(bounds.y), float(bounds.bottom())), q = max(4.0f, s.arc(12));
            Vec p[3] = {{ax, y}, {ax + d * q * 1.4f, y - q * 0.8f}, {ax + d * q * 1.4f, y + q * 0.8f}};
            c.polygon(p, 3, Role::Command);
        }
        if (trend_.ok()) {
            float y = clamp(pos(v + trend_.value() * trend_s_), float(bounds.y) + 2, float(bounds.bottom()) - 2), x = ax + d * s.major_len * 0.5f;
            c.line({x, bounds.cy()}, {x, y}, s.major_w * 1.3f, Role::Command);
            c.line({x - s.arc(7), y}, {x + s.arc(7), y}, s.major_w, Role::Command);
        }
        // Value window with its index at the scale.
        float bh = th * 1.6f, notch = max(3.0f, s.arc(9));
        float x0 = mirror_ ? ax + notch : ax - notch - bw_;
        Rect b{iround(x0), iround(bounds.cy() - bh / 2), iround(bw_), iround(bh)};
        if (has_drum_) { drum_.draw(c, s, x0 + bw_, bounds.cy(), th, Role::Primary, bounds); c.clip(bounds); }
        else { c.fill(b, Role::Background); if (framed_) c.frame(b, iround(max(1.0f, s.hair)), Role::Primary); }
        float bx = mirror_ ? float(b.x) : float(b.right());
        Vec p[3] = {{bx, bounds.cy() - notch * 0.7f}, {bx, bounds.cy() + notch * 0.7f}, {ax, bounds.cy()}};
        c.polygon(p, 3, Role::Primary);
        if (!has_drum_) {
            draw_number(c, s, {float(b.right()) - th * 0.4f, bounds.cy()}, digits_, th, Role::Primary, HAlign::Right, value);
        }
    } else {
        float bh = th * 1.4f;
        float ay = float(bounds.bottom()) - bh - s.gap;          // base line; window below
        auto pos = [&](float q) { return bounds.cx() + (q - v) * ppu; };
        for (int i = first; i <= last; ++i)
            for (int k = 0; k < sc_.sub; ++k) {
                float q = sc_.major * (float(i) + float(k) / float(sc_.sub));
                if (!wrap_ && (q < lo_ - 0.001f || q > hi_ + 0.001f)) continue;
                bool ten = wrap_ && iround(q) % 10 == 0;
                float len = k == 0 ? s.major_len : ten || (sc_.sub == 10 && k == 5) ? s.mid_len : s.minor_len;
                c.line({pos(q), ay - len}, {pos(q), ay}, k == 0 ? s.major_w : s.minor_w, Role::Primary);
                if (k == 0) {
                    if (wrap_) heading_label(t, iround(q)); else format(t, q, sc_.decimals);
                    if (absf(pos(q) - bounds.cx()) < float(bounds.w) / 2 - Canvas::text_width(t, th) / 2) c.text({pos(q), ay - s.major_len - s.gap - th / 2}, t, th, Role::Primary);
                }
            }
        c.line({float(bounds.x), ay}, {float(bounds.right()), ay}, s.hair, Role::Primary);
        if (bug_.ok()) {
            float dv = wrap_ ? wrap180(bug_.value() - v) : bug_.value() - v, q = max(4.0f, s.arc(12));
            float x = clamp(bounds.cx() + dv * ppu, float(bounds.x), float(bounds.right()));
            Vec p[3] = {{x, ay}, {x - q * 0.8f, ay - q * 1.4f}, {x + q * 0.8f, ay - q * 1.4f}};
            c.polygon(p, 3, Role::Command);
        }
        float q = max(3.0f, s.arc(9));
        c.line({bounds.cx(), ay - s.major_len}, {bounds.cx(), ay + s.gap + 1}, s.major_w * 1.3f, Role::Command);
        (void)q;
        Rect b{iround(bounds.cx() - bw_ / 2), iround(ay + s.gap), iround(bw_), bounds.bottom() - iround(ay + s.gap)};
        if (framed_) c.frame(b, iround(max(1.0f, s.hair)), Role::Primary);
        c.clip_more(b.inset(iround(max(1.0f, s.hair))));
        draw_number(c, s, {bounds.cx(), float(b.cy())}, digits_, th, Role::Primary, HAlign::Center, value);
    }
    c.no_clip();
}

// ---- CounterPointer --------------------------------------------------------------------

void CounterPointer::layout(const Style& s, Report& r) {
    common_checks(s, r);
    in_.check(r); cmd_.check(r);
    drum_.follow(s);
    if (!has_drum_) check_digit_rate(s, r, true);
    float th = text_px(s), head = cmd_ ? th * 1.2f : 0;
    r_ = min(float(bounds.w) / 2, (float(bounds.h) - head) / 2) - s.arc(16);
    shift_.check(s, r, th);
    float half = has_drum_ ? drum_.width(th) / 2 : Canvas::text_width(thousands_ ? "88,888" : "888", th) / 2;
    if (r_ - s.arc(20) < half) r.add(Rule::DoesNotFit, r_ / s.ppa, (half + s.arc(20)) / s.ppa);
}
void CounterPointer::latch(uint32_t now, const Style& s) {
    in_.latch(now); cmd_.latch(now);
    if (has_drum_) drum_.update(in_.v, now, 2);
    digits_.update(in_.v, now, s.hz(true));
}
void CounterPointer::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), dot = max(1.0f, s.arc(4));
    Vec o{bounds.cx(), float(bounds.bottom()) - r_ - s.arc(16)};
    for (int i = 0; i < 10; ++i) c.disc(polar(o, r_, float(i) * 36), dot, Role::Primary);
    if (!in_.ok()) { draw_failure(c, s, {iround(o.x - r_), iround(o.y - r_), iround(2 * r_), iround(2 * r_)}, in_.v.state, th); return; }
    float v = in_.value(), a = v / turn_ * 360;
    float outer = r_ - dot * 2, len = min(r_ * 0.36f, max(s.arc(16), r_ * 0.25f));
    c.line(polar(o, outer - len, a), polar(o, outer, a), max(1.0f, s.major_w), Role::Primary);
    char t[20];
    Rect window{0, 0, 0, 0};
    if (!shift_.hidden()) {
        Number f;
        f.thousands = thousands_; f.step = coarse(unit_, turn_);
        bool own = shift_.any() || (framed_ && !has_drum_);
        Vec p = o;
        float nth = th;
        if (own) {   // a window of its own, moved and resized
            float w = has_drum_ ? drum_.width(th) : widest_number(0, turn_, digits_, 0, thousands_, th) + th * 0.6f, h = has_drum_ ? drum_.height(th) : th * 1.32f, k;
            Rect& b = window;
            b = shift_.apply(o, w, h, framed_ && !has_drum_ ? iround(max(1.0f, s.hair)) + 1 : 0, bounds, k);
            p = {b.cx(), b.cy()}; nth = th * k; f.room = 0.66f;
            if (!has_drum_) draw_window(c, s, b, framed_);
        }
        if (has_drum_) drum_.draw(c, s, p.x + drum_.width(nth) / 2, p.y, nth, Role::Primary, bounds, solid_digits(s));
        else draw_number(c, s, p, digits_, nth, Role::Primary, HAlign::Center, f);
    }
    if (cmd_.ok()) {
        float e = cmd_.value() - v;
        if (absf(e) < turn_ * 0.4f) {  // caret only while it lies on the shorter way round
            float ca = cmd_.value() / turn_ * 360, q = max(3.0f, s.arc(9)), r0 = r_ + dot * 1.8f;
            Vec tip = polar(o, r0, ca), l = polar(o, r0 + q, ca - q / r_ * 45), k = polar(o, r0 + q, ca + q / r_ * 45);
            c.line(tip, l, max(1.0f, s.minor_w), Role::Command);
            c.line(tip, k, max(1.0f, s.minor_w), Role::Command);
        } else {
            format(t, cmd_.value(), 0, thousands_);
            c.text({bounds.cx(), float(bounds.y) + th * 0.55f}, t, th, Role::Command);
        }
    }
    if (label) c.text(dodge(window, {o.x, o.y + th * 1.25f}, Canvas::text_width(label, th) / 2, th / 2, s.gap, bounds), label, th, Role::Label);
}

// ---- Readout ------------------------------------------------------------------------------

void Readout::layout(const Style& s, Report& r) {
    common_checks(s, r);
    in_.check(r);
    if (style_ == Digit::Drum) {
        if (!set_) { bool lines = drum_.outlined(); drum_ = Drum(places_, dec_).outline(lines); set_ = true; }
        drum_.follow(s);
    }
    if (style_ == Digit::Plain || (style_ == Digit::Drum && s.roll == Roll::Smooth)) check_digit_rate(s, r, gross_);
    else if (style_ == Digit::Segment7) check_hz(s, r, gross_);
    float th = text_px(s);
    if (style_ == Digit::Drum) drum_.check(s, r);
    if (style_ == Digit::Segment7 && th / s.ppa < 15.9f) r.add(Rule::SegmentSize, th / s.ppa, 16);
    float w = (style_ == Digit::Drum ? drum_.width(th) : (style_ == Digit::Segment7 ? th * 0.72f : th * 0.86f) * float(places_ + dec_)) + Canvas::text_width(unit_, th) + th * 0.8f;
    float h = style_ == Digit::Drum ? drum_.height(th) + (label ? th * 1.4f : 0) : th * (label ? 2.7f : 1.3f);
    if (w > float(bounds.w) || h > float(bounds.h)) r.add(Rule::DoesNotFit, max(w / float(bounds.w), h / float(bounds.h)) * 100, 100);
}
void Readout::latch(uint32_t now, const Style& s) {
    in_.latch(now);
    if (style_ == Digit::Drum) drum_.update(in_.v, now, 2 * s.opt->digit_hz);
    digits_.update(in_.v, now, s.hz(gross_));
}
void Readout::draw(Canvas& c, const Style& s) const {
    if (!c.visible(float(bounds.y), float(bounds.bottom()))) return;
    float th = text_px(s), yv = bounds.cy();
    float uw = unit_[0] ? Canvas::text_width(unit_, th) + th * 0.5f : 0;
    if (framed_) {   // the frame follows the contents
        char t[24];
        format(t, digits_.shown, dec_, thousands_);
        float slot = style_ == Digit::Segment7 ? th * 0.72f : th * 0.86f, num = slot * float(places_ + dec_);
        if (style_ == Digit::Drum) num = drum_.width(th);
        else if (digits_.init) num = max(num, style_ == Digit::Segment7 ? Canvas::segments_width(t, th) : Canvas::text_width(t, th));
        float w = max(num + uw, label ? Canvas::text_width(label, th) : 0.0f) + th * 1.2f, h = (style_ == Digit::Drum ? drum_.height(th) : th) + th * (label ? 2.2f : 0.9f);
        Rect b{iround(bounds.cx() - w / 2), iround(bounds.cy() - h / 2), iround(w), iround(h)};
        int x0 = max(b.x, bounds.x), y0 = max(b.y, bounds.y), x1 = min(b.right(), bounds.right()), y1 = min(b.bottom(), bounds.bottom());
        c.frame({x0, y0, x1 - x0, y1 - y0}, iround(max(1.0f, s.hair)), Role::Secondary);
    }
    if (label && style_ == Digit::Drum) {
        float h = drum_.height(th);
        c.text({bounds.cx(), bounds.cy() - h / 2 - th * 0.2f}, label, th, Role::Label);
        yv = bounds.cy() + th * 0.7f;
    } else if (label) {
        c.text({bounds.cx(), bounds.cy() - th * 0.72f}, label, th, Role::Label);
        yv = bounds.cy() + th * 0.72f;
    }
    if (!in_.ok()) { draw_failure(c, s, {bounds.x, iround(yv - th), bounds.w, iround(th * 2)}, in_.v.state, th); return; }
    char t[20];
    if (style_ == Digit::Drum) {
        float w = drum_.width(th), xr = bounds.cx() + (w - uw) / 2;
        drum_.draw(c, s, xr, yv, th, Role::Primary, bounds);
        if (uw > 0) c.text({xr + th * 0.4f, yv}, unit_, th, Role::Secondary, HAlign::Left);
        return;
    }
    format(t, digits_.shown, dec_, thousands_);   // seven-segment figures cannot roll
    float slot = style_ == Digit::Segment7 ? th * 0.72f : th * 0.86f;
    float xr = bounds.cx() + (slot * float(places_ + dec_) - uw) / 2;
    if (style_ == Digit::Segment7) c.segments({xr, yv}, t, th, Role::Primary);
    else { Number f; f.dec = dec_; f.thousands = thousands_; f.room = label ? 0.8f : clamp(float(bounds.h) / th / 2, 0.6f, 0.85f); draw_number(c, s, {xr, yv}, digits_, th, Role::Primary, HAlign::Right, f); }
    if (uw > 0) c.text({xr + th * 0.5f, yv}, unit_, th, Role::Primary, HAlign::Left);
}

// ---- Table, Checklist ------------------------------------------------------------------------

Vec Table::natural() const {
    float name = 0, unit = 0;
    for (int i = 0; i < n_; ++i) { name = max(name, Canvas::text_width(row_[i].name, 1)); unit = max(unit, Canvas::text_width(row_[i].unit, 1)); }
    return {max(16.0f, name + Canvas::text_width("00000", 1) + unit + 1.7f), float(n_) * 1.7f};
}
void Table::layout(const Style& s, Report& r) {
    common_checks(s, r);
    check_digit_rate(s, r, false);
    for (int i = 0; i < n_; ++i) row_[i].in.check(r);
    float h = text_px(s) * 1.5f * float(n_);
    if (h > float(bounds.h)) r.add(Rule::DoesNotFit, h / float(bounds.h) * 100, 100);
}
void Table::latch(uint32_t now, const Style& s) {
    for (int i = 0; i < n_; ++i) { row_[i].in.latch(now); row_[i].d.update(row_[i].in.v, now, s.hz(false)); }
}
void Table::draw(Canvas& c, const Style& s) const {
    float th = text_px(s), uw = 0;
    for (int i = 0; i < n_; ++i) uw = max(uw, Canvas::text_width(row_[i].unit, th));
    float step = min(float(bounds.h) / float(max(1, n_)), th * 1.9f);
    for (int i = 0; i < n_; ++i) {
        float y = float(bounds.y) + step * (float(i) + 0.5f), xr = float(bounds.right()) - uw - th * 0.7f;
        const Row& q = row_[i];
        c.text({float(bounds.x) + th * 0.2f, y}, q.name, th, Role::Primary, HAlign::Left);
        if (q.in.ok()) {
            Number f;
            f.dec = q.dec; f.room = clamp(step / th / 2 - 0.02f, 0.6f, 1.2f);
            draw_number(c, s, {xr, y}, q.d, th, Role::Primary, HAlign::Right, f);
        } else {
            c.text({xr, y}, "FAIL", th, Role::Warning, HAlign::Right);
        }
        c.text({xr + th * 0.4f, y}, q.unit, th, Role::Primary, HAlign::Left);
    }
}
void Checklist::layout(const Style& s, Report& r) {
    common_checks(s, r);
    float h = text_px(s) * 1.5f * float(n_ + (label ? 1 : 0));
    if (h > float(bounds.h)) r.add(Rule::DoesNotFit, h / float(bounds.h) * 100, 100);
}
void Checklist::draw(Canvas& c, const Style& s) const {
    float th = text_px(s), step = min(th * 1.9f, float(bounds.h) / float(max(1, n_ + (label ? 1 : 0)))), y = float(bounds.y) + step / 2;
    if (label) { c.text({bounds.cx(), y}, label, th, Role::Label); y += step; }
    for (int i = 0; i < n_; ++i, y += step) {
        int q = iround(th * 0.9f);
        Rect b{bounds.x + 1, iround(y - float(q) / 2), q, q};
        c.frame(b, iround(max(1.0f, s.hair)), Role::Primary);
        if (*d_[i]) {
            c.line({float(b.x) + float(q) * 0.2f, b.cy()}, {float(b.x) + float(q) * 0.42f, float(b.bottom()) - float(q) * 0.2f}, s.major_w, Role::Normal);
            c.line({float(b.x) + float(q) * 0.42f, float(b.bottom()) - float(q) * 0.2f}, {float(b.right()) - float(q) * 0.15f, float(b.y) + float(q) * 0.2f}, s.major_w, Role::Normal);
        }
        c.text({float(b.right()) + th * 0.5f, y}, t_[i], th, *d_[i] ? Role::Normal : Role::Primary, HAlign::Left);
    }
}

}  // namespace rmui
