"""Embed the edited PATCH audio, losslessly. Only the standard library is needed."""
import json, sys, wave
from pathlib import Path
src=Path(__file__).resolve().parents[1]/"audio"/"patch"
cues=json.loads((src/"Cues.json").read_text())
assert len(cues)==25 and all(len(row)==(1 if i<16 else 3 if i<21 else 5) for i,row in enumerate(cues))
with Path(sys.argv[1]).open('w',encoding='ascii') as out:
    def emit(tag,channels,frames):
        with wave.open(str(src/(tag+".wav")),'rb') as w:
            assert (w.getframerate(),w.getsampwidth(),w.getnchannels(),w.getnframes())==(44100,2,channels,frames),tag
            data=w.readframes(frames)
        frame=channels*2
        assert len(data)==frame*frames and data[:frame]+data[-frame:]==bytes(2*frame)
        out.write("alignas(4) static const char "+("Field" if tag=="Hardware" else tag)+"[] =\n")
        lit=['\\x%02x'%i for i in range(256)]
        for i in range(0,len(data),256):
            out.write('"'+''.join(lit[b] for b in data[i:i+256])+'"\n')
        out.write(';\n')
    emit('Hardware',1,sum(map(sum,cues)))
    out.write('static const unsigned indexTable[][6]={\n')
    first=0
    for row in cues:
        out.write('{'+','.join(map(str,[first,*row]))+'},\n')
        first+=sum(row)
    out.write('};\n')
    for tag in ('Optic','Razor','Heel','Weave','Cooler'):
        emit(tag,2,round(4.72*44100))
