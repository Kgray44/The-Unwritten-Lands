"""Original windfall meshes for a new, isolated Arbor staging project.

The physical copies belong to the separate UE body operation. An existing
mesh, a missing material or a different project blocks this authoring run.
"""
from pathlib import Path
import ArchFit

ROOT = ArchFit.wood.ROOT
PADDING = ArchFit.wood.PADDING
FORMS = {"OverturnRib": "Overturn", "Hollow": "Hollow", "UndercutRib": "Undercut"}
HOLLOW = (
    "8a29b1afb572856da7bae97994caff0cd8e425d0a141b08f9afae9835b5bdd77",
    "44d73653ac76360a2a8e9c37b11e9e8bb726b25ab41fc09e1c804295b29b40d8",
    "d25bea4cd316cc6dbfdccf5f2941ce9d538eaf2dd274b6066c9c62be9b95e233",
    "4db04f99235564d11b3d28e3a201293975c347e66df9fe3c755212bf6c0db87d",
)
COUNT = {"Overturn": (16632,7475,3366,2139), "Hollow": (9660,3651,1232,756),
         "Undercut": (2888,1832,1224,820)}


BARK = "UndercutBark"


def shape_name(name):
    return "Undercut" if name==BARK else FORMS[name]


def sizes(name):
    return list(ArchFit.wood.FORMS[shape_name(name)].sizes)


def model(name, lod):
    form = shape_name(name)
    if type(lod) is not int or lod not in range(4):
        raise ValueError("Unknown windfall level")
    source = ArchFit.wood if form == "Hollow" else ArchFit
    if name==BARK:
        import RootSkin as source
        if source.REVISION!=7901 or source.NAME!="SM_Blowdown_"+BARK or source.MATERIAL!=material(name).split("/")[-1]:
            raise ValueError("Wrong arch treatment")
    shape = source.model(form, lod)
    if form == "Hollow" and ArchFit.fit.signature(shape) != HOLLOW[lod]:
        raise ValueError("Unrecognized bore geometry")
    if len(shape.faces) != COUNT[form][lod]:
        raise ValueError("Unexpected windfall topology")
    return shape


def material(name):
    form = ArchFit.wood.FORMS[shape_name(name)]
    return ROOT + "MI_" + form.species + "_" + form.parent


def author(ue, command, editor, boundary, create, save):
    import os
    root = Path(os.environ["UNWRITTEN_REVIEW_ROOT"]).resolve() / "Tests"
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    if project.parent != root or not (project / "ArborWindfall.uproject").is_file():
        raise ValueError("Only the private ArborWindfall project can receive this set")
    library = ue.EditorAssetLibrary
    inputs = {}
    bark="-woodlandrootbark" in command
    for name in ((BARK,) if bark else FORMS):
        boundary()
        path = ROOT + "SM_Blowdown_" + name
        if library.does_asset_exist(path) or (project / "Content" / (path[6:] + ".uasset")).exists():
            raise FileExistsError(path)
        mat = library.load_asset(material(name))
        if not isinstance(mat, ue.MaterialInstanceConstant) or mat.get_path_name() != material(name) + "." + material(name).split("/")[-1]:
            raise ValueError("Missing exact material " + material(name))
        inputs[name] = mat
    staged = []
    for name, mat in inputs.items():
        obj = create(name, mat)
        actual = list(editor.get_lod_screen_sizes(obj))
        if (not obj.get_editor_property("allow_cpu_access") or len(actual) != 4 or
                any(abs(a-b) > 1.e-5 for a,b in zip(actual, sizes(name))) or
                editor.get_convex_collision_count(obj) != 0):
            raise ValueError("Windfall tier or source collision mismatch " + name)
        staged.append(obj)
    boundary()
    if "-savearborwindfall" in command:
        for obj in staged:
            boundary()
            save(obj)
    count=len(staged)
    ue.log(f"ARBOR_WINDFALL source={7901 if bark else 3303} forms={count} levels={count*4} saved="
           +str(int("-savearborwindfall" in command)))


if __name__ == "__main__":
    for key in FORMS:
        print(key, material(key), sizes(key), [len(model(key, i).faces) for i in range(4)])
