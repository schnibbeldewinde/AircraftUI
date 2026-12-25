// From the layout to a project that builds: display, wiring, values and the library itself in one ZIP file.

// Driver of every entry of PANELS: name in rmui::panels, and whether the controller takes arguments like commands.
const DRIVERS = [["st7789_320x240"], ["st7789_240x240"], ["gc9a01_240"], ["ili9341_320x240"], ["ili9488_480x320"], ["ili9488_480x320"], ["co5300_466"], ["ssd1963_800x480"],
  ["ssd1306_128x64", 1], ["ssd1306_128x64", 1], ["ssd1309_128x64", 1], ["ssd1322_256x64"], ["ssd1327_128x128", 1]];
const BOARDS = {   // buses that the port of the library knows: indexes in BUSES
  arduino: ["Arduino UNO R4", [0, 4]], rp2350: ["RP2350, Raspberry Pi Pico 2", [0, 4]], esp32: ["ESP32-S3, ESP-IDF", [0, 1]], stm32: ["STM32, CubeMX", [0, 2, 3]],
};
function projectPlan() {
  const v = panelNow(), at = PANELS.findIndex(p => p.slice(1, 9).every((x, i) => Math.abs(x - v[i]) < .01)), [factory, oled] = DRIVERS[at] || [], fmtNo = v[4], bus = v[7];
  const mono = fmtNo === 5, gray = fmtNo === 3 || fmtNo === 4, row = mono ? v[0] / 8 : gray ? v[0] / 2 : v[0] * (fmtNo === 1 ? 3 : 2);
  const code = kitCode(), type = mine("signals").length || mine("flags").length || mine("ints").length ? "Design" : "clusters::Data";
  const names = new Set([...code.replace(/struct Design[\s\S]*?\n};/, "").matchAll(/\bv\.([A-Za-z]\w*(?:\[\d+\])?)/g)].map(m => m[1])), signals = new Set(), flags = new Set();
  sigIds.forEach((id, i) => { if (sigShown(i) && names.has(cid(id))) signals.add(i); });
  FLAG_CPP.forEach((id, i) => { if (flagShown(i) && names.has(cid(id))) flags.add(i); });
  state.kit.items.forEach((e, i) => { if (e.kind >= SINGLES && !e.hide) for (const q of readProps(i)) { if (q.type === T.Signal && q.v >= 0) signals.add(q.v); if (q.type === T.Flag && q.v >= 0) flags.add(q.v); } });
  const list = [...signals].sort((a, b) => a - b).map(i => ({ c: cid(sigIds[i]), name: sigLabel(i), lo: W.signal_limit(i, 0), hi: W.signal_limit(i, 1) }));
  const sw = [...flags].sort((a, b) => a - b).filter(i => !["yes", "no"].includes(FLAG_CPP[i])).map(i => ({ c: cid(FLAG_CPP[i]), name: flagLabel(i) }));
  return { v, at, factory, oled: oled || (mono && !factory), mono, gray, bus, code, type, signals: list, flags: sw, strip: n => mono ? v[0] * 8 : Math.ceil(row) * n, arena: n => Math.ceil(((W.stat(4) - W.stat(10)) * 1.2 + (W.stat(10) ? (mono ? v[0] * 8 : Math.ceil(row) * n) : 0) + 1024) / 1024) * 1024,   // one more strip for transparent black
     name: ((state.layout || "design").toLowerCase().replace(/[^a-z0-9]+/g, "_").replace(/^_+|_+$/g, "") || "design").replace(/^(\d)/, "d$1") };
}
const cNum = x => { const s = String(+(+x).toFixed(3)); return s.includes(".") ? s + "f" : s; };
function makePanel(p, io, bus) {   // C++ expression for the panel object
  if (p.factory) return `panels::${p.factory}(${io}, ${bus}${p.mono || p.gray ? "" : `, ${p.v[9] ? "true" : "false"}`})`;
  return p.mono ? `PagePanel(${io}, panel_desc(), init::ssd1306, PagePanel::Addressing::Window)` : p.gray ? `GrayPanel(${io}, panel_desc(), GrayPanel::Chip::Ssd1327)` : `MipiPanel(${io}, panel_desc(), init::st7789, 0x60)`;
}
const ownPanel = p => p.factory ? "" : `// Eigenes Display: Die Startwerte des Controllers (${p.mono ? "init::ssd1306" : p.gray ? "Chip::Ssd1327" : "init::st7789, 0x60"}) nach dem Datenblatt anpassen, siehe rmui/drivers.hpp.\n`;
function designFile(p, inc) {
  return `// Erzeugt mit dem rmui-Emulator. design.json öffnet dieses Design wieder im Baukasten.\n#pragma once\n#include ${inc("rmui.hpp")}\n#include ${inc("clusters.hpp")}\nusing namespace rmui;\n\n${setupCode()}\n\n${p.code}\n`;
}
function valueCode(p, sensors) {   // the place for the user's own code
  const w = Math.max(0, ...p.signals.map(q => q.c.length)), set = p.signals.map((q, k) => `    data.${q.c}.set(${`wave(t, ${cNum(q.lo)}, ${cNum(q.hi)}, ${11 + k * 5 % 37})`});${" ".repeat(w - q.c.length)}   // ${q.name}`);
  return `// Nur für den ersten Test: bewegt einen Wert zwischen zwei Grenzen.\n${p.signals.length ? "static float wave(float t, float lo, float hi, float speed) { return lo + (hi - lo) * (0.5f + 0.45f * sin_deg(t * speed)); }\n\n" : ""}// HIER deine Messwerte eintragen, zum Beispiel ${sensors}\n// Ein Wert, der länger als eine Sekunde nicht gesetzt wird, zeigt auf dem Display ein Fehlerkennzeichen.\nstatic void read_values(${p.signals.length ? "float t" : "float"}) {\n${set.join("\n")}${set.length ? "\n" : ""}${p.flags.map(q => `    // data.${q.c} = true;   // ${q.name}`).join("\n")}${p.flags.length ? "\n" : ""}}\n`;
}
const linkLines = (p, pad) => [...p.signals.map(q => `.add("${q.c}", data.${q.c})`), ...p.flags.filter(q => !q.c.includes("[")).map(q => `.add("${q.c}", data.${q.c})`)].map((t, i) => (i && i % 5 === 0 ? "\n" + pad : "") + t).join("");
const linkSize = p => Math.max(1, p.signals.length + p.flags.length);
const alertsCall = p => /v\.alerts/.test(p.code) || p.code.includes("clusters::") ? `${mine("alerts").length ? "design_alerts" : "clusters::define_alerts"}(data.alerts);` : null;
const keysCall = p => /baro/.test(p.code) ? "clusters::handle_keys(data);   // Baro-Tasten auswerten" : null;
const lines = (...a) => a.filter(x => x !== null && x !== undefined && x !== false).join("\n");
const MAKE = {
  arduino(p) {
    const i2c = p.bus === 4, inc = n => `"src/rmui/${n}"`, hz = Math.min(p.v[8], 24e6);
    const io = i2c ? "ino::I2cIo io(Wire);" : `ino::SpiIo io(SPI, {10, 9, 8${p.v[9] ? ", 7" : ""}}, ${hz}${p.oled ? ", true" : ""});   // CS, DC, RST${p.v[9] ? ", TE" : ""}; der Takt in Hz`;
    const main = lines(`// ${p.name}: Anzeige für ${BOARDS.arduino[0]}. Noch nicht auf einem Board erprobt.`, `// Anschluss: ${i2c ? "SDA, SCL" : `SCK = 13, MOSI = 11, CS = 10, DC = 9, RST = 8${p.v[9] ? ", TE = 7" : ""}. 5-V-Board: Display mit Pegelwandlern verwenden`}.`,
      "// Werte kommen auch über USB: im seriellen Monitor (115200 Baud, Zeilenende) zum Beispiel  " + (p.signals[0] ? `${p.signals[0].c}=${cNum(p.signals[0].hi / 2).replace("f", "")}` : "name=1"),
      `#include "src/rmui/ports/arduino${i2c ? "_i2c" : ""}.hpp"`, `#include "design.hpp"`, `#include "src/rmui/link.hpp"`, "", `${p.type} data;`, `Link<${linkSize(p)}> usb;`, "", io, ownPanel(p) + `auto panel = ${makePanel(p, "io", "io.bus()")};`,
      `Display<${p.strip(8)}, ${p.arena(8)}, 1> display(panel);   // Streifenpuffer, Platz für die Elemente, Zahl der Puffer`, "", valueCode(p, p.signals[0] ? `data.${p.signals[0].c}.set(analogRead(A0) * 0.1f);` : "data.egt.set(640);"),
      "void setup() {", "    Serial.begin(115200);", alertsCall(p) && "    " + alertsCall(p), linkLines(p, "") && `    usb${linkLines(p, "       ")};`, "    display.options(options());", "    panel.begin();", "    cluster(display.whole(), data);", `    if (!display.begin()) Serial.println("Streifenpuffer zu klein");`, "}", "",
      "void loop() {", "    static uint32_t heard = 0;", "    while (Serial.available()) if (usb.feed(char(Serial.read()))) heard = millis() | 1;", "    if (!heard || millis() - heard > 2000) { heard = 0; read_values(float(millis()) * 0.001f); }", keysCall(p) && "    " + keysCall(p), "    display.poll(uint32_t(::micros()));", "    // Touch: display.touch(x, y) mit der Stelle in Pixeln aufrufen.", "}", "");
    return { [`${p.name}/${p.name}.ino`]: main, [`${p.name}/design.hpp`]: designFile(p, inc), lib: t => /^src\//.test(t) ? `${p.name}/src/${t.slice(4)}` : /^include\/rmui\/ports\//.test(t) && !/arduino/.test(t) ? null : /^include\//.test(t) ? `${p.name}/src/${t.slice(8)}` : null,
      steps: `1. Den Ordner \`${p.name}\` in deinen Arduino-Sketchordner legen und \`${p.name}.ino\` öffnen. Die Bibliothek liegt darin unter \`src\`, es ist nichts zu installieren.\n2. Board „Arduino UNO R4“ wählen und hochladen.`, wires: i2c ? [["SDA", "SDA"], ["SCL", "SCL"]] : [["SCK", "13"], ["MOSI", "11"], ["CS", "10"], ["DC", "9"], ["RST", "8"], ...(p.v[9] ? [["TE", "7"]] : [])] };
  },
  rp2350(p) {   // the same structure as examples/boards/rp2350
    const i2c = p.bus === 4, inc = n => `<rmui/${n}>`, ex = p.signals[0], rows = p.mono ? "das ganze Bild, 1 bit je Pixel" : "16 Pixelzeilen";
    const main = `// ${p.name}: Anzeige für ${BOARDS.rp2350[0]}. Anschluss: README.md. Noch nicht auf einem Board erprobt.
//
//   Kern 0   main(): Messwerte lesen, Werte über USB empfangen, Meldungen ausgeben
//   Kern 1   draw(): besitzt das Display und zeichnet
//
// Beide Kerne teilen sich nur "data". set() auf dem einen und Lesen auf dem anderen Kern ist ohne Sperre sicher.
#include <atomic>
#include <cstdio>

#include "pico/stdlib.h"
#include <rmui/rmui.hpp>
#include <rmui/ports/rp2350.hpp>
#include <rmui/link.hpp>
#include "design.hpp"
${i2c ? "" : `
static constexpr uint32_t kSpiHz = ${Math.round(p.v[8])};   // Bildstörungen bei langen Kabeln: kleiner wählen, zum Beispiel ${Math.round(p.v[8] / 2)}
`}
static ${p.type} data;   // alle Werte, die das Display zeigt
static std::atomic<const DisplayBase*> running{nullptr};   // setzt Kern 1, sobald das Display läuft

// ---- Kern 1 ----------------------------------------------------------------------------
static void draw() {
    // "static": Diese Objekte leben so lange wie das Programm und belasten den Stapel nicht.
${i2c ? "    static rp2350::I2cIo io(i2c0, 4, 5);   // SDA, SCL; manche Module brauchen als vierten Wert die Adresse 0x3D"
  : `    static rp2350::SpiIo io(spi0, {.sck = 18, .mosi = 19, .cs = 17, .dc = 20, .rst = 22${p.v[9] ? ", .te = 21" : ""}}, kSpiHz);`}
${!i2c && p.oled ? "    io.args_as_command = true;   // dieser Controller nimmt Argumente als Befehle an\n" : ""}${p.factory ? "" : "    " + ownPanel(p)}    static auto panel = ${makePanel(p, "io", "io.bus()")};
    panel.begin();   // Reset und Startwerte, dauert bis zu einer halben Sekunde

    // <Bytes je Streifenpuffer (${rows}), Bytes für die Elemente>. Ein Puffer wird gezeichnet, der andere gesendet.
    static Display<${p.strip(16)}, ${p.arena(16)}> display(panel, options());
    cluster(display.whole(), data);   // das Design aus design.hpp
    display.clock(rp2350::micros);    // Zeitmessung einschalten
    if (!display.begin()) return;     // Streifenpuffer zu klein; Kern 0 meldet es
    running.store(&display, std::memory_order_release);
    for (;;) display.poll(rp2350::micros());   // zeichnet, wenn ein Bild fällig ist. Touch: hier display.touch(x, y) aufrufen
}

// ---- Kern 0 ----------------------------------------------------------------------------

${valueCode(p, ex ? `data.${ex.c}.set(messwert);` : "data.egt.set(640);")}
int main() {
${i2c ? "" : "    uint32_t spi_hz = rp2350::tune_spi_clock(kSpiHz);   // muss zuerst kommen: stellt den Systemtakt passend zum Display ein\n"}    stdio_init_all();
${alertsCall(p) ? `    ${alertsCall(p)}   // vor dem Start von Kern 1\n` : ""}
    static Link<${linkSize(p)}> usb;   // Werte über USB als Textzeile, zum Beispiel "${ex ? ex.c : "name"}=${ex ? cNum(ex.hi / 2).replace("f", "") : 1}"
${linkLines(p, "") ? `    usb${linkLines(p, "       ")};\n` : ""}
    rp2350::run_on_core1(draw);   // mit 16 KB Stapel; die 2 KB des SDK würden überlaufen

    uint32_t heard = 0, printed = 0;   // Zeiten in Mikrosekunden; heard = 0: niemand sendet
    bool host = false;
    for (;;) {
        for (int c; (c = getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT;) if (usb.feed(char(c))) heard = rp2350::micros() | 1;
        uint32_t now = rp2350::micros();
        if (heard && now - heard > 2000000) heard = 0;   // zwei Sekunden Stille: wieder eigene Werte
        if (!heard) read_values(float(now) * 1e-6f);     // Zeit in Sekunden
${keysCall(p) ? `        ${keysCall(p)}\n` : ""}
        // Alle zwei Sekunden Messwerte der Anzeige, sobald ein PC den Anschluss geöffnet hat.
        bool connected = stdio_usb_connected();
        const DisplayBase* d = running.load(std::memory_order_acquire);
        if (connected && now - printed > 2000000) {
            printed = now;
            if (!d) printf("Display laeuft nicht: Start noch nicht fertig oder Streifenpuffer zu klein\\n");
            else {
                if (!host) { ${i2c ? "" : `printf("SPI-Takt %lu Hz\\n", (unsigned long)spi_hz); `}rp2350::print_report(*d); host = true; }   // Abweichungen von den Normen
                rp2350::print_times(*d);
            }
        }
        if (!connected) host = false;
        sleep_ms(10);
    }
}
`;
    const cmake = `# Bauen:  cmake -B build ; cmake --build build      (PICO_SDK_PATH muss auf das Pico SDK 2.x zeigen)
cmake_minimum_required(VERSION 3.20)

# Ohne Angabe baut das SDK für den alten RP2040. "pico2" passt für alle Boards mit RP2350A.
if(NOT DEFINED PICO_BOARD AND NOT DEFINED ENV{PICO_BOARD})
    set(PICO_BOARD pico2)
endif()
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)   # muss vor project() stehen
project(${p.name} C CXX ASM)
set(CMAKE_CXX_STANDARD 20)
pico_sdk_init()

add_subdirectory(rmui)                # die Anzeigebibliothek
add_executable(${p.name} main.cpp)
target_link_libraries(${p.name} rmui pico_stdlib pico_multicore hardware_spi hardware_i2c hardware_dma hardware_clocks)
pico_enable_stdio_usb(${p.name} 1)    # serielle Schnittstelle über die USB-Buchse
pico_enable_stdio_uart(${p.name} 0)   # GPIO 0 und 1 bleiben frei
pico_add_extra_outputs(${p.name})     # erzeugt ${p.name}.uf2
`;
    return { "main.cpp": main, "design.hpp": designFile(p, inc), "CMakeLists.txt": cmake, lib: t => "rmui/" + t, steps: "1. Das Pico SDK 2.x installieren, `PICO_SDK_PATH` setzen.\n2. `cmake -B build` und `cmake --build build`. Vorgabe ist `pico2`, also der RP2350A.\n3. Das Board mit gedrückter BOOTSEL-Taste anstecken und `build/" + p.name + ".uf2` darauf kopieren.\n4. Im seriellen Monitor erscheinen alle zwei Sekunden Bildzeit und Buszeit.", wires: i2c ? [["SDA", "GPIO 4"], ["SCL", "GPIO 5"]] : [["SCK", "GPIO 18"], ["MOSI", "GPIO 19"], ["CS", "GPIO 17"], ["DC", "GPIO 20"], ["RST", "GPIO 22"], ...(p.v[9] ? [["TE", "GPIO 21"]] : [])] };
  },
  esp32(p) {
    const quad = p.bus === 1, inc = n => `<rmui/${n}>`, strip = p.strip(16);
    const main = lines(`// ${p.name}: Anzeige für ${BOARDS.esp32[0]} 5.x. Eine Aufgabe auf Kern 1 zeichnet. Noch nicht auf einem Board erprobt.`, "#include <cstdio>", "", `#include "driver/spi_master.h"`, `#include "esp_lcd_panel_io.h"`, "#include <rmui/rmui.hpp>", "#include <rmui/ports/esp32.hpp>", `#include "design.hpp"`, "",
      `static ${p.type} data;`, quad ? "static constexpr int kSck = 12, kD0 = 11, kD1 = 13, kD2 = 14, kD3 = 15, kCs = 10, kRst = 8, kTe = 7;" : `static constexpr int kSck = 12, kMosi = 11, kCs = 10, kDc = 9, kRst = 8, kTe = ${p.v[9] ? 7 : -1};`, `static constexpr uint32_t kHz = ${Math.round(p.v[8])};`, "",
      "static esp_lcd_panel_io_handle_t open_spi() {", "    spi_bus_config_t bus = {};", quad ? "    bus.sclk_io_num = kSck; bus.mosi_io_num = kD0; bus.miso_io_num = kD1; bus.quadwp_io_num = kD2; bus.quadhd_io_num = kD3;" : "    bus.mosi_io_num = kMosi; bus.sclk_io_num = kSck;\n    bus.miso_io_num = bus.quadwp_io_num = bus.quadhd_io_num = -1;", `    bus.max_transfer_sz = ${strip};          // ein Streifen`, "    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));", "    esp_lcd_panel_io_spi_config_t io = {};", `    io.cs_gpio_num = gpio_num_t(kCs); io.dc_gpio_num = gpio_num_t(${quad ? "-1" : "kDc"});`, "    io.pclk_hz = kHz; io.trans_queue_depth = 2;", quad ? "    io.lcd_cmd_bits = 32; io.lcd_param_bits = 8;\n    io.flags.quad_mode = 1;" : "    io.lcd_cmd_bits = io.lcd_param_bits = 8;", "    esp_lcd_panel_io_handle_t h = nullptr;", "    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io, &h));", "    return h;", "}", "",
      "static void draw(void*) {", `    static esp32::LcdIo io(open_spi(), kRst, kTe${quad ? ", esp32::LcdIo::Framing::Qspi" : ""});`, ownPanel(p).replace(/^/, p.factory ? "" : "    ") + `    static auto panel = ${makePanel(p, "io", `{BusKind::${quad ? "Qspi" : "Spi"}, kHz}`)};`, `    static Display<${strip}, ${p.arena(16)}> display(panel, options());`, "    panel.begin();", "    cluster(display.whole(), data);", "    display.begin();", "    for (;;) {", "        display.poll(esp32::micros());   // Touch: display.touch(x, y)", keysCall(p) && "        " + keysCall(p), "        vTaskDelay(1);", "    }", "}", "", valueCode(p, p.signals[0] ? `data.${p.signals[0].c}.set(messwert);` : "data.egt.set(640);"),
      `extern "C" void app_main() {`, alertsCall(p) && "    " + alertsCall(p), `    xTaskCreatePinnedToCore(draw, "draw", 16384, nullptr, 5, nullptr, 1);   // 16 KB Stapel`, "    for (;;) {", "        read_values(float(esp32::micros()) * 1e-6f);", "        vTaskDelay(pdMS_TO_TICKS(20));", "    }", "}", "");
    return { "main/main.cpp": main, "main/design.hpp": designFile(p, inc), "main/CMakeLists.txt": "idf_component_register(SRCS main.cpp INCLUDE_DIRS . REQUIRES rmui esp_lcd driver esp_timer)\n", "CMakeLists.txt": `# idf.py set-target esp32s3 ; idf.py build flash monitor\ncmake_minimum_required(VERSION 3.16)\nset(EXTRA_COMPONENT_DIRS rmui)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nproject(${p.name})\n`,
      lib: t => "rmui/" + t, steps: "1. ESP-IDF 5.x installieren und die Umgebung öffnen.\n2. `idf.py set-target esp32s3`, dann `idf.py build flash monitor`.", wires: quad ? [["SCK", "GPIO 12"], ["D0", "GPIO 11"], ["D1", "GPIO 13"], ["D2", "GPIO 14"], ["D3", "GPIO 15"], ["CS", "GPIO 10"], ["RST", "GPIO 8"], ["TE", "GPIO 7"]] : [["SCK", "GPIO 12"], ["MOSI", "GPIO 11"], ["CS", "GPIO 10"], ["DC", "GPIO 9"], ["RST", "GPIO 8"], ...(p.v[9] ? [["TE", "GPIO 7"]] : [])] };
  },
  stm32(p) {
    const fmc = p.bus !== 0, inc = n => `<rmui/${n}>`, word = p.bus === 2 ? "uint8_t" : "uint16_t";
    const io = fmc ? `    static stm32::FmcIo<${word}> io(0x60000000, 0x60020000, {lcd_port, 1 << 6}, {lcd_port, 1 << 7});   // Adressen für Befehl und Daten: D/C an ${p.bus === 2 ? "A17" : "A16"}; RST, TE` : `    static stm32::SpiIo io(&hspi1, {{lcd_port, 1 << 4}, {lcd_port, 1 << 5}, {lcd_port, 1 << 6}, {${p.v[9] ? "lcd_port, 1 << 7" : ""}}}${p.oled ? ", true" : ""});   // CS, DC, RST, TE`;
    const main = lines(`// ${p.name}: Anzeige für STM32-Projekte aus CubeMX. Noch nicht in einem Cube-Projekt gebaut und nicht auf einem Board erprobt.`, "#ifndef RMUI_STUBS", `#include "main.h"        // von CubeMX`, "#endif", `#include "rmui_app.h"`, "#include <rmui/rmui.hpp>", "#include <rmui/ports/stm32.hpp>", `#include "design.hpp"`, "", fmc ? null : "extern SPI_HandleTypeDef hspi1;", `extern GPIO_TypeDef* const lcd_port;             // Port mit ${fmc ? "RST, TE" : "CS, DC, RST, TE"}: in main.c festlegen`, "", `static ${p.type} data;`, "static DisplayBase* display_ = nullptr;", "", valueCode(p, p.signals[0] ? `data.${p.signals[0].c}.set(messwert);` : "data.egt.set(640);"),
      `extern "C" void rmui_setup(void) {`, io, ownPanel(p).replace(/^/, p.factory ? "" : "    ") + `    static auto panel = ${makePanel(p, "io", `{BusKind::${BUS_CPP[p.bus]}, ${Math.round(p.v[8])}}`)};`, `    static Display<${p.strip(16)}, ${p.arena(16)}> display(panel, options());`, "    stm32::start_clock();", "    panel.begin();", alertsCall(p) && "    " + alertsCall(p), "    cluster(display.whole(), data);", "    display.begin();", "    display_ = &display;", "}", "",
      `extern "C" void rmui_loop(void) {`, "    read_values(float(HAL_GetTick()) * 0.001f);", keysCall(p) && "    " + keysCall(p), "    display_->poll(stm32::micros());   // Touch: display_->touch(x, y)", "}", "");
    return { "rmui_app.cpp": main, "rmui_app.h": `#pragma once\n#ifdef __cplusplus\nextern "C" {\n#endif\nvoid rmui_setup(void);   /* nach allen MX_..._Init() */\nvoid rmui_loop(void);    /* in while (1) */\n#ifdef __cplusplus\n}\n#endif\n`, "design.hpp": designFile(p, inc), lib: t => "rmui/" + t,
      steps: `1. In CubeMX ${fmc ? "FMC/FSMC als LCD-Interface mit " + (p.bus === 2 ? 8 : 16) + " bit" : "SPI1 (nur senden, 8 bit, Modus 0, DMA für TX, Interrupts an)"} und die Steuerleitungen einrichten.\n2. \`rmui_app.*\`, \`design.hpp\` und alle Dateien aus \`rmui/src\` in das Projekt aufnehmen, \`rmui/include\` als Suchpfad angeben, C++17 einstellen. Im Linker-Skript \`_Min_Stack_Size\` auf mindestens \`0x4000\` setzen: Das Zeichnen braucht 4 bis 8 KB Stapel.\n3. In \`main.c\` außerhalb von \`main()\`: \`GPIO_TypeDef* const lcd_port = GPIOA;\`. Nach den \`MX_..._Init()\`: \`rmui_setup();\`, in der Schleife: \`rmui_loop();\``,
      wires: fmc ? [["D0…D" + (p.bus === 2 ? 7 : 15), "FMC-Daten"], ["RS (D/C)", p.bus === 2 ? "FMC A17" : "FMC A16"], ["RST", "Px6"], ["TE", "Px7"]] : [["SCK, MOSI", "SPI1"], ["CS", "Px4"], ["DC", "Px5"], ["RST", "Px6"], ...(p.v[9] ? [["TE", "Px7"]] : [])] };
  },
};
function projectFiles(board) {
  const p = projectPlan(), { lib, steps, wires, ...files } = MAKE[board](p);
  const at = board === "arduino" ? p.name + "/" : "", panel = PANELS[p.at]?.[0] || `${p.v[0]}×${p.v[1]}, eigenes Display`;
  files[at + "design.json"] = readBack();
  files[at + "README.md"] = `# ${p.name}\n\nAnzeige für ${BOARDS[board][0]}, Display ${panel} an ${BUSES[p.bus]}. Erzeugt mit dem rmui-Emulator.\n\n## Bauen\n\n${steps}\n\n## Anschluss\n\n| Display | Board |\n| --- | --- |\n${wires.map(([a, b]) => `| ${a} | ${b} |`).join("\n")}\n\nVersorgung und Pegel nach dem Datenblatt des Displays.\n\n## Eigene Werte\n\nIn der Funktion \`read_values()\` stehen alle Werte, die dieses Design zeigt. Sie bewegen sich dort zum Test von selbst; ersetze sie durch deine Messungen.\n\n${p.signals.length ? `| Wert | Bedeutung | Bereich |\n| --- | --- | --- |\n${p.signals.map(q => `| \`data.${q.c}\` | ${q.name} | ${cNum(q.lo).replace("f", "")} … ${cNum(q.hi).replace("f", "")} |`).join("\n")}\n` : "Dieses Design zeigt keine Messwerte.\n"}${p.flags.length ? `\nSchalter: ${p.flags.map(q => `\`data.${q.c}\` (${q.name})`).join(", ")}.\n` : ""}\n## Ändern\n\n\`design.json\` im Emulator unter „Baukasten“ öffnen, ändern und das Projekt neu exportieren. Nur \`design.hpp\` muss dann ersetzt werden, solange keine neuen Werte dazukommen.\n\n**Noch nicht auf echter Hardware erprobt.** Geprüft ist das Übersetzen gegen Ersatz-Header.\n`;
  return { files, lib, plan: p };
}
// ZIP without compression.
const CRC = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xEDB88320 ^ n >>> 1 : n >>> 1; return n >>> 0; });
function zip(files) {
  const enc = new TextEncoder(), out = [], dir = [];
  let at = 0;
  for (const [name, text] of Object.entries(files)) {
    const n = enc.encode(name), d = enc.encode(text);
    let c = ~0; for (const b of d) c = CRC[(c ^ b) & 255] ^ c >>> 8;
    const head = new DataView(new ArrayBuffer(26));   // the fields shared by both headers
    [[0, 20], [2, 0x0800], [4, 0], [6, 0], [8, 0x5A21]].forEach(([o, v]) => head.setUint16(o, v, true));
    head.setUint32(10, ~c >>> 0, true); head.setUint32(14, d.length, true); head.setUint32(18, d.length, true); head.setUint16(22, n.length, true); head.setUint16(24, 0, true);
    const h = new Uint8Array(head.buffer), rest = new DataView(new ArrayBuffer(14)); rest.setUint32(10, at, true);
    dir.push(Uint8Array.of(0x50, 0x4B, 1, 2, 20, 0), h, new Uint8Array(rest.buffer), n);
    out.push(Uint8Array.of(0x50, 0x4B, 3, 4), h, n, d);
    at += 30 + n.length + d.length;
  }
  const size = dir.reduce((s, x) => s + x.length, 0), end = new DataView(new ArrayBuffer(22)), count = Object.keys(files).length;
  end.setUint32(0, 0x06054B50, true); end.setUint16(8, count, true); end.setUint16(10, count, true); end.setUint32(12, size, true); end.setUint32(16, at, true);
  return new Blob([...out, ...dir, new Uint8Array(end.buffer)], { type: "application/zip" });
}
async function library() {   // the sources of rmui, packed into the page by tools/build.py
  const b = Uint8Array.from(atob(LIB_B64), c => c.charCodeAt(0));
  return JSON.parse(await new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream("deflate"))).text());
}
async function saveProject(board, button) {
  const old = button.textContent; button.disabled = true;
  try {
    slot(0); W.render(clock);
    const { files, lib, plan } = projectFiles(board);
    for (const [path, text] of Object.entries(await library())) { const to = lib(path); if (to) files[to] = text; }
    const a = el("a", { href: URL.createObjectURL(zip(files)), download: `${plan.name}_${board}.zip` });
    a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 10000);
    button.textContent = "Gespeichert";
  } catch (e) { button.textContent = "Fehler: " + e.message; }
  setTimeout(() => { button.textContent = old; button.disabled = false; }, 2000);
}
function projectTab() {
  const bus = W.panel_get(7), can = Object.keys(BOARDS).filter(b => BOARDS[b][1].includes(bus));
  if (!can.includes(state.board)) state.board = can[0];
  if (!state.kit.items.some(e => !e.hide)) return [el("h2", {}, "Fertiges Projekt"), el("p", { class: "hint" }, "Das Display ist noch leer.")];
  if (!can.length) return [el("h2", {}, "Fertiges Projekt"), el("p", { class: "hint" }, `Für ${BUSES[bus]} gibt es keinen fertigen Anschluss. Unter „Display“ einen anderen Bus wählen.`)];
  const p = projectPlan(), main = projectFiles(state.board).files, name = Object.keys(main).find(n => /main\.cpp|\.ino|rmui_app\.cpp/.test(n));
  const need = p.strip(8) + p.arena(8) + 6000, tight = state.board === "arduino" && need > 26000;
  return [el("h2", {}, "Fertiges Projekt"), el("p", { class: "hint" }, "Eine ZIP-Datei mit Design, Hauptprogramm, Anschlussplan und der ganzen Bibliothek. Entpacken, bauen, hochladen."),
    row("Board", (() => { const s = el("select", { onchange: e => { state.board = e.target.value; renderPanel(); } }, ...Object.entries(BOARDS).map(([k, [t, b]]) => el("option", { value: k, disabled: !b.includes(bus) }, t + (b.includes(bus) ? "" : `, nicht mit ${BUSES[bus]}`)))); s.value = state.board; return s; })()),
    el("div", { class: "btns" }, el("button", { class: "main", onclick: e => saveProject(state.board, e.target) }, "Projekt speichern")),
    el("p", { class: "hint" }, `${p.signals.length} Werte und ${p.flags.length} Schalter liefert dein Programm. ` + (tight ? `Achtung: Dieses Design braucht etwa ${fmt(need / 1024)} KB Arbeitsspeicher, der UNO R4 hat 32 KB. ` : "") + (p.factory ? "" : "Für dieses eigene Display musst du die Startwerte des Controllers prüfen.")),
    el("details", { class: "prop" }, el("summary", {}, "Hauptprogramm ansehen"), el("pre", {}, main[name]))];
}
boot().catch(e => { $("#screens").textContent = "Der Emulator konnte nicht starten: " + e.message; });
