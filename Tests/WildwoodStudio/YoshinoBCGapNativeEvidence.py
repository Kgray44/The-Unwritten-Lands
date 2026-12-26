"""Scoped actual B/C + new juvenile stock readback; full route/visual qualification independent."""
import json,re,math,hashlib,argparse
from pathlib import Path
from collections import Counter
def require(x,m):
 if not x:raise RuntimeError(m)
def sha(p):
 with p.open('rb')as f:return hashlib.file_digest(f,'sha256').hexdigest()
def rows(raw,tag):return [dict(re.findall(r'(\w+)=([^\s]+)',x))for x in re.findall(re.escape(tag)+r' ([^\r\n]+)',raw)]
def inspect(log):
 raw=Path(log).read_text(errors='replace')
 require('shaderplatform="PCD3D_SM6"'in raw and 'LogExit: Exiting.'in raw and not re.search(r'Fatal error|Ensure condition failed|DXGI_ERROR_DEVICE_(?:HUNG|REMOVED)|STUDIO_ART failed tile=',raw),'Actual native terminal clean RHI/source')
 admission=rows(raw,'STUDIO_WIND_ADMISSION')
 require(len(admission)==11 and len({x['asset_id']for x in admission})==11 and len({x['provider_id']for x in admission})==1 and [int(x['sources'])for x in admission]==list(range(1,12)),'Exact scoped shared provider admission: original 8 plus A/B/C')
 require(all(x['poses']=='8' and int(x['total_transforms'])<=int(x['limit']) for x in admission),'Actual shared wind buffer limits')
 require(not rows(raw,'STUDIO_WIND_PROVIDER_ROSTER_FAIL'),'No shared provider mismatch')
 for v,bones in (('A','1958'),('B','930'),('C','359')):
  expected=f'/Game/Megaplant_Library/Tree_Yoshino_Cherry/Tree_Yoshino_Cherry_01/SK_Yoshino_Cherry_01_{v}.SK_Yoshino_Cherry_01_{v}'
  variants=[x for x in admission if x['path']==expected];require(len(variants)==1 and variants[0]['raw_bones']==bones and variants[0]['metadata_bones']==bones,'Exact real A/B/C skeletal metadata and shared provider')
 p=rows(raw,'STUDIO_HANAMI_BC_PASSAGE');require(len(p)==1 and p[0]['source_low_wood_profiles']=='2' and p[0]['native_body_clearance']==p[0]['release']=='0','Actual exact variant-specific low-wood profiles; no inferred full body')
 sources=rows(raw,'STUDIO_HANAMI_BC_SOURCE');require(len(sources)==2 and {x['variant']for x in sources}=={'1','2'},'Actual exact B/C source rows')
 for x in sources:
  require(x['bones']==('930'if x['variant']=='1'else'359') and x['branches']==('176'if x['variant']=='1'else'56') and x['native_scale']==x['source_profile_and_test_floor']=='1'and x['world_pending']=='1','Actual original source dimensions/rig')
 stock=rows(raw,'STUDIO_HANAMI_CGAP_STOCK');require(len(stock)==1,'One immutable prepared stock');g=stock[0]
 require(g['valid']==g['new_stock']==g['world_pending']=='1' and g['canonical_replaced']=='0' and int(g['canonical_a'])>int(g['canonical_b'])>0 and int(g['canonical_c'])==0,'Actual preserved mature majority, no canonical C substitution')
 seq=[int(g[k])for k in ('sampled','habitat','seat','canopy','ground','farclear','nearclear','candidate')]
 require(all(x>=y for x,y in zip(seq,seq[1:])) and int(g['accepted'])>0 and int(g['accepted'])+int(g['budget_rejected'])==seq[-1],'Actual tiered habitat and bounded stock accounting')
 candidate=rows(raw,'STUDIO_HANAMI_CGAP_CANDIDATE');registered=rows(raw,'STUDIO_HANAMI_CGAP_REGISTERED');native=rows(raw,'STUDIO_HANAMI_BC_INSTANCE')
 require(len(candidate)==int(g['accepted']) and len({x['id']for x in candidate})==len(candidate),'Actual unique candidate roster')
 c={x['id']:x for x in candidate};require(max(Counter(x['tile']for x in candidate).values())<=2,'Actual two-per-tile cap')
 def valid_row(x):
  return all(math.isfinite(float(x[k]))and float(x[k])>=.23 for k in ('canopy','ground')) and x['native_scale']==x['new_stock']=='1' and x['canonical_replaced']=='0'
 require(all(valid_row(x)and x['actual_registered']=='0'for x in candidate),'Planned only, not native instances')
 for x in registered:
  require(x['id']in c and valid_row(x)and x['actual_tile_registration']==x['actual_exact_id_pose']==x['actual_collider']=='1' and x['source'].endswith('SK_Yoshino_Cherry_01_C.SK_Yoshino_Cherry_01_C') and all(x[k]==c[x['id']][k]for k in ('tile','xy_m','canopy','ground')),'Exact actual registered C ID/pose/habitat matches frozen roster')
 C=[];B=[]
 for x in native:
  require(x['variant']in ('1','2') and all(x[k]=='1'for k in ('actual_pose','actual_root','native_scale','exact_capsule_offset','actual_trunk_query','actual_world_query','no_nav'))and x['root_ring']=='8'and x['mesh_query']=='0'and 3<=int(x['actual_bark_contacts'])<=1024 and 0<=float(x['max_contact_cm'])<=2.5,'Actual native terrain/root/world capsule contact')
  if x['variant']=='2':require(x['old_role']=='26'and x['id']in c and x['tile']==c[x['id']]['tile'],'No C replacement of canonical source role');C.append(x)
  else:require(x['old_role']=='24'and x['old_variant']=='0','Actual B permitted A visual replacement on same root');B.append(x)
 require(Counter((x['tile'],x['id'])for x in registered)==Counter((x['tile'],x['id'])for x in C),'Every registered juvenile corresponds exactly to actual native root/contact record')
 return dict(status='ACTUAL_B_C_NEW_JUVENILE_SCOPE_PENDING_ROUTE_VISUAL'if B and C else'HOLD_ACTUAL_B_C_NOT_BOTH_REGISTERED',raw_sha256=sha(Path(log)),source=sources,stock=g,planned_count=len(c),actual_unique_b=len({x['id']for x in B}),actual_unique_c=len({x['id']for x in C}),actual_b_visits=len(B),actual_c_visits=len(C),actual_c_registered=registered,actual_native_contacts=native,all_planned_world_registered=len({x['id']for x in C})==len(c),actual_full_route=False,actual_native_walk_terminal=bool(rows(raw,'STUDIO_HANAMI_NATIVE_WALK_PASS')),actual_visual=False,actual_motion=False,release=False)
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('log',type=Path);p.add_argument('out',type=Path);a=p.parse_args();require(not a.out.exists(),'Fresh scoped evidence');a.out.write_text(json.dumps(inspect(a.log),indent=2))
