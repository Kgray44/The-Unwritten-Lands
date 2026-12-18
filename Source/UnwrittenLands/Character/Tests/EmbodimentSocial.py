"""Test the regular island installer using only the owning players' request API.

Run with -CompanionTest -MULTIHOME=127.0.0.1 -unattended. The contact
section stages a reach in PIE, never adjusts either player during an action.
"""
import math
from pathlib import Path
import sys
import time
import traceback

import unreal as u
sys.path.insert(0, str(Path(__file__).resolve().parent))
from EmbodimentClasp import read_pose
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().lower().split()
if not {"-unattended", "-companiontest"} <= set(args) or (
        [s for s in args if s.startswith("-multihome")] != ["-multihome=127.0.0.1"]) or (
        {"-embodiment", "-explorercourse", "-classicwalker", "-explorerrequests"} & set(args)):
    raise RuntimeError("Use only the normal Windward installer and loopback")
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
G, I = u.ExplorerGesture, u.ExplorerInvitation
end = time.monotonic()+105
due = 0.
done = False
stage = "join"
actions = (I.GREETING, I.SHARED_VIEW, I.PORTRAIT, I.HIGH_FIVE, I.HANDSHAKE)
index = 0


def finish(message):
    global end, done
    u.log("EMBODY_SOCIAL "+message)
    end = time.monotonic()+9
    done = True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def survey(p,owner):
    pos = p.get_actor_location()
    foot = pos-u.Vector(0,0,92.15)
    u.log(f"EMBODY_ARRIVAL_SEAT pos={pos} reason={owner.gesture_issue(u.ExplorerGesture.SIT)}")
    try:
        heights = []
        norms = []
        surfaces = []
        for x,y in [(0,0),(-16,0),(-28,29),(-47,0),(20,-19),(39,-21),(45,21),(63,24)]:
            point = foot+p.get_actor_forward_vector()*x+p.get_actor_right_vector()*y
            hit = u.SystemLibrary.line_trace_single(p,point+u.Vector(0,0,16),point-u.Vector(0,0,16),
                      u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[p],u.DrawDebugTrace.NONE,True)
            row = hit.to_tuple()
            heights.append(round(row[5].z-foot.z,3))
            norms.append(round(row[7].z,6))
            surfaces.append(str(row[10]))
        u.log(f"EMBODY_ARRIVAL_SEAT dz={heights} normal_z={norms} surfaces={set(surfaces)}")
    except Exception:
        u.log_warning(traceback.format_exc())


def tick(dt):
    global stage, due, index, ticket, original, players, saved
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() > end:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player launch")
            return
        if time.monotonic() > end:
            raise RuntimeError("Timeout in "+stage)
        worlds = u.EditorLevelLibrary.get_pie_worlds(False)
        host = next((w for w in worlds if gs.get_game_mode(w)), None)
        peer = next((w for w in worlds if not gs.get_game_mode(w)), None)
        if not host or not peer:
            return
        now = gs.get_time_seconds(host)
        if now < max(1.8, due):
            return
        a, d = (gs.get_player_character(w, 0) for w in (host, peer))
        teams = [gs.get_all_actors_of_class(w, u.Character) for w in (host, peer)]
        if not a or not d or any(len(t) != 2 for t in teams):
            return
        b = next(p for p in teams[0] if p != a)
        c = next(p for p in teams[1] if p != d)
        pawns = a,b,c,d
        state = [p.get_component_by_class(u.ExplorerExpression) for p in pawns]
        hands = [p.get_component_by_class(u.ExplorerHands) for p in pawns]
        if not all(state+hands):
            return
        assert all(len(p.get_components_by_class(u.ExplorerHands))==1 for p in pawns)
        lead, away, observer, guest = hands
        pose = [s.expression.gesture for s in state]
        active = actions[index] if index<len(actions) else None

        def step(name, seconds):
            global stage, due
            stage, due = name, now+seconds
            u.log(f"EMBODY_SOCIAL stage={name} t={now:.3f} action={active} poses={pose}")

        def camera():
            return [p.get_controller().get_control_rotation().yaw for p in (a,d)]

        if stage=="join":
            if not all(s.can_express() for s in state):
                return
            assert all(p.get_component_by_class(u.ExplorerWardrobe) for p in pawns)
            survey(a,lead)
            survey(d,guest)
            assert not observer.request_gesture(G.WAVE) and not away.request_gesture(G.POINT)
            assert not guest.request_gesture(G.HANDSHAKE)
            assert not guest.request_pair(I.HANDSHAKE,d,u.Vector())
            assert lead.request_gesture(G.WAVE) and guest.request_gesture(G.POINT)
            assert not guest.request_gesture(G.WAVE)
            if "-explorershots" in args:
                a.get_controller().toggle_clean_view()
            players = pawns
            step("solo",1.16)
            return
        assert pawns == players
        if stage=="solo":
            assert pose==[G.WAVE,G.POINT]*2,pose
            assert not guest.end_expression(state[0].expression.ticket)
            assert guest.end_expression(state[3].expression.ticket)
            assert lead.end_expression(state[0].expression.ticket)
            step("jump",.85)
        elif stage=="jump":
            assert pose==[G.IDLE]*4,pose
            u.SystemLibrary.execute_console_command(host,"Input.+key SpaceBar",a.get_controller())
            step("air",.31)
        elif stage=="air":
            u.SystemLibrary.execute_console_command(host,"Input.-key SpaceBar",a.get_controller())
            assert not a.character_movement.is_moving_on_ground()
            assert str(lead.gesture_issue(G.SIT)) and not lead.request_gesture(G.SIT)
            step("rest",1.47)
        elif stage=="rest":
            assert pose==[G.IDLE]*4,pose
            original = [p.get_actor_location() for p in pawns]
            reasons = [str(owner.gesture_issue(G.SIT)) for owner in (lead,guest)]
            u.log(f"EMBODY_SOCIAL rest={reasons} spawn={original[:2]}")
            if any(reasons):
                survey(a,lead)
                survey(d,guest)
                assert not any(reasons), reasons
            assert lead.request_sit() and guest.request_gesture(G.SIT)
            step("grounded",2.1)
        elif stage=="grounded":
            assert pose==[G.SIT]*4,pose
            saved = [s.expression.ticket.copy() for s in state]
            heights = []
            for p,s in zip(pawns,state):
                normal = s.seated_normal()
                assert normal.z>=.9969
                delta = p.mesh.get_socket_location("pelvis")-s.expression.focus_point
                heights.append(round(delta.x*normal.x+delta.y*normal.y+delta.z*normal.z,2))
            u.log(f"EMBODY_SOCIAL seated_pelvis_cm={heights} "
                  f"remote_hint={c.character_movement.get_current_acceleration().length():.2f} "
                  f"remote_speed={c.get_velocity().length():.2f}")
            assert all(s.seated_amount()>.99 for s in state) and all(abs(z-14.5)<.3 for z in heights)
            assert all((p.get_actor_location()-pos).length()<2 for p,pos in zip(pawns,original))
            assert not guest.request_stand(saved[0])
            if "-explorershots" in args:
                u.SystemLibrary.execute_console_command(host,"Shot",a.get_controller())
            assert guest.request_stand(saved[3])
            step("rise",.98)
        elif stage=="rise":
            assert pose==[G.SIT,G.IDLE]*2,pose
            assert all(state[i].seated_amount()>.99 for i in (0,2))
            assert all(state[i].seated_amount()<.01 for i in (1,3))
            assert lead.end_expression(saved[0])
            step("offer",.97)
        elif stage=="offer":
            assert pose==[G.IDLE]*4,pose
            if active==I.SHARED_VIEW:
                target = a.get_actor_location()+u.Vector(1500,800,850)
                assert not lead.request_pair(active,b,a.get_actor_location())
            elif active==I.PORTRAIT:
                target = (a.get_actor_location()+b.get_actor_location())*.5+u.Vector(620,0,50)
            else:
                target = u.Vector()
            saved = camera()
            original = [p.get_actor_location() for p in pawns]
            reason = str(lead.pair_issue(active,b,target))
            assert not reason, (reason,original,[p.get_actor_rotation().yaw for p in pawns])
            assert lead.request_pair(active,b,target)
            step("accept",.52)
        elif stage=="accept":
            assert pose==[G.OFFERED,G.INVITED]*2,pose
            assert all(s.expression.invitation==active for s in state)
            ticket = state[3].expression.ticket.copy()
            assert not guest.agree_pair(I.PORTRAIT if active!=I.PORTRAIT else I.GREETING,c,ticket)
            assert not guest.agree_pair(active,d,ticket)
            assert guest.agree_pair(active,c,ticket)
            assert not guest.agree_pair(active,c,ticket)
            if active==I.HANDSHAKE:
                step("check_cue",.49)
            else:
                step("paired",1.04)
        elif stage=="check_cue":
            # Preserve the old reply-relative observation for diagnosis.
            # The server deliberately starts the pose after acceptance.
            assert pose==[G.HANDSHAKE]*4,pose
            starts=[s.expression.start_seconds for s in state]
            assert max(starts)-min(starts)<.001
            early=[round(p.get_component_by_class(u.ExplorerWardrobe).gaze_degrees.y,2) for p in pawns]
            u.log(f"EMBODY_SOCIAL reply_pitch={early} cue_age={now-starts[0]:.3f}")
            step("reach",max(0.,starts[0]+.49-now))
        elif stage=="reach":
            assert pose==[G.HANDSHAKE]*4,pose
            elapsed=read_pose(u,pawns,state,"reach",now,True,True)
            peer_time=gs.get_game_state(peer).get_server_world_time_seconds()
            u.log(f"EMBODY_SOCIAL reach_age={elapsed:.3f} skew={peer_time-now:.3f}")
            assert .489<=elapsed<=.61 and abs(peer_time-now)<.1
            clothing=[p.get_component_by_class(u.ExplorerWardrobe) for p in pawns]
            eyes=[fit.portrait.get_material(0).get_vector_parameter_value("Gaze") for fit in clothing]
            pitches=[round(math.degrees(eye.g),2) for eye in eyes]
            u.log(f"EMBODY_SOCIAL reach_pitch={pitches}")
            assert max(pitches)<-6. and min(pitches)>-13.1,pitches
            step("paired",1.13-elapsed)
        elif stage=="paired":
            if active==I.HANDSHAKE:
                read_pose(u,pawns,state,"lift",now,True,True)
                pitches=[round(p.get_component_by_class(u.ExplorerWardrobe).gaze_degrees.y,2) for p in pawns]
                u.log(f"EMBODY_SOCIAL clasp_pitch={pitches}")
                assert min(pitches)>-8.,pitches
            expected = ([G.GREETING]*2,[G.POINT,G.LOOK],[G.PORTRAIT]*2,[G.HIGH_FIVE]*2,[G.HANDSHAKE]*2)[index]
            assert pose==expected*2,pose
            assert all((p.get_actor_location()-pos).length()<2 for p,pos in zip(pawns,original))
            assert all(abs(math.remainder(x-y,360))<.5 for x,y in zip(saved,camera()))
            if "-explorershots" in args:
                u.SystemLibrary.execute_console_command(host,"Shot",a.get_controller())
            owner = lead if index%2 else guest
            assert owner.end_expression(ticket)
            assert not owner.end_expression(ticket)
            index += 1
            step("reset",.72)
        elif stage=="reset":
            assert pose==[G.IDLE]*4 and not guest.end_expression(ticket)
            if index==3:
                point = b.get_actor_location()+b.get_actor_forward_vector()*100.
                a.set_actor_location(point+u.Vector(0,0,5),False,True)
                a.set_actor_rotation(u.Rotator(yaw=b.get_actor_rotation().yaw+180.),True)
                # Frame the approach before offering. Nothing in gameplay
                # touches the player's camera to carry out the interaction.
                if "-explorershots" in args:
                    arm = a.get_component_by_class(u.SpringArmComponent)
                    mode = u.PropertyAccessChangeNotifyMode.NEVER
                    arm.set_editor_property("target_arm_length",179.,mode)
                    arm.set_editor_property("target_offset",(b.get_actor_location()-point)*.5+u.Vector(0,0,28),mode)
                    a.get_controller().set_control_rotation(u.Rotator(yaw=b.get_actor_rotation().yaw+84.,pitch=-5.))
            if index==len(actions):
                finish("PASS regular installer, four copies, two owners, wave, point, sit, stand, five invitations, consent, independent cameras and cancellation")
            else:
                step("offer",1.25 if index==3 else .32)
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL "+stage)


handle = u.register_slate_post_tick_callback(tick)
try:
    settings = level.get_play_settings()
    settings.set_editor_property("play_net_mode",u.PlayNetMode.PIE_LISTEN_SERVER)
    settings.set_editor_property("run_under_one_process",True)
    settings.set_editor_property("play_number_of_clients",2)
    settings.set_editor_property("launch_separate_server",False)
    level.editor_request_begin_play_with_settings(settings)
except Exception:
    u.log_error(traceback.format_exc())
    finish("FAIL setup")
