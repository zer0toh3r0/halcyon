"""Offscreen gameplay hardware portraits. Run after building the normal objects."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from CheckFleet import checks, game, run, value


def convert(root):
    """Make preview JPEGs and a contact sheet. Raw RGBA is always retained."""
    ffmpeg = shutil.which("ffmpeg")
    frames = sorted(root.glob("*.rgba"))
    if not ffmpeg or not frames:
        return
    args = [ffmpeg, "-nostdin", "-v", "error", "-f", "rawvideo", "-pix_fmt", "rgba",
            "-s", "1920x1080", "-i", "-", "-frames:v", "1", "-q:v", "2"]
    for shot in frames:
        run([*args, "-vf", "vflip", shot.with_suffix(".jpg")], root, input=shot.read_bytes())
    # Feed the tiled preview small JPEGs to keep peak memory independent
    # of the uncompressed size of the full-resolution portraits.
    sheet = bytearray()
    for shot in frames:
        sheet.extend(shot.with_suffix(".jpg").read_bytes())
    run([ffmpeg, "-nostdin", "-v", "error", "-f", "mjpeg", "-i", "-", "-vf",
         f"scale=512:288,tile=3x{(len(frames)+2)//3}", "-frames:v", "1", "-q:v", "2",
         "Contact.jpg"], root, input=sheet)


def main():
    scratch = Path(tempfile.mkdtemp(prefix="WearQA-", dir=game / "build"))
    print("Writing offscreen portraits to", scratch, flush=True)
    env = dict(os.environ, APPDATA=str(scratch), LOCALAPPDATA=str(scratch), HALCYON_NOIR_QA="1")
    if "--movie" in sys.argv:
        env["WEAR_REEL"] = "1"
    objects = value(r"^build build/check-code.exe: link (.+)")
    objects.remove("build/Checks.o")
    flags = value(r"^flags = (.+)")
    libs = value(r"^libs = (.+)")
    code, test = scratch / "code.exe", scratch / "wear.exe"
    run(["g++", *flags, "-O0", checks / "WearViews.cpp", *objects, "-o", code, *libs])
    run([sys.executable, "Source/tools/pack.py", code, "Source/District.bin", "Source/Dialogue.bin", test])
    (scratch / "wear.qa").touch()
    report = scratch / "wear.log"
    try:
        with report.open("wb") as stream:
            if "--movie" in sys.argv:
                with subprocess.Popen([test],env=env,cwd=scratch,stdout=subprocess.PIPE,stderr=stream,
                                      creationflags=subprocess.CREATE_NO_WINDOW) as driver:
                    try:
                        run(["ffmpeg","-v","error","-nostdin","-f","rawvideo","-pix_fmt","rgba","-s","1920x1080","-framerate","60","-i","-",
                             "-vf","vflip,setsar=1,fade=t=in:d=0.105,fade=t=out:st=9.74:d=0.25,format=yuv420p",
                             "-c:v","libx264","-preset","veryfast","-threads","3","-crf","17","-maxrate","13M","-bufsize","14M","street.mp4"],
                            scratch,stdin=driver.stdout,timeout=900)
                    finally:
                        driver.stdout.close()
                    if driver.wait(timeout=45)!=0:
                        raise RuntimeError("Street recording failed")
                run(["ffmpeg","-v","error","-nostdin","-i","street.mp4","-f","f32le","-ar","44100","-ac","2","-i","wear.f32",
                     "-af","afade=t=in:d=0.48:curve=qsin,afade=t=out:st=9.5:d=0.49",
                     "-c:v","copy","-c:a","aac","-b:a","208k","-movflags","+faststart","Dex.mp4"],scratch)
            else:
                run([test], scratch, env=env, stdout=stream, stderr=subprocess.STDOUT, timeout=520)
    finally:
        print(report.read_text(encoding="utf-8", errors="replace"), flush=True)
        convert(scratch)


if __name__ == "__main__":
    main()
