from pathlib import Path
import hashlib,json,argparse
# Read-only future transfer plan. No copy, no UE process, no private header.
def digest(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for b in iter(lambda:f.read(1<<20),b''):h.update(b)
 return h.hexdigest()
def exact(path,pin):
 assert path.is_file() and digest(path)==pin,path
 return json.loads(path.read_text(encoding='utf-8-sig'))
def main():
 p=argparse.ArgumentParser();p.add_argument('--evidence',type=Path,required=True);p.add_argument('--destination',type=Path,required=True);p.add_argument('--verify-source',action='store_true');a=p.parse_args()
 e=a.evidence.resolve();d=a.destination.resolve()
 assert d.drive.upper()=='D:' and d.is_dir() and d!=Path('D:/UnwrittenLands/FabVegetationStaging').resolve()
 plan=exact(e/'studio-yoshino-A-optical-plan.json','3605a12c0569d7649624ac4956710892c20a78160b4d9d82598736d49a5b1f84')
 run=exact(e/'studio-yoshino-A-optical-01-result.json','22d073c59b92f2d68e267af42938aca9acd67f74b4b80707a8be677c8f20ca7f')
 review=exact(e/'studio-yoshino-A-optical-01-independent-wood-review.json','6e050821b90a07c99eb780bc40892d6736af590d85596850a02a3fc379865d05')
 assert run['actual_game_exit']==0 and run['source_assets_unchanged'] and run['project_content_verified']
 assert review['actual_visible_differential_motion_observed'] and review['actual_all_36_image_hashes_verified']
 assert len(plan['private_new_project_content'])==38 and plan['hard_graph_missing']==0
 rows=[]
 for row in plan['private_new_project_content']:
  rel=Path(row['relative']);src=Path(row['source']).resolve();dst=(d/rel).resolve()
  assert rel.parts[:3]==('Content','Megaplant_Library','Tree_Yoshino_Cherry') and rel.suffix=='.uasset'
  assert '..' not in rel.parts and src.is_file() and src.stat().st_size==row['bytes'] and dst.is_relative_to(d)
  assert not dst.exists() or (dst.is_file() and dst.stat().st_size==row['bytes'] and digest(dst)==row['sha256'])
  if a.verify_source:assert digest(src)==row['sha256'],src
  rows.append({'relative':rel.as_posix(),'bytes':row['bytes'],'sha256':row['sha256'],'already_present':dst.exists()})
 assert len({r['relative'] for r in rows})==38 and sum(r['bytes'] for r in rows)==470059687
 print(json.dumps({'status':'READ_ONLY_PLAN_PENDING_ACTUAL_WOOD_PROXY','destination':str(d),'source_bytes_verified_now':a.verify_source,'files':rows,'required_bytes':sum(r['bytes'] for r in rows if not r['already_present']),'wood_proxy_pending':True,'runtime_written':False,'native_run':False,'release':False},indent=2))
if __name__=='__main__':main()
