"""Private isolated Studio Development package; never publishes or mutates ordinary launch pointers.

A normal package and this separate private package both occupy the same four-slot
retention ceiling. No deletion is authorized by this driver. A staged failure
continues occupying a slot until explicitly reconciled. The original Lantern
private package restrictions remain unchanged; this separately reviewed Studio
scope admits only required owned sources after real native and visual evidence.
"""
from __future__ import annotations
import argparse,hashlib,json,os,re,shutil,sys
from pathlib import Path
import StudioProject as S
from StudioNative import inspect,inspect_ecology,monitored,foreign_native
import Retention
import StudioLocalPreview as Local

ROOT=S.ROOT
LIFE_PACKAGES={"/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_"+name for name in ("BirchTorn","NeedleCast","ForkedTwig","StormStick","BarkScroll")}
PACKAGES=ROOT/'StudioPackages'

def read(path):return json.loads(path.read_text(encoding='utf-8-sig'))
def digest(path):
    with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def require(ok,why):
    if not ok:raise RuntimeError(why)
def identity(value):return bool(re.fullmatch('[0-9a-f]{40}',value))
def attempt_id(value):return bool(re.fullmatch('[a-z0-9-]{1,24}',value))

def capacity(root,packages,own=None):
    """Read-only admission. Called under sole native worker and registry locks."""
    known=Retention.inventory(root)
    occupied=[]
    if packages.exists():
        Retention.regular(packages)
        require(packages.is_dir(),'Studio package directory invalid')
        for slot in packages.iterdir():
            Retention.regular(slot)
            require(slot.is_dir() and re.fullmatch('[a-f0-9]{12}-[a-z0-9-]{1,24}',slot.name),'Unknown private package preserved; resolve occupancy')
            occupied.append(slot)
    require(len(known)+len(occupied)+(0 if own in occupied else 1)<=4,'Four total retained/staged packages already occupied; no deletion authorized')
    return {'normal':sorted(known),'studio':[p.name for p in occupied]}

def exact_receipt(commit,copy,route,coverage,approval):
    record=read(S.regular(copy,copy/'studio-copy.json'));work=copy/'Project'
    require(record.get('source')==commit and Path(record.get('project',''))==work and record.get('saved_journey_authority') is False,'Exact independent project source required')
    require(S.source_identity(commit,work)==record['source_tree_sha256'],'Native source differs from approved copy')
    for rel,name in (('UnwrittenLands.uproject','project_sha256'),('Config/DefaultEngine.ini','private_renderer_sha256')):
        require(digest(S.regular(work,work/rel))==record[name],'Private project descriptor/renderer changed')
    for path,expected in ((route,'LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW'),(coverage,'LOCAL_EDITOR_COVERAGE_PASS_PENDING_VISUAL_REVIEW')):
        q=read(S.regular(ROOT,path))
        require(q.get('source')==commit and q.get('status')==expected and q.get('editor_exit')==0 and q.get('game_exit')==0 and q.get('copy_receipt_sha256')==digest(copy/'studio-copy.json'),'Same-source actual rendered editor route/coverage required')
        require(q.get('editor_dll_sha256')==digest(S.regular(work,work/'Binaries/Win64/UnrealEditor-UnwrittenLands.dll')),'Qualified editor binary changed')
    reviewed=read(S.regular(ROOT,approval)); first=read(route); wide=read(coverage)
    require(first.get('local_preview_runtime',{}).get('profile')==wide.get('local_preview_runtime',{}).get('profile')==Local.PROFILE and
            not first.get('ground_art_trial') and not wide.get('ground_art_trial') and not wide.get('slope_pockets_enabled') and
            wide.get('actual_seated_geographic_regions')==['Forest','Bank','Raised','Slope','Offtrail','ForestReturn','Shore','PondOutlet'] and
            wide.get('actual_hydraulic_geometry',{}).get('status')=='ACTUAL_HYDRAULIC_GEOMETRY_CONTACT_PASS_PENDING_VISUAL_REVIEW',
            'Same-source actual named local preview menu and full eight-location evidence required (no art/physics experiments)')
    require(not first.get('reference_key') and not wide.get('reference_key'),'Private key/sky diagnostic is not a production package profile')
    images={name:row['sha256'] for proof in (first,wide) for name,row in proof['images'].items()}
    require(reviewed.get('source')==commit and reviewed.get('scope')=='STUDIO_PRIVATE_LOCAL_PACKAGE_ONLY' and reviewed.get('private_local_package_allowed') is True and reviewed.get('ground_profile')=='height_blend' and reviewed.get('local_preview_profile')==Local.PROFILE and first.get('ground_profile')==wide.get('ground_profile')==reviewed.get('ground_profile') and reviewed.get('editor_route_sha256')==digest(route) and reviewed.get('editor_coverage_sha256')==digest(coverage) and reviewed.get('reviewed_images')==images and reviewed.get('visual_status')=='ACCEPTED_LOCAL_PREVIEW','Actual exact owner-reviewed Studio-specific art/geometry evidence required; ordinary Lantern gate not modified')
    for q in (first,wide):
        for row in q['images'].values():require(digest(S.regular(ROOT,Path(row['file'])))==row['sha256'],'Reviewed image changed')
    return record,work,first,reviewed['ground_profile']

def licensed_sources(record,work,commit,ground_profile):
    ticket,rows=S.private_ticket()
    require(ticket==record['private_ticket'],'Exact approved private ticket changed')
    for row in rows:
        p=S.regular(work,work.joinpath(*S.LP.entry_name(row['package']).parts))
        require(p.stat().st_size==row['bytes'] and digest(p)==row['sha256'],'Retained private input changed: '+row['package'])
    # Existing tracked LFS and the independently verified local outfit remain exact.
    for line in S.git('lfs','ls-files','-l',commit).splitlines():
        h,_,name=line.split(' ',2);require(digest(S.regular(work,work/name))==h,'Tracked LFS input changed: '+name)
    for name,h in S.LocalOutfit.BOUND.items():require(digest(S.regular(work,work/S.LocalOutfit.TAILOR/name))==h,'Private outfit changed')
    sys.path.insert(0,str(S.REPO/'Tests/WildwoodStudio'))
    from ArtEvidence import source,LIMITS
    required=[source(role,v) for role,count in enumerate(LIMITS) for v in range(count)]
    required.extend(['/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Materials/MI_wjvpaff',
                     *['/Game/Foundry/RuntimeFoliage/LivingGround/'+n for n in ('MI_LivingGrass','MI_LivingFern','MI_LivingFlower','MPC_LivingGroundWind')],
                     '/Game/BlackAlder/RuntimeWind/MI_BlackAlder_Sapling_TwoSided',
                     '/Game/MSPresets/MS_Foliage_Material/MaterialParameterCollection/MPC_GlobalFoliageActor'])
    if ground_profile=='height_blend':
        author=record.get('repair',{}).get('ground_author') or {}
        require(author.get('runtime_trial_flag')=='-WildwoodStudioGroundTrial' and digest(S.regular(ROOT,Path(author.get('receipt',''))))==author.get('receipt_sha256'),'Exact additive ground author proof unavailable')
        for row in author.get('verified_packages',[]):
            p=S.regular(work,work/row['relative_path']);require(p.stat().st_size==row['bytes'] and digest(p)==row['sha256'],'Verified layered private ground source changed')
        require(len(author.get('verified_packages',[]))==2,'Exact two verified ground packages required')
        required.extend(['/Game/Foundry/StudioTerrain/M_WildwoodStudioGround','/Game/Foundry/StudioTerrain/MI_WildwoodStudioGround'])
    required.extend(sorted(LIFE_PACKAGES))
    require(len(set(required))==len(required),'Duplicate required native source')
    cc0_roots,cc0_proof=Local.verify_cc0(record,work,S.regular,[source(role,v) for role in range(14,20) for v in range(LIMITS[role])])
    roots=sorted(set(required)|set(cc0_roots))
    for package in roots:
        require(package.startswith('/Game/') and not any(package.startswith(prefix+'/') for prefix in Local.UNAPPROVED_DIRS),'Unexpected/unapproved private source path')
        S.regular(work,work/'Content'/(package[6:]+'.uasset'))
    # Exact admitted package roots, not a recursive material folder (which
    # would accidentally request the separate EcologyV2/V3 experimental trees).
    # UE5.9 installed CookCommandlet supports -PackageListFile and normal
    # dependency discovery; neither the originals nor the trial files change.
    return roots,required,cc0_proof

def cooked_palette(data,required,ground_profile):
    from collections import Counter
    loaded=re.findall(r'STUDIO_COOKED_ASSET role=\d+ variant=\d+ source=(\S+) admitted=(\d+)',data)
    deps=re.findall(r'STUDIO_COOKED_DEPENDENCY source=(\S+) admitted=(\d+)',data)
    expected=set(required)-{'/Game/Foundry/Scans/Floor/wjvpaff_tier_1/Materials/MI_wjvpaff','/Game/Foundry/StudioTerrain/M_WildwoodStudioGround','/Game/Foundry/StudioTerrain/MI_WildwoodStudioGround'}-LIFE_PACKAGES
    actual=Counter(path for path,admitted in loaded+deps if admitted=='1')
    require(all(admitted=='1' for path,admitted in loaded+deps) and set(actual)==expected and all(n==2 for n in actual.values()),'Every exact cooked art/material package must resolve in both actual visits')
    mode='private_height_blend_trial admitted=1 actual=MI_WildwoodStudioGround' if ground_profile=='height_blend' else 'exact_reference admitted=1 actual=MI_wjvpaff'
    require(data.count('STUDIO_GROUND mode='+mode)==2,'Exact cooked selected ground source missing on actual re-entry')
    life=re.findall(r'STUDIO_LIFE_SOURCE code=\d+ path=(\S+) material=(\S+) exact=1',data)
    life_counts=Counter(path.rsplit('.',1)[0] for path,mat in life if mat.startswith('/Game/'))
    require(set(life_counts)==LIFE_PACKAGES and all(n==2 for n in life_counts.values()),'Exact cooked loose ground contact source missing on first/re-entry')
    return {'verified_source_packages':sorted(actual),'verified_ground_life_packages':sorted(life_counts),'visits_each':2,'ground_profile':ground_profile}
def package(commit,tag,copy,route,coverage,approval):
    require(os.name=='nt' and ROOT.drive.casefold()=='d:' and not S.git('status','--porcelain'),'D-only clean package driver branch required')
    driver_sha=S.git('rev-parse','HEAD').strip();require(identity(driver_sha),'Exact driver identity required')
    delta=S.git('diff','--name-only',commit,driver_sha).splitlines()
    require(all(path in ('Tools/StudioPackage.py','Tools/PlayStudioPackage.ps1','Tools/StudioLocalPreview.py','Tools/StudioLocalProfile.ps1','Tools/PlayStudio.ps1','Tools/StudioNative.py','Tests/WildwoodStudio/TestStudioLocalPreview.py','Tests/WildwoodStudio/TestStudioPackageSource.py','docs/returns/wildwood-studio-private-package-20261224.md') for path in delta),'Package driver differs from the actual qualified native source outside reviewed tools/docs')
    require(copy.parent==S.PROJECT_ROOT and copy.resolve()==copy,'Exact isolated copy path required')
    slot=PACKAGES/(commit[:12]+'-'+tag)
    result=ROOT/'Evidence'/f'studio-package-{commit[:8]}-{tag}-result.json'
    require(not slot.exists() and not result.exists(),'Fresh package identity required; preserve old stage')
    os.environ['UNWRITTEN_D_BUILD']='1'
    import Package as P
    def player_window():
        require(not P.playing() and not foreign_native(),'Owner or native worker active')
    P.player_window=player_window
    with P.lock('worker'):
        player_window();P.preflight()
        require(not P.ACTIVE.exists() and not P.PENDING.exists(),'Canonical worker active/pending')
        with P.lock('registry'):
            initial=capacity(ROOT,PACKAGES)
            normal_pointers={name:digest(ROOT/name) for name in ('latest.json','lantern-preview.json') if (ROOT/name).is_file()}
        record,work,editor,ground_profile=exact_receipt(commit,copy,route,coverage,approval)
        roots,required,cc0_proof=licensed_sources(record,work,commit,ground_profile)
        require(shutil.disk_usage(ROOT).free>=S.FLOOR+30*1024**3,'D reserve plus private packaging margin required')
        editor_stamp=editor.get('executable_stamp_attempt') or route.name.removeprefix('studio-native-'+commit[:8]+'-').removesuffix('-result.json')
        require(attempt_id(editor_stamp),'Qualified native build stamp identity missing')
        stamp=S.regular(work,work/'Intermediate/GenesisBuild.h')
        require(stamp.read_text()==f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {editor_stamp}"); inline constexpr auto Revision=TEXT("{commit[:8]}"); }}\n','Qualified source stamp changed')
        with P.lock('registry'):
            capacity(ROOT,PACKAGES);PACKAGES.mkdir(exist_ok=True);slot.mkdir()
        out={'status':'RUNNING','source':commit,'driver_source':driver_sha,'driver_only_delta':delta,'project':str(work),'package':str(slot),'private_only':True,'publication_authority':False,'normal_pointers_unchanged':False,'saved_journey_authority':False,'copy_sha256':digest(copy/'studio-copy.json'),'editor_route_sha256':digest(route),'coverage_sha256':digest(coverage),'visual_review_sha256':digest(approval),'required_sources':required,'ground_profile':ground_profile,'local_preview_profile':Local.PROFILE,'cook_roots':roots,'cc0_input_proof':cc0_proof,'initial_capacity':initial}
        P.write(result,out)
        try:
            build=P.UE/'Engine/Build/BatchFiles';project=work/'UnwrittenLands.uproject';stage=slot/'Stage'
            ec,sec=monitored(P,[build/'Build.bat','UnwrittenLands','Win64','Development',f'-Project={project}','-MaxParallelActions=2','-NoHotReloadFromIDE'],slot/'NativeGameBuild.log',2700)
            out.update(game_build_exit=ec,game_build_seconds=sec);P.write(result,out);require(ec==0 and 'Result: Succeeded' in (slot/'NativeGameBuild.log').read_text(errors='replace'),'Actual Development target failed')
            package_list=slot/'StudioCookRoots.txt';never_list=slot/'StudioNeverCookFolders.txt'
            package_list.write_text('\n'.join(roots)+'\n',encoding='ascii');never_list.write_text('\n'.join(Local.UNAPPROVED_DIRS)+'\n',encoding='ascii')
            out.update(cook_roots_sha256=digest(package_list),never_cook_folders_sha256=digest(never_list));P.write(result,out)
            player_window();ec,sec=monitored(P,[build/'RunUAT.bat','BuildCookRun',f'-project={project}','-noP4','-unattended','-platform=Win64','-clientconfig=Development','-skipbuildeditor','-skipbuild','-cook','-map=/Game/UnwrittenLands/Worlds/Maps/L_Windward+/Game/ThirdPerson/Lvl_ThirdPerson',f'-AdditionalCookerOptions=-PackageListFile={package_list} -NeverCookListFile={never_list}','-stage','-pak',f'-stagingdirectory={stage}','-utf8output','-nocompileuat','-UbtArgs=-MaxParallelActions=2'],slot/'CookStage.log',5400)
            out.update(cook_exit=ec,cook_seconds=sec);P.write(result,out)
            cook=(slot/'CookStage.log').read_text(errors='replace')
            require(ec==0 and 'PackageListFile=' in cook and 'NeverCookListFile=' in cook and not re.search(r'Failed to compile Material .*Default Material will be used in game|Cooking a material resource .*doesn.t have a valid ShaderMap|maximum ps_5_0 sampler register index',cook),'Actual private cook failed or invalid material shader')
            exe=S.regular(stage,stage/'Windows/UnwrittenLands/Binaries/Win64/UnwrittenLands.exe')
            manifest=Retention.manifest(stage);P.write(slot/'stage-files.json',manifest)
            profile=ROOT/'Tests'/f'WayfinderTest-Studio-Package-{commit[:8]}-{tag}'
            require(not profile.exists(),'Fresh actual packaged diagnostic profile required');profile.mkdir();Local.seed_settings(profile,'Windows',1280,720)
            log=slot/'PackagedGame.log'
            ec,sec=monitored(P,[exe,'/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode','-unattended','-RenderOffscreen','-WaymarkTest','-WildwoodStudioProject',Local.FLAG,'-WildwoodStudioReview','-WildwoodStudioCookProof','-WildwoodStudioCurtainReview','-StudioGroundLifeWitness','-StudioGroundFootprintWitness','-SaveToUserDir',f'-UserDir={profile}','-ForceRes','-ResX=1280','-ResY=720','-Windowed','-NoSplash','-NoSound',f'-ABSLOG={log}'],slot/'PackagedGame.process.log',900)
            proof=inspect(log,profile,commit,editor_stamp,ec,ground_profile=='height_blend',curtain_review=True,production=True,spatial_layers=True,geology_layers=True)
            native_text=log.read_text(errors='replace')
            proof['cooked_palette']=cooked_palette(native_text,required,ground_profile)
            proof['local_preview_runtime']=Local.inspect_runtime(native_text,('ArrivalSettled','ReentrySettled'),2)
            from CC0ProductionEvidence import inspect as inspect_cc0
            from WindBatchEvidence import inspect as inspect_wind
            proof['actual_cc0_production']=inspect_cc0(native_text,('ArrivalCold','ArrivalSettled','ReentryCold','ReentrySettled'),2)
            proof['actual_shared_wind']=inspect_wind(native_text,('ArrivalCold','ArrivalSettled','ReentryCold','ReentrySettled'),2)
            proof['native_ecology']=inspect_ecology(native_text)
            from StudioLifeEvidence import inspect as inspect_life
            try:
                observed=inspect_life(native_text)
                proof['ground_life']={'status':'MEASURED_ACTUAL_GROUND_LIFE' if observed['all_categories_qualified'] else 'PARTIAL_ACTUAL_GROUND_LIFE',**observed}
            except ValueError as exc:proof['ground_life']={'status':'NOT_QUALIFIED','reason':str(exc)}
            proof.update(runtime='packaged_development',status='LOCAL_PACKAGED_ROUTE_PASS_PENDING_VISUAL_REVIEW',package_built=True)
            require(proof['terrain_digest']==editor['terrain_digest'],'Cooked world identity differs from editor proof')
            require(Retention.manifest(stage)==manifest,'Private packaged stage changed during smoke')
            out.update(packaged_game_exit=ec,packaged_game_seconds=sec,package_built=True,package_native_proof=proof,manifest_sha256=digest(slot/'stage-files.json'),exe=str(exe),exe_sha256=digest(exe),normal_pointers_unchanged=all(digest(ROOT/n)==h for n,h in normal_pointers.items()))
            require(out['normal_pointers_unchanged'],'Ordinary release pointer changed')
            with P.lock('registry'):out['final_capacity']=capacity(ROOT,PACKAGES,own=slot)
            out.update(status='LOCAL_PRIVATE_PACKAGE_PASS_PENDING_VISUAL_REVIEW');P.write(result,out);P.write(slot/'receipt.json',out)
        except BaseException as exc:
            out.update(status='FAIL',error=str(exc));P.write(result,out);raise
    return out

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--sha',required=True);p.add_argument('--attempt',required=True);p.add_argument('--copy-root',required=True,type=Path)
    p.add_argument('--editor-route',required=True,type=Path);p.add_argument('--editor-coverage',required=True,type=Path);p.add_argument('--visual-approval',required=True,type=Path)
    p.add_argument('--owner-private-studio-package-reviewed',required=True,action='store_true')
    a=p.parse_args();require(identity(a.sha) and attempt_id(a.attempt),'Exact candidate identity required')
    print(json.dumps(package(a.sha,a.attempt,a.copy_root,a.editor_route,a.editor_coverage,a.visual_approval),indent=2))
if __name__=='__main__':main()
