"""Extend the normal two-world admission test with local/remote gear checks."""
import unreal as u

opts = u.SystemLibrary.get_command_line().split()
# PowerShell may split an unquoted dotted address after '='. Refuse a
# malformed or duplicate multihome before requesting either play world.
if [s.lower() for s in opts if s.lower().startswith("-multihome")] != ["-multihome=127.0.0.1"]:
    if "-unattended" in opts:
        u.SystemLibrary.quit_editor()
    raise RuntimeError("The paired trial requires one intact loopback address argument")
assert all(f in opts for f in ("-unattended", "-CompanionTest", "-ExplorerStride", "-ExplorerPack", "-Embodiment"))
checked = False
previous = 0


def check_pair(dt):
    global checked, previous
    if checked:
        return
    if Companion.done:
        u.log_error("EMBODY_PAIR FAIL missing joint visibility check")
        u.unregister_slate_post_tick_callback(probe)
        return
    worlds = u.EditorLevelLibrary.get_pie_worlds(False)
    if len(worlds) != 2:
        return
    gs = u.GameplayStatics
    for world in worlds:
        walkers = gs.get_all_actors_of_class(world, u.Character)
        local = gs.get_player_character(world, 0)
        if not local or len(walkers) != 2:
            return
        host = gs.get_game_mode(world) is not None
        if not host and local.get_velocity().length() < 100:
            return
        for walker in walkers:
            gear = walker.get_component_by_class(u.ExplorerGear)
            if not gear or not gear.pack:
                return
            hidden = walker.mesh.get_editor_property("owner_no_see")
            if hidden != (walker == local and not host):
                return
            if hidden != gear.pack.get_editor_property("owner_no_see"):
                return
            if gear.pack.get_editor_property("static_mesh").get_name() != "SM_TrailPack":
                return
            if "-ExplorerLayers" in opts and not isinstance(walker.mesh.get_material(0), u.MaterialInstanceDynamic):
                return
            if "-ExplorerOutfit" in opts:
                outfit = walker.get_component_by_class(u.ExplorerWardrobe)
                if not outfit:
                    return
                cover = (outfit.portrait,) if "-ExplorerNoCloak" in opts else (outfit.portrait, outfit.cloak)
                if not all(p and p.get_editor_property("owner_no_see") == hidden for p in cover):
                    return
                parts = (outfit.tunic, outfit.boots)
                if not all(p and p.get_editor_property("owner_no_see") == (hidden and not gear.near_body)
                           for p in parts):
                    return
                parts += cover
                if not all(p.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION for p in parts):
                    return
            if not walker.get_component_by_class(u.ExplorerMotion):
                return
            if len(walker.get_components_by_class(u.ExplorerPresence)) != 1:
                return
    previous += 1
    if previous >= 4:
        checked = True
        u.log("EMBODY_PAIR PASS gear, stride and one presence per pawn across four copies, client-only hiding")
        u.unregister_slate_post_tick_callback(probe)


probe = u.register_slate_post_tick_callback(check_pair)
import Companion  # Runs Core's unmodified pair sequence in the same PIE session.
