"""Independent playback from MIDI + multisamples. No stems or reference input."""
from pathlib import Path
import numpy as np, mido, soxr, soundfile as sf, lameenc
from scipy.signal import fftconvolve, butter, sosfilt
import sys,csv,json,functools
from collections import defaultdict
src=Path(sys.argv[1])
S=Path(sys.argv[2])
out=Path(sys.argv[3])
out.mkdir(parents=True,exist_ok=True)
rate=32000
parts={int(x['id']):x for x in csv.DictReader(open(src.parent/'parts.csv',encoding='utf-8-sig'))}
f=mido.MidiFile(src)
N=round(rate*f.length)
mix=np.zeros((N,2),'f')
bank=defaultdict(list)
for path,(root,v,n,*_) in json.loads((Path(__file__).with_name('libinfo.json')).read_text()).items():
    if n is not None:
        root=n if path.endswith('.ogg') or any(s in path for s in ['Steinway','/Harp/','Solo Violin']) else n+12
    for s in {x['sample'] for x in parts.values()}|{'tenor_lower','tenor_higher','roll2_cresc'}:
        if s in path: bank[s].append((root,v,path))
@functools.lru_cache(140)
def sample(path,shift):
    a,r=sf.read(S/path,dtype='float32',always_2d=True)
    a=soxr.resample(a.mean(axis=1),r,rate*2**(-shift/12))
    a=sosfilt(butter(2,33,fs=rate,btype='high',output='sos'),a).astype('f')
    env=np.mean(a[:len(a)//160*160].reshape(-1,160)**2,axis=1)**.5
    offset=max(0,np.argmax(env>env.max()*.055)-2)
    return a[160*offset:]/max(1e-6,np.mean(np.sort(env)[-24:]**2)**.5)
def decode(tr):
    a=mido.MidiFile(ticks_per_beat=f.ticks_per_beat,tracks=[f.tracks[0],tr])
    t=0; down={}
    for m in a:
        t+=m.time
        if m.type=='control_change' and m.control==11:
            controls.append((t,m.value))
        if m.type=='note_on' and m.velocity:
            assert m.note not in down
            down[m.note]=(t,m.velocity)
        elif m.type in ('note_off','note_on'):
            b,v=down.pop(m.note)
            yield b,t-b,m.note,v
    assert not down
for tr in f.tracks[1:]:
    k=int(tr.name[:2]); part=parts[k]; pan=float(part['pan'])
    y=np.zeros(N,'f')
    sustain=k in (3,4,9,10,11,12,15,16,20,21,22,23,24)
    controls=[]
    hits=defaultdict(int)
    for t,d,p,v in sorted(decode(tr)):
        s=part['sample']
        if k in (17,25) and p>36:s='tenor_lower' if p<=45 else 'tenor_higher'
        # The vibrato C sample emphasizes its second harmonic. Keep the flute in one register.
        if k==3 and 71<=p<=73:s='Flute/susNV'
        if k==19 and d>.52:s='roll2_cresc'
        vel=2 if k in (1,2,15,7,13,20) or (k not in (3,4) and v>69) else 1
        if k in (1,2) and v>70:vel=3
        def cost(x):return 0 if part['clef']=='P' else abs(x[0]-p)+.83*abs(vel-x[1])
        best=min(map(cost,bank[s]))
        opts=[x for x in bank[s] if cost(x)==best]
        r,_,path=opts[hits[s,p]%len(opts)];hits[s,p]+=1
        shift=p-r if part['clef']!='P' else (p-43 if s=='tenor_lower' else p-47 if s=='tenor_higher' else 0)
        if k==25:shift=-8 if p==36 else -6
        if k==16 and v>78 and 104<t<130:
            r,_,path=min(bank[s],key=lambda x:abs(x[0]-p)+.69*abs(x[1]-3))
            shift=p-r
        a=sample(path,shift)
        if sustain:
            env=np.mean(a[:min(len(a)//160,80)*160].reshape(-1,160)**2,axis=1)
            a=a[160*int(np.clip(np.argmax(env>.30*env.max())-9,0,18)):]
        if s=='roll2_cresc':a=a[max(0,np.argmax(abs(a))-round(d*rate)):]
        tail=.18 if sustain else 3.9 if k==19 else 1.45 if k in (17,25) else .74 if k in (1,2,6,7,8) else .26
        if k==1 and t>220:tail=3.6
        if k==25:tail=2.1
        # Attack compensation in seconds by part, preserving the exported beat map.
        timing={1:.021,2:.012,3:.005,4:.018,5:.011,9:.011,16:-.018,20:-.023,21:-.023,22:-.039,23:-.046,24:-.04,25:-.027}
        i=max(0,round((t+timing.get(k,0)-(.012 if sustain else .003))*rate))
        n=min(N-i,len(a),round(rate*(d+tail)))
        z=np.arange(n,dtype='f')/rate
        w=np.minimum(1,z/(.11 if s=='roll2_cresc' else .012 if sustain else .002))
        w*=np.exp(-np.maximum(0,z-d)*3.8/tail)*np.minimum(1,(z[-1]-z)/.045)
        if sustain:w*=np.interp(z/d,[0,.24,.6,1],[.8,1,1.04,.87])
        if k==24 and 187.5<t<190:w*=np.interp(z,[0,.24,1.15,1.6,2.2],[.9,1.03,.99,.57,.24])
        sound=a[:n]
        if k==24 and t>142 and p<=45:
            # Reinforce the played pitch using only MIDI and the bowed envelope.
            sound=.85*sound+(1.29 if t<150 else .66)*np.sin(2*np.pi*440*2**((p-69)/12)*z)*np.minimum(1,z/.065)
        if k==24 and 147<t<148:
            w*=np.interp(z,[0,1,2,3.4],[1,.94,.58,.22])
        if k==24 and 188.2<t<189:
            w*=np.interp(z,[0,.23,.6,1.1],[1,1,1.32,1.15])
        if k==21 and 82<t<83:
            w*=np.interp(z,[0,.25,.7,1.3],[1,.87,.85,1.1])
        if k==25:
            # Layer a short, falling drum resonance under the acoustic hit.
            base=58 if p==36 or 165<t<166.3 else 65
            phase=2*np.pi*(base*z+1.55*(1-np.exp(-z/.053)))
            sound=.64*sound+1.66*np.sin(phase)*np.exp(-z*2.9)
        if k in (21,23) and (187<t<191 or 163<t<164.2):
            sound=.61*sound+1.12*np.sin(2*np.pi*440*2**((p-69)/12)*z)*np.minimum(1,z/.064)
        if k in (3,21) and (k==3 or t<86):
            # Round the exposed flute and cello tone by reinforcing the fundamental.
            phase=2*np.pi*440*2**((p-69)/12)*z+.14*np.sin(2*np.pi*5.1*z)
            sound=.84*sound+.55*np.sin(phase)*np.minimum(1,z/.055)
        if k==22 and p>=57 and (t>144 or 78<t<82):
            # Preserve the fundamental through the tutti.
            phase=2*np.pi*440*2**((p-69)/12)*z+.18*np.sin(2*np.pi*5.2*z)
            sound=.79*sound+.83*np.sin(phase)*np.minimum(1,z/.056)
        y[i:i+n]+=sound*w*(v/75)**1.25
    y*=float(part['level'])
    if controls:
        # Interpolate CC11 on the shared 0-127 range, before hall returns.
        pos,val=np.asarray(controls).T
        y*=np.interp(np.arange(N),pos*rate,val/127)
    if '--cache' in sys.argv:np.save(out/f'{k}.npy',soxr.resample(y,rate,12000))
    mix+=y[:,None]*np.sqrt([1-pan,1+pan])
for j,side in enumerate(('FL','FR')):
    ir,r=sf.read(S/'hall'/f'Main_ORTF_M0{j+1}_S11_{side}.wav',dtype='float32')
    ir=soxr.resample(ir.ravel(),r,rate)[:int(rate*2.7)]
    ir/=np.linalg.norm(ir)
    mix[:,j]+=.36*fftconvolve(mix[:,j],ir)[:N]
mix*=.092/np.std(mix)
mix=np.tanh(mix*1.17)*.96
mix[-rate:]*=np.linspace(1,0,rate)[:,None]
sf.write(out/'play.wav',mix,rate)
enc=lameenc.Encoder()
enc.set_bit_rate(160);enc.set_in_sample_rate(rate);enc.set_channels(2);enc.set_quality(1)
(out/'play.mp3').write_bytes(enc.encode((mix*32767).astype('<i2').tobytes())+enc.flush())
print(src,len(mix)/rate,'seconds',float(abs(mix).max()))
