"""Run after the regular build. Isolated offline district walk, no audio device or displayed window."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
from CheckFleet import checks, game, run, value

def main():
    outputs = game / "build"
    dest = Path(tempfile.mkdtemp(prefix="WalkQA-", dir=outputs))
    print("Writing street survey results to", dest, flush=True)
    env = dict(os.environ, APPDATA=str(dest), LOCALAPPDATA=str(dest), HALCYON_NOIR_QA="1")
    if "--movie" in sys.argv:
        env["WALK_REEL"] = "1"
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    flags = value(r"^flags = (.+)")
    libraries = value(r"^libs = (.+)")
    obj, code, exe = dest / "driver.o", dest / "code.exe", dest / "test.exe"
    try:
        run(["g++", *flags, "-O0", "-c", checks / "WalkQA.cpp", "-o", obj], stderr=subprocess.PIPE)
        run(["g++", obj, *objects, "-o", code, *libraries], stderr=subprocess.PIPE)
    except subprocess.CalledProcessError as e:
        print(e.stderr.decode(errors="replace"),flush=True)
        raise
    run([sys.executable, "Source/tools/pack.py", code, "Source/District.bin", "Source/Dialogue.bin", exe])
    (dest / "walk.qa").touch()
    report = dest / "report.txt"
    try:
        with report.open("wb") as stream:
            if "--movie" not in sys.argv:
                run([exe], dest, env=env, stdout=stream, stderr=subprocess.STDOUT, timeout=780)
            else:
                with subprocess.Popen([exe],cwd=dest,env=env,stdout=subprocess.PIPE,stderr=stream,
                                      creationflags=subprocess.CREATE_NO_WINDOW) as driver:
                    try:
                        run(["ffmpeg","-v","error","-nostdin","-f","rawvideo","-pix_fmt","rgba","-s","1600x900","-framerate","60","-i","-",
                             "-vf","vflip,setsar=1,fade=t=in:d=0.1,format=yuv420p","-c:v","libx264","-preset","veryfast",
                             "-threads","3","-crf","17","-maxrate","8500k","-bufsize","9500k","walk.mp4"],
                            dest,stdin=driver.stdout,timeout=900)
                    finally:
                        driver.stdout.close()
                    if driver.wait(timeout=45)!=0:
                        raise RuntimeError("Street recording failed")
                run(["ffmpeg","-v","error","-nostdin","-i","walk.mp4","-f","f32le","-ar","44100","-ac","2","-i","night.f32",
                     "-c:v","copy","-c:a","aac","-b:a","208k","-movflags","+faststart","Night.mp4"],dest)
    finally:
        print(report.read_text(encoding="utf-8", errors="replace"), flush=True)

if __name__ == "__main__":
    main()

