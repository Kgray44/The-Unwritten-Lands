"""Exact optional physical ledger. No release or rendered-pixel inference."""
import math,re
WAVELENGTH=(.078,.155,.29,.46,.68)

def rows(raw,tag):
    pattern=re.compile(r"(?:^|\s)"+re.escape(tag)+r" (?P<kv>[^\n\r]+)",re.M)
    return [dict(re.findall(r"(\w+)=([^\s]+)",m["kv"])) for m in pattern.finditer(raw)]

def require(ok,reason):
    if not ok:raise ValueError(reason)

def parse_bands(value,width):
    found={}
    for row in value.split(';'):
        index,values=row.split(':',1);index=int(index);v=tuple(map(float,values.split(',')))
        require(index not in found and len(v)==width and all(math.isfinite(x) and x>=0 for x in v),"Local band representation")
        found[index]=v
    require(set(found)==set(range(5)),"Exactly five physical bands")
    return found

def inspect(raw):
    cells=rows(raw,"STUDIO_WAVE_ACTION_CELL");bands=rows(raw,"STUDIO_WAVE_ACTION_STATION_BAND");owners=rows(raw,"STUDIO_WAVE_ACTION_STATION")
    require(bool(cells) and bool(bands),"Actual local native ledger unavailable")
    result={}
    for cell in cells:
        key=(int(cell["serial"]),int(cell["station"]));xy=tuple(map(int,cell["cell"].split(',')))
        require(cell["wet"]=="1" and float(cell["depth_m"])>=.05 and .0<float(cell["weight"])<=1. and float(cell["seconds"])>float(cell["forcing_seconds"]),"Actual connected wet causal support")
        group=result.setdefault(key,{"cells":{},"bands":None})
        require(xy not in group["cells"],"Duplicate local support cell")
        local=parse_bands(cell["band_j"],10)
        for initial,final,inc,out,bdy,shore,visc,linear,exponential,saturation in local.values():
            expected=initial+inc-out-bdy-shore-visc+linear+exponential-saturation
            require(abs(final-expected)<=1.01e-8*max(1.,initial+inc+linear+exponential),"Actual per-cell energy closure")
        group["cells"][xy]={"raw":cell,"bands":local}
    for row in bands:
        key=(int(row["serial"]),int(row["station"]));require(key in result and result[key]["bands"] is None,"Exactly one actual station band row")
        require(row["actual_gpu_pixels"]=="0" and float(row["hypothetical_footprint_m"])==.02,"No actual GPU claim")
        local=parse_bands(row["bands"],4)
        for b,(w,total,resolved,unresolved) in local.items():
            require(w==WAVELENGTH[b] and abs(total-resolved-unresolved)<=3e-12,"Actual hypothetical footprint energy closure")
        result[key]["bands"]=local
    by={(int(x["serial"]),int(x["station"])):x for x in owners if x["valid"]=="1"}
    require(set(result)==set(by),"Actual every valid station has local physical evidence")
    for key,group in result.items():
        require(1<=len(group["cells"])<=4 and group["bands"] is not None,"Actual support and full station bands")
        for i,k in enumerate(("slope_variance","resolved_variance","unresolved_variance"),1):
            require(abs(sum(x[i] for x in group["bands"].values())-float(by[key][k]))<=4e-12,"Actual summed station band parity")
    return result
