"""Private admission metadata from exact actual fresh original-native readback, no runtime asset copies."""
from pathlib import Path
import argparse,hashlib,json,math
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def sha1(p):return hashlib.sha1(p.read_bytes()).hexdigest()
def exact(p,h):
    assert p.is_file() and sha(p)==h
    return json.loads(p.read_bytes())
def build(fresh_wrapper,fresh_sha,plan,output):
    w=exact(fresh_wrapper,fresh_sha)
    assert w['status']=='ACTUAL_FRESH_ORIGINAL_OPEN_BLADE_SOURCE_PACKED_RENDER_VERIFIED_PENDING_RUNTIME' and w['fresh']['exit']==0 and not w['release_eligible'] and w['no_package_copy'] and w['no_new_packages']
    p=exact(plan,w['plan_sha256']);assert p['status']=='EXACT_NATIVE_OPEN_BLADE_PACKED_FRESH_ONLY_PLAN'
    stage=Path(p['stage']);fresh=exact(stage/'Saved/OpenBladeReadback-packed-fresh.json',w['fresh']['actual_receipt_sha256'])
    assert fresh==w['actual_proof'] and fresh['actual_original_wind_graph'] and not fresh['actual_asset_mutation'] and not fresh['actual_runtime_cpu_buffer_qualified'] and not fresh['actual_runtime_motion']
    packed=exact(Path(p['actual_packed_source_proof']),p['actual_packed_source_proof_sha256'])
    raw=exact(Path(p['corner_receipt']),p['corner_sha256'])
    previous=exact(stage/'Saved/OpenBladeDiagnostic-inspect.json',packed['actual_diagnostic_corner_sha256'])
    assert len(fresh['actual_rows'])==len(packed['rows'])==len(raw['rows'])==3
    rows=[]
    for a,b,c,d in zip(fresh['actual_rows'],packed['rows'],raw['rows'],previous['rows']):
        assert a['name']==b['name']==c['name']==d['name'] and a['triangles']==b['triangles']==c['triangles'] and a['source_position_cm']<=.00002 and a['source_uv_exact'] and a['source_normal_1_minus_dot']<=.00001 and a['render_position_cm']<=.00002 and a['render_ieee_half_uv_exact'] and a['render_signed8_normal_codes_exact'] and not a['actual_cpu_access']
        assert math.dist(a['native_cpd_heel_cm'],b['native_cpd_heel_cm'])<=.00002 and abs(a['native_cpd_height_cm']-b['native_cpd_height_cm'])<=.00002
        tips=[]
        for i,root in enumerate(a['roots']):
            raw_tip=max((x['p'] for tri in c['source_corners'] for x in tri if x['root']==i),key=lambda x:(x[1],x[0],x[2]))
            expected=[raw_tip[y]*100.+b['native_baked_authored_translation_cm'][k] for k,y in enumerate((0,2,1))]
            actual=[x['p'] for tri in d['actual_source']['corners'] for x in tri if math.dist(x['p'],expected)<=.00002]
            assert actual and all(math.dist(x,actual[0])<=.00002 for x in actual) and actual[0][2]>root['actual_native_bottom_cm'][2]
            tips.append(actual[0])
        rows.append(dict(**a,actual_source_tip_cm=tips,tip_authority='actual prior original source corners + independent identical complete packed fresh source'))
    files=[]
    for k,h in p['files'].items():
        file=stage/k;assert sha(file)==h;files.append(dict(package=k,sha256=h,sha1=sha1(file),bytes=file.stat().st_size))
    assert len(files)==11 and sum(len(r['roots']) for r in rows)==7
    assert output.drive.upper()=='D:' and not output.exists();output.mkdir(parents=True)
    receipt=output/'StudioOpenBladeGapRuntimeAdmission.json'
    receipt.write_text(json.dumps(dict(status='PRIVATE_ORIGINAL_OPEN_BLADE_OPT_IN_METADATA_ONLY',fresh_wrapper_sha256=fresh_sha,fresh_native_receipt_sha256=w['fresh']['actual_receipt_sha256'],actual_packed_source_proof_sha256=p['actual_packed_source_proof_sha256'],files=files,rows=rows,actual_runtime_cpu_buffer=False,actual_runtime_motion=False,actual_runtime_terrain=False,release_eligible=False,default_enable=False),indent=2)+'\n')
    def num(x):return format(x,'.17g')
    def vec(v):return 'FVector('+','.join(map(num,v))+')'
    def point(v):return '{'+','.join(map(num,v))+'}'
    lines=['#pragma once','#include "CoreMinimal.h"','#include "OpenBladeGap.h"','namespace WildwoodStudio::OpenBladeGapApproved {',f'inline constexpr TCHAR ReceiptSHA1[]=TEXT("{sha1(receipt)}");',f'inline constexpr TCHAR ReceiptSHA256[]=TEXT("{sha(receipt)}");','inline constexpr unsigned SealCount=11;','struct Seal{const TCHAR* File;const TCHAR* SHA1;};','inline constexpr Seal Seals[11]={']
    lines += ['{TEXT("'+f['package']+'"),TEXT("'+f['sha1']+'")},' for f in files];lines+=['};','inline Ecology::OpenBladeGap::Source Data(){','Ecology::OpenBladeGap::Source S; S.NativeGeometryMaterialVerified=true;']
    for i,r in enumerate(rows):
        roots=','.join('{'+point(x['relative_heel_nominal_m'])+','+point(x['relative_heel_bottom_m'])+'}' for x in r['roots'])
        lines.append('S.Mesh['+str(i)+']={'+','.join(map(num,(r['native_variant'],r['triangles'],r['relative_heel_radius_m'],r['relative_min_z_m'],r['relative_max_z_m'])))+', {'+roots+'}};')
    lines+=['return S;}','inline FVector HeelCm(unsigned V){const FVector R[]={'+','.join(vec(r['native_cpd_heel_cm']) for r in rows)+'};return V<3?R[V]:FVector::ZeroVector;}','inline double HeightCm(unsigned V){const double R[]={'+','.join(num(r['native_cpd_height_cm']) for r in rows)+'};return V<3?R[V]:0.;}','inline FVector TipCm(unsigned V,unsigned I){']
    for i,r in enumerate(rows):lines+=['if(V=='+str(i)+'u){const FVector R[]={'+','.join(vec(v) for v in r['actual_source_tip_cm'])+'};return I<'+str(len(r['actual_source_tip_cm']))+'u?R[I]:FVector::ZeroVector;}']
    lines+=['return FVector::ZeroVector;}','}'];header=output/'OpenBladeGapSources.h';header.write_text('\n'.join(lines)+'\n',encoding='ascii',newline='\n');print(receipt,sha(receipt));print(header,sha(header))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('fresh_wrapper',type=Path);p.add_argument('fresh_sha');p.add_argument('plan',type=Path);p.add_argument('output',type=Path);a=p.parse_args();build(a.fresh_wrapper,a.fresh_sha,a.plan,a.output)
