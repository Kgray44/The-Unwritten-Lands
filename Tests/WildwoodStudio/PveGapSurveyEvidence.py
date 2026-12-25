"""Strict actual native read-only PVE survey log, no placement admission."""
import re,math
from pathlib import Path

def fields(s):return dict(re.findall(r'(\w+)=([^\s]+)',s))
def inspect(log):
 text=Path(log).read_text(encoding='utf-8',errors='replace')
 rows=[fields(x)for x in re.findall(r'STUDIO_PVE_GAP_CANDIDATE ([^\r\n]+)',text)]
 halos=[fields(x)for x in re.findall(r'STUDIO_PVE_GAP_HALO ([^\r\n]+)',text)]
 stations=[fields(x)for x in re.findall(r'STUDIO_PVE_GAP_STATION ([^\r\n]+)',text)]
 summary=[fields(x)for x in re.findall(r'STUDIO_PVE_GAP_SURVEY PASS ([^\r\n]+)',text)]
 if len(rows)!=100 or len(stations)!=4 or len(summary)!=1 or 'STUDIO_COVERAGE FAIL' in text:raise ValueError('actual survey incomplete')
 if {int(x['station'])for x in stations}!=set(range(4)):raise ValueError('actual station set')
 if len({x['id']for x in rows})!=100 or len({x['xy']for x in rows})!=100:raise ValueError('duplicate candidate identity')
 for r in rows:
  if any(r[k]!='0'for k in ('placement','collision_qualified','route_clearance_proven')):raise ValueError('unsupported admission')
  if r['result'] not in {'habitat','dry_root_ring','halo_or_existing_art','native_clearance','physical_overlap','geometric_candidate_pending_route_and_collider'}:raise ValueError('unknown actual reason')
  if r['result']=='geometric_candidate_pending_route_and_collider' and (float(r['crown_edge_m'])<.5*math.hypot(9.49954224,8.94614136)+.50-0.0000005 or float(r['physical_edge_m'])<1.5 or int(r['live_rows'])<=0):raise ValueError('candidate lacks actual clearance')
 lookup={}
 for h in halos:
  k=(int(h['station']),tuple(map(int,h['tile'].split(','))),int(h['far']))
  if k in lookup or any(h[f] not in ('0','1')for f in ('complete','digest_match')):raise ValueError('actual halo duplicate/invalid')
  lookup[k]=h
 for r in rows:
  if r['result']!='geometric_candidate_pending_route_and_collider':continue
  x,y=map(int,r['xy'].split(','));cx,cy=x//16,y//16;h=[lookup.get((int(r['station']),(cx+dx,cy+dy),far))for far in (0,1)for dx in range(-2,3)for dy in range(-2,3)]
  if any(not q or q['complete']!='1' or q['digest_match']!='1' or q['native_rows']!=q['canonical_rows'] for q in h) or sum(int(q['native_rows'])for q in h)!=int(r['live_rows']):raise ValueError('geometric candidate missing exact native 50-tile halo/count')
 total=0
 for s in stations:
  selected=[r for r in rows if r['station']==s['station']]
  count=sum(r['result']=='geometric_candidate_pending_route_and_collider'for r in selected);total+=count
  if len(selected)!=25 or s['checked']!='25' or int(s['geometric'])!=count or s['actual_live']!='1' or any(s[k]!='0'for k in ('terrain_mutation','asset_loaded','route_clearance_proven','collision_qualified','placement')):raise ValueError('actual station mismatch')
 s=summary[0]
 if s['stations']!='4' or s['checked']!='100' or any(s[k]!='0'for k in ('terrain_mutation','placement','collision_qualified','release')):raise ValueError('actual summary mismatch')
 return dict(status='ACTUAL_READONLY_GEOMETRIC_GAP_SURVEY_PENDING_ROUTE_AND_COLLISION',surveyed=100,geometric=total,candidates=[r for r in rows if r['result']=='geometric_candidate_pending_route_and_collider'],release_eligible=False)
