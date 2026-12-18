"""DXC syntax checks for original custom nodes, independent of Unreal material permutations."""
from argparse import ArgumentParser
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import ast
import sys

TOOLS=Path(__file__).resolve().parents[2]/"Tools"
sys.path.insert(0,str(TOOLS))
from WindField import FIELD


def snippets():
    doc=ast.parse((TOOLS/"Landscape"/"Author.py").read_text(encoding="utf-8"))

    def literal(expr):
        if isinstance(expr,ast.BinOp) and isinstance(expr.op,ast.Add):
            return literal(expr.left)+literal(expr.right)
        if isinstance(expr,ast.Name) and expr.id=="FIELD":
            return FIELD
        return ast.literal_eval(expr)

    return {n.targets[0].id:literal(n.value) for n in doc.body if isinstance(n,ast.Assign) and
            getattr(n.targets[0],"id","") in ("COLOR","BED","BEND","MASK")}


PARAMS="""
cbuffer Review: register(b0) {
    float Wetness, Variation, Transmission, Flex, Clock, Epoch, Response;
    float3 Wind, Pigment;
};
"""
PIXEL="""
float4 main(float4 P: SV_Position,float2 Tex:TEXCOORD0,float3 Point:TEXCOORD1): SV_Target0{
    float3 scatter,n;
    float3 wood=leaf(Point,Tex,scatter,n);
    return float4(wood+scatter+n+bed(Point),cover(Tex));
}
"""


def check(dxc):
    code=snippets()
    pixel=PARAMS+"float3 leaf(float3 Point,float2 Tex,out float3 BackScatter,out float3 FibreNormal){"+code["COLOR"]+"}"
    pixel+="float3 bed(float3 Point){"+code["BED"]+"}float cover(float2 Tex){"+code["MASK"]+"}"+PIXEL
    vertex=PARAMS+"float3 motion(float3 Point){"+code["BEND"]+"}"
    vertex+="float4 main(float3 P: POSITION): SV_Position{return float4(P+motion(P),1.);}"
    with TemporaryDirectory() as folder:
        for shader,kind in ((pixel,"ps_6_0"),(vertex,"vs_6_0")):
            source=Path(folder)/(kind+".hlsl")
            source.write_text(shader,encoding="utf-8")
            run([str(dxc),"-T",kind,"-E","main","-WX","-Fo",str(source.with_suffix(".dxil")),str(source)],
                check=True)
            print(kind, "custom node syntax PASS")


if __name__=="__main__":
    ap=ArgumentParser(description=__doc__)
    ap.add_argument("dxc",type=Path)
    check(ap.parse_args().dxc)
