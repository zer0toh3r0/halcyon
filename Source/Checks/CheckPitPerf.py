"""Native 1080p, three street modes and two garages. Use the same driver as CheckFleet."""
import os
import subprocess as sp
import sys
import tempfile
from pathlib import Path
from CheckFleet import run, value, game, checks


def main():
    out = Path(tempfile.mkdtemp(prefix="PitBench-", dir=game / "build"))
    print("Writing test results to", out, flush=True)
    flags = value(r"^flags = (.+)")
    with (out / "compile.log").open("wb") as log:
        if "--built" not in sys.argv:
            run(["ninja", "-j2", "build/checks.exe"])
        objects = value(r"^build build/check-code.exe: link (.+)")
        objects.remove("build/Checks.o")
        libs = value(r"^libs = (.+)")
        obj, code, exe = out / "driver.o", out / "code.exe", out / "test.exe"
        run(["g++", *flags, "-c", checks / "FleetPerf.cpp", "-o", obj], stderr=log)
        run(["g++", obj, *objects, "-o", code, *libs], stderr=log)
        run([sys.executable, "Source/tools/pack.py", code, "Source/District.bin",
             "Source/Dialogue.bin", exe], stderr=log)
    env = dict(os.environ, APPDATA=str(out), LOCALAPPDATA=str(out), HALCYON_NOIR_QA="1", UNDERLINE_PERF="1")
    (out / "views.txt").write_text("""LanternN 2 1 0 240 678 1 -242 678 1 -218 .22 .06
LanternA 2 0 0 240 678 1 -242 678 1 -218 .22 .06
LanternP 2 2 0 240 678 1 -242 678 1 -218 .22 .06
PitN 7 1 0 240 0 0 0 0 0 1 .22 .06
HomeN 8 1 0 240 0 0 0 0 0 1 .22 .06
""")
    report = out / "report.txt"
    try:
        with report.open("wb") as stream:
            run([exe], out, env=env, stdout=stream, stderr=sp.STDOUT, timeout=600)
    finally:
        print(report.read_text(errors="replace"), flush=True)


if __name__ == "__main__":
    main()


