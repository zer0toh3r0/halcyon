"""Exercise Nightwatch field calls, vehicles and backup in the engine, with private profiles and a hidden GL surface.
Run python -B Source/Checks/CheckCareerField.py after BUILD.cmd. --built skips ninja.
"""
from pathlib import Path
import tempfile
import subprocess as sp
import os
import sys
from CheckFleet import run, value, game, checks


def main():
    out = Path(tempfile.mkdtemp(prefix="career-field-", dir=game / "build"))
    print("Writing test results to", out, flush=True)
    if "--built" not in sys.argv:
        run(["ninja", "-j2", "build/checks.exe"])
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    flags, libs = value(r"^flags = (.+)"), value(r"^libs = (.+)")
    obj, code, exe = out / "driver.o", out / "code.exe", out / "test.exe"
    with (out / "compile.log").open("wb") as log:
        run(["g++", *flags, "-O0", "-c", checks / "CareerField.cpp", "-o", obj], stderr=log)
        run(["g++", obj, *objects, "-o", code, *libs], stderr=log)
        run([sys.executable, "Source/tools/pack.py", code, "Source/District.bin",
             "Source/Dialogue.bin", exe], stderr=log)
    env = dict(os.environ, APPDATA=str(out), LOCALAPPDATA=str(out), HALCYON_NOIR_QA="1")
    (out / "nightwatch.qa").touch()
    report = out / "report.txt"
    try:
        with report.open("wb") as log:
            run([exe], out, env=env, stdout=log, stderr=sp.STDOUT, timeout=360)
    finally:
        print(report.read_text(errors="replace"), flush=True)


if __name__ == "__main__":
    main()
