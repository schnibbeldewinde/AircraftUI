// Reading signals safely, and numbers to text without printf.
#include "rmui/core.hpp"

namespace rmui {

Sample SignalBase::read(uint32_t now) const {
    float v;
    bool ok;
    if (src_) {
        v = *src_;
        ok = !src_ok_ || *src_ok_;
    } else {
        // Sequence lock: odd = the writer is busy, changed = it was busy meanwhile. Then read again. The writer never waits.
        uint32_t a, b;
        do {
            a = seq_.load(std::memory_order_acquire);
            v = value_.load(std::memory_order_relaxed);
            ok = valid_.load(std::memory_order_relaxed);
            std::atomic_thread_fence(std::memory_order_acquire);
            b = seq_.load(std::memory_order_relaxed);
        } while (a != b || (a & 1));
        if (a == 0) return {0, State::NoData};
        // Age counts from the first frame that saw this value, so the writer needs no clock.
        if (seen_seq_.load(std::memory_order_relaxed) != a) {
            seen_ms_.store(now, std::memory_order_relaxed);
            seen_seq_.store(a, std::memory_order_relaxed);
        }
    }
    if (!ok) return {0, State::Invalid};
    if (!finite(v) || v < opt_.min || v > opt_.max) return {0, State::OutOfRange};
    if (age_monitored() && now - seen_ms_.load(std::memory_order_relaxed) > opt_.max_age_ms) return {v, State::Stale};
    return {v, State::Valid};
}

int text_length(const char* s) { int n = 0; while (s[n]) ++n; return n; }

int format(char* out, float v, int dec, bool thousands) {
    int n = 0;
    if (!finite(v)) { out[0] = '-'; out[1] = '-'; out[2] = 0; return 2; }
    int p = 1;
    dec = clamp(dec, 0, 6);
    for (int i = 0; i < dec; ++i) p *= 10;
    v = clamp(v * float(p), -2e9f, 2e9f);
    bool neg = v < 0;
    uint32_t i = uint32_t(neg ? -v : v);
    if ((neg ? -v : v) - float(i) >= 0.5f) ++i;
    if (neg && i) out[n++] = '-';
    uint32_t whole = i / uint32_t(p), frac = i % uint32_t(p);
    char t[12];
    int k = 0;
    do { t[k++] = char('0' + whole % 10); whole /= 10; } while (whole);
    while (k) { --k; out[n++] = t[k]; if (thousands && k && k % 3 == 0) out[n++] = ','; }
    if (dec) {
        out[n++] = '.';
        for (int q = p / 10; q; q /= 10) out[n++] = char('0' + frac / uint32_t(q) % 10);
    }
    out[n] = 0;
    return n;
}

}  // namespace rmui
