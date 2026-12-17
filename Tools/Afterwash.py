"""Generate a separate wet strand and a feathered waterline. Retain 029."""
from Swash import motion


def sand_code(code):
    # Use the same wave train at the previous time, never a second tide clock.
    token = "rough = lerp(rough,bedRough,sandMask);"
    assert code.count(token) == 1
    pulse = (motion().replace("BeachUV.x", "-heightM")
             .replace("clamp(SwellGain,0.,2.)*saturate(SwashReach)", "clamp(WashGain,0.,2.)"))
    return code.replace(token, """
    [branch] if (WashGain>.001 && heightM>-.96 && heightM<1.18 && footprint<.14)
    {
        float t = ClockSeconds + TimeOffset - (.54+.17*field.y);
""" + pulse + """
        // Small dry holes break up the receding edge around loose grains.
        float washBreak = .035*field.y + .061*field.z;
        float lingering = smoothstep(-.055,.045,swashZ - heightM + washBreak);
        float filmCover = saturate(.76+.47*field.x-.29*field.y);
        float gloss = lingering * filmCover * (1.-smoothstep(.056,.14,footprint))
                    * smoothstep(-.96,-.36,heightM) * (1.-smoothstep(.9,1.18,heightM));
        bedRough -= clamp(FilmSheen,0.,.18)*gloss;
    }
    """ + token)


def sea_code(code):
    token = "float foam = saturate(FoamStrength*(shoreFoam + offshoreFoam));"
    assert code.count(token) == 1
    return code.replace(token, """
// Fade only shore foam where the film narrows to a few centimetres.
// Keep deeper breakers, detached foam and local wake contributions.
shoreFoam *= lerp(1., smoothstep(.003,.029+.013*patches.z,depthM), saturate(EdgeFeather));
""" + token)


def create(ground):
    import unreal as u
    from CoastMaterials import MEL, ROOT
    from Spindrift import assets, tools, finish
    source, name = ("StrandSand", "Afterwash") if ground else ("Swash", "Lace")
    get = lambda path: assets.load_asset(ROOT + "/" + path)
    base, prior = get("M_"+source), get("MI_"+source)
    assert base and prior and prior.get_editor_property("parent")==base
    if assets.does_asset_exist(ROOT+"/MI_"+name):
        saved=get("MI_"+name)
        assert saved.get_editor_property("parent")==get("M_"+name)
        return saved
    assert not assets.does_asset_exist(ROOT+"/M_"+name)
    prop=u.MaterialProperty.MP_BASE_COLOR
    before=MEL.get_material_property_input_node(base,prop)
    assert isinstance(before,u.MaterialExpressionCustom)
    code=(sand_code if ground else sea_code)(before.get_editor_property("code"))
    master=tools.duplicate_asset("M_"+name,ROOT,base)
    assert master and master!=base
    node=MEL.get_material_property_input_node(master,prop)
    assert node and node!=before
    values={"FilmSheen":.10,"WashGain":1.,"TimeOffset":0.,"ClockSeconds":None} if ground else {"EdgeFeather":1.}
    for key,value in values.items():
        kind=u.MaterialExpressionTime if value is None else u.MaterialExpressionScalarParameter
        knob=MEL.create_material_expression(master,kind)
        if value is not None:
            knob.set_editor_property("parameter_name",key)
            knob.set_editor_property("default_value",value)
            knob.set_editor_property("group","Shore")
        MEL.add_custom_input(node,key)
        assert MEL.connect_material_expressions(knob,"",node,key)
    node.set_editor_property("code",code)
    finish(master)
    instance=tools.duplicate_asset("MI_"+name,ROOT,prior)
    assert instance and instance!=prior
    MEL.set_material_instance_parent(instance,master)
    MEL.update_material_instance(instance)
    assert assets.save_loaded_asset(instance,False)
    return instance
