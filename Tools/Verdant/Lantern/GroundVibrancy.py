"""Source-only ecology composition over the reviewed private V2 ground graph.

No image-grade, lighting or exposure changes. Restore the existing landscape's
habitat-sensitive litter/moss layers *under* actual scan pigment and relief.
"""
from hashlib import sha256
import re
from GroundTreatment import derive, SOURCE_CODE_SHA, RUNTIME_CODE_SHA as V2_CODE_SHA

OLD='''    base=lerp(base,lhBase,lhDry);
    rough=lerp(rough,clamp(lhPack.g,.24,.96),lhDry);
    SurfaceAO=lerp(SurfaceAO,lhPack.r,lhDry);
    float2 lhTilt=(vaAxis*lhN.x+vaCross*lhN.y)/max(.52,lhN.z);
    float lhFine=1.-smoothstep(.021,.104,footprint);
    slope=lerp(slope,.25*slope-3.7*lhTilt*clamp(ReliefGain,0.,2.),lhDry*lhFine);'''

LIVING='''    // The V2 late replacement erased the inherited moisture, habitat,
    // canopy litter and moss composition across most inland cells. Retain
    // those real underlying substrate channels without painting the scan
    // green or modifying weather/exposure. Raised pale mineral remains scan.
    float lhForest = saturate(vkWoods);
    float lhMineral = smoothstep(.48,.76,lhPack.b)*smoothstep(.055,.15,lhBase.b);
    float lhGrowth = smoothstep(.22,.72,.38*vkDamp + .20*green + .24*lhForest
                         + .16*vlSite.z + .16*field.x - .23*veTalus);
    float lhShed = smoothstep(.20,.76,.48*lhForest + .23*humus
                       + .24*max(vlSite.x,vlSite.y) - .15*vkOpen + .14*field.y);
    float lhHold = min(.58,.06 + .48*max(lhGrowth,lhShed) + .12*min(lhGrowth,lhShed))
                   *(1.-.82*lhMineral)*saturate(LanternEcology);
    float lhScan = lhDry*(1.-lhHold);
    // Same coverage for all PBR channels. The original surface's response
    // is retained wherever genuine canopy/ecology wants organic substrate.
    // Zero is an exact V2 control. All real shore and wetness logic follows.
    base=lerp(base,lhBase,lhScan);
    rough=lerp(rough,clamp(lhPack.g,.24,.96),lhScan);
    SurfaceAO=lerp(SurfaceAO,lhPack.r,lhScan);
    float2 lhTilt=(vaAxis*lhN.x+vaCross*lhN.y)/max(.52,lhN.z);
    float lhFine=1.-smoothstep(.021,.104,footprint);
    slope=lerp(slope,.25*slope-3.7*lhTilt*clamp(ReliefGain,0.,2.),lhScan*lhFine);'''


def apply_living(v2):
    if v2.count(OLD)!=1 or 'LanternEcology' in v2:
        raise ValueError('Expected exact private V2 composition')
    head=v2.split(OLD)[0]
    for name in ('vkWoods','vkDamp','green','vlSite','field','veTalus','humus','vkOpen'):
        if not re.search(r'\b'+name+r'\b',head):
            raise ValueError('Missing canonical substrate input '+name)
    return v2.replace(OLD,LIVING)


def derive_living(stock):
    stock=stock.replace('\r','')
    if sha256(stock.encode()).hexdigest()!=SOURCE_CODE_SHA:
        raise ValueError('Stock shader source changed')
    v2=derive(stock)
    if sha256(v2.encode()).hexdigest()!=V2_CODE_SHA:
        raise ValueError('V2 shader changed')
    return apply_living(v2)


def smooth(lo,hi,x):
    x=max(0,min(1,(x-lo)/(hi-lo)))
    return x*x*(3-2*x)


def hold(woods,damp,green,moisture,field_x,talus,humus,litter,open_,field_y,height,blue,ecology=1):
    """Portable witness of the exact bounded blend equations in HLSL."""
    woods=max(0,min(1,woods)); ecology=max(0,min(1,ecology))
    mineral=smooth(.48,.76,height)*smooth(.055,.15,blue)
    growth=smooth(.22,.72,.38*damp+.20*green+.24*woods+.16*moisture+.16*field_x-.23*talus)
    shed=smooth(.20,.76,.48*woods+.23*humus+.24*litter-.15*open_+.14*field_y)
    return min(.58,.06+.48*max(growth,shed)+.12*min(growth,shed))*(1-.82*mineral)*ecology
