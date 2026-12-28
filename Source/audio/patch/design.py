"""Optional offline effects authoring. python -B design.py with NumPy.
The release has the rendered PCM, so rebuilding the game needs no NumPy.
Actions and Power are edits of original Sound effects made for this game.
No note generator or resonant/modal layers. Times in seconds, peak gains.
"""
import numpy as np
from pathlib import Path
import wave,json
root=Path(__file__).resolve().parent
S=44100
rng=np.random.default_rng(746381)
def read(name):
    with wave.open(str(root/(name+'.wav'))) as w:
        return np.frombuffer(w.readframes(w.getnframes()),'<i2').astype('f8')/32768
def write(name,a):
    with wave.open(str(root/(name+'.wav')),'wb') as w:
        w.setparams((2 if a.ndim==2 else 1,2,S,0,'NONE','NONE'))
        w.writeframes((32767*np.clip(a,-1,1)).round().astype('<i2').tobytes())
def unit(a):
    return a/(np.max(np.abs(a))+1e-8)
def contour(a,attack=.004,release=.03):
    x=np.arange(len(a))/S
    env=np.minimum(np.clip(x/attack,0,1),np.clip(x[::-1]/release,0,1))
    return a*(env*env*(3-2*env))
def band(a,lo,hi):
    # Broad, monotone shoulders. No narrow resonances.
    n=len(a)+4096
    f=np.fft.rfftfreq(n,1/S)
    g=1/np.sqrt((1+(lo/np.maximum(.1,f))**4)*(1+(f/hi)**6))
    return np.fft.irfft(np.fft.rfft(a,n)*g,n)[:len(a)]
A=read('Actions')
P=read('Power')
def cut(start,end,rate=1,lo=65,hi=4600,power=False):
    a=(P if power else A)[round(start*48000):round(end*48000)]
    a=np.interp(np.arange(0,len(a),abs(rate)*48000/S),np.arange(len(a)),a)
    if rate<0: a=a[::-1]
    return unit(contour(band(a,lo,hi),.004,min(.044,len(a)/S*.19)))
def vent(d,lo,hi,crest=.2):
    # Soft air from a pressure regulator. No pitch sweeps.
    a=band(rng.standard_normal(round(d*S)),lo,hi)
    return unit(contour(a,d*crest,d*(1-crest)))
def click():
    # 1.5-5 ms filtered broadband grain. No tails.
    n=rng.integers(67,221)
    v=np.convolve(rng.uniform(-1,1,n),[.10,.23,.34,.23,.10],'same')
    return unit(contour(v,.00023,(n-1)/S-.00023))
def lock(i,rate=1):
    a,b=[(.348,.505),(.493,.631),(.614,.837),(1.376,1.661),(1.77,2.1),(2.38,2.685),(3.417,3.717),(3.72,3.977)][i%8]
    return cut(a,b,rate,57,5150)
def motor(d,speed=1,rev=False):
    end=4.997
    start=max(.15,end-d*speed)
    a=cut(start,end,-speed if rev else speed,42,780,True)[:round(d*S)]
    return unit(contour(np.tanh(a*1.72),d*.16,d*.25))
def impact(d=.32,deep=98):
    # Compression body comes from the weighted mechanical recording.
    a=cut(1.38,1.696,.31/d,36,deep)
    return unit(contour(a,.006,d*.8))
def add(at,x,gain,pan=0):
    i=round(S*at)
    stop=min(len(buf),i+len(x))
    if stop<=i:return
    buf[i:stop]+=x[:stop-i,None]*gain*np.array([1-max(0,pan)*.8,1+min(0,pan)*.8])
def short_room(x,wet):
    # Nonrecirculating, damped early reflections and a diffuse finite room IR.
    n=round(S*.34)
    for c in range(2):
        impulse=np.zeros(n)
        for t,g in [(.008,.22),(.021,.17),(.039,.12),(.057,.07)]:
            impulse[int((t+rng.uniform(-.002,.002))*S)]=g
        diffuse=rng.standard_normal(n)*np.linspace(1,0,n)**3
        diffuse[:1010]=0
        impulse=band(impulse+.003*diffuse,122,3900)
        size=len(x)+n
        x[:,c]+=wet*np.fft.irfft(np.fft.rfft(x[:,c],size)*np.fft.rfft(impulse,size),size)[:len(x)]
    return x
def movie(k):
    global buf
    buf=np.zeros((round(4.72*S),2))
    def clamp(t,i,s,g,p=0):
        add(t,lock(i,s),g,p)
        add(t+.009,click(),g*.23,p)
    rate=[0,.97,.86,.72,.69,.79][k]
    # Cut 1. Looming plant, muted relay by the technician, movement under the cut.
    add(0,cut(.35,5.19,1.01,42,450,True),.215)
    add(.03,vent(4.61,88,1050,.61),.051,-.23)
    add(.07,motor(.89,.62,True),.163)
    add(.16,cut(.166,.82,rate*.85),.283,.21)
    clamp(.705,4,.93,.143,-.32)
    # Cut 2. A carriage slides in, brakes, then the part actually hits at 2.04.
    add(.88,vent(.51,95,890,.68),.168,-.25)
    add(1.078,impact(.25,146),.24)
    add(1.127,lock(3,.91),.29,-.29)
    add(1.158,cut(1.60,1.946,-.61,164,3350),.13,.14)
    add(1.273,motor(.744,1.86),.315,-.2)
    add(1.345,vent(.628,210,1770,.78),.118,.25)
    add(1.621,cut(3.21,3.47,-.737,205,2560),.135,.3)
    clamp(1.9,1,1.15,.235,.12)
    # Leave space for the real purchase latch in the one-shot channel.
    add(2.028,impact(.39 if k!=1 else .27,128),.733 if k!=1 else .455)
    add(2.048,vent(.19,113,570,.031),.252)
    add(2.071,motor(.864,1.3,True),.221)
    if k==1:
        clamp(2.143,0,1.29,.214,.18)
        add(2.22,cut(3.273,3.902,1.15),.212,-.23)
        add(3.104,motor(.87,2.53),.303,.19)
        add(3.133,vent(.7,220,1720,.35),.104,-.31)
        clamp(3.445,2,1.17,.264,.14)
    elif k==2:
        for i in range(2):clamp(2.126+.161*i,6+i,.92,.30,.32*(-1)**i)
        add(3.095,cut(.239,.812,1.22),.43,.34)
        add(3.169,vent(.414,290,3190,.64),.33,-.25)
        add(3.415,impact(.33,255),.513)
        clamp(3.449,5,.9,.29)
    elif k==3:
        for t,p in [(2.134,.41),(2.324,-.41)]:clamp(t,5,.69,.364,p)
        add(3.08,cut(1.31,2.085,-1.25,143,2490),.309,-.27)
        add(3.25,vent(.54,175,1820,.28),.152,.26)
        clamp(3.53,7,.82,.313,.32)
        add(3.56,impact(.46,136),.485)
    elif k==4:
        for i in range(3):
            clamp(2.104+.078*i,[0,1,7][i],.91-i*.106,.298,.42*(-1)**i)
        add(2.29,impact(.37,160),.33)
        add(3.066,motor(.87,1.23),.437)
        add(3.175,cut(.25,.834,.671,142,2207),.261,-.31)
        add(3.55,impact(.51,125),.43)
        clamp(3.643,3,.74,.34,.2)
    else:
        add(2.176,cut(1.54,2.078,.64,241,3000),.29,-.3)
        clamp(2.19,4,.76,.213,.17)
        add(2.45,motor(1.87,1.87),.374,-.27)
        add(2.564,motor(1.79,1.72),.31,.27)
        add(2.97,vent(1.42,113,1226,.51),.21,.17)
        clamp(3.34,2,1.02,.244,.11)
    # Pressure dumps to camera left as the driver withdraws.
    add(2.449,vent(.641,421,3425,.192),.157,-.43)
    add(2.53,cut(1.395,1.998,.963,130,3200),.182,-.22)
    add(2.804,vent(.441,153,1290,.46),.137,.34)
    add(3.816,cut(2.842,5.18,-2.79,52,530,True),.268,.09)
    clamp(4.083,4,.768,.208,-.1)
    add(4.106,vent(.484,205,1900,.134),.126,.21)
    mix=short_room(buf,.67)
    mix=np.column_stack([contour(band(z,36,6800),.084,.242) for z in mix.T])
    return .84*unit(np.tanh(1.61*mix))
for k,tag in enumerate(['Optic','Razor','Heel','Weave','Cooler'],1):
    a=movie(k);write(tag,a)
    print(tag,np.round(np.sqrt(np.mean(a.reshape(-1,2)**2)),3))

# Compact hardware sounds, in Signal.hpp order. Latch signatures, UI,
# emergency cutoff, scan and reflex, movement and the blade mechanism.
variants=[]
sounds=[]
def one(k,take):
    global buf
    buf=np.zeros((int(.98*S),2))
    r=1+rng.uniform(-.065,.065)
    if k<6:
        add(0,lock([1,0,6,5,3,7][k],r*[1.22,1.13,.88,.745,.68,.795][k]),.68)
        add(.019,click(),.16)
        add(.006,impact(.209,341 if k==1 else 165),.324)
    elif k<10:
        add(0,lock([1,7,0,3][k-6],r*[1.39,1.23,1,.92][k-6]),.54)
        if k==9:add(.105,lock(2,.79),.31)
        add(.009,click(),.071)
    elif k in (10,11,12,13,14,15,16,17,18):
        add(0,lock([5,2,0,4,6,1,5,7,3][k-10],r*(1.15 if k in (12,13) else .826)),.46)
        if k in (10,11,12,13,14,15):
            add(.004,motor(.8 if k in (10,14) else .49,1.46,k in (10,13,14)),.493)
        if k==10:add(.141,cut(.37,.79,.617,142,1774),.256)
        if k in (12,14):add(.04,vent(.421,248,1792,.44),.21)
        if k==16:add(.057,vent(.226,164,1850,.125),.34)
        if k==17:add(0,impact(.208,214),.633)
        if k==18:add(.067,cut(1.534,2.089,.771),.46)
    elif k<21:
        add(0,cut(.299,.801,r*(1.468 if k==19 else -1.329)),.62)
        add(.069,vent(.244,360,2620,.41),.247)
        add(.226,impact(.171,258),.28)
    elif k<23:
        hit=.159 if k==21 else .221
        add(.002,lock(1,1.36*r),.12)
        add(hit-.122,vent(.292,96,731,.42),.522)
        add(hit-.078,vent(.168,460,3060*r,.42),.32)
        add(hit-.038,vent(.316,52,313,.169),.62)
        add(hit+.16,lock(0,1.28*r),.117)
    elif k==23:
        add(0,impact(.19,310),.71)
        add(.003,vent(.16,177,1544,.056),.43)
        for _ in range(16):add(rng.uniform(.003,.084),click(),.19)
    else:
        add(0,lock(5,.84*r),.62);add(.002,impact(.243,573),.56)
        for i in range(10):add(.00155*i*i,click(),.259-.022*i)
    a=band(short_room(buf,.24).mean(1),43,6700)
    end=min(len(a),np.flatnonzero(abs(a)>.0005)[-1]+512)
    return .68*unit(contour(np.tanh(1.65*a[:end]),.0015,.012))
for i in range(25):
    row=[]
    for j in range(5 if i>=21 else 3 if i>=16 else 1):
        a=one(i,j);sounds.append(a);row.append(len(a))
    variants.append(row)
write("Hardware",np.concatenate(sounds))
(root/"Cues.json").write_text(json.dumps(variants,indent=2)+"\n")
