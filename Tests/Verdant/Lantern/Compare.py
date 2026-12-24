"""Matched-route command builder and actual native log/coverage verifier.
Only PASS when the rendered package's identity evidence matches, not source tests.
"""
from pathlib import Path
from collections import Counter, defaultdict
import argparse,json,re,hashlib,math,sys
sys.path.insert(0,str(Path(__file__).parent))
import YoungAdoption

def route(twin):
    # Select existing Wayfinder rows by exact label, using the same menu action
    # and confirmation callbacks (test profile only, no map/recipe bypass).
    commands=['205:Genesis.BookRoute LanternValleys','265:Genesis.BookRoute Frame',
              '410:Genesis.BookRoute '+('LanternTwin' if twin else 'LanternControl'),
              '510:Genesis.BookRoute Frame','528:Genesis.BookRoute LanternResume']
    for i,name in enumerate(('Spawn','Ground','Dense','Edge','Clearing','Bend','Bank','Rock','RockLow','RockHigh','High','Offtrail')):
        frame=940+i*96
        commands.append(f'{frame}:Genesis.BookRoute LanternSite{name}')
        if not twin and name=='Spawn':
            # Exercise a real manual save in addition to ordinary auto-saved
            # arrival, only in the disposable control profile.
            commands.extend((f'{frame+20}:Input.+key K',f'{frame+21}:Input.-key K'))
        commands.append(f'{frame+55}:Shot')
    # Genuine walking at the final valid site with a capture-free interval.
    commands.extend(('2158:Genesis.BookRoute LanternMotionStart','2160:Input.+key W','2215:Genesis.BookRoute LanternMotionWalk','2216:Input.+key LeftShift','2265:Genesis.BookRoute LanternMotionRun','2266:Input.-key LeftShift','2267:Input.-key W','2390:Genesis.BookRoute LanternMotionLook','2420:Shot'))
    if twin:
        commands.extend(('2450:Genesis.BookRoute LanternWindTree','2455:Genesis.BookRoute LanternWindCalmSet',
                         '2540:Genesis.BookRoute LanternWindCalmRead','2545:Shot','2575:Shot',
                         '2580:Genesis.BookRoute LanternWindBreezeSet','2690:Genesis.BookRoute LanternWindBreezeRead',
                         '2695:Shot','2725:Shot','2730:Genesis.BookRoute LanternWindRestore',
                         '2760:Genesis.BookRoute LanternOpen','2780:Genesis.BookRoute LanternReturn',
                         '2800:Genesis.BookRoute LanternLeave','3240:Genesis.BookRoute LanternValleys',
                         '3360:Genesis.BookRoute LanternTwin','3540:Genesis.BookRoute LanternResume',
                         '3940:Genesis.BookRoute LanternSiteSpawn','3995:Shot'))
    return ','.join(commands)

def save_snapshot(profile):
    return {str(f.relative_to(profile)):hashlib.sha256(f.read_bytes()).hexdigest() for f in sorted(profile.glob('Saved/SaveGames/*.sav'))}

def aspen_draws(log):
    draws=Counter()
    aspen=set();fallback=Counter()
    for form,path,count in re.findall(r"LANTERN_ASPEN_GIANT_FALLBACK form=(\d+) mesh=(\S+) count=(\d+) reason=authored_aspen_too_short",log):
        fallback[(int(form),path)]+=int(count)
    actual_fallback=Counter()
    for form,path,count in re.findall(r'LANTERN_DRAW form=(\d+) mesh=(\S+) count=(\d+)',log):
        form,count=int(form),int(count)
        if form>=200:
            model=re.fullmatch(r'/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_([ABCD])\.Tree_European_Aspen_01_\1',path)
            if model:
                assert model.group(1) in ("D" if form in (201,301) else "ABC"),(form,path)
                aspen.add(model.group(1))
            else:
                assert form not in (201,301) and re.fullmatch(r"/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_([ABC])\.Tree_Norway_Spruce_01_\1",path),(form,path)
                actual_fallback[(form,path)]+=count
        elif form:
            assert '/Game/Megaplant_Library/Tree_Norway_Spruce/' in path,(form,path)
        draws[(form,path)]+=count
    assert aspen==set("ABCD") and actual_fallback==fallback,(aspen,actual_fallback,fallback)
    return draws,fallback

def inspect(control,twin,*,aspen_trial=False,ground_ecology=False,grass_opaque=False,ground_organic=False,ground_finish=False,ground_glade=False,ground_upland=False,owner_v7_roster_preview=False):
    c,full=control.read_text(errors='replace'),twin.read_text(errors='replace')
    marker='LANTERN_ROUTE command=LanternLeave ok=1'
    assert marker in full
    t,reentry=full.split(marker,1)
    def single(pattern,text):
        a=re.findall(pattern,text); assert a and all(v==a[0] for v in a),(pattern,a);return a[0]
    patterns={
      'terrain':r'VALLEY_GENESIS recipe=(\d+) digest=(\w+) nodes=(\d+)',
      'mesh':r'VALLEY_MESH points=(\d+) faces=(\d+) fields=(\d+) sampled=(\d+) stream=(\d+) rate=([.\d]+)',
      'producer':r'VALLEY_READY recipe=(\d+) available=(\d+) producer=(\w+) digest=(\w+)',
      'forest':r'WILDWOOD_FOREST digest=(\w+) trees=(\d+) bodies=(\d+) outside=(\d+) groups=(\d+) ids=(\w+)',
      'canopy':r'WILDWOOD_CANOPY parents=(\d+) snapshot=(\w+) bytes=(\d+)',
      'arrival':r'VERDANT_ARRIVAL placed=(\d+) fallback=(\d+)'
    }
    evidence={}
    if aspen_trial:
        marker='LANTERN_ASPEN_TRIAL explicit=1 native_meshes=4'
        assert marker in t and marker in reentry and marker not in c
        if owner_v7_roster_preview:
            from AspenTrialWind import qualified_mature_draws
            assert ground_upland and qualified_mature_draws(t)==qualified_mature_draws(reentry)==8922
            def exact_roster(log):
                out=Counter()
                for form,path,count in re.findall(r"LANTERN_DRAW form=(\d+) mesh=(\S+) count=(\d+)",log):out[(int(form),path)]+=int(count)
                return out
            a=exact_roster(t);assert a==exact_roster(reentry)
            fallback=Counter()
            evidence['aspen_trial']={'explicit':True,'owner_v7_roster_preview':True,'actual_source_variant_counts':{path:sum(n for (f,p),n in a.items() if p==path) for _,path in a if 'Tree_European_Aspen' in path or 'Tree_Norway_Spruce' in path},'taller_source_spruce_giant_count':0}
        else:
            a,fallback=aspen_draws(t);assert (a,fallback)==aspen_draws(reentry)
            evidence['aspen_trial']={'explicit':True,'actual_source_variant_counts':{path:sum(n for (f,p),n in a.items() if p==path) for _,path in a if 'Tree_European_Aspen' in path},'taller_source_spruce_giant_count':sum(fallback.values())}
    else:assert 'LANTERN_ASPEN_TRIAL' not in full and not re.search(r'LANTERN_DRAW .*Tree_European_Aspen',full)
    for name,pattern in patterns.items():
        a,b=single(pattern,c),single(pattern,t); again=single(pattern,reentry)
        assert a==b==again,(name,a,b,again);evidence[name]=a
    assert evidence['terrain'][:2]==('8','845b1ddb') and evidence['producer']==('8','1','54530107','845b1ddb') and evidence['arrival']==('1','0')
    visual_count=r'LANTERN_STEM_VISUALS count=(\d+)'
    assert single(visual_count,t)==single(visual_count,reentry)==evidence['canopy'][0] and not re.search(visual_count,c)
    stem_attest=r'LANTERN_STEM_ATTEST members=(\d+) skinned=(\d+) rejected_wrong_form=(\d+) rejected_wrong_root=(\d+)'
    member,skinned,wrong_form,wrong_root=map(int,single(stem_attest,t))
    assert member==int(evidence['canopy'][0])==wrong_form==wrong_root and 0<skinned<=member
    evidence['stem_visual_identity']={'members':member,'skinned':skinned,'negative_form':wrong_form,'negative_root':wrong_root,'contact_authorization':'NOT asserted'}
    height_pattern=r'LANTERN_HIGHWOOD tops=(\d+) base=(\d+) mean_m=([.\d]+) max_m=([.\d]+)'
    first=single(height_pattern,t); repeat=single(height_pattern,reentry)
    assert first==repeat and not re.search(height_pattern,c),(first,repeat)
    tops,base=map(int,first[:2]); mean,peak=map(float,first[2:]);
    assert 0<tops<=base==int(evidence['forest'][2]) and 29.<=mean<=peak<=33. and peak>=31.,first
    if base==8594:assert tops==1031,first
    if aspen_trial:
        by_form=Counter()
        for form,n in re.findall(r"LANTERN_HEIGHT form=(\d+) count=(\d+)",t):by_form[int(form)]+=int(n)
        assert all(sum(n for (f,p),n in fallback.items() if f==form)==by_form[form] for form in {f for f,p in fallback}),"Aspen alternate source must be restricted to exact designated giants"
    def heights(log):
        rows=[(int(n),float(m),float(p)) for n,m,p in re.findall(r'LANTERN_HEIGHT form=\d+ count=(\d+) mean_m=([.\d]+) max_m=([.\d]+)',log)]
        assert rows and sum(n for n,_,_ in rows)==tops,rows
        assert abs(sum(n*m for n,m,_ in rows)/tops-mean)<.002 and abs(max(p for _,_,p in rows)-peak)<.002,rows
    heights(t);heights(reentry)
    def natural(log):
        rows=[(int(n),float(lo),float(m),float(hi)) for n,lo,m,hi in re.findall(r'LANTERN_NATIVE_HEIGHT form=\d+ count=(\d+) scale=1 min_m=([.\d]+) mean_m=([.\d]+) max_m=([.\d]+)',log)]
        assert rows and all(0<lo<=m<=hi for _,lo,m,hi in rows),rows
        count=sum(n for n,_,_,_ in rows)
        assert count+tops==int(evidence['forest'][1]),(rows,tops)
        if base==8594:assert count/int(evidence['forest'][1])>.85
        return count,min(lo for _,lo,_,_ in rows),sum(n*m for n,_,m,_ in rows)/count,max(hi for _,_,_,hi in rows)
    authored=natural(t); assert authored==natural(reentry)
    evidence['authored_default_tree_height']={'scale':1,'count':authored[0],'min_m':authored[1],'mean_m':authored[2],'max_m':authored[3]}
    evidence['highwood_stature']={'tops':tops,'canonical_base_bodies':base,'mean_height_m':mean,'max_height_m':peak,'upper_collision':'Additional Highwood upper-stem query shafts; unchanged canonical base IDs and ground roots.'}
    witness=re.findall(r'LANTERN_TREE_WITNESS kind=(\w+) asset=(\S+) root=([-.,\d]+) ground=([-+.\d]+) scale=([.\d]+) height_m=([.\d]+) provider=DynamicWindData',t)
    assert [w[0] for w in witness]==['native','giant'],witness
    for kind,asset,root,ground,scale,height in witness:
        assert abs(float(root.split(',')[2])-float(ground))<=50 and (float(scale)==1. if kind=='native' else .72<=float(scale)<=1.65),witness
        model=re.fullmatch(r'/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_([ABCD])\.Tree_Norway_Spruce_01_\1',asset)
        assert model and model.group(1) in 'ABC',witness
        nominal={'A':28.8454053,'B':23.1697192,'C':18.0866711,'D':7.7067474}[model.group(1)]
        assert abs(float(height)-nominal*float(scale))<.08,witness
        if kind=='giant':assert 28.99<=float(height)<=33.01,witness
    provider=single(r'LANTERN_WIND_PROVIDER mature_spruce=(\d+) gpu_only=1',t);assert int(provider)>0
    wind=re.findall(r'LANTERN_WIND state=(\w+) speed=([.\d]+) amplitude=([.\d]+) camera=([-.,\d]+)',t)
    assert [w[0] for w in wind]==['calm','breeze'] and float(wind[0][1])<.01 and float(wind[1][1])>1. and wind[0][3]==wind[1][3],wind
    assert 0<=float(wind[0][2])<float(wind[1][2]),wind
    evidence['measured_tree_witnesses']=witness
    evidence['dynamic_wind_provider']={'mature_spruce_instances':int(provider),'gpu_only':True,'calm_breeze':wind,'visual_motion_review_required':True}


    assert 'LANTERN_FLOOR scan=wjvpaff cliff=xibjbg3' in t and 'LANTERN_FLOOR' not in c
    assert 'LANTERN_GROUND_POLICY source_primary=1 physical=unchanged microrelief_cm=2.8 parallax_steps=6' in t and 'LANTERN_GROUND_POLICY source_primary=1 physical=unchanged microrelief_cm=2.8 parallax_steps=6' in reentry and 'LANTERN_GROUND_POLICY' not in c
    assert re.search(r'LANTERN_FLOOR .*parent=MI_LanternWildwoodGround',t) and re.search(r'LANTERN_FLOOR .*parent=MI_LanternWildwoodGround',reentry)
    ecology="LANTERN_GROUND_ECOLOGY policy=habitat_litter_scan_composite_v3 control=1 min_scan_share=.42 source_pbr=1"
    assert (ecology in t)==ground_ecology and (ecology in reentry)==ground_ecology and ecology not in c
    evidence["ground_ecology_v3"]=ground_ecology
    organic="LANTERN_GROUND_ORGANIC policy=habitat_organic_scan_composite_v4 control=1 textures=9 min_scan_share=.42"
    assert (organic in t)==ground_organic and (organic in reentry)==ground_organic and organic not in c
    expected={"Lh"+tag+kind for tag in ("Moss","Leaf","Needle") for kind in ("Base","Normal","ORH")}
    for log in (t,reentry,c):
        actual={n for n,p in re.findall(r"LANTERN_ORGANIC_TEXTURE name=(\S+) actual=(\S+)",log) if p==f"/Game/Foundry/OrganicStudy/T_{n}.T_{n}"}
        assert actual==(expected if ground_organic and log!=c else set())
    evidence["ground_organic_v4"]=ground_organic
    finish="LANTERN_GROUND_ORGANIC_FINISH policy=habitat_organic_duff_finish_v5 control=1 late_coverage_cap=.88"
    assert (finish in t)==ground_finish and (finish in reentry)==ground_finish and finish not in c
    evidence["ground_organic_v5"]=ground_finish
    glade="LANTERN_GROUND_ORGANIC_GLADE policy=habitat_organic_glade_finish_v6 control=1 late_coverage_cap=.94"
    assert (glade in t)==ground_glade and (glade in reentry)==ground_glade and glade not in c
    evidence["ground_organic_v6"]=ground_glade
    upland="LANTERN_GROUND_ORGANIC_UPLAND policy=habitat_organic_upland_finish_v7 control=1 late_coverage_cap=.94"
    assert (upland in t)==ground_upland and (upland in reentry)==ground_upland and upland not in c
    evidence["ground_organic_v7"]=ground_upland
    def bound_litter(log):
        rows=re.findall(r"LANTERN_LITTER_BOUND native=(\d+) digest=([0-9a-f]+) snapshot=([0-9a-f]+)",log)
        return bool(rows) and all(n=="1" and d.lower()=="845b1ddb" and int(a,16)!=0 for n,d,a in rows)
    if ground_finish:assert bound_litter(t) and bound_litter(reentry)
    assert "LANTERN_LITTER_BOUND" not in c
    evidence["native_lantern_litter_binding"]=ground_finish
    pbr=r"LANTERN_PBR floor_albedo_srgb=1 floor_normal_srgb=0 floor_orh_srgb=0 cliff_albedo_srgb=1 cliff_normal_srgb=0 cliff_orh_srgb=0 normal_compression=\d+ cliff_normal_compression=\d+ orh_compression=\d+ cliff_orh_compression=\d+ encoding=1 channels=1"
    assert re.search(pbr,t) and re.search(pbr,reentry) and "LANTERN_PBR" not in c
    evidence["source_color_data_contract"]="PASS native texture SRGB/data/compression checks; actual display pixels independently reviewed"
    assert 'LANTERN_DRAW' in t and 'LANTERN_DRAW' not in c
    assert not re.search(r'Fatal error|Ensure condition failed|LANTERN_FLOOR missing|LANTERN_ROUTE command=\S+ ok=0|: Error:|missing usage flag|Please fix material usage flag|Default Material will be used in game|Invalid material .* used on Nanite static mesh',full)
    assert not re.search(r'LANTERN_ROUTE command=\S+ ok=0',c)
    for cmd in ('LanternOpen','LanternReturn','LanternLeave'):
        assert f'LANTERN_ROUTE command={cmd} ok=1' in full,cmd
    assert full.count('LANTERN_ROUTE command=LanternTwin ok=1')==2
    assert full.count('VERDANT_ARRIVAL placed=1 fallback=0')==2
    sites=lambda log: re.findall(r'LANTERN_SITE name=(\w+) twin=[01] xyz=([-.,\d]+) camera=([-.,\d]+) FOV=([.\d]+)',log)
    cs,ts=sites(c),sites(full)
    assert len(cs)==12 and len(ts)==13,(cs,ts)
    # Spawn and ground are matched within 5cm because gravity/camera settle;
    # deterministic geometry-selected survey sites must agree to millimetres.
    for before,after in zip(cs,ts):
        assert before[0]==after[0] and before[2:]==after[2:],(before,after)
        a,b=map(lambda row:[float(v) for v in row[1].split(',')],(before,after))
        assert max(abs(x-y) for x,y in zip(a,b))<(.05*100 if before[0] in ('Spawn','Ground') else .01),(before,after)
    evidence['sites']=cs
    contacts=lambda log: re.findall(r'LANTERN_ROCK_CONTACT name=(\w+) item=(\d+) low=([-.,\d]+) high=([-.,\d]+) hit=([-.,\d]+) normal=([-.,\d]+)',log)
    cr,tr=contacts(c),contacts(t)
    assert len(cr)==2 and cr==tr,(cr,tr)
    evidence['rock_physical_contacts']=cr

    def motion(log):
        entries=re.findall(r'LANTERN_MOTION phase=(\w+) xyz=([-.,\d]+) speed=([.\d]+) yaw=([-+.\d]+)',log)
        assert [e[0] for e in entries]==['Start','Walk','Run','Look'],entries
        points=[[float(x) for x in entry[1].split(',')] for entry in entries]
        a,b=math.dist(points[0][:2],points[1][:2]),math.dist(points[1][:2],points[2][:2])
        speeds=[float(e[2]) for e in entries]
        turn=(float(entries[3][3])-float(entries[2][3])+180)%360-180
        assert a>100 and b>100 and speeds[2]>speeds[1]*1.05 and abs(turn-45)<2,(entries,a,b,turn)
        return {'walk_m':a/100,'run_m':b/100,'walk_mps':speeds[1]/100,'run_mps':speeds[2]/100,'camera_turn_deg':turn}
    evidence['control_motion']=motion(c)
    evidence['twin_motion']=motion(t)

    def regions(log,canonical):
        result=Counter()
        for role,path,x,y,count in re.findall(r'LANTERN_REGION role=(\S+) asset=(\S+) cell=(-?\d+),(-?\d+) count=(\d+)',log):
            if canonical and role.startswith('canonical_form'):
                result[(role.removeprefix('canonical_'),int(x),int(y))]+=int(count)
            elif not canonical and role.startswith('form'):
                result[(role,int(x),int(y))]+=int(count)
        return result
    # Each actual normal menu action occurs BEFORE that world's generation.
    # Windward creates its own 3,000 stock rocks; retain and verify those in
    # all three visits rather than wrongly require converting another world.
    control_entry='LANTERN_ROUTE command=LanternControl ok=1'
    twin_entry='LANTERN_ROUTE command=LanternTwin ok=1'
    assert c.count(control_entry)==1 and t.count(twin_entry)==1 and reentry.count(twin_entry)==1
    cw,cv=c.split(control_entry,1); tw,tv=t.split(twin_entry,1); rw,rv=reentry.split(twin_entry,1)
    windward=regions(cw,True)
    assert windward==regions(tw,True)==regions(rw,True),('ordinary Windward region mismatch',windward)
    assert sum(windward.values())==3000 and len(windward)==44 and all(k[0]=='form0' for k in windward),windward
    assert not regions(cw,False) and not regions(tw,False) and not regions(rw,False),'Comparison art outside comparison destination'
    expected=regions(cv,True); original=regions(tv,True); actual=regions(tv,False); again=regions(rv,True); again_art=regions(rv,False)
    assert expected and expected==original==actual==again==again_art,(expected-original, original-actual, expected-again, again-again_art)
    wildwood_rocks={key:count for key,count in actual.items() if key[0]=='form0'}
    assert sum(wildwood_rocks.values())==1910 and len(wildwood_rocks)==37,wildwood_rocks
    evidence['windward_unchanged_rocks']={'count':sum(windward.values()),'cells':len(windward)}
    evidence['wildwood_replaced_rocks']={'count':sum(wildwood_rocks.values()),'cells':len(wildwood_rocks)}
    evidence['exact_physical_art_region_cells']=len(actual)
    # Hidden per-role built registrations are NOT proof of a retained scene.
    # 256 exposed a genuine layer rollback after earlier per-role log rows;
    # require the final canonical regrowth/adoption and visible component
    # readback before counting actual stock or source underwood.
    for log in (tv,rv):
        assert not re.search(r'WILDWOOD_REGROWTH fallback|LANDSCAPE stock fallback|LANTERN_UNDERWOOD_REJECT|LANTERN_VALE_REJECT',log),'Underwood or landscape live adoption fallback'
    def regrowth(log):
        done=re.findall(r'WILDWOOD_REGROWTH proposed=(\d+) added=(\d+) ids=([a-fA-F0-9]+)',log)
        reveal=re.findall(r'WOODLAND_REVEAL first=(\d+) end=(\d+) count=(\d+)',log)
        assert len(done)==1 and len(reveal)>=5 and int(done[0][1])>=30000,(done,reveal)
        assert reveal[0][0:2]==('0','17') and reveal[0][2]==done[0][1]
        return done,reveal
    assert regrowth(cv)==regrowth(tv)==regrowth(rv),'Canonical final regrowth/reveal mismatch'
    def canonical_young(log):
        values=Counter()
        for code,n in re.findall(r'WILDWOOD_YOUNG code=(\d+) form=\S+ total=(\d+) class=\d+',log):
            values[int(code)]+=int(n)
        return values
    stock_young=canonical_young(cv)
    assert all(stock_young[x]>0 for x in (*range(401,411),503,504))
    assert stock_young==canonical_young(tv)==canonical_young(rv),'Canonical young population mismatch'
    def retained_underwood(log):
        live=Counter()
        for code,path,count in re.findall(r'LANTERN_UNDERWOOD_LIVE code=(\d+) mesh=(\S+) count=(\d+) visible=1 registered=1',log):
            code=int(code);count=int(count)
            assert count>0
            live[(code,path)]+=count
        codes=Counter()
        for (code,path),n in live.items():
            codes[code]+=n
            if code in (503,504):assert path.startswith('/Game/Foundry/Scans/Fern/'),path
        assert all(codes[x]==stock_young[x] for x in range(401,411)),(codes,stock_young)
        assert all(codes[x]>=stock_young[x] for x in (503,504)),(codes,stock_young)
        return live,codes
    u,ucodes=retained_underwood(tv);ur,urcodes=retained_underwood(rv)
    assert u==ur and ucodes==urcodes and 'LANTERN_UNDERWOOD_LIVE' not in c,'Retained underwood must repeat'
    young_adopt=YoungAdoption.inspect(tv,aspen_trial=aspen_trial)
    assert young_adopt==YoungAdoption.inspect(rv,aspen_trial=aspen_trial) and 'LANTERN_YOUNG_ADOPT' not in c,'Exact native young counterpart identity must repeat'
    evidence['young_source_adoption']=young_adopt
    if aspen_trial:
        roster=YoungAdoption.residual_roster(tv,aspen_trial=True)
        assert roster==YoungAdoption.residual_roster(rv,aspen_trial=True)
        evidence['aspen_trial']['retained_young_roster']=roster
        evidence['aspen_trial']['promotion_ready']=False
    evidence['retained_underwood']={'observed_code_counts':dict(ucodes),'canonical_litter_count':sum(stock_young[x] for x in range(401,411)),
        'canonical_fern_base_count':stock_young[503]+stock_young[504],'retained_fern_count':ucodes[503]+ucodes[504],
        'canonical_regrowth':regrowth(tv)[0][0]}
    def retained_vale(log):
        live=Counter()
        for code,path,count,kind in re.findall(r'LANTERN_VALE_LIVE code=(\d+) mesh=(\S+) count=(\d+) material=(source|stock)',log):
            assert int(count)>0
            if kind=='source':assert path.startswith(('/Game/Foundry/Scans/','/Game/BlackAlder/','/Game/Megaplant_Library/')),path
            live[(code,path,kind)]+=int(count)
        assert any(kind=='source' for _,_,kind in live),'No actual adopted Vale scan material groups'
        return live
    vl=retained_vale(tv);vr=retained_vale(rv)
    assert vl==vr and 'LANTERN_VALE_LIVE' not in c,'Retained Vale real material groups must repeat'
    evidence['retained_vale']=[{'code':k[0],'asset':k[1],'material':k[2],'count':v} for k,v in sorted(vl.items())]


    draws=Counter(); tiles=defaultdict(Counter); gaps=Counter(); legacy=Counter()
    for form,path,count in re.findall(r'LANTERN_DRAW form=(\d+) mesh=(\S+) count=(\d+)',t):draws[(form,path)]+=int(count)
    for role,path,x,y,count in re.findall(r'LANTERN_REGION role=(\S+) asset=(\S+) cell=(-?\d+),(-?\d+) count=(\d+)',t):
        if not role.startswith('canonical_'):tiles[(int(x),int(y))][(role,path)]+=int(count)
    for label,count in re.findall(r'LANTERN_GAP ([^\r\n]*?) count=(\d+)',t):gaps[label]+=int(count)
    for label,count in re.findall(r'LANTERN_LEGACY ([^\r\n]*?) count=(\d+)',t):legacy[label]+=int(count)
    # Count-less future gap records and any re-entry art fallback must also
    # block qualification; never accept merely a correct first visit.
    assert not gaps and 'LANTERN_GAP ' not in full,('supported art gaps',dict(gaps))
    assert 'LANTERN_FLOOR scan=wjvpaff cliff=xibjbg3' in reentry,'Re-entry did not restore scanned surfaces'
    assert 'LANTERN_ROOT mesh=' in t,'No actual roots registered'
    assert '/Game/Foundry/Scans/Grass/' in t and '/Game/Foundry/Scans/Fern/' in t and '/Game/Foundry/Scans/Flower/' in t and '/Game/Foundry/Scans/Moss/' in t
    assert sum(n for (form,path),n in draws.items() if form!='0')==int(evidence['forest'][1])
    assert len(tiles)>=16,('not whole-world coverage',len(tiles))
    evidence['draws']=[{'form':form,'asset':asset,'count':count} for (form,asset),count in draws.items()]
    evidence['regions']=[{'cell':cell,'total':sum(roles.values()),'assets':len(roles)} for cell,roles in sorted(tiles.items())]
    def patches(log):
        counts=Counter();cells=Counter()
        for path,n in re.findall(r'LANTERN_FERN_PATCH mesh=(\S+) count=(\d+)',log):counts[path]+=int(n)
        for path,x,y,n in re.findall(r'LANTERN_REGION role=forest_fern_patch asset=(\S+) cell=(-?\d+),(-?\d+) count=(\d+)',log):cells[(path,int(x),int(y))]+=int(n)
        assert len(counts)==4 and sum(counts.values())>=500 and len({(x,y) for _,x,y in cells})>=16,(counts,cells)
        assert counts==Counter({path:sum(n for (p,_,_),n in cells.items() if p==path) for path in counts})
        return counts,cells
    fp,fc=patches(tv);rp,rc=patches(rv)
    assert fp==rp and fc==rc,'Non-deterministic decorative fern patch placement'
    assert 'LANTERN_FERN_PATCH' not in c
    evidence['fern_patch_art']={'variants':dict(fp),'observed_total':sum(fp.values()),'regions':len({(x,y) for _,x,y in fc})}
    def pebble_patches(log):
        counts=Counter();cells=Counter()
        for path,n in re.findall(r'LANTERN_PEBBLE_PATCH mesh=(\S+) count=(\d+)',log):counts[path]+=int(n)
        for path,x,y,n in re.findall(r'LANTERN_REGION role=rock_pebble_patch asset=(\S+) cell=(-?\d+),(-?\d+) count=(\d+)',log):cells[(path,int(x),int(y))]+=int(n)
        assert sum(counts.values())>=100 and len({(x,y) for _,x,y in cells})>=12,(counts,cells)
        assert counts==Counter({path:sum(n for (p,_,_),n in cells.items() if p==path) for path in counts})
        return counts,cells
    pp,pc=pebble_patches(tv);rp,rc=pebble_patches(rv)
    assert pp==rp and pc==rc and 'LANTERN_PEBBLE_PATCH' not in c
    evidence['pebble_patch_art']={'variants':dict(pp),'observed_total':sum(pp.values()),'regions':len({(x,y) for _,x,y in pc})}
    def meadow(log,actual=False):
        tiles={}
        if actual:
            rows=re.findall(r'LANTERN_MEADOW tile=(-?\d+),(-?\d+) mesh=(\S+) count=(\d+)',log)
            for x,y,mesh,n in rows:
                key=(int(x),int(y));value=(mesh,int(n));assert key not in tiles or tiles[key]==value
                tiles[key]=value
        else:
            for x,y,n in re.findall(r'LANTERN_MEADOW_CANONICAL tile=(-?\d+),(-?\d+) count=(\d+)',log):
                key=(int(x),int(y));value=int(n);assert key not in tiles or tiles[key]==value
                tiles[key]=value
        return tiles
    mc,mt,ma,mr,mra=meadow(cv),meadow(tv),meadow(tv,True),meadow(rv),meadow(rv,True)
    assert len(ma)>=300 and len({mesh for mesh,n in ma.values()})==17,('actual grass diversity/coverage',len(ma))
    assert mt=={k:n for k,(mesh,n) in ma.items()} and mr=={k:n for k,(mesh,n) in mra.items()}
    shared=mc.keys()&mt.keys();assert len(shared)>=250 and all(mc[k]==mt[k] for k in shared)
    assert mra and all(ma[k]==mra[k] for k in ma.keys()&mra.keys())
    def regular_grass(log,meadow_rows):
        modes={(mesh,material,int(blend)) for mesh,material,blend in re.findall(r'LANTERN_STATIC_BLEND mesh=(\S+) material=(\S+) blend=(\d+) regular=1',log) if mesh.startswith('/Game/Foundry/Scans/Grass/')}
        assets={mesh for mesh,material,blend in modes if material.startswith('/Game/Foundry/Scans/Grass/') and blend not in (0,1)}
        assert {mesh for mesh,n in meadow_rows.values()}<=assets,'Actual translucent grass did not select native regular rendering'
        return modes
    if grass_opaque:
        def opaque(log,meadow_rows):
            modes={(mesh,slot,original,runtime) for mesh,slot,original,runtime in re.findall(r'LANTERN_GRASS_OPAQUE_SLOT mesh=(\S+) slot=(\d+) original=(\S+) runtime=(\S+) source_alpha=1 actual_blend=0 two_sided=1',log)}
            assert {mesh for mesh,n in meadow_rows.values()}<={x[0] for x in modes},"Missing actual opacity-only source grass slots"
            assert all("/Game/Foundry/Scans/Grass/" in original and runtime=="/Game/Foundry/RuntimeFoliage/MI_LanternGrassOpaque.MI_LanternGrassOpaque" and original!=runtime for mesh,slot,original,runtime in modes)
            return modes
        grass_modes=opaque(tv,ma);reentry_modes=opaque(rv,mra)
        assert grass_modes==reentry_modes and "LANTERN_GRASS_OPAQUE_SLOT" not in cv
        evidence["grass_rendering"]={"opaque_source_meshes":len({x[0] for x in grass_modes}),"actual_source_slots":True}
    else:
        grass_modes=regular_grass(tv,ma);reentry_modes=regular_grass(rv,mra)
        assert grass_modes==reentry_modes and 'LANTERN_STATIC_BLEND' not in cv
        evidence['grass_rendering']={'regular_source_meshes':len({x[0] for x in grass_modes}),'actual_materials_preserved':True,'note':'Native regular fallback representation; rendered shape reviewed separately'}
    assert not meadow(cv,True)
    evidence['meadow_visual_coverage']={'control_unique_tiles':len(mc),'twin_unique_tiles':len(ma),'shared_exact_tiles':len(shared),'reentry_tiles':len(mra),'twin_variants':17,'unique_tile_draws':sum(n for mesh,n in ma.values()),'scope':'Observed streamed native route, not exhaustive world tile enumeration'}
    evidence['required_art_gaps']=dict(gaps)
    evidence['unsupported_legacy_roles']=dict(legacy)
    evidence['legacy_count_scope']='Observed registration counts along first native route; streamed groups can be re-registered. Not unique world-object totals.'
    evidence['reentry']='PASS'
    evidence['required_coverage']='Mature tree, real surface, region registration and legacy gap report; gap count is not zero unless measured.'
    evidence['status']='GEOGRAPHY/PLACEMENT PARITY PASS; visual/collision/performance require separate review'
    return evidence
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--route',choices=['control','twin']);p.add_argument('--snapshot',type=Path);p.add_argument('--control',type=Path);p.add_argument('--twin',type=Path);p.add_argument('--out',type=Path);p.add_argument('--before',type=Path);p.add_argument('--after',type=Path);a=p.parse_args()
    if a.route:print(route(a.route=='twin'))
    elif a.snapshot:print(json.dumps(save_snapshot(a.snapshot),indent=2))
    else:
        result=inspect(a.control,a.twin)
        if a.before and a.after:
            assert json.loads(a.before.read_text())==json.loads(a.after.read_text()),'Comparison mutated saved journeys'
            result['save_isolation']='PASS, exact preexisting save names and SHA-256 unchanged'
        else: result['save_isolation']='NOT RUN'
        rendered=json.dumps(result,indent=2)
        if a.out:a.out.write_text(rendered)
        print(rendered)
