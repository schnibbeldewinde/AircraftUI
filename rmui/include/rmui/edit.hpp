// Settings of finished instruments. Every instrument lists its adjustable properties in edit(); the same list serves
// set() in a program, the construction kit of the emulator and the reference in docs/PARTS.md.
#pragma once
#include <type_traits>

#include "canvas.hpp"

namespace rmui {

struct Input;
struct Zone;
class SignalBase;
class Instrument;

// How digits change. Inherit = as the surrounding block, in the end as Options::rolling_digits says.
enum class Roll : uint8_t { Inherit, Off, Snap, Smooth };   // Snap: roll to the next number and rest; Smooth: the last digit follows the value

// Name and type of all properties. A block with several values has several of a kind; they are counted from 0 in the order of drawing.
#define RMUI_PROPS(P) \
    P(Items, Whole) P(Signal, Signal) P(Command, Signal) P(Pitch, Signal) P(Bank, Signal) P(Slip, Signal) P(Climb, Signal) P(Course, Signal) P(Deviation, Signal) P(Bearing, Signal) P(Trend, Signal) P(Sweep, Signal) \
    P(Label, Text) P(Low, Number) P(High, Number) P(Step, Number) P(Numerals, Choice) P(Unit, Number) P(Window, Number) \
    P(Readout, Switch) P(Decimals, Whole) P(Places, Whole) P(Framed, Switch) P(NumberX, Number) P(NumberY, Number) P(NumberSize, Number) P(ValueColor, Color) P(Plus, Switch) P(Below, Number) P(Side, Choice) \
    P(Wedge, Switch) P(Bar, Switch) P(Arrow, Switch) P(PointerColor, Color) P(PointerFrom, Whole) P(PointerTo, Whole) P(RingColor, Color) \
    P(ZoneFrom, Number) P(ZoneTo, Number) P(ZoneColor, Color) P(LimitAt, Number) P(LimitSignal, Signal) P(LimitColor, Color) P(LimitMark, Choice) \
    P(Mirrored, Switch) P(Shaded, Switch) P(Thousands, Switch) P(Ladder, Switch) P(Round, Switch) P(BankScale, Switch) P(Degrees, Number) P(Lamps, Switch) P(Target, Variable) P(Value, Whole) \
    P(Range, Number) P(Seconds, Number) P(Normal, Number) P(Grid, Switch) P(Stacked, Switch) P(Histogram, Switch) P(Segments, Switch) P(Columns, Whole) P(Edge, Choice) \
    P(Alert, Whole) P(Level, Choice) P(Look, Choice) P(Unlit, Switch) \
    P(Filled, Switch) P(FillColor, Color) P(Lined, Switch) P(Dashed, Switch) P(Corner, Whole) P(Closed, Switch) P(Smooth, Switch) P(Head, Switch) P(Motion, Choice) P(Angle, Number) \
    P(Text, Text) P(Action, Text) P(Result, Text) P(Color, Color) P(Flag, Flag) P(Size, Number) P(Align, Choice) P(Weight, Whole) P(Direction, Choice) P(Upright, Switch) P(ShownBy, Signal) P(ShownBelow, Number) \
    P(AngleFrom, Number) P(AngleTo, Number) P(CenterX, Whole) P(CenterY, Whole) P(Radius, Whole) P(X, Whole) P(Y, Whole) P(W, Whole) P(H, Whole) P(X2, Whole) P(Y2, Whole) P(Shadow, Choice) P(Finish, Choice)
#define RMUI_NAME(name, type) name,
enum class Prop : uint8_t { RMUI_PROPS(RMUI_NAME) Count };
#undef RMUI_NAME
enum class PropType : uint8_t { Signal, Text, Number, Whole, Switch, Color, Flag, Choice, Variable };

// What the following properties belong to; only for tools that show them.
#define RMUI_GROUPS(X) X(Gauge) X(Strip) X(Tape) X(Horizon) X(Compass) X(Scale) X(Zone) X(Limit) X(Frame) X(Caption) X(Digits) X(Number) X(Clock) X(Line) X(Box) X(Area) X(Tile) X(Arrow) X(Valve) X(List) X(Row) X(Keys) X(Key) X(Alerts) X(Alert) X(Shape) X(Point) X(Lamp) X(Chart) X(Map) X(Part)
#define RMUI_NAME(name) name,
enum class Group : uint8_t { RMUI_GROUPS(RMUI_NAME) Count };
#undef RMUI_NAME

// Visits all properties in turn: edit() hands over each one, the derived class reads or changes it.
class Editor {
public:
    template <class T> void operator()(Prop p, T& v) {
        if constexpr (std::is_same_v<T, Input>) input(p, v);
        else if constexpr (std::is_same_v<T, const char*>) text(p, v);
        else if constexpr (std::is_same_v<T, const bool*>) flag(p, v);
        else if constexpr (std::is_same_v<T, const int*>) variable(p, v);
        else { float x = float(v); if (number(p, x)) v = from<T>(x); }
    }
    virtual void group(Group) {}
    virtual void instrument(const Instrument&) {}               // the following properties belong to this one
    void zones(Zone* z, int& n, int size, float lo, float hi);   // coloured sections; unused ones are listed as well, so that the numbering is fixed
protected:
    ~Editor() = default;
    virtual bool number(Prop, float&) { return false; }          // true = changed
    virtual void input(Prop, Input&) {}
    virtual void text(Prop, const char*&) {}
    virtual void flag(Prop, const bool*&) {}
    virtual void variable(Prop, const int*&) {}
private:
    template <class T> static T from(float x) {
        if constexpr (std::is_same_v<T, float>) return x;
        else if constexpr (std::is_same_v<T, Role>) return Role(int(x > 0 ? min(x, float(int(Role::Count) - 1)) : 0));
        else if constexpr (std::is_same_v<T, bool>) return x > 0;
        else { constexpr float top = sizeof(T) == 1 ? 127 : 32767; int i = int(!(x > -top) ? -top : x > top ? top : x); return T(sizeof(T) == 1 && T(-1) > T(0) && i < 0 ? 0 : i); }
    }
};

// One change: property p, the n-th of its kind. `done` tells whether it was there.
class Change final : public Editor {
public:
    Change(Prop p, int n, float v) : p_(p), k_(Kind::Number), n_(n), v_(v != v ? 0 : clamp(v, -1e8f, 1e8f)) {}
    Change(Prop p, int n, const char* t) : p_(p), k_(Kind::Text), n_(n), t_(t) {}
    Change(Prop p, int n, const SignalBase& s) : p_(p), k_(Kind::Signal), n_(n), s_(&s) {}
    Change(Prop p, int n, const bool& f) : p_(p), k_(Kind::Flag), n_(n), f_(&f) {}         // a variable: followed by Prop::Flag, read once by switches
    Change(Prop p, int n, bool&& f) : Change(p, n, f ? 1.0f : 0.0f) {}                      // true or false written out
    Change(Prop p, int n, const bool&& f) : Change(p, n, f ? 1.0f : 0.0f) {}
    Change(Prop p, int n, int* v) : p_(p), k_(Kind::Variable), n_(n), i_(v) {}              // written as &variable: the one a key writes to
    bool done = false;
protected:
    bool number(Prop p, float& v) override {
        if (k_ == Kind::Flag) { if (!mine(p, Kind::Flag)) return false; v = *f_; return true; }
        if (!mine(p, Kind::Number)) return false;
        v = v_;
        return true;
    }
    void text(Prop p, const char*& t) override { if (mine(p, Kind::Text)) t = t_; }
    void input(Prop p, Input& in) override;
    void flag(Prop p, const bool*& f) override { if (mine(p, Kind::Flag)) f = f_; }
    void variable(Prop p, const int*& v) override { if (mine(p, Kind::Variable)) v = i_; }
private:
    enum class Kind : uint8_t { Number, Text, Signal, Flag, Variable };
    bool mine(Prop p, Kind k) { if (p != p_ || n_-- != 0 || k != k_) return false; return done = true; }
    Prop p_; Kind k_; int n_;
    union { float v_; const char* t_; const SignalBase* s_; const bool* f_; const int* i_; };
};

namespace detail {   // numbers and enumerations travel as float; texts, signals and flags as they are
template <class V> decltype(auto) plain(V&& v) {
    using T = std::decay_t<V>;
    if constexpr (std::is_enum_v<T> || (std::is_arithmetic_v<T> && !std::is_same_v<T, bool>)) return float(v);
    else return static_cast<V&&>(v);
}
}

}  // namespace rmui
