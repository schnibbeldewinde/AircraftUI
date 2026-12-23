"""Build everything that runs on this PC. usage: build.py [ppm] [test] [collide] [wasm] [kitcode] [projects] [arm] [arduino] [docs]   (default: all but docs)

Needs only the project-local compiler:  python -m venv .tools/venv ; .tools/venv/Scripts/pip install ziglang pillow
"""
import base64, glob, json, os, re, shutil, subprocess, sys, zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
CXX = [sys.executable, "-m", "ziglang", "c++"]
# No contraction to fused multiply-add: every platform has to compute the same pixels.
FLAGS = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Wno-unused-private-field", "-fno-exceptions", "-fno-rtti", "-ffp-contract=off", "-Irmui/include"]
CORE = sorted(glob.glob("rmui/src/*.cpp"))
os.makedirs("build/img", exist_ok=True)
os.makedirs("dist", exist_ok=True)


def run(cmd):
    print(">", " ".join(str(c) for c in cmd[-3:]), flush=True)
    if cmd[0].startswith("build/"):
        cmd = [os.path.abspath(cmd[0]), *cmd[1:]]
    r = subprocess.run(cmd)
    if r.returncode:
        sys.exit(r.returncode)


def collide():
    run(CXX + FLAGS + ["-DRMUI_TRACE_NUMBERS", "tests/collide.cpp", *CORE, "-o", "build/collide.exe"])
    run(["build/collide.exe"])


def ppm():
    run(CXX + FLAGS + ["tests/ppm.cpp", *CORE, "-o", "build/ppm.exe"])
    run(["build/ppm.exe", "build/img"])


def docs():
    """Refresh the pictures in docs/images and the reference docs/PARTS.md. Not part of the default run: commit them only when they changed on purpose."""
    from PIL import Image
    ppm()
    os.makedirs("docs/images", exist_ok=True)
    for f in sorted(glob.glob("build/img/*.ppm")):
        im = Image.open(f)
        if im.height <= 64:
            im = im.resize((im.width * 3, im.height * 3), 0)
        im.save(f"docs/images/{os.path.basename(f)[:-4]}.png", optimize=True)
    parts_sheet()
    run(CXX + FLAGS + ["tests/partsdoc.cpp", *CORE, "-o", "build/partsdoc.exe"])
    text = subprocess.run([os.path.abspath("build/partsdoc.exe")], capture_output=True, check=True).stdout.decode("utf-8")
    open("docs/PARTS.md", "w", encoding="utf-8", newline="\n").write(text.replace("\r\n", "\n"))


def parts_sheet():
    """One picture with every single airliner instrument and its name."""
    from PIL import Image, ImageDraw
    os.makedirs("build/parts", exist_ok=True)
    run(["build/ppm.exe", "build/parts", "3", "0", "parts"])
    src = open("rmui/include/rmui/clusters_parts.hpp", encoding="utf-8").read()
    names = re.findall(r"\w+", re.search(r"static const Block<Data> e\[\] = \{(.*?)\};", src, re.S)[1])
    width, x, y, row = 1400, 6, 6, 0
    sheet = Image.new("RGB", (width, 4000), (52, 56, 58))
    draw = ImageDraw.Draw(sheet)
    for name in names:
        im = Image.open(f"build/parts/{name}.ppm")
        w = max(im.width, int(draw.textlength(name))) + 8
        if x + w > width:
            x, y, row = 6, y + row, 0
        draw.text((x, y), name, fill=(240, 220, 140))
        sheet.paste(im, (x, y + 13))
        x, row = x + w, max(row, im.height + 21)
    sheet.crop((0, 0, width, y + row)).save("docs/images/parts.png", optimize=True)


def test():
    run(CXX + FLAGS + ["-fsanitize=undefined", "tests/tests.cpp", *CORE, "-o", "build/tests.exe"])
    run(["build/tests.exe"])
    run(CXX + FLAGS + ["-fsanitize=undefined", "tests/drivers.cpp", *CORE, "-o", "build/drivers.exe"])
    run(["build/drivers.exe"])


def wasm():
    run(CXX + FLAGS + ["-target", "wasm32-wasi", "-mexec-model=reactor", "-s", "-Wl,--export-dynamic", "-Wl,-z,stack-size=65536",
                       "emulator/wasm/bridge.cpp", *CORE, "-o", "build/rmui.wasm"])
    data = open("build/rmui.wasm", "rb").read()
    src = "".join(open(f"rmui/include/rmui/{n}.hpp", encoding="utf-8").read() for n in ("clusters", "clusters_airliner"))
    snippets = {m[1]: m[2].strip() for m in re.finditer(r"//\[(\w+)\]\n(.*?)//\[/\1\]", src, re.S)}
    html = open("emulator/web/index.html", encoding="utf-8").read()
    css = open("emulator/web/style.css", encoding="utf-8").read()
    js = "".join(open(f"emulator/web/{n}.js", encoding="utf-8").read() for n in ("app", "design", "project"))
    # The library itself travels in the page, so that the emulator can save projects that build on their own.
    lib = {f.replace("\\", "/")[len("rmui/"):]: open(f, encoding="utf-8").read() for f in ["rmui/CMakeLists.txt", *sorted(CORE), *sorted(glob.glob("rmui/include/**/*.hpp", recursive=True))]}
    html = html.replace("/*STYLE*/", css)
    html = html.replace("/*WASM*/", base64.b64encode(data).decode())
    html = html.replace("/*LIB*/", base64.b64encode(zlib.compress(json.dumps(lib).encode(), 9)).decode())
    html = html.replace("/*SNIPPETS*/", json.dumps(snippets).replace("</", "<\\/"))
    html = html.replace("/*APP*/", js)
    open("dist/emulator.html", "w", encoding="utf-8", newline="\n").write(html)
    print(f"dist/emulator.html  {len(html) // 1024} KiB, core {len(data) // 1024} KiB")


def kitcode():
    """The C++ code of the construction kit has to draw the same picture as the emulator. Needs Node.js."""
    node = shutil.which("node")
    if not node:
        print("kitcode: no Node.js found, skipped")
        return
    with open("build/kitcode.cpp", "w", encoding="utf-8", newline="\n") as f:
        if subprocess.run([node, "tests/kitcode.js", "dist/emulator.html"], stdout=f).returncode:
            sys.exit("kitcode: the emulator failed")
    run(CXX + [x for x in FLAGS if x != "-O2"] + ["-O1", "build/kitcode.cpp", *CORE, "-o", "build/kitcode.exe"])
    run(["build/kitcode.exe"])


def projects():
    """Compile the projects that the emulator exported (step kitcode) against the stand-in SDK headers."""
    gcc = glob.glob("C:/ST/STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools-for-stm32*/tools/bin/arm-none-eabi-g++.exe")
    dirs = sorted(glob.glob("build/projects/*/"))
    if not gcc or not dirs:
        print("projects: no arm-none-eabi-g++ or no exported projects, skipped")
        return
    flags = "-mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16 -Os -fno-rtti -fno-exceptions -Wall -Wextra -Wno-missing-field-initializers -Wno-unused-function".split()
    for d in dirs:
        board = os.path.basename(d[:-1]).split("_")[0]
        if board == "arduino":
            ino = glob.glob(f"{d}/*/*.ino")[0]
            home = glob.glob(f"build/projects/arduino_0/*/")[0]      # only the first project carries the library
            if not os.path.exists(os.path.dirname(ino) + "/src"):
                shutil.copytree(home + "/src", os.path.dirname(ino) + "/src")
            cmd = ["-std=gnu++17", "-Itests/stubs/arduino", "-x", "c++", "-include", "Arduino.h", "-c", ino]
        else:
            main = (glob.glob(f"{d}/**/main.cpp", recursive=True) + glob.glob(f"{d}/rmui_app.cpp"))[0]
            cmd = ["-std=c++20", "-Itests/stubs", f"-Ibuild/projects/{board}_0/rmui/include", "-include", f"tests/stubs/sdk_{board}.h", "-c", main]
        if subprocess.run([gcc[-1], *flags, *cmd, "-o", "build/project.o"]).returncode:
            sys.exit(f"exported project does not compile: {d}")
    print(f"projects: {len(dirs)} exported projects compile")


def arm():
    """Cross-compile for the Cortex-M33 (RP2350, STM32U5/H5) and M7 to check portability and size."""
    gcc = glob.glob("C:/ST/STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools-for-stm32*/tools/bin/arm-none-eabi-g++.exe")
    if not gcc:
        print("arm: no arm-none-eabi-g++ found, skipped")
        return
    for name, cpu in {"m33": ["-mcpu=cortex-m33", "-mfpu=fpv5-sp-d16"], "m7": ["-mcpu=cortex-m7", "-mfpu=fpv5-d16"]}.items():
        objs = []
        for f in CORE:
            o = f"build/{name}_{os.path.basename(f)}.o"
            run([gcc[-1], *[x for x in FLAGS if x != "-Wno-unused-private-field"], *cpu, "-mthumb", "-mfloat-abi=hard", "-ffunction-sections", "-Wdouble-promotion", "-c", f, "-o", o])
            objs.append(o)
        subprocess.run([gcc[-1].replace("g++", "size"), "-t", *objs])
    for port in ["RP2350", "ESP32", "STM32"]:   # against stand-in SDK headers
        run([gcc[-1], *[x for x in FLAGS if x != "-Wno-unused-private-field"], "-mcpu=cortex-m33", "-mthumb", "-Itests/stubs", f"-DPORT_{port}", "-c", "tests/ports.cpp", "-o", f"build/port_{port}.o"])
        for main in glob.glob(f"examples/boards/{port.lower()}/**/*.cpp", recursive=True):
            run([gcc[-1], *[x for x in FLAGS if x not in ("-Wno-unused-private-field", "-std=c++17")], "-std=c++20", "-Wno-missing-field-initializers", "-mcpu=cortex-m33", "-mthumb", "-Itests/stubs",
                 "-include", f"tests/stubs/sdk_{port.lower()}.h", "-c", main, "-o", f"build/example_{port}.o"])


def arduino():
    """Pack the Arduino library to dist/arduino/rmui and measure the examples for the UNO R4 (Cortex-M4F, 32 KB RAM)."""
    lib = "dist/arduino/rmui"
    shutil.rmtree(lib, ignore_errors=True)
    shutil.copytree("rmui/include/rmui", f"{lib}/src/rmui", ignore=shutil.ignore_patterns("*.md"))
    for port in glob.glob(f"{lib}/src/rmui/ports/*.hpp"):
        if not os.path.basename(port).startswith("arduino"):
            os.remove(port)
    for f in CORE:
        shutil.copy(f, f"{lib}/src")
    shutil.copytree("examples/arduino", f"{lib}/examples", ignore=shutil.ignore_patterns("*.md"))
    def put(name, text):
        open(f"{lib}/{name}", "w", encoding="utf-8", newline="\n").write(text)
    put("library.properties", "name=rmui\nversion=0.1.0\nauthor=rmui\nmaintainer=rmui\nsentence=Instruments after military and airliner standards for small displays.\n"
        "paragraph=Dials, tapes, horizons and whole clusters as building blocks. Needs a core with C++17.\ncategory=Display\nurl=\narchitectures=*\nincludes=rmui.h\n")
    # Arduino finds a library by the headers directly in src.
    put("src/rmui.h", "// rmui for Arduino: the instruments, the panel drivers and the SPI port.\n#pragma once\n#include \"rmui/ports/arduino.hpp\"\n#include \"rmui/rmui.hpp\"\n")
    put("src/rmui_i2c.h", "// Monochrome displays on I2C.\n#pragma once\n#include \"rmui/ports/arduino_i2c.hpp\"\n#include \"rmui/rmui.hpp\"\n")
    put("src/rmui_clusters.h", "// Ready-made clusters. Needs more memory than an UNO R4 has.\n#pragma once\n#include \"rmui.h\"\n#include \"rmui/clusters.hpp\"\n")
    gcc = glob.glob("C:/ST/STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools-for-stm32*/tools/bin/arm-none-eabi-g++.exe")
    if not gcc:
        print("arduino: packed; no arm-none-eabi-g++ found, sizes not measured")
        return
    flags = "-mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -Os -std=gnu++17 -fno-rtti -fno-exceptions -fno-use-cxa-atexit -fno-threadsafe-statics -ffunction-sections -fdata-sections -Wall -Wextra".split()
    flags += ["-Itests/stubs/arduino", f"-I{lib}/src"]
    objs = []
    for f in sorted(glob.glob(f"{lib}/src/*.cpp")) + ["tests/stubs/arduino/board.cpp"]:
        o = f"build/uno_{os.path.basename(f)}.o"
        subprocess.run([gcc[-1], *flags, "-c", f, "-o", o], check=True)
        objs.append(o)
    for ino in sorted(glob.glob(f"{lib}/examples/*/*.ino")):
        name = os.path.basename(ino)[:-4]
        subprocess.run([gcc[-1], *flags, "-x", "c++", "-include", "Arduino.h", "-c", ino, "-o", f"build/uno_{name}.o"], check=True)
        elf = f"build/uno_{name}.elf"
        subprocess.run([gcc[-1], *flags, "--specs=nano.specs", "--specs=nosys.specs", "-Wl,--gc-sections,--no-warnings", *objs, f"build/uno_{name}.o", "-o", elf], check=True)
        text, data, bss = map(int, subprocess.run([gcc[-1].replace("g++", "size"), elf], capture_output=True, text=True, check=True).stdout.split("\n")[1].split()[:3])
        print(f"UNO R4 {name:10s} flash {(text + data) / 1024:5.1f} of 240 KB, RAM {(data + bss) / 1024:4.1f} of 32 KB (without the Arduino core, without stack)")
        if data + bss > 24000:
            sys.exit(f"{name} is too large for the UNO R4")


if __name__ == "__main__":
    for step in sys.argv[1:] or ["ppm", "test", "collide", "wasm", "kitcode", "projects", "arm", "arduino"]:
        globals()[step]()
