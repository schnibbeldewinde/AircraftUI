// Alerting after MIL-STD-411F: severities, master signal, acknowledgement.
#pragma once
#include "core.hpp"

namespace rmui {

enum class Severity411 : uint8_t { Warning, Caution, Advisory };
using Level = Severity411;

struct Alert {
    uint8_t id;
    Level level;
    const char* text;
    bool active, acked;
    uint32_t order;  // newest first within a level
};

// Two cores: define() everything before the drawing core starts. After that one core may raise and clear while the other draws;
// at worst a change shows one frame later.
class Alerts {
public:
    static constexpr int kMax = 24;
    // Text must outlive this object (normally a literal). Returns false when the table is full.
    bool define(uint8_t id, Level level, const char* text) {
        if (n_ >= kMax || find(id)) return false;
        a_[n_++] = {id, level, text, false, false, 0};
        return true;
    }
    void raise(uint8_t id) {
        Alert* a = find(id);
        if (a && !a->active) { a->order = ++counter_; a->acked = false; a->active = true; }   // active last: another core may be reading
    }
    void clear(uint8_t id) { if (Alert* a = find(id)) a->active = a->acked = false; }
    void set(uint8_t id, bool on) { on ? raise(id) : clear(id); }
    // Master goes out and is armed again; the individual message stays (411F 5.1.3.5).
    void acknowledge() { for (int i = 0; i < n_; ++i) if (a_[i].active) a_[i].acked = true; }

    bool master(Level l) const {
        for (int i = 0; i < n_; ++i) if (a_[i].active && !a_[i].acked && a_[i].level == l) return true;
        return false;
    }
    int count() const { return n_; }
    const Alert& operator[](int i) const { return a_[i]; }
    // Active alerts by urgency, newest first. Returns the number written.
    int sorted(const Alert** out, int cap) const {
        int k = 0;
        for (int i = 0; i < n_; ++i) {
            if (!a_[i].active) continue;
            int p = 0;
            while (p < k && !before(a_[i], *out[p])) ++p;
            if (p >= cap) continue;
            if (k < cap) ++k;
            for (int j = k - 1; j > p; --j) out[j] = out[j - 1];
            out[p] = &a_[i];
        }
        return k;
    }
    int active() const { int k = 0; for (int i = 0; i < n_; ++i) k += a_[i].active; return k; }

private:
    static bool before(const Alert& x, const Alert& y) {
        return x.level != y.level ? x.level < y.level : x.order > y.order;
    }
    Alert* find(uint8_t id) { for (int i = 0; i < n_; ++i) if (a_[i].id == id) return &a_[i]; return nullptr; }
    Alert a_[kMax];
    int n_ = 0;
    uint32_t counter_ = 0;
};

}  // namespace rmui
