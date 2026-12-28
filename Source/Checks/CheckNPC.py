"""Hidden NPC motion, impact and metro checks. Run after BUILD.cmd check.
Optional --studio renders both poses for the complete current catalogue.
Captures remain under build in a fresh test directory. They are 800x1000,
bottom-up RGBA8 and require ~1.6 GB. No writes to the published gallery.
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
    run(["ninja", "-j", "3", "build/checks.exe"])
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    flags = value(r"^flags = (.+)")
    libraries = value(r"^libs = (.+)")
    root = Path(tempfile.mkdtemp(prefix="actors-", dir=game / "build"))
    print("Writing test results to", root, flush=True)
    drivers = ["NpcMotion"]
    if "--studio" in sys.argv:
        drivers.append("NpcStudio")
    for driver in drivers:
        dest = root / driver
        dest.mkdir()
        shutil.copyfile(checks / "NpcViews.txt", dest / "views.txt")
        env = dict(os.environ, APPDATA=str(dest), HALCYON_NOIR_QA="1")
        print(driver, flush=True)
        obj = dest / "driver.o"
        binary = dest / "code.exe"
        test = dest / "test.exe"
        extra = ["-O0"]
        run(["g++", *flags, *extra, "-c", checks / (driver + ".cpp"), "-o", obj])
        run(["g++", obj, *objects, "-o", binary, *libraries])
        run(["python", "Source/tools/pack.py", binary, "Source/District.bin", "Source/Dialogue.bin", test])
        with (dest / "report.txt").open("wb") as log:
            run([test], dest, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=360)
        report = (dest / "report.txt").read_text(encoding="utf8", errors="replace")
        for line in report.splitlines():
            if line.startswith(("POSES ", "SEATS ", "VEHICLE ", "HEADHUNT ", "FAIL ")):
                print(line)
        if driver == "NpcStudio":
            lines = (checks / "NpcViews.txt").read_text().splitlines()
            for row in lines:
                tag = row.split()[0]
                for angle in range(2):
                    if (dest / f"{tag}-{angle}.rgba").stat().st_size != 3200000:
                        raise ValueError(f"Incomplete capture {tag}")
            print(f"Captured {len(lines)} full body views and portraits")
        if re.search(r"^VIEW \S+ gl [1-9]", report, re.M):
            raise RuntimeError("Graphics driver reported an error")


if __name__ == "__main__":
    main()