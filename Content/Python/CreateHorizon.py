"""One-time authoring utility. Run in a dedicated editor using -ExecCmds="py CreateHorizon.py"."""
import os
import sys
import traceback
import unreal as u

sys.path.insert(0, os.path.abspath(os.path.join(u.Paths.project_dir(), "Tools")))
from CoastMaterials import create_materials

grove = "-Windward" in u.SystemLibrary.get_command_line()
MAP = "/Game/UnwrittenLands/Worlds/Maps/" + ("L_Windward" if grove else "L_Horizon")

def create():
    if u.EditorAssetLibrary.does_asset_exist(MAP):
        raise RuntimeError("Preserving the existing Horizon map")
    terrain, water = create_materials()
    if grove:
        from GroveArt import create_grove_art
        meshes = create_grove_art()
    level = u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    if not level.new_level(MAP):
        raise RuntimeError("Unable to create Horizon map")

    def place(cls, label, pos=(0, 0, 0), pitch=0, yaw=0):
        actor = actors.spawn_actor_from_class(cls, u.Vector(*pos), u.Rotator(roll=0,pitch=pitch,yaw=yaw))
        if not actor:
            raise RuntimeError(label)
        actor.set_actor_label(label)
        return actor

    island = place(u.Island, "Cape • Island and tide")
    island.set_editor_property("terrain_material", terrain)
    island.set_editor_property("ocean_material", water)
    if grove:
        recipe = island.get_editor_property("recipe")
        recipe.set_editor_property("seed", 1166)
        island.set_editor_property("recipe", recipe)
        for key, mesh in zip(("spruce", "boulder", "grass"), meshes):
            island.set_editor_property(key, mesh)
    place(u.PlayerStart, "Arrival", (0,0,1012))
    sun = place(u.DirectionalLight, "Westering sun", (0,0,4000), -24, 132)
    light = sun.get_component_by_class(u.DirectionalLightComponent)
    light.set_mobility(u.ComponentMobility.MOVABLE)
    light.set_editor_property("atmosphere_sun_light", True)
    light.set_editor_property("intensity", 8.0)
    light.set_editor_property("use_temperature", True)
    light.set_editor_property("temperature", 4900.0)
    place(u.SkyAtmosphere, "Marine air")
    skylight = place(u.SkyLight, "Open sky", (0,0,3600)).get_component_by_class(u.SkyLightComponent)
    skylight.set_mobility(u.ComponentMobility.MOVABLE)
    skylight.set_editor_property("real_time_capture", True)
    fog = place(u.ExponentialHeightFog, "Sea haze").get_component_by_class(u.ExponentialHeightFogComponent)
    fog.set_editor_property("fog_density", 0.012)
    fog.set_editor_property("fog_height_falloff", 0.22)
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", u.HorizonMode.static_class())
    if grove:
        u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
            u.Vector(-1750, -70, 2100), u.Rotator(roll=0, pitch=-10, yaw=4))
    if not level.save_current_level():
        raise RuntimeError("Map save failed")
    u.log("GENESIS_MAP_SAVED")

def build_once(delta):
    u.unregister_slate_post_tick_callback(token)
    try:
        create()
    except Exception:
        u.log_error(traceback.format_exc())
    finally:
        u.SystemLibrary.quit_editor()

token = u.register_slate_post_tick_callback(build_once)
