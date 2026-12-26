"""Fit a smooth, bounded ensemble fader to a prior MIDI bounce, exporting CC11 points."""
import numpy as np, csv, sys
from pathlib import Path
from scipy.ndimage import gaussian_filter1d
D=Path(sys.argv[1])
data=np.load(sys.argv[2])
a,b,t,keep=(data[k] for k in ('a','b','t','keep'))
def level(x):return np.linalg.norm(x,axis=1)
error=np.log((level(a)+.01)/(level(b)+.01))
error=np.where(keep,error-np.median(error[keep]),0)
# Bound the boost and cut, smooth over neighboring attacks, hold through silence.
ride=gaussian_filter1d(np.clip(error,-.62,.62),1.42)*.86
if '--refine' in sys.argv:
    points=np.loadtxt(D/'expression.csv',delimiter=',',skiprows=1)
    ride=np.log(np.interp(t,*points.T)/78)+.65*ride
if '--smooth' in sys.argv:
    ride=gaussian_filter1d(ride,.82)
cc=np.rint(np.clip(78*np.exp(ride),44,125)).astype(int)
with (D/'expression.csv').open('w',newline='') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow(['second','cc11'])
    w.writerow([0,cc[0]])
    for i in range(1,len(cc)-1):
        if cc[i]!=cc[i-1] or cc[i]!=cc[i+1]:
            w.writerow([round(t[i],3),cc[i]])
