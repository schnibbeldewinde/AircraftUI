// Own graphics: rectangles, ovals, arcs and freely drawn lines. Each one can follow a signal: fill up, turn, move, change its colour.
// display.add(Shape::rect().fill(Role::Shade).line(Role::Primary, 2).corner(300)).at({10, 10, 120, 60})
#pragma once
#include "instruments.hpp"

namespace rmui {

// What a shape does with its signal between range(lo, hi).
enum class Motion : uint8_t { None, Up, Right, Turn, Sweep, MoveY, MoveX };   // Up, Right: the filled part grows; Turn, Sweep: from AngleFrom to AngleTo

class DrawCore : public Instrument {
public:
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
    bool overlay() const override { return true; }
protected:
    enum class Form : uint8_t { Rect, Oval, Arc, Path };
    ~DrawCore() = default;
    virtual int16_t* points() const { return nullptr; }     // x, y in per mille of the bounds
    template <class F> void segments(const Vec& move, float cs, float sn, F f) const;
    Vec spot(int x, int y, const Vec& move, float cs, float sn) const;
    Input in_;
    const bool* on_ = nullptr;
    float lo_ = 0, hi_ = 100, weight_ = 1, turn_ = 0, a0_ = 0, a1_ = 360;
    Zone zone_[3];
    int zones_ = 0, n_ = 0;
    int16_t corner_ = 0, cx_ = 500, cy_ = 500, w_ = 1000, h_ = 1000;
    Form form_ = Form::Rect;
    Motion motion_ = Motion::None;
    Role fill_ = Role::Shade, line_ = Role::Primary;
    Finish finish_ = Finish::Plain;
    bool filled_ = false, lined_ = true, closed_ = false, smooth_ = false, dashed_ = false, arrow_ = false, state_ = true;
};
// The words shared by all shapes.
template <class D>
class Drawn : public Base<D, DrawCore> {
public:
    D& fill(Role r) { this->filled_ = true; this->fill_ = r; return this->self(); }
    D& finish(Finish f) { this->finish_ = f; return this->self(); }                                              // surface of a filled rectangle that is not turned
    D& line(Role r, float weight = 1) { this->lined_ = true; this->line_ = r; this->weight_ = weight; return this->self(); }   // 1 = thinnest line of the display
    D& no_line() { this->lined_ = false; return this->self(); }
    D& dashed() { this->dashed_ = true; return this->self(); }
    D& turned(float deg) { this->turn_ = deg; return this->self(); }                                             // clockwise about the pivot
    D& pivot(int x, int y) { this->cx_ = int16_t(x); this->cy_ = int16_t(y); return this->self(); }              // per mille of the bounds
    D& size(int w, int h) { this->w_ = int16_t(w); this->h_ = int16_t(h); return this->self(); }                 // of the moving part, per mille of the bounds
    D& when(const bool& shown) { this->on_ = &shown; return this->self(); }
    // Turn, Sweep: `from` and `to` are the angles at the ends of the range.
    template <class U> D& follow(Signal<U>& v, float lo, float hi, Motion m = Motion::None) { this->in_.s = &v; this->lo_ = lo; this->hi_ = hi; this->motion_ = m; return this->self(); }
    template <class U> D& follow(Signal<U>& v, float lo, float hi, Motion m, float from, float to) { this->a0_ = from; this->a1_ = to; return follow(v, lo, hi, m); }
    D& scale(float lo, float hi, float = 0) { this->lo_ = lo; this->hi_ = hi; return this->self(); }
    D& zone(Zone z) { if (this->zones_ < 3) this->zone_[this->zones_++] = z; return this->self(); }               // colour while the value lies in it
    D& zone(float from, float to, Role r) { return zone(Zone{from, to, r}); }
protected:
    ~Drawn() = default;
};
class Shape : public Drawn<Shape> {
public:
    static Shape rect(int corner = 0) { Shape s; s.corner_ = int16_t(corner); return s; }                         // corner: 0 sharp ... 1000 fully round
    static Shape oval() { Shape s; s.form_ = Form::Oval; return s; }
    static Shape arc(float from_deg, float to_deg) { Shape s; s.form_ = Form::Arc; s.a0_ = from_deg; s.a1_ = to_deg; return s; }   // clockwise, 0 = up; filled: a slice
    Shape& corner(int k) { corner_ = int16_t(k); return *this; }
    Vec natural() const override { return form_ == Form::Rect ? Vec{8, 5} : Vec{6, 6}; }
};
// Polyline or polygon through N points: PathOf{0, 0, 1000, 500, 0, 1000}.closed().fill(Role::Caution)
template <int N>
class PathOf : public Drawn<PathOf<N>> {
public:
    template <class... V> explicit PathOf(V... v) : p_{int16_t(v)...} { static_assert(sizeof...(V) <= 2 * N); this->form_ = DrawCore::Form::Path; this->n_ = int(sizeof...(V)) / 2; }
    PathOf& point(int x, int y) { if (this->n_ < N) { p_[this->n_ * 2] = int16_t(x); p_[this->n_++ * 2 + 1] = int16_t(y); } return *this; }
    PathOf& closed() { this->closed_ = true; return *this; }
    PathOf& smooth() { this->smooth_ = true; return *this; }      // curve through the points
    PathOf& arrow() { this->arrow_ = true; return *this; }        // head at the last point
    Vec natural() const override { return {6, 6}; }
private:
    int16_t* points() const override { return const_cast<int16_t*>(p_); }
    int16_t p_[2 * N];
};
template <class... V> PathOf(V...) -> PathOf<int(sizeof...(V)) / 2>;

}  // namespace rmui
