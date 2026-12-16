"""One-time, opt-in setup for the two original meshes in a dedicated editor."""
import traceback
import unreal as u

def once(delta):
    u.unregister_slate_post_tick_callback(handle)
    try:
        assert "-AuthorGroveCollision" in u.SystemLibrary.get_command_line()
        world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
        assert world.get_name() == "L_Windward"
        island = u.GameplayStatics.get_actor_of_class(world, u.Island)
        assets = [island.get_editor_property(key) for key in ("spruce", "boulder")]
        assert [mesh.get_name() for mesh in assets] == ["SM_Spruce", "SM_Boulder"]
        with u.ScopedEditorTransaction("Author grove collision"):
            if not island.add_missing_grove_collision():
                raise RuntimeError("Missing or incompatible grove assets")
        for asset in assets:
            if not u.EditorAssetLibrary.save_loaded_asset(asset, True):
                raise RuntimeError("Cannot save " + asset.get_path_name())
        u.log("GENESIS_GROVE_COLLISION saved")
    except Exception:
        u.log_error(traceback.format_exc())
    finally:
        u.SystemLibrary.quit_editor()

handle = u.register_slate_post_tick_callback(once)
