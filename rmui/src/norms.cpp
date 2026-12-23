// The rules with their sources, and the sizes that follow from viewing distance and pixel pitch.
#include "rmui/norms.hpp"

namespace rmui {

static const RuleInfo kRules[int(Rule::Count)] = {
    {"TEXT-01", Severity::Shall, "MIL-STD-1472H 5.17.18.2, 5.2.2.15.9.1", "Character height below the minimum visual angle for this context"},
    {"CODE-02", Severity::Shall, "MIL-STD-1472H 5.17.28", "More than three character sizes on one display"},
    {"CODE-02", Severity::Shall, "MIL-STD-1472H 5.17.28", "Larger character size is less than 150 % of the smaller one"},
    {"SCALE-03", Severity::Shall, "MIL-STD-1472H 5.2.4.6.6, Fig. 25", "Scale marks smaller than specified"},
    {"SCALE-03", Severity::Shall, "MIL-STD-1472H 5.2.4.6.6, Fig. 25", "Gap between major marks too small"},
    {"SCALE-02", Severity::Shall, "MIL-STD-1472H 5.2.4.6.1", "Graduation is not 1, 2 or 5 units or a decimal multiple"},
    {"SCALE-02", Severity::Shall, "MIL-STD-1472H 5.2.4.6.3/.4", "More than nine minor marks between numbered marks"},
    {"SCALE-04", Severity::Shall, "MIL-STD-1472H 5.2.4.7.4", "Scale does not start at zero and no reason is given"},
    {"SCALE-01", Severity::Shall, "MIL-STD-1472H 5.1.2.3.7", "Moving circular scale with fixed pointer shall be avoided"},
    {"DIAL-01", Severity::Shall, "MIL-STD-1472H 5.2.4.10.3", "Ends of the dial outside 225-300 / 60-135 degrees or not symmetrical"},
    {"DIAL-03", Severity::Shall, "MIL-STD-1472H 5.2.4.10.6", "Break between the scale ends below 10 degrees"},
    {"RATE-01", Severity::Shall, "MIL-STD-1472H 5.17.22.1.1.1", "Digits to be read exactly change more than once per second"},
    {"RATE-01", Severity::Shall, "MIL-STD-1472H 5.17.22.1.1.2", "Digits showing a trend must change three to four times per second"},
    {"ALERT-01", Severity::Shall, "MIL-STD-411F 5.1.3.4", "Alerts flash; in the cockpit they are steady"},
    {"FLASH-02", Severity::Should, "MIL-STD-411F 4.1.3.5", "Flash rate outside 3-5 Hz (fast) or 1-2 Hz (slow)"},
    {"FLASH-01", Severity::Shall, "MIL-STD-1472H 5.17.27.3", "Flash rates less than 2 Hz apart"},
    {"SEG-01", Severity::Should, "MIL-STD-1472H 5.2.2.20.2", "Seven-segment characters are for numbers only"},
    {"SEG-01", Severity::Shall, "MIL-STD-1472H 5.2.2.20.5", "Segment characters below 16 minutes of arc"},
    {"MONO-01", Severity::Shall, "MIL-STD-1472H 5.2.2.20.8", "Blue emitter on a monochrome display"},
    {"HDG-01", Severity::Shall, "MIL-STD-1295A 4.1.5", "Heading scale shows less than 90 degrees"},
    {"HDG-02", Severity::Should, "MIL-HDBK-759C Fig. 5", "Azimuth dial needs a numeral at least every 30 degrees"},
    {"HUD-02", Severity::Should, "USAF IFC-TR-91-01 App. A 7.2", "More than four climb/dive lines visible"},
    {"ZONE-01", Severity::Should, "MIL-STD-1472H 5.2.4.9.2", "Zone lies outside the scale"},
    {"BAR-01", Severity::Should, "NUREG-0700 1.2.4-7", "Normal range exceeds 10 % of the deviation scale"},
    {"PIE-01", Severity::Should, "MIL-HDBK-761A 5.3.8.8", "Pie chart is only for shares of a whole"},
    {"DATA-01", Severity::Should, "AC 25-11B 4, 6.2.1.7", "Bound variable: age of the value cannot be monitored"},
    {"RATE-02", Severity::Should, "AC 25-11B 5.9", "Attitude is updated at less than 15 Hz"},
    {"PERF-01", Severity::Project, "PLAN.md 6.2", "Measured frame rate below target"},
    {"PERF-02", Severity::Project, "PLAN.md 3.2", "The bus cannot reach the target frame rate"},
    {"FIT-01", Severity::Project, "PLAN.md 3.5", "Content does not fit at the required size"},
    {"FIT-02", Severity::Project, "PLAN.md 3.5", "Instruments overlap or leave the display"},
    {"INFO-01", Severity::Project, "PLAN.md 7.2 F", "No standard found for this kind of display"},
    {"MEM-01", Severity::Project, "PLAN.md 5.7", "Fixed storage exhausted, element dropped"},
    {"SET-01", Severity::Project, "edit.hpp", "A setting names a property that this block does not have"},
};
const RuleInfo& info(Rule r) { return kRules[int(r)]; }

void Report::add(Rule r, float measured, float limit) {
    for (int i = 0; i < n_; ++i)
        if (f_[i].rule == r && f_[i].instrument == current) return;
    if (n_ >= kMax) { ++dropped_; return; }
    const char* why = nullptr;
    for (int i = 0; i < nw_; ++i) if (w_[i].r == r) why = w_[i].why;
    if (!why && (block_waived >> int(r) & 1)) why = block_why;
    f_[n_++] = {r, current, measured, limit, why};
}
void Report::waive(Rule r, const char* reason) {
    if (reason && *reason && nw_ < kWaivers) w_[nw_++] = {r, reason};
}
int Report::violations() const {
    int v = 0;
    for (int i = 0; i < n_; ++i) v += !f_[i].waived && info(f_[i].rule).severity == Severity::Shall;
    return v;
}

void settle_zones(Zone* z, int n, float lo, float hi) {
    for (int i = 0; i < n; ++i) {
        if (z[i].open == Zone::Up) z[i].to = hi;
        if (z[i].open == Zone::Down) z[i].from = lo;
        if (z[i].role != Role::Caution) continue;
        for (int k = 0; k < n; ++k) {   // caution ends where the warning begins
            if (z[k].role != Role::Warning || z[k].open != z[i].open) continue;
            if (z[i].open == Zone::Up && z[k].from > z[i].from) z[i].to = min(z[i].to, z[k].from);
            if (z[i].open == Zone::Down && z[k].to < z[i].to) z[i].from = max(z[i].from, z[k].to);
        }
    }
}

Style make_style(const Options& o, float px_per_mm, PixelFormat f, bool fluid) {
    Style s{};
    s.opt = &o;
    s.roll = o.rolling_digits ? Roll::Smooth : Roll::Off;
    s.roll_set = false;
    s.ppa = max(0.01f, o.viewing_mm * kMinute * px_per_mm);
    s.mono = f == PixelFormat::Mono1;
    s.shape = !is_color(f) || o.theme->single_hue;
    s.fluid = fluid && !s.mono;
    // Whole pixels, rounded up, so that the default never falls below the limit.
    s.text = max(5.0f, float(iceil(text_arcmin(o.context) * o.text_scale * s.ppa - 0.01f)));
    if (s.fluid) s.text = max(3.0f, text_arcmin(o.context) * o.text_scale * s.ppa);
    float k = o.mark_scale;
    auto len = [&](float m) { return s.fluid ? max(1.5f, m * k * s.ppa) : max(2.0f, float(iceil(m * k * s.ppa - 0.01f))); };
    s.major_len = len(27); s.mid_len = len(20); s.minor_len = len(12);
    // 1472H asks for 15' wide light marks but also for 9' minor pitch, which would merge them.
    // The widths of the same table for dark marks are used instead (4' and 3').
    s.major_w = max(1.0f, 4 * k * s.ppa);
    s.minor_w = max(1.0f, 3 * k * s.ppa);
    if (s.mono) { s.major_w = float(iround(s.major_w)); s.minor_w = float(iround(s.minor_w)); }
    s.gap = max(2.0f, 4 * s.ppa * min(1.0f, k));
    s.hair = max(1.0f, 2 * s.ppa * min(1.0f, k));
    if (s.mono) s.hair = float(max(1, iround(s.hair)));
    return s;
}

bool Scale::candidate(int i, float& st) const {
    static const float m[3] = {1, 2, 5};
    float p = 0.001f;
    for (int k = i / 3; k > 0; --k) p *= 10;
    st = m[i % 3] * p;
    return i < 27;
}
static float snap_step(float v, float st, bool up) {
    float q = v / st;
    int n = up ? iceil(q - 0.001f) : ifloor(q + 0.001f);
    return float(n) * st;
}
void Scale::apply(float st) {
    major = st;
    a = snap_step(lo, st, false);
    b = snap_step(hi, st, true);
    if (b <= a) b = a + st;
    decimals = 0;
    for (float s = st; decimals < 3 && absf(s - float(iround(s))) > 0.001f; s *= 10) ++decimals;
}
void Scale::subdivide(float spacing, const Style& s) {
    if (minor >= 0) { sub = max(1, minor); return; }
    float m = major;
    while (m >= 9.99f) m /= 10;
    while (m < 0.999f) m *= 10;
    static const int one[] = {10, 5, 2, 1}, two[] = {10, 4, 2, 1}, five[] = {10, 5, 1};
    const int* o = m < 1.5f ? one : m < 3 ? two : five;
    float pitch = max(s.arc(9) * min(1.0f, s.opt->mark_scale), s.minor_w + 2);
    while (*o > 1 && spacing / float(*o) < pitch) ++o;
    sub = *o;
}
void Scale::check(float spacing, const Style& s, Report& r) const {
    if (spacing < s.arc(86) * 0.99f) r.add(Rule::MarkSpacing, spacing / s.ppa, 86);
    if (s.opt->mark_scale < 0.99f) r.add(Rule::MarkSize, 27 * s.opt->mark_scale, 27);
    float m = major;
    while (m >= 9.99f) m /= 10;
    while (m < 0.999f) m *= 10;
    if (!angular && absf(m - 1) > 0.01f && absf(m - 2) > 0.01f && absf(m - 5) > 0.01f) r.add(Rule::Graduation, major, 0);
    if (sub > 10) r.add(Rule::MinorMarks, float(sub - 1), 9);
    if (lo > 0 && !origin_justified) r.add(Rule::ScaleOrigin, lo, 0);
    for (int i = 0; i < zones; ++i)
        if (zone[i].from < a - 0.001f || zone[i].to > b + 0.001f) r.add(Rule::ZoneCount, zone[i].to, b);
}
float Scale::widest_label(float h) const {
    char t[20];
    format(t, a, decimals);
    float w = Canvas::text_width(t, h);
    format(t, b, decimals);
    return max(w, Canvas::text_width(t, h));
}

}  // namespace rmui
