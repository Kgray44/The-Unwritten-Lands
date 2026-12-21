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


def compare(key, arm, clear=False, walk=False, bare=False, shade=None, shelter=False):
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
    cmd.append("-csvExecCmds="+ENTER+route)
    rc = UnrealLease.run("core", key, 8 << 30, 6 << 30, list(map(str, cmd)), wait=150)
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
    compare(**vars(cli.parse_args()))
