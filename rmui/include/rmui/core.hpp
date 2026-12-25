// rmui core: maths, units and signals. No hardware, no heap, no libc I/O.
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace rmui {

struct Vec { float x, y; };
struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    constexpr int right() const { return x + w; }
    constexpr int bottom() const { return y + h; }
    constexpr float cx() const { return x + w * 0.5f; }
    constexpr float cy() const { return y + h * 0.5f; }
    constexpr Rect inset(int d) const { return {x + d, y + d, w - 2 * d, h - 2 * d}; }
    // Cell of an evenly divided grid.
    constexpr Rect cell(int cols, int rows, int c, int r, int cspan = 1, int rspan = 1) const {
        int x0 = x + w * c / cols, x1 = x + w * (c + cspan) / cols;
        int y0 = y + h * r / rows, y1 = y + h * (r + rspan) / rows;
        return {x0, y0, x1 - x0, y1 - y0};
    }
};

template <class T> constexpr T min(T a, T b) { return a < b ? a : b; }
template <class T> constexpr T max(T a, T b) { return a > b ? a : b; }
template <class T> constexpr T clamp(T v, T lo, T hi) { return v < lo ? lo : v > hi ? hi : v; }
constexpr float absf(float v) { return v < 0 ? -v : v; }
constexpr int ifloor(float v) {   // saturates, NaN gives 0
    if (!(v > -1e9f && v < 1e9f)) return v >= 1e9f ? 1000000000 : v <= -1e9f ? -1000000000 : 0;
    int i = int(v);
    return float(i) > v ? i - 1 : i;
}
constexpr int iceil(float v) { return -ifloor(-v); }
constexpr int iround(float v) { return ifloor(v + 0.5f); }
constexpr bool finite(float v) { return v > -1e9f && v < 1e9f; }  // also rejects NaN
inline float root(float v) { return v <= 0 ? 0 : __builtin_sqrtf(v); }

constexpr float wrap360(float d) { return d - 360.0f * float(ifloor(d / 360.0f)); }
constexpr float wrap180(float d) { return wrap360(d + 180.0f) - 180.0f; }

// Own sine so that every platform computes the same geometry.
constexpr float sin_deg(float d) {
    d = wrap180(d);
    if (d > 90) d = 180 - d;
    if (d < -90) d = -180 - d;
    float x = d * 0.017453292519943295f, x2 = x * x;
    return x * (1 + x2 * (-1.0f / 6 + x2 * (1.0f / 120 + x2 * (-1.0f / 5040 + x2 / 362880))));
}
constexpr float cos_deg(float d) { return sin_deg(d + 90); }
// Clock angle: 0 = up (12 o'clock), clockwise positive.
constexpr Vec polar(Vec c, float r, float deg) { return {c.x + r * sin_deg(deg), c.y - r * cos_deg(deg)}; }

// ---- Units are types: a height cannot be wired to a speed instrument ----
struct Scalar        { static constexpr const char* name = ""; };
struct Knots         { static constexpr const char* name = "KT"; };
struct Feet          { static constexpr const char* name = "FT"; };
struct FeetPerMinute { static constexpr const char* name = "FPM"; };
struct Degrees       { static constexpr const char* name = "DEG"; };
struct Percent       { static constexpr const char* name = "%"; };
struct Bar           { static constexpr const char* name = "BAR"; };
struct Celsius       { static constexpr const char* name = "C"; };
struct Volts         { static constexpr const char* name = "V"; };

enum class State : uint8_t { Valid, NoData, Invalid, OutOfRange, Stale };
struct Sample {
    float value = 0;
    State state = State::NoData;
    bool ok() const { return state == State::Valid; }
};

struct SignalOptions {
    float min = -1e8f, max = 1e8f;  // plausible range; outside -> failure flag
    uint32_t max_age_ms = 1000;     // 0 = age is not monitored
};

// Latest-value mailbox. set() is safe from an interrupt or the other core;
// each signal must have a single writer. Never read (= draw) in an interrupt that may cut into a set() on the same core:
// the reader waits until the writer is done.
class SignalBase {
public:
    explicit SignalBase(SignalOptions o = {}) : opt_(o) {}
    // Bound to a plain variable. Its age cannot be known, only range and validity.
    SignalBase(const volatile float* src, const volatile bool* valid, SignalOptions o) : opt_(o), src_(src), src_ok_(valid) {}
    SignalBase(const SignalBase&) = delete;
    SignalBase& operator=(const SignalBase&) = delete;

    void set(float v) { store(v, true); }
    void invalidate() { store(0, false); }
    Sample read(uint32_t now_ms) const;
    bool bound() const { return src_ != nullptr; }
    bool age_monitored() const { return !src_ && opt_.max_age_ms; }
    const SignalOptions& options() const { return opt_; }

private:
    void store(float v, bool ok) {
        uint32_t s = seq_.load(std::memory_order_relaxed);
        seq_.store(s + 1, std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_release);
        value_.store(v, std::memory_order_relaxed);
        valid_.store(ok, std::memory_order_relaxed);
        seq_.store(s + 2, std::memory_order_release);
    }
    SignalOptions opt_;
    const volatile float* src_ = nullptr;
    const volatile bool* src_ok_ = nullptr;
    std::atomic<uint32_t> seq_{0};
    std::atomic<float> value_{0};
    std::atomic<bool> valid_{false};
    // The writer needs no clock: the reader stamps a value when it first sees it.
    mutable std::atomic<uint32_t> seen_seq_{0}, seen_ms_{0};
};

template <class Unit = Scalar>
class Signal : public SignalBase {
public:
    using unit = Unit;
    using SignalBase::SignalBase;
};
// Your own unit is one line:   struct Kmh { static constexpr const char* name = "KM/H"; };   Signal<Kmh> speed;
// as<Degrees>(tilt) hands a signal with another unit to an instrument that asks for degrees. The number stays as it is.
template <class To, class From> Signal<To>& as(Signal<From>& s) { return static_cast<Signal<To>&>(static_cast<SignalBase&>(s)); }

template <class Unit = Scalar>
Signal<Unit> bind(const volatile float& v, SignalOptions o = {}) { return Signal<Unit>(&v, nullptr, o); }
template <class Unit = Scalar>
Signal<Unit> bind(const volatile float& v, const volatile bool& ok, SignalOptions o = {}) { return Signal<Unit>(&v, &ok, o); }

// Number to text without printf. Needs 20 bytes. Returns the length.
int format(char* out, float v, int decimals = 0, bool thousands = false);
int text_length(const char* s);

}  // namespace rmui
