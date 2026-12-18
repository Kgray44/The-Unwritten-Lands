"""Repeatable fixed-lens observation of the stock Windward ford in PIE."""
import math
import unreal as u


def projection(camera,pc):
    """Sample the committed UE projection in a yaw/pitch basis once per shot."""
    eye=camera.get_camera_location()
    r=camera.get_camera_rotation()
    p,a=map(math.radians,(r.pitch,r.yaw))
    cp,sp,ca,sa=math.cos(p),math.sin(p),math.cos(a),math.sin(a)
    axis=u.Vector(cp*ca,cp*sa,sp)
    right=u.Vector(-sa,ca,0.)
    up=u.Vector(-sp*ca,-sp*sa,cp)
    width,height=pc.get_viewport_size()
    assert width>0 and height>0

    def screen(d,x,y):
        hit=u.GameplayStatics.project_world_to_screen(pc,eye+axis*d+right*x+up*y,False)
        assert hit is not None
        return hit.x,hit.y

    cx,cy=screen(200.,0.,0.)
    rx,ry=screen(200.,20.,0.)
    ux,uy=screen(200.,0.,20.)
    rx,ry,ux,uy=[10.*v for v in (rx-cx,ry-cy,ux-cx,uy-cy)]
    # A fourth point behind the calibration plane also checks perspective.
    measured=screen(400.,-32.,24.)
    assert math.dist(measured,(cx-.08*rx+.06*ux,cy-.08*ry+.06*uy))<.1
    return (f" width={width} height={height} cx={cx:.5f} cy={cy:.5f}"
            f" rx={rx:.5f} ry={ry:.5f} ux={ux:.5f} uy={uy:.5f}")


class FoamCost:
    """Unconstrained time, one fixed lens per run. No per-frame diagnostics."""
    def __init__(self,island,pawn,mid,along,yaw,now):
        self.start=now
        self.stage=0
        self.island=island
        outlet="-MeasureOutlet" in u.SystemLibrary.get_command_line()
        foot=mid-along*12.
        pawn.character_movement.stop_movement_immediately()
        pawn.set_actor_location_and_rotation(
            u.Vector(foot.x,foot.y,island.sample_environment(foot).floor_z+117.),
            u.Rotator(roll=0.,pitch=0.,yaw=yaw),False,True)
        aim=island.trace_creek_course()[-1] if outlet else foot
        eye=aim+(u.Vector(-250.,-115.,295.) if outlet else u.Vector(115.,-23.,66.))
        self.lens=pawn.get_component_by_class(u.CameraComponent)
        self.lens.set_absolute(True,True,False)
        self.lens.set_world_location_and_rotation(eye,u.MathLibrary.find_look_at_rotation(eye,aim),False,True)
        self.eye=eye
        self.meter=u.GameplayStatics.get_player_camera_manager(pawn.get_world(),0)
        assert island.set_rain_intensity(.85)
        u.log(f"GENESIS_FOAM_COST outlet={int(outlet)} eye={eye}")

    def tick(self,now,send):
        elapsed=now-self.start
        if self.stage==0 and elapsed>=4.:
            assert (self.meter.get_camera_location()-self.eye).length()<1.
            send("CsvProfile START")
            self.stage=1
        elif self.stage==1 and elapsed>=14.:
            send("CsvProfile STOP")
            assert (self.meter.get_camera_location()-self.eye).length()<1.
            assert self.island.ground_wetness(now)>.2
            self.stage=2
        return self.stage==2 and elapsed>=16.


class ContactSurvey:
    def __init__(self,world,island,pawn,stream,mid,along,yaw,now):
        self.world,self.island,self.pawn,self.stream=world,island,pawn,stream
        self.start=now
        args=u.SystemLibrary.get_command_line()
        self.listen=None
        self.pan="-SurveyPan" in args
        if self.pan:
            assert "-ListenSurvey" in args and "-FleckShower" not in args
            self.pan_name=None
        self.mute=None
        if "-SurveyGain" in args:
            assert "-ListenSurvey" in args and "-CoastAudio" in args
            initial=island.get_editor_property("ambience")
            assert initial>0.
            self.mute=iter(((5.,0.),(8.,initial)))
            self.gain=next(self.mute)
        trial=[v for name,v in (("-SurveyFilm12",.12),("-SurveyFilm22",.22)) if name in args]
        self.film=trial[0] if trial else None
        if trial:
            assert len(trial)==1 and "-RenderOffscreen" in args and "-StreamFoamAudit" in args
            assert isinstance(stream,u.MaterialInstanceDynamic)
            assert abs(stream.get_scalar_parameter_value("ClearFilmDiffuse")-.035)<.0001
            stream.set_scalar_parameter_value("ClearFilmDiffuse",self.film)
            u.log(f"GENESIS_FILM trial={self.film}")
        if "-ListenSurvey" in args:
            # Capture only the engine's own mix in an isolated non-realtime session.
            from uuid import uuid4
            assert "-DeterministicAudio" in args and "-RenderOffscreen" in args
            self.listen="Ford"+uuid4().hex
            assert "-benchmark" not in args  # disables the entire audio device in 5.9
            u.AudioMixerLibrary.start_recording_output(world,14.)
            u.log("GENESIS_CREEK_MIX begin "+self.listen)
        self.columns="-HullSurvey" in args
        self.foam="-StreamFoamAudit" in args
        self.project="-FleckProjection" in args
        self.control="-StreamFoamControl" in args
        self.legs_hidden="-HideLegFoam" in args
        self.wake_partial="-SurveyWakePartial" in args
        self.wake_trial="-SurveyWakeGainOff" in args or self.wake_partial
        self.side_gain=.3125 if self.wake_partial else 0.
        self.volume_trial="-SurveyScatterOff" in args
        channels=[pin for flag,pin in (("-SurveySpecularOff","WaterSpecular"),("-SurveyBedOff","SeabedLight"))
                  if flag in args]
        assert len(channels)+int(self.volume_trial)<=1
        self.channel=next(iter(channels),None)
        if self.volume_trial or self.channel:
            assert self.foam and not (self.control or self.legs_hidden or self.wake_trial)
            assert "-RenderOffscreen" in args and "-FleckShower" not in args and "-SurveyFlatLimb" not in args
            assert isinstance(stream,u.MaterialInstanceDynamic)
        if self.wake_trial:
            assert not (self.wake_partial and "-SurveyWakeGainOff" in args)
            assert self.foam and not self.control and not self.legs_hidden
            assert "-FleckShower" not in args
        if self.legs_hidden:
            assert self.foam and not self.control
        self.weather=iter(())
        self.shower="-FleckShower" in args
        if self.shower:
            assert self.foam and not self.control and "-CheckFleckWater" in args
            # Each of the first two ramps is interrupted before its 3 s end.
            # Keep the pawn in the ford while the inspection lens visits the outlet.
            self.weather=iter([(12.,1.),(13.5,.12),(14.5,.88),(19.,"mouth"),
                               (21.,0.),(22.25,1.),(24.5,0.),(26.,"ford")])
        self.change=next(self.weather,None)
        if self.control:
            assert self.foam
            island.set_editor_property("stream_foam",0.)
        # The natural U-turn by the boots occurs at 18.37 to 18.60 world
        # seconds. Sample the existing fixed camera without moving the viewer.
        bend=[]
        if "-RibbonFilm" in args:
            assert self.project and self.foam and not (self.pan or self.shower or self.control or self.legs_hidden)
            assert "-RenderOffscreen" in args and "-FleckTurn" in args and "-fps=60" in args
            bend=[((948+2*i-.25)/60.,"bend") for i in range(36)]
        self.events=iter([(1.7,"rock"),(2.1,"rock"),(2.5,"rock"),
                          (2.9,"ford"),(4.8,"idle"),(5.05,"idle"),(5.3,"idle"),
                          (6.,"+W"),(6.1,"+D"),(6.23,"turn"),(6.28,"-D"),(6.43,"-W"),
                          (7.5,"reset"),(9.,"low"),(10.,"side"),(10.25,"side"),(10.5,"side"),
                          (11.,"high"),*bend,(60.1,"idle"),(60.35,"idle"),(60.6,"idle"),
                          (61.3,"+W"),(61.4,"+D"),(61.53,"turn"),(61.58,"-D"),(61.73,"-W"),
                          (62.5,"bank"),(63.5,"dry")])
        self.event=next(self.events)
        self.lens=pawn.get_component_by_class(u.CameraComponent)
        self.lens.set_absolute(True,True,False)
        self.heading=u.Rotator(roll=0.,pitch=0.,yaw=yaw)
        self.anchor=mid-along*12.
        self.bank=mid+u.Vector(-along.y,along.x,0.)*460.
        self.phase_checks=0
        self.audit="-SurveyBaseline" not in u.SystemLibrary.get_command_line()
        self.previous=None
        self.maximum=0.
        self.stand(self.bank)
        # Reference wet lip from the rock placement audit on the v5 map.
        lip=u.Vector(50.,-1875.,0.)
        water=island.water_at(lip,now)
        assert water.valid and water.is_creek
        lip.z=water.surface_z
        self.look(lip+u.Vector(36.,0.,0.),u.Vector(-200.,-80.,191.))

    def look(self,aim,offset):
        self.eye=aim+offset
        self.lens.set_world_location_and_rotation(self.eye,u.MathLibrary.find_look_at_rotation(self.eye,aim),False,True)

    def stand(self,p):
        self.pawn.character_movement.stop_movement_immediately()
        self.pawn.set_actor_location_and_rotation(
            u.Vector(p.x,p.y,self.island.sample_environment(p).floor_z+117.),self.heading,False,True)
        self.pawn.get_controller().set_control_rotation(self.heading)

    def tick(self,now,send):
        elapsed=now-self.start
        if self.mute and elapsed>=self.gain[0]:
            self.island.set_editor_property("ambience",self.gain[1])
            u.log(f"GENESIS_MIX_GAIN t={now:.5f} value={self.gain[1]:.4f}")
            self.gain=next(self.mute,None)
            if not self.gain:
                self.mute=None
        if self.film and elapsed<11.2:
            assert abs(self.stream.get_scalar_parameter_value("ClearFilmDiffuse")-self.film)<.0001
        if self.listen and elapsed>=13.:
            u.AudioMixerLibrary.stop_recording_output(
                self.world,u.AudioRecordingExportType.WAV_FILE,self.listen,"")
            u.log("GENESIS_CREEK_MIX end "+self.listen)
            self.listen=None
        if self.pan and elapsed>=16.:
            # Hold the listener on the dry bank, clear of the near omni blend.
            # Only rotate it. The same channel should cross from right to left.
            if not self.pan_name:
                from uuid import uuid4
                self.pan_name="Pan"+uuid4().hex
                self.return_eye=self.eye
                self.pan_eye=u.Vector(self.bank.x,self.bank.y,self.island.sample_environment(self.bank).floor_z+165.)
                target=u.Vector(self.anchor.x,self.anchor.y,self.island.water_at(self.anchor,now).surface_z)
                self.pan_base=u.MathLibrary.find_look_at_rotation(self.pan_eye,target)
                u.AudioMixerLibrary.start_recording_output(self.world,11.)
                u.log("GENESIS_BANK_PAN begin "+self.pan_name)
            t=elapsed-16.
            yaw=self.pan_base.yaw-90.+180.*min(1.,max(0.,(t-2.)/6.))
            self.lens.set_world_location_and_rotation(self.pan_eye,
                u.Rotator(roll=0.,pitch=self.pan_base.pitch,yaw=yaw),False,True)
            if t>=10.:
                u.AudioMixerLibrary.stop_recording_output(
                    self.world,u.AudioRecordingExportType.WAV_FILE,self.pan_name,"")
                u.log("GENESIS_BANK_PAN end "+self.pan_name)
                self.pan=False
                self.look(self.return_eye-u.Vector(75.,-69.,223.),u.Vector(75.,-69.,223.))
        if self.change and elapsed>=self.change[0]:
            _,target=self.change
            if target=="mouth":
                mouth=self.island.trace_creek_course()[-1]
                self.look(mouth,u.Vector(-250.,-115.,295.))
            elif target=="ford":
                aim=u.Vector(self.anchor.x,self.anchor.y,self.island.water_at(self.anchor,now).surface_z)
                self.look(aim,u.Vector(75.,-69.,223.))
            else:
                assert self.island.set_rain_intensity(target)
            u.log(f"GENESIS_FLECK_WEATHER t={now:.5f} target={target} wet={self.island.ground_wetness(now):.6f}")
            self.change=next(self.weather,None)
        count=int(self.stream.get_scalar_parameter_value("LegCount"))
        assert 0<=count<=2
        if self.shower:
            if 19.25<elapsed<25.95:
                assert count==0, "Remote lens should cull off-camera foot contacts"
            if 26.25<elapsed<60.:
                assert count==2, "Both feet should recover on return to the ford"
        if self.audit and count==2:
            pair=self.stream.get_vector_parameter_value("LegPhase0")
            if self.previous:
                stamp,a,b=self.previous
                jump=max(abs(math.remainder(x-y,200.*math.pi)) for x,y in ((pair.r,a),(pair.g,b)))
                assert jump<=10.1*(now-stamp)+.0005,(jump,now-stamp)
                self.maximum=max(self.maximum,jump)
                self.phase_checks+=1
            self.previous=(now,pair.r,pair.g)
        else:
            self.previous=None
        due,action=self.event
        if elapsed<due:
            return False
        assert elapsed-due<.065
        u.log(f"GENESIS_FORD {action} t={elapsed:.4f} legs={count} speed={self.pawn.get_velocity().length():.2f}")
        if self.columns and action in ("idle","dry"):
            send("Genesis.Columns "+action)
        if action in ("ford","reset"):
            self.previous=None
            self.stand(self.anchor)
            aim=u.Vector(self.anchor.x,self.anchor.y,self.island.water_at(self.anchor,now).surface_z)
            self.look(aim,u.Vector(75.,-69.,223.))
        elif action in ("low","high"):
            if self.channel:
                # Test only the river MID, across the three matched side views.
                # Read back the value on entry and before restoring it so an
                # external parameter writer cannot silently mask this control.
                before=self.stream.get_scalar_parameter_value(self.channel)
                if action=="low":
                    assert math.isfinite(before) and before>0.
                    self.original_channel=before
                    value=0.
                else:
                    assert before==0.
                    value=self.original_channel
                self.stream.set_scalar_parameter_value(self.channel,value)
                assert self.stream.get_scalar_parameter_value(self.channel)==value
                u.log(f"GENESIS_FORD_CHANNEL {action} pin={self.channel} initial={self.original_channel} value={value}")
            if self.volume_trial:
                # PIE only. Isolate in-scattered light at the same extinction.
                # Preserve direct lighting on the boot, reflections and wake shape.
                keys=("ScatterPerCm","AbsorbPerCm")
                if action=="low":
                    self.volume=[self.stream.get_vector_parameter_value(k) for k in keys]
                    assert all(getattr(v,c)>0 for v in self.volume for c in "rgb")
                scatter,absorb=self.volume
                total=[getattr(scatter,c)+getattr(absorb,c) for c in "rgb"]
                values=(u.LinearColor(0.,0.,0.,scatter.a),u.LinearColor(*total,absorb.a)) if action=="low" else self.volume
                for key,value in zip(keys,values):
                    self.stream.set_vector_parameter_value(key,value)
                    actual=self.stream.get_vector_parameter_value(key)
                    assert all(abs(getattr(actual,c)-getattr(value,c))<1.e-8 for c in "rgba")
                u.log(f"GENESIS_FORD_VOLUME {action} scatter={int(action=='high')} extinction={total}")
            if self.wake_trial:
                # PIE instance only. Limit this to the three stationary side shots.
                # Keep the current, displaced normals and individual flecks running.
                if action=="low":
                    self.wake_gain=self.stream.get_scalar_parameter_value("WakeGain")
                    assert self.wake_gain>0.
                value=self.side_gain if action=="low" else self.wake_gain
                self.stream.set_scalar_parameter_value("WakeGain",value)
                assert self.stream.get_scalar_parameter_value("WakeGain")==value
                u.log(f"GENESIS_WAKE_TRIAL {action} gain={value:.6f}")
            aim=u.Vector(self.anchor.x,self.anchor.y,self.island.water_at(self.anchor,now).surface_z)
            self.look(aim,u.Vector(115.,-23.,66.) if action=="low" else u.Vector(75.,-69.,223.))
        elif action=="bank":
            self.stand(self.bank)
        elif action=="dry":
            assert not count and not self.island.water_at(self.pawn.get_actor_location(),now).valid
            if self.audit:
                assert self.phase_checks>3000 and self.maximum>.01
                u.log(f"GENESIS_FORD continuous={self.phase_checks} peak_rad={self.maximum:.6f}")
            return True
        elif action[0] in "+-":
            send("Input."+action[0]+"key "+action[1])
        else:
            camera=u.GameplayStatics.get_player_camera_manager(self.world,0)
            assert (camera.get_camera_location()-self.eye).length()<1.
            if self.foam:
                r=camera.get_camera_rotation()
                eye=camera.get_camera_location() if self.project else self.eye
                matrix=projection(camera,self.pawn.get_controller()) if self.project else ""
                u.log(f"GENESIS_FOAM_VIEW {action} t={now:.5f} x={eye.x:.4f} y={eye.y:.4f} "
                      f"z={eye.z:.4f} pitch={r.pitch:.5f} yaw={r.yaw:.5f} fov={camera.get_fov_angle():.4f} "
                      f"control={int(self.control)} hidden={int(self.legs_hidden)}{matrix}")
            if action in ("idle","side","bend"):
                assert count==2 and self.pawn.get_velocity().length()<1.
                if self.wake_trial and action=="side":
                    assert self.stream.get_scalar_parameter_value("WakeGain")==self.side_gain
            elif action=="turn":
                assert self.pawn.get_velocity().length()>60.
            send("Shot")
        if self.control and due==11.:
            u.log("GENESIS_FOAM_CONTROL PASS")
            return True
        if self.legs_hidden and due==11.:
            u.log("GENESIS_LEG_CONTROL PASS")
            return True
        self.event=next(self.events)
        return False
