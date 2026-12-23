"""Separate native residual-young trial qualification; never a release receipt."""
from pathlib import Path
from PIL import Image
from AspenTrialWind import route,inspect
from YoungAdoption import residual_roster
from WindPyramid import pair
from WindRenderedRigid import projected_bands,verdict
import hashlib

def roster_names(roster):
    return sorted({r["asset"].rsplit(".",1)[-1] for r in roster["static"]})

def commands(roster):
    names=roster_names(roster)
    return route(names) if names else None

def bounded_metrics(motion,project):
    root,top=([float(x) for x in project[i].split(",")] for i in (2,3))
    stature=abs(root[1]-top[1])
    if stature<=50:return False
    measured=[x for x in motion if x["status"]=="MEASURED"]
    return bool(measured) and all(max(p["total_motion_p90_px"][k] for k in ("crown_left","crown_right"))<=stature*.20 for p in measured)

def qualify(log,images,expected_roster):
    names=roster_names(expected_roster)
    if not names:return {"status":"NO_RETAINED_STATIC_YOUNG","promotion_authority":False}
    native=inspect(log,species=names,static=True,require_visual_bounds=True)
    text=Path(log).read_text(errors="replace").split("LANTERN_ROUTE command=LanternTwin ok=1",1)[1]
    assert residual_roster(text,aspen_trial=True)==expected_roster,"Actual residual cohort changed"
    assert len(images)==len(names)*6
    result=[]
    for i,row in enumerate(native["source_species"]):
        assert "/Game/BlackAlder/RuntimeWind/" in row[1],"Actual bounded source derivative required"
        group=images[i*6:i*6+6]
        for path in group:
            with Image.open(path) as im:assert im.size==(1600,900)
        project=native["projections"][2*i];bands=projected_bands(project)
        states={name:[pair(a,b,bands) for a,b in zip(seq,seq[1:])] for name,seq in (("calm",group[:3]),("breeze",group[3:]))}
        status=verdict(states["calm"],states["breeze"])
        if native["visual_bounds"][i]["blocked"]:status="VISUAL_OCCLUSION_UNRESOLVED"
        elif not bounded_metrics(states["breeze"],project):status="MOTION_UNBOUNDED_OR_UNMEASURED"
        def file_hash(path):
            with Path(path).open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
        result.append({"asset":row[0],"status":status,"states":states,"frames":[{"path":str(p),"sha256":file_hash(p)} for p in group]})
    return {"status":"PASS" if all(r["status"]=="DIFFERENTIAL_CROWN_MOTION_OBSERVED" for r in result) else "FAIL",
            "native":native,"roster":expected_roster,"results":result,"promotion_authority":False}
