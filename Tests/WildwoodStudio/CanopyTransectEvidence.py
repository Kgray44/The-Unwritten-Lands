"""Verify native same-DLL continuous canopy transect; no process launch or acceptance from screenshots alone."""
import hashlib,json,math,re,argparse
from pathlib import Path

def require(ok,why):
    if not ok:raise ValueError(why)
def fields(line):return dict(re.findall(r'(\w+)=([^\s]+)',line))
def nums(s):return tuple(map(float,s.split(',')))
def distance(a,b):return math.dist(nums(a),nums(b))
def inspect(raw,trial):
    result={};shots={};lights={};residents={};tiles={};cross=[];plan=None;initial=None
    for line in raw.splitlines():
        if 'STUDIO_CANOPY_TRANSECT_' in line or 'STUDIO_CANOPY_TRANSECT PASS' in line:
            row=fields(line)
            if 'STUDIO_CANOPY_TRANSECT_PLAN ' in line:require(plan is None,'Duplicate plan');plan=row
            elif 'STUDIO_CANOPY_TRANSECT_INITIAL ' in line:require(initial is None,'Duplicate initial seat');initial=row
            elif 'STUDIO_CANOPY_TRANSECT_SHOT ' in line:
                i=int(row['sample']);require(i not in shots,'Duplicate capture');shots[i]=row
            elif 'STUDIO_CANOPY_TRANSECT_LIGHT ' in line:
                i=int(row['sample']);require(i not in lights,'Duplicate lighting');lights[i]=row
            elif 'STUDIO_CANOPY_TRANSECT_RESIDENT ' in line:
                i=int(row['sample']);require(i not in residents,'Duplicate resident');residents[i]=row
            elif 'STUDIO_CANOPY_TRANSECT_TILE ' in line:
                i=int(row['sample']);b=tiles.setdefault(i,{});require(row['tile'] not in b,'Duplicate signed tile');b[row['tile']]=row
            elif 'STUDIO_CANOPY_TRANSECT_CROSS ' in line:cross.append(row)
            elif 'STUDIO_CANOPY_TRANSECT PASS' in line:require(not result,'Duplicate terminal');result=row
    require(plan and initial and result,'Missing plan, one initial seat, or terminal')
    require(initial['trial']==str(int(trial)) and initial['diagnostic_relocations']=='1' and result['diagnostic_relocations']=='1','Wrong route/relocations')
    require(float(plan['dense'])<=.30 and float(plan['field'])>=.72 and int(plan['intermediate'])>=3,'No genuine planned gradient')
    require(result['stations']=='5' and int(result['continuous_frames'])>=25 and float(result['walked_m'])>=30 and result['release']=='0','Insufficient uninterrupted walk proof')
    require(len(cross)==int(result['boundaries']) and len(cross)>=1,'Missing crossing evidence')
    require(set(shots)==set(lights)==set(residents)==set(tiles)==set(range(5)),'Missing station evidence')
    for i in range(5):
        s,r=shots[i],residents[i];require(abs(float(s['progress_m'])-8*i)<=1.15 and float(s['cross_m'])<=.6 and s['grounded']=='1' and int(s['actual_input'])==int(i>0),'Incorrect continuous station')
        require(int(r['signed_near'])==int(r['signed_far'])==len(tiles[i])==9 and r['actual_registered']=='1','Missing signed resident tile')
        require(len(nums(lights[i]['values']))==11,'Missing actual lighting owner values')
        if i:require(float(s['walked_m'])>float(shots[i-1]['walked_m']),'No increasing travel')
    return dict(plan=plan,shots=shots,lights=lights,residents=residents,tiles=tiles,cross=cross,result=result)

def compare(a,b):
    require(a['plan']==b['plan'],'Different planned geography or crown gradient')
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
