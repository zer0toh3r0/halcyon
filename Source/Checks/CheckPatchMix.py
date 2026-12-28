"""Audit the five live game mixer prints from CheckHardware.py. Requires NumPy.
Look for persistent tonal HF tails, in addition to listening to the mix.
Uses a wide tolerance for the stereo playback device, rejects silence, mono,
overloads or a missing contact peak. Run with the HardwareQA directory.
"""
from pathlib import Path
import sys, wave, json
import numpy as np

def tonal_run(a):
    # 23 ms analysis windows, 5.8 ms hop. Look for an audible dominant narrow
    # peak that holds the same frequency through three successive windows.
    n=1024
    x=np.lib.stride_tricks.sliding_window_view(a,n)[::256]
    f=np.fft.rfftfreq(n,1/44100)
    p=abs(np.fft.rfft(x*np.hanning(n),axis=1))**2
    p=p[:,(f>=1500)&(f<=9000)]
    k=np.argmax(p,axis=1)
    peak=np.max(p,axis=1)
    loud=(peak>(n*.00115)**2)&(peak>.43*p.sum(axis=1))
    stable=(loud[1:]&loud[:-1])&(abs(np.diff(k))<=1)
    return int(np.sum(stable[1:]&stable[:-1]))

def main(root):
    # Check every variant individually. Testing a joined file could mistake
    # a boundary between two one-shots for sustained energy.
    samples=Path(__file__).resolve().parents[1]/"audio"/"patch"
    lengths=json.loads((samples/"Cues.json").read_text())
    with wave.open(str(samples/"Hardware.wav"),'rb') as f:
        pcm=np.frombuffer(f.readframes(f.getnframes()),'<i2').astype('f8')/32768
    off=0
    for i,row in enumerate(lengths):
        for j,size in enumerate(row):
            a=pcm[off:off+size]
            assert a[0]==a[-1]==0 and .3<abs(a).max()<.7 and tonal_run(a)==0,(i,j)
            off+=size
    assert off==len(pcm) and len(lengths)==25
    print(len(lengths),"field effects,",sum(map(len,lengths)),"variants, clean endpoints and no sustained HF tonal runs.")
    prints=[]
    for i,name in enumerate(('Split Second','Razors','Springheel','Underweave','Cold Loop'),1):
        a=np.fromfile(root/f'room-{i}.f32',dtype='<f4').reshape(-1,2)
        assert len(a)==306*735 and np.all(np.isfinite(a))
        s=a[:282*735]
        rms=np.sqrt(np.mean(s*s))
        side=np.sqrt(np.mean((s[:,0]-s[:,1])**2))
        pk=abs(s).max()
        impact=abs(s[round(2.025*44100):round(2.24*44100)]).max()
        run=sum(tonal_run(ch) for ch in s.T)
        print(f'{name:14s} peak {pk:.4f} RMS {rms:.4f} L-R {side:.4f} lock {impact:.4f}  HF tonal runs {run}')
        assert .05<pk<.95 and .018<rms<.27 and side>.001 and impact>.09 and run==0,name
        prints.append(s)
    for i,a in enumerate(prints):
        for b in prints[:i]:
            assert np.mean(abs(a-b))>.003
    print('Five distinct, finite stereo captures passed.')

if __name__=="__main__":
    main(Path(sys.argv[1]))
