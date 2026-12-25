// The adjustable properties of every instrument, in the order in which set() counts them.
#include "rmui/display.hpp"
#include "rmui/airliner.hpp"
#include "rmui/draw.hpp"

namespace rmui {

void Change::input(Prop p, Input& in) { if (mine(p, Kind::Signal)) { in.s = s_; in.v = {}; } }

bool Instrument::change(Change c) {
    edit(c);
    if (frame_) frame_->changed(c.done);
    return c.done;
}

// ---- finished blocks -----------------------------------------------------------------

template <class F> void Frame::each(F f) const { for (Instrument* e = d_->pages_[root_].first_; e; e = e->next_) if (holds(*e)) f(*e); }
void Frame::edit(Editor& e) { each([&](Instrument& i) { e.instrument(i); i.edit(e); }); }
bool Frame::change(Change c) {
    edit(c);
    changed(c.done);
    return c.done;
}
namespace {
struct Limits final : Editor {   // reads sections and marks of one gauge
    float from[6] = {}, to[6] = {}, at[4] = {};
    Role role[6] = {}, mark[4] = {};
    int f = 0, t = 0, c = 0, a = 0, m = 0;
    bool number(Prop p, float& v) override {
        if (p == Prop::ZoneFrom && f < 6) from[f++] = v;
        else if (p == Prop::ZoneTo && t < 6) to[t++] = v;
        else if (p == Prop::ZoneColor && c < 6) role[c++] = Role(int(v));
        else if (p == Prop::LimitAt && a < 4) at[a++] = v;
        else if (p == Prop::LimitColor && m < 4) mark[m++] = Role(int(v));
        return false;
    }
};
}
void Frame::limit(Role r, float x, int gauge) {
    bool found = false;
    each([&](Instrument& e) {
        Limits q;
        e.edit(q);
        if (!q.f || gauge-- != 0) return;
        found = true;
        int zone = -1, mark = -1, spare = -1;
        for (int i = 0; i < q.f; ++i) {
            if (q.role[i] == r && (zone < 0 || q.from[i] > q.from[zone])) zone = i;
            if (spare < 0 && q.role[i] == Role::Background) spare = i;
        }
        for (int i = 0; i < q.a; ++i) if (q.mark[i] == r && (mark < 0 || q.at[i] > q.at[mark])) mark = i;
        if (mark >= 0) e.change({Prop::LimitAt, mark, x});
        if (zone < 0 && mark >= 0) return;
        if (zone < 0) {
            if (spare < 0) return;
            e.change({Prop::ZoneFrom, spare, x}); e.change({Prop::ZoneColor, spare, float(int(r))});
            return;
        }
        for (int i = 0; i < q.f; ++i) if (i != zone && q.role[i] != Role::Background && absf(q.to[i] - q.from[zone]) < 1e-3f) e.change({Prop::ZoneTo, i, x});   // the neighbour follows
        e.change({Prop::ZoneFrom, zone, x});
    });
    changed(found);
}

// ---- parts shared by several instruments ----------------------------------------------

void Editor::zones(Zone* z, int& n, int size, float lo, float hi) {
    for (int i = 0; i < size; ++i) {
        Zone old = z[i];
        group(Group::Zone);
        (*this)(Prop::ZoneFrom, z[i].from); (*this)(Prop::ZoneTo, z[i].to); (*this)(Prop::ZoneColor, z[i].role);
        bool a = z[i].from != old.from, b = z[i].to != old.to;
        if (!a && !b && z[i].role == old.role) continue;
        n = max(n, i + 1);
        if (z[i].role == Role::Background && old.role == Role::Background) z[i].role = Role::Caution;
        if (a && old.from == 0 && old.to == 0) z[i].open = Zone::Up;                 // only the beginning is known: up to the end
        else if ((b && z[i].open == Zone::Up) || (a && z[i].open == Zone::Down)) z[i].open = Zone::No;
        if (b && z[i].to >= hi) z[i].open = Zone::Up;
        (void)lo;
    }
}
// Sections that touched an end of the scale keep doing so.
static void stretch(Zone* z, int n, float lo0, float hi0, float lo, float hi) {
    for (int i = 0; i < n; ++i) {
        if (z[i].role == Role::Background) continue;
        if (z[i].to == hi0) z[i].to = hi;
        if (z[i].from == lo0) z[i].from = lo;
    }
}
template <class T> static void edit_decimals(Editor& e, T& n) { e(Prop::Decimals, n); n = T(clamp(int(n), 0, 3)); }
void DigitShift::edit(Editor& e) {
    float a = x, b = y, c = size;
    e(Prop::NumberX, a); e(Prop::NumberY, b); e(Prop::NumberSize, c);
    set(a, b, c);
}
static int places(float lo, float hi) { int n = 1; for (float q = max(absf(lo), absf(hi)); q >= 10 && n < 7; q /= 10) ++n; return n; }
static void edit_scale(Editor& e, Scale& s) {
    float lo = s.lo, hi = s.hi;
    e(Prop::Low, s.lo); e(Prop::High, s.hi); e(Prop::Step, s.step);
    if (lo != s.lo || hi != s.hi) stretch(s.zone, s.zones, lo, hi, s.lo, s.hi);
}

// ---- scales ---------------------------------------------------------------------------

void Dial::edit(Editor& e) {
    e.group(Group::Scale);
    e(Prop::Signal, in_); e(Prop::Command, bug_); e(Prop::Label, label);
    if (kind_ == Kind::Turns) e(Prop::High, turn_);
    else if (!cyclic()) edit_scale(e, sc_);
    if (kind_ != Kind::Card) e(Prop::Shadow, shadow_);     // the triangle of a turning card has nothing behind it
    e.group(Group::Digits);
    int dec = has_drum_ ? drum_.decimals() : dec_, was = dec;
    bool frame = framed_;
    e(Prop::Readout, readout_); edit_decimals(e, dec); e(Prop::Framed, frame); shift_.edit(e);
    if (dec != was) { dec_ = dec; if (has_drum_) drum_.format(places(sc_.lo, cyclic() ? 99999 : sc_.hi), dec); }
    if (frame != framed_) framed(frame);
    e.zones(sc_.zone, sc_.zones, 6, sc_.lo, sc_.hi);
}
void LinearScale::edit(Editor& e) {
    e.group(Group::Scale);
    e(Prop::Signal, in_); e(Prop::Label, label); edit_scale(e, sc_);
    e(Prop::Bar, bar_); e(Prop::Shadow, shadow_); e(Prop::Readout, readout_); edit_decimals(e, dec_); e(Prop::Framed, framed_);
    e.zones(sc_.zone, sc_.zones, 6, sc_.lo, sc_.hi);
}
void Tape::edit(Editor& e) {
    e.group(Group::Tape);
    e(Prop::Signal, in_); e(Prop::Command, bug_); e(Prop::Trend, trend_); e(Prop::Label, label);
    e(Prop::Window, win_); e(Prop::Low, lo_); e(Prop::High, hi_);
    e(Prop::Mirrored, mirror_); e(Prop::Shaded, shaded_); e(Prop::Thousands, thousands_);
    bool frame = framed_;
    e(Prop::Framed, frame);
    if (frame != framed_) framed(frame);
    e.zones(sc_.zone, sc_.zones, 6, lo_, hi_);
}
void CounterPointer::edit(Editor& e) {
    e.group(Group::Scale);
    e(Prop::Signal, in_); e(Prop::Command, cmd_); e(Prop::Label, label); e(Prop::High, turn_); e(Prop::Thousands, thousands_);
    e.group(Group::Digits);
    bool frame = framed_;
    e(Prop::Framed, frame); shift_.edit(e);
    if (frame != framed_) framed(frame);
}
void Readout::edit(Editor& e) {
    e.group(Group::Number);
    e(Prop::Signal, in_); e(Prop::Label, label); edit_decimals(e, dec_); e(Prop::Thousands, thousands_);
    bool drums = style_ == Digit::Drum, frame = framed_ || (drums && drum_.outlined()), was = frame;   // drums: the outline of their windows
    e(Prop::Framed, frame);
    if (frame == was) return;
    framed_ = frame && !drums;
    if (drums) drum_.outline(frame);
}
// Number of rows, keys or parts: more ones are filled with `fresh`. A negative or too large number is limited.
template <class F> static void edit_items(Editor& e, int& n, int most, F fresh) {
    int old = n;
    e(Prop::Items, n);
    n = clamp(n, 0, most);
    for (int i = old; i < n; ++i) fresh(i);
}
static const bool kNever = false;
void Table::edit(Editor& e) {
    e.group(Group::List);
    edit_items(e, n_, kRows, [&](int i) { row_[i] = {"NAME", "", {}, {}, 0}; });
    for (int i = 0; i < n_; ++i) { e.group(Group::Row); e(Prop::Signal, row_[i].in); e(Prop::Text, row_[i].name); e(Prop::Text, row_[i].unit); edit_decimals(e, row_[i].dec); if (!row_[i].name) row_[i].name = ""; if (!row_[i].unit) row_[i].unit = ""; }   // name, unit
}

// ---- attitude and navigation ------------------------------------------------------------

void Attitude::edit(Editor& e) {
    e.group(Group::Horizon);
    e(Prop::Pitch, p_); e(Prop::Bank, r_); e(Prop::Slip, slip_); e(Prop::Climb, fpa_);
    e(Prop::Command, fp_); e(Prop::Command, fr_);       // command bars: pitch, bank
    e(Prop::Degrees, fov_); e(Prop::BankScale, bank_); e(Prop::Ladder, ladder_); e(Prop::Round, round_);
}
void Hsi::edit(Editor& e) {
    e.group(Group::Compass);
    e(Prop::Signal, h_); e(Prop::Course, crs_); e(Prop::Deviation, dev_); e(Prop::Bearing, brg_); e(Prop::Command, bug_);
    e.group(Group::Digits);
    e(Prop::Framed, framed_); shift_.edit(e);
}
void SlipIndicator::edit(Editor& e) { e.group(Group::Horizon); e(Prop::Slip, in_); }
void CompassArc::edit(Editor& e) { e.group(Group::Compass); e(Prop::Signal, h_); e(Prop::Command, b_); }
void VerticalSpeed::edit(Editor& e) { e.group(Group::Scale); e(Prop::Signal, in_); }
void DeviationScale::edit(Editor& e) { e.group(Group::Scale); e(Prop::Deviation, in_); }
void FlapIndicator::edit(Editor& e) { e.group(Group::Scale); e(Prop::Signal, s_); e(Prop::Signal, f_); }   // slats, flaps

// ---- airliner displays --------------------------------------------------------------------

void EngineGauge::edit(Editor& e) {
    e.group(Group::Gauge);
    e(Prop::Signal, in_); e(Prop::Label, label);
    float lo = lo_, hi = hi_, step = step_;
    e(Prop::Low, lo_); e(Prop::High, hi_);
    bool range = lo != lo_ || hi != hi_;
    if (range) {
        stretch(zone_, zones_, lo, hi, lo_, hi_);
        if (nums_) auto_ = true;                       // the fixed numerals no longer suit the scale
        else if (hi != lo) step_ *= (hi_ - lo_) / (hi - lo);
        step = step_;
    }
    e(Prop::Step, step_);
    if (step != step_) fixed_ = true;
    int mode = auto_ ? 2 : nums_ ? 1 : 0, old = mode;   // numerals: none, as designed, after the range
    e(Prop::Numerals, mode);
    if (mode != old) { auto_ = mode == 2; if (mode == 0) nums_ = 0; }
    e(Prop::Unit, div_);
    if (!(absf(div_) > 1e-6f)) div_ = 1;
    e(Prop::Wedge, wedge_); e(Prop::Arrow, head_); e(Prop::Filled, face_); e(Prop::PointerColor, prole_); e(Prop::RingColor, ring_); e(Prop::Weight, band_); e(Prop::Shadow, shadow_);
    band_ = int16_t(clamp(int(band_), -900, 900));
    e.group(Group::Digits);
    bool shown = !hidden_, frame = boxed_;
    e(Prop::Readout, shown); hidden_ = !shown;
    int dec = has_drum_ ? drum_.decimals() : dec_, was = dec;
    edit_decimals(e, dec);
    if (dec != was || range) { dec_ = dec; if (has_drum_) drum_.format(places(lo_, hi_), dec_); }
    e(Prop::Framed, frame); shift_.edit(e); e(Prop::ValueColor, vrole_); e(Prop::Corner, corner_); corner_ = int16_t(clamp(int(corner_), 0, 1000));
    if (frame != boxed_) framed(frame);
    for (int i = 0; i < kMarks; ++i) {
        Limit& m = mark_[i];
        float at = m.at; Role ro = m.role; const SignalBase* s = m.in.s;
        e.group(Group::Limit);
        e(Prop::LimitAt, m.at); e(Prop::LimitSignal, m.in); e(Prop::LimitColor, m.role); e(Prop::LimitMark, m.m);
        if (at == m.at && ro == m.role && s == m.in.s) continue;
        marks_ = max(marks_, i + 1);
        if (m.role == Role::Background && ro == Role::Background) m.role = Role::Caution;
    }
    e.zones(zone_, zones_, 6, lo_, hi_);
    e.group(Group::Frame);
    e(Prop::AngleFrom, d0_); e(Prop::AngleTo, d1_); e(Prop::CenterX, cx_); e(Prop::CenterY, cy_); e(Prop::Radius, cr_);
    e(Prop::PointerFrom, p0_); e(Prop::PointerTo, head_ ? tip_ : p1_); e(Prop::X, bx_); e(Prop::Y, by_); e(Prop::W, bw_); e(Prop::H, bh_);
}
void FlatGauge::edit(Editor& e) {
    e.group(Group::Strip);
    e(Prop::Signal, in_[0]); e(Prop::Signal, in_[1]); e(Prop::Label, label); e(Prop::Text, unit_);
    if (!unit_) unit_ = "";
    float lo = lo_, hi = hi_;
    e(Prop::Low, lo_); e(Prop::High, hi_); e(Prop::Step, step_);
    if (lo != lo_ || hi != hi_) stretch(zone_, zones_, lo, hi, lo_, hi_);
    e(Prop::Readout, shown_); edit_decimals(e, dec_); e(Prop::ValueColor, vrole_); e(Prop::PointerColor, prole_); e(Prop::Shadow, shadow_);
    e(Prop::Weight, thick_); thick_ = int16_t(clamp(int(thick_), 10, 1000));
    for (int i = 0; i < 4; ++i) {
        Zone& m = lim_[i];
        Zone old = m;
        e.group(Group::Limit);
        e(Prop::LimitAt, m.from); e(Prop::LimitColor, m.role);
        if (m.from == old.from && m.role == old.role) continue;
        limits_ = max(limits_, i + 1);
        if (m.role == Role::Background && old.role == Role::Background) m.role = Role::Caution;
    }
    e.zones(zone_, zones_, 6, lo_, hi_);
}
void CylinderBars::edit(Editor& e) {     // ranges and signals: first the head, then the gas
    e.group(Group::Chart);
    edit_items(e, n_, kCylinders, [&](int i) { in_[i][0] = {}; in_[i][1] = {}; });
    for (int k = 0; k < 2; ++k) { e(Prop::Low, lo_[k]); e(Prop::High, hi_[k]); }
    e(Prop::LimitAt, limit_); e(Prop::Readout, shown_);
    for (const char*& t : name_) { e(Prop::Text, t); if (!t) t = ""; }
    for (int i = 0; i < n_; ++i) { e.group(Group::Row); e(Prop::Signal, in_[i][0]); e(Prop::Signal, in_[i][1]); }
    e.group(Group::Row);
    e(Prop::Signal, one_);
}
void StripGauge::edit(Editor& e) {
    e.group(Group::Strip);
    e(Prop::Signal, in_); e(Prop::Label, label);
    float lo = lo_, hi = hi_;
    e(Prop::Low, lo_); e(Prop::High, hi_);
    if (lo != lo_ || hi != hi_) stretch(zone_, zones_, lo, hi, lo_, hi_);
    e(Prop::Side, where_); edit_decimals(e, dec_);
    bool frame = boxed(), was = frame;
    e(Prop::Framed, frame);
    if (frame != was) framed(frame);
    e(Prop::ValueColor, vrole_); e(Prop::Arrow, arrow_); e(Prop::PointerColor, prole_); e(Prop::Shadow, shadow_);
    for (int i = 0; i < 4; ++i) {
        Zone& m = lim_[i];
        Zone old = m;
        e.group(Group::Limit);
        e(Prop::LimitAt, m.from); e(Prop::LimitColor, m.role);
        if (m.from == old.from && m.role == old.role) continue;
        limits_ = max(limits_, i + 1);
        if (m.role == Role::Background && old.role == Role::Background) m.role = Role::Caution;
    }
    e.zones(zone_, zones_, 6, lo_, hi_);
}
void SketchCore::edit(Editor& e) {
    static constexpr Group name[] = {Group::Caption, Group::Number, Group::Clock, Group::Line, Group::Box, Group::Area, Group::Tile, Group::Arrow, Group::Valve};
    for (int i = 0; i < n_; ++i) {
        E& q = items()[i];
        e.group(name[int(q.k)]);
        bool value = q.k == Kind::Value, text = q.k == Kind::Text, box = q.k == Kind::Box, area = box || q.k == Kind::Fill || q.k == Kind::Tile, line = q.k == Kind::Line;
        if (value || q.k == Kind::Clock) e(Prop::Signal, q.in);
        if (text || box || q.k == Kind::Tile) e(Prop::Text, q.t);
        if (box ? q.t && !*q.t : !q.t && (text || q.k == Kind::Tile)) q.t = box ? nullptr : "";
        if (value) {
            edit_decimals(e, q.dec); e(Prop::Plus, q.plus);
            float below = q.limit;
            e(Prop::Below, q.limit);
            if (below != q.limit) q.low = true;         // turns amber below this value
        }
        if (line) e(Prop::Weight, q.dec);
        if (box) { bool frame = !q.plus; e(Prop::Framed, frame); q.plus = !frame; }
        if (q.k == Kind::Arrow) { int d = q.w; e(Prop::Direction, d); q.w = int16_t(d & 3); }
        if (q.k == Kind::Valve) { bool up = q.w != 0; e(Prop::Upright, up); q.w = up; }
        e(Prop::Color, q.role);
        e(Prop::Flag, q.on);
        if (text || value) { e(Prop::Align, q.al); e(Prop::Size, q.size); q.size = clamp(q.size, 0.1f, 10.0f); }
        if (!value && q.k != Kind::Clock && q.k != Kind::Valve) {   // visible while a signal lies below a limit
            const SignalBase* s = q.in.s;
            e(Prop::ShownBy, q.in); e(Prop::ShownBelow, q.limit);
            if (s != q.in.s) q.cond = true;
        }
        e(Prop::X, q.x); e(Prop::Y, q.y);
        if (area) { e(Prop::W, q.w); e(Prop::H, q.h); int k = q.dec * 10; e(Prop::Corner, k); q.dec = int8_t(clamp(k, 0, 1000) / 10); }
        if (q.k == Kind::Fill) { int f = int(q.al); e(Prop::Finish, f); q.al = HAlign(clamp(f, 0, 2)); }
        if (line) { e(Prop::X2, q.w); e(Prop::Y2, q.h); }
    }
}
void ActionList::edit(Editor& e) {
    e.group(Group::List);
    e(Prop::Label, title_); e(Prop::Label, prefix_); e(Prop::Color, trole_); e(Prop::Color, what_);   // title, word on the left; colour of the title, of open steps
    if (title_ && !*title_) title_ = nullptr;
    if (prefix_ && !*prefix_) prefix_ = nullptr;
    edit_items(e, n_, kRows, [&](int i) { row_[i] = {"STEP", "ACTION", nullptr, &kNever, false}; });
    for (int i = 0; i < n_; ++i) {
        Row& r = row_[i];
        e.group(Group::Row);
        e(Prop::Text, r.what); e(Prop::Action, r.action); e(Prop::Result, r.result); e(Prop::Flag, r.done);
        if (!r.what) r.what = "";
        if (r.action && !*r.action) r.action = nullptr;
        if (r.result && !*r.result) r.result = nullptr;
    }
}
void KeyPanel::edit(Editor& e) {
    e.group(Group::Keys);
    edit_items(e, n_, kKeys, [&](int i) {       // like the last key, in the next free place
        K k = i ? k_[i - 1] : K{"", 0, 0, 200, 400, 0, Role::Background};
        k.t = "KEY"; k.v = int16_t(k.v + 1); k.role = Role::Background;
        if (i) k.x = int16_t(k.x + k.w + 10);
        if (k.x + k.w > 1001) { k.x = 0; k.y = int16_t(k.y + k.h + 20); }
        if (k.y + k.h > 1001) k.y = int16_t(max(0, 1000 - k.h));
        k_[i] = k;
    });
    const int* t = target_;
    e(Prop::Lamps, lamps_); e(Prop::Target, t); e(Prop::Corner, corner_); corner_ = int16_t(clamp(int(corner_), 0, 1000)); e(Prop::Finish, finish_);
    target_ = const_cast<int*>(t);
    for (int i = 0; i < n_; ++i) {
        K& k = k_[i];
        e.group(Group::Key);
        e(Prop::Text, k.t); e(Prop::Value, k.v); e(Prop::Color, k.role); e(Prop::X, k.x); e(Prop::Y, k.y); e(Prop::W, k.w); e(Prop::H, k.h);
        if (!k.t) k.t = "";
    }
}

void ValueField::edit(Editor& e) {
    e.group(Group::Number);
    e(Prop::Signal, in_); e(Prop::Text, name_); e(Prop::Text, unit_); edit_decimals(e, dec_);     // name, unit
    e(Prop::Places, places_); places_ = int8_t(clamp(int(places_), 1, 9));
    e(Prop::Framed, framed_); e(Prop::Plus, plus_); e(Prop::Thousands, thousands_);
    float below = below_;
    e(Prop::Below, below_);
    if (below != below_) low_ = true;
    e(Prop::Color, namer_); e(Prop::Color, value_); e(Prop::Color, unitr_); e(Prop::Color, frame_role_);      // name, number, unit, frame
    e(Prop::Flag, on_); e(Prop::Align, al_);
}

// ---- alerts, lights, texts ------------------------------------------------------------------

void MasterLight::edit(Editor& e) {
    e.group(Group::Lamp);
    e(Prop::Text, text_); e(Prop::Level, level_); e(Prop::Color, role_); e(Prop::Look, look_);
    if (text_ && !*text_) text_ = nullptr;
}
void AlertList::edit(Editor& e) { e.group(Group::Alerts); e(Prop::Items, most_); }
void AlertPanel::edit(Editor& e) {
    e.group(Group::Alerts);
    int n = count(), was = n;
    e(Prop::Items, n); n = clamp(n, 1, Alerts::kMax);
    e(Prop::Columns, cols_); cols_ = clamp(cols_, 1, 24);
    e(Prop::Look, look_); e(Prop::Unlit, unlit_);
    Own q[Alerts::kMax];
    bool other = was && n != was;
    for (int i = 0; i < n; ++i) {
        const Alert* a = i < was ? find(i) : nullptr;
        q[i] = shown_ && i < shown_ ? pick_[i] : Own{nullptr, a ? a->id : a_->count() ? (*a_)[i % a_->count()].id : uint8_t(0), Role::Background};
        Own old = q[i];
        const char *t = i < was ? words(i) : "", *shown = t;
        int id = q[i].id;
        e.group(Group::Alert);
        e(Prop::Text, t); e(Prop::Alert, id); e(Prop::Color, q[i].role);
        q[i].id = uint8_t(clamp(id, 0, 255));
        if (t != shown) q[i].text = t && *t ? t : nullptr;         // empty: the text of the alert again
        other = other || q[i].text != old.text || q[i].id != old.id || q[i].role != old.role;
    }
    if (!other) return;
    for (int i = 0; i < n; ++i) pick_[i] = q[i];
    shown_ = n;
}
void IndicatorLight::edit(Editor& e) { e.group(Group::Lamp); e(Prop::Label, label); e(Prop::Flag, src_); e(Prop::Color, role_); }
void TextField::edit(Editor& e) {
    e.group(Group::Caption);
    const char *t = now(), *old = t;
    e(Prop::Text, t);
    if (t != old) fixed_ = t ? t : "";
    e(Prop::Framed, framed_); e(Prop::Color, role_); e(Prop::Align, al_); e(Prop::Segments, seg_);
}
void SoftKeys::edit(Editor& e) {
    e.group(Group::Keys);
    edit_items(e, n_, kKeys, [&](int i) { t_[i] = "KEY"; });
    e(Prop::Edge, edge_); e(Prop::Target, act_);
    for (int i = 0; i < n_; ++i) { e.group(Group::Key); e(Prop::Text, t_[i]); if (!t_[i]) t_[i] = ""; }
}
void Checklist::edit(Editor& e) {
    e.group(Group::List);
    edit_items(e, n_, kRows, [&](int i) { t_[i] = "ITEM"; d_[i] = &kNever; });
    e(Prop::Label, label);
    for (int i = 0; i < n_; ++i) { e.group(Group::Row); e(Prop::Text, t_[i]); e(Prop::Flag, d_[i]); if (!t_[i]) t_[i] = ""; }
}

// ---- charts, maps, schematics ---------------------------------------------------------------

void BarChart::edit(Editor& e) {
    e.group(Group::Chart);
    edit_items(e, n_, kBars, [&](int i) { name_[i] = "BAR"; in_[i] = {}; });
    e(Prop::Label, label); edit_scale(e, sc_); e(Prop::Stacked, stacked_); e(Prop::Histogram, joined_); e(Prop::Normal, normal_);
    for (int i = 0; i < n_; ++i) { e.group(Group::Row); e(Prop::Signal, in_[i]); e(Prop::Text, name_[i]); if (!name_[i]) name_[i] = ""; }
    e.zones(sc_.zone, sc_.zones, 6, sc_.lo, sc_.hi);
}
void TrendGraph::edit(Editor& e) {
    e.group(Group::Chart);
    e(Prop::Signal, in_); e(Prop::Label, label); edit_scale(e, sc_); e(Prop::Seconds, span_); span_ = clamp(span_, 1.0f, 86400.0f);
    e(Prop::Filled, filled_);
    float old = limit_;
    e(Prop::LimitAt, limit_);
    if (old != limit_) has_limit_ = true;
}
void ScatterPlot::edit(Editor& e) {      // the horizontal axis comes first
    e.group(Group::Chart);
    e(Prop::Signal, x_); edit_scale(e, sx_); e(Prop::Signal, y_); edit_scale(e, sy_); e(Prop::Label, label); e(Prop::Seconds, period_);
    period_ = clamp(period_, 0.05f, 3600.0f);
}
void PieChart::edit(Editor& e) {
    e.group(Group::Chart);
    edit_items(e, n_, kParts, [&](int i) { name_[i] = "PART"; in_[i] = {}; });
    e(Prop::Label, label);
    for (int i = 0; i < n_; ++i) { e.group(Group::Row); e(Prop::Signal, in_[i]); e(Prop::Text, name_[i]); if (!name_[i]) name_[i] = ""; }
}
void PolarProfile::edit(Editor& e) {
    e.group(Group::Chart);
    edit_items(e, n_, kAxes, [&](int i) { name_[i] = "AXIS"; norm_[i] = 100; in_[i] = {}; });
    for (int i = 0; i < n_; ++i) {
        e.group(Group::Row);
        e(Prop::Signal, in_[i]); e(Prop::Text, name_[i]); e(Prop::Normal, norm_[i]);
        if (!name_[i]) name_[i] = "";
        if (!(absf(norm_[i]) > 1e-6f)) norm_[i] = 1;
    }
}
void HoverDisplay::edit(Editor& e) {     // speed, acceleration, position, each ahead and right; then the full scales in knots and metres
    e.group(Group::Map);
    e(Prop::Signal, vx_); e(Prop::Signal, vy_); e(Prop::Signal, ax_); e(Prop::Signal, ay_); e(Prop::Signal, px_); e(Prop::Signal, py_); e(Prop::Range, kt_); e(Prop::Range, m_);
    kt_ = max(kt_, 0.1f); m_ = max(m_, 0.1f);
}
void TacticalMap::edit(Editor& e) { e.group(Group::Map); e(Prop::Signal, h_); e(Prop::Range, range_); e(Prop::Grid, grid_); range_ = max(range_, 1.0f); }
void SensorScope::edit(Editor& e) { e.group(Group::Map); e(Prop::Sweep, sw_); e(Prop::Range, range_); e(Prop::Degrees, az_); range_ = max(range_, 1.0f); az_ = clamp(az_, 5.0f, 90.0f); }
void Mimic::edit(Editor& e) {
    for (int i = 0; i < n_; ++i) {
        Part& p = p_[i];
        e.group(p.k == Kind::Valve ? Group::Valve : p.k == Kind::Pipe ? Group::Line : Group::Part);
        if (p.k == Kind::Tank) { e(Prop::Signal, p.in); e(Prop::High, p.full); p.full = max(p.full, 1e-3f); } else e(Prop::Flag, p.on);
        if (p.k != Kind::Pipe) e(Prop::Text, p.name);
        e(Prop::X, p.x); e(Prop::Y, p.y);
        if (p.k == Kind::Tank) { e(Prop::W, p.w); e(Prop::H, p.h); }
        if (p.k == Kind::Pipe) { e(Prop::X2, p.w); e(Prop::Y2, p.h); }
        if (p.k == Kind::Valve) { bool up = p.w != 0; e(Prop::Upright, up); p.w = up; }
    }
}

// ---- own graphics ---------------------------------------------------------------------------

void DrawCore::edit(Editor& e) {
    e.group(Group::Shape);
    e(Prop::Filled, filled_); e(Prop::FillColor, fill_); e(Prop::Lined, lined_); e(Prop::Color, line_); e(Prop::Size, weight_); weight_ = clamp(weight_, 0.1f, 200.0f);
    if (form_ == Form::Rect || form_ == Form::Path) e(Prop::Dashed, dashed_);
    if (form_ == Form::Rect) { e(Prop::Corner, corner_); corner_ = int16_t(clamp(int(corner_), 0, 1000)); e(Prop::Finish, finish_); }
    if (form_ == Form::Path) { e(Prop::Closed, closed_); e(Prop::Smooth, smooth_); e(Prop::Head, arrow_); }
    e(Prop::Angle, turn_); e(Prop::Flag, on_);
    e.group(Group::Scale);
    e(Prop::Signal, in_); e(Prop::Motion, motion_);
    float lo = lo_, hi = hi_;
    e(Prop::Low, lo_); e(Prop::High, hi_);
    if (lo != lo_ || hi != hi_) stretch(zone_, zones_, lo, hi, lo_, hi_);
    e(Prop::AngleFrom, a0_); e(Prop::AngleTo, a1_); e(Prop::CenterX, cx_); e(Prop::CenterY, cy_);
    if (form_ != Form::Path) { e(Prop::W, w_); e(Prop::H, h_); }
    e.zones(zone_, zones_, 3, lo_, hi_);
    int16_t* p = points();
    for (int i = 0; p && i < n_; ++i) { e.group(Group::Point); e(Prop::X, p[i * 2]); e(Prop::Y, p[i * 2 + 1]); }
}

}  // namespace rmui
