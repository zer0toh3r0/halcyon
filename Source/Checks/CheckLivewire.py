"""Run in the project root. Renders are 1536x864, bottom-up RGBA under build/."""
from CheckFleet import run, value, game, checks
from pathlib import Path
import tempfile, os, subprocess

def main(boot=False):
    run(["ninja", "-j", "2", "build/checks.exe"])
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    flags = value(r"^flags = (.+)")
    libs = value(r"^libs = (.+)")
    out = Path(tempfile.mkdtemp(prefix="boot-" if boot else "live-", dir=game / "build"))
    print("Working in", out, flush=True)
    (out / "livewire.test").touch()
    if not boot:
        (out / "GRIDLOCK 02 Last Call" / "Slot 03 - Run 0007").mkdir(parents=True)
    source = checks / ("LaunchQA.cpp" if boot else "LivewireQA.cpp")
    obj = out / "driver.o"
    exe = out / "driver.exe"
    test = out / "test.exe"
    try:
        run(["g++", *flags, "-O0", "-c", source, "-o", obj],stderr=subprocess.PIPE)
    except subprocess.CalledProcessError as e:
        print(e.stderr.decode(errors="replace"),flush=True)
        raise
    run(["g++", obj, *objects, "-o", exe, *libs])
    run(["python", "Source/tools/pack.py", exe, "Source/District.bin", "Source/Dialogue.bin", test])
    env = dict(os.environ, APPDATA=str(out), HALCYON_NOIR_QA="1")
    try:
        with (out / "report.txt").open("wb") as f:
            run([test],out,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=240)
    finally:
        print((out / "report.txt").read_text(encoding="utf-8",errors="replace")[-2600:])

if __name__ == "__main__":
    main()
