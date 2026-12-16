"""Create a coastal grass patch with three hand-built detail levels in UE."""
from math import cos, sin
from random import Random

import unreal as ue

from Fir import _dynamic
from GroveArt import ROOT, _Mesh, _offset, _scale


def _patch(level):
    """The same crowns, stalks and pigmentation survive simplification."""
    rng = Random(3614)
    rnd = rng.uniform
    mesh = _Mesh()
    for group in range(19):
        radius = (group / 18)**.64
        center = _offset((0, 0, -6), group * 2.4 + rnd(-.24,.24), radius*rnd(58,93), 0)
        height = rnd(27,49)*(1-.28*radius)
        dry = rng.random() < .18
        hue = (.238,.176,.062) if dry else (.103,.156,.043)
        for i in range(12):
            angle = i*2.4 + group*.84 + rnd(-.44,.44)
            foot = _offset(center, angle, rnd(0,6), 0)
            reach = rnd(6,24)
            length = height * rnd(.72,1.23)
            color = _scale(hue,rnd(.62,1.42))
            width = rnd(.41,.88)
            flex = rnd(.67,1.)
            if i >= (12,6,3)[level]:
                continue
            tip = _offset(foot,angle,reach,length)
            if level == 0:
                mesh.spray(foot,tip,angle,width,5,color,flex,blade=True)
                continue
            # Use wider leaves at distance, keeping bases anchored in the wind.
            normal = (-cos(angle)*.52,-sin(angle)*.52,1.)
            rows = []
            for t,span in (((0,1.),(.53,1.4)) if level==1 else ((0,2.7),)):
                p = _offset(foot,angle,reach*t,length*t+20*t*(1-t))
                rows.append([mesh.vertex(_offset(p,angle+1.570796,side*span*width,0),
                                         normal,_scale(color,.6+.75*t),flex*t*t,(.5+.5*side,t))
                             for side in (-1,1)])
            if level == 1:
                (a,b),(c,d) = rows
                mesh.faces.extend([(a,b,c),(b,d,c)])
            apex = mesh.vertex(tip,(0,0,1),_scale(color,1.28),flex,(.5,1))
            mesh.faces.append((*rows[-1],apex))
    return mesh


def create_marram():
    assets = ue.EditorAssetLibrary
    path = ROOT + "/SM_Marram"
    if assets.does_asset_exist(path):
        mesh = assets.load_asset(path)
        if not isinstance(mesh, ue.StaticMesh):
            raise RuntimeError("Occupied path " + path)
        return mesh
    material = assets.load_asset(ROOT + "/M_BreezeGrass")
    if not isinstance(material,ue.MaterialInterface):
        raise RuntimeError("Expected the grove wind material")
    levels = [_dynamic(_patch(i)) for i in range(3)]
    options = ue.GeometryScriptCreateNewStaticMeshAssetOptions(
        enable_collision=False, enable_nanite=False, enable_recompute_tangents=True)
    mesh, status = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(
        levels,path,options)
    if not mesh:
        raise RuntimeError(f"Creation failed {path}: {status}")
    mesh.set_material(0,material)
    for side in ("positive","negative"):
        mesh.set_editor_property(side+"_bounds_extension",ue.Vector(20,20,0))
    editor = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    if editor.get_lod_count(mesh)!=3 or not editor.set_lod_screen_sizes(mesh,[1.,.18,.075]):
        raise RuntimeError("Check the grass LODs")
    if not assets.save_loaded_asset(mesh,False):
        raise RuntimeError("Could not save " + path)
    return mesh
