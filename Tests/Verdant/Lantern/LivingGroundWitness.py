"""Real fixed-camera calm/breeze witnesses for exact private living ground."""
from pathlib import Path
import re,math
import AspenTrialWind as A
import WindRendered as W
import WindRenderedRigid as R
import WindPyramid as Pyramid
from WindSpecies import visual_bounds
SOURCES={
 'grass_medium_01_large_a_LOD0':'MI_LivingGrass',
 'fern_02_a':'MI_LivingFern',
 'dandelion_01_a_LOD0':'MI_LivingFlower',
}
def names():return A.names()+list(SOURCES)
def route():return A.route(names())
def mixed_roster(text):
    rows=re.findall(r'LANTERN_MIXED_MATURE form=(\d+) native_source=(\S+) count=(\d+)',text)
    broad=conifer=0;variants=set()
    for form,path,count in rows:
        n=int(count);assert n>0
        if '/Tree_European_Aspen/' in path:broad+=n;variants.add(path)
        elif '/Tree_Norway_Spruce/' in path:conifer+=n
        else:raise ValueError('Unexpected mature visual source')
    total=broad+conifer
    assert total>1000 and len(variants)>=2 and min(broad,conifer)>=.25*total,"Mixed mature forest coverage failed"
    return {'broadleaf':broad,'conifer':conifer,'broadleaf_variants':len(variants),'broadleaf_fraction':broad/total}
def ground_witness(text,images):
    rows=re.findall(r'LANTERN_WIND_SPECIES asset=(\S+) material=(\S+) pipeline=(\S+) root=([-.,\d]+) height_cm=([.\d]+) camera=([-.,\d]+) rotation=([-.,\d]+)',text)
    wind=re.findall(r'LANTERN_LIVING_WIND_FIELD state=(\w+) x=([-\.\d]+) y=([-\.\d]+)',text)
    proj=re.findall(r'LANTERN_WIND_PROJECT asset=(\S+) state=(\w+) root=([-.,\d]+) top=([-.,\d]+) left=([-.,\d]+) right=([-.,\d]+) viewport=(\d+,\d+) camera=([-.,\d]+) fov=([.\d]+)',text)
    assert len(rows)==len(names()) and len(wind)==len(proj)==2*len(rows) and len(images)==6*len(rows)
    assert [r[0].split('.')[-1] for r in rows]==names()
    result=[];trees=[]
    tree_rows=[r for r in rows if r[0].split(".")[-1] not in SOURCES]
    native_tree_data=A.native_data(text,tree_rows)
    bounds=visual_bounds(text,rows,required=True)
    for i,row in enumerate(rows):
        asset=row[0];name=asset.split('.')[-1]
        a,b=proj[2*i:2*i+2]
        frames=images[i*6:i*6+6]
        if name not in SOURCES:
            assert row[2]=='actual_gpu_dynamic_wind'
            crops=R.projected_bands(a)
            quiet=[Pyramid.pair(x,y,crops) for x,y in zip(frames[:3],frames[1:3])]
            gust=[Pyramid.pair(x,y,crops) for x,y in zip(frames[3:],frames[4:])]
            trees.append({'asset':asset,'status':R.verdict(quiet,gust)})
            continue
        assert row[2]=='actual_living_ground_wpo' and '/LivingGround/'+SOURCES[name] in row[1]
        assert f'LANTERN_LIVING_WIND_PROXY asset={asset} actual_wpo=1 material_wpo=1' in text
        calm,breeze=wind[2*i:2*i+2];a,b=proj[2*i:2*i+2]
        assert calm[0]=='calm' and breeze[0]=='breeze' and math.hypot(*map(float,calm[1:]))<.01 and math.hypot(*map(float,breeze[1:]))>5.
        assert a[0]==b[0]==asset and a[1]=='calm' and b[1]=='breeze' and a[2:]==b[2:]
        # Existing source-specific fixed camera and optical witness, not
        # arbitrary full-frame movement from weather or moving sunlight.
        crops=W.native_regions(a)
        frames=images[i*6:i*6+6]
        quiet=[W.inspect(x,y,crops) for x,y in zip(frames[:3],frames[1:3])]
        gust=[W.inspect(x,y,crops) for x,y in zip(frames[3:],frames[4:])]
        def peak(xs,keys):
            return max((z[k].get('p90_motion_px',0) for z in xs for k in keys if z[k].get('status')=='MEASURED'),default=0.)
        crowns=('crown_left','crown_right')
        calm_px=peak(quiet,crowns);gust_px=peak(gust,crowns);root_px=peak(gust,('root',))
        observed=gust_px>=1.2 and gust_px>=2*calm_px+.4 and root_px<=max(1.,.45*gust_px)
        result.append({'asset':asset,'native_material':row[1],'calm_crown_px':calm_px,'breeze_crown_px':gust_px,'breeze_root_px':root_px,'observed':observed,
                       'caution':'Rendered motion evidence only; roots, actual tip flex and visual quality require inspection.'})
    assert len(result)==len(SOURCES)
    return {'mixed':mixed_roster(text),'ground':result,'trees':trees,'native_tree_data':native_tree_data,'all_tree_motion_observed':all(t['status']=='DIFFERENTIAL_CROWN_MOTION_OBSERVED' for t in trees),'all_motion_observed':all(x['observed'] for x in result),'visual_review_required':True,'publication_authority':False}
