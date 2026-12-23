// Values over a serial line, one text line per message:   n1=88.2 egt=640 gear=1*5F
//   name=value   sets a signal or a switch;   name=-   marks a signal as invalid (failure flag)
//   *5F          optional check: XOR of all characters before the star, two hex digits. A line with a wrong check is dropped as a whole.
// Works with every source of characters: USB serial, UART, a socket. The emulator can send its values in this form.
#pragma once
#include "core.hpp"

namespace rmui {

class LinkBase {
public:
    struct Entry { const char* name; SignalBase* signal; bool* flag; };
    // Feed every received character; true = a line was complete and valid.
    // Call it from one place only: a signal has a single writer.
    bool feed(char c);
    void feed(const char* p, size_t n) { while (n--) feed(*p++); }
    uint32_t lines() const { return lines_; }       // accepted
    uint32_t errors() const { return errors_; }     // too long, wrong check, not name=value
    uint32_t unknown() const { return unknown_; }   // names nobody asked for; they do no harm
protected:
    LinkBase(Entry* e, int size) : e_(e), size_(size) {}
    LinkBase(const LinkBase&) = delete;
    void put(const char* name, SignalBase* s, bool* f) { if (n_ < size_) e_[n_++] = {name, s, f}; }
private:
    static constexpr int kLine = 192;
    bool take();
    bool walk(bool apply);
    Entry* e_;
    int size_, n_ = 0, at_ = 0;
    bool skip_ = false;
    uint32_t lines_ = 0, errors_ = 0, unknown_ = 0;
    char line_[kLine];
};

// Link<8> link;  link.add("egt", egt).add("gear", gear_down);  while (Serial.available()) link.feed(char(Serial.read()));
template <int N>
class Link : public LinkBase {
public:
    Link() : LinkBase(e_, N) {}
    template <class U> Link& add(const char* name, Signal<U>& s) { put(name, &s, nullptr); return *this; }   // the name is not copied
    Link& add(const char* name, bool& flag) { put(name, nullptr, &flag); return *this; }
private:
    Entry e_[N];
};

// Reads a decimal number; returns the character behind it, or nullptr.
const char* parse(const char* s, float& v);

}  // namespace rmui
