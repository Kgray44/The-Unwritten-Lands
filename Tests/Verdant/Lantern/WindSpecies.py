"""Independent real rendered wind species route, not the core twin gate."""
from pathlib import Path
import re,json

def names(palette):
    source=json.loads(Path(palette).read_text(encoding="utf-8"))
    return [entry["package"].split("/")[-1] for role in ("Alder","Sapling","Spruce","SpruceSapling") for entry in source["palette"][role]]

def route(palette):
    # Native normal menu travel and existing authority wind edit. Each actual
    # specimen has three calm and three breeze shots at the same stand/view.
    actions=["205:Genesis.BookRoute LanternValleys","410:Genesis.BookRoute LanternTwin","528:Genesis.BookRoute LanternResume"]
    species=names(palette)
    assert len(species)==21 and len(set(species))==len(species)
    for i,name in enumerate(species):
        frame=1000+i*360
        actions.extend((f"{frame}:Genesis.BookRoute LanternWindSpecies_{name}",
            f"{frame+5}:Genesis.BookRoute LanternWindCalmSet",f"{frame+100}:Genesis.BookRoute LanternWindCalmRead",
            f"{frame+105}:Shot",f"{frame+130}:Shot",f"{frame+155}:Shot",
            f"{frame+160}:Genesis.BookRoute LanternWindBreezeSet",f"{frame+255}:Genesis.BookRoute LanternWindBreezeRead",
            f"{frame+260}:Shot",f"{frame+285}:Shot",f"{frame+310}:Shot",
            f"{frame+330}:Genesis.BookRoute LanternWindRestore"))
    actions.extend((f"{1000+len(species)*360}:Genesis.BookRoute LanternOpen",f"{1020+len(species)*360}:Genesis.BookRoute LanternReturn",f"{1040+len(species)*360}:Genesis.BookRoute LanternLeave"))
    return ",".join(actions)

def visual_bounds(text,source_rows,*,required=False):
    rows=re.findall(r"LANTERN_WIND_VISUAL_BOUNDS asset=(\S+) blocked=(\d+) checks=(\d+) occluders=(\d+)",text)
    if not rows and not required:return []
    assert len(rows)==len(source_rows),"Missing actual source visual-bounds sightline receipts"
    assert all(r[0]==source[0] and 0<=int(r[1])<=int(r[2]) and r[2] in ("5","7") and int(r[3])>0 for r,source in zip(rows,source_rows)),"Invalid native visual-bounds source roster"
    return [{"asset":r[0],"blocked":int(r[1]),"checked":int(r[2]),"actual_occluders":int(r[3])} for r in rows]

def inspect(log,palette,*,require_visual_bounds=False):
    expected=names(palette);text=Path(log).read_text(errors="replace")
    bad=re.search(r"LANTERN_ROUTE command=\S+ ok=0|Fatal error|Ensure condition failed",text)
    assert not bad, f"Native route rejected: {bad.group(0) if bad else None}"
    rows=re.findall(r"LANTERN_WIND_SPECIES asset=(\S+) material=(\S+) pipeline=(\S+) root=([-.,\d]+) height_cm=([.\d]+) camera=([-.,\d]+) rotation=([-.,\d]+)",text)
    actual=[r[0].split(".")[0].split("/")[-1] for r in rows]
    assert actual==expected, f"Expected {len(expected)} source specimens, observed {len(actual)}; ordered identity mismatch: {actual}"
    wind=re.findall(r"LANTERN_WIND state=(\w+) speed=([.\d]+) amplitude=([.\d]+) camera=([-.,\d]+)",text)
    assert [w[0] for w in wind]==["calm","breeze"]*len(expected), f"Expected {2*len(expected)} paired weather readbacks, observed {len(wind)}"
    for i,row in enumerate(rows):
        assert row[2]==("actual_static_material" if i<17 else "actual_gpu_dynamic_wind"), f"{row[0]}: wrong actual wind provider {row[2]}"
        assert float(row[4])>5., f"{row[0]}: observed height too small ({row[4]} cm)"
        calm,breeze=wind[2*i:2*i+2]
        assert float(calm[1])<.01 and float(breeze[1])>5. and calm[3]==breeze[3], f"{row[0]}: actual weather/camera mismatch {calm} vs {breeze}"
    visible=re.findall(r"LANTERN_WIND_CAMERA_VISIBILITY pawn_hidden=(\d+) attached=(\d+) newly_hidden=(\d+) sightline=(\d+)",text)
    restored=re.findall(r"LANTERN_WIND_CAMERA_RESTORE restored=(\d+) remaining=(\d+)",text)
    assert len(visible)==len(restored)==len(expected), f"Native unoccluded camera setup/restore receipts {len(visible)}/{len(restored)}; expected {len(expected)}"
    for i,(seen,closed) in enumerate(zip(visible,restored)):
        assert seen[0]=="1" and seen[3]=="3" and int(closed[0])==int(seen[2]) and closed[1]=="0", f"{expected[i]}: private camera visibility/restore invalid {seen}/{closed}"
    project=re.findall(r"LANTERN_WIND_PROJECT asset=(\S+) state=(\w+) root=([-.,\d]+) top=([-.,\d]+) left=([-.,\d]+) right=([-.,\d]+) viewport=(\d+,\d+) camera=([-.,\d]+) fov=([.\d]+)",text)
    assert len(project)==2*len(expected), f"Expected {2*len(expected)} native projections, observed {len(project)}"
    def numbers(v):return [float(x) for x in v.split(",")]
    for i,row in enumerate(rows):
        calm,breeze=project[2*i:2*i+2]
        assert calm[0]==breeze[0]==row[0] and calm[1]=="calm" and breeze[1]=="breeze", f"{row[0]}: projection specimen/phase mismatch"
        assert calm[6]==breeze[6]=="1600,900", f"{row[0]}: native viewport mismatch {calm[6]} vs {breeze[6]}"
        assert abs(float(calm[8])-float(breeze[8]))<.01, f"{row[0]}: camera FOV drift {calm[8]} vs {breeze[8]}"
        for a,b in zip(numbers(calm[7]),numbers(breeze[7])):assert abs(a-b)<.05, f"{row[0]}: camera position drift {calm[7]} vs {breeze[7]}"
        for j in range(2,6):
            assert all(abs(a-b)<.10 for a,b in zip(numbers(calm[j]),numbers(breeze[j]))), f"{row[0]}: projected {j} band drift {calm[j]} vs {breeze[j]}"
    assert "LANTERN_ROUTE command=LanternLeave ok=1" in text, "Native return to Windward not proven"
    return {"source_species":rows,"weather_readbacks":wind,"projections":project,"visual_bounds":visual_bounds(text,rows,required=require_visual_bounds),"caution":"Actual native placement and wind readbacks; separate raw rendered frame review required."}
