"""Offscreen PIE experiment for the Windward pine crossing. No map or asset save."""
import unreal as u

mel = u.MaterialEditingLibrary
root = "/Game/UnwrittenLands/Environment/"
scratch = "/Game/UnwrittenLands/FreeGazeTrial"
needle = "CanopyCoverage = saturate(.5+max(axis-.29,min(edge,lerp(.19,gap,fine))));"
# Only the needle cards use this branch. The trunk uses the original opaque path.
# The sightline tapers from the upper torso to the lens. Keep the normal shadow mask.
coverage = """
    float3 toSubject = GazeSubject.xyz - GazeEye.xyz;
    float3 toCard = GazePoint.xyz - GazeEye.xyz;
    float depth = dot(toSubject, toCard) / max(1.,dot(toSubject,toSubject));
    float radius = lerp(5., 46., saturate(depth));
    float edgeDistance = length(toCard - depth*toSubject);
    float inner = 1.-smoothstep(.51*radius, radius, edgeDistance);
    float between = smoothstep(-.02,.02,depth) * (1.-smoothstep(.97,1.06,depth));
    CanopyCoverage *= 1.-inner*between*GazePass*saturate(GazeAmount);
"""


def clone(name, original):
    assert not u.EditorAssetLibrary.does_asset_exist(scratch+"/"+name)
    copy=u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,scratch,original)
    assert copy and copy!=original and copy.get_path_name().startswith(scratch+"/")
    return copy


def prepare(flags):
    assert {"-unattended","-RenderOffscreen","-GazeCrown","-GazeTrail","-GazeNeedles",
            "-FreeGaze","-WaymarkTest"}<=flags
    original=u.load_asset(root+"MI_NaniteNeedles")
    assert isinstance(original,u.MaterialInstanceConstant)
    base=original.get_editor_property("parent")
    assert base==u.load_asset(root+"M_NeedleSprays")
    color=u.MaterialProperty.MP_BASE_COLOR
    source=mel.get_material_property_input_node(base,color)
    code=source.get_editor_property("code")
    assert code.count(needle)==1 and "GazeSubject" not in code
    assert code.index("if (Palette.g > Palette.r)")<code.index(needle)<code.index("Seamed trunk")
    master=clone("M_GazeBranch",base)
    surface=mel.get_material_property_input_node(master,color)
    assert surface and surface!=source and surface.get_editor_property("code")==code

    def node(kind,**values):
        n=mel.create_material_expression(master,kind)
        for name,value in values.items():
            n.set_editor_property(name,value)
        return n

    switch=node(u.MaterialExpressionShadowReplace)
    for name,value in (("Default",1.),("Shadow",0.)):
        assert mel.connect_material_expressions(node(u.MaterialExpressionConstant,r=value),"",switch,name)
    for key,n in (
            ("GazeEye",node(u.MaterialExpressionCameraPositionWS)),
            ("GazePoint",node(u.MaterialExpressionWorldPosition)),
            ("GazeSubject",node(u.MaterialExpressionVectorParameter,parameter_name="GazeSubject")),
            ("GazeAmount",node(u.MaterialExpressionScalarParameter,parameter_name="GazeAmount",default_value=0.)),
            ("GazePass",switch)):
        mel.add_custom_input(surface,key)
        assert mel.connect_material_expressions(n,"",surface,key)
    surface.set_editor_property("code",code.replace(needle,needle+coverage))
    errors=mel.recompile_material(master)
    assert not errors,errors
    instance=clone("MI_GazeBranch",original)
    mel.set_material_instance_parent(instance,master)
    mel.update_material_instance(instance)
    assert mel.has_material_usage(instance,u.MaterialUsage.MATUSAGE_NANITE)
    assert original.get_editor_property("parent")==base and source.get_editor_property("code")==code
    u.log("GAZE_NEEDLES prepared")
    return Branch(instance,original)


class Branch:
    def __init__(self,instance,original):
        self.instance,self.original=instance,original
        self.batch=None

    def update(self,world,pawn,frame):
        if self.batch is None:
            assert u.GameplayStatics.get_player_controller(world,1) is None
            island=u.GameplayStatics.get_actor_of_class(world,u.Island)
            batches=island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
            self.batch,=[b for b in batches if b.get_editor_property("static_mesh")
                         and b.get_editor_property("static_mesh").get_name()=="SM_FirNanite"]
            self.live=self.batch.get_material(0)
            assert isinstance(self.live,u.MaterialInstanceDynamic)
            assert self.live.get_editor_property("parent")==self.original
            self.mid=self.batch.create_dynamic_material_instance(0,self.instance)
            assert self.mid and self.mid!=self.live
            u.log("GAZE_NEEDLES bound")
        assert not pawn.get_controller().local_walk_state().first_person
        self.mid.copy_parameter_overrides(self.live)
        p=pawn.get_actor_location()
        self.mid.set_vector_parameter_value("GazeSubject",u.LinearColor(p.x,p.y,p.z+48.,1.))
        amount=min(1.,max(0.,(1170-frame)/12.))
        self.mid.set_scalar_parameter_value("GazeAmount",amount)
        if frame in (666,1170):
            u.log(f"GAZE_NEEDLES frame={frame} amount={amount:.1f}")

    def restore(self):
        if self.batch:
            self.batch.set_material(0,self.live)
            assert self.batch.get_material(0)==self.live
            u.log("GAZE_NEEDLES restored")
