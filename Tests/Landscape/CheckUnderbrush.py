"""Compile both WPOs and compare DXC constant results. No UE/GPU claims."""
import math
from pathlib import Path
import re
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/"Tools/Landscape"))
import Underbrush as brush
from HerbWind import MOTION as original, FIELD, CONTACT_PINS
from FootGrass import SCALARS
import Flora


def vector(v):
    return "float%d(%s)" % (len(v), ",".join(f"{x:.9g}" for x in v))


FRAME = """
struct FDFMatrix { float4x4 M; float3 PostTranslation; };
Texture2D BrushField;
SamplerState BrushFieldSampler;
cbuffer Scene {
    FDFMatrix Transform;
    float3 Wind, BrushGrid, BrushShape, BrushCentre, BrushYield;
    float RainLoad, ShelterResponse;
    float StemClass, Response, Clock, Epoch, Variation;
""" + "\n".join(("float " if k in SCALARS else "float3 ")+k+";" for k in CONTACT_PINS) + """
};
FDFMatrix GetInstanceToWorldDF(uint id) { return Transform; }
float3 motion(float3 LocalCm, uint Parameters) {
"""

MAIN = """
}
float4 main(float3 p:POSITION):SV_Position { return float4(p+motion(p,0),1.); }
"""


def compile_shader(folder, compiler, text, profile="vs_6_0"):
    source = folder/"brush.hlsl"
    source.write_text(text, encoding="ascii")
    return subprocess.check_output([compiler, "-WX", "-O3", "-T", profile, "-E", "main", str(source)], text=True)


def probe(folder, compiler, code, stem, shape, *, vertex=None, wind=(0, 0, 0),
          grid=0., pixel=(0, 0, 0, 0), wet=0., response=1., clock=3.5,
          grade=0., scale=(1., 1., 1.), feet=(), stamps=(), no_area=False, centre=(0.,0.), axes=None, bias=(1.,1.,1.)):
    """Specialise the same vertex program. Only the frame, pins and sampled texel
    are constants. Fail if any requested output was not actually folded by DXC.
    Foot tuple = world offset cm xyz, pressure, heading xy.
    """
    c = 1/math.hypot(grade, 1.)
    s = grade*c
    x, y, z = scale
    frame = (x,0,0,0, 0,c*y,s*y,0, 0,-s*z,c*z,0, 0,0,0,1)
    if axes is not None:
        frame = (*axes[:3],0.,*axes[3:6],0.,*axes[6:9],0.,0.,0.,0.,1.)
    vertex = vertex if vertex is not None else (0., 0., shape[2])
    origin = (1340., -130., 120.)
    pins = dict(BrushYield=bias, StemClass=stem, Wind=wind, BrushShape=shape, BrushCentre=(*centre,.35*shape[2]), BrushGrid=(*origin[:2], grid),
                RainLoad=wet, ShelterResponse=.61, Epoch=0., Clock=clock, Variation=.4,
                Response=response, LocalCm=vertex)
    for name, points in (("Leg", feet), ("Print", stamps)):
        pins["Grass"+name+"Count"] = len(points)
        for i in range(8):
            u,v,h,weight,a,b = points[i] if i < len(points) else (0.,)*6
            pins[f"Grass{name}{i}"] = (origin[0]+u, origin[1]+v, weight)
            pins[f"Grass{name}Dir{i}"] = (a, b, origin[2]+h)
    pts = feet + stamps
    if pts and not no_area:
        lo, hi = zip(*[(min(axis),max(axis)) for axis in list(zip(*pts))[:2]])
        pins["GrassArea"] = (*(origin[i]+.5*(lo[i]+hi[i]) for i in range(2)), math.dist(lo,hi)/2+1)
    else:
        pins["GrassArea"] = (0.,)*3
    prefix = """
struct FDFMatrix { float4x4 M; float3 PostTranslation; };
FDFMatrix GetInstanceToWorldDF(uint id) {
    FDFMatrix f;
    f.M=float4x4("""+",".join(f"{a:.9g}" for a in frame)+""");
    f.PostTranslation="""+vector(origin)+""";
    return f;
}
float3 motion() {
    uint Parameters=0;
"""
    for name,value in pins.items():
        prefix += f"float3 {name}={vector(value)};\n" if isinstance(value, tuple) else f"float {name}={value};\n"
    code = code.replace("[loop]", "[unroll]").replace(
        "BrushField.SampleLevel(BrushFieldSampler,(localM*.5+256.5)/513.,0.)", vector(pixel))
    ir = compile_shader(folder, compiler, prefix+code+MAIN.replace("p+motion(p,0)", "motion()"))
    values = re.findall(r"call void @dx.op.storeOutput.f32\(.+?, float ([^)]*)\)", ir)
    assert len(values) == 4, values
    def number(a):
        return struct.unpack(">d", bytes.fromhex(a[2:]))[0] if a.startswith("0x") else float(a)
    out = tuple(map(number, values))
    assert all(map(math.isfinite, out)) and out[3] == 1.
    return out[:3]


def spread(name):
    points = [pt for k in range(len(Flora.lod_sizes(name))) for pt in Flora.model(name, k).points]
    x, y, z = zip(*points)
    return ((max(x)-min(x))*.5, (max(y)-min(y))*.5, max(z))


def check(folder, compiler):
    assert len(CONTACT_PINS) == 35
    assert FIELD in brush.MOTION
    assert set(re.findall(r"\bGrass\w+", brush.MOTION)) == set(CONTACT_PINS)
    tail = original[original.index("bend -= up*dot(bend,up);"):]
    assert brush.MOTION.endswith(tail)
    for profile in ("vs_6_0", "vs_6_6"):
        for label, code in (("stock", original), ("candidate", brush.MOTION)):
            ir = compile_shader(folder, compiler, FRAME+code+MAIN, profile)
            samples = ir.count("call %dx.types.ResRet.f32 @dx.op.sampleLevel")
            assert samples == int(label == "candidate")
            print(profile, label, "compile PASS, explicit sample sites", samples)
    zero = (0.,)*3
    breeze = (6.,2.,1.)
    dense = (.57,.26,.62,0.)
    def foot(y, z=0., pressure=1.):
        return (0., y, z, pressure, 1., 0.)
    # Wide envelope is a named synthetic case. Other shapes use source art.
    count = 0
    for kind, cls, box in (("broad",1,(62.,70.,120.)), ("Bilberry",1,spread("Bilberry")),
                           ("Oat",2,spread("Oat")), ("Fern",3,spread("Fern"))):
        def run(code=brush.MOTION, **kw):
            nonlocal count
            count += 1
            result = probe(folder, compiler, code, cls, box, **kw)
            assert math.hypot(*result) <= 36.
            return result
        y = 53. if kind == "broad" else box[1]*.8
        step = (foot(y),)
        before = run(original, feet=step)
        after = run(feet=step)
        assert after[0] > 0 and after[1] < 0, (kind, box, after)
        assert after == run(feet=step, no_area=True)
        if kind == "broad":
            assert before == zero and after[1] < -7.
        low = (.5,.78,.8)
        high = (1.16,1.38,1.30)
        softer = run(feet=step,bias=high)
        stiffer = run(feet=step,bias=low)
        component = 0 if cls==2 else 1
        assert abs(softer[component])>abs(stiffer[component])
        assert run(stamps=step,bias=high)==run(stamps=step,bias=low)
        assert run(wind=breeze,bias=high)==run(wind=breeze,bias=low)
        assert run() == zero
        assert run(feet=step, wind=breeze, response=0.) == zero
        assert run(feet=step, vertex=(0.,0.,-8.)) == zero
        assert run(feet=(foot(-y),))[1] > 0
        assert run(feet=(foot(112.),)) == zero
        assert run(feet=(foot(0.,50.),)) == zero
        assert run(feet=(foot(0.),)*8, stamps=(foot(0.),)*8)[0] > 0.
        assert run(feet=(foot(2.,pressure=0.),)*7+step) == after
        assert run(feet=(foot(y,y*.58),), grade=.58)[1] < 0.
        dry = run(wind=breeze)
        sheltered = run(grid=1., pixel=dense, wind=breeze)
        soaked = run(grid=1., pixel=dense, wet=1., wind=breeze)
        assert math.hypot(*dry)>math.hypot(*sheltered)>math.hypot(*soaked)>0
        assert math.dist(run(original, wind=breeze),dry)<1.e-4
        assert run(grid=0.,pixel=dense,wind=breeze)==dry
        assert run(grid=1.,pixel=dense)==zero
        assert run(wind=breeze,clock=4.)!=dry
        # Shore computes Bend*(1-SmoothStep(.12,1.65,Age)), removed below .005.
        curve = []
        for t in (0.,.4,.8,1.2,1.5,1.65):
            u = min(1.,max(0.,(t-.12)/1.53))
            pressure = 1.-u*u*(3.-2.*u)
            stamps = (foot(4.,pressure=pressure),) if pressure>.005 else ()
            curve.append(math.hypot(*run(stamps=stamps,wet=1.)))
        assert curve[0]>0. and curve==sorted(curve,reverse=True) and curve[-1]==0.
        # A leaf attached partway along a stem must share its affine map.
        pose = dict(grade=-.48,scale=(.86,1.08,.78),feet=(foot(9.,-4.32),),wind=breeze)
        a,b=(4.,2.,6.),(-11.,1.,box[2])
        def mix(p,q):
            return tuple(.6*u+.4*v for u,v in zip(p,q))
        assert math.dist(mix(run(vertex=a,**pose),run(vertex=b,**pose)),run(vertex=mix(a,b),**pose))<.0001
        print(kind, "foot offset %.2f cm, lateral %.3f -> %.3f cm, wind %.3f / %.3f / %.3f cm" %
              (y, before[1], after[1], math.hypot(*dry), math.hypot(*sheltered), math.hypot(*soaked)))
    # Axis extrema and authored padding, centimetres, source catalogues
    # Copse, Vale, Lowbush (Biosphere b25f09b6). Use the long and short
    # sides of asymmetric plants. Keep render padding out of contact.
    for name,cls,lo,hi,pad in [
        ("HazelFan",1,(-55,-40),(66,53,128),22), ("Garnet",1,(-41,-38),(51,60,90),16),
        ("Greywand",1,(-36,-48),(41,51,90),16), ("Bluehill",1,(-24,-38),(47,45,57),11),
        ("Whortle",1,(-9,-11),(15,15,26),8), ("HollowVase",3,(-39,-26),(42,34,33),8),
        ("SpringVase",3,(-25,-36),(26,32,49),11), ("SilverAir",2,(-11,-15),(17,14,56),15)]:
        box = ((hi[0]-lo[0])/2,(hi[1]-lo[1])/2,hi[2])
        mid = ((hi[0]+lo[0])/2,(hi[1]+lo[1])/2)
        for sign,edge in ((1.,hi[1]),(-1.,lo[1])):
            def shin(offset, padding=0.):
                nonlocal count
                count += 1
                point = (mid[0],edge+offset*sign,0.,1.,1.,0.)
                shape = (box[0]+padding,box[1]+padding,box[2])
                return probe(folder,compiler,brush.MOTION,cls,shape,feet=(point,),centre=mid)
            assert shin(18.25)==zero, name
            assert shin(18.25,pad)!=zero, name
            assert sign*shin(-2.)[1]<0., name
        # Static moss alone must not stand in for live rain.
        kwargs = dict(grid=1., wind=breeze, centre=mid)
        count += 2
        assert probe(folder,compiler,brush.MOTION,cls,box,pixel=(0.,0.,1.,0.),**kwargs)==probe(
            folder,compiler,brush.MOTION,cls,box,**kwargs)
    assert probe(folder,compiler,brush.MOTION,0,(46.,46.,80.),feet=(foot(0.),),wind=breeze)==zero
    print("PASS", count+1, "DXC-folded vertices, including stock, no hardware or engine execution")


if __name__ == "__main__":
    with TemporaryDirectory() as directory:
        check(Path(directory), sys.argv[1])
