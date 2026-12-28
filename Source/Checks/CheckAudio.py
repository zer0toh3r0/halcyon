"""Build and run the offline game checks. No external Python packages needed.

Run from the project with python Source/Checks/CheckAudio.py
Use --built for a build made by Ninja's check target.
Each run creates a fresh folder of interleaved stereo float32 at 44100 Hz.
"""
import hashlib
import json
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from array import array

game = Path(__file__).resolve().parents[2]


def main():
    if '--built' not in sys.argv:
        subprocess.run(['ninja', '-j', '3', 'gridlock.exe', 'build/checks.exe'],
                       cwd=game, check=True)
    out = Path(tempfile.mkdtemp(dir=game/'build', prefix='mix-'))
    print('Stereo test captures in', out, flush=True)
    env = dict(os.environ, APPDATA=str(out))
    for k in ('GRIDLOCK_VOICE_TEST', 'GRIDLOCK_CHECK_ARCHIVE', 'GRIDLOCK_CHECK_ANCHORS'):
        env.pop(k, None)

    def run(program, *args, capture=False, **overrides):
        result = subprocess.run(
            [game/program, *args], env=dict(env, **overrides), cwd=out,
            creationflags=subprocess.CREATE_NO_WINDOW, timeout=180,
            stdout=subprocess.PIPE if capture else None, stderr=subprocess.PIPE)
        if result.stderr:
            tag = args[0] if args else ('anchors' if 'GRIDLOCK_CHECK_ANCHORS' in overrides else 'voices')
            (out/(tag + '.txt')).write_bytes(result.stderr)
            # Retain the full report on disk, including all individual anchor checks.
            for line in result.stderr.decode('utf8', errors='replace').splitlines():
                if not line.startswith('POINT ok'):
                    print(line, flush=True)
        result.check_returncode()
        return result

    run('gridlock.exe', GRIDLOCK_VOICE_TEST='1')
    cars = run('build/checks.exe', 'cars', capture=True).stdout.decode('ascii').splitlines()
    bikes = run('build/checks.exe', 'bikes', capture=True).stdout.decode('ascii').splitlines()
    print('\n'.join(cars+bikes), flush=True)
    for scenario in ('street', 'platform', 'radio', 'system', 'extra', 'routes', 'span'):
        print('Checking', scenario, flush=True)
        run('build/checks.exe', scenario)
    if '--anchors' in sys.argv:
        # Initializes the renderer in a hidden window. Needs an OpenGL driver.
        audit = run('gridlock.exe', GRIDLOCK_CHECK_ANCHORS='1')
        if b'AUDIT 0 issues in 427 anchors' not in audit.stderr:
            raise RuntimeError('Expected 399 baseline, 14 HCPD stations and 14 corner posts')

    tracks = sorted(out.glob('*.raw'))
    if len(tracks) != 11:
        raise RuntimeError('Missing capture')
    for track in tracks:
        samples = array('f', track.read_bytes())
        peak = max(map(abs, samples))
        if not all(map(math.isfinite, samples)) or not 0.01 < peak < 1 or len(samples) < 882000:
            raise RuntimeError('Invalid samples in ' + track.name)
        print(f'{track.stem:16} {len(samples)/88200:6.2f} s   sample peak {20*math.log10(peak):6.2f} dBFS')
    if '--weapons' in sys.argv:
        run('build/checks.exe', 'weapon-mix')
        run('build/checks.exe', 'weapon-run', GRIDLOCK_WEAPON_TEST='1')
        run('build/checks.exe', 'weapon-run', GRIDLOCK_WEAPON_TEST='1', GRIDLOCK_WEAPON_FRAMES='1')
    if '--reference' in sys.argv:
        reference = json.loads(Path(__file__).with_name('Reference.json').read_text('utf8'))
        # Only the renders containing altered sound events have a new reference.
        replacements = Path(__file__).with_name('WeaponReference.json')
        if replacements.is_file():
            reference['audio'].update(json.loads(replacements.read_text('utf8')))
        pack = json.loads(Path(__file__).with_name('FleetReference.json').read_text('utf8'))
        if len(cars)!=36 or len(bikes)!=8 or pack['bikes']!=bikes:
            raise RuntimeError('Fleet size or bike meshes differ from the approved roster')
        if reference['vehicles'] + pack['cars'] != cars:
            raise RuntimeError('Vehicle geometry differs from the reviewed meshes')
        for track in tracks:
            if hashlib.sha256(track.read_bytes()).hexdigest() != reference['audio'][track.name]:
                raise RuntimeError('Audio differs from the original release in ' + track.name)
        print('Matched the reference checksums for 18 original cars, 18 new cars, 8 two-wheelers and 11 audio scenes.')


if __name__ == '__main__':
    main()
