"""Convert the checked-in 48 kHz mono source bank to a private compiler include."""
import hashlib
import json
from pathlib import Path
import struct
import sys
import wave

manifest, target = map(Path, sys.argv[1:])
lines = ['// Generated from weapons/samples/manifest.json.']
for item in json.loads(manifest.read_text(encoding="utf-8")):
    path = manifest.parent / item['file']
    if hashlib.sha256(path.read_bytes()).hexdigest() != item['sha256']:
        raise ValueError(f'Update the sample manifest for {path.name}')
    with wave.open(str(path)) as w:
        if (w.getframerate(), w.getnchannels(), w.getsampwidth()) != (48000, 1, 2):
            raise ValueError(f'Expected 48 kHz mono PCM16 in {path.name}')
        pcm = struct.unpack('<%dh' % w.getnframes(), w.readframes(w.getnframes()))
    if max(map(abs, pcm)) >= 32767 or max(map(abs, pcm)) < 2048:
        raise ValueError(f'Check sample peaks in {path.name}')
    lines.append('constexpr short ' + item['name'] + '[] = {')
    for start in range(0, len(pcm), 32):
        lines.append(','.join(map(str, pcm[start:start+32])) + ',')
    lines.append('};')
target.write_text('\n'.join(lines)+'\n', encoding='ascii')
