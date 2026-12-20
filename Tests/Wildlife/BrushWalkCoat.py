"""Private, new-only, unsaved material graph for the BrushWalk rabbit.

StageBrushWalk.stage() calls coat(trial) once for a fresh import in the private
editor under -OriginalStudy147 -BrushCoat. Never use this on
an accepted asset or on a different model. No automatic approvals.
"""
from pathlib import Path
import runpy

HERE = Path(__file__).resolve().parent
field = runpy.run_path(str(HERE/'BrushWalkImport.py'))
require = field['require']
folder = field['review']['shared']['ROOT']+'BrushWalk147'
name = 'M_BrushShortCoat'


def graph(op):
    """All pixels are opaque and lit. Work entirely in linear vertex colour."""
    color = op('VertexColor',-1640,-300)
    def value(x,y,label,v):
        return op('ScalarParameter',x,y,parameter_name=label,default_value=v)
    def pair(kind,x,y,a,b):
        return op(kind,x,y, A=a,B=b)
    # Dark nose and eye vertices occupy a reserved interval of the red channel.
    # Alpha is opacity in the source. It must never drive the lantern signal.
    floor = value(-1660,50,'Wet red limit',.034)
    span = value(-1400,245,'Fur transition gain',1./.061)
    low = pair('Subtract',-1390,-30,(color,'R'),floor)
    soft = op('Saturate',-960,20,Input=pair('Multiply',-1170,35,low,span))
    rim = op('Fresnel',-955,-460,exponent=4.,base_reflect_fraction=0.)
    response = pair('Multiply',-720,-315,rim,soft)
    lifted = pair('Multiply',-505,-305,response,value(-750,-570,'Nap strength',.115))
    tint = pair('Multiply',-300,-325,color,lifted)
    base = op('Saturate',90,-295,Input=pair('Add',-95,-295,color,tint))
    rough = op('LinearInterpolate',-160,140,
               A=value(-500,55,'Eye roughness',.26),
               B=value(-500,290,'Coat roughness',.81),Alpha=soft)
    return {'MP_BASE_COLOR':base, 'MP_ROUGHNESS':rough}


def coat(trial):
    import unreal as ue
    field['review']['checkpoint']()
    args = set(ue.SystemLibrary.get_command_line().split())
    require({'-OriginalStudy147','-BrushCoat'}<=args and ue.SystemLibrary.get_engine_version().startswith('5.9.'),
            'private 5.9 editor only')
    require(isinstance(trial,ue.WildRigStudy) and trial.get_path_name()==folder+'/DA_BrushWalk.DA_BrushWalk'
            and not trial.get_editor_property('approved_for_brush_walk') and
            trial.get_editor_property('source_digest')==field['PIN'][1],
            'new unapproved BrushWalk study required')
    return _attach(trial,field,folder,name,ue)


def pine_coat(trial,study):
    import unreal as ue
    args=set(ue.SystemLibrary.get_command_line().split())
    label='PineReturn' if '-PineReturnReview' in args else 'PineWindfall'
    pine=study['review']['shared']['ROOT']+label+'147'
    require({'-OriginalStudy147','-PineWindfallReview','-WildDraft','-RenderOffscreen'}<=args and
            ue.SystemLibrary.get_engine_version().startswith('5.9.') and
            isinstance(trial,ue.WildRigStudy) and not trial.get_editor_property('approved_for_brush_walk') and
            trial.get_path_name()==pine+'/DA_'+label+'.DA_'+label and
            trial.get_editor_property('source_digest')==study['PIN'][1],'fresh private pine draft only')
    return _attach(trial,study,pine,'M_PineShortCoat',ue)


def _attach(trial,field,folder,name,ue):
    model = trial.get_editor_property('author_body')
    require(isinstance(model,ue.SkeletalMesh) and model.get_path_name().startswith(folder+'/'),
            'different body')
    slots=list(model.get_editor_property('materials'))
    require(len(slots)==1,'unexpected material count')
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    require(project==HERE.parents[1] and field['review']['source'](field['LABEL'])[0].is_file(),
            'different study')
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    dest = folder+'/'+name
    disk = project/'Content'/folder.removeprefix('/Game/')
    require(not any(disk.glob('*.uasset')),'only a fresh unsaved import can receive the coat')
    require(not assets.does_asset_exist(dest) and not any(disk.glob(name+'.*'))
            and not ue.find_object(None,dest+'.'+name),'occupied material path')
    field['review']['checkpoint']()
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,ue.Material,ue.MaterialFactoryNew())
    require(mat and mat.get_path_name()==dest+'.'+name,'asset collision')
    mel = ue.MaterialEditingLibrary
    def op(kind,x,y,**fields):
        node = mel.create_material_expression(mat,getattr(ue,'MaterialExpression'+kind),x,y)
        require(node,'missing '+kind)
        for pin,src in fields.items():
            if pin[0].islower():
                node.set_editor_property(pin,src)
            else:
                obj,out = src if isinstance(src,tuple) else (src,'')
                require(mel.connect_material_expressions(obj,out,node,'' if pin=='Input' else pin),
                        'unconnected '+kind+'.'+pin)
        return node
    for role,node in graph(op).items():
        require(mel.connect_material_property(node,'',getattr(ue.MaterialProperty,role)),'no '+role)
    field['review']['checkpoint']()
    usage = ue.MaterialUsage.MATUSAGE_SKELETAL_MESH
    mel.set_base_material_usage(mat,usage,True)
    require(mel.has_material_usage(mat,usage),'missing skeletal usage')
    errors = mel.recompile_material(mat)
    require(not errors,str(errors))
    field['review']['checkpoint']()
    # Modify only this newly imported, unsaved body. Keep its section and slot names.
    slots[0].set_editor_property('material_interface',mat)
    model.set_editor_property('materials',slots)
    slot,=model.get_editor_property('materials')
    require(slot.get_editor_property('material_interface')==mat and
            not trial.get_editor_property('approved_for_brush_walk'),'coat readback')
    ue.log(('PINE_COAT' if name=='M_PineShortCoat' else 'BRUSH_COAT')+' new graph, unsaved, unapproved. Verify imported vertex colours and in-motion response.')
    return mat
