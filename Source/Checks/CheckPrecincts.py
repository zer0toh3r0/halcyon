"""Run in project root. Add --views after a normal build to exercise
offscreen station rendering, map pins, post clearances and arrest release."""
import os
import subprocess as sp
import sys
import tempfile
from pathlib import Path
from CheckFleet import run,value,game,checks

def main():
    out=Path(tempfile.mkdtemp(prefix="Precincts-",dir=game/"build"))
    print("Writing test results to",out,flush=True)
    flags=value(r"^flags = (.+)")
    with (out/"compile.log").open("wb") as log:
        survey=out/"survey.exe"
        run(["g++",*flags,"-O0",checks/"PrecinctSurvey.cpp","-o",survey],stderr=log)
        run([survey],out)
        if "--views" not in sys.argv:
            return
        objects=value(r"^build build/check-code.exe: link (.+)")
        objects.remove("build/Checks.o")
        libs=value(r"^libs = (.+)")
        obj,code,exe=out/"driver.o",out/"code.exe",out/"test.exe"
        run(["g++",*flags,"-O0","-c",checks/"PrecinctViews.cpp","-o",obj],stderr=log)
        run(["g++",obj,*objects,"-o",code,*libs],stderr=log)
        run([sys.executable,"Source/tools/pack.py",code,"Source/District.bin","Source/Dialogue.bin",exe],stderr=log)
    env=dict(os.environ,APPDATA=str(out), LOCALAPPDATA=str(out), HALCYON_NOIR_QA="1")
    if "--extra" in sys.argv:
        env.update(PRECINCT_EXTRA="1")
    (out/"precinct.test").touch()
    report=out/"report.txt"
    try:
        with report.open("wb") as stream:
            run([exe],out,env=env,stdout=stream,stderr=sp.STDOUT,timeout=430)
    finally:
        print(report.read_text(errors="replace"),flush=True)

if __name__=="__main__":
    main()
