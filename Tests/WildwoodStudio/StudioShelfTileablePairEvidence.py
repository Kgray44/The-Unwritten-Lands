"""Strict actual combined pair texture proof; physical support/hydraulic parser remains separate."""
import re
SCENES=('Forest','Bank','Raised','Slope','Offtrail','ForestReturn')
MAPS=tuple(layer+kind for layer in ('Soil','Rock','Moss','Leaf','Needle') for kind in ('Base','Normal','ORH'))
ROCK={k:'/Game/Foundry/StudioTerrain/TileableRock/T_MossyRock'+k[4:]+'.T_MossyRock'+k[4:] for k in ('RockBase','RockNormal','RockORH')}
def require(ok,msg):
    if not ok: raise ValueError(msg)
def inspect(raw,trial):
    pair=re.findall(r'STUDIO_SHELF_TILEABLE_PAIR admitted=1 physical_arm=(\d) exact_tileable_rock=1 ordinary_lit_route=1 old_atlas_fallback=0',raw)
    require(pair==['1' if trial else '0'],'Actual combined material/physical arm admission missing')
    expected='distinct_physical_revision' if trial else 'unchanged'
    mode=re.findall(r'STUDIO_GROUND mode=([^\s]+) admitted=(\d) actual=([^\s]+) uv_tile_cm=200 channels=moisture_canopy_rock_exposure geometry=([^\s]+)',raw)
    require(mode==[('private_tileable_rock_trial','1','MI_WildwoodStudioGroundTileableRock',expected)],'No old-atlas material fallback or mixed trial')
    require('STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6' in raw and 'STUDIO_COVERAGE FAIL' not in raw,'Actual ordinary six corridor route incomplete')
    rows={}
    for scene,p,tail in re.findall(r'STUDIO_GROUND_TEXTURE scene=Coverage(\w+) parameter=(\w+) ([^\r\n]+)',raw):
        if scene not in SCENES:continue
        require(p in MAPS and (scene,p) not in rows,'Unexpected duplicate/missing material parameter')
        d=dict(re.findall(r'(\w+)=([^\s]+)',tail));size=4096 if p.startswith('Soil') else 2048;dim=f'{size}x{size}'
        require(all(d.get(k)==v for k,v in {'bound':'1','source_exact':'1','default':'0','resource':'1','virtual':'0','expected':str(size),'source':dim,'platform':dim,'resident_extent_estimate':dim}.items()) and int(d.get('available_mips','0'))>=(13 if size==4096 else 12) and d.get('available_mips')==d.get('resident_mips'),'Incomplete actual texture source/resource/full-res residency '+scene+' '+p)
        if p in ROCK:require(d.get('asset')==ROCK[p],'Actual old-atlas rock source or unknown texture '+scene+' '+p)
        rows[(scene,p)]=d
    require(set(rows)=={(s,p) for s in SCENES for p in MAPS},'All 90 actual ordinary terrain material bindings required')
    return {'physical_arm':trial,'material':'MI_WildwoodStudioGroundTileableRock','actual_fullres_texture_bindings':len(rows),'actual_tileable_rock_bindings':len(SCENES)*len(ROCK),'scenes':list(SCENES),'old_atlas_fallback':False,'actual_rendered_art_acceptance':False,'release_eligible':False}
