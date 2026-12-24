"""Read private native stem radial samples; never infer collider correctness.

The existing canonical base proxy nominal radius is 16 cm with per-parent
stock scale .90..1.06. Native source radial vertices are screening data, not
contact geometry: roots, branches, bark lobes, sparse/non-uniform tessellation
and stem lean can bias percentiles. A negative delta flags possible invisible
collision and a positive delta possible visual penetration. Do not alter
canonical IDs, transforms or collision based solely on this report.
"""
from pathlib import Path
import argparse,json
BASE=.16*100; SCALE=(.90,1.06)

def report(data):
    rows=[]
    for asset in data['assets']:
        if asset['role'] not in ('Alder','Spruce'):continue
        samples=[s for s in asset.get('radial_samples',[]) if .4*100<=s['height_cm']<=1.7*100 and s['vertices']>=10]
        if not samples:rows.append({'asset':asset['package'],'status':'UNMEASURED'});continue
        sample=min(samples,key=lambda s:abs(s['height_cm']-100))
        radius=sample['median_radius_cm'];nominal=asset['bounds_cm'][2]
        median_deltas=[radius-BASE*SCALE[1],radius-BASE*SCALE[0]]
        giant_scales=[2900/nominal,3300/nominal]
        giant_deltas=[radius*giant_scales[0]-BASE*SCALE[1],radius*giant_scales[1]-BASE*SCALE[0]]
        rows.append({'asset':asset['package'],'native_height_m':nominal/100,'sample_height_cm':sample['height_cm'],'sample_vertices':sample['vertices'],'source_vertex_radial_p10_cm':sample['p10_radius_cm'],'source_vertex_radial_median_cm':radius,'default_median_minus_canonical_proxy_cm':median_deltas,'giant_scale_29_to_33m':giant_scales,'giant_median_minus_canonical_proxy_cm':giant_deltas,'status':'SCREENING ONLY - native visible surface trace required'})
    return {'canonical_nominal_radius_cm':BASE,'canonical_scale_range':SCALE,'canonical_radius_range_cm':[BASE*s for s in SCALE],'assets':rows,'limitations':['These are source mesh vertex radial percentiles, not the signed central trunk boundary.','Actual stem world IDs/roots remain unchanged; no collider modification authorized by this screening.', 'Native paired camera views, physical base and upper-stem hit/harvest/grapple tests still required.']}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('native_contacts',type=Path);p.add_argument('--out',type=Path);a=p.parse_args();data=json.dumps(report(json.loads(a.native_contacts.read_text())),indent=2)
    if a.out:a.out.write_text(data)
    else:print(data)
