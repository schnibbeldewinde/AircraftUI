// A panel in memory. It decodes exactly the bytes a real controller would receive,
// so packing errors become visible in the emulator.
#pragma once
#include <rmui/rmui.hpp>

#include <rmui/clusters.hpp>

class VirtualPanel final : public rmui::Panel {
public:
    static constexpr int kMaxPixels = 1024 * 1024;
    void configure(const rmui::PanelDesc& d) { d_ = d; tint_ = 0xFFFFFF; for (int i = 0; i < kMaxPixels * 4; ++i) px_[i] = (i & 3) == 3 ? 255 : 0; }
    void tint(uint32_t rgb) { tint_ = rgb; }   // colour of a monochrome emitter
    const rmui::PanelDesc& desc() const override { return d_; }
    const uint8_t* rgba() const { return px_; }

    void write(int y, int rows, const uint8_t* p, size_t n) override {
        using rmui::PixelFormat;
        size_t i = 0;
        if (d_.page_layout && d_.format == PixelFormat::Mono1) {
            for (int g = 0; g < rows; g += 8)
                for (int x = 0; x < d_.w && i < n; ++x, ++i)
                    for (int k = 0; k < 8 && g + k < rows; ++k) mono(x, y + g + k, (p[i] >> k & 1) * 255);
            return;
        }
        for (int r = 0; r < rows; ++r) {
            switch (d_.format) {
                case PixelFormat::RGB565:
                    for (int x = 0; x < d_.w; ++x, i += 2) {
                        int v = p[i] << 8 | p[i + 1];
                        put(x, y + r, (v >> 11) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v & 31) * 255 / 31);
                    }
                    break;
                case PixelFormat::RGB666:
                    for (int x = 0; x < d_.w; ++x, i += 3) put(x, y + r, p[i] | p[i] >> 5, p[i + 1] | p[i + 1] >> 6, p[i + 2] | p[i + 2] >> 5);
                    break;
                case PixelFormat::RGB332:
                    for (int x = 0; x < d_.w; ++x, ++i) put(x, y + r, (p[i] >> 5) * 255 / 7, (p[i] >> 2 & 7) * 255 / 7, (p[i] & 3) * 85);
                    break;
                case PixelFormat::Gray4:
                    for (int x = 0; x < d_.w; ++x) mono(x, y + r, (p[i + size_t(x / 2)] >> (x & 1 ? 0 : 4) & 15) * 17);
                    i += size_t(d_.w + 1) / 2;
                    break;
                case PixelFormat::Gray2:
                    for (int x = 0; x < d_.w; ++x) mono(x, y + r, (p[i + size_t(x / 4)] >> (6 - 2 * (x & 3)) & 3) * 85);
                    i += size_t(d_.w + 3) / 4;
                    break;
                case PixelFormat::Mono1:
                    for (int x = 0; x < d_.w; ++x) mono(x, y + r, (p[i + size_t(x / 8)] >> (7 - (x & 7)) & 1) * 255);
                    i += size_t(d_.w + 7) / 8;
                    break;
            }
        }
    }

private:
    void put(int x, int y, int r, int g, int b) {
        if (x < 0 || y < 0 || x >= d_.w || y >= d_.h) return;
        uint8_t* q = px_ + (y * d_.w + x) * 4;
        q[0] = uint8_t(r); q[1] = uint8_t(g); q[2] = uint8_t(b);
    }
    void mono(int x, int y, int l) { put(x, y, int(tint_ >> 16 & 255) * l / 255, int(tint_ >> 8 & 255) * l / 255, int(tint_ & 255) * l / 255); }
    rmui::PanelDesc d_;
    uint32_t tint_ = 0xFFFFFF;
    uint8_t px_[kMaxPixels * 4];
};

// Deterministic demo manoeuvre: climb, turns, speed changes. No random numbers, so tests can compare images.
inline void demo_flight(rmui::clusters::Data& d, float t) {
    using rmui::sin_deg;
    float roll = 35 * sin_deg(t * 24), pitch = 6 * sin_deg(t * 31) + 3;
    float ias = 320 + 45 * sin_deg(t * 13), alt = 12400 + 700 * sin_deg(t * 11), hdg = rmui::wrap360(40 + 60 * sin_deg(t * 9));
    d.roll.set(roll); d.pitch.set(pitch); d.fpa.set(pitch - 3.5f + sin_deg(t * 40));
    d.ias.set(ias); d.ias_cmd.set(350); d.accel.set(45 * 13 * 0.01745f * rmui::cos_deg(t * 13));
    d.alt.set(alt); d.alt_cmd.set(12600); d.ralt.set(120 + 50 * sin_deg(t * 17));
    d.vs.set(700 * 11 * 0.01745f * rmui::cos_deg(t * 11) * 60 / 8);
    d.hdg.set(hdg); d.course.set(75); d.bearing.set(310); d.dev.set(1.3f * sin_deg(t * 15));
    d.slip.set(0.5f * sin_deg(t * 37)); d.sweep.set(58 * sin_deg(t * 90));
    d.rpm1.set(86 + 9 * sin_deg(t * 21)); d.rpm2.set(84 + 9 * sin_deg(t * 21 + 20)); d.torque.set(74 + 16 * sin_deg(t * 19));
    d.egt.set(640 + 110 * sin_deg(t * 14)); d.oil.set(5.1f + 0.8f * sin_deg(t * 25)); d.volts.set(28 + 0.4f * sin_deg(t * 50));
    d.fuel_l.set(740 - rmui::min(t, 600.0f)); d.fuel_r.set(690 - rmui::min(t, 600.0f)); d.g.set(1 + 0.8f * sin_deg(t * 24));
    d.vx.set(8 + 5 * sin_deg(t * 20)); d.vy.set(5 * sin_deg(t * 27)); d.ax.set(0.5f * rmui::cos_deg(t * 20)); d.ay.set(0.5f * rmui::cos_deg(t * 27));
    float spool = sin_deg(t * 21), flap = rmui::clamp(50 + 60 * sin_deg(t * 12), 0.0f, 100.0f);
    d.epr1.set(1.32f + 0.12f * spool); d.epr2.set(1.31f + 0.12f * sin_deg(t * 21 + 20)); d.epr_cmd.set(1.38f); d.epr_lim.set(1.491f);
    d.egt2.set(628 + 110 * sin_deg(t * 14 + 15)); d.n2_1.set(88.4f + 5 * spool); d.n2_2.set(88.1f + 5 * sin_deg(t * 21 + 20));
    d.ff1.set(2395 + 400 * spool); d.ff2.set(2381 + 400 * sin_deg(t * 21 + 20)); d.fob.set(10540 - t); d.flaps.set(flap); d.slats.set(rmui::min(100.0f, flap * 2));
    d.flap_text = flap < 1 ? "0" : flap < 26 ? "1+F" : flap < 38 ? "2" : flap < 60 ? "3" : "FULL"; d.flaps_full = flap > 95;
    d.oil_p1.set(156 + 12 * spool); d.oil_p2.set(155 + 12 * sin_deg(t * 21 + 20)); d.oil_t1.set(88 + 6 * sin_deg(t * 7)); d.oil_t2.set(87 + 6 * sin_deg(t * 7 + 30));
    d.vib1.set(0.8f + 0.5f * sin_deg(t * 33)); d.vib2.set(0.7f + 0.5f * sin_deg(t * 29)); d.hyd_a.set(3000 + 60 * sin_deg(t * 40)); d.hyd_b.set(2990 + 60 * sin_deg(t * 35));
    d.prop.set(2100 + 60 * sin_deg(t * 16)); d.glide.set(1.1f * sin_deg(t * 18)); d.fd_pitch.set(pitch + 3 * sin_deg(t * 27)); d.fd_roll.set(roll + 12 * sin_deg(t * 19));
    d.utc.set(64680 + t); d.local.set(39480 + t);
    d.man.set(27.4f + 2 * sin_deg(t * 17)); d.power1.set(75 + 8 * spool); d.power2.set(74 + 8 * sin_deg(t * 21 + 20)); d.tit.set(1438 + 40 * sin_deg(t * 9));
    rmui::Signal<rmui::Scalar>*cht[] = {&d.cht1, &d.cht2, &d.cht3, &d.cht4, &d.cht5, &d.cht6}, *gas[] = {&d.gas1, &d.gas2, &d.gas3, &d.gas4, &d.gas5, &d.gas6};
    static const float base[2][6] = {{352, 362, 366, 354, 385, 364}, {1352, 1290, 1385, 1345, 1288, 1330}};
    for (int i = 0; i < 6; ++i) { cht[i]->set(base[0][i] + 9 * sin_deg(t * 12 + float(i) * 40)); gas[i]->set(base[1][i] + 25 * sin_deg(t * 15 + float(i) * 55)); }
    d.prop2.set(2090 + 60 * sin_deg(t * 16 + 10)); d.torque2.set(73 + 16 * sin_deg(t * 19 + 12)); d.shp1.set(447 + 60 * spool); d.shp2.set(452 + 60 * sin_deg(t * 21 + 20));
    d.amps2.set(24 + 2 * sin_deg(t * 23)); d.range_nm.set(241 - t * 0.05f); d.sync.set(20 * sin_deg(t * 10));
    d.trq1.set(1074 + 90 * spool); d.trq2.set(1086 + 90 * sin_deg(t * 21 + 20)); d.pph1.set(330 + 25 * spool); d.pph2.set(310 + 25 * sin_deg(t * 21 + 20)); d.gal_used.set(37 + t * 0.03f); d.gal_left.set(122 - t * 0.03f);
    d.px.set(-6 + 8 * sin_deg(t * 10)); d.py.set(8 * sin_deg(t * 13));
}
