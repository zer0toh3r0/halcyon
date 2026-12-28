"""Audit HCPD receiver and optionally render individual mono WAVs in build."""
from CheckFleet import run,value,game,checks
import sys,tempfile,wave
from pathlib import Path
from array import array

def main():
    out=Path(tempfile.mkdtemp(prefix="PatrolAudio-",dir=game/"build"))
    print("Radio output",out,flush=True)
    exe=out/"radio.exe"
    run(["g++",*value(r"^flags = (.+)"),"-static",checks/"PatrolAudio.cpp","-o",exe])
    run([exe,game/"Source/HCPD.bin"],out)
    if "--wav" in sys.argv:
        for path in out.glob("band-*.f32"):
            samples=array("f",path.read_bytes())
            with wave.open(str(path.with_suffix(".wav")),"wb") as w:
                w.setparams((1,2,44100,0,"NONE",""))
                w.writeframes(array("h",(round(s*32767) for s in samples)).tobytes())

if __name__=="__main__":
    main()
