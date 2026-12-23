// Several building blocks on one ST7789 (320 x 240): each one gets a position and a zoom, the rest follows.
#include <rmui.h>
using namespace rmui;

Signal<Percent> rpm;
Signal<Celsius> egt;
Signal<Scalar> oil;
Signal<Volts> volts;

ino::SpiIo io(SPI, {10, 9, 8});
auto panel = panels::st7789_320x240(io, io.bus(), false);
Display<320 * 2 * 8, 3072, 1> display(panel);

void setup() {
    Options o;
    o.viewing_mm = 200;
    display.options(o);
    panel.begin();
    display.add(Dial{rpm}.range(0, 100).caution(80).warning(90).readout().named("RPM")).place(0, 0);
    display.add(EngineDial{egt}.range(0, 1000).warning(850).named("EGT")).place(190, 0);
    display.add(StripGauge{oil}.range(0, 10).warning_below(2).readout(StripGauge::Value::Below).named("OIL")).place(200, 125);
    display.add(Readout{volts}.places(2).decimals(1).named("VOLT")).place(15, 180);
    if (!display.begin()) Serial.println("display buffer too small");
}

void loop() {
    float t = float(millis()) * 0.001f;
    rpm.set(50 + 45 * sin_deg(t * 30));
    egt.set(600 + 300 * sin_deg(t * 17));
    oil.set(5 + 4 * sin_deg(t * 11));
    volts.set(12.4f);
    display.poll(ino::micros());
}
