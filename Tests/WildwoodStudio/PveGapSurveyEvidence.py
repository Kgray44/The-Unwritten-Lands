"""Strict actual native read-only PVE survey log, no placement admission."""
import re,math
from pathlib import Path

def fields(s):return dict(re.findall(r'(\w+)=([^\s]+)',s))
def inspect(log):
 text=Path(log).read_text(encoding='utf-8',errors='replace')
 rows=[fields(x)for x in re.findall(r'STUDIO_PVE_GAP_CANDIDATE ([^\r\n]+)',text)]
 stations=[fields(x)for x in re.findall(r'STUDIO_PVE_GAP_STATION ([^\r\n]+)',text)]
 summary=[fields(x)for x in re.findall(r'STUDIO_PVE_GAP_SURVEY PASS ([^\r\n]+)',text)]
 if len(rows)!=100 or len(stations)!=4 or len(summary)!=1 or 'STUDIO_COVERAGE FAIL' in text:raise ValueError('actual survey incomplete')
 if {int(x['station'])for x in stations}!=set(range(4)):raise ValueError('actual station set')
 if len({x['id']for x in rows})!=100 or len({x['xy']for x in rows})!=100:raise ValueError('duplicate candidate identity')
 for r in rows:
  if any(r[k]!='0'for k in ('placement','collision_qualified','route_clearance_proven')):raise ValueError('unsupported admission')
  if r['result'] not in {'habitat','dry_root_ring','halo_or_existing_art','native_clearance','physical_overlap','geometric_candidate_pending_route_and_collider'}:raise ValueError('unknown actual reason')
  if r['result']=='geometric_candidate_pending_route_and_collider' and (float(r['crown_edge_m'])<.5*math.hypot(9.49954224,8.94614136)+.50-0.0000005 or float(r['physical_edge_m'])<1.5 or int(r['live_rows'])<=0):raise ValueError('candidate lacks actual clearance')
 total=0
 for s in stations:
  selected=[r for r in rows if r['station']==s['station']]
  count=sum(r['result']=='geometric_candidate_pending_route_and_collider'for r in selected);total+=count
  if len(selected)!=25 or s['checked']!='25' or int(s['geometric'])!=count or s['actual_live']!='1' or any(s[k]!='0'for k in ('terrain_mutation','asset_loaded','route_clearance_proven','collision_qualified','placement')):raise ValueError('actual station mismatch')
 s=summary[0]
 if s['stations']!='4' or s['checked']!='100' or int(s['geometric'])!=total or any(s[k]!='0'for k in ('terrain_mutation','placement','collision_qualified','release')):raise ValueError('actual summary mismatch')
 return dict(status='ACTUAL_READONLY_GEOMETRIC_GAP_SURVEY_PENDING_ROUTE_AND_COLLISION',surveyed=100,geometric=total,candidates=[r for r in rows if r['result']=='geometric_candidate_pending_route_and_collider'],release_eligible=False)
