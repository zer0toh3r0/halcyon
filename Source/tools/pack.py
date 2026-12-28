"""Assemble the single-file game. Publish only after its own loader passes."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def package(code, district, dialogue, target):
    parts = (code, Path(__file__).resolve().parents[1] / "Career.bin", Path(__file__).resolve().parents[1] / "HCPD.bin", Path(__file__).resolve().parents[1] / "Underline.bin", district, dialogue)
    expected = sum(p.stat().st_size for p in parts)
    with tempfile.TemporaryDirectory(dir=target.parent) as scratch:
        image = Path(scratch).resolve() / target.name
        with image.open('xb') as output:
            for part in parts:
                with part.open('rb') as stream:
                    shutil.copyfileobj(stream, output)
        if image.stat().st_size != expected:
            raise RuntimeError("Incomplete game image")
        if target.name == 'gridlock.exe':
            env = dict(os.environ, APPDATA=str(image.parent), GRIDLOCK_VOICE_TEST='1')
            subprocess.run([str(image)], cwd=image.parent, env=env, check=True,
                           creationflags=subprocess.CREATE_NO_WINDOW, timeout=60)
        os.replace(image, target)


if __name__ == '__main__':
    package(*(Path(arg) for arg in sys.argv[1:]))
