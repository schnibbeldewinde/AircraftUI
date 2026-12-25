// Norm limits, sizing and the findings report. Every rule carries its source.
#pragma once
#include "edit.hpp"

namespace rmui {

enum class Rule : uint8_t {
    TextHeight, SizeLevels, SizeRatio, MarkSize, MarkSpacing, Graduation, MinorMarks, ScaleOrigin, MovingScale,
    DialSweep, DialBreak, DigitRate, GrossRate, FlashAlert, FlashRates, FlashSpacing, SegmentText, SegmentSize, EmitterColor,
    HeadingWindow, HeadingNumerals, LadderLines, ZoneCount, DeviationNormal, PieDetail, DataAge, AttitudeRate,
    FrameRate, BusRate, DoesNotFit, Overlap, NotStandardised, Capacity, NoProperty, Count
};
enum class Severity : uint8_t { Shall, Should, Project };  // Project = own requirement of this library
struct RuleInfo {
    const char* id;
    Severity severity;
    const char* source;
    const char* text;
};
const RuleInfo& info(Rule r);

struct Finding {
    Rule rule;
    int8_t instrument;   // index on the page, -1 = display
    float measured, limit;
    const char* waived;  // reason, or nullptr
};

class Report {
public:
    static constexpr int kMax = 64, kWaivers = 10;
    void clear() { n_ = 0; dropped_ = 0; }
    void add(Rule r, float measured = 0, float limit = 0);
    void waive(Rule r, const char* reason);
    void clear_waivers() { nw_ = 0; }
    uint64_t block_waived = 0;      // rules justified by the block whose instrument is being checked
    const char* block_why = nullptr;
    int size() const { return n_; }
    int dropped() const { return dropped_; }
    const Finding& operator[](int i) const { return f_[i]; }
    // Violations of "shall" rules that nobody justified.
    int violations() const;
    int8_t current = -1;

private:
    Finding f_[kMax];
    struct { Rule r; const char* why; } w_[kWaivers];
    int n_ = 0, nw_ = 0, dropped_ = 0;
};

// The context decides which limits apply.
enum class Context : uint8_t { Cockpit, Hud, Helicopter, Ground };
constexpr float text_arcmin(Context c) {   // default height
    return c == Context::Hud ? 28.0f : c == Context::Ground ? 15.0f : 24.0f;
}
constexpr float text_arcmin_min(Context c) {  // hard limit
    return c == Context::Ground ? 10.0f : text_arcmin(c);
}

// Everything defaults to the standards and stays adjustable. Going below a limit is reported, not blocked.
struct Options {
    Context context = Context::Cockpit;
    const Theme* theme = &themes::ColorMfd;
    float viewing_mm = 600;
    float text_scale = 1;       // 1 = height required by the context
    float mark_scale = 1;       // 1 = MIL-STD-1472H Fig. 25
    float target_fps = 30;
    float digit_hz = 1;         // values to be read exactly
    float gross_hz = 4;         // digits that accompany a pointer or tape
    bool rolling_digits = false; // the last digit of every value rolls continuously (deviates for values to be read exactly)
    bool flash_alerts = false;  // cockpit alerts are steady (411F 5.1.3.4)
    float flash_fast_hz = 3.75f, flash_slow_hz = 1.25f;
    bool clear_black = false;   // black parts are transparent: what lies behind an instrument or block shows through its background, and scale and pointer of a round gauge through its number block (takes RAM for one more strip where they overlap)
};

struct Style {
    const Options* opt;
    float ppa;                       // pixels per minute of arc
    float text;                      // text height, px
    float major_len, mid_len, minor_len, major_w, minor_w;
    float gap;
    float hair;                      // thin line
    bool fluid;                      // scaled as a whole: heights need not be whole pixels
    bool mono, shape;                // 1 bit panel; colour carries no meaning
    Roll roll;                       // Off, Snap or Smooth
    bool roll_set;                   // chosen for this block: also overrides counters that roll by design
    float hz(bool gross) const { float f = gross ? opt->gross_hz : opt->digit_hz; return roll == Roll::Snap ? min(f, 2.0f) : f; }   // a rolling number has to come to rest
    float arc(float minutes) const { return minutes * ppa; }
};
Style make_style(const Options& o, float px_per_mm, PixelFormat f, bool fluid = false);
constexpr float kMinute = 0.0002908882f;   // rad

struct Zone {
    enum Open : uint8_t { No, Up, Down };   // Up: from a value to the end of the scale, whatever the range is
    float from = 0, to = 0; Role role = Role::Background; Open open = No;
};
void settle_zones(Zone* z, int n, float lo, float hi);   // fills in the open ends

// One graduated scale. solve() picks a permitted graduation for the space available.
struct Scale {
    float lo = 0, hi = 100, step = 0;  // step 0 = automatic
    int minor = -1;                    // subdivisions of a major step, -1 = automatic
    bool origin_justified = false;
    bool angular = false;              // degrees: steps of 30 are standard (759C Fig. 3)
    Zone zone[6];
    int zones = 0;
    // results
    float a = 0, b = 100, major = 10;
    int sub = 1, decimals = 0;

    float fraction(float v) const { return (clamp(v, a, b) - a) / (b - a); }
    int majors() const { return iround((b - a) / major); }
    bool candidate(int i, float& st) const;     // i-th permitted step, ascending
    void apply(float st);                       // extend to whole steps
    void subdivide(float spacing_px, const Style& s);
    void check(float spacing_px, const Style& s, Report& r) const;
    float widest_label(float h) const;
};

}  // namespace rmui
