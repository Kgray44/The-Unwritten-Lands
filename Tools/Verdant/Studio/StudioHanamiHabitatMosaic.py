"""Coherent photo-derived spring/duff/moss habitat mosaics, no pigment gain.
Uses existing 21 scanned PBR maps; all weights normalized and existing rock
preserved. Ground037 is an overgrown soil photo, not a new grass population.
Duff mask is the existing physically seated litter-bed planner's mask.
"""
from StudioHanamiMappedPigment import HLSL as SOURCE,BLOCK,smooth,sat
from StudioDuffBedsMaterial import mask,noise
import math

def weights(w,m,c,r,e,x,y,region,grass,active):
    if len(w)!=7 or any(not math.isfinite(v) or not 0<=v<=1 for v in (*w,m,c,r,e,region,grass,active)) or abs(sum(w)-1)>1e-7:raise ValueError("normalized source habitat")
    g=smooth(.28,.75,region)*active
    shade=smooth(.25,.62,c)
    patch=.75*noise(x+19.5,y-47.2,3.3)+.25*noise(x-21.,y+7.,.9)
    open_core=smooth(.25,.60,grass)*(1-shade)*smooth(.20,.52,m)*(1-smooth(.23,.64,r))*smooth(.30,.52,patch)
    moss_core=shade*smooth(.48,.80,m)*(1-smooth(.22,.64,r))*(1-.55*e)*smooth(.34,.56,noise(x+53.1,y-8.7,2.))
    duff_core=mask(x,y,m,c,r,e)*(1-open_core)
    # Priority of moist moss cores over leaf beds; independent open meadow.
    a=.94*g*open_core;b=.93*g*moss_core*(1-a);d=.93*g*duff_core*(1-a-b)
    q=list(w);rock=q[4];nonrock=1-rock
    for i in (0,1,2,3,5,6):q[i]*=1-a-b-d
    q[6]+=nonrock*a;q[5]+=nonrock*b;q[1]+=nonrock*d
    broad=.85*g*q[3];q[3]-=broad;q[2]+=broad
    return tuple(q)

MOSAIC="""// Coherent source PBR role cores, not a global color alteration.
float HRegion=smoothstep(.28,.75,saturate(StudioMappedHabitat.x))*saturate(StudioMappedPigmentActive);
float HShade=smoothstep(.25,.62,c);
float HOpen=smoothstep(.25,.60,saturate(StudioMappedHabitat.y))*(1.-HShade)*smoothstep(.20,.52,m)*(1.-smoothstep(.23,.64,r))*smoothstep(.30,.52,patch);
float HMoss=HShade*smoothstep(.48,.80,m)*(1.-smoothstep(.22,.64,r))*(1.-.55*e)*smoothstep(.34,.56,field.noiseCell(metres+float2(53.1,-8.7),2.0));
float HDuffHabitat=smoothstep(.18,.48,c)*smoothstep(.16,.48,m)*(1.-smoothstep(.18,.58,r))*(1.-.65*e);
float HDuffNoise=.77*field.noiseCell(metres,2.4)+.23*field.noiseCell(metres,.65);
float HDuffThreshold=1.-.68*HDuffHabitat;
float HDuff=smoothstep(HDuffThreshold-.055,HDuffThreshold+.055,HDuffNoise)*smoothstep(.07,.20,HDuffHabitat)*(1.-HOpen);
float HSpringTransfer=.94*HRegion*HOpen;
float HMossTransfer=.93*HRegion*HMoss*(1.-HSpringTransfer);
float HDuffTransfer=.93*HRegion*HDuff*(1.-HSpringTransfer-HMossTransfer);
float HRemain=1.-HSpringTransfer-HMossTransfer-HDuffTransfer;
SoilW*=HRemain; MossLitterW*=HRemain; LeafW*=HRemain; NeedleW*=HRemain; GreenMossW*=HRemain; SpringCoverW*=HRemain;
SpringCoverW+=(1.-RockW)*HSpringTransfer; GreenMossW+=(1.-RockW)*HMossTransfer; MossLitterW+=(1.-RockW)*HDuffTransfer;
float HBroad=.85*HRegion*NeedleW; NeedleW-=HBroad; LeafW+=HBroad;
"""
assert SOURCE.count(BLOCK)==1
HLSL=SOURCE.replace(BLOCK,MOSAIC,1)
