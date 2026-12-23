// One instrument on a small monochrome OLED (SSD1306, 128 x 64, I2C). Needs very little memory.
#include <rmui.h>
#include <rmui_i2c.h>
using namespace rmui;

Signal<Volts> volts;

ino::I2cIo io(Wire);
auto panel = panels::ssd1306_128x64(io, io.bus());
Display<128 * 8, 1024, 1> display(panel);

void setup() {
    Options o;
    o.context = Context::Ground;
    o.theme = &themes::MonoWhite;
    o.viewing_mm = 250;
    display.options(o);
    panel.begin();
    display.add(LinearScale{volts}.horizontal().range(0, 20).warning(15).readout().named("VOLT").at(display.area()));
    display.begin();
}

void loop() {
    volts.set(float(analogRead(A0)) * 20 / 1023);      // voltage divider 4 : 1 at 5 V reference
    display.poll(ino::micros());
}
