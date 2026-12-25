// Every instrument and graphic of the airliner displays on its own: display.add(clusters::parts::ecam_epr1, data).place(x, y, zoom)
// Each part brings its viewing distance, scale marks and reasons along, so it looks as on the full page. Numbers at the end: engine or side.
#pragma once
#include "clusters_airliner.hpp"

namespace rmui::clusters::parts {
using namespace rmui;
using build::airliner_reasons;
using build::pm;
namespace gauge = build::gauge;

namespace make {
template <auto G, auto S> void one(Frame& d, Data& v) { airliner_reasons(d); d.add(G(v.*S).at(d.area())); }     // gauge G with signal S
template <auto G> void all(Frame& d, Data& v) { airliner_reasons(d); d.add(G(v).at(d.area())); }                // G takes its signals itself
template <auto S> void wide_epr(Frame& d, Data& v) { airliner_reasons(d); d.add(gauge::wide_epr(v.*S, v.epr_cmd).at(d.area())); }
template <auto G, auto S, StripGauge::Value Side> void strip(Frame& d, Data& v) { airliner_reasons(d); d.add(G(v.*S, Side).at(d.area())); }
template <auto G, auto S> void low(Frame& d, Data& v) { airliner_reasons(d); d.add(G(v.*S).at(pm(d.area(), 0, 0, 1000, 930))); }   // room below for rolling digits
template <auto S, int I> void tank(Frame& d, Data& v) { airliner_reasons(d); d.add(gauge::tank(v.*S, I).at(d.area())); }
template <auto S, int I> void strip_fuel(Frame& d, Data& v) { airliner_reasons(d); d.add(gauge::strip_fuel(v.*S, I ? "FUEL R" : "FUEL L").at(pm(d.area(), 0, 0, 1000, 930))); }
template <auto G, auto S, int I> void named(Frame& d, Data& v) {   // engine monitor: the name stands inside the gauge
    struct Name { const char* t; int x; };
    static constexpr Name name[] = {{"NG %", 840}, {"ITT ^C", 780}, {"NP RPM", 740}, {"TRQ PSI", 720}};
    one<G, S>(d, v);
    d.add(Symbol{}.at(d.area()).text(name[I].x, 830, name[I].t));
}
template <auto S> void boxed(Frame& d, Data& v) { d.add(Symbol{}.at(d.area()).box(0, 0, 1000, 1000).value(900, 500, v.*S, 0, Role::Primary)); }
template <auto S, int I> void fuel_box(Frame& d, Data& v) {
    static constexpr const char* name[] = {"TOTAL", "USED", "FF/H"};
    d.add(Symbol{}.at(d.area()).text(500, 160, name[I], Role::Advisory).box(0, 440, 1000, 520).value(760, 700, v.*S, 0, Role::Primary));
}
inline void ecam_n2(Frame& d, Data& v) {
    d.add(SketchOf<8>{}.at(d.area()).text(455, 250, "N2").text(455, 712, "%", Role::Advisory).value(250, 625, v.n2_1, 1).value(920, 625, v.n2_2, 1).line(273, 525, 364, 338).line(545, 338, 636, 525));
}
inline void ecam_ff(Frame& d, Data& v) { d.add(Symbol{}.at(d.area()).text(200, 263, "F.F").text(667, 263, "KG/H", Role::Advisory).value(400, 737, v.ff1).value(933, 737, v.ff2)); }
inline void ecam_fob(Frame& d, Data& v) { d.add(Symbol{}.at(d.area()).text(30, 500, "FOB:", Role::Primary, HAlign::Left).value(757, 500, v.fob).text(894, 500, "KG", Role::Advisory)); }
inline void ecam_limit(Frame& d, Data& v) { d.add(Symbol{}.at(d.area()).text(115, 455, "CL", Role::Advisory).line(46, 880, 185, 880, Role::Advisory, 1).value(923, 455, v.epr_lim, 3)); }
inline void ecam_memo(Frame& d, Data&) {
    d.add(Symbol{}.at(d.area()).text(20, 170, "GND SPLRS ARMED", Role::Normal, HAlign::Left).text(20, 500, "SEAT BELTS", Role::Normal, HAlign::Left).text(20, 830, "NO SMOKING", Role::Normal, HAlign::Left));
}
template <int I> void generator(Frame& d, Data& v) {
    d.add(SketchOf<8>{}.at(d.area()).box(0, 0, 1000, 1000).text(500, 158, I ? "GEN 2" : "GEN 1")
              .value(622, 395, I ? v.load2 : v.load1).text(695, 395, "%", Role::Advisory, HAlign::Left).value(622, 621, I ? v.gen_v2 : v.gen_v1).text(695, 621, "V", Role::Advisory, HAlign::Left)
              .value(622, 847, I ? v.gen_hz2 : v.gen_hz1).text(695, 847, "HZ", Role::Advisory, HAlign::Left));
}
template <int I> void idg(Frame& d, Data& v) { d.add(Symbol{}.at(d.area()).text(430, 180, I ? "IDG 2" : "IDG 1").value(640, 650, I ? v.idg2 : v.idg1).text(720, 650, "^C", Role::Advisory, HAlign::Left)); }
template <int I> void pack(Frame& d, Data& v) {   // air conditioning pack: outlet and inlet temperature, mixing and flow
    airliner_reasons(d);
    Rect a = d.area();
    d.add(SketchOf<12>{}.at(a).line(188, 983, 188, 155, Role::Primary, 1).line(188, 155, 500, 86, Role::Primary, 1).line(500, 86, 812, 155, Role::Primary, 1).line(812, 155, 812, 983, Role::Primary, 1)
              .value(531, 241, I ? v.pack_out2 : v.pack_out1).text(641, 241, "^C", Role::Advisory).value(531, 645, I ? v.pack_in2 : v.pack_in1).text(641, 645, "^C", Role::Advisory)
              .text(78, 414, "C").text(922, 414, "H").text(62, 828, "LO").text(938, 828, "HI"));
    d.add(gauge::pack_arc(I ? v.pack_mix2 : v.pack_mix1).at(pm(a, 266, 310, 469, 259)));
    d.add(gauge::pack_arc(I ? v.pack_flow2 : v.pack_flow1).at(pm(a, 266, 714, 469, 259)));
}
template <int I> void supply(Frame& d, Data& v) {   // bleed air: pressure and temperature
    d.add(SketchOf<8>{}.at(d.area()).box(0, 0, 608, 1000).value(451, 296, I ? v.bleed_p2 : v.bleed_p1).value(451, 720, I ? v.bleed_t2 : v.bleed_t1).text(820, 296, "PSI", Role::Advisory).text(820, 720, "^C", Role::Advisory));
}
inline void ram_air(Frame& d, Data& v) {
    SketchOf<12> k;
    k.at(d.area()).line(0, 190, 1000, 190, Role::Normal);
    for (int i = 0; i < 4; ++i) k.arrow(60 + 293 * i, 65, SketchCore::Dir::Up, Role::Normal);
    d.add(k.valve(500, 431, false, v.yes).line(500, 562, 500, 655, Role::Normal).text(500, 775, "RAM").text(500, 925, "AIR"));
}
inline void baro(Frame& d, Data& v) { d.add(Symbol{}.at(d.area()).value(600, 500, v.baro, 2).text(800, 500, "IN.", Role::Normal)); }
inline void eicas_fuel(Frame& d, Data& v) {
    d.add(SketchOf<8>{}.at(d.area()).box(0, 128, 1000, 513, Role::Advisory, "FUEL QTY-KG").value(425, 410, v.fuel_l, 0, Role::Primary).value(918, 410, v.fuel_r, 0, Role::Primary)
              .text(205, 872, "TOTAL", Role::Advisory).value(918, 872, v.fob, 0, Role::Primary));
}
inline void eicas_tat(Frame& d, Data& v) { d.add(Symbol{}.at(d.area()).text(190, 500, "TAT", Role::Advisory).value(750, 500, v.tat, 0, Role::Primary).plus().text(875, 500, "C")); }
inline void mvp_tiles(Frame& d, Data& v) {
    struct T { const char* t; Role r; };
    static constexpr T tile[12] = {{nullptr, Role::Caution}, {"MIN OP", Role::Warning}, {"OIL BP", Role::Caution}, {"EHT", Role::Caution}, {"CHIP", Role::Caution}, {"BETA", Role::Caution},
                                   {"GEN FL", Role::Caution}, {"FAN BRK", Role::Advisory}, {"FUEL PMP", Role::Caution}, {"HPR", Role::Advisory}, {"START", Role::Caution}, {"STALL", Role::Warning}};
    SketchOf<12> k;
    for (int i = 0; i < 12; ++i) if (tile[i].t) k.tile(8 + 165 * (i % 6), 71 + 443 * (i / 6), 158, 386, tile[i].t, tile[i].r).when(v.tile[i]);
    d.add(k.at(d.area()));
}
inline void mvp_clocks(Frame& d, Data& v) {
    d.add(SketchOf<8>{}.at(d.area()).text(486, 158, "CLOCKS").text(41, 500, "LOCAL", Role::Advisory, HAlign::Left).clock(973, 500, v.local).text(41, 842, "ZULU", Role::Advisory, HAlign::Left).clock(973, 842, v.utc));
}
inline void mvp_power(Frame& d, Data& v) {
    d.add(SketchOf<12>{}.at(d.area()).text(48, 158, "VOLTS", Role::Primary, HAlign::Left).value(839, 158, v.volts, 1).text(919, 158, "V").text(48, 500, "AMPS", Role::Primary, HAlign::Left).value(839, 500, v.amps).text(919, 500, "A")
              .text(48, 842, "OAT", Role::Primary, HAlign::Left).value(790, 842, v.sat).text(903, 842, "^C"));
}
inline void mvp_boom(Frame& d, Data& v) { d.add(Symbol{}.at(d.area()).text(47, 240, "BOOM P", Role::Primary, HAlign::Left).value(900, 240, v.boom, 1).text(47, 760, "G-METR", Role::Primary, HAlign::Left).value(900, 760, v.g, 1)); }
template <auto S> void b737_n1(Frame& d, Data& v) {   // with the reference value above the box
    airliner_reasons(d);
    d.add(gauge::b737_n1(v.*S, v.n1_ref).at(pm(d.area(), 0, 152, 1000, 848)));
    d.add(Symbol{}.at(d.area()).value(889, 91, v.n1_ref, 1));
}
inline void b737_fuel(Frame& d, Data& v) {
    d.add(SketchOf<8>{}.at(d.area()).box(13, 167, 975, 792, Role::Advisory, "FUEL QTY-KG").value(316, 500, v.fuel_l, 0, Role::Primary).caution_below(700).text(190, 792, "LOW", Role::Caution).when_below(v.fuel_l, 700)
              .value(582, 500, v.tank_c, 0, Role::Primary).value(937, 500, v.fuel_r, 0, Role::Primary).caution_below(700).text(810, 792, "LOW", Role::Caution).when_below(v.fuel_r, 700));
}
inline void piston_man(Frame& d, Data& v) { one<gauge::piston_man, &Data::man>(d, v); d.add(Symbol{}.at(d.area()).text(774, 884, "IN")); }
inline void piston_power(Frame& d, Data& v) { d.add(Symbol{}.at(d.area()).text(500, 210, "POWER").value(560, 690, v.power1, 0, Role::Primary, HAlign::Right, 1.5f).text(600, 650, "%", Role::Primary, HAlign::Left)); }
inline void piston_tanks(Frame& d, Data& v) {   // two columns, numbers between them
    d.add(gauge::tank_column(v.fuel_l).at(pm(d.area(), 10, 20, 120, 960)));
    d.add(gauge::tank_column(v.fuel_r).at(pm(d.area(), 870, 20, 120, 960)));
    d.add(Symbol{}.at(d.area()).value(470, 200, v.fuel_l, 0, Role::Primary).value(830, 200, v.fuel_r, 0, Role::Primary).text(500, 540, "FUEL").text(500, 850, "KG"));
}
inline void twin_sync(Frame& d, Data& v) { gauge::prop_sync(d, d.area(), v.sync); }
// Small private aircraft
template <auto G, auto S> void ga(Frame& d, Data& v) { gauge::private_reasons(d); d.add(G(v.*S).at(d.area())); }
template <auto G> void ga_flat(Frame& d, Data& v) {   // with its own black field
    gauge::private_reasons(d);
    Rect a = d.area();
    d.add(Symbol{}.at(a).fill(0, 0, 1000, 1000, Role::Background).rounded(12));
    d.add(G(v).at(pm(a, 16, 0, 968, 1000)));
}
template <auto G> void ga_area(Frame& d, Data& v) { gauge::private_reasons(d); G(d, d.area(), v); }
template <auto S, int Name> void ga_field(Frame& d, Data& v) {
    static constexpr const char* name[] = {"SAT", "OAT", "SHP", "%PWR"};
    gauge::private_reasons(d);
    gauge::ga_field(d, d.area(), name[Name], v.*S, Name < 2 ? "^C" : nullptr);
}
template <int I> void ga_message(Frame& d, Data& v) {
    static constexpr const char* name[] = {"IGN", "BETA", "START"};
    gauge::ga_message(d, d.area(), name[I], v.tile[I == 0 ? 0 : I == 1 ? 3 : 9]);
}
template <auto S, int I> void ga_key(Frame& d, Data& v) {
    static constexpr const char* text[][3] = {{"~Fuel Used", nullptr, "GAL"}, {"~EST Fuel", "~Remaining", "GAL"}, {"~Range", nullptr, "NM"}};
    gauge::private_reasons(d);
    gauge::ga_key(d, d.area(), text[I][0], text[I][1], v.*S, text[I][2]);
}
inline void ga_timer(Frame& d, Data&) { gauge::ga_timer(d, d.area()); }
inline void ga_metal(Frame& d, Data&) { gauge::ga_metal(d, d.area()); }
// A part of `w` x `h` per mille of the display it comes from.
constexpr Block<Data> part(const char* id, void (*build)(Frame&, Data&), PanelDesc of, int w, int h, float viewing_mm, Options (*look)(float) = design::air) {
    of.mm_w = of.mm_w * float(w) / 1000; of.mm_h = of.mm_h * float(h) / 1000;
    of.w = int16_t(of.w * w / 1000); of.h = int16_t(of.h * h / 1000);
    return {id, build, of, look(viewing_mm)};
}
}  // namespace make

using D = Data;
using Side = StripGauge::Value;
#define RMUI_PART(id, of, w, h, mm, ...) inline constexpr Block<Data> id = make::part(#id, __VA_ARGS__, design::of, w, h, mm);
// ECAM, upper display
RMUI_PART(ecam_epr1, du, 250, 190, 600, make::one<gauge::ecam_epr, &D::epr1>)
RMUI_PART(ecam_epr2, du, 250, 190, 600, make::one<gauge::ecam_epr, &D::epr2>)
RMUI_PART(ecam_egt1, du, 250, 190, 600, make::one<gauge::ecam_egt, &D::egt>)
RMUI_PART(ecam_egt2, du, 250, 190, 600, make::one<gauge::ecam_egt, &D::egt2>)
RMUI_PART(ecam_n1_1, du, 250, 165, 600, make::one<gauge::ecam_n1, &D::rpm1>)
RMUI_PART(ecam_n1_2, du, 250, 165, 600, make::one<gauge::ecam_n1, &D::rpm2>)
RMUI_PART(wide_epr1, du, 235, 190, 600, make::wide_epr<&D::epr1>)
RMUI_PART(wide_epr2, du, 235, 190, 600, make::wide_epr<&D::epr2>)
RMUI_PART(wide_egt1, du, 235, 150, 600, make::one<gauge::wide_egt, &D::egt>)
RMUI_PART(wide_egt2, du, 235, 150, 600, make::one<gauge::wide_egt, &D::egt2>)
RMUI_PART(wide_n1_1, du, 235, 170, 600, make::one<gauge::wide_n1, &D::rpm1>)
RMUI_PART(wide_n1_2, du, 235, 170, 600, make::one<gauge::wide_n1, &D::rpm2>)
RMUI_PART(ecam_n2, du, 440, 80, 600, make::ecam_n2)
RMUI_PART(ecam_ff, du, 300, 95, 600, make::ecam_ff)
RMUI_PART(ecam_fob, du, 330, 50, 600, make::ecam_fob)
RMUI_PART(ecam_limit, du, 260, 55, 600, make::ecam_limit)
RMUI_PART(fire_actions, du, 590, 265, 600, make::all<gauge::fire_actions>)
RMUI_PART(landing_memo, du, 590, 225, 600, make::all<gauge::landing_memo>)
RMUI_PART(takeoff_memo, du, 600, 265, 600, make::all<gauge::takeoff_memo>)
RMUI_PART(ecam_memo, du, 360, 125, 600, make::ecam_memo)
// ECAM, system pages
RMUI_PART(generator1, du, 164, 190, 600, make::generator<0>)
RMUI_PART(generator2, du, 164, 190, 600, make::generator<1>)
RMUI_PART(idg1, du, 140, 110, 600, make::idg<0>)
RMUI_PART(idg2, du, 140, 110, 600, make::idg<1>)
RMUI_PART(pack1, du, 320, 290, 600, make::pack<0>)
RMUI_PART(pack2, du, 320, 290, 600, make::pack<1>)
RMUI_PART(pack_arc1, du, 150, 75, 600, make::one<gauge::pack_arc, &D::pack_mix1>)
RMUI_PART(pack_arc2, du, 150, 75, 600, make::one<gauge::pack_arc, &D::pack_mix2>)
RMUI_PART(supply1, du, 237, 125, 600, make::supply<0>)
RMUI_PART(supply2, du, 237, 125, 600, make::supply<1>)
RMUI_PART(ram_air, du, 360, 290, 600, make::ram_air)
RMUI_PART(permanent_data, du, 1000, 120, 600, make::all<gauge::permanent_data>)
inline constexpr Block<Data> ecam_keys = clusters::ecam_keys;
// Primary flight display and standby instrument
RMUI_PART(pfd_speed, du, 160, 600, 600, make::all<gauge::pfd_speed>)
RMUI_PART(pfd_attitude, du, 460, 560, 600, make::all<gauge::pfd_attitude>)
RMUI_PART(pfd_altitude, du, 160, 600, 600, make::all<gauge::pfd_altitude>)
RMUI_PART(pfd_baro, du, 230, 50, 600, make::baro)
RMUI_PART(standby_speed, small, 195, 735, 450, make::all<gauge::standby_speed>)
RMUI_PART(standby_attitude, small, 485, 735, 450, make::all<gauge::standby_attitude>)
RMUI_PART(standby_altitude, small, 300, 735, 450, make::all<gauge::standby_altitude>)
RMUI_PART(baro_keys, small, 1000, 150, 450, make::all<gauge::baro_keys>)
// EICAS and fuel panel
RMUI_PART(eicas_n1_1, du, 250, 265, 600, make::one<gauge::eicas_n1, &D::rpm1>)
RMUI_PART(eicas_n1_2, du, 250, 265, 600, make::one<gauge::eicas_n1, &D::rpm2>)
RMUI_PART(eicas_egt1, du, 250, 265, 600, make::one<gauge::eicas_egt, &D::egt>)
RMUI_PART(eicas_egt2, du, 250, 265, 600, make::one<gauge::eicas_egt, &D::egt2>)
RMUI_PART(eicas_n2_1, du, 290, 270, 600, make::one<gauge::eicas_n2, &D::n2_1>)
RMUI_PART(eicas_n2_2, du, 290, 270, 600, make::one<gauge::eicas_n2, &D::n2_2>)
RMUI_PART(eicas_oil_p1, du, 180, 125, 600, make::strip<gauge::eicas_oil_p, &D::oil_p1, Side::Left>)
RMUI_PART(eicas_oil_p2, du, 180, 125, 600, make::strip<gauge::eicas_oil_p, &D::oil_p2, Side::Right>)
RMUI_PART(eicas_oil_t1, du, 180, 125, 600, make::strip<gauge::eicas_oil_t, &D::oil_t1, Side::Left>)
RMUI_PART(eicas_oil_t2, du, 180, 125, 600, make::strip<gauge::eicas_oil_t, &D::oil_t2, Side::Right>)
RMUI_PART(eicas_ff1, du, 130, 65, 600, make::boxed<&D::ff1>)
RMUI_PART(eicas_ff2, du, 130, 65, 600, make::boxed<&D::ff2>)
RMUI_PART(eicas_oil_q1, du, 130, 65, 600, make::boxed<&D::oil_q1>)
RMUI_PART(eicas_oil_q2, du, 130, 65, 600, make::boxed<&D::oil_q2>)
RMUI_PART(eicas_fuel, du, 365, 195, 600, make::eicas_fuel)
RMUI_PART(eicas_tat, du, 200, 60, 600, make::eicas_tat)
RMUI_PART(tank1, strip, 164, 440, 500, make::tank<&D::fuel_l, 0>)
RMUI_PART(tank2, strip, 164, 440, 500, make::tank<&D::tank2, 1>)
RMUI_PART(tank3, strip, 164, 440, 500, make::tank<&D::tank_c, 2>)
RMUI_PART(tank4, strip, 164, 440, 500, make::tank<&D::tank3, 3>)
RMUI_PART(tank5, strip, 164, 440, 500, make::tank<&D::fuel_r, 4>)
RMUI_PART(tank6, strip, 164, 440, 500, make::tank<&D::tank_t, 5>)
RMUI_PART(fuel_box1, strip, 250, 250, 500, make::fuel_box<&D::fob, 0>)
RMUI_PART(fuel_box2, strip, 250, 250, 500, make::fuel_box<&D::fuel_used, 1>)
RMUI_PART(fuel_box3, strip, 250, 250, 500, make::fuel_box<&D::ff1, 2>)
// Engine monitor
RMUI_PART(mvp_ng, vga, 250, 235, 400, make::named<gauge::mvp_ng, &D::rpm1, 0>)
RMUI_PART(mvp_itt, vga, 250, 235, 400, make::named<gauge::mvp_itt, &D::egt, 1>)
RMUI_PART(mvp_np, vga, 250, 235, 400, make::named<gauge::mvp_np, &D::prop, 2>)
RMUI_PART(mvp_trq, vga, 250, 235, 400, make::named<gauge::mvp_trq, &D::torque, 3>)
RMUI_PART(strip_fuel_p, vga, 155, 285, 400, make::low<gauge::strip_fuel_p, &D::fuel_p>)
RMUI_PART(strip_oil_p, vga, 155, 285, 400, make::low<gauge::strip_oil_p, &D::oil_p1>)
RMUI_PART(strip_oil_t, vga, 155, 285, 400, make::low<gauge::strip_oil_t, &D::oil_t1>)
RMUI_PART(strip_fuel1, vga, 155, 285, 400, make::strip_fuel<&D::fuel_l, 0>)
RMUI_PART(strip_fuel2, vga, 155, 285, 400, make::strip_fuel<&D::fuel_r, 1>)
RMUI_PART(strip_flow, vga, 155, 285, 400, make::low<gauge::strip_flow, &D::flow>)
RMUI_PART(mvp_tiles, vga, 1000, 140, 400, make::mvp_tiles)
RMUI_PART(mvp_clocks, vga, 370, 190, 400, make::mvp_clocks)
RMUI_PART(mvp_power, vga, 310, 190, 400, make::mvp_power)
RMUI_PART(mvp_boom, vga, 320, 125, 400, make::mvp_boom)
// EICAS with pointer and number box
RMUI_PART(b737_n1_1, tall, 270, 230, 500, make::b737_n1<&D::rpm1>)
RMUI_PART(b737_n1_2, tall, 270, 230, 500, make::b737_n1<&D::rpm2>)
RMUI_PART(b737_egt1, tall, 270, 195, 500, make::one<gauge::b737_egt, &D::egt>)
RMUI_PART(b737_egt2, tall, 270, 195, 500, make::one<gauge::b737_egt, &D::egt2>)
RMUI_PART(b737_n2_1, tall, 270, 195, 500, make::one<gauge::b737_n2, &D::n2_1>)
RMUI_PART(b737_n2_2, tall, 270, 195, 500, make::one<gauge::b737_n2, &D::n2_2>)
RMUI_PART(b737_ff1, tall, 270, 195, 500, make::one<gauge::b737_ff, &D::ff1>)
RMUI_PART(b737_ff2, tall, 270, 195, 500, make::one<gauge::b737_ff, &D::ff2>)
RMUI_PART(b737_oil_p1, tall, 185, 165, 500, make::one<gauge::b737_oil_p, &D::oil_p1>)
RMUI_PART(b737_oil_p2, tall, 185, 165, 500, make::one<gauge::b737_oil_p, &D::oil_p2>)
RMUI_PART(b737_oil_t1, tall, 185, 165, 500, make::one<gauge::b737_oil_t, &D::oil_t1>)
RMUI_PART(b737_oil_t2, tall, 185, 165, 500, make::one<gauge::b737_oil_t, &D::oil_t2>)
RMUI_PART(b737_vib1, tall, 185, 165, 500, make::one<gauge::b737_vib, &D::vib1>)
RMUI_PART(b737_vib2, tall, 185, 165, 500, make::one<gauge::b737_vib, &D::vib2>)
RMUI_PART(b737_hyd1, tall, 185, 165, 500, make::one<gauge::b737_hyd, &D::hyd_a>)
RMUI_PART(b737_hyd2, tall, 185, 165, 500, make::one<gauge::b737_hyd, &D::hyd_b>)
RMUI_PART(b737_fuel, tall, 395, 120, 500, make::b737_fuel)
// Piston engine, round display
RMUI_PART(piston_man, dial, 310, 190, 340, make::piston_man)
RMUI_PART(piston_rpm, dial, 310, 190, 340, make::one<gauge::piston_rpm, &D::prop>)
RMUI_PART(piston_power, dial, 180, 110, 340, make::piston_power)
RMUI_PART(piston_cylinders, dial, 412, 462, 340, make::all<gauge::cylinders>)
RMUI_PART(flat_oil_p, dial, 405, 112, 340, make::one<gauge::flat_oil_p, &D::oil_p1>)
RMUI_PART(flat_oil_t, dial, 405, 112, 340, make::one<gauge::flat_oil_t, &D::oil_t1>)
RMUI_PART(flat_fuel_p, dial, 405, 112, 340, make::one<gauge::flat_fuel_p, &D::fuel_p>)
RMUI_PART(flat_fuel_f, dial, 405, 112, 340, make::one<gauge::flat_fuel_f, &D::flow>)
RMUI_PART(piston_tanks, dial, 320, 134, 340, make::piston_tanks)
// Two propeller engines, portrait display
RMUI_PART(twin_itt1, portrait, 268, 134, 330, make::one<gauge::twin_itt, &D::egt>)
RMUI_PART(twin_itt2, portrait, 268, 134, 330, make::one<gauge::twin_itt, &D::egt2>)
RMUI_PART(twin_trq1, portrait, 268, 134, 330, make::one<gauge::twin_trq, &D::trq1>)
RMUI_PART(twin_trq2, portrait, 268, 134, 330, make::one<gauge::twin_trq, &D::trq2>)
RMUI_PART(twin_prop1, portrait, 268, 134, 330, make::one<gauge::twin_prop, &D::prop>)
RMUI_PART(twin_prop2, portrait, 268, 134, 330, make::one<gauge::twin_prop, &D::prop2>)
RMUI_PART(twin_ng1, portrait, 268, 134, 330, make::one<gauge::twin_ng, &D::rpm1>)
RMUI_PART(twin_ng2, portrait, 268, 134, 330, make::one<gauge::twin_ng, &D::rpm2>)
RMUI_PART(pair_flow, portrait, 472, 116, 330, make::all<gauge::pair_flow>)
RMUI_PART(pair_oil_p, portrait, 472, 92, 330, make::all<gauge::pair_oil_p>)
RMUI_PART(pair_oil_t, portrait, 472, 92, 330, make::all<gauge::pair_oil_t>)
RMUI_PART(twin_sync, portrait, 116, 70, 330, make::twin_sync)
#undef RMUI_PART
// Small private aircraft: every element of clusters::ga_twin, for themes::GeneralAviation
#define RMUI_PART(id, w, h, ...) inline constexpr Block<Data> id = make::part(#id, __VA_ARGS__, design::portrait, w, h, 330, design::small_aircraft);
RMUI_PART(ga_itt1, 268, 134, make::ga<gauge::ga_itt, &D::egt>)
RMUI_PART(ga_itt2, 268, 134, make::ga<gauge::ga_itt, &D::egt2>)
RMUI_PART(ga_trq1, 268, 134, make::ga<gauge::ga_trq, &D::trq1>)
RMUI_PART(ga_trq2, 268, 134, make::ga<gauge::ga_trq, &D::trq2>)
RMUI_PART(ga_prop1, 268, 134, make::ga<gauge::ga_prop, &D::prop>)
RMUI_PART(ga_prop2, 268, 134, make::ga<gauge::ga_prop, &D::prop2>)
RMUI_PART(ga_ng1, 268, 134, make::ga<gauge::ga_ng, &D::rpm1>)
RMUI_PART(ga_ng2, 268, 134, make::ga<gauge::ga_ng, &D::rpm2>)
RMUI_PART(ga_flow, 488, 94, make::ga_flat<gauge::ga_flow>)
RMUI_PART(ga_oil_p, 488, 78, make::ga_flat<gauge::ga_oil_p>)
RMUI_PART(ga_oil_t, 488, 78, make::ga_flat<gauge::ga_oil_t>)
RMUI_PART(ga_sync, 96, 58, make::twin_sync)
RMUI_PART(ga_sat, 166, 31, make::ga_field<&D::sat, 0>)
RMUI_PART(ga_oat, 166, 31, make::ga_field<&D::tat, 1>)
RMUI_PART(ga_shp1, 166, 31, make::ga_field<&D::shp1, 2>)
RMUI_PART(ga_shp2, 166, 31, make::ga_field<&D::shp2, 2>)
RMUI_PART(ga_pwr1, 166, 31, make::ga_field<&D::power1, 3>)
RMUI_PART(ga_pwr2, 166, 31, make::ga_field<&D::power2, 3>)
RMUI_PART(ga_ign, 130, 32, make::ga_message<0>)
RMUI_PART(ga_beta, 130, 32, make::ga_message<1>)
RMUI_PART(ga_start, 130, 32, make::ga_message<2>)
RMUI_PART(ga_timer, 120, 32, make::ga_timer)
RMUI_PART(ga_power, 236, 144, make::ga_area<gauge::ga_power>)
RMUI_PART(ga_used, 236, 112, make::ga_key<&D::gal_used, 0>)
RMUI_PART(ga_left, 236, 112, make::ga_key<&D::gal_left, 1>)
RMUI_PART(ga_range, 236, 112, make::ga_key<&D::range_nm, 2>)
RMUI_PART(ga_menu, 146, 86, make::ga_area<gauge::ga_menu>)
RMUI_PART(ga_metal, 1000, 1000, make::ga_metal)
#undef RMUI_PART

inline const Block<Data>* list(int& n) {   // for tools, see clusters::list()
    static const Block<Data> e[] = {
        ecam_epr1, ecam_epr2, ecam_egt1, ecam_egt2, ecam_n1_1, ecam_n1_2, wide_epr1, wide_epr2, wide_egt1, wide_egt2, wide_n1_1, wide_n1_2, ecam_n2, ecam_ff, ecam_fob, ecam_limit,
        fire_actions, landing_memo, takeoff_memo, ecam_memo, generator1, generator2, idg1, idg2, pack1, pack2, pack_arc1, pack_arc2, supply1, supply2, ram_air, permanent_data, ecam_keys,
        pfd_speed, pfd_attitude, pfd_altitude, pfd_baro, standby_speed, standby_attitude, standby_altitude, baro_keys,
        eicas_n1_1, eicas_n1_2, eicas_egt1, eicas_egt2, eicas_n2_1, eicas_n2_2, eicas_oil_p1, eicas_oil_p2, eicas_oil_t1, eicas_oil_t2, eicas_ff1, eicas_ff2, eicas_oil_q1, eicas_oil_q2, eicas_fuel, eicas_tat,
        tank1, tank2, tank3, tank4, tank5, tank6, fuel_box1, fuel_box2, fuel_box3,
        mvp_ng, mvp_itt, mvp_np, mvp_trq, strip_fuel_p, strip_oil_p, strip_oil_t, strip_fuel1, strip_fuel2, strip_flow, mvp_tiles, mvp_clocks, mvp_power, mvp_boom,
        b737_n1_1, b737_n1_2, b737_egt1, b737_egt2, b737_n2_1, b737_n2_2, b737_ff1, b737_ff2, b737_oil_p1, b737_oil_p2, b737_oil_t1, b737_oil_t2, b737_vib1, b737_vib2, b737_hyd1, b737_hyd2, b737_fuel,
        piston_man, piston_rpm, piston_power, piston_cylinders, flat_oil_p, flat_oil_t, flat_fuel_p, flat_fuel_f, piston_tanks,
        twin_itt1, twin_itt2, twin_trq1, twin_trq2, twin_prop1, twin_prop2, twin_ng1, twin_ng2, pair_flow, pair_oil_p, pair_oil_t, twin_sync,
        ga_itt1, ga_itt2, ga_trq1, ga_trq2, ga_prop1, ga_prop2, ga_ng1, ga_ng2, ga_flow, ga_oil_p, ga_oil_t, ga_sync, ga_sat, ga_oat, ga_shp1, ga_shp2, ga_pwr1, ga_pwr2,
        ga_ign, ga_beta, ga_start, ga_timer, ga_power, ga_used, ga_left, ga_range, ga_menu, ga_metal};
    n = int(sizeof e / sizeof e[0]);
    return e;
}

}  // namespace rmui::clusters::parts
