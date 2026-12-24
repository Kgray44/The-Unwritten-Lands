"""No release authority: fixed native image differential proof only."""
import hashlib,json,re,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
from WindRenderedRigid import pair,verdict,BANDS

def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def regions(geometry):
    h=float(geometry['height_cm']);w=float(geometry['width_cm']);o=float(geometry['ortho_cm']);y=float(geometry['center_y_cm']);sz=int(geometry['size']);assert sz==1536
    scale=sz/o; cx=sz/2+y*scale; cy=sz/2+h*scale/2 # camera yaw180 right axis points -Y
    def box(x,z,hx,hy):
        b=tuple(map(round,(x-hx,z-hy,x+hx,z+hy)));assert min(b)>=0 and b[2]<sz and b[3]<sz and b[2]-b[0]>20 and b[3]-b[1]>20
        return b
    return {'root':box(cx,cy-h*.035*scale,28,25),'trunk_low':box(cx,cy-h*.22*scale,38,65),'trunk_high':box(cx,cy-h*.45*scale,55,70),
            'crown_left':box(sz/2-w*.25*scale,cy-h*.72*scale,w*.18*scale,h*.18*scale),
            'crown_right':box(sz/2+w*.25*scale,cy-h*.72*scale,w*.18*scale,h*.18*scale)}

def tokens(line):return dict(re.findall(r'(\w+)=([^\s]+)',line))
def inspect(folder,log):
    folder=Path(folder); lines=Path(log).read_text(errors='replace').splitlines(); rows=[]
    assert any('HORNBEAM_NATIVE_CAPTURE COMPLETE specimens=3 frames=48' in x for x in lines)
    for i in range(3):
        def evidence(label):return [tokens(x) for x in lines if label in x and f'specimen={i} ' in x]
        g,=evidence('HORNBEAM_GEOMETRY'); p,=evidence('HORNBEAM_PROXY'); wind=evidence('HORNBEAM_WIND'); tex=evidence('HORNBEAM_TEXTURE'); slots=evidence('HORNBEAM_SLOT')
        assert p['nanite']==p['active_wpo']=='1' and g['wpo']=='1' and g['wpo_disable_cm']==g['cull_end']=='0' and abs(float(g['seated_bounds_cm']))<=1
        assert len(wind)==2 and tex and all(x['fully']=='1' for x in tex) and slots
        declarations=evidence('HORNBEAM_MPC_DECLARATION'); scalar=evidence('HORNBEAM_MPC_SCALAR')
        assert len(declarations)==4 and all(x['scalar_found']=='1' for x in declarations) and len(scalar)==8
        for state in (0,1):
            params=[x for x in scalar if int(x['state'])==state];assert len(params)==4 and all(x['set']==x['read']=='1' and float(x['requested'])==float(x['observed']) for x in params)
            for key,field in enumerate(('strength','speed','noise','authored_direction_turns')):
                expect=.35 if key==3 else (float(declarations[key]['authored_default']) if state else 0.)
                assert abs(float(wind[state][field])-expect)<1e-6
        assert float(wind[1]['strength'])>0 and float(wind[1]['speed'])>0
        assert any('PosParent' in x['path'] for x in tex) and any('DirLen' in x['path'] for x in tex)
        box=regions(g); frames=[]; status={}
        for shadow in (0,1):
            states={}
            for state in (0,1):
                files=[folder/f'tree{i}-state{state}-frame{f}-shadow{shadow}.png' for f in range(4)]
                for file in files:assert file.is_file();frames.append({'file':file.name,'sha256':sha(file)})
                states[state]=[pair(a,b,box,radius=12) for a,b in zip(files,files[1:])]
            v=verdict(states[0],states[1]);measured=[x for x in states[1] if x['status']=='MEASURED']
            # Require all states to have at least two usable pairs and anchored lower trunk.
            if any(len([x for x in states[s] if x['status']=='MEASURED'])<2 for s in (0,1)):v='INSUFFICIENT_TEXTURE'
            elif any(abs(x['anchor_rotation_degrees'])>1.0 or x['anchored_residuals']['trunk_low']['p90_px']>2.0 for x in measured):v='LOWER_TRUNK_NOT_STABLE'
            status[str(shadow)]={'status':v,'states':states}
        rows.append({'geometry':g,'proxy':p,'textures':tex,'slots':slots,'wind':wind,'scalar_declarations':declarations,'scalar_readback':scalar,'regions':box,'frames':frames,'motion':status,
                     'candidate_motion_observed':all(v['status']=='DIFFERENTIAL_CROWN_MOTION_OBSERVED' for v in status.values())})
    return {'scope':'actual single clear specimen native image proof; no scene or release claim','rows':rows,'visual_review_required':True,'release_eligible':False}
if __name__=='__main__':print(json.dumps(inspect(*sys.argv[1:]),indent=2))
