"""Core only. Update one reviewed Windward map in an isolated editor or verify on reload."""
import hashlib
from pathlib import Path
import traceback

import unreal as u
from GenesisPlayer import player_launched


args=set(u.SystemLibrary.get_command_line().split())
write="-AuthorWindward7" in args
assert write != ("-VerifyWindward7" in args)
assert {"-unattended","-WaymarkTest","-RenderOffscreen"} <= args


def regenerate(_):
    u.unregister_slate_post_tick_callback(token)
    try:
        editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
        level=u.get_editor_subsystem(u.LevelEditorSubsystem)
        world=editor.get_editor_world()
        assert world.get_path_name()=="/Game/UnwrittenLands/Worlds/Maps/L_Windward.L_Windward"
        assert not level.is_in_play_in_editor() and not player_launched()
        island,=u.GameplayStatics.get_all_actors_of_class(world,u.Island)
        def signature():
            recipe=island.get_editor_property("recipe")
            return tuple(recipe.get_editor_property(key) for key in ("seed","radius","relief"))
        def actors():
            return sorted((a.get_path_name(),a.get_actor_transform().export_text())
                          for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors())
        def batches():
            return sorted(c.get_instance_count() for c in
                          island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent))
        before=actors()
        initial=island.get_editor_property("new_world_version")
        u.log(f"WINDWARD initial={initial} recipe={signature()} actors={len(before)} batches={batches()}")
        assert signature()==(1166,512.,84.) and initial==(5 if write else 7)
        if write:
            path=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/"UnwrittenLands/Worlds/Maps/L_Windward.umap"
            expected="e34bc3f6658d33e773b90ca03fb78a9253d9eece740aa0fe8610740da10e6aab"
            assert hashlib.sha256(path.read_bytes()).hexdigest()==expected
            island.modify()
            island.set_editor_property("new_world_version",7)
        island.call_method("ClearPreview")
        island.call_method("Preview")
        assert island.get_editor_property("recipe").get_editor_property("version")==7
        assert island.get_editor_property("new_world_version")==7 and signature()==(1166,512.,84.)
        assert before==actors()
        counts=batches()
        surfaces=sum(c.get_num_sections()>0 for c in island.get_components_by_class(u.ProceduralMeshComponent))
        assert surfaces>=2 and counts and min(counts)>0
        if write:
            assert not player_launched() and hashlib.sha256(path.read_bytes()).hexdigest()==expected
            assert level.save_current_level()
        u.log(f"WINDWARD7 PASS write={write} actors={len(before)} surfaces={surfaces} instances={counts} recipe={signature()}")
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("WINDWARD7 FAIL")
    finally:
        u.SystemLibrary.quit_editor()


token=u.register_slate_post_tick_callback(regenerate)
