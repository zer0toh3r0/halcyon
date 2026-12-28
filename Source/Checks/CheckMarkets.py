"""After BUILD.cmd, run with --views to include hidden gameplay captures.
The default check only assembles CPU-side geometry and obstruction queries."""
from CheckFleet import run, value, game, checks
from pathlib import Path
import tempfile
import subprocess
import os
import sys

def main():
    dest = Path(tempfile.mkdtemp(prefix="street-", dir=game / "build"))
    print("Writing test results to", dest, flush=True)
    windows = "build/engine/Windows.o"
    physics = "build/physics/Physics.o"
    flags = value(r"^flags = (.+)") + ["-O0"]
    libraries = value(r"^libs = (.+)")
    counter = dest / "counter.exe"
    run(["g++", *flags, "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
         checks / "CounterLab.cpp", windows, physics, "-o", counter, *libraries])
    def check(exe, **kwargs):
        report = exe.with_suffix(".log")
        try:
            with report.open("wb") as stream:
                run([exe], cwd=dest, stdout=stream, stderr=subprocess.STDOUT, **kwargs)
        finally:
            print(report.read_text(encoding="utf-8", errors="replace"), flush=True)
    check(counter)
    if "--views" not in sys.argv:
        return
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    binary = dest / "code.exe"
    test = dest / "test.exe"
    run(["g++", *flags, checks / "StreetViews.cpp", *objects, "-o", binary, *libraries])
    run(["python", "Source/tools/pack.py", binary, "Source/District.bin", "Source/Dialogue.bin", test])
    (dest / "views.txt").write_text("market views")
    env = dict(os.environ, APPDATA=str(dest), HALCYON_NOIR_QA="1")
    check(test, env=env, timeout=360)

if __name__ == "__main__":
    main()
