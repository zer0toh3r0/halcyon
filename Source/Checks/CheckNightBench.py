"""Benchmark Nightwatch under a private profile."""
import os
import subprocess as sp
import sys
import tempfile
from pathlib import Path
sys.path.insert(0,str(Path.cwd()/"Source/Checks"))
from CheckFleet import run, value, game, checks


def main():
    out = Path(tempfile.mkdtemp(prefix="NightBench-", dir=game / "build"))
    print("Writing test results to", out, flush=True)
    flags = value(r"^flags = (.+)")
    with (out / "compile.log").open("wb") as log:
        if "--built" not in sys.argv:
            run(["ninja", "-j2", "build/checks.exe"])
        objects = value(r"^build build/check-code.exe: link (.+)")
        objects.remove("build/Checks.o")
        libs = value(r"^libs = (.+)")
        obj, code, exe = out / "driver.o", out / "code.exe", out / "test.exe"
        run(["g++", *flags, "-c", checks / "NightBench.cpp", "-o", obj], stderr=log)
        run(["g++", obj, *objects, "-o", code, *libs, "-lpsapi"], stderr=log)
        run([sys.executable, "Source/tools/pack.py", code, "Source/District.bin",
             "Source/Dialogue.bin", exe], stderr=log)
    env = dict(os.environ, APPDATA=str(out), LOCALAPPDATA=str(out), HALCYON_NOIR_QA="1")
    (out / "nightbench.test").touch()
    with (out/"report.txt").open("wb") as stream:
        run([exe],out,env=env,stdout=stream,stderr=sp.STDOUT,timeout=1400)

    print((out/"report.txt").read_text())

main()


