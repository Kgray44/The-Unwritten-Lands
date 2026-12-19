"""Offline DXC probes of the complete WPO on the Breeze137A cadence.

Use measured eye and target XY and six samples nine 24 Hz frames apart.
The clock origins are approximations from the log. Test the entire range
of instance phase, since the measured tree's Variation is not logged.
This is a leader displacement in cm, not a rendered pixel measurement.
"""
from hashlib import sha256
from math import dist, hypot, isfinite
from pathlib import Path
from statistics import median
import struct
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parent))
import CheckUnderbrush as old
import UnderbrushSway as test

ROOT = Path(__file__).resolve().parents[2]
BREEZE = (6., 2., 1.)
HIGH = (12.6, 4.2, 1.)
SHAPE = (30., 30., 210.)
EYE = (-24435.51, -7586.19)
TARGET = (-24982.50, -7528.70)
START = (40+14/24, 91+14/24, 114+16/24)


def windows(folder, compiler, code, start, wind, sheltered=False):
    # DXC constant-folds the original WindField and bend. Only the material
    # inputs and canopy sample are constants. Do not execute GPU commands.
    pixel = (1., 0., 0., 0.) if sheltered else (0.,)*4
    frame = """
struct FDFMatrix { float4x4 M; float3 PostTranslation; };
FDFMatrix GetInstanceToWorldDF(uint id) {
    FDFMatrix f;
    f.M=float4x4(1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);
    f.PostTranslation=""" + old.vector((*TARGET, 0.)) + """;
    return f;
}
float3 motion(float Clock,float Variation) {
    uint Parameters=0;
    float3 LocalCm=float3(0,0,210), BrushShape=float3(30,30,210), BrushCentre=0;
    float3 BrushYield=1, BrushGrid=float3(0,0,1);
    float StemClass=1, Response=1, Epoch=0, ShelterResponse=.61;
""" + f"    float3 Wind={old.vector(wind)}; float RainLoad={int(sheltered)}.;\n"
    for pin in old.CONTACT_PINS:
        frame += ("float " if pin in old.SCALARS else "float3 ")+pin+"=0;\n"
    body = code.replace("[loop]", "[unroll]").replace(
        "BrushField.SampleLevel(BrushFieldSampler,(localM*.5+256.5)/513.,0.)", old.vector(pixel))
    source = frame+body+"\n}\nRWStructuredBuffer<float3> samples;\n[numthreads(1,1,1)] void main(){\n"
    phases = 12
    for i in range(phases):
        for j in range(6):
            source += f"samples[{i*6+j}]=motion({start+j*9/24:.9f},{(i+.5)/phases:.9f});\n"
    ir = old.compile_shader(folder, compiler, source+"}\n", "cs_6_0")
    values = {}
    for line in ir.splitlines():
        if "call void @dx.op.bufferStore.f32" not in line:
            continue
        args = line.split(", ")
        key = int(args[2].split()[-1])
        def value(part):
            n = part.split()[-1]
            return struct.unpack(">d", bytes.fromhex(n[2:]))[0] if n.startswith("0x") else float(n)
        xyz = tuple(map(value, args[4:7]))
        assert all(map(isfinite, xyz)) and hypot(*xyz) < 36.
        values[key] = xyz
    assert set(values) == set(range(6*phases)), len(values)
    normal = dist(EYE, TARGET)
    def lateral(p):
        return ((TARGET[0]-EYE[0])*p[1]-(TARGET[1]-EYE[1])*p[0])/normal
    spans = []
    for i in range(phases):
        x = [lateral(values[i*6+j]) for j in range(6)]
        spans.append(max(x)-min(x))
    return spans


def check(folder, compiler):
    raw = (ROOT/"Content/UnwrittenLands/Landscape/M_Underbrush.uasset").read_bytes()
    base = test.stock.MOTION
    assert sha256(raw).hexdigest() == test.SOURCE and base.encode() in raw
    assert test.MOTION.count(test.SWAY) == 1 and test.MOTION.replace(test.SWAY, "") == base
    assert test.stock.base.LIMIT_CM == 36. and len(old.CONTACT_PINS) == 35
    assert all(old.spread(k)[2] < 150. for k in ("Reed", "Sapling", "Bilberry", "Yarrow", "Fireweed"))
    for profile in ("vs_6_0", "vs_6_6"):
        for label, source in (("base", base), ("sway", test.MOTION)):
            ir = old.compile_shader(folder, compiler, old.FRAME+source+old.MAIN, profile)
            assert ir.count("call %dx.types.ResRet.f32 @dx.op.sampleLevel") == 1
            print(profile, label, "sample sites 1, DXIL assignments",
                  sum(line.startswith("  %") for line in ir.splitlines()))

    mark = ((12., 4., 0., .43, .6, .8),)
    sole = ((0., 7., 0., .72, .6, .8),)
    def at(code, kind=1, height=210., wind=HIGH, **kw):
        return old.probe(folder, compiler, code, kind, (*SHAPE[:2], height), wind=wind, **kw)
    # The gate uses unscaled CPD height even when the instance is stretched.
    for kind, height, wind in ((1, 150., HIGH), (1, 135., HIGH), (2, 210., HIGH), (3, 210., HIGH),
                               (1, 210., BREEZE), (1, 210., (7., 0., 1.)), (1, 210., (0.,)*3)):
        for kwargs in ({}, dict(feet=sole, stamps=mark, wet=.9, grade=.42, scale=(1., 1., 1.12))):
            a, b = (at(code, kind, height, wind, **kwargs) for code in (base, test.MOTION))
            assert a == b, (kind, height, wind, a, b)
    assert at(base, height=150.01) != at(test.MOTION, height=150.01)
    assert at(test.MOTION, response=0.) == at(test.MOTION, wind=(0.,)*3) == (0.,)*3
    assert at(test.MOTION, vertex=(0., 0., -8.), feet=sole, stamps=mark) == (0.,)*3
    assert at(test.MOTION, feet=sole) != at(test.MOTION, stamps=mark) != at(test.MOTION)
    # A single rotation still carries the whole shoot. Check the permitted
    # uniform scales at the maximum profile height, with overlapping contacts.
    for size in (.90, 1.06):
        for kwargs in ({}, dict(feet=sole*8, stamps=mark*8)):
            x, y, z = at(test.MOTION, height=215., scale=(size,)*3, **kwargs)
            arm = 223.*size
            assert abs(hypot(x, y, z+arm)-arm) < .001
            assert hypot(x, y)/(arm+z) <= .150001 and hypot(x, y, z) < 36.

    def span(code, i, shelter=False):
        return windows(folder, compiler, code, START[i], HIGH if i == 1 else BREEZE, shelter)
    first, peak, last = (span(base, i) for i in range(3))
    assert span(test.MOTION, 0) == first and span(test.MOTION, 2) == last
    trial = span(test.MOTION, 1)
    wet_lee = span(test.MOTION, 1, True)
    assert median(wet_lee) < median(trial)
    assert median(trial) > median(peak) > max(median(first), median(last))
    clearer = sum(v > max(a, b, c) for v, a, b, c in zip(trial, first, peak, last, strict=True))
    assert clearer >= 10
    print("Leader lateral spans cm, median of 12 phases, 6 samples per window")
    for label, row in (("ordinary", first), ("high stock", peak), ("high trial", trial),
                       ("ordinary restored", last), ("high trial wet and sheltered", wet_lee)):
        print(label, f"{median(row):.2f}", f"range {min(row):.2f}..{max(row):.2f}")
    print("Above both breeze windows and high stock", clearer, "/ 12. Offline only.")


if __name__ == "__main__":
    with TemporaryDirectory() as tmp:
        check(Path(tmp), sys.argv[1])
