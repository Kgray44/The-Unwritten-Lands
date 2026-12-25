"""Offline conservative time-series review; no prediction or native invocation."""
import math
from statistics import mean,stdev
STATIONS=((16.,8.),(24.,8.),(32.,16.))
STREAMLINE_STATIONS=tuple((16+8*i*3/math.sqrt(10),8+8*i/math.sqrt(10)) for i in range(3))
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

CORRIDOR_CANDIDATES=tuple((16.+2*x,8.+2*y) for r in range(7) for x in range(-r,r+1) for y in range(-r,r+1) if abs(x)==r or abs(y)==r)
CORRIDOR_PROBES=3*13*13+65*13

def corridor_evidence(rows):
    candidates=rows("STUDIO_GUST_CORRIDOR_CANDIDATE")
    selected=rows("STUDIO_GUST_CORRIDOR_SELECTED");hold=rows("STUDIO_GUST_CORRIDOR_HOLD")
    if not candidates and not selected and not hold:return None,None
    assert len(CORRIDOR_CANDIDATES)==169 and 1<=len(candidates)<=169
    for i,row in enumerate(candidates):
        assert int(row["index"])==i and tuple(map(float,row["start_m"].split(",")))==CORRIDOR_CANDIDATES[i]
        wet,visible=int(row["wet"]),int(row["visible"]);n=int(row["probes"])
        depth=float(row["min_depth_cm"]);rejected=tuple(map(float,row["rejected_m"].split(",")))
        assert wet in (0,1) and visible in (0,1) and visible<=wet and math.isfinite(depth) and all(map(math.isfinite,rejected))
        if wet:assert n==CORRIDOR_PROBES and depth>2.5 and row["reason"]==("admissible" if visible else "fixed_camera")
        else:assert 1<=n<=CORRIDOR_PROBES and not visible and row["reason"]=="physical_water_probe" and (depth==0 or depth>2.5)
        if i<len(candidates)-1:assert not visible
    last=candidates[-1]
    if hold:
        assert len(hold)==1 and not selected
        reason=hold[0]["reason"]
        if reason=="no_physical_visible_corridor":assert len(candidates)==169 and last["visible"]=="0" and int(hold[0]["candidates"])==169
        elif reason=="paired_candidate_mismatch":assert last["visible"]=="1" and int(hold[0]["actual"])==int(last["index"]) and 0<=int(hold[0]["expected"])<169 and hold[0]["expected"]!=hold[0]["actual"]
        else:assert False,"Unexpected native corridor HOLD"
        return None,{"status":"HOLD_NO_SUPPORTED_WET_CORRIDOR","reason":reason,"native_candidates":len(candidates)}
    assert len(selected)==1 and last["visible"]==last["wet"]=="1"
    v=selected[0];i=int(v["index"])
    assert i==int(last["index"]) and v["start_m"]==last["start_m"] and int(v["probes"])==CORRIDOR_PROBES
    assert v["min_depth_cm"]==last["min_depth_cm"] and v["direction"]=="3,1" and float(v["spacing_m"])==8 and float(v["patch_m"])==float(v["strip_m"])==3 and float(v["sample_m"])==.25 and v["actual_owner"]==v["fixed_camera"]=="1"
    return {"index":i,"start_m":list(CORRIDOR_CANDIDATES[i]),"probes":CORRIDOR_PROBES,"min_depth_cm":float(v["min_depth_cm"]),"direction":[3,1],"spacing_m":8.,"patch_m":3.,"strip_m":3.,"sample_m":.25,"native_candidates":len(candidates)},None

def corridor_stations(c):
    x,y=c["start_m"]
    return tuple((x+8*i*3/math.sqrt(10),y+8*i/math.sqrt(10)) for i in range(3))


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
    corridor,corridor_hold=corridor_evidence(rows)
    if corridor_hold:
        assert not start and not end and not rows("STUDIO_GUST_QUIET_FIRST") and not rows("STUDIO_GUST_WATER_MASK") and not rows("STUDIO_GUST_STATION")
        return {**corridor_hold,"front_candidate":None,"optical_lead_candidate":None,"release_eligible":False}

    quiet=rows("STUDIO_GUST_QUIET_FIRST"); hold=rows("STUDIO_GUST_QUIET_HOLD")
    if hold:
        assert len(hold)==1 and not start and not end and not quiet
        return {"status":"HOLD_NO_SIMULTANEOUS_QUIET_LEAD_IN","front_candidate":None,"optical_lead_candidate":None,"corridor":corridor,"release_eligible":False}
    streamline=bool(quiet)
    if corridor:assert streamline
    expected_stations=corridor_stations(corridor) if corridor else STREAMLINE_STATIONS if streamline else STATIONS
    if streamline:
        assert len(quiet)==1 and quiet[0]["route_streamline"]=="1" and int(quiet[0]["samples"])>=10 and float(quiet[0]["clock"])-float(quiet[0]["start"])>=.899999
        assert max(map(float,quiet[0]["gust"].split(",")))<=.15
        samples=rows("STUDIO_GUST_QUIET_SAMPLE");n=int(quiet[0]["samples"])
        last=samples[-n:];assert len(last)==n and [int(v["consecutive"]) for v in last]==list(range(1,n+1))
        qt=[float(v["clock"]) for v in last]
        assert abs(qt[0]-float(quiet[0]["start"]))<=.001 and abs(qt[-1]-float(quiet[0]["clock"]))<=.001
        assert all(.094999<=b-a<=.180001 for a,b in zip(qt,qt[1:])) and all(max(map(float,v["gust"].split(",")))<=.15 for v in last)
    assert len(start)==len(end)==1 and start[0]["fixed_camera"]==end[0]["fixed_camera"]=="1" and end[0]["visual_lead_qualified"]=="0"
    if streamline:assert abs(float(quiet[0]["clock"])-float(start[0]["clock"]))<=.001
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
            assert all(abs(a-b)<=.00051 for a,b in zip(map(float,x["xy_m"].split(",")),expected_stations[i])) and x["gpu_pixels_verified"]==x["flow_solved"]=="0"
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
    if corridor:
        patches=rows("STUDIO_GUST_PATCH")
        assert len(patches)==3
        for i,row in enumerate(patches):
            assert int(row["station"])==i and row["projected_only"]=="1" and all(abs(a-b)<=.00051 for a,b in zip(map(float,row["xy_m"].split(",")),expected_stations[i]))
    corners=rows("STUDIO_GUST_PATCH_CORNER");assert len(corners)==12
    polies=[]
    for i in range(3):
        cc=[x for x in corners if int(x["station"])==i];assert len(cc)==4
        polies.append([tuple(map(float,cc[j]["screen"].split(","))) for j in (0,1,3,2)])
    req,done=rows("STUDIO_GUST_FRAME_REQUEST"),rows("STUDIO_GUST_FRAME_COMPLETE")
    assert len(req)==len(done)==int(end[0]["completed"])==int(end[0]["captures"])<=120
    intervals=[];metrics=[[],[],[]];frame_hash=[]
    temporal=[[],[],[]];previous=None;water_masks=[];mask_hashes=[];mask_coverage=[]
    if streamline:
        masks=rows("STUDIO_GUST_WATER_MASK")
        assert len(masks)==2 and [v["stage"] for v in masks]==["Start","End"] and all(v["selector"]=="ShadingModel" and v["actual_view"]=="1" for v in masks)
        mask_clock=[float(v["clock"]) for v in masks]
        assert mask_clock[0]<float(start[0]["clock"])<float(end[0]["clock"])<mask_clock[1]
        actual=[]
        for name in ("Start","End"):
            p=profile/"Saved/Screenshots"/f"StudioGustWaterMask{name}.png";mask_hashes.append(hashlib.sha256(p.read_bytes()).hexdigest())
            im=Image.open(p).convert("RGB");assert im.size==(1280,720)
            actual.append(np.all(np.asarray(im)==(186,186,255),axis=2))
        both=actual[0]&actual[1]
        for poly in polies:
            im=Image.new("1",(1280,720));ImageDraw.Draw(im).polygon(poly,fill=1);m=np.asarray(im,dtype=bool)&both
            # Erode actual class boundary and projected station polygon.
            m=m&np.roll(m,1,0)&np.roll(m,-1,0)&np.roll(m,1,1)&np.roll(m,-1,1)
            frac=float(m.sum()/max(1,np.asarray(im,dtype=bool).sum()))
            assert m.sum()>=24 and frac>=.70,"Insufficient actual same-view SingleLayerWater interior"
            water_masks.append(m);mask_coverage.append(frac)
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
            if streamline and previous is not None:
                # Frame-to-frame luma disruption on actual water-only common mask. Fixed camera,
                # no assumption that rising spatial gradients imply rougher water.
                dt=intervals[-1][0]-intervals[-2][0];assert dt>0
                z=(y-previous)[water_masks[j]]
                temporal[j].append(float(np.sqrt(np.mean(z*z))/dt))
        if streamline:previous=y
    front=first_front(times,gust)
    if streamline and (not all(max(v[:10])<=.15 for v in gust)):front=None
    if front:
        # Gust envelope is not enough: accepted local horizontal velocity
        # must actually rise at each station vs its quiet baseline.
        wind_deltas=[]
        for i,bracket in enumerate(front["onset_brackets_s"]):
            k=times.index(bracket[1]);wind_deltas.append(mean(speed[i][k:k+3])-mean(speed[i][:10]))
        if min(wind_deltas)<.05:front=None
        else:front["owner_speed_rise_ms"]=wind_deltas
    lead=optical_lead(intervals[1:],temporal[0],front) if streamline and fallback==0 else optical_lead(intervals,metrics[0],front) if fallback==0 else None
    if streamline and lead:lead["actual_water_masked_temporal_disruption"]=True;lead["calm_negative_control_required"]=True
    return {"status":"ACTUAL_STATION_SERIES_PENDING_MANUAL_VISUAL_AND_CALM_CONTROL_REVIEW","identity":identity,"times_s":times,"gust":gust,"owner_speed_ms":speed,"display_speed_ms":display,"fallback_samples":fallback,"frame_intervals_s":intervals,"frame_sha256":frame_hash,"projected_wet_polygons":polies,"screen_gradient_rms":metrics,"streamline":streamline,"corridor":corridor,"actual_water_mask_sha256":mask_hashes,"water_mask_coverage":mask_coverage,"actual_temporal_water_disruption":temporal,"front_candidate":front,"optical_lead_candidate":lead,"physical_wave_solved":False,"sail_load_qualified":False,"release_eligible":False,"actual_visible_water_pixel_review_required":True}
def compare_streamline_calm(calm,breeze):
    """Pair actual calm with actual breeze; never qualifies a sail or physical wave."""
    assert calm["streamline"] and breeze["streamline"]
    if calm.get("corridor") or breeze.get("corridor"):assert calm.get("corridor")==breeze.get("corridor"),"Actual native paired corridor mismatch"
    assert calm["projected_wet_polygons"]==breeze["projected_wet_polygons"] and all(v==0. for a in calm["gust"] for v in a)
    assert all(v==0. for a in calm["owner_speed_ms"] for v in a) and calm["fallback_samples"]==breeze["fallback_samples"]==0
    r=calm["actual_temporal_water_disruption"][0];times=[v[0] for v in calm["frame_intervals_s"]][1:]
    assert len(r)==len(times) and len(r)>=13
    gate=max(mean(r[:8])+3*stdev(r[:8]),mean(r[:8])*1.15,mean(r[:8])+.002)
    calm_cross=crossing(times,r,8,gate,3)
    lead=breeze["optical_lead_candidate"]
    return {"status":"CANDIDATE_REQUIRES_MANUAL_WATER_REVIEW" if lead and lead["positive_lead_candidate"] and calm_cross is None else "HOLD_NO_COHERENT_POSITIVE_LEAD",
            "calm_temporal_crossing":calm_cross,"calm_threshold":gate,"breeze_front":breeze["front_candidate"],"breeze_optical_candidate":lead,
            "physical_wave_solved":False,"sail_load_qualified":False,"release_eligible":False}
if __name__=="__main__":
    import argparse,json,hashlib
    from pathlib import Path
    a=argparse.ArgumentParser();a.add_argument("--log",required=True,type=Path);a.add_argument("--log-sha",required=True);a.add_argument("--profile",required=True,type=Path);q=a.parse_args()
    assert q.log.resolve()==q.log and q.log.parent==Path(r"D:\UnwrittenLands\Evidence") and hashlib.sha256(q.log.read_bytes()).hexdigest()==q.log_sha
    assert q.profile.resolve()==q.profile and q.profile.parent==Path(r"D:\UnwrittenLands\Tests") and q.profile.name.startswith("WayfinderTest-Studio-Coverage-WaterAB-GustSeries-")
    print(json.dumps(parse_actual(q.log,q.profile),indent=2))
