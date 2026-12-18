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
    if len(sys.argv)>1:
        dxcheck(sys.argv[1])
