// Airliner clusters rebuilt after pictures of ECAM, EICAS and engine monitors, and the rolling counters.
// These layouts follow the aircraft makers, not MIL-STD-1472H; every deviation carries a reason (waiver).
#pragma once
#include "clusters.hpp"

namespace rmui::clusters {
namespace build {
using namespace rmui;

// Part of `a` in per mille.
constexpr Rect pm(Rect a, int x, int y, int w, int h) { return {a.x + a.w * x / 1000, a.y + a.h * y / 1000, a.w * w / 1000, a.h * h / 1000}; }

inline void airliner_reasons(Frame& d) {
    const char* why = "Rebuild of an airliner display";
    static const Rule known[] = {Rule::DialSweep, Rule::ScaleOrigin, Rule::Graduation, Rule::MarkSpacing, Rule::MarkSize, Rule::MovingScale, Rule::HeadingWindow, Rule::HeadingNumerals};
    for (Rule r : known) d.waive(r, why);
}

// The instruments of these displays without their place: used by the pages below and one by one in clusters_parts.hpp.
namespace gauge {
using M = EngineGauge::Mark;
using V = StripGauge::Value;
inline EngineGauge ecam_epr(Signal<Scalar>& s) { return EngineGauge{s}.dial(400, 560, 360).arc(225, 455).scale(1, 1.7f, 0.1f).numerals(1, 1.0f, 1.2f, 1.4f).limit(1.6f, Role::Caution, M::Tick).pointer(0, 1120).readout(3, 420, 660, 540, 230); }
inline EngineGauge ecam_egt(Signal<Celsius>& s) { return EngineGauge{s}.dial(400, 560, 360).arc(270, 450).scale(0, 1000, 200).numerals(100, 400, 800).zone(850, 1000, Role::Warning).limit(850, Role::Caution, M::Tick).pointer(450, 1120).readout(0, 420, 660, 440, 230); }
inline EngineGauge ecam_n1(Signal<Percent>& s) { return EngineGauge{s}.dial(400, 620, 360).arc(240, 460).scale(20, 110, 10).numerals(10, 40, 100).zone(102, 110, Role::Warning).pointer(0, 1120).readout(1, 480, 720, 480, 230, false); }
inline EngineGauge wide_epr(Signal<Scalar>& s, Signal<Scalar>& command) { return EngineGauge{s}.dial(440, 560, 400).arc(225, 455).scale(1, 1.7f, 0.1f).numerals(1, 1.0f, 1.2f, 1.4f).limit(1.45f, Role::Caution, M::Block).bug(command, Role::Advisory).pointer(0, 1080).readout(3, 440, 660, 560, 230); }
inline EngineGauge wide_egt(Signal<Celsius>& s) { return EngineGauge{s}.dial(440, 720, 400).arc(270, 450).scale(0, 1000, 500).zone(850, 1000, Role::Warning).limit(850, Role::Caution, M::Block).pointer(500, 1100).readout(0, 210, 690, 470, 290); }
inline EngineGauge wide_n1(Signal<Percent>& s) { return EngineGauge{s}.dial(440, 600, 400).arc(240, 460).scale(20, 110, 20).numerals(10, 40, 100).zone(102, 110, Role::Warning).pointer(0, 1080).readout(1, 500, 700, 500, 240, false); }
inline EngineGauge pack_arc(Signal<Percent>& s) { return EngineGauge{s}.dial(500, 1500, 620).arc(318, 402).scale(0, 100).pointer(700, 1060); }
inline ActionList fire_actions(Data& v) {
    return ActionList{}.title("ENG 1 FIRE", Role::Warning).step("-THR LEVER 1", "IDLE", v.step[0]).step("-ENG MASTER 1", "OFF", v.step[1]).step("-ENG 1 FIRE P/B", "PUSH", v.step[2])
        .step("-AGENT 1", "DISCH", v.step[3]).step("-ATC", "NOTIFY", v.step[4]);
}
inline ActionList landing_memo(Data& v) {
    return ActionList{}.prefix("LDG").step("LDG GEAR", "DN", v.gear, "LDG GEAR DN").step("SIGNS", "ON", v.yes, "SIGNS ON").step("CABIN", "CHECK", v.yes, "CABIN READY")
        .step("SPLRS", "ARM", v.armed, "SPLRS ARM").step("FLAPS", "FULL", v.flaps_full, "FLAPS FULL");
}
inline ActionList takeoff_memo(Data& v) {
    return ActionList{}.prefix("T.O", false).pending(Role::Normal).step("AUTO BRK", "MAX", v.no).step("SIGNS", "ON", v.yes, "SIGNS ON").step("CABIN", "CHECK", v.yes, "CABIN READY")
        .step("SPLRS", "ARM", v.armed, "SPLRS ARM").step("FLAPS", "T.O", v.no).step("T.O CONFIG", "TEST", v.no);
}
inline SketchOf<20> permanent_data(Data& v) {   // lower edge of the system pages
    return SketchOf<20>{}.line(10, 40, 990, 40, Role::Primary, 1).line(340, 40, 340, 980, Role::Primary, 1).line(625, 40, 625, 980, Role::Primary, 1)
        .text(30, 270, "TAT", Role::Primary, HAlign::Left).value(225, 270, v.tat).plus().text(270, 270, "^C", Role::Advisory)
        .text(30, 720, "SAT", Role::Primary, HAlign::Left).value(225, 720, v.sat).plus().text(270, 720, "^C", Role::Advisory)
        .clock(585, 500, v.utc, Role::Normal)
        .text(645, 270, "GW", Role::Primary, HAlign::Left).value(920, 270, v.gw).text(960, 270, "KG", Role::Advisory)
        .text(645, 720, "CG", Role::Primary, HAlign::Left).value(920, 720, v.cg, 1).text(960, 720, "%", Role::Advisory);
}
inline Tape pfd_speed(Data& v) { return SpeedTape{v.ias}.window(100).shaded().bug(v.ias_cmd).drum(Drum{3}.smooth().glass()); }
inline Attitude pfd_attitude(Data& v) { return Attitude{v.pitch, v.roll}.director(v.fd_pitch, v.fd_roll).slip(v.slip); }
inline Tape pfd_altitude(Data& v) { return AltitudeTape{v.alt}.mirrored().window(800).shaded().bug(v.alt_cmd).drum(Drum{5}.step(20).smooth().glass()); }
inline Tape standby_speed(Data& v) { return SpeedTape{v.ias}.window(80).shaded().drum(Drum{3}.smooth().glass()); }
inline Attitude standby_attitude(Data& v) { return Attitude{v.pitch, v.roll}.slip(v.slip); }
inline Tape standby_altitude(Data& v) { return AltitudeTape{v.alt}.mirrored().window(600).shaded().drum(Drum{5}.step(20).smooth().glass()); }
inline KeyPanel baro_keys(Data& v) { return KeyPanel{v.baro_key}.lamps(false).key("-BARO", 10, 50, 320, 900, 1).key("STD", 345, 50, 310, 900, 2).key("BARO+", 670, 50, 320, 900, 3); }
inline EngineGauge eicas_n1(Signal<Percent>& s) { return EngineGauge{s}.dial(480, 580, 420).arc(45, 285).scale(0, 105, 10).numerals(10, 20, 40, 60, 80, 100).wedge().limit(103, Role::Warning).readout(1, 440, 10, 530, 190).values(Role::Primary); }
inline EngineGauge eicas_egt(Signal<Celsius>& s) { return EngineGauge{s}.dial(480, 580, 420).arc(90, 300).scale(0, 1000).wedge().limit(1000, Role::Warning).readout(0, 440, 10, 530, 190).values(Role::Primary); }
inline EngineGauge eicas_n2(Signal<Percent>& s) { return EngineGauge{s}.dial(460, 520, 415).arc(90, 300).scale(0, 110).wedge().limit(110, Role::Warning).readout(1, 440, 40, 520, 190).values(Role::Primary); }
inline StripGauge eicas_oil_p(Signal<Scalar>& s, V side) { return StripGauge{s}.scale(0, 200).limit(200, Role::Warning).limit(25, Role::Warning).readout(side); }
inline StripGauge eicas_oil_t(Signal<Celsius>& s, V side) { return StripGauge{s}.scale(0, 160).limit(160, Role::Warning).readout(side); }
inline EngineGauge tank(Signal<Scalar>& s, int i) {
    static const char* const name[6] = {"TANK 1", "TANK 2", "CTR", "TANK 3", "TANK 4", "TRIM"};
    return EngineGauge{s}.dial(500, 310, 360).arc(240, 480).scale(0, 1000, 500).wedge().readout(0, 150, 560, 700, 200).values(Role::Primary).named(name[i]);
}
template <class U> EngineGauge mvp(Signal<U>& s, int dec) { return EngineGauge{s}.text(1.5f).dial(400, 510, 330).arc(180, 410).ring(Role::Normal).pointer(600, 950, Role::Advisory).readout(dec, 250, 480, 740, 200, false); }
inline EngineGauge mvp_ng(Signal<Percent>& s) { return mvp(s, 1).scale(0, 110).zone(102, 110, Role::Warning); }
inline EngineGauge mvp_itt(Signal<Celsius>& s) { return mvp(s, 0).scale(0, 1000).zone(850, 1000, Role::Warning); }
inline EngineGauge mvp_np(Signal<Scalar>& s) { return mvp(s, 0).scale(0, 2600).zone(100, 700, Role::Caution).zone(2300, 2600, Role::Warning); }
inline EngineGauge mvp_trq(Signal<Percent>& s) { return mvp(s, 0).scale(0, 120).zone(95, 105, Role::Caution).zone(105, 120, Role::Warning); }
template <class U> StripGauge strip(Signal<U>& s, const char* name, int dec) { return StripGauge{s}.arrow(Role::Advisory).readout(V::Below, dec, Role::Normal).named(name); }
inline StripGauge strip_fuel_p(Signal<Scalar>& s) { return strip(s, "FUEL P", 1).scale(0, 60).zone(0, 5, Role::Warning).zone(5, 55, Role::Normal).zone(55, 60, Role::Warning); }
inline StripGauge strip_oil_p(Signal<Scalar>& s) { return strip(s, "OIL P", 0).scale(0, 200).zone(0, 20, Role::Warning).zone(20, 50, Role::Caution).zone(50, 170, Role::Normal).zone(170, 190, Role::Caution).zone(190, 200, Role::Warning); }
inline StripGauge strip_oil_t(Signal<Celsius>& s) { return strip(s, "OIL T", 0).scale(0, 160).zone(0, 20, Role::Caution).zone(20, 145, Role::Normal).zone(145, 160, Role::Warning); }
inline StripGauge strip_fuel(Signal<Scalar>& s, const char* name) { return strip(s, name, 0).scale(0, 1000).zone(0, 80, Role::Warning).zone(80, 200, Role::Caution).zone(200, 1000, Role::Normal); }
inline StripGauge strip_flow(Signal<Scalar>& s) { return strip(s, "F.FLOW", 1).scale(0, 100).zone(0, 100, Role::Normal); }
// Piston engine on a round display: open arcs with a triangle inside, a large number, flat scales.
template <class U> EngineGauge piston(Signal<U>& s, int dec, const char* name) {
    return EngineGauge{s}.dial(494, 790, 455).arc(306, 455).band(130).arrow().values(Role::Primary).readout(dec, 70, 650, 560, 350, false).digits(0, 0, 60).named(name);
}
inline EngineGauge piston_man(Signal<Scalar>& s) { return piston(s, 1, "MAN").scale(0, 36).zone(8, 28, Role::Normal).zone(32, 33, Role::Caution).limit(34, Role::Warning, M::Inside); }
inline EngineGauge piston_rpm(Signal<Scalar>& s) { return piston(s, 0, "RPM").scale(0, 3000).zone(1900, 2300, Role::Normal).zone(2400, 2500, Role::Caution).limit(2550, Role::Warning, M::Inside); }
template <class U> FlatGauge flat(Signal<U>& s, const char* name, const char* unit, int dec = 0) { return FlatGauge{s}.readout(true, dec).unit(unit).named(name); }
inline FlatGauge flat_oil_p(Signal<Scalar>& s) { return flat(s, "OIL P", "PSI").scale(0, 200).zone(90, 170, Role::Normal).limit(25, Role::Warning).limit(195, Role::Warning); }
inline FlatGauge flat_oil_t(Signal<Celsius>& s) { return flat(s, "OIL T", "^C").scale(0, 125).zone(0, 118, Role::Normal).limit(120, Role::Warning); }
inline FlatGauge flat_fuel_p(Signal<Scalar>& s) { return flat(s, "FUEL P", "PSI", 1).scale(0, 60).limit(5, Role::Warning).limit(55, Role::Warning); }
inline FlatGauge flat_fuel_f(Signal<Scalar>& s) { return flat(s, "FUEL F", "GPH", 1).scale(0, 80).zone(20, 60, Role::Normal); }
inline CylinderBars cylinders(Data& v) {
    return CylinderBars{}.cylinder(v.cht1, v.gas1).cylinder(v.cht2, v.gas2).cylinder(v.cht3, v.gas3).cylinder(v.cht4, v.gas4).cylinder(v.cht5, v.gas5).cylinder(v.cht6, v.gas6)
        .single(v.tit).head(0, 600, 450).gas(0, 1600).names("CHT^F", "EGT^F", "TIT^F");
}
inline Shape tank_column(Signal<Scalar>& s) { return Shape::rect(500).fill(Role::Advisory).line(Role::Primary, 1).follow(s, 0, 1000, Motion::Up).zone(0, 150, Role::Warning); }
// Two propeller engines on a portrait display: round black dials, the value closes them at the bottom; flat scales with a marker for each engine.
// The pointers reach into the band; their dark border keeps them apart from it.
template <class U> RoundGauge twin(Signal<U>& s, const char* name, int dec = 0) { RoundGauge g{s, dec}; g.arc(255, 450).arrow(Role::Primary, 960).shadow().corner(300).named(name); return g; }
inline EngineGauge twin_itt(Signal<Celsius>& s) { return twin(s, "ITT\n^C").scale(0, 1400, 1400).zone(310, 800, Role::Normal).limit(820, Role::Warning, M::Inside).limit(970, Role::Warning, M::Inside); }
inline EngineGauge twin_trq(Signal<Scalar>& s) { return twin(s, "TRQ\nFT-LB").scale(0, 1600, 1600).zone(20, 1290, Role::Normal).limit(1320, Role::Warning, M::Inside).limit(1490, Role::Warning, M::Inside); }
inline EngineGauge twin_prop(Signal<Scalar>& s) { return twin(s, "PROP\nRPM").scale(0, 2500, 2500).zone(1120, 2190, Role::Normal).limit(2230, Role::Warning, M::Inside).limit(2410, Role::Warning, M::Inside); }
inline EngineGauge twin_ng(Signal<Percent>& s) { return twin(s, "NG\n%", 1).scale(0, 108, 108).zone(58, 99, Role::Normal).limit(101, Role::Warning, M::Inside); }
inline FlatGauge pair_flow(Data& v) { return FlatGauge{v.pph1}.second(v.pph2).scale(0, 600, 100).shadow().thick(250).named("FF PPH"); }
inline FlatGauge pair_oil_p(Data& v) { return FlatGauge{v.oil_p1}.second(v.oil_p2).scale(0, 200).readout(true, 0, Role::Normal).zone(40, 80, Role::Caution).zone(80, 175, Role::Normal).limit(40, Role::Warning).limit(180, Role::Warning).shadow().thick(250).named("OIL PSI"); }
inline FlatGauge pair_oil_t(Data& v) { return FlatGauge{v.oil_t1}.second(v.oil_t2).scale(0, 125).readout(true, 0, Role::Normal).zone(30, 108, Role::Normal).limit(110, Role::Warning).shadow().thick(250).named("OIL ^C"); }
// Disc that stands still while both propellers run at the same speed and turns towards the faster one.
inline void prop_sync(Frame& d, Rect r, Signal<Degrees>& angle) {
    d.add(Shape::oval().fill(Role::Background).line(Role::Secondary, 1).at(r));
    for (int i = 0; i < 4; ++i)
        d.add(PathOf<6>{500, 500, 316, 57, 407, 29, 500, 20, 593, 29, 684, 57}.closed().fill(Role::Primary).no_line().turned(float(i) * 90).follow(angle, -360, 360, Motion::Turn, -360, 360).at(r));
}
// Engine monitor of a small aircraft, as close to the picture as possible: brushed metal, keys with a sheen, small letters, small units.
// Behind every pointer the way from the start of the scale shows as a fading trail. Made for themes::GeneralAviation.
inline void private_reasons(Frame& d) { airliner_reasons(d); d.waive(Rule::TextHeight, "Small units and names as on the original"); }
inline EngineGauge ga_itt(Signal<Celsius>& s) { return twin_itt(s).shadow(Shadow::Trail); }
inline EngineGauge ga_trq(Signal<Scalar>& s) { return twin_trq(s).shadow(Shadow::Trail); }
inline EngineGauge ga_prop(Signal<Scalar>& s) { return twin_prop(s).shadow(Shadow::Trail).named("~Prop\nRPM"); }
inline EngineGauge ga_ng(Signal<Percent>& s) { return twin_ng(s).shadow(Shadow::Trail); }
inline FlatGauge ga_flow(Data& v) { return pair_flow(v).shadow(Shadow::Trail).named("~Fuel Flow PPH"); }
inline FlatGauge ga_oil_p(Data& v) { return pair_oil_p(v).shadow(Shadow::Trail).named("~Oil PSI"); }
inline FlatGauge ga_oil_t(Data& v) { return pair_oil_t(v).shadow(Shadow::Trail).named("~Oil ^C"); }
constexpr int down(Rect r, float px) { return iround(px * 1000 / float(r.h)); }     // per mille; puts smaller or larger lettering on the same line
constexpr float kSmall = 0.72f;
inline void ga_metal(Frame& d, Rect r) { d.add(Symbol{}.at(r).fill(0, 0, 1000, 1000).finish(Finish::Metal)); }
// Dark field with a rim beside a dial: name on the left, number and small unit on the right.
template <class U> void ga_field(Frame& d, Rect r, const char* name, Signal<U>& s, const char* unit = nullptr) {
    SketchOf<5> k;
    k.at(r).fill(0, 0, 1000, 1000, Role::Background).rounded(30).box(0, 0, 1000, 1000, Role::Secondary).rounded(30)
        .text(60, 500 + down(r, 1), name, Role::Label, HAlign::Left, 0.8f).value(unit ? 770 : 930, 500, s, 0, Role::Primary);
    if (unit) k.text(785, 500 + down(r, 0.5f), unit, Role::Primary, HAlign::Left, kSmall);
    d.add(k);
}
// Message: dark until it lights up.
inline void ga_message(Frame& d, Rect r, const char* t, const bool& on) {
    d.add(Symbol{}.at(r).fill(0, 0, 1000, 1000, Role::Background).rounded(25).text(500, 500, t, Role::Shade).tile(0, 0, 1000, 1000, t, Role::Advisory).rounded(25).when(on));
}
inline void ga_timer(Frame& d, Rect r) { d.add(Symbol{}.at(r).fill(0, 0, 1000, 1000, Role::Background).rounded(25).text(500, 500, "--:--", Role::Shade)); }   // starter timer, not running
// Key with one large number: "~Fuel Used", 37 GAL. A second line in the name moves the number down.
template <class U> void ga_key(Frame& d, Rect r, const char* line1, const char* line2, Signal<U>& s, const char* unit) {
    int y = line2 ? 660 : 610;
    SketchOf<6> k;
    k.at(r).fill(0, 0, 1000, 1000, Role::Key).finish(Finish::Key).rounded(8).box(0, 0, 1000, 1000, Role::Key).rounded(8).text(500, line2 ? 160 : 230, line1, Role::Label);
    if (line2) k.text(500, 355, line2, Role::Label);
    d.add(k.value(560, y, s, 0, Role::Primary, HAlign::Right, 1.5f).text(600, y + down(r, 2.6f), unit, Role::Primary, HAlign::Left));
}
inline void ga_power(Frame& d, Rect r, Data& v) {   // both alternators and the bus
    int low = down(r, 1.5f);
    d.add(SketchOf<10>{}.at(r).fill(0, 0, 1000, 1000, Role::Background).rounded(10).text(500, 125, "1 ALT 2", Role::Label)
              .value(240, 355, v.amps, 0, Role::Primary).text(265, 355 + low, "A", Role::Primary, HAlign::Left, kSmall).value(840, 355, v.amps2, 0, Role::Primary).text(865, 355 + low, "A", Role::Primary, HAlign::Left, kSmall)
              .line(40, 500, 960, 500, Role::Shade, 1).text(500, 635, "BUS", Role::Label).value(610, 860, v.volts, 1, Role::Primary).text(640, 860 + low, "V", Role::Primary, HAlign::Left, kSmall));
}
inline void ga_panel(Frame& d, Rect r) { d.add(Symbol{}.at(r).fill(0, 0, 1000, 1000, Role::Background).rounded(6).line(35, 367, 965, 367, Role::Shade, 1).line(35, 684, 965, 684, Role::Shade, 1)); }   // behind the three flat scales
inline void ga_menu(Frame& d, Rect r, Data& v) {
    d.add(KeyPanel{v.softkey}.lamps(false).rounded(15).finish(Finish::Key).key("", 0, 0, 1000, 1000, 0).at(r));
    d.add(SketchOf<8>{}.at(r).fill(170, 110, 660, 480, Role::Advisory).rounded(6).text(500, 790, "~Menu")
              .line(330, 215, 780, 215, Role::OnAlert).line(330, 350, 780, 350, Role::OnAlert).line(330, 485, 780, 485, Role::OnAlert)
              .fill(220, 185, 55, 60, Role::OnAlert).fill(220, 320, 55, 60, Role::OnAlert).fill(220, 455, 55, 60, Role::OnAlert));
}
template <class U> EngineGauge b737(Signal<U>& s, int dec) { return EngineGauge{s}.dial(400, 490, 285).arc(90, 300).values(Role::Primary).pointer(0, 1000, Role::Primary).readout(dec, 420, 60, 540, 260); }
inline EngineGauge b737_n1(Signal<Percent>& s, Signal<Percent>& reference) { return b737(s, 1).scale(0, 105, 10).numerals(10, 0, 20, 40, 60, 80, 100).limit(101, Role::Caution).limit(105, Role::Warning).bug(reference, Role::Normal, M::Vee).drum(Drum{3, 1}.bare()); }
inline EngineGauge b737_egt(Signal<Celsius>& s) { return b737(s, 0).scale(0, 1000).limit(930, Role::Caution).limit(970, Role::Warning); }
inline EngineGauge b737_n2(Signal<Percent>& s) { return b737(s, 1).scale(0, 110).limit(105, Role::Warning).drum(Drum{3, 1}.bare()); }
inline EngineGauge b737_ff(Signal<Scalar>& s) { return b737(s, 0).arc(90, 315).scale(0, 6000, 1000).numerals(1000, 0, 2000, 4000, 6000); }
template <class U> EngineGauge b737_small(Signal<U>& s) { return EngineGauge{s}.dial(450, 500, 350).pointer(0, 900, Role::Primary).ring(Role::Primary); }
inline EngineGauge b737_oil_p(Signal<Scalar>& s) { return b737_small(s).arc(110, 420).scale(0, 200).numerals(1, 0, 100, 200).zone(0, 25, Role::Warning); }
inline EngineGauge b737_oil_t(Signal<Celsius>& s) { return b737_small(s).arc(110, 380).scale(0, 200).numerals(1, 0, 100).zone(160, 200, Role::Warning).limit(145, Role::Caution); }
inline EngineGauge b737_vib(Signal<Scalar>& s) { return b737_small(s).arc(215, 460).scale(0, 5, 1).numerals(1, 0, 2, 4); }
inline EngineGauge b737_hyd(Signal<Scalar>& s) { return b737_small(s).arc(135, 415).scale(0, 4000, 1000).numerals(1000, 1000, 3000).zone(0, 1500, Role::Warning).zone(3500, 4000, Role::Warning).limit(3500, Role::Caution); }
}  // namespace gauge

//[drums]
inline void drums(Frame& d, Data& v) {   // counters that roll to the next number
    Rect a = d.area().inset(4);
    auto p = d.page(0);
    // Old altimeter: the last drum runs in steps of 20 and shows its neighbours.
    p.add(Dial{v.alt}.at(a.cell(3, 5, 0, 0, 1, 3).inset(3)).revolution(1000).drum(Drum{5}.step(20).smooth().size(1.5f)).named("ALT"));
    // Numerals snap to the next one and then rest (MIL-HDBK-759C Fig. 10).
    p.add(Dial{v.ias}.at(a.cell(3, 5, 1, 0, 1, 3).inset(3)).revolution(100).drum(Drum{3}.size(1.5f)).named("KT"));
    p.add(Dial{v.rpm1}.at(a.cell(3, 5, 2, 0, 1, 3).inset(3)).scale(0, 100).drum(Drum{3, 1}));
    // The same counters on electronic displays: one window, no separate drums.
    p.add(CounterPointer{v.alt}.at(a.cell(3, 5, 0, 3, 1, 2).inset(3)).revolution(1000).drum(Drum{5}.step(20).smooth().glass()));
    p.add(Readout{v.alt}.at(a.cell(3, 5, 1, 3)).drum(Drum{5}.size(1.5f)).named("SNAP"));
    p.add(Readout{v.alt}.at(a.cell(3, 5, 1, 4)).drum(Drum{5}.smooth().size(1.5f)).named("SMOOTH"));
    p.add(SpeedTape{v.ias}.at(pm(a, 680, 610, 110, 380)).window(50).drum(Drum{3}.smooth().glass()));
    p.add(AltitudeTape{v.alt}.at(pm(a, 840, 610, 150, 380)).mirrored().window(600).drum(Drum{5}.step(20).smooth().glass()));
}
//[/drums]

//[ecam_parts]
// Upper engine display, narrow layout: gauges in two columns, names between them.
inline void ecam_engines(Frame& d, Data& v) {
    Rect a = d.area();
    auto p = d.page(0);
    for (int i = 0; i < 2; ++i) {
        int x = i ? 370 : 15;
        p.add(gauge::ecam_epr(i ? v.epr2 : v.epr1).at(pm(a, x, 5, 250, 190)));
        p.add(gauge::ecam_egt(i ? v.egt2 : v.egt).at(pm(a, x, 200, 250, 190)));
        p.add(gauge::ecam_n1(i ? v.rpm2 : v.rpm1).at(pm(a, x, 395, 250, 165)));
    }
    p.add(Sketch{}.at(a)
              .text(320, 80, "EPR").text(320, 285, "EGT").text(320, 325, "^C", Role::Advisory).text(320, 460, "N1").text(320, 500, "%", Role::Advisory)
              .text(320, 555, "N2").text(320, 592, "%", Role::Advisory).value(230, 585, v.n2_1, 1).value(525, 585, v.n2_2, 1)
              .line(240, 577, 280, 562).line(360, 562, 400, 577)
              .text(690, 100, "CL", Role::Advisory).line(672, 122, 708, 122, Role::Advisory, 1).value(900, 100, v.epr_lim, 3)
              .text(740, 190, "F.F").text(880, 190, "KG/H", Role::Advisory).value(800, 235, v.ff1).value(960, 235, v.ff2)
              .text(670, 290, "FOB:", Role::Primary, HAlign::Left).value(905, 290, v.fob).text(950, 290, "KG", Role::Advisory)
              .line(0, 625, 600, 625).line(650, 625, 1000, 625).line(625, 60, 625, 590).line(625, 660, 625, 980));
    p.add(FlapIndicator{v.slats, v.flaps, v.flap_text}.at(pm(a, 645, 345, 345, 260)));
}
// Upper engine display, wide layout: flows and core speed outside the gauges.
inline void ecam_engines_wide(Frame& d, Data& v, const char* core) {
    Rect a = d.area();
    auto p = d.page(0);
    for (int i = 0; i < 2; ++i) {
        int x = i ? 590 : 190;
        p.add(gauge::wide_epr(i ? v.epr2 : v.epr1, v.epr_cmd).at(pm(a, x, 15, 235, 190)));
        p.add(gauge::wide_egt(i ? v.egt2 : v.egt).at(pm(a, x, 220, 235, 150)));
        p.add(gauge::wide_n1(i ? v.rpm2 : v.rpm1).at(pm(a, x, 380, 235, 170)));
    }
    p.add(Sketch{}.at(a)
              .text(505, 110, "EPR").text(505, 290, "EGT").text(505, 325, "^C", Role::Advisory).text(505, 460, "N1").text(505, 495, "%", Role::Advisory)
              .text(910, 50, "TOGA", Role::Advisory).value(980, 90, v.epr_lim, 3)
              .text(20, 290, "FF", Role::Primary, HAlign::Left).text(80, 290, "KG/H", Role::Advisory, HAlign::Left).value(150, 330, v.ff1)
              .text(840, 290, "FF", Role::Primary, HAlign::Left).text(900, 290, "KG/H", Role::Advisory, HAlign::Left).value(980, 330, v.ff2)
              .text(30, 440, core, Role::Primary, HAlign::Left).text(105, 440, "%", Role::Advisory).value(150, 480, v.n2_1, 1)
              .text(850, 440, core, Role::Primary, HAlign::Left).text(925, 440, "%", Role::Advisory).value(980, 480, v.n2_2, 1)
              .text(20, 625, "FOB :", Role::Primary, HAlign::Left).value(275, 625, v.fob).text(320, 625, "KG", Role::Advisory)
              .line(0, 690, 590, 690).line(690, 690, 1000, 690).line(640, 715, 640, 970));
    p.add(FlapIndicator{v.slats, v.flaps, v.flap_text}.at(pm(a, 520, 560, 440, 125)).text(1));
}
//[/ecam_parts]

//[ecam_fire]
inline void ecam_fire(Frame& d, Data& v) {   // warning with its action list
    airliner_reasons(d);
    ecam_engines(d, v);
    Rect a = d.area();
    d.page(0).add(gauge::fire_actions(v).at(pm(a, 10, 645, 590, 350)));
    d.page(0).add(Sketch{}.at(pm(a, 650, 645, 350, 350)).text(10, 60, "IGNITION", Role::Normal, HAlign::Left).text(10, 180, "ENG A.ICE", Role::Normal, HAlign::Left));
}
//[/ecam_fire]

//[ecam_ldg]
inline void ecam_ldg(Frame& d, Data& v) {   // landing memo
    airliner_reasons(d);
    ecam_engines(d, v);
    Rect a = d.area();
    d.page(0).add(gauge::landing_memo(v).at(pm(a, 10, 645, 590, 350)));
    d.page(0).add(Sketch{}.at(pm(a, 650, 645, 350, 350)).text(10, 60, "PARK BRK", Role::Caution, HAlign::Left).text(10, 180, "IGNITION", Role::Normal, HAlign::Left));
}
//[/ecam_ldg]

//[ecam_ewd]
inline void ecam_ewd(Frame& d, Data& v) {   // memo page, wide layout
    airliner_reasons(d);
    ecam_engines_wide(d, v, "N2");
    d.page(0).add(Sketch{}.at(pm(d.area(), 0, 700, 1000, 300))
                      .text(20, 80, "GND SPLRS ARMED", Role::Normal, HAlign::Left).text(20, 210, "SEAT BELTS", Role::Normal, HAlign::Left).text(20, 340, "NO SMOKING", Role::Normal, HAlign::Left)
                      .text(670, 80, "PARK BRK", Role::Normal, HAlign::Left).text(670, 210, "LDG LT", Role::Normal, HAlign::Left));
}
//[/ecam_ewd]

//[ecam_to]
inline void ecam_to(Frame& d, Data& v) {   // take-off memo: open steps in blue
    airliner_reasons(d);
    ecam_engines_wide(d, v, "N3");
    d.page(0).add(gauge::takeoff_memo(v).at(pm(d.area(), 10, 705, 600, 290)));
    d.page(0).add(Sketch{}.at(pm(d.area(), 650, 705, 350, 290)).text(20, 40, "PARK BRK", Role::Normal, HAlign::Left).text(20, 175, "CABIN READY", Role::Normal, HAlign::Left));
}
//[/ecam_to]

//[bleed]
inline void bleed_page(Frame& d, Frame::PageRef p, Rect a, Data& v) {
    airliner_reasons(d);
    Sketch k;
    k.at(a).text(20, 40, "BLEED", Role::Primary, HAlign::Left, 1.5f).line(20, 80, 190, 80, Role::Primary, 1);
    k.line(280, 150, 280, 135, Role::Normal).line(280, 135, 800, 135, Role::Normal).line(800, 135, 800, 150, Role::Normal);
    for (int x = 375; x < 750; x += 110) k.arrow(x, 105, Sketch::Dir::Up, Role::Normal);
    k.valve(540, 215, false, v.yes).line(540, 253, 540, 280, Role::Normal).text(540, 320, "RAM").text(540, 362, "AIR");
    for (int i = 0; i < 2; ++i) {
        int x = i ? 800 : 280;
        auto& psi = i ? v.bleed_p2 : v.bleed_p1;
        k.line(x - 100, 410, x - 100, 170, Role::Primary, 1).line(x - 100, 170, x, 150, Role::Primary, 1).line(x, 150, x + 100, 170, Role::Primary, 1).line(x + 100, 170, x + 100, 410, Role::Primary, 1);
        k.value(x + 10, 195, i ? v.pack_out2 : v.pack_out1).text(x + 45, 195, "^C", Role::Advisory).value(x + 10, 312, i ? v.pack_in2 : v.pack_in1).text(x + 45, 312, "^C", Role::Advisory);
        k.text(x - 135, 245, "C").text(x + 135, 245, "H").text(x - 140, 365, "LO").text(x + 140, 365, "HI");
        k.line(x, 405, x, 920, Role::Normal).valve(x, 485, true, i ? v.valve_r : v.valve_l);
        k.fill(x - 72, 585, 144, 125, Role::Background).box(x - 72, 585, 144, 125);
        k.value(x + 35, 622, psi).value(x + 35, 675, i ? v.bleed_t2 : v.bleed_t1);
        k.text(i ? x - 130 : x + 130, 622, "PSI", Role::Advisory).text(i ? x - 130 : x + 130, 675, "^C", Role::Advisory);
        k.valve(x, 800, true, i ? v.pump_r : v.pump_l).text(x, 950, "IP").text(i ? x + 95 : x - 105, 800, i ? "2" : "1", Role::Primary, HAlign::Center, 1.5f);
        int h = i ? 670 : 410, e = i ? 590 : 490;    // high pressure valve and its feed
        k.line(h, 885, e, 885, Role::Normal).line(e, 885, e, 925, Role::Normal).valve(h, 885, true, v.valve_x).text(e, 955, "HP");
    }
    k.valve(540, 560, true, v.valve_x).line(475, 560, 502, 560, Role::Normal).line(578, 560, 605, 560, Role::Normal);
    p.add(k);
    for (int i = 0; i < 2; ++i) {
        int x = i ? 725 : 205;
        p.add(gauge::pack_arc(i ? v.pack_mix2 : v.pack_mix1).at(pm(a, x, 215, 150, 75)));
        p.add(gauge::pack_arc(i ? v.pack_flow2 : v.pack_flow1).at(pm(a, x, 332, 150, 75)));
    }
}
inline void bleed(Frame& d, Data& v) { bleed_page(d, d.page(0), d.area(), v); }
//[/bleed]

//[elec]
inline void elec(Frame& d, Data& v) {   // electrical synoptic; page 2 is the bleed page
    airliner_reasons(d);
    Rect a = d.area();
    using D = Sketch::Dir;
    Sketch k;
    k.at(a).text(30, 40, "ELEC AC", Role::Primary, HAlign::Left, 1.5f).line(30, 80, 270, 80, Role::Primary, 1);
    k.text(505, 60, "ESS TR").arrow(505, 100, D::Up).line(505, 122, 505, 240, Role::Normal).text(290, 118, "EMER GEN").arrow(405, 118, D::Right).arrow(615, 136, D::Left).text(735, 136, "STAT INV");
    k.line(505, 193, 195, 193, Role::Normal).line(195, 193, 195, 345, Role::Normal);
    k.fill(415, 240, 180, 52).text(505, 266, "AC ESS", Role::Normal).text(235, 278, "TR1").arrow(235, 318, D::Up);
    k.fill(125, 342, 260, 52).text(255, 368, "AC 1", Role::Normal).text(745, 338, "TR2").arrow(745, 378, D::Up).text(875, 295, "APU").text(875, 336, "TR").arrow(875, 378, D::Up);
    k.fill(655, 402, 260, 52).text(785, 428, "AC 2", Role::Normal).arrow(505, 468, D::Up).text(505, 508, "APU GEN");
    for (int i = 0; i < 2; ++i) {
        int x = i ? 805 : 175, y = i ? 60 : 0;
        k.arrow(x, 412 + y, D::Up, Role::Normal).line(x, 434 + y, x, 475 + y, Role::Normal).box(x - 82, 475 + y, 164, 190).text(x, 505 + y, i ? "GEN 2" : "GEN 1");
        k.value(x + 20, 550 + y, i ? v.load2 : v.load1).text(x + 32, 550 + y, "%", Role::Advisory, HAlign::Left);
        k.value(x + 20, 593 + y, i ? v.gen_v2 : v.gen_v1).text(x + 32, 593 + y, "V", Role::Advisory, HAlign::Left);
        k.value(x + 20, 636 + y, i ? v.gen_hz2 : v.gen_hz1).text(x + 32, 636 + y, "HZ", Role::Advisory, HAlign::Left);
        k.text(x - 20, 695 + y, i ? "IDG 2" : "IDG 1").value(x + 15, 738 + y, i ? v.idg2 : v.idg1).text(x + 30, 738 + y, "^C", Role::Advisory, HAlign::Left);
    }
    d.page(0).add(k);
    bleed_page(d, d.page(1), a, v);
    // Permanent data at the lower edge.
    d.page(0).add(gauge::permanent_data(v).at(pm(a, 0, 880, 1000, 120)));
    d.follow(v.sys_page);
}
//[/elec]

//[ecam_keys]
inline void ecam_keys(Frame& d, Data& v) {   // key panel; EL/AC and BLEED switch the page of `elec`
    KeyPanel k{v.sys_page};
    k.at(d.area());
    k.key("T.O\nCONFIG", 240, 20, 120, 200).key("EMER\nCANC", 660, 20, 120, 200, -1, Role::Warning);
    static const char* const row1[] = {"ENG", "BLEED", "PRESS", "EL/AC", "EL/DC", "HYD", "C/B"};
    static const char* const row2[] = {"APU", "COND", "DOOR", "WHEEL", "F/CTL", "FUEL", "ALL"};
    for (int i = 0; i < 7; ++i) {
        int x = i < 6 ? 178 + 111 * i : 880;
        k.key(row1[i], x, 270, 100, 200, i == 3 ? 0 : i == 1 ? 1 : -1).key(row2[i], x, 510, 100, 200);
    }
    k.key("CLR", 110, 760, 110, 210).key("STS", 400, 760, 100, 210).key("RCL", 511, 760, 100, 210).key("CLR", 740, 760, 110, 210);
    d.page(0).add(k);
    d.page(0).add(Sketch{}.at(d.area()).text(15, 110, "ECAM", Role::Primary, HAlign::Left));
}
//[/ecam_keys]

//[pfd_air]
inline void pfd_air(Frame& d, Data& v) {
    airliner_reasons(d);
    Rect a = d.area();
    auto p = d.page(0);
    p.add(gauge::pfd_speed(v).at(pm(a, 30, 150, 160, 600)));
    p.add(gauge::pfd_attitude(v).at(pm(a, 230, 150, 460, 560)));
    p.add(DeviationScale{v.glide}.at(pm(a, 700, 280, 45, 300)));
    p.add(gauge::pfd_altitude(v).at(pm(a, 755, 150, 160, 600)));
    p.add(VerticalSpeed{v.vs}.at(pm(a, 922, 210, 75, 480)));
    p.add(CompassArc{v.hdg}.at(pm(a, 200, 810, 520, 190)).bug(v.course));
    p.add(Sketch{}.at(a).value(150, 110, v.ias_cmd, 0, Role::Command).value(900, 110, v.alt_cmd, 0, Role::Command).text(460, 110, "CMD", Role::Normal, HAlign::Center, 1.5f)
              .value(850, 800, v.baro, 2).text(925, 800, "IN.", Role::Normal).value(130, 940, v.course, 0, Role::Command).text(165, 940, "H", Role::Command).text(860, 940, "MAG", Role::Normal));
}
//[/pfd_air]

//[eicas_upper]
inline void eicas_upper(Frame& d, Data& v) {   // grey area = distance from zero to the pointer
    airliner_reasons(d);
    Rect a = d.area();
    auto p = d.page(0);
    for (int i = 0; i < 2; ++i) {
        int x = i ? 355 : 5;
        p.add(gauge::eicas_n1(i ? v.rpm2 : v.rpm1).at(pm(a, x, 105, 250, 265)));
        p.add(gauge::eicas_egt(i ? v.egt2 : v.egt).at(pm(a, x, 415, 250, 265)));
    }
    p.add(Sketch{}.at(a).text(65, 50, "TAT", Role::Advisory).value(180, 50, v.tat, 0, Role::Primary).plus().text(205, 50, "C")
              .text(307, 290, "N1", Role::Advisory).text(307, 600, "EGT", Role::Advisory).text(307, 757, "FF", Role::Advisory)
              .box(75, 725, 130, 65).value(192, 757, v.ff1, 0, Role::Primary).box(410, 725, 130, 65).value(527, 757, v.ff2, 0, Role::Primary)
              .box(625, 795, 365, 100, Role::Advisory, "FUEL QTY-KG").value(780, 850, v.fuel_l, 0, Role::Primary).value(960, 850, v.fuel_r, 0, Role::Primary)
              .text(700, 940, "TOTAL", Role::Advisory).value(960, 940, v.fob, 0, Role::Primary));
}
//[/eicas_upper]

//[eicas_lower]
inline void eicas_lower(Frame& d, Data& v) {
    airliner_reasons(d);
    Rect a = d.area();
    auto p = d.page(0);
    using V = StripGauge::Value;
    for (int i = 0; i < 2; ++i) {
        p.add(gauge::eicas_n2(i ? v.n2_2 : v.n2_1).at(pm(a, i ? 660 : 75, 50, 290, 270)));
        int x = i ? 780 : 50, w = 180;
        V side = i ? V::Right : V::Left;
        p.add(gauge::eicas_oil_p(i ? v.oil_p2 : v.oil_p1, side).at(pm(a, x, 490, w, 125)));
        p.add(gauge::eicas_oil_t(i ? v.oil_t2 : v.oil_t1, side).at(pm(a, x, 660, w, 125)));
    }
    p.add(Sketch{}.at(a).text(502, 265, "N2", Role::Advisory).text(502, 400, "FF", Role::Advisory).text(502, 535, "OIL", Role::Advisory).text(502, 575, "PRESS", Role::Advisory)
              .text(502, 705, "OIL", Role::Advisory).text(502, 745, "TEMP", Role::Advisory).text(502, 880, "OIL QTY", Role::Advisory)
              .box(50, 368, 130, 65).value(167, 400, v.ff1, 0, Role::Primary).box(830, 368, 130, 65).value(947, 400, v.ff2, 0, Role::Primary)
              .box(50, 848, 130, 65).value(167, 880, v.oil_q1, 0, Role::Primary).box(830, 848, 130, 65).value(947, 880, v.oil_q2, 0, Role::Primary));
}
//[/eicas_lower]

//[fuel_air]
inline void fuel_air(Frame& d, Data& v) {
    airliner_reasons(d);
    Rect a = d.area();
    auto p = d.page(0);
    Signal<Scalar>* s[6] = {&v.fuel_l, &v.tank2, &v.tank_c, &v.tank3, &v.fuel_r, &v.tank_t};
    for (int i = 0; i < 6; ++i)
        p.add(gauge::tank(*s[i], i).at(pm(a, 5 + 165 * i, 130, 164, 440)));
    p.add(Sketch{}.at(a).text(500, 65, "FUEL", Role::Advisory).text(980, 65, "KG", Role::Advisory, HAlign::Right)
              .text(165, 710, "TOTAL", Role::Advisory).box(40, 780, 250, 130).value(230, 845, v.fob, 0, Role::Primary)
              .text(500, 710, "USED", Role::Advisory).box(375, 780, 250, 130).value(565, 845, v.fuel_used, 0, Role::Primary)
              .text(835, 710, "FF/H", Role::Advisory).box(710, 780, 250, 130).value(900, 845, v.ff1, 0, Role::Primary));
}
//[/fuel_air]

//[standby]
inline void standby(Frame& d, Data& v) {   // the three keys work: click or touch
    airliner_reasons(d);
    Rect a = d.area();
    auto p = d.page(0);
    p.add(gauge::standby_speed(v).at(pm(a, 5, 95, 195, 735)));
    p.add(gauge::standby_attitude(v).at(pm(a, 205, 95, 485, 735)));
    p.add(gauge::standby_altitude(v).at(pm(a, 695, 95, 300, 735)));
    p.add(gauge::baro_keys(v).at(pm(a, 0, 850, 1000, 150)));
    p.add(Sketch{}.at(a).text(20, 48, "STBY", Role::Primary, HAlign::Left).text(980, 48, "STD", Role::Normal, HAlign::Right).when(v.baro_std)
              .value(850, 48, v.baro, 2).when(v.baro_qnh).text(985, 48, "IN", Role::Normal, HAlign::Right).when(v.baro_qnh));
}
//[/standby]

//[mvp]
inline void mvp(Frame& d, Data& v) {   // engine monitor with annunciator tiles
    airliner_reasons(d);
    Rect a = d.area();
    auto p = d.page(0);
    p.add(gauge::mvp_ng(v.rpm1).at(pm(a, 5, 165, 250, 235)));
    p.add(gauge::mvp_itt(v.egt).at(pm(a, 255, 165, 250, 235)));
    p.add(gauge::mvp_np(v.prop).at(pm(a, 5, 455, 250, 235)));
    p.add(gauge::mvp_trq(v.torque).at(pm(a, 255, 455, 250, 235)));
    auto cell = [&](int i, int j) { return pm(a, 520 + 160 * i, j ? 470 : 175, 155, 265); };
    p.add(gauge::strip_fuel_p(v.fuel_p).at(cell(0, 0)));
    p.add(gauge::strip_oil_p(v.oil_p1).at(cell(1, 0)));
    p.add(gauge::strip_oil_t(v.oil_t1).at(cell(2, 0)));
    p.add(gauge::strip_fuel(v.fuel_l, "FUEL L").at(cell(0, 1)));
    p.add(gauge::strip_flow(v.flow).at(cell(1, 1)));
    p.add(gauge::strip_fuel(v.fuel_r, "FUEL R").at(cell(2, 1)));
    Sketch k;
    struct Tile { const char* t; Role r; };
    static const Tile tile[12] = {{nullptr, Role::Caution}, {"MIN OP", Role::Warning}, {"OIL BP", Role::Caution}, {"EHT", Role::Caution}, {"CHIP", Role::Caution}, {"BETA", Role::Caution},
                                  {"GEN FL", Role::Caution}, {"FAN BRK", Role::Advisory}, {"FUEL PMP", Role::Caution}, {"HPR", Role::Advisory}, {"START", Role::Caution}, {"STALL", Role::Warning}};
    k.at(a);
    for (int i = 0; i < 12; ++i) if (tile[i].t) k.tile(8 + 165 * (i % 6), 10 + 62 * (i / 6), 158, 54, tile[i].t, tile[i].r).when(v.tile[i]);
    k.line(0, 150, 1000, 150, Role::Primary, 1).line(510, 150, 510, 750, Role::Primary, 1).line(510, 455, 1000, 455, Role::Primary, 1).line(0, 750, 1000, 750, Role::Primary, 1)
        .line(320, 750, 320, 1000, Role::Primary, 1).line(690, 750, 690, 1000, Role::Primary, 1);
    k.text(215, 360, "NG %").text(450, 360, "ITT ^C").text(190, 650, "NP RPM").text(435, 650, "TRQ PSI");
    k.text(15, 805, "BOOM P", Role::Primary, HAlign::Left).value(275, 805, v.boom, 1).text(15, 870, "G-METR", Role::Primary, HAlign::Left).value(275, 870, v.g, 1);
    k.text(500, 795, "CLOCKS").text(335, 860, "LOCAL", Role::Advisory, HAlign::Left).clock(680, 860, v.local).text(335, 925, "ZULU", Role::Advisory, HAlign::Left).clock(680, 925, v.utc);
    k.text(705, 795, "VOLTS", Role::Primary, HAlign::Left).value(950, 795, v.volts, 1).text(975, 795, "V")
        .text(705, 860, "AMPS", Role::Primary, HAlign::Left).value(950, 860, v.amps).text(975, 860, "A").text(705, 925, "OAT", Role::Primary, HAlign::Left).value(935, 925, v.sat).text(970, 925, "^C");
    p.add(k);
}
//[/mvp]

//[b737]
inline void b737(Frame& d, Data& v) {   // engine displays with rolling digits in the N1 and N2 boxes
    airliner_reasons(d);
    Rect a = d.area();
    auto p = d.page(0);
    for (int i = 0; i < 2; ++i) {
        int x = i ? 300 : 15;
        p.add(gauge::b737_n1(i ? v.rpm2 : v.rpm1, v.n1_ref).at(pm(a, x, 75, 270, 195)));
        p.add(gauge::b737_egt(i ? v.egt2 : v.egt).at(pm(a, x, 270, 270, 195)));
        p.add(gauge::b737_n2(i ? v.n2_2 : v.n2_1).at(pm(a, x, 465, 270, 195)));
        p.add(gauge::b737_ff(i ? v.ff2 : v.ff1).at(pm(a, x, 660, 270, 195)));
        int q = i ? 810 : 600;
        p.add(gauge::b737_oil_p(i ? v.oil_p2 : v.oil_p1).at(pm(a, q, 135, 185, 165)));
        p.add(gauge::b737_oil_t(i ? v.oil_t2 : v.oil_t1).at(pm(a, q, 310, 185, 165)));
        p.add(gauge::b737_vib(i ? v.vib2 : v.vib1).at(pm(a, q, 540, 185, 165)));
        p.add(gauge::b737_hyd(i ? v.hyd_b : v.hyd_a).at(pm(a, q, 745, 185, 165)));
    }
    p.add(Sketch{}.at(a).text(260, 30, "TO", Role::Normal).text(410, 30, "TAT", Role::Advisory).value(520, 30, v.tat, 0, Role::Primary).plus().text(545, 30, "C")
              .text(80, 80, "TAI", Role::Caution).text(365, 80, "TAI", Role::Caution).value(255, 61, v.n1_ref, 1).value(540, 61, v.n1_ref, 1)
              .text(292, 230, "N1", Role::Advisory).text(292, 430, "EGT", Role::Advisory).text(292, 615, "N2", Role::Advisory).text(292, 790, "FF", Role::Advisory).text(292, 830, "KG/H", Role::Advisory)
              .line(10, 855, 560, 855, Role::Advisory, 1).line(585, 60, 585, 990, Role::Advisory, 1).line(595, 725, 995, 725, Role::Advisory, 1)
              .box(15, 895, 385, 95, Role::Advisory, "FUEL QTY-KG").value(135, 935, v.fuel_l, 0, Role::Primary).caution_below(700).text(85, 970, "LOW", Role::Caution).when_below(v.fuel_l, 700)
              .value(240, 935, v.tank_c, 0, Role::Primary).value(380, 935, v.fuel_r, 0, Role::Primary).caution_below(700).text(330, 970, "LOW", Role::Caution).when_below(v.fuel_r, 700)
              .value(545, 920, v.fob, 0, Role::Primary).text(490, 960, "TOTAL", Role::Advisory)
              .tile(600, 55, 190, 72, "LOW OIL\nPRESSURE").when_below(v.oil_p1, 25).tile(805, 55, 190, 72, "LOW OIL\nPRESSURE").when_below(v.oil_p2, 25)
              .text(788, 290, "OIL P", Role::Advisory).text(788, 470, "OIL T", Role::Advisory).text(788, 510, "OIL Q", Role::Advisory).value(690, 510, v.oil_q1, 0, Role::Primary).value(920, 510, v.oil_q2, 0, Role::Primary)
              .text(788, 705, "VIB", Role::Advisory).text(760, 755, "A", Role::Advisory).text(816, 755, "B", Role::Advisory).text(788, 900, "HYD P", Role::Advisory)
              .text(788, 960, "HYD Q", Role::Advisory).value(690, 960, v.hyd_q1, 0, Role::Primary).value(920, 960, v.hyd_q2, 0, Role::Primary));
}
//[/b737]

//[piston]
inline void piston(Frame& d, Data& v) {   // piston engine with six cylinders on a round display
    airliner_reasons(d);
    Rect a = d.area();
    auto p = d.page(0);
    p.add(gauge::piston_man(v.man).at(pm(a, 200, 60, 310, 190)));
    p.add(gauge::piston_rpm(v.prop).at(pm(a, 517, 60, 310, 190)));
    p.add(gauge::cylinders(v).at(pm(a, 75, 278, 412, 462)));
    p.add(gauge::flat_oil_p(v.oil_p1).at(pm(a, 520, 275, 405, 112)));
    p.add(gauge::flat_oil_t(v.oil_t1).at(pm(a, 520, 393, 405, 112)));
    p.add(gauge::flat_fuel_p(v.fuel_p).at(pm(a, 520, 511, 405, 112)));
    p.add(gauge::flat_fuel_f(v.flow).at(pm(a, 520, 629, 405, 112)));
    p.add(gauge::tank_column(v.fuel_l).at(pm(a, 343, 766, 40, 128)));
    p.add(gauge::tank_column(v.fuel_r).at(pm(a, 614, 766, 40, 128)));
    Sketch k;
    k.at(a).text(500, 38, "POWER").value(526, 80, v.power1, 0, Role::Primary, HAlign::Right).text(532, 80, "%", Role::Primary, HAlign::Left).text(440, 228, "IN")
        .line(62, 264, 938, 264, Role::Primary, 1).line(70, 752, 930, 752, Role::Primary, 1).line(502, 264, 502, 752, Role::Primary, 1);
    for (int i = 1; i < 4; ++i) k.line(520, 273 + 118 * i, 955, 273 + 118 * i, Role::Secondary, 1);
    k.line(325, 752, 325, 895, Role::Secondary, 1).line(672, 752, 672, 895, Role::Secondary, 1)
        .value(265, 795, v.amps, 0, Role::Primary, HAlign::Right, 1.5f).text(275, 800, "A", Role::Primary, HAlign::Left).text(240, 850, "ALT")
        .value(822, 795, v.volts, 1, Role::Primary, HAlign::Right, 1.5f).text(832, 800, "V", Role::Primary, HAlign::Left).text(772, 850, "BATT")
        .value(490, 790, v.fuel_l, 0, Role::Primary).value(600, 790, v.fuel_r, 0, Role::Primary).text(500, 838, "FUEL").text(500, 880, "KG");
    p.add(k);
}
//[/piston]

//[twin]
inline void twin(Frame& d, Data& v) {   // two propeller engines on a portrait display
    airliner_reasons(d);
    Rect a = d.area();
    auto p = d.page(0);
    Sketch k;
    k.at(a).fill(0, 0, 1000, 890).fill(0, 890, 1000, 110, Role::Background).line(0, 890, 1000, 890, Role::Secondary, 1);
    // Dark fields beside the dials: a message lights up on its tile.
    auto message = [&](int side, int y, const char* t, int flag) {
        int x = side ? 862 : 8;
        k.fill(x, y, 130, 34, Role::Background).rounded(25).text(x + 65, y + 17, t, Role::Secondary).tile(x, y, 130, 34, t, Role::Advisory).rounded(25).when(v.tile[flag + side]);
    };
    for (int i = 0; i < 2; ++i) {
        message(i, 4, "IGN", 0); message(i, 280, "BETA", 2); message(i, 417, "START", 4);
        k.fill(i ? 506 : 386, 425, 108, 34, Role::Background).rounded(25).text(i ? 560 : 440, 442, "--:--", Role::Secondary);   // starter timers, not running
    }
    auto card = [&](int x, int y, int h, bool key) { k.fill(x, y, 236, h, Role::Background).rounded(10); if (key) k.box(x, y, 236, h, Role::Secondary).rounded(10); };
    card(6, 572, 142, false); card(6, 752, 116, true); card(758, 582, 116, true); card(758, 752, 116, true);
    k.line(16, 642, 232, 642, Role::Shade, 1).fill(254, 556, 492, 316, Role::Background).rounded(6).line(274, 676, 726, 676, Role::Shade, 1).line(274, 774, 726, 774, Role::Shade, 1)
        .text(124, 594, "1 ALT 2").value(82, 624, v.amps, 0, Role::Primary).text(88, 624, "A", Role::Primary, HAlign::Left).value(204, 624, v.amps2, 0, Role::Primary).text(210, 624, "A", Role::Primary, HAlign::Left)
        .text(124, 664, "BUS").value(150, 692, v.volts, 1, Role::Primary).text(158, 692, "V", Role::Primary, HAlign::Left)
        .text(124, 778, "RANGE").value(140, 830, v.range_nm, 0, Role::Primary, HAlign::Right, 1.5f).text(152, 830, "NM", Role::Primary, HAlign::Left)
        .text(876, 608, "FUEL USED").value(870, 660, v.gal_used, 0, Role::Primary, HAlign::Right, 1.5f).text(882, 660, "GAL", Role::Primary, HAlign::Left)
        .text(876, 772, "EST FUEL").text(876, 796, "REMAINING").value(890, 840, v.gal_left, 0, Role::Primary, HAlign::Right, 1.5f).text(902, 840, "GAL", Role::Primary, HAlign::Left);
    p.add(k);
    for (int i = 0; i < 2; ++i) {
        int x = i ? 616 : 116;
        p.add(gauge::twin_itt(i ? v.egt2 : v.egt).at(pm(a, x, 3, 268, 134)));
        p.add(gauge::twin_trq(i ? v.trq2 : v.trq1).at(pm(a, x, 140, 268, 134)));
        p.add(gauge::twin_prop(i ? v.prop2 : v.prop).at(pm(a, x, 277, 268, 134)));
        p.add(gauge::twin_ng(i ? v.rpm2 : v.rpm1).at(pm(a, x, 414, 268, 134)));
    }
    SketchOf<24> f;   // in front of the dials
    f.at(a);
    auto field = [&](int x, int y, const char* t) {
        f.fill(x, y, 166, 31, Role::Background).rounded(30).box(x, y, 166, 31, Role::Secondary).rounded(30).text(x + 10, y + 16, t, Role::Primary, HAlign::Left);
        return x + 156;
    };
    f.value(field(2, 108, "SAT"), 124, v.sat, 0, Role::Primary).value(field(2, 519, "OAT"), 535, v.tat, 0, Role::Primary);
    for (int i = 0; i < 2; ++i) {
        int x = i ? 832 : 2;
        f.value(field(x, 245, "SHP"), 261, i ? v.shp2 : v.shp1, 0, Role::Primary);
        f.value(field(x, 382, "%PWR"), 398, i ? v.power2 : v.power1, 0, Role::Primary);
    }
    p.add(f);
    gauge::prop_sync(d, pm(a, 442, 308, 116, 70), v.sync);
    p.add(gauge::pair_flow(v).at(pm(a, 264, 562, 472, 116)));
    p.add(gauge::pair_oil_p(v).at(pm(a, 264, 682, 472, 92)));
    p.add(gauge::pair_oil_t(v).at(pm(a, 264, 776, 472, 92)));
    KeyPanel menu{v.softkey};
    p.add(menu.lamps(false).key("", 0, 0, 1000, 1000, 0).at(pm(a, 332, 898, 150, 96)));
    p.add(SketchOf<8>{}.at(pm(a, 332, 898, 150, 96)).fill(200, 90, 600, 480, Role::Advisory).rounded(10).text(500, 790, "MENU")
              .line(340, 200, 740, 200, Role::OnAlert).line(340, 330, 740, 330, Role::OnAlert).line(340, 460, 740, 460, Role::OnAlert)
              .fill(240, 170, 50, 60, Role::OnAlert).fill(240, 300, 50, 60, Role::OnAlert).fill(240, 430, 50, 60, Role::OnAlert));
}
//[/twin]

//[ga_twin]
inline void ga_twin(Frame& d, Data& v) {   // the same engines in the look of a small private aircraft: metal, keys with a sheen, trail behind the pointers
    gauge::private_reasons(d);
    Rect a = d.area();
    gauge::ga_metal(d, a);
    for (int i = 0; i < 2; ++i) {
        auto at = [&](int y) { return pm(a, i ? 616 : 116, y, 268, 134); };
        auto side = [&](int y) { return pm(a, i ? 860 : 10, y, 130, 32); };
        gauge::ga_message(d, side(4), "IGN", v.tile[0 + i]);
        gauge::ga_message(d, side(277), "BETA", v.tile[3 + i]);
        gauge::ga_message(d, side(411), "START", v.tile[9 + i]);
        gauge::ga_timer(d, pm(a, i ? 522 : 358, 411, 120, 32));
        d.add(gauge::ga_itt(i ? v.egt2 : v.egt).at(at(3)));
        d.add(gauge::ga_trq(i ? v.trq2 : v.trq1).at(at(139)));
        d.add(gauge::ga_prop(i ? v.prop2 : v.prop).at(at(275)));
        d.add(gauge::ga_ng(i ? v.rpm2 : v.rpm1).at(at(410)));
        auto field = [&](int y) { return pm(a, i ? 832 : 2, y, 166, 31); };
        gauge::ga_field(d, field(242), "SHP", i ? v.shp2 : v.shp1);
        gauge::ga_field(d, field(378), "%PWR", i ? v.power2 : v.power1);
    }
    gauge::ga_field(d, pm(a, 2, 106, 166, 31), "SAT", v.sat, "^C");
    gauge::ga_field(d, pm(a, 2, 513, 166, 31), "OAT", v.tat, "^C");
    gauge::prop_sync(d, pm(a, 452, 304, 96, 58), v.sync);
    gauge::ga_power(d, pm(a, 6, 558, 236, 144), v);
    gauge::ga_panel(d, pm(a, 256, 545, 488, 259));
    d.add(gauge::ga_flow(v).at(pm(a, 264, 545, 472, 94)));
    d.add(gauge::ga_oil_p(v).at(pm(a, 264, 641, 472, 78)));
    d.add(gauge::ga_oil_t(v).at(pm(a, 264, 723, 472, 78)));
    gauge::ga_key(d, pm(a, 758, 572, 236, 112), "~Fuel Used", nullptr, v.gal_used, "GAL");
    gauge::ga_key(d, pm(a, 6, 738, 236, 112), "~Range", nullptr, v.range_nm, "NM");
    gauge::ga_key(d, pm(a, 758, 738, 236, 112), "~EST Fuel", "~Remaining", v.gal_left, "GAL");
    d.add(Symbol{}.at(a).fill(0, 890, 1000, 90, Role::Background).line(0, 890, 1000, 890, Role::Shade, 1));   // key bar
    gauge::ga_menu(d, pm(a, 332, 892, 146, 86), v);
}
//[/ga_twin]

}  // namespace build

// Effect of the baro keys. Call it after DisplayBase::touch().
inline void handle_keys(Data& v) {
    if (v.baro_key == 1 || v.baro_key == 3) { v.baro_in += v.baro_key == 3 ? 0.01f : -0.01f; v.baro_std = false; }
    if (v.baro_key == 2) v.baro_std = !v.baro_std;
    v.baro_qnh = !v.baro_std;
    v.baro_key = 0;
    v.baro.set(v.baro_in);
}



// The displays the clusters were designed for.
namespace design {
constexpr Bus kSpi{BusKind::Spi, 62500000}, kPar16{BusKind::Parallel16, 20000000}, kQspi{BusKind::Qspi, 75000000};
constexpr PanelDesc wide{800, 480, 154.1f, 85.9f, PixelFormat::RGB565, false, false, kPar16, true};     // 7"
constexpr PanelDesc st7789{320, 240, 48.96f, 36.72f, PixelFormat::RGB565, false, false, kSpi, true};    // 2.4"
constexpr PanelDesc round{466, 466, 35.6f, 35.6f, PixelFormat::RGB565, true, false, kQspi, true};       // 1.43"
constexpr PanelDesc gc9a01{240, 240, 32.4f, 32.4f, PixelFormat::RGB565, true, false, {BusKind::Spi, 24000000}, false};   // 1.28"
constexpr PanelDesc oled{128, 64, 21.7f, 10.9f, PixelFormat::Mono1, false, true, {BusKind::Spi, 10000000}, false};
constexpr PanelDesc ssd1322{256, 64, 79.1f, 19.3f, PixelFormat::Gray4, false, false, {BusKind::Spi, 10000000}, false};
// 6.25" cockpit display: the letters of the originals match 24' at 600 mm.
constexpr PanelDesc du{480, 480, 159, 159, PixelFormat::RGB565, false, false, kPar16, true};
constexpr PanelDesc keys{480, 176, 159, 58.3f, PixelFormat::RGB565, false, false, kSpi, true};
constexpr PanelDesc strip{480, 240, 159, 79.5f, PixelFormat::RGB565, false, false, kSpi, true};
constexpr PanelDesc small{240, 240, 61, 61, PixelFormat::RGB565, false, false, kSpi, true};
constexpr PanelDesc vga{640, 480, 116, 87, PixelFormat::RGB565, false, false, kPar16, true};
constexpr PanelDesc dial{480, 480, 69, 69, PixelFormat::RGB565, true, false, kPar16, true};           // round, for a 3 1/8" cut-out
constexpr PanelDesc portrait{480, 800, 90, 150, PixelFormat::RGB565, false, false, kPar16, true};    // 7" upright
constexpr PanelDesc tall{720, 600, 180, 150, PixelFormat::RGB565, false, false, kPar16, true};
constexpr Options opt(Context c, const Theme& t, float mm) { Options o; o.context = c; o.theme = &t; o.viewing_mm = mm; return o; }
constexpr Options small_aircraft(float mm) { Options o; o.theme = &themes::GeneralAviation; o.viewing_mm = mm; o.mark_scale = 0.45f; return o; }
constexpr Options air(float mm) { Options o; o.theme = &themes::Airliner; o.viewing_mm = mm; o.mark_scale = 0.45f; return o; }
}  // namespace design

inline constexpr Block<Data> engine{"engine", build::engine, design::wide, design::opt(Context::Cockpit, themes::Classic, 300)};
inline constexpr Block<Data> dials{"dials", build::dials, design::wide, design::opt(Context::Cockpit, themes::ColorMfd, 250)};
inline constexpr Block<Data> horizon{"horizon", build::horizon, design::round, design::opt(Context::Cockpit, themes::ColorMfd, 300)};
inline constexpr Block<Data> hud{"hud", build::hud, design::wide, design::opt(Context::Hud, themes::HudGreen, 400)};
inline constexpr Block<Data> hud90{"hud90", build::hud90, design::wide, design::opt(Context::Hud, themes::HudGreen, 400)};
inline constexpr Block<Data> warnings{"warnings", build::warnings, design::wide, design::opt(Context::Cockpit, themes::ColorMfd, 600)};
inline constexpr Block<Data> mono{"mono", build::mono, design::oled, design::opt(Context::Ground, themes::MonoGreen, 250)};
inline constexpr Block<Data> gray{"gray", build::gray, design::ssd1322, design::opt(Context::Cockpit, themes::MonoYellow, 300)};
inline constexpr Block<Data> pfd{"pfd", build::pfd, design::wide, design::opt(Context::Cockpit, themes::ColorMfd, 450)};
inline constexpr Block<Data> nav{"nav", build::nav, design::wide, design::opt(Context::Cockpit, themes::ColorMfd, 450)};
inline constexpr Block<Data> hover{"hover", build::hover, design::wide, design::opt(Context::Helicopter, themes::HudGreen, 450)};
inline constexpr Block<Data> mfd{"mfd", build::mfd, design::wide, design::opt(Context::Cockpit, themes::NvisB, 450)};
inline constexpr Block<Data> fuel{"fuel", build::fuel, design::st7789, design::opt(Context::Ground, themes::ColorMfd, 400)};
inline constexpr Block<Data> map{"map", build::map, design::wide, design::opt(Context::Ground, themes::ColorMfd, 600)};
inline constexpr Block<Data> radar{"radar", build::radar, design::wide, design::opt(Context::Cockpit, themes::MonoOrange, 450)};
inline constexpr Block<Data> numbers{"numbers", build::numbers, design::wide, design::opt(Context::Cockpit, themes::ColorMfd, 600)};
inline constexpr Block<Data> charts{"charts", build::charts, design::wide, design::opt(Context::Ground, themes::ColorMfd, 400)};
inline constexpr Block<Data> charts2{"charts2", build::charts2, design::wide, design::opt(Context::Ground, themes::ColorMfd, 350)};
inline constexpr Block<Data> drums{"drums", build::drums, design::wide, design::opt(Context::Cockpit, themes::Classic, 350)};
inline constexpr Block<Data> ecam_fire{"ecam_fire", build::ecam_fire, design::du, design::air(600)};
inline constexpr Block<Data> ecam_ldg{"ecam_ldg", build::ecam_ldg, design::du, design::air(600)};
inline constexpr Block<Data> ecam_ewd{"ecam_ewd", build::ecam_ewd, design::du, design::air(600)};
inline constexpr Block<Data> ecam_to{"ecam_to", build::ecam_to, design::du, design::air(600)};
inline constexpr Block<Data> elec{"elec", build::elec, design::du, design::air(600)};
inline constexpr Block<Data> bleed{"bleed", build::bleed, design::du, design::air(600)};
inline constexpr Block<Data> ecam_keys{"ecam_keys", build::ecam_keys, design::keys, design::air(500)};
inline constexpr Block<Data> pfd_air{"pfd_air", build::pfd_air, design::du, design::air(600)};
inline constexpr Block<Data> eicas_upper{"eicas_upper", build::eicas_upper, design::du, design::air(600)};
inline constexpr Block<Data> eicas_lower{"eicas_lower", build::eicas_lower, design::du, design::air(600)};
inline constexpr Block<Data> fuel_air{"fuel_air", build::fuel_air, design::strip, design::air(500)};
inline constexpr Block<Data> standby{"standby", build::standby, design::small, design::air(450)};
inline constexpr Block<Data> mvp{"mvp", build::mvp, design::vga, design::air(400)};
inline constexpr Block<Data> b737{"b737", build::b737, design::tall, design::air(500)};
inline constexpr Block<Data> piston{"piston", build::piston, design::dial, design::air(340)};
inline constexpr Block<Data> twin{"twin", build::twin, design::portrait, design::air(330)};
inline constexpr Block<Data> ga_twin{"ga_twin", build::ga_twin, design::portrait, design::small_aircraft(330)};
inline constexpr Block<Data> negative{"negative", build::negative, design::st7789, design::opt(Context::Cockpit, themes::ColorMfd, 600)};

namespace build {
//[collage]
inline void collage(Frame& d, Data& v) {   // blocks of any kind side by side: position and zoom are enough
    d.waive(Rule::MarkSize, "graduation as on airliner displays");
    d.add(clusters::pfd_air, v).place(0, 0);
    d.add(clusters::eicas_upper, v).place(346, 0);
    d.add(EngineDial{v.oil_t1}.range(0, 160).caution(120).warning(140).named("OIL T")).place(690, 4);
    d.add(EngineDial{v.oil_p1}.range(0, 200).warning_below(25).named("OIL P")).place(690, 120);
    d.add(EngineDial{v.vib1, 1}.range(0, 5).caution(4).named("VIB")).place(690, 236);
    d.add(EngineDial{v.n2_1}.range(0, 110).warning(105).named("N2")).place(690, 352);
    d.add(LinearScale{v.rpm1}.horizontal().range(0, 100).warning(90).named("N1")).place(8, 390);
    d.add(StripGauge{v.oil_p1}.range(0, 200).warning_below(25).readout(StripGauge::Value::Below).named("PSI")).place(250, 368);
    d.add(StripGauge{v.oil_t1}.range(0, 160).warning(140).readout(StripGauge::Value::Below).named("TEMP")).place(310, 368);
    d.add(FlapIndicator{v.slats, v.flaps, v.flap_text}).place(380, 380);
    d.add(Readout{v.fob}.places(5).named("FUEL KG")).place(540, 390);
}
//[/collage]
//[single]
inline void single(Frame& d, Data& v) {    // one instrument, nothing else: it fills the display
    d.add(Dial{v.rpm1}.range(0, 100).caution(80).warning(90).readout().named("RPM"));
}
//[/single]
}  // namespace build

inline constexpr Block<Data> collage{"collage", build::collage, design::wide, design::air(250)};
inline constexpr Block<Data> single{"single", build::single, design::gc9a01, design::opt(Context::Cockpit, themes::ColorMfd, 250)};

using Example = Block<Data>;
inline const Example* list(int& n) {   // for tools; a program names the blocks it needs, the rest is not linked
    static const Example e[] = {engine, dials, horizon, hud, hud90, warnings, mono, gray, pfd, nav, hover, mfd, fuel, map, radar, numbers, charts, charts2, drums, ecam_fire, ecam_ldg, ecam_ewd, ecam_to, elec, bleed, ecam_keys, pfd_air, eicas_upper, eicas_lower, fuel_air, standby, mvp, b737, piston, twin, ga_twin,
                                collage, single, negative};
    n = int(sizeof e / sizeof e[0]);
    return e;
}

}  // namespace rmui::clusters

#include "clusters_parts.hpp"
