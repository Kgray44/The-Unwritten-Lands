"""Read-only private water GBuffer replay. Never infer a sailing cue from buffers."""
from pathlib import Path
import hashlib,json,re,statistics
import numpy as np
from PIL import Image,ImageDraw
from StudioGustSeriesReview import parse_actual
from StudioControlledGustFrontReview import verify as verify_pulse
from StudioControlledGustDetailReview import verify as verify_detail
SELECTORS=("Lit","WorldNormal","Roughness")
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def content_check(selector,lit,mapped):
    a=np.asarray(lit,dtype=np.int16);b=np.asarray(mapped,dtype=np.int16)
    assert selector in ("WorldNormal","Roughness") and a.shape==b.shape and a.ndim==2 and a.shape[1]==3 and len(a)>=24
    d=np.abs(a-b)
    assert float(d.mean())>8. and float((d.max(axis=1)>12).mean())>.25,"GBuffer indistinguishable from actual Lit control"
    if selector=="Roughness":
        assert float(((b.max(axis=1)-b.min(axis=1))<=2).mean())>=.99,"Roughness is not encoded grayscale in actual water interior"
def commits(raw,selector,epoch,frames):
    begin=re.findall(r"STUDIO_GUST_SURFACE_BUFFER_BEGIN selector=(\w+) epoch=([0-9.]+) actual_view=1 distinct_process=1",raw)
    end=re.findall(r"STUDIO_GUST_SURFACE_BUFFER_END selector=(\w+) completed=(\d+) actual_view=1",raw)
    req=re.findall(r"STUDIO_GUST_SURFACE_BUFFER_REQUEST index=(\d+) selector=(\w+) request_frame=(\d+) actual_view=1",raw)
    done=re.findall(r"STUDIO_GUST_SURFACE_BUFFER_COMPLETE index=(\d+) selector=(\w+) request_frame=(\d+) complete_frame=(\d+) bytes=(\d+) actual_view=1 screenshot_pending=0",raw)
    main_req=re.findall(r"STUDIO_GUST_FRAME_REQUEST index=(\d+) clock=([0-9.]+) frame=(\d+)",raw)
    main_done=re.findall(r"STUDIO_GUST_FRAME_COMPLETE index=(\d+) clock=([0-9.]+) frame=(\d+) request_clock=([0-9.]+)",raw)
    assert len(begin)==len(end)==1 and begin[0][0]==end[0][0]==selector and abs(float(begin[0][1])-epoch)<1e-6
    assert len(req)==len(done)==len(main_req)==len(main_done)==frames==int(end[0][1])>=60
    for i,(a,b,c,d) in enumerate(zip(req,done,main_req,main_done)):
        assert a[:]==b[:3] and int(a[0])==i and a[1]==selector and a[0]==c[0]==d[0] and a[2]==c[2] and b[3]==d[2] and int(b[3])>=int(a[2])
    return req,done,main_req,main_done
def arm(log,profile,selector,active=True,strong=False):
    assert selector in SELECTORS
    assert ("-Strong-" in Path(profile).name)==bool(strong),"Strong physical profile identity differs"
    raw=Path(log).read_text(errors="replace")
    proof=parse_actual(Path(log),Path(profile))
    assert proof["streamline"] and proof["corridor"]["index"]==1 and proof["corridor"]["probes"]==1352 and proof["fallback_samples"]==0
    owner=verify_pulse(raw,proof,active,strong=strong);detail=verify_detail(raw,proof)
    req,done,main_req,main_done=commits(raw,selector,owner["epoch"],len(proof["frame_sha256"]))
    ss=Path(profile)/"Saved/Screenshots"
    frames=[]
    for i,(a,b,c,d) in enumerate(zip(req,done,main_req,main_done)):
        p=ss/f"StudioGustSeries{i:03d}.png"
        assert p.stat().st_size==int(b[4])>8192 and sha(p)==proof["frame_sha256"][i]
        frames.append(p)
    masks=[]
    for i,s in enumerate(("Start","End")):
        p=ss/f"StudioGustWaterMask{s}.png"
        assert sha(p)==proof["actual_water_mask_sha256"][i]
        im=Image.open(p).convert("RGB");assert im.size==(1280,720)
        masks.append(np.all(np.asarray(im)==(186,186,255),axis=2))
    common=masks[0]&masks[1];regions=[]
    for poly in proof["projected_wet_polygons"]:
        x=Image.new("1",(1280,720));ImageDraw.Draw(x).polygon(poly,fill=1)
        p=np.asarray(x,dtype=bool);m=p&common
        m=m&np.roll(m,1,0)&np.roll(m,-1,0)&np.roll(m,1,1)&np.roll(m,-1,1)
        assert m.sum()>=24 and m.sum()/p.sum()>=.7
        regions.append(m)
    cam=re.findall(r"STUDIO_GUST_SERIES_BEGIN clock=[0-9.]+ (eye=.*?fixed_camera=1 first_person=1)",raw);assert len(cam)==1
    return {"selector":selector,"active":active,"proof":proof,"owner":owner,"detail":detail,"camera":cam[0],"frames":frames,"regions":regions,"actual_log_sha256":sha(Path(log))}
def compare(lit,normal,rough):
    assert [a["selector"] for a in (lit,normal,rough)]==list(SELECTORS)
    for a in (normal,rough):
        assert a["active"]==lit["active"] and a["owner"]["seed"]==lit["owner"]["seed"] and a["camera"]==lit["camera"]
        assert a["owner"].get("gust_fraction_max",.12)==lit["owner"].get("gust_fraction_max",.12)
        # Numeric polygon tuples/list provenance normalization, exact mask class
        # membership (not just same counts), no grid or camera tolerance.
        assert a["proof"]["corridor"]==lit["proof"]["corridor"] and json.dumps(a["proof"]["projected_wet_polygons"])==json.dumps(lit["proof"]["projected_wet_polygons"])
        assert all(np.array_equal(x,y) for x,y in zip(a["regions"],lit["regions"]))
    relative=lambda a:[t[0]-a["owner"]["epoch"] for t in a["proof"]["frame_intervals_s"]]
    t0=relative(lit);results={}
    all_mask=np.logical_or.reduce(lit["regions"])
    for a in (normal,rough):
        rows=[];skew=[];times=relative(a);proof=a["proof"];gtime=[t-a["owner"]["epoch"] for t in proof["times_s"]]
        for i,tm in enumerate(times):
            j=min(range(len(t0)),key=lambda k:abs(t0[k]-tm));dt=abs(t0[j]-tm)
            # Bounded nearest relative request time; no fake interpolation of
            # pixels or claim of matching absolute carrier phase.
            assert dt<=.18,"Separate actual buffer replay has no matched relative sample"
            skew.append(dt)
            base=np.asarray(Image.open(lit["frames"][j]).convert("RGB"));mapped=np.asarray(Image.open(a["frames"][i]).convert("RGB"))
            content_check(a["selector"],base[all_mask],mapped[all_mask])
            k=min(range(len(gtime)),key=lambda q:abs(gtime[q]-tm));assert abs(gtime[k]-tm)<=.2
            values=[]
            for m in a["regions"]:
                pix=mapped[m].astype(np.float64)
                values.append({"encoded_rgb_mean":pix.mean(axis=0).tolist(),"encoded_rgb_std":pix.std(axis=0).tolist()})
            rows.append({"relative_request_s":tm,"matched_lit_index":j,"station_owner_gust":[g[k] for g in proof["gust"]],"station_encoded_values":values})
        results[a["selector"]]={"actual_anti_lit_all_frames":True,"samples":len(rows),"max_relative_request_skew_s":max(skew),"rows":rows}
    return {"status":"ACTUAL_WATER_GBUFFER_ENCODED_SERIES_REVIEW_PENDING","same_actual_water_mask_counts":[int(x.sum()) for x in lit["regions"]],"buffers":results,"lit_optical_candidate":lit["proof"]["optical_lead_candidate"],"absolute_carrier_phase_matched":False,"physical_wave_solved":False,"sail_load_qualified":False,"release_eligible":False}
