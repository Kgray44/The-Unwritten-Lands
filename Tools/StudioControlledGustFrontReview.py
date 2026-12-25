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
def verify(log,proof,active):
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
    return {"actual_controlled_owner_fixture":True,"seed":SEED,"epoch":epoch,"active":active,"max_input_error":worst,"samples":len(t),"flow_solved":False,"sail_load_qualified":False}
