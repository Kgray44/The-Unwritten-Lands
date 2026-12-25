"""Exact isolated local playable profile, separate from private renderer experiments.
No package, profile write, launch or retention action occurs on import.
"""
import hashlib,json,re
from collections import Counter
from pathlib import Path,PurePosixPath
PROFILE='STUDIO_LOCAL_PLAYABLE_V1_HWGI_VSM'
FLAG='-StudioLocalPreviewV1'
UNAPPROVED_DIRS=('/Game/Foundry/StudioGroundArtCC0','/Game/Foundry/StudioTerrain/EcologyV2','/Game/Foundry/StudioTerrain/EcologyV3')
CC0_PIN='121f2e492eb103633f30e5c584fbc094f6f3f7316d16f2a6bd90055cb71b793c'

def require(ok,message):
    if not ok:raise RuntimeError(message)

def sha(path):
    with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def seed_settings(parent,config_dir,width,height):
    """Only a newly created disposable profile: never overwrite player files."""
    require(config_dir in ('Windows','WindowsEditor') and width>0 and height>0,'Private display profile identity')
    p=parent/'Saved/Config'/config_dir/'GameUserSettings.ini'
    require(not p.exists() and p.resolve()==p,'Profile config already exists or redirected')
    p.parent.mkdir(parents=True,exist_ok=True)
    groups=('Resolution','ViewDistance','AntiAliasing','Shadow','GlobalIllumination','Reflection','PostProcess','Texture','Effects','Foliage','Shading','Landscape')
    data=('[/Script/Engine.GameUserSettings]\n'+'Version=5\n'+f'ResolutionSizeX={width}\nResolutionSizeY={height}\nLastUserConfirmedResolutionSizeX={width}\nLastUserConfirmedResolutionSizeY={height}\nFullscreenMode=1\nLastConfirmedFullscreenMode=1\nbUseVSync=False\nbUseDynamicResolution=False\n'+
          '[Radiance.Graphics]\nHardware=1\nLumen=1\nSun=0\nFog=0\nReflections=0\nSamples=1\nShelter=0\nStarting=False\n[ScalabilityGroups]\n'+'\n'.join(f'sg.{g}Quality={100 if g=="Resolution" else 3}' for g in groups)+'\n')
    with p.open('x',encoding='ascii',newline='\n') as stream:stream.write(data)
    return p

def verify_cc0(record,work,regular,mesh_sources):
    row=record.get('repair',{}).get('cc0_transfer',{});receipt=Path(row.get('receipt',''))
    require(row.get('sha256')==CC0_PIN and sha(regular(work.parent,receipt))==CC0_PIN,'Exact actual CC0 transfer receipt missing/changed')
    proof=json.loads(receipt.read_text());require(proof['status']=='PRIVATE_CC0_ASSET_COPY_PASS_RUNTIME_UNQUALIFIED' and proof['runtime_registered'] is False and proof['publication_authority'] is False and proof['target_project']==str(work) and proof['mesh_count']==31 and proof['candidate_lod0_count']==28 and proof['catalogue_alternate_lod_count']==3 and len(proof['private_files'])==59 and proof['byte_count']==148403814,'Exact private 31-source/59-file scope required')
    closure=set()
    for asset in proof['private_files']:
        path=PurePosixPath(asset['package']);require(path.parts[:3]==('Content','Foundry','StudioCC0') and path.suffix=='.uasset','Unapproved CC0 source scope')
        f=regular(work,work.joinpath(*path.parts));require(f.stat().st_size==asset['bytes'] and sha(f)==asset['sha256'],'Private exact CC0 file changed '+str(path))
        closure.add('/Game/'+path.as_posix().removeprefix('Content/').removesuffix('.uasset'))
    mesh_sources=set(mesh_sources);require(len(closure)==59 and len(mesh_sources)==28 and mesh_sources<=closure,'Exact native CC0 mesh roster not contained')
    alternates={p for p in closure if re.search(r'/dead_tree_trunk_02_2k_dead_tree_trunk_02_LOD[123]$',p)}
    require(len(alternates)==3,'Exact 3 inactive catalog alternates expected')
    selected=closure-alternates
    require({p for p in selected if '/StaticMeshes/' in p}==mesh_sources and sum('/Materials/' in p for p in selected)==6 and sum('/Textures/' in p for p in selected)==22,'Exact 28 meshes +6 material +22 texture dependency closure required')
    return sorted(selected),{'transfer_sha256':CC0_PIN,'verified_files':59,'selected_cook_roots':56,'excluded_alternate_meshes':sorted(alternates)}

def inspect_runtime(data,stages,visits,policy="V1"):
    require(policy in ("V1","V2"),"Known exact preview policy")
    marker='STUDIO_LOCAL_PREVIEW policy=V1 cc0=1 ground_art=0 experimental_ground=0 private_journey=1' if policy=="V1" else 'STUDIO_LOCAL_PREVIEW policy=V2 cc0=1 ground_art=0 typed_mask=4 private_journey=1'
    require(data.count(marker)==visits and data.count("STUDIO_LOCAL_PREVIEW policy=")==visits,'Exact runtime local preview policy visit count')
    require(data.count('STUDIO_GROUND mode=private_height_blend_trial admitted=1 actual=MI_WildwoodStudioGround')==visits and 'STUDIO_GROUND_ART_TRIAL admitted=' not in data,'Exact verified V1 material only')
    from ArtEvidence import source,LIMITS
    expected=Counter({(str(role),str(v),source(role,v)):visits for role in range(14,20) for v in range(LIMITS[role])})
    actual=Counter(re.findall(r'STUDIO_CC0_SOURCE role=(14|15|16|17|18|19) variant=(\d+) source=(\S+)',data))
    require(actual==expected,'Actual full exact 28-source CC0 roster each visit')
    require('STUDIO_LOCAL_PREVIEW_VOLUME skipped=1' not in data,'Selected renderer quality did not enable actual volume')
    for stage in stages:
        renderer=re.findall(r'STUDIO_LOCAL_PREVIEW_RENDERER stage='+re.escape(stage)+r' rt=(\d+) rt_enabled=(\d+) hwgi=(\d+) gi=(\d+) vsm=(\d+) rt_sun=(\d+) volume=(\d+) component_volume=(\d+)',data)
        require(renderer==[('1','1','1','1','1','0','1','1')],'Actual selected HWGI/VSM/volume scene state missing '+stage)
        tex=re.findall(r'STUDIO_CC0_PRODUCTION_TEXTURES stage='+re.escape(stage)+r' materials=(\d+) source=(\d+) ready=(\d+) full_2k=(\d+)',data)
        require(tex==[('6','22','22','1')],'Actual all 22 native texture resources not fully resident '+stage)
    require('Transform skinning buffer reached max capacity' not in data and 'Object-space skinning buffer reached max capacity' not in data and 'Bone hierarchy skinning buffer reached max capacity' not in data,'Actual native skinning overflow')
    return {'profile':PROFILE if policy=='V1' else 'STUDIO_LOCAL_PLAYABLE_V2_MOSS','actual_selected_scene_stages':list(stages),'actual_cc0_sources_per_visit':28,'actual_volumetric_component':True,'experimental_art_active':False if policy=='V1' else True,'local_private_only':True}
