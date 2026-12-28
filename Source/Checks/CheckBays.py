"""Run after the regular build. Isolated offline venue check, no audio device or displayed window.
Use --photos for JPGs, --4k for native 3840 x 2160 and --clearance for the
optional interior walkability and collision sweep. --doors tests the street instead.
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
from CheckFleet import checks, game, run, value

def main():
    outputs = game / "build"
    dest = Path(tempfile.mkdtemp(prefix="BayQA-", dir=outputs))
    print("Writing venue survey results to", dest, flush=True)
    env = dict(os.environ, APPDATA=str(dest), LOCALAPPDATA=str(dest), HALCYON_NOIR_QA="1")
    if "--clearance" in sys.argv and "--doors" in sys.argv:
        raise SystemExit("Use --clearance and --doors in separate runs")
    env.pop("UL_4K", None)
    env.pop("UL_CLEARANCE", None)
    if "--4k" in sys.argv:
        env["UL_4K"] = "1"
    if "--clearance" in sys.argv:
        env["UL_CLEARANCE"] = "1"
    if "--photos" in sys.argv:
        env["UL_PHOTOS"] = "1"
    if "--doors" in sys.argv:
        env["UL_DOORS"] = "1"
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    flags = value(r"^flags = (.+)")
    libraries = value(r"^libs = (.+)")
    obj, code, exe = dest / "driver.o", dest / "code.exe", dest / "test.exe"
    try:
        run(["g++", *flags, "-Og", "-c", checks / "BayQA.cpp", "-o", obj], stderr=subprocess.PIPE)
        run(["g++", obj, *objects, "-o", code, *libraries], stderr=subprocess.PIPE)
    except subprocess.CalledProcessError as e:
        print(e.stderr.decode(errors="replace"),flush=True)
        raise
    run([sys.executable, "Source/tools/pack.py", code, "Source/District.bin", "Source/Dialogue.bin", exe])
    (dest / "walk.qa").touch()
    report = dest / "report.txt"
    try:
        with report.open("wb") as stream:
            run([exe], dest, env=env, stdout=stream, stderr=subprocess.STDOUT, timeout=780)
        if "--photos" in sys.argv:
            for image in dest.glob("*.rgba"):
                run(["ffmpeg", "-y", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgba",
                     "-s", "3840x2160" if "--4k" in sys.argv else "1920x1080", "-i", image.name, "-vf", "vflip,format=yuvj444p",
                     "-q:v", "2", "-frames:v", "1", image.with_suffix(".jpg").name], dest)
                image.unlink()
        for generated in (obj, code, exe):
            generated.unlink()
    finally:
        print(report.read_text(encoding="utf-8", errors="replace"), flush=True)

if __name__ == "__main__":
    main()
