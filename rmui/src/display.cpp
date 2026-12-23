#include "rmui/display.hpp"

namespace rmui {

void* DisplayBase::allocate(size_t n, size_t align) {
    size_t at = (used_ + align - 1) / align * align;
    if (at + n > arena_bytes_) return nullptr;
    used_ = at + n;
    stats_.arena_used = used_;
    return arena_ + at;
}
void DisplayBase::clear_pages() {
    for (Page& p : pages_) { p.n_ = 0; p.first_ = p.last_ = nullptr; }
    frames_ = last_frame_ = nullptr;
    follow_ = nullptr;
    report_.clear_waivers();   // reasons belong to the layout that is being dropped
    used_ = 0;
    cur_ = 0;
    overflow_ = false;
    dirty_ = full_ = true;
}

bool DisplayBase::touch(int x, int y) {
    Page& p = pages_[cur_];
    bool used = false;
    for (Instrument* e = p.first_; e; e = e->next_) {
        const Rect& b = e->bounds;
        if (visible(*e) && x >= b.x && y >= b.y && x < b.right() && y < b.bottom()) used = e->touch({float(x), float(y)}) || used;
    }
    return used;
}

bool DisplayBase::begin() {
    const PanelDesc& d = panel_.desc();
    int work = d.format == PixelFormat::RGB666 ? 3 : is_color(d.format) ? 2 : 1;
    rows_ = int(strip_bytes_ / size_t(d.w * work));
    if (rows_ >= 8) rows_ -= rows_ % 8;
    if (rows_ < 1 || (d.page_layout && rows_ < 8)) return started_ = false;
    if ((d.h + rows_ - 1) / rows_ > 128) return started_ = false;   // hash table
    rows_ = min(rows_, d.h);
    full_ = true;
    layout();
    return started_ = true;
}

bool DisplayBase::visible(const Instrument& e) {
    int sub = e.sub_;
    for (const Frame* f = e.frame_; f->parent_; f = f->parent_) {
        if (f->cur_ != sub) return false;
        sub = f->sub_;
    }
    return true;
}
// Position and factor of something w x h large. `unit` is the factor that zoom 1 stands for.
DisplayBase::Space DisplayBase::spot(const Place& p, float w, float h, float unit, Rect area) {
    if (p.how == Place::How::Zoom) return {p.x, p.y, unit * p.zoom};
    Rect r = p.r.w > 0 ? p.r : area;
    float k = min(float(r.w) / w, float(r.h) / h);
    return {float(r.x) + (float(r.w) - w * k) / 2, float(r.y) + (float(r.h) - h * k) / 2, k};
}
void DisplayBase::resolve(Frame& f) {
    const PanelDesc& d = panel_.desc();
    const Frame& p = *f.parent_;
    const Options& po = p.parent_ ? p.opt_ : opt_;
    float pm = p.parent_ ? p.px_mm_ : float(d.w) / d.mm_w;
    Rect a = p.area();
    if (!p.parent_ && d.round) a = a.inset(iround(float(min(a.w, a.h)) * 0.1465f));   // a rectangle inside the round glass
    // Zoom 1: every detail appears under the angle it was designed for.
    Space q = spot(f.place_, float(f.w_), float(f.h_), po.viewing_mm * pm / (f.own_.viewing_mm * f.px_mm_), a);
    float pk = p.parent_ ? p.k_ : 1, px = p.parent_ ? p.x_ : 0, py = p.parent_ ? p.y_ : 0;
    f.x_ = px + q.x * pk; f.y_ = py + q.y * pk; f.k_ = q.k * pk;
    f.opt_ = opt_;
    f.opt_.context = f.own_.context; f.opt_.viewing_mm = f.own_.viewing_mm;
    f.opt_.text_scale = f.own_.text_scale; f.opt_.mark_scale = f.own_.mark_scale;
    f.style_ = make_style(f.opt_, f.px_mm_ * f.k_, d.format, absf(f.k_ - 1) > 0.001f);
}
void DisplayBase::resolve(Instrument& e) {
    const PanelDesc& d = panel_.desc();
    const Frame& f = *e.frame_;
    bool own = f.parent_ != nullptr;
    float k = own ? f.k_ : 1, x = own ? f.x_ : 0, y = own ? f.y_ : 0, x0, y0, x1, y1;
    e.style_ = own ? &f.style_ : &style_;
    if (e.place_.how == Place::How::Rect) {
        const Rect& r = e.place_.r;
        x0 = float(r.x); y0 = float(r.y); x1 = float(r.right()); y1 = float(r.bottom());
    } else {
        const Options& o = own ? f.opt_ : opt_;
        float pm = own ? f.px_mm_ : float(d.w) / d.mm_w, unit = 24 * o.viewing_mm * kMinute * pm;
        Vec n = e.size_units();
        n = {max(1.0f, n.x), max(1.0f, n.y)};
        Space q = spot(e.place_, n.x, n.y, unit, f.area());
        x0 = q.x; y0 = q.y; x1 = x0 + n.x * q.k; y1 = y0 + n.y * q.k;
        if (!e.own_) {
            void* m = allocate(sizeof(Style), alignof(Style));
            if (m) e.own_ = new (m) Style; else overflow_ = true;
        }
        if (e.own_) { *e.own_ = make_style(o, pm * k * q.k / unit, d.format, true); e.style_ = e.own_; }
    }
    e.bounds.x = iround(x + x0 * k); e.bounds.y = iround(y + y0 * k);
    e.bounds.w = iround(x + x1 * k) - e.bounds.x; e.bounds.h = iround(y + y1 * k) - e.bounds.y;
}

void DisplayBase::layout() {
    dirty_ = false;
    full_ = true;
    const PanelDesc& d = panel_.desc();
    style_ = make_style(opt_, float(d.w) / d.mm_w, d.format);
    report_.clear();
    report_.current = -1;
    if (bus_fps(d) < opt_.target_fps) report_.add(Rule::BusRate, bus_fps(d), opt_.target_fps);
    if (!is_color(d.format) && opt_.theme == &themes::MonoBlue) report_.add(Rule::EmitterColor);
    for (Frame* f = frames_; f; f = f->next_) resolve(*f);
    for (Page& g : pages_) for (Instrument* e = g.first_; e; e = e->next_) resolve(*e);
    if (overflow_) report_.add(Rule::Capacity, float(used_), float(arena_bytes_));
    Page& p = pages_[cur_];
    float size[8];
    int sizes = 0;
    int index = 0;
    for (Instrument* at = p.first_; at; at = at->next_, ++index) {
        Instrument& e = *at;
        if (!visible(e)) continue;
        report_.current = int8_t(min(index, 127));
        const Frame& f = *e.frame_;
        report_.block_waived = f.parent_ ? f.waived_ : 0;
        report_.block_why = f.why_;
        if (e.style_ != &style_) {   // the size the eye really sees, not the one of the design
            float seen = e.text_px(*e.style_) / style_.ppa, limit = text_arcmin_min(opt_.context);
            if (seen < limit * 0.99f) { uint64_t w = report_.block_waived; report_.block_waived = 0; report_.add(Rule::TextHeight, seen, limit); report_.block_waived = w; }
        }
        e.layout(*e.style_, report_);
        if (e.is_attitude() && min(bus_fps(d), opt_.target_fps) < 15) report_.add(Rule::AttitudeRate, min(bus_fps(d), opt_.target_fps), 15);
        const Rect& b = e.bounds;
        bool out = b.x < 0 || b.y < 0 || b.right() > d.w || b.bottom() > d.h;
        for (Instrument* k = p.first_; k != at && !out; k = k->next_) {
            if (e.overlay() || k->overlay() || !visible(*k)) continue;
            const Rect& o = k->bounds;
            out = b.x < o.right() - 1 && o.x < b.right() - 1 && b.y < o.bottom() - 1 && o.y < b.bottom() - 1;
        }
        if (out) report_.add(Rule::Overlap);
        float t = e.text_px(*e.style_);
        int k = 0;
        while (k < sizes && size[k] < t - 0.5f) ++k;
        if ((k == sizes || size[k] > t + 0.5f) && sizes < 8) {
            for (int j = sizes; j > k; --j) size[j] = size[j - 1];
            size[k] = t;
            ++sizes;
        }
    }
    report_.current = -1;
    report_.block_waived = 0;
    if (sizes > 3) report_.add(Rule::SizeLevels, float(sizes), 3);
    for (int k = 1; k < sizes; ++k) if (size[k] < size[k - 1] * 1.45f) report_.add(Rule::SizeRatio, size[k] / size[k - 1] * 100, 150);
}

static uint32_t hash(const uint8_t* p, size_t n) {
    uint32_t h = 2166136261u;
    const uint32_t* w = reinterpret_cast<const uint32_t*>(p);
    for (; n >= 4; n -= 4) { h = (h ^ *w++) * 16777619u; h ^= h >> 15; }
    for (p = reinterpret_cast<const uint8_t*>(w); n; --n) h = (h ^ *p++) * 16777619u;
    return h;
}

void DisplayBase::render(uint32_t now) {
    if (follow_) show(*follow_);
    for (Frame* f = frames_; f; f = f->next_)
        if (f->follow_ && *f->follow_ != f->cur_) { f->cur_ = *f->follow_; dirty_ = true; }
    if (!started_ && !begin()) return;
    if (dirty_) layout();
    const PanelDesc& d = panel_.desc();
    uint32_t t0 = clock_ ? clock_() : 0, waited = 0;
    auto wait = [&] {
        uint32_t t = clock_ ? clock_() : 0;
        panel_.wait();
        if (clock_) waited += clock_() - t;
    };
    panel_.begin_frame();
    Page& p = pages_[cur_];
    for (Instrument* e = p.first_; e; e = e->next_) if (visible(*e)) e->latch(now, *e->style_);   // as late as possible, all from one moment
    if (++stats_.frames % 64 == 0) full_ = true;                  // heal a panel that lost data
    stats_.bytes = stats_.strips = stats_.strips_sent = 0;
    int buf = 0;
    for (int y = 0, n = 0; y < d.h; y += rows_, ++n) {
        int rows = min(rows_, d.h - y);
        uint8_t* b = strips_ + size_t(buf) * strip_bytes_;
        // 18 bit output is wider than the working pixel: start at the end of the buffer and expand forward.
        uint8_t* work = d.format == PixelFormat::RGB666 ? b + size_t(rows) * size_t(d.w) / 2 * 2 : b;
        if (buffers_ == 1) wait();
        Canvas c(work, d.w, d.format, *opt_.theme);
        c.begin_strip(y, rows);
        for (const Instrument* at = p.first_; at; at = at->next_) {
            const Instrument& e = *at;
            if (!visible(e)) continue;
            if (e.bounds.w >= 8 && e.bounds.h >= 8 && e.bounds.y < y + rows + 32 && e.bounds.bottom() > y - 32) e.draw(c, *e.style_);
        }
        size_t bytes = c.pack(b, d.page_layout);
        uint32_t h = hash(b, bytes);
        ++stats_.strips;
        if (!full_ && h == hash_[n]) continue;      // unchanged strip: the panel still holds it
        hash_[n] = h;
        wait();
        panel_.write(y, rows, b, bytes);
        stats_.bytes += uint32_t(bytes);
        ++stats_.strips_sent;
        if (buffers_ > 1) buf ^= 1;
    }
    wait();
    full_ = false;
    if (clock_) { stats_.frame_us = clock_() - t0; stats_.wait_us = waited; }
}

bool DisplayBase::poll(uint32_t now) {
    if (!stats_.frames) { ms_ = now / 1000; rest_us_ = now % 1000; }
    else { rest_us_ += now - last_us_; ms_ += rest_us_ / 1000; rest_us_ %= 1000; }
    last_us_ = now;
    uint32_t period = uint32_t(1000000.0f / max(1.0f, opt_.target_fps));
    if (stats_.frames && int32_t(now - next_us_) < 0) return false;
    if (stats_.frames && now - next_us_ >= period) { ++stats_.missed; next_us_ = now; }
    if (!stats_.frames) next_us_ = now;
    next_us_ += period;
    render(ms_);
    return true;
}

}  // namespace rmui
