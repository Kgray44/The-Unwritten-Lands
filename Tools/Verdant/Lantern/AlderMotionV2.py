"""Source-authentic bounded fallback for genuinely tiny static seedlings.
Actual private V1 source graph and branch mask remain unchanged; this only
bounds excessive original author displacement measured in 262. Not a native
test result and not a substitute for skeletal broadleaf motion.
"""
import math,hashlib
from AlderMotion import SHADER as V1,controls,offset,clamp,smooth
OLD_RETURN="return WindRatio>0.0 ? bend*AuthorWPO+fine : float3(0,0,0);"
NEW_RETURN=r"""
// Smooth height-relative limit: preserve the actual authored direction and
// independent crown phase, but prevent tiny seedlings folding horizontally
// in moderate wind. No hard discontinuity, and root remains exactly anchored.
float relativeMax=lerp(0.11,0.04,smoothstep(100.0,1000.0,height));
float cap=max(0.0001,height*relativeMax*(0.2+0.8*energy)*bend);
float3 authored=bend*AuthorWPO;
float ratio=length(authored)/cap;
float3 bounded=authored*rsqrt(1.0+ratio*ratio);
return WindRatio>0.0 ? bounded+fine : float3(0,0,0);
""".strip()
assert V1.count(OLD_RETURN)==1
V2=V1.replace(OLD_RETURN,NEW_RETURN)
V1_SHA=hashlib.sha256(V1.encode()).hexdigest()
V2_SHA=hashlib.sha256(V2.encode()).hexdigest()
def bounded_offset(local_position,bottom,height,radius,source_branch_mask,wind_ratio,author_wpo,direction,time,seed):
    if wind_ratio<=0:return (0.,0.,0.)
    x,y,z=local_position
    bend,_=controls(z,bottom,height,math.hypot(x,y)/max(1.,radius),source_branch_mask,wind_ratio)
    cap=max(.0001,height*(.11+(.04-.11)*smooth(100.,1000.,height))*(.2+.8*clamp(wind_ratio,0.,2.)*.5)*bend)
    author=tuple(bend*v for v in author_wpo)
    strength=1./math.sqrt(1.+sum(v*v for v in author)/(cap*cap))
    fine=offset(local_position,bottom,height,radius,source_branch_mask,wind_ratio,(0.,0.,0.),direction,time,seed)
    return tuple(v*strength+f for v,f in zip(author,fine))
