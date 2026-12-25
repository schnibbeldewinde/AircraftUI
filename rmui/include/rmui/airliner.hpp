// Airliner displays in the manner of ECAM and EICAS: engine gauges, synoptics, action lists, flaps.
// Positions inside an instrument are per mille of its bounds.
#pragma once
#include "instruments.hpp"

namespace rmui {

// Round gauge with free ends, coloured arc sections, limit marks and a boxed value.
class EngineGauge : public Base<EngineGauge> {
public:
    enum class Mark : uint8_t { Tick, Block, Dot, Vee, Inside };   // Inside: a tick that ends at the scale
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
    EngineGauge& arrow(Role r = Role::Primary, int tip = 0) { head_ = true; prole_ = r; tip_ = int16_t(tip); return *this; }   // solid triangle that points at the scale from inside; the name stands in the middle. tip: per mille of the radius, 0 = at the band
    EngineGauge& shadow(Shadow k = Shadow::Edge) { shadow_ = k; return *this; }                                 // dark border or shadow behind the pointer, sets it off from the band
    EngineGauge& band(int width) { band_ = int16_t(width); return *this; }                                      // width of the coloured sections, per mille of the radius; negative: inside the scale line; 0 = as the line
    EngineGauge& face(bool on = true) { face_ = on; return *this; }                                             // filled black dial with a rim, closed by a straight edge below the value; for a coloured background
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
    EngineGauge& framed(bool on = true) { boxed_ = on; if (!on) drum_.outline(false); return *this; }
    EngineGauge& corner(int k) { corner_ = int16_t(k); return *this; }                                          // of the value box: 0 sharp ... 1000 fully round
    EngineGauge& digits(float right, float down, float size = 0) { shift_.set(right, down, size); return *this; }   // moves and resizes the number, see DigitShift
    EngineGauge& values(Role r) { vrole_ = r; return *this; }
    EngineGauge& drum(Drum d) { drum_ = d; has_drum_ = true; return *this; }                                    // rolling digits in the value box
    Vec natural() const override { return {12, 12}; }
    bool rigid() const override { return true; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    struct Limit { Input in; float at = 0; Role role = Role::Background; Mark m = Mark::Tick; };
    int box() const { return hidden_ || shift_.hidden() ? 0 : bw_; }
    float number_width(const Style& s, float th) const;               // of the widest number, with a margin
    Rect design_box(const Style& s, float& th, bool& grown) const;    // at least as large as given, larger when the number needs it
    Rect value_box(const Style& s, float& th, bool& grown) const;     // the same after digits()
    void numeral(float v) { if (nums_ < kNumerals) num_[nums_++] = v; }
    float angle(float v) const { return d0_ + (clamp(v, min(lo_, hi_), max(lo_, hi_)) - lo_) / (hi_ - lo_) * (d1_ - d0_); }
    Role state_role(Role normal) const;
    Input in_;
    Digits digits_;
    Drum drum_;
    float lo_ = 0, hi_ = 100, step_ = 0, div_ = 1, d0_ = 225, d1_ = 495, num_[kNumerals] = {}, R_ = 1;
    DigitShift shift_;
    Zone zone_[6];
    Limit mark_[kMarks];
    int nums_ = 0, zones_ = 0, marks_ = 0, dec_ = 0, ndec_ = 0;
    int16_t cx_ = 500, cy_ = 500, cr_ = 420, bx_ = 0, by_ = 0, bw_ = 0, bh_ = 0, p0_ = 0, p1_ = 1080;
    Role ring_ = Role::Primary, prole_ = Role::Normal, vrole_ = Role::Normal;
    int16_t band_ = 0, tip_ = 0, corner_ = 0;
    Shadow shadow_ = Shadow::None;
    bool wedge_ = false, boxed_ = false, has_drum_ = false, auto_ = false, fixed_ = false, hidden_ = false, head_ = false, face_ = false;
    Vec c_{0, 0};
};

// The usual engine gauge, ready to use: EngineDial{egt}.range(0, 1000).warning(850)
struct EngineDial : EngineGauge {
    template <class U> explicit EngineDial(Signal<U>& v, int decimals = 0) : EngineGauge(v) { dial(460, 450, 400).arc(240, 480).automatic().readout(decimals, 480, 720, 500, 160); }
};

// Round gauge with a triangle at the inner edge, a coloured band and the value in a field that closes the dial at the bottom.
// named("ITT\n^C") stands in the middle, '\n' starts a second line: RoundGauge{itt}.range(0, 1000).zone(400, 780, Role::Normal).limit(800, Role::Warning)
struct RoundGauge : EngineGauge {
    template <class U> explicit RoundGauge(Signal<U>& v, int decimals = 0) : EngineGauge(v) {
        dial(500, 610, 480).arc(255, 465).band(-80).arrow().face().readout(decimals, 220, 750, 560, 240);
    }
    Vec natural() const override { return {11, 9}; }
};

// Flat horizontal scale: coloured line, limits, triangle above it; name below, value and unit at the right.
// With second() it serves two engines: the values at both sides of the name, marker L above and R below the line.
class FlatGauge : public Base<FlatGauge> {
public:
    template <class U> explicit FlatGauge(Signal<U>& v) : unit_(U::name) { in_[0].s = &v; }
    template <class U> FlatGauge& second(Signal<U>& v) { in_[1].s = &v; return *this; }
    FlatGauge& scale(float lo, float hi, float step = 0) { lo_ = lo; hi_ = hi; step_ = step; return *this; }   // step = distance of the numerals, 0 = none
    FlatGauge& zone(float a, float b, Role r) { return zone(Zone{a, b, r}); }
    FlatGauge& zone(Zone z) { if (zones_ < 6) zone_[zones_++] = z; return *this; }
    FlatGauge& limit(float v, Role r) { if (limits_ < 4) lim_[limits_++] = {v, v, r}; return *this; }
    FlatGauge& unit(const char* t) { unit_ = t; return *this; }
    FlatGauge& readout(bool on = true, int decimals = 0, Role r = Role::Primary) { shown_ = on; dec_ = decimals; vrole_ = r; return *this; }
    FlatGauge& pointer(Role r) { prole_ = r; return *this; }
    FlatGauge& shadow(Shadow k = Shadow::Edge) { shadow_ = k; return *this; }    // behind the markers
    FlatGauge& thick(int percent) { thick_ = int16_t(percent); return *this; }    // of the line, 100 = as designed
    Vec natural() const override { return {16, in_[1] ? step_ > 0 ? 5.7f : 4.7f : step_ > 0 && label ? 4.1f : 3.1f}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Role state_role(float v) const;
    Input in_[2];
    Digits digits_[2];
    const char* unit_;
    float lo_ = 0, hi_ = 100, step_ = 0;
    Zone zone_[6], lim_[4];
    int zones_ = 0, limits_ = 0, dec_ = 0;
    Role prole_ = Role::Primary, vrole_ = Role::Primary;
    Shadow shadow_ = Shadow::None;
    int16_t thick_ = 100;
    bool shown_ = true;
};

// Two temperatures of every cylinder side by side, each with its own range: cylinder head and exhaust gas.
// Above them the highest value of each kind. A bar below the numbers marks the hottest cylinder, a line the limit of the first kind.
class CylinderBars : public Base<CylinderBars> {
public:
    static constexpr int kCylinders = 8;
    template <class U, class V> CylinderBars& cylinder(Signal<U>& head, Signal<V>& gas) { if (n_ < kCylinders) { in_[n_][0].s = &head; in_[n_++][1].s = &gas; } return *this; }
    CylinderBars& head(float lo, float hi, float limit = 0) { lo_[0] = lo; hi_[0] = hi; limit_ = limit; return *this; }
    CylinderBars& gas(float lo, float hi) { lo_[1] = lo; hi_[1] = hi; return *this; }
    template <class U> CylinderBars& single(Signal<U>& v) { one_.s = &v; return *this; }                                   // one more bar in the range of gas(), for instance the turbine inlet
    CylinderBars& names(const char* head, const char* gas, const char* single = "TIT") { name_[0] = head; name_[1] = gas; name_[2] = single; return *this; }
    CylinderBars& readout(bool on = true) { shown_ = on; return *this; }
    Vec natural() const override { return {float(n_) * 2.4f + (one_ ? 1.6f : 0) + 0.4f, 11}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input in_[kCylinders][2], one_;
    Digits digits_[3];
    int hot_[2] = {-1, -1};         // hottest cylinder of each kind
    const char* name_[3] = {"CHT", "EGT", "TIT"};
    bool shown_ = true;
    float lo_[2] = {0, 0}, hi_[2] = {500, 1700}, limit_ = 0;
    int n_ = 0;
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
    StripGauge& shadow(Shadow k = Shadow::Edge) { shadow_ = k; return *this; }   // behind the triangle
    StripGauge& readout(Value where, int decimals = 0, Role r = Role::Primary) { where_ = where; dec_ = decimals; vrole_ = r; return *this; }
    StripGauge& framed(bool on = true) { outline_ = on; return *this; }   // without this call: a frame beside the scale, none below it
    Vec natural() const override { return where_ == Value::Left || where_ == Value::Right ? Vec{7, 6} : Vec{5, 10}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input in_;
    Digits digits_;
    float lo_ = 0, hi_ = 100;
    Zone zone_[6], lim_[4];
    int zones_ = 0, limits_ = 0, dec_ = 0;
    Role prole_ = Role::Primary, vrole_ = Role::Primary;
    bool boxed() const { return outline_ < 0 ? where_ == Value::Left || where_ == Value::Right : outline_ > 0; }
    Value where_ = Value::None;
    Shadow shadow_ = Shadow::None;
    int8_t outline_ = -1;   // -1: as designed
    bool arrow_ = false;
};

// Free lettering, live numbers, lines and symbols on one layer: synoptic pages, units, captions.
// SketchCore draws; SketchOf<N> holds up to N elements, so that a single symbol stays small.
class SketchCore : public Instrument {
public:
    enum class Dir : uint8_t { Up, Right, Down, Left };
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
    bool overlay() const override { return true; }
protected:
    enum class Kind : uint8_t { Text, Value, Clock, Line, Box, Fill, Tile, Arrow, Valve };
    struct E {   // an area keeps its Finish in `al`
        Kind k = Kind::Text; Role role = Role::Primary; HAlign al = HAlign::Center; int8_t dec = 0;
        int16_t x = 0, y = 0, w = 0, h = 0;
        const char* t = nullptr; const bool* on = nullptr;
        Input in; Digits d; float limit = 0, size = 1, room = 0.85f;
        bool state = true, cond = false, low = false, plus = false;   // plus: with a plus sign; for a box: without its line (no field of its own, to save RAM)
    };
    ~SketchCore() = default;
    virtual E* items() const = 0;
    E& add(Kind k, int x, int y, int w, int h, Role r);
    E& last() { return items()[n_ ? n_ - 1 : 0]; }
    int cap_ = 0;     // size of the array behind items()
private:
    Vec pt(int x, int y) const { return {float(bounds.x) + float(bounds.w) * float(x) / 1000, float(bounds.y) + float(bounds.h) * float(y) / 1000}; }
    float room(int i, float base) const;
    int n_ = 0;
    bool full_ = false;
};
// Modifiers such as when() apply to the element added last.
template <int N>
class SketchOf : public Base<SketchOf<N>, SketchCore> {
    using Kind = SketchCore::Kind;
    using E = SketchCore::E;
public:
    static constexpr int kMax = N;
    using Dir = SketchCore::Dir;
    SketchOf() { this->cap_ = N; }
    using Base<SketchOf<N>, SketchCore>::text;     // text(factor): size of all lettering
    SketchOf& text(int x, int y, const char* t, Role r = Role::Primary, HAlign a = HAlign::Center, float size = 1) {
        E& e = this->add(Kind::Text, x, y, 0, 0, r); e.t = t; e.al = a; e.size = size; return *this;
    }
    template <class U> SketchOf& value(int x, int y, Signal<U>& v, int decimals = 0, Role r = Role::Normal, HAlign a = HAlign::Right, float size = 1) {
        E& e = this->add(Kind::Value, x, y, 0, 0, r); e.in.s = &v; e.dec = int8_t(decimals); e.al = a; e.size = size; return *this;
    }
    template <class U> SketchOf& clock(int x, int y, Signal<U>& seconds, Role r = Role::Primary, HAlign a = HAlign::Right) {
        E& e = this->add(Kind::Clock, x, y, 0, 0, r); e.in.s = &seconds; e.al = a; return *this;
    }
    SketchOf& line(int x0, int y0, int x1, int y1, Role r = Role::Secondary, int weight = 2) { this->add(Kind::Line, x0, y0, x1, y1, r).dec = int8_t(weight); return *this; }
    SketchOf& box(int x, int y, int w, int h, Role r = Role::Primary, const char* title = nullptr) { this->add(Kind::Box, x, y, w, h, r).t = title; return *this; }
    SketchOf& fill(int x, int y, int w, int h, Role r = Role::Shade) { this->add(Kind::Fill, x, y, w, h, r).al = HAlign(0); return *this; }
    SketchOf& tile(int x, int y, int w, int h, const char* t, Role r = Role::Caution) { this->add(Kind::Tile, x, y, w, h, r).t = t; return *this; }   // '\n' starts a second line
    SketchOf& arrow(int x, int y, Dir d, Role r = Role::Primary) { this->add(Kind::Arrow, x, y, int(d), 0, r); return *this; }
    // Circle on a pipe: the bar lies along the pipe when open, across it when closed.
    SketchOf& valve(int x, int y, bool vertical_pipe, const bool& open, Role r = Role::Normal) { this->add(Kind::Valve, x, y, vertical_pipe, 0, r).on = &open; return *this; }
    SketchOf& when(const bool& shown) { this->last().on = &shown; return *this; }
    template <class U> SketchOf& when_below(Signal<U>& v, float limit) { E& e = this->last(); e.in.s = &v; e.limit = limit; e.cond = true; return *this; }
    SketchOf& caution_below(float limit) { this->last().limit = limit; this->last().low = true; return *this; }
    SketchOf& rounded(int percent) { this->last().dec = int8_t(clamp(percent, 0, 100)); return *this; }   // corners of a box, an area or a tile, 100 = fully round
    SketchOf& finish(Finish f) { this->last().al = HAlign(int(f)); return *this; }   // of an area
    SketchOf& plus() { this->last().plus = true; return *this; }     // "+15"
    Vec natural() const override { return {40, 40}; }
private:
    E* items() const override { return const_cast<E*>(e_); }
    E e_[N];
};
using Sketch = SketchOf<80>;   // a whole page
using Symbol = SketchOf<4>;    // a single graphic element

// Single graphic elements, ready to use: display.add(Caption{"EGT", Role::Advisory}).place(10, 10)
struct Caption : Symbol {
    explicit Caption(const char* t, Role r = Role::Primary) { text(500, 500, t, r).shape(Canvas::text_width(t, 1) + 0.6f, 1.6f); }
};
// Name, value and unit in one row. `places`: digits to leave room for. The frame follows the contents.
class ValueField : public Base<ValueField> {
public:
    template <class U> ValueField(const char* name, Signal<U>& v, int places = 4, int decimals = 0, Role r = Role::Normal, bool framed = false)
        : name_(name), unit_(U::name), places_(int8_t(clamp(places, 1, 9))), dec_(int8_t(clamp(decimals, 0, 3))), value_(r), framed_(framed) { in_.s = &v; }
    ValueField& unit(const char* t) { unit_ = t; return *this; }
    ValueField& framed(bool on = true) { framed_ = on; return *this; }
    ValueField& plus() { plus_ = true; return *this; }                          // "+15"
    ValueField& thousands() { thousands_ = true; return *this; }
    ValueField& align(HAlign a) { al_ = a; return *this; }                      // of the whole row in its field
    ValueField& caution_below(float v) { below_ = v; low_ = true; return *this; }   // amber number below this value
    ValueField& when(const bool& shown) { on_ = &shown; return *this; }
    Vec natural() const override { return {parts(1).all, 2.2f}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
    bool overlay() const override { return true; }
private:
    struct Parts { float name, number, unit, all; };
    Parts parts(float th) const;
    Input in_;
    Digits digits_;
    const char *name_, *unit_;
    const bool* on_ = nullptr;
    float below_ = 0;
    int8_t places_, dec_;
    Role namer_ = Role::Primary, value_, unitr_ = Role::Advisory, frame_role_ = Role::Primary;
    HAlign al_ = HAlign::Center;
    bool framed_, plus_ = false, thousands_ = false, low_ = false, state_ = true;
};
struct ClockField : Symbol {   // hh:mm:ss from seconds
    template <class U> explicit ClockField(Signal<U>& seconds, Role r = Role::Normal) { clock(960, 500, seconds, r).shape(7, 1.8f); }
};
struct LineSymbol : Symbol {
    enum class Run : uint8_t { Horizontal, Vertical, Falling, Rising };
    explicit LineSymbol(Run d, Role r = Role::Primary, int weight = 2) {
        if (d == Run::Horizontal) line(0, 500, 1000, 500, r, weight).shape(10, 1);
        else if (d == Run::Vertical) line(500, 0, 500, 1000, r, weight).shape(1, 10);
        else line(0, d == Run::Falling ? 0 : 1000, 1000, d == Run::Falling ? 1000 : 0, r, weight).shape(6, 6);
    }
};
struct FrameSymbol : Symbol {   // the title interrupts the upper edge
    explicit FrameSymbol(const char* title = nullptr, Role r = Role::Primary) { box(0, title && *title ? 100 : 0, 1000, title && *title ? 900 : 1000, r, title && *title ? title : nullptr).shape(14, 8); }
};
struct BusBar : Symbol {        // grey bar with a name, as on electrical pages
    explicit BusBar(const char* name, Role r = Role::Normal) { fill(0, 0, 1000, 1000).text(500, 500, name, r).shape(max(10.0f, Canvas::text_width(name, 1) + 2), 2); }
};
struct ArrowSymbol : Symbol {
    explicit ArrowSymbol(Dir d, Role r = Role::Primary) { arrow(500, 500, d, r).shape(1.8f, 1.8f); }
};
struct ValveSymbol : Symbol {   // with a short piece of pipe on both sides
    ValveSymbol(bool vertical_pipe, const bool& open, Role r = Role::Normal) {
        if (vertical_pipe) line(500, 0, 500, 1000, r).valve(500, 500, true, open, r).shape(1.8f, 3);
        else line(0, 500, 1000, 500, r).valve(500, 500, false, open, r).shape(3, 1.8f);
    }
};
struct TileSymbol : Symbol {    // annunciator; '\n' starts a second line
    TileSymbol(const char* t, Role r, const bool& on) { tile(0, 0, 1000, 1000, t, r).when(on).shape(8, 3); }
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
    void edit(Editor&) override;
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
    void edit(Editor&) override;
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
    void edit(Editor&) override;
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
    void edit(Editor&) override;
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
    void edit(Editor&) override;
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
    KeyPanel& rounded(int percent) { corner_ = int16_t(clamp(percent, 0, 100) * 10); return *this; }   // corners of all keys
    KeyPanel& finish(Finish f) { finish_ = f; return *this; }                    // Finish::Key: black with a shining upper edge
    Vec natural() const override { return {40, 15}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override { cur_ = *target_; }
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
    bool touch(Vec p) override;
private:
    struct K { const char* t; int16_t x, y, w, h, v; Role role; } k_[kKeys];
    Rect cap(const K& k) const { return {bounds.x + bounds.w * k.x / 1000, bounds.y + bounds.h * k.y / 1000, bounds.w * k.w / 1000, bounds.h * k.h / 1000}; }
    int* target_;
    int n_ = 0, cur_ = -1;
    int16_t corner_ = 0;
    Finish finish_ = Finish::Plain;
    bool lamps_ = true;
};

// One key with a lamp: a touch writes `value` to `target`, which lights the key.
struct KeySymbol : KeyPanel {
    KeySymbol(const char* t, int& target, int value, Role r = Role::Background) : KeyPanel(target) { key(t, 0, 0, 1000, 1000, value, r).shape(6, 4); }
};

}  // namespace rmui
