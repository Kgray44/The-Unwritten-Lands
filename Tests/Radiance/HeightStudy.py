"""Isolated Development Editor tree proportions. Never open an existing player profile."""
from pathlib import Path
import argparse
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'Tools'))
import Package
import UnrealLease

ENTER = ("205:Genesis.BookRoute Down,215:Genesis.BookRoute Down,250:Genesis.BookRoute Enter,"
         "252:Genesis.BookRoute Down,254:Genesis.BookRoute Down,256:Genesis.BookRoute Down,"
         "259:Genesis.BookRoute Down,262:Genesis.BookRoute Down,264:Genesis.BookRoute Down,"
         "265:Genesis.BookRoute Down,410:Genesis.BookRoute Enter,528:Genesis.BookRoute Enter,")


def compare(key, arm, clear=False, walk=False, bare=False, shade=None, shelter=False, rays=None, film=False, bounce=None, samples=1, distance=400, steps=False, probe=False, method=0, variance=False, inspect=False, journey=False, climate=False, sweep=False, meter=False):
    if not re.fullmatch("Height[A-Za-z0-9]+", key) or (walk and bare):
        raise ValueError(key)
    folder = Package.ROOT / "Tests" / ("BookRoute-" + key)
    log = Package.LOG / (key + ".log")
    if folder.exists() or log.exists():
        raise FileExistsError(key)
    cmd = [Package.UE / "Engine/Binaries/Win64/UnrealEditor.exe", Path("UnwrittenLands.uproject").resolve(),
           "/Game/UnwrittenLands/Worlds/Maps/L_Windward", "-game", "-unattended", "-RenderOffscreen", "-NoSplash",
           "-NoSound", "-WaymarkTest", "-BookRoute", "-CoveMenuReview", "-NoLiveCoding", "-NoP4", "-NoAutoRecompile",
           "-Windowed", "-ForceRes", "-ResX=1600", "-ResY=900", "-NoIni", "-SaveToUserDir",
           "-UserDir="+folder.as_posix(), "-abslog="+log.as_posix(), "-Deterministic", "-fps=24",
           "-HeightStudy", "-AgeArm="+str(arm), "-seconds=78",
           "-ExecCmds=DisableAllScreenMessages,r.DynamicRes.OperationMode 0,r.SecondaryScreenPercentage.GameViewport 100,r.ScreenPercentage 100,CsvProfile FRAMES=1824"]
    if samples not in (1,2):
        raise ValueError("Four sun samples hung the test GPU")
    if rays==6:
        raise ValueError("Diffuse hit lighting caused a device hang on this adapter")
    if rays is not None:
        if not shelter or shade != 3:
            raise ValueError("Keep the same sheltered route for tracing comparisons")
        # Zero exercises the normal first-launch decision without a ray override.
        cmd.extend(["-Rays="+str(rays) if rays else "-HighwoodOne", "-RadianceOutput"])
    if meter:
        cmd.append("-ForestControl")
    if bounce is not None:
        if rays not in (3,4,5,6,7):
            raise ValueError("Requires hardware Lumen")
        cmd.append("-ShelterBounce="+str(bounce))
    if rays and rays >= 3:
        cmd.extend(["-ShelterDistance="+str(distance), "-ShelterSamples="+str(samples)])
    if method:
        if bounce not in (17,18,19) or rays not in (3,4,5,6,7):
            raise ValueError("Shadow diagnostics require the adaptive eye")
        cmd.append("-ShelterMethod="+str(method))
    if clear:
        cmd.append("-ClearDayShoulder")
    if shade is not None:
        if arm != 5 or walk or bare or not clear:
            raise ValueError("Shade requires unchanged clear Highwood")
        cmd.append("-ShadeMode="+str(shade))
    if shelter:
        if shade is None:
            raise ValueError("Choose an exposure arm")
        cmd=[("-seconds=123" if arg.startswith("-seconds=") else arg.replace("FRAMES=1824","FRAMES=2880")) for arg in map(str,cmd)]
        route=("875:Input.+key V,876:Input.-key V,884:Genesis.BookRoute LiftAim0_180,950:Shot,"
               "951:Input.+key W,973:Shot,997:Shot,1021:Shot,1050:Shot,1080:Input.-key W,"
               "1086:Shot,1110:Shot,1158:Shot,1230:Shot,1240:Genesis.BookRoute LiftAim0_-48,1340:Shot,"
               "1350:Genesis.BookRoute LiftAim0_132,1450:Shot,1460:Input.+key V,1461:Input.-key V,1492:Shot,"
               "1496:Input.+key V,1497:Input.-key V,1520:Genesis.BookRoute LiftAim0_0,1580:Shot,"
               "1586:Input.+key W,1620:Shot,1650:Shot,1680:Shot,1715:Input.-key W,1730:Shot,1820:Shot,"
               "1830:Genesis.BookRoute LiftAim0_-48,1920:Shot,1930:Genesis.BookRoute LiftAim0_132,2020:Shot,"
               "2030:Input.+key T,2031:Input.-key T,2280:Shot,2290:Genesis.BookRoute LiftAim0_180,2370:Shot,"
               "2376:Input.+key W,2440:Shot,2505:Input.-key W,2512:Shot,2640:Shot,"
               "2650:Genesis.BookRoute LiftAim0_-23,2740:Shot,2750:Genesis.BookRoute LiftAim0_157,2840:Shot")
        # Stationary fixed-EV diagnostic. Never change geometry or a saved player setting.
        if shade == 4:
            route=route.split("1240:")[0]+(
                "1240:r.Fog 0,1320:Shot,1330:r.Fog 1,1420:Shot,"
                "1430:ShowFlag.DynamicShadows 0,1510:Shot,1520:ShowFlag.DynamicShadows 1,"
                "1610:ShowFlag.SkyLighting 0,1690:Shot,1700:ShowFlag.SkyLighting 1,"
                "1790:Shot,1800:Genesis.BookRoute LiftAim32_180,1890:Shot,"
                "1900:ShowFlag.VisualizeMeshDistanceFields 1,1960:Shot,1970:ShowFlag.VisualizeMeshDistanceFields 0,"
                "1980:ShowFlag.VisualizeGlobalDistanceField 1,2040:Shot,2050:ShowFlag.VisualizeGlobalDistanceField 0,"
                "2070:r.Lumen.Visualize 3,2150:Shot,2160:r.Lumen.Visualize 5,2240:Shot,2250:r.Lumen.Visualize 0,"
                "2300:r.ForceLOD 0,2390:Shot,2400:r.ForceLOD 1,2490:Shot,"
                "2500:r.ForceLOD 2,2590:Shot,2600:r.ForceLOD 3,2690:Shot,2700:r.ForceLOD -1,2820:Shot")
        cmd.extend(["-TetherReview","-RadianceReview","-RadianceClarity","-RadianceField","-FreeGaze",
                    "-FieldCamera","-csvGpuStats","-csvCategories=GPUMem","-LogCmds=LogCharacterMovement VeryVerbose"])
    elif walk:
        route = ("940:Shot,951:Input.+key W,977:Shot,1002:Input.+key V,1003:Input.-key V,1027:Shot,1070:Shot,"
                 "1112:Shot,1160:Shot,1218:Input.-key W,1240:Shot,1245:Input.+key C,1246:Input.-key C,1262:Shot,"
                 "1274:Input.+key SpaceBar,1275:Input.-key SpaceBar,1292:Shot,1302:Input.+key V,1303:Input.-key V,"
                 "1314:Input.+key C,1315:Input.-key C,1324:Input.+key W,1327:Input.+key LeftShift,1340:Shot,"
                 "1351:Input.+key SpaceBar,1354:Input.-key SpaceBar,1361:Shot,1388:Input.-key LeftShift,"
                 "1390:Input.-key W,1405:Shot,1415:Input.+key T,1416:Input.-key T,1455:Shot,1545:Shot,1660:Shot,"
                 "1780:Shot")
        cmd.extend(["-LogCmds=LogCharacterMovement VeryVerbose","-csvGpuStats","-csvCategories=GPUMem"])
    else:
        cmd.extend(("-FreeGaze -FieldCamera -VerdantRoam -LivingWilds -NoRestoreOpenAssets -RadianceReview "
                    "-RadianceClarity -RadianceField -ZephyrAudit -ZephyrSight -CanopyDepth -CanopySight "
                    "-CanopyDepthFrames=1129+1257+1371+1501+1615 -LivingCanopyRegions -ZephyrOff -DeepwoodWalk "
                    "-WoodlandSample -WoodlandWalkShots -LivingCanopyWalk -O11CanopyAudit -NoCanopyAir "
                    "-RadianceCrystal -CanopyWind").split())
        if bare:
            cmd.append("-CanopyHidden")
        route = "1002:Input.+key V,1003:Input.-key V,1090:Genesis.BookRoute V15CanopyBend"
    if rays is not None:
        # Separate settled frame, outside the three movement samples. UE 5.9
        # reports the named GPU events to the log even in an offscreen run.
        route=route.replace("1230:Shot", "1170:r.ProfileGPU.ThresholdPercent 0,1171:r.ProfileGPU.ShowLeafEvents 1,1186:ProfileGPU,1230:Shot")
    if film:
        if not shelter or shade != 3 or steps or probe:
            raise ValueError("Film requires the full shelter route")
        route = "875:Input.+key V,876:Input.-key V,884:Genesis.BookRoute LiftAim0_180,"
        route += ",".join(f"{f}:" + ("Input.+key W," + str(f) + ":" if f == 951 else
                                    "Input.-key W," + str(f) + ":" if f == 1080 else "") + "Shot"
                          for f in range(928, 1192))
        cmd = [arg.replace("-seconds=123", "-seconds=52").replace("FRAMES=2880", "FRAMES=1220")
               for arg in cmd]
    if journey or climate or sweep:
        if sum((journey,climate,sweep,inspect,film,probe,steps,variance))!=1 or method or not shelter or rays!=3 or shade!=3:
            raise ValueError("One dedicated Highwood exposure walk required")
        route=route.split("1170:")[0]
        if climate:
            cmd.append("-ForestClimate")
            # Exercise actual field optics during adaptation, then return to a
            # walking camera before switching the standard climate profiles.
            route+=("1230:Shot,1240:Input.+key B,1241:Input.-key B,1280:Input.+key RightMouseButton,"
                    "1282:Input.-key RightMouseButton,1340:Shot,1350:Input.+key RightMouseButton,"
                    "1352:Input.-key RightMouseButton,1385:Input.+key B,1386:Input.-key B,1480:Shot,")
            cmd=[arg.replace("-seconds=123","-seconds=190").replace("FRAMES=2880","FRAMES=4460") for arg in cmd]
            # Standard island transitions and four editor climates, sampled midway and after 12 s.
            for i,face in enumerate((0,5,6,7,2,3,1,8,4)):
                t=1490+i*326
                route+=f"{t}:Genesis.BookRoute ForestFace{face},{t+120}:Shot,{t+298}:Shot,"
            route=route.rstrip(",")
        elif sweep:
            # Suffixes are camera directions, independent from the response.
            route+="1440:Shot,"
            for i,(pitch,yaw) in enumerate(((-35,180),(-16,132),(0,132),(0,95),(-20,225),(0,270),(80,180),(0,0))):
                t=1450+i*173
                route+=f"{t}:Genesis.BookRoute LiftAim{pitch}_{yaw},{t+166}:Shot,"
            route=route.rstrip(",")
        else:
            # A continuous 36 s entry, extended hold, turns, retreat and run.
            events={951:"Input.+key W",1080:"Input.-key W",1578:"Input.+key S",
                    1707:"Input.-key S",1714:"Input.+key LeftShift",1715:"Input.+key W",
                    1780:"Input.-key W",1781:"Input.-key LeftShift"}
            for start,end,a,b in [(1446,1480,180,312),(1510,1550,312,180)]:
                for t in range(start,end+1):
                    u=(t-start)/(end-start)
                    events[t]=f"Genesis.BookRoute LiftAim0_{a+(b-a)*u*u*(3-2*u):.3f}"
            route=route.split("950:Shot")[0]+",".join(
                command for t in range(928,1792)
                for command in ([f"{t}:{events[t]}"] if t in events else [])+[f"{t}:Shot"])
            cmd=[arg.replace("-seconds=123","-seconds=77").replace("FRAMES=2880","FRAMES=1820") for arg in cmd]
    if method==6:
        route=route.split("1240:")[0]+",".join(f"{1350+120*i}:Shot" for i in range(13))
    if variance:
        if rays!=4 or film or steps or probe or method:
            raise ValueError("Use combined hardware lighting for shadow samples")
        # Stationary view of sunlit, wind-driven foliage, after a warmup.
        route=route.split("1350:")[0]+",".join(f"{f}:Shot" for f in range(1350,1374))
        cmd=[arg.replace("-seconds=123","-seconds=62").replace("FRAMES=2880","FRAMES=1430") for arg in cmd]
    if inspect:
        if rays!=3 or film or steps or probe or method:
            raise ValueError("Original sun with hardware GI required")
        # Move to third person to keep the hidden first-person head out of
        # the cache visualization. Change one diagnostic at a time.
        route=route.split("1240:")[0]+"1240:Input.+key V,1241:Input.-key V,1300:Shot,"
        sequence=["r.Lumen.Visualize "+str(i) for i in (3,5,8,12,13,6,0)]
        sequence+=["r.Lumen.ScreenProbeGather.TwoSidedFoliageBackfaceDiffuse 0",
                   "r.Lumen.ScreenProbeGather.TwoSidedFoliageBackfaceDiffuse 1",
                   "r.Lumen.HardwareRayTracing.SkipTwoSidedHitDistance 5",
                   "r.Lumen.HardwareRayTracing.SkipTwoSidedHitDistance 1"]
        route+=",".join(f"{1310+i*114}:{t},{1415+i*114}:Shot" for i,t in enumerate(sequence))
    if steps or probe:
        if rays != 3 or not shelter or steps and probe:
            raise ValueError("Select one stationary hardware GI test")
    if steps:
        cmd.append("-ShelterSteps")
        route=route.split("1240:")[0]+",".join(f"{1323+90*i}:Shot" for i in range(17))
    if probe:
        cmd.extend(["-RadianceLightStart=1080","-RadianceLightCount=460"])
        route=route.split("1240:")[0]
        toggles=["r.Lumen.ScreenProbeGather.ScreenTraces 0","r.Lumen.ScreenProbeGather.ScreenTraces 1",
                 "r.Lumen.ScreenProbeGather.ShortRangeAO 0","r.Lumen.ScreenProbeGather.ShortRangeAO 1",
                 "r.Lumen.Visualize 3","r.Lumen.Visualize 5","r.Lumen.Visualize 8","r.Lumen.Visualize 12",
                 "r.Lumen.Visualize 13","r.Lumen.Visualize 6","r.Lumen.Visualize 0",
                 "r.RayTracing.Geometry.InstancedStaticMeshes 0","r.RayTracing.Geometry.InstancedStaticMeshes 1",
                 "r.Lumen.HardwareRayTracing 0","r.Lumen.HardwareRayTracing 1",
                 "ShowFlag.SkyLighting 0","ShowFlag.SkyLighting 1","ShowFlag.Tonemapper 0","ShowFlag.Tonemapper 1"]
        route+=",".join(f"{1240+82*i}:{t},{1316+82*i}:Shot" for i,t in enumerate(toggles))
    cmd.append("-csvExecCmds="+ENTER+route)
    rc = UnrealLease.run("core", key, 64 << 30, 12 << 30, list(map(str, cmd)), wait=150)
    if rc:
        raise SystemExit(rc)
    data = log.read_text(errors="replace")
    if ("LogExit: Exiting" not in data or re.search(r"Ensure condition failed|Fatal error|: Error:", data)
            or (arm==5 and "HIGHWOOD_READY revision=1" not in data)
            or "WOODLAND_SEATS total=8922 missing=0" not in data
            or data.count("AGE_ROW arm="+str(arm)+" ")!=8922 or "mesh=SM_Palmate_Vault " not in data
            or len(list((folder/"Saved/Screenshots").rglob("ScreenShot*.png")))!=(route.count(":Shot") if shelter else 16 if walk else 25)):
        raise RuntimeError("Incomplete height comparison "+key)
    print("Closed",key)


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("key")
    cli.add_argument("arm",type=int,choices=range(6))
    cli.add_argument("--clear",action="store_true")
    cli.add_argument("--walk",action="store_true")
    cli.add_argument("--bare",action="store_true")
    cli.add_argument("--shade",type=int,choices=range(10))
    cli.add_argument("--shelter",action="store_true")
    cli.add_argument("--rays",type=int,choices=(0,1,2,3,4,5,7))
    cli.add_argument("--film",action="store_true")
    cli.add_argument("--journey",action="store_true")
    cli.add_argument("--climate",action="store_true")
    cli.add_argument("--sweep",action="store_true")
    cli.add_argument("--meter",action="store_true")
    cli.add_argument("--bounce",type=int,choices=range(25))
    cli.add_argument("--method",type=int,choices=range(7),default=0)
    cli.add_argument("--variance",action="store_true")
    cli.add_argument("--inspect",action="store_true")
    cli.add_argument("--distance",type=int,default=400,choices=range(100,2001),metavar="CM")
    cli.add_argument("--samples",type=int,default=1,choices=[1,2])
    cli.add_argument("--steps",action="store_true")
    cli.add_argument("--probe",action="store_true")
    compare(**vars(cli.parse_args()))
