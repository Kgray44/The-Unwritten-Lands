"""Reuse the public shoreline journey and check the cosmetic waterline."""
import unreal as u

options = u.SystemLibrary.get_command_line().split()
assert all(k in options for k in ("-unattended", "-WaymarkTest", "-WadeTest", "-ExplorerPack", "-Embodiment"))
seen_wet = False


def observe(dt):
    global seen_wet
    if Wade.done:
        return
    world = Wade.editor.get_game_world()
    if not world:
        return
    walker = u.GameplayStatics.get_player_character(world, 0)
    if not walker:
        return
    gear = walker.get_component_by_class(u.ExplorerGear)
    if not gear or not gear.has_sample:
        return
    if gear.water_contact and gear.boot_wetness > .1 and not seen_wet:
        u.log(f"EMBODY_WATER contact boots={gear.boot_wetness:.3f} pack={gear.fabric_wetness:.3f}")
        seen_wet = True
    if (seen_wet and not gear.water_contact and Wade.stage == 4 and gear.boot_wetness > .1
            and gear.fabric_wetness > .01 and gear.boot_wetness > gear.fabric_wetness):
        if "-ExplorerLayers" in options:
            mid = walker.mesh.get_material(0)
            assert abs(mid.get_scalar_parameter_value("BootWetness")-gear.boot_wetness) < .001
        if "-ExplorerOutfit" in options:
            dress = walker.get_component_by_class(u.ExplorerWardrobe)
            assert dress and dress.boots and dress.cloak
            assert abs(dress.boots.get_material(0).get_scalar_parameter_value("BootWetness")-gear.boot_wetness) < .001
            assert dress.hem_wetness > .1 and dress.hem_wetness > dress.shoulder_wetness
            u.log(f"EMBODY_SPLASH PASS hem={dress.hem_wetness:.3f} shoulder={dress.shoulder_wetness:.3f}")
        u.log(f"EMBODY_WATER PASS dry shore, boots={gear.boot_wetness:.3f} pack={gear.fabric_wetness:.3f}")
        u.unregister_slate_post_tick_callback(token)


import Wade
token = u.register_slate_post_tick_callback(observe)
