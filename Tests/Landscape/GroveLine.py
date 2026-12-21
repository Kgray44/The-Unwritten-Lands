"""Measure scene geometry across the central row of each submitted walking view."""
import base64
import re
import zlib
import numpy as np
from CanopyReturn import depth, need


def unpack(stamp,head,chunks,mask):
    # Derive distance from the homogeneous inverse used for the actual frame.
    # Preserve the distinction between clear sky and distant geometry.
    need(stamp["sight"]=="1" and head["row"]=="450" and mask.shape==(900,1600),"wrong target")
    raw=bytearray()
    for chunk in chunks:
        need(chunk["key"]==head["key"] and int(chunk["at"])==len(raw)<6400,"view or offset")
        block=base64.b64decode(chunk["bits"],validate=True)
        need(len(block)==min(depth.STEP,6400-len(raw)),"bad depth block")
        raw.extend(block)
    need(len(raw)==6400 and zlib.crc32(raw)==int(head["crc"]),"damaged depth row")
    z=np.frombuffer(raw,"<f4").astype(float)
    need(np.all((0<=z)&(z<=1)) and np.array_equal(mask[450],z>0),"opaque mask differs")
    c,u,v=depth.project(stamp)
    x=(np.arange(1600)+.5)/800-1
    y=1-450.5/450
    rays=c+x[:,None]*u+y*v
    scale=np.linalg.norm(rays,axis=1)
    a,b,d,e=depth.numbers(head["iw"],4)
    need(abs(a)+abs(b)<1e-9 and d>0 and 0<=e<1e-6,"nonstandard projection")
    w=a*x+b*y+d*z+e
    need(np.all(w[z>0]>0),"invalid homogeneous coordinate")
    metres=np.divide(.01*scale,w,out=np.full(1600,np.inf),where=z>0)
    need(np.max(abs(rays[:,2])/scale)<.025,"camera not level")
    # Angular widths of the 1,600 pixels along this row, rather than a screen fraction.
    edges=c+np.linspace(-1.,1.,1601)[:,None]*u+y*v
    angles=np.arctan2(np.linalg.norm(np.cross(edges[:-1],edges[1:]),axis=1),
                      (edges[:-1]*edges[1:]).sum(axis=1))
    need(abs(angles.sum()-np.pi/2)<.001,"unexpected angular span")
    return metres,angles/angles.sum()


def samples(path,data):
    expected=depth.crossing_route().level_views(data)
    views=depth.read(path,True,0,True)
    need(list(views)==[r[0] for r in expected],"unexpected level frame schedule")
    index=depth.index(data)
    capture={}
    for tag,frame,values in re.findall(r"\b(GROVE_Z|GROVE_DEPTH|GROVE_WIND) f=(\d+) ([^\r\n]+)",data):
        capture.setdefault((tag,int(frame)),[]).append(depth.fields(values))
    need(set(capture)=={(tag,f) for tag in ("GROVE_Z","GROVE_DEPTH","GROVE_WIND") for f in views},
         "unmatched depth or material")
    result={}
    for frame,n,eye,aim in expected:
        stamp,mask=views[frame]
        head,=capture["GROVE_DEPTH",frame]
        wind,=capture["GROVE_WIND",frame]
        need(head["key"]==depth.one(index,"RAD_CANOPY",frame)["key"],"wrong rendered view")
        for key,requested in (("eye",eye),("aim",aim+",0")):
            need(np.max(abs(depth.numbers(stamp[key],3)-depth.numbers(requested,3)))<.006,
                 "eye or bearing mismatch")
        depth.numbers(wind["wind"],4)
        depth.numbers(",".join(wind[k] for k in ("epoch","wet","response")),3)
        need(0<=float(wind["wet"])<=1 and float(wind["response"])>0,"inactive shoot material")
        metres,weights=unpack(stamp,head,capture["GROVE_Z",frame],mask)
        result[int(n)]=(dict(stamp,frame=frame,shoots=wind,iw=head["iw"],drift=depth.drift_control(data)),
                        metres,weights)
    return result


def compare(first,second):
    need(first.keys()==second.keys(),"different stations")
    rows=[]
    for n,(a,base,weights) in first.items():
        b,trial,w=second[n]
        need(np.array_equal(weights,w) and
             all(a.get(k)==b.get(k) for k in a.keys()|b.keys() if k!="gust"),"changed eye, weather or clock")
        row=dict(stop=n,frame=a["frame"],hemMatched=a["gust"]==b["gust"])
        for distance in (5,10,20,40):
            before,after=base<=distance,trial<=distance
            pct=lambda mask:round(100*float(weights[mask].sum()),5)
            row[str(distance)+"m"]=dict(beyondBefore=pct(~before),beyondAfter=pct(~after),
                                        newlyBlocked=pct(~before&after),newlyOpen=pct(before&~after))
        rows.append(row)
    return rows
