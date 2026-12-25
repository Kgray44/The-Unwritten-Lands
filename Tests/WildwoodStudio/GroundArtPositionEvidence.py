"""Read-only actual accepted ground accents. This is not image/motion proof."""
import math,re,collections
ROW=r"STUDIO_GROUND_ACCENT_POSITION tile=(-?\d+),(-?\d+) role=(2[012]) variant=(\d+) id=([a-f0-9]{16}) source=(\S+) group_id=(\d+) index=(\d+) xy_m=([+-]?[.\d]+),([+-]?[.\d]+) heel_cm=([+-]?[.\d]+),([+-]?[.\d]+),([+-]?[.\d]+) floor_cm=([+-]?[.\d]+),([+-]?[.\d]+),([+-]?[.\d]+) embed_cm=([.\d]+) error_cm=([.\d]+) rooted=([01]) wpo=([01]) query=0 native=1 optical_motion=0"
TILE=r"STUDIO_GROUND_ACCENT_TILE tile=(-?\d+),(-?\d+) branch=(\d+) tuft=(\d+) broadleaf=(\d+) admitted=(\d+) rejected=(\d+) pending_visual=1(?: added=(\d+) replacements=(\d+))?"
CONTACT=r"STUDIO_GROUND_ACCENT_CONTACT group_id=(\d+) index=(\d+) source=(\S+) sole_cm=([+-]?[.\d]+),([+-]?[.\d]+),([+-]?[.\d]+) rooted=1 proxy=1 root_inputs=1 optical_motion=0"
def inspect_positions(raw,receipt):
    """Require complete actual positions and same-section signed tile counts."""
    records=receipt["records"];expected={}
    for r,offset,n in ((20,0,3),(21,3,5),(22,8,5)):
        for v,row in enumerate(records[offset:offset+n]):
            package=row[0];expected[(r,v)]=package+"."+package.rsplit("/",1)[1]
    unique={};pending={};per_tile={};events=0;native_groups={};contacts=[]
    for line in raw.splitlines():
        if "STUDIO_GROUND_ACCENT_POSITION " in line:
            m=re.search(ROW,line)
            if not m:raise ValueError("Malformed actual ground accent position")
            tx,ty,r,v=map(int,m.groups()[:4]);identity,source=m.group(5,6);group,index=map(int,m.groups()[6:8])
            x,y,hx,hy,hz,fx,fy,fz,embed,error=map(float,m.groups()[8:18]);root,wpo=map(int,m.groups()[18:])
            if group<=0 or index<0 or (r,v) not in expected or source!=expected[(r,v)] or (math.floor(x/16),math.floor(y/16))!=(tx,ty) or max(abs(hx-fx),abs(hy-fy))>.1 or abs(hz-fz+embed)>1.0002 or error>1.0002 or (root,wpo)!=(int(r!=20),int(r!=20)):raise ValueError("Actual position source/contact/seat mismatch")
            row=(tx,ty,r,v,source,x,y,hx,hy,hz,fx,fy,fz,embed,error,root,wpo)
            if identity in pending or pending and next(iter(pending.values()))[:2]!=(tx,ty):raise ValueError("Duplicate/interleaved accepted stable IDs")
            if identity in unique and unique[identity]!=row:raise ValueError("Actual stable ID position changed on reentry")
            pending[identity]=row;unique[identity]=row;events+=1;native_groups[(group,index)]=(identity,source,fx,fy,fz,root)
        if "STUDIO_GROUND_ACCENT_CONTACT " in line:
            c=re.search(CONTACT,line)
            if not c:raise ValueError("Invalid actual rooted contact proxy/input proof")
            key=(int(c[1]),int(c[2]));source=c[3];point=tuple(map(float,c.groups()[3:]))
            matched=native_groups.get(key)
            if not matched or matched[1]!=source or matched[-1]!=1 or math.hypot(point[0]-matched[2],point[1]-matched[3])>100.:
                raise ValueError("Actual contact not linked to exact prior native position")
            contacts.append(matched[0])
        if retired:=re.search(r"STUDIO_ART_RETIRE tile=(-?\d+),(-?\d+) canopy=0",line):
            tile=tuple(map(int,retired.groups()))
            native_groups={key:value for key,value in native_groups.items() if unique[value[0]][:2]!=tile}
        if t:=re.search(TILE,line):
            tx,ty,b,g,c,n,_=map(int,t.groups()[:7]);added,replaced=tuple(map(int,t.groups()[7:])) if t[8] is not None else (n,0)
            actual=tuple(sum(row[2]==role for row in pending.values()) for role in (20,21,22))
            if actual!=(b,g,c) or n!=len(pending) or any(row[:2]!=(tx,ty) for row in pending.values()) or added>12 or replaced>24 or n!=added+replaced:raise ValueError("Actual accepted position count != tile ownership")
            tile=(tx,ty);ids=tuple(sorted(pending))
            if tile in per_tile and per_tile[tile]!=ids:raise ValueError("Reentry actual accepted position IDs changed")
            per_tile[tile]=ids;pending={}
    if pending or not per_tile or not unique:raise ValueError("No complete actual position coverage")
    # Rank real close candidates, not synthetic placement or a render claim.
    # Same role pairs within 3m aid a genuine macro detail shot. Caller must
    # validate an actual dry footing/camera corridor and segment real mesh.
    clusters=[]
    for identity,row in unique.items():
        near=sorted((math.hypot(other[5]-row[5],other[6]-row[6]),key) for key,other in unique.items() if key!=identity)
        neighbors=[key for distance,key in near if distance<=3.]
        clusters.append({"id":identity,"tile":row[:2],"role":row[2],"variant":row[3],"xy_m":row[5:7],"near_other_accent_ids":neighbors,"count_within_3m":1+len(neighbors)})
    clusters.sort(key=lambda q:(-q["count_within_3m"],q["id"]))
    return {"actual_position_events":events,"unique_positions":len(unique),"unique_tiles":len(per_tile),"selected_close_candidate_positions":clusters[:24],"actual_contact_proxy_events":len(contacts),"contact_stable_ids":sorted(set(contacts)),"rendered_motion_contact":"NOT_RUN","release_eligible":False}
