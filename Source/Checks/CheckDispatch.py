"""Exercise the native phone, SMS and both launch paths under a private profile."""
import os
import subprocess as sp
import sys
import tempfile
from pathlib import Path
from CheckFleet import run, value, game, checks


def main():
    out = Path(tempfile.mkdtemp(prefix="DispatchQA-", dir=game / "build"))
    print("Writing test results to", out, flush=True)
    flags = value(r"^flags = (.+)")
    with (out / "compile.log").open("wb") as log:
        if "--built" not in sys.argv:
            run(["ninja", "-j2", "build/checks.exe"])
        objects = value(r"^build build/check-code.exe: link (.+)")
        objects.remove("build/Checks.o")
        libs = value(r"^libs = (.+)")
        obj, code, exe = out / "driver.o", out / "code.exe", out / "test.exe"
        run(["g++", *flags, "-O0", "-c", checks / "DispatchQA.cpp", "-o", obj], stderr=log)
        run(["g++", obj, *objects, "-o", code, *libs], stderr=log)
        run([sys.executable, "Source/tools/pack.py", code, "Source/District.bin",
             "Source/Dialogue.bin", exe], stderr=log)
    env = dict(os.environ, APPDATA=str(out), LOCALAPPDATA=str(out), HALCYON_NOIR_QA="1")
    (out / "dispatch.test").touch()
    report = out / "report.txt"
    try:
        with report.open("wb") as stream:
            run([exe], out, env=env, stdout=stream, stderr=sp.STDOUT, timeout=600)
    finally:
        print(report.read_text(errors="replace"), flush=True)


if __name__ == "__main__":
    main()


