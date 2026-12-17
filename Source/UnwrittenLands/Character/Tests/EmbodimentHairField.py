"""Live checks for the moving Wren underlayer and outer locks."""
import math


def record(u,wardrobe,frame):
    # Read the actual live material. Existing tip parameters alone
    # cannot prove the body of the haircut has been connected.
    if not wardrobe.get_editor_property("simulate_hair_volume"):
        raise AssertionError("Guide solver disabled")
    mat = wardrobe.portrait.get_material(0)
    assert mat.get_scalar_parameter_value("UseHairFlow")==1.
    assert mat.get_scalar_parameter_value("JawContact")==1.
    field = mat.get_texture_parameter_value("HairFlow")
    assert field and field.get_path_name().startswith("/Engine/Transient")
    assert field.blueprint_get_size_x()==24 and field.blueprint_get_size_y()==14
    for row in range(14):
        offsets = []
        for j in range(24):
            v = wardrobe.get_hair_guide_offset(row*24+j)
            assert math.isfinite(v.length()) and v.length()<=3.4
            offsets.extend((v.x,v.y,v.z))
        values = ",".join(f"{k:.5f}" for k in offsets)
        u.log(f"EMBODY_FIELD frame={frame} row={row} sample={values}")
