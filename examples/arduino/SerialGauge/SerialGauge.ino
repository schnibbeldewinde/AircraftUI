// Engine gauge on an ST7789 (320 x 240, SPI) with values from the USB serial port. Fits the Arduino UNO R4.
// Type into the serial monitor (115200 baud, line ending "New Line"):   egt=640 gear=1
// The emulator can send its values as well: tab "Daten", "Echtes Board".
// Wiring UNO R4: SCK = 13, MOSI = 11, CS = 10, DC = 9, RST = 8. 5 V board: use a module with level shifters.
#include <rmui.h>
#include <rmui/link.hpp>
using namespace rmui;

Signal<Celsius> egt;
bool gear = false;
Link<2> serial_link;

ino::SpiIo io(SPI, {10, 9, 8});
auto panel = panels::st7789_320x240(io, io.bus(), false);
Display<320 * 2 * 8, 2560, 1> display(panel);

void setup() {
    Serial.begin(115200);
    serial_link.add("egt", egt).add("gear", gear);
    Options o;
    o.viewing_mm = 300;
    o.theme = &themes::Airliner;
    display.options(o);
    panel.begin();
    display.add(EngineDial{egt}.range(0, 1000).caution(800).warning(900).named("EGT")).fit({0, 0, 320, 192}).rolling(Roll::Snap);
    display.add(TileSymbol{"GEAR DOWN", Role::Normal, gear}).at({70, 200, 180, 36});
    display.begin();
}

void loop() {
    while (Serial.available()) serial_link.feed(char(Serial.read()));
    display.poll(ino::micros());        // after one second without a new line the gauge shows its failure flag
}
