"""Read-only postprocessor: actual GPU seat row masks x exact original source
alpha/corners, physical surveyed station and actual committed HISM roster.
This is an alpha-aware SOURCE projection, not native rendered pixel coverage.
No game launch or writes until caller explicitly chooses a new result path."""
from pathlib import Path
import argparse, hashlib,json,math,re,struct
import numpy as np
from PIL import Image
PINS=("3d239f1aff3cee0ea9b730190961dbb93d98ad4d5ee191bccd2dda06cac5bd69","c72bde1a22a31754a02180454d6221b136e2dd746d19068bd5b9db53bbdacbee")
ALPHA="2750b808598d2c4116e494c20065a2dbf7fba5a098c3ed445772ff6d02ec3d3c"
ROOTS=(2498,2280);TRIS=(28208,26348);WIDTH=4096;STEP=.002
def require(p,why):
    if not p:raise RuntimeError(why)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def source(path,v):
    require(sha(path)==PINS[v],"actual source corner seal")
    raw=path.read_bytes();require(struct.unpack_from("<I",raw)[0]==3*TRIS[v],"exact source triangle count")
    a=np.frombuffer(raw,offset=4,dtype="<f8").reshape(TRIS[v],3,12)
    ord=np.floor(a[:,:,11]*WIDTH).astype(np.int32)
    require(np.all(ord==ord[:,0,None]) and np.all(ord>=0) and np.all(ord<ROOTS[v]) and np.all(np.abs(a[:,:,11]-(ord+.5)/WIDTH)<2e-7),"exact source corner root owner")
    return a,ord[:,0]
def gpu_row(path,digest,generation,v,count):
    data=path.read_bytes()
    require(len(data)==WIDTH*16 and hashlib.sha1(data).hexdigest()==digest,"actual GPU row bytes")
    a=np.frombuffer(data,dtype="<f4").reshape(WIDTH,4);ordinal=np.arange(WIDTH)
    valid=a[:,1]==1
    require(np.all(a[~valid]==0) and np.all(np.isfinite(a[valid])) and np.all(a[valid,2]==ordinal[valid]+1) and np.all(a[valid,3]==generation) and np.all(np.abs(a[valid,0])<=35) and not np.any(valid[ROOTS[v]:]) and valid.sum()==count and count>=math.ceil(.4*ROOTS[v]),"actual GPU mask/tokens")
    return valid
def fields(line):
    return {k:v for k,v in re.findall(r"([a-zA-Z0-9_]+)=([^\s]+)",line)}
def parse(log,saved):
    rows={};station_cells={};station_wind={};stations=[]
    for line in log.read_text(errors="replace").splitlines():
        if "STUDIO_SHARED_SWARD_FAILED " in line:raise RuntimeError("actual native sward failure")
        if "STUDIO_SHARED_SWARD_ROW " in line:
            d=fields(line);key=(d["id"],int(d["generation"]));v=int(d["variant"]);p=saved/d["file"]
            require(key not in rows and p.parent==saved and re.fullmatch(r"SharedSwardGPU_[0-9a-f]{16}_[0-9]+\.bin",p.name) and 0<=v<2 and 0<=int(d["row"])<24 and float(d["actual_bottom_max_cm"])<=.81 and float(d["actual_nominal_max_cm"])<=1.6,"actual root/row source gate")
            mask=gpu_row(p,d["actual_gpu_sha1"],key[1],v,int(d["accepted"]))
            rows[key]=(d,mask)
        elif "STUDIO_SHARED_SWARD_WIND " in line:
            d=fields(line);key=(int(d["field"]),int(d["station"]),int(d["frame"]))
            owner=tuple(map(float,d["owner_mps"].split(",")));mpc=tuple(map(float,d["actual_mpc_mps"].split(",")))
            require(key not in station_wind and d["actual_live_owner"]=="1" and math.dist(owner,mpc)<=.030000002,"actual source LivingGround MPC matches live owner")
            station_wind[key]={"wind_owner_mps":owner,"wind_mpc_mps":mpc}
        elif "STUDIO_SHARED_SWARD_STATION_CELL " in line:
            d=fields(line);key=(int(d["field"]),int(d["station"]),int(d["frame"]))
            require(d["actual_pose"]==d["actual_custom_data"]=="1","actual instance transform/custom data")
            station_cells.setdefault(key,[]).append(d)
        elif "STUDIO_SHARED_SWARD_STATION " in line:
            d=fields(line);key=(int(d["field"]),int(d["station"]),int(d["frame"]));cells=station_cells.pop(key,[])
            require(len(cells)==int(d["actual_units"])<=24 and len({(x["id"],x["generation"]) for x in cells})==len(cells) and len({x["row"] for x in cells})==len(cells),"actual complete resident group")
            refs=[]
            for c in cells:
                k=(c["id"],int(c["generation"]));require(k in rows,"station actual prior GPU seal");r,mask=rows[k]
                require(c["row"]==r["row"] and c["variant"]==r["variant"],"same actual native row")
                refs.append((r,mask))
            require(sum(int(r["accepted"]) for r,_ in refs)==int(d["actual_roots"]) and sum(TRIS[int(r["variant"])] for r,_ in refs)==int(d["source_triangles"])<=720000,"station source budget/roots")
            require(key in station_wind,"actual same-frame wind owner");d.update(station_wind.pop(key));stations.append((d,refs))
    require(not station_cells and not station_wind and stations and len({(d["field"],d["station"]) for d,_ in stations})==len(stations),"complete distinct survey observations")
    return rows,stations
def mark(mask,tri,uv,alpha,origin):
    p=(tri-origin)/STEP
    lo=np.maximum(0,np.floor(p.min(0)).astype(int));hi=np.minimum(mask.shape[::-1],np.ceil(p.max(0)).astype(int)+1)
    if np.any(lo>=hi):return
    s=p[1]-p[0];t=p[2]-p[0];den=s[0]*t[1]-s[1]*t[0]
    if abs(den)<1e-10:return
    X,Y=np.meshgrid(np.arange(lo[0],hi[0])+.5,np.arange(lo[1],hi[1])+.5)
    dx=X-p[0,0];dy=Y-p[0,1];b=(dx*t[1]-dy*t[0])/den;c=(s[0]*dy-s[1]*dx)/den;a=1-b-c
    hit=(a>=-1e-9)&(b>=-1e-9)&(c>=-1e-9)
    # Exact actual native UV0 has V=1-source_V, so row index is native V.
    u=np.clip(a*uv[0,0]+b*uv[1,0]+c*uv[2,0],0,1)*(alpha.shape[1]-1)
    v=np.clip(a*uv[0,1]+b*uv[1,1]+c*uv[2,1],0,1)*(alpha.shape[0]-1)
    l=np.floor(u).astype(int);m=np.floor(v).astype(int);du=u-l;dv=v-m;l1=np.minimum(l+1,alpha.shape[1]-1);m1=np.minimum(m+1,alpha.shape[0]-1)
    val=(1-du)*(1-dv)*alpha[m,l]+du*(1-dv)*alpha[m,l1]+(1-du)*dv*alpha[m1,l]+du*dv*alpha[m1,l1]
    mask[lo[1]:hi[1],lo[0]:hi[0]]|=hit&(val>=.333)
def station_projection(d,refs,src,alpha):
    x,y=float(d["x_m"]),float(d["y_m"]);center=np.array([x,y]);origin=center-6.
    size=round(12/STEP);mask=np.zeros((size,size),dtype=bool)
    for r,valid in refs:
        v=int(r["variant"]);a,ord=src[v]
        px,py=float(r["x_m"]),float(r["y_m"]);yaw=float(r["yaw"])
        if math.hypot(px-x,py-y)>7.25:continue
        basis=np.array([[math.cos(yaw),math.sin(yaw)],[-math.sin(yaw),math.cos(yaw)]])
        keep=a[valid[ord]];xy=keep[:,:,:2]@basis+[px,py]
        for P,UV in zip(xy,keep[:,:,3:5]):mark(mask,P,UV,alpha,origin)
    ij=(np.arange(size)+.5)*STEP-6.
    # Integrate exact circular pixel-center samples a row at a time;
    # avoid a 288MB temporary distance grid when reviewing 1600p native output.
    result={}
    for r in (2,4,6):
        count=0
        for j in np.flatnonzero(np.abs(ij)<=r):
            half=math.sqrt(max(0.,r*r-ij[j]*ij[j]))
            lo=np.searchsorted(ij,-half,side="left");hi=np.searchsorted(ij,half,side="right")
            count+=int(np.count_nonzero(mask[j,lo:hi]))
        result[f"masked_source_union_within_{r}m_m2"]=count*STEP*STEP
    return result
def main():
    p=argparse.ArgumentParser();p.add_argument("--log",type=Path,required=True);p.add_argument("--log-sha",required=True);p.add_argument("--saved",type=Path,required=True);p.add_argument("--raw",type=Path,required=True);p.add_argument("--alpha",type=Path,required=True);p.add_argument("--out",type=Path,required=True);a=p.parse_args()
    require(sha(a.log)==a.log_sha and sha(a.alpha)==ALPHA and not a.out.exists(),"exact actual log/source/new output")
    require(a.saved.resolve()==a.saved and a.saved.name=="Saved","exact private native profile directory")
    im=Image.open(a.alpha);require(im.mode=="I;16" and im.size==(2048,2048),"actual linear original alpha")
    alpha=np.asarray(im,dtype=np.float32)/65535.;src=[source(a.raw/f"Source{i}.bin",i) for i in range(2)]
    rows,stations=parse(a.log,a.saved)
    output=[]
    for d,refs in stations:
        measure=station_projection(d,refs,src,alpha);output.append({**d,**measure});print(d["field"],d["station"],measure,flush=True)
    fields_positive=[d for d in output if d["field"]=="1" and d["masked_source_union_within_2m_m2"]>=2.5]
    result={"status":"ACTUAL_GPU_ROWS_AND_SOURCE_PROJECTION_PENDING_NATIVE_OPTICAL" if len(fields_positive)>=2 else "HOLD_SOURCE_COVERAGE_INSUFFICIENT_FOR_VISUAL_TARGET","actual_native_log_sha256":a.log_sha,"actual_unique_gpu_row_records":len(rows),"station_rows":output,"source_projection_grid_m":STEP,"source_alpha_clip":.333,"source_only_projection_not_actual_raster":True,"coverage_target_predeclared":"at least two separate field stations each with >=2.5 m2 actual accepted masked source union within 2m", "native_gpu_material_vertex_sampling":"NOT_PROVEN_BY_TEXTURE_ROW","native_raster_optical_motion":"NOT_RUN_BY_THIS_REVIEW","release_eligible":False}
    with a.out.open("x",encoding="utf-8") as f:json.dump(result,f,indent=2)
if __name__=="__main__":main()
