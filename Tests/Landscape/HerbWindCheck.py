"""CPU bounds and optional DXC syntax check. No UE compilation or GPU claim."""
from pathlib import Path
import math
import sys
from hashlib import sha256
import re
from subprocess import run
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/"Tools"/"Landscape"))
import Flora
import HerbWind as wind
import FootGrass

GROUPS = (("Yarrow", "Fireweed", "Bilberry", "Sapling", "Reed"),
          ("Fescue", "Oat", "Sedge", "Lyme"), ("Fern", "Sorrel"))
CAP = (.15, .17, .14)


def frame_test():
    material = (ROOT/"Content/UnwrittenLands/Landscape/M_Woodland.uasset").read_bytes()
    assert sha256(material).hexdigest() == wind.ORIGINAL
    i = material.index(b"float speed=length(Wind.xy);")
    wind.validate_driver(material[i:material.index(b"\0", i)].decode())
    assert wind.CONTACT_PINS == FootGrass.SCALARS + FootGrass.VECTORS
    assert len(wind.CONTACT_PINS) == 35
    assert set(re.findall(r"\bGrass\w+", wind.MOTION)) == set(wind.CONTACT_PINS)
    assert wind.BRUSH in wind.MOTION and wind.FIELD in wind.MOTION
    assert "Flex" not in wind.MOTION and "LocalCm" not in wind.BRUSH
    assert "speed < .001 && GrassLegCount < .5 && GrassPrintCount < .5" in wind.MOTION
    for group, names in enumerate(GROUPS):
        peak = 0.
        count = 0
        for name in names:
            for lod in range(len(Flora.lod_sizes(name))):
                m = Flora.model(name, lod)
                for x,y,z in m.points:
                    # Chord <= tangent. This bound covers every phase,
                    # slope and force for the full original scale range.
                    arm = math.hypot(1.28*x, 1.28*y, 1.28*1.16*(z+8))
                    peak = max(peak, arm*CAP[group])
                    count += 1
                    if z < -7.4:
                        # Normalized by vertical scale. Even the outside
                        # buried bases must stay under the fitted plane.
                        assert z+math.hypot(x,y)*CAP[group]+.02 < 0
        assert peak < wind.LIMIT_CM
        print("class",group+1,"vertices",count,"chord bound cm",round(peak,3))



def smooth(a, b, x):
    u = min(1., max(0., (x-a)/(b-a)))
    return u*u*(3.-2.*u)


def cross(a, b):
    return tuple(a[i-2]*b[i-1]-a[i-1]*b[i-2] for i in range(3))


def rotate(p, up, force, cap):
    # Double precision reference, positions relative to the common pivot.
    dot = sum(x*y for x,y in zip(force,up))
    v = tuple(x-dot*y for x,y in zip(force,up))
    assert cap>0.
    gain = cap/math.hypot(cap,*v)
    n = tuple(x+gain*y for x,y in zip(up,v))
    n = tuple(x/math.hypot(*n) for x in n)
    axis = cross(up,n)
    first = cross(axis,p)
    second = cross(axis,first)
    div = 1.+sum(x*y for x,y in zip(n,up))
    return tuple(x+y+z/div for x,y,z in zip(p,first,second))


def pressure(d, scale, since):
    # Worst lateral offset on the narrow axis of a still print.
    reach = min(32.,25.*scale)
    sample = d*(1.-reach/math.hypot(d,reach))
    gain = (1.-smooth(.11,1.,(sample/14.)**2))*(1.-smooth(.12,1.65,since))
    if d >= 25.+reach:
        assert gain == 0.
    return gain


def movement():
    # Reference with neutral field cells and a front of .5, not a GPU
    # measurement. Probe the same plant in a breeze, still air and print.
    for i, height in enumerate((100., 55., 35.)):
        cap, up = CAP[i], (0.,0.,1.)
        stem = (0.,0.,height)
        assert rotate(stem,up,(0.,0.,0.),cap) == stem
        rate = (2.76,4.74,3.61)[i]
        gain = (.245,.38,.31)[i]
        speed = 6.32
        drive = speed/(11.+.39*speed)*(.73+.57*.5)*gain
        samples = []
        for frame in range(241):
            t = frame/24.*rate
            x = drive*(.72+.44*math.sin(t)+.12*math.sin(1.83*t))
            y = drive*.61*math.sin(t*.73)
            v = rotate(stem,up,(x,y,0.),cap)
            assert abs(math.hypot(*v)-height)<1.e-10
            samples.append(v)
        span = max(v[0] for v in samples)-min(v[0] for v in samples)
        assert span>.039*height
        for width, vertical in ((.58,.48), (1.,1.), (1.28,1.16), (.8,.28)):
            for d in (0.,8.*width,19.*width,24.5*width,25.+25.*width):
                stamps = [pressure(d,width,k/60.) for k in range(101)]
                assert stamps[-1]==0. and stamps==sorted(stamps,reverse=True)
                if d<=24.5*width:
                    assert stamps[0]>.5
                else:
                    assert stamps[0]==0.
                weight = (.112,.188,.145)[i]
                motion = 4.6*weight*stamps[0]
                p = rotate(stem,up,(motion,0.,0.),cap*min(1.,vertical))
                assert (p[0]>0.) == (d<=24.5*width)
        # Inclined terrain, asymmetric stem and a leaf partway along it.
        # Affine interpolation must agree with the deformed attachment.
        for slope in (-.61,-.1,0.,.61):
            u = (slope/math.hypot(1.,slope),0.,1./math.hypot(1.,slope))
            a,b = ((-20.,10.,0.),(29.,11.,height))
            for f in ((.43,-.51,0.),(-.6,.11,0.),(0.,0.,0.)):
                def place(p):
                    return rotate(p,u,f,cap)
                def joint(x,y):
                    return tuple(q*.42+r*.58 for q,r in zip(x,y))
                assert abs(math.dist(a,b)-math.dist(place(a),place(b)))<1.e-10
                assert math.dist(joint(place(a),place(b)),place(joint(a,b)))<1.e-10
        print("class",i+1,"reference height cm",height,"6.32 m/s neutral span cm",round(span,3))


def dxcheck(binary):
    params = "\n".join(("float " if k in FootGrass.SCALARS else "float3 ")+k+";"
                       for k in wind.CONTACT_PINS)
    code = """
struct FDFMatrix { float4x4 M; float3 PostTranslation; };
cbuffer Frame {
    FDFMatrix Transform; float3 Wind;
    float StemClass, Response, Clock, Epoch, Variation;
""" + params + """
};
FDFMatrix GetInstanceToWorldDF(uint Parameters) { return Transform; }
float3 motion(float3 LocalCm, uint Parameters) {
""" + wind.MOTION + """
}
float4 main(float3 p:POSITION):SV_Position { return float4(p+motion(p,0),1.); }
"""
    with TemporaryDirectory() as out:
        f = Path(out)/"herb.hlsl"
        f.write_text(code,encoding="utf-8")
        for profile in ("vs_6_0","vs_6_6"):
            run([str(binary),"-WX","-T",profile,"-E","main","-Fo",str(f.with_suffix(".dxil")),str(f)],check=True)
            print(profile,"syntax PASS")


if __name__ == "__main__":
    frame_test()
    movement()
    if len(sys.argv)>1:
        dxcheck(sys.argv[1])
