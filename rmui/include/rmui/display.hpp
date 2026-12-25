// Panels, pages and the frame loop.
#pragma once
#include <new>

#include "instruments.hpp"

namespace rmui {

enum class BusKind : uint8_t { Spi, Qspi, Parallel8, Parallel16, I2c };
struct Bus {
    BusKind kind = BusKind::Spi;
    uint32_t hz = 40000000;
    constexpr float bits_per_second() const {
        float b = kind == BusKind::Qspi ? 4.0f : kind == BusKind::Parallel8 ? 8.0f : kind == BusKind::Parallel16 ? 16.0f : kind == BusKind::I2c ? 8.0f / 9 : 1.0f;
        return float(hz) * b * 0.9f;   // 10 % for commands and gaps
    }
};
struct PanelDesc {
    int w = 320, h = 240;
    float mm_w = 48.8f, mm_h = 36.6f;   // active area; without it no visual angle can be checked
    PixelFormat format = PixelFormat::RGB565;
    bool round = false;
    bool page_layout = false;           // 1 bit: a byte covers 8 rows (SSD1306 family)
    Bus bus;
    bool te = false;                    // tearing-effect line connected
};
constexpr float bus_fps(const PanelDesc& d) {
    return d.bus.bits_per_second() / (float((d.w * bits_per_pixel(d.format) + 7) / 8) * float(d.h) * 8);
}

// The only thing a port has to provide.
class Panel {
public:
    virtual const PanelDesc& desc() const = 0;
    virtual void begin_frame() {}   // e.g. wait for TE
    // Send `rows` rows from row `y` in the panel's own format. May return while the transfer still runs.
    virtual void write(int y, int rows, const uint8_t* data, size_t bytes) = 0;
    virtual void wait() {}          // until the last write() no longer needs its buffer
protected:
    ~Panel() = default;
};

struct Stats {
    uint32_t frames = 0, missed = 0;
    uint32_t bytes = 0;             // sent in the last frame
    uint32_t strips = 0, strips_sent = 0;
    uint32_t frame_us = 0, wait_us = 0;   // 0 without a clock
    size_t arena_used = 0;
    size_t behind = 0;              // part of it: the strip kept for Options::clear_black
};

// A ready-made cluster: a function that places instruments, plus the geometry it was designed for.
// Like a single instrument it can be put anywhere in any size: display.add(block, data).place(x, y, zoom).
template <class Data>
struct Block {
    const char* id;
    void (*build)(Frame&, Data&);
    PanelDesc design;     // size in pixels and millimetres; the build function works in these pixels
    Options options;      // context, viewing distance and scales count; theme and rates come from the display
    int only = -1;        // see only()
};

// One element of a block for itself: display.add(only(clusters::pfd_air, 2), data).place(x, y). n = in the order in which the block adds them.
template <class Data> constexpr Block<Data> only(Block<Data> b, int n) { b.only = n; return b; }
namespace detail { template <class T> struct Same { using type = T; }; }

class Page {
public:
    // Copies the instrument into the display's fixed storage and returns the stored one.
    template <class T> T& add(const T& t);
    int size() const { return n_; }
    Instrument& operator[](int i) const { Instrument* e = first_; while (i-- > 0) e = e->next_; return *e; }
private:
    friend class DisplayBase;
    friend class Frame;
    DisplayBase* d_ = nullptr;
    Instrument *first_ = nullptr, *last_ = nullptr;
    int n_ = 0;
};

// The area a block works in. Its own pixels, its own pages; the display maps them to the place and size wanted.
class Frame {
public:
    class PageRef {
    public:
        template <class T> T& add(const T& t);
    private:
        friend class Frame;
        PageRef(Frame& f, int i) : f_(f), i_(i) {}
        Frame& f_;
        int i_;
    };
    Rect area() const;
    Vec size() const { return {float(w_), float(h_)}; }     // of a finished block, in its own pixels
    PageRef page(int i) { return {*this, i}; }
    template <class T> T& add(const T& t) { return page(0).add(t); }
    template <class Data> Frame& add(const Block<Data>& b, typename detail::Same<Data>::type& data, int page = 0);   // blocks may contain blocks
    void follow(const int& page);                    // a variable selects the page shown inside this block
    void waive(Rule r, const char* reason);          // for the instruments of this block only

    // A ready-made block stays adjustable. The words are those of the single instruments; n = which one, counted from 0.
    Frame& rolling(Roll r = Roll::Smooth) { roll_ = r; relayout(); return *this; }                    // digits of this block only
    Frame& text(float factor) { text_k_ = clamp(factor, 0.1f, 10.0f); relayout(); return *this; }     // size of all lettering
    template <class U> Frame& signal(Signal<U>& s, int n = 0) { return set(Prop::Signal, s, n); }
    Frame& range(float lo, float hi, float step = 0, int n = 0) { set(Prop::Low, lo, n).set(Prop::High, hi, n); return step > 0 ? set(Prop::Step, step, n) : *this; }
    Frame& caution(float from, int gauge = 0) { limit(Role::Caution, from, gauge); return *this; }    // moves the section and the mark of this colour,
    Frame& warning(float from, int gauge = 0) { limit(Role::Warning, from, gauge); return *this; }    // or adds a section up to the end of the scale
    Frame& decimals(int count, int n = 0) { return set(Prop::Decimals, count, n); }
    Frame& named(const char* t, int n = 0) { return set(Prop::Label, t, n); }
    template <class V> Frame& set(Prop p, V&& value, int n = 0) { change(Change(p, n, detail::plain(static_cast<V&&>(value)))); return *this; }   // any property of edit.hpp
    bool change(Change c);                           // false = no such property; it is reported as well
    void edit(Editor& e);                            // visits the properties of all instruments

    Frame& place(float x, float y, float zoom = 1) { place_.how = Place::How::Zoom; place_.x = x; place_.y = y; place_.zoom = clamp(zoom, 0.05f, 20.0f); return *this; }
    Frame& fit(Rect r) { place_.how = Place::How::Fit; place_.r = r; return *this; }
    Frame& at(Rect r) { place_.how = Place::How::Rect; place_.r = r; return *this; }   // stretched to these proportions; lettering is not distorted
private:
    friend class DisplayBase;
    friend class Page;
    friend class Instrument;
    DisplayBase* d_ = nullptr;
    Frame *parent_ = nullptr, *next_ = nullptr;      // parent_ == nullptr: the whole display
    Place place_;
    int w_ = 0, h_ = 0, cur_ = 0;
    float px_mm_ = 1, x_ = 0, y_ = 0, k_ = 1;        // mapping to display pixels
    float kx_ = 1, ky_ = 1, text_k_ = 1;             // both equal to k_ unless stretched
    Roll roll_ = Roll::Inherit;
    void relayout();
    void changed(bool known);
    void limit(Role r, float from, int gauge);
    bool holds(const Instrument& e) const { for (const Frame* f = e.frame_; f; f = f->parent_) if (f == this) return true; return false; }
    template <class F> void each(F f) const;
    void shrink();
    int pick_ = -1, seen_ = 0;                       // only one element is wanted; elements offered so far
    uint8_t root_ = 0, sub_ = 0;                     // page of the display; page of the parent
    const int* follow_ = nullptr;
    uint64_t waived_ = 0;
    const char* why_ = nullptr;
    Options opt_, own_;
    Style style_{};
};

class DisplayBase {
public:
    static constexpr int kPages = 6;
    // One line per building block; without place(), fit() or at() it fills the display.
    template <class T> T& add(const T& t) { return page(0).add(t); }
    template <class Data> Frame& add(const Block<Data>& b, typename detail::Same<Data>::type& data, int page = 0) { return whole_.add(b, data, page); }
    Frame& whole() { return whole_; }     // the display itself as a block, for build functions
    Page& page(int i) { return pages_[clamp(i, 0, kPages - 1)]; }
    void show(int i) { i = clamp(i, 0, kPages - 1); if (i != cur_) { cur_ = i; dirty_ = true; } }
    int shown() const { return cur_; }
    void follow(const int& page) { follow_ = &page; }   // the page is chosen by a variable, e.g. set by a KeyPanel
    // Touch or click in pixels, for panels with a touch controller. Call it from the task that renders.
    bool touch(int x, int y);
    Rect area() const { return {0, 0, panel_.desc().w, panel_.desc().h}; }

    // Options may change at any time; the layout follows with the next frame.
    const Options& options() const { return opt_; }
    void options(const Options& o) { opt_ = o; dirty_ = true; }
    void relayout() { dirty_ = true; }
    DisplayBase& rolling(Roll r) { whole_.rolling(r); return *this; }   // all digits; Roll::Inherit = as Options::rolling_digits says
    void waive(Rule r, const char* reason) { report_.waive(r, reason); dirty_ = true; }

    bool begin();                     // lays out and checks; false = strip buffer too small for this panel
    const Report& report() const { return report_; }
    const Style& style() const { return style_; }

    void render(uint32_t now_ms);     // one frame now
    bool poll(uint32_t now_us);       // one frame when it is due; true if drawn
    void refresh() { full_ = true; }  // resend everything, e.g. after a panel reset
    void clock(uint32_t (*micros)()) { clock_ = micros; }
    const Stats& stats() const { return stats_; }
    int strip_rows() const { return rows_; }

    void clear_pages();               // drop all instruments

protected:
    DisplayBase(Panel& p, const Options& o, uint8_t* strips, size_t strip_bytes, int buffers, uint8_t* arena, size_t arena_bytes)
        : panel_(p), opt_(o), strips_(strips), strip_bytes_(strip_bytes), arena_(arena), arena_bytes_(arena_bytes), buffers_(buffers) {
        for (Page& g : pages_) g.d_ = this;
        whole_.d_ = this;
    }
private:
    friend class Page;
    friend class Frame;
    struct Space { float x, y, k; };
    void* allocate(size_t n, size_t align);
    void layout();
    void resolve(Frame& f);
    void resolve(Instrument& e);
    static Space spot(const Place& p, float w, float h, float unit, Rect area);
    static bool visible(const Instrument& e);
    static const void* unit(const Instrument& e);
    void find_overlaps(Page& p);
    Panel& panel_;
    Options opt_;
    Style style_{};
    Report report_;
    Page pages_[kPages];
    uint8_t* strips_;
    size_t strip_bytes_;
    uint8_t* arena_;
    size_t arena_bytes_, used_ = 0;
    void* behind_ = nullptr;
    int buffers_;
    Frame whole_;
    Frame *frames_ = nullptr, *last_frame_ = nullptr;
    const int* follow_ = nullptr;
    int cur_ = 0, rows_ = 0;
    bool dirty_ = true, full_ = true, started_ = false, overflow_ = false, unknown_ = false;
    uint32_t next_us_ = 0;
    uint32_t last_us_ = 0, rest_us_ = 0, ms_ = 0;   // milliseconds that survive the overflow of a 32-bit microsecond clock
    uint32_t hash_[128] = {};
    uint32_t (*clock_)() = nullptr;
    Stats stats_;
};

template <class T> T& Page::add(const T& t) {
    void* m = d_->allocate(sizeof(T), alignof(T));
    if (!m) {   // dropped and reported; the reference stays usable
        d_->overflow_ = true;
        return const_cast<T&>(t);
    }
    T* p = new (m) T(t);
    p->next_ = nullptr; p->own_ = nullptr; p->frame_ = &d_->whole_; p->sub_ = 0;
    (last_ ? last_->next_ : first_) = p;
    last_ = p;
    ++n_;
    d_->dirty_ = true;
    return *p;
}
inline void Frame::relayout() { d_->dirty_ = true; }
inline void Frame::changed(bool known) { d_->dirty_ = true; if (!known) d_->unknown_ = true; }
inline Rect Frame::area() const { return parent_ ? Rect{0, 0, w_, h_} : d_->area(); }
template <class T> T& Frame::PageRef::add(const T& t) {
    if (!f_.parent_) return f_.d_->page(i_).add(t);
    if (f_.pick_ >= 0 && f_.seen_++ != f_.pick_) return const_cast<T&>(t);
    Page& p = f_.d_->pages_[f_.root_];
    int n = p.n_;
    T& e = p.add(t);
    if (p.n_ > n) { e.frame_ = &f_; e.sub_ = f_.pick_ >= 0 ? uint8_t(0) : uint8_t(i_); }
    return e;
}
template <class Data> Frame& Frame::add(const Block<Data>& b, typename detail::Same<Data>::type& data, int page) {
    if (pick_ >= 0 && seen_++ != pick_) return *this;
    void* m = d_->allocate(sizeof(Frame), alignof(Frame));
    if (!m) { d_->overflow_ = true; return *this; }
    Frame* f = new (m) Frame;
    f->d_ = d_; f->parent_ = this;
    f->root_ = parent_ ? root_ : uint8_t(clamp(page, 0, DisplayBase::kPages - 1));
    f->sub_ = uint8_t(page);
    f->w_ = b.design.w; f->h_ = b.design.h; f->px_mm_ = float(b.design.w) / b.design.mm_w;
    f->own_ = b.options;
    (d_->last_frame_ ? d_->last_frame_->next_ : d_->frames_) = f;
    d_->last_frame_ = f;
    d_->dirty_ = true;
    f->pick_ = b.only;
    b.build(*f, data);
    if (f->pick_ >= 0) f->shrink();
    f->pick_ = -1;
    return *f;
}
inline void Frame::follow(const int& page) { if (parent_) follow_ = &page; else d_->follow(page); }
inline void Frame::waive(Rule r, const char* reason) {
    if (!parent_) { d_->waive(r, reason); return; }
    if (reason && *reason) { waived_ |= uint64_t(1) << int(r); why_ = reason; }
}

// StripBytes: size of ONE of two strip buffers. ArenaBytes: storage for all instruments of all pages.
// Buffers: 2 = draw while DMA sends; 1 saves memory and is just as fast when the port sends without DMA.
template <size_t StripBytes = 320 * 2 * 16, size_t ArenaBytes = 8192, int Buffers = 2>
class Display : public DisplayBase {
public:
    explicit Display(Panel& p, const Options& o = {}) : DisplayBase(p, o, strips_[0], StripBytes, Buffers, arena_, ArenaBytes) {}
private:
    static_assert(StripBytes % 8 == 0 && (Buffers == 1 || Buffers == 2), "whole multiples of 8 bytes, one or two buffers");
    alignas(8) uint8_t strips_[Buffers][StripBytes];
    alignas(16) uint8_t arena_[ArenaBytes];
};

// Several displays driven from one loop with a common time base.
template <int N>
class DisplayGroup {
public:
    template <class... D> explicit DisplayGroup(D&... d) : d_{&d...} { static_assert(sizeof...(D) == N, "number of displays"); }
    bool begin() { bool ok = true; for (auto* d : d_) ok = d->begin() && ok; return ok; }
    void poll(uint32_t now_us) { for (auto* d : d_) d->poll(now_us); }
private:
    DisplayBase* d_[N];
};
template <class... D> DisplayGroup(D&...) -> DisplayGroup<int(sizeof...(D))>;

}  // namespace rmui
