"""Private Nightwatch career checks. --views captures the guide, --bench uses an optimized driver. --soak cycles all stations."""
from CheckFleet import run,value,game,checks
import tempfile,sys,os,subprocess as sp
from pathlib import Path
out=Path(tempfile.mkdtemp(prefix="duty-",dir=game/"build"))
print(out,flush=True)
if "--built" not in sys.argv:run(["ninja","-j2","build/checks.exe"])
objects=value(r"^build build/check-code.exe: link (.+)")
objects.remove("build/Checks.o")
flags=value(r"^flags = (.+)")
if "--bench" not in sys.argv:flags+=["-O0"]
obj,code,exe=out/"driver.o",out/"code.exe",out/"test.exe"
with (out/"compile.log").open("wb") as log:
 run(["g++",*flags,"-c",checks/"CareerQA.cpp","-o",obj],stderr=log)
 run(["g++",obj,*objects,"-o",code,*value(r"^libs = (.+)"),"-lpsapi"],stderr=log)
 run([sys.executable,"Source/tools/pack.py",code,"Source/District.bin","Source/Dialogue.bin",exe],stderr=log)
env=dict(os.environ,APPDATA=str(out),LOCALAPPDATA=str(out),HALCYON_NOIR_QA="1")
(out/"duty.test").touch()
try:
 with (out/"report.txt").open("wb") as log:
  run([exe,*sys.argv[1:]],out,env=env,stdout=log,stderr=sp.STDOUT,timeout=1400)
finally:
 print((out/"report.txt").read_text(errors="replace"))
