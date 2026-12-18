"""Create new editable native assets once in an isolated UE editor commandlet. No map edits."""
import os
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder = '/Game/UnwrittenLands/Wildlife'
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary


def check(name):
    assert not Path(os.environ['UNWRITTEN_REVIEW_YIELD']).exists()
    assert not assets.does_asset_exist(folder+'/'+name), 'Preserve existing asset '+name


def plumage():
    name = 'M_WildPlumage'
    check(name)
    mat = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property('two_sided', True)

    def node(cls, x, y, **props):
        n = mel.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    prop = u.MaterialProperty
    colors = node(u.MaterialExpressionVertexColor, -800, -150)
    rough = node(u.MaterialExpressionScalarParameter, -320, 135, parameter_name='Roughness', default_value=.62)
    glow = node(u.MaterialExpressionScalarParameter, -810, 250, parameter_name='Lantern', default_value=12.)
    signal = node(u.MaterialExpressionMultiply, -565, 160)
    emission = node(u.MaterialExpressionMultiply, -305, -160)
    assert mel.connect_material_expressions(colors, 'A', signal, 'A')
    assert mel.connect_material_expressions(glow, '', signal, 'B')
    assert mel.connect_material_expressions(colors, '', emission, 'A')
    assert mel.connect_material_expressions(signal, '', emission, 'B')
    assert mel.connect_material_property(colors, '', prop.MP_BASE_COLOR)
    assert mel.connect_material_property(rough, '', prop.MP_ROUGHNESS)
    assert mel.connect_material_property(emission, '', prop.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)


def call(name):
    check(name)
    factory = u.SoundFactory()
    factory.set_editor_property('auto_create_cue', False)
    task = u.AssetImportTask()
    path = root/'Local'/'Wildlife'/(name+'.wav')
    assert path.is_file()
    for k,v in dict(factory=factory, filename=path.as_posix(), destination_path=folder,
                    replace_existing=False, automated=True, save=False).items():
        task.set_editor_property(k, v)
    tools.import_asset_tasks([task])
    clip, = task.get_objects()
    assert isinstance(clip, u.SoundWave)
    clip.set_editor_property('looping', False)
    assert assets.save_loaded_asset(clip, False)


plumage()
call('SW_Gull')
call('SW_Thrush')
u.log('WILDS_AUTHOR PASS')
