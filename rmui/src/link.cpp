// Text lines "name=value" to signals. No heap, no locale, a damaged line changes nothing.
#include "rmui/link.hpp"

namespace rmui {

const char* parse(const char* s, float& v) {
    bool neg = *s == '-';
    if (neg || *s == '+') ++s;
    float x = 0, unit = 1;
    int digits = 0;
    for (; *s >= '0' && *s <= '9'; ++s, ++digits) x = min(x * 10 + float(*s - '0'), 1e9f);
    if (*s == '.') for (++s; *s >= '0' && *s <= '9'; ++s, ++digits) if (unit > 1e-6f) { unit /= 10; x += float(*s - '0') * unit; }
    v = neg ? -x : x;
    return digits ? s : nullptr;
}
static bool space(char c) { return c == ' ' || c == ',' || c == ';' || c == '\t'; }
static int hex(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }

bool LinkBase::feed(char c) {
    if (c == '\n' || c == '\r') {
        bool ok = false;
        if (skip_) ++errors_;
        else if (at_) { line_[at_] = 0; ok = take(); ++(ok ? lines_ : errors_); }
        at_ = 0; skip_ = false;
        return ok;
    }
    if (at_ < kLine - 1) line_[at_++] = c; else skip_ = true;
    return false;
}
bool LinkBase::take() {
    int star = 0, sum = 0;
    while (star < at_ && line_[star] != '*') sum ^= uint8_t(line_[star++]);
    if (star < at_) {
        if (at_ - star != 3 || hex(line_[star + 1]) * 16 + hex(line_[star + 2]) != sum || hex(line_[star + 2]) < 0) return false;
        line_[star] = 0;
    }
    return walk(false) && walk(true);   // nothing is set before the whole line proved to be valid
}
bool LinkBase::walk(bool apply) {
    const char* p = line_;
    int pairs = 0;
    while (true) {
        while (space(*p)) ++p;
        if (!*p) return pairs > 0;
        const char* name = p;
        while (*p && *p != '=' && !space(*p)) ++p;
        int len = int(p - name);
        if (*p != '=' || !len) return false;
        ++p;
        float v = 0;
        bool none = p[0] == '-' && (!p[1] || space(p[1]));
        p = none ? p + 1 : parse(p, v);
        if (!p || (*p && !space(*p))) return false;
        ++pairs;
        if (!apply) continue;
        const Entry* hit = nullptr;
        for (int i = 0; i < n_ && !hit; ++i) {
            int k = 0;
            while (k < len && e_[i].name[k] == name[k]) ++k;
            if (k == len && !e_[i].name[k]) hit = &e_[i];
        }
        if (!hit) ++unknown_;
        else if (hit->flag) { if (!none) *hit->flag = v > 0; }
        else if (none) hit->signal->invalidate();
        else hit->signal->set(v);
    }
}

}  // namespace rmui
