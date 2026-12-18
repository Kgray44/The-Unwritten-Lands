"""PIE only. Drive the two local owners' actual Wayfinder menus on ordinary Windward."""
import time
import traceback
import unreal as ue
from GenesisPlayer import player_launched

args = ue.SystemLibrary.get_command_line().lower().split()
if (not {"-unattended", "-renderoffscreen", "-companiontest", "-wayfinderpair"} <= set(args)
        or [a for a in args if a.startswith("-multihome=")] != ["-multihome=127.0.0.1"]):
    raise RuntimeError("Use the leased offscreen loopback route only")

level = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
gs = ue.GameplayStatics
g = ue.ExplorerGesture
shots = "-wayfinderpairshots" in args and "-savetouserdir" in args
deadline = time.monotonic() + 105
phase = "join"
activity = 0
due = 0.
cases = [
    ("Exchange greetings", "Decline", None),
    ("Exchange greetings", "Withdraw invitation", None),
    ("Exchange greetings", "Accept invitation", [g.GREETING, g.GREETING]),
    ("Share the view", "Accept invitation", [g.POINT, g.LOOK]),
    ("Pose together", "Accept invitation", [g.PORTRAIT, g.PORTRAIT]),
    ("High five", "Accept invitation", [g.HIGH_FIVE, g.HIGH_FIVE]),
    ("Shake hands", "Accept invitation", [g.HANDSHAKE, g.HANDSHAKE]),
]


def finish(message):
    global phase, deadline
    ue.log("WAYFINDER_PAIR " + message)
    phase = "quit"
    deadline = time.monotonic() + 9.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(_):
    global phase, activity, due
    if phase == "quit":
        if not level.is_in_play_in_editor() or time.monotonic() > deadline:
            ue.unregister_slate_post_tick_callback(handle)
            ue.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            return finish("DEFER player launch")
        if time.monotonic() > deadline:
            return finish(f"FAIL timeout {phase} {activity}")
        worlds = ue.EditorLevelLibrary.get_pie_worlds(False)
        host = next((w for w in worlds if gs.get_game_mode(w)), None)
        peer = next((w for w in worlds if not gs.get_game_mode(w)), None)
        if not host or not peer:
            return
        now = gs.get_time_seconds(host)
        if now < max(2., due):
            return
        a, d = [gs.get_player_character(w, 0) for w in (host, peer)]
        local, remote = [gs.get_all_actors_of_class(w, ue.Character) for w in (host, peer)]
        if not a or not d or len(local) != 2 or len(remote) != 2:
            return
        b = next(p for p in local if p != a)
        c = next(p for p in remote if p != d)
        bodies = [a, b, c, d]
        components = [p.get_component_by_class(ue.ExplorerExpression) for p in bodies]
        if not all(components):
            return
        lead, guest = [gs.get_player_controller(w, 0).get_hud() for w in (host, peer)]
        if not lead or not guest:
            return
        poses = [s.expression.gesture for s in components]
        label, response, paired = cases[activity] if activity < len(cases) else ("Seat", "Stand", None)

        def choose(hud, *labels):
            for item in labels:
                if not hud.review_field_choice(item):
                    raise AssertionError((item, phase, poses))
            if hud.is_field_menu_open():
                raise AssertionError("Expected gameplay after " + labels[-1])

        def step(name, delay=.65):
            global phase, due
            ue.log(f"WAYFINDER_PAIR {label} {phase} {response} {poses}")
            phase, due = name, now + delay

        def capture(world, subject, ui=False):
            if shots:
                ue.log(f"WAYFINDER_PAIR capture {subject}")
                ue.SystemLibrary.execute_console_command(world, "Shot ShowUI" if ui else "Shot",
                                                         gs.get_player_controller(world, 0))

        if phase == "join":
            if not all(s.can_express() for s in components):
                return
            # Check the actual landing before moving either body for contact.
            step("sit")
        elif phase == "offer":
            assert poses == [g.IDLE] * 4
            # On the decline case the invitation arrives while the guest is
            # already looking at Wave. A refresh must land on Back.
            if activity == 0:
                assert guest.review_field_choice("Open")
            choose(lead, "Open", "Together", label)
            step("respond", 1.15 if activity == 0 else .65)
        elif phase == "respond":
            assert poses == [g.OFFERED, g.INVITED] * 2
            if activity != 0:
                assert guest.review_field_choice("Open")
            assert guest.review_field_choice("Check safe focus")
            if activity == 0:
                capture(peer, "incoming invitation", True)
            step("reply", .35)
        elif phase == "reply":
            assert poses == [g.OFFERED, g.INVITED] * 2
            assert guest.review_field_choice("Check safe focus")
            assert guest.review_field_choice("Back")
            assert not guest.is_field_menu_open()
            if response == "Withdraw invitation":
                choose(lead, "Open", response)
            else:
                choose(guest, "Open", response)
            step("paired" if paired else "reset")
        elif phase == "paired":
            assert poses == paired * 2
            capture(host, label)
            step("end", .15)
        elif phase == "end":
            assert poses == paired * 2
            choose(lead if activity % 2 else guest, "Open", "End gesture")
            step("reset")
        elif phase == "reset":
            assert poses == [g.IDLE] * 4
            assert not lead.is_field_menu_open() and not guest.is_field_menu_open()
            activity += 1
            if activity == len(cases):
                return finish("PASS menu consent, four seated bodies and independent standing")
            if activity == 5:
                # Stage a reachable pair only between cases, as in EmbodimentSocial.
                a.set_actor_location(b.get_actor_location() + b.get_actor_forward_vector() * 100. +
                                     ue.Vector(0, 0, 5), False, True)
                a.set_actor_rotation(ue.Rotator(yaw=b.get_actor_rotation().yaw + 180.), True)
            step("offer", 1.25 if activity == 5 else .45)
        elif phase == "sit":
            choose(lead, "Open", "Sit down")
            choose(guest, "Open", "Sit down")
            step("seated", 2.1)
        elif phase == "seated":
            assert poses == [g.SIT] * 4
            # Compare both simulated proxies and both owners against the
            # replicated plane below the hips, including the sloped arrival.
            offsets = [p.mesh.get_socket_location("pelvis") - s.expression.focus_point
                       for p, s in zip(bodies, components)]
            normals = [s.seated_normal() for s in components]
            heights = [v.x*n.x + v.y*n.y + v.z*n.z for v, n in zip(offsets, normals)]
            ue.log(f"WAYFINDER_PAIR pelvis cm, host and guest in each world {heights} "
                   f"vertical={[v.z for v in offsets]} normals={normals}")
            assert all(.997 <= n.z <= 1. for n in normals)
            assert all(abs(h - 14.5) < .3 for h in heights), heights
            assert all(abs(heights[i] - heights[i+2]) < .3 for i in (0, 1)), heights
            assert all(s.seated_amount() > .99 for s in components)
            capture(peer, "both seated")
            step("rise", .25)
        elif phase == "rise":
            assert poses == [g.SIT] * 4
            choose(guest, "Open", "Stand up")
            step("one_seated", 1.6)
        elif phase == "one_seated":
            assert poses == [g.SIT, g.IDLE] * 2
            assert all(components[i].seated_amount() > .99 for i in (0, 2))
            choose(lead, "Open", "Stand up")
            step("stood", 1.6)
        elif phase == "stood":
            assert poses == [g.IDLE] * 4
            ue.log("WAYFINDER_PAIR seat PASS independent standing and four seated bodies")
            step("offer")
    except Exception:
        ue.log_error(traceback.format_exc())
        finish(f"FAIL {phase} {activity}")


handle = ue.register_slate_post_tick_callback(tick)
try:
    settings = level.get_play_settings()
    settings.set_editor_property("play_net_mode", ue.PlayNetMode.PIE_LISTEN_SERVER)
    settings.set_editor_property("run_under_one_process", True)
    settings.set_editor_property("play_number_of_clients", 2)
    settings.set_editor_property("launch_separate_server", False)
    level.editor_request_begin_play_with_settings(settings)
except Exception:
    ue.log_error(traceback.format_exc())
    finish("FAIL setup")
