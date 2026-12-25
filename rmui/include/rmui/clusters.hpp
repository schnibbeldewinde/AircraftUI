// Ready-made clusters as building blocks: display.add(clusters::pfd, data).place(x, y, zoom).
// Each one is an ordinary function that places instruments; write your own in the same way.
#pragma once
#include "rmui.hpp"

namespace rmui::clusters {

// The data source: in a real program these are fed from your own variables with set().
struct Data {
    Signal<Knots> ias{{0, 1500}}, ias_cmd{{0, 1500}}, vx{{-100, 100}}, vy{{-100, 100}};
    Signal<Feet> alt{{-2000, 80000}}, alt_cmd{{-2000, 80000}}, ralt{{0, 5000}};
    Signal<FeetPerMinute> vs{{-20000, 20000}};
    Signal<Degrees> pitch{{-90, 90}}, roll{{-360, 360}}, hdg{{-360, 720}}, fpa{{-90, 90}}, course{{-360, 720}}, bearing{{-360, 720}}, sweep{{-360, 720}};
    Signal<Percent> rpm1{{0, 130}}, rpm2{{0, 130}}, torque{{0, 150}}, flaps{{0, 100}};
    Signal<Bar> oil{{0, 20}};
    Signal<Celsius> egt{{0, 1200}};
    Signal<Volts> volts{{0, 40}};
    Signal<Scalar> fuel_l{{0, 5000}}, fuel_r{{0, 5000}}, dev{{-3, 3}}, slip{{-1, 1}}, accel{{-200, 200}}, ax{{-2, 2}}, ay{{-2, 2}}, px{{-500, 500}}, py{{-500, 500}}, g{{-10, 15}};
    // Engines and systems of the airliner displays (clusters_airliner.hpp).
    Signal<Scalar> epr1{{0, 3}}, epr2{{0, 3}}, epr_cmd{{0, 3}}, epr_lim{{0, 3}}, ff1{{0, 20000}}, ff2{{0, 20000}}, fob{{0, 300000}}, vib1{{0, 10}}, vib2{{0, 10}}, hyd_a{{0, 6000}}, hyd_b{{0, 6000}}, prop{{0, 4000}}, glide{{-3, 3}};
    Signal<Percent> n2_1{{0, 130}}, n2_2{{0, 130}}, slats{{0, 100}};
    Signal<Celsius> egt2{{0, 1200}}, oil_t1{{-60, 250}}, oil_t2{{-60, 250}};
    Signal<Scalar> oil_p1{{0, 400}}, oil_p2{{0, 400}};
    Signal<Degrees> fd_pitch{{-90, 90}}, fd_roll{{-90, 90}};
    // Piston engine: manifold pressure, power, cylinder heads and exhaust gas, turbine inlet. Second propeller engine.
    Signal<Scalar> man{{0, 60}}, tit{{0, 2500}}, cht1{{0, 700}}, cht2{{0, 700}}, cht3{{0, 700}}, cht4{{0, 700}}, cht5{{0, 700}}, cht6{{0, 700}}, gas1{{0, 2500}}, gas2{{0, 2500}}, gas3{{0, 2500}}, gas4{{0, 2500}}, gas5{{0, 2500}}, gas6{{0, 2500}};
    Signal<Scalar> prop2{{0, 4000}}, shp1{{0, 3000}}, shp2{{0, 3000}}, amps2{{-500, 500}}, range_nm{{0, 20000}};
    Signal<Scalar> trq1{{0, 5000}}, trq2{{0, 5000}}, pph1{{0, 5000}}, pph2{{0, 5000}}, gal_used{{0, 5000}}, gal_left{{0, 5000}};   // torque in FT-LB, fuel in gallons
    Signal<Percent> power1{{0, 150}}, power2{{0, 150}}, torque2{{0, 150}};
    Signal<Degrees> sync{{-1e8f, 1e8f}};   // angle between the two propellers
    // Slow values: their age is not monitored here.
    template <class U = Scalar> struct Slow : Signal<U> { explicit Slow(float v) : Signal<U>(SignalOptions{-1e8f, 1e8f, 0}) { this->set(v); } };
    Slow<Percent> n1_ref{98.8f}, load1{37}, load2{41}, pack_mix1{35}, pack_mix2{30}, pack_flow1{50}, pack_flow2{50};
    Slow<Celsius> tat{20}, sat{15}, idg1{92}, idg2{94}, pack_out1{13}, pack_out2{-13}, pack_in1{26}, pack_in2{198}, bleed_t1{40}, bleed_t2{180};
    Slow<> gen_v1{115}, gen_v2{115}, gen_hz1{400}, gen_hz2{400}, bleed_p1{4}, bleed_p2{32}, gw{217200}, cg{28.4f}, oil_q1{17}, oil_q2{17}, hyd_q1{92}, hyd_q2{95}, utc{64680}, local{39480};
    Slow<> tank2{576}, tank3{576}, tank_c{0}, tank_t{0}, fuel_used{122}, flow{48.3f}, fuel_p{38}, boom{18}, amps{39}, baro{29.92f};
    bool yes = true, no = false, flaps_full = false, step[5] = {true, false, false, false, false};
    bool tile[12] = {false, false, true, false, false, false, true, true, true, false, false, false};
    bool baro_std = true, baro_qnh = false;
    float baro_in = 29.92f;
    int baro_key = 0, sys_page = 0;
    const char* flap_text = "0";
    Alerts alerts;
    bool valve_l = true, valve_r = true, valve_x = false, pump_l = true, pump_r = true, gear = true, armed = false;
    const char* mode = "NAV";
    int softkey = 0;
    Track tracks[6] = {
        {3200, 4100, 210, 180, Affiliation::Hostile, Domain::Air, "H1", true},
        {-2800, 5200, 100, 0, Affiliation::Hostile, Domain::Land, "H2", true},
        {-4200, -1500, 45, 60, Affiliation::Friend, Domain::Air, "F1", true},
        {1500, -4200, 0, 0, Affiliation::Friend, Domain::Land, "F2", true},
        {5200, -800, 270, 40, Affiliation::Neutral, Domain::Sea, "N1", true},
        {-900, 2100, 150, 90, Affiliation::Unknown, Domain::Air, "U1", true},
    };
    Contact contacts[4] = {{-22, 28000, true}, {8, 16000, true}, {35, 33000, true}, {-140, 21000, true}};
};
enum AlertId : uint8_t { ENG_FIRE, HYD_FAIL, OIL_PRESS, FUEL_LOW, GEN_OFF, DOOR, ANTI_ICE, AUTOPILOT, DATALINK };

inline void define_alerts(Alerts& a) {
    a.define(ENG_FIRE, Level::Warning, "ENG FIRE");
    a.define(HYD_FAIL, Level::Warning, "HYD FAIL");
    a.define(OIL_PRESS, Level::Warning, "OIL PRESS");
    a.define(FUEL_LOW, Level::Caution, "FUEL LOW");
    a.define(GEN_OFF, Level::Caution, "GEN OFF");
    a.define(DOOR, Level::Caution, "DOOR");
    a.define(ANTI_ICE, Level::Advisory, "ANTI ICE");
    a.define(AUTOPILOT, Level::Advisory, "AUTOPILOT");
    a.define(DATALINK, Level::Advisory, "DATALINK");
}

namespace build {   // the functions; the blocks follow below
//[engine]
inline void engine(Frame& d, Data& v) {
    Rect a = d.area().inset(4);
    auto p = d.page(0);
    p.add(Dial{v.rpm1}.at(a.cell(2, 2, 0, 0).inset(3)).scale(0, 120, 20).zone(100, 120, Role::Warning).named("RPM %"));
    p.add(Dial{v.egt}.at(a.cell(2, 2, 1, 0).inset(3)).scale(0, 1000).zone(700, 800, Role::Caution).zone(800, 1000, Role::Warning).named("EGT"));
    p.add(Dial{v.oil}.at(a.cell(2, 2, 0, 1).inset(3)).scale(0, 10).zone(0, 2, Role::Warning).zone(3, 7, Role::Normal).named("OIL"));
    p.add(Dial{v.torque}.at(a.cell(2, 2, 1, 1).inset(3)).scale(0, 120, 20).zone(100, 120, Role::Warning).named("TRQ %"));
}
//[/engine]

//[dials]
inline void dials(Frame& d, Data& v) {
    Rect a = d.area().inset(4);
    auto p = d.page(0);
    p.add(Dial{v.rpm1}.at(a.cell(3, 2, 0, 0).inset(3)).scale(0, 100).readout().named("PART"));       // positive, part circle
    p.add(Dial{v.vs}.at(a.cell(3, 2, 1, 0).inset(3)).scale(-2000, 2000).named("ZERO"));               // zero at nine o'clock
    p.add(Dial{v.alt}.at(a.cell(3, 2, 2, 0).inset(3)).revolution(1000).second_pointer(10000).readout().named("TURNS"));
    p.add(Dial{v.hdg}.at(a.cell(3, 2, 0, 1).inset(3)).azimuth());                                     // north up
    p.add(ArcScale{v.flaps}.at(a.cell(3, 2, 1, 1).inset(3)).scale(0, 100).readout().named("ARC"));
    p.add(CounterPointer{v.ias}.at(a.cell(3, 2, 2, 1).inset(3)).revolution(100).command(v.ias_cmd));
}
//[/dials]

//[horizon]
inline void horizon(Frame& d, Data& v) {
    d.page(0).add(Attitude{v.pitch, v.roll}.at(d.area()).round().slip(v.slip));
}
//[/horizon]

//[hud]
inline void hud(Frame& d, Data& v) {
    Rect a = d.area().inset(6);
    auto p = d.page(0);
    int side = a.w * 23 / 100, top = a.h * 23 / 100;
    p.add(HeadingTape{v.hdg}.at({a.x + side + 6, a.y, a.w - 2 * side - 12, top}));
    p.add(SpeedTape{v.ias}.at({a.x, a.y + top / 2, side, a.h - top}).window(100).bug(v.ias_cmd));
    p.add(AltitudeTape{v.alt}.at({a.right() - side, a.y + top / 2, side, a.h - top}).mirrored().window(1000).bug(v.alt_cmd));
    p.add(Attitude{v.pitch, v.roll}.ladder().flight_path(v.fpa).bank_scale(false)
              .at({a.x + side + 8, a.y + top + 4, a.w - 2 * side - 16, a.h - top - 4}));
}
//[/hud]

//[hud90]
inline void hud90(Frame& d, Data& v) {   // USAF IFC-TR-91-01: counter-pointers instead of tapes
    Rect a = d.area().inset(6);
    auto p = d.page(0);
    int side = a.w * 27 / 100, top = a.h * 22 / 100;
    p.add(HeadingTape{v.hdg}.at({a.x + side, a.y, a.w - 2 * side, top}));
    p.add(CounterPointer{v.ias}.at({a.x, a.y + top, side, side + 40}).revolution(100).command(v.ias_cmd));
    p.add(CounterPointer{v.alt}.at({a.right() - side, a.y + top, side, side + 40}).revolution(1000).thousands().command(v.alt_cmd));
    p.add(Attitude{v.pitch, v.roll}.ladder().flight_path(v.fpa).slip(v.slip)
              .at({a.x + side + 4, a.y + top + 4, a.w - 2 * side - 8, a.h - top - 4}));
}
//[/hud90]

//[warnings]
inline void warnings(Frame& d, Data& v) {
    Rect a = d.area().inset(6);
    auto p = d.page(0);
    p.add(MasterLight{v.alerts, Level::Warning}.at(a.cell(2, 5, 0, 0).inset(4)));
    p.add(MasterLight{v.alerts, Level::Caution}.at(a.cell(2, 5, 1, 0).inset(4)));
    p.add(AlertPanel{v.alerts}.columns(3).at(a.cell(1, 5, 0, 1, 1, 4).inset(2)));
}
//[/warnings]

//[mono]
inline void mono(Frame& d, Data& v) {    // 128x64, 1 bit: one value, one alert, no colour
    Rect a = d.area();
    auto p = d.page(0);
    p.add(LinearScale{v.rpm1}.at({a.x + 2, a.y, a.w - 4, a.h * 11 / 16}).horizontal().bar().scale(0, 100, 50).readout().named("RPM"));
    p.add(AlertList{v.alerts}.at({a.x, a.y + a.h * 3 / 4, a.w, a.h / 4}));
}
//[/mono]

//[gray]
inline void gray(Frame& d, Data& v) {
    Rect a = d.area();
    auto p = d.page(0);
    p.add(ArcScale{v.torque}.at(a.cell(2, 1, 0, 0).inset(1)).scale(0, 100, 50).zone(90, 100, Role::Warning));
    p.add(Readout{v.torque}.at(a.cell(2, 1, 1, 0)).places(3).named("TORQUE"));
}
//[/gray]

//[pfd]
inline void pfd(Frame& d, Data& v) {
    Rect a = d.area().inset(4);
    auto p = d.page(0);
    int side = a.w * 20 / 100, bottom = a.h * 22 / 100, h = a.h - bottom - 6;
    p.add(SpeedTape{v.ias}.at({a.x, a.y, side, h}).window(100).bug(v.ias_cmd).trend(v.accel)
              .zone(0, 120, Role::Warning).zone(120, 140, Role::Caution).zone(480, 800, Role::Warning));
    p.add(Attitude{v.pitch, v.roll}.slip(v.slip).at({a.x + side + 6, a.y, a.w - 2 * side - 12, h}));
    p.add(AltitudeTape{v.alt}.mirrored().at({a.right() - side, a.y, side, h}).window(1000).bug(v.alt_cmd));
    p.add(HeadingTape{v.hdg}.at({a.x + side + 6, a.bottom() - bottom, a.w - 2 * side - 12, bottom}).bug(v.course));
    p.add(TextField{v.mode}.framed().at({a.x, a.bottom() - bottom * 2 / 3, side - 4, bottom / 2}));
}
//[/pfd]

//[nav]
inline void nav(Frame& d, Data& v) {
    Rect a = d.area().inset(4);
    d.page(0).add(Hsi{v.hdg}.at({a.x, a.y, a.w * 62 / 100, a.h}).course(v.course, v.dev).bearing(v.bearing).bug(v.course));
    d.page(0).add(Table{}.at({a.x + a.w * 65 / 100, a.y, a.w * 35 / 100, a.h})
                      .row("GS", v.ias).row("ALT", v.alt).row("CRS", v.course).row("BRG", v.bearing));
}
//[/nav]

//[hover]
inline void hover(Frame& d, Data& v) {   // MIL-STD-1295A, helicopter
    Rect a = d.area().inset(6);
    auto p = d.page(0);
    int s = a.w * 22 / 100, t = a.h * 24 / 100;
    p.add(HeadingTape{v.hdg}.at({a.x + s, a.y, a.w - 2 * s, t}));
    p.add(LinearScale{v.torque}.at({a.x, a.y + t / 3, s, a.h - t / 3}).scale(0, 120, 20).bar().zone(100, 120, Role::Warning).readout().named("TRQ"));
    p.add(HoverDisplay{v.vx, v.vy}.acceleration(v.ax, v.ay).position(v.px, v.py).at({a.x + s, a.y + t + 2, a.w - 2 * s, a.h - 2 * t}));
    p.add(LinearScale{v.ralt}.at({a.right() - s, a.y + t / 3, s, a.h - t / 3}).scale(0, 200, 50).bar().readout().named("RALT"));
    p.add(Readout{v.vx}.at({a.x + s, a.bottom() - t + 4, a.w - 2 * s, t - 4}).places(3));
}
//[/hover]

//[mfd]
inline void mfd(Frame& d, Data& v) {
    static const char* const title[3] = {"FUEL", "ENG", "CHECK"};
    Rect a = d.area();
    int k = a.h * 13 / 100;
    Rect body{a.x + 6, a.y + k + 4, a.w - 12, a.h - 2 * k - 8};
    for (int i = 0; i < 3; ++i) {
        auto p = d.page(i);
        p.add(SoftKeys{SoftKeys::Edge::Top}.key("FUEL").key("ENG").key("CHECK").active(v.softkey).at({a.x, a.y, a.w, k}));
        p.add(AlertList{v.alerts}.at({a.x + 6, a.bottom() - k, a.w - 12, k}));
    }
    (void)title;
    d.page(0).add(BarChart{}.scale(0, 1000).bar("L", v.fuel_l).bar("R", v.fuel_r).zone(0, 200, Role::Caution).at(body.cell(2, 1, 0, 0)).named("FUEL"));
    d.page(0).add(Dial{v.fuel_l}.at(body.cell(2, 1, 1, 0).inset(4)).scale(0, 1000).second(v.fuel_r).readout().named("L"));
    d.page(1).add(Dial{v.rpm1}.at(body.cell(2, 1, 0, 0).inset(4)).scale(0, 120, 20).second(v.rpm2).zone(100, 120, Role::Warning).named("RPM"));
    d.page(1).add(LinearScale{v.egt}.at(body.cell(2, 1, 1, 0)).scale(0, 1000).zone(800, 1000, Role::Warning).readout().named("EGT"));
    d.page(2).add(Checklist{}.item("FUEL PUMPS", v.pump_l).item("CROSSFEED", v.valve_x).item("GEAR DOWN", v.gear).item("ARMAMENT", v.armed).at(body).named("BEFORE LANDING"));
}
//[/mfd]

//[fuel]
inline void fuel(Frame& d, Data& v) {
    d.page(0).add(Mimic{}.at(d.area().inset(6))
        .pipe(210, 420, 210, 860, v.valve_l).pipe(790, 420, 790, 860, v.valve_r).pipe(210, 560, 790, 560, v.valve_x)
        .tank("LEFT", 60, 60, 300, 360, v.fuel_l, 1000).tank("RIGHT", 640, 60, 300, 360, v.fuel_r, 1000)
        .valve("V1", 210, 690, true, v.valve_l).valve("V2", 790, 690, true, v.valve_r).valve("X", 500, 560, false, v.valve_x)
        .pump("P1", 210, 880, v.pump_l).pump("P2", 790, 880, v.pump_r));
}
//[/fuel]

//[map]
inline void map(Frame& d, Data& v) {
    d.page(0).add(TacticalMap{v.tracks, 6}.at(d.area()).range(6000).heading_up(v.hdg));
}
//[/map]

//[radar]
inline void radar(Frame& d, Data& v) {
    Rect a = d.area().inset(4);
    d.page(0).add(SensorScope{Scope::B, v.contacts, 4}.at(a.cell(2, 1, 0, 0).inset(4)).range(40000).sweep(v.sweep));
    d.page(0).add(SensorScope{Scope::ThreatRing, v.contacts, 4}.at(a.cell(2, 1, 1, 0).inset(4)).range(40000));
}
//[/radar]

//[numbers]
inline void numbers(Frame& d, Data& v) {
    Rect a = d.area().inset(4);
    auto p = d.page(0);
    p.add(Readout{v.alt}.at(a.cell(2, 2, 0, 0)).places(5).named("PLAIN"));
    p.add(Readout{v.alt}.at(a.cell(2, 2, 1, 0)).places(5).style(Digit::Drum).named("DRUM"));
    p.add(Readout{v.volts}.at(a.cell(2, 4, 0, 2)).places(2).decimals(1).style(Digit::Segment7).named("SEGMENT"));
    p.add(TextField{v.mode}.segment14().at(a.cell(2, 4, 0, 3)));
    p.add(Table{}.at(a.cell(2, 2, 1, 1).inset(4)).row("OIL", v.oil, 1).row("EGT", v.egt).row("VOLT", v.volts, 1));
}
//[/numbers]

//[charts]
inline void charts(Frame& d, Data& v) {
    Rect a = d.area().inset(4);
    auto p = d.page(0);
    p.add(TrendGraph{v.egt}.at(a.cell(2, 2, 0, 0).inset(3)).scale(0, 1000).seconds(30).limit(800).named("EGT TREND"));
    p.add(BarChart{}.at(a.cell(2, 2, 1, 0).inset(3)).scale(0, 150, 50).bar("1", v.rpm1).bar("2", v.rpm2).bar("T", v.torque).zone(100, 150, Role::Warning).named("ENGINES"));
    p.add(BarChart{}.at(a.cell(2, 2, 0, 1).inset(3)).scale(-2, 2, 2).deviation(0.2f).bar("DEV", v.dev).bar("SLIP", v.slip).named("DEVIATION"));
    p.add(PieChart{}.at(a.cell(2, 2, 1, 1).inset(3)).part("LEFT", v.fuel_l).part("RIGHT", v.fuel_r).named("FUEL SHARE"));
}
//[/charts]

//[charts2]
inline void charts2(Frame& d, Data& v) {
    Rect a = d.area().inset(4);
    auto p = d.page(0);
    p.add(BarChart{}.at(a.cell(3, 2, 0, 0).inset(3)).scale(0, 100).histogram().bar("A", v.rpm1).bar("B", v.torque).bar("C", v.flaps).named("HISTOGRAM"));
    p.add(ScatterPlot{v.rpm1, v.egt}.at(a.cell(3, 2, 1, 0).inset(3)).scale_x(0, 100, 50).scale_y(0, 1000).named("RPM - EGT"));
    p.add(BarChart{}.at(a.cell(3, 2, 2, 0).inset(3)).scale(0, 2000).stacked().bar("LEFT", v.fuel_l).bar("RIGHT", v.fuel_r).named("FUEL SUM"));
    p.add(TrendGraph{v.torque}.at(a.cell(3, 2, 0, 1).inset(3)).scale(0, 100).seconds(20).filled().named("TORQUE"));
    p.add(PolarProfile{}.at(a.cell(3, 2, 1, 1).inset(3)).axis("RPM", v.rpm1, 86).axis("TRQ", v.torque, 74).axis("EGT", v.egt, 640).axis("OIL", v.oil, 5.1f).axis("VOLT", v.volts, 28));
    p.add(Dial{v.g}.at(a.cell(3, 4, 2, 2, 1, 2).inset(3)).scale(-10, 10, 5).min_max().readout(true, 1));
}
//[/charts2]

//[negative]
inline void negative(Frame& d, Data& v) {   // deliberately wrong: shows what the check reports
    Rect a = d.area().inset(4);
    auto p = d.page(0);
    p.add(Dial{v.rpm1}.at(a.cell(2, 2, 0, 0).inset(3)).scale(20, 110, 30).ends(180, 530));      // 3-steps, no zero, wrong ends
    p.add(Dial{v.hdg}.at(a.cell(2, 2, 1, 0).inset(3)).moving_card());                           // moving scale
    p.add(HeadingTape{v.hdg}.window(40).at(a.cell(2, 2, 0, 1).inset(3)).text(0.5f));            // too small, too narrow
    p.add(MasterLight{v.alerts, Level::Warning}.at(a.cell(2, 4, 1, 2)).text(0.8f));             // almost equal text sizes
    p.add(Readout{v.volts}.at(a.cell(2, 4, 1, 3)).style(Digit::Segment7).places(2).text(0.6f));
}
//[/negative]

}  // namespace build
}  // namespace rmui::clusters

#include "clusters_airliner.hpp"
