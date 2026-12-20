"""Separate Riverbank surface for a small drifting leaf impact. Never edits WhiteRun."""
from pathlib import Path
from hashlib import sha256
import json
import os
import shutil

ROOT=Path(__file__).resolve().parents[2]
SHELF=ROOT/"Local/LeafRing155"
FOLDER="/Game/UnwrittenLands/Verdant/Water"
INPUT=Path("Content/UnwrittenLands/Verdant/Water/M_WhiteRun.uasset")
PIN="1ca1876e2ed4023d435763b4f443725082fc9f8c26abc079787e6660ffe63b41"
MARK="float3 normal = cross(ddy(PositionCm),ddx(PositionCm));"
RING="""
// One recent leaf, measured in world metres and on the same clock as rain.
// Leave foam, displacement, transmission and all four boot crests alone.
float leafAge = t-LeafArrival.z;
[branch] if (leafAge>=0. && leafAge<.25 && LeafCarry.z>0. && footprint<.018)
{
    float2 deltaLeaf=p-LeafArrival.xy-leafAge*LeafCarry.xy;
    float d2Leaf=dot(deltaLeaf,deltaLeaf);
    [branch] if (d2Leaf<.04)
    {
        float radiusLeaf=sqrt(d2Leaf+.000001);
        float frontLeaf=.32*LeafCarry.z+.26*leafAge;
        float widthLeaf=.008+.009*leafAge;
        float qLeaf=(radiusLeaf-frontLeaf)/widthLeaf;
        float fadeLeaf=smoothstep(0.,.045,leafAge)*(1.-smoothstep(.065,.25,leafAge));
        fadeLeaf*=smoothstep(.08,.50,water)*(1.-smoothstep(.003,.018,footprint));
        float waveLeaf=qLeaf*exp2(-1.45*qLeaf*qLeaf);
        slope+=deltaLeaf/radiusLeaf*(.090*waveLeaf*fadeLeaf);
    }
}
"""


def derive(code):
    code=code.replace("\r","")
    if sha256(code.encode()).hexdigest()!=PIN or code.count(MARK)!=1:
        raise ValueError("Review changed WhiteRun graph")
    return code.replace(MARK,RING+MARK)


def original(path):
    data=path.read_bytes()
    i=data.index(MARK.encode())
    return data[data.rindex(b"\0",0,i)+1:data.index(b"\0",i)].decode().replace("\r","")


def stage():
    derive(original(ROOT/INPUT))
    SHELF.mkdir()
    (SHELF/INPUT.parent).mkdir(parents=True)
    shutil.copyfile(ROOT/INPUT,SHELF/INPUT)
    (SHELF/"Config").mkdir()
    (SHELF/"Config/DefaultEngine.ini").write_text(
        "[/Script/EngineSettings.GameMapsSettings]\nEditorStartupMap=/Engine/Maps/Entry\nGameDefaultMap=/Engine/Maps/Entry\n")
    (SHELF/"LeafRing.uproject").write_text(json.dumps({"FileVersion":3,"EngineAssociation":"5.9",
        "Plugins":[{"Name":p,"Enabled":True} for p in ("PythonScriptPlugin","EditorScriptingUtilities")]}))


def author(u):
    def checkpoint():
        signal=os.getenv("UNWRITTEN_REVIEW_YIELD")
        if not signal or Path(signal).exists():
            raise RuntimeError("private review lease required")
    checkpoint()
    if (Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()!=SHELF.resolve()
        or not {"-AuthorLeafRing","-RenderOffscreen","-unattended"}<=set(u.SystemLibrary.get_command_line().split())):
        raise RuntimeError("private leaf review project only")
    assets,edit=u.EditorAssetLibrary,u.MaterialEditingLibrary
    name="M_LeafRing"
    if assets.does_asset_exist(FOLDER+"/"+name):
        raise RuntimeError("occupied destination")
    src=assets.load_asset(FOLDER+"/M_WhiteRun")
    def graph(m):
        return edit.get_material_property_input_node(m,u.MaterialProperty.MP_BASE_COLOR)
    code=derive(graph(src).get_editor_property("code"))
    trial=u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,FOLDER,src)
    node=graph(trial)
    if not node or node==graph(src) or code!=derive(node.get_editor_property("code")):
        raise RuntimeError("unverified copy")
    for key,value in (("LeafArrival",(0.,0.,-10.)),("LeafCarry",(0.,0.,0.))):
        vector=edit.create_material_expression(trial,u.MaterialExpressionVectorParameter)
        vector.set_editor_property("parameter_name",key)
        vector.set_editor_property("default_value",u.LinearColor(*value,0.))
        vector.set_editor_property("group","Creek")
        edit.add_custom_input(node,key)
        if not edit.connect_material_expressions(vector,"",node,key):
            raise RuntimeError(key)
    node.set_editor_property("code",code)
    edit.layout_material_expressions(trial)
    errors=edit.recompile_material(trial)
    checkpoint()
    if errors or not assets.save_loaded_asset(trial,False):
        raise RuntimeError("leaf graph "+str(errors))
    u.log("LEAF_RING_AUTHORED "+sha256(code.encode()).hexdigest())


if __name__=="__main__":
    import sys
    if sys.argv[1:]==["--stage"]:
        stage()
    else:
        import unreal
        author(unreal)
