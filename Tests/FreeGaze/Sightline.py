"""Bounded offscreen Windward test. Never submit sightline coordinates from Python."""
from pathlib import Path
import runpy
import unreal as u


def prepare(flags):
    assert {"-GazeFirTest","-WaymarkTest","-unattended","-RenderOffscreen","-GazeTrail","-FreeGaze"}<=flags
    assert not flags.intersection({"-GazeNeedles","-GazeHeight","-Embodiment","-ExplorerCourse"})
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    builder=runpy.run_path(str(root/"Tools/FreeGaze/FirSightline.py"))
    original=u.load_asset(builder["environment"]+"MI_NaniteNeedles")
    if "-GazeReadFir" in flags:
        assert "-GazeWriteFir" not in flags
        collection,instance=builder["load"]()
    else:
        collection,instance=builder["build"](original,save="-GazeWriteFir" in flags)
    return Sightline(collection,instance,original,"-GazeSightline" in flags)


class Sightline:
    def __init__(self,collection,instance,original,enabled):
        self.collection,self.instance,self.original=collection,instance,original
        self.enabled=enabled
        self.batch=None
        self.worst=0.
        self.samples=0
        self.photos=0

    def bind(self,world):
        assert u.GameplayStatics.get_player_controller(world,1) is None
        island=u.GameplayStatics.get_actor_of_class(world,u.Island)
        batches=island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
        self.batch,=[b for b in batches if b.get_editor_property("static_mesh")
                     and b.get_editor_property("static_mesh").get_name()=="SM_FirNanite"]
        self.live=self.batch.get_material(0)
        assert isinstance(self.live,u.MaterialInstanceDynamic)
        assert self.live.get_editor_property("parent")==self.original
        self.mid=self.batch.create_dynamic_material_instance(0,self.instance)
        assert self.mid and self.mid!=self.live and self.mid.get_editor_property("parent")==self.instance
        u.log(f"GAZE_SIGHT bound enabled={int(self.enabled)}")

    def update(self,world,pawn,frame):
        if not self.batch:
            self.bind(world)
        # The island retains its own dynamic instance for wind. This copy is
        # a fixture only, until Core selects the variant in SpruceOverride.
        self.mid.copy_parameter_overrides(self.live)
        camera=u.GameplayStatics.get_player_camera_manager(world,0)
        def read(name):
            return u.MaterialLibrary.get_vector_parameter_value(world,self.collection,name)
        origin=read("GazeOrigin")
        self.amount=origin.a
        assert 0.<=self.amount<=1.
        if frame<0:
            return
        if not self.enabled:
            assert self.amount==0.
        if frame<720:
            assert self.amount==float(self.enabled), (frame,self.amount)
        if self.amount:
            subject=read("GazeSubject")
            eye=u.Vector(origin.r,origin.g,origin.b)
            torso=u.Vector(subject.r,subject.g,subject.b)
            error=(eye-camera.get_camera_location()).length()
            offset=torso-pawn.get_actor_location()-u.Vector(0.,0.,48.)
            self.worst=max(self.worst,error,offset.length())
            assert self.worst<.02, (frame,eye,offset,error)
            self.samples+=1
        if frame in (0,340,415,484,505,636,682,719,1259):
            u.log(f"GAZE_SIGHT sample={frame} amount={self.amount:.4f} maxError={self.worst:.6f}")

    def gates(self,world,pawn,i):
        # After the moving route, hold the same steep sightline while
        # switching perspective, entering clean view, raising and releasing.
        pc=pawn.get_controller()
        def cmd(text):
            u.SystemLibrary.execute_console_command(world,text,pc)
        fov=u.GameplayStatics.get_player_camera_manager(world,0).get_fov_angle()
        if i in (0,42):
            pc.toggle_view()
        if i in (84,96):
            pc.toggle_clean_view()
        if i==110:
            cmd("FreeGaze.Check acquire")
        if i==155:
            cmd("FreeGaze.Check release")
        if i==200:
            cmd("Input.+key O")
        if i==203:
            cmd("Input.-key O")
        if i in (0,38,81,92,106,150,195,215):
            expected=0. if i in (38,92,150) else 1.
            u.log(f"GAZE_SIGHT gate={i} amount={self.amount:.3f} fov={fov:.3f}")
            assert self.amount==expected and abs(fov-(36. if i==150 else 90.))<.1
        if 200<i<210 and self.amount==0.:
            self.photos+=1
        if i==215:
            assert self.photos==1,self.photos
            return True
        return False

    def restore(self):
        if self.batch and hasattr(self,"live"):
            self.batch.set_material(0,self.live)
            assert self.batch.get_material(0)==self.live
        u.log(f"GAZE_SIGHT restored active={self.samples} maxError={self.worst:.6f}")
