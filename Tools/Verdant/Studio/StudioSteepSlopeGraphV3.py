"""Exact named and connected custom input witness for native author/reopen."""
def verify_wires(u,lib,master,custom,params,textures):
    names=[str(x) for x in lib.get_material_expression_input_names(custom)]
    nodes=list(lib.get_inputs_for_material_expression(master,custom))
    outputs=[str(x) for x in lib.get_input_node_output_names_for_material_expression(custom)]
    expected={"UV0","WorldCm","GeometryNormal","Moisture","Canopy","Rock","Exposure",*params,*textures}
    assert len(names)==len(nodes)==len(outputs)==len(expected)==25,(names,outputs)
    assert set(names)==expected,names
    pins={"Moisture":"R","Canopy":"G","Rock":"B","Exposure":"A"}
    for name,node,pin in zip(names,nodes,outputs):
        assert node is not None,name
        if name=="UV0":
            assert isinstance(node,u.MaterialExpressionTextureCoordinate) and node.get_editor_property("coordinate_index")==0
        elif name=="WorldCm":
            assert isinstance(node,u.MaterialExpressionWorldPosition)
        elif name=="GeometryNormal":
            assert isinstance(node,u.MaterialExpressionVertexInterpolator) and pin=="PS"
            names2=[str(v) for v in lib.get_material_expression_input_names(node)]
            sources2=list(lib.get_inputs_for_material_expression(master,node))
            out2=list(lib.get_input_node_output_names_for_material_expression(node))
            assert names2==["VS"] and len(sources2)==len(out2)==1
            assert isinstance(sources2[0],u.MaterialExpressionVertexNormalWS) and out2==[""]
        elif name in pins:
            assert isinstance(node,u.MaterialExpressionVertexColor) and pin==pins[name],(name,pin)
        elif name in params:
            assert isinstance(node,u.MaterialExpressionScalarParameter) and str(node.get_editor_property("parameter_name"))==name
            assert abs(node.get_editor_property("default_value")-params[name])<1e-5
        else:
            assert isinstance(node,u.MaterialExpressionTextureObjectParameter) and str(node.get_editor_property("parameter_name"))==name
            assert node.get_editor_property("texture")==textures[name],name
    wires={name:{"node":node.get_class().get_name(),"output":pin}
           for name,node,pin in zip(names,nodes,outputs)}
    wires["GeometryNormal"].update(upstream_node=sources2[0].get_class().get_name(),upstream_input=names2[0],upstream_output=out2[0])
    return wires

def author_wires_match(actual, recorded):
    if actual==recorded:
        return True
    # The first actual author verified the upstream connection but omitted it
    # from its serialized map. Only that exact historical map is accepted;
    # the freshly reopened map must independently prove the full upstream.
    expected={"node":"MaterialExpressionVertexInterpolator","output":"PS",
              "upstream_node":"MaterialExpressionVertexNormalWS","upstream_input":"VS","upstream_output":""}
    if actual.get("GeometryNormal")!=expected:
        return False
    old=dict(actual)
    old["GeometryNormal"]={"node":expected["node"],"output":expected["output"]}
    return old==recorded
