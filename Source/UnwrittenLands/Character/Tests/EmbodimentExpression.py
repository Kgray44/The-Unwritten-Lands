"""Two-world Windward PIE. Optional requests use the owning connection.

Server entry points are exercised with the actual two possessed controllers.
The peer receives real replicated state and moves by simulated local input.
"""
import math
import time
import traceback

from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from EmbodimentFinish import ADAPTIVE, desired_finish, fitted_head, fitting_color
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().split()
portrait_override = desired_finish(u,args)
# PowerShell may split an unquoted dotted address after '='. Refuse a
# malformed or duplicate multihome before requesting either play world.
if [s.lower() for s in args if s.lower().startswith("-multihome")] != ["-multihome=127.0.0.1"]:
    if "-unattended" in args:
        u.SystemLibrary.quit_editor()
    raise RuntimeError("The paired trial requires one intact loopback address argument")
assert all(flag in args for flag in ("-unattended", "-CompanionTest", "-Embodiment", "-ExplorerExpression"))
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
stage = "join"
due = 0.
deadline = time.monotonic() + 65
done = False
samples = []
waiting = "joining host and client"
arrival = "-ArrivalFitting" in args
portraits = "-SharedPortrait" in args
high_five = "-SharedHighFive" in args
if high_five:
    deadline += 20
handshake = "-SharedHandshake" in args
if handshake:
    assert high_five and "-BlockHighFive" in args
    deadline += 24
requests = "-ExplorerRequests" in args
if requests:
    assert handshake
    deadline += 15
seats = "-SharedSeatTest" in args
reading = "-ExplorerReading" in args
reverse_seats = reading and "-ReadingReverse" in args
if reading:
    assert seats and "-SeatOnly" in args
    deadline += 35
    if "-ReadingReel" in args:
        assert {"-benchmark","-fps=24","-ExplorerShots"}<=set(args)
        deadline += 160
if seats:
    assert requests
    deadline += 16
record = "-ClaspReel" in args
reel = None
if record:
    assert handshake and {"-benchmark","-fps=24","-ExplorerShots"}<=set(args)
    deadline += 45
early = None
shared_hair = {}
watch = {}


def observe_reader(now):
    # Record the actual post-evaluation pose independently in each world.
    # Bone drift is distinct from ground clearance or skin contact.
    if now == watch.get("last"):
        return
    watch["last"] = now
    for name,(p,other,o,viewer) in watch["readers"].items():
        data = watch.setdefault(name,{})
        turn = o.reading_turn()
        if turn<0.:
            assert not data, (name,"lost book",now)
            continue
        assert turn>=data.get("turn",0.),(name,turn,data.get("turn"))
        data["turn"] = turn
        hip = p.mesh.get_socket_location("pelvis")-o.expression.focus_point
        n = o.seated_normal()
        height = hip.x*n.x+hip.y*n.y+hip.z*n.z
        feet = [p.mesh.get_socket_location(b) for b in ("foot_l","ball_l","foot_r","ball_r")]
        drift = max((v-w).length() for v,w in zip(feet,data.setdefault("plant",feet)))
        wrists = [p.mesh.get_socket_location(b) for b in ("hand_l","hand_r")]
        step = max((v-w).length() for v,w in zip(wrists,data.get("wrists",wrists)))
        data["wrists"] = wrists
        dt = now-data.get("at",now)
        data["at"] = now
        width,high = viewer.get_viewport_size()
        points = wrists+[other.mesh.get_socket_location("pelvis")]
        projected = [viewer.project_world_location_to_screen(v,False) for v in points]
        framed = all(q and 0.<q.x<width and 0.<q.y<high for q in projected)
        if .05<turn<.95:
            data["middle"] = True
            if "-ReadingReel" in args:
                assert framed, (name,"check viewport",projected)
        u.log(f"WREN_VIEW viewer={name} t={now:.4f} dt={dt:.4f} page={turn:.4f} "
              f"hip_cm={height:.3f} boot_drift_cm={drift:.3f} wrist_step_cm={step:.3f} framed={int(framed)}")
        assert abs(height-14.5)<.3 and drift<.75 and math.isfinite(step), (name,height,drift,step)
        if "-ReadingReel" in args and dt:
            assert abs(dt-1./24.)<.001, (name,dt)


def finish(result):
    global done, deadline
    u.log("EMBODY_EXPRESSION " + result)
    done = True
    deadline = time.monotonic() + 8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def check(dt):
    global stage, due, stale, origin, steps, baseline, target, facing, waiting, original, copper, umber, early
    global barrier, meeting, parked, blocked_ticket, low, reel, hands, old_request
    global rejected_offers, rejected_replies, replacement, seated_tickets, seat_angles
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() > deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player launched")
            return
        if time.monotonic() > deadline:
            raise RuntimeError(f"Timed out in {stage} ({waiting})")
        worlds = u.EditorLevelLibrary.get_pie_worlds(False)
        host = next((w for w in worlds if gs.get_game_mode(w)), None)
        peer = next((w for w in worlds if not gs.get_game_mode(w)), None)
        if host and arrival and early is None:
            # Choose once while only the host is present. Never infer this
            # ordering from the first fully joined frame of the route.
            lead = gs.get_player_character(host, 0)
            if lead and lead.get_controller():
                if len(gs.get_all_actors_of_class(host, u.Character)) != 1 or (
                        peer and gs.get_all_actors_of_class(peer, u.Character)):
                    raise RuntimeError("missed the pre-arrival fitting window")
                dresser = lead.get_component_by_class(u.ExplorerWardrobe)
                settings = lead.get_component_by_class(u.ExplorerAttire)
                if dresser and settings:
                    original = dresser.appearance.copy()
                    early = original.copy()
                    early.hair_color = u.LinearColor(.153,.055,.017,1.)
                    early.iris_color = u.LinearColor(.04,.079,.088,1.)
                    early.tip_length_cm = 1.8
                    assert settings.choose_appearance(lead.get_controller(), early)
                    u.log("EMBODY_ARRIVAL chosen before peer possession")
        if not host or not peer:
            return
        now = gs.get_time_seconds(host)
        if reel is not None:
            reel.frame(u,host,now)
        if reading and stage in ("walk_to_fire","approach_stop","seat_ready","guest_seated",
                                 "reading_reach","side_by_side","guest_stood","both_up"):
            if stage in ("side_by_side","guest_stood"):
                observe_reader(now)
            if "-ReadingReel" in args:
                # PIE shares one global screenshot request. Capture the active
                # viewport only and verify its identity in the resulting take.
                w = peer if "-ReadingGuestView" in args else host
                u.SystemLibrary.execute_console_command(w, "Shot", gs.get_player_controller(w, 0))
        if now < due or now < 1.:
            return
        teams = [gs.get_all_actors_of_class(world, u.Character) for world in (host, peer)]
        a, d = (gs.get_player_character(world, 0) for world in (host, peer))
        if not a or not d or any(len(team) != 2 for team in teams):
            return
        b = next(p for p in teams[0] if p != a)
        c = next(p for p in teams[1] if p != d)
        pawns = (a, b, c, d)  # authority A/B, observer A and autonomous B
        components = [p.get_component_by_class(u.ExplorerExpression) for p in pawns]
        waiting = f"installed={[bool(o) for o in components]}"
        if not all(components):
            return
        assert all(len(p.get_components_by_class(u.ExplorerExpression)) == 1 for p in pawns)
        x, y, other_x, other_y = components
        pc, pc2, client = (p.get_controller() for p in (a, b, d))
        G = u.ExplorerGesture
        wardrobe = "-ExplorerOutfit" in args
        if wardrobe:
            clothes = [p.get_component_by_class(u.ExplorerAttire) for p in pawns]
            if not all(clothes):
                return

        def check_fit(expected):
            if not wardrobe:
                return
            assert [garment.worn for garment in clothes] == expected
            for p, code in zip(pawns, expected):
                dress = p.get_component_by_class(u.ExplorerWardrobe)
                assert dress and dress.portrait.is_visible()
                parts = (dress.tunic, dress.boots, dress.cloak)
                assert all(part.is_visible() == bool(code & (1 << i)) for i, part in enumerate(parts))
                for i, name in enumerate(("TunicOn","BootsOn")):
                    assert p.mesh.get_material(0).get_scalar_parameter_value(name) == float(bool(code & (1 << i)))

        def check_looks(host_look, peer_look):
            # Inspect the actual dynamic materials, including both simulated
            # proxies. A replicated property alone is insufficient.
            for pawn, look in zip(pawns, (host_look, peer_look)*2):
                dress = pawn.get_component_by_class(u.ExplorerWardrobe)
                mat = dress.portrait.get_material(0)
                if portrait_override:
                    assert mat.get_editor_property("parent").get_name() == portrait_override
                for field, label in (("skin_tone", "SkinTone"), ("iris_color", "IrisColor"),
                                     ("hair_color", "HairColor")):
                    expected = getattr(look, field)
                    for actual in (getattr(dress.appearance, field), fitting_color(mat,label)):
                        assert all(abs(getattr(actual, k)-getattr(expected, k)) < .0001 for k in "rgb"), label
                assert abs(mat.get_scalar_parameter_value("TipLengthCm") - look.tip_length_cm) < .001
                assert abs(mat.get_scalar_parameter_value("RainClumping") - look.rain_clumping) < .001
                assert abs(dress.appearance.hair_response - look.hair_response) < .001
                if "-ExplorerFullHair" in args:
                    assert mat.get_scalar_parameter_value("UseHairFlow")==1.
                    assert abs(mat.get_scalar_parameter_value("HairWetness")-dress.hair_wetness)<.001

        def next_step(name, delay):
            global stage, due
            stage, due = name, now + delay
            u.log(f"EMBODY_EXPRESSION stage={stage} server_s={now:.3f}")

        def wrist_height(p):
            return p.mesh.get_socket_location("hand_r").z - p.mesh.get_socket_location("upperarm_r").z

        def elevations():
            return [round(wrist_height(p), 2) for p in pawns]

        def check_shared_hair(step):
            if "-ExplorerFullHair" not in args:
                return
            travel = []
            for i,p in enumerate(pawns):
                fit = p.get_component_by_class(u.ExplorerWardrobe)
                mat = fit.portrait.get_material(0)
                assert not fit.portrait.get_editor_property("owner_no_see")
                assert mat.get_scalar_parameter_value("UseHairFlow")==1.
                assert abs(mat.get_scalar_parameter_value("HairWetness")-fit.hair_wetness)<.001
                field = mat.get_texture_parameter_value("HairFlow")
                steps = fit.get_hair_step_count()
                uploads = fit.get_hair_upload_count()
                crown = fit.get_hair_guide_offset(0)
                end = fit.get_hair_guide_offset(168+5*24+12)-crown
                if step!="clasp_ready":
                    tex,n,m,top,tip = shared_hair[i]
                    assert field==tex and steps>n and uploads>m, (i,step,steps,n,uploads,m)
                    motion = (crown-top).length(),(end-tip).length()
                    assert min(motion)>1e-6, (i,step,motion)
                    travel.append(tuple(round(v,5) for v in motion))
                shared_hair[i] = field,steps,uploads,crown,end
            assert len({entry[0].get_path_name() for entry in shared_hair.values()})==4
            u.log(f"EMBODY_SHARED_HAIR {step} crown_and_relative_nape_cm={travel}")

        def check_glance(step):
            if step in ("clasp_ready","reach","grip","lift","dip","clasp_withdraw","clasp_rest"):
                check_shared_hair(step)
            if "-ExplorerGlance" not in args:
                return
            assert handshake and wardrobe and portrait_override in ADAPTIVE
            vertical,near,errors = [],[],[]
            heads = [p.get_component_by_class(u.ExplorerWardrobe).portrait for p in pawns]
            # Check the two rendered eye midpoints, independently of the
            # root separation the game uses to avoid cross-tick coupling.
            eyes = [h.get_world_location()+h.get_forward_vector()*7.84+h.get_up_vector()*4.119
                    for h in heads]
            for i,p in enumerate(pawns):
                fit = p.get_component_by_class(u.ExplorerWardrobe)
                assert fit.get_editor_property("grip_glance")==1.
                aim = fit.gaze_degrees
                eye = fit.portrait.get_material(0).get_vector_parameter_value("Gaze")
                assert abs(math.degrees(eye.r)-aim.x)<.001 and abs(math.degrees(eye.g)-aim.y)<.001
                assert abs(math.degrees(eye.a)-fit.convergence_degrees)<.001
                assert -13.001<=aim.y<=8.001 and abs(aim.x)<=10.001
                vertical.append(round(aim.y,3))
                near.append(round(fit.convergence_degrees,3))
                if step in ("dip","lift"):
                    ray = eyes[i^1]-eyes[i]
                    def project(axis):
                        return ray.x*axis.x+ray.y*axis.y+ray.z*axis.z
                    side = project(heads[i].get_right_vector())
                    front = project(heads[i].get_forward_vector())
                    errors.append(round(math.degrees(math.atan2(side,front)-eye.r),3))
            u.log(f"EMBODY_GLANCE {step} pitch={vertical} near={near} yaw_error_deg={errors}")
            if step=="reach":
                assert max(vertical)<-6. and min(near)>1.94,(vertical,near)
            elif step in ("dip","lift"):
                assert min(vertical)>-8. and max(near)<1.91,(vertical,near)
                assert max(map(abs,errors))<5.,errors
            elif step in ("clasp_ready","clasp_rest","clasp_swap","walk_free"):
                assert max(map(abs,vertical))<1.6 and max(near)<.25,(vertical,near)

        def all_are(action):
            return all(o.expression.gesture == action for o in components)

        def orientations():
            return [p.get_actor_rotation().yaw for p in pawns] + [
                angle for owner in (pc, client) for angle in
                (owner.get_control_rotation().pitch, owner.get_control_rotation().yaw)]

        def capture():
            if not record and "-ReadingReel" not in args and "-ExplorerShots" in args:
                u.SystemLibrary.execute_console_command(host, "Shot", pc)

        def key(action):
            u.SystemLibrary.execute_console_command(peer, "Input." + action + "key W", client)

        if stage == "join":
            ready = [o.can_express() for o in components]
            waiting = f"ready={ready}, speeds={[round(p.get_velocity().length(), 1) for p in pawns]}"
            if not pc or not pc2 or not client or not all(ready):
                return
            if seats and "-SeatOnly" in args:
                hands = [p.get_component_by_class(u.ExplorerHands) for p in pawns]
                assert all(hands)
                steps = 0.
                check_shared_hair("clasp_ready")
                next_step("seat_ground",.8)
                return
            if wardrobe:
                check_fit([7,7,7,7])
                if "-ExplorerRidge" in args:
                    for p in pawns:
                        tunic = p.get_component_by_class(u.ExplorerWardrobe).tunic
                        assert tunic.get_skinned_asset().get_name()=="SK_RidgeTunic"
                        assert tunic.get_editor_property("leader_pose_component")==p.mesh
                        assert tunic.get_num_materials()==1 and tunic.get_num_lods()==2
                        if "-RidgeLow" in args:
                            tunic.set_forced_lod(2)
                    u.log("EMBODY_REFIT PASS four Ridge followers with two levels and one material")
                if portrait_override:
                    heads = [p.get_component_by_class(u.ExplorerWardrobe).portrait for p in pawns]
                    finishes = [head.get_material(0) for head in heads]
                    assert len({m.get_path_name() for m in finishes}) == 4
                    assert all(head.get_editor_property("static_mesh").get_name() == fitted_head(args)
                               for head in heads)
                    assert all(m.get_editor_property("parent").get_name() == portrait_override
                               for m in finishes)
                    material = finishes[0].get_editor_property("parent").get_name()
                    u.log(f"EMBODY_FACES PASS four separate {material} instances on join")
                    if "-ExplorerFullHair" in args:
                        fields = [m.get_texture_parameter_value("HairFlow") for m in finishes]
                        assert all(m.get_scalar_parameter_value("UseHairFlow")==1. for m in finishes)
                        assert all(field and field.get_path_name().startswith("/Engine/Transient") and
                                   field.blueprint_get_size_x()==24 and field.blueprint_get_size_y()==14
                                   for field in fields)
                        assert len({field.get_path_name() for field in fields})==4
                        u.log("EMBODY_SHARED_HAIR PASS four independent 336-guide fields")
                assert not clothes[1].wear(pc, False, False, False)
                assert not clothes[3].wear(client, False, False, False)
                assert clothes[1].wear(pc2, True, False, False)
                if arrival:
                    assert early is not None
                    check_looks(early, original)
                    u.log("EMBODY_ARRIVAL PASS original choice reached new peer material")
                    assert clothes[0].restore_appearance(pc)
                else:
                    original = a.get_component_by_class(u.ExplorerWardrobe).appearance.copy()
                    check_looks(original, original)
                copper = original.copy()
                copper.skin_tone = u.LinearColor(.29,.137,.082,1.)
                copper.iris_color = u.LinearColor(.066,.112,.083,1.)
                copper.hair_color = u.LinearColor(.146,.044,.017,1.)
                copper.tip_length_cm = 1.35
                copper.hair_response = .86
                copper.rain_clumping = .61
                umber = original.copy()
                umber.skin_tone = u.LinearColor(.151,.071,.045,1.)
                umber.iris_color = u.LinearColor(.049,.024,.012,1.)
                umber.hair_color = u.LinearColor(.014,.007,.004,1.)
                umber.tip_length_cm = -.44
                umber.hair_response = 1.22
                umber.rain_clumping = .93
                assert not clothes[0].choose_appearance(pc2, umber)
                assert not clothes[3].choose_appearance(client, copper)
                for field, value in (("tip_length_cm", 2.1), ("hair_response", -.1),
                                     ("rain_clumping", 1.2), ("iris_color", u.LinearColor(2.,0.,0.,1.))):
                    bad = copper.copy()
                    setattr(bad, field, value)
                    assert not clothes[1].choose_appearance(pc2, bad)
                assert clothes[1].choose_appearance(pc2, copper)
                assert clothes[1].choose_appearance(pc2, copper)
                assert not clothes[1].restore_appearance(pc)
            assert x.can_offer_greeting(b) and not x.can_offer_greeting(a)
            assert not x.offer_greeting(pc2, b)
            assert not y.perform_gesture(pc, G.WAVE)
            assert not x.perform_gesture(pc, G.GREETING)
            assert not other_y.perform_gesture(client, G.WAVE)
            origin = b.get_actor_location()
            if "-ExplorerShots" in args:
                # In the disposable host view, frame both faces and keep
                # the client camera untouched. No pawn rotation or teleport.
                pc.toggle_clean_view()
                arm = a.get_component_by_class(u.SpringArmComponent)
                center = (origin-a.get_actor_location())*.5 + u.Vector(0,0,13)
                quiet = u.PropertyAccessChangeNotifyMode.NEVER
                arm.set_editor_property("target_offset", center, quiet)
                arm.set_editor_property("target_arm_length", 266., quiet)
                pc.set_control_rotation(u.Rotator(yaw=167., pitch=-5.))
            baseline = elevations()
            u.log(f"EMBODY_EXPRESSION resting_wrist_minus_shoulder_cm={baseline}")
            assert x.offer_greeting(pc, b)
            assert not x.accept_greeting(pc, x.expression.ticket)
            assert not y.accept_greeting(pc, y.expression.ticket)
            assert not y.offer_greeting(pc2, a)
            assert not y.perform_gesture(pc2, G.POINT)
            next_step("pending", .65)

        elif stage == "pending":
            if wardrobe:
                check_fit([7,1,7,1])
                check_looks(original, copper)
                assert clothes[0].choose_appearance(pc, umber)
                assert clothes[1].wear(pc2, True, True, True)
            assert [o.expression.gesture for o in components] == [G.OFFERED, G.INVITED]*2
            assert other_x.expression.partner == d and other_y.expression.partner == c
            assert all(abs(v-w) < 12 for v, w in zip(elevations(), baseline)), "pose before consent"
            if wardrobe:
                assert all(p.get_component_by_class(u.ExplorerWardrobe).greeting_smile < .001 for p in pawns)
            stale = y.expression.ticket.copy()
            assert not y.cancel_expression(pc, stale)
            assert y.cancel_expression(pc2, stale)
            assert x.can_express() and y.can_express()
            assert x.offer_greeting(pc, b)
            assert not y.accept_greeting(pc2, stale)
            assert not y.accept_view(pc2, y.expression.ticket)
            assert y.accept_greeting(pc2, y.expression.ticket)
            assert not y.accept_greeting(pc2, y.expression.ticket)
            assert not x.cancel_expression(pc, stale)
            next_step("paired", .95)

        elif stage == "paired":
            check_fit([7,7,7,7])
            if wardrobe:
                check_looks(umber, copper)
                if "-ExplorerClassicPortrait" not in args:
                    amplitudes = [p.get_component_by_class(u.ExplorerWardrobe).greeting_smile for p in pawns]
                    u.log(f"EMBODY_SMILES amplitudes={amplitudes}")
                    for p in pawns:
                        dress = p.get_component_by_class(u.ExplorerWardrobe)
                        cue = dress.portrait.get_material(0).get_vector_parameter_value("FaceMotion").g
                        assert dress.greeting_smile > .73 and abs(dress.greeting_smile-cue) < .001
            assert all_are(G.GREETING)
            frames = [o.expression for o in components]
            assert len({f.ticket.export_text() for f in frames}) == 1
            assert max(f.start_seconds for f in frames) - min(f.start_seconds for f in frames) < .001
            assert abs(gs.get_game_state(peer).get_server_world_time_seconds() - now) < .35
            raised = elevations()
            u.log(f"EMBODY_EXPRESSION shared_wrist_minus_shoulder_cm={raised}")
            assert min(raised) > 4., "missing raised arm on a local or observed copy"
            assert (b.get_actor_location()-origin).length() < 2.
            samples.append(a.mesh.get_socket_location("index_03_r").y)
            if len(samples) == 1:
                capture()
            if len(samples) < 5:
                next_step("paired", .14)
                return
            assert max(samples)-min(samples) > 4., "stationary hand"
            assert x.cancel_expression(pc, x.expression.ticket)
            next_step("released", .62)

        elif stage == "released":
            assert all_are(G.IDLE)
            assert all(abs(v-w) < 12 for v, w in zip(elevations(), baseline))
            assert y.offer_greeting(pc2, a)
            assert x.accept_greeting(pc, x.expression.ticket)
            assert x.cancel_expression(pc, x.expression.ticket)
            assert x.can_express() and y.can_express()
            if "-ExplorerShots" in args:
                pc.set_control_rotation(u.Rotator(yaw=0.))
            assert x.perform_gesture(pc, G.WAVE) and y.perform_gesture(pc2, G.POINT)
            if "-ExplorerShots" in args:
                pc.set_control_rotation(u.Rotator(yaw=147., pitch=-3.))
            next_step("solo", 1.)

        elif stage == "solo":
            assert x.expression.gesture == other_x.expression.gesture == G.WAVE
            assert y.expression.gesture == other_y.expression.gesture == G.POINT
            for p in (a, c):
                assert wrist_height(p) > 4.
            reaches = [(p.mesh.get_socket_location("hand_r")-p.mesh.get_socket_location("upperarm_r")).x for p in (b, d)]
            u.log(f"EMBODY_EXPRESSION point_reach_cm={reaches}")
            assert min(reaches) > 30.
            capture()
            next_step("complete", 2.8)

        elif stage == "complete":
            assert all_are(G.IDLE)
            pc.set_control_rotation(u.Rotator(roll=0, pitch=12, yaw=30))
            assert x.perform_gesture(pc, G.LOOK) and y.perform_gesture(pc2, G.REST)
            if "-ExplorerShots" in args:
                pc.set_control_rotation(u.Rotator(yaw=191., pitch=-3.))
            next_step("rest", .95)

        elif stage == "rest":
            assert other_x.expression.gesture == G.LOOK and abs(other_x.expression.aim_yaw-30.) < 1.
            assert other_y.expression.gesture == G.REST
            spreads = [(p.mesh.get_socket_location("hand_r")-p.mesh.get_socket_location("hand_l")).length() for p in (b, d)]
            u.log(f"EMBODY_EXPRESSION resting_wrist_span_cm={spreads}")
            assert 19. < min(spreads) and max(spreads) < 32.
            for p in (b, d):
                left, right = (p.mesh.get_socket_location("hand_"+suffix) for suffix in ("l", "r"))
                span, axis = right-left, p.get_actor_right_vector()
                assert span.x*axis.x + span.y*axis.y + span.z*axis.z > 18., "crossed gloves"
                if wardrobe:
                    assert p.get_component_by_class(u.ExplorerWardrobe).greeting_smile < .01
            capture()
            assert x.cancel_expression(pc, x.expression.ticket)
            assert y.cancel_expression(pc2, y.expression.ticket)
            assert x.offer_greeting(pc, b)
            next_step("expires", x.expression.end_seconds-now+.5)

        elif stage == "expires":
            assert all_are(G.IDLE), "invitation failed to expire"
            here = a.get_actor_location()
            target = here + u.Vector(1500, 800, 850)
            facing = orientations()
            assert not x.offer_view(pc2, b, target)
            assert not x.offer_view(pc, b, here)
            assert not x.offer_view(pc, b, here + u.Vector(-2100, 0, 0))
            assert not x.offer_view(pc, b, here + u.Vector(30000, 0, 0))
            assert not x.offer_view(pc, b, here + u.Vector(1000, 0, 2300))
            assert x.offer_view(pc, b, target)
            assert not y.accept_greeting(pc2, y.expression.ticket)
            assert not y.accept_view(pc, y.expression.ticket)
            if portraits:
                assert not y.accept_portrait(pc2, y.expression.ticket)
            next_step("view_offer", .5)

        elif stage == "view_offer":
            assert other_y.expression.invitation == u.ExplorerInvitation.SHARED_VIEW
            assert other_y.expression.gesture == G.INVITED
            assert y.accept_view(pc2, y.expression.ticket)
            next_step("point_together", 1.4)

        elif stage == "point_together":
            frames = [o.expression for o in components]
            assert [f.gesture for f in frames] == [G.POINT, G.LOOK]*2
            assert all((f.focus_point-target).length() < .01 for f in frames)
            assert len({f.ticket.export_text() for f in frames}) == 1
            assert max(f.start_seconds for f in frames) - min(f.start_seconds for f in frames) < .001
            angles = [round(f.aim_yaw, 2) for f in frames]
            assert angles[:2] == angles[2:] and abs(angles[0]-angles[1]) > 1.
            assert all(abs(v-w) < .5 for v, w in zip(facing, orientations()))
            assert min(wrist_height(p) for p in (a, c)) > 5.
            assert max(wrist_height(p) for p in (b, d)) < 0.
            if wardrobe:
                for p, frame in zip(pawns, frames):
                    gaze = p.get_component_by_class(u.ExplorerWardrobe).gaze_degrees
                    assert abs(gaze.x-frame.aim_yaw*.10) < .5 and abs(gaze.y-frame.aim_pitch*.12) < .5
            u.log(f"EMBODY_EXPRESSION shared_view_yaws={angles} camera and facing retained")
            capture()
            if wardrobe:
                check_looks(umber, copper)
                assert clothes[1].restore_appearance(pc2)
            assert y.cancel_expression(pc2, y.expression.ticket)
            next_step("view_reset", .56)

        elif stage == "view_reset":
            if wardrobe:
                check_looks(umber, original)
                assert clothes[0].restore_appearance(pc)
            assert all_are(G.IDLE)
            assert x.offer_view(pc, b, target) and y.accept_view(pc2, y.expression.ticket)
            assert x.cancel_expression(pc, x.expression.ticket)
            assert x.can_express() and y.can_express()
            assert x.offer_greeting(pc, b) and y.accept_greeting(pc2, y.expression.ticket)
            next_step("withdraw", 1.05)

        elif stage == "withdraw":
            if wardrobe:
                check_looks(original, original)
                u.log("EMBODY_FITTING PASS independent appearance, guards, two worlds and restore")
            assert all_are(G.GREETING)
            assert y.cancel_expression(pc2, y.expression.ticket)
            assert x.can_express() and y.can_express()
            if not portraits:
                assert x.offer_greeting(pc, b) and y.accept_greeting(pc2, y.expression.ticket)
                next_step("move", .98)
                return
            # Choose a lens point between the two eye axes. This fixture sets
            # up its own camera before the invitation, leaving both owners
            # untouched through the interaction.
            mid = (a.get_actor_location()+b.get_actor_location())*.5
            if "-ExplorerShots" in args:
                arm = a.get_component_by_class(u.SpringArmComponent)
                quiet = u.PropertyAccessChangeNotifyMode.NEVER
                arm.set_editor_property("target_offset", mid-a.get_actor_location()+u.Vector(0,0,38), quiet)
                arm.set_editor_property("target_arm_length", 320., quiet)
                pc.set_control_rotation(u.Rotator(yaw=180., pitch=-4.3))
            next_step("frame_lens", .65)

        elif stage == "frame_lens":
            mid = (a.get_actor_location()+b.get_actor_location())*.5
            # Propose the actual settled lens position, including Core's
            # vertical camera pivot. Do not move the target after consent.
            if "-ExplorerShots" in args:
                target = gs.get_player_camera_manager(host, 0).get_camera_location().copy()
            else:
                target = mid+u.Vector(319., 0., 62.)
            facing = orientations()
            assert not x.offer_portrait(pc2, b, target)
            assert not x.offer_portrait(pc, b, mid)
            assert not x.offer_portrait(pc, b, mid+u.Vector(-300,0,60))
            assert not x.offer_portrait(pc, b, mid+u.Vector(2050,0,60))
            assert not other_y.offer_portrait(client, c, target)
            assert x.offer_portrait(pc, b, target)
            # Reflected structs are live views. Freeze the original value
            # before cancelling so this tests an actual stale reply.
            stale = x.expression.ticket.copy()
            old_id = stale.export_text()
            assert y.cancel_expression(pc2, stale)
            assert x.offer_portrait(pc, b, target)
            assert old_id == stale.export_text() and old_id != y.expression.ticket.export_text()
            assert not y.accept_portrait(pc2, stale)
            assert not x.accept_portrait(pc, x.expression.ticket)
            assert y.expression.gesture == G.INVITED
            assert not y.accept_portrait(pc, y.expression.ticket)
            assert not y.accept_view(pc2, y.expression.ticket)
            assert not y.accept_greeting(pc2, y.expression.ticket)
            next_step("portrait_offer", .9)

        elif stage == "portrait_offer":
            assert [o.expression.gesture for o in components] == [G.OFFERED, G.INVITED]*2
            assert all(o.expression.invitation == u.ExplorerInvitation.PORTRAIT for o in components)
            if wardrobe:
                assert max(p.get_component_by_class(u.ExplorerWardrobe).greeting_smile for p in pawns) < .02
            assert not other_y.accept_portrait(client, other_y.expression.ticket)
            assert y.accept_portrait(pc2, y.expression.ticket)
            assert not y.accept_portrait(pc2, y.expression.ticket)
            next_step("portrait_pose", 1.47)

        elif stage == "portrait_pose":
            assert all_are(G.PORTRAIT)
            frames = [o.expression for o in components]
            assert all((f.focus_point-target).length() < .01 for f in frames)
            assert len({f.ticket.export_text() for f in frames}) == 1
            assert max(f.start_seconds for f in frames)-min(f.start_seconds for f in frames) < .001
            assert all(abs(f.end_seconds-f.start_seconds-6.) < .001 for f in frames)
            assert max(abs(q-r) for q, r in zip(facing, orientations())) < .5
            angles = [round(f.aim_yaw, 2) for f in frames]
            assert angles[:2] == angles[2:] and angles[0]*angles[1] < 0.
            heights = []
            for p, frame in zip(pawns, frames):
                # Measure the projected reach of the posed glove from
                # the shoulder midpoint in each evaluated body.
                origin_l, origin_r = [p.mesh.get_socket_location("upperarm_"+key) for key in ("l","r")]
                hand = p.mesh.get_socket_location("hand_r" if frame.aim_yaw < 0 else "hand_l")
                heights.append(round(hand.z-(origin_l.z+origin_r.z)*.5, 1))
                if wardrobe:
                    dress = p.get_component_by_class(u.ExplorerWardrobe)
                    assert abs(dress.gaze_degrees.x-frame.aim_yaw*.10) < .5
                    cue = dress.portrait.get_material(0).get_vector_parameter_value("FaceMotion").g
                    assert dress.greeting_smile > .78 and abs(dress.greeting_smile-cue) < .001
            if "-ExplorerShots" in args:
                lens = gs.get_player_camera_manager(host, 0).get_camera_location()
                error = (target-lens).length()
                u.log(f"EMBODY_PORTRAIT_POSE lens_gap_cm={error:.2f}")
                assert error < 5., (target,lens)
            u.log(f"EMBODY_PORTRAIT_POSE yaw={angles} wrist_cm={heights} cameras retained")
            assert min(heights) > -46. and max(heights) < -39., heights
            assert (b.get_actor_location()-origin).length() < 2.
            capture()
            assert x.cancel_expression(pc, x.expression.ticket)
            next_step("portrait_cancel", .86)

        elif stage == "portrait_cancel":
            assert all_are(G.IDLE)
            assert y.offer_portrait(pc2, a, target) and x.accept_portrait(pc, x.expression.ticket)
            assert x.cancel_expression(pc, x.expression.ticket)
            assert x.offer_portrait(pc, b, target) and y.accept_portrait(pc2, y.expression.ticket)
            next_step("move", 1.25)

        elif stage == "move":
            assert all_are(G.PORTRAIT if portraits else G.GREETING)
            key("+")
            next_step("stop", .72)

        elif stage == "stop":
            key("-")
            assert all_are(G.IDLE)
            assert not y.perform_gesture(pc2, G.REST)
            steps = (b.get_actor_location() - origin).length()
            assert steps > 80.
            next_step("recover", .9)

        elif stage == "recover":
            assert x.can_express() and y.can_express() and all_are(G.IDLE)
            assert (d.get_actor_location() - b.get_actor_location()).length() < 15.
            if portraits:
                u.log("EMBODY_PORTRAIT_POSE PASS guards, agreement, gaze, release and walk away")
            if not high_five:
                finish(f"PASS two PIE worlds, four poses, consent, greeting, shared view, expiry, cancel, movement_cm={steps:.1f}")
                return
            assert not x.offer_high_five(pc, b)
            # Disposable test setup only. Stage the host, leaving the
            # remotely controlled character and its prediction untouched.
            reach = 106. if "-FarHighFive" in args else 100.
            spot = b.get_actor_location()+b.get_actor_forward_vector()*reach
            a.set_actor_location(spot+u.Vector(0,0,5), False, True)
            a.set_actor_rotation(b.get_actor_rotation(), True)
            next_step("nearby", .95)

        elif stage == "nearby":
            # The host has settled one metre ahead of the second player.
            # Keep both controllers, clocks and transforms independent.
            poses = [(p.get_actor_location(), p.get_actor_rotation().yaw) for p in pawns]
            u.log(f"EMBODY_HANDS setup={poses} resting={elevations()}")
            assert all_are(G.IDLE) and all(o.can_express() for o in components)
            assert not x.offer_high_five(pc, b), "offer while facing away"
            a.set_actor_rotation(u.Rotator(yaw=b.get_actor_rotation().yaw+170.), True)
            if "-ExplorerShots" in args:
                mid = (a.get_actor_location()+b.get_actor_location())*.5
                arm = a.get_component_by_class(u.SpringArmComponent)
                quiet = u.PropertyAccessChangeNotifyMode.NEVER
                arm.set_editor_property("target_offset", mid-a.get_actor_location()+u.Vector(0,0,33), quiet)
                close = "-ClaspClose" in args
                arm.set_editor_property("target_arm_length", 75. if close else 168. if record else 194., quiet)
                if close:
                    arm.set_editor_property("target_offset",mid-a.get_actor_location()+u.Vector(0,0,24),quiet)
                pc.set_control_rotation(u.Rotator(yaw=b.get_actor_rotation().yaw+(111. if close else 84.),
                                                   pitch=-24. if close else -5.))
            next_step("face_to_face", .85)

        elif stage == "face_to_face":
            baseline = elevations()
            facing = orientations()
            origin = [p.get_actor_location().copy() for p in pawns]
            u.log(f"EMBODY_HANDS facing={facing} delta={origin[0]-origin[1]} ready={[o.can_express() for o in components]}")
            assert x.can_offer_high_five(b) and y.can_offer_high_five(a)
            if "-FarHighFive" in args:
                assert abs(math.hypot(origin[0].x-origin[1].x,origin[0].y-origin[1].y)-106.)<.02
            assert not x.can_offer_greeting(b) and not x.can_offer_high_five(a)
            assert not y.offer_high_five(pc, a)
            assert not x.perform_gesture(pc, G.HIGH_FIVE)
            assert not other_y.offer_high_five(client, c)
            if "-BlockHighFive" in args:
                tag = "EmbodimentReachTest"
                barrier, = gs.get_all_actors_with_tag(host, tag)
                assert not gs.get_all_actors_with_tag(peer, tag)
                meeting = (origin[0]+origin[1])*.5+u.Vector(0,0,65)
                parked = meeting+u.Vector(0,120,0)
                assert barrier.set_actor_location(meeting,False,True)
                assert not x.can_offer_high_five(b) and not y.can_offer_high_five(a)
                assert not x.offer_high_five(pc,b)
                assert barrier.set_actor_location(parked,False,True)
                assert x.offer_high_five(pc,b)
                assert barrier.set_actor_location(meeting,False,True)
                assert not y.accept_high_five(pc2,y.expression.ticket)
                assert x.cancel_expression(pc,x.expression.ticket)
                assert barrier.set_actor_location(parked,False,True)
                u.log("EMBODY_BARRIER PASS obstruction prevented offer and acceptance")
            assert x.offer_high_five(pc, b)
            stale = x.expression.ticket.copy()
            assert y.cancel_expression(pc2, stale)
            assert x.offer_high_five(pc, b)
            # Re-check current alignment on acceptance. A token by itself
            # cannot authorize the activity after one person turns away.
            original_yaw = a.get_actor_rotation().yaw
            a.set_actor_rotation(u.Rotator(yaw=original_yaw-50.), True)
            assert not y.accept_high_five(pc2, y.expression.ticket)
            assert x.cancel_expression(pc, x.expression.ticket)
            a.set_actor_rotation(u.Rotator(yaw=original_yaw), True)
            assert x.offer_high_five(pc, b)
            assert not y.accept_high_five(pc2, stale)
            assert not x.accept_high_five(pc, x.expression.ticket)
            assert not y.accept_high_five(pc, y.expression.ticket)
            assert not y.accept_greeting(pc2, y.expression.ticket)
            assert not y.accept_view(pc2, y.expression.ticket)
            assert not y.accept_portrait(pc2, y.expression.ticket)
            next_step("consent", .57)

        elif stage == "consent":
            assert [o.expression.gesture for o in components] == [G.OFFERED, G.INVITED]*2
            assert all(o.expression.invitation == u.ExplorerInvitation.HIGH_FIVE for o in components)
            if portrait_override in ADAPTIVE:
                assert all(p.get_component_by_class(u.ExplorerWardrobe).convergence_degrees<.02 for p in pawns)
            assert all(abs(v-w) < 12 for v, w in zip(elevations(), baseline))
            assert not other_y.accept_high_five(client, other_y.expression.ticket)
            assert y.accept_high_five(pc2, y.expression.ticket)
            assert not y.accept_high_five(pc2, y.expression.ticket)
            assert not y.cancel_expression(pc2, stale)
            next_step("approach", .71)

        elif stage in ("approach", "touch", "release"):
            assert all_are(G.HIGH_FIVE)
            frames = [o.expression for o in components]
            assert len({f.ticket.export_text() for f in frames}) == 1
            assert all(abs(f.start_seconds-frames[0].start_seconds)<.001 for f in frames)
            assert all((f.focus_point-frames[0].focus_point).length()<.01 for f in frames)
            assert all((p.get_actor_location()-q).length()<1. for p,q in zip(pawns,origin))
            assert all(abs((v-w+180.)%360.-180.)<.65 for v,w in zip(facing,orientations()))
            palms, upright, forward = [], [], []
            for p in pawns:
                wrist, middle, index, pinky = [p.mesh.get_socket_location(k+"_r") for k in
                                               ("hand","middle_01","index_01","pinky_01")]
                palms.append(wrist+(middle-wrist)*.58)
                upright.append(round((middle.z-wrist.z)/(middle-wrist).length(),3))
                across, side = pinky-index, p.get_actor_right_vector()
                forward.append(round((across.x*side.x+across.y*side.y)/across.length(),3))
            gaps = [round((palms[i]-palms[i+1]).length(),2) for i in (0,2)]
            misses = [round((q-frames[0].focus_point).length(),2) for q in palms]
            time_s = now-frames[0].start_seconds
            u.log(f"EMBODY_HANDS {stage} t={time_s:.3f} gaps_cm={gaps} offset_cm={misses} "
                  f"upright={upright} across={forward} wrist_cm={elevations()}")
            if "-ExplorerRidge" in args:
                levels = [p.get_component_by_class(u.ExplorerWardrobe).tunic.get_predicted_lod_level()
                          for p in pawns]
                u.log(f"EMBODY_REFIT {stage} predicted_lods={levels}")
                expected_level = int("-RidgeLow" in args)
                assert levels[:2]==[expected_level]*2, levels
                if "-CheckRestingCloak" in args:
                    hems = [p.get_component_by_class(u.ExplorerWardrobe).hem for p in pawns]
                    heights = [round(v.z,2) for v in hems]
                    behind = [round(-v.x,2) for v in hems]
                    u.log(f"EMBODY_DRAPE {stage} height_cm={heights} back_cm={behind}")
                    # The host pair stand still at arm's length. A Shot readback
                    # can cross the restart threshold between poses.
                    assert all(h<-82. for h in heights[:2]), heights
            # Avoid a readback stall immediately before contact.
            if stage != "approach" or "-FullHandShots" in args:
                capture()
            if stage == "approach":
                assert min(gaps)>12.
                next_step("touch", max(.02,.81-time_s))
            elif stage == "touch":
                assert max(misses)<3.6 and 2.8<min(gaps) and max(gaps)<6.
                assert min(upright)>.96 and min(forward)>.82
                for part in ("thumb_03_r","index_03_r","middle_03_r","pinky_03_r"):
                    points = [p.mesh.get_socket_location(part) for p in pawns]
                    depth, individual = [], []
                    for i in (0,2):
                        axis = origin[i+1]-origin[i]
                        v = points[i+1]-points[i]
                        depth.append(round((v.x*axis.x+v.y*axis.y)/math.hypot(axis.x,axis.y),2))
                        for k,side in ((i,1.),(i+1,-1.)):
                            gap = frames[k].focus_point-points[k]
                            individual.append(round(side*(gap.x*axis.x+gap.y*axis.y)/math.hypot(axis.x,axis.y),2))
                    u.log(f"EMBODY_HANDS {part} signed_separation_cm={depth} plane_margin_cm={individual}")
                    if part=="thumb_03_r":
                        assert min(individual)>.35, (part,individual)
                    assert min(depth) > .9, (part,depth)
                if wardrobe:
                    assert min(p.get_component_by_class(u.ExplorerWardrobe).greeting_smile for p in pawns)>.8
                    if portrait_override in ADAPTIVE:
                        inward = []
                        for p in pawns:
                            dress = p.get_component_by_class(u.ExplorerWardrobe)
                            turn = dress.portrait.get_material(0).get_vector_parameter_value("Gaze").a
                            assert abs(math.degrees(turn)-dress.convergence_degrees)<.001
                            inward.append(round(dress.convergence_degrees,4))
                        assert len(inward)==4 and min(inward)>1.51 and max(inward)<1.79, inward
                        u.log(f"EMBODY_NEAR accepted={inward}")
                next_step("release", .44)
            else:
                assert min(gaps)>12.
                next_step("settled", .88)

        elif stage == "settled":
            assert all_are(G.IDLE)
            assert all(abs(v-w) < 12 for v, w in zip(elevations(), baseline))
            if portrait_override in ADAPTIVE:
                assert all(p.get_component_by_class(u.ExplorerWardrobe).convergence_degrees<.08 for p in pawns)
                u.log("EMBODY_NEAR PASS delayed until accepted, four copies focused and released")
            # Swap initiator, then cancel after the arm starts moving.
            assert y.offer_high_five(pc2, a) and x.accept_high_five(pc, x.expression.ticket)
            next_step("obstruct" if "-BlockHighFive" in args else "break_contact", .83)

        elif stage == "obstruct":
            assert all_are(G.HIGH_FIVE)
            blocked_ticket = x.expression.ticket.copy()
            assert barrier.set_actor_location(meeting,False,True)
            next_step("blocked", .44)

        elif stage == "blocked":
            assert all_are(G.IDLE), "the new obstruction must end contact on all four copies"
            assert max((p.get_actor_location()-q).length() for p,q in zip(pawns,origin))<2.
            assert barrier.set_actor_location(parked,False,True)
            assert y.offer_high_five(pc2,a)
            assert not x.accept_high_five(pc,blocked_ticket)
            assert x.accept_high_five(pc,x.expression.ticket)
            u.log("EMBODY_BARRIER PASS both worlds released, old ticket rejected, new agreement accepted")
            next_step("break_contact", .83)

        elif stage == "break_contact":
            assert all_are(G.HIGH_FIVE)
            assert not x.cancel_expression(pc2, x.expression.ticket)
            assert x.cancel_expression(pc, x.expression.ticket)
            if requests:
                next_step("request_begin", .65)
            else:
                next_step("clasp_offer" if handshake else "again", .65)

        elif stage=="request_begin":
            # A and B on the authority, followed by remote A and owned B on
            # the client. Everything below enters via the local request API.
            hands = [p.get_component_by_class(u.ExplorerHands) for p in pawns]
            assert all(hands) and all_are(G.IDLE)
            home,away,observer,guest = hands
            assert not observer.request_handshake(d) and not away.request_handshake(a)
            assert not guest.request_handshake(a) and not guest.request_handshake(d)
            assert guest.request_handshake(c)
            assert not guest.request_handshake(c)
            assert all_are(G.IDLE)
            next_step("request_decline",.64)

        elif stage=="request_decline":
            assert [o.expression.gesture for o in components]==[G.INVITED,G.OFFERED]*2
            old_request = other_y.expression.ticket.copy()
            assert not hands[3].agree_to_handshake(c,old_request)
            assert not hands[2].end_handshake(old_request)
            assert hands[0].end_handshake(old_request)
            next_step("request_host",.61)

        elif stage=="request_host":
            assert all_are(G.IDLE)
            assert hands[0].request_handshake(b)
            next_step("request_agree",.61)

        elif stage=="request_agree":
            assert [o.expression.gesture for o in components]==[G.OFFERED,G.INVITED]*2
            reply = other_y.expression.ticket.copy()
            assert not hands[3].agree_to_handshake(c,old_request)
            assert not hands[3].end_handshake(old_request)
            assert not hands[3].agree_to_handshake(d,reply)
            assert hands[3].agree_to_handshake(c,reply)
            assert not hands[3].agree_to_handshake(c,reply)
            assert y.expression.gesture==G.INVITED
            next_step("request_stop",1.36)

        elif stage=="request_stop":
            assert all_are(G.HANDSHAKE)
            from EmbodimentClasp import read_pose
            read_pose(u,pawns,components,"remote",now,wardrobe,portrait_override in ADAPTIVE)
            assert hands[3].end_handshake(other_y.expression.ticket)
            assert not hands[3].end_handshake(other_y.expression.ticket)
            assert all_are(G.HANDSHAKE)
            next_step("request_block",.63)

        elif stage=="request_block":
            assert all_are(G.IDLE) and hands[0].request_handshake(b)
            next_step("request_late",.63)

        elif stage=="request_late":
            assert other_y.expression.gesture==G.INVITED
            # Queue a reply, then withdraw on the host before dispatch.
            # A new ticket must not inherit the in-flight acceptance.
            rejected_replies = hands[1].get_editor_property("stale_replies")
            assert hands[3].agree_to_handshake(c,other_y.expression.ticket)
            assert hands[0].end_handshake(x.expression.ticket)
            assert x.offer_handshake(pc,b)
            replacement = x.expression.ticket.export_text()
            assert replacement!=other_y.expression.ticket.export_text()
            next_step("request_fresh",.65)

        elif stage=="request_fresh":
            assert hands[1].get_editor_property("stale_replies")==rejected_replies+1
            assert all(o.expression.ticket.export_text()==replacement for o in components)
            assert [o.expression.gesture for o in components]==[G.OFFERED,G.INVITED]*2
            assert hands[3].end_handshake(other_y.expression.ticket)
            next_step("request_wait",.65)

        elif stage=="request_wait":
            assert all_are(G.IDLE)
            # Send a valid offer to the host while a real obstacle blocks
            # the hand corridor. The client cannot decide availability.
            low = (origin[0]+origin[1])*.5+u.Vector(0,0,6)
            assert barrier.set_actor_location(low,False,True)
            assert not x.can_offer_handshake(b)
            rejected_offers = hands[1].get_editor_property("rejected_offers")
            assert hands[3].request_handshake(c)
            next_step("request_finish",.65)

        elif stage=="request_finish":
            assert hands[1].get_editor_property("rejected_offers")==rejected_offers+1
            assert all_are(G.IDLE)
            assert barrier.set_actor_location(parked,False,True)
            assert x.offer_handshake(pc,b)
            previous = x.expression.ticket.copy()
            pc2.un_possess()
            assert all(o.expression.gesture==G.IDLE for o in (x,y))
            pc2.possess(b)
            assert b.get_controller()==pc2 and not y.accept_handshake(pc2,previous)
            u.log("EMBODY_REQUESTS PASS offer, decline, assent, grip, peer cancel, stale reply, obstacle and possession")
            next_step("clasp_offer",.45)

        elif stage=="clasp_offer":
            # Use the high five setup with the same pawns, controllers and
            # fixed camera. A low block is clear of the high five sweep.
            assert all_are(G.IDLE)
            assert x.can_offer_handshake(b) and y.can_offer_handshake(a)
            assert not y.offer_handshake(pc,a) and not x.can_offer_handshake(a)
            assert not x.perform_gesture(pc,G.HANDSHAKE)
            assert not other_y.offer_handshake(client,c)
            assert x.offer_high_five(pc,b)
            assert not y.accept_handshake(pc2,y.expression.ticket)
            assert x.cancel_expression(pc,x.expression.ticket)
            low = (origin[0]+origin[1])*.5+u.Vector(0,0,6)
            assert barrier.set_actor_location(low,False,True)
            assert x.can_offer_high_five(b) and not x.can_offer_handshake(b)
            assert not x.offer_handshake(pc,b)
            assert barrier.set_actor_location(parked,False,True)
            assert x.offer_handshake(pc,b)
            assert barrier.set_actor_location(low,False,True)
            assert not y.accept_handshake(pc2,y.expression.ticket)
            assert y.cancel_expression(pc2,y.expression.ticket)
            assert barrier.set_actor_location(parked,False,True)
            assert x.offer_handshake(pc,b)
            rot = a.get_actor_rotation()
            assert a.set_actor_rotation(u.Rotator(yaw=rot.yaw-55.),True)
            assert not y.accept_handshake(pc2,y.expression.ticket)
            assert x.cancel_expression(pc,x.expression.ticket)
            assert a.set_actor_rotation(rot,True)
            assert x.offer_handshake(pc,b)
            stale = y.expression.ticket.copy()
            assert y.cancel_expression(pc2,stale)
            assert x.offer_handshake(pc,b)
            assert not y.accept_high_five(pc2,y.expression.ticket)
            assert not y.accept_greeting(pc2,y.expression.ticket)
            assert not y.accept_handshake(pc2,stale)
            assert not y.accept_handshake(pc,y.expression.ticket)
            assert not x.accept_handshake(pc,x.expression.ticket)
            next_step("clasp_ready",.56)

        elif stage=="clasp_ready":
            check_glance(stage)
            assert [o.expression.gesture for o in components]==[G.OFFERED,G.INVITED]*2
            assert all(o.expression.invitation==u.ExplorerInvitation.HANDSHAKE for o in components)
            assert all(abs(v-w)<12. for v,w in zip(elevations(),baseline))
            assert not other_y.accept_handshake(client,other_y.expression.ticket)
            if portrait_override in ADAPTIVE:
                assert all(p.get_component_by_class(u.ExplorerWardrobe).convergence_degrees<.08 for p in pawns)
            capture()
            assert y.accept_handshake(pc2,y.expression.ticket)
            assert not y.accept_handshake(pc2,y.expression.ticket)
            assert not y.cancel_expression(pc2,stale)
            if record:
                from EmbodimentClasp import GripReel
                reel = GripReel(now)
            next_step("reach",.69)

        elif stage in ("reach","grip","lift","dip","clasp_withdraw"):
            from EmbodimentClasp import read_pose
            assert all((p.get_actor_location()-q).length()<1. for p,q in zip(pawns,origin))
            assert all(abs((v-w+180.)%360.-180.)<.65 for v,w in zip(facing,orientations()))
            t = read_pose(u,pawns,components,stage,now,wardrobe,
                          portrait_override in ADAPTIVE)
            check_glance(stage)
            capture()
            label,cue = {"reach":("grip",.82), "grip":("lift",1.13),
                         "lift":("dip",1.48),"dip":("clasp_withdraw",2.19),
                         "clasp_withdraw":("clasp_rest",3.02)}[stage]
            next_step(label,max(.015,cue-t))

        elif stage=="clasp_rest":
            check_glance(stage)
            if record:
                reel.verify(u)
            assert all_are(G.IDLE)
            assert all(abs(v-w)<12. for v,w in zip(elevations(),baseline))
            capture()
            assert y.offer_handshake(pc2,a) and x.accept_handshake(pc,x.expression.ticket)
            next_step("clasp_obstruct",1.20)

        elif stage=="clasp_obstruct":
            assert all_are(G.HANDSHAKE)
            stale = x.expression.ticket.copy()
            assert barrier.set_actor_location(low,False,True)
            next_step("clasp_blocked",.52)

        elif stage=="clasp_blocked":
            assert all_are(G.IDLE)
            assert barrier.set_actor_location(parked,False,True)
            assert x.offer_handshake(pc,b)
            assert not y.accept_handshake(pc2,stale)
            assert y.accept_handshake(pc2,y.expression.ticket)
            next_step("clasp_cancel",1.08)

        elif stage=="clasp_cancel":
            assert all_are(G.HANDSHAKE)
            assert not y.cancel_expression(pc,y.expression.ticket)
            assert y.cancel_expression(pc2,y.expression.ticket)
            next_step("clasp_swap",.56)

        elif stage=="clasp_swap":
            check_glance(stage)
            assert all_are(G.IDLE)
            assert all(abs(v-w)<12. for v,w in zip(elevations(),baseline))
            assert x.offer_handshake(pc,b) and y.accept_handshake(pc2,y.expression.ticket)
            next_step("clasp_stop",1.10)

        elif stage=="clasp_stop":
            assert all_are(G.HANDSHAKE)
            assert x.cancel_expression(pc,x.expression.ticket)
            next_step("clasp_again",.56)

        elif stage=="clasp_again":
            assert all_are(G.IDLE)
            assert all(abs(v-w)<12. for v,w in zip(elevations(),baseline))
            assert x.offer_handshake(pc,b) and y.accept_handshake(pc2,y.expression.ticket)
            next_step("clasp_walk",1.23)

        elif stage=="clasp_walk":
            assert all_are(G.HANDSHAKE)
            u.SystemLibrary.execute_console_command(host,"Input.+key W",pc)
            next_step("walk_free",.47)

        elif stage == "again":
            assert all_are(G.IDLE)
            assert all(abs(v-w) < 12 for v, w in zip(elevations(), baseline))
            assert x.offer_high_five(pc, b) and y.accept_high_five(pc2, y.expression.ticket)
            next_step("leave", .78)

        elif stage == "leave":
            assert all_are(G.HIGH_FIVE)
            u.SystemLibrary.execute_console_command(host, "Input.+key W", pc)
            next_step("walk_free", .47)

        elif stage == "walk_free":
            check_glance(stage)
            u.SystemLibrary.execute_console_command(host, "Input.-key W", pc)
            assert all_are(G.IDLE)
            assert (a.get_actor_location()-origin[0]).length()>35.
            assert not x.offer_high_five(pc, b)
            if handshake:
                assert not x.offer_handshake(pc,b)
                u.log("EMBODY_CLASP PASS consent, low barrier, shared grip, stroke, release, both cancellations and movement")
            else:
                u.log("EMBODY_HANDS PASS consent, raised palms in both worlds, release, cancel and movement")
            if not seats:
                finish(f"PASS two PIE worlds, four poses, consent, greeting, shared view, expiry, high five, cancel, movement_cm={steps:.1f}")
                return
            next_step("seat_ground",.8)

        elif stage=="seat_ground":
            # Only authority stages the route. No client-side movement or
            # gesture state edits. Both actors keep their own controller.
            assert all_are(G.IDLE)
            for i,p in enumerate((a,b)):
                side = 1-i if reverse_seats else i
                start = 1760 if reading and i==0 else 2000
                assert p.teleport(u.Vector(start,17920+side*160,16104+.12*(2000-start)),u.Rotator(yaw=0.))
            next_step("walk_to_fire" if reading else "seat_ready",1.65)

        elif stage=="walk_to_fire":
            # Start on the uphill side of the test pad. Walk the last
            # stretch into either lane with the ordinary owner binding.
            pc.set_control_rotation(u.Rotator(yaw=0.,pitch=-10.))
            client.set_control_rotation(u.Rotator(yaw=0.,pitch=-10.))
            assert abs(a.get_actor_location().x-1760.)<5.
            u.SystemLibrary.execute_console_command(host,"Input.+key W",pc)
            next_step("approach_stop",.10)

        elif stage=="approach_stop":
            if a.get_actor_location().x<1950.:
                return
            u.SystemLibrary.execute_console_command(host,"Input.-key W",pc)
            next_step("seat_ready",1.1)

        elif stage=="seat_ready":
            assert all_are(G.IDLE)
            for i,p in enumerate(pawns):
                side = 1-i%2 if reverse_seats else i%2
                pos = p.get_actor_location()
                if reading and i%2==0:
                    assert 1945.<pos.x<2110. and abs(pos.y-(17920+side*160))<5.,pos
                    assert abs(pos.z-16092.+.12*(pos.x-2000.))<2.,pos
                    u.log(f"WREN_WALK copy={i} position={pos} approach_cm={pos.x-1760.:.2f}")
                else:
                    assert (pos-u.Vector(2000,17920+side*160,16092)).length()<(2. if reading else 1.),pos
            seat_angles = orientations()
            ready = [o.can_express() for o in components]
            assert all(ready), ready
            assert not hands[1].request_sit() and not hands[2].request_sit()
            assert hands[3].request_sit() and not hands[3].request_sit()
            next_step("guest_seated",2.1)

        elif stage=="guest_seated":
            assert [o.expression.gesture for o in components]==[G.IDLE,G.SIT]*2
            assert all(o.seated_amount()>.99 for o in (y,other_y))
            assert all(o.seated_amount()<.01 for o in (x,other_x))
            assert not y.cancel_expression(pc,y.expression.ticket)
            assert not hands[0].request_stand(y.expression.ticket)
            assert hands[0].request_sit()
            next_step("reading_reach" if reading else "side_by_side",.45 if reading else 2.15)

        elif stage=="reading_reach":
            assert all_are(G.SIT)
            # Exercise the presentation boundary on both copies of A.
            # Neither copy of B receives any cue or journal contents.
            for o in (x,other_x):
                assert o.preview_reading(False)
            watch["readers"] = {"host":(a,b,x,pc),"guest":(c,d,other_x,client)}
            next_step("side_by_side",3.90)

        elif stage=="side_by_side":
            assert all_are(G.SIT)
            seated_tickets = [o.expression.ticket.copy() for o in components]
            serials = [k.export_text() for k in seated_tickets]
            assert serials[:2]==serials[2:] and serials[0]!=serials[1]
            assert max(abs(math.remainder(r-s,360.)) for r,s in zip(orientations(),seat_angles))<.1
            heights = []
            for p,o in zip(pawns,components):
                hip = p.mesh.get_socket_location("pelvis")
                if reading:
                    n = o.seated_normal()
                    delta = hip-o.expression.focus_point
                    assert .10<n.x<.14
                    heights.append(round(n.x*delta.x+n.y*delta.y+n.z*delta.z,2))
                else:
                    heights.append(round(hip.z-16000.,2))
            if reading:
                turns = [o.reading_turn() for o in components]
                assert all(.1<turns[i]<.95 for i in (0,2)) and turns[1]==turns[3]==-1.,turns
                u.log(f"WREN_TURN standing companion t={now:.4f} phase={turns}")
            for p,o,z in zip(pawns,components,heights):
                move = p.character_movement
                u.log(f"EMBODY_SEAT_COPY actor={p.get_name()} lod={p.mesh.get_predicted_lod_level()} "
                      f"grounded={move.is_moving_on_ground()} v={p.get_velocity().length():.2f} "
                      f"acc={move.get_current_acceleration().length():.2f} "
                      f"seated={o.seated_amount():.3f} pelvis={z}")
            assert all(o.seated_amount()>.99 for o in components) and all(abs(z-14.5)<.3 for z in heights),heights
            capture()
            check_shared_hair("both seated")
            u.log(f"EMBODY_SEATS pelvis_cm={heights}")
            assert not y.cancel_expression(pc2,seated_tickets[0])
            assert all_are(G.SIT) and [o.expression.ticket.export_text() for o in components]==serials
            assert not hands[3].request_stand(seated_tickets[0])
            assert hands[3].request_stand(seated_tickets[3])
            assert not hands[3].request_stand(seated_tickets[3])
            next_step("guest_stood",.92)

        elif stage=="guest_stood":
            assert [o.expression.gesture for o in components]==[G.SIT,G.IDLE]*2
            assert all(o.seated_amount()<.01 for o in (y,other_y))
            assert all(o.seated_amount()>.99 for o in (x,other_x))
            if reading:
                for i in (0,2):
                    assert components[i].reading_turn()>.999
                    assert components[i].expression.ticket.export_text()==seated_tickets[i].export_text()
                assert all(watch[name].get("middle") for name in ("host","guest"))
                u.log(f"WREN_TURN settled with original tickets t={now:.4f}")
            assert hands[0].request_stand(seated_tickets[0])
            next_step("both_up",.93)

        elif stage=="both_up":
            assert all_are(G.IDLE) and all(o.seated_amount()<.01 for o in components)
            if reading:
                assert all(o.reading_turn()==-1. for o in components)
            check_shared_hair("both standing")
            u.log("EMBODY_SEATS PASS independent requests, two owners, four poses, separate tickets and releases")
            if "-SeatOnly" in args:
                finish("PASS two PIE worlds, four poses, sit and stand")
            else:
                finish(f"PASS two PIE worlds, four poses, agreement, greeting, shared view, high five, handshake, sit, movement_cm={steps:.1f}")
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL " + stage)


handle = u.register_slate_post_tick_callback(check)
try:
    settings = level.get_play_settings()
    settings.set_editor_property("play_net_mode", u.PlayNetMode.PIE_LISTEN_SERVER)
    settings.set_editor_property("run_under_one_process", True)
    settings.set_editor_property("play_number_of_clients", 2)
    settings.set_editor_property("launch_separate_server", False)
    level.editor_request_begin_play_with_settings(settings)
except Exception:
    u.log_error(traceback.format_exc())
    finish("FAIL setup")
