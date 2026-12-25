"""Offline actual matched close specimen evidence. Does not claim pixel material identity."""
import hashlib,math,re
from pathlib import Path
from PIL import Image
TARGETS={"BankCelandine":("eb21d94886ba946f","/StudioGroundArtCC0/celandine_01/"),"BankTuft":("665a67b552c794ad","/StudioGroundArtCC0/grass_medium_02/"),"ForestFern":("3a15379f686eec2d","/Scans/Fern/fern_02_2k/")}
BUFFERS=("Lit","BaseColor","ShadingModel","SubsurfaceColor")
def rows(raw,marker):
    return [dict(re.findall(r"([a-z_0-9]+)=([^ ]+)",line.strip())) for line in raw.splitlines() if marker+" " in line]
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def verify(log,folder):
    raw=Path(log).read_text(errors="replace")
    assert raw.count("STUDIO_GROUND_TRANSMISSION_MACRO PASS targets=3 channels=4 matched_camera=1 matched_owner_light=1 optical_material_identity=0 release=0")==1
    views=rows(raw,"STUDIO_GROUND_TRANSMISSION_VIEW"); pixels=rows(raw,"STUDIO_GROUND_TRANSMISSION_PIXELS"); slots=rows(raw,"STUDIO_GROUND_TRANSMISSION_SLOT")
    assert len(views)==len(pixels)==12 and len(slots)==15
    out={}
    for target,(sid,fragment) in TARGETS.items():
        s=[v for v in slots if v["scene"]==target];assert len(s)==5
        binding={tuple(v[k] for k in ("id","source","slot","source_material","effective","master","same_source","blend","two_sided","foliage","rooted","wpo","actual_index")) for v in s}
        assert len(binding)==1
        b=next(iter(binding));assert b[0]==sid and fragment in b[1] and b[2]=="0" and b[8:12]==("1","1","1","1")
        if target=="ForestFern":assert "/MI_LivingFern.MI_LivingFern" in b[4]
        else:assert b[3]==b[4] and fragment in b[4]
        items={};first=None
        for buffer in BUFFERS:
            v=[x for x in views if x["target"]==target and x["buffer"]==buffer];q=[x for x in pixels if x["target"]==target and x["buffer"]==buffer]
            assert len(v)==len(q)==1 and v[0]["id"]==q[0]["id"]==sid and v[0]["actual_view"]==v[0]["calm"]=="1" and q[0]["optical_identity"]=="0"
            coords=tuple(float(y) for k in ("projected_box","root","upper") for y in q[0][k].split(","))
            assert len(coords)==8 and all(math.isfinite(x) for x in coords) and 0<=coords[0]<coords[2]<2560 and 0<=coords[1]<coords[3]<1600
            if first is None:first=coords
            else:assert max(abs(x-y) for x,y in zip(first,coords))<=2.5,"actual projected position drift"
            path=Path(folder)/f"StudioGroundTransmission{target}{buffer}0.png"
            with Image.open(path) as image:
                assert image.size==(2560,1600)
                # Zero subsurface is a valid failure observation, not a missing image.
                if buffer!="SubsurfaceColor":assert any(high>low for low,high in image.convert("RGB").getextrema())
            items[buffer]={"image":str(path),"sha256":sha(path),"projected_geometry":coords}
        out[target]={"actual_slot":b,"buffers":items}
    return {"status":"ACTUAL_MATCHED_CLOSE_GROUND_BUFFERS_PENDING_PIXEL_REVIEW","log_sha256":sha(Path(log)),"targets":out,"pixel_material_association":False,"release_eligible":False}
