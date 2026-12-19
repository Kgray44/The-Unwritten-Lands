"""Matched oblique and overhead checks. Independent camera sites do not test pawn traversal."""
from pathlib import Path
import re
import sys
from Cove import BOOK, book_route, wildwood_receipt, woodland_ready

PLAYER = ("Across", "Underfoot")
REMOTE = ("Grove", "Margin", "Crag", "Summit", "Shore", "Pool", "Bank", "Mouth", "Divide")


REACH = ("Stillwater","Riffle","Boil","Bank","Mouth")


CLOSE=("Bark","Seedling","Bedside")
TRANSECT=("SpruceBase","MapleBase","BirchBase","Grove","Margin","Pool","Shore")
DUFF=("NeedleFloor","LeafFloor","Grove","Margin","Pool","Crag","Shore")
SAMPLE=("Grove","Stand","SpruceBase","Slope","Crag","Reach","TurnBank","Margin","Shore","Summit")
SHADE=("ShadeSpruce","ShadeFern")
SHOOTS=("Fir","Hemlock","ShadeFir","LayerHemlock","Grove","Margin")
BOTANY=("Fir","Hemlock","Rush","Bluejoint","Pool","Grove","Margin")
SPRING=("Spring","Catchment","Fell","Pool","Divide")
CORRIES=("Headwall","Gravel","Grove","Margin","Crag","Summit","Shore","Bank","Divide")


def route(choice, study=False, shore=False, stream=False, close=False, corries=False, transect=False, source=False, botany=False, duff=False, shoots=False, sample=False, shade=False):
    assert choice in BOOK
    prefix = book_route("menu", choice).split("1120:Shot,")[0].rstrip(",")
    if study:
        assert choice=="Wildwood" and prefix.count("820:Shot,")==1
        prefix = prefix[prefix.index("820:Shot,"):]
    commands = [prefix]
    sites=SAMPLE if sample else SHOOTS if shoots else DUFF if duff else BOTANY if botany else SPRING if source else TRANSECT if transect else CORRIES if corries else CLOSE if close else ("Berm","Bay") if shore else REACH if stream else REMOTE
    if shade:
        assert sample
        sites+=SHADE
    for i, name in enumerate(PLAYER + sites + ("Resume",)):
        frame = 1120 + 88*i
        commands.extend((f"{frame}:Genesis.BookRoute {name}", f"{frame+62}:Genesis.BookRoute ReadEye",
                         f"{frame+63}:Shot", f"{frame+77}:Shot"))
    return ",".join(commands)


def approach(near=False):
    # Climb test using player movement. Never place or reposition an animal.
    prefix = book_route("menu","Wildwood").split("831:Input.+key W")[0]
    return prefix + ",".join([
        "824:Input.+key V","825:Input.-key V","860:Genesis.BookRoute Watch",
        "899:Genesis.BookRoute ReadEye","900:Shot","910:Input.+key W","930:Shot",
        "949:Input.-key W","954:Shot","971:Genesis.BookRoute ReadEye","975:Shot",
        "1030:Shot","1145:Shot","1160:Input.+key S","1203:Input.-key S",
        "1500:Genesis.BookRoute ReadEye","1501:Shot","1520:Input.+key W","1542:Shot",
        f"{1569 if near else 1563}:Input.-key W","1577:Genesis.BookRoute ReadEye","1580:Shot","1640:Shot","1840:Shot"])


def refuge_route():
    return approach(True) + "," + ",".join([
        "1850:Input.+key R","1851:Input.-key R","1980:Shot",
        "2000:Input.+key R","2001:Input.-key R","2100:Genesis.BookRoute Stand",
        "2160:Genesis.BookRoute ReadEye","2161:Shot","2250:Genesis.BookRoute Zenith",
        "2310:Genesis.BookRoute ReadEye","2311:Shot","2440:Input.+key R",
        "2441:Input.-key R","2560:Genesis.BookRoute RidgeEye","2561:Shot",
        "2640:Genesis.BookRoute Stand","2700:Genesis.BookRoute ReadEye","2701:Shot",
        "2880:Shot","3000:Genesis.BookRoute Resume","3060:Genesis.BookRoute ReadEye","3061:Shot"])


def check_refuge(data):
    """Wildwood ClimbC at 24 Hz. The weather hold uses a separate observation camera."""
    assert "WILDWOOD_DISPLAY generation=8" in data and "WOODLAND_DRIFT cadence=frame" in data
    events = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)
    assert ",".join(f"{i}:{cmd}" for cmd,i in events) == refuge_route()
    walk, shower, heavy, clearing = data.split("CsvExecCommand : Input.-key R")
    # Follow the resident by the path. Require both cues at its trunk and the
    # very next motion on that same key, even if another animal also climbs.
    legs = re.findall(r"WILDS_CLIMB key=3364502891 clock=([\d.]+) threat=(\d) "
                      r"from=[^,\s]+,([\d.]+) to=[^,\s]+,([\d.]+)",walk)
    alarms = re.findall(r"WILDS_ALARM kind=6 clock=([\d.]+) target=(\d) [^\n]*?"
                        r"cue=(\d) x=631\.7 y=-725\.4 players=1 hold=(\d)",walk)
    assert [a[1:] for a in alarms[:3]] == [("1","1","0"),("0","0","1"),("1","2","0")]
    start, lost, again = [a[0] for a in alarms[:3]]
    assert 910 <= float(start)*24 < 1160 and 1520 <= float(again)*24 < 1577
    assert any(t == again and threat == "1" for t, threat, *_ in legs)
    i = next(i for i, leg in enumerate(legs) if leg[:2] == (start,"1"))
    peak = float(legs[i][3])
    assert peak > 100 and float(legs[i][2]) < peak and float(start) < float(lost)
    t, threat, z, end = legs[i+1]
    delay, descent = float(t)-float(lost), peak-float(end)
    assert threat == "0" and abs(float(z)-peak) < .01 and 5 <= delay <= 6.8 and 0 < descent <= 12.01
    phases = re.findall(r"GENESIS_SHOWER start=([\d.]+) target=([\d.]+) wet=([\d.]+)",data)
    assert [(float(a),float(b)) for a,b,_ in phases] == [(0,.52),(.52,1),(1,0)]
    assert float(phases[-1][2]) > .5
    eyes = re.findall(r"REGION_EYE digest=845b1ddb detached=1 xyz=(.+)",data)
    assert len(eyes) == 3 and eyes[0] == eyes[2]
    assert re.search(r"REGION_EYE digest=845b1ddb detached=0 ",clearing.split("CsvExecCommand : Genesis.BookRoute Resume")[1])
    after = re.split(r"RIDGE_EYE detached=1 [^\n]*? rain=0\.000\b",clearing)
    assert len(after) == 2
    counts = []
    for phase in (walk,shower,heavy,after[1].split("CsvExecCommand : Genesis.BookRoute Resume")[0]):
        air = re.findall(r"WOODLAND_DRIFT parents=.*? air=(\w+) ", phase)
        assert air
        counts.append(sum(bool(int(mask,16) & 32) for mask in air))
    assert counts[0] == 0 and min(counts[1:]) > 0
    return f"upper grip {delay:.3f}s, step {descent:.3f}cm, airborne drip frames {counts}"


def check_climb(log, near=False, refuge=False):
    data=log.read_text(errors="replace")
    assert "LogExit: Exiting." in data and "WILDWOOD_FOREST digest=845b1ddb" in data
    assert not re.search(r"REGION_REJECT|Fatal error|: Error:|Ensure condition",data)
    events=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)
    if refuge:
        result=check_refuge(data)
        data=data.split("CsvExecCommand : Input.+key R")[0]
    else:
        assert ",".join(f"{i}:{cmd}" for cmd,i in events)==approach(near)
    import math
    # The nearest listed tree may be behind the player. Identify the trunk
    # from the first alarm during the walk and match its rounded position.
    alarms=re.findall(r"WILDS_ALARM kind=6 clock=([.0-9]+) target=1 .*? x=([-.0-9]+) y=([-.0-9]+)",data)
    ax,ay=next((float(a),float(b)) for t,a,b in alarms if 910<=float(t)*24<1160)
    sites=re.findall(r"WILDS_SITE kind=6 p=X=([-.0-9]+) Y=([-.0-9]+)",data)
    [(x,y)]={(float(a),float(b)) for a,b in sites if math.hypot(float(a)-ax,float(b)-ay)<.1}
    gaps=[round(.01*math.hypot(float(a)-x,float(b)-y),2) for a,b in re.findall(
        r"REGION_EYE digest=845b1ddb detached=0 xyz=([-.0-9]+),([-.0-9]+),",data)]
    climbs=re.findall(r"WILDS_CLIMB key=(\d+) clock=([.0-9]+) threat=1",data)
    print("Eye to alarm trunk XY (m)",gaps,"threat climbs",climbs[:8])
    assert len(gaps)==4 and min(gaps[::2])>7. and max(gaps[1::2])<3.
    assert not re.search(r"WILDS_PATH kind=6 .*valid=0",data)
    assert "WILDS_ALARM kind=6 " in data
    assert any(910<=float(t)*24<1160 for _,t in climbs)
    assert any(1520<=float(t)*24<1840 for _,t in climbs)
    if near:
        # Walk six more frames on the second approach. Sight alone may be
        # blocked by the trunk when the squirrel is clinging to its far side.
        assert 1.3<gaps[-1]<1.8 and 2.4<gaps[1]<2.9
        heard=re.findall(r"WILDS_ALARM kind=6 clock=([.0-9]+) target=1 .*?cue=2 x=([-.0-9]+) y=([-.0-9]+)",data)
        first={key for key,t in climbs if 910<=float(t)*24<1160}
        assert any(1520<=float(t)*24<1577 and math.hypot(float(a)-x,float(b)-y)<.1 and
                   (key,t) in climbs for t,a,b in heard for key in first)
    print("PASS", result if refuge else "closer return" if near else "equal distance")


def scrambled(value):
    value&=0xffffffff
    value=((value^(value>>16))*0x7feb352d)&0xffffffff
    value=((value^(value>>15))*0x846ca68b)&0xffffffff
    return value^(value>>16)


def cliff_receipt(data):
    low="-WildwoodSubdued" in data
    refit="-WildwoodLamina" in data
    if not (low or refit):
        assert "WILDWOOD_BEDS " not in data
        return
    assert low!=refit and "-WildwoodMassif" in data and "-WildwoodGranofels" not in data
    note=f"WILDWOOD_BEDS bound=1 subdued={int(low)} lamina={int(refit)}"
    assert data.count("WILDWOOD_BEDS ")==1 and note in data
    assert data.index("WILDWOOD_MASSIF bound=1 material=MI_Massif") < data.index(note)
    assert data.index(note)<data.index("WILDWOOD_LITTER bound=1")


def shade_receipt(data,digest):
    """Check this optional layer independently of the earlier forest."""
    if "-WoodlandBrakes" in data:
        assert "-WoodlandShade" in data
        planned,ids,counts={
            "845b1ddb":(3285,"68073a2815ca17fe",(291,252,2143,599)),
            "996ef6ce":(1896,"29bf351850a91e7f",(179,138,1043,534)),
            "cdc194a5":(2781,"90922c19e8026011",(249,201,1810,521)),
        }[digest]
        header=f"WILDWOOD_BRAKES proposed={planned} added={sum(counts)} ids={ids} bytes="
        assert data.count("WILDWOOD_BRAKES ")==1
        assert data.index("WILDWOOD_DRIFTS proposed=")<data.index(header)<data.index("WILDWOOD_SHADE ")
        stop=data.index("WILDWOOD_REGROWTH proposed=")
        rows=re.findall(r"WILDWOOD_COLONY code=(\d+) form=(\w+) total=(\d+) class=(\d)\b",data[:stop])
        names=("Underspray_CandleFir","Copse_Bluehill","Young_CopperCurl","Young_ForkedFan")
        assert rows==[(str(code),name,str(count),stem) for code,name,count,stem in zip((441,521,503,504),names,counts,"1133")]
        assert data.count("WILDWOOD_COLONY ")==4
        print("Fern colonies",ids,sum(counts),counts)
    else:
        assert "WILDWOOD_BRAKES " not in data and "WILDWOOD_COLONY " not in data
    if "-WoodlandShade" not in data:
        assert "WILDWOOD_SHADE " not in data and "WILDWOOD_DRIFTS " not in data
        return
    assert "-WoodlandSample" in data and "-WildwoodStudy" not in data
    assert "WILDWOOD_DISPLAY generation=5" in data
    planned,ids,counts={
        "845b1ddb":(1478,"e4e574ee6f7d4059",(445,896,15,97)),
        "996ef6ce":(608,"f51e83a9ee56e2fc",(184,353,5,55)),
        "cdc194a5":(1156,"db42e83bf294250c",(377,691,9,69)),
    }[digest]
    stop=data.index('CsvExecCommand : Shot" [Frame 820]')
    header=f"WILDWOOD_DRIFTS proposed={planned} added={sum(counts)} ids={ids} bytes="
    assert data.count("WILDWOOD_DRIFTS ")==1 and data.index("WILDWOOD_EXTRA layer=Juvenile")<data.index(header)<stop
    assert data.count("WILDWOOD_SHADE ")==4
    assert data.index(header)<data.index("WILDWOOD_SHADE ")<data.index("WILDWOOD_REGROWTH proposed=")<stop
    rows=re.findall(r"WILDWOOD_SHADE code=(\d+) form=(\w+) total=(\d+) class=(\d)\b",data[:stop])
    spruce="Bristle_SpruceSeedling" if "-WoodlandBristle" in data else "Nursery_SpruceSeedling"
    names=(spruce,"Young_CopperCurl","Young_ForkedFan","Young_LowTuft")
    assert rows==[(str(code),name,str(count),stem) for code,name,count,stem in zip((414,503,504,518),names,counts,"1332")]
    print("Under spruce",ids,sum(counts),counts)


def check_sample(data,eyes):
    """Confirm that the labelled views are the selected world sites."""
    digest=eyes[0][0]
    choice={"845b1ddb":"Wildwood","996ef6ce":"Corrie","cdc194a5":"Ridge"}[digest]
    commands=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)
    shade="-WoodlandShade" in data
    expected=SAMPLE+SHADE if shade else SAMPLE
    assert ",".join(f"{n}:{cmd}" for cmd,n in commands)==route(choice,sample=True,shade=shade)
    before=data.split("VALLEY_GENESIS recipe=8")[1].split('CsvExecCommand : Shot" [Frame 820]')[0]
    assert woodland_ready(before,corrie=choice=="Corrie",ridge=choice=="Ridge")
    sites=re.findall(r"REGION_SITE name=(\w+) digest=(\w+) xyz=([-,.\d]+) target=([-,.\d]+)",data)
    assert [s for s,*_ in sites]==list(expected)
    if shade:
        selected=re.findall(r"REGION_PLANT mesh=SM_(\w+) displayed=(\d+) rank=([0-9a-f]{8})",data)
        spruce="Bristle_SpruceSeedling" if "-WoodlandBristle" in data else "Nursery_SpruceSeedling"
        assert [form for form,_,_ in selected]==[spruce,"Vale_CopperCurl"]
        for code,(_,count,_) in zip((414,503),selected):
            assert re.findall(rf"WILDWOOD_SHADE code={code} form=\w+ total=(\d+) ",data)==[count]
    assert re.findall(r"REGION_EYE [^\r\n]*detached=1 [^\r\n]* fov=([.\d]+)",data)==["83.000"]*len(expected)
    clearance=re.findall(r"REGION_CLEARANCE site=(\w+) eye_cm=([.\d]+)",data)
    assert [s for s,_ in clearance]==list(expected)
    for site,h in clearance:
        assert float(h)>=84. and (site not in ("Stand","Slope") or float(h)==158.)
    observations=re.findall(r"REGION_SAMPLE site=(\w+) ([^\r\n]+)",data)
    assert [s for s,_ in observations]==[s for s in SAMPLE if s!="SpruceBase"]
    records=dict(observations)
    seed=int(digest,16)
    for site,key,xyz,aim in sites:
        assert key==digest
        x,y,z=(float(n)*.01 for n in aim.split(","))
        if site in SHADE:
            assert shade
            cx,cy,_=map(float,xyz.split(","))
            assert abs((cx-100*x)**2+(cy-100*y)**2-92**2)<4.
            continue
        if site=="SpruceBase":
            ident,rank=re.findall(r"REGION_ROOT family=1 id=(\d+) rank=([0-9a-f]{8})",data)[0]
            assert int(ident)>>32==(232 if choice=="Corrie" else 204)
            assert int(rank,16)==scrambled(seed^int(ident)^0x71fcb523) and x*x+y*y>9999.9
            continue
        r=dict(field.split("=") for field in records[site].split())
        i=int(r["index"])
        if site in ("Reach","TurnBank"):
            assert int(r["rank"],16)==scrambled(seed^i^0x3ed1102b)
            if site=="TurnBank":
                assert float(r["bend_deg"])>=12.
            assert abs(y)>=19.999 and float(r["depth_m"])>=.04 and float(r["flow_m3_s"])>0.
            continue
        grid=(i*27581+seed+(0x1e47 if site=="Stand" else 0xc381))&65535
        assert i in range(65536) and grid==int(r["grid"])
        gx,gy=4*(grid%256-128),4*(grid//256-128)
        assert gx*gx+gy*gy>=140**2 and max(abs(gx),abs(gy))<=438
        if site in ("Summit","Shore"):
            x,y,_=(float(n)*.01 for n in xyz.split(","))
        assert abs(gx-x)+abs(gy-y)<.001,(site,gx,gy,x,y)
        grade=float(r["grade"])
        assert {"Grove":float(r["woods"])>=.84, "Stand":float(r["woods"])>=.84,
                "Slope":.38<=grade<=.74,"Crag":float(r["rock"])>=.8 and grade>=.8,
                "Margin":float(r["meadow"])>=.58,"Shore":float(r["coast"])<=14.,
                "Summit":float(r["height"])>=67.}[site]
    print("Sample",choice,len(sites),"sites")


def audit(log):
    data = log.read_text(errors="replace")
    assert "-VerdantRoam" in data and "LogExit: Exiting." in data
    assert not re.search(r"REGION_REJECT|Fatal error|: Error:|Ensure condition|Failed to compile Material", data)
    move = re.findall(r"REGION_SITE name=(\w+) digest=(\w+) xyz=([-,.\d]+)", data)
    eyes = re.findall(r"REGION_EYE digest=(\w+) detached=(\d) xyz=([-,.\d]+) direction=([-,.\d]+)", data)
    sites=("Berm","Bay") if "-WildwoodCoastReview" in data else REMOTE
    if "-WoodlandLight" in data:
        from Stride import grass_selection
        print("Grass display",grass_selection(data))
        mode,=re.findall(r'CsvExecCommand : Genesis.BookRoute (Noon|Cloud)" \[Frame 560\]',data)
        assert data.index("GENESIS_FACE settled=")<data.index('CsvExecCommand : Shot" [Frame 820]')
        light=re.findall(r"WOODLAND_LIGHT elevation=61.0 kelvin=6500 sun=([.\d]+) cover=([-.\d]+) air=([.\d]+) rain=0.000",data)
        assert len(light)==len(eyes) and len(set(light))==1
        assert light[0][:2]==(("9.0","-0.35") if mode=="Noon" else ("2.0","0.29"))
        print(mode,light[0])
    if "-WildwoodCorries" in data:
        sites=CORRIES
    shade_receipt(data,eyes[0][0])
    if "-WoodlandSample" in data:
        sites=SAMPLE+SHADE if "-WoodlandShade" in data else SAMPLE
        check_sample(data,eyes)
    if "-WoodlandShoots" in data:
        sites=SHOOTS
        assert "WILDWOOD_DISPLAY generation=5" in data and "-WildwoodStudy" not in data
        assert "WILDWOOD_EXTRA layer=Wetland" not in data
        selected=re.findall(r"REGION_PLANT mesh=SM_(\w+) displayed=(\d+) rank=([0-9a-f]{8})",data)
        names=("CandleFir","BowHemlock","ShadeFir","LayerHemlock")
        assert [f for f,_,_ in selected]==["Underspray_"+name for name in names]
        assert data.count("REGION_PLANT ")==len(names)
        for code,(form,count,key) in zip((441,443,442,444),selected):
            assert int(count)>0 and data.count(f"WILDWOOD_YOUNG code={code} form={form} total={count} class=1")==1
        choice={"845b1ddb":"Wildwood","996ef6ce":"Corrie","cdc194a5":"Ridge"}[eyes[0][0]]
        commands=re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]',data)
        assert ",".join(f"{n}:{cmd}" for cmd,n in commands)==route(choice,shoots=True)
        before=data.split("VALLEY_GENESIS recipe=8")[1].split('CsvExecCommand : Shot" [Frame 820]')[0]
        assert woodland_ready(before,corrie=choice=="Corrie",ridge=choice=="Ridge")
        print("Forest sample",selected)
    if "-WildwoodBotany" in data:
        sites=BOTANY
        selections=re.findall(r"REGION_PLANT mesh=SM_(\w+) displayed=(\d+) rank=([0-9a-f]{8})",data)
        group="Underspray" if "-WildwoodUnderspray" in data else "Juvenile"
        assert tuple(s[0] for s in selections)==(group+"_CandleFir",group+"_BowHemlock","Wetland_SoftRush","Wetland_Bluejoint")
        for form,count,key in selections:
            assert int(count)>0 and f"form={form} total={count} " in data
        print("Plant sample",selections)
    if "-WildwoodHeadwaters" in data:
        sites=SPRING
        records=re.findall(r"REGION_SOURCE site=(\w+) reach=(\d+) depth_m=([.\d]+) flow_m3_s=([.\d]+)",data)
        assert tuple(a for a,*_ in records)==SPRING[:2]
        assert all(int(k)==0 and float(z)>0 and float(q)>0 for _,k,z,q in records)
    if "-WildwoodFloorSurvey" in data:
        sites=DUFF
        mats=re.findall(r"REGION_DUFF site=(\w+) rank=(\d+) radius_m=([\d.]+) needles=([\d.]+) leaves=([\d.]+) moss=([\d.]+)",data)
        assert tuple(row[0] for row in mats)==DUFF[:2]
        assert all(int(row[1])<65536 and float(row[2])>=140 and float(row[3+i])>=.32 and
                   all(0<=float(m)<=1 for m in row[3:]) for i,row in enumerate(mats))
        assert "WILDWOOD_LITTER bound=1" in data and data.index("WILDWOOD_LITTER bound=1")<data.index("REGION_DUFF")
        print("Actual forest floor",mats)
    if "-WildwoodTransect" in data:
        sites=TRANSECT
        sample=re.findall(r"REGION_ROOT family=(\d) id=(\d+) rank=([0-9a-f]{8})",data)
        assert [int(f) for f,i,h in sample]==[1,2,3]
        assert len({i for f,i,h in sample})==3
        assert all(int(i)>>32==(232 if "-WildwoodCorries" in data else 204) for f,i,h in sample)
        for name,_,_,target in re.findall(r"REGION_SITE name=(\w+) digest=(\w+) xyz=([-,.\d]+) target=([-,.\d]+)",data)[:3]:
            x,y,_=map(float,target.split(","))
            assert x*x+y*y>9999.9**2,name
        print("Root sample",sample)
    if "-WildwoodCloseReview" in data:
        sites=CLOSE
        if "-WildwoodRegrowth" in data:
            print("Fitted close subjects",re.findall(r"WILDWOOD_DETAIL id=(\d+) code=(\d+)",data))
    if "-WildwoodReachReview" in data:
        sites=REACH
        if "-WildwoodCorries" in data:
            assert "GENESIS_CHANNEL_ROCK x=89.87458" in data
            assert "UPLANDS digest=996ef6ce raw=56 fitted=154 " in data
        hits=re.findall(r"REGION_WATER site=(\w+) reach=(\d+) depth_m=([.\d]+) speed_m_s=([.\d]+) flow_m3_s=([.\d]+) wet=([.\d]+)",data)
        assert tuple(h[0] for h in hits)==REACH[:3]
        assert all(float(h[4])>0 and float(h[2])>=.055 for h in hits)
        assert float(hits[0][2])>float(hits[1][2]) and float(hits[0][3])<float(hits[1][3])
        assert "GENESIS_CURRENT_BOUNDARY" in data and "failures=0" in data.split("GENESIS_CURRENT_BOUNDARY")[1].splitlines()[0]
        print(hits)
    assert tuple(row[0] for row in move)==sites, move
    assert [row[1] for row in eyes] == ["0"]*len(PLAYER)+["1"]*len(sites)+["0"], eyes
    assert len({row[0] for row in eyes})==1
    assert re.findall(r"VALLEY_GENESIS recipe=8 digest=(\w+)", data)==[eyes[0][0]]
    keys = re.findall(r"GENESIS_BOOK key=(\w+) handled=1",data)
    if "-WildwoodSward" in data or "-WildwoodGap" in data:
        assert int(re.search(r"WILDWOOD_TREAD cushions=(\d+)",data)[1])>0
        key,=re.findall(r"WILDWOOD_CANOPY parents=\d+ snapshot=(\w+)",data)
        patches=re.findall(r"WILDWOOD_SWARD tile=([-/\d]+) snapshot=(\w+) sampled=(\d+) kept=(\d+)",data)
        assert patches and {p[1] for p in patches}=={key}
        repeated={}
        for tile,_,samples,kept in patches:
            assert repeated.setdefault(tile,(samples,kept))==(samples,kept)
        assert sum(int(p[1]) for p in repeated.values())>0
    if "-WildwoodGap" in data:
        added={}
        for tile,n in re.findall(r"WILDWOOD_GAP tile=([-/\d]+) added=(\d+)",data):
            assert added.setdefault(tile,int(n))==int(n)
        assert added and all(0<n<=int(repeated[tile][1]) for tile,n in added.items())
        if "-WildwoodAretes" in data and "-CorrieRelief" in data:
            # AreteA tile 4/0 had 64 fitted plants on arrival and again on return.
            before,after=data.split('CsvExecCommand : Shot" [Frame 1075]')
            for segment in (before,after):
                assert f"WILDWOOD_GAP tile=4/0 added={added['4/0']}\n" in segment
                assert "WILDWOOD_SWARD tile=4/0 snapshot=4582a3e09e605875 " in segment
            assert int(repeated["4/0"][1])==64+added["4/0"]
        print("Fitted additional grass",sum(added.values()),"in",len(added),"tiles", "4/0",added.get("4/0",0))
    if "-CheckCatchment" in data:
        expected="131612" if "-WildwoodCorries" in data else "127987"
        assert re.findall(r"WILDWOOD_FIELDS identical=(\d+)",data)==[expected]
    if "-BrookWater" in data or "-CapillaryWater" in data or "-WhiteRunWater" in data:
        assert "-WildwoodWater" in data and "-CreekFlowAudit" in data
    if "-SpindriftWater" in data:
        assert "-WoodlandRunCheck" in data and "-WoodlandOutlet" not in data and "-WildwoodWater" not in data
        nodes=65425 if eyes[0][0]=="996ef6ce" else 61809
        assert re.findall(r"WILDWOOD_RIVER ([^\r\n]+)",data)==[
            f"film=M_RiffleSpray sampled={nodes} points={nodes} bytes={16*nodes}"]
    elif "-WoodlandRunCheck" in data and "-WoodlandOutlet" not in data:
        from Package import run_installed
        assert "-WildwoodWater" not in data and run_installed(data,"digest=996ef6ce" in data)
    elif "-WildwoodReachReview" in data and "-WildwoodWater" not in data:
        # A stock comparison must really render the original film and no optical UVs.
        original = re.findall(r"WILDWOOD_RIVER film=([^ ]+) sampled=([0-9]+) points=([0-9]+) bytes=([0-9]+)", data)
        nodes = "65425" if "-WildwoodCorries" in data else "61809"
        assert original == [("M_RiverOutlet","0",nodes,"0")] and "WILDWOOD_OPTICS" not in data
    if "-WildwoodWater" in data:
        expected="M_BrokenCurrent" if "-BrokenCurrent" in data else "M_Freshwater"
        if "-RiffleWater" in data:
            assert "-BrokenCurrent" not in data
            expected="M_Riffle"
        if "-ShoalWater" in data:
            assert "-BrokenCurrent" not in data and "-RiffleWater" not in data
            expected="M_Shoals"
        if "-BrookWater" in data:
            assert expected=="M_Freshwater"
            expected="M_Brook"
        if "-CapillaryWater" in data:
            assert expected=="M_Freshwater"
            expected="M_Capillary"
        if "-WhiteRunWater" in data:
            assert expected=="M_Freshwater"
            expected="M_WhiteRun"
        (samples,points),=re.findall(r"WILDWOOD_RIVER film="+expected+r" sampled=(\d+) points=(\d+)",data)
        assert int(samples)>0 and samples==points
        if "-CreekFlowAudit" in data:
            (n,wet,peak,error),=re.findall(r"WILDWOOD_OPTICS vertices=(\d+) missing=0 inland=(\d+) peak_m=([.\d]+) error_m=([.\d]+)",data)
            assert n==points and int(wet)>0 and float(peak)>0 and float(error)<.000001
    cliff_receipt(data)
    extra=["MI_"+name for name in ("Swale","Mulch","Understory","Berm") if "-Wildwood"+name in data]
    mulch=bool(re.search(r"WILDWOOD_DISPLAY generation=[45]\b",data))
    ordinary=mulch or "WILDWOOD_DISPLAY generation=3" in data
    assert len(extra)<=1 and (not extra or ordinary or "-WildwoodDrift" in data)
    if ordinary or "-WildwoodLitter" in data or "-WildwoodDrift" in data:
        assert "WILDWOOD_LITTER fallback" not in data and "WILDWOOD_LITTER bound=1" in data
        layer=extra[0] if extra else "MI_Mulch" if mulch else "MI_Swale" if ordinary else "MI_Drift" if "-WildwoodDrift" in data else "MI_Litter"
        if "-WildwoodMassif" in data:
            assert "-WildwoodGranofels" not in data and layer=="MI_Mulch"
            assert data.count("WILDWOOD_MASSIF bound=1 material=MI_Massif")==1
            layer="MI_Massif"
        assert "material="+layer+" " in data and "soil="+layer in data
        assert data.index("WILDWOOD_LITTER bound=1")<data.index('CsvExecCommand : Shot" [Frame 820]')
    if "-WildwoodRegrowth" in data:
        assert "WILDWOOD_REGROWTH fallback" not in data and data.count("WILDWOOD_REGROWTH proposed=")==1
        assert data.index("WILDWOOD_REGROWTH proposed=")<data.index('CsvExecCommand : Shot" [Frame 820]')
    if "-WildwoodCopse" in data:
        assert "-WildwoodRegrowth" in data and "WILDWOOD_COPSE fallback" not in data
        (proposed,added),=re.findall(r"WILDWOOD_COPSE proposed=(\d+) added=(\d+)",data)
        live=re.findall(r"WILDWOOD_YOUNG code=(52[1-4]) form=Copse_\w+ total=(\d+) class=1",data)
        assert len({code for code,_ in live})==len(live)==4 and int(proposed)>=int(added)>0
        assert sum(int(n) for _,n in live)==int(added)
    for switch,layer,first,stems in (("WildwoodJuvenile","Juvenile",441,"1111"),
                                     ("WildwoodWetland","Wetland",431,"1122")):
        if "-"+switch not in data:
            continue
        assert "-WildwoodCopse" in data and "-WildwoodStudy" in data
        prefix=f"WILDWOOD_EXTRA layer={layer} "
        assert data.count(prefix)==1 and data.index(prefix)<data.index('CsvExecCommand : Shot" [Frame 820]')
        (planned,placed,stamp),=re.findall(prefix+r"proposed=(\d+) added=(\d+) ids=([a-f0-9]{16})",data)
        visible="Underspray" if layer=="Juvenile" and "-WildwoodUnderspray" in data else layer
        forms=re.findall(r"WILDWOOD_YOUNG code=(\d+) form="+visible+r"_(\w+) total=(\d+) class=(\d)",data)
        assert 0<int(placed)<=int(planned) and sum(int(n) for _,_,n,_ in forms)==int(placed)
        assert len({code for code,*_ in forms})==len(forms)
        sites=re.findall(r"WILDWOOD_SITE code=(\d+) id=\d+ xy=",data)
        assert len(forms)>=2 and all(sites.count(code)==1 for code,*_ in forms)
        for code,name,n,stem in forms:
            assert first<=int(code)<first+4 and stems[int(code)-first]==stem and int(n)>0
        if layer=="Wetland":
            nodes,course=(65425,154) if "-WildwoodCorries" in data else (61809,144)
            assert f"WILDWOOD_MARGIN nodes={nodes} course={course} " in data
        print(layer,stamp,planned,placed,forms)
    if "-WildwoodScarps" in data:
        assert "WILDWOOD_SCARPS fallback" not in data
        (n, kept, skipped, groups), = re.findall(r"WILDWOOD_SCARPS accepted=(\d+) visible=(\d+) omitted=(\d+) groups=(\d+)",data)
        assert int(n)==int(kept)+int(skipped) and int(kept)>0 and int(groups)==3
    for flag, prefix, total in (("Leader","RedSpruceLeader",3),("Folia","Folia",8)):
        if "-Wildwood"+flag in data:
            assert len(set(re.findall("WILDWOOD_FORM code=[0-9]+ mesh=SM_"+prefix+r"_(\w+)",data)))==total
    study = "-WildwoodStudy" in data
    if study:
        corries="-WildwoodCorries" in data
        assert not keys and "-VerdantGenesis" in data and ("-ValleySeed=232" if corries else "-ValleySeed=204") in data
        assert "VALLEY_RETURN action=saved" not in data
        variants=[key for flag,key in (("-WildwoodCorries","996ef6ce"), ("-WildwoodStorm","4a250c54"), ("-WildwoodTill","9d70615f"),
                                       ("-WildwoodSpurs","e5254341"), ("-WildwoodTors","04c24188"), ("-WildwoodAretes","cdc194a5"), ("-WildwoodCuesta","974c7610"), ("-WildwoodFells","359cb47d")) if flag in data]
        assert len(variants)<=1
        signature=variants[0] if variants else "845b1ddb"
        assert eyes[0][0]==signature
        assert "GENESIS_REACH prepared=1 verify=1 mismatches=0 " in data
        assert "-CorrieHeadwall" not in data or (corries and "-CorrieRelief" in data)
        seep="-WildwoodSeepage" in data
        if seep:
            assert "-CorrieRelief" not in data and "VALLEY_READY recipe=8 available=1 producer=54530112 digest="+signature in data
            stamp,trees,bodies,ids,roots=(("aa577d69",1011,933,"bdc0c2eb7dc89b73",15008) if corries else
                                        ("1f1d6eba",1604,1539,"4d723532562ef23a",17094))
            assert f"VALLEY_SEEPAGE digest={signature} field={stamp}" in data
            assert f"WILDWOOD_FOREST digest={signature} trees={trees} bodies={bodies} " in data
            assert "groups=13 ids="+ids+" " in data and f"WILDWOOD_FLOOR roots={roots} " in data
        ice="-WildwoodAretes" in data
        tors="-WildwoodTors" in data or ice
        if "-WildwoodFells" in data:
            assert not seep and "-CorrieRelief" not in data and "CORRIE_RELIEF" not in data
            assert "VALLEY_READY recipe=8 available=1 producer=5453011b digest=359cb47d" in data
            assert "UPLANDS digest=359cb47d raw=52 fitted=144 " in data
            assert "WILDWOOD_FOREST digest=359cb47d trees=1121 bodies=1053 " in data
            assert "groups=13 ids=41539475c8ac4dca " in data
            assert "WILDWOOD_CANOPY parents=1121 " in data
            assert "VALLEY_MESH points=127987 faces=254330 fields=1 sampled=127987 stream=144 " in data
        if "-WildwoodCuesta" in data:
            assert not seep and "-CorrieRelief" not in data and "CORRIE_RELIEF" not in data
            assert "VALLEY_READY recipe=8 available=1 producer=54530119 digest=974c7610" in data
            assert "UPLANDS digest=974c7610 raw=52 fitted=144 " in data
            assert "WILDWOOD_FOREST digest=974c7610 trees=1397 bodies=1310 " in data
            assert "groups=13 ids=73759023e16cbb8d " in data
            assert "WILDWOOD_CANOPY parents=1397 " in data
            assert "VALLEY_MESH points=127987 faces=254330 fields=1 sampled=127987 stream=144 " in data
        if ice and "-CorrieRelief" not in data:
            assert "CORRIE_RELIEF" not in data and "CORRIE_CONTACT" not in data
            assert "VALLEY_READY recipe=8 available=1 producer=54530116 digest=cdc194a5" in data
            assert "UPLANDS digest=cdc194a5 raw=52 fitted=144 " in data
            assert "WILDWOOD_FOREST digest=cdc194a5 trees=1446 bodies=1366 " in data
            assert "groups=13 ids=128116e085d8e493 " in data
            assert "WILDWOOD_CANOPY parents=1446 snapshot=b9fac58170fe6347 " in data
            assert "VALLEY_MESH points=127987 faces=254330 fields=1 sampled=127987 stream=144 " in data
        elif tors:
            assert "-CorrieRelief" in data and not seep and not corries
            producer,version,layout,shape,cells,added,moved,faces,remote,trees,bodies,ids=(
                ("54530116","54530117","0b17c1a0","f63f6d30",5817,78507,72055,410534-254330+2*5817,1826,1437,1358,"9d1649c3ad0c67aa") if ice else
                ("54530114","54530115","b51a92f9","663fe2ee",4585,56361,52406,121016,1311,1451,1372,"7ed60788f0741e8c"))
            assert f"VALLEY_READY recipe=8 available=1 producer={producer} digest={signature}" in data
            assert f"UPLANDS digest={signature} raw=52 fitted=144 " in data
            assert data.count("CORRIE_RELIEF survey_ms=")==1
            grade,=re.findall(rf"CORRIE_RELIEF version={version} layout={layout} shape={shape} cells={cells} added={added} changed={moved} triangles={faces} grade=([\d.]+)",data)
            assert abs(float(grade)-.99183330)<1.e-6
            peak,=re.findall(rf"CORRIE_CONTACT verified=1 walk=314 fine=0 remote={remote} peak_cm=([\d.]+)",data)
            assert float(peak)<=.1
            assert f"WILDWOOD_FOREST digest={signature} trees={trees} bodies={bodies} " in data
            assert f"groups=13 ids={ids} " in data
            assert f"WILDWOOD_CANOPY parents={trees} " in data and f"trunks={bodies} " in data
            vertices=127987+added
            assert f"VALLEY_MESH points={vertices} faces={410534 if ice else 366176} fields=1 sampled={vertices} stream=144 " in data
        if corries:
            assert "UPLANDS digest=996ef6ce raw=56 fitted=154 " in data
            assert "GENESIS_DISCHARGE rate_m3_s=0.51468 sections=720 " in data
            if "-CorrieRelief" in data:
                assert data.count("CORRIE_RELIEF survey_ms=")==1
                if "-CorrieHeadwall" in data:
                    surface="version=54530113 layout=fcff4eba shape=b8b9f9b5 cells=1239 added=9908 changed=9785 triangles=22118"
                    remote,trees,trunks,ids,vertices,faces=231,987,911,"6bb0b0e4bac0387c",141520,281188
                    assert "WILDWOOD_FLOOR roots=14981 " in data
                else:
                    surface="version=54530111 layout=8d90676a shape=962f9de9 cells=816 added=6150 changed=6043 triangles=13932"
                    remote,trees,trunks,ids,vertices,faces=144,997,921,"d4d673b2d2660105",137762,273848
                grade,=re.findall("CORRIE_RELIEF "+surface+r" grade=([\d.]+)",data)
                assert abs(float(grade)-.99183330)<1.e-6
                peak,=re.findall(f"CORRIE_CONTACT verified=1 walk=314 fine=309 remote={remote} "+r"peak_cm=([\d.]+)",data)
                assert float(peak)<=.1
                assert f"WILDWOOD_FOREST digest=996ef6ce trees={trees} bodies={trunks} " in data
                assert f"groups=13 ids={ids} " in data
                assert f"WILDWOOD_CANOPY parents={trees} " in data and f"trunks={trunks} " in data
                assert f"VALLEY_MESH points={vertices} faces={faces} fields=1 sampled={vertices} stream=154 " in data
            elif not seep:
                assert "WILDWOOD_FOREST digest=996ef6ce trees=1008 bodies=932 " in data
        else:
            assert "GENESIS_DISCHARGE rate_m3_s=0.50555 sections=675 " in data
        assert "WILDWOOD_FOREST digest="+signature in data and "WILDWOOD_FLOOR roots=" in data
        points=66049+(65425 if corries else 61809)+1024
        # Stitched fans add vertices. Check the final bed count alongside the fine grid.
        n,=re.findall(r"WILDWOOD_COVER sampled=(\d+) points=\1 ",data)
        if "-CorrieRelief" in data:
            assert (corries and n=="131612") or (tors and n=="127987")
            assert "LANDSCAPE ready trees=" in data and "VALLEY_MESH points="+str(vertices)+" " in data
        else:
            assert "LANDSCAPE ready trees=" in data and int(n)<=points and "VALLEY_MESH points="+n+" " in data
        if not corries:
            assert n=="127987"
        if "-VerifyGroundUV" in data:
            assert "-CheckCatchment" in data and "-CorrieRelief" in data
            count=vertices-int(n)
            assert data.count(f"CORRIE_FIELDS checked={count} expected={count} channels=4")==1
        assert "VALLEY_PILOT" not in data and "LANDSCAPE stock fallback" not in data
    else:
        assert keys[:3]==["Down","Down","Enter"] and keys[-2:]==["Enter","Enter"]
    if keys[3:-2]==["Down"]*7:
        assert eyes[0][0]=="845b1ddb"
        if "WILDWOOD_DISPLAY generation=" in data and "-WildwoodCompare" not in data:
            assert woodland_ready(data.split("VALLEY_GENESIS recipe=8")[1].split('CsvExecCommand : Shot" [Frame 820]')[0])
        if "-WildwoodLowbush" in data:
            assert re.findall(r"WILDWOOD_LOWBUSH mesh=(\w+) count=(\d+) prefix=(\d+) class=(\d)",data)==[
                ("SM_Lowbush_FeatherMat","453","0","0"),("SM_Lowbush_WhortleFull" if "-WildwoodWhortleFull" in data else "SM_Lowbush_Whortle","1887","120","1")]
        if "-WildwoodSpire" in data:
            crown="SM_SpruceFlush_" if "-WildwoodSpruceFlush" in data else "SM_SpireCrown_"
            base=crown+"Spire" if "-WildwoodSpruceFlush" in data else "SM_RedSpruceLeader_Spire"
            assert re.findall(r"WILDWOOD_CROWNS slot=(\d) mesh=(\w+) count=(\d+)",data)==[
                ("0",base,"270"),("1",crown+"Drawn","267"),
                ("2",crown+"Relay","254")]
        proof=wildwood_receipt(data.split("VALLEY_GENESIS recipe=8")[1],
            cover="-WildwoodFloorControl" not in data,vale="-WildwoodHerbControl" not in data,
            litter="WILDWOOD_LITTER building=" in data,drift="-WildwoodDrift" in data,study=extra[0] if extra and not ordinary else None)
        assert proof and proof[0]==("1608","1541","1566","13","6911f098e9386a2b")
        assert proof[1][:4]==("17122","16339","1541","665")
    for e, desired in zip(eyes, ((12.,90.),(-72.,12.))):
        assert all(abs((angle-target+180.)%360.-180.)<1.
                   for angle,target in zip(map(float,e[3].split(",")),desired)),e
    for pose, view in zip(move, eyes[len(PLAYER):]):
        assert pose[1:]==(view[0],view[2]), (pose,view)
    directory = log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved"/"Screenshots"/"WindowsEditor"
    pictures = sorted(directory.glob("ScreenShot*.png"))
    assert len(pictures)==(12 if study else 15)+len(eyes)*2, len(pictures)
    return eyes


if __name__=="__main__":
    if sys.argv[1]=="--approach":
        print(approach())
    elif sys.argv[1]=="--light":
        assert sys.argv[2] in ("Noon","Cloud")
        print(route("Wildwood").replace("820:Shot",f"560:Genesis.BookRoute {sys.argv[2]},820:Shot"))
    elif sys.argv[1]=="--shade":
        print(route(sys.argv[2],sample=True,shade=True))
    elif sys.argv[1]=="--watch":
        area=sys.argv[2]
        course=book_route("menu",area).split("820:Shot")[0]
        course+="820:Input.+key V,821:Input.-key V,835:Genesis.BookRoute TrailTree,860:Shot,"
        course+="880:Input.+key W,900:Shot,919:Input.-key W,934:Shot,982:Shot,"
        if area=="Corrie":
            course+="995:Input.+key W,1125:Input.-key W,1132:Genesis.BookRoute Glade,1160:Shot,1210:Shot,"
        print(course+"1240:Genesis.BookRoute ReadEye,1241:Shot")
    elif sys.argv[1]=="--overhead":
        print(route(sys.argv[2],sample=True).replace("Genesis.BookRoute SpruceBase","Genesis.BookRoute Overhead"))
    elif sys.argv[1]=="--sample":
        print(route(sys.argv[2],sample=True))
    elif sys.argv[1]=="--shoots":
        print(route(sys.argv[2],shoots=True))
    elif sys.argv[1]=="--botany":
        print(route("Wildwood",study=True,botany=True))
    elif sys.argv[1]=="--spring":
        print(route("Wildwood",study=True,source=True))
    elif sys.argv[1]=="--ridge-eyes":
        book=route("Wildwood",study=True)
        for frame in (1033,1054,1075,2062):
            assert book.count(f",{frame}:")==1
            book=book.replace(f",{frame}:",f",{frame-1}:Genesis.BookRoute RidgeEye,{frame}:")
        order=[int(c.split(":")[0]) for c in book.split(",")]
        assert order==sorted(set(order))
        print(book)
    elif sys.argv[1]=="--duff":
        print(route("Wildwood",study=True,duff=True))
    elif sys.argv[1]=="--transect":
        print(route("Wildwood",study=True,transect=True))
    elif sys.argv[1]=="--corries":
        print(route("Wildwood",study=True,corries=True))
    elif sys.argv[1]=="--close":
        print(route("Wildwood",close=True))
    elif sys.argv[1]=="--corrie-water":
        print(route("Wildwood",study=True,stream=True))
    elif sys.argv[1]=="--water":
        print(route("Wildwood",stream=True))
    elif sys.argv[1]=="--refuge-route":
        print(refuge_route())
    elif sys.argv[1]=="--refuge":
        check_climb(Path(sys.argv[2]),True,True)
    elif sys.argv[1]=="--approach-near":
        print(approach(True))
    elif sys.argv[1]=="--climb-near":
        check_climb(Path(sys.argv[2]),True)
    elif sys.argv[1]=="--climb":
        check_climb(Path(sys.argv[2]))
    elif sys.argv[1] in ("--book","--study","--coast"):
        print(route(sys.argv[2],sys.argv[1]!="--book",sys.argv[1]=="--coast"))
    else:
        def paired(name):
            log=Path(name)
            observations=re.findall(r"REGION_WATER [^\r\n]+",log.read_text(errors="replace"))
            return audit(log),observations
        first,water=paired(sys.argv[1])
        for path in sys.argv[2:]:
            assert (first,water)==paired(path)
        print("PASS",first[0][0],len(first),"camera holds")
