"""Derive a tunable floodplain material while retaining the old riverbed."""

CONTROLS={"SlateContrast":.53, "GravelCover":.78}


def sorted_bed(source):
    code=source.replace("\r","")
    # Reuse existing metre and decimetre bands. Never scatter onto dry turf.
    edits=(
        ("1.3*field.w+.52*field.z",
         "clamp(SlateContrast,0.,1.5)*field.w+.41*field.z+.33*field.y"),
        ("float shingle = smoothstep(.05,.56,h.z+.38*field.z+.33*soak);",
         """float deposit = smoothstep(-.22,.28,.83*field.y+.48*field.z-.33*field.x);
        float shingle = saturate(GravelCover)*lerp(.14,1.,deposit)*
            smoothstep(.22,.71,h.z+.24*field.z+.11*soak-.09*j);"""),
    )
    for token,replacement in edits:
        if code.count(token)!=1:
            raise ValueError("Riverbed graph changed. Review " + token)
        code=code.replace(token,replacement)
    return code


def create():
    return derive("Riverbed","Alluvium",sorted_bed,CONTROLS)


def derive(source,target,transform,controls):
    """Duplicate a matched master and instance without editing the source pair."""
    import unreal as u
    from CoastMaterials import MEL, ROOT
    from Spindrift import assets, tools, finish
    get=lambda name: assets.load_asset(ROOT+"/"+name)
    base,old=get("M_"+source),get("MI_"+source)
    assert base and old and old.get_editor_property("parent")==base
    node=lambda m:MEL.get_material_property_input_node(m,u.MaterialProperty.MP_BASE_COLOR)
    code=transform(node(base).get_editor_property("code"))
    if assets.does_asset_exist(ROOT+"/M_"+target):
        master=get("M_"+target)
        assert node(master).get_editor_property("code").replace("\r","")==code
    else:
        master=tools.duplicate_asset("M_"+target,ROOT,base)
        assert master and master!=base
        graph=node(master)
        assert graph and graph!=node(base)
        for name,value in controls.items():
            param=MEL.create_material_expression(master,u.MaterialExpressionScalarParameter)
            param.set_editor_property("parameter_name",name)
            param.set_editor_property("default_value",value)
            param.set_editor_property("group","Stream bed")
            MEL.add_custom_input(graph,name)
            assert MEL.connect_material_expressions(param,"",graph,name)
        graph.set_editor_property("code",code)
        finish(master)
    if assets.does_asset_exist(ROOT+"/MI_"+target):
        instance=get("MI_"+target)
        assert instance.get_editor_property("parent")==master
        return instance
    instance=tools.duplicate_asset("MI_"+target,ROOT,old)
    assert instance and instance!=old
    MEL.set_material_instance_parent(instance,master)
    MEL.update_material_instance(instance)
    assert assets.save_loaded_asset(instance,False)
    return instance
