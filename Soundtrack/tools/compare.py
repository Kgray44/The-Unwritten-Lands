"""Compare independently rendered PCM to the locked mix on one wall clock."""
from pathlib import Path
import numpy as np, soundfile as sf, soxr, csv, sys
from scipy.optimize import nnls
def load(path):
    a,r=sf.read(path,always_2d=True,dtype='float32')
    return soxr.resample(a.mean(axis=1),r,12000)
def profile(x):
    windows=np.lib.stride_tricks.sliding_window_view(x,3360)[::1200]
    f=np.arange(1,1501)*12000/8192
    ix=np.round(69+12*np.log2(f/440)).astype(int)-30
    a=np.zeros((len(windows),72),'f')
    for i in range(0,len(windows),160):
        y=abs(np.fft.rfft(windows[i:i+160]*np.hanning(3360),8192))[:,1:1501]
        for j in range(72):
            if (ix==j).any():a[i:i+len(y),j]=np.max(y[:,ix==j],axis=1)
    return a
def cosine(a,b):
    return np.sum(a*b,axis=1)/np.maximum(1e-8,np.linalg.norm(a,axis=1)*np.linalg.norm(b,axis=1))
def chroma(a):return a.reshape(len(a),6,12).sum(axis=1)
def compare(ref,folder,bars):
    X=load(ref);Y=load(folder/'play.wav')
    assert abs(len(X)-len(Y))<120
    n=min(len(X),len(Y))
    a,b=profile(X[:n]),profile(Y[:n])
    t=.14+.1*np.arange(len(a))
    keep=np.max(a,axis=1)>np.max(a)*.00316
    c=cosine(a,b);d=cosine(chroma(a),chroma(b))
    e=np.linalg.norm(a,axis=1);h=np.linalg.norm(b,axis=1)
    spans=[(0,n/12000,'All')]
    cues=[(float(r['start']),r['cue']) for r in csv.DictReader(open(bars)) if r['cue']]+[(n/12000,'End')]
    spans.extend((x,y,l) for (x,l),(y,_) in zip(cues,cues[1:]))
    spans.extend([(15,20,'Pickup'),(82,88,'Ascent join'),(98,105,'Hold and release'),(159,166,'Harp bridge')])
    with (folder/'metrics.csv').open('w',newline='') as fp:
        w=csv.writer(fp,lineterminator='\n')
        w.writerow('section from to frames spectrum chroma envelope_r'.split())
        for x,y,l in spans:
            mask=(t>=x)&(t<y)&keep
            vals=[round(float(z),4) for z in (c[mask].mean(),d[mask].mean(),np.corrcoef(e[mask],h[mask])[0,1])]
            w.writerow([l,round(x,3),round(y,3),mask.sum(),*vals])
            print(l,*vals)
    np.savez(folder/'inspect.npz',a=a,b=b,t=t,keep=keep)
    from scipy.ndimage import gaussian_filter1d
    g=np.log((e+.01)/(h+.01))
    g=np.where(keep,g-np.median(g[keep]),0)
    ratio=np.exp(.55*gaussian_filter1d(np.clip(g,-.73,.65),2.4))
    np.savetxt(folder/'Gain.csv',np.stack([t,ratio],axis=1),delimiter=',',fmt='%.10f',header='time,multiplier',comments='')
    if '--fit' in sys.argv:
        A=np.stack([profile(np.load(f))[:len(a)] for f in sorted(folder.glob('*.npy'),key=lambda x:int(x.stem))],axis=-1)
        W=1/(np.linalg.norm(a,axis=1)+np.max(a)*.03)
        def fit(mask):
            z=(A[mask]*W[mask,None,None]).reshape(-1,A.shape[-1])
            q=(a[mask]*W[mask,None]).ravel()
            return nnls(z.astype(float),q.astype(float))[0]
        gains=fit(keep)
        print('relative mix',np.round(gains/np.median(gains),2))
        for x,y,l in spans[1:17]:
            local=fit(keep&(t>=x)&(t<y))
            print(l[0],' '.join('%d:%.2f'%(i+1,z/np.median(gains)) for i,z in enumerate(local) if z>.001 and z<np.median(gains)*5))
if __name__=='__main__':compare(sys.argv[1],Path(sys.argv[2]),sys.argv[3])
