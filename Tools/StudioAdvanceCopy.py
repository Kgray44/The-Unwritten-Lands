"""Advance the dedicated rejected-visual Studio runtime without recopying licensed content.

The actual prior route passed technically, but its cold square canopies, color
bands and barren camera view were visually rejected. Preserve prior receipt,
logs, exact screenshots and source bytes. The new candidate is only admitted
with the exact reviewed text paths and actual additive ground-author receipt;
no existing reference project, normal source, package or user data changes.
"""
from __future__ import annotations
import argparse,hashlib,json,os,re,shutil
from pathlib import Path,PurePosixPath
import StudioProject as S
from StudioRepairCopy import exact_bytes,write_known,sha,verify_assets
from StudioNative import foreign_native
ORIGIN='5289585ea13dda83181c92876362dd8b35e5a473'
BASE='b72fcc5495ed396ba2b66d53f494105a85ee4796'
PRIOR='retry3'
PRIOR_RESULT_SHA='99872960266d999bafd6e8e2bc94dc267f58a82ea48e69ba488f660ea05f4584'
EXPECTED_NATIVE={
 'Source/UnwrittenLands/Horizon.cpp','Source/UnwrittenLands/Horizon.h',
 'Source/UnwrittenLands/UI/WayfinderHUD.cpp','Source/UnwrittenLands/UI/WayfinderHUD.h',
 'Source/UnwrittenLands/UI/WayfinderReview.cpp','Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp','Source/UnwrittenLands/UI/WayfinderStudioReview.cpp',
 'Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp','Source/UnwrittenLands/WildwoodStudio/ForestArtNative.h',
 'Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h','Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveMesh.h',
 'Source/UnwrittenLands/WildwoodStudio/StudioArrivalPlan.h','Source/UnwrittenLands/WildwoodStudio/StudioTerrain.h','Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp','Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp','Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.h','Source/UnwrittenLands/WildwoodStudio/StudioGroundTextureWitness.h',
}
EXPECTED_TOOLS={'Tools/StudioNative.py','Tools/StudioPackage.py','Tools/PlayStudioPackage.ps1','Tools/StudioAdvanceCopy.py'}

def require(ok,why):
    if not ok:raise RuntimeError(why)

def exact_ground_receipt(path,copy,prior_hash):
    proof=json.loads(S.regular(S.ROOT,path).read_text(encoding='utf-8-sig'))
    require(sha(path)=='583650d8b37ec0d7daf357b6beee579e71042c1e586e353c60b8e6445bf13691' and proof.get('author_exit')==proof.get('fresh_exit')==0 and proof.get('native_dependency_count')==15 and proof.get('exact_private_inputs_unchanged') is True,'Actual exact authored/fresh receipt pin mismatch')
    require(proof.get('status')=='FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER' and proof.get('source')==BASE and proof.get('copy_receipt_sha256')==prior_hash and proof.get('runtime_trial_flag')=='-WildwoodStudioGroundTrial','Ground author/fresh receipt not exact prior dedicated source')
    rows=proof.get('authored_packages');require(isinstance(rows,list) and len(rows)==2,'Exact two additive Studio ground packages required')
    expected={'Content/Foundry/StudioTerrain/M_WildwoodStudioGround.uasset','Content/Foundry/StudioTerrain/MI_WildwoodStudioGround.uasset'}
    observed=set();verified=[]
    for row in rows:
        rel=row.get('package')
        require(isinstance(rel,str),'Missing ground package path')
        rel=rel.replace('\\','/')
        require(rel in expected and rel not in observed,'Unexpected ground package path')
        observed.add(rel);asset=S.regular(copy,copy/'Project'/rel)
        require(asset.stat().st_size==row.get('bytes') and sha(asset)==row.get('sha256'),'Verified additive Studio ground package changed')
        verified.append({'relative_path':rel,'bytes':row['bytes'],'sha256':row['sha256']})
    require(observed==expected,'Exact ground package paths incomplete')
    for key in ('author_receipt_sha256','fresh_receipt_sha256'):require(bool(re.fullmatch('[a-f0-9]{64}',str(proof.get(key,'')))),'Ground author/fresh proof hash missing')
    return {'receipt':str(path),'receipt_sha256':sha(path),'source':BASE,'verified_packages':verified,'runtime_trial_flag':proof['runtime_trial_flag']}

def advance(commit,attempt,ground):
    require(S.git('rev-parse','HEAD').strip()==commit and not S.git('status','--porcelain'),'Exact clean source required')
    require(bool(re.fullmatch('[a-f0-9]{40}',commit)) and bool(re.fullmatch('[a-z0-9-]{1,24}',attempt)),'Exact advance identity required')
    copy=S.PROJECT_ROOT/ORIGIN[:12];work=copy/'Project'
    original=S.regular(copy,copy/'studio-copy.json');old=json.loads(original.read_text());old_hash=sha(original)
    result=S.ROOT/'Evidence'/f'studio-native-{BASE[:8]}-{PRIOR}-result.json'
    log=S.ROOT/'Evidence'/f'studio-native-{BASE[:8]}-{PRIOR}-Game.log'
    prior=json.loads(result.read_text());require(sha(result)==PRIOR_RESULT_SHA and prior.get('source')==BASE and prior.get('status')=='LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW' and prior.get('editor_exit')==prior.get('game_exit')==0 and prior.get('copy_receipt_sha256')==old_hash and old.get('source')==BASE and Path(old.get('project',''))==work,'Actual prior technical pass/receipt mismatch')
    require('STUDIO_REVIEW_LOCAL PASS' in log.read_text(errors='replace'),'Prior real menu/walk/reentry absent')
    for row in prior['images'].values():require(sha(S.regular(S.ROOT,Path(row['file'])))==row['sha256'],'Rejected original screenshot changed')
    require(S.source_identity(BASE,work)==old['source_tree_sha256'],'Original source tree changed')
    for rel,field in (('UnwrittenLands.uproject','project_sha256'),('Config/DefaultEngine.ini','private_renderer_sha256')):require(sha(S.regular(work,work/rel))==old[field],'Original project/renderer changed')
    ground_proof=exact_ground_receipt(ground,copy,old_hash) if ground else None
    mode_rows=[line.split('\t',1) for line in S.git('diff','--name-status',BASE,commit).splitlines()]
    changed={name for _,name in mode_rows};require({name for name in changed if name.startswith('Source/')}==EXPECTED_NATIVE and {name for name in changed if name.startswith('Tools/')}==EXPECTED_TOOLS,'Exact reviewed native/tools paths changed')
    for mode,name in mode_rows:require(mode in ('M','A') and (name in EXPECTED_NATIVE|EXPECTED_TOOLS or name.startswith(('Tests/WildwoodStudio/','Tests/Verdant/Studio/','docs/returns/wildwood-studio-','docs/returns/studio-seated-item-'))),'Unexpected non-source path: '+name)
    require(shutil.disk_usage(S.ROOT).free>=S.FLOOR,'D reserve required')
    assets=verify_assets(work,old)
    history=copy/'source-repair-history'/(BASE[:12]+'--'+commit[:12]);history.mkdir(parents=True)
    before=original.read_bytes();exact_bytes(history/'studio-copy.before.json',before)
    exact_bytes(history/'prior-native-result.json',result.read_bytes());exact_bytes(history/'prior-native.log',log.read_bytes())
    exact_bytes(history/'prior-visual-status.json',json.dumps({'status':'REJECTED_VISUAL_REVIEW','route_pass_sha256':PRIOR_RESULT_SHA,'images':prior['images'],'reason':'Cold blocky canopy, unnatural reference ground colors, barren arrival camera.'},indent=2).encode())
    if ground_proof:exact_bytes(history/'ground-author-receipt.json',ground.read_bytes())
    stamp=S.regular(work,work/'Intermediate/GenesisBuild.h');before_stamp=stamp.read_bytes()
    require(before_stamp==f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {PRIOR}"); inline constexpr auto Revision=TEXT("{BASE[:8]}"); }}\n'.encode('ascii'),'Prior qualified runtime build stamp mismatch')
    exact_bytes(history/'GenesisBuild.before.h',before_stamp)
    operations=[]
    for mode,name in mode_rows:
        target=S.regular(work,work.joinpath(*PurePosixPath(name).parts),present=mode=='M');old_bytes=S.git('show',BASE+':'+name,raw=True) if mode=='M' else None
        require((mode=='M' and target.read_bytes()==old_bytes) or (mode=='A' and not target.exists()),'Prior input changed: '+name)
        after=S.git('show',commit+':'+name,raw=True);operations.append((name,target,old_bytes,after))
        if old_bytes is not None:exact_bytes(history/'before'/name,old_bytes)
    for name,target,old_bytes,after in operations:write_known(target,after,old_bytes)
    new_stamp=f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {attempt}"); inline constexpr auto Revision=TEXT("{commit[:8]}"); }}\n'.encode('ascii');write_known(stamp,new_stamp,before_stamp)
    fresh={**old,'source':commit,'source_tree_sha256':S.source_identity(commit,work),'repair':{'origin_source':ORIGIN,'previous_source':BASE,'previous_copy_receipt_sha256':old_hash,'prior_technical_pass_sha256':PRIOR_RESULT_SHA,'prior_visual_status':'REJECTED_VISUAL_REVIEW','changed_paths':sorted(changed),'verified_assets':assets,'ground_author':ground_proof}}
    raw=json.dumps(fresh,indent=2,sort_keys=True).encode('utf8');write_known(original,raw,before);exact_bytes(history/'studio-copy.after.json',raw)
    return fresh

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--sha',required=True);p.add_argument('--attempt',required=True);p.add_argument('--ground-author-receipt',type=Path,required=True);p.add_argument('--owner-visual-repair-reviewed',required=True,action='store_true');a=p.parse_args()
    os.environ['UNWRITTEN_D_BUILD']='1';import Package as P
    with P.lock('worker'):
        require(not P.playing() and not foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),'Existing native/player/queue active; preserve copy')
        print(json.dumps(advance(a.sha,a.attempt,a.ground_author_receipt),indent=2))
if __name__=='__main__':main()
