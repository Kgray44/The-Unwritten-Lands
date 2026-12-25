"""Offline actual leaf-overlay endpoint witness; no image/material claims by itself."""
import math
from StudioSurfaceReadbackEvidence import rows,req
AUTHORED={1:(.3505209982395172,.43601399660110474,.5,1.),2:(.515625,.44874998927116394,.31505799293518066,1.)}
ENDPOINTS={'Authored':0,'SpruceNeutral':1,'AspenNeutral':2}
def tint(s):
    v=tuple(map(float,s.split(',')));req(len(v)==4 and all(math.isfinite(x) for x in v),'actual finite RGBA');return v
def same(a,b):return len(a)==len(b) and max(abs(x-y) for x,y in zip(a,b))<.00002
def inspect_alpha(raw,endpoint):
    req(endpoint in ENDPOINTS,'invalid exact endpoint');selected=ENDPOINTS[endpoint]
    seen=set();actual={};mids={1:set(),2:set()}
    for row in rows(raw,'STUDIO_SURFACE_LEAF_TINT'):
        species=int(row['species']);req(species in AUTHORED,'actual unknown leaf species');neutral=species==selected;source=tint(row['authored']);value=tint(row['actual']);mid=int(row['shared_mid']);key=(row['scene'],row['shot'],row['source'],row['slot'])
        req(key not in seen and int(row['neutral'])==int(neutral) and row['parent_exact']=='1' and same(source,AUTHORED[species]) and same(value,(*source[:3],0. if neutral else source[3])),'actual unexpected leaf parameter/identity change');seen.add(key)
        req((mid>0)==neutral,'actual unshared or unexpected MID');mids[species].add(mid);actual[str(key)]=row
    req(actual and all(len(v)<=1 for v in mids.values()),'actual shared-leaf proof incomplete')
    if selected:req(len(mids[selected])==1 and 0 not in mids[selected],'target species not actually rendered')
    return {'endpoint':endpoint,'actual_bindings':actual,'shared_mid_ids':{str(k):sorted(v) for k,v in mids.items()},'release_eligible':False,'rendered_color_qualified':False}
