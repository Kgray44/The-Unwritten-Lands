"""Read-only validate actual native + optical + asset graph receipts; optionally
emit a private A-only trial admission in a new Evidence directory. No runtime
transfer/launch, no user profile, no package or release authority."""
import argparse,hashlib,json,math
from pathlib import Path
def req(ok,msg):
    if not ok:raise ValueError(msg)
def sha(p,kind='sha256'):
    with p.open('rb') as f:return hashlib.file_digest(f,kind).hexdigest()
def read_exact(p,digest):
    req(p.is_file() and p.resolve()==p and sha(p)==digest,'exact immutable receipt: '+str(p))
    return json.loads(p.read_bytes())
def qualify(native,review):
    req(native['status']=='ACTUAL_FOUR_SHRUB_VARIANTS_RASTER_PENDING_OPTICAL_REVIEW' and set(native['variants'])==set('0123') and not native['optical_motion'],'actual prior native route')
    a=native['variants']['0'];v=review['variants']['0']
    req(review['actual_terminal_sha256'] and review['all48_rasters_hash_verified'] and review['all_native_sampler_owner_held'] and not review['whole_roster_root_optical_qualified'] and not review['release_eligible'],'independent exact review')
    req(v['native_target']==a['target'] and a['target']['variant']=='0' and a['target']['mesh'].endswith('/SM_shrub_03_a.SM_shrub_03_a') and a['target']['material'].endswith('/M_shrub_03_RootWind.M_shrub_03_RootWind') and a['target']['basal_support']=='6' and a['target']['ring_support']=='8' and a['target']['no_collision_nav']=='1' and v['physical_support_proven'] and not v['raw_source_points_basal_root_optically_visible'] and v['lower_stem_optically_stationary_under_breeze'],'actual variant A root/stem and mesh proof')
    req(all(not review['variants'][str(i)]['lower_stem_optically_stationary_under_breeze'] for i in (1,2,3)),'no blanket B/C/D admission')
    for phase in ('BreezeA','BreezeB'):
        g=v['groups']['CalmA->'+phase];f=g['features']
        req(len(g['control_p90'])==3 and max(g['control_p90'])<=.25,'actual stable ground control')
        low={x['sample']:x for x in f['lower_visible_stem']};upper={x['sample']:x for x in f['upper_leaf']};lower={x['sample']:x for x in f['lower_leaf']}
        req(set(low)==set(upper)==set(lower)=={0,1,2},'three independently matched samples per repeated breeze')
        for i in range(3):
            req(low[i]['independent_points']>=2 and low[i]['p90_magnitude_px']<=1.5 and upper[i]['p90_magnitude_px']>=10 and lower[i]['p90_magnitude_px']>=5 and math.dist(upper[i]['median_vector_px'],lower[i]['median_vector_px'])>=3,'actual differential leaves vs fixed lower stem')
    c=v['groups']['CalmA->CalmB']
    req(len(c['control_p90'])==3 and max(c['control_p90'])<=.25 and all(len(c['features'][k])==3 and max(x['p90_magnitude_px'] for x in c['features'][k])<=.25 for k in ('lower_visible_stem','upper_leaf','lower_leaf')),'actual repeated calm recovery')
    return a,v
def main():
    p=argparse.ArgumentParser()
    for name in ('native','review','transfer','project','output'):p.add_argument('--'+name,type=Path,required=True)
    for name in ('native-sha256','review-sha256','transfer-sha256'):p.add_argument('--'+name,required=True)
    p.add_argument('--write-reviewed-variant-a-only',action='store_true')
    a=p.parse_args();root=Path(r'D:\UnwrittenLands');e=root/'Evidence'
    req(all(x.resolve()==x and x.is_relative_to(e) for x in (a.native,a.review,a.transfer,a.output)) and not a.output.exists() and a.project.resolve()==a.project and a.project.is_relative_to(root/'WildwoodStudioRuntime'),'private D-only admission roots')
    native=read_exact(a.native,a.native_sha256);review=read_exact(a.review,a.review_sha256);transfer=read_exact(a.transfer,a.transfer_sha256)
    req(review['actual_terminal_sha256']==a.native_sha256 and native['transfer_sha256']==a.transfer_sha256 and transfer['status']=='ACTUAL_PRIVATE_SHRUB03_ADDITIVE_TRANSFER_VERIFIED','cross-bound actual evidence')
    n,v=qualify(native,review)
    req(sha(Path(v['raw_match_file']))==v['raw_match_sha256'] and sha(Path(review['contact']))==review['actual_contact_sha256'],'immutable independent optical details')
    for key,x in native['variants'].items():
        req(native['attempts'][key]['exit']==0 and sha(Path(native['attempts'][key]['log']))==native['attempts'][key]['log_sha256'] and len(x['images'])==12,'actual prior native exit/log')
        for im in x['images']:req(sha(Path(im['file']))==im['sha256'],'actual raster identity')
    req(len(transfer['files'])==11 and len({x['package'] for x in transfer['files']})==11 and transfer['project']==str(a.project),'exact original private graph')
    for row in transfer['files']:
        path=a.project/row['package'];req(path.resolve()==path and path.is_relative_to(a.project/'Content') and path.stat().st_size==row['bytes'] and sha(path)==row['sha256'],'exact transferred package')
    approval=dict(status='REVIEWED_PRIVATE_SHRUB_A_POPULATION_TRIAL_ONLY',variant=0,variant_mask=1,source=native['source'],source_dll_sha256=native['dll_sha256'],asset_transfer_sha256=a.transfer_sha256,native_receipt_sha256=a.native_sha256,optical_review_sha256=a.review_sha256,native_receipt_sha1=sha(a.native,'sha1'),optical_review_sha1=sha(a.review,'sha1'),actual_mesh=n['target']['mesh'],actual_material=n['target']['material'],physical_root_support=True,visible_lower_stem_stationary=True,differential_leaf_motion=True,buried_root_optically_visible=False,held_variants=[1,2,3],exact_native_pose=True,runtime_population_qualified=False,publication_authority=False,default_enable=False,release_eligible=False)
    if not a.write_reviewed_variant_a_only:
        print(json.dumps(dict(approval,action='READ_ONLY_PLAN_NO_FILES_WRITTEN'),indent=2));return
    a.output.mkdir()
    rec=a.output/'StudioShrubPopulationReceipt.json';rec.write_text(json.dumps(approval,indent=2)+'\n',encoding='utf-8')
    header=a.output/'StudioShrubPopulationPrivate.h'
    header.write_text('#pragma once\nnamespace ShrubPopulationPrivate {\ninline constexpr unsigned Variant=0;\n'+''.join('inline constexpr TCHAR '+key+'[]=TEXT("'+value+'");\n' for key,value in [('PopulationReceiptSHA1',sha(rec,'sha1')),('NativeReceiptSHA1',sha(a.native,'sha1')),('OpticalReviewSHA1',sha(a.review,'sha1'))])+''.join('inline constexpr char '+key+'[]="'+value+'";\n' for key,value in [('NativeReceiptSHA256',a.native_sha256),('OpticalReviewSHA256',a.review_sha256)])+'}\n',encoding='utf-8')
    print(json.dumps(dict(receipt=str(rec),receipt_sha256=sha(rec),header=str(header),header_sha256=sha(header),scope='private future native trial only'),indent=2))
if __name__=='__main__':main()
