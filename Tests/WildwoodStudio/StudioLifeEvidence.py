"""Actual local sole/root/debris proof. Reject missing motion, not just a palette.
No claim about optical quality, physics of living trees, or save persistence.
"""
import re
from collections import Counter
CODES={404:'BirchTorn',405:'NeedleCast',407:'ForkedTwig',408:'StormStick',409:'BarkScroll'}
def inspect(text):
    starts=re.findall(r'STUDIO_LIFE_BEGIN exact_sources=(\d+) dust_owner=(\d+)',text)
    ends=re.findall(r'STUDIO_LIFE_END active=(\d+) resting=(\d+) tiles=(\d+) dust_owner=(\d+)',text)
    if not starts or len(starts)!=len(ends) or any(s!=('5','1') for s in starts) or any(e!=('0','0','0','0') for e in ends):
        raise ValueError('Missing real complete lifecycle/asset owner')
    sources=re.findall(r'STUDIO_LIFE_SOURCE code=(\d+) path=(\S+) material=(\S+) exact=1',text)
    counted=Counter()
    for code,path,material in sources:
        code=int(code);name=CODES.get(code)
        if not name or path!=f'/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_{name}.SM_Litter_{name}' or not material.startswith('/Game/'):
            raise ValueError('Unapproved actual loose source')
        counted[code]+=1
    if set(counted)!=set(CODES) or any(v!=len(starts) for v in counted.values()):raise ValueError('Incomplete exact authored palette')
    tiles=re.findall(r'STUDIO_LIFE_TILE tile=(-?\d+),(-?\d+) count=(\d+) planned=(\d+)',text)
    if not tiles or any(not 0<=int(c)<=int(p)<=96 for x,y,c,p in tiles):raise ValueError('Actual ground life tile budget violation')
    soles=re.findall(r'STUDIO_LIFE_SOLE serial=(\d+) side=([01]) physical=1 speed=([.\d]+) landing=([.\d]+) wet=([.\d]+) rain=([.\d]+) groups=(\d+) moved=(\d+) snaps=(\d+) snap_sound=([01]) dust=(\d+) active=(\d+)',text)
    if len(soles)<4:raise ValueError('Insufficient actual sole events')
    moves=0;snaps=0;dust=0
    for serial,side,speed,landing,wet,rain,groups,moved,snap,sound,d,active in soles:
        speed,landing,wet,rain=map(float,(speed,landing,wet,rain))
        groups,moved,snap,sound,d,active=map(int,(groups,moved,snap,sound,d,active))
        if not 0<=snap<=moved<=2 or active>8 or moved>active or (moved and groups<=0) or snap and (wet>=.22 or rain>=.22) or sound>snap or d>5:
            raise ValueError('Invalid actual response accounting')
        moves+=moved;snaps+=snap;dust+=d
    recovery=re.findall(r'GROUND_WITNESS_ROOT_RECOVER index=\d+ heel_error_cm=([.\d]+) peak_bend_rad=([.\d]+) end_bend_rad=([.\d]+)',text)
    if not moves or not recovery or any(float(e)>.02 or float(p)<=0 or float(f)>.001 for e,p,f in recovery):
        raise ValueError('No actual rooted recovery')
    restore=re.findall(r'STUDIO_LIFE_RESTORE index=\d+ settled=[01] actual=([01]) rooted=[01]',text)
    if not restore or any(v!='1' for v in restore):raise ValueError('Actual native source transform restore failed')
    settle=re.findall(r'STUDIO_LIFE_SETTLE index=\d+ rooted=([01]) broken=([01]) actual_delta_or_gap_cm=([.\d]+)',text)
    displaced=sum(1 for r,b,v in settle if r=='0' and b=='0' and float(v)>.02)
    fractured=sum(1 for r,b,v in settle if r=='0' and b=='1' and float(v)>1.)
    if not displaced or (snaps and not fractured):raise ValueError('No actual loose debris displacement or real fracture gap')
    # A count and a gap are insufficient: a snap must be the actual
    # exact authored 407/408 source, from real measured speed/load/adhesion.
    snap_sources=re.findall(r"GROUND_WITNESS_MOVE index=\d+ code=(407|408) mesh=(\S+) speed=([.\d]+) landing=([.\d]+) wet=([.\d]+) rain=([.\d]+) distance=[.\d]+ lift=[.\d]+ broken=1 pieces=2",text)
    if len(snap_sources)!=snaps:raise ValueError("Actual exact fractured twig source count missing")
    for code,path,speed,landing,wet,rain in snap_sources:
        name="ForkedTwig" if code=="407" else "StormStick"
        if path!=f"/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_{name}.SM_Litter_{name}" or max(float(wet),float(rain))>=.22 or (float(speed)+.35*float(landing))/650.<=.44:
            raise ValueError("Actual fracture source/load/adhesion invalid")
    return {'actual_sole_events':len(soles),'actual_moves':moves,'root_recoveries':len(recovery),'loose_displacements':displaced,'fracture_events':snaps,'actual_fracture_gaps':fractured,'actual_fracture_sources':snap_sources,'dust_emitted':dust,'visual_review_required':True,'all_categories_qualified':snaps>0 and dust>0}
