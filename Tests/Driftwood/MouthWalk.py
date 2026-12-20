"""Unattended Windward PIE under the existing Core lease. One start per body.
From the dry bank walk into the ford. At the mouth walk out onto the apron.
Stand, jump, land, turn and return. No surface, material, weather or pawn edits.
"""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args=set(u.SystemLibrary.get_command_line().split())
assert {"-unattended","-WaymarkTest","-CreekReview","-LegAudit","-WadeTest",
        "-Deterministic","-benchmark","-fps=60","-DriftwoodWalk"}<=args
assert not args.intersection({"-nullrhi","-game","-server"})
gs=u.GameplayStatics
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
deadline=time.monotonic()+120.
done=False
walk=None


def course(island):
    path=island.trace_creek_course()
    assert len(path)>3
    # Same fitted ford as the boot and stride route. Use the live bed,
    # never assume the terrain or mask from a different save.
    _,a,b=min((((a.x+b.x)**2+(a.y+b.y)**2,a,b)
               for a,b in zip(path,path[1:]) if b.z>=130.),key=lambda t:t[0])
    mid=(a+b)*.5
    d=b-a
    cross=u.Vector(-d.y,d.x,0.)/math.hypot(d.x,d.y)
    assert island.sample_environment(mid).water.is_creek
    bank=mid-cross*525.
    ground=island.sample_environment(bank)
    assert ground.valid and not ground.water.valid
    # Walk downstream from the fitted lip. Reject steep or deep shelves.
    tip=path[-1]
    h=tip-path[-4]
    out=u.Vector(h.x,h.y,0.)/math.hypot(h.x,h.y)
    start=tip-out*285.
    z=island.get_actor_location().z
    last=None
    options=[]
    for j in range(-285,916,25):
        p=tip+out*float(j)
        sample=island.sample_environment(p)
        if not sample.valid or sample.floor_z<z-95. or (last is not None and abs(last-sample.floor_z)>12.):
            break
        last=sample.floor_z
        if j<90:
            continue
        stages=[island.water_at(p,t) for t in (2.,3.,4.,5.,6.,7.)]
        depths=[s.surface_z-last for s in stages]
        if all(s.valid and not s.is_creek for s in stages) and min(depths)>6. and max(depths)<78.:
            options.append((abs(sum(depths)/len(depths)-26.),j,p))
    if not options:
        raise ValueError("No safe wet marine approach on this outlet")
    target=min(options,key=lambda v:v[:2])[2]
    return [("ford",bank,mid,cross),("mouth",start,target,out)]


class Walk:
    def __init__(self,world,pawn,now):
        self.world=world
        self.pawn=pawn
        self.pc=pawn.get_controller()
        self.island=gs.get_actor_of_class(world,u.Island)
        self.legs=course(self.island)
        w,h=self.pc.get_viewport_size()
        assert w>0 and h>0
        u.log(f"DRIFT_WALK begin active={int('-NoDriftwoodContact' not in args)} viewport={w}x{h} banks={int('-DriftwoodBanks' in args)}")
        self.banks=[]
        if "-DriftwoodBanks" in args:
            _,_,_,direction=self.legs[-1]
            centre=self.island.trace_creek_course()[-1]+direction*200.
            side=u.Vector(-direction.y,direction.x,0.)
            self.banks=[(sign,centre+side*(350.*sign),direction) for sign in (-1,1)]
        self.start_leg(now)

    def aim(self):
        self.pc.set_control_rotation(u.Rotator(roll=0.,yaw=self.yaw,pitch=-34.))

    def key(self,k,pressed):
        u.SystemLibrary.execute_console_command(self.world,"Input."+("+" if pressed else "-")+"key "+k,self.pc)

    def stage(self,name,now):
        self.at=now
        self.state=name
        p=self.pawn.get_actor_location()
        sample=self.island.sample_environment(p)
        wet=sample.water
        u.log(f"DRIFT_WALK site={self.site} stage={name} t={now:.4f} x={p.x:.2f} y={p.y:.2f} "
              f"z={p.z:.2f} wet={int(wet.valid)} creek={int(wet.is_creek)} "
              f"depth_cm={(wet.surface_z-sample.floor_z if wet.valid else 0.):.2f}")
        if "-CoastShots" in args and name in ("enter","stand","air","land","after","return"):
            u.SystemLibrary.execute_console_command(self.world,"Shot",self.pc)

    def start_leg(self,now):
        self.site,self.start,self.target,self.axis=self.legs.pop(0)
        floor=self.island.sample_environment(self.start)
        assert floor.valid
        self.yaw=math.degrees(math.atan2(self.axis.y,self.axis.x))
        self.pawn.character_movement.stop_movement_immediately()
        self.pawn.set_actor_location(u.Vector(self.start.x,self.start.y,floor.floor_z+117.),False,True)
        self.aim()
        self.stage("setup",now)

    def check_water(self,p):
        s=self.island.sample_environment(p)
        if not (s.valid and s.water.valid and s.water.is_creek==(self.site=="ford")
                and 4.<s.water.surface_z-s.floor_z<100.):
            raise ValueError("Missed wet target on "+self.site)

    def bank(self,now):
        # Optional post-route stands, on the two margins of the measured jet.
        # Require the actual standing patch. Do not manufacture runoff or a bed.
        if self.state!="bank":
            self.sign,self.target,self.axis=self.banks.pop(0)
            self.yaw=math.degrees(math.atan2(self.axis.y,self.axis.x))
            self.aim()
            patch=[self.island.sample_environment(self.target+u.Vector(x,y,0.))
                   for x,y in ((0.,0.),(35.,0.),(-35.,0.),(0.,35.),(0.,-35.))]
            if not all(p.valid and p.water.valid and 6.<p.water.surface_z-p.floor_z<78.
                       and abs(p.floor_z-patch[0].floor_z)<15. for p in patch):
                raise ValueError(f"No wet walkable shelf on bank {self.sign}")
            self.pawn.character_movement.stop_movement_immediately()
            pos=u.Vector(self.target.x,self.target.y,patch[0].floor_z+117.)
            self.pawn.set_actor_location(pos,False,True)
            self.at=now
            self.state="bank"
        elif now-self.at>1.45:
            p=self.pawn.get_actor_location()
            env=self.island.sample_environment(p)
            assert env.valid and env.water.valid and 4.<env.water.surface_z-env.floor_z<90.
            assert self.pawn.character_movement.is_moving_on_ground() and self.pawn.get_velocity().length()<3.
            assert math.hypot(p.x-self.target.x,p.y-self.target.y)<8.
            u.log(f"DRIFT_BANK side={self.sign} t={now:.4f} x={p.x*.01:.4f} y={p.y*.01:.4f} wetness={env.wetness:.5f}")
            if "-CoastShots" in args:
                u.SystemLibrary.execute_console_command(self.world,"Shot",self.pc)
            self.state="next_bank"
            return not self.banks
        return False

    def tick(self,now):
        self.aim()
        if self.state in ("bank","next_bank"):
            return self.bank(now)
        p=self.pawn.get_actor_location()
        d=p-self.target
        along=d.x*self.axis.x+d.y*self.axis.y
        elapsed=now-self.at
        grounded=self.pawn.character_movement.is_moving_on_ground()
        assert elapsed<5. and abs(d.x*self.axis.y-d.y*self.axis.x)<95.
        if self.state=="setup" and elapsed>.95:
            assert grounded
            self.key("W",True)
            self.stage("walk",now)
        elif self.state=="walk" and along>=-65.:
            assert self.pawn.get_velocity().length()>35.
            self.stage("enter",now)
        elif self.state=="enter" and along>=-24.:
            self.key("W",False)
            self.stage("stop",now)
        elif self.state=="stop" and elapsed>.55:
            assert grounded and self.pawn.get_velocity().length()<3. and abs(along)<85.
            self.check_water(p)
            self.stage("stand",now)
        elif self.state=="stand" and elapsed>1.2:
            self.check_water(p)
            self.key("SpaceBar",True)
            self.stage("jump",now)
        elif self.state=="jump" and elapsed>.12:
            self.key("SpaceBar",False)
            assert not grounded and self.pawn.get_velocity().z>0.
            self.stage("air",now)
        elif self.state=="air" and grounded:
            self.check_water(p)
            self.stage("land",now)
        elif self.state=="land" and elapsed>.17:
            self.stage("after",now)
        elif self.state=="after" and elapsed>.70:
            self.yaw+=180.
            self.aim()
            self.stage("turn",now)
        elif self.state=="turn" and elapsed>.45:
            self.key("W",True)
            self.stage("return",now)
        elif self.state=="return" and along<=-(self.target-self.start).length()+34.:
            self.key("W",False)
            self.stage("coast",now)
        elif self.state=="coast" and elapsed>.85:
            assert grounded and self.pawn.get_velocity().length()<3.
            if self.site=="ford":
                assert not self.island.sample_environment(p).water.valid
            self.stage("end",now)
            if self.legs:
                self.start_leg(now)
            elif self.banks:
                self.state="next_bank"
            else:
                return True
        return False


def finish(reason):
    global done,deadline
    done=True
    deadline=time.monotonic()+10.
    if walk:
        walk.key("W",False)
        walk.key("SpaceBar",False)
    u.log("DRIFT_WALK "+reason)
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global walk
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
        world=editor.get_game_world()
        if not world or gs.get_time_seconds(world)<2.:
            return
        pawn=gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        now=gs.get_time_seconds(world)
        if walk is None:
            walk=Walk(world,pawn,now)
        elif pawn!=walk.pawn:
            raise ValueError("Pawn replaced")
        elif walk.tick(now):
            finish("PASS route only")
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


if player_launched() or level.is_in_play_in_editor():
    raise RuntimeError("Requires separate admitted editor")
level.editor_request_begin_play()
token=u.register_slate_post_tick_callback(tick)
