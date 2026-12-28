"""Run after the regular build. Isolated offline cinematic and hardware rig, no audio device or displayed window."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
from CheckFleet import checks, game, run, value

def record(exe,dest,env,log):
    # One binary pipe keeps over 13 GB of raw frames off disk.
    flags=dict(cwd=dest,creationflags=subprocess.CREATE_NO_WINDOW)
    with subprocess.Popen([exe],env=env,stdout=subprocess.PIPE,stderr=log,**flags) as game_run:
        try:
            run(["ffmpeg","-v","error","-nostdin","-f","rawvideo","-pix_fmt","rgba","-s","1920x1080","-framerate","60","-i","-",
                 "-vf","vflip,setsar=1,format=yuv420p","-c:v","libx264","-threads","3","-crf","15","-preset","veryfast",
                 "-force_key_frames","expr:gte(t,n_forced*4.7)","fittings.mp4"], dest, stdin=game_run.stdout,timeout=1100)
        finally:
            game_run.stdout.close()
        if game_run.wait(timeout=45)!=0:
            raise RuntimeError("The live fitting check failed")
    with (dest/"mix.f32").open("wb") as stream:
        for i in [*range(1,6),"first","third"]:
            src=dest/(("room-"+str(i)) if isinstance(i,int) else i)
            count=(282 if isinstance(i,int) else 120)*735*2*4
            chunk=src.with_suffix(".f32").read_bytes()[:count]
            assert len(chunk)==count
            stream.write(chunk)
    run(["ffmpeg","-v","error","-nostdin","-i","fittings.mp4","-f","f32le","-ar","44100","-ac","2","-i","mix.f32",
         "-c:v","copy","-c:a","aac","-b:a","208k","-af","afade=t=out:st=27.32:d=0.16","-movflags","+faststart","PATCH.mp4"],dest)

def main():
    outputs = game / "build"
    dest = Path(tempfile.mkdtemp(prefix="HardwareQA-", dir=outputs))
    print("Writing cinematic and hardware results to", dest, flush=True)
    env = dict(os.environ, APPDATA=str(dest), LOCALAPPDATA=str(dest), HALCYON_NOIR_QA="1")
    if "--movie" in sys.argv:
        env["FILM_HARDWARE"] = "1"
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    flags = value(r"^flags = (.+)")
    libraries = value(r"^libs = (.+)")
    obj, code, exe = dest / "driver.o", dest / "code.exe", dest / "test.exe"
    try:
        run(["g++", *flags, "-O0", "-c", checks / "HardwareQA.cpp", "-o", obj], stderr=subprocess.PIPE)
        run(["g++", obj, *objects, "-o", code, *libraries], stderr=subprocess.PIPE)
    except subprocess.CalledProcessError as e:
        print(e.stderr.decode(errors="replace"),flush=True)
        raise
    run([sys.executable, "Source/tools/pack.py", code, "Source/District.bin", "Source/Dialogue.bin", exe])
    (dest / "hardware.qa").touch()
    report = dest / "report.txt"
    try:
        with report.open("wb") as stream:
            if "--movie" in sys.argv:
                record(exe,dest,env,stream)
            else:
                run([exe], dest, env=env, stdout=stream, stderr=subprocess.STDOUT, timeout=680)
    finally:
        print(report.read_text(encoding="utf-8", errors="replace"), flush=True)

if __name__ == "__main__":
    main()
