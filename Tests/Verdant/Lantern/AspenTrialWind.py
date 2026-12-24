"""Separate actual native skeletal species witness for an explicit Aspen trial.

This never changes the original 21-variant source comparison gate or grants
release authority. Intended for an exact native private editor candidate
launched with -LanternAspenTrial under the normal worker lease.
"""
from pathlib import Path
import re
from WindSpecies import visual_bounds

def names():
    return [f"Tree_{species}_01_{variant}" for species in ("European_Aspen","Norway_Spruce") for variant in "ABCD"]

def qualified_names():
    return ["Tree_European_Aspen_01_D"]+[f"Tree_Norway_Spruce_01_{v}" for v in "ABCD"]

def qualified_mature_draws(text):
    # All canonical tree draws, including the young forms, must still exist.
    rows=re.findall(r"LANTERN_DRAW form=(\d+) mesh=(\S+) count=(\d+)",text)
    total=0
    for form,path,count in rows:
        form=int(form);count=int(count)
        if not form:continue
        role="European_Aspen" if form in (201,301) else "Norway_Spruce"
        allowed="D" if role=="European_Aspen" else "ABC"
        assert any(path==f"/Game/Megaplant_Library/Tree_{role}/Tree_{role}_01/Tree_{role}_01_{v}.Tree_{role}_01_{v}" for v in allowed),path
        assert count>0
        total+=count
    assert total==8922, f"Expected canonical 8,922 tree draws, got {total}"
    return total

def route(species=None):
    species=names() if species is None else list(species)
    assert species and len(set(species))==len(species)
    cmds=["205:Genesis.BookRoute LanternValleys","410:Genesis.BookRoute LanternTwin","528:Genesis.BookRoute LanternResume"]
    for i,name in enumerate(species):
        n=1000+i*360
        cmds.extend((f"{n}:Genesis.BookRoute LanternWindSpecies_{name}",f"{n+5}:Genesis.BookRoute LanternWindCalmSet",
            f"{n+100}:Genesis.BookRoute LanternWindCalmRead",f"{n+105}:Shot",f"{n+130}:Shot",f"{n+155}:Shot",
            f"{n+160}:Genesis.BookRoute LanternWindBreezeSet",f"{n+255}:Genesis.BookRoute LanternWindBreezeRead",
            f"{n+260}:Shot",f"{n+285}:Shot",f"{n+310}:Shot",f"{n+330}:Genesis.BookRoute LanternWindRestore"))
    n=1000+len(species)*360
    cmds.extend((f"{n}:Genesis.BookRoute LanternOpen",f"{n+20}:Genesis.BookRoute LanternReturn",f"{n+40}:Genesis.BookRoute LanternLeave"))
    return ",".join(cmds)

def native_data(text,rows):
    data=re.findall(r"LANTERN_WIND_NATIVE_DATA asset=(\S+) groups=(\d+) group_bones=(\d+) chains=(\d+) authored_structure=(\d+) ref_bones=(\d+) enabled=1",text)
    assert len(data)==len(rows),"Actual protected native wind bone/group counts missing"
    result=[]
    for d,row in zip(data,rows):
        assert d[0]==row[0] and all(int(x)>0 for x in d[1:4]) and int(d[5])>1,"Invalid actual skeletal data counts"
        result.append({"asset":d[0],"groups":int(d[1]),"group_bones":int(d[2]),"chains":int(d[3]),"authored_structure":int(d[4]),"ref_bones":int(d[5])})
    return result

def inspect(log,*,require_visual_bounds=True,species=None,static=False):
    species=names() if species is None else list(species)
    text=Path(log).read_text(encoding="utf8",errors="replace")
    assert "LANTERN_ASPEN_TRIAL explicit=1 native_meshes=4" in text,"Actual trial source flag/asset admission missing"
    assert not re.search(r"LANTERN_ROUTE command=\S+ ok=0|Fatal error|Ensure condition failed|LANDSCAPE stock fallback|WILDWOOD_REGROWTH fallback",text),"Actual native trial revealed failure"
    rows=re.findall(r"LANTERN_WIND_SPECIES asset=(\S+) material=(\S+) pipeline=(\S+) root=([-.,\d]+) height_cm=([.\d]+) camera=([-.,\d]+) rotation=([-.,\d]+)",text)
    assert [r[0].split(".")[0].split("/")[-1] for r in rows]==species,"Exact source specimen identity missing"
    assert all(r[2]==("actual_static_material" if static else "actual_gpu_dynamic_wind") and float(r[4])>5. for r in rows),"Actual native source provider required"
    wind=re.findall(r"LANTERN_WIND state=(\w+) speed=([.\d]+) amplitude=([.\d]+) camera=([-.,\d]+)",text)
    assert len(wind)==2*len(rows),"Actual paired weather receipts missing"
    project=re.findall(r"LANTERN_WIND_PROJECT asset=(\S+) state=(\w+) root=([-.,\d]+) top=([-.,\d]+) left=([-.,\d]+) right=([-.,\d]+) viewport=(\d+,\d+) camera=([-.,\d]+) fov=([.\d]+)",text)
    visible=re.findall(r"LANTERN_WIND_CAMERA_VISIBILITY pawn_hidden=(\d+) attached=(\d+) newly_hidden=(\d+) sightline=(\d+)",text)
    restored=re.findall(r"LANTERN_WIND_CAMERA_RESTORE restored=(\d+) remaining=(\d+)",text)
    assert len(project)==len(wind) and len(visible)==len(restored)==len(rows),"Exact native projection and unoccluded camera receipts required"
    for i,source in enumerate(rows):
        calm,breeze=wind[2*i:2*i+2];a,b=project[2*i:2*i+2]
        assert calm[0]=="calm" and breeze[0]=="breeze" and float(calm[1])<.01 and float(breeze[1])>5. and float(calm[2])<.01 and float(breeze[2])>.1 and calm[3]==breeze[3]
        assert a[0]==b[0]==source[0] and a[1]=="calm" and b[1]=="breeze" and a[6]==b[6]=="1600,900"
        for j in (2,3,4,5,7):
            assert all(abs(float(x)-float(y))<.1 for x,y in zip(a[j].split(","),b[j].split(",")))
        assert abs(float(a[8])-float(b[8]))<.01
        assert visible[i][0]=="1" and visible[i][3]=="3" and int(restored[i][0])==int(visible[i][2]) and restored[i][1]=="0"
    assert "LANTERN_ROUTE command=LanternLeave ok=1" in text
    return {"source_species":rows,"weather_readbacks":wind,"projections":project,"visual_bounds":visual_bounds(text,rows,required=require_visual_bounds),"native_skeletal_data":native_data(text,rows) if not static else [],"publication_authority":False,"caution":"Actual native specimen/source receipts; real rendered differential motion and art review still mandatory."}
