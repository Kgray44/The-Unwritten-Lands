"""Read actual main viewport proof; motion is not qualified by successful screenshot export."""
import hashlib,json,re,sys
from pathlib import Path
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
from WindRenderedRigid import pair,verdict,projected_bands

def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def fields(line):return dict(re.findall(r'(\w+)=([^\s]+)',line))
def inspect(folder,log):
    folder=Path(folder);lines=Path(log).read_text(errors='replace').splitlines(); assert any('HORNBEAM_MAIN_END code=0 reason=capture complete, motion review required trees=3' in x for x in lines)
    rows=[]
    for i in range(3):
        def records(kind):return [fields(x) for x in lines if kind in x and f'specimen={i} ' in x]
        proxy,=records('HORNBEAM_MAIN_PROXY');decl=records('HORNBEAM_MAIN_DECL');wind=records('HORNBEAM_MAIN_WIND');frames=records('HORNBEAM_MAIN_FRAME');images=records('HORNBEAM_MAIN_IMAGE');tex=records('HORNBEAM_MAIN_TEXTURE');slots=records('HORNBEAM_MAIN_SLOT')
        assert proxy['nanite']==proxy['active_wpo']=='1' and abs(float(proxy['seat_cm']))<1 and proxy['wpo_disable_cm']==proxy['cull_end']=='0'
        assert len(decl)==4 and all(x['found']=='1' for x in decl) and float(decl[0]['value'])>0 and float(decl[1]['value'])>0
        assert len(wind)==16 and len(frames)==len(images)==16 and tex and all(x['fully']=='1' for x in tex) and slots
        assert any('PosParent' in x['path'] for x in tex) and any('DirLen' in x['path'] for x in tex)
        pose=frames[0]; assert pose['size']=='1536,1536' and pose['ui']=='0'
        for f in frames:
            assert all(f[k]==pose[k] for k in ('eye','aim','fov','root','top','left','right','size','ui'))
            assert f['shadows']==('1' if f['shadow']=='0' else '0')
        # Actual player camera projection: two crown halves and root/trunk anchors.
        box=projected_bands((proxy['asset'],'',pose['root'],pose['top'],pose['left'],pose['right'],pose['size']))
        allfiles=[];results={}
        for shadow in (0,1):
            states={}
            for state in (0,1):
                params=[x for x in wind if int(x['state'])==state and int(x['shadow'])==shadow];assert sorted(int(x['key']) for x in params)==list(range(4))
                for x in params:
                    k=int(x['key']);expected=.35 if k==3 else (float(decl[k]['value']) if state else 0.)
                    assert x['set']==x['read']=='1' and abs(float(x['requested'])-expected)<1e-6 and abs(float(x['observed'])-expected)<1e-6
                captures=[]
                for sample in range(4):
                    f,=[x for x in frames if (int(x['state']),int(x['sample']),int(x['shadow']))==(state,sample,shadow)]
                    im,=[x for x in images if (int(x['state']),int(x['sample']),int(x['shadow']))==(state,sample,shadow)]
                    assert int(im['completion_frame'])>int(f['actual_frame']) and int(im['max'])-int(im['min'])>20 and int(im['visible_pixels'])>1536*1536//100
                    p=folder/f'tree{i}-state{state}-frame{sample}-shadow{shadow}.png';assert p.is_file()
                    with Image.open(p) as image:assert image.size==(1536,1536) and max(t[1] for t in image.convert('RGB').getextrema())>20
                    captures.append(p);allfiles.append({'file':p.name,'sha256':sha(p),'frame':f,'completion':im})
                states[state]=[pair(a,b,box,radius=12) for a,b in zip(captures,captures[1:])]
            status=verdict(states[0],states[1]);measured=[x for x in states[1] if x['status']=='MEASURED']
            if any(len([x for x in states[s] if x['status']=='MEASURED'])<2 for s in (0,1)):status='INSUFFICIENT_TEXTURE'
            elif any(abs(x['anchor_rotation_degrees'])>1. or x['anchored_residuals']['trunk_low']['p90_px']>2. for x in measured):status='LOWER_TRUNK_NOT_STABLE'
            results[str(shadow)]={'status':status,'states':states}
        rows.append({'geometry':proxy,'declarations':decl,'wind':wind,'textures':tex,'slots':slots,'regions':box,'frames':allfiles,'motion':results,'candidate_motion_observed':all(v['status']=='DIFFERENTIAL_CROWN_MOTION_OBSERVED' for v in results.values())})
    return {'status':'MEASURED_MAIN_VIEWPORT_PENDING_VISUAL_REVIEW','scope':'Actual local user-independent main viewport, fixed projection normal/shadow nuisance arms only; no user world or release claim','rows':rows,'visual_review_required':True,'release_eligible':False}
if __name__=='__main__':print(json.dumps(inspect(*sys.argv[1:]),indent=2))
