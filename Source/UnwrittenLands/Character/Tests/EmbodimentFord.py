"""Observe wardrobe contact in Core's actual dry bank, ford, walk and rain trial."""
import traceback
import unreal as u

args = u.SystemLibrary.get_command_line().split()
assert all(k in args for k in ("-unattended", "-WaymarkTest", "-CreekReview", "-ExplorerBody",
                               "-Embodiment", "-ExplorerStride", "-ExplorerOutfit"))
assert "-BankReview" not in args and "-OutletReview" not in args
from GenesisPlayer import player_launched
import CreekReview as route

sampled = set()
first = None
initial = None


def observe(dt):
    global first, initial
    if route.done or player_launched():
        u.unregister_slate_post_tick_callback(token)
        return
    # Registered after Core so the transition follows each Shot request.
    stage = route.stage
    if stage not in (2, 4, 6, 9, 12) or stage in sampled:
        return
    try:
        world = route.editor.get_game_world()
        gs = u.GameplayStatics
        pawn = gs.get_player_character(world, 0)
        if first is None:
            first = pawn
        assert pawn and pawn == first
        outfit = pawn.get_component_by_class(u.ExplorerWardrobe)
        gear = pawn.get_component_by_class(u.ExplorerGear)
        assert gear and gear.has_sample and outfit and outfit.portrait and outfit.cloak
        assert outfit.tunic and outfit.boots
        air = gs.get_actor_of_class(world, u.Island).sample_environment(pawn.get_actor_location())
        water = air.water
        close = stage in (9, 12)
        assert bool(gear.near_body) == close
        for piece in (outfit.portrait, outfit.cloak):
            assert piece.get_editor_property("owner_no_see") == close
        for piece in (outfit.tunic, outfit.boots):
            material = piece.get_material(0)
            assert abs(material.get_scalar_parameter_value("BootWetness")-gear.boot_wetness) < .001
            assert abs(material.get_scalar_parameter_value("NearView")-float(close)) < .001
        if stage == 4:
            assert water.valid and water.is_creek and gear.water_contact
            assert gear.boot_wetness > .8 and gear.boot_wetness > gear.fabric_wetness+.4
            assert outfit.shoulder_wetness < .15 and outfit.hair_wetness < .15
            initial = outfit.hair_wetness
        if stage == 12:
            assert initial is not None and outfit.hair_wetness > initial+.02
            assert gear.boot_wetness > .25 and gear.fabric_wetness > .02
        u.log(f"EMBODY_FORD stage={stage} creek={water.is_creek} near={close} "
              f"boots={gear.boot_wetness:.3f} tunic={gear.fabric_wetness:.3f} "
              f"hair={outfit.hair_wetness:.3f} hem={outfit.hem_wetness:.3f} "
              f"shoulder={outfit.shoulder_wetness:.3f}")
        sampled.add(stage)
        if stage == 12:
            assert len(sampled) == 5
            u.log("EMBODY_FORD PASS one walker, dry hair at immersion, rain in first person")
            u.unregister_slate_post_tick_callback(token)
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("EMBODY_FORD FAIL")
        u.unregister_slate_post_tick_callback(token)


token = u.register_slate_post_tick_callback(observe)
