"""Narrow source retry after actual scenic compiler rejection; retain exact ground author output."""
from __future__ import annotations
import argparse,json,os,re,shutil
from pathlib import Path,PurePosixPath
import StudioProject as S
from StudioRepairCopy import exact_bytes,write_known,sha,verify_assets
from StudioNative import foreign_native
ORIGIN='5289585ea13dda83181c92876362dd8b35e5a473'
BASE='06b7c91df1d9f15a1657d67ccf7ee620b22e04bf'
PRIOR='scenic-ref'
EXPECTED={'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp','Source/UnwrittenLands/UI/WayfinderStudioReview.cpp','Tools/StudioScenicRepairCopy.py'}
def require(ok,why):
    if not ok:raise RuntimeError(why)
def repair(commit,attempt):
    require(S.git('rev-parse','HEAD').strip()==commit and not S.git('status','--porcelain') and bool(re.fullmatch('[a-f0-9]{40}',commit)) and bool(re.fullmatch('[a-z0-9-]{1,24}',attempt)),'Exact clean source repair required')
    copy=S.PROJECT_ROOT/ORIGIN[:12];work=copy/'Project';original=S.regular(copy,copy/'studio-copy.json');prior=json.loads(original.read_text());prior_hash=sha(original)
    result=S.ROOT/'Evidence'/f'studio-native-{BASE[:8]}-{PRIOR}-result.json';log=S.ROOT/'Evidence'/f'studio-native-{BASE[:8]}-{PRIOR}-Editor.log';failed=json.loads(result.read_text());text=log.read_text(errors='replace')
    require(prior.get('source')==BASE and failed.get('source')==BASE and failed.get('status')=='FAIL' and type(failed.get('editor_exit')) is int and failed['editor_exit']!=0 and 'game_exit' not in failed and failed.get('copy_receipt_sha256')==prior_hash,'Actual failed compiler receipt mismatch')
    require("error C2248: 'AActor::Role'" in text and 'StudioWorld.cpp(450,59)' in text and 'error C4458: declaration of' in text and 'Result: Failed' in text,'Actual scoped compiler error/terminal result missing')
    require(S.source_identity(BASE,work)==prior['source_tree_sha256'],'Prior native source changed')
    for rel,key in (('UnwrittenLands.uproject','project_sha256'),('Config/DefaultEngine.ini','private_renderer_sha256')):require(sha(S.regular(work,work/rel))==prior[key],'Private project or renderer changed')
    author=prior['repair']['ground_author'];require(sha(S.regular(S.ROOT,Path(author['receipt'])))==author['receipt_sha256'] and len(author['verified_packages'])==2,'Exact additive author receipt changed')
    for row in author['verified_packages']:
        p=S.regular(work,work/row['relative_path']);require(p.stat().st_size==row['bytes'] and sha(p)==row['sha256'],'Verified additive ground output changed')
    rows=[line.split('\t',1) for line in S.git('diff','--name-status',BASE,commit).splitlines()];changed={name for _,name in rows}
    require(changed==EXPECTED and all(mode in ('M','A') for mode,name in rows),'Unexpected narrow repair scope')
    require(shutil.disk_usage(S.ROOT).free>=S.FLOOR,'D reserve')
    verified=verify_assets(work,prior);history=copy/'source-repair-history'/(BASE[:12]+'--'+commit[:12]);history.mkdir(parents=True)
    old_receipt=original.read_bytes();exact_bytes(history/'studio-copy.before.json',old_receipt);exact_bytes(history/'failed-native-result.json',result.read_bytes());exact_bytes(history/'failed-native.log',log.read_bytes())
    stamp=S.regular(work,work/'Intermediate/GenesisBuild.h');old_stamp=stamp.read_bytes();require(old_stamp==f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {PRIOR}"); inline constexpr auto Revision=TEXT("{BASE[:8]}"); }}\n'.encode('ascii'),'Prior exact native stamp changed');exact_bytes(history/'GenesisBuild.before.h',old_stamp)
    operations=[]
    for mode,name in rows:
        target=S.regular(work,work.joinpath(*PurePosixPath(name).parts),present=mode=='M');before=S.git('show',BASE+':'+name,raw=True) if mode=='M' else None
        require((mode=='M' and target.read_bytes()==before) or (mode=='A' and not target.exists()),'Prior input changed: '+name)
        after=S.git('show',commit+':'+name,raw=True);operations.append((target,before,after))
        if before is not None:exact_bytes(history/'before'/name,before)
    for target,before,after in operations:write_known(target,after,before)
    write_known(stamp,f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {attempt}"); inline constexpr auto Revision=TEXT("{commit[:8]}"); }}\n'.encode('ascii'),old_stamp)
    current={**prior,'source':commit,'source_tree_sha256':S.source_identity(commit,work),'repair':{'origin_source':ORIGIN,'previous_source':BASE,'previous_copy_receipt_sha256':prior_hash,'failed_native_receipt_sha256':sha(result),'failed_native_log_sha256':sha(log),'changed_paths':sorted(changed),'verified_assets':verified,'ground_author':author}}
    data=json.dumps(current,indent=2,sort_keys=True).encode('utf8');write_known(original,data,old_receipt);exact_bytes(history/'studio-copy.after.json',data);return current

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--sha',required=True);p.add_argument('--attempt',required=True);p.add_argument('--owner-exact-repair-reviewed',required=True,action='store_true');a=p.parse_args();os.environ['UNWRITTEN_D_BUILD']='1';import Package as P
    with P.lock('worker'):
        require(not P.playing() and not foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),'Existing owner/native/queue active')
        print(json.dumps(repair(a.sha,a.attempt),indent=2))
if __name__=='__main__':main()
