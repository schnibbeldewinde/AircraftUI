"""Deepest stack use of a program for the RP2350 (Cortex-M33), from the compiler's own figures.

usage: python tools/stack.py [main.cpp] [entry function] [include folder]
Without arguments: core 1 of examples/boards/rp2350. Needs the ARM compiler of STM32CubeIDE, like build.py arm.

The compiler reports the frame size of every function (-fstack-usage) and who calls whom (-fcallgraph-info).
Calls through virtual functions do not appear there. They are replaced by the deepest virtual function of the same name,
so the result is an upper estimate for the library. The SDK itself (printf, USB, interrupts) is NOT included.
"""
import glob
import os
import re
import subprocess
import sys

VIRTUAL = ("draw", "layout", "latch", "edit", "natural", "touch", "write", "begin_frame", "wait", "command", "pixels", "wait_te", "reset", "delay_ms",
           "number", "input", "text", "flag", "variable", "group", "instrument", "points", "desc")


def main():
    source = sys.argv[1] if len(sys.argv) > 1 else "examples/boards/rp2350/main.cpp"
    entry = sys.argv[2] if len(sys.argv) > 2 else "draw"
    include = sys.argv[3] if len(sys.argv) > 3 else "rmui/include"
    gcc = glob.glob("C:/ST/STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools-for-stm32*/tools/bin/arm-none-eabi-g++.exe")
    if not gcc:
        sys.exit("no arm-none-eabi-g++")
    out = "build/stack"
    os.makedirs(out, exist_ok=True)
    flags = ("-mcpu=cortex-m33 -mthumb -mfloat-abi=softfp -mfpu=fpv5-sp-d16 -O2 -std=c++20 -fno-rtti -fno-exceptions "
             "-ffp-contract=off -fstack-usage -fcallgraph-info=su").split()
    size, calls, names, dynamic = {}, {}, {}, set()
    for f in sorted(glob.glob("rmui/src/*.cpp")) + [source]:
        o = f"{out}/{os.path.basename(f)[:-4]}.o"
        subprocess.run([gcc[-1], *flags, f"-I{include}", "-Itests/stubs", "-include", "tests/stubs/sdk_rp2350.h", "-c", f, "-o", o], check=True)
        for line in open(o[:-2] + ".ci", encoding="utf-8", errors="replace"):
            # A file-local function is prefixed with its file name; the part behind the colon is the same everywhere.
            if m := re.match(r'node: \{ title: "([^"]+)" label: "([^"]*)"', line):
                key = m[1].split(":")[-1] if ":" in m[1] else m[1]
                label = m[2].split("\\n")
                if b := re.search(r"(\d+) bytes \((\w+)", m[2]):
                    size[key] = max(size.get(key, 0), int(b[1]))
                    names[key] = label[0]
                    if b[2] != "static":
                        dynamic.add(label[0])
            elif m := re.match(r'edge: \{ sourcename: "([^"]+)" targetname: "([^"]+)"', line):
                a, b = (x.split(":")[-1] for x in m.groups())
                calls.setdefault(a, set()).add(b)

    def word(key):   # rmui::Dial::draw(...) -> draw
        return re.sub(r"\(.*", "", names.get(key, "")).split("::")[-1].split(" ")[-1]

    virtual = [k for k in size if word(k) in VIRTUAL and "::" in names[k]]
    deepest, open_ = {}, set()

    def depth(key, left):
        """Deepest way down from here. left: how many virtual calls may still follow each other (render > write > pixels)."""
        if (key, left) in deepest:
            return deepest[key, left]
        if key in open_:
            return 0, ["(recursion)"]
        open_.add(key)
        ways = [depth(b, left) for b in calls.get(key, ()) if b != "__indirect_call"]
        if left and "__indirect_call" in calls.get(key, ()):
            ways += [depth(v, left - 1) for v in virtual if word(v) != word(key)]
        open_.discard(key)
        best = max(ways, default=(0, []), key=lambda r: r[0])
        deepest[key, left] = size.get(key, 0) + best[0], [f"{size.get(key, 0):6}  {names.get(key, key)[:150]}"] + best[1]
        return deepest[key, left]

    roots = [k for k in size if word(k) == entry and "::" not in re.sub(r"\(.*", "", names[k])]
    if not roots:
        sys.exit(f"no function {entry}")
    total, way = depth(roots[0], 2)
    print("\n".join(way))
    print(f"{total} bytes, {entry}() in {source}")
    if dynamic:
        print("frames of variable size:", ", ".join(sorted(dynamic))[:300])


if __name__ == "__main__":
    sys.setrecursionlimit(10000)
    main()
