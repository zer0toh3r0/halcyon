"""Run from a built Livewire tree. No window activation or real save directory."""
from pathlib import Path
import os
import subprocess
from CheckFleet import run, value, game, checks

objects = value(r"^build build/check-code.exe: link (.+)")
objects.remove("build/Checks.o")
flags = value(r"^flags = (.+)")
libraries = value(r"^libs = (.+)")
dest = game / "build" / "ClinicQA"
dest.mkdir(parents=True, exist_ok=True)
(dest / "views.txt").write_text("Clinical checks\n")
env = dict(os.environ, APPDATA=str(dest), HALCYON_NOIR_QA="1")
obj, binary, test = (dest / f for f in ("clinic.o", "code.exe", "test.exe"))
for args in (["g++", *flags, "-O0", "-c", checks / "ClinicViews.cpp", "-o", obj],
             ["g++", obj, *objects, "-o", binary, *libraries]):
    completed = subprocess.run(args, cwd=game, creationflags=subprocess.CREATE_NO_WINDOW,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if completed.returncode:
        print(completed.stdout.decode("utf8", errors="replace"))
        raise SystemExit(completed.returncode)
run(["python", "Source/tools/pack.py", binary, "Source/District.bin", "Source/Dialogue.bin", test])
with (dest / "report.txt").open("wb") as log:
    status = subprocess.run([test], cwd=dest, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=360,
                            creationflags=subprocess.CREATE_NO_WINDOW).returncode
print((dest / "report.txt").read_text(encoding="utf-8", errors="replace")[-1700:])
for shot in dest.glob("*.rgba"):
    run(["ffmpeg", "-y", "-v", "error", "-f", "rawvideo", "-pixel_format", "rgba", "-video_size", "1600x900",
         "-i", shot, "-vf", "vflip", "-frames:v", "1", shot.with_suffix(".png")])
raise SystemExit(status)
