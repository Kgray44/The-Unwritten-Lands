"""Read-only source feasibility of genuine photo-derived relief. No authoring or native launch."""
import argparse,hashlib,json,math
from pathlib import Path
import numpy as np
from PIL import Image
from StudioDuffBedsMaterial import mask
HEX=(1<<64)-1
SOURCE_SHA="97a110abde191c2cf1dd30cf93c169c9e4395792568a4a7dd3757571f5a704bd"
def mix(x):
    x&=HEX;x=((x^(x>>30))*0xbf58476d1ce4e5b9)&HEX;x=((x^(x>>27))*0x94d049bb133111eb)&HEX;return x^(x>>31)
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def predict(data,seed,fx,fy,m,c,r,e,slope):
    # Fixed actual anchor habitat extrapolated on a dry ideal plane: source
    # feasibility ONLY, not actual whole-tile terrain/admission or rendered pixels.
    if slope>.38 or m<.24 or c<.26 or r>.48:return {"eligible_candidates":0,"patches":0,"area_m2":0.,"triangles":0}
    choices=[]
    for y in range(math.floor((fy-12)/2),math.floor((fy+12)/2)+1):
        for x in range(math.floor((fx-12)/2),math.floor((fx+12)/2)+1):
            id=mix(seed^mix(x+0x7adb3a11)^mix(y+0x939cc748))
            u=lambda i:(mix(id^i)>>11)/9007199254740992.
            px=2*x+1+.36*(u(1)-.5);py=2*y+1+.36*(u(2)-.5);dist=math.hypot(px-fx,py-fy)
            if dist+1.2*.7071067812>12:continue
            bed=mask(px,py,m,c,r,e)
            if bed>=.72:choices.append((1.7*bed-.035*dist+.05*u(3),id,px,py))
    selected=[];tiles={}
    for _,id,px,py in sorted(choices,key=lambda z:(-z[0],z[1])):
        t=(math.floor(px/16),math.floor(py/16))
        if tiles.get(t,0)>=4:continue
        tiles[t]=tiles.get(t,0)+1;selected.append((px,py))
        if len(selected)>=32:break
    relief=[];area=0.;tri=0;patches=0
    for px,py in selected:
        valid=np.zeros((41,41),dtype=bool);heights=[]
        for iy in range(41):
            for ix in range(41):
                x=px-.6+ix*.03;y=py-.6+iy*.03
                bed=mask(x,y,m,c,r,e)
                if bed<.64:continue
                valid[iy,ix]=True
                # Source image row orientation is candidate UV convention;
                # native sampling equivalence is required before acceptance.
                u=(x/3.001)%1;v=(y/3.001)%1
                raw=float(data[min(2047,int(v*2048)),min(2047,int(u*2048))])
                def sm(a,b,z):
                    t=max(0.,min(1.,(z-a)/(b-a)));return t*t*(3.-2.*t)
                edge=min(ix,iy,40-ix,40-iy)*.03
                h=.0015+(.018-.0015)*sm(.64,.88,bed)*sm(0.,.12,edge)*max(0.,min(1.,(raw-11511)/(49126-11511)))
                heights.append(h)
        a,b,c2,d=valid[:-1,:-1],valid[:-1,1:],valid[1:,:-1],valid[1:,1:]
        nt=int(np.sum(a&b&c2)+np.sum(b&d&c2))
        surface=nt*.00045
        if surface<.30:continue
        patches+=1;tri+=nt;area+=surface;relief.extend(heights)
    return {"eligible_candidates":len(choices),"selected_patch_cap":len(selected),"patches":patches,"area_m2":area,"triangles":tri,
            "relative_to_12m_disc_envelope":area/(math.pi*144),"candidate_authored_height_mm_p50_p90_max":(np.percentile(relief,[50,90,100])*1000.).tolist() if relief else []}
def main():
    p=argparse.ArgumentParser();p.add_argument("--raw-height",type=Path,required=True);p.add_argument("--output",type=Path);a=p.parse_args()
    assert sha(a.raw_height)==SOURCE_SHA
    with Image.open(a.raw_height) as im:assert im.mode=="I;16" and im.size==(2048,2048);data=np.asarray(im)
    anchors={"Forest":(-56,-104,.993,.902,0.,.028,.0775),"Bank":(32,24,.923,.865,.008,.123,.1319),
             "Raised":(-144,-184,.181,.618,.336,.576,.4647),"Slope":(-200,168,.052,.095,.905,.880,.5913),
             "Offtrail":(-184,120,.491,.702,.153,.467,.1507),"ShrubHabitat":(88,-100,.575585,.494065,.180801,.418036,.069956)}
    rows={k:predict(data,231,*v) for k,v in anchors.items()}
    out={"status":"ACTUAL_RAW_PHOTO_HEIGHT_SOURCE_FEASIBILITY_NOT_NATIVE","source_sha256":SOURCE_SHA,"source_texture_size":[2048,2048],"sample_format":str(data.dtype),"relative_source_percentiles":np.percentile(data,[1,10,50,90,99]).tolist(),"provider_tile_m":3.000976323,"actual_existing_material_tile_m":3.001,"authored_height_not_metric_scan_calibration":True,"native_geometry_admission":False,"ideal_plane_habitat_fixed_upper_bound":rows,"authored_height_mm_min_max":[1.5,18.],"native_uv_orientation":"NOT_QUALIFIED"}
    text=json.dumps(out,indent=2)
    if a.output:
        assert not a.output.exists() and a.output.resolve().drive.upper()=="D:"
        with a.output.open("x",encoding="utf8") as f:f.write(text)
    print(text)
if __name__=="__main__":main()
