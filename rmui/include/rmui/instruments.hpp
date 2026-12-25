// The instrument catalogue. Geometry follows the cited standards; the caller supplies signals and a place.
#pragma once
#include "alerts.hpp"
#include "norms.hpp"

namespace rmui {

class Frame;
class Page;
class DisplayBase;

// Where a building block goes. Nothing given: as large as the display (or the surrounding block) allows.
struct Place {
    enum class How : uint8_t { Fit, Rect, Zoom } how = How::Fit;
    Rect r{};
    float x = 0, y = 0, zoom = 1;
};

class Instrument {
public:
    Rect bounds;                  // pixels on the display, set by the layout
    float text_k = 1;             // text size relative to the display's norm size
    const char* label = nullptr;

    virtual void layout(const Style& s, Report& r) = 0;  // geometry and norm check, on start and on change
    virtual void latch(uint32_t now_ms, const Style& s) = 0;  // take the newest values, once per frame
    virtual void draw(Canvas& c, const Style& s) const = 0;   // called once per strip
    float text_px(const Style& s) const { return s.fluid ? max(3.0f, s.text * text_k) : max(5.0f, float(iceil(s.text * text_k - 0.01f))); }
    // Size at zoom 1 in units of 24 minutes of arc (4.2 mm at 60 cm): the smallest one that satisfies the norms.
    virtual Vec natural() const { return {20, 20}; }
    Vec size_units() const { return shape_.x > 0 ? shape_ : natural(); }
    virtual bool is_attitude() const { return false; }
    virtual bool overlay() const { return false; }            // lettering on top of other instruments
    virtual bool rigid() const { return false; }              // keeps its proportions when the block around it is stretched
    virtual bool touch(Vec) { return false; }                  // position in pixels; true = used
    const Style* style_used() const { return style_; }         // after layout
    int block_page() const { return sub_; }                    // page inside its block
    virtual void edit(Editor&) {}                              // hands over all adjustable properties, see edit.hpp
    // Changes one property at any time: set(Prop::High, 120), set(Prop::ZoneColor, Role::Warning, 1). n = which one of its kind.
    // Texts, signals and flags are not copied, they have to stay alive. false = there is no such property.
    bool change(Change c);
    void rolls(Roll r) { roll_ = r; }                          // see rolling() below

protected:
    friend class DisplayBase;
    friend class Page;
    friend class Frame;
    Place place_;
    Vec shape_{0, 0};
    const Style* style_ = nullptr;      // of the display, of the block, or own_
    Style* own_ = nullptr;
    Frame* frame_ = nullptr;
    Instrument* next_ = nullptr;
    uint8_t sub_ = 0;                   // page inside the block
    Roll roll_ = Roll::Inherit;
    bool over_ = false;                 // its block lies over something drawn earlier, see Options::clear_black
    ~Instrument() = default;
    void common_checks(const Style& s, Report& r) const;
};

// Fluent settings shared by all instruments.
template <class D, class Root = Instrument>
class Base : public Root {
public:
    // Three ways to place a block:
    // place(x, y, zoom): upper left corner in pixels; lettering, marks and lines grow with the zoom. 1 = size of the norm.
    // fit(area):         the same, zoomed so that it just fits into the area.
    // at(area):          free proportions; lettering keeps the size of the norm (see Options::text_scale).
    D& place(float x, float y, float zoom = 1) { this->place_.how = Place::How::Zoom; this->place_.x = x; this->place_.y = y; this->place_.zoom = clamp(zoom, 0.05f, 20.0f); return self(); }
    D& fit(Rect r) { this->place_.how = Place::How::Fit; this->place_.r = r; return self(); }
    D& at(Rect r) { this->place_.how = Place::How::Rect; this->place_.r = r; return self(); }
    D& shape(float w, float h) { this->shape_ = {max(0.1f, w), max(0.1f, h)}; return self(); }   // other proportions for place() and fit(), see natural()

    // The same words for every block with a scale. Graduation and numerals follow the range by themselves.
    D& range(float lo, float hi, float step = 0) { return self().scale(lo, hi, step); }
    D& caution(float from) { return self().zone(Zone{from, from, Role::Caution, Zone::Up}); }         // from here to the end of the scale
    D& warning(float from) { return self().zone(Zone{from, from, Role::Warning, Zone::Up}); }
    D& caution_below(float to) { return self().zone(Zone{to, to, Role::Caution, Zone::Down}); }
    D& warning_below(float to) { return self().zone(Zone{to, to, Role::Warning, Zone::Down}); }
    D& text(float factor) { this->text_k = factor; return self(); }
    D& named(const char* s) { this->label = s; return self(); }
    D& rolling(Roll r = Roll::Smooth) { this->roll_ = r; return self(); }     // digits of this block only, whatever the display does
    template <class V> D& set(Prop p, V&& value, int n = 0) { this->change(Change(p, n, detail::plain(static_cast<V&&>(value)))); return self(); }
protected:
    ~Base() = default;
    D& self() { return static_cast<D&>(*this); }
};

struct Input {
    const SignalBase* s = nullptr;
    Sample v;
    void latch(uint32_t now) { if (s) v = s->read(now); }
    bool ok() const { return v.ok(); }
    float value() const { return v.value; }
    explicit operator bool() const { return s != nullptr; }
    void check(Report& r) const;
};
// A number that changes no faster than permitted.
struct Digits {
    float shown = 0, live = 0, before = 0, way = 1;    // `way`: 0..1 from the previous number to the new one
    uint32_t t = 0;
    bool init = false;
    void update(const Sample& v, uint32_t now, float hz);
};

// How a value is written. Roll::Smooth: the last digit follows the value and shows the next number only
// while it rolls in. Roll::Snap: characters that change roll over in 0.2 s and rest. No frames are added.
struct Number {
    int dec = 0;
    bool thousands = false;
    int step = 1;                                      // rolling only: last two digits run 00, 20, 40 ...
    bool wrap = false, clock = false, plus = false;    // heading 001-360; hh:mm:ss; "+" in front
    float room = 0.85f;                                // rolling only: half height of the last drum in text heights
};
float draw_number(Canvas& c, const Style& s, Vec pos, const Digits& d, float th, Role role, HAlign al = HAlign::Center, Number f = {});  // returns the width

// The digits of a round gauge, moved and resized from where the design puts them, e.g. to suit a round display.
// All in percent: x to the right and y downwards of the width and height of the instrument, -100 .. 100;
// size -100 .. 100: 0 = as designed, 100 = twice as large, -50 = half, -100 = no digits at all.
struct DigitShift {
    float x = 0, y = 0, size = 0;
    void set(float right, float down, float larger) { x = clamp(right, -100.0f, 100.0f); y = clamp(down, -100.0f, 100.0f); size = clamp(larger, -100.0f, 100.0f); }
    bool any() const { return x != 0 || y != 0 || size != 0; }
    bool hidden() const { return size < -95; }               // smaller than a twentieth: nothing to be read
    // Moves the block with this centre and size; it stays inside `room` as a whole, so that no digit is ever cut off.
    // Returns the new place, larger by `border` pixels on each side; `k` = the factor for its size, less than asked for if it would not fit.
    Rect apply(Vec centre, float w, float h, int border, Rect room, float& k) const;
    void check(const Style& s, Report& r, float text_px) const;   // digits too small to read, sizes too similar
    void edit(Editor& e);
};

// Counter drums that roll to the next number (MIL-HDBK-759C 5.2.6.2, Fig. 10).
// By default numerals snap: they roll over in 0.2 s and rest, at most twice a second.
// smooth(): the last drum follows the value without steps and shows at least two numbers.
class Drum {
public:
    explicit Drum(int places = 4, int decimals = 0) : places_(int8_t(clamp(places, 1, 7))), dec_(int8_t(clamp(decimals, 0, 3))) {}
    Drum& smooth() { smooth_ = true; return *this; }
    Drum& glass() { glass_ = true; return *this; }              // one window without separate drums, as on electronic displays
    Drum& bare() { glass_ = bare_ = true; return *this; }        // like glass(), without the outline: for a box that is drawn anyway
    Drum& outline(bool on) { bare_ = !on; return *this; }        // the frame around the digits, or around each drum
    bool outlined() const { return !bare_; }
    Drum& size(float k) { k_ = clamp(k, 0.5f, 4.0f); return *this; }  // relative to the text of the instrument
    Drum& step(int n) { step_ = int8_t(clamp(n, 1, 50)); return *this; }  // last drum counts 00, 20, 40 ... (altimeter)
    Drum& format(int places, int decimals) { places_ = int8_t(clamp(places, 1, 7)); dec_ = int8_t(clamp(decimals, 0, 3)); init_ = false; return *this; }
    int decimals() const { return dec_; }
    void follow(const Style& s) { roll_ = s.roll == Roll::Smooth; over_ = s.roll_set; jump_ = over_ && s.roll == Roll::Off; }   // the choice for the block wins
    void update(const Sample& v, uint32_t now, float hz);
    float width(float th) const;
    float height(float th) const { return th * k_ * (runs() ? 2.4f : 1.6f); }
    // Right edge and vertical centre. `clip` limits the drawing; the canvas is unclipped afterwards.
    void draw(Canvas& c, const Style& s, float right, float yc, float th, Role role, Rect clip, bool solid = true) const;   // solid = false: without its black background
    bool shown() const { return init_; }
    void check(const Style& s, Report& r) const;
private:
    bool runs() const { return roll_ || (smooth_ && !over_); }
    int tail() const { return step_ >= 10 ? 2 : 1; }            // digits on the last drum
    int8_t places_, dec_, step_ = 1;
    bool smooth_ = false, roll_ = false, over_ = false, jump_ = false, glass_ = false, bare_ = false, init_ = false;
    float k_ = 1;
    int32_t from_ = 0, to_ = 0;                                 // in units of the last digit
    uint32_t t_ = 0;
    float v_ = 0, f_ = 1;
};

// Lettering in a fixed field: too long a text gets smaller instead of running over the edge (reported as Rule::DoesNotFit).
inline float fit_text(float th, float width, float room) { return width > room && width > 0 ? th * max(0.05f, room / width) : th; }
inline float text_block(int lines) { return 1.2f + 1.35f * float(lines - 1); }                    // height of so many lines, in text heights
inline float fit_text(float th, float width, float room, float high, int lines = 1) { return max(1.0f, min(fit_text(th, width, room), high / text_block(lines))); }   // in both directions
float widest_number(float lo, float hi, const Digits& d, int decimals, bool thousands, float th);   // of a range and the number shown
void check_digit_rate(const Style& s, Report& r, bool gross);
void draw_failure(Canvas& c, const Style& s, Rect r, State st, float text_h);
inline bool covers(Rect b, Vec p, float half_w, float half_h) { return p.x + half_w > float(b.x) && p.x - half_w < float(b.right()) && p.y + half_h > float(b.y) && p.y - half_h < float(b.bottom()); }
Vec dodge(Rect b, Vec p, float half_w, float half_h, float gap, Rect room);   // centre of a text that makes way for moved digits: the nearest free place around them
void draw_window(Canvas& c, const Style& s, Rect b, bool framed);   // empty background for digits, with or without a frame
inline float shadow_px(const Style& s) { return max(1.0f, s.arc(4)); }        // width of the dark border behind a pointer
inline bool solid_digits(const Style& s) { return !s.opt->clear_black; }   // round gauges: does the number block cover scale and pointer?
void draw_zone_shape(Canvas& c, Vec centre, float r, float width, float d0, float d1, Role role);

enum class Clock : uint8_t { Twelve, Nine };

// ---- A. Scales ------------------------------------------------------------

// Round dial: part circle, full circle, zero-centred, multi-turn, azimuth, moving card.
class Dial : public Base<Dial> {
public:
    template <class U> explicit Dial(Signal<U>& v) : unit_(U::name) { in_.s = &v; }
    Dial& scale(float lo, float hi, float step = 0) { sc_.lo = lo; sc_.hi = hi; sc_.step = step; if (lo < 0 && hi > 0) kind_ = Kind::PlusMinus; return *this; }
    Dial& minor(int subdivisions) { sc_.minor = subdivisions; return *this; }
    Dial& origin_justified() { sc_.origin_justified = true; return *this; }
    Dial& zero(Clock c) { kind_ = Kind::PlusMinus; zero_ = c; return *this; }
    // One turn equals `per_turn`; numerals 0-9 count tenths of a turn.
    Dial& revolution(float per_turn) { kind_ = Kind::Turns; turn_ = per_turn; return *this; }
    // At most two pointers share an axis (1472H 5.2.4.8.10.1), hence no third one in this API.
    Dial& second_pointer(float per_turn) { turn2_ = per_turn; return *this; }
    template <class U> Dial& second(Signal<U>& v) { in2_.s = &v; return *this; }  // second value, same scale
    Dial& azimuth() { kind_ = Kind::Azimuth; return *this; }
    Dial& moving_card() { kind_ = Kind::Card; return *this; }
    Dial& arc() { kind_ = Kind::Arc; return *this; }
    Dial& ends(float from_deg, float to_deg) { d0_ = from_deg; d1_ = to_deg; custom_ = true; return *this; }
    Dial& zone(float from, float to, Role role) { return zone(Zone{from, to, role}); }
    Dial& zone(Zone z) { if (sc_.zones < 6) sc_.zone[sc_.zones++] = z; return *this; }
    Dial& redline(float v) { red_ = v; has_red_ = true; return *this; }
    template <class U> Dial& bug(Signal<U>& v) { bug_.s = &v; return *this; }
    Dial& readout(bool on = true, int decimals = 0) { readout_ = on; dec_ = decimals; return *this; }
    Dial& drum(Drum d) { drum_ = d; has_drum_ = readout_ = true; framed_ = d.outlined(); return *this; }   // counter in the dial that rolls to the next number
    Dial& digits(float right, float down, float size = 0) { shift_.set(right, down, size); return *this; }   // moves and resizes the number, see DigitShift
    Dial& framed(bool on = true) { framed_ = on; drum_.outline(on); return *this; }                          // frame around the number
    Dial& numerals_inside() { inside_pref_ = true; return *this; }
    Dial& shadow(Shadow k = Shadow::Edge) { shadow_ = k; return *this; }                                      // dark border or shadow behind the pointers
    Dial& min_max() { extremes_ = true; return *this; }           // small marks at the lowest and highest value since the start

    Vec natural() const override { return kind_ == Kind::Arc ? Vec{18, 11} : kind_ == Kind::Azimuth || kind_ == Kind::Card ? Vec{25, 25} : Vec{18, 18}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;

private:
    enum class Kind : uint8_t { Part, PlusMinus, Turns, Azimuth, Card, Arc };
    bool cyclic() const { return kind_ == Kind::Turns || kind_ == Kind::Azimuth || kind_ == Kind::Card; }
    float angle(float v) const;
    float mark_radius(float th, float step, bool inside) const;
    void pointer(Canvas& c, const Style& s, float deg, float tip, float from, float body, float tip_w, Role role) const;
    struct Spot { Vec label, number; bool pair; };   // centres; pair: name and number side by side
    Spot spot(const Style& s, float th) const;
    Input in_, in2_, bug_;
    Digits digits_;
    const char* unit_;
    Scale sc_;
    Kind kind_ = Kind::Part;
    Clock zero_ = Clock::Nine;
    float d0_ = 225, d1_ = 495, turn_ = 0, turn2_ = 0, red_ = 0;
    Drum drum_;
    float lowest_ = 1e20f, highest_ = -1e20f;
    DigitShift shift_;
    Shadow shadow_ = Shadow::None;
    bool framed_ = false, has_drum_ = false, extremes_ = false, custom_ = false, has_red_ = false, readout_ = false, inside_pref_ = false, inside_ = false;
    int dec_ = 0;
    Vec c_{0, 0};
    float R_ = 0, rm_ = 0, sweep_ = 0;  // outer, mark base circle, circle reached by the pointer
};

struct ArcScale : Dial {
    template <class U> explicit ArcScale(Signal<U>& v) : Dial(v) { arc(); }
};

// Straight fixed scale with moving pointer or bar.
class LinearScale : public Base<LinearScale> {
public:
    template <class U> explicit LinearScale(Signal<U>& v) : unit_(U::name) { in_.s = &v; }
    LinearScale& scale(float lo, float hi, float step = 0) { sc_.lo = lo; sc_.hi = hi; sc_.step = step; return *this; }
    LinearScale& minor(int n) { sc_.minor = n; return *this; }
    LinearScale& origin_justified() { sc_.origin_justified = true; return *this; }
    LinearScale& vertical() { vert_ = true; return *this; }
    LinearScale& horizontal() { vert_ = false; return *this; }
    LinearScale& bar() { bar_ = true; return *this; }
    LinearScale& zone(float from, float to, Role role) { return zone(Zone{from, to, role}); }
    LinearScale& zone(Zone z) { if (sc_.zones < 6) sc_.zone[sc_.zones++] = z; return *this; }
    LinearScale& readout(int decimals = 0) { readout_ = true; dec_ = decimals; return *this; }
    LinearScale& shadow(Shadow k = Shadow::Edge) { shadow_ = k; return *this; }   // behind the pointer
    LinearScale& framed(bool on = true) { framed_ = on; return *this; }   // frame around the number
    Vec natural() const override { return vert_ ? Vec{8, 22} : Vec{24, 7}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input in_;
    Digits digits_;
    const char* unit_;
    Scale sc_;
    Shadow shadow_ = Shadow::None;
    bool vert_ = true, bar_ = false, readout_ = false, framed_ = false;
    int dec_ = 0;
    Rect line_;     // the scale axis: base line of the marks
    float th_ = 0;
};

// Moving tape behind a fixed index.
class Tape : public Base<Tape> {
public:
    template <class U> explicit Tape(Signal<U>& v) : unit_(U::name) { in_.s = &v; }
    Tape& window(float range) { win_ = range; return *this; }     // 0 = as much as the norm sizes allow
    Tape& mirrored() { mirror_ = true; return *this; }            // marks on the left
    Tape& horizontal() { vert_ = false; return *this; }
    Tape& heading() { vert_ = false; wrap_ = true; return *this; }
    Tape& limits(float lo, float hi) { lo_ = lo; hi_ = hi; return *this; }
    template <class U> Tape& bug(Signal<U>& v) { bug_.s = &v; return *this; }
    template <class U> Tape& trend(Signal<U>& per_second, float seconds = 6) { trend_.s = &per_second; trend_s_ = seconds; return *this; }
    Tape& zone(float from, float to, Role role) { return zone(Zone{from, to, role}); }
    Tape& zone(Zone z) { if (sc_.zones < 6) sc_.zone[sc_.zones++] = z; return *this; }
    Tape& thousands() { thousands_ = true; return *this; }
    Tape& drum(Drum d) { drum_ = d; has_drum_ = true; framed_ = d.outlined(); return *this; }   // rolling digits in the window
    Tape& framed(bool on = true) { framed_ = on; drum_.outline(on); return *this; }   // frame around the number; without it the window stays, so that no mark runs through the digits
    Tape& shaded() { shaded_ = true; return *this; }                    // grey tape background
    Vec natural() const override { return vert_ ? Vec{8, 22} : Vec{24, 6}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input in_, bug_, trend_;
    Digits digits_;
    const char* unit_;
    Scale sc_;
    float win_ = 0, win_px_ = 1, lo_ = 0, hi_ = 1e6f, trend_s_ = 6, th_ = 0, bw_ = 0;
    Drum drum_;
    bool has_drum_ = false, own_drum_ = false, framed_ = true, shaded_ = false, vert_ = true, mirror_ = false, wrap_ = false, thousands_ = false;
};
struct SpeedTape : Tape { explicit SpeedTape(Signal<Knots>& v) : Tape(v) { named("KT"); } };
struct AltitudeTape : Tape { explicit AltitudeTape(Signal<Feet>& v) : Tape(v) { named("FT"); thousands(); } };
struct HeadingTape : Tape { explicit HeadingTape(Signal<Degrees>& v) : Tape(v) { heading(); } };

// Ten dots, a pointer inside and the value in the middle (USAF IFC-TR-91-01 App. A 1.1, 4.1).
class CounterPointer : public Base<CounterPointer> {
public:
    template <class U> explicit CounterPointer(Signal<U>& v) : unit_(U::name) { in_.s = &v; }
    CounterPointer& revolution(float per_turn) { turn_ = per_turn; return *this; }
    template <class U> CounterPointer& command(Signal<U>& v) { cmd_.s = &v; return *this; }
    CounterPointer& thousands() { thousands_ = true; return *this; }
    CounterPointer& drum(Drum d) { drum_ = d; has_drum_ = true; framed_ = d.outlined(); return *this; }
    CounterPointer& digits(float right, float down, float size = 0) { shift_.set(right, down, size); return *this; }   // moves and resizes the number, see DigitShift
    CounterPointer& framed(bool on = true) { framed_ = on; drum_.outline(on); return *this; }
    Vec natural() const override { return {9, 10}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input in_, cmd_;
    Digits digits_;
    const char* unit_;
    float turn_ = 100, r_ = 0;
    Drum drum_;
    DigitShift shift_;
    bool framed_ = false, has_drum_ = false, thousands_ = false;
};

// ---- B. Numbers -----------------------------------------------------------

enum class Digit : uint8_t { Plain, Segment7, Drum };
class Readout : public Base<Readout> {
public:
    template <class U> explicit Readout(Signal<U>& v) : unit_(U::name) { in_.s = &v; }
    Readout& style(Digit d) { style_ = d; return *this; }
    Readout& drum(Drum d) { drum_ = d; style_ = Digit::Drum; set_ = true; return *this; }
    Readout& decimals(int n) { dec_ = n; return *this; }
    Readout& places(int n) { places_ = n; return *this; }
    Readout& thousands() { thousands_ = true; return *this; }
    Readout& gross() { gross_ = true; return *this; }        // trend digits, 3-4 Hz
    Readout& framed(bool on = true) { framed_ = on; if (!on || style_ == Digit::Drum) drum_.outline(on); return *this; }   // false: neither a frame nor the outline of the drums
    Vec natural() const override { return {float(places_ + dec_) * 0.9f + 6, label ? 4.5f : 3.0f}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input in_;
    Digits digits_;
    const char* unit_;
    Digit style_ = Digit::Plain;
    int dec_ = 0, places_ = 4;
    bool thousands_ = false, gross_ = false, framed_ = false, set_ = false;
    Drum drum_;
};

// Rows of name, value and unit.
class Table : public Base<Table> {
public:
    static constexpr int kRows = 8;
    template <class U> Table& row(const char* name, Signal<U>& v, int decimals = 0) {
        if (n_ < kRows) { row_[n_].name = name; row_[n_].unit = U::name; row_[n_].in.s = &v; row_[n_].dec = decimals; ++n_; }
        return *this;
    }
    Vec natural() const override;   // wide enough for the longest name, five digits and the unit
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    struct Row { const char* name; const char* unit; Input in; Digits d; int dec; } row_[kRows];
    int n_ = 0;
};

class Checklist : public Base<Checklist> {
public:
    static constexpr int kRows = 10;
    Checklist& item(const char* text, const bool& done) { if (n_ < kRows) { t_[n_] = text; d_[n_++] = &done; } return *this; }
    Vec natural() const override { return {20, float(n_) * 1.8f + 2}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override {}
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    const char* t_[kRows];
    const bool* d_[kRows];
    int n_ = 0;
};

// ---- C. Bars and curves ---------------------------------------------------

class BarChart : public Base<BarChart> {
public:
    static constexpr int kBars = 6;
    BarChart& scale(float lo, float hi, float step = 0) { sc_.lo = lo; sc_.hi = hi; sc_.step = step; return *this; }
    template <class U> BarChart& bar(const char* name, Signal<U>& v) { if (n_ < kBars) { name_[n_] = name; in_[n_++].s = &v; } return *this; }
    BarChart& zone(float from, float to, Role role) { return zone(Zone{from, to, role}); }
    BarChart& zone(Zone z) { if (sc_.zones < 6) sc_.zone[sc_.zones++] = z; return *this; }
    BarChart& stacked() { stacked_ = true; return *this; }
    BarChart& histogram() { joined_ = true; return *this; }    // classes of one quantity: bars touch
    BarChart& deviation(float normal_halfwidth) { normal_ = normal_halfwidth; return *this; }  // zero in the centre
    Vec natural() const override { return {18, 18}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    const char* name_[kBars];
    Input in_[kBars];
    Scale sc_;
    int n_ = 0;
    bool stacked_ = false, joined_ = false;
    float normal_ = 0, th_ = 0;
    Rect plot_;
};

class TrendGraph : public Base<TrendGraph> {
public:
    static constexpr int kPoints = 120;
    template <class U> explicit TrendGraph(Signal<U>& v) : unit_(U::name) { in_.s = &v; }
    TrendGraph& scale(float lo, float hi, float step = 0) { sc_.lo = lo; sc_.hi = hi; sc_.step = step; return *this; }
    TrendGraph& seconds(float span) { span_ = span; return *this; }
    TrendGraph& limit(float v) { limit_ = v; has_limit_ = true; return *this; }
    TrendGraph& filled() { filled_ = true; return *this; }
    Vec natural() const override { return {26, 16}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input in_;
    const char* unit_;
    Scale sc_;
    float h_[kPoints];   // NaN-free: invalid samples are stored as kGap
    static constexpr float kGap = -1e20f;
    int head_ = 0, count_ = 0;
    uint32_t last_ = 0;
    float span_ = 60, limit_ = 0, th_ = 0;
    bool has_limit_ = false, filled_ = false;
    Rect plot_;
};

// Two quantities against each other; the newest point is emphasised.
class ScatterPlot : public Base<ScatterPlot> {
public:
    static constexpr int kPoints = 64;
    template <class X, class Y> ScatterPlot(Signal<X>& x, Signal<Y>& y) { x_.s = &x; y_.s = &y; }
    ScatterPlot& scale_x(float lo, float hi, float step = 0) { sx_.lo = lo; sx_.hi = hi; sx_.step = step; return *this; }
    ScatterPlot& scale_y(float lo, float hi, float step = 0) { sy_.lo = lo; sy_.hi = hi; sy_.step = step; return *this; }
    ScatterPlot& every(float seconds) { period_ = seconds; return *this; }
    Vec natural() const override { return {20, 18}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input x_, y_;
    Scale sx_, sy_;
    Vec p_[kPoints];
    int head_ = 0, count_ = 0;
    uint32_t last_ = 0;
    float period_ = 0.5f, th_ = 0;
    Rect plot_;
};

class PieChart : public Base<PieChart> {
public:
    static constexpr int kParts = 5;
    template <class U> PieChart& part(const char* name, Signal<U>& v) { if (n_ < kParts) { name_[n_] = name; in_[n_++].s = &v; } return *this; }
    Vec natural() const override { return {22, 13}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    const char* name_[kParts];
    Input in_[kParts];
    int n_ = 0;
};

// Several values as one figure: a regular polygon means "all normal" (NUREG-0700 1.2.10).
class PolarProfile : public Base<PolarProfile> {
public:
    static constexpr int kAxes = 8;
    template <class U> PolarProfile& axis(const char* name, Signal<U>& v, float normal) {
        if (n_ < kAxes) { name_[n_] = name; norm_[n_] = normal; in_[n_++].s = &v; }
        return *this;
    }
    Vec natural() const override { return {20, 18}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    const char* name_[kAxes];
    float norm_[kAxes];
    Input in_[kAxes];
    int n_ = 0;
    float r_ = 0;
};

// ---- D. Attitude, navigation, HUD ------------------------------------------

class Attitude : public Base<Attitude> {
public:
    Attitude(Signal<Degrees>& pitch, Signal<Degrees>& roll) { p_.s = &pitch; r_.s = &roll; }
    Attitude& ladder() { ladder_ = true; return *this; }          // HUD: lines only
    Attitude& round() { round_ = true; return *this; }
    Attitude& degrees_visible(float d) { fov_ = d; return *this; }
    Attitude& flight_path(Signal<Degrees>& climb_angle) { fpa_.s = &climb_angle; return *this; }
    Attitude& slip(Signal<Scalar>& s) { slip_.s = &s; return *this; }  // -1 .. 1
    Attitude& director(Signal<Degrees>& pitch, Signal<Degrees>& roll) { fp_.s = &pitch; fr_.s = &roll; return *this; }  // command bars
    Attitude& bank_scale(bool on) { bank_ = on; return *this; }
    Vec natural() const override { return {24, 24}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
    bool is_attitude() const override { return true; }
private:
    void draw_ladder(Canvas& c, const Style& s, Vec o, float ref) const;
    void draw_filled(Canvas& c, const Style& s, Vec o) const;
    void draw_bank(Canvas& c, const Style& s, Vec o) const;
    Input p_, r_, fpa_, slip_, fp_, fr_;
    bool ladder_ = false, round_ = false, bank_ = true;
    float fov_ = 0, ppd_ = 1, rad_ = 0, rb_ = 0;
    int step_ = 5;
};

// Compass card with course, deviation and bearing (HSI).
class Hsi : public Base<Hsi> {
public:
    explicit Hsi(Signal<Degrees>& heading) { h_.s = &heading; }
    Hsi& course(Signal<Degrees>& crs, Signal<Scalar>& deviation) { crs_.s = &crs; dev_.s = &deviation; return *this; }  // dots, -2..2
    Hsi& bearing(Signal<Degrees>& b) { brg_.s = &b; return *this; }
    Hsi& bug(Signal<Degrees>& b) { bug_.s = &b; return *this; }
    Hsi& digits(float right, float down, float size = 0) { shift_.set(right, down, size); return *this; }   // moves and resizes the heading, see DigitShift
    Hsi& framed(bool on = true) { framed_ = on; return *this; }
    Vec natural() const override { return {24, 26}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input h_, crs_, dev_, brg_, bug_;
    Digits digits_;
    DigitShift shift_;
    float R_ = 0, rm_ = 0, rn_ = 0;
    int numeral_ = 30;
    bool framed_ = true;
};

// Hover symbology after MIL-STD-1295A: velocity vector, acceleration cue, position box, climb rate, torque.
class HoverDisplay : public Base<HoverDisplay> {
public:
    HoverDisplay(Signal<Knots>& forward, Signal<Knots>& right) { vx_.s = &forward; vy_.s = &right; }
    HoverDisplay& acceleration(Signal<Scalar>& forward, Signal<Scalar>& right) { ax_.s = &forward; ay_.s = &right; return *this; }
    HoverDisplay& position(Signal<Scalar>& forward_m, Signal<Scalar>& right_m) { px_.s = &forward_m; py_.s = &right_m; return *this; }
    HoverDisplay& full_scale(float knots, float metres) { kt_ = knots; m_ = metres; return *this; }
    Vec natural() const override { return {24, 24}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input vx_, vy_, ax_, ay_, px_, py_;
    float kt_ = 20, m_ = 20;
};

class SlipIndicator : public Base<SlipIndicator> {
public:
    explicit SlipIndicator(Signal<Scalar>& s) { in_.s = &s; }
    Vec natural() const override { return {12, 2.4f}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Input in_;
};

// ---- E. Status and alerts ---------------------------------------------------

enum class Look : uint8_t { Level, Filled, Framed, Plain };   // Level: warnings filled, cautions framed, advisories as plain text
inline float widest_alert(const Alerts& a) { float w = 4; for (int i = 0; i < a.count(); ++i) w = max(w, Canvas::text_width(a[i].text, 1)); return w; }   // in text heights
class MasterLight : public Base<MasterLight> {
public:
    MasterLight(Alerts& a, Level l) : a_(&a), level_(l) {}
    MasterLight& look(Look l) { look_ = l; return *this; }
    MasterLight& reads(const char* text) { text_ = text; return *this; }      // instead of MASTER WARN, MASTER CAUT
    Vec natural() const override { return {15, 4}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t now, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    const char* words() const;
    Alerts* a_;
    const char* text_ = nullptr;
    Role role_ = Role::Background;
    Look look_ = Look::Level;
    Level level_;
    bool on_ = false, phase_ = true;
};
// Active alerts, most urgent first.
class AlertList : public Base<AlertList> {
public:
    explicit AlertList(Alerts& a) : a_(&a) {}
    Vec natural() const override { return {widest_alert(*a_) + 2, 8}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t now, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    static constexpr int kRows = 10;
    Alerts* a_;
    Alert row_[kRows];
    int n_ = 0, rows_ = 1, active_ = 0, most_ = kRows;
    float th_ = 0, rh_ = 0;
};
// Fixed places for alerts; unlit ones show a dim frame. Without show() every defined alert has one.
class AlertPanel : public Base<AlertPanel> {
public:
    explicit AlertPanel(Alerts& a) : a_(&a) {}
    AlertPanel& columns(int n) { cols_ = max(1, n); return *this; }
    // Only these alerts, in this order. A text or a colour of its own replaces the one of the alert.
    AlertPanel& show(uint8_t id, const char* text = nullptr, Role r = Role::Background) { if (shown_ < Alerts::kMax) pick_[shown_++] = {text, id, r}; return *this; }
    AlertPanel& look(Look l) { look_ = l; return *this; }
    AlertPanel& unlit(bool shown) { unlit_ = shown; return *this; }     // false: dark places stay empty
    Vec natural() const override { return {(widest(1) + 2) * float(cols_), 2.4f * float((max(1, count()) + cols_ - 1) / cols_)}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t now, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    struct Own { const char* text; uint8_t id; Role role; };
    int count() const { return shown_ ? shown_ : a_->count(); }
    const Alert* find(int cell) const;
    const char* words(int cell) const;
    float widest(float th) const;
    Alerts* a_;
    Alert cell_[Alerts::kMax];
    Own pick_[Alerts::kMax];
    int n_ = 0, cols_ = 3, shown_ = 0;
    Look look_ = Look::Level;
    bool unlit_ = true;
};
// One alert in a field of its own, to be placed anywhere: AlertField{alerts, ENG_FIRE}
struct AlertField : AlertPanel {
    AlertField(Alerts& a, uint8_t id, const char* text = nullptr) : AlertPanel(a) { columns(1).show(id, text); }
};
// Simple indicator light with a legend beside it (1472H 5.2.3.3).
class IndicatorLight : public Base<IndicatorLight> {
public:
    IndicatorLight(const bool& on, Role role) : src_(&on), role_(role) {}
    Vec natural() const override { return {8, 3}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override { on_ = *src_; }
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    const bool* src_;
    Role role_;
    bool on_ = false;
};
// One line of static or changing text, e.g. a mode annunciation.
class TextField : public Base<TextField> {
public:
    explicit TextField(const char* const& text) : src_(&text) {}
    TextField& framed(bool on = true) { framed_ = on; return *this; }   // frame = active mode; inverse video is reserved for alerts
    TextField& role(Role r) { role_ = r; return *this; }
    TextField& segment14() { seg_ = true; return *this; }   // look of a 14-segment display, capitals only
    TextField& align(HAlign a) { al_ = a; return *this; }
    Vec natural() const override { return {(now() ? Canvas::text_width(now(), 1) : 4) + 2, 2.2f}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override { cur_ = now(); }
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    const char* now() const { return fixed_ ? fixed_ : *src_; }
    const char* const* src_;
    const char* fixed_ = nullptr;     // set by edit(): instead of the variable
    const char* cur_ = nullptr;
    bool framed_ = false, seg_ = false;
    Role role_ = Role::Primary;
    HAlign al_ = HAlign::Center;
};
// Soft-key legends along the display edges.
class SoftKeys : public Base<SoftKeys> {
public:
    static constexpr int kKeys = 6;
    enum class Edge : uint8_t { Left, Right, Top, Bottom };
    explicit SoftKeys(Edge e) : edge_(e) {}
    SoftKeys& key(const char* text) { if (n_ < kKeys) t_[n_++] = text; return *this; }
    SoftKeys& active(const int& index) { act_ = &index; return *this; }
    Vec natural() const override { float w = 2; for (int i = 0; i < n_; ++i) w = max(w, Canvas::text_width(t_[i], 1) + 1.5f); return edge_ == Edge::Left || edge_ == Edge::Right ? Vec{w, float(max(1, n_)) * 4} : Vec{w * float(max(1, n_)), 2.4f}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override { cur_ = act_ ? *act_ : -1; }
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    Edge edge_;
    const char* t_[kKeys];
    int n_ = 0, cur_ = -1;
    const int* act_ = nullptr;
};

// ---- F. Pictures ------------------------------------------------------------

// System schematic: tanks, pipes, valves, pumps. Coordinates in per mille of the bounds.
class Mimic : public Base<Mimic> {
public:
    static constexpr int kParts = 20;
    template <class U> Mimic& tank(const char* name, int x, int y, int w, int h, Signal<U>& level, float full) {
        if (Part* p = add(Kind::Tank, name, x, y, w, h)) { p->in.s = &level; p->full = full; }
        return *this;
    }
    Mimic& pipe(int x0, int y0, int x1, int y1, const bool& flowing) { if (Part* p = add(Kind::Pipe, nullptr, x0, y0, x1, y1)) p->on = &flowing; return *this; }
    Mimic& valve(const char* name, int x, int y, bool vertical, const bool& open) { if (Part* p = add(Kind::Valve, name, x, y, vertical, 0)) p->on = &open; return *this; }
    Mimic& pump(const char* name, int x, int y, const bool& running) { if (Part* p = add(Kind::Pump, name, x, y, 0, 0)) p->on = &running; return *this; }
    Vec natural() const override { return {40, 30}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    enum class Kind : uint8_t { Tank, Pipe, Valve, Pump };
    struct Part { Kind k; const char* name; int16_t x, y, w, h; Input in; float full; const bool* on; bool state; };
    Part* add(Kind k, const char* name, int x, int y, int w, int h);
    Vec pt(int x, int y) const { return {bounds.x + bounds.w * x / 1000.0f, bounds.y + bounds.h * y / 1000.0f}; }
    Part p_[kParts];
    int n_ = 0;
};

enum class Affiliation : uint8_t { Unknown, Friend, Neutral, Hostile };
enum class Domain : uint8_t { Land, Air, Sea };
struct Track {
    float x_m, y_m;       // east, north of the reference point
    float course;         // degrees
    float speed;          // m/s, length of the leader line
    Affiliation who;
    Domain domain;
    const char* name;
    bool visible;
};
// Tactical plan view with 2525/APP-6 frames, scale bar and grid.
class TacticalMap : public Base<TacticalMap> {
public:
    TacticalMap(const Track* tracks, int n) : t_(tracks), n_(n) {}
    TacticalMap& range(float metres) { range_ = metres; return *this; }     // centre to edge
    TacticalMap& heading_up(Signal<Degrees>& h) { h_.s = &h; return *this; }
    TacticalMap& grid(bool on) { grid_ = on; return *this; }
    Vec natural() const override { return {28, 28}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    static constexpr int kMax = 24;
    const Track* t_;
    int n_;
    Track cur_[kMax];
    Input h_;
    float range_ = 10000;
    bool grid_ = true;
};
void draw_track_symbol(Canvas& c, Vec p, float size, float stroke, Affiliation a, Domain d);

struct Contact { float bearing, range; bool visible; };   // degrees off the nose, metres
enum class Scope : uint8_t { B, Ppi, ThreatRing };
// Not standardised in the documents at hand; reported as such.
class SensorScope : public Base<SensorScope> {
public:
    SensorScope(Scope kind, const Contact* c, int n) : kind_(kind), src_(c), n_(n) {}
    SensorScope& range(float metres) { range_ = metres; return *this; }
    SensorScope& azimuth(float half_degrees) { az_ = half_degrees; return *this; }
    SensorScope& sweep(Signal<Degrees>& s) { sw_.s = &s; return *this; }
    Vec natural() const override { return {26, 26}; }
    void layout(const Style&, Report&) override;
    void latch(uint32_t, const Style&) override;
    void draw(Canvas&, const Style&) const override;
    void edit(Editor&) override;
private:
    static constexpr int kMax = 16;
    Scope kind_;
    const Contact* src_;
    int n_;
    Contact cur_[kMax];
    Input sw_;
    float range_ = 40000, az_ = 60;
};

}  // namespace rmui
