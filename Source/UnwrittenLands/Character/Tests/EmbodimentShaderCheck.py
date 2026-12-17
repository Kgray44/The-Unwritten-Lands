"""Compile the assembled eye and face Custom expressions outside the editor.

Pass the installed Windows SDK dxc.exe. This catches duplicate symbols and
type errors in generated HLSL. It cannot validate Unreal's graph or rendering.
"""
import argparse
import subprocess
import tempfile
from pathlib import Path
from types import SimpleNamespace

from EmbodimentPortrait import portrait_material, IRIS, LINDEN, SABLE, SMILE, CHESTNUT, LARK


class Names:
    def __getattr__(self, name):
        return name


class Node:
    def __init__(self, kind=""):
        self.kind = kind
        self.wires = {}

    def set_editor_property(self, name, value):
        setattr(self, name, value)


class Capture:
    def __init__(self):
        self.pins = {}

    def create_material_expression(self, mat, kind):
        return Node(kind)

    def connect_material_expressions(self, source, output, target, pin):
        assert pin not in target.wires
        target.wires[pin] = source,output
        return True

    def connect_material_property(self, expr, output, prop):
        assert prop not in self.pins
        self.pins[prop] = expr
        return True

    def add_custom_input(self, expr, pin):
        pass

    def layout_material_expressions(self, mat):
        pass

    def recompile_material(self, mat):
        return False


def assemble(name):
    u = Names()
    u.MaterialFactoryNew = Node
    u.MaterialProperty = u.BlendMode = Names()
    u.MaterialEditingLibrary = graph = Capture()
    u.LinearColor = lambda *args: args
    portrait_material(u,SimpleNamespace(create_asset=lambda *args: Node()),None,name)
    return graph.pins


def input_type(source, component):
    if component in ("A","R","G","B"):
        return "float"
    assert not component
    if source.kind == "MaterialExpressionTextureObjectParameter":
        return "Texture2D"
    if source.kind == "MaterialExpressionTextureCoordinate":
        return "float2"
    if source.kind in ("MaterialExpressionScalarParameter", "MaterialExpressionTwoSidedSign",
                       "MaterialExpressionTime"):
        return "float"
    assert source.kind.removeprefix("MaterialExpression") in (
        "VectorParameter","VertexColor","TextureSample","VertexInterpolator",
        "PreSkinnedPosition","ObjectOrientation","CameraVectorWS","VertexNormalWS"), source.kind
    return "float3"


def check(dxc):
    old, new = assemble(LINDEN), assemble(IRIS)
    vertex, color = "MP_WORLD_POSITION_OFFSET", "MP_BASE_COLOR"
    assert {k for k in old if old[k].code!=new[k].code} == {vertex,color}
    wpo = new[vertex].wires
    assert wpo["Vergence"] == (wpo["Angles"][0],"A")
    assert new[color].wires["Acting"][0] is wpo["Motion"][0]
    assert "Acting.b" in new[color].code and "Angles.x-sign(LocalCm.y)" in new[vertex].code
    sable = assemble(SABLE)
    specular = "MP_SPECULAR"
    assert set(sable) == set(new)
    assert {k for k in new if new[k].code!=sable[k].code} == {specular}
    reflection = sable[specular]
    assert set(reflection.wires)-set(new[specular].wires) == {"Depth","CardNormal","ToViewer"}
    assert set(new[specular].wires).issubset(reflection.wires)
    assert reflection.wires["Depth"][0].parameter_name == "FiberDepth"
    assert reflection.wires["Depth"][0].default_value == 1.2
    assert reflection.wires["CardNormal"][0].kind == "MaterialExpressionVertexNormalWS"
    assert reflection.wires["ToViewer"][0].kind == "MaterialExpressionCameraVectorWS"
    assert reflection.code.endswith(new[specular].code.splitlines()[-1]+"\n")
    smile = assemble(SMILE)
    assert set(sable)==set(smile)
    assert {k for k in sable if smile[k].code!=sable[k].code} == {vertex}
    assert set(smile[vertex].wires)==set(sable[vertex].wires)|{"LidLiftCm"}
    assert smile[vertex].wires["LidLiftCm"][0].parameter_name=="SmileLiftCm"
    assert smile[vertex].wires["LidLiftCm"][0].default_value==.08
    chestnut = assemble(CHESTNUT)
    assert set(chestnut)==set(smile)
    assert {k for k in smile if smile[k].code!=chestnut[k].code} == {color,vertex}
    assert set(chestnut[vertex].wires)==set(smile[vertex].wires)|{"Contact","Flow","FullCut"}
    jaw = chestnut[vertex].wires["Contact"][0]
    assert jaw.parameter_name=="JawContact" and jaw.default_value==0.
    assert "freeTip > 0." in chestnut[vertex].code and "hair*Weight" in chestnut[vertex].code
    assert chestnut[vertex].wires["Flow"][0].parameter_name=="HairFlow"
    assert chestnut[vertex].wires["FullCut"][0].parameter_name=="UseHairFlow"
    assert chestnut[vertex].wires["FullCut"][0].default_value==0.
    assert "comb += bodyMotion;" in chestnut[vertex].code
    assert chestnut[vertex].code.count("Texture2DSampleLevel(Flow,FlowSampler,")==2
    assert chestnut[vertex].code.split("float3 bodyMotion")[0].rstrip()==smile[vertex].code.split("// Break up")[0].rstrip()
    assert chestnut[vertex].code.split("return comb +")[-1]==smile[vertex].code.split("return comb +")[-1]
    assert set(chestnut[color].wires)==set(smile[color].wires)|{"CombContrast"}
    control = chestnut[color].wires["CombContrast"][0]
    assert control.parameter_name=="CombContrast" and control.default_value==.86
    lark = assemble(LARK)
    normal = "MP_NORMAL"
    assert set(lark)==set(chestnut)
    assert {k for k in chestnut if lark[k].code!=chestnut[k].code}=={color,vertex,normal}
    assert all(set(lark[k].wires)==set(chestnut[k].wires) for k in chestnut if k!=vertex)
    assert set(lark[vertex].wires)==set(chestnut[vertex].wires)|{"LayerMotion"}
    assert lark[vertex].wires["LayerMotion"][0].default_value==1.
    assert "* saturate(LayerMotion)" in lark[vertex].code
    assert all("min(radius/8.6,1.4)" in graph[vertex].code for graph in (chestnut,lark))
    assert lark[vertex].code.count("Texture2DSampleLevel(")==2
    with tempfile.TemporaryDirectory() as tmp:
        for name, graph in ((LINDEN,old),(IRIS,new),(SABLE,sable),(SMILE,smile),(CHESTNUT,chestnut),(LARK,lark)):
            for prop in (color,vertex,specular,normal):
                node = graph[prop]
                target,semantic = ("vs_6_0","SV_Position") if prop==vertex else ("ps_6_0","SV_Target")
                path = Path(tmp) / f"{name}_{prop}.hlsl"
                pins = "\n".join(f"{input_type(*wire)} {key};" for key,wire in node.wires.items())
                if "Flow" in node.wires:
                    pins += "\nSamplerState FlowSampler;\n#define Texture2DSampleLevel(T,S,U,L) T.SampleLevel(S,U,L)"
                result = "float" if prop == specular else "float3"
                output = "custom().xxxx" if prop == specular else "float4(custom(),1.)"
                path.write_text(pins+"\n"+result+" custom(){\n"+node.code+"\n}\nfloat4 main() : "+
                                semantic+" { return "+output+"; }\n", encoding="ascii")
                subprocess.run([dxc,"-E","main","-T",target,"-HV","2021","-WX","-Fo",
                                str(path.with_suffix(".dxil")),str(path)],check=True)
                print("PASS",name,prop,target)


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dxc",type=Path)
    check(parser.parse_args().dxc)
