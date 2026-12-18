"""One-time native authoring on the reviewed Windward 093 channel. Never save a level."""
from hashlib import sha256
from pathlib import Path
import sys
import traceback
import unreal as u
from GenesisPlayer import player_launched


def author():
    root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    sys.path.insert(0, str(root/"Tools"))
    from CoastMaterials import MEL
    from WaterContact import clear_film
    assets = u.EditorAssetLibrary
    audio = "/Game/UnwrittenLands/Audio"
    outlet = "/Game/UnwrittenLands/Environment/M_RiverOutlet"
    path = root/"Content/UnwrittenLands/Environment/M_RiverOutlet.uasset"
    assert sha256(path.read_bytes()).hexdigest()=="9bfc9d651feeb877fc12fc0faabef66b93576e06a429879fea2bd3bf323366b2"
    mat = assets.load_asset(outlet)
    node = MEL.get_material_property_input_node(mat,u.MaterialProperty.MP_BASE_COLOR)
    code = clear_film(node.get_editor_property("code").replace("\r",""))
    for name in ("SW_Runnel","SW_Riffle"):
        assert not player_launched()
        wav = root/"Local/Audio"/(name+".wav")
        assert wav.is_file() and not assets.does_asset_exist(audio+"/"+name)
        factory = u.SoundFactory()
        factory.set_editor_property("auto_create_cue",False)
        task = u.AssetImportTask()
        for key,value in dict(factory=factory,filename=wav.as_posix(),destination_path=audio,
                              replace_existing=False,automated=True,save=False).items():
            task.set_editor_property(key,value)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        clip, = task.get_objects()
        assert isinstance(clip,u.SoundWave) and clip.get_path_name()==audio+"/"+name+"."+name
        clip.set_editor_property("looping",True)
        assert assets.save_loaded_asset(clip,False)
        u.log("GENESIS_CHANNEL sound="+name)
    assert not player_launched()
    pin = MEL.create_material_expression(mat,u.MaterialExpressionScalarParameter,-1960,7050)
    pin.set_editor_property("parameter_name","ClearFilmDiffuse")
    pin.set_editor_property("group","Creek")
    pin.set_editor_property("default_value",.035)
    MEL.add_custom_input(node,"ClearFilmDiffuse")
    assert MEL.connect_material_expressions(pin,"",node,"ClearFilmDiffuse")
    node.set_editor_property("code",code)
    assert not MEL.recompile_material(mat)
    assert assets.save_loaded_asset(mat,False)
    u.log("GENESIS_CHANNEL author PASS")


try:
    assert {"-CreekAuthor","-unattended","-RenderOffscreen"} <= set(u.SystemLibrary.get_command_line().split())
    author()
except Exception:
    u.log_error(traceback.format_exc())
finally:
    u.SystemLibrary.quit_editor()
