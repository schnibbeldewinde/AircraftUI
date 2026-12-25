// Connects a serial line with all signals of clusters::Data, under the names of the members: egt, rpm1, alt ...
#pragma once
#include "clusters.hpp"
#include "link.hpp"

#define RMUI_DATA_SIGNALS(X) \
    X(ias) X(ias_cmd) X(vx) X(vy) X(alt) X(alt_cmd) X(ralt) X(vs) X(pitch) X(roll) X(hdg) X(fpa) X(course) X(bearing) X(sweep) X(rpm1) X(rpm2) X(torque) X(flaps) X(oil) X(egt) X(volts) \
    X(fuel_l) X(fuel_r) X(dev) X(slip) X(accel) X(ax) X(ay) X(px) X(py) X(g) X(epr1) X(epr2) X(epr_cmd) X(epr_lim) X(ff1) X(ff2) X(fob) X(vib1) X(vib2) X(hyd_a) X(hyd_b) X(prop) X(glide) \
    X(n2_1) X(n2_2) X(slats) X(egt2) X(oil_t1) X(oil_t2) X(oil_p1) X(oil_p2) X(fd_pitch) X(fd_roll) X(n1_ref) X(load1) X(load2) X(pack_mix1) X(pack_mix2) X(pack_flow1) X(pack_flow2) \
    X(tat) X(sat) X(idg1) X(idg2) X(pack_out1) X(pack_out2) X(pack_in1) X(pack_in2) X(bleed_t1) X(bleed_t2) X(gen_v1) X(gen_v2) X(gen_hz1) X(gen_hz2) X(bleed_p1) X(bleed_p2) X(gw) X(cg) \
    X(oil_q1) X(oil_q2) X(hyd_q1) X(hyd_q2) X(utc) X(local) X(tank2) X(tank3) X(tank_c) X(tank_t) X(fuel_used) X(flow) X(fuel_p) X(boom) X(amps) X(baro) \
    X(man) X(tit) X(cht1) X(cht2) X(cht3) X(cht4) X(cht5) X(cht6) X(gas1) X(gas2) X(gas3) X(gas4) X(gas5) X(gas6) X(prop2) X(shp1) X(shp2) X(amps2) X(range_nm) X(power1) X(power2) X(torque2) X(sync) \
    X(trq1) X(trq2) X(pph1) X(pph2) X(gal_used) X(gal_left)
#define RMUI_DATA_FLAGS(X) X(valve_l) X(valve_r) X(valve_x) X(pump_l) X(pump_r) X(gear) X(armed)

namespace rmui::clusters {
inline constexpr int kLinkSize = 139;   // Link<clusters::kLinkSize> link; clusters::connect(link, data);
template <int N> void connect(Link<N>& link, Data& v) {
    static_assert(N >= kLinkSize, "too small for all signals");
#define RMUI_ADD(name) link.add(#name, v.name);
    RMUI_DATA_SIGNALS(RMUI_ADD) RMUI_DATA_FLAGS(RMUI_ADD)
#undef RMUI_ADD
}
}  // namespace rmui::clusters
