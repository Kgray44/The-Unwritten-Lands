"""Uncut two-owner contact and recovery, then a separate interrupted handshake.

Run on regular Windward in an offscreen editor. Only the initial approach
is staged. Both actions require an actual remote reply and play to rest.
"""
import math
from pathlib import Path
import sys
import time
import traceback
import unreal as u

sys.path.insert(0,str(Path(__file__).resolve().parent))
from GenesisPlayer import player_launched
from EmbodimentClasp import read_pose

args = u.SystemLibrary.get_command_line().lower().split()
assert [x for x in args if x.startswith("-multihome")] == ["-multihome=127.0.0.1"]
assert {"-unattended","-renderoffscreen","-waymarktest","-companiontest","-benchmark","-fps=24"}<=set(args)
assert not set(args).intersection({"-embodiment","-classicwalker","-explorerrequests"})
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
G,I = u.ExplorerGesture,u.ExplorerInvitation
deadline = time.monotonic()+135
done = False
last = None
index = -46
seen = set()
contact_errors = []


def finish(message):
    global done,deadline
    u.log("EMBODY_DUET "+message)
    deadline = time.monotonic()+8
    done = True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global deadline,last,index,players,origin,view
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            try:
                restore_settings()
            finally:
                u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player launch")
            return
        if time.monotonic()>deadline:
            raise RuntimeError("Duet timeout")
        worlds = u.EditorLevelLibrary.get_pie_worlds(False)
        server = next((w for w in worlds if gs.get_game_mode(w)),None)
        client = next((w for w in worlds if not gs.get_game_mode(w)),None)
        if not server or not client:
            return
        now = gs.get_time_seconds(server)
        if now<1.8 or last==now:
            return
        a,d = (gs.get_player_character(w,0) for w in (server,client))
        teams = [gs.get_all_actors_of_class(w,u.Character) for w in (server,client)]
        if not a or not d or any(len(team)!=2 for team in teams):
            return
        b = next(p for p in teams[0] if p!=a)
        c = next(p for p in teams[1] if p!=d)
        pawns = a,b,c,d
        state = [p.get_component_by_class(u.ExplorerExpression) for p in pawns]
        hands = [p.get_component_by_class(u.ExplorerHands) for p in pawns]
        if not all(state+hands) or (index==-46 and not all(s.can_express() for s in state)):
            return
        lead,away,observer,guest = hands
        pc = a.get_controller()
        pose = [s.expression.gesture for s in state]
        if index==-46:
            players = pawns
            point = b.get_actor_location()+b.get_actor_forward_vector()*100.
            a.set_actor_location(point+u.Vector(0,0,5),False,True)
            a.set_actor_rotation(u.Rotator(yaw=b.get_actor_rotation().yaw+180.),True)
            arm = a.get_component_by_class(u.SpringArmComponent)
            mode = u.PropertyAccessChangeNotifyMode.NEVER
            arm.set_editor_property("target_arm_length",205.,mode)
            arm.set_editor_property("target_offset",(b.get_actor_location()-point)*.5+u.Vector(0,0,12),mode)
            pc.set_control_rotation(u.Rotator(yaw=b.get_actor_rotation().yaw+77.,pitch=-4.))
            pc.toggle_clean_view()
        if index>=-18:
            assert players==pawns and abs(now-last-1./24.)<.003
            if index==-18:
                origin = [p.get_actor_location() for p in pawns]
                view = [p.get_controller().get_control_rotation().yaw for p in (a,d)]
            assert all((p.get_actor_location()-q).length()<1. for p,q in zip(pawns,origin))
            assert all(abs(math.remainder(p.get_controller().get_control_rotation().yaw-y,360.))<.5
                       for p,y in zip((a,d),view))
        if index in (-15,62,166):
            assert pose==[G.IDLE]*4,pose
            kind = I.HIGH_FIVE if index<0 else I.HANDSHAKE
            assert lead.request_pair(kind,b,u.Vector())
        if index in (0,77,181):
            assert pose==[G.OFFERED,G.INVITED]*2,pose
            assert guest.agree_pair(I.HIGH_FIVE if index==0 else I.HANDSHAKE,c,state[3].expression.ticket)
        if index>=-6:
            active = pose[0] in (G.HIGH_FIVE,G.HANDSHAKE)
            t = now-state[0].expression.start_seconds if active else -1.
            measurements = []
            palms = []
            for p in pawns:
                bone = p.mesh.get_socket_location
                wrist = bone("hand_r")
                mid = bone("middle_01_r")
                palm = wrist+(mid-wrist)*.58
                palms.append(palm)
                elbow,shoulder = bone("lowerarm_r"),bone("upperarm_r")
                fore,hand = wrist-elbow,mid-wrist
                dot = (fore.x*hand.x+fore.y*hand.y+fore.z*hand.z)/(fore.length()*hand.length())
                angle = math.degrees(math.acos(max(-1.,min(1.,dot))))
                measurements += [palm.x,palm.y,palm.z,angle,elbow.z,shoulder.z,
                                 bone("hand_l").x,bone("hand_l").z,bone("head").x,bone("head").z]
            gaps = [(palms[j]-palms[j+1]).length() for j in (0,2)]
            u.log(f"EMBODY_DUET_FRAME {index} {t:.6f} "+" ".join(f"{x:.4f}" for x in gaps+measurements))
            if active and .18<t<1.55:
                assert pose==[pose[0]]*4
                if .33<t<.46:
                    roles = [s.expression.contact_lead for s in state]
                    u.log(f"EMBODY_DUET_ROLES {index} {roles}")
                if pose[0]==G.HIGH_FIVE and .78<=t<.83:
                    for part in ("thumb_03_r","index_03_r","middle_03_r","pinky_03_r"):
                        points = [p.mesh.get_socket_location(part) for p in pawns]
                        depth,margin = [],[]
                        for i in (0,2):
                            axis = origin[i+1]-origin[i]
                            distance = math.hypot(axis.x,axis.y)
                            v = points[i+1]-points[i]
                            depth.append((v.x*axis.x+v.y*axis.y)/distance)
                            for k,side in ((i,1.),(i+1,-1.)):
                                gap = state[k].expression.focus_point-points[k]
                                margin.append(side*(gap.x*axis.x+gap.y*axis.y)/distance)
                        u.log(f"EMBODY_DUET_TIPS {index} {part} "+" ".join(f"{x:.4f}" for x in depth+margin))
                    if not (2.8<min(gaps) and max(gaps)<6.):
                        contact_errors.append((index,"five",gaps))
                    seen.add("five")
                if pose[0]==G.HANDSHAKE and index<166:
                    for label,when in (("reach",.47),("grip",.82),("lift",1.11),("dip",1.46)):
                        if when<=t<when+.05 and label not in seen:
                            # Keep the evidence of the release even if a
                            # contact limit fails at an earlier point.
                            try:
                                read_pose(u,pawns,state,label,now,True,True)
                            except AssertionError:
                                contact_errors.append((index,label,traceback.format_exc()))
                            seen.add(label)
            if (index<162 or 210<=index<234) and "-explorershots" in args:
                u.SystemLibrary.execute_console_command(server,"Shot",pc)
            if index==214:
                assert pose==[G.HANDSHAKE]*4 and guest.end_expression(state[3].expression.ticket)
            if index==234:
                assert pose==[G.IDLE]*4 and seen=={"five","reach","grip","lift","dip"},seen
                assert not contact_errors,contact_errors
                finish("PASS frames=168 interruption=24 high five, handshake, natural finish, peer cancellation")
        last = now
        index += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish(f"FAIL frame={index}")


settings = level.get_play_settings()
trial = dict(play_net_mode=u.PlayNetMode.PIE_LISTEN_SERVER, run_under_one_process=True,
             play_number_of_clients=2, launch_separate_server=False)
original = {name: settings.get_editor_property(name) for name in trial}


def restore_settings():
    for name,value in original.items():
        settings.set_editor_property(name,value)
    assert all(settings.get_editor_property(k)==v for k,v in original.items())
    u.log("EMBODY_DUET_SETTINGS PASS")


handle = u.register_slate_post_tick_callback(tick)
try:
    for name,value in trial.items():
        settings.set_editor_property(name,value)
    level.editor_request_begin_play_with_settings(settings)
except Exception:
    u.unregister_slate_post_tick_callback(handle)
    restore_settings()
    u.SystemLibrary.quit_editor()
    raise
