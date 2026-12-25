"""Read-only exact native-fresh admission; explicit new private header output only.
Never copy or publish assets or modify an existing runtime.
"""
import argparse,hashlib,json,math,re
from pathlib import Path
R=Path(r'D:\UnwrittenLands');STAGE=R/'StudioMediumSwardNativeReview';DEN=4096
EXPECTED={
'Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset',
'Content/Foundry/StudioMeadowPrototype/BermudaPatch/SM_BermudaPatchNative.uasset',
'Content/Foundry/StudioMeadowPrototype/BermudaPatch/SM_BermudaPatchRootUV.uasset',
'Content/Foundry/StudioMeadowPrototype/BermudaPatch/SM_BermudaPatchRootUV_CPU.uasset',
'Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Materials/M_grass_bermuda_01.uasset',
'Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Materials/M_grass_bermuda_01_RootWind.uasset',
*('Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Textures/T_'+x+'.uasset' for x in ('ARM','Alpha','Diffuse','NormalDX')),
'Content/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/M_BermudaMediumSwardRootWind.uasset',
*('Content/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/SM_BermudaMediumSwardRootUV_CPU_'+x+'.uasset' for x in ('00','01'))}

# Historical author-stage geometry/base material were not runtime dependencies.
# Preserve complete donor provenance but never require/copy unused intermediates.
HISTORICAL={
'Content/Foundry/StudioMeadowPrototype/BermudaPatch/SM_BermudaPatchNative.uasset',
'Content/Foundry/StudioMeadowPrototype/BermudaPatch/SM_BermudaPatchRootUV.uasset',
'Content/Foundry/StudioMeadowPrototype/grass_bermuda_01/Materials/M_grass_bermuda_01.uasset'}
RUNTIME=EXPECTED-HISTORICAL

def req(x,m):
 if not x:raise RuntimeError(m)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def exact(p,h):req(p.resolve()==p and p.is_file() and sha(p)==h,'exact source changed '+str(p))
def read(p):return json.loads(p.read_bytes())
def plan(result,result_sha,source_plan,plan_sha,runtime,transfer_result,transfer_sha):
 exact(result,result_sha);exact(source_plan,plan_sha);exact(transfer_result,transfer_sha);v=read(result);p=read(source_plan);transfer=read(transfer_result)
 req(v['status']=='FRESH_NATIVE_MEDIUM_SWARD_SOURCE_VERIFIED_PENDING_TERRAIN_RENDER_MOTION' and v['source_plan_sha256']==plan_sha and v['author']['exit']==v['fresh']['exit']==0 and v['retention_before']==v['retention_after'] and not v['release_eligible'] and not v['runtime_qualified'],'actual native independent author/fresh only')
 native=STAGE/'Saved/MediumSwardFresh.json';exact(native,v['fresh_receipt_sha256']);q=read(native);req(q['status']==v['status'] and q['plan_sha256']==plan_sha and q['proof']==v['actual_proof'] and q['files']==v['files'] and q['graph']==v['actual_graph'] and q['author_sha256']==v['author_receipt_sha256'] and not q['actual_native_render'],'exact native independent proof');exact(STAGE/'Saved/MediumSwardAuthor.json',q['author_sha256'])
 req(q['graph']['root_denominator']==DEN and len(q['proof'])==len(p['parts'])==2 and p['root_denominator']==DEN and p['source_scale']==1. and p['report_sha256']=='789b0cf6ad7576506e1673585eddf5b43daf9786a3e51411e53c0aff556e82a6','exact reviewed root-seated source')
 req(runtime.resolve()==runtime and runtime.is_dir() and str(runtime).startswith(str(R)+'\\') and runtime.name=='Project' and runtime!=R/'WildwoodStudioRuntime/5289585ea13d/Project' and runtime!=R/'WildwoodStudioV2Runtime/b904c3acad5e/Project','isolated experimental target only')
 req(runtime==R/'WildwoodStudioRuntime/4c4c6c07dada/Project' and transfer['status']=='ACTUAL_PRIVATE_MEDIUM_SWARD_ADDITIVE_TRANSFER_VERIFIED_PENDING_RUNTIME' and transfer['actual_native_wrapper_sha256']==result_sha and transfer['source_plan_sha256']==plan_sha and transfer['actual_post_copy_count']==1406 and transfer['copy_executed'] and not transfer['current_copy_receipt_mutated'] and transfer['retention_before']==transfer['retention_after'] and not transfer['release_eligible'],'exact actual reviewed runtime additive receipt')
 req(set(x['package'] for x in q['files'])==EXPECTED and len(q['files'])==13 and {x['package'] for x in transfer['new_additive_assets']+transfer['unchanged_source_packages']}==RUNTIME and {x['package'] for x in transfer['historical_donor_only_packages']}==HISTORICAL,'exact donor and runtime dependency partitions')
 files=[]
 for row in q['files']:
  exact(STAGE/row['package'],row['sha256'])
  path=runtime/row['package']
  if row['package'] in HISTORICAL:continue # native author evidence only, not runtime dependency
  exact(path,row['sha256']);req(path.stat().st_size==row['bytes'],'exact transferred package size');files.append({**row,'sha1':hashlib.sha1(path.read_bytes()).hexdigest()})
 req(len(files)==10 and set(r['package'] for r in files)==RUNTIME,'exact seven existing carrier and three new actual packages')
 parts=[]
 for i,(row,n) in enumerate(zip(p['parts'],q['proof'])):
  raw=Path(row['spec_path']);exact(raw,row['spec_sha256']);s=read(raw);roots=s['roots'];count=s['stats']['roots'];t=s['stats']['triangles'];req(n['package']==s['package']+'.'+s['name'] and n['geometry']['triangles']==t and n['geometry']['corners']==3*t and n['geometry']['distinct_positions']==s['source_vertices'] and n['geometry']['max_position_cm']<=.00002 and n['geometry']['max_uv0_error']<=.000002 and n['geometry']['max_normal_1_minus_dot']<=.00001 and n['root_count']==n['zero_height_roots']==len(roots)==count and n['allow_cpu_access'] and n['root_denominator']==DEN and n['max_root_uv_error']<=2.e-7 and abs(n['native_static_radius_m']-s['native_static_radius_m'])<=2.e-7 and n['clearance_radius_m']==s['native_clearance_radius_m'],'all actual native geometry/source root proof')
  req(all(r['ordinal']==j and len(r['actual_bottom_m'])==1 for j,r in enumerate(roots)) and s['stats']['root_pair_conflicts']==0 and s['stats']['root_pair_separation_m']==.008,'exact native actual bottom roster and minimum cross-root separation')
  parts.append(dict(variant=i,triangles=t,static_radius_m=n['native_static_radius_m'],clearance_radius_m=n['clearance_radius_m'],source_spec_sha256=row['spec_sha256'],roots=roots))
 return dict(status='PRIVATE_MEDIUM_SWARD_NATIVE_FRESH_OPT_IN_ONLY',fresh_result_sha256=result_sha,source_plan_sha256=plan_sha,fresh_native_receipt_sha256=v['fresh_receipt_sha256'],actual_transfer_sha256=transfer_sha,files=files,parts=parts,actual_runtime_cpu_render_buffer=False,actual_rendered_motion=False,default_enable=False,release_eligible=False)
def header(doc,receipt_bytes):
 lines=['#pragma once','#include "CoreMinimal.h"','#include "BermudaMediumSwardPilot.h"','namespace WildwoodStudio::BermudaMediumSwardApproved','{',f'inline constexpr TCHAR ReceiptSHA1[]=TEXT("{hashlib.sha1(receipt_bytes).hexdigest()}");',f'inline constexpr TCHAR ReceiptSHA256[]=TEXT("{hashlib.sha256(receipt_bytes).hexdigest()}");','inline constexpr unsigned SealCount=10;','struct Seal {const TCHAR* File;const TCHAR* SHA1;};','inline constexpr Seal Seals[10]={']
 for row in doc['files']:lines.append(f'    {{TEXT("{row["package"]}"),TEXT("{row["sha1"]}")}},')
 lines+=['};','inline Ecology::BermudaMediumSwardPilot::Source Source(){','    Ecology::BermudaMediumSwardPilot::Source Data;Data.SourceGeometryVerified=true;Data.SourceRootSeparationVerified=true;']
 for p in doc['parts']:
  i=p['variant'];lines.append(f'    Data.Part[{i}]={{{i},{p["triangles"]},{p["static_radius_m"]:.17g},{p["clearance_radius_m"]:.17g},{{')
  for r in p['roots']:
   x,y=r['nominal_m'];a,b=r['actual_bottom_m'][0];lines.append(f'        {{{r["ordinal"]},{{{x:.17g},{y:.17g},{a:.17g},{b:.17g}}}}},')
  lines.append('    }};')
 lines+=['    return Data;','}','}',''];return '\n'.join(lines)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--fresh-result',type=Path,required=True);p.add_argument('--fresh-result-sha',required=True);p.add_argument('--source-plan',type=Path,required=True);p.add_argument('--source-plan-sha',required=True);p.add_argument('--isolated-runtime',type=Path,required=True);p.add_argument('--transfer-result',type=Path,required=True);p.add_argument('--transfer-result-sha',required=True);p.add_argument('--private-output',type=Path);a=p.parse_args();doc=plan(a.fresh_result,a.fresh_result_sha,a.source_plan,a.source_plan_sha,a.isolated_runtime,a.transfer_result,a.transfer_result_sha);raw=(json.dumps(doc,indent=2)+'\n').encode();h=header(doc,raw).encode('ascii')
 print(json.dumps(dict(status='READ_ONLY_EXACT_MEDIUM_NATIVE_ADMISSION',parts=[dict(variant=x['variant'],roots=len(x['roots']),triangles=x['triangles']) for x in doc['parts']],receipt_sha256=hashlib.sha256(raw).hexdigest(),header_sha256=hashlib.sha256(h).hexdigest(),native_launched=False,release_eligible=False)))
 if a.private_output:
  out=a.private_output;req(out.resolve()==out and str(out).startswith(str(R/'Evidence')+'\\') and not out.exists(),'fresh private evidence directory only');out.mkdir();(out/'StudioBermudaMediumSwardRuntimeAdmission.json').write_bytes(raw);(out/'BermudaMediumSwardSources.h').write_bytes(h)
if __name__=='__main__':main()
