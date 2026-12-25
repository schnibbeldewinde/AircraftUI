// Anti-aliased software rasteriser that renders one horizontal strip at a time.
#pragma once
#include "core.hpp"

namespace rmui {

// Instruments draw with roles, never with colours. Themes and monochrome depend on it.
enum class Role : uint8_t { Background, Primary, Secondary, Command, Normal, Caution, Warning, Advisory, OnAlert, Sky, Ground, Shade, Label, Key, Count };   // Label: names of instruments; Key: rim and upper edge of a key. Both are ordinary white and grey except in GeneralAviation

struct Theme {
    const char* name;
    uint32_t rgb[int(Role::Count)];
    bool single_hue;  // colour carries no meaning -> code by shape and text
};
namespace themes {
extern const Theme Airliner, GeneralAviation, HudGreen, ColorMfd, Classic, NvisA, NvisB, MonoGreen, MonoYellow, MonoOrange, MonoRed, MonoWhite, MonoBlue;
}

enum class PixelFormat : uint8_t { RGB565, RGB666, RGB332, Gray4, Gray2, Mono1 };
constexpr bool is_color(PixelFormat f) { return f <= PixelFormat::RGB332; }
constexpr int bits_per_pixel(PixelFormat f) {
    constexpr int b[] = {16, 24, 8, 4, 2, 1};
    return b[int(f)];
}

enum class HAlign : uint8_t { Left, Center, Right };

// What lies behind a pointer. Edge: a dark border all around it; Drop: a dark shadow towards the lower right;
// Trail: the dark border, and in the colour of the pointer the way from the start of the scale, fading towards the start.
enum class Shadow : uint8_t { None, Edge, Drop, Trail };

// Surface of a filled area. Metal: brushed horizontally, in shades of its colour; Key: black, its colour shines at the upper edge.
enum class Finish : uint8_t { Plain, Metal, Key };

class Canvas {
public:
    // Working pixels: 16 bit RGB565 for colour panels, 8 bit luminance otherwise.
    Canvas(void* buffer, int width, PixelFormat f, const Theme& t);

    void begin_strip(int y0, int rows);
    // Transparent black: keeps the picture drawn so far in `copy` (behind_size() bytes). From then on black does not cover it,
    // but brings it back, also where an instrument wipes out something of its own. nullptr = black covers.
    void behind(void* copy);
    static constexpr size_t behind_size(int w, int rows, PixelFormat f) { return size_t(w) * size_t(rows) * (is_color(f) ? 2 : 1); }
    bool clear_black() const { return behind_ != nullptr; }
    void clip(Rect r);
    void clip_circle(Vec c, float r);
    void no_clip();
    struct Clip { int x0, x1, y0, y1; Vec c; float r; };
    Clip clip_state() const { return {cx0_, cx1_, cy0_, cy1_, cc_, cr_}; }
    void clip_state(const Clip& k) { cx0_ = k.x0; cx1_ = k.x1; cy0_ = k.y0; cy1_ = k.y1; cc_ = k.c; cr_ = k.r; }
    void clip_more(Rect r);   // keeps the present limits as well
    bool visible(float y0, float y1) const { return y1 >= float(cy0_) && y0 <= float(cy1_); }

    bool shape_coded() const { return !color_ || theme_->single_hue; }
    bool mono() const { return format_ == PixelFormat::Mono1; }

    void fill(Rect r, Role role);
    void frame(Rect r, int thickness, Role role);
    void polygon(const Vec* p, int n, Role role);    // convex, 3 to 8 points
    // The same with something dark behind it, `size` pixels wide, that sets it off from what lies below.
    void polygon(const Vec* p, int n, Role role, Shadow shadow, float size);
    void line(Vec a, Vec b, float width, Role role);  // flat ends
    void dashed(Vec a, Vec b, float width, float on, float off, Role role);
    void ring(Vec c, float r_in, float r_out, float deg0, float deg1, Role role);
    void circle(Vec c, float r, float width, Role role) { ring(c, r - width / 2, r + width / 2, 0, 360, role); }
    void disc(Vec c, float r, Role role) { ring(c, -1, r, 0, 360, role); }
    // Free shapes. width 0 = filled, otherwise an outline of this width inside the edge.
    void round_rect(Rect r, float radius, float width, Role role);
    void surface(Rect r, float radius, Finish f, Role role);                    // filled; without colours Metal and Key are plain areas
    // The way behind a pointer: strongest at the pointer and at the scale. Part of a ring from `start` to `now` (degrees), strongest at r_out;
    // or a strip along the straight line from `start` to `now`, `side` pixels wide (negative: to the left or above).
    void trail(Vec c, float r_in, float r_out, float start, float now, Role role);
    void trail(Vec start, Vec now, float side, Role role);
    void oval(Vec c, float a, float b, float rot, float width, Role role);      // half axes, turned clockwise by `rot`
    // Any area: `cross(y, x)` writes the ascending places where a horizontal line enters and leaves it (at most kCross) and returns their number.
    static constexpr int kCross = 24;
    template <class F> void area(float top, float bottom, Role role, F cross) {
        for (int y = max(cy0_, ifloor(top)); y < min(cy1_, iceil(bottom)); ++y) {
            float x[4][kCross];
            int n[4];
            for (int k = 0; k < 4; ++k) n[k] = min(cross(float(y) + (float(k) + 0.5f) / 4, x[k]), kCross) & ~1;
            area_row(y, x, n, role);
        }
    }

    // Text in the letter forms of MS33558, stroke 1/8 of the height. pos.y is the vertical centre.
    // Rotation turns around pos. "^" prints the degree sign. Lettering is in capitals as the standards ask for;
    // after a "~" it appears as written: "~Fuel Used".
    void text(Vec pos, const char* s, float height, Role role, HAlign a = HAlign::Center, float rot = 0);
    void segments(Vec pos, const char* s, float height, Role role, HAlign a = HAlign::Right);  // 7-segment
    void segments14(Vec pos, const char* s, float height, Role role, HAlign a = HAlign::Center);  // letters and digits
    static float text_width(const char* s, float height);
    static float segments_width(const char* s, float height);

    // Convert the working strip to the panel's own byte layout. Returns the byte count.
    // RGB565 and all narrower formats may be packed in place.
    size_t pack(uint8_t* out, bool page_layout) const;
    static size_t packed_size(int w, int rows, PixelFormat f) { return size_t((w * bits_per_pixel(f) + 7) / 8) * size_t(rows); }

private:
    void area_row(int y, const float (*x)[kCross], const int* n, Role role);
    bool row_span(int y, int& x0, int& x1) const;
    void span(int y, int x0, int x1, Role role);
    void blend(int x, int y, float cov, Role role);
    void tone(int y, int x0, int x1, Role base, Role over, int part);   // clipped run in a mixed colour, part = 0 ... 32 of `over`
    void haze(int x, int y, float cov, Role role);
    static void capsule_row(float* mask, int mx0, int mx1, float yc, Vec a, Vec b, float hw);

    void* buf_;
    const void* behind_ = nullptr;
    int w_, y0_ = 0, rows_ = 0;
    int cx0_ = 0, cx1_ = 0, cy0_ = 0, cy1_ = 0;
    Vec cc_{0, 0};
    float cr_ = 0;
    PixelFormat format_;
    bool color_;
    const Theme* theme_;
    uint16_t c565_[int(Role::Count)];
    uint8_t lum_[int(Role::Count)];
    bool black_[int(Role::Count)];   // looks like the background; not OnAlert, the lettering on coloured fields
};

}  // namespace rmui
