"""Compile custom HLSL bodies with an installed DXC. Does not exercise UE bindings."""
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(root/"Tools/Verdant/Arbor"),str(root/"Tools")]
import Tissue
import MapleTissue
import FloorTissue
import NeedleTissue
import BirchTissue


# Provide only the pin signatures and transform fields used by the snippets.
VERTEX = """
struct FDFMatrix {float4x4 M; float3 PostTranslation;};
cbuffer ParametersTest {
    FDFMatrix Parameters;
    float3 Wind;
    float Clock, Epoch, Response, Randomness;
    float3 EyeCm;
    float HeightCm, Compliance, ShaftLockCm;
};
FDFMatrix GetInstanceToWorldDF(FDFMatrix value) {return value;}
float3 Offset(float3 LocalCm, float Flex) {
%s
}
float4 main(float4 p : POSITION) : SV_POSITION {
    return float4(p.xyz+Offset(p.xyz,p.w),1.);
}
"""

PIXEL = """
cbuffer ParametersTest {
    float Facing, Transmission, Wetness, PlateDepth, Randomness;
};
float Alpha(float2 UV) {
%s
}
float3 Surface(float2 UV, float3 Pigment, out float3 Glow, out float3 Fibre, out float Grain) {
%s
}
float4 main(float2 uv : TEXCOORD0, float3 pigment : COLOR) : SV_TARGET {
    float3 glow,fibre;
    float grain;
    float3 color = Surface(uv,pigment,glow,fibre,grain);
    return float4(color+glow+fibre*grain, Alpha(uv));
}
"""


def compile_bodies(dxc):
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/"Tissue.hlsl"
        for tissue in (Tissue,MapleTissue,FloorTissue,NeedleTissue,BirchTissue):
            declarations = ["float "+n+";" for n in getattr(tissue,"SCALARS",())]
            declarations.extend("float3 "+n+";" for n in getattr(tissue,"VECTORS",()))
            vertex = "\n".join(declarations)+"\n"+(VERTEX % tissue.SWAY)
            pixel = PIXEL % (getattr(tissue,"MASK","return 1.;"),tissue.SURFACE)
            if tissue is NeedleTissue:
                pixel = ("Texture2D Needles; SamplerState NeedlesSampler;\n"
                         "#define Texture2DSample(t,s,p) t.Sample(s,p)\n")+pixel
            for target,source in (("vs_6_6",vertex),("ps_6_6",pixel)):
                path.write_text(source,encoding="utf8")
                subprocess.run([dxc,"-T",target,"-E","main","-HV","2021","-WX",
                                "-Fo",str(path.with_suffix(".dxil")),str(path)],check=True)
                print("PASS",tissue.__name__,target)


if __name__=="__main__":
    compile_bodies(sys.argv[1] if len(sys.argv)>1 else "dxc")
