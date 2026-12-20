"""Additive material for a batch of pre-transformed stems, never a map edit.
Stage with matching Tools/Verdant/Bough.py and Tools/WindField.py. This is
an authoring entry for a private lease only. No asset is replaced.
"""
import os
from pathlib import Path
import sys
from hashlib import sha256

HERE=Path(__file__).resolve().parent
sys.path[:0]=[str(HERE.parent),str(HERE),str(HERE.parents[1])]
# Verify the current Sunleaf masters without depending on a prior
# experimental material author or its separate tree growth shaders.
ROOT="/Game/UnwrittenLands/Verdant/"
SOURCE={
    "Birch":"b017a86f3f391ae4edf53ee485ac34d88aa639a57fb73143ac91df5a3f392f54",
    "Spruce":"75d4782eebbdb29d59ca0c3edbca58560fde069225b8cdf6fdc80a62d220db29",
    "Maple":"d74221960ee7879046411a55d68f8b6d450cd1e47da53cc941b1bb2edf11ce2e",
}

TRANSPORT="""
float3 axisPoint=float3(LocalCm.xy,ElevationYaw.x);
float2 axisX=float2(cos(ElevationYaw.y),sin(ElevationYaw.y));
float2 axisY=float2(-axisX.y,axisX.x);
float treeScale=clamp(ScalePhase.x,.9,1.06);
float2 centre=RestWorldCm.xy-treeScale*(axisX*axisPoint.x+axisY*axisPoint.y);
"""
DELTA="""
// The packed origin is for field phase only. Do not reconstruct a
// resting vertex or apply another component transform to this offset.
float2 unitDelta=clamp(float2(dot(motion.xy,axisX),dot(motion.xy,axisY)),-34.,34.);
return float3(axisX*unitDelta.x+axisY*unitDelta.y,clamp(motion.z,-7.,7.))*treeScale;
"""


def adapt(kind,wind,limit):
    frame=("FDFMatrix frameArbor = GetInstanceToWorldDF(Parameters);\n"
           "float2 centre = frameArbor.M[3].xy + frameArbor.PostTranslation.xy;")
    if wind.count(frame)!=1 or not wind.endswith(limit):
        raise ValueError("unexpected signed Bough motion")
    # All grip and trunk proxy stations use zero flex. Keep the slow
    # bend above the shaft even on the maple arm.
    code=wind[:-len(limit)].replace(frame,"").replace("LocalCm","axisPoint")
    if kind=="Spruce":
        if code.count("420.")!=2:raise ValueError(kind)
        code=code.replace("420.","435.")
    elif kind=="Maple":
        old="lerp(ShaftLockCm,17.,juvenile)"
        if code.count(old)!=1:raise ValueError(kind)
        code=code.replace(old,"max(435.,lerp(ShaftLockCm,17.,juvenile))")
    elif kind=="Birch":
        if code.count("ShaftLockCm")!=2:raise ValueError(kind)
        code=code.replace("ShaftLockCm","max(435.,ShaftLockCm)")
    else:
        raise ValueError(kind)
    return TRANSPORT+code+DELTA


def author(u):
    import Bough
    signal=os.getenv("UNWRITTEN_REVIEW_YIELD")
    args=set(u.SystemLibrary.get_command_line().split())
    kinds=[k for k in ("Spruce","Maple","Birch") if "-ArborProvince"+k in args]
    if not signal or len(kinds)!=1 or not {"-RenderOffscreen","-unattended"}<=args:
        raise RuntimeError("Dedicated one-master private window required")
    kind=kinds[0]
    row,=[v for v in Bough.PROFILE if v[1]=="M_Bough"+kind]
    src=ROOT+"Bough/M_Sunleaf"+kind
    dst=ROOT+"Arbor/M_Province"+kind
    content=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    assets,edit=u.EditorAssetLibrary,u.MaterialEditingLibrary
    def check():
        if Path(signal).exists():raise InterruptedError("Yield")
        if sha256((content/(src[6:]+".uasset")).read_bytes()).hexdigest()!=SOURCE[kind]:
            raise ValueError(src)
        if (content/(dst[6:]+".uasset")).exists() or assets.does_asset_exist(dst):
            raise FileExistsError(dst)
    check()
    base=assets.load_asset(src)
    p=u.MaterialProperty
    props=[p.MP_WORLD_POSITION_OFFSET,p.MP_OPACITY_MASK,p.MP_BASE_COLOR]
    def nodes(m):
        return [edit.get_material_property_input_node(m,k) for k in props]
    def code(node):
        return node.get_editor_property("code").replace("\r","")
    old=nodes(base)
    wind=Bough.motion(row)
    if code(old[0])!=wind:raise ValueError("source WPO")
    new=adapt(kind,wind,Bough.Tissue.LIMIT)
    folder,name=dst.rsplit("/",1)
    check()
    mat=u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,folder,base)
    if not isinstance(mat,u.Material) or mat.get_path_name()!=dst+"."+name:
        raise ValueError(dst)
    outputs=nodes(mat)
    if any(n in old for n in outputs):raise ValueError("shared expression")
    def make(cls,y,**props):
        node=edit.create_material_expression(mat,cls,-2460,y)
        for k,v in props.items():node.set_editor_property(k,v)
        return node
    def link(x,y,k):
        if not edit.connect_material_expressions(x,"",y,k):raise ValueError(k)
    a,b,c=[make(u.MaterialExpressionTextureCoordinate,1500+200*i,coordinate_index=i)
           for i in (1,2,3)]
    phase=make(u.MaterialExpressionComponentMask,2360,r=False,g=True,b=False,a=False)
    link(c,phase,"")
    for node in outputs:link(phase,node,"Randomness")
    world=make(u.MaterialExpressionWorldPosition,2660,
               world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    wpo=outputs[0]
    link(a,wpo,"LocalCm")
    for k,n in (("ElevationYaw",b),("ScalePhase",c),("RestWorldCm",world)):
        edit.add_custom_input(wpo,k)
        link(n,wpo,k)
    wpo.set_editor_property("code",new)
    errors=edit.recompile_material(mat)
    if errors or code(wpo)!=new or code(old[0])!=wind or any(
            code(outputs[i])!=code(old[i]) for i in (1,2)):
        raise ValueError(str(errors))
    if Path(signal).exists():raise InterruptedError("Yield")
    if not assets.save_loaded_asset(mat,False):raise RuntimeError(dst)
    u.log(f"ARBOR_PROVINCE PASS path={dst} wpo={sha256(new.encode()).hexdigest()}")


if __name__=="__main__":
    import unreal
    author(unreal)
