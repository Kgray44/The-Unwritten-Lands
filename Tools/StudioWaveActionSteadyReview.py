"""Actual no-series-capture steady wind versus controlled gust CPU study.
No interpolation of owner timestamps; no renderer or optical claim.
"""
import math,re,statistics
from StudioWaveActionCPUReview import inspect as inspect_cpu
from StudioGustSeriesReview import corridor_evidence,corridor_stations,first_front
from StudioControlledGustFrontReview import verify,SEED,SPEED
def rows(raw,label):
    return [dict(re.findall(r"([a-zA-Z_0-9]+)=([^ ]+)",m)) for m in re.findall(r"\b"+label+r" ([^\r\n]+)",raw)]
def require(ok,why):
    if not ok:raise ValueError(why)
def one(raw,label):
    q=rows(raw,label);require(len(q)==1,"Exact "+label);return q[0]
def arm(raw,steady):
    require(not re.search(r"STUDIO_COVERAGE FAIL|Fatal error|DXGI_ERROR_DEVICE_(?:HUNG|REMOVED)|STUDIO_GUST_TELEMETRY_REJECT",raw),"Actual owner/native failure")
    require("RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=0 lumen=1 lighting=0 fog=0 safe=0" in raw,"Actual baseline renderer")
    a=one(raw,"STUDIO_WAVE_ACTION_CPU_STUDY_ARM");end=one(raw,"STUDIO_WAVE_ACTION_CPU_STUDY_END")
    epoch=float(a["clock"])
    require(a["steady_control"]==str(int(steady)) and a["no_series_capture"]==a["owner_input"]=="1" and a["fixed_spinup_min_s"]=="60" and 60<=epoch<=63 and end["captures"]=="0" and end["no_series_capture"]==end["actual_owner"]=="1","Actual scope and spin-up")
    require(not rows(raw,"STUDIO_GUST_FRAME_REQUEST") and not rows(raw,"STUDIO_GUST_FRAME_COMPLETE"),"Actual no screenshot series")
    begin=one(raw,"STUDIO_GUST_SERIES_BEGIN");finish=one(raw,"STUDIO_GUST_SERIES_END");ts=one(raw,"STUDIO_GUST_TELEMETRY_BEGIN");te=one(raw,"STUDIO_GUST_TELEMETRY_END")
    require(begin["clock"]==ts["clock"]==a["clock"] and finish["clock"]==te["clock"]==end["clock"] and ts["authoritative_world_tick"]==te["authoritative_world_tick"]=="1" and begin["fixed_camera"]==finish["fixed_camera"]==begin["first_person"]=="1" and finish["captures"]==finish["completed"]=="0" and 24<=float(end["clock"])-epoch<=24.5,"Actual bounded no-capture phase")
    corridor,hold=corridor_evidence(lambda k:rows(raw,k));require(not hold and corridor and corridor["index"]==1,"Actual fixed wet corridor")
    expected=corridor_stations(corridor);rr=rows(raw,"STUDIO_GUST_STATION")
    require(len(rr)==3*int(te["samples"]) and len(rr)>=300,"Actual station owner samples")
    times=[];gust=[[],[],[]];wind=[[],[],[]];display=[[],[],[]];identity=None
    for i in range(0,len(rr),3):
        tick=rr[i:i+3];require([x["station"] for x in tick]==["0","1","2"] and len({x["clock"] for x in tick})==1,"Actual synchronous station triplet")
        times.append(float(tick[0]["clock"]))
        for j,x in enumerate(tick):
            ident=tuple(x[k] for k in ("world","terrain","weather","canopy"));identity=identity or ident
            require(ident==identity and all(abs(float(v)-y)<=.00051 for v,y in zip(x["xy_m"].split(","),expected[j])) and x["display_valid"]=="1" and x["fallback"]==x["gpu_pixels_verified"]==x["flow_solved"]=="0","Actual native station identity, MID and no fallback")
            gust[j].append(float(x["owner_gust"]));wind[j].append(math.hypot(*map(float,x["owner_wind"].split(","))));display[j].append(math.hypot(*map(float,x["display_wind"].split(","))))
    require(times[0]-epoch<.2 and times[-1]-epoch>=23.5 and all(.04<=v-u<=.18 for u,v in zip(times,times[1:])),"Actual station cadence strict unchanged")
    proof={"corridor":corridor,"times_s":times,"gust":gust,"owner_speed_ms":wind,"display_speed_ms":display}
    if steady:
        owner=one(raw,"STUDIO_CONTROLLED_GUST_FRONT_ARM");strength=one(raw,"STUDIO_CONTROLLED_GUST_STRENGTH")
        require(owner["active"]==strength["active"]=="0" and int(owner["seed"])==int(strength["seed"])==SEED and owner["clock"]==a["clock"] and abs(float(owner["advection_ms"])-SPEED)<1.e-6 and float(strength["fraction"])==.8 and owner["owner_input"]==strength["owner_input"]=="1","Actual explicit no-gust shared owner")
        require(all(all(v==0 for v in g) for g in gust) and all(all(2.8<=v<=3.4 for v in q) for q in (*wind,*display)),"Actual steady nonzero breeze, no gust")
        owner={"active":False,"steady_wind":True,"epoch":epoch}
        front=None
    else:
        owner=verify(raw,proof,True,strong=True)
        front=first_front(times,gust);require(front is not None,"Actual physical front strict unchanged")
    cpu=inspect_cpu(raw,True)
    require(cpu["fixed_identity"][0]==identity[0] and cpu["fixed_identity"][1]==identity[1] and len(cpu["stations"])==3,"Actual same CPU hydraulic/owner identity")
    require(all(float(q[1])<=epoch and float(a[-1][1])>=epoch+23.5 for a in cpu["stations"].values() for q in a[:1]),"Actual CPU coverage before and throughout pulse")
    return {"status":"ACTUAL_WAVE_CPU_STUDY_ARM","steady":steady,"epoch":epoch,"camera":{k:begin[k] for k in ("eye","aim","fov")},"owner":owner,"proof":proof,"front":front,"cpu":cpu,"actual_graphical_series":False,"release_eligible":False}
def compare(control,gust):
    require(control["steady"] and not gust["steady"] and control["camera"]==gust["camera"] and control["proof"]["corridor"]==gust["proof"]["corridor"],"Actual matched windy control and gust")
    require(abs(control["epoch"]-gust["epoch"])<=.5,"Actual spin-up epoch matching")
    a,b=control["cpu"],gust["cpu"]
    require(a["fixed_identity"][1]==b["fixed_identity"][1] and a["fixed_identity"][3:]==b["fixed_identity"][3:] and abs(float(a["first"]["initial_j"])-float(b["first"]["initial_j"]))<=1.e-6,"Actual common theoretical initialization and terrain")
    result={}
    for i in range(3):
        ca,ga=a["stations"][i],b["stations"][i]
        require(ca[0][0]==ga[0][0],"Actual fixed station")
        matched=[]
        for q in ga:
            t=q[1]-gust["epoch"]
            if not -2.<=t<=23.5:continue
            p=min(ca,key=lambda k:abs(k[1]-control["epoch"]-t))
            gap=abs(p[1]-control["epoch"]-t)
            if gap<=.20:matched.append({"gust_time_s":t,"control_time_s":p[1]-control["epoch"],"gap_s":gap,"control_variance":p[2],"gust_variance":q[2],"delta":q[2]-p[2]})
        require(len(matched)>=70 and sum(x["gust_time_s"]<0 for x in matched)>=5,"Actual sufficient nearest measured comparisons, no interpolation")
        result[i]=matched
    return {"status":"ACTUAL_MATCHED_STEADY_AND_GUST_CPU_PENDING_PHYSICAL_RESPONSE_REVIEW","stations":result,"renderer_bound":False,"visual_advance_cue_qualified":False,"release_eligible":False}
