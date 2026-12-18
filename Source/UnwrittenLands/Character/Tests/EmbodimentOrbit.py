"""Witness both players from seated arrival to a leftward orbit during consent.
Use the normal Windward installer with Wayfinder's existing PIE action review.
"""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args=set(u.SystemLibrary.get_command_line().lower().split())
assert {"-unattended","-renderoffscreen","-waymarktest","-wayfinderpair","-companiontest",
        "-freegaze","-deterministic","-benchmark","-fps=60"}<=args
assert [s for s in args if s.startswith("-multihome=")]==["-multihome=127.0.0.1"]
assert not args.intersection({"-explorercourse","-embodiment","-stockcamera","-classicwalker"})
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
gs=u.GameplayStatics
G=u.ExplorerGesture
settings=level.get_play_settings()
original={key:settings.get_editor_property(key) for key in (
    "play_net_mode","run_under_one_process","play_number_of_clients","launch_separate_server")}
frame=-55
clock=None
done=False
end=time.monotonic()+165.
issues=[]
seen=set()
captured=[]
previous={}
peak={}
actions={}
durations={G.HIGH_FIVE:1.68,G.HANDSHAKE:2.68}
marks={0,44,101,129,145,180,224,254,266,278,284,289,302,315,327,368,400,471,538,557,583,603,622,660,755,789,823,850,902}


# Continuous host takes bracket visibility return and both reaches.
# Preserve peer invite captures in the gaps between takes.
marks.update(range(248,319))
marks.update(range(538,661))
marks.update(range(730,869))


def check(label,valid,value):
    if not valid and label not in issues:
        issues.append(label)
        u.log_warning(f"EMBODY_ORBIT_ISSUE {label} f={frame} value={value}")


def check_rise(frame,heights,drops):
    # Compare the two independent bone samples as the character enters
    # at screen right. The pelvis centre projects a few frames later.
    # Allow one 60 Hz tick of phase skew. A straight jump to idle fails.
    if 277<=frame<=285:
        check("hip continuity",abs(heights[1]-heights[3])<5.5,heights)
        check("rise phase",abs(drops[1]-drops[3])<.07,drops)
    if frame==277:
        check("both rising",all(.10<h<.35 for h in drops[1::2]),drops)


def finish(message):
    global end,done
    u.log(f"EMBODY_ORBIT {message} f={frame} shots={len(captured)}")
    done=True
    end=time.monotonic()+10.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def choose(menu,*items):
    assert not menu.is_field_menu_open()
    for item in ("Open",*items):
        assert menu.review_field_choice(item),item
    assert not menu.is_field_menu_open()


def angle(x,y):
    return math.remainder(x-y,360.)


def tick(dt):
    global frame,clock,players,spawn,headings,base,restfeet,host_yaw,peer_yaw,roots,stance,initial_eyes,reach
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>end:
            u.unregister_slate_post_tick_callback(handle)
            try:
                for k,v in original.items():
                    settings.set_editor_property(k,v)
                assert all(settings.get_editor_property(k)==v for k,v in original.items())
                u.log("EMBODY_ORBIT_SETTINGS PASS")
            finally:
                u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            return finish("DEFER player")
        assert time.monotonic()<end
        worlds=u.EditorLevelLibrary.get_pie_worlds(False)
        host=next((w for w in worlds if gs.get_game_mode(w)),None)
        peer=next((w for w in worlds if not gs.get_game_mode(w)),None)
        if not host or not peer:
            return
        now=gs.get_time_seconds(host)
        if now<2. or now==clock:
            return
        a,d=[gs.get_player_character(w,0) for w in (host,peer)]
        x,y=[gs.get_all_actors_of_class(w,u.Character) for w in (host,peer)]
        if not a or not d or len(x)!=2 or len(y)!=2:
            return
        b=next(p for p in x if p!=a)
        c=next(p for p in y if p!=d)
        bodies=a,b,c,d
        state=[p.get_component_by_class(u.ExplorerExpression) for p in bodies]
        if not all(state) or (clock is None and not all(s.can_express() for s in state)):
            return
        pc,other=a.get_controller(),d.get_controller()
        if not pc or not other:
            return
        lead,guest=pc.get_hud(),other.get_hud()
        cam,remote=[gs.get_player_camera_manager(w,0) for w in (host,peer)]
        if not all((lead,guest,cam,remote)) or pc.get_view_target()!=a or other.get_view_target()!=d:
            assert clock is None,"Lost a local view"
            return
        if clock is None:
            players=bodies
        else:
            assert players==bodies and abs(now-clock-1./60.)<.0005
        clock=now
        poses=[s.expression.gesture for s in state]
        drops=[s.seated_amount() for s in state]
        eye=cam.get_camera_location()-a.get_actor_location()
        yaw=angle(cam.get_camera_rotation().yaw,pc.get_control_rotation().yaw)
        first=pc.local_walk_state().first_person
        def cmd(s):
            u.SystemLibrary.execute_console_command(host,s,pc)
        pelvis=[p.mesh.get_socket_location("pelvis") for p in bodies]
        feet=[p.mesh.get_socket_location(j) for p in bodies for j in ("foot_l","ball_l","foot_r","ball_r")]
        # The endpoint probes here are bone centres, not skin or sole clearance.
        palms=[p.mesh.get_socket_location("hand_r")*.42+p.mesh.get_socket_location("middle_01_r")*.58
               for p in bodies]
        gaps=[(palms[j]-palms[j+1]).length() for j in (0,2)]
        if frame>=0:
            assert math.isfinite(eye.length()+yaw+sum(drops)+sum(gaps))
            if frame<425 or frame>491:
                for group,points in (("pelvis",pelvis),("boot",feet),("palm",palms)):
                    if group in previous:
                        step=max((p-q).length() for p,q in zip(points,previous[group]))
                        key=("seat" if frame<425 else "pair")+"_"+group
                        if step>peak.get(key,(0.,0))[0]:
                            peak[key]=(round(step,3),frame)
                    previous[group]=points
            else:
                previous.clear()
        if frame in marks:
            u.log(f"EMBODY_ORBIT_SAMPLE {frame} first={first} yaw={yaw:.3f} z={eye.z:.3f} "
                  f"drop={drops} palms={gaps} pitch={cam.get_camera_rotation().pitch:.3f}")
            if "-explorershots" in args:
                cmd("Shot")
                captured.append(frame)
        if frame==0:
            assert poses==[G.IDLE]*4 and not first
            spawn=[p.get_actor_location() for p in bodies]
            headings=[p.get_actor_rotation().yaw for p in bodies]
            initial_eyes=pc.get_control_rotation().yaw,remote.get_camera_rotation().yaw
            base=eye.z
            u.log(f"EMBODY_ORBIT_ARRIVAL {spawn}")
        if 0<=frame<=424:
            assert all((p.get_actor_location()-q).length()<1. for p,q in zip(bodies,spawn))
            check("seat heading",all(abs(angle(p.get_actor_rotation().yaw,r))<.1 for p,r in zip(bodies,headings)),headings)
            check("seat aim",abs(angle(pc.get_control_rotation().yaw,initial_eyes[0]))<.1,pc.get_control_rotation())
            check("guest view",abs(angle(remote.get_camera_rotation().yaw,initial_eyes[1]))<.1,remote.get_camera_rotation())
        if frame==5:
            choose(lead,"Sit down")
            choose(guest,"Sit down")
        if frame==120:
            assert poses==[G.SIT]*4
            assert all(.997<=s.seated_normal().z<=1.0001 for s in state)
            normals=[s.seated_normal() for s in state]
            assert all(n.z<.9999 for n in normals),normals
            assert all((normals[j]-normals[j+2]).length()<.0003 for j in (0,1)),normals
            restfeet=feet
            check("third person height",abs(base-eye.z-47.12)<2.,base-eye.z)
        if 120<=frame<=255:
            heights=[]
            for s,pos in zip(state,pelvis):
                n=s.seated_normal()
                h=pos-s.expression.focus_point
                heights.append(h.x*n.x+h.y*n.y+h.z*n.z)
            drift=max((p-q).length() for p,q in zip(feet,restfeet))
            if frame in (120,180,224,254):
                u.log(f"EMBODY_ORBIT_SUPPORT f={frame} hips={heights} boot_motion={drift:.3f}")
            check("seated hips",all(abs(h-14.5)<.3 for h in heights),heights)
            check("seated boots",drift<.75,drift)
            check("both seated",min(drops)>.99 and poses==[G.SIT]*4,drops)
        if frame==134:
            pc.toggle_view()
        if 180<=frame<=313:
            check("seated eye",first and abs(eye.z+12.)<2.,eye)
        if frame==224:
            check("left glance",-82.1<=yaw<-18.,yaw)
        # The guest is 250 cm to the host's right. In the original run
        # they left the host's frustum for the entire stand. Turn back
        # using ordinary free look and inspect the evaluated remote mesh.
        if 248<=frame<=318 or frame in (369,400):
            w,h=pc.get_viewport_size()
            spot=pc.project_world_location_to_screen(pelvis[1],False)
            visible=bool(spot and 0.<spot.x<w and 0.<spot.y<h)
            heights=[round(j.z-p.get_actor_location().z,3) for p,j in zip(bodies,pelvis)]
            drawn=[int(p.mesh.was_recently_rendered(.05)) if hasattr(p.mesh,"was_recently_rendered") else -1 for p in bodies]
            wpoint=pc.project_world_location_to_screen(b.get_actor_location(),False)
            sx=round(wpoint.x/w,4) if wpoint and w>0 else -9.
            u.log(f"EMBODY_RETURN f={frame} first={first} yaw={yaw:.3f} projected={int(visible)} hips={heights} drops={drops} recent={drawn} centre={sx}")
            check_rise(frame,heights,drops)
            if frame==277:
                stamps=[s.expression.start_seconds for s in state[1::2]]
                check("shared stand clock",min(stamps)>0. and abs(stamps[0]-stamps[1])<.001
                      and .23<now-stamps[0]<.40,stamps)
            if frame==289:
                check("guest in view",visible and first and 45.<yaw<=82.1,(yaw,spot))
            if frame in (315,400):
                check("guest stood up",min(heights[1::2])>-20. and abs(heights[1]-heights[3])<3.,heights)
        if frame==257:
            choose(guest,"Stand up")
        if frame==315:
            assert poses==[G.SIT,G.IDLE]*2
            assert min(drops[::2])>.99 and max(drops[1::2])<.01,drops
            check("recenter",abs(yaw)<.25,yaw)
            choose(lead,"Stand up")
        if frame==369:
            check("standing eye",first and abs(eye.z-64.)<2.,eye)
            assert poses==[G.IDLE]*4 and max(drops)<.01
            pc.toggle_view()
        if frame==425:
            assert poses==[G.IDLE]*4 and not first
            # One reachable setup between independent activities.
            a.set_actor_location(b.get_actor_location()+b.get_actor_forward_vector()*100.+u.Vector(0,0,5),False,True)
            heading=b.get_actor_rotation().yaw+180.
            a.set_actor_rotation(u.Rotator(yaw=heading),True)
            pc.set_control_rotation(u.Rotator(yaw=heading,pitch=-4.))
        if frame==500:
            reach=eye.length()
            roots=[p.get_actor_location() for p in bodies]
            stance=[p.get_actor_rotation().yaw for p in bodies]
            host_yaw,peer_yaw=pc.get_control_rotation().yaw,remote.get_camera_rotation().yaw
        if frame>=500:
            assert all((p.get_actor_location()-q).length()<1. for p,q in zip(bodies,roots))
            check("pair heading",all(abs(angle(p.get_actor_rotation().yaw,r))<.1 for p,r in zip(bodies,stance)),stance)
            check("pair aim",abs(angle(pc.get_control_rotation().yaw,host_yaw))<.1,pc.get_control_rotation())
            check("peer aim",abs(angle(remote.get_camera_rotation().yaw,peer_yaw))<.1,remote.get_camera_rotation())
        if frame in (504,694):
            assert poses==[G.IDLE]*4
            choose(lead,"Together","High five" if frame==504 else "Shake hands")
        if frame in (522,712):
            assert poses==[G.OFFERED,G.INVITED]*2
            assert guest.review_field_choice("Open")
            assert guest.review_field_choice("Check safe focus")
        if frame in (528,718) and "-explorershots" in args:
            u.SystemLibrary.execute_console_command(peer,"Shot ShowUI",other)
            captured.append(frame)
        if frame in (532,722):
            assert poses==[G.OFFERED,G.INVITED]*2
            assert guest.review_field_choice("Check safe focus")
            assert guest.review_field_choice("Accept invitation")
            assert not guest.is_field_menu_open()
        if frame in (560,750):
            kind=G.HIGH_FIVE if frame==560 else G.HANDSHAKE
            assert poses==[kind]*4
            record=state[0].expression
            assert abs(record.end_seconds-record.start_seconds-durations[kind])<.001
            actions[kind]=(record.ticket.export_text(),record.start_seconds,record.end_seconds)
        for kind,(ticket,start,stop) in actions.items():
            if start<=now<stop-.08:
                assert poses==[kind]*4
                assert [s.expression.contact_lead for s in state]==[True,False,True,False]
                for s in state:
                    e=s.expression
                    assert e.ticket.export_text()==ticket and abs(e.start_seconds-start)<.001
                    assert abs(e.end_seconds-stop)<.001
            if stop+.14<=now<stop+.24:
                assert poses==[G.IDLE]*4
        if frame in (687,929):
            check("camera recovery",abs(reach-eye.length())<3. and abs(yaw)<1.,(reach,eye,yaw))
        if poses[0] in (G.HIGH_FIVE,G.HANDSHAKE):
            elapsed=now-state[0].expression.start_seconds
            for key,t,g in (("high",.78,G.HIGH_FIVE),("grip",.83,G.HANDSHAKE),
                            ("lift",1.12,G.HANDSHAKE),("dip",1.46,G.HANDSHAKE)):
                if key in seen or poses[0]!=g or not t<=elapsed<t+.024:
                    continue
                assert poses==[g]*4
                assert [s.expression.contact_lead for s in state]==[True,False,True,False]
                seen.add(key)
                check(key+" palms",min(gaps)>2.8 and max(gaps)<6.,gaps)
                w,h=pc.get_viewport_size()
                assert w>0 and h>0
                heads=[p.mesh.get_socket_location("head") for p in bodies[:2]]
                screen=[pc.project_world_location_to_screen(point,False) for point in heads+palms[:2]]
                check(key+" orbit",-103.<yaw<-53.,yaw)
                check(key+" frame",all(q and .02<q.x/w<.98 and .02<q.y/h<.98 for q in screen),screen)
                check(key+" reach",150.<eye.length()<reach-30.,(eye.length(),reach))
                check(key+" separation",all(screen[:2]) and abs(screen[0].x-screen[1].x)/w>.12,screen)
                u.log(f"EMBODY_ORBIT_CONTACT {key} f={frame} yaw={yaw:.3f} cm={gaps} screen={screen}")
                if "-explorershots" in args and frame not in marks:
                    cmd("Shot")
                    captured.append(frame)
        # Use physical input to orbit to the opposite side from Free Gaze's trial.
        for start,stop in ((182,229),(550,625),(740,850)):
            keys={start:"+LeftAlt",start+3:"+MouseX -14",start+34:"+MouseX 0",
                  stop:"-LeftAlt",stop+1:"-MouseX"}
            if frame in keys:
                event=keys[frame]
                cmd("Input."+event[0]+"key "+event[1:])
        watch={255:"+LeftAlt",258:"+MouseX 14",287:"+MouseX 0",290:"-LeftAlt",291:"-MouseX"}
        if frame in watch:
            event=watch[frame]
            cmd("Input."+event[0]+"key "+event[1:])
        if frame==930:
            assert poses==[G.IDLE]*4 and seen=={"high","grip","lift","dip"}
            check("orbit release",abs(yaw)<.25 and not first,yaw)
            u.log(f"EMBODY_ORBIT_REPORT peaks={peak} issues={issues} capture={captured}")
            assert not issues,issues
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
