"""Offline city test drivers. Run python Source/Checks/CheckCity.py from the project.
Requires the same compiler, OpenGL context and tools as BUILD.cmd check.
Optional --views also captures the camera itinerary. Requires about 700 MB.
"""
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
    if "--built" not in sys.argv:
        run(["ninja", "-j", "3", "build/checks.exe"])
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    flags = value(r"^flags = (.+)")
    libraries = value(r"^libs = (.+)")
    root = Path(tempfile.mkdtemp(prefix="survey-", dir=game / "build"))
    print("Writing test results to", root, flush=True)
    drivers = ["CityWalking", "CityDrives"]
    if "--views" in sys.argv:
        drivers.append("NightViews")
    for driver in drivers:
        dest = root / driver
        dest.mkdir()
        shutil.copyfile(checks / "CityViews.txt", dest / "views.txt")
        env = dict(os.environ, APPDATA=str(dest), HALCYON_NOIR_QA="1")
        print(driver, flush=True)
        obj = dest / "driver.o"
        binary = dest / "code.exe"
        test = dest / "test.exe"
        extra = [] if driver == "NightViews" else ["-O0"]
        run(["g++", *flags, *extra, "-c", checks / (driver + ".cpp"), "-o", obj])
        run(["g++", obj, *objects, "-o", binary, *libraries])
        run(["python", "Source/tools/pack.py", binary, "Source/District.bin", "Source/Dialogue.bin", test])
        with (dest / "report.txt").open("wb") as log:
            run([test], dest, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=360)
        report = (dest / "report.txt").read_text(encoding="utf8", errors="replace")
        for line in report.splitlines():
            if line.startswith(("FLIGHT ", "WARP ", "WALKING COMPLETE", "PATH ", "DRIVE", "BENCH ", "Halcyon topology")):
                print(line)
        if re.search(r"^VIEW \S+ gl [1-9]", report, re.M):
            raise RuntimeError("Graphics driver reported an error")


if __name__ == "__main__":
    main()