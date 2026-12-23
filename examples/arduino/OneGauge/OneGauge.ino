// One round gauge on a GC9A01 (240 x 240, round, SPI). Made to fit the Arduino UNO R4 (32 KB RAM).
// Wiring UNO R4: SCL/SCK = 13, SDA/MOSI = 11, CS = 10, DC = 9, RST = 8, potentiometer on A0.
// The UNO R4 works with 5 V: use a display module with level shifters, or add some.
#include <rmui.h>
using namespace rmui;

Signal<Percent> rpm;

ino::SpiIo io(SPI, {10, 9, 8});
auto panel = panels::gc9a01_240(io, io.bus(), false);

// 8 lines of 240 pixels with 2 bytes each, 1 KB for the instruments, one strip buffer instead of two.
Display<240 * 2 * 8, 1024, 1> display(panel);

void setup() {
    Options o;
    o.viewing_mm = 250;                 // eye to display; lettering and marks follow from it
    display.options(o);
    panel.begin();
    display.add(Dial{rpm}.range(0, 100).caution(80).warning(90).readout().named("RPM"));
    display.begin();
}

void loop() {
    rpm.set(float(analogRead(A0)) * 100 / 1023);
    display.poll(ino::micros());        // draws when a frame is due and sends only what changed
}
