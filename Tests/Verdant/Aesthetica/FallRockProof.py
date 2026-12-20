"""Read the pinned survey, master graphs and Q archive. Does not launch Unreal."""
import ast
import hashlib
import math
import re
import struct
import sys
from pathlib import Path

# These offsets and tagged properties are only for the hashed editor packages.
# Reject any other version, including Git LFS pointers.
MAP="4442a858241c9609b09773bebe0507596ff7228f97864baf53aed55921d98792"
AFTER="c1a66db882f71fb3b5612448bc75cedb0e04b3606a4e7b6ac80ef286ad7d29b8"
BED="5f8c4e3238df0598faa3116112ba66cf073871bd5c39612c18f511d40dfa7be8"
MI_A="bb7a49ef7214fc63451bb849a36ada51c824af6e25e1f8d5b3ef768d91a0ebed"
MI_B="d240f834dcb1081e694440ed0533821c0bd8048f8f43867f66da11d038f99afe"


def pinned(path,digest):
    data=path.read_bytes()
    assert hashlib.sha256(data).hexdigest()==digest, path
    return data


def i32(data,offset):
    return struct.unpack_from("<i",data,offset)[0]


def names(data):
    path=data.index(b"/Game/UnwrittenLands/")
    count,offset=struct.unpack_from("<ii",data,path+4+i32(data,path-4))
    rows=[]
    for _ in range(count):
        size=i32(data,offset)
        assert size>0
        rows.append(data[offset+4:offset+3+size].decode("ascii"))
        offset+=8+size
    return rows


def tag(table,key):
    return struct.pack("<ii",table.index(key),0)


def properties(data):
    table=names(data)
    def typed(name,kind,size):
        return tag(table,name)+tag(table,kind)+struct.pack("<iiB",0,size,0)
    out={}
    key=typed("ParameterName","NameProperty",8)
    scalar=typed("DefaultValue","FloatProperty",4)
    for m in re.finditer(re.escape(key),data):
        p=m.start()
        name=table[i32(data,p+25)]
        if data[p-29:p-4]==scalar:
            out[name]=struct.unpack_from("<f",data,p-4)[0]
    return out


def overrides(data):
    table=names(data)
    out={}
    for key in ("GroundTint","DetailStrength","LooseCover","SoilExposure","GrainRelief","GrainContrast"):
        p=data.index(tag(table,key),7500)
        v=data.index(tag(table,"ParameterValue"),p)
        out[key]=struct.unpack_from("<4f",data,v+49) if key=="GroundTint" else struct.unpack_from("<f",data,v+25)[0]
    return out


def material(checkout):
    walk=(checkout/"Source/UnwrittenLands/UI/WayfinderII/SurveyWalk.h").read_text().replace("\r","")
    assert "Mesh->SetMaterial(0,Island.TerrainMaterial.Get());" in walk
    assert "P.UV0=FVector2D(S->X*.25,S->Y*.25);" in walk
    assert "P.UV1=FVector2D(-S->ElevationM,0.);" in walk
    assert "V.UV1=FVector2D(Depth*.01,0.);" in walk
    root=checkout/"Content/UnwrittenLands"
    level=pinned(root/"Worlds/Maps/L_Windward.umap",MAP)
    table=names(level)
    for key,value in (("TerrainMaterial","MI_Afterwash"),("BankMaterial","MI_StreamDeposits"),
                      ("OceanMaterial","MI_RiverSurf")):
        prop=tag(table,key)+tag(table,"ObjectProperty")+struct.pack("<iiB",0,4,0)
        assert level.count(prop)==1
        index=i32(level,level.index(prop)+len(prop))
        entry=0x1a23+40*(-index-1)
        assert index<0 and table[i32(level,entry+8)]=="MaterialInstanceConstant"
        assert table[i32(level,entry+20)]==value
        print(key,index,value)
    a=root/"Environment"
    b=root/"Verdant/Aesthetica/F4B"
    mi=pinned(a/"MI_Afterwash.uasset",MI_A)
    mj=pinned(b/"MI_Bedrock.uasset",MI_B)
    assert b"/M_Afterwash.M_Afterwash'" in mi and b"/F4B/M_Bedrock.M_Bedrock'" in mj
    actual=overrides(mi)
    assert actual==overrides(mj) and round(actual["DetailStrength"],5)==.88
    ma=pinned(a/"M_Afterwash.uasset",AFTER)
    mb=pinned(b/"M_Bedrock.uasset",BED)
    assert b"MaterialExpressionTextureCoordinate" not in ma
    assert b"MaterialExpressionWorldPosition" in ma and b"MaterialExpressionWorldPosition" in mb
    assert b"float2 uv = p.xy + p.z*float2(.14,-.19);" in ma
    nb=names(mb)
    uv=tag(nb,"CoordinateIndex")+tag(nb,"IntProperty")+struct.pack("<iiBi",0,4,0,1)
    assert mb.count(uv)==1 and mb.count(b"MaterialExpressionTextureCoordinate")==1
    pa,pb=properties(ma),properties(mb)
    assert pa.items()<=pb.items() and pb["SurfaceMix"]==pb["CliffMix"]==1.
    assert pb["CliffTileCm"]==128. and "BankUV" in nb
    assert b"1.-smoothstep(0.,.0025,max(BankUV.x,BankUV.y))" in mb
    assert b"float soak = smoothstep(.01,.98,BankUV.y);" in mb
    assert b"float stone = 1.-smoothstep(.017,.063,VertexData.g-VertexData.b);" in ma
    assert b"float stone = 1.-smoothstep(.017,.063,VertexData.g-VertexData.b);" in mb
    recipe=ast.parse((checkout/"Tools/Verdant/Aesthetica/Bedrock.py").read_text())
    frames=next(ast.literal_eval(s.value) for s in recipe.body
                if isinstance(s,ast.Assign) and getattr(s.targets[0],"id","")=="FRAMES")
    assert all(("float3"+str(row)).encode() in mb for pair in frames for section in pair for row in section)
    print("material PASS, zero stock mesh UV inputs, F4B BankUV=1, six common overrides match")
    return frames


def ratio(u,v,n):
    # Singular-value ratio of a two-row mapping on the tangent plane.
    def dot(a,b):
        return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
    det=abs(dot(n, (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])))
    trace=dot(u,u)+dot(v,v)-dot(u,n)**2-dot(v,n)**2
    return (trace+math.sqrt(max(0.,trace*trace-4*det*det)))/(2.*max(1.e-12,det))


def sweep(frames):
    old,new=[],[]
    for angle in range(0,360,2):
        a=math.radians(angle)
        for grade in range(60,89,2):
            b=math.radians(grade)
            x,y=math.sin(b)*math.cos(a),math.sin(b)*math.sin(a)
            n=(x,y,math.cos(b))
            old.append(ratio((1,0,.14),(0,1,-.19),n))
            aspect=(-.907735*x-.419543*y,.419543*x-.907735*y)
            worst=0.
            for d,axis in enumerate(aspect):
                # Every chart with nonzero weight, both signs and the
                # four extreme combinations of the bend derivatives.
                if axis*axis<=.2*(aspect[0]**2+aspect[1]**2):
                    continue
                u,v=frames[d][int(axis<0)]
                for r,s in ((1,1),(1,-1),(-1,1),(-1,-1)):
                    du=tuple(z+.135*r*k for z,k in zip(u,(.53,-.83,.45)))
                    dv=tuple(z+.049*s*k for z,k in zip(v,(-.37,.21,1.17)))
                    worst=max(worst,ratio(du,dv,n))
            new.append(worst)
    assert all(1.<=x for x in new) and sum(x>3 for x in new)==36
    assert sum(x>3 for x in old)==1677
    for label,data in [('Afterwash',old),('F4B',new)]:
        data.sort()
        size=len(data)
        print(label, size,'p50/p95/max', *(round(data[int((size-1)*q)],3) for q in (.5,.95,1.)),
              'over 3:1',sum(v>3. for v in data))

def elongation(image,rect):
    x0,y0,x1,y1=rect
    def l(x,y):
        r,g,b=image[x,y][:3]
        return .2126*r+.7152*g+.0722*b
    xx=xy=yy=0.
    for y in range(y0,y1):
        for x in range(x0,x1):
            dx=l(x+1,y)-l(x-1,y)
            dy=l(x,y+1)-l(x,y-1)
            # Clip the largest changes from e.g. a single hard edge.
            w=min(1., 64./max(1.,dx*dx+dy*dy))
            xx+=w*dx*dx
            yy+=w*dy*dy
            xy+=w*dx*dy
    g=math.hypot(xx-yy,2*xy)
    return math.sqrt((xx+yy+g)/(xx+yy-g)),math.degrees(.5*math.atan2(2*xy,xx-yy))


def archive(archive_root):
    from PIL import Image
    log=(archive_root/"Evidence/Valley159Q.log").read_text(encoding="utf8",errors="replace")
    screens=archive_root/"Tests/BookRoute-Valley159Q/Saved/Screenshots/WindowsEditor"
    assert "LoadMap: /Game/UnwrittenLands/Worlds/Maps/L_Windward" in log
    assert re.findall(r"PROVINCE_GRID seed=(\d+) blocks=\d+ falls=1 open=1",log)==["232","204","17437"]
    assert re.findall(r"PROVINCE_WALK open=1 ground=(\w+)",log)==[
        "99a651677a7bd471","0a58ac216a7ca09f","53b7023109ae0839"]
    assert len(re.findall(r"PROVINCE_WALK exit=1 [^\n]* restored=1",log))==3
    for shot,digest,wall,nearby in (
        (16,"f2698d6b953d2b2d2c6a1e7a17246cecb0e8dab2f6786f4de940d4549447b78f",(139,89,222,161),(866,96,952,166)),
        (34,"71cedf454292b3e60468d2c1af3155d9e6c12c1e5fb9aae490f241a6349fb98d",(1100,105,1180,170),(100,105,180,165)),
        (53,"558fc73500ff728b344be9bf0a38fab91d1c596ff334a1aa37ffd6b545c33b0d",(570,118,664,193),(1097,112,1197,185)),
    ):
        path=screens/f"ScreenShot{shot:05d}.png"
        pinned(path,digest)
        with Image.open(path) as im:
            assert im.size==(1280,720)
            print("Q",shot, "wall/nearby image gradient ratios",
                  *(round(elongation(im.load(),r)[0],3) for r in (wall,nearby)))


def rings():
    """Independent reference, using incident face sets instead of the C++ bit field."""
    from bisect import bisect_left
    from collections import defaultdict
    from itertools import product
    from random import Random
    rim=21/8192
    assert struct.unpack("<e",struct.pack("<e",rim))[0]==rim
    assert .0025<rim<.01 and 4/255<.017<5/255
    # Both inside and outside the diagonal of a signed 16 m block.
    faces=[]
    for x,y in product(range(-8,8),repeat=2):
        faces.extend([((x,y),(x,y+1),(x+1,y)),((x+1,y+1),(x+1,y),(x,y+1))])
    # Same coarse fan touching the right edge as Survey::Grid.
    faces.extend([((16,0),(8,y),(8,y+1)) for y in range(-8,8)])
    def replay(order,foul):
        ring=defaultdict(set)
        for t in order:
            for v in t:
                ring[v].add(t)
        def safe(t):
            return (t[0][0]!=16 and all(v not in foul for v in t))
        # Flat grove, steep wall and smooth top in the same grid.
        eligible={p for p,r in ring.items() if abs(p[1])<5 and len(r)==6 and all(map(safe,r))}
        split=[any(v in eligible for v in t) for t in order]
        moved=[i*3 for i,use in enumerate(split) if use]
        draws=[[t for i,t in enumerate(order) if split[i]==use] for use in (False,True)]
        assert all(draws) and all(safe(t) for t in draws[1])
        for i,t in enumerate(order):
            pos=bisect_left(moved,i*3)
            stone=pos<len(moved) and moved[pos]==i*3
            assert t==draws[stone][pos if stone else i-pos]
        shared=set(v for t in draws[0] for v in t)&set(v for t in draws[1] for v in t)
        assert not shared.intersection(eligible)
        assert all(v[0]!=8 for v in eligible)
        assert all(len(ring[v])==6 for v in eligible)
        return set(draws[1]),shared
    rng=Random(159)
    checks=0
    for sites in (set(),{(0,0)}, {(0,-4),(0,4),(7,2)}, {(i,1) for i in range(-8,9)}):
        expected=replay(faces,sites)
        for _ in range(8):
            shuffled=faces.copy()
            rng.shuffle(shuffled)
            assert replay(shuffled,sites)==expected
            checks+=len(shuffled)
    print("reference PASS", checks,"source-to-draw face lookups, 4 masks x 8 shuffles")


if __name__=="__main__":
    if not __debug__ or len(sys.argv)!=3:
        raise SystemExit("python -B FallRockProof.py <6b16133d checkout> <archive root>")
    sweep(material(Path(sys.argv[1])))
    rings()
    archive(Path(sys.argv[2]))
