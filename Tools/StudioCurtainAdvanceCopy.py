"""Advance exact Studio comparison copy to new streaming/ground growth source.

Prior reference and layered routes both actually passed, same terrain/source.
The layered material is selected for the next visual iteration, not final art
acceptance. Preserve both actual evidence sets and original licensed bytes.
"""
from __future__ import annotations
import argparse,json,os,re,shutil
from pathlib import Path,PurePosixPath
import StudioProject as S
from StudioRepairCopy import exact_bytes,write_known,sha,verify_assets
from StudioNative import foreign_native
ORIGIN='5289585ea13dda83181c92876362dd8b35e5a473'
BASE='7f36d9ff9df1cbffb9ed6f156e1619602af09fbb'
PRIOR='scenic-ref2'
RECEIPTS={PRIOR:'e7089506fea8056d2cd5f0dc60ba422e2c42976ec9a91cfeba267c8f7d81d51f','scenic-layered':'41dd2ea6c1ddcefc5cf38ccb505992360f019b6eda6a30345e262c1a73f8797c'}
EXPECTED_NATIVE={'Source/UnwrittenLands/Keybinds.cpp','Source/UnwrittenLands/UI/WayfinderHUD.cpp','Source/UnwrittenLands/UI/WayfinderHUD.h','Source/UnwrittenLands/UI/WayfinderStudioCurtain.cpp','Source/UnwrittenLands/UI/WayfinderStudioReview.cpp','Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp','Source/UnwrittenLands/WildwoodStudio/ForestArtNative.h','Source/UnwrittenLands/WildwoodStudio/ForestArt.h','Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp','Source/UnwrittenLands/WildwoodStudio/StudioArrivalPlan.h'}
EXPECTED_TOOLS={'Tools/StudioNative.py','Tools/StudioCurtainAdvanceCopy.py'}
def require(ok,why):
    if not ok:raise RuntimeError(why)
def advance(commit,attempt):
    require(S.git('rev-parse','HEAD').strip()==commit and not S.git('status','--porcelain') and bool(re.fullmatch('[a-f0-9]{40}',commit)) and bool(re.fullmatch('[a-z0-9-]{1,24}',attempt)),'Exact clean source advance required')
    copy=S.PROJECT_ROOT/ORIGIN[:12];work=copy/'Project';original=S.regular(copy,copy/'studio-copy.json');prior=json.loads(original.read_text());prior_hash=sha(original)
    require(prior.get('source')==BASE and S.source_identity(BASE,work)==prior['source_tree_sha256'],'Prior native source changed')
    for rel,key in (('UnwrittenLands.uproject','project_sha256'),('Config/DefaultEngine.ini','private_renderer_sha256')):require(sha(S.regular(work,work/rel))==prior[key],'Private project or renderer changed')
    author=prior['repair']['ground_author'];require(sha(S.regular(S.ROOT,Path(author['receipt'])))==author['receipt_sha256'] and len(author['verified_packages'])==2,'Exact additive ground author proof changed')
    for row in author['verified_packages']:
        p=S.regular(work,work/row['relative_path']);require(p.stat().st_size==row['bytes'] and sha(p)==row['sha256'],'Verified authored ground package changed')
    evidence={}
    for tag,expected in RECEIPTS.items():
        result=S.ROOT/'Evidence'/f'studio-native-{BASE[:8]}-{tag}-result.json';log=S.ROOT/'Evidence'/f'studio-native-{BASE[:8]}-{tag}-Game.log';q=json.loads(result.read_text())
        require(sha(result)==expected and q.get('source')==BASE and q.get('status')=='LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW' and q.get('editor_exit')==q.get('game_exit')==0 and q.get('copy_receipt_sha256')==prior_hash and q.get('terrain_digest')=='19500586','Actual comparison route identity mismatch')
        require(q.get('ground_profile')==('height_blend' if tag=='scenic-layered' else 'exact_reference'),'Actual ground comparison mode mismatch')
        for row in q['images'].values():require(sha(S.regular(S.ROOT,Path(row['file'])))==row['sha256'],'Actual prior comparison screenshot changed')
        require('STUDIO_REVIEW_LOCAL PASS' in log.read_text(errors='replace'),'Actual prior route terminal missing')
        evidence[tag]=(result,log,q)
    require(evidence[PRIOR][2]['editor_dll_sha256']==evidence['scenic-layered'][2]['editor_dll_sha256'],'Prior native A/B DLL differs')
    rows=[line.split('\t',1) for line in S.git('diff','--name-status',BASE,commit).splitlines()];changed={name for _,name in rows}
    require({n for n in changed if n.startswith('Source/')}==EXPECTED_NATIVE and {n for n in changed if n.startswith('Tools/')}==EXPECTED_TOOLS,'Exact reviewed native/tools advance scope changed')
    for mode,name in rows:require(mode in ('M','A') and (name in EXPECTED_NATIVE|EXPECTED_TOOLS or name.startswith(('Tests/WildwoodStudio/','Tests/Verdant/Studio/','docs/returns/wildwood-studio-'))),'Unexpected source change: '+name)
    require(shutil.disk_usage(S.ROOT).free>=S.FLOOR,'D reserve')
    verified=verify_assets(work,prior);history=copy/'source-repair-history'/(BASE[:12]+'--'+commit[:12]);history.mkdir(parents=True)
    old_receipt=original.read_bytes();exact_bytes(history/'studio-copy.before.json',old_receipt)
    for tag,(result,log,q) in evidence.items():
        exact_bytes(history/f'{tag}-prior-native-result.json',result.read_bytes());exact_bytes(history/f'{tag}-prior-native.log',log.read_bytes())
    exact_bytes(history/'prior-visual-status.json',json.dumps({'status':'LAYERED_SELECTED_FOR_FURTHER_VISUAL_WORK','receipts':RECEIPTS,'reason':'Actual layered floor improved; more dense ground cover and entrance streaming needed; not release acceptance.'},indent=2).encode())
    stamp=S.regular(work,work/'Intermediate/GenesisBuild.h');old_stamp=stamp.read_bytes();require(old_stamp==f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {PRIOR}"); inline constexpr auto Revision=TEXT("{BASE[:8]}"); }}\n'.encode('ascii'),'Prior exact native stamp changed');exact_bytes(history/'GenesisBuild.before.h',old_stamp)
    operations=[]
    for mode,name in rows:
        target=S.regular(work,work.joinpath(*PurePosixPath(name).parts),present=mode=='M');before=S.git('show',BASE+':'+name,raw=True) if mode=='M' else None
        require((mode=='M' and target.read_bytes()==before) or (mode=='A' and not target.exists()),'Prior input changed: '+name)
        after=S.git('show',commit+':'+name,raw=True);operations.append((target,before,after))
        if before is not None:exact_bytes(history/'before'/name,before)
    for target,before,after in operations:write_known(target,after,before)
    write_known(stamp,f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {attempt}"); inline constexpr auto Revision=TEXT("{commit[:8]}"); }}\n'.encode('ascii'),old_stamp)
    current={**prior,'source':commit,'source_tree_sha256':S.source_identity(commit,work),'repair':{'origin_source':ORIGIN,'previous_source':BASE,'previous_copy_receipt_sha256':prior_hash,'prior_comparison_receipts':RECEIPTS,'prior_visual_status':'LAYERED_SELECTED_FOR_FURTHER_VISUAL_WORK','changed_paths':sorted(changed),'verified_assets':verified,'ground_author':author}}
    data=json.dumps(current,indent=2,sort_keys=True).encode('utf8');write_known(original,data,old_receipt);exact_bytes(history/'studio-copy.after.json',data);return current

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--sha',required=True);p.add_argument('--attempt',required=True);p.add_argument('--owner-exact-visual-advance-reviewed',required=True,action='store_true');a=p.parse_args();os.environ['UNWRITTEN_D_BUILD']='1';import Package as P
    with P.lock('worker'):
        require(not P.playing() and not foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),'Existing owner/native/queue active')
        print(json.dumps(advance(a.sha,a.attempt),indent=2))
if __name__=='__main__':main()
