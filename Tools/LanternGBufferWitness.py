"""Private matched actual renderer buffer witness route; no native launch.
Use only after exact source qualification in a development editor-game,
under the existing serial worker and isolated user dir. Buffer visualizations
are not raw GBuffer numeric export or a photometric lighting measurement.
"""
from pathlib import Path
import hashlib, math, re
from PIL import Image

SITES=("Ground","Dense","Clearing")
MODES=("Lit","BaseColor","Roughness","WorldNormal","MaterialAO","Lit")
PATTERN=r"LANTERN_BUFFER_READ requested=(\w+) actual=(\w+) visualize=(\d+) viewmode=(\d+) complete=(\d+) twin=(\d+) digest=([a-f0-9]+) pawn=([-.,\d]+) camera=([-.,\d]+) rotation=([-.,\d]+) fov=([.\d]+)"
SITE=r"LANTERN_SITE name=(\w+) twin=(\d+) xyz=([-.,\d]+) camera=([-.,\d]+) FOV=([.\d]+)"

def route(twin=True):
    commands=[(205,"Genesis.BookRoute LanternValleys"),(410,"Genesis.BookRoute LanternTwin" if twin else "Genesis.BookRoute LanternControl"),(528,"Genesis.BookRoute LanternResume")]
    frame=940
    for site in SITES:
        commands.append((frame,"Genesis.BookRoute LanternSite"+site))
        frame+=300
        for mode in MODES:
            if mode=="Lit":
                commands.extend(((frame,"r.BufferVisualizationTarget None"),(frame+1,"viewmode lit")))
            else:
                commands.extend(((frame,"r.BufferVisualizationTarget "+mode),(frame+1,"viewmode buffervisualization")))
            frame+=50
            commands.extend(((frame,"Genesis.BookRoute LanternBufferRead_"+mode),(frame+1,"Shot")))
            frame+=60
        frame+=120
    commands.extend(((frame,"Genesis.BookRoute LanternOpen"),(frame+40,"Genesis.BookRoute LanternReturn"),(frame+80,"Genesis.BookRoute LanternLeave")))
    return ",".join(f"{n}:{cmd}" for n,cmd in commands),frame+80

def inspect(text,twin=True):
    if "Fatal error" in text or "Ensure condition failed" in text or "Buffer visualization mode '" in text or re.search(r"LANTERN_ROUTE command=\S+ ok=0",text):raise ValueError("Native debug route failed")
    site=None;groups={}
    for line in text.splitlines():
        match=re.search(SITE,line)
        if match:
            site=match.group(1)
            if site not in SITES or site in groups or int(match.group(2))!=int(twin):
                raise ValueError("Unexpected/repeated buffer specimen site")
            groups[site]=[]
        match=re.search(PATTERN,line)
        if not match:continue
        if site is None:raise ValueError("Buffer lacks actual native site")
        mode,actual,visualize,viewmode,complete,actual_twin,digest,pawn,camera,rotation,fov=match.groups()
        if complete!="1" or int(actual_twin)!=int(twin) or digest!="845b1ddb" or mode not in MODES:
            raise ValueError("Native renderer mode or world identity not confirmed")
        if (mode=="Lit" and visualize!="0") or (mode!="Lit" and (visualize!="1" or actual!=mode)):
            raise ValueError("Wrong effective native buffer")
        vectors=[tuple(map(float,a.split(","))) for a in (pawn,camera,rotation)]
        if any(len(v)!=3 or not all(map(math.isfinite,v)) for v in vectors):
            raise ValueError("Invalid native camera position")
        groups[site].append({"mode":mode,"actual":actual,"visualize":int(visualize),"viewmode":int(viewmode),
                             "pawn":vectors[0],"camera":vectors[1],"rotation":vectors[2],"fov":float(fov)})
    if tuple(groups)!=SITES:raise ValueError("Missing ordered native sites")
    for site,rows in groups.items():
        if tuple(r["mode"] for r in rows)!=MODES:raise ValueError("Missing ordered material modes or Lit restoration")
        first=rows[0]
        for row in rows[1:]:
            if any(math.dist(first[name],row[name])>.05 for name in ("pawn","camera","rotation")) or abs(first["fov"]-row["fov"])>.001:
                raise ValueError("Actual native viewpoint changed between material buffers")
    if any(text.count("LANTERN_ROUTE command="+c+" ok=1")!=1 for c in ("LanternOpen","LanternReturn","LanternLeave")):
        raise ValueError("Private ordinary return route incomplete")
    return groups

def qualify(text,images,profile,job,engine,twin=True):
    """Called by a future owner-admitted editor-game driver, not standalone."""
    from GroundContactQualification import native_integrity
    commands,_=route(twin)
    if not native_integrity(text,job,engine,commands):
        raise ValueError("Native build/route/exit integrity failed")
    groups=inspect(text,twin)
    if len(images)!=len(SITES)*len(MODES):raise ValueError("Incomplete actual buffer images")
    rows=[];seen=set();profile=Path(profile).resolve()
    for (site,mode),image in zip(((site,mode) for site in SITES for mode in MODES),images):
        p=Path(image).resolve()
        if not p.is_relative_to(profile) or p in seen:raise ValueError("Repeated/escaped private frame")
        seen.add(p)
        with Image.open(p) as im:
            if im.size!=(1600,900) or im.format!="PNG":raise ValueError("Unexpected actual buffer capture dimensions")
            im.verify()
        with p.open("rb") as f:digest=hashlib.file_digest(f,"sha256").hexdigest()
        rows.append({"site":site,"mode":mode,"path":str(p),"sha256":digest})
    return {"status":"ACTUAL_BUFFER_VISUALIZATIONS_CAPTURED_REVIEW_REQUIRED","groups":groups,"images":rows,
            "source":job["sha"],"id":job["id"],"publication_authority":False,"release_eligible":False,
            "scope":"Actual effective renderer BaseColor, Roughness, WorldNormal, MaterialAO visualizations, Lit restored. Not raw values, not proof of final lighting or ground appearance."}
