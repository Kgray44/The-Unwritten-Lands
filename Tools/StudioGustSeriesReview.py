"""Offline conservative time-series review; no prediction or native invocation."""
import math
from statistics import mean,stdev
STATIONS=((16.,8.),(24.,8.),(32.,16.))
def crossing(t,v,baseline,threshold,hold=2):
    """Return bracket for first sustained threshold crossing, not point estimate."""
    for i in range(1,len(v)-hold+1):
        if i<baseline or v[i-1]>=threshold:continue
        if all(x>=threshold for x in v[i:i+hold]):return (t[i-1],t[i])
    return None
def correlation(a,b):
    if len(a)!=len(b) or len(a)<8:return None
    aa=mean(a);bb=mean(b);x=[v-aa for v in a];y=[v-bb for v in b]
    div=math.sqrt(sum(v*v for v in x)*sum(v*v for v in y))
    return sum(p*q for p,q in zip(x,y))/div if div>1e-12 else None
def first_front(times,gust,minimum_baseline=10):
    """Require quiet lead-in, ordered sustained rises, and comparable shape.
    A shared owner scalar has no feature ID: even passing is a candidate front,
    not proof a physical boat or sheet load was measured.
    """
    if len(gust)!=3 or len(times)<minimum_baseline+15 or any(len(v)!=len(times) for v in gust):return None
    if any(not .04<=b-a<=.18 for a,b in zip(times,times[1:])):return None
    gates=[max(.35,mean(v[:minimum_baseline])+.20) for v in gust]
    if any(max(v[:minimum_baseline])>=g for v,g in zip(gust,gates)):return None
    on=[crossing(times,v,minimum_baseline,g,3) for v,g in zip(gust,gates)]
    if any(v is None for v in on) or not(on[0][1]<on[1][0]<on[1][1]<on[2][0]):return None
    # Compare actual measured local shape after each station's onset using
    # the same sample count; do not assume advection speed or extrapolate.
    idx=[times.index(v[1]) for v in on];n=min(15,*(len(times)-i for i in idx))
    shapes=[v[i:i+n] for v,i in zip(gust,idx)]
    scores=[correlation(shapes[0],shapes[i]) for i in (1,2)]
    if any(v is None or v<.65 for v in scores):return None
    return {'onset_brackets_s':on,'thresholds':gates,'measured_shape_correlations':scores,'front_candidate_only':True}
def optical_lead(frame_intervals,roughness,front,baseline=8):
    """Conservative ambient roughness proxy; optical review still required.
    Use screenshot completion time as latest possible cue, actual wind
    prior-sample time as earliest possible boat arrival. No lag subtraction:
    the display has already been delayed when it was rendered.
    """
    if not front or len(roughness)!=len(frame_intervals) or len(roughness)<baseline+5:return None
    if any(b<a or b-a>.25 for a,b in frame_intervals):return None
    if any(b[0]<=a[1] or b[0]-a[0]>.40 for a,b in zip(frame_intervals,frame_intervals[1:])):return None
    base=roughness[:baseline];gate=max(mean(base)+3*stdev(base),mean(base)*1.15,mean(base)+.002)
    cue=crossing([x[0] for x in frame_intervals],roughness,baseline,gate,3)
    if cue is None:return None
    idx=[x[0] for x in frame_intervals].index(cue[1])
    earliest_boat=front['onset_brackets_s'][2][0];latest_cue=frame_intervals[idx][1]
    # Cue must follow or overlap actual upstream passage, not generic high
    # background texture or arbitrary optical flicker.
    if latest_cue<front['onset_brackets_s'][0][0] or frame_intervals[idx][0]>front['onset_brackets_s'][2][1]:return None
    lead=earliest_boat-latest_cue
    return {'threshold':gate,'cue_bracket_s':(frame_intervals[idx-1][0],latest_cue),'downstream_wind_bracket_s':front['onset_brackets_s'][2], 'conservative_lead_s':lead,'positive_lead_candidate':lead>0.,'manual_material_and_reflection_review_required':True,'sail_load_qualified':False}

def parse_actual(log,profile):
    """Actual native logs and finished frame files, independent of screenshot request."""
    import re,hashlib
    from pathlib import Path
    import numpy as np
    from PIL import Image,ImageDraw
    raw=log.read_text(errors="replace")
    assert not re.search("STUDIO_COVERAGE FAIL|Fatal error|GPU Crashed|DXGI_ERROR_DEVICE_(HUNG|REMOVED)",raw)
    def rows(name):
        return [dict(re.findall(r"([a-zA-Z0-9_]+)=([^ ]+)",m)) for m in re.findall(name+r" ([^\r\n]+)",raw)]
    start,end=rows("STUDIO_GUST_SERIES_BEGIN"),rows("STUDIO_GUST_SERIES_END")
    assert len(start)==len(end)==1 and start[0]["fixed_camera"]==end[0]["fixed_camera"]=="1" and end[0]["visual_lead_qualified"]=="0"
    uploads=rows("STUDIO_WATER_LOCAL_AIR_UPLOAD");assert len(uploads)>=2
    stations=rows("STUDIO_GUST_STATION")
    telemetry_start,telemetry_end=rows("STUDIO_GUST_TELEMETRY_BEGIN"),rows("STUDIO_GUST_TELEMETRY_END")
    if telemetry_start or telemetry_end:
        assert len(telemetry_start)==len(telemetry_end)==1 and telemetry_start[0]["authoritative_world_tick"]==telemetry_end[0]["authoritative_world_tick"]=="1"
        assert not rows("STUDIO_GUST_TELEMETRY_REJECT") and start[0].get("first_person")=="1"
        assert abs(float(telemetry_start[0]["clock"])-float(start[0]["clock"]))<=.001 and abs(float(telemetry_end[0]["clock"])-float(end[0]["clock"]))<=.001
        assert len(stations)==3*int(telemetry_end[0]["samples"])
    else:
        assert len(stations)==3*int(end[0]["samples"])
    ticks=[stations[i:i+3] for i in range(0,len(stations),3)]
    times=[];gust=[[],[],[]];speed=[[],[],[]];display=[[],[],[]];identity=None;origin=None;fallback=0
    for tick in ticks:
        assert [x["station"] for x in tick]==["0","1","2"] and len({x["clock"] for x in tick})==1
        times.append(float(tick[0]["clock"]))
        for i,x in enumerate(tick):
            assert tuple(map(float,x["xy_m"].split(",")))==STATIONS[i] and x["gpu_pixels_verified"]==x["flow_solved"]=="0"
            id_=tuple(x[k] for k in ("world","terrain","weather","canopy"));identity=identity or id_;assert id_==identity
            gust[i].append(float(x["owner_gust"]));speed[i].append(math.hypot(*map(float,x["owner_wind"].split(","))))
            if x["display_valid"]=="1":
                assert x["fallback"]=="0" and float(x["before_t"])<=float(x["display_clock"])<=float(x["after_t"])<=times[-1] and times[-1]-float(x["after_t"])<=1.00001
                origin=origin or x["origin"];assert x["origin"]==origin
                for side in ("before","after"):
                    assert any(u["cpu_crc"]==x[side+"_crc"] and abs(float(u["seconds"])-float(x[side+"_t"]))<.000002 and u["grid_origin"]==origin and u["signed_rgba32f"]=="1" for u in uploads),"Actual texture upload identity absent"
                display[i].append(math.hypot(*map(float,x["display_wind"].split(","))))
            else:
                assert x["fallback"]=="1";fallback+=1;display[i].append(None)
    corners=rows("STUDIO_GUST_PATCH_CORNER");assert len(corners)==12
    polies=[]
    for i in range(3):
        cc=[x for x in corners if int(x["station"])==i];assert len(cc)==4
        polies.append([tuple(map(float,cc[j]["screen"].split(","))) for j in (0,1,3,2)])
    req,done=rows("STUDIO_GUST_FRAME_REQUEST"),rows("STUDIO_GUST_FRAME_COMPLETE")
    assert len(req)==len(done)==int(end[0]["completed"])==int(end[0]["captures"])<=120
    intervals=[];metrics=[[],[],[]];frame_hash=[]
    for i,(a,b) in enumerate(zip(req,done)):
        assert a["index"]==b["index"]==str(i) and a["clock"]==b["request_clock"] and int(b["frame"])>=int(a["frame"])
        intervals.append((float(a["clock"]),float(b["clock"])))
        p=profile/"Saved/Screenshots"/f"StudioGustSeries{i:03d}.png";frame_hash.append(hashlib.sha256(p.read_bytes()).hexdigest())
        im=Image.open(p).convert("RGB");assert im.size==(1280,720)
        y=(np.asarray(im,dtype=np.float64)/255.)@np.array([.2126,.7152,.0722]);gy,gx=np.gradient(y)
        for j,poly in enumerate(polies):
            mask=Image.new("1",im.size);ImageDraw.Draw(mask).polygon(poly,fill=1);m=np.array(mask,dtype=bool)
            # One-pixel inward erosion avoids patch edge/background gradients.
            m[0,:]=m[-1,:]=m[:,0]=m[:,-1]=False
            m=m&np.roll(m,1,0)&np.roll(m,-1,0)&np.roll(m,1,1)&np.roll(m,-1,1)
            assert int(m.sum())>=24,"Insufficient actual projected wet interior pixels"
            metrics[j].append(float(np.sqrt((gx[m]**2+gy[m]**2).mean())))
    front=first_front(times,gust)
    if front:
        # Gust envelope is not enough: accepted local horizontal velocity
        # must actually rise at each station vs its quiet baseline.
        wind_deltas=[]
        for i,bracket in enumerate(front["onset_brackets_s"]):
            k=times.index(bracket[1]);wind_deltas.append(mean(speed[i][k:k+3])-mean(speed[i][:10]))
        if min(wind_deltas)<.05:front=None
        else:front["owner_speed_rise_ms"]=wind_deltas
    lead=optical_lead(intervals,metrics[0],front) if fallback==0 else None
    return {"status":"ACTUAL_STATION_SERIES_PENDING_MANUAL_VISUAL_AND_CALM_CONTROL_REVIEW","identity":identity,"times_s":times,"gust":gust,"owner_speed_ms":speed,"display_speed_ms":display,"fallback_samples":fallback,"frame_intervals_s":intervals,"frame_sha256":frame_hash,"projected_wet_polygons":polies,"screen_gradient_rms":metrics,"front_candidate":front,"optical_lead_candidate":lead,"physical_wave_solved":False,"sail_load_qualified":False,"release_eligible":False,"actual_visible_water_pixel_review_required":True}
if __name__=="__main__":
    import argparse,json,hashlib
    from pathlib import Path
    a=argparse.ArgumentParser();a.add_argument("--log",required=True,type=Path);a.add_argument("--log-sha",required=True);a.add_argument("--profile",required=True,type=Path);q=a.parse_args()
    assert q.log.resolve()==q.log and q.log.parent==Path(r"D:\UnwrittenLands\Evidence") and hashlib.sha256(q.log.read_bytes()).hexdigest()==q.log_sha
    assert q.profile.resolve()==q.profile and q.profile.parent==Path(r"D:\UnwrittenLands\Tests") and q.profile.name.startswith("WayfinderTest-Studio-Coverage-WaterAB-GustSeries-")
    print(json.dumps(parse_actual(q.log,q.profile),indent=2))
