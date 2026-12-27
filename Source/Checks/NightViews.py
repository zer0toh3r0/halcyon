"""Run the optional GL comparison cameras from an isolated profile.

From the project directory run python Source/Checks/NightViews.py
Use --doors for the second route. Each run captures 1080p buffers
under build. A full-size capture run needs about 1 GB of free space.
"""
from pathlib import Path
import os
import re
import shutil
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parents[2]
os.chdir(root)

def run(args, **kw):
    subprocess.run(args, creationflags=subprocess.CREATE_NO_WINDOW, check=True, **kw)

run(['ninja', '-j', '3', 'build/checks.exe'])
ninja=Path('build.ninja').read_text('utf8')
objects=re.search(r'^build build/check-code.exe: link (.+)',ninja,re.M)[1].split()
objects.remove('build/Checks.o')
libs=re.search(r'^libs = (.+)',ninja,re.M)[1].split()
flags=re.search(r'^flags = (.+)',ninja,re.M)[1].split()
program=root/'build/NightViews.exe'
if not program.exists() or any(p.stat().st_mtime>program.stat().st_mtime for p in
        [Path('build/checks.exe'),Path(__file__),Path('Source/Checks/NightViews.cpp')]):
    run(['g++',*flags,'-c','Source/Checks/NightViews.cpp','-o','build/NightViews.o'])
    run(['g++','build/NightViews.o',*objects,'-o','build/night-code.exe',*libs])
    run(['python','Source/tools/pack.py','build/night-code.exe','Source/District.bin','Source/Dialogue.bin',program])

folder=Path(tempfile.mkdtemp(dir=root/'build',prefix='noir-'))
route='doors.txt' if '--doors' in sys.argv else 'shots.txt'
shutil.copyfile(Path('Source/Checks')/route,folder/'views.txt')
print('Capturing to',folder,flush=True)
env=dict(os.environ,HALCYON_NOIR_QA='1',APPDATA=str(folder))
for key in ('GRIDLOCK_VOICE_TEST','GRIDLOCK_CHECK_ARCHIVE','GRIDLOCK_CHECK_ANCHORS'):
    env.pop(key,None)
with (folder/'log.txt').open('wb') as log:
    run([program],cwd=folder,env=env,stderr=log,timeout=420)
report=(folder/'log.txt').read_text('utf8','replace')
print(report)
if any(line.startswith('VIEW ') and not line.endswith('gl 0') for line in report.splitlines()):
    raise RuntimeError('OpenGL validation error')
