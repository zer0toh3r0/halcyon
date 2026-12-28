"""Run in the project root. Add --survey for the CPU-only gate and navigation
checks. The default also renders hidden 1920x1080 and 2560x1080 race views
and exercises gameplay under an isolated profile. Add --pace for six
continuous, automated 120 Hz physics runs on closed roads. Use --board
instead for a pace test of the 16 repeatable events, or --all for all 22."""
import os
import shutil
import subprocess as sp
import sys
import tempfile
from pathlib import Path
from CheckFleet import run, value, game, checks


def main():
    out = Path(tempfile.mkdtemp(prefix="raceway-", dir=game / "build"))
    print("Writing test results to", out, flush=True)
    survey = out / "survey.exe"
    audit = out / "survey.txt"
    flags = value(r"^flags = (.+)")
    with (out / "compile.log").open("wb") as log:
        run(["g++", *flags, "-O1", checks / "RaceCourses.cpp", "-o", survey], stderr=log)
        try:
            with audit.open("wb") as report:
                run([survey], out, stdout=report, stderr=sp.STDOUT, timeout=30)
        finally:
            print(audit.read_text(errors="replace"), flush=True)
        if "--survey" in sys.argv:
            return

        if "--built" not in sys.argv:
            run(["ninja", "-j2", "build/checks.exe"])
        objects = value(r"^build build/check-code.exe: link (.+)")
        objects.remove("build/Checks.o")
        # Reuse an existing library set while the release build runs.
        # Race.cpp itself must come from the same source as the probe.
        if "--built" in sys.argv:
            objects.remove("build/missions/Race.o")
            local = []
            for j, src in enumerate(objects):
                target = out / ("obj%d.o" % j)
                shutil.copyfile(game / src, target)
                local.append(target)
            race = out / "Race.o"
            run(["g++", *flags, "-c", "Source/missions/Race.cpp", "-o", race], stderr=log)
            objects = local + [race]
        libs = value(r"^libs = (.+)")
        obj, code, exe = out / "driver.o", out / "code.exe", out / "test.exe"
        run(["g++", *flags, "-O0", "-c", checks / "RacewayQA.cpp", "-o", obj], stderr=log)
        run(["g++", obj, *objects, "-o", code, *libs], stderr=log)
        run([sys.executable, "Source/tools/pack.py", code, "Source/District.bin",
             "Source/Dialogue.bin", exe], stderr=log)
    env = dict(os.environ, APPDATA=str(out), LOCALAPPDATA=str(out), HALCYON_NOIR_QA="1")
    env.pop("LOANER", None)
    if "--all" in sys.argv:
        env.update(PACE="-1", FIRST="0", LAST="21")
    elif "--board" in sys.argv:
        env.update(PACE="29", FIRST="6", LAST="21")
    elif "--pace" in sys.argv:
        env.update(PACE="-1", FIRST="0", LAST="5")
    else:
        env.pop("PACE", None)
    (out / "racing.qa").touch()
    report = out / "report.txt"
    try:
        with report.open("wb") as stream:
            run([exe], out, env=env, stdout=stream, stderr=sp.STDOUT, timeout=600)
    finally:
        print(report.read_text(errors="replace"), flush=True)


if __name__ == "__main__":
    main()
