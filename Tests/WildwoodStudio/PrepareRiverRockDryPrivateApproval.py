"""Private staging plan from an actual standalone RiverRock witness and explicit per-model owner review.

No runtime writes, asset copies, or automatic optical approval. Output is a
fresh evidence directory with private generated header, receipt and actual
source-column sidecars for a later owner-controlled isolated trial.
"""
import argparse,hashlib,json,shutil,re
from pathlib import Path
NAMES=('SM_gravel_001','SM_gravel_002','SM_gravel_003','SM_gravel_004','SM_smallRock_001','SM_smallRock_002','SM_smallRock_004','SM_smallRock_008','SM_midRock_008','SM_midRock_007')
def req(ok,msg):
 if not ok:raise ValueError(msg)
def hashfile(p,name='sha256'):
 with p.open('rb') as f:return hashlib.file_digest(f,name).hexdigest()
def read(p):return json.loads(p.read_bytes())
def main():
 ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--actual',type=Path,required=True);ap.add_argument('--actual-sha256',required=True);ap.add_argument('--native-registry',type=Path,required=True);ap.add_argument('--native-registry-sha256',required=True);ap.add_argument('--review',type=Path,required=True);ap.add_argument('--output',type=Path,required=True);ap.add_argument('--owner-reviewed-stage-only',action='store_true');a=ap.parse_args()
 root=Path(r'D:\UnwrittenLands');e=root/'Evidence';donor=root/'FabExpansion-20261225/RealisticRiverRock';original=root/'FabExpansion-20261225/Realistic RiverRock-6d253893'
 req(a.owner_reviewed_stage_only and a.output.parent.resolve()==e and not a.output.exists(),'Explicit private stage only and fresh output')
 req(hashfile(a.actual)==a.actual_sha256 and hashfile(a.native_registry)==a.native_registry_sha256,'Exact native evidence')
 native=read(a.actual);registry=read(a.native_registry);review=read(a.review)
 req(native['status']=='ACTUAL_RIVERROCK_SOURCE_TRIANGLE_AND_ISOLATED_OPTICAL_WITNESS_PENDING_MANUAL_PHYSICAL_REVIEW' and native['game_exit']==0 and native['compile_exit']==0 and native['exact_isolated_content_unchanged'] and native['release_eligible']==False,'Actual successful standalone reference fixture only')
 req(native['prior_native_report_sha256']==a.native_registry_sha256 and registry['missing_registry']==[],'Exact earlier actual source registry')
 req(review['status']=='EXPLICIT_OWNER_LICENSE_OPTICAL_DRY_SUPPORT_REVIEW' and review['actual_result_sha256']==a.actual_sha256 and review['license_record_reference'] and review['license_use_authorized'] is True and review['release_authorized'] is False,'Explicit owner/license/visual review, not release')
 approved=review['models'];req(approved and 1<=len(approved)<=10,'Individually reviewed eligible source models required')
 source={q['name']:q for q in native['source_rows']};seats={int(q['index']):q for q in native['seat_rows']}
 ids=set();models=[];packages=set()
 for q in approved:
  name=q['name'];req(name in NAMES and name not in ids,'Exact reviewed source name, no large/unsupported source');ids.add(name)
  index=NAMES.index(name);s=source[name];seat=seats[index]
  req(int(s['index'])==index and s['native_scale']=='1' and int(s['thin'])==0 and int(s['occupied'])>=12 and seat['fit']=='1' and float(seat['gap_m'])<=.010001 and q['optical_source_contour_accepted'] is True and q['actual_dry_support_reviewed'] is True,'Actual solid contour/source optical and dry support review required')
  pics=[]
  for v in range(2):
   image=native['actual_images'][f'{index:02d}-view{v}.png'];req(hashfile(Path(image['path']))==image['sha256'],'Actual original native raster');pics.append(image['sha256'])
  req(q['reviewed_image_sha256']==pics,'Exact per-model reviewed native rasters')
  col=native['actual_columns'][name];cp=Path(col['path']);req(hashfile(cp)==col['sha256'] and col['rows']==int(s['occupied']),'Exact actual solid columns')
  model_id=index+1;models.append(dict(id=model_id,name=name,columns=cp,columns_sha1=hashfile(cp,'sha1'),source_triangles=int(s['triangles']),render_triangles=int(s['native_render_triangles']),reviewed_images=pics))
  todo=['/Game/Realistic_RiverRock/Meshs/Rocks/'+name]
  while todo:
   p=todo.pop()
   if p in packages:continue
   req(p in registry['edges'],'Actual source graph complete');packages.add(p)
   todo.extend(d for d in registry['edges'][p]['hard'] if d.startswith('/Game/'))
  req(len(packages)<=100,'Bounded hard package graph')
 rows={}
 for p in sorted(packages):
  rel='Content/'+p[6:]+'.uasset';expected=native['source_closure'][rel]
  src=donor/rel;ori=original/rel;req(src.resolve()==src and ori.resolve()==ori and hashfile(src)==expected and hashfile(ori)==expected,'Exact original/donor source bytes')
  rows[rel]={'sha256':expected,'sha1':hashfile(src,'sha1'),'bytes':src.stat().st_size}
 a.output.mkdir()
 lines=['RIVERROCK_DRY_APPROVAL_V1|OWNER_LICENSE_OPTICAL_DRY_SUPPORT_REVIEWED']
 for rel,x in rows.items():lines.append(f"P|{rel}|{x['sha1']}")
 for m in sorted(models,key=lambda q:q['id']):
  filename=m['name']+'-columns.tsv';shutil.copyfile(m['columns'],a.output/filename)
  req(hashfile(a.output/filename,'sha1')==m['columns_sha1'],'Actual copied source column evidence')
  lines.append(f"M|{m['id']}|{filename}|{m['columns_sha1']}|ACTUAL_SOLID_COLUMNS_OPTICALLY_REVIEWED_DRY|{m['source_triangles']}|{m['render_triangles']}")
 receipt=a.output/'StudioRiverRockDryApproval.tsv';receipt.write_text('\n'.join(lines)+'\n',encoding='utf-8')
 header=a.output/'StudioRiverRockApproval.h';header.write_text('#pragma once\nnamespace WildwoodStudio::RiverRockApproval {\ninline constexpr bool Enabled=true;\ninline constexpr const TCHAR* ReceiptSHA1=TEXT("'+hashfile(receipt,'sha1')+'");\ninline constexpr int32 QualifiedModels='+str(len(models))+';\n}\n',encoding='utf-8')
 result=dict(status='PRIVATE_RIVERROCK_DRY_APPROVAL_PREPARED_PENDING_ACTUAL_ISOLATED_WORLD',actual_result_sha256=a.actual_sha256,review_sha256=hashfile(a.review),native_registry_sha256=a.native_registry_sha256,header_sha256=hashfile(header),receipt_sha256=hashfile(receipt),models=[{k:str(v) if isinstance(v,Path) else v for k,v in m.items()} for m in models],asset_transfer_plan=rows,asset_copy_executed=False,runtime_mutation=False,release_eligible=False)
 (a.output/'private-approval-result.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
 print(json.dumps(result))
if __name__=='__main__':main()
