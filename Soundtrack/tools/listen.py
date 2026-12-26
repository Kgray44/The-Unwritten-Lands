"""Print prominent pitches in selected intervals, in semitones. Times in source audio seconds."""
import numpy as np, soundfile as sf,sys
from scipy.signal import find_peaks
from pathlib import Path
def inspect(path,s,e,step):
    with sf.SoundFile(path) as f:
        rate=f.samplerate
        s=max(.12,s)
        f.seek(round((s-.12)*rate))
        x=f.read(round((e-s+.32)*rate),always_2d=True,fill_value=0).mean(axis=1)
    for t in np.arange(s,e,step):
        y=x[round((t-s)*rate):round((t-s+.24)*rate)]
        a=abs(np.fft.rfft(y*np.hanning(len(y)),rate))[:1500]
        peaks=find_peaks(a,distance=11)[0]
        peaks=sorted((i for i in peaks if i>42),key=lambda i:-a[i])[:6]
        v=max(a)
        print(f'{t:05.2f}',round(20*np.log10(v/len(y)+1e-10)), ' '.join('%d%s'%(round(69+12*np.log2(i/440)),'' if a[i]>.55*v else '.' if a[i]>.27*v else '-') for i in peaks if a[i]>.13*v))
if __name__=='__main__':
    inspect(sys.argv[1],*map(float,sys.argv[2:]))
