"""UE 5.9 Windows RQ10 evidence. Offline, no display or settings writes.

Only classify consistency of the engine's view, target and buffer reports.
Never infer signalling, panel capability, emitted light or user acceptance.
"""
import argparse
from collections import Counter
import json
from pathlib import Path

import Motion


def pq(nits):
    """ITU-R BT.2100-3 inverse PQ EOTF for an achromatic reference."""
    if not 0 <= nits <= 10000:
        raise ValueError("out of PQ range")
    m = (nits/10000.)**(2610/16384)
    return ((3424/4096 + 2413/128*m)/(1 + 2392/128*m))**(2523/32)


def decode(value):
    if not 0 <= value <= 1:
        raise ValueError("out of full range")
    p = value**(32/2523)
    return 10000*(max(p-3424/4096,0.)/(2413/128-2392/128*p))**(16384/2610)


def reference(nits):
    # Full-range 10-bit neutral patches. scRGB is linear and can exceed one.
    code = round(1023*pq(nits))
    return dict(nits=nits, pq10=code, reconstructed=round(decode(code/1023),6),
                scRGB=nits/80.)


def signature(view, buffer):
    if buffer is None:
        return "missing_buffer"
    size = Motion.numbers(view["target"],2)
    if min(size) <= 0 or size != Motion.numbers(buffer["size"],2):
        return "size_mismatch"
    hdr, target = int(view["hdr"]), int(view["hdrTarget"])
    fmt, gamut, pixel = int(view["format"]), int(view["gamut"]), int(buffer["format"])
    if hdr not in (0,1) or target not in (0,1) or min(fmt,gamut,pixel)<0:
        return "unknown"
    if hdr != target:
        return "window_target_disagree"
    # GenericPlatformMisc.h EDisplayOutputFormat and EDisplayColorGamut,
    # WindowsPlatformMisc.h, WindowsD3D12Device.cpp and Core PixelFormat.h.
    if fmt in (0,1,2):
        if hdr:
            return "flags_format_disagree"
        if gamut==0 and pixel in (2,18,37):
            return "sdr_engine"
    elif fmt in (3,4,5,6):
        if not hdr:
            return "flags_format_disagree"
        if fmt in (3,4) and gamut==2 and pixel==18:
            return "pq_engine"
        if fmt in (5,6) and gamut==0 and pixel==10:
            return "scrgb_engine"
    elif fmt in (7,8,9):
        return "linear_capture"
    else:
        return "unknown"
    return "unexpected_gamut_or_buffer"


def report(stream, first, last):
    displays = {}
    def collect():
        for line in stream:
            if "RAD_DISPLAY " in line:
                d = dict(token.split("=",1) for token in line.split("RAD_DISPLAY ",1)[1].split())
                f = int(d.pop("f"))
                if f in displays:
                    raise ValueError("ambiguous display observation")
                keys = ("requested","configPeak","overridePeak","minNits","maxNits","fullNits",
                        "whiteNits","whiteMode","uiMode","uiNits","uiLevel","aces")
                if set(d) != set(keys):
                    raise ValueError("partial display metadata")
                displays[f] = {k:Motion.numbers(d[k],1)[0] for k in keys}
            else:
                yield line
    views, _, _, buffers, drops = Motion.parse(collect())
    rows = {}
    for (frame,key),v in sorted(views.items()):
        if not first <= frame <= last:
            continue
        if frame in rows or not key:
            raise ValueError("require a single game view")
        b = buffers.get(frame)
        state = signature(v,b)
        rows[frame] = (state,key,v["hdr"],v["hdrTarget"],v["format"],v["gamut"],
                       b["format"] if b else None,v["target"],b["size"] if b else None,displays.get(frame))
    if not rows:
        raise ValueError("no output observations")
    spans = []
    previous = None
    for f,item in rows.items():
        if item != previous or f != spans[-1]["end"]+1:
            state,key,hdr,target,fmt,gamut,pixel,size,buffer,metadata = item
            spans.append(dict(start=f, state=state, key=key, windowHDR=hdr, targetHDR=target,
                              output=fmt,gamut=gamut,pixel=pixel,targetSize=size,bufferSize=buffer,
                              engine_metadata=metadata))
        spans[-1]["end"] = f
        previous = item
    return dict(view_count=len(rows), missing_views=last-first+1-len(rows),
                counts=Counter(item[0] for item in rows.values()), drops_whole_log=drops, spans=spans,
                requests_without_hdr=sum(f in displays and displays[f]["requested"]==1 and
                    rows[f][0]=="sdr_engine" for f in rows),signal_verified=False,panel_verified=False)


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    parser.add_argument("--first",type=int,required=True)
    parser.add_argument("--last",type=int,required=True)
    args = parser.parse_args()
    if not 0 < args.first <= args.last:
        parser.error("choose a positive inclusive frame range")
    with args.log.open(encoding="utf-8-sig",errors="replace") as stream:
        result = report(stream,args.first,args.last)
    result["neutral_lab_examples"] = [reference(n) for n in (0,.005,.05,.5,1.,10.,80.,100.,203.,400.,1000.)]
    print(json.dumps(result,indent=2,allow_nan=False))
