"""Import the original BrushWalk body in a fresh isolated editor project.

The review asset stays unapproved. Only mesh, skeleton and coat are for
the live palette. Ordinary rabbits animate from their existing survey.
"""
import os
from pathlib import Path
import runpy
import unreal as ue


def check(value, label):
    if not value:
        raise RuntimeError(label)


def prepare():
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    check(project.name.startswith('Fauna157') and project.parent.name == 'Tests' and
          not any((project/p).exists() for p in ('Source','.git','Content/UnwrittenLands/Worlds')),
          'disposable project only')
    check({'-StageRabbitResident','-OriginalStudy147','-BrushWalkReview','-BrushCoat',
           '-WarrenWeightAudit','-unattended','-RenderOffscreen','-SaveToUserDir'} <=
          set(ue.SystemLibrary.get_command_line().split()), 'stage flags')
    base = '/Game/UnwrittenLands/Wildlife/'
    dst = base+'Brush'
    library = ue.EditorAssetLibrary
    check(not library.does_directory_exist(dst), 'target already exists')
    palette = ue.load_asset(base+'DA_WindwardFauna')
    stag = ue.load_asset(base+'Coastal/DA_CoastalStag')
    pine = ue.load_asset(base+'Pine/PineSquirrel')

    def retained():
        return (stag and pine and palette.get_editor_property('coastal_leader') == stag
                and palette.get_editor_property('pine_climber') == pine)

    check(retained() and not palette.get_editor_property('brush_rabbit'), 'unexpected palette')
    draft, objects = runpy.run_path(str(Path(__file__).with_name('StageBrushWalk.py')))['stage']()
    check(objects and not draft.get_editor_property('approved_for_brush_walk'), 'wrong study')
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    check(world, 'no editor world')
    ue.SystemLibrary.execute_console_command(world, 'Genesis.CheckBrushDraft')
    skin = draft.get_editor_property('author_body')
    slot, = skin.get_editor_property('materials')
    coat = slot.get_editor_property('material_interface')
    skeleton = skin.get_editor_property('skeleton')
    check(coat and coat.get_name() == 'M_BrushShortCoat' and skeleton, 'draft references')
    names = ['root_Skeleton','M_BrushShortCoat','BrushRabbit']
    parts = [skeleton,coat,skin]
    check(not Path(os.environ['UNWRITTEN_REVIEW_YIELD']).exists(), 'yield')
    check(ue.AssetToolsHelpers.get_asset_tools().rename_assets(
          [ue.AssetRenameData(obj,dst,name) for obj,name in zip(parts,names)]), 'move')
    palette.set_editor_property('brush_rabbit',skin)
    check(palette.get_editor_property('brush_rabbit') == skin and retained(), 'binding')
    for obj,name in zip(parts,names):
        check(obj.get_path_name() == dst+'/'+name+'.'+name, 'unexpected destination')
    for obj in parts+[palette]:
        check(not Path(os.environ['UNWRITTEN_REVIEW_YIELD']).exists(), 'yield')
        check(library.save_loaded_asset(obj, False), obj.get_path_name())
    ue.log('RABBIT_RESIDENT prepared=3 palette=1 retained_stag=1 retained_pine=1')


prepare()
