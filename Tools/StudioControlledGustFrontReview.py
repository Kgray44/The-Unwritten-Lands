"""Strict separate private scenario gate; ordinary gust review remains unchanged."""
import math,re
SEED=0x4d83a21b
SPEED=math.sqrt(10.)
UX,UY=3./SPEED,1./SPEED
def smooth(x):
    x=max(0.,min(1.,x));return x*x*(3.-2*x)
def envelope(x,y,age):
    if not all(map(math.isfinite,(x,y,age))) or not 0<=age<=24:return 0.
    behind=SPEED*age-(x*UX+y*UY)
    across=-x*UY+y*UX-((((SEED>>16)&255)/255.-.5)*4.)
    return smooth(behind/2)*smooth((12.-behind)/2)*smooth((24.-abs(across))/4)*smooth((24.-age)/2)
def verify(log,proof,active,strong=False):
    """Actual owner samples must match exactly declared moving pulse; optics
    remain independent and cannot be inferred from this input check."""
    rows=re.findall(r"STUDIO_CONTROLLED_GUST_FRONT_ARM seed=(\d+) clock=([0-9.]+) origin_m=0,0 direction=3,1 advection_ms=([0-9.]+) length_m=12 width_m=48 active=([01]) owner_input=1 flow_solved=0",log)
    assert len(rows)==1
    seed,epoch,speed,live=rows[0];epoch=float(epoch)
    assert int(seed)==SEED and abs(float(speed)-SPEED)<1e-6 and int(live)==int(active)
    assert proof["corridor"] and len(proof["gust"])==3
    t=proof["times_s"];assert len(t)>=100 and abs(t[0]-epoch)<.2 and t[-1]-epoch>=23.5
    x,y=proof["corridor"]["start_m"]
    worst=0.
    for i,v in enumerate(proof["gust"]):
        assert len(v)==len(t)
        for ts,obs in zip(t,v):
            expected=envelope(x+8*i*UX,y+8*i*UY,ts-epoch) if active else 0.
            worst=max(worst,abs(obs-expected))
    assert worst<.0002
    result={"actual_controlled_owner_fixture":True,"seed":SEED,"epoch":epoch,"active":active,"max_input_error":worst,"samples":len(t),"flow_solved":False,"sail_load_qualified":False}
    strength=re.findall(r"STUDIO_CONTROLLED_GUST_STRENGTH seed=(\d+) fraction=([0-9.]+) model=shared_living_air active=([01]) owner_input=1",log)
    if not strong:
        assert not strength,"Strong native evidence cannot masquerade as gentle"
        return result
    assert len(strength)==1,"Missing explicit strong shared-owner input"
    s,f,a=strength[0];assert int(s)==SEED and abs(float(f)-.80)<1.e-9 and int(a)==int(active)
    peaks=[];display_peaks=[];max_prediction_error=[]
    for k in range(3):
        owner=proof["owner_speed_ms"][k];display=proof["display_speed_ms"][k];gust=proof["gust"][k]
        assert len(owner)==len(display)==len(gust)==len(t)
        assert all(math.isfinite(v) and v>=0 for v in (*owner,*display))
        peak=max(owner);shown=max(display);peaks.append(peak);display_peaks.append(shown)
        if not active:
            assert peak<.01 and shown<.01,"Calm control manufactured wind"
            max_prediction_error.append(0.)
            continue
        quiet=[v for v,g,ts in zip(owner,gust,t) if g<.05 and ts-epoch<4.]
        pulse=[v for v,g in zip(owner,gust) if g>=.65]
        assert len(quiet)>=8 and len(pulse)>=8
        # Actual preselected open-water stations; strong fixture must be
        # physically realized, not merely declared. Shelter can prevent
        # this and causes a hold, not an amplitude change or cherry-pick.
        assert all(2.8<=v<=3.4 for v in quiet)
        assert 4.8<=peak<=6.3 and 4.6<=shown<=6.3
        assert sum(pulse)/len(pulse)>4.5
        baseline=sum(v/(1.+.8*g) for v,g,ts in zip(owner,gust,t) if g<.05 and ts-epoch<4.)/len(quiet)
        deviation=max(abs(v-baseline*(1.+.8*g)) for v,g in zip(owner,gust))
        assert deviation<.10,"Actual local owner not coherent with declared strong physical input"
        max_prediction_error.append(deviation)
    result.update(gust_fraction_max=.8,owner_peak_ms=peaks,display_peak_ms=display_peaks,strong_shared_owner_realized=True,max_owner_prediction_error_ms=max_prediction_error)
    return result
