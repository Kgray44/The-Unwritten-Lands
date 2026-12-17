"""Core-only Companion experiment. Running this file only prints a diff."""
from difflib import unified_diff
from hashlib import sha256
from pathlib import Path
import re

from . import Sprays as s
from .Source import ROOT, verify_asset

REFERENCE = "/Game/UnwrittenLands/Environment/"
DEST = "/Game/UnwrittenLands/Performance/Canopy"
HOOK = "Content/Python/Companion.py"
OUTLET = {"1273e92ae710e35f713dd2b447e479630767ea6ca17feb56aeef42a02be53d70",
          "12494f39f899d9aca3aa0b9d81a8b7eab253b7a256a7a2756b6b3546c00d2241",
          # 073 extends Companion's grass and bank checks to v6. The fir trial still requires v5.
          "f57a1b1ffcbf29c53afda9a7357ed4e64daba17fcca1df4469fb7a9383cff5c4",
          "044ffa7f959584c7012183608c041a15ef1427bcfe3493d2b3fe664fbe4fd3bd",
          "2152b90446e80e517ab92e49d82cafb29e6ccd37a63addb961990bb1d3ee7044",
          "8ae99da1fb5e051b85dd9b882c0b8c3372513b75a03fe5e81f3fce139b373c6e",
          "bb96214e83b1636255a12507b15cf416f148e510ca7ba1fd7c118096c2dccddd",
          "dfd31a07677a5fd1740de9fc2334051fee440358918aa6b40ec10b728c5b8241",
          "8b9fececbc3aaed498661d71dae15221fa51d918197613307056b07b0d65d730"}
FIRS = {4: 7342, 5: 7357}
REVIEWED = {"6f9cfd3a822ece99055518a92ec53bb4215801b03124cf59fbf76d45fd12150a",
            "451adff8b3d72446cc8199f24597764d22744e283c16ff3ab140560ae86d4363",
            "07a2baf74c2af0ae461a57dc21dd8e779c09a2681582cec6b1db82bcf10acfcd"}
REQUIRED = ("-CompanionTest", "-unattended", "-PairedFace", "-PairAudit", "-ExpectBalanced",
            "-CreekPair", "-MeadowAudit", "-WaymarkTest", "-FaceControls", "-GustDisplay",
            "-RainAudit", "-SwellTest", "-WindDial", "-csvGpuStats", "-csvCategories=GPUMem")
CONFLICT = ("-outlet", "-classiccoast", "-ringage", "-ringfixed", "-stoneaudit",
            "-rootaudit", "-legaudit", "-rocksprayaudit", "-steeringaudit",
            "-fieldgrass", "-meadowchance", "-meadowpace", "-meadowwork", "-meadownativelod",
            "-meadowpulse", "-steadymeadow", "-reversemeadow", "-settlepair", "-pairtrace", "-classicwalker",
            "-glint", "-creekflow", "-creeklens", "-cloud", "-nocloud", "-moonclouds",
            "-pairedmoon", "-pairedwind", "-pairedsun", "-holdsun", "-cleartrial", "-opaquetrial",
            "-viewaudit", "-reach", "-channel", "-soil", "-raincompact", "-motiontrace", "-budgetprobe",
            "-arrival", "-pipelineaudit", "-rillindex", "-ground", "-prelude", "-pairbalanced",
            "-nativefirlod", "-fps", "-deterministic", "-raindial", "-shot", "-screenshot", "-facet")


def require(test):
    if not test:
        raise ValueError("Review the isolated fir trial and original Windward scene")


def selection(command):
    words = [w.strip('"') for w in command.split()]
    tokens = [w for w in words if "-sprays" in w.lower()]
    require(len(tokens) == 1 and all([w for w in words if w.lower().startswith(key.lower())] == [key]
                                     for key in REQUIRED))
    # Core starts Companion through a single ExecCmds entry.
    require(command.lower().count("-execcmds") == 1 and
            re.search(r'(?:^|\s)-ExecCmds="py Companion\.py"(?=\s|$)', command))
    arm = tokens[0].partition("=")[2]
    require(arm in s.ARMS and tokens[0] == "-SpraysArm="+arm)
    require(not any(key in command.lower() for key in CONFLICT))
    require(sum("-csvcategories" in w.lower() for w in words) == 1)
    return arm


def paths(arm):
    require(arm in s.ARMS)
    if arm == "control":
        return REFERENCE+"M_NeedleSprays", REFERENCE+"MI_NaniteNeedles"
    return tuple(DEST+"/"+prefix+"_FirFilter_"+arm for prefix in ("M", "MI"))


def verify_sources(root):
    verify_asset(root)
    for name, size, digest in (
            ("MI_NaniteNeedles", 8415, "6c46a5130780dd321a7fa6159495fdff0ad11f0d5bbd699fc7aea53a0adce80f"),
            ("SM_FirNanite", 1271964, "3e0edb88b486d065edc2837f161f1fa08e1d9d31897cac45049a8071db97fd3b")):
        path = root/"Content"/"UnwrittenLands"/"Environment"/(name+".uasset")
        require(path.stat().st_size == size and sha256(path.read_bytes()).hexdigest() == digest)


def nodes(u, master):
    prop = u.MaterialProperty
    get = u.MaterialEditingLibrary.get_material_property_input_node
    base = get(master, prop.MP_BASE_COLOR)
    wind = get(master, prop.MP_WORLD_POSITION_OFFSET)
    require(all(isinstance(v, u.MaterialExpressionCustom) for v in (base, wind)) and base != wind)
    require(all(get(master, pin) == base for pin in (prop.MP_OPACITY_MASK, prop.MP_NORMAL, prop.MP_SUBSURFACE_COLOR)))
    return base, wind


def code(u, master):
    return tuple(node.get_editor_property("code").replace("\r\n", "\n") for node in nodes(u, master))


def load_pair(u, arm, expected=None):
    master, instance = (u.load_asset(path) for path in paths(arm))
    require(isinstance(master, u.Material) and isinstance(instance, u.MaterialInstanceConstant))
    require(instance.get_editor_property("parent") == master)
    require(u.MaterialEditingLibrary.has_material_usage(instance, u.MaterialUsage.MATUSAGE_NANITE))
    if expected is None:
        require(arm == "control")
        s.candidate(*code(u, master), arm)
    else:
        require(code(u, master) == expected)
    return master, instance


def derive(u, arm, player_launched):
    """Explicit Core authoring step in a separate disposable editor. Only two new assets."""
    require(not player_launched() and arm in s.ARMS and arm != "control")
    require(not u.get_editor_subsystem(u.LevelEditorSubsystem).is_in_play_in_editor())
    verify_sources(ROOT)
    assets = u.EditorAssetLibrary
    mel = u.MaterialEditingLibrary
    targets = paths(arm)
    require(not any(assets.does_asset_exist(target) for target in targets))
    source, instance = load_pair(u, "control")
    expected = s.candidate(*code(u, source), arm)
    tools = u.AssetToolsHelpers.get_asset_tools()

    def duplicate(path, original):
        require(not player_launched() and not assets.does_asset_exist(path))
        name = path.rsplit("/", 1)[1]
        copy = tools.duplicate_asset(name, DEST, original)
        require(copy and copy != original and copy.get_path_name() == path+"."+name)
        return copy

    master = duplicate(targets[0], source)
    require(code(u, master) == code(u, source))
    outputs = nodes(u, master)
    require(all(node not in nodes(u, source) for node in outputs))
    for node, body in zip(outputs, expected):
        node.set_editor_property("code", body)
    require(not player_launched() and not mel.recompile_material(master))
    target = duplicate(targets[1], instance)
    mel.set_material_instance_parent(target, master)
    mel.update_material_instance(target)
    require(load_pair(u, arm, expected) == (master, target))
    require(load_pair(u, "control") == (source, instance))
    for asset in (master, target):
        require(not player_launched() and assets.save_loaded_asset(asset, False))
    return target


def island(u, world, mesh, material, version):
    item, = u.GameplayStatics.get_all_actors_of_class(world, u.Island)
    get = item.get_editor_property
    require(version in FIRS and get("recipe").get_editor_property("version") == version and get("spruce") == mesh)
    require(get("canopy_motion_distance") == 145. and get("spruce_override") == material)
    return item


def prepare(u, options, player_launched, version=4):
    arm = selection(options)
    require(not player_launched() and not u.get_editor_subsystem(u.LevelEditorSubsystem).is_in_play_in_editor())
    verify_sources(ROOT)
    source, original = load_pair(u, "control")
    expected = s.candidate(*code(u, source), arm)
    master, instance = load_pair(u, arm, expected)
    require((source == master) == (arm == "control") and (original == instance) == (arm == "control"))
    mesh = u.load_asset(REFERENCE+"SM_FirNanite")
    require(mesh and mesh.get_material(0) == original)
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    preview = island(u, world, mesh, original, version)
    require(not player_launched())
    if arm != "control":
        preview.set_editor_property("spruce_override", instance)
    require(preview.get_editor_property("spruce_override") == instance and not player_launched())
    return arm, mesh, instance, version


def verify(u, trial, host, peer, phase):
    arm, mesh, instance, version = trial
    require(host != peer and phase in ("join", "finish"))
    for world in (host, peer):
        item = island(u, world, mesh, instance, version)
        batch, = (v for v in item.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
                  if v.get_editor_property("static_mesh") == mesh)
        live = batch.get_material(0)
        require(batch.get_instance_count() == FIRS[version] and isinstance(live, u.MaterialInstanceDynamic))
        require(live.get_editor_property("parent") == instance)
    u.log(f"GENESIS_SPRAYS {phase} arm={arm} worlds=2 firs_each={FIRS[version]} authored_m=145")


def patched(source):
    digest = sha256(source.encode()).hexdigest()
    require(digest in REVIEWED or digest in OUTLET)
    # Companion can change a material in the editor before prepare() runs.
    # Reject a mixed request before either control can edit the island.
    anchor = "gs = u.GameplayStatics\n"
    guard = '''if "-sprays" in u.SystemLibrary.get_command_line().lower():
    if any(key in u.SystemLibrary.get_command_line().lower()
           for key in ("-fieldgrass", "-glintcontrol", "-meadowpulse", "-steadymeadow", "-reversemeadow",
                       "-settlepair", "-pairtrace", "-classicwalker")):
        raise ValueError("Isolate the fir experiment from grass and creek controls")
'''
    begin = "    options = u.SystemLibrary.get_command_line()\n"
    join = '            u.log(f"GENESIS_PAIR joined '
    # The post-movement benchmark has a different controller and stop.
    # Verify only the ordinary stop. The preflight rejects steady selectors.
    stop = '                u.SystemLibrary.execute_console_command(host,"CsvProfile STOP",local.get_controller())\n'
    setup = '''    sprays = None
    if "-sprays" in options.lower():
        import sys
        from pathlib import Path
        sys.path.insert(0, str(Path(u.Paths.project_dir()).resolve()))
        try:
            from Tools.Performance.Canopy.Sprays import Trial as fir_test
        finally:
            sys.path.pop(0)
        sprays = fir_test.prepare(u, options, player_launched, version=VERSION)
'''
    setup = setup.replace("VERSION", "5" if digest in OUTLET else "4")
    result = s.once(source, anchor, anchor+guard)
    result = s.once(result, begin, begin+setup)
    result = s.once(result, join, '            if sprays:\n                fir_test.verify(u, sprays, host, peer, "join")\n'+join)
    result = s.once(result, stop, stop+'                if sprays:\n                    fir_test.verify(u, sprays, host, peer, "finish")\n')
    compile(result, HOOK, "exec")
    return result


if __name__ == "__main__":
    original = (ROOT/HOOK).read_text(encoding="utf8")
    print("".join(unified_diff(original.splitlines(True), patched(original).splitlines(True),
                               "a/"+HOOK, "b/"+HOOK)), end="")
