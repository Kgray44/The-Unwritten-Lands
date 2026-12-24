"""Read the actual provider FBX binary source, not inferred catalog sizes."""
from pathlib import Path
import math,struct,zlib
def inspect(path):
    data=path.read_bytes()
    if not data.startswith(b"Kaydara FBX Binary  \0\x1a\0"):raise ValueError("unsupported FBX header")
    version=struct.unpack_from("<I",data,23)[0]
    fmt="<QQQB" if version>=7500 else "<IIIB";size=struct.calcsize(fmt)
    objects={};edges=[];units={}
    def property(off):
        t=chr(data[off]);off+=1
        primitive={"Y":"h","C":"?","I":"i","F":"f","D":"d","L":"q"}
        if t in primitive:
            f=primitive[t];return struct.unpack_from("<"+f,data,off)[0],off+struct.calcsize(f)
        if t in "SR":
            n=struct.unpack_from("<I",data,off)[0];off+=4
            return (data[off:off+n].decode("utf8",errors="replace") if t=="S" else n),off+n
        if t in "fdlibc":
            n,enc,z=struct.unpack_from("<III",data,off);off+=12
            return ("ARRAY",t,n,enc,off,z),off+z
        raise ValueError("Unsupported FBX property "+t)
    def array(row):
        _,t,n,enc,off,z=row
        f={"f":"f","d":"d","l":"q","i":"i","b":"?","c":"b"}[t]
        raw=data[off:off+z]
        if enc not in (0,1):raise ValueError("bad FBX compression")
        if enc:raw=zlib.decompress(raw)
        if len(raw)!=n*struct.calcsize(f):raise ValueError("bad FBX array length")
        return struct.unpack("<"+str(n)+f,raw)
    def visit(start,end,current=None):
        off=start
        while off+size<=end:
            limit,count,sz,length=struct.unpack_from(fmt,data,off)
            if not limit:break
            if not off<limit<=end:raise ValueError("invalid FBX object boundary")
            name=data[off+size:off+size+length].decode("ascii")
            cursor=off+size+length;values=[]
            for _ in range(count):v,cursor=property(cursor);values.append(v)
            if cursor>limit:raise ValueError("invalid FBX property bounds")
            scope=current
            if name in ("Geometry","Model"):
                scope={"type":name,"name":values[1].split("\x00")[0],"kind":values[2]};objects[values[0]]=scope
            if name in ("Vertices","PolygonVertexIndex") and scope and scope["type"]=="Geometry":scope[name]=values[0]
            if name=="P" and values:
                if values[0] in ("UnitScaleFactor","OriginalUnitScaleFactor"):units[values[0]]=values[-1]
                if scope and scope["type"]=="Model":
                    if values[0] in ("Lcl Scaling","Lcl Rotation","Lcl Translation"):
                        scope[values[0]]=values[-3:]
                    elif values[0] in ("RotationOrder","PreRotation","PostRotation","RotationPivot","RotationOffset","GeometricRotation","GeometricScaling"):
                        scope[values[0]]=values[4:]
            if name=="C" and values and values[0]=="OO":edges.append(values[1:3])
            visit(cursor,limit,scope);off=limit
    visit(27,len(data))
    if units!={"UnitScaleFactor":1.,"OriginalUnitScaleFactor":1.}:raise ValueError("unexpected source units")
    rows=[]
    for src,dst in edges:
        g=objects.get(src);m=objects.get(dst)
        if not g or not m or g["type"]!="Geometry" or m["type"]!="Model" or m["kind"]!="Mesh":continue
        vs=array(g["Vertices"]);polys=array(g["PolygonVertexIndex"])
        if len(vs)%3 or not vs or not all(map(math.isfinite,vs)):raise ValueError("invalid source positions")
        scale=m.get("Lcl Scaling")
        if not scale or any(abs(x-100.)>.001 for x in scale):raise ValueError("actual authored FBX scale changed")
        if len(m.get("Lcl Rotation",[]))!=3:raise ValueError("missing FBX authored rotation")
        dims=[(max(vs[i::3])-min(vs[i::3]))*scale[i] for i in range(3)]
        n=triangles=0
        for t in polys:
            i=-t-1 if t<0 else t
            if i>=len(vs)//3:raise ValueError("invalid FBX face index")
            n+=1
            if t<0:
                if n<3:raise ValueError("invalid source polygon")
                triangles+=n-2;n=0
        if n:raise ValueError("unterminated source polygon")
        row={"node":m["name"],"triangles":triangles,"raw_dimensions_m":[max(vs[i::3])-min(vs[i::3]) for i in range(3)],
             "source_dimensions_cm":dims,"source_model_scale":scale,"source_rotation_deg":m["Lcl Rotation"],
             "source_translation_cm":m.get("Lcl Translation",[0,0,0])}
        if path.stem=="shrub_02_2k":
            # Actual FBX node rotation is default XYZ, no pre/post rotation
            # or extra pivot. Apply authored scale, Euler then Y-up -> Z-up.
            # Translation and handedness do not change bounding extents.
            assert m.get("RotationOrder",[0])==[0]
            for key in ("PreRotation","PostRotation","RotationPivot","RotationOffset","GeometricRotation"):
                assert all(abs(x)<1e-6 for x in m.get(key,[0,0,0])),(key,m["node"] if "node" in m else m["name"])
            assert all(abs(x-1)<1e-6 for x in m.get("GeometricScaling",[1,1,1]))
            rx,ry,rz=map(math.radians,m["Lcl Rotation"])
            sx,sy,sz=map(math.sin,(rx,ry,rz));cx,cy,cz=map(math.cos,(rx,ry,rz))
            lo=[math.inf]*3;hi=[-math.inf]*3
            for i in range(0,len(vs),3):
                x,y,z=(vs[i+j]*scale[j] for j in range(3))
                y,z=cx*y-sx*z,sx*y+cx*z
                x,z=cy*x+sy*z,-sy*x+cy*z
                x,y=cz*x-sz*y,sz*x+cz*y
                for j,v in enumerate((x,z,y)):
                    lo[j]=min(lo[j],v);hi[j]=max(hi[j],v)
            row["source_fbx_authored_dimensions_cm"]=[b-a for a,b in zip(lo,hi)]
        rows.append(row)
    if len({r["node"] for r in rows})!=len(rows) or not rows:raise ValueError("FBX mesh node identity mismatch")
    return {"fbx_version":version,"source_unit_scale_cm":units["UnitScaleFactor"],"models":rows}
def native_specs(root,validated):
    """Relate actual FBX authored native groups to independently verified glTF."""
    result=[]
    for row in validated:
        aid=row["id"];read=inspect(root/aid/(aid+"_2k.fbx"))
        key=lambda name:name.casefold().removesuffix("_lod0")
        gltf={key(q["node"]):q for q in row["meshes"]}
        specs=[]
        for f in read["models"]:
            source=dict(f);common=gltf.get(key(f["node"]))
            if common:
                if common["triangles"]!=f["triangles"]:raise ValueError("FBX and glTF topology mismatch")
                if aid=="shrub_02":
                    # The official FBX and glTF formats have different actual
                    # authored uniform size for these four nodes. Preserve the
                    # one imported (FBX), and independently retain glTF evidence
                    # of equal topology and distinct source size, not rescaling.
                    fbx=f["source_fbx_authored_dimensions_cm"]
                    independent=common["source_dimensions_cm"]
                    ratios=[a/b for a,b in zip(fbx,independent)]
                    if any(abs(x-.8125)>.02 for x in ratios):raise ValueError("Unexpected FBX/glTF authored size relationship")
                    source.update(source_dimensions_cm=fbx,independent_gltf_dimensions_cm=independent,
                                  fbx_to_gltf_dimension_ratio=ratios,independent_gltf_node=common["node"],admission="native_qualification_pending")
                else:
                    source.update(source_dimensions_cm=common["source_dimensions_cm"],independent_gltf_node=common["node"],
                                  admission="native_qualification_pending")
            elif aid=="dead_tree_trunk_02" and f["node"] in (aid+"_LOD1",aid+"_LOD2",aid+"_LOD3"):
                source["admission"]="catalogue_only_alternate_lod"
            elif aid=="shrub_04" and f["node"].endswith("_LOD0"):
                source["admission"]="native_qualification_pending"
                source["independent_gltf_group"]=gltf[aid]["node"]
            else:raise ValueError("No legitimate FBX native group counterpart "+f["node"])
            specs.append(source)
        if aid=="shrub_04":
            if len(specs)!=4 or sum(q["triangles"] for q in specs)!=gltf[aid]["triangles"]:raise ValueError("grouped glTF/independent FBX shrubs disagree")
        elif aid=="dead_tree_trunk_02":
            if len(specs)!=4 or len([q for q in specs if "independent_gltf_node" in q])!=1:raise ValueError("source LOD group mismatch")
        elif len(specs)!=len(gltf):raise ValueError("missing FBX models")
        result.append({"id":aid,"geometry_format":"official_fbx_with_authored_model_transform","source_unit_scale_cm":read["source_unit_scale_cm"],"meshes":specs})
    if sum(len(r["meshes"]) for r in result)!=31:raise ValueError("unexpected actual FBX roster")
    return result
