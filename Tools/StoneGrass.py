"""Wind shelter for narrow strips of marram planted along a rock face."""
import unreal as u
from CoastMaterials import MEL, ROOT
from Spindrift import assets, finish, tools
from CanopyBreak import _motion


def create():
    old=assets.load_asset(ROOT+"/M_FieldGrass")
    pin=u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    node=MEL.get_material_property_input_node
    original=node(old,pin).get_editor_property("code").replace("\r","").strip()
    marker="return offset*min(1.0,43.0/max(length(offset),.001));"
    assert original==_motion(False).strip() and original.count(marker)==1
    code=original.replace(marker,"""
// Open field crowns have Y/X below 1.2. Narrow strips align their
// local X with a support plane and carry less wind close to the stone.
// Keep the tips moving smoothly through gusts without a hard stop.
float rimSpan = length(axes[0]);
float rimStrip = step(1.4*rimSpan,length(axes[1]));
float rimCap = lerp(43.,min(43.,30.*rimSpan),rimStrip);
float rimTravel = length(offset);
float rimScale = rimCap / max(.001,lerp(max(rimCap,rimTravel),sqrt(rimCap*rimCap+rimTravel*rimTravel),rimStrip));
return offset*rimScale;
""".strip())
    name="M_StoneGrass"
    if assets.does_asset_exist(ROOT+"/"+name):
        material=assets.load_asset(ROOT+"/"+name)
        assert node(material,pin).get_editor_property("code").replace("\r","").strip()==code
        return material
    material=tools.duplicate_asset(name,ROOT,old)
    assert material and node(material,pin)!=node(old,pin)
    node(material,pin).set_editor_property("code",code)
    return finish(material)
