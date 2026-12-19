"""Run in a dedicated, leased editor with -unattended -FieldCamera -WaymarkTest."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().split()
assert {"-unattended","-FieldCamera","-WaymarkTest"} <= set(args)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+(155 if "-FieldObservation" in args else 115)
done = False
start = None
last = None
step = 0


def finish(message):
    global deadline,done
    u.log("FIELD_WALK "+message)
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def route(world,pc,pawn,kit):
    swapped = {}
    def key(name,down):
        name = swapped.get(name,name)
        edge = "+" if down else "-"
        command = "FieldCamera.TestKey "+edge+name if "-FieldEdges" in args else "Input."+edge+"key "+name
        u.SystemLibrary.execute_console_command(world,command,pc)
    def tap(name):
        key(name,True)
        yield .09
        key(name,False)
        yield .12
    def check(phase,first):
        state = pc.local_walk_state()
        u.log(f"FIELD_CHECK phase={kit.camera_phase()} first={state.first_person} prints={kit.verified_prints}")
        assert kit.camera_phase()==phase and state.first_person==first and state.ready
    def grip(stage):
        if "-FieldGripAudit" not in args and stage!="lowering":
            return
        prop = kit.prop.get_world_transform()
        settings = kit.get_editor_property("definition")
        def local(bone):
            return prop.inverse_transform_location(pawn.mesh.get_socket_location(bone))
        left = (local("hand_l")-settings.get_editor_property("left_grip")).length()
        right = (local("hand_r")-settings.get_editor_property("right_grip")).length()
        # Distances to authored landmarks in FieldInstrument.py. These last
        # two are bone proxies only, not skin collision or fingertip contact.
        button = (local("index_03_r")-settings.get_editor_property("shutter_cm")).length()
        if stage in ("held","eye"):
            joints = [local(f"index_0{i}_r") for i in range(1,4)]
            u.log(f"FIELD_INDEX {stage} root={joints[0]} middle={joints[1]} end={joints[2]}")
        glass = u.Vector(-2.96,-.64,4.08)
        nearest = min((local(f"{finger}_0{joint}_{side}")-glass).length()
                      for side in ("l","r") for finger in ("index","middle","ring","pinky","thumb")
                      for joint in (1,2,3))
        u.log(f"FIELD_FIT {stage} Lcm={left:.2f} Rcm={right:.2f} indexButtonCm={button:.2f} nearestGlassCm={nearest:.2f}")
    def walk():
        before = pawn.get_actor_location()
        key("W",True)
        yield .48
        key("W",False)
        yield .18
        distance = (pawn.get_actor_location()-before).length()
        u.log(f"FIELD_WALK distance={distance:.1f}")
        assert distance > 50.
    def shot():
        prior = kit.verified_prints
        yield from tap("LeftMouseButton")
        until = time.monotonic()+7.
        while kit.verified_prints==prior and time.monotonic()<until:
            yield .1
        assert kit.verified_prints==prior+1
        assert kit.camera_phase()==4
    def evidence():
        if "-FieldEvidence" in args:
            u.SystemLibrary.execute_console_command(world,"Shot",pc)
            yield .3
    yield .55
    check(0,False)
    normal = gs.get_player_camera_manager(world,0).get_fov_angle()
    assert abs(normal-90.)<.25
    def restored(label):
        actual = gs.get_player_camera_manager(world,0).get_fov_angle()
        u.log(f"FIELD_RESTORED {label} initial={normal:.2f} actual={actual:.2f}")
        assert abs(actual-normal)<.25
    if "-FieldMinimal" in args:
        assert {"-FreeGaze","-FieldEdges","-FieldEvidence","-FieldStorage","-FieldMotion"}<=set(args)
        assert pc.local_walk_state().solo and not kit.verified_prints
        def snapshot(index):
            # The owning PIE viewport issues the diagnostic request.
            key("MotionFrame"+str(index),True)
            yield .35
        yield from tap("C")
        yield .5
        yield from tap("RightMouseButton")
        yield 1.
        check(4,False)
        pc.set_control_rotation(u.Rotator(roll=0,pitch=10.,yaw=-26.))
        yield .75
        yield from tap("Tab")
        yield from tap("Tab")
        u.log("FIELD_MINIMAL empty")
        yield from tap("PageUp")
        assert not kit.has_field_preview()
        yield from snapshot(0)
        u.log("FIELD_MINIMAL full")
        key("DiskFull",True)
        try:
            yield from tap("LeftMouseButton")
            check(4,False)
            assert not kit.verified_prints
            yield from snapshot(1)
        finally:
            key("DiskFull",False)
        u.log("FIELD_MINIMAL retry")
        yield from shot()
        u.log("FIELD_MINIMAL saved")
        yield from snapshot(2)
        pc.set_control_rotation(u.Rotator(roll=0,pitch=-52.,yaw=15.))
        yield 1.
        u.log("FIELD_MINIMAL down")
        yield from snapshot(3)
        now=gs.get_time_seconds(world)
        for button,back in (("PageUp","PageUp"),("Gamepad_RightThumbstick","Gamepad_FaceButton_Right")):
            u.log("FIELD_MINIMAL "+button)
            yield from tap(button)
            until=time.monotonic()+4.5
            while not kit.has_field_preview() and time.monotonic()<until:
                yield .05
            assert kit.has_field_preview()
            yield .25
            yield from snapshot(4 if button=="PageUp" else 7)
            if button=="PageUp":
                u.log("FIELD_MINIMAL detail")
                yield from tap("MouseScrollUp")
                yield from snapshot(5)
            u.log("FIELD_MINIMAL back-"+button)
            yield from tap(back)
            check(4,False)
            assert not kit.has_field_preview() and kit.verified_prints==1
            assert abs(gs.get_player_camera_manager(world,0).get_fov_angle()-39.6)<.15
            yield from snapshot(6 if button=="PageUp" else 8)
        assert gs.get_time_seconds(world)>now and not gs.is_game_paused(world)
        yield from tap("C")
        yield .85
        check(0,False)
        restored("minimal")
        yield from walk()
        u.log("FIELD_MINIMAL complete")
        return
    def dry_shore(island):
        check(0,False)
        # Only move the PIE pawn while stowed. Use the actual dry shore.
        def coast_height(x):
            ground = island.sample_environment(u.Vector(x,0,0))
            assert ground.valid
            return ground.floor_z
        lo,hi = 4800.,17200.
        assert coast_height(lo)>0. and coast_height(hi)<0.
        for _ in range(16):
            mid = (lo+hi)*.5
            if coast_height(mid)>0.:
                lo = mid
            else:
                hi = mid
        start = lo-550.
        assert coast_height(start)>0.
        pawn.set_actor_location(u.Vector(start,0,coast_height(start)+117.),False,True)
        pc.set_control_rotation(u.Rotator(roll=0,pitch=0,yaw=0))
        yield 1.8
        check(0,False)

    if "-FieldFormatProof" in args:
        assert {"-FieldEdges","-FieldEvidence","-FieldJournalProbe","-FreeGaze","-RenderOffscreen"}<=set(args)
        assert pc.local_walk_state().solo and "-FieldWorker" not in args
        assert u.SystemLibrary.get_console_variable_int_value("FieldCamera.Regions")==1, "Missing controller adapter"
        yield from tap("C")
        yield .7
        yield from tap("RightMouseButton")
        yield 1.3
        check(4,False)
        width,height=pc.get_viewport_size()
        assert width-height>=194 and 360<=height and width*height<=1920*1080
        u.log(f"FIELD_FRAMES source={width}x{height}")
        for n in range(1,6):
            modifier,button=("Gamepad_LeftShoulder","Gamepad_FaceButton_Top") if n==3 else ("LeftControl","Tab")
            key(modifier,True)
            yield .09
            yield from tap(button)
            key(modifier,False)
            yield .4
            u.log(f"FIELD_FRAMES take={n}")
            yield from evidence()
            yield from shot()
            if n==3:
                yield from tap("PageUp")
                until=time.monotonic()+4.
                while not kit.has_field_preview() and time.monotonic()<until:
                    yield .05
                assert kit.has_field_preview()
                yield .25
                yield from evidence()
                yield from tap("PageUp")
                assert not kit.has_field_preview()
                u.log("FIELD_FRAMES quick")
                yield from tap("O")
                yield .65
                check(4,False)
                assert kit.verified_prints==3
            yield .55
        assert kit.verified_prints==5
        yield from tap("C")
        yield 1.
        check(0,False)
        restored("formats")
        yield from walk()
        u.log("FIELD_FRAMES complete")
        return
    if "-FieldBloom" in args:
        # Private local test station supplied by the landscape owner.
        # World cm for standing X,Y and the centre of a known visible head.
        # Only move the observer. No position scan, spawned flower or AF override.
        import math
        assert {"-FieldEvidence","-FreeGaze","-FieldEdges"}<=set(args)
        assert pc.local_walk_state().solo
        assert u.SystemLibrary.get_console_variable_int_value("FieldCamera.BloomSupport")==1, "No landscape depth provider"
        station,=[a.split("=",1)[1] for a in args if a.startswith("-FieldStation=")]
        x,y,tx,ty,tz=map(float,station.split(","))
        assert all(math.isfinite(v) for v in (x,y,tx,ty,tz))
        assert 30.<math.hypot(tx-x,ty-y)<500.
        island=gs.get_actor_of_class(world,u.Island)
        ground=island.sample_environment(u.Vector(x,y,0.))
        assert ground.valid and ground.floor_z>0.
        pawn.set_actor_location(u.Vector(x,y,ground.floor_z+117.),False,True)
        target=u.Vector(tx,ty,tz)
        def aim(origin):
            ray=target-origin
            pc.set_control_rotation(u.Rotator(roll=0.,pitch=math.degrees(math.atan2(ray.z,math.hypot(ray.x,ray.y))),
                                             yaw=math.degrees(math.atan2(ray.y,ray.x))))
        aim(pawn.get_actor_location())
        yield 4.
        yield from tap("C")
        yield .65
        yield from tap("RightMouseButton")
        yield 1.1
        check(4,False)
        manager=gs.get_player_camera_manager(world,0)
        for _ in range(5):
            aim(manager.get_camera_location())
            yield .25
        yield .65
        expected=(manager.get_camera_location()-target).length()
        assert 30.<=expected<=500.
        for name in ("wide","bloom","behind","return"):
            if name=="bloom":
                for _ in range(15):
                    yield from tap("MouseScrollUp")
            elif name=="behind":
                yield from tap("X")
            elif name=="return":
                yield from tap("F")
            yield .8
            depth=kit.field_focus_distance_cm()
            assert abs(depth-expected*(1.4 if name=="behind" else 1.))<2.
            u.log(f"FIELD_STEM {name} expectedCm={expected:.4f}")
            yield from evidence()
            yield from shot()
        assert kit.verified_prints==4
        yield from tap("C")
        yield 1.
        check(0,False)
        restored("bloom")
        yield from walk()
        u.log("FIELD_STEM PASS")
        return
    if "-FieldFine" in args:
        assert {"-FieldEdges","-FieldEvidence","-FreeGaze"}<=set(args)
        assert pc.local_walk_state().solo
        yield from dry_shore(gs.get_actor_of_class(world,u.Island))
        pc.set_control_rotation(u.Rotator(roll=0,pitch=-57,yaw=-95))
        yield from tap("C")
        yield .7
        yield from tap("RightMouseButton")
        yield 1.2
        check(4,False)
        for _ in range(30):
            yield from tap("MouseScrollUp")
        key("LeftControl",True)
        yield .12
        for _ in range(7):
            yield from tap("MouseScrollDown")
        key("LeftControl",False)
        yield .8
        yield from tap("Tab")
        yield .3
        # Keep the same textured patch of sand at 200 mm, f/1.8.
        # Compare one coarse tap and a fine tap from the same AF point.
        start_cm=kit.field_focus_distance_cm()
        assert 100.<start_cm<300.
        yield from evidence()
        yield from shot()
        yield from tap("Z")
        yield .55
        assert abs(kit.field_focus_distance_cm()-start_cm/1.4)<.01
        if "-FieldAssist" in args:
            u.log("FIELD_GUIDE coarse")
            yield from evidence()
        yield from shot()
        yield from tap("F")
        yield .5
        assert abs(kit.field_focus_distance_cm()-start_cm)<.01
        key("LeftControl",True)
        yield .12
        yield from tap("Z")
        after_cm=kit.field_focus_distance_cm()
        blur=200.**2*(start_cm-after_cm)/(1.8*after_cm*(10.*start_cm-200.))
        assert .0149<blur<.0151
        yield .45
        if "-FieldAssist" in args:
            u.log("FIELD_GUIDE band")
        yield from evidence()
        yield from shot()
        if "-FieldAssist" in args:
            # Start one detent near. Move beyond each estimated depth
            # limit without touching the view or changing the aperture.
            for button,count,label in (("Z",2,"near"),("X",6,"far"),("Z",4,"return")):
                for _ in range(count):
                    yield from tap(button)
                yield .42
                u.log("FIELD_GUIDE "+label)
                yield from evidence()
            assert abs(kit.field_focus_distance_cm()-after_cm)<.001
        yield from tap("X")
        key("LeftControl",False)
        assert abs(kit.field_focus_distance_cm()-start_cm)<.001
        yield from tap("PageUp")
        until=time.monotonic()+4.
        while not kit.has_field_preview() and time.monotonic()<until:
            yield .05
        assert kit.has_field_preview()
        yield .3
        yield from evidence()
        yield from tap("PageUp")
        yield from tap("C")
        yield 1.
        check(0,False)
        restored("fine")
        yield from walk()
        u.log(f"FIELD_FINE near={start_cm:.5f} step={after_cm:.5f} estimatedMm={blur:.6f}")
        return
    if "-FieldSwim" in args:
        # Use the nearest surveyed pool from the wildlife reach film.
        # Move only the observer, while stowed. No field of view, focus,
        # subject placement, speed or wildlife simulation overrides.
        assert {"-FieldEdges","-FieldFlock","-FieldEvidence","-FreeGaze","-LivingWilds",
                "-WildsAudit","-WildTravel","-RenderOffscreen"}<=set(args)
        assert pc.local_walk_state().solo
        land=gs.get_actor_of_class(world,u.Island)
        wild=gs.get_actor_of_class(world,u.LivingWilds)
        pool=min(wild.review_sites(4),key=lambda p:(p-land.get_actor_location()).length())
        bank=pool+u.Vector(0.,-245.,0.)
        ground=land.sample_environment(bank)
        assert ground.valid
        pawn.set_actor_location(u.Vector(bank.x,bank.y,ground.floor_z+113.),False,True)
        pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(pawn.get_actor_location(),pool))
        yield 2.
        check(0,False)
        yield from tap("C")
        yield .7
        yield from tap("RightMouseButton")
        yield 1.2
        check(4,False)
        # Select once, pan through zoom, then keep panning while the
        # photograph is processed. The normal AF must find the fish.
        for frame in range(24):
            key("Pan",True)
            yield 0.
        for button,count in (("MouseScrollUp",30),("MouseScrollDown",7)):
            if button=="MouseScrollDown":
                key("LeftControl",True)
                yield 0.
            for _ in range(count):
                for down in (True,False):
                    key("Pan",True)
                    key(button,down)
                    yield 0.
        key("LeftControl",False)
        yield 0.
        for take in range(3):
            u.log(f"FIELD_SWIM begin={take}")
            for frame in range(76):
                key("Pan",True)
                if frame==42:
                    u.SystemLibrary.execute_console_command(world,"Shot",pc)
                yield 0.
            u.log(f"FIELD_SWIM shutter={take}")
            key("Pan",True)
            key("LeftMouseButton",True)
            yield 0.
            key("LeftMouseButton",False)
            until=time.monotonic()+7.
            while kit.verified_prints==take and time.monotonic()<until:
                key("Pan",True)
                yield 0.
            assert kit.verified_prints==take+1
        yield .55
        yield from tap("PageUp")
        until=time.monotonic()+4.
        while not kit.has_field_preview() and time.monotonic()<until:
            yield .05
        assert kit.has_field_preview()
        yield from tap("MouseScrollUp")
        yield .25
        yield from evidence()
        yield from tap("PageUp")
        assert not kit.has_field_preview()
        yield from tap("C")
        yield 1.
        check(0,False)
        restored("swim")
        pc.set_control_rotation(u.Rotator(roll=0.,pitch=-10.,yaw=-90.))
        yield .4
        yield from walk()
        u.log("FIELD_SWIM complete")
        return
    if "-FieldFlock" in args:
        assert {"-FieldEdges","-FieldEvidence","-FreeGaze","-LivingWilds"}<=set(args)
        assert pc.local_walk_state().solo
        yield from dry_shore(gs.get_actor_of_class(world,u.Island))
        yield from tap("C")
        yield .7
        yield from tap("RightMouseButton")
        yield 1.2
        check(4,False)
        for n in range(14):
            yield from tap("MouseScrollUp")
        import math
        width,height=pc.get_viewport_size()
        assert width>0 and height>0
        for take,pause in enumerate((2,3,4)):
            for frame in range(82):
                key("Pan",True)
                if frame==68:
                    u.SystemLibrary.execute_console_command(world,"Shot",pc)
                yield 0.
            # Recompose onto the left, right and upper thirds respectively.
            # Move only the local view. Neither AF nor the bird is scripted.
            aim=pc.get_control_rotation()
            pitch,yaw=aim.pitch,aim.yaw
            slope=36./(120.*6.)
            if take<2:
                yaw+=(1 if take==0 else -1)*math.degrees(math.atan(slope/math.cos(math.radians(pitch))))
            else:
                pitch-=math.degrees(math.atan(slope*height/width))
            pc.set_control_rotation(u.Rotator(roll=0.,pitch=pitch,yaw=yaw))
            # Freeze the operator. The bird keeps moving throughout.
            u.log(f"FIELD_FLOCK fixed={take}")
            for frame in range(pause):
                yield 0.
            u.log(f"FIELD_FLOCK shutter={take}")
            key("LeftMouseButton",True)
            yield 0.
            key("LeftMouseButton",False)
            yield 0.
        yield 1.2
        assert kit.verified_prints==3
        # Re-aim before review. The 2x tile must follow the stored mark.
        pc.set_control_rotation(u.Rotator(roll=0.,pitch=-30.,yaw=30.))
        yield .45
        yield from tap("PageUp")
        until=time.monotonic()+4.
        while not kit.has_field_preview() and time.monotonic()<until:
            yield .05
        assert kit.has_field_preview()
        yield from tap("MouseScrollUp")
        yield .25
        yield from evidence()
        yield from tap("PageUp")
        assert not kit.has_field_preview()
        yield from tap("C")
        yield 1.
        check(0,False)
        restored("flock")
        yield from walk()
        u.log("FIELD_FLOCK complete")
        return
    if "-FieldObservation" in args:
        assert {"-FieldEdges","-FaceControls","-FreeGaze","-FieldEvidence"}<=set(args)
        assert pc.local_walk_state().solo
        island = gs.get_actor_of_class(world,u.Island)
        island.set_editor_property("transition_seconds",1.5)
        before = "-FieldBefore" in args
        def aim(pitch,yaw):
            pc.set_control_rotation(u.Rotator(roll=0,pitch=pitch,yaw=yaw))
            yield .8
        def picture(name):
            u.log(f"FIELD_OBSERVATION {name} focus={kit.field_focus_distance_cm():.2f}")
            yield from shot()
        def face(i):
            yield from tap(("One","Two","Three","Four","Five")[i])
            yield 3.6
            sample = island.climate_at(gs.get_time_seconds(world))
            expected = island.get_editor_property("faces")[i]
            for attr in ("rain","wind","swell","moon","light"):
                assert abs(sample.get_editor_property(attr)-expected.get_editor_property(attr))<.001
            u.log(f"FIELD_CLIMATE {i} {sample.get_editor_property('title')}")
        yield from dry_shore(island)
        yield from tap("V")
        yield from aim(-34,132)
        yield from tap("C")
        yield .65
        if not before:
            assert kit.prop.is_visible()
            assert kit.prop.get_editor_property("static_mesh").get_name()=="SM_ObservationCamera"
            u.log("FIELD_INSTRUMENT SM_ObservationCamera held")
        yield from evidence()
        yield from tap("RightMouseButton")
        yield 1.
        check(4,True)
        yield from face(1)
        yield from tap("Home")
        for _ in range(6):
            yield from tap("MouseScrollDown")
        yield from aim(1,-95)
        yield from tap("Insert")
        yield from evidence()
        yield from tap("Insert")
        yield from picture("ridge-wide")
        if not before:
            yield from aim(-2.3,-82.5)
            yield from picture("inlet-wide")
        for _ in range(15):
            yield from tap("MouseScrollUp")
        if not before:
            yield from picture("inlet-long")
        yield from aim(1,-95)
        yield from picture("ridge-long")
        yield from aim(-32,-95)
        key("F",True)
        yield .6
        near = kit.field_focus_distance_cm()
        if not before:
            yield from tap("Tab")
            yield from evidence()
            yield from tap("Tab")
            yield from tap("Tab")
            yield from picture("shore-detail")
        yield from aim(1,-95)
        if not before:
            # Focus lock must survive both the wheel and aperture adjustments.
            yield from tap("MouseScrollUp")
            assert abs(near-kit.field_focus_distance_cm())<.1
            yield from tap("MouseScrollDown")
            key("LeftControl",True)
            yield .12
            yield from tap("MouseScrollUp")
            assert abs(near-kit.field_focus_distance_cm())<.1
            yield from tap("MouseScrollDown")
            key("LeftControl",False)
            yield .45
        yield from evidence()
        if not before:
            assert abs(near-kit.field_focus_distance_cm())<.1
        yield from picture("recompose")
        key("F",False)
        yield .75
        assert kit.field_focus_distance_cm()>2*near
        yield from picture("refocused")
        if not before:
            far=kit.field_focus_distance_cm()
            key("LeftControl",True)
            yield .12
            yield from tap("Z")
            assert abs(kit.field_focus_distance_cm()-far/1.025)<.2
            yield from tap("X")
            key("LeftControl",False)
            assert abs(kit.field_focus_distance_cm()-far)<.2
            key("Z",True)
            yield 1.
            key("Z",False)
            yield .25
            manual=kit.field_focus_distance_cm()
            assert manual<.65*far and manual>30.
            yield from aim(-32,-95)
            assert abs(kit.field_focus_distance_cm()-manual)<.1
            yield from tap("F")
            yield .5
            assert abs(kit.field_focus_distance_cm()-near)<2.
            key("Gamepad_FaceButton_Left",True)
            yield .3
            yield from aim(1,-95)
            assert abs(kit.field_focus_distance_cm()-near)<2.
            key("Gamepad_FaceButton_Left",False)
            yield .55
            assert abs(kit.field_focus_distance_cm()-far)<2.
            u.log(f"FIELD_RING held={manual:.1f} near={near:.1f} far={far:.1f}")
        yield from tap("Home")
        for _ in range(4):
            yield from tap("MouseScrollDown")
        yield from aim(3,-31)
        # Let scene adaptation settle after leaving a shaded telephoto composition.
        if not before:
            yield 4.
        yield from picture("golden")
        if not before:
            # Inspect a bright frame against a different background.
            yield from aim(-42.,-95.)
            live=gs.get_time_seconds(world)
            yield from tap("PageUp")
            until=time.monotonic()+4.
            while not kit.has_field_preview() and time.monotonic()<until:
                yield .05
            assert kit.has_field_preview()
            yield .2
            yield from evidence()
            yield from tap("BackSpace")
            assert not kit.has_field_preview() and gs.get_time_seconds(world)>live
            check(4,True)
            yield from aim(3,-31)
            yield 4.
        key("RightShift",True)
        yield .1
        for _ in range(3):
            yield from tap("MouseScrollDown")
        key("RightShift",False)
        yield .7 if before else 4.
        yield from picture("sunset-minus")
        key("RightShift",True)
        yield .1
        for _ in range(6):
            yield from tap("MouseScrollUp")
        key("RightShift",False)
        yield .7 if before else 4.
        yield from picture("sunset-plus")
        if not before:
            key("RightShift",True)
            yield .1
            for _ in range(3):
                yield from tap("MouseScrollDown")
            key("RightShift",False)
            yield 4.
            yield from picture("sunset-return")
        yield from tap("Home")
        for _ in range(5):
            yield from tap("MouseScrollDown")
        for i,name in enumerate(("morning","coast","squall","tempest","moon")):
            yield from face(i)
            yield from aim(-3.,-13.)
            yield from picture(name)
            if i in (0,1,2):
                yield from aim(-5.,-75.)
                yield from picture(name+"-bank")
            if i==4:
                yield from aim(16.,-18.)
                yield from picture("moon-sky")
        yield from tap("C")
        yield .9
        check(0,True)
        yield from tap("V")
        yield .7
        restored("observation")
        yield from walk()
        assert kit.verified_prints==(16 if before else 20)
        return
    if "-FieldSpin" in args:
        assert {"-FieldEdges","-FieldEvidence","-FreeGaze"}<=set(args)
        assert pc.local_walk_state().solo
        import math
        island = gs.get_actor_of_class(world,u.Island)
        yield from dry_shore(island)
        climate = island.climate_at(gs.get_time_seconds(world))
        bearing = climate.get_editor_property("yaw")
        def aim(yaw,pitch):
            pc.set_control_rotation(u.Rotator(roll=0,pitch=pitch,yaw=yaw))
        def snap(stage):
            u.log(f"FIELD_SPIN_FRAME {stage}")
            u.SystemLibrary.execute_console_command(world,"Shot",pc)
        def local(bone):
            return kit.prop.get_world_transform().inverse_transform_location(pawn.mesh.get_socket_location(bone))
        def check_thumb(stage):
            thumb=local("thumb_03_r")
            assert thumb.x<-3.5 and thumb.z<2.5, "Thumb must remain behind the camera and below the dial"
            assert 5.15<thumb.y<7.1, "Terminal thumb joint outside bezel grip"
            settings=kit.get_editor_property("definition")
            button=(local("index_03_r")-settings.get_editor_property("shutter_cm")).length()
            assert button<1.5
            if "-FieldArc" in args:
                knuckle,joint,tip=[local(f"index_0{i}_r") for i in range(1,4)]
                a,b=(joint-knuckle).length(),(tip-joint).length()
                span=(tip-knuckle).length()
                angle=math.degrees(math.acos((span*span-a*a-b*b)/(2*a*b)))
                above=joint.z-settings.get_editor_property("shutter_cm").z
                u.log(f"FIELD_ARC {stage} bend={angle:.2f} aboveCm={above:.3f} spans={a:.3f},{b:.3f}")
                assert 22<angle<45 and 1.3<above<2.05 and button<1.3
            u.log(f"FIELD_BEZEL {stage} thumb={thumb} indexCm={button:.3f}")
        aim(bearing,-26)
        yield from tap("V")
        yield 1.2
        for stage,phase in (("stowed",0),("held",2),("raised",4)):
            check(phase,True)
            if phase==2:
                check_thumb(stage)
                for finger in ("index","thumb","middle","ring","pinky"):
                    u.log("FIELD_KNUCKLE "+finger+" "+" ".join(str(local(f"{finger}_0{j}_r")) for j in range(1,4)))
            if phase==4 and "-FieldBezel" in args:
                key("F",True)
                yield .35
                yield from tap("Tab")
                snap("locked-controls")
                yield .35
                key("F",False)
                yield from tap("Tab")
                yield from tap("Tab")
                yield .25
            snap(stage+"-shadow")
            yield .35
            for i in range(1,121):
                yaw=bearing+6.*(i if i<=60 else 120-i)
                pitch=-26.-56.*math.sin(i*math.pi/60.) if i<=60 else -26.+68.*math.sin((i-60)*math.pi/60.)
                aim(yaw,pitch)
                yield 0.
                delta=(yaw-pawn.get_actor_rotation().yaw+180.)%360.-180.
                assert kit.camera_phase()==phase
                row=f"FIELD_SPIN {stage} i={i} yaw={yaw:.2f} pitch={pitch:.2f} lag={delta:.2f}"
                if phase:
                    settings=kit.get_editor_property("definition")
                    for side,label in (("r","right"),("l","left")):
                        v=local("hand_"+side)
                        error=(v-settings.get_editor_property(label+"_grip")).length()
                        row+=f" {side}Cm={error:.2f}"
                    root=local("index_01_r")
                    pinky=local("pinky_01_r")
                    end=local("index_03_r")
                    button=settings.get_editor_property("shutter_cm")
                    thumb=local("thumb_03_r")
                    assert thumb.x<-3.5 and thumb.z<2.5 and 5.15<thumb.y<7.1
                    row+=f" button={(end-button).length():.2f} rise={root.z-pinky.z:.2f} indexZ={root.z:.2f}"
                u.log(row)
                if i in (8,22,30,45,60,75,90,105,120) and stage!="raised":
                    snap(stage+"-"+str(i))
            aim(bearing,-26)
            yield .7
            if phase==0:
                yield from tap("C")
            elif phase==4 and "-FieldArc" in args:
                key("RightMouseButton",True)
                samples=0
                for frame in range(14):
                    yield 0.
                    if frame==2:
                        key("RightMouseButton",False)
                    if kit.camera_phase()==7:
                        grip("lowering")
                        samples+=1
                assert samples>=3
            else:
                yield from tap("RightMouseButton")
            yield .85
        check(2,True)
        check_thumb("lowered")
        snap("lowered")
        yield .4
        yield from tap("C")
        yield .75
        check(0,True)
        snap("returned")
        yield .4
        yield from tap("V")
        yield .9
        check(0,False)
        before=pawn.get_actor_rotation().yaw
        aim(bearing+160.,-10.)
        yield .7
        assert abs((before-pawn.get_actor_rotation().yaw+180.)%360.-180.)<1.
        snap("third-orbit")
        yield .4
        if "-FieldLoupe" in args:
            aim(0.,-3.)
            yield from tap("C")
            yield .75
            yield from tap("RightMouseButton")
            yield 1.4
            check(4,False)
            fov=gs.get_player_camera_manager(world,0).get_fov_angle()
            u.log("FIELD_INSPECTION begin")
            yield from shot()
            aim(105.,-52.)
            yield .7
            live=gs.get_time_seconds(world)
            yield from tap("PageUp")
            until=time.monotonic()+4.
            while not kit.has_field_preview() and time.monotonic()<until:
                yield .05
            assert kit.has_field_preview()
            yield .25
            yield from evidence()
            for button in ("MouseScrollUp","MouseScrollDown","Gamepad_DPad_Right","Gamepad_DPad_Left"):
                yield from tap(button)
                assert kit.has_field_preview() and kit.verified_prints==1
                assert abs(gs.get_player_camera_manager(world,0).get_fov_angle()-fov)<.05
                yield from evidence()
            yield from tap("MouseScrollUp")
            if "-FieldMarks" in args:
                for button in ("I","Gamepad_FaceButton_Top"):
                    yield from tap(button)
                    assert kit.has_field_preview() and kit.verified_prints==1
                    yield from evidence()
            yield from tap("PageUp")
            assert not kit.has_field_preview() and gs.get_time_seconds(world)>live
            yield from tap("RightMouseButton")
            yield .65
            yield from tap("C")
            yield .75
            check(0,False)
            restored("inspection")
            u.log("FIELD_INSPECTION complete")
            if "-FieldWorker" in args:
                yield from tap("O")
                yield .65
                check(0,False)
                assert kit.verified_prints==1
                u.log("FIELD_WORKER_QUICK complete")
                if "-FieldOverlap" in args:
                    yield from tap("C")
                    yield .7
                    yield from tap("RightMouseButton")
                    yield 1.
                    check(4,False)
                    u.log("FIELD_OVERLAP begin")
                    key("O",True)
                    key("LeftMouseButton",True)
                    yield 0.
                    key("LeftMouseButton",False)
                    key("O",False)
                    yield .2
                    until=time.monotonic()+6.
                    while kit.verified_prints==1 and time.monotonic()<until:
                        yield .1
                    assert kit.verified_prints==2
                    yield from tap("C")
                    yield 1.
                    check(0,False)
                    restored("overlap")
                    u.log("FIELD_OVERLAP complete")
        yield from walk()
        u.log("FIELD_SPIN COMPLETE")
        return
    if "-FieldClarity" in args:
        coast = "-FieldCoast" in args
        if coast:
            assert pc.local_walk_state().solo
            yield from dry_shore(gs.get_actor_of_class(world,u.Island))
            u.log("FIELD_COAST dry beach")
        bearing = -95 if coast else 0
        assert {"-FieldEdges","-FieldEvidence","-FreeGaze","-FieldGripAudit"}<=set(args)
        assert pc.local_walk_state().solo
        def aim(pitch,yaw):
            pc.set_control_rotation(u.Rotator(roll=0,pitch=pitch,yaw=yaw))
            yield .75
        def clearance(stage):
            prop = kit.prop.get_world_transform()
            # Check palm direction separately from glass clearance. A hand
            # hanging below the camera also passes a distance test.
            def point(bone):
                return prop.inverse_transform_location(pawn.mesh.get_socket_location(bone))
            base,tip=point("middle_01_l"),point("middle_03_l")
            u.log(f"FIELD_SUPPORT {stage} base={base} tip={tip} riseCm={tip.z-base.z:.3f}")
            assert base.z<tip.z<-4.08, "The support finger must rise and stay below the camera body"
            for finger in ("index","middle","ring","pinky"):
                assert point(f"{finger}_03_l").z<-4.08, "Support finger above the base plate"
            # Distance from each joint to the forward cylinder of the
            # objective, in camera space. Does not measure skin contact.
            for side in ("l","r"):
                near = 100.
                for finger in ("index","middle","ring","pinky","thumb"):
                    for joint in (1,2,3):
                        v = point(f"{finger}_0{joint}_{side}")
                        radial = (v.z*v.z+(v.y+.69)**2)**.5
                        near = min(near, (max(0.,8.-v.x)**2+max(0.,radial-2.87)**2)**.5)
                u.log(f"FIELD_GLASS {stage} hand={side} gapCm={near:.3f}")
        yield from evidence()
        yield from tap("C")
        yield .65
        check(2,False)
        yield from aim(-5,178)
        grip("held")
        clearance("front")
        yield from evidence()
        yield from aim(-5,-115)
        clearance("side")
        yield from evidence()
        yield from aim(0,0)
        yield from tap("RightMouseButton")
        yield 1.
        check(4,False)
        clearance("eye")
        yield from tap("Home")
        for _ in range(6):
            yield from tap("MouseScrollDown")
        yield from aim(4,174) if coast else aim(29,-26)
        yield from evidence()
        yield from shot()
        yield from aim(-15,163) if coast else aim(-21,0)
        yield from tap("MouseScrollUp")
        yield .45
        yield from evidence()
        yield from shot()
        yield from tap("Z")
        yield from aim(1 if coast else 3,bearing)
        for _ in range(14):
            yield from tap("MouseScrollUp")
        yield .45
        yield from evidence()
        yield from shot()
        yield from tap("F")
        yield .65
        yield from evidence()
        yield from shot()
        yield from aim(-32,bearing)
        yield from shot()
        yield from aim(1 if coast else 3,bearing)
        yield from shot()
        yield from tap("Tab")
        yield from evidence()
        yield from tap("Tab")
        yield from evidence()
        yield from tap("Tab")
        yield from tap("RightMouseButton")
        yield .5
        check(2,False)
        yield from tap("C")
        yield .8
        check(0,False)
        restored("finder")
        yield from walk()
        yield from tap("V")
        yield .5
        yield from tap("C")
        yield .5
        yield from evidence()
        yield from tap("RightMouseButton")
        yield .9
        yield from tap("Home")
        for _ in range(6):
            yield from tap("MouseScrollDown")
        yield from aim(15,145)
        check(4,True)
        yield from evidence()
        yield from shot()
        yield from tap("C")
        yield .9
        check(0,True)
        assert kit.verified_prints==7 and not kit.prop.is_visible()
        yield from walk()
        u.log("FIELD_CLARITY PASS")
        return
    if "-FieldManualLight" in args:
        assert {"-FieldEdges","-FieldEvidence","-FreeGaze","-FieldJournalProbe"}<=set(args)
        assert pc.local_walk_state().solo
        def chord(modifiers,button,count=1):
            for modifier in modifiers:
                key(modifier,True)
            yield .12
            for _ in range(count):
                yield from tap(button)
            for modifier in reversed(modifiers):
                key(modifier,False)
            yield .14
        def plate(label,show=False):
            yield .95
            if show:
                yield from evidence()
            u.log("FIELD_EXPOSE "+label)
            yield from shot()
        yield from tap("C")
        yield .7
        yield from tap("RightMouseButton")
        yield 1.2
        check(4,False)
        yield from tap("Home")
        yield from tap("Tab")
        shift=("RightShift",)
        both=("LeftControl","RightShift")
        yield from chord(shift,"Tab")
        yield from plate("base",True)
        yield from chord(both,"MouseScrollUp")
        yield from plate("iso")
        yield from chord(shift,"X")
        yield from plate("faster")
        yield from chord(("LeftControl",),"MouseScrollUp",3)
        yield from plate("iris")
        yield from chord(shift,"Z")
        yield from plate("slower")
        yield from chord(("LeftControl",),"MouseScrollDown",3)
        yield from chord(both,"MouseScrollDown")
        yield from chord(shift,"MouseScrollUp",3)
        yield from plate("bias",True)
        yield from tap("PageUp")
        until=time.monotonic()+4.
        while not kit.has_field_preview() and time.monotonic()<until:
            yield .05
        assert kit.has_field_preview()
        yield .2
        yield from evidence()
        yield from tap("PageUp")
        yield from chord(shift,"Tab")
        # Check the toggle independently. Reset also exits manual mode.
        yield from plate("auto_bias")
        yield from tap("Home")
        yield from plate("automatic",True)
        # An ordinary quick photo after lowering must keep its original path.
        yield from tap("C")
        yield 1.
        check(0,False)
        restored("exposure")
        u.log("FIELD_EXPOSE quick")
        yield from tap("O")
        yield .8
        assert kit.verified_prints==8
        yield from walk()
        u.log("FIELD_EXPOSURE PASS")
        return
    if "-FieldCalibration" in args:
        assert {"-FieldEvidence","-FieldEdges"}<=set(args)
        assert "-FieldTimeStudy" not in args and "-FreeGaze" not in args and pc.local_walk_state().solo
        yield from tap("C")
        yield .5
        yield from tap("RightMouseButton")
        yield .85
        check(4,True)
        for index in range(6):
            yield .9
            yield from shot()
            assert kit.verified_prints==index+1
        yield from tap("C")
        yield .88
        check(0,False)
        yield from walk()
        u.log("FIELD_CALIBRATION PASS")
        return
    if "-FieldTimeStudy" in args:
        import math
        assert pc.local_walk_state().solo and "-FieldEdges" in args
        deferred = "-FieldReadback" in args
        if deferred:
            assert all(flag in args for flag in ("-FieldReference","-FreeGaze","-FieldEvidence"))
        island = gs.get_actor_of_class(world,u.Island)
        path = island.trace_creek_course()
        a,b = min(((a,b) for a,b in zip(path,path[1:]) if b.z>=130.),
                  key=lambda pair:(pair[0].x+pair[1].x)**2+(pair[0].y+pair[1].y)**2)
        mid = (a+b)*.5
        heading = math.atan2(b.y-a.y,b.x-a.x)
        bank = mid+u.Vector(-math.sin(heading),math.cos(heading),0.)*290.
        sample = island.sample_environment(bank)
        assert sample.valid and island.sample_environment(mid).water.is_creek
        pawn.set_actor_location(u.Vector(bank.x,bank.y,sample.floor_z+117.),False,True)
        pc.set_control_rotation(u.Rotator(roll=0,pitch=-37.,yaw=math.degrees(heading)-47.))
        yield 1.5
        yield from tap("V")
        yield from tap("C")
        yield .5
        yield from tap("RightMouseButton")
        yield 1.
        check(4,True)
        yield from tap("F")
        yield 1.
        def expose():
            key("RightShift",True)
            yield .12
            yield from tap("LeftMouseButton")
            key("RightShift",False)
            check(6,True)
        yield from expose()
        yield .45
        yield from tap("BackSpace")
        yield .5
        check(2,True)
        assert kit.verified_prints==0
        yield from tap("RightMouseButton")
        yield 1.
        if deferred:
            initial = pc.get_control_rotation()
            yield from expose()
            yield .30
            pc.set_control_rotation(u.Rotator(roll=0,pitch=initial.pitch,yaw=initial.yaw+2.))
            yield .45
            check(4,True)
            assert kit.verified_prints==0
            pc.set_control_rotation(initial)
            yield 1.
            u.log("FIELD_CREEK motion cancelled")
        if "-FieldSteady" in args:
            # Same finger movement as a small framing correction. At 200 mm
            # this passes the old angle gate but costs more than 1/4 pixel.
            yield from tap("Home")
            for _ in range(30):
                yield from tap("MouseScrollUp")
            yield 1.
            initial = pc.get_control_rotation()
            yield from expose()
            yield .30
            check(6,True)
            u.log("FIELD_CREEK turn 0.004")
            pc.set_control_rotation(u.Rotator(roll=0,pitch=initial.pitch,yaw=initial.yaw+.004))
            yield .45
            check(4,True)
            assert kit.verified_prints==0
            pc.set_control_rotation(initial)
            yield from tap("Home")
            yield 1.
            yield from tap("F")
            yield 1.
            u.log("FIELD_CREEK telephoto cancelled")
        yield from shot()
        yield .75
        start_world = gs.get_time_seconds(world)
        tick.creek = []
        yield from expose()
        until = time.monotonic()+19.
        while kit.camera_phase()==6 and time.monotonic()<until:
            yield .1
        check(4,True)
        elapsed = gs.get_time_seconds(world)-start_world
        assert elapsed>=10. and kit.verified_prints==2
        # Slate post-tick intervals through verification include editor and
        # automation overhead. Compare only matched private PIE routes.
        times = tick.creek
        del tick.creek
        gaps = sorted(1000.*(b-a) for a,b in zip(times,times[1:]))
        assert gaps and len(gaps)<8191
        def quantile(q):
            return gaps[math.ceil(len(gaps)*q)-1]
        u.log(f"FIELD_CADENCE ticks={len(gaps)} p50={quantile(.5):.3f} p95={quantile(.95):.3f} "
              f"p99={quantile(.99):.3f} worst={gaps[-1]:.3f} over33={sum(g>1000./30 for g in gaps)}")
        yield .75
        yield from shot()
        yield from tap("C")
        yield .8
        check(0,True)
        assert kit.verified_prints==3
        if deferred:
            restored("creek")
            yield from walk()
        u.log(f"FIELD_CREEK PASS elapsedWorld={elapsed:.3f}")
        return
    if "-FieldFailure" in args:
        definition = kit.get_editor_property("definition")
        original = definition.get_editor_property("instrument")
        assert original
        try:
            definition.set_editor_property("instrument",None)
            yield from tap("C")
            check(0,False)
            assert not kit.prop
        finally:
            definition.set_editor_property("instrument",original)
        # Exercise a transient definition remap without saving a profile.
        equip = definition.get_editor_property("equip").copy()
        try:
            definition.set_editor_property("equip",definition.get_editor_property("focus"))
            yield from tap("C")
            check(0,False)
            yield from tap("F")
            yield .45
            check(2,False)
        finally:
            definition.set_editor_property("equip",equip)
            assert definition.get_editor_property("equip")!=definition.get_editor_property("focus")
        yield from tap("RightMouseButton")
        kit.interrupt()
        kit.interrupt()
        yield .45
        check(0,False)
        assert not kit.prop.is_visible()
        u.log("FIELD_RECOVERY PASS missing prop and repeated interruption")
    yield from walk()
    for first in (False,True):
        if first:
            yield from tap("V")
            if "-DiscoveryKeys" in args:
                assert {"-FreeGaze","-FieldEdges"} <= set(args)
                u.SystemLibrary.execute_console_command(world,"Genesis.ViewKey swapField",pc)
                swapped = {"C":"F","F":"C","LeftMouseButton":"RightMouseButton","RightMouseButton":"LeftMouseButton"}
        check(0,first)
        yield from tap("C")
        yield .48
        check(2,first)
        assert kit.prop and kit.prop.is_visible()
        assert kit.prop.get_editor_property("static_mesh").get_name()=="SM_ObservationCamera"
        for side in ("l","r"):
            delta = (pawn.mesh.get_socket_location("hand_"+side)-kit.prop.get_world_location()).length()
            u.log(f"FIELD_GRIP {side} wristCm={delta:.2f}")
        grip("held")
        yield from evidence()
        if not first and "-FieldProfile" in args:
            assert pc.local_walk_state().solo and "-FreeGaze" in args and "-FieldEvidence" in args
            # Existing third-person view only. Check the shutter from the right.
            prior = pc.get_control_rotation()
            pc.set_control_rotation(u.Rotator(roll=0,pitch=-7,yaw=-112))
            yield .85
            check(2,False)
            u.log("FIELD_PROFILE right")
            yield from evidence()
            pc.set_control_rotation(prior)
            yield .85
            check(2,False)
        key("RightMouseButton",True)
        if "-FieldGripAudit" in args:
            for _ in range(6):
                yield .05
                grip("raise")
            yield .16
        else:
            yield .46
        u.log(f"FIELD_HELD inspect phase={kit.camera_phase()} fov={gs.get_player_camera_manager(world,0).get_fov_angle():.2f}")
        key("RightMouseButton",False)
        yield .54
        check(4,first if "-FreeGaze" in args else True)
        grip("eye")
        assert abs(gs.get_player_camera_manager(world,0).get_fov_angle()-39.598)<.1
        if first:
            pc.set_control_rotation(u.Rotator(roll=0,pitch=-17,yaw=0))
            yield .3
        yield from tap("F")
        if "-FieldSound" in args:
            assert bool(kit.silent_shutter)==first
            yield from tap("M")
            assert bool(kit.silent_shutter)!=first
        yield from tap("Insert")
        if first and "-FieldHistogram" in args:
            yield from tap("I")
            yield .4
        yield from evidence()
        yield from shot()
        if first and "-FieldHistogram" in args:
            yield from tap("I")
        if first:
            pc.set_control_rotation(u.Rotator(roll=0,pitch=0,yaw=0))
            yield .2
        yield from tap("RightMouseButton")
        yield .41
        check(2,first)
        yield from tap("C")
        yield .45
        check(0,first)
        assert not kit.prop.is_visible()
        yield from walk()
        if swapped:
            u.SystemLibrary.execute_console_command(world,"Genesis.ViewKey defaults",pc)
            swapped = {}
    yield from tap("C")
    yield from tap("RightMouseButton")
    yield from tap("C")
    yield .7
    check(0,True)
    yield from tap("C")
    yield from tap("RightMouseButton")
    yield .62
    check(4,True)
    yield from tap("V")
    yield .4
    if "-FreeGaze" in args:
        check(4,False)
        yield from tap("RightMouseButton")
        yield .4
    check(2,False)
    yield from tap("C")
    yield .42
    check(0,False)
    assert kit.verified_prints==2 and not gs.is_game_paused(world)

    if "-FieldSurvey" in args:
        assert {"-FieldEdges","-FieldEvidence","-FaceControls","-FreeGaze"}<=set(args)
        assert pc.local_walk_state().solo and "-FieldFaces" not in args
        island = gs.get_actor_of_class(world,u.Island)
        island.set_editor_property("transition_seconds",1.5)
        def frame(label,pitch,yaw):
            pc.set_control_rotation(u.Rotator(roll=0,pitch=pitch,yaw=yaw))
            yield .9
            u.log(f"FIELD_SUBJECT {label}")
            yield from shot()
        def weather(name,index):
            yield from tap(name)
            yield 3.2
            climate = island.climate_at(gs.get_time_seconds(world))
            face = island.get_editor_property("faces")[index]
            for field in ("rain","moon","light","swell"):
                assert abs(climate.get_editor_property(field)-face.get_editor_property(field))<.001
        yield from tap("C")
        yield .5
        yield from tap("RightMouseButton")
        yield .8
        check(4,False)
        yield from tap("Home")
        for _ in range(6):
            yield from tap("MouseScrollDown")
        yield from frame("canopy",29.,-26.)
        # The optional local review never changes the projection or advances the album count.
        # Point away from the photographed canopy so a missing review
        # cannot be mistaken for a successful on-screen preview.
        pc.set_control_rotation(u.Rotator(roll=0,pitch=-34.,yaw=5.))
        yield .85
        world_start = gs.get_time_seconds(world)
        def preview(button):
            yield from tap(button)
            end = time.monotonic()+4.5
            while not kit.has_field_preview() and time.monotonic()<end:
                yield .05
            assert kit.has_field_preview()
            yield .2
        yield from preview("PageUp")
        yield from evidence()
        if "-FieldMarks" in args:
            yield from preview("I")
            yield from evidence()
            yield from preview("I")
            yield from evidence()
        yield from tap("BackSpace")
        yield .3
        check(4,False)
        assert kit.verified_prints==3 and gs.get_time_seconds(world)>world_start
        assert not kit.has_field_preview()
        yield from preview("Gamepad_RightThumbstick")
        yield from tap("LeftMouseButton")
        yield .65
        check(4,False)
        assert not kit.has_field_preview() and kit.verified_prints==3
        assert abs(gs.get_player_camera_manager(world,0).get_fov_angle()-73.74)<.15
        yield from tap("Home")
        pc.set_control_rotation(u.Rotator(roll=0,pitch=-40.,yaw=-13.))
        yield .6
        yield from tap("F")
        yield from frame("meadow",-40.,-13.)
        yield from tap("C")
        yield .9
        check(0,False)
        yield from dry_shore(island)
        yield from tap("C")
        yield .55
        yield from tap("RightMouseButton")
        yield 1.
        check(4,False)
        yield from tap("Home")
        yield from weather("Three",2)
        yield from frame("rain-bank",-16.,32.)
        yield from weather("Four",3)
        yield from frame("storm",-6.,0.)
        for _ in range(30):
            yield from tap("MouseScrollUp")
        for _ in range(9):
            yield from tap("X")
        yield from frame("telephoto",-3.,0.)
        assert abs(gs.get_player_camera_manager(world,0).get_fov_angle()-10.286)<.15
        yield from tap("Home")
        yield from weather("Five",4)
        yield from frame("night",16.,-18.)
        yield from preview("PageUp")
        yield from tap("C")
        yield .9
        check(0,False)
        assert not kit.has_field_preview()
        restored("survey")
        assert kit.verified_prints==8 and not kit.prop.is_visible()
        u.log("FIELD_SURVEY PASS")
        return
    if "-FieldStorage" in args:
        assert {"-FieldEdges","-FreeGaze"}<=set(args) and pc.local_walk_state().solo
        before = kit.verified_prints
        yield from tap("C")
        yield .5
        yield from tap("RightMouseButton")
        yield .85
        check(4,False)
        key("DiskFull",True)
        try:
            yield from tap("LeftMouseButton")
            yield .5
            assert kit.verified_prints==before
            check(4,False)
        finally:
            key("DiskFull",False)
        yield from shot()
        key("CancelReview",True)
        yield .75
        assert not kit.has_field_preview()
        check(4,False)
        yield from tap("PageUp")
        deadline_review = time.monotonic()+4.
        while not kit.has_field_preview() and time.monotonic()<deadline_review:
            yield .05
        assert kit.has_field_preview() and kit.verified_prints==before+1
        yield from tap("BackSpace")
        assert not kit.has_field_preview()
        check(4,False)
        definition = kit.get_editor_property("definition")
        toggle = definition.get_editor_property("toggle_raise")
        try:
            definition.set_editor_property("toggle_raise",False)
            key("RightMouseButton",True)
            yield .25
            key("RightMouseButton",False)
            key("PageUp",True)
            yield .6
            key("PageUp",False)
            check(2,False)
            assert not kit.has_field_preview()
        finally:
            definition.set_editor_property("toggle_raise",toggle)
        yield from tap("C")
        yield .5
        check(0,False)
        restored("disk")
        u.log("FIELD_STORAGE PASS simulated full disk and hold release")
    if "-FieldFocusLoss" in args:
        assert "-FieldEdges" in args and pc.local_walk_state().solo
        before = kit.verified_prints
        yield from tap("C")
        yield .48
        yield from tap("RightMouseButton")
        yield .8
        check(4,"-FreeGaze" not in args)
        key("Background",True)
        key("RightMouseButton",True)
        yield .85
        check(0,False)
        assert not kit.prop.is_visible()
        key("C",True)
        key("LeftMouseButton",True)
        yield .2
        key("Background",False)
        yield .85
        check(0,False)
        if "-FreeGaze" in args:
            restored("held-inspect")
        key("RightMouseButton",False)
        # A fresh equip edge is still suppressed until the shutter is up.
        key("C",False)
        yield .1
        yield from tap("C")
        check(0,False)
        key("LeftMouseButton",False)
        yield .35
        yield from tap("C")
        yield .45
        check(2,False)
        yield from tap("C")
        yield .5
        check(0,False)
        assert kit.verified_prints==before
        restored("focus-loss")
        u.log("FIELD_FOCUS PASS simulated foreground recovery")
    if "-FieldPad" in args:
        assert "-FieldEdges" in args
        before = kit.verified_prints
        yield from tap("Gamepad_DPad_Up")
        yield .45
        check(2,False)
        yield from tap("Gamepad_LeftTrigger")
        yield .6
        check(4,"-FreeGaze" not in args)
        yield from tap("Gamepad_RightTrigger")
        until = time.monotonic()+7.
        while kit.verified_prints==before and time.monotonic()<until:
            yield .1
        assert kit.verified_prints==before+1
        yield from tap("Gamepad_FaceButton_Right")
        yield .4
        check(2,False)
        yield from tap("Gamepad_DPad_Up")
        yield .4
        check(0,False)
        restored("controller")
        u.log("FIELD_PAD PASS simulated controller")
    if "-FieldShore" in args:
        assert pc.local_walk_state().solo
        island = gs.get_actor_of_class(world,u.Island)
        # Find the actual beach from the same floor used by SwashReview.
        def floor(x):
            sample = island.sample_environment(u.Vector(x,0,0))
            assert sample.valid
            return sample.floor_z
        lo,hi = 4800.,17200.
        assert floor(lo)>0. and floor(hi)<0.
        for _ in range(16):
            mid = (lo+hi)*.5
            if floor(mid)>0.:
                lo = mid
            else:
                hi = mid
        # Place only the PIE walker on dry land. Walk through the tide
        # normally so the real authority performs the only return teleport.
        start_x = lo-750.
        pawn.set_actor_location(u.Vector(start_x,0,floor(start_x)+117.),False,True)
        pc.set_control_rotation(u.Rotator(roll=0,pitch=0,yaw=0))
        yield 1.
        check(0,False)
        before = kit.verified_prints
        restored("before-shore")
        key("RightMouseButton",True)
        yield .85
        check(0,False)
        assert gs.get_player_camera_manager(world,0).get_fov_angle()<normal-10.
        key("RightMouseButton",False)
        yield .85
        assert abs(gs.get_player_camera_manager(world,0).get_fov_angle()-normal)<.2
        yield from tap("C")
        yield .45
        yield from tap("RightMouseButton")
        yield .65
        check(4,"-FreeGaze" not in args)
        furthest = start_x
        waded = False
        key("W",True)
        try:
            for _ in range(260):
                yield .04
                here = pawn.get_actor_location()
                furthest = max(furthest,here.x)
                if furthest-here.x>400.:
                    break
                if floor(here.x)<-25.:
                    assert kit.camera_phase()==4
                    waded = True
            else:
                raise RuntimeError("No deep water return on this coast")
        finally:
            key("W",False)
        yield .6
        check(0,False)
        restored("shore")
        assert waded and not kit.prop.is_visible() and kit.verified_prints==before
        assert abs(gs.get_player_camera_manager(world,0).get_fov_angle()-normal)<.2
        pc.set_control_rotation(u.Rotator(roll=0,pitch=0,yaw=180))
        yield .35
        yield from walk()
        u.log(f"FIELD_SHORE PASS returnCm={furthest-here.x:.1f}")

    if "-FieldOptics" in args:
        yield from tap("C")
        yield .4
        yield from tap("RightMouseButton")
        yield .55
        check(4,"-FreeGaze" not in args)
        yield from tap("Home")
        yield .5
        def lens():
            return gs.get_player_camera_manager(world,0).get_fov_angle()
        assert abs(lens()-39.598)<.1
        yield from shot()
        key("RightShift",True)
        yield .08
        for i in range(3):
            yield from tap("MouseScrollUp")
        key("RightShift",False)
        yield .65
        yield from shot()
        yield from tap("Home")
        yield from tap("End")
        yield .4
        yield from shot()
        yield from tap("Home")
        for i in range(5):
            yield from tap("MouseScrollUp")
        yield .45
        assert abs(lens()-26.991)<.1,lens()
        yield from shot()
        # Start from measured centre focus. Use the nearest available
        # manual step to the same close and moderate reference distances.
        import math
        target_cm = 237. if "-FieldAperture" in args and "-FieldCloseLimit" not in args else 61.7
        start_cm = kit.field_focus_distance_cm()
        steps = round(math.log(start_cm/target_cm,1.4))
        assert 0<steps<=32
        for _ in range(steps):
            yield from tap("Z")
        assert 1/1.19<=kit.field_focus_distance_cm()/target_cm<=1.19
        if "-FieldAperture" in args:
            yield .5
            yield from shot()
        key("LeftControl",True)
        yield .08
        for i in range(7):
            yield from tap("MouseScrollDown")
        key("LeftControl",False)
        yield .5
        yield from shot()
        yield from tap("Home")
        yield .35
        yield from shot()
        assert abs(lens()-39.598)<.1 and kit.verified_prints==8+int("-FieldPad" in args)+int("-FieldAperture" in args)
        pc.get_hud().open_field_menu()
        yield .25
        assert kit.camera_phase()==0
        assert pc.get_hud().is_field_menu_open()
        pc.get_hud().close_field_menu()
        yield .45
        check(0,False)
        restored("menu")
        yield from walk()
        if "-FieldAperture" in args:
            u.log("FIELD_APERTURE PASS extra focus-only photograph")
        u.log("FIELD_OPTICS PASS controls and file count")

    if "-FieldFaces" in args:
        assert "-FaceControls" in args
        island = gs.get_actor_of_class(world,u.Island)
        # Transient PIE copy only. Keep weather interpolation running.
        island.set_editor_property("transition_seconds",1.5)
        before = kit.verified_prints
        yield from tap("C")
        yield .4
        if "-FieldEvidence" in args:
            pc.set_control_rotation(u.Rotator(roll=0,pitch=-6,yaw=157))
            yield .52
            yield from evidence()
            pc.set_control_rotation(u.Rotator(roll=0,pitch=0,yaw=0))
            yield .45
        yield from tap("RightMouseButton")
        yield .72
        for i,key_name in enumerate(("One","Two","Three","Four","Five")):
            yield from tap(key_name)
            # Sea settles at 1.8 times the 1.5 second atmosphere duration.
            yield 3.1
            now = gs.get_time_seconds(world)
            sample = island.climate_at(now)
            expected = island.get_editor_property("faces")[i]
            assert sample.get_editor_property("title")==expected.get_editor_property("title")
            for key_name in ("rain","wind","swell","moon","light"):
                assert abs(sample.get_editor_property(key_name)-expected.get_editor_property(key_name))<.001
            u.log(f"FIELD_FACE {i} {sample.get_editor_property('title')}")
            if "-FieldMeterStudy" in args:
                # Leave time for a delayed histogram after the climate has settled.
                yield 1.25
            yield from shot()
            assert gs.get_time_seconds(world)>now
        yield from tap("C")
        yield .82
        check(0,False)
        assert kit.verified_prints==before+5
        yield from tap("P")
        assert pc.local_walk_state().clean_view
        yield from tap("O")
        yield .45
        assert pc.local_walk_state().clean_view
        yield from tap("P")
        assert not pc.local_walk_state().clean_view
        yield from walk()
        u.log("FIELD_FACES PASS")


def tick(dt):
    global start,last,step
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player")
            return
        if time.monotonic()>deadline:
            raise RuntimeError("Field walk timeout")
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1.:
            return
        pawn = gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        if start is None:
            kit = pawn.get_component_by_class(u.FieldCamera)
            assert kit
            start = route(world,pawn.get_controller(),pawn,kit)
        kit = pawn.get_component_by_class(u.FieldCamera)
        state = kit.camera_phase()
        if hasattr(tick,"creek") and len(tick.creek)<8192:
            tick.creek.append(time.perf_counter())
        if getattr(tick,"phase",-1)!=state:
            tick.phase = state
            u.log(f"FIELD_STATE phase={state} step={step} held={bool(kit.prop)}")
        now = gs.get_time_seconds(world)
        if last is None or now>=last:
            step += 1
            delay = next(start)
            last = 0. if gs.is_game_paused(world) else now+delay
    except StopIteration:
        finish("PASS")
    except Exception:
        u.log_error(traceback.format_exc())
        finish(f"FAIL step={step}")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
