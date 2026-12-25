"""Optional native Rosewater geographic point survey; no travel, reveal or release proof."""
import math,re

def req(ok,why):
 if not ok:raise ValueError(why)

def inspect(raw):
 def fields(line):return dict(re.findall(r"(\w+)=([^\s]+)",line))
 rows=[fields(l)for l in raw.splitlines()if "STUDIO_HANAMI_GEOGRAPHY_SURVEY_POINT "in l]
 terminal=[fields(l)for l in raw.splitlines()if "STUDIO_HANAMI_GEOGRAPHY_SURVEY_RESULT "in l]
 names={"IslandCrown","IslandLanding","Meadow","Ridge"}|{f"IslandRing{i:02d}"for i in range(16)}|{f"{k}{i:02d}"for k in("Inlet","Outlet")for i in range(5)}
 req(len(rows)==len(names)==30 and {x["name"]for x in rows}==names and len(terminal)==1,"Exact all actual survey points")
 t=terminal[0];req(t["points"]=="30" and t["ring"]=="16" and t["dry"]=="4" and t["inlet"]==t["outlet"]=="5" and t["pass"]=="1" and t["physical_point_samples_only"]=="1" and all(t[k]=="0"for k in("walk_access","island_tree","optical_reveal","flow_solved","release")),"Exact physical point scope and terminal")
 by={x["name"]:x for x in rows};ring=[];seen=set()
 for k,x in by.items():
  wet=k.startswith(("IslandRing","Inlet","Outlet"));pos=tuple(map(float,x["xy_m"].split(",")));req(len(pos)==2 and all(math.isfinite(v)for v in pos) and pos not in seen,"Distinct actual point");seen.add(pos)
  numeric=tuple(float(x[v])for v in("height_m","water_m","depth_m","grade","water_mesh_error_cm","terrain_error_cm","owner_error_cm","water_contact_error_cm"))
  req(all(math.isfinite(v)for v in numeric) and all(0<=v<=1.5 for v in numeric[4:]) and x["expected_wet"]==x["actual_wet"]==x["actual_contact"]==str(int(wet)) and x["actual_collision"]==x["pass"]=="1" and x["access_qualified"]=="0","Actual terrain/collision/contact agreement")
  req((numeric[2]>.20 and int(x["native_water_faces"])>0)if wet else (0<=numeric[2]<=.001 and int(x["native_water_faces"])==0),"Actual registered water triangle inclusion/exclusion")
  if k.startswith("IslandRing"):ring.append(numeric[1])
 req(max(ring)-min(ring)<=.030001,"Island wet ring at one lake stage")
 for kind,sign in (("Inlet",1),("Outlet",-1)):
  stages=[float(by[f"{kind}{i:02d}"]["water_m"])for i in range(5)]
  req(all(sign*(b-a)>=-.015001 for a,b in zip(stages,stages[1:])),"Actual ordered sampled stage "+kind)
 return dict(status="ACTUAL_ROSEWATER_GEOGRAPHIC_POINT_SURVEY_PASS",points=by,wet_ring_samples=16,dry_land_samples=4,inlet_samples=5,outlet_samples=5,continuous_topology_qualified=False,walk_access_qualified=False,island_tree_qualified=False,optical_reveal_qualified=False,discharge_qualified=False,release_eligible=False)
