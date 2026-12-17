"""Print a Core review diff for the 043 Companion Tempest route. Never apply it."""
import argparse
import difflib
import hashlib
from pathlib import Path
import sys


ROOT = Path(__file__).resolve().parents[3]
ISLAND = "Source/UnwrittenLands/Island.cpp"
PAIR = "Content/Python/Companion.py"
BLOBS = {ISLAND: "ba0ed4022df0bcc5ba02e0423e4cbb68d86ecb55",
         PAIR: "53e1db5988655336438142c20ef456ad5d39f10c"}

NATIVE = r'''#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Only the PIE terrain component consumes this local override. Keep the authored property intact.
    FString SoilTrialArm;
    const TCHAR* SoilArgs=FCommandLine::Get();
    if (GetWorld()->WorldType==EWorldType::PIE && (GetNetMode()==NM_ListenServer || GetNetMode()==NM_Client)
        && FParse::Value(SoilArgs,TEXT("-SoilArm="),SoilTrialArm)
        && FParse::Param(SoilArgs,TEXT("unattended")) && FParse::Param(SoilArgs,TEXT("CompanionTest"))
        && FParse::Param(SoilArgs,TEXT("PairAudit")) && FParse::Param(SoilArgs,TEXT("CreekPair"))
        && FParse::Param(SoilArgs,TEXT("PairedFace")) && FParse::Param(SoilArgs,TEXT("WindDial"))
        && UGameplayStatics::GetCurrentLevelName(GetWorld(),true)==TEXT("L_Windward")
        && Recipe.Version==3 && Recipe.Seed==1166 && Recipe.Radius==512.f && Recipe.Relief==84.f
        && !Bed.IsEmpty() && BankMaterial)
    {
        const bool bLoam=SoilTrialArm.Equals(TEXT("Loam")) || SoilTrialArm.Equals(TEXT("LoamFaded"));
        const bool bDeposits=SoilTrialArm.Equals(TEXT("StreamDeposits")) || SoilTrialArm.Equals(TEXT("StreamDepositsFaded"));
        const FString SoilBase=bLoam ? TEXT("MI_Loam") : TEXT("MI_StreamDeposits");
        const FString SoilRoot=TEXT("/Game/UnwrittenLands/Environment/");
        if ((bLoam || bDeposits) && BankMaterial->GetPathName()==SoilRoot+SoilBase+TEXT(".")+SoilBase)
        {
            const FString SoilName=FString(TEXT("MI_"))+SoilTrialArm;
            const FString SoilPath=SoilRoot+SoilName+TEXT(".")+SoilName;
            if (auto* TrialMaterial=LoadObject<UMaterialInterface>(nullptr,*SoilPath))
            {
                SoilMaterial=TrialMaterial;
                UE_LOG(LogTemp,Display,TEXT("GENESIS_SOIL_BOUND role=%s arm=%s"),
                    GetNetMode()==NM_ListenServer ? TEXT("host") : TEXT("peer"),*SoilTrialArm);
            }
        }
    }
#endif
'''

HELPERS = '''
# Optional Development PIE evidence. Both reviewed instances must already exist.
soil_arm = None
soil_assets = {}
soil_settings = None

def soil_check(ok):
    if not ok:
        raise RuntimeError("Incompatible soil trial")

def prepare_soil(options):
    global soil_arm
    tokens = options.split()
    arms = [s for s in tokens if s.lower().startswith("-soilarm")]
    if not arms:
        return
    soil_check(len(arms) == 1 and arms[0].startswith("-SoilArm="))
    arm = arms[0].split("=", 1)[1]
    soil_check(arm in ("Loam", "LoamFaded", "StreamDeposits", "StreamDepositsFaded"))
    required = ("-unattended -CompanionTest -PairAudit -CreekPair -ExpectBalanced -PairedFace "
                "-WindDial -GustDisplay -RainAudit -FaceControls -SwellTest -MeadowAudit "
                "-WaymarkTest -csvGpuStats -csvCategories=GPUMem")
    soil_check(all(tokens.count(t) == 1 for t in required.split()))
    excluded = ("-ClearTrial -OpaqueTrial -CloudBudget -NoCloudShadow -PairedMoon -MoonClouds "
                "-PairedWind -PairedSun -RainDial -HoldSun -PairBalanced -KeepPIEQuality "
                "-LoamTrial -DepositTrial -SlateStudy -MotionTrace -RainCompact")
    soil_check(not set(excluded.lower().split()).intersection(t.lower().split("=")[0] for t in tokens))
    soil_check(not any(t.lower().split("=")[0].endswith(("shots", "shot")) for t in tokens))
    soil_check(not player_launched())
    base = arm.removesuffix("Faded")
    root = "/Game/UnwrittenLands/Environment/"
    for name in (base, base+"Faded"):
        instance = u.load_asset(root+"MI_"+name)
        master = u.load_asset(root+"M_"+name)
        soil_check(isinstance(instance, u.MaterialInstanceConstant) and isinstance(master, u.Material))
        soil_check(instance.get_editor_property("parent") == master)
        soil_check(instance.get_path_name() == root+"MI_"+name+".MI_"+name)
        soil_check(master.get_path_name() == root+"M_"+name+".M_"+name)
        soil_assets[name] = (instance, master)
    soil_arm = arm

def verify_soil(island, surface, role, phase):
    global soil_settings
    recipe = island.get_editor_property("recipe")
    soil_check(tuple(recipe.get_editor_property(k) for k in ("seed","radius","relief","version")) == (1166,512,84,3))
    instance, master = soil_assets[soil_arm]
    soil_check(island.get_editor_property("bank_material") == soil_assets[soil_arm.removesuffix("Faded")][0])
    mid = surface.get_material(0)
    soil_check(isinstance(mid, u.MaterialInstanceDynamic) and mid.get_editor_property("parent") == instance)
    soil_check(instance.get_editor_property("parent") == master)
    value = mid.get_scalar_parameter_value
    soil_check(abs(value("LoamRelief")-1.) < .001 and abs(value("SlateContrast")-.53) < .001)
    soil_check(abs(value("GravelCover")-.78) < .001)
    if soil_arm.startswith("StreamDeposits"):
        soil_check(abs(value("SedimentVariety")-1.) < .001)
    u.log(f"GENESIS_SOIL_ARM phase={phase} role={role} arm={soil_arm} mi=MI_{soil_arm} master=M_{soil_arm} verified=1")
    if role == "peer":
        integer = u.SystemLibrary.get_console_variable_int_value
        number = u.SystemLibrary.get_console_variable_float_value
        dyn = integer("r.DynamicRes.OperationMode")
        soil_check(scene_quality() == [2]*5 and dyn == 0)
        current = (f"texture={integer('sg.TextureQuality')} resolution={number('sg.ResolutionQuality'):.3f} "
                   f"pool={integer('r.Streaming.PoolSize')} dyn={dyn} screen={number('r.ScreenPercentage'):.3f} "
                   f"aa={integer('r.AntiAliasingMethod')} vsync={integer('r.VSync')} cap={number('t.MaxFPS'):.3f}")
        if phase == "join":
            soil_settings = current
        soil_check(current == soil_settings)
        u.log(f"GENESIS_SOIL_SETTINGS phase={phase} {current}")
'''


def transform(path, text):
    raw = text.encode("utf-8")
    if path not in BLOBS or hashlib.sha1(b"blob %d\0" % len(raw) + raw).hexdigest() != BLOBS[path]:
        raise ValueError("Review changed 043 source before generating the soil hook")

    def replace(anchor, new):
        nonlocal text
        if text.count(anchor) != 1:
            raise ValueError("Ambiguous insertion point")
        text = text.replace(anchor, new)

    if path == ISLAND:
        anchor = '#include "PhysicsEngine/BodySetup.h"\n'
        replace(anchor, anchor + '#if WITH_EDITOR && UE_BUILD_DEVELOPMENT\n#include "Misc/CommandLine.h"\n'
                '#include "Misc/Parse.h"\n#include "UObject/UObjectGlobals.h"\n#endif\n')
        replace("    if (SoilMaterial)\n", NATIVE + "    if (SoilMaterial)\n")
    else:
        replace("def island_state(world):", HELPERS + "\ndef island_state(world, role, phase):")
        anchor = "    batches = island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)\n"
        replace(anchor, "    if soil_arm:\n        verify_soil(island, surface[0], role, phase)\n" + anchor)
        replace("joined = island_state(host)", 'joined = island_state(host, "host", "join")')
        replace("if island_state(peer) != joined:", 'if island_state(peer, "peer", "join") != joined:')
        replace("if island_state(host) != joined or island_state(peer) != joined:",
                'if island_state(host, "host", "finish") != joined or island_state(peer, "peer", "finish") != joined:')
        anchor = "    options = u.SystemLibrary.get_command_line()\n"
        replace(anchor, anchor + "    prepare_soil(options)\n")
    return text


def generate(root=ROOT):
    chunks = []
    for path in BLOBS:
        before = (Path(root) / path).read_text(encoding="utf-8")
        after = transform(path, before)
        chunks.extend(difflib.unified_diff(before.splitlines(True), after.splitlines(True),
                                           "a/" + path, "b/" + path))
    return "".join(chunks)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    args = parser.parse_args()
    try:
        sys.stdout.buffer.write(generate(args.root).encode("utf-8"))
    except (OSError, ValueError):
        parser.error("Expected the reviewed 043 Island.cpp and Companion.py")
