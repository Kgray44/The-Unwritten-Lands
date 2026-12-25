"""Offline strict actual single-session slope diagnostic evidence, never a release gate."""
import hashlib,math
from pathlib import Path
from PIL import Image
import StudioSurfaceReadbackEvidence as B
import GroundEcologyV3Evidence as G
POSES=('Wide','Ground','GroundShifted')

def req(ok,msg):
    if not ok:raise ValueError(msg)

def select(raw,label,pose,mode=None):
    return B.one((x for x in B.rows(raw,label) if x.get('pose')==pose and (mode is None or x.get('mode')==str(mode))),label+' unique '+pose+str(mode))

def inspect(raw,profile,modes,ev,expected_build):
    req(2<=len(modes)<=13 and modes[0]==0 and len(set(modes))==len(modes) and all(type(x) is int and 0<=x<=12 for x in modes),'explicit unique baseline-first mode list')
    req(expected_build in raw and 'STUDIO_COVERAGE FAIL' not in raw and 'RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=0 lumen=1 lighting=0 fog=0 safe=0' in raw,'actual exact build/renderer')
    world=B.one(B.rows(raw,'STUDIO_WORLD'),'actual world')
    req(world['ready']=='1' and world['digest']=='eb983d61' and 'STUDIO_ROCK_SHELF_REVISION revision=2' not in raw,'unchanged physical world')
    anchor=B.one((x for x in B.rows(raw,'STUDIO_COVERAGE_ANCHOR') if x['scene']=='Slope'),'actual selected anchor')
    req(anchor['xy_m']=='-200.000,168.000' and float(anchor['slope'])>=.50,'actual historical slope site')
    cpu=B.one(B.rows(raw,'STUDIO_SLOPE_FACE_WITNESS'),'actual face identity')
    req(cpu['actual_cpu_mesh']=='1' and cpu['gpu_uv_readback']=='0' and int(cpu['faces'])>0 and int(cpu['degenerate'])==0 and float(cpu['uv_error_cm'])<=.001,'actual physical face identity')
    initial=B.one(B.rows(raw,'STUDIO_SLOPE_DIAGNOSTIC_ACTUAL'),'actual initial scalar')
    req(initial['mode']==initial['actual_scalar']=='0' and initial['readback_only']=='1' and initial['geometry']=='unchanged' and B.vector(initial['world_origin_cm'])==(0.,0.,0.),'actual startup baseline')
    neighbor=B.one(B.rows(raw,'STUDIO_SLOPE_SEQUENCE_NEIGHBOR'),'actual real shifted neighbor')
    start=B.vector(neighbor['start_world_cm']);end=B.vector(neighbor['end_world_cm'])
    req(all(neighbor[x]=='1' for x in ('grounded','dry','crouch','actual_input')) and neighbor['synthetic_reseat']=='0' and
        float(neighbor['actual_cm'])>=120. and abs(math.dist(start[:2],end[:2])-float(neighbor['actual_cm']))<=.02 and
        abs(float(neighbor['half_cm'])-float(neighbor['initial_half_cm']))<=.2,'actual real moved dry crouch and unchanged capsule')
    n=3*len(modes);complete=B.one(B.rows(raw,'STUDIO_SLOPE_SEQUENCE_COMPLETE'),'actual sequence terminal')
    req(complete=={'poses':'3','modes':str(len(modes)),'completed':str(n),'baseline_restored':'1','diagnostic_only':'1','visual_review_required':'1'},'actual exact terminal count')
    for label,count in [('STUDIO_SLOPE_SEQUENCE_BEGIN',3),('STUDIO_SLOPE_SEQUENCE_POSE_END',3),('STUDIO_SLOPE_SEQUENCE_WRITE',n),('STUDIO_SLOPE_SEQUENCE_FRAME_REQUEST',n),('STUDIO_SLOPE_SEQUENCE_FRAME_COMPLETE',n)]:
        req(len(list(B.rows(raw,label)))==count,'no duplicate/missing actual events '+label)
    result={'world':world,'anchor':anchor,'cpu_face':cpu,'actual_shifted_neighbor':neighbor,'modes':list(modes),'poses':{},'actual_native_render_qualified':False,'pixel_material_association':False,'release_eligible':False}
    last=-1;mid=None;textures=None
    for pos,pose in enumerate(POSES):
        begin=select(raw,'STUDIO_SLOPE_SEQUENCE_BEGIN',pose)
        req(begin['geometry']=='unchanged' and begin['fixed_camera']=='1' and int(begin['count'])==len(modes) and int(begin['frame'])>last,'actual fixed pose begin')
        if mid is None:mid=begin['mid']
        req(mid==begin['mid'] and int(mid)>0,'same actual retained MID for all poses')
        eye=B.vector(begin['eye']);rot=B.vector(begin['rotation']);fov=float(begin['fov'])
        if pose=='GroundShifted':req(B.close(B.vector(begin['pawn_world_cm']),end,2.),'actual same walked endpoint for shifted modes')
        for index,mode in enumerate(modes):
            w=select(raw,'STUDIO_SLOPE_SEQUENCE_WRITE',pose,mode);q=select(raw,'STUDIO_SLOPE_SEQUENCE_FRAME_REQUEST',pose,mode);c=select(raw,'STUDIO_SLOPE_SEQUENCE_FRAME_COMPLETE',pose,mode)
            req(all(x['mid']==mid and x['index']==str(index) for x in (w,q,c)) and w['actual_scalar']==q['actual_scalar']==str(mode) and q['fixed_camera']=='1' and w['material']==initial['material'],'actual same MID/scalar')
            wf=int(w['frame']);rf=int(q['request_frame']);cf=int(c['complete_frame'])
            req(wf>last and wf==int(q['write_frame']) and rf>=wf+8 and rf==int(c['request_frame']) and cf>rf,'actual ordered frame and independent settle')
            last=cf;shot=f'Sequence{pose}Mode{mode:02d}';proof=B.shot_proof(raw,'Slope',shot,'BaseColor',ev)
            req(proof['frame']==rf and B.close(proof['eye'],eye,2.) and B.close(proof['rotation'],rot,.05) and abs(proof['fov']-fov)<=.01,'actual frozen camera/render family '+shot)
            ready=[x for x in B.rows(raw,'STUDIO_CAPTURE_READY') if x['stage']=='Slope'+shot and 0<=rf-int(x['frame'])<=2 and x['editor_manager']=='1' and all(x[k]=='0' for k in ('shaders','assets','compiling')) and int(x['streak'])>=8]
            req(ready,'frame-local actual settled shaders/assets '+shot)
            t=G.textures(raw,'Slope'+shot,'V1')
            if textures is None:textures=t
            req(t==textures,'exact same all15 full textures')
            image=Path(profile)/'Saved/Screenshots'/f'StudioCoverageSlope{shot}-Readback-BaseColor.png'
            req(image.is_file() and image.stat().st_size==int(c['bytes']) and image.stat().st_size>8192,'actual completed screenshot bytes '+shot)
            with Image.open(image) as im:
                req(im.format=='PNG' and im.size==(1280,720),'actual native screenshot dimension');im.load()
            proof.update(image=str(image),image_sha256=hashlib.sha256(image.read_bytes()).hexdigest(),write_frame=wf,complete_frame=cf,actual_mid=int(mid),textures=t)
            result['poses'].setdefault(pose,{})[str(mode)]=proof
        pose_end=select(raw,'STUDIO_SLOPE_SEQUENCE_POSE_END',pose)
        req(pose_end['mid']==mid and pose_end['restored']=='0' and pose_end['fixed_camera']=='1' and int(pose_end['count'])==len(modes) and int(pose_end['completed_total'])==(pos+1)*len(modes),'actual complete restored pose')
    req(not list((Path(profile)/'Saved/SaveGames').glob('*.sav')),'no actual diagnostic saves')
    result['status']='MATCHED_ACTUAL_SINGLE_SESSION_SLOPE_SEQUENCE_PENDING_PIXEL_ROI_REVIEW'
    return result
