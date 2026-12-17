"""Observe wardrobe contact in Core's actual dry bank, ford, walk and rain trial."""
import traceback
import unreal as u

args = u.SystemLibrary.get_command_line().split()
assert all(k in args for k in ("-unattended", "-WaymarkTest", "-CreekReview", "-ExplorerBody",
                               "-Embodiment", "-ExplorerStride", "-ExplorerOutfit"))
assert "-BankReview" not in args and "-OutletReview" not in args
import CreekReview as route

sampled = set()
first = None
initial = None
foot_look = None
foot_shots = 0


def observe(dt):
    global first, initial, foot_look, foot_shots
    if route.done:
        u.unregister_slate_post_tick_callback(token)
        return
    # Registered after Core so the transition follows each Shot request.
    stage = route.stage
    try:
        if foot_look:
            # Keep both Core's original view and our independent -79 degree
            # look at the player's own boots. Never change movement or pawn.
            previous_stage, when, rotation = foot_look
            assert previous_stage == stage, "Missed the foot camera window"
            now = u.GameplayStatics.get_time_seconds(route.editor.get_game_world())
            pc = first.get_controller()
            elapsed = now-when
            if foot_shots:
                pc.set_control_rotation(rotation)
                foot_look = None
                return
            if elapsed < .08:
                return
            if elapsed < .38:
                pc.set_control_rotation(u.Rotator(yaw=rotation.yaw, pitch=-79.))
                return
            assert abs((pc.get_control_rotation().pitch+79.+180.)%360.-180.) < .5
            u.SystemLibrary.execute_console_command(route.editor.get_game_world(), "Shot", pc)
            u.log(f"EMBODY_FOOTLOOK stage={stage} pitch=-79")
            foot_shots += 1
            return
        if stage not in (2, 4, 6, 9, 12) or stage in sampled:
            return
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
            assert piece.is_visible() and not piece.get_editor_property("owner_no_see")
            material = piece.get_material(0)
            assert abs(material.get_scalar_parameter_value("BootWetness")-gear.boot_wetness) < .001
            assert abs(material.get_scalar_parameter_value("NearView")-float(close)) < .001
        if stage == 2:
            assert not gear.water_contact and gear.boot_wetness < .1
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
        if stage == 9:
            foot_look = (stage, gs.get_time_seconds(world), pawn.get_controller().get_control_rotation().copy())
        if stage == 12:
            assert foot_shots == 1
            assert len(sampled) == 5
            u.log("EMBODY_FORD PASS one walker, dry hair at immersion, rain in first person")
            u.unregister_slate_post_tick_callback(token)
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("EMBODY_FORD FAIL")
        u.unregister_slate_post_tick_callback(token)


token = u.register_slate_post_tick_callback(observe)
