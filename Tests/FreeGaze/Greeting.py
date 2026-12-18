"""Test deliberate third-person framing in two private PIE worlds. Loopback only."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args=set(u.SystemLibrary.get_command_line().lower().split())
assert {"-freegaze","-gazepair","-gazegreeting","-wayfinderpair","-waymarktest","-companiontest",
        "-unattended","-renderoffscreen","-deterministic","-benchmark","-fps=60"}<=args
assert [s for s in args if s.startswith("-multihome=")]==["-multihome=127.0.0.1"]
gs=u.GameplayStatics
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
settings=level.get_play_settings()
original={k:settings.get_editor_property(k) for k in
          ("play_net_mode","run_under_one_process","play_number_of_clients","launch_separate_server")}
deadline=time.monotonic()+130
done=False
start=None
shots=0
frame=-75
g=u.ExplorerGesture


def finish(result):
    global done,deadline
    u.log(f"GAZE_GREETING {result} frame={frame}")
    done=True
    deadline=time.monotonic()+8.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def choose(hud,*actions):
    for item in actions:
        assert hud.review_field_choice(item),item
    assert not hud.is_field_menu_open()


def yaw_gap(a,b):
    return abs((a-b+180.)%360.-180.)


def tick(_):
    global frame,start,heading,control,peer_heading,peer_view,clock,delta,shots,peer_eye,peer_peak
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>=deadline:
            u.unregister_slate_post_tick_callback(handle)
            try:
                for key,value in original.items():
                    settings.set_editor_property(key,value)
                assert all(settings.get_editor_property(k)==v for k,v in original.items())
                u.log("GAZE_GREETING_SETTINGS PASS")
            finally:
                u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            return finish("DEFER player")
        assert time.monotonic()<deadline
        worlds=u.EditorLevelLibrary.get_pie_worlds(False)
        host=next((w for w in worlds if gs.get_game_mode(w)),None)
        peer=next((w for w in worlds if not gs.get_game_mode(w)),None)
        if not host or not peer or gs.get_time_seconds(host)<2.:
            return
        a,d=[gs.get_player_character(w,0) for w in (host,peer)]
        local,remote=[gs.get_all_actors_of_class(w,u.Character) for w in (host,peer)]
        if not a or not d or len(local)!=2 or len(remote)!=2:
            return
        b=next(p for p in local if p!=a)
        c=next(p for p in remote if p!=d)
        parts=[p.get_component_by_class(u.ExplorerExpression) for p in (a,b,c,d)]
        if not all(parts):
            return
        pc=a.get_controller()
        other=d.get_controller()
        lead,guest=pc.get_hud(),other.get_hud()
        poses=[s.expression.gesture for s in parts]
        main,second=[gs.get_player_camera_manager(w,0) for w in (host,peer)]
        now=gs.get_time_seconds(host)
        if not start:
            if not all(s.can_express() for s in parts):
                return
            # Same one-metre setup as WayfinderPair. No movement or view writes after setup.
            a.set_actor_location(b.get_actor_location()+b.get_actor_forward_vector()*100.+u.Vector(0,0,5),False,True)
            yaw=b.get_actor_rotation().yaw+180.
            a.set_actor_rotation(u.Rotator(yaw=yaw),True)
            pc.set_control_rotation(u.Rotator(yaw=yaw,pitch=-4.))
            start=(a,d)
            clock=now
            return
        if now==clock:
            return
        assert abs(now-clock-1./60.)<.001
        clock=now
        assert (a,d)==start and pc.get_view_target()==a and other.get_view_target()==d
        if frame==0:
            assert poses==[g.IDLE]*4
            choose(lead,"Open","Together","Shake hands")
        if frame==40:
            assert poses==[g.OFFERED,g.INVITED]*2
            choose(guest,"Open","Accept invitation")
        if frame==65:
            assert poses==[g.HANDSHAKE]*4
            heading,control=a.get_actor_rotation().yaw,pc.get_control_rotation().yaw
            peer_heading,peer_view=d.get_actor_rotation().yaw,second.get_camera_rotation().yaw
            delta=(main.get_camera_location()-a.get_actor_location()).length()
            peer_eye=second.get_camera_location()
            peer_peak=0.
            assert main.find_camera_modifier_by_class(u.FreeGazeCamera)
            assert second.find_camera_modifier_by_class(u.FreeGazeCamera)
            assert a.mesh.does_socket_exist("head") and b.mesh.does_socket_exist("hand_r")
        def cmd(s):
            u.SystemLibrary.execute_console_command(host,s,pc)
        if 65<=frame<=160:
            assert poses==[g.HANDSHAKE]*4
            assert yaw_gap(a.get_actor_rotation().yaw,heading)<.1
            assert yaw_gap(pc.get_control_rotation().yaw,control)<.1
            assert yaw_gap(d.get_actor_rotation().yaw,peer_heading)<.1
            assert yaw_gap(second.get_camera_rotation().yaw,peer_view)<.1
            peer_peak=max(peer_peak,(second.get_camera_location()-peer_eye).length())
            assert math.isfinite(peer_peak)
        if frame in (65,131,151,219):
            w,h=pc.get_viewport_size()
            assert w>0 and h>0
            def screen(location):
                p=pc.project_world_location_to_screen(location,False)
                assert p
                return p.x/w,p.y/h
            heads=[screen(p.mesh.get_socket_location("head")) for p in (a,b)]
            hands=[screen(p.mesh.get_socket_location("hand_r")) for p in (a,b)]
            yaw=yaw_gap(main.get_camera_rotation().yaw,control)
            gap=(main.get_camera_location()-a.get_actor_location()).length()
            u.log(f"GAZE_GREETING_FRAME f={frame} yaw={yaw:.3f} gap={gap:.2f} heads={heads} hands={hands}")
            if frame in (131,151):
                assert 60.<yaw<103. and 150.<gap<delta-30.
                assert abs(heads[0][0]-heads[1][0])>.12
                assert all(.025<x<.975 and .025<y<.975 for x,y in heads+hands)
            if frame==219:
                assert yaw<1. and abs(delta-gap)<3.
        if "-gazefilm" in args and 45<=frame<=223 and frame%2==1:
            cmd("Shot")
            shots+=1
        keys={67:"+LeftAlt",70:"+MouseX 14",101:"+MouseX 0",155:"-LeftAlt",156:"-MouseX"}
        if frame in keys:
            key=keys[frame]
            cmd("Input."+key[0]+"key "+key[1:])
        if frame==225:
            assert poses==[g.IDLE]*4
            assert shots==(90 if "-gazefilm" in args else 0)
            u.log(f"GAZE_GREETING_RETURN peer_excursion_cm={peer_peak:.4f} shots={shots}")
            return finish("PASS")
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
try:
    settings.set_editor_property("play_net_mode",u.PlayNetMode.PIE_LISTEN_SERVER)
    settings.set_editor_property("run_under_one_process",True)
    settings.set_editor_property("play_number_of_clients",2)
    settings.set_editor_property("launch_separate_server",False)
    level.editor_request_begin_play_with_settings(settings)
except Exception:
    u.log_error(traceback.format_exc())
    finish("FAIL setup")
