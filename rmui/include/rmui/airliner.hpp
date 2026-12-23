// Airliner displays in the manner of ECAM and EICAS: engine gauges, synoptics, action lists, flaps.
// Positions inside an instrument are per mille of its bounds.
#pragma once
#include "instruments.hpp"

namespace rmui {

// Round gauge with free ends, coloured arc sections, limit marks and a boxed value.
class EngineGauge : public Base<EngineGauge> {
public:
    enum class Mark : uint8_t { Tick, Block, Dot, Vee };
    static constexpr int kNumerals = 8, kMarks = 4;
    template <class U> explicit EngineGauge(Signal<U>& v) { in_.s = &v; }
    EngineGauge& scale(float lo, float hi, float step = 0) { lo_ = lo; hi_ = hi; step_ = step; return *this; }  // step = distance of the marks, 0 = none
    // Numerals at these values, each divided by `unit`: numerals(10, 40, 100) prints 4 and 10.
    template <class... V> EngineGauge& numerals(float unit, V... v) { div_ = unit; (numeral(float(v)), ...); return *this; }
    EngineGauge& arc(float from_deg, float to_deg) { d0_ = from_deg; d1_ = to_deg; return *this; }              // clockwise, 0 = up
    EngineGauge& dial(int cx, int cy, int r) { cx_ = int16_t(cx); cy_ = int16_t(cy); cr_ = int16_t(r); return *this; }   // radius in per mille of the width
    EngineGauge& ring(Role r) { ring_ = r; return *this; }
    EngineGauge& pointer(int from, int to, Role r = Role::Normal) { p0_ = int16_t(from); p1_ = int16_t(to); prole_ = r; return *this; }  // per mille of the radius
    EngineGauge& wedge() { wedge_ = true; return pointer(0, 1000, Role::Primary); }                             // area from the scale start to the value
    EngineGauge& zone(float a, float b, Role r) { return zone(Zone{a, b, r}); }
    EngineGauge& zone(Zone z) { if (zones_ < 6) zone_[zones_++] = z; return *this; }
    EngineGauge& automatic() { auto_ = true; return *this; }     // marks and numerals follow the range
    EngineGauge& limit(float v, Role r, Mark m = Mark::Tick) { if (marks_ < kMarks) mark_[marks_++] = {{}, v, r, m}; return *this; }
    template <class U> EngineGauge& bug(Signal<U>& v, Role r = Role::Command, Mark m = Mark::Dot) {
        if (marks_ < kMarks) { mark_[marks_] = {{}, 0, r, m}; mark_[marks_++].in.s = &v; }
        return *this;
    }
    EngineGauge& readout(int decimals, int x, int y, int w, int h, bool framed = true) {
        dec_ = decimals; bx_ = int16_t(x); by_ = int16_t(y); bw_ = int16_t(w); bh_ = int16_t(h); boxed_ = framed;
        return *this;
    }
    EngineGauge& values(Role r) { vrole_ = r; return *this; }
    EngineGauge& drum(Drum d) { drum_ = d; has_drum_ = true; return *this; }                                    // rolling digits in the value box
    Vec natural() const override { return {12, 12}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
private:
    struct Limit { Input in; float at; Role role; Mark m; };
    void numeral(float v) { if (nums_ < kNumerals) num_[nums_++] = v; }
    float angle(float v) const { return d0_ + (clamp(v, min(lo_, hi_), max(lo_, hi_)) - lo_) / (hi_ - lo_) * (d1_ - d0_); }
    Role state_role(Role normal) const;
    Input in_;
    Digits digits_;
    Drum drum_;
    float lo_ = 0, hi_ = 100, step_ = 0, div_ = 1, d0_ = 225, d1_ = 495, num_[kNumerals] = {}, R_ = 1;
    Zone zone_[6];
    Limit mark_[kMarks];
    int nums_ = 0, zones_ = 0, marks_ = 0, dec_ = 0, ndec_ = 0;
    int16_t cx_ = 500, cy_ = 500, cr_ = 420, bx_ = 0, by_ = 0, bw_ = 0, bh_ = 0, p0_ = 0, p1_ = 1080;
    Role ring_ = Role::Primary, prole_ = Role::Normal, vrole_ = Role::Normal;
    bool wedge_ = false, boxed_ = false, has_drum_ = false, auto_ = false;
    Vec c_{0, 0};
};

// The usual engine gauge, ready to use: EngineDial{egt}.range(0, 1000).warning(850)
struct EngineDial : EngineGauge {
    template <class U> explicit EngineDial(Signal<U>& v, int decimals = 0) : EngineGauge(v) { dial(460, 450, 400).arc(240, 480).automatic().readout(decimals, 480, 720, 500, 160); }
};

// Short straight scale without numerals: coloured line, limits, triangle or arrow, value.
class StripGauge : public Base<StripGauge> {
public:
    enum class Value : uint8_t { None, Below, Left, Right };
    template <class U> explicit StripGauge(Signal<U>& v) { in_.s = &v; }
    StripGauge& scale(float lo, float hi, float = 0) { lo_ = lo; hi_ = hi; return *this; }
    StripGauge& zone(float a, float b, Role r) { return zone(Zone{a, b, r}); }
    StripGauge& zone(Zone z) { if (zones_ < 6) zone_[zones_++] = z; return *this; }
    StripGauge& limit(float v, Role r) { if (limits_ < 4) lim_[limits_++] = {v, v, r}; return *this; }
    StripGauge& arrow(Role r) { arrow_ = true; prole_ = r; return *this; }
    StripGauge& readout(Value where, int decimals = 0, Role r = Role::Primary) { where_ = where; dec_ = decimals; vrole_ = r; return *this; }
    Vec natural() const override { return where_ == Value::Left || where_ == Value::Right ? Vec{7, 6} : Vec{5, 10}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
private:
    Input in_;
    Digits digits_;
    float lo_ = 0, hi_ = 100;
    Zone zone_[6], lim_[4];
    int zones_ = 0, limits_ = 0, dec_ = 0;
    Role prole_ = Role::Primary, vrole_ = Role::Primary;
    Value where_ = Value::None;
    bool arrow_ = false;
};

// Free lettering, live numbers, lines and symbols on one layer: synoptic pages, units, captions.
// Modifiers such as when() apply to the element added last.
class Sketch : public Base<Sketch> {
public:
    static constexpr int kMax = 80;
    enum class Dir : uint8_t { Up, Right, Down, Left };
    Sketch& text(int x, int y, const char* t, Role r = Role::Primary, HAlign a = HAlign::Center, float size = 1) {
        E& e = add(Kind::Text, x, y, 0, 0, r); e.t = t; e.al = a; e.size = size; return *this;
    }
    template <class U> Sketch& value(int x, int y, Signal<U>& v, int decimals = 0, Role r = Role::Normal, HAlign a = HAlign::Right, float size = 1) {
        E& e = add(Kind::Value, x, y, 0, 0, r); e.in.s = &v; e.dec = int8_t(decimals); e.al = a; e.size = size; return *this;
    }
    template <class U> Sketch& clock(int x, int y, Signal<U>& seconds, Role r = Role::Primary, HAlign a = HAlign::Right) {
        E& e = add(Kind::Clock, x, y, 0, 0, r); e.in.s = &seconds; e.al = a; return *this;
    }
    Sketch& line(int x0, int y0, int x1, int y1, Role r = Role::Secondary, int weight = 2) { add(Kind::Line, x0, y0, x1, y1, r).dec = int8_t(weight); return *this; }
    Sketch& box(int x, int y, int w, int h, Role r = Role::Primary, const char* title = nullptr) { add(Kind::Box, x, y, w, h, r).t = title; return *this; }
    Sketch& fill(int x, int y, int w, int h, Role r = Role::Shade) { add(Kind::Fill, x, y, w, h, r); return *this; }
    Sketch& tile(int x, int y, int w, int h, const char* t, Role r = Role::Caution) { add(Kind::Tile, x, y, w, h, r).t = t; return *this; }   // '\n' starts a second line
    Sketch& arrow(int x, int y, Dir d, Role r = Role::Primary) { add(Kind::Arrow, x, y, int(d), 0, r); return *this; }
    // Circle on a pipe: the bar lies along the pipe when open, across it when closed.
    Sketch& valve(int x, int y, bool vertical_pipe, const bool& open, Role r = Role::Normal) { add(Kind::Valve, x, y, vertical_pipe, 0, r).on = &open; return *this; }
    Sketch& when(const bool& shown) { last().on = &shown; return *this; }
    template <class U> Sketch& when_below(Signal<U>& v, float limit) { last().in.s = &v; last().limit = limit; last().cond = true; return *this; }
    Sketch& caution_below(float limit) { last().limit = limit; last().low = true; return *this; }
    Sketch& plus() { last().plus = true; return *this; }     // "+15"
    Vec natural() const override { return {40, 40}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    bool overlay() const override { return true; }
private:
    enum class Kind : uint8_t { Text, Value, Clock, Line, Box, Fill, Tile, Arrow, Valve };
    struct E {
        Kind k = Kind::Text; Role role = Role::Primary; HAlign al = HAlign::Center; int8_t dec = 0;
        int16_t x = 0, y = 0, w = 0, h = 0;
        const char* t = nullptr; const bool* on = nullptr;
        Input in; Digits d; float limit = 0, size = 1, room = 0.85f;
        bool state = true, cond = false, low = false, plus = false;
    };
    E& add(Kind k, int x, int y, int w, int h, Role r);
    E& last() { return e_[n_ ? n_ - 1 : 0]; }
    Vec pt(int x, int y) const { return {float(bounds.x) + float(bounds.w) * float(x) / 1000, float(bounds.y) + float(bounds.h) * float(y) / 1000}; }
    float room(int i, float base) const;
    E e_[kMax];
    int n_ = 0;
    bool full_ = false;
};

// Title and steps with dot leaders. An open step shows the action, a finished one the result.
class ActionList : public Base<ActionList> {
public:
    static constexpr int kRows = 10;
    ActionList& title(const char* t, Role r) { title_ = t; trole_ = r; return *this; }
    ActionList& prefix(const char* t, bool underlined = true) { prefix_ = t; under_ = underlined; return *this; }   // left of all steps
    ActionList& step(const char* what, const char* action, const bool& done, const char* result = nullptr) {
        if (n_ < kRows) row_[n_++] = {what, action, result, &done, false};
        return *this;
    }
    ActionList& pending(Role what) { what_ = what; return *this; }
    Vec natural() const override { return {26, 1.7f * float(n_ + (title_ ? 1 : 0)) + 0.6f}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override { for (int i = 0; i < n_; ++i) row_[i].state = *row_[i].done; }
    void draw(Canvas&, const Style&) const override;
private:
    struct Row { const char *what, *action, *result; const bool* done; bool state; } row_[kRows];
    const char *title_ = nullptr, *prefix_ = nullptr;
    Role trole_ = Role::Warning, what_ = Role::Advisory;
    bool under_ = true;
    int n_ = 0;
};

// Slats to the left, flaps to the right of the wing, with a mark at every detent. Signals in percent.
class FlapIndicator : public Base<FlapIndicator> {
public:
    FlapIndicator(Signal<Percent>& slats, Signal<Percent>& flaps, const char* const& lever) : txt_(&lever) { s_.s = &slats; f_.s = &flaps; }
    Vec natural() const override { return {14, 7}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t now, const Style&) override { s_.latch(now); f_.latch(now); cur_ = *txt_; }
    void draw(Canvas&, const Style&) const override;
private:
    const char* const* txt_;
    const char* cur_ = nullptr;
    Input s_, f_;
};

// Climb rate beside an altitude tape; the scale is stretched around zero.
class VerticalSpeed : public Base<VerticalSpeed> {
public:
    explicit VerticalSpeed(Signal<FeetPerMinute>& v) { in_.s = &v; }
    Vec natural() const override { return {4, 14}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t now, const Style&) override { in_.latch(now); }
    void draw(Canvas&, const Style&) const override;
private:
    Input in_;
};

// Four dots and a diamond: localizer or glide path, -2 .. 2 dots. Vertical when higher than wide.
class DeviationScale : public Base<DeviationScale> {
public:
    explicit DeviationScale(Signal<Scalar>& dots) { in_.s = &dots; }
    Vec natural() const override { return {2, 10}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t now, const Style&) override { in_.latch(now); }
    void draw(Canvas&, const Style&) const override;
private:
    Input in_;
};

// Upper part of a compass card.
class CompassArc : public Base<CompassArc> {
public:
    explicit CompassArc(Signal<Degrees>& heading) { h_.s = &heading; }
    CompassArc& bug(Signal<Degrees>& b) { b_.s = &b; return *this; }
    Vec natural() const override { return {18, 7}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t now, const Style&) override { h_.latch(now); b_.latch(now); }
    void draw(Canvas&, const Style&) const override;
private:
    Input h_, b_;
    float R_ = 1;
};

// Keys with a lamp. A touch writes the key's value to `target`; the key of the current value is lit.
class KeyPanel : public Base<KeyPanel> {
public:
    static constexpr int kKeys = 20;
    explicit KeyPanel(int& target) : target_(&target) {}
    KeyPanel& key(const char* text, int x, int y, int w, int h, int value = -1, Role r = Role::Background) {   // value -1: no function
        if (n_ < kKeys) k_[n_++] = {text, int16_t(x), int16_t(y), int16_t(w), int16_t(h), int16_t(value), r};
        return *this;
    }
    KeyPanel& lamps(bool on) { lamps_ = on; return *this; }
    Vec natural() const override { return {40, 15}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override { cur_ = *target_; }
    void draw(Canvas&, const Style&) const override;
    bool touch(Vec p) override;
private:
    struct K { const char* t; int16_t x, y, w, h, v; Role role; } k_[kKeys];
    Rect cap(const K& k) const { return {bounds.x + bounds.w * k.x / 1000, bounds.y + bounds.h * k.y / 1000, bounds.w * k.w / 1000, bounds.h * k.h / 1000}; }
    int* target_;
    int n_ = 0, cur_ = -1;
    bool lamps_ = true;
};

}  // namespace rmui
