"""Independent arithmetic replay, not compiled C++ or native rendered motion."""
import math,sys
from pathlib import Path
from BermudaNativeBottomFixture import exact
N=762
frac=lambda v:v-math.floor(v)
def offset(i,x,y,h,s,t):
    if h==0 or s==0:return 0.,0.
    stiffness=.78+.44*frac((i+1)*.61803398875)
    phase=2*math.pi*frac((i+1)*.754877666+x*.21+y*.13)
    theta=min(.58,max(0,math.atan(.105*s*s/(1+.22*s*s))/stiffness*(.86+.14*math.sin(2*math.pi*(.9+.08*abs(s))*t+phase))))
    bend=theta*min(1,h/.09775)
    return math.copysign(h*math.sin(bend),s),h*(math.cos(bend)-1)
if __name__=='__main__':
    rows=exact(*map(Path,sys.argv[1:4]));all_offsets=[];maxdelta=0.
    for i,(x,y,bx,by) in enumerate(rows):
        assert offset(i,x,y,0,10,.7)==(0.,0.) and offset(i,x,y,.09,0,.7)==(0.,0.)
        a=offset(i,x,y,.09,4.,.7); assert a[0]>0 and a[1]<0 and abs(math.hypot(a[0],.09+a[1])-.09)<1.e-12
        low=offset(i,x,y,.09,-.5,.7);gust=offset(i,x,y,.09,-10,.7);assert gust[0]<low[0]<0 and abs(low[0])<a[0]
        nxt=offset(i,x,y,.09,-10,.7000001);assert math.dist(nxt,gust)<1.e-5
        if all_offsets:maxdelta=max(maxdelta,math.dist(a,all_offsets[-1]))
        all_offsets.append(a)
    maxmove=max(math.hypot(*a) for a in all_offsets);assert maxdelta>.005 and maxmove<.06
    print(f'INDEPENDENT_ARITHMETIC_REPLAY_PASS roots={len(rows)} max_bend={maxmove*100:.4f}cm max_neighbor_delta={maxdelta*100:.4f}cm, actual renderer NOT RUN')
