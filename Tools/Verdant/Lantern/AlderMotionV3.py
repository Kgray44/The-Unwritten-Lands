"""Residual young-plant motion: preserve rooted V2 cap, increase local foliage phase."""
from AlderMotionV2 import V2,V2_SHA
from hashlib import sha256
OLD='''float flex=height*0.0034*flutter*sin(phase);
float normal=height*0.0025*flutter*sin(phase*1.37+0.7);'''
NEW='''// Small foliage needs measurable, independent twig/leaf displacement.
// Blend to the prior subtle adult magnitude; the source mask and root stay intact.
float young=1.0-smoothstep(100.0,600.0,height);
float flex=height*lerp(0.0034,0.022,young)*flutter*sin(phase);
float normal=height*lerp(0.0025,0.016,young)*flutter*sin(phase*1.37+0.7);'''
assert V2.count(OLD)==1
V3=V2.replace(OLD,NEW)
V3_SHA=sha256(V3.encode()).hexdigest()
