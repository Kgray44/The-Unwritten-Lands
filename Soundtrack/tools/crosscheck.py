"""Secondary diagnostics on stereo PCM. No tuning or time alignment is applied here."""
import sys,csv
import numpy as np,soxr,soundfile as sf
def features(path):
    x,r=sf.read(path,dtype='float32',always_2d=True)
    assert x.shape[1]==2
    x=soxr.resample(x,r,24000)
    # Different from the primary pitch diagnostic. 125 ms, no overlap, both channels.
    blocks=x[:len(x)//3000*3000].reshape(-1,3000,2)
    power=np.mean(blocks**2,axis=1)
    bands=[30,80,160,315,630,1250,2500,5000,10000]
    mag=np.abs(np.fft.rfft(blocks*np.hanning(3000)[None,:,None],axis=1))
    energy=np.stack([np.sqrt(np.sum(mag[:,round(l/8):round(h/8)]**2,axis=1)) for l,h in zip(bands,bands[1:])],axis=1)
    return np.sqrt(power),energy
def metrics(x,y):
    rms,a=x; test,b=y
    n=min(len(a),len(b))
    assert abs(len(a)-len(b))<=1
    mask=rms[:n].mean(axis=1)>rms.max()*.00316
    r=[np.corrcoef(rms[:n,j][mask],test[:n,j][mask])[0,1] for j in range(2)]
    v,w=[m[:n][mask].reshape(mask.sum(),-1) for m in [a,b]]
    s=(v*w).sum(axis=1)/np.maximum(np.linalg.norm(v,axis=1)*np.linalg.norm(w,axis=1),1e-9)
    return [mask.sum(),*[round(float(z),5) for z in (*r,s.mean())]]
if __name__=='__main__':
    x=features(sys.argv[1])
    with open(sys.argv[2],'w',newline='') as out:
        w=csv.writer(out,lineterminator='\n')
        w.writerow(['render','blocks','rms_left_r','rms_right_r','stereo_band_cosine'])
        for pair in sys.argv[3:]:
            label,path=pair.split('=',1)
            values=metrics(x,features(path))
            w.writerow([label,*values]);print(label,*values)
