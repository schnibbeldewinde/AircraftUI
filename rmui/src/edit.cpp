// The adjustable properties of every instrument, in the order in which set() counts them.
#include "rmui/display.hpp"
#include "rmui/airliner.hpp"

namespace rmui {

void Change::input(Prop p, Input& in) { if (mine(p, Kind::Signal)) { in.s = s_; in.v = {}; } }

bool Instrument::change(Change c) {
    edit(c);
    if (frame_) frame_->changed(c.done);
    return c.done;
}

// ---- finished blocks -----------------------------------------------------------------

template <class F> void Frame::each(F f) const { for (Instrument* e = d_->pages_[root_].first_; e; e = e->next_) if (holds(*e)) f(*e); }
void Frame::edit(Editor& e) { each([&](Instrument& i) { i.edit(e); }); }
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
    e(Prop::Readout, readout_); edit_decimals(e, dec_);
    e.zones(sc_.zone, sc_.zones, 6, sc_.lo, sc_.hi);
}
void LinearScale::edit(Editor& e) {
    e.group(Group::Scale);
    e(Prop::Signal, in_); e(Prop::Label, label); edit_scale(e, sc_);
    e(Prop::Bar, bar_); e(Prop::Readout, readout_); edit_decimals(e, dec_);
    e.zones(sc_.zone, sc_.zones, 6, sc_.lo, sc_.hi);
}
void Tape::edit(Editor& e) {
    e.group(Group::Tape);
    e(Prop::Signal, in_); e(Prop::Command, bug_); e(Prop::Trend, trend_); e(Prop::Label, label);
    e(Prop::Window, win_); e(Prop::Low, lo_); e(Prop::High, hi_);
    e(Prop::Mirrored, mirror_); e(Prop::Shaded, shaded_); e(Prop::Thousands, thousands_);
    e.zones(sc_.zone, sc_.zones, 6, lo_, hi_);
}
void CounterPointer::edit(Editor& e) {
    e.group(Group::Scale);
    e(Prop::Signal, in_); e(Prop::Command, cmd_); e(Prop::Label, label); e(Prop::High, turn_); e(Prop::Thousands, thousands_);
}
void Readout::edit(Editor& e) {
    e.group(Group::Number);
    e(Prop::Signal, in_); e(Prop::Label, label); edit_decimals(e, dec_); e(Prop::Thousands, thousands_); e(Prop::Framed, framed_);
}
void Table::edit(Editor& e) {
    for (int i = 0; i < n_; ++i) { e.group(Group::Row); e(Prop::Signal, row_[i].in); e(Prop::Text, row_[i].name); edit_decimals(e, row_[i].dec); }
}

// ---- attitude and navigation ------------------------------------------------------------

void Attitude::edit(Editor& e) {
    e.group(Group::Horizon);
    e(Prop::Pitch, p_); e(Prop::Bank, r_); e(Prop::Slip, slip_);
    e(Prop::Command, fp_); e(Prop::Command, fr_);       // command bars: pitch, bank
    e(Prop::Degrees, fov_); e(Prop::BankScale, bank_); e(Prop::Ladder, ladder_); e(Prop::Round, round_);
}
void Hsi::edit(Editor& e) {
    e.group(Group::Compass);
    e(Prop::Signal, h_); e(Prop::Course, crs_); e(Prop::Deviation, dev_); e(Prop::Bearing, brg_); e(Prop::Command, bug_);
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
    bool shown = !hidden_;
    e(Prop::Readout, shown); hidden_ = !shown;
    int dec = has_drum_ ? drum_.decimals() : dec_, was = dec;
    edit_decimals(e, dec);
    if (dec != was || range) { dec_ = dec; if (has_drum_) drum_.format(places(lo_, hi_), dec_); }
    e(Prop::Framed, boxed_); e(Prop::ValueColor, vrole_); e(Prop::Wedge, wedge_); e(Prop::PointerColor, prole_); e(Prop::RingColor, ring_);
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
    e(Prop::PointerFrom, p0_); e(Prop::PointerTo, p1_); e(Prop::X, bx_); e(Prop::Y, by_); e(Prop::W, bw_); e(Prop::H, bh_);
}
void StripGauge::edit(Editor& e) {
    e.group(Group::Strip);
    e(Prop::Signal, in_); e(Prop::Label, label);
    float lo = lo_, hi = hi_;
    e(Prop::Low, lo_); e(Prop::High, hi_);
    if (lo != lo_ || hi != hi_) stretch(zone_, zones_, lo, hi, lo_, hi_);
    e(Prop::Side, where_); edit_decimals(e, dec_); e(Prop::ValueColor, vrole_); e(Prop::Arrow, arrow_); e(Prop::PointerColor, prole_);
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
        if (q.k == Kind::Arrow) { int d = q.w; e(Prop::Direction, d); q.w = int16_t(d & 3); }
        if (q.k == Kind::Valve) { bool up = q.w != 0; e(Prop::Upright, up); q.w = up; }
        e(Prop::Color, q.role);
        if (q.k == Kind::Valve ? true : !q.cond) e(Prop::Flag, q.on);
        if (text || value) { e(Prop::Align, q.al); e(Prop::Size, q.size); q.size = clamp(q.size, 0.1f, 10.0f); }
        e(Prop::X, q.x); e(Prop::Y, q.y);
        if (area) { e(Prop::W, q.w); e(Prop::H, q.h); }
        if (line) { e(Prop::X2, q.w); e(Prop::Y2, q.h); }
    }
}
void ActionList::edit(Editor& e) {
    e.group(Group::List);
    e(Prop::Label, title_); e(Prop::Label, prefix_); e(Prop::Color, trole_); e(Prop::Color, what_);   // title, word on the left; colour of the title, of open steps
    if (title_ && !*title_) title_ = nullptr;
    if (prefix_ && !*prefix_) prefix_ = nullptr;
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
    e(Prop::Lamps, lamps_);
    for (int i = 0; i < n_; ++i) {
        K& k = k_[i];
        e.group(Group::Key);
        e(Prop::Text, k.t); e(Prop::Value, k.v); e(Prop::Color, k.role); e(Prop::X, k.x); e(Prop::Y, k.y); e(Prop::W, k.w); e(Prop::H, k.h);
        if (!k.t) k.t = "";
    }
}

}  // namespace rmui
