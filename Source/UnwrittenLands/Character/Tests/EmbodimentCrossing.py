"""Follow a real boot across the stream with movement input in solo PIE.

Use a fixed 60 Hz simulation in the existing CreekReview world. No sound
playback, spawned floor, new collision, materials or weather systems.
"""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

opts = set(u.SystemLibrary.get_command_line().split())
assert {"-unattended", "-WaymarkTest", "-Embodiment", "-ExplorerStride", "-ExplorerOutfit",
        "-CreekReview", "-benchmark", "-fps=60"} <= opts
gs = u.GameplayStatics
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
deadline = time.monotonic()+85.
done = False
trial = None


def finish(message):
    global done, deadline
    done = True
    deadline = time.monotonic()+10.
    u.log("EMBODY_CROSSING "+message)
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


class Crossing:
    def __init__(self, world, pawn):
        self.world, self.pawn, self.pc = world, pawn, pawn.get_controller()
        self.coast = gs.get_actor_of_class(world, u.Island)
        self.gear = pawn.get_component_by_class(u.ExplorerGear)
        self.motion = pawn.get_component_by_class(u.ExplorerMotion)
        self.outfit = pawn.get_component_by_class(u.ExplorerWardrobe)
        assert self.gear and self.motion and self.outfit and self.outfit.boots
        assert self.gear.get_editor_property("wet_boots_on_plant")
        self.welt = "-ExplorerWelt" in opts
        self.track = "-ExplorerTrack" in opts or self.welt
        self.early = None
        self.got_mark = False
        self.lens = "-CreekLens" in opts
        self.shots = 0
        if self.track:
            parent = self.outfit.boots.get_material(0).get_editor_property("parent")
            assert parent.get_name()==("M_WeltLeather" if self.welt else "M_TrackLeather")
            u.log(f"EMBODY_TRACK active={parent.get_name()}")
        if self.lens:
            assert "-ExplorerShots" in opts
            # Match the unobstructed rear camera and stay in third person.
            boom = pawn.get_component_by_class(u.SpringArmComponent)
            mode = u.PropertyAccessChangeNotifyMode.NEVER
            self.pc.toggle_clean_view()
            boom.set_editor_property("target_arm_length",108.,mode)
            boom.set_editor_property("socket_offset",u.Vector(0,0,0),mode)
            boom.set_editor_property("target_offset",u.Vector(0,0,-77.),mode)
        self.on = "-NoPlantPickup" not in opts
        if not self.on:
            self.gear.set_editor_property("wet_boots_on_plant",False,u.PropertyAccessChangeNotifyMode.NEVER)
        path = self.coast.trace_creek_course()
        _, a, b = min((((a.x+b.x)**2+(a.y+b.y)**2, a, b)
                       for a,b in zip(path,path[1:]) if b.z>=130.),key=lambda c:c[0])
        self.mid = (a+b)*.5
        dx,dy = b.x-a.x,b.y-a.y
        self.axis = u.Vector(-dy,dx,0.)/math.hypot(dx,dy)
        self.yaw = math.degrees(math.atan2(self.axis.y,self.axis.x))
        assert self.coast.sample_environment(self.mid).water.is_creek
        offsets = [float(flag.split("=")[1]) for flag in opts if flag.startswith("-BankStart=")]
        assert len(offsets)<=1
        self.bank = offsets[0] if offsets else 525.
        assert 440.<=self.bank<=690.
        start = self.mid-self.axis*self.bank
        sample = self.coast.sample_environment(start)
        assert sample.valid and not sample.water.valid
        pawn.set_actor_location(u.Vector(start.x,start.y,sample.floor_z+117.),False,True)
        self.look()
        self.start = gs.get_time_seconds(self.world)
        self.index = self.motion.contacts
        self.plants = []
        self.walking = False
        self.moved = False
        self.peak = 0.
        self.last_exposure = None

    def look(self):
        self.pc.set_control_rotation(u.Rotator(yaw=self.yaw,pitch=-9. if self.lens else -29.))

    def input(self,key):
        u.SystemLibrary.execute_console_command(self.world, "Input."+key+"key W", self.pc)

    def tick(self, pawn):
        assert pawn==self.pawn and pawn.get_controller()==self.pc
        now = gs.get_time_seconds(self.world)
        t = now-self.start
        self.look()
        if not self.moved:
            if t<.95:
                return
            assert pawn.character_movement.is_moving_on_ground() and self.gear.has_sample
            assert self.gear.boot_wetness<.05
            self.index = self.motion.contacts
            self.input("+")
            self.walking = self.moved = True
            self.start = now
            return
        assert t<5.
        delta = pawn.get_actor_location()-self.mid
        along = delta.x*self.axis.x+delta.y*self.axis.y
        wet = self.gear.boot_wetness
        self.peak = max(wet,self.peak)
        assert 0.<=wet<=1.
        material = self.outfit.boots.get_material(0)
        assert abs(material.get_scalar_parameter_value("BootWetness")-wet)<.001
        sides = ""
        if self.track:
            l,r = self.gear.left_boot_wetness,self.gear.right_boot_wetness
            assert 0.<=min(l,r)<=max(l,r)<=1. and abs(wet-max(l,r))<.0001
            assert abs(material.get_scalar_parameter_value("LeftBootWetness")-l)<.0001
            assert abs(material.get_scalar_parameter_value("RightBootWetness")-r)<.0001
            if not self.on:
                assert abs(l-r)<.0001
            sides = f" left={l:.4f} right={r:.4f}"
            if self.welt:
                level = material.get_vector_parameter_value("WaterHeightCm")
                assert abs(level.r-self.gear.boot_waterline_cm.x)<.001
                assert abs(level.g-self.gear.boot_waterline_cm.y)<.001
                assert 0.<=min(level.r,level.g)<=max(level.r,level.g)<=44.
                sides += f" left_cm={level.r:.3f} right_cm={level.g:.3f}"
        if self.lens and self.track and self.early and self.gear.last_sample!=self.last_exposure and not self.got_mark:
            # Drive the sample time from the dry-bank side in both recordings,
            # independent of whether wetting is enabled.
            is_left,depth = self.early
            assert not self.gear.water_contact
            planted,other = (l,r) if is_left else (r,l)
            assert abs(planted-(min(.18,.03*depth) if self.on else 0.))<.001 and other<.001
            if self.welt:
                cm,clear = (level.r,level.g) if is_left else (level.g,level.r)
                assert abs(cm-(depth if self.on else 0.))<.001 and clear<.001
            self.got_mark = True
            self.mark_time = t
            u.log(f"EMBODY_SPLASH PASS t={t:.4f} body=0{sides}")
        due = self.shots<4 and t+.001 >= (.80,1.05,1.45,2.64)[self.shots]
        if self.track and self.shots==1:
            # Give the renderer two fixed steps to apply the material upload.
            due = self.got_mark and t-self.mark_time>.03
            if due:
                assert not self.gear.water_contact
        if self.lens and due:
            u.log(f"EMBODY_BOOT_SHOT frame={self.shots} t={t:.4f} wet={wet:.4f}{sides}")
            u.SystemLibrary.execute_console_command(self.world,"Shot",self.pc)
            self.shots += 1
        if self.gear.last_sample!=self.last_exposure:
            u.log(f"EMBODY_PICKUP t={t:.4f} along={along:.2f} wet={wet:.4f} body={int(self.gear.water_contact)}{sides}")
            self.last_exposure = self.gear.last_sample
        if self.index!=self.motion.contacts:
            assert self.index+1==self.motion.contacts
            self.index = self.motion.contacts
            s = self.gear.last_footing
            assert s.has_environment and abs(s.server_seconds-now)<.035
            point = self.motion.last_support
            env = self.coast.sample_environment(point)
            w = self.coast.water_at(point,s.server_seconds)
            depth = max(0.,w.surface_z-point.z) if w.valid else 0.
            assert abs(s.water_depth_cm-depth)<.001
            assert s.creek==bool(depth>0. and w.is_creek)
            assert 0.<=s.ground_wetness<=1. and abs(s.ground_wetness-env.wetness)<.01
            u.log(f"EMBODY_FOOTING t={t:.4f} along={along:.2f} side={int(s.left)} surface={s.physical_surface} "
                  f"creek={int(s.creek)} depth={depth:.3f} ground={s.ground_wetness:.3f} "
                  f"body={int(self.gear.water_contact)} boots={wet:.4f}")
            self.plants.append((along,depth,s.creek,s.left))
            if self.track and not self.early and s.creek and depth>.5 and along<0. and not self.gear.water_contact:
                self.early=(s.left,depth)
        if self.walking and along>=470.:
            self.input("-")
            self.walking = False
            self.stop = now
        if not self.walking and now-self.stop>.45:
            assert pawn.get_velocity().length()<1. and pawn.character_movement.is_moving_on_ground()
            assert self.peak>.25 and not self.gear.water_contact and self.outfit.hair_wetness<.05
            submerged = sum(creek for _,_,creek,_ in self.plants)
            assert submerged and any(d==0. and x<0. for x,d,_,_ in self.plants)
            assert any(d==0. and x>0. for x,d,_,_ in self.plants)
            assert len({s for _,_,_,s in self.plants})==2
            # The independent two-log comparison must additionally prove
            # a submerged sole response before the body enters the water.
            if self.lens:
                assert self.shots==4 and (not self.track or self.got_mark)
            u.log(f"EMBODY_BANK start_cm={self.bank:.2f}")
            finish(f"PASS pickup={int(self.on)} plants={len(self.plants)} creek={submerged} "
                   f"peak={self.peak:.4f} stop={along:.2f}")


def tick(dt):
    global trial
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player")
            return
        assert time.monotonic()<deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<2.:
            return
        pawn = gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        if trial is None:
            trial = Crossing(world,pawn)
        else:
            trial.tick(pawn)
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


token = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
