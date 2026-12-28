"""Audit all Nightwatch law machine assets in isolation, with no renderer or profile."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from CheckFleet import run, value, game, checks


def main():
    target = game / "build"
    target.mkdir(exist_ok=True)
    with TemporaryDirectory(prefix="mechanical-", dir=target) as folder:
        probe = Path(folder) / "probe.exe"
        run(["g++", *value(r"^flags = (.+)"), "-O1", "-static", checks / "MachineMeshes.cpp",
             game / "Source/hcpd/MachineModel.cpp", "-o", probe])
        result = subprocess.run([probe], cwd=folder, capture_output=True, text=True,
                                creationflags=subprocess.CREATE_NO_WINDOW)
        print(result.stdout + result.stderr, end="")
        result.check_returncode()


if __name__ == "__main__":
    main()
