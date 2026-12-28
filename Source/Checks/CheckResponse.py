"""Run after the regular build. Isolated offline dispatch rig, no audio device or displayed window."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
from CheckFleet import checks, game, run, value

def main():
    outputs = game / "build"
    dest = Path(tempfile.mkdtemp(prefix="ResponseQA-", dir=outputs))
    print("Writing dispatch results to", dest, flush=True)
    env = dict(os.environ, APPDATA=str(dest), LOCALAPPDATA=str(dest), HALCYON_NOIR_QA="1")
    if "--views" in sys.argv:
        env["RESPONSE_VIEWS"] = "1"
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    flags = value(r"^flags = (.+)")
    libraries = value(r"^libs = (.+)")
    obj, code, exe = dest / "driver.o", dest / "code.exe", dest / "test.exe"
    try:
        run(["g++", *flags, "-O0", "-c", checks / "ResponseQA.cpp", "-o", obj], stderr=subprocess.PIPE)
        run(["g++", obj, *objects, "-o", code, *libraries], stderr=subprocess.PIPE)
    except subprocess.CalledProcessError as e:
        print(e.stderr.decode(errors="replace"),flush=True)
        raise
    run([sys.executable, "Source/tools/pack.py", code, "Source/District.bin", "Source/Dialogue.bin", exe])
    (dest / "response.qa").touch()
    report = dest / "report.txt"
    try:
        with report.open("wb") as stream:
            run([exe], dest, env=env, stdout=stream, stderr=subprocess.STDOUT, timeout=360)
    finally:
        print(report.read_text(encoding="utf-8", errors="replace"), flush=True)

if __name__ == "__main__":
    main()
