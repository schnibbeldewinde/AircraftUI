// Host tool: writes docs/PARTS.md, the adjustable properties of every single airliner instrument.
// usage: partsdoc > docs/PARTS.md
#include <cstdio>
#include <string>

#include "../emulator/wasm/virtual_panel.hpp"
#include <rmui/clusters_link.hpp>

using namespace rmui;

static const char* const kProps[] = {
#define NAME(name, type) #name,
    RMUI_PROPS(NAME)
#undef NAME
};
static const char* const kGroups[] = {
#define NAME(name) #name,
    RMUI_GROUPS(NAME)
#undef NAME
};
static const char* const kRoles[] = {"Background", "Primary", "Secondary", "Command", "Normal", "Caution", "Warning", "Advisory", "OnAlert", "Sky", "Ground", "Shade", "Label", "Key"};
static_assert(int(Role::Count) == 14);

static clusters::Data data;
static std::string signal_name(const SignalBase* s) {
#define NAME(name) if (s == &data.name) return #name;
    RMUI_DATA_SIGNALS(NAME)
#undef NAME
    return "?";
}
static std::string flag_name(const bool* f) {
#define NAME(name) if (f == &data.name) return #name;
    RMUI_DATA_FLAGS(NAME)
#undef NAME
    return "Schalter";
}

class Writer final : public Editor {
public:
    void group(Group g) override { flush(); g_ = g; }
    void flush() {
        // An unused coloured section or mark is not worth a line, nor is the geometry: the numbering goes on all the same.
        if (!line_.empty() && !(empty_ && (g_ == Group::Zone || g_ == Group::Limit)) && g_ != Group::Frame) printf("| %s | %s |\n", kGroups[int(g_)], line_.c_str());
        line_.clear(); empty_ = false;
    }
protected:
    bool number(Prop p, float& v) override {
        char b[40];
        bool color = p == Prop::ValueColor || p == Prop::PointerColor || p == Prop::RingColor || p == Prop::ZoneColor || p == Prop::LimitColor || p == Prop::Color || p == Prop::FillColor;
        if (color) { snprintf(b, sizeof b, "%s", kRoles[clamp(int(v), 0, 13)]); if (int(v) == 0) empty_ = true; }
        else snprintf(b, sizeof b, "%g", double(v));
        if (p < Prop::X && !(p >= Prop::NumberX && p <= Prop::NumberSize && v == 0) && !(p >= Prop::AngleFrom && p <= Prop::Radius)) put(p, b); else ++n_[int(p)];   // places are changed by eye, in the emulator
        return false;
    }
    void input(Prop p, Input& in) override { if (in.s) put(p, signal_name(in.s)); else ++n_[int(p)]; }
    void text(Prop p, const char*& t) override {
        std::string s = "„";
        for (const char* c = t ? t : ""; *c; ++c) { if (*c == '\n') s += "⏎"; else if (*c == '|') s += "\\|"; else s += *c; }
        put(p, s + "“");
    }
    void flag(Prop p, const bool*& f) override { if (f) put(p, flag_name(f)); else ++n_[int(p)]; }
private:
    void put(Prop p, const std::string& v) {
        int n = n_[int(p)]++;
        line_ += (line_.empty() ? "`" : " · `") + std::string(kProps[int(p)]) + (n ? ", " + std::to_string(n) : "") + "` " + v;
    }
    Group g_ = Group::Gauge;
    std::string line_;
    bool empty_ = false;
    int n_[int(Prop::Count)] = {};
};

int main() {
    puts("# Eigenschaften der Einzelinstrumente\n");
    puts("Erzeugt mit `python tools/build.py docs`, nicht von Hand ändern.\n");
    puts("Jede Eigenschaft lässt sich mit `.set(Prop::Name, Wert, Nummer)` ändern, erklärt im [Handbuch](USER_GUIDE.md#fertige-gruppen-verändern). Die Nummer steht hinter dem Komma, ohne Angabe ist sie 0. Dahinter steht der Wert ab Werk.\n");
    puts("```cpp\ndisplay.add(clusters::parts::ecam_egt1, daten).set(Prop::High, 1200).set(Prop::ZoneFrom, 900, 0);\n```\n");
    puts("Nicht aufgeführt sind freie Plätze für Bereiche und Marken sowie Orte und Winkel (`X`, `Y`, `Radius`, `AngleFrom` …). Die siehst du im Baukasten des Emulators. Bilder: [Galerie](images/README.md#einzelinstrumente-der-verkehrsflugzeuge).\n");
    puts("⏎ steht für `\\n`.\n");
    int n;
    const clusters::Example* e = clusters::parts::list(n);
    static VirtualPanel panel;
    for (int i = 0; i < n; ++i) {
        panel.configure(e[i].design);
        auto* d = new Display<800 * 2 * 16, 65536>(panel, e[i].options);
        e[i].build(d->whole(), data);
        printf("## %s\n\n| Teil | Eigenschaften |\n| --- | --- |\n", e[i].id);
        Writer w;
        d->whole().edit(w);
        w.flush();
        puts("");
        delete d;
    }
}
