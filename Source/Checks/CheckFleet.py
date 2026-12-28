"""Offline vehicle checks. Use --views for raw 1440x810 RGBA shots, --perf for timed routes.
All drives, generated files and saves run under an isolated temporary directory."""
from pathlib import Path
import os
import re
import shutil
import subprocess
import sys
import tempfile

checks = Path(__file__).resolve().parent
game = checks.parents[1]
spec = (game / "build.ninja").read_text(encoding="utf-8")


def value(pattern):
    return re.search(pattern, spec, re.M)[1].split()


def run(args, cwd=game, **kw):
    subprocess.run(args, cwd=cwd, check=True, creationflags=subprocess.CREATE_NO_WINDOW, **kw)


def main():
    run(["ninja", "-j", "3", "build/checks.exe"])
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    flags = value(r"^flags = (.+)")
    libraries = value(r"^libs = (.+)")
    root = Path(tempfile.mkdtemp(prefix="fleet-", dir=game / "build"))
    print("Writing test results to", root, flush=True)
    drivers = ["FleetShapes", "FleetDrives"]
    if "--views" in sys.argv:
        drivers.append("FleetViews")
    if "--perf" in sys.argv:
        drivers.append("FleetPerf")
    for driver in drivers:
        dest = root / driver
        dest.mkdir()
        if driver != "FleetShapes":
            shutil.copyfile(checks / (driver + ".txt"), dest / "views.txt")
        env = dict(os.environ, APPDATA=str(dest), HALCYON_NOIR_QA="1")
        print(driver, flush=True)
        obj = dest / "driver.o"
        binary = dest / "code.exe"
        test = dest / "test.exe"
        extra = [] if driver == "FleetPerf" else ["-O0"]
        run(["g++", *flags, *extra, "-c", checks / (driver + ".cpp"), "-o", obj])
        run(["g++", obj, *objects, "-o", binary, *libraries])
        run(["python", "Source/tools/pack.py", binary, "Source/District.bin", "Source/Dialogue.bin", test])
        with (dest / "report.txt").open("wb") as log:
            run([test], dest, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=360)
        report = (dest / "report.txt").read_text(encoding="utf8", errors="replace")
        for line in report.splitlines():
            if line.startswith(("SHAPES ", "DRIVE", "BENCH ", "FIND ", "FLEET ", "FILE ", "RECALL ", "TIME ", "BUFFERS ", "TRAFFIC ", "MODEL ")):
                print(line)
        if re.search(r"^VIEW \S+ gl [1-9]", report, re.M):
            raise RuntimeError("Graphics driver reported an error")


if __name__ == "__main__":
    main()