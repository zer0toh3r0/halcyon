"""Publish the Windows game with its build inputs, player guide and notices.
Run after BUILD.cmd with the game closed. Nothing from build/ or Preview/
belongs in the portable distribution.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
import hashlib

PROJECT = Path(__file__).resolve().parents[2]
ROOT_FILES = (
    "gridlock.exe", "gridlock.cpp", "BUILD.cmd", "build.ninja", "README.txt",
    "LICENSE", "NOTICE.md", "THIRD-PARTY-NOTICES.txt",
)
SOURCE_TYPES = {
    ".bin", ".cpp", ".h", ".hpp", ".inc", ".json", ".md", ".py", ".tsv",
    ".txt", ".wav",
}


def contents():
    for name in ROOT_FILES:
        path = PROJECT / name
        if not path.is_file():
            raise FileNotFoundError(path)
        yield path
    for path in sorted((PROJECT / "Source").rglob("*")):
        if path.is_file() and "__pycache__" not in path.parts:
            if path.suffix.lower() not in SOURCE_TYPES:
                raise ValueError(f"Review this new source file type before packaging: {path}")
            yield path


def publish():
    target = PROJECT.parent / (PROJECT.name + ".zip")
    if target.exists():
        raise FileExistsError(f"Keep the existing release and use a new version folder: {target}")
    payload = {f.relative_to(PROJECT.parent).as_posix(): f for f in contents()}
    for required in ("Career.bin", "career/Script.inc", "HCPD.bin", "hcpd/Calls.inc", "hcpd/ASSETS.md", "Underline.bin", "underline/Script.inc", "underline/ASSETS.md", "District.bin", "Dialogue.bin", "tools/pack.py", "halcyon/Halcyon.cpp"):
        if f"{PROJECT.name}/Source/{required}" not in payload:
            raise FileNotFoundError(required)
    with TemporaryDirectory(dir=PROJECT) as tmp:
        output = Path(tmp) / "game.zip"
        with ZipFile(output, "x", ZIP_DEFLATED, compresslevel=6) as archive:
            for name, path in payload.items():
                archive.write(path, name)
        with ZipFile(output) as archive:
            if archive.namelist() != list(payload):
                raise ValueError("Unexpected archive contents")
            for name, path in payload.items():
                with archive.open(name) as a, path.open("rb") as b:
                    while True:
                        block = a.read(1024 * 1024)
                        if block != b.read(1024 * 1024):
                            raise ValueError(f"Verification failed: {name}")
                        if not block:
                            break
        output.rename(target)
    print(f"Verified {len(payload)} files, {target.stat().st_size:,} bytes")
    print("Release", target)
    print("SHA256", hashlib.sha256(target.read_bytes()).hexdigest())


if __name__ == "__main__":
    publish()
