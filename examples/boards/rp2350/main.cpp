// RP2350 with two displays: ST7789 320x240 on SPI and SSD1306 128x64 on I2C. Wiring: README.md. Not yet run on a board.
//
//   core 0   main(): reads the sensors (here: simulated values), receives values over USB, prints measurements
//   core 1   draw(): owns both displays and draws 30 frames per second
//
// The cores share only `data`. Signal::set() on one core and reading on the other is safe without a lock.
#include <atomic>
#include <cstdio>

#include "pico/stdlib.h"
#include <rmui/rmui.hpp>
#include <rmui/ports/rp2350.hpp>

#include <rmui/clusters.hpp>        // ready-made gauges and pages
#include <rmui/clusters_link.hpp>   // values over USB

using namespace rmui;

static constexpr uint32_t kSpiHz = 62'500'000;       // highest write clock of the ST7789. Long wires: try 30'000'000 first

static clusters::Data data;                          // all values the displays show
static std::atomic<const DisplayBase*> running{nullptr};   // set by core 1 when the display works, read by core 0

static Options options(const Theme& theme, float viewing_mm) {
    Options o;
    o.theme = &theme;
    o.viewing_mm = viewing_mm;                       // distance between eye and display: the norm derives all sizes from it
    return o;
}

// ---- Core 1 ----------------------------------------------------------------------------------------
static void draw() {
    // `static`: these objects live as long as the program and do not burden the stack.
    static rp2350::SpiIo spi(spi0, {.sck = 18, .mosi = 19, .cs = 17, .dc = 20, .rst = 22, .te = 21}, kSpiHz);
    static auto tft = panels::st7789_320x240(spi, spi.bus(), true);      // true: TE is connected
    static rp2350::I2cIo i2c(i2c0, 4, 5);                                // SDA, SCL
    static auto oled = panels::ssd1306_128x64(i2c, i2c.bus());
    tft.begin();                                                         // reset and initialise, takes about half a second
    oled.begin();

    // <bytes of one strip buffer, bytes for the instruments>. Two strip buffers: one is drawn while the other is sent.
    static Display<320 * 2 * 16, 8192> main_display(tft, options(themes::Airliner, 300));   // 16 rows of 320 pixels, 2 bytes each
    static Display<128 * 8, 2048> small_display(oled, options(themes::MonoGreen, 300));     // the whole picture, 1 bit per pixel

    // Two ready-made gauges, one of them with other settings, and a horizon below.
    main_display.add(clusters::parts::ecam_n1_1, data).fit({0, 0, 160, 100});               // x, y, width, height
    main_display.add(clusters::parts::ecam_egt1, data).fit({160, 0, 160, 100}).range(0, 1200).warning(950).rolling(Roll::Snap);
    main_display.add(Attitude{data.pitch, data.roll}.slip(data.slip)).at({0, 104, 320, 136});
    clusters::mono.build(small_display.whole(), data);
    main_display.clock(rp2350::micros);                                  // switches the time measurement on

    DisplayGroup cockpit{main_display, small_display};
    if (!cockpit.begin()) return;                                        // a strip buffer is too small; core 0 reports it
    running.store(&main_display, std::memory_order_release);
    for (;;) cockpit.poll(rp2350::micros());                             // draws when a frame is due, otherwise returns at once
}

// ---- Core 0 ----------------------------------------------------------------------------------------

// PUT YOUR SENSORS HERE. A value that is not set for more than a second is shown as failed.
static void read_values(float t) {
    data.pitch.set(8 * sin_deg(t * 30));
    data.roll.set(35 * sin_deg(t * 20));
    data.slip.set(0.3f * sin_deg(t * 45));
    data.rpm1.set(80 + 15 * sin_deg(t * 25));
    data.egt.set(700 + 200 * sin_deg(t * 10));
}

int main() {
    uint32_t spi_hz = rp2350::tune_spi_clock(kSpiHz);   // has to come first, see the port
    stdio_init_all();
    clusters::define_alerts(data.alerts);               // before core 1 starts: the table must not grow while it is being read

    static Link<clusters::kLinkSize> link;              // lines like "egt=640 rpm1=88.5" from the serial monitor or the emulator
    clusters::connect(link, data);

    rp2350::run_on_core1(draw);                         // with a stack of 16 KB; the 2 KB of the SDK would overflow

    uint32_t heard = 0, printed = 0;                    // times in microseconds; heard = 0: nobody sends
    bool host = false;
    for (;;) {
        for (int c; (c = getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT;) if (link.feed(char(c))) heard = rp2350::micros() | 1;
        uint32_t now = rp2350::micros();
        if (heard && now - heard > 2'000'000) heard = 0;   // silence for two seconds: back to our own values
        if (!heard) read_values(float(now) * 1e-6f);       // time in seconds; jumps back after 71 minutes, fine for a simulation

        // Text sent before the PC has opened the port is lost, so wait for the connection.
        bool connected = stdio_usb_connected();
        const DisplayBase* d = running.load(std::memory_order_acquire);
        if (connected && now - printed > 2'000'000) {
            printed = now;
            if (!d) printf("display not running: still starting, or strip buffer too small\n");
            else {
                if (!host) { printf("SPI clock %lu Hz\n", (unsigned long)spi_hz); rp2350::print_report(*d); host = true; }
                rp2350::print_times(*d);
            }
        }
        if (!connected) host = false;
        sleep_ms(5);
    }
}
