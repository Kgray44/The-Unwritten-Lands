"""Dedicated disposable editor only. No level saves or changes to project settings."""
import traceback
import unreal as u

assert "-PreviewTest" in u.SystemLibrary.get_command_line()
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)

def probe(dt):
    u.unregister_slate_post_tick_callback(ticket)
    try:
        world = editor.get_editor_world()
        assert world.get_name() == "L_Windward"
        island = u.GameplayStatics.get_actor_of_class(world, u.Island)
        def counts():
            return sorted(c.get_instance_count() for c in
                          island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent))
        def terrain():
            return [c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                    if c.get_num_sections() > 0]
        baseline = counts()
        assert len(baseline) == 3 and min(baseline) > 0 and len(terrain()) == 2
        spot = u.Vector(-1550., 75., 1850.)
        marker = actors.spawn_actor_from_class(u.StaticMeshActor, spot, transient=True)
        assert marker
        def snapshot():
            assert marker in u.GameplayStatics.get_all_actors_of_class(world, u.StaticMeshActor)
            return sorted((actor.get_path_name(), actor.get_actor_transform().export_text())
                          for actor in actors.get_all_level_actors()) + [
                              (marker.get_path_name(), marker.get_actor_transform().export_text())]
        authored = snapshot()
        island.call_method("ClearPreview")
        assert not counts() and not terrain()
        island.call_method("Preview")
        assert len(terrain()) == 2 and counts() == baseline
        assert snapshot() == authored
        u.log(f"GENESIS_PREVIEW PASS two surfaces, batches={baseline}, independent marker retained")
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_PREVIEW FAIL")
    finally:
        u.SystemLibrary.quit_editor()

ticket = u.register_slate_post_tick_callback(probe)
