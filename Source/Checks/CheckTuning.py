"""Run from the root after BUILD.cmd. No graphics, player data or network access."""
from CheckFleet import run, value, checks, game
from pathlib import Path
import tempfile

def main():
    objects = [name for name in value(r"^build build/check-code.exe: link (.+)")
               if "/vehicles/" in name or name.endswith("/Parts.o")]
    run(["ninja", "-j2", *objects])
    with tempfile.TemporaryDirectory(dir=game/"build",prefix="tuned-") as tmp:
        path=Path(tmp)/"parts.exe"
        run(["g++", "-std=c++17", "-ISource", checks/"TunedShapes.cpp", *objects,
             "-static", "-Wl,--stack,16777216", "-o", path])
        report=game/"build"/"tuning.txt"
        try:
            with report.open("wb") as fd:
                run([path], stdout=fd)
        finally:
            print(report.read_text(encoding="utf-8", errors="replace"))

if __name__=="__main__":
    main()
