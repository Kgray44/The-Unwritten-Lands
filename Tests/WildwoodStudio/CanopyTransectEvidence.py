"""Verify native same-DLL continuous canopy transect; no process launch or acceptance from screenshots alone."""
import hashlib,json,math,re,argparse
from pathlib import Path

def require(ok,why):
    if not ok:raise ValueError(why)
def fields(line):return dict(re.findall(r'(\w+)=([^\s]+)',line))
def nums(s):return tuple(map(float,s.split(',')))
def distance(a,b):return math.dist(nums(a),nums(b))
def inspect(raw,trial):
    result={};shots={};lights={};residents={};tiles={};cross=[];plan=None;initial=None;candidate_count=None;preflight=[];rejected=[];capture_holds={}
    for line in raw.splitlines():
        if 'STUDIO_CANOPY_TRANSECT_' in line or 'STUDIO_CANOPY_TRANSECT PASS' in line:
            row=fields(line)
            if 'STUDIO_CANOPY_TRANSECT_CANDIDATES ' in line:
                require(candidate_count is None and initial is None,'Duplicate candidate roster');candidate_count=int(row['count']);require(1<=candidate_count<=12,'Unbounded candidate roster')
            elif 'STUDIO_CANOPY_TRANSECT_PREFLIGHT ' in line:
                require(initial is None and plan is None and candidate_count is not None and int(row['candidate'])==len(preflight) and len(preflight)<candidate_count,'Unexpected post-commit or out-of-order preflight');preflight.append(row)
            elif 'STUDIO_CANOPY_TRANSECT_REJECT ' in line:
                require(initial is None and plan is None and preflight and len(rejected)==len(preflight)-1 and int(row['candidate'])==len(rejected) and row['relocated'] in ('0','1') and row.get('reason'),'Unexplained/post-commit rejection');rejected.append(row)
            elif 'STUDIO_CANOPY_TRANSECT_PLAN ' in line:
                require(plan is None and preflight and len(rejected)==len(preflight)-1,'Missing actual accepted planned candidate');plan=row
            elif 'STUDIO_CANOPY_TRANSECT_INITIAL ' in line:require(initial is None,'Duplicate initial seat');initial=row
            elif 'STUDIO_CANOPY_TRANSECT_SHOT ' in line:
                i=int(row['sample']);require(initial is not None and i not in shots,'Pre-commit or duplicate capture');shots[i]=row
            elif 'STUDIO_CANOPY_TRANSECT_CAPTURE_HOLD ' in line:
                i=int(row['sample']);require(initial is not None and i in shots and i not in capture_holds and int(row['fresh_stable_frames'])>=3 and 0<=float(row['drift_m'])<=.08+1.e-6 and row['suppressed']=='1' and row['actual_owner']=='1','Missing actual settled stationary capture owner witness');capture_holds[i]=row
            elif 'STUDIO_CANOPY_TRANSECT_LIGHT ' in line:
                i=int(row['sample']);require(initial is not None and i not in lights,'Pre-commit or duplicate lighting');lights[i]=row
            elif 'STUDIO_CANOPY_TRANSECT_RESIDENT ' in line:
                i=int(row['sample']);require(initial is not None and i not in residents,'Pre-commit or duplicate resident');residents[i]=row
            elif 'STUDIO_CANOPY_TRANSECT_TILE ' in line:
                require(initial is not None,'Pre-commit station tile');i=int(row['sample']);b=tiles.setdefault(i,{});require(row['tile'] not in b,'Duplicate signed tile');b[row['tile']]=row
            elif 'STUDIO_CANOPY_TRANSECT_CROSS ' in line:require(initial is not None,'Pre-commit crossing');cross.append(row)
            elif 'STUDIO_CANOPY_TRANSECT PASS' in line:require(not result,'Duplicate terminal');result=row
    require(plan and initial and result,'Missing plan, one initial seat, or terminal')
    require(candidate_count and preflight and len(rejected)==len(preflight)-1,'Incomplete actual candidate admission sequence')
    chosen=len(preflight)-1;relocations=1+sum(int(r['relocated']) for r in rejected)
    require(initial['trial']==str(int(trial)) and int(initial['candidate'])==int(result['candidate'])==chosen and int(initial['preflight_attempts'])==len(preflight) and int(initial['diagnostic_relocations'])==int(result['diagnostic_relocations'])==relocations and initial['committed_start']=='1' and initial['post_commit_relocations']==result['post_commit_relocations']=='0','Wrong actual preflight/commit relocation authority')
    require(int(initial['actual_capsule_samples'])>=128 and float(initial['required_cm'])>=3200.,'Full 32m actual dry capsule corridor not witnessed')
    require(plan['origin']==preflight[-1]['origin'] and plan['direction']==preflight[-1]['direction'],'Committed route differs from admitted candidate')
    require(float(plan['dense'])<=.30 and float(plan['field'])>=.72 and int(plan['intermediate'])>=3,'No genuine planned gradient')
    require(result['stations']=='5' and int(result['continuous_frames'])>=25 and int(result['movement_owner_events'])>=25 and float(result['max_owner_sim_seconds'])>=0 and float(result['max_owner_move_m'])>=0 and float(result['walked_m'])>=30 and result['release']=='0','Insufficient uninterrupted walk proof')
    require(len(cross)==int(result['boundaries']) and len(cross)>=1,'Missing crossing evidence')
    require(set(shots)==set(lights)==set(residents)==set(tiles)==set(capture_holds)==set(range(5)),'Missing station evidence')
    for i in range(5):
        s,r=shots[i],residents[i];require(abs(float(s['progress_m'])-8*i)<=1.15 and float(s['cross_m'])<=.6 and s['grounded']=='1' and int(s['actual_input'])==int(i>0),'Incorrect continuous station')
        require(int(r['signed_near'])==int(r['signed_far'])==len(tiles[i])==9 and r['actual_registered']=='1','Missing signed resident tile')
        require(len(nums(lights[i]['values']))==11,'Missing actual lighting owner values')
        if i:require(float(s['walked_m'])>float(shots[i-1]['walked_m']) and int(capture_holds[i]['owner_events'])>int(capture_holds[i-1]['owner_events']),'No increasing actual movement owner travel')
    require(int(result['movement_owner_events'])>=int(capture_holds[4]['owner_events']),'Invalid final owner event count')
    return dict(plan=plan,shots=shots,lights=lights,residents=residents,tiles=tiles,cross=cross,result=result,initial=initial,candidate_count=candidate_count,preflight=preflight,rejections=rejected,capture_holds=capture_holds)

def compare(a,b):
    require(a['plan']==b['plan'] and a['initial']['candidate']==b['initial']['candidate'] and a['preflight']==b['preflight'],'Different planned geography, crown gradient or committed candidate')
    for i in range(5):
        av,bv=a['shots'][i],b['shots'][i];ar,br=a['residents'][i],b['residents'][i]
        require(distance(av['eye'],bv['eye'])<=35 and distance(av['rot'],bv['rot'])<=.15 and abs(float(av['fov'])-float(bv['fov']))<=.03,'Unmatched actual camera')
        require(abs(float(av['light'])-float(bv['light']))<=1.e-6 and distance(ar['xy'],br['xy'])<=.35,'Unmatched planned shelter or station')
        require(distance(a['lights'][i]['values'],b['lights'][i]['values'])<=.01,'Unmatched actual light/weather')
        require(set(a['tiles'][i])==set(b['tiles'][i]),'Different signed tile residency')
        for k,at in a['tiles'][i].items():
            bt=b['tiles'][i][k];require(all(at[f]==bt[f] for f in ('far_ids','far_pose','far_items')),'Changed physical canopy scaffold')
    return {'status':'ACTUAL_CONTINUOUS_MATCHED_TRANSECT_VISUAL_REVIEW_REQUIRED','baseline':a,'trial':b,'optical_cover_claim':False,'release_eligible':False,'movement_note':'Crossing residency and screenshot visuals must be independently reviewed; counts alone do not prove no pop.'}

def image_manifest(path):
    result={}
    for i in range(5):
        p=path/f'StudioCanopyTransect{i}.png';raw=p.read_bytes();require(raw[:8]==b'\x89PNG\r\n\x1a\n','Missing PNG evidence');result[str(i)]={'sha256':hashlib.sha256(raw).hexdigest(),'dimensions':list(__import__('struct').unpack('>II',raw[16:24]))}
    return result

def main():
    p=argparse.ArgumentParser();p.add_argument('--baseline-log',type=Path,required=True);p.add_argument('--trial-log',type=Path,required=True);p.add_argument('--baseline-images',type=Path,required=True);p.add_argument('--trial-images',type=Path,required=True);p.add_argument('--exact-same-dll-sha256',required=True);p.add_argument('--output',type=Path,required=True);ns=p.parse_args()
    require(re.fullmatch('[0-9a-fA-F]{64}',ns.exact_same_dll_sha256),'Missing driver-pinned shared DLL SHA; driver independently owns provenance')
    result=compare(inspect(ns.baseline_log.read_text(errors='replace'),False),inspect(ns.trial_log.read_text(errors='replace'),True));a=image_manifest(ns.baseline_images);b=image_manifest(ns.trial_images);require(all(a[k]['dimensions']==b[k]['dimensions'] for k in a),'Different image dimensions')
    result.update(shared_dll_driver_pin=ns.exact_same_dll_sha256,baseline_images=a,trial_images=b);require(not ns.output.exists(),'Do not overwrite receipts');ns.output.write_text(json.dumps(result,indent=2),encoding='utf-8')
if __name__=='__main__':main()
