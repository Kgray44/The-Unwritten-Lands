"""Compile actual embedded surfaces. Check the new graphs against stock inputs."""
from pathlib import Path
import hashlib
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root))
from Tools.Verdant.Sunleaf import SOURCES, surface


def read(name):
    data = (root/"Content/UnwrittenLands/Verdant/Bough"/(name+".uasset")).read_bytes()
    codes = [x.decode().replace("\r","") for x in re.findall(rb"[ -~\n\r\t]{60,}",data)]
    base, = [x for x in codes if "Glow =" in x]
    wind, = [x for x in codes if "BoughSway" in x and "motion.xy" in x]
    return hashlib.sha256(data).hexdigest(), base, wind


def verify(dxc, authored):
    with tempfile.TemporaryDirectory() as folder:
        for species,(digest,*_) in SOURCES.items():
            sha,original,wind = read("M_Bough"+species)
            assert sha == digest
            change = surface(species,original)
            if authored:
                _,actual,motion = read("M_Sunleaf"+species)
                assert change == actual and motion == wind
            hlsl = Path(folder)/(species+".hlsl")
            hlsl.write_text("""
#define Texture2DSample(T,S,U) T.Sample(S,U)
Texture2D Needles;
SamplerState NeedlesSampler;
cbuffer Plant {
 float4 Pigment;
 float Facing, Randomness, Transmission, Wetness, PlateDepth, LeafChroma;
};
float3 tissueColour(float2 UV, out float3 Glow, out float3 Fibre, out float Grain) {
""" + change + """
}
float4 main(float2 uv:TEXCOORD):SV_Target {
 float3 g,n; float r;
 float3 c=tissueColour(uv,g,n,r);
 return float4(c+g+n,r);
}
""",encoding="ascii")
            for profile in ("ps_6_0","ps_6_6"):
                subprocess.run([dxc,"-T",profile,"-E","main","-Fo",str(hlsl.with_suffix(".dxil")),str(hlsl)],check=True)
            print(species,hashlib.sha256(change.encode()).hexdigest(),"PASS")


if __name__=="__main__":
    verify(sys.argv[1],"--authored" in sys.argv)
