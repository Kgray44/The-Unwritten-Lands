"""Check the fresh-world walk or compare the same airborne survey across recipes."""
import math
from pathlib import Path
import re
import sys


def one(data, marker):
    line, = re.findall(r"\b"+marker+r" ([^\r\n]+)", data)
    return dict(field.split("=",1) for field in line.split() if "=" in field)


def identity(path):
    data=path.read_text(errors="replace")
    assert "LogExit: Exiting." in data and "LANDSCAPE ready" in data
    assert not re.search(r": Error:|Fatal error|Ensure condition",data)
    version,available,producer,digest = ("7","0","00000000","84a44bd3")
    if "-VerdantGenesis" in data:
        assert "-ValleySeed=1166" in data
        version,available,producer,digest = ("8","1","54530101","ed5ba057")
        if "-ValleyCove" in data:
            producer,digest="54530103","13780f7c"
    ready=one(data,"VALLEY_READY")
    assert ready==dict(recipe=version,available=available,producer=producer,digest=digest),ready
    assert one(data,"GENESIS_ISLAND")["digest"]==digest
    assert ("VALLEY_MESH points=" in data)==(version=="8")
    print(path.stem,"identity PASS",producer,digest)
    return producer


# Private, fresh worlds only. Each course includes its own fitted boulders.
# digest, raw and fitted points, sections, area, obstacles, spring, outlet,
# origin height, then proposed mixed trees, solid trunks and understory.
UPLANDS = {
    205: ("1d843395",58,162,755,81568,1,.102103848,.387033095,13.37,55,48,1010),
    207: ("bf9257ba",45,127,565,106976,3,.059103763,.106700193,8.09,45,31,700),
    222: ("88e632a1",57,155,725,70928,0,.283572940,.476467356,12.78,70,62,934),
}


def read(path):
    data = path.read_text(errors="replace")
    assert "LogExit: Exiting." in data and "LANDSCAPE ready" in data
    assert not re.search(r": Error:|Fatal error|Ensure condition|VALLEY FAIL",data)
    saved = path.parents[1]/"Tests"/path.stem/"Saved"
    assert not list(saved.rglob("*.sav"))
    if "-VerdantGenesis" in data:
        seed = int(re.search(r"-ValleySeed=(\d+)",data)[1])
        if "-ValleyUplands" in data:
            assert "-ValleyCove" not in data and "-CovePassage" not in data
            expected = UPLANDS[seed][0]
            if "-ValleyRavines" in data:
                assert seed==205 and not re.search(r"-(ValleyPilot|UplandStand|ValleyForest|LoadWaymark)\b",data)
                expected = "2d098083"
        elif "-ValleyCove" in data:
            expected = {1166:"13780f7c",31:"d18624af",109:"0aeba0a3"}[seed]
        else:
            expected = {1166:"ed5ba057",31:"03ce88fa",109:"29f974d6"}[seed]
        grid = one(data,"VALLEY_GENESIS")
        assert (grid["recipe"],grid["nodes"],grid["digest"]) == ("8","66049",expected)
        mesh = one(data,"VALLEY_MESH")
        assert mesh["fields"]=="1" and int(mesh["points"])==int(mesh["sampled"])>66049
        # PIE first builds the editor preview before opening the disposable world.
        live = data[data.index("VALLEY_GENESIS recipe="):]
        basin = one(live,"GENESIS_BASIN")
        source,mid,mouth,lateral = (float(basin[k]) for k in ("spring","mid","outlet","lateral"))
        assert 0<source<mid<mouth and abs(mouth-source-lateral)<2e-6
        assert int(mesh["stream"])>1 and float(mesh["rate"])==mouth
        assert one(live,"GENESIS_DRAINAGE")["version"]=="8"
        assert "GENESIS_ISLAND digest="+expected in data
        print(path.stem,expected,mesh["points"],"points",source,mid,mouth,"m3/s")
    else:
        assert "GENESIS_ISLAND digest=84a44bd3" in data and "VALLEY_GENESIS" not in data
    return data,saved/"Screenshots"


def passage(data, xyz):
    # These identities are for the carved headland with physical boulder
    # support, before the tidal reach extension. Each walk has a distinct
    # watershed, and its outlet alone cannot certify the signed flow.
    ledger = {
        1166: ("13780f7c",46,130,595,84064,.51519402),
        31: ("d18624af",47,129,590,65600,.56369600),
        109: ("0aeba0a3",49,137,630,125824,.38030235),
    }
    seed = int(re.search(r"-ValleySeed=(\d+)", data)[1])
    digest, raw, count, sections, area, rate = ledger[seed]
    for flag in ("-ValleyCove","-ValleyFooting","-ValleyWatershed","-ValleyEscarpment",
                 "-WaymarkTest","-ReachVerify","-CovePassage"):
        assert flag in data, flag
    assert "GENESIS_ROCK_FLOW blocked" not in data
    assert "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Escarpment" in data
    p = one(data, "COVE_PASSAGE")
    assert p["digest"] == digest and int(p["raw"]) == raw and int(p["fitted"]) == count
    assert int(p["rocks"]) == 1 and float(p["bank"]) > 0 and float(p["grade"]) < .273
    assert float(p["ground"]) == 9 and float(p["end"]) > 1.2
    assert abs(float(p["outlet"])-rate) < .0001
    assert one(data,"VALLEY_READY") == dict(recipe="8",available="1",producer="54530103",digest=digest)
    assert int(one(data,"VALLEY_MESH")["stream"]) == count
    assert int(one(data,"GENESIS_DISCHARGE")["sections"]) == sections
    assert float(one(data,"GENESIS_BASIN")["area_m2"]) == area
    assert abs(float(one(data,"GENESIS_BASIN")["outlet"])-float(p["outlet"])) < .000001
    rock = one(data,"GENESIS_CHANNEL_ROCK")
    assert all(math.isfinite(float(rock[key])) for key in ("x","y","top"))
    assert len(xyz) >= 790 and max(abs(y) for _,y,_ in xyz) < 1
    assert abs(xyz[-1][0]-4771.753) < 1
    assert all(380 < z < 1200 for _,_,z in xyz)
    print("Cove passage PASS",digest,area,"m²",sections,"sections",p["check_ms"],"ms")


def uplands(data, xyz):
    seed = int(re.search(r"-ValleySeed=(\d+)", data)[1])
    digest,raw,fitted,sections,area,rocks,spring,outlet,origin,trees,bodies,herbs = UPLANDS[seed]
    for flag in ("-ValleyFooting","-ValleyWatershed","-ValleyEscarpment","-ValleyFracture",
                 "-WaymarkTest","-ReachVerify","-SaveToUserDir"):
        assert flag in data, flag
    assert not re.search(r"GENESIS_ROCK_FLOW blocked|end=fallback|VALLEY_RETURN|Incompatible save|Failed to compile Material",data)
    producer="54530104"
    if "-ValleyRavines" in data:
        assert seed==205
        producer,digest="54530105","2d098083"
    assert one(data,"VALLEY_READY")==dict(recipe="8",available="1",producer=producer,digest=digest)
    assert one(data,"VERDANT_SURFACES")==dict(rock="MI_Gneiss",soil="MI_Fracture")
    assert int(one(data,"VALLEY_MESH")["stream"])==fitted
    assert int(one(data,"GENESIS_DISCHARGE")["sections"])==sections
    assert data.count("GENESIS_CHANNEL_ROCK ")==rocks
    basin=one(data,"GENESIS_BASIN")
    assert float(basin["area_m2"])==area and abs(float(basin["spring"])-spring)<1e-6
    p=one(data,"UPLANDS")
    assert p["digest"]==digest and int(p["raw"])==raw and int(p["fitted"])==fitted
    assert int(p["rocks"])==rocks and float(p["ground"])==origin
    assert 0<=float(p["grade"])<.273 and float(p["end"])>1.2 and float(p["bank"])>0
    assert abs(float(p["outlet"])-outlet)<.0001 and 0<=float(p["residual"])<.0001
    assert len(xyz)>=790 and abs(xyz[0][2]-origin*100-112)<1
    assert abs(xyz[0][0])<1 and abs(xyz[-1][0]-4771.753)<1 and max(abs(y) for _,y,_ in xyz)<1
    assert all(z>120 and math.isfinite(z) for _,_,z in xyz)
    shots=[450,487,516,537,558,579,600,621,642,663,684,705,750]
    commands={k:"Shot" for k in shots}
    commands.update({461:"Input.+key W",512:"Input.+key V",513:"Input.-key V",728:"Input.-key W"})
    assert [(int(k),v) for v,k in re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)]==sorted(commands.items())
    if "-ValleyPilot" in data:
        assert "-ValleyForest" in data
        ids,proxies,full = {
            205: ("a9003f56c38e9b49","a013381e8894b023","01d4c212a12331f8"),
            207: ("dc5f0f852d7265f8","867af61d24268f53","a8b6ce1995114ac7"),
            222: ("3769caf02939f0a5","531aeebca7c613aa","d47448c031f37e0e"),
        }[seed]
        assert data.count(f"VERDANT_PILOT_PROOF ids={ids} trunks={proxies} full={full}")==1
        first=data.split("CsvExecCommand : Shot",1)[0]
        assert f"VALLEY_PILOT proxies={bodies} herbs={herbs} " in first
        assert f"ARBOR V8 READY total={trees} groups={5 if seed==205 else 6} skipped=0 digest={digest}" in first
        assert f"ARBOR V8 end=travel visible=1 total={trees}" in data
        assert "ARBOR V02 READY control=0" in first
        if "-UplandStand" in data:
            assert seed==205
            for row in ("VERDANT_UPLAND ready=1 hold=0 contact=0 asset=0 retained=11948 tiles=16 trees=17 physical=12 herbs=271 groups=5 ",
                        "VERDANT_UPLAND_PROOF ids=1535f2d595dafd62 trunks=431bdd1a25fec928 full=eb94c5a86e079305",
                        "VALLEY_UPLAND proxies=12 herbs=271",
                        "ARBOR V8_UPLAND READY total=17 groups=5 skipped=0 digest=1d843395"):
                assert first.count(row)==1, row
            assert "ARBOR V8_UPLAND end=travel visible=1 total=17" in data
        else:
            assert "ARBOR V8_UPLAND" not in data and "VALLEY_UPLAND" not in data
    else:
        assert "VALLEY_PILOT" not in data and "ARBOR V8 READY" not in data
    print("Uplands PASS",digest,sections,"sections",rocks,"rocks",p["residual"],"max error")


def walk(path):
    data,folder = read(path)
    assert "-VerdantGenesis" in data and "-GenesisSurvey" not in data
    assert "GENESIS_REACH prepared=1 verify=1 mismatches=0 " in data
    assert "physical=1" in data and int(one(data,"LANDSCAPE ready")["trees"])>0
    assert data.index("LANDSCAPE ready") < data.index("CsvExecCommand : Shot")
    assert len(list(folder.glob("*/*.png")))==13
    xyz = [tuple(map(float,p)) for p in re.findall(
        r"FindFloor: BP_ThirdPersonCharacter.*?location X=([\d.-]+) Y=([\d.-]+) Z=([\d.-]+)",data)]
    assert len(xyz)>450 and xyz[-1][0]-xyz[0][0]>2000
    assert all(math.dist(a,b)<100 for a,b in zip(xyz,xyz[1:]))
    if "-CovePassage" in data:
        passage(data, xyz)
    if "-ValleyUplands" in data:
        uplands(data, xyz)
    print("Walk PASS",len(xyz),"floor samples",xyz[0],xyz[-1])


def woodland(left,right):
    traces=[]
    for path in (left,right):
        walk(path)
        data=path.read_text(errors="replace")
        assert "soil=MI_Escarpment" in data and "GENESIS_GROVE SM_BoulderFit count=1542 " in data
        assert "GENESIS_BASIN area_m2=84064.00 spring=0.317936 mid=0.458541 outlet=0.515194" in data
        assert "VALLEY_READY recipe=8 available=1 producer=54530103 digest=13780f7c" in data
        assert ("-ValleyPilot" in data)==(path==right)
        traces.append((one(data,"GENESIS_CHANNEL_ROCK"),
                       re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)",data),
                       re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)))
        if path==left:
            assert "ARBOR V8" not in data
            continue
        assert "ready=1 hold=0 contact=0 asset=0" in data
        assert "tiles=96 trees=28 physical=23 herbs=872 groups=5" in data
        assert "VALLEY_PILOT proxies=23 herbs=872" in data
        assert data.index("ARBOR V8 READY total=28 groups=5 skipped=0") < data.index("CsvExecCommand : Shot")
        assert "ARBOR V8 end=travel visible=1 total=28" in data
        assert re.findall(r"ARBOR V8 group=(\d+) mesh=SM_(\w+) count=(\d+)",data)==[
            ("101","RedSpruceD_Spire","8"), ("201","SugarMaple_Whip","2"), ("202","SugarMaple_Vault","8"),
            ("301","PaperBirch_Switch","3"), ("302","PaperBirch_Lantern","7")]
    assert traces[0]==traces[1]
    print("Woodland PASS",len(traces[0][1]),"matched floor samples and channel obstacle")


def survey(path):
    data,folder = read(path)
    assert "-GenesisSurvey" in data and "VALLEY PASS" in data
    assert len(re.findall("SURVEY_COURSE index=",data))==3
    frames={}
    for label,record in re.findall(r"VALLEY_FRAME (\S+) ([^\r\n]+)",data):
        fields=dict(item.split("=") for item in record.split())
        pose=tuple(float(x) for k in ("face","t","eye","yaw","pitch","fov","sun","rain","wet","clearance")
                   for x in fields[k].split(","))
        file, = folder.glob("*/Valley-"+label+".png")
        with file.open("rb") as fp:
            h=fp.read(24)
        assert h[:8]==b"\x89PNG\r\n\x1a\n" and len(h)==24
        assert label not in frames and all(map(math.isfinite,pose)) and pose[-1]>0
        frames[label]=pose,h[16:24],file
    assert list(frames)==[f"{name}-{j:03d}" for name in ("Watershed","Divide","Estuary") for j in range(0,97,8)]
    return frames


def compare(left,right):
    assert "-VerdantGenesis" not in left.read_text(errors="replace")
    assert "-ValleySeed=1166" in right.read_text(errors="replace")
    a,b=survey(left),survey(right)
    for key,(pose,res,_) in a.items():
        other,size,_=b[key]
        # Floor clearance is intentionally different between landforms.
        assert res==size and all(abs(x-y)<.001 for x,y in zip(pose[:-1],other[:-1])),(key,pose,other)
    print("Survey PASS",len(a),"matched camera and weather records")
    return a,b


if __name__=="__main__":
    assert __debug__ and len(sys.argv)>1
    if sys.argv[1]=="--survey":
        compare(*map(Path,sys.argv[2:]))
    elif sys.argv[1]=="--woodland":
        woodland(*map(Path,sys.argv[2:]))
    elif sys.argv[1]=="--identity":
        assert [identity(Path(p)) for p in sys.argv[2:]]==["00000000","54530101","54530103"]
    else:
        for log in sys.argv[1:]:
            walk(Path(log))
