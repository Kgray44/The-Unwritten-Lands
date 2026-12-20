"""Create a new *unapproved* study in a private editor. No saves or replacements."""
from pathlib import Path
import runpy

HERE=Path(__file__).resolve().parent


def stage(existing=None):
    import unreal as ue
    core=runpy.run_path(str(HERE/'BrushWalkImport.py'))
    check=core['require']
    review=core['review']
    folder=review['shared']['ROOT']+'BrushWalk147'
    name='DA_BrushWalk'
    spot=folder+'/'+name
    new_coat='-BrushCoat' in ue.SystemLibrary.get_command_line().split()
    check(not new_coat or existing is None,'coat only on a new import')
    project=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    editor=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    check(ue.SystemLibrary.get_engine_version().startswith('5.9.') and
          '-OriginalStudy147' in ue.SystemLibrary.get_command_line().split() and
          HERE==project/'Tests'/'Wildlife','private study checkout only')
    def free():
        review['checkpoint']()
        check(not editor.does_asset_exist(spot) and
              not (project/'Content'/(spot[6:]+'.uasset')).exists(),'occupied trial')
    free()
    # trial already runs SOURCE and COMPRESSED checks. For earlier selected
    # packages rerun those checks against this exact source before binding.
    objects=core['trial']() if existing is None else list(existing)
    mesh,=[a for a in objects if isinstance(a,ue.SkeletalMesh)]
    clips=[a for a in objects if isinstance(a,ue.AnimSequence)]
    skeleton=mesh.get_editor_property('skeleton')
    check(skeleton and all(a.get_path_name().startswith(folder+'/') for a in (mesh,skeleton,*clips)),
          'wrong shelf')
    if existing is not None:
        core['inspect'](mesh,clips)
    roles=review['match']('BrushWalk',clips)
    check(len(roles)==21 and len(mesh.get_editor_property('materials'))==1,'missing roles or coat')
    cls=ue.WildRigStudy
    factory=ue.DataAssetFactory()
    factory.set_editor_property('data_asset_class',cls)
    free()
    test=ue.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,cls,factory)
    check(test and test.get_path_name()==spot+'.'+name,'wrong destination')
    for attr,value in dict(approved_for_brush_walk=False,animal='BrushWalk',author_body=mesh,
                           source_digest=core['PIN'][1],review_source='BrushWalk-147.glb',
                           reviewed_roles=roles).items():
        test.set_editor_property(attr,value)
    check(not test.get_editor_property('approved_for_brush_walk') and
          len(test.get_editor_property('reviewed_roles'))==21,'binding readback')
    if new_coat:
        runpy.run_path(str(HERE/'BrushWalkCoat.py'))['coat'](test)
    ue.log('WILDS_BRUSH_STAGE approved=0 saved=0 '+test.get_path_name())
    return test,objects


if __name__=='__main__':
    import os
    import unreal as ue
    flags=set(ue.SystemLibrary.get_command_line().lower().split())
    signal=os.environ.get('UNWRITTEN_REVIEW_YIELD')
    if not (signal and not Path(signal).exists() and
            {'-originalstudy147','-brushcoat','-brushwalkreview','-unattended','-renderoffscreen',
             '-savetouserdir'}<=flags):
        raise RuntimeError('requires a dedicated coat review in the editor lease')
    draft,assets=stage()
    if Path(signal).exists():
        raise RuntimeError('player priority')
    world=ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    if not world or draft.get_editor_property('approved_for_brush_walk'):
        raise RuntimeError('unexpected draft state')
    ue.SystemLibrary.execute_console_command(world,'Genesis.CheckBrushDraft')
