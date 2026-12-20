"""Prepare the resident mesh from a copy of the reviewed Saddle import.

Run with Unreal Python in a fresh private authoring project. Only the
skeleton, mesh, coat material and the updated palette go into play.
"""
import os
from pathlib import Path
import unreal as ue

def check(value, label):
    if not value:
        raise RuntimeError(label)


def prepare():
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    check(project.name.startswith('Fauna156') and project.parent.name == 'Tests' and
          not any((project/p).exists() for p in ('Source','.git','Content/UnwrittenLands/Worlds')),
          'disposable project only')
    check({'-StagePineResident','-unattended','-RenderOffscreen','-SaveToUserDir'} <=
          set(ue.SystemLibrary.get_command_line().split()), 'stage flags')
    base = '/Game/UnwrittenLands/Wildlife/'
    src = base+'Staging/PineReturn147/'
    dst = base+'Pine'
    library = ue.EditorAssetLibrary
    check(not library.does_directory_exist(dst), 'target already exists')
    names = ['root_Skeleton','M_PineShortCoat','PineSquirrel']
    skeleton,coat,skin = parts = [ue.load_asset(src+n) for n in names]
    palette = ue.load_asset(base+'DA_WindwardFauna')
    stag = ue.load_asset(base+'Coastal/DA_CoastalStag')
    check(stag and palette.get_editor_property('coastal_leader') == stag and
          not palette.get_editor_property('pine_climber'), 'unexpected palette')
    slot, = skin.get_editor_property('materials')
    check(coat and slot.get_editor_property('material_interface') == coat and
          skeleton and skin.get_editor_property('skeleton') == skeleton, 'draft references')
    check(not Path(os.environ['UNWRITTEN_REVIEW_YIELD']).exists(), 'yield')
    check(ue.AssetToolsHelpers.get_asset_tools().rename_assets(
          [ue.AssetRenameData(obj,dst,name) for obj,name in zip(parts,names)]), 'move')
    palette.set_editor_property('pine_climber',skin)
    check(palette.get_editor_property('pine_climber') == skin and
          palette.get_editor_property('coastal_leader') == stag, 'binding')
    for obj,name in zip(parts,names):
        check(obj.get_path_name() == dst+'/'+name+'.'+name, 'unexpected destination')
    for obj in parts+[palette]:
        check(not Path(os.environ['UNWRITTEN_REVIEW_YIELD']).exists(), 'yield')
        check(library.save_loaded_asset(obj, False), obj.get_path_name())
    ue.log('PINE_RESIDENT prepared=3 palette=1 retained_stag=1')


prepare()
