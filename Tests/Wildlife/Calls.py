"""Find the two original calls in a stereo master mix, independently of log events.
Only reports a candidate. Compare against the time-reversed control and listen.
"""
from pathlib import Path
import sys
import wave
import numpy as np


def pcm(file):
    with wave.open(str(file), "rb") as src:
        assert src.getsampwidth()==2
        assert src.getnframes()<=src.getframerate()*150
        data = np.frombuffer(src.readframes(src.getnframes()),dtype="<i2").astype(float)
        return src.getframerate(), data.reshape((-1,src.getnchannels()))/32768.


def signature(samples,rate):
    # Overlapping Hann windows. Compare chirp contours after rejecting
    # steady ambience. Keep the full mix unchanged for independent review.
    n,step=round(.032*rate),round(.012*rate)
    f=np.fft.rfftfreq(n,d=1./rate)
    bands=(f>=390)&(f<=6000)
    x=np.lib.stride_tricks.sliding_window_view(samples,n)[::step]
    a=abs(np.fft.rfft(x*np.hanning(n),axis=-1)[:,bands])
    floor=np.maximum(1.e-5,np.median(a,axis=0))
    a=np.maximum(0.,np.log(a/floor+1.e-6)-1.1)
    a/=np.maximum(1.,np.linalg.norm(a,axis=1,keepdims=True))
    return a


def score(mix, source, rate):
    # Matched filter on 12 ms time steps with nearest allowed varispeed.
    best=(0.,0.,0.)
    for pitch in np.arange(.91,1.081,.01):
        ref=np.interp(np.arange(0.,len(source),pitch),np.arange(len(source)),source)
        sig=signature(ref,rate)
        bins=len(mix)-len(sig)+1
        if bins<=0:
            continue
        matches=np.zeros(bins)
        for k,vector in enumerate(sig):
            idx=np.argpartition(vector,-5)[-5:]
            matches+=np.einsum('ij,j->i',mix[k:k+bins,idx],vector[idx])
        frame=matches.argmax()
        best=max(best,(matches[frame]/len(sig),frame*.012,pitch))
    return best


if __name__=="__main__":
    rate,mix=pcm(sys.argv[1])
    channels=[signature(x,rate) for x in mix.T]
    for name in ("SW_Gull","SW_Thrush"):
        sr,raw=pcm(Path(__file__).resolve().parents[2]/"Local"/"Wildlife"/(name+".wav"))
        source=np.interp(np.arange(0.,len(raw),sr/rate),np.arange(len(raw)),raw[:,0])
        for i,channel in enumerate(channels):
            match,t,pitch=score(channel,source,rate)
            control=score(channel,source[::-1],rate)[0]
            print(f"{name} channel {i} {t:.3f} s candidate {match:.3f} pitch {pitch:.2f} reverse {control:.3f}")
