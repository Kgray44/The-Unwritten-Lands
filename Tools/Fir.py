"""Author one editable ten-metre coastal conifer in the Unreal editor.

Reuse the grove's world-space wind material. The island's existing
AddMissingGroveCollision supplies its trunk capsule after assignment.
"""
from math import cos, sin, tau
from random import Random

import unreal as ue

from GroveArt import ROOT, _Mesh, _add, _offset, _scale, _unit


BARK = (.119, .071, .046)


def _lerp(a, b, t):
    return _add(_scale(a, 1-t), _scale(b, t))


def _axis(z):
    # Stay near the existing trunk capsule (4, -2), lean above the understory.
    rise = max(0., (z-390)/610)
    return 3+1.7*sin(.013*z)+26*rise*rise, -2+2*sin(.018*z)-11*rise, z


def _stem_weight(z):
    return .24*(max(0., z-340)/660)**2


def _trunk(mesh, lod):
    rings = []
    sides = (32, 14, 7)[lod]
    for z, radius in ((-54, 27), (2, 24), (16, 20), (42, 17), (83, 16),
                      (141, 15.7), (203, 15), (267, 14), (343, 13), (415, 12),
                      (495, 10), (587, 8), (693, 6), (787, 5), (900, 3), (996, .45)):
        ring = []
        for i in range(sides+1):
            a = tau*i/sides
            grain = sin(11*a+.012*z+sin(4*a)) + .6*cos(7*a-.019*z)
            furrow = cos(11*a+.012*z+sin(4*a))
            radius_at = radius*(1+.061*grain+.055*cos(5*a))
            p = _offset(_axis(z), a, radius_at, 0)
            n = (cos(a)+.29*furrow*sin(a), sin(a)-.29*furrow*cos(a), .11 if z<42 else .02)
            bark = _scale(BARK, .93+.26*grain+.11*sin(3*a+.062*z))
            ring.append(mesh.vertex(p, n, bark, _stem_weight(z), (i/sides, z/80)))
        rings.append(ring)
    mesh.column(rings)


def _limb(mesh, path, angle, radii, weights, sides):
    """Tapered wood along a bent axis. The local up vector follows pitch."""
    right = (-sin(angle), cos(angle), 0.)
    rings = []
    for i, center in enumerate(path):
        dx, dy, dz = _add(path[min(i+1, len(path)-1)], _scale(path[max(0, i-1)], -1))
        top = _unit((-dz*cos(angle), -dz*sin(angle), dx*cos(angle)+dy*sin(angle)))
        ring = []
        for j in range(sides+1):
            a = tau*j/sides
            n = _add(_scale(right, cos(a)), _scale(top, sin(a)))
            point = _add(center, _scale(n, radii[i]))
            ring.append(mesh.vertex(point, n, _scale(BARK, .82+.26*sin(a)), weights[i],
                                    (j/sides, i*.45)))
        rings.append(ring)
    mesh.column(rings)


def _foot(mesh, lod):
    # Root ends enter the ground. Leave room between the flares for dark bark.
    rnd = Random(872).uniform
    for i in range(7):
        a = tau*i/7 + rnd(-.27, .27)
        reach = rnd(52, 82)
        path = [_offset(_axis(0), a, 10, rnd(17, 34)),
                _offset(_axis(0), a+.08, 27, 5),
                _offset(_axis(0), a-.06, reach*.67, -3),
                _offset(_axis(0), a+.12, reach, -reach*.72)]
        _limb(mesh, path, a, (10, 9, 5, 1), (0,)*4, 6 if lod == 0 else 3)
    if lod == 0:
        for i in range(9):
            a, z = i*2.4+rnd(-.3, .3), 70+i*14
            joint = _offset(_axis(z), a, 21, rnd(-6, 5))
            tip = _offset(joint, a+.17, rnd(4, 32), rnd(-13, 8))
            _limb(mesh, [_axis(z), joint, tip], a, (3.1, 1.7, .47), (0,)*3, 4)


def _far_limb(mesh, path, angle, weights):
    # A single slanted strip keeps the far shoots attached to the trunk.
    right = (-sin(angle), cos(angle), .66)
    normal = (.66*sin(angle), -.66*cos(angle), 1.)
    rows = []
    for i, center in enumerate(path):
        radius = 3.3-.84*i
        rows.append([mesh.vertex(_add(center, _scale(right, sign*radius)), normal,
                                 BARK, weights[i], (.5+.5*sign, i/3)) for sign in (-1, 1)])
    for (a, b), (c, d) in zip(rows, rows[1:]):
        mesh.faces.extend(((a, b, c), (b, d, c)))


def _needles(mesh, lod, base, tip, angle, width, arch, tint, hinge, flex, seed):
    # A curved twig with narrow, staggered sprays of needles on each side.
    # Distant meshes aggregate the sprays, retaining the hinge and leader.
    right = (-sin(angle), cos(angle), 0.)
    up = _unit((-.32*cos(angle), -.32*sin(angle), 1.))
    rnd = Random(seed).uniform
    lengthwise = _add(tip, _scale(base, -1))
    roll = rnd(-.64, .64)

    def vertex(t, side, span):
        p = _add(base, _scale(lengthwise, t))
        p = _add(p, _scale(right, side*width*span))
        p = _add(p, (0, 0, arch*4*t*(1-t) + width*span*(roll*side-.56*abs(side))))
        n = _add(up, _scale(right, .61*side-roll*.55))
        shade = _scale(tint, (.61+.65*t)*rnd(.85, 1.16))
        return mesh.vertex(p, n, shade, hinge+(flex-hinge)*t, (.5+side*span*.30, t))

    start = vertex(0, 0, 0)
    end = vertex(1, 0, 0)
    if lod == 2:
        left, right_tip = vertex(.46, -1, 1.16), vertex(.48, 1, 1.16)
        mesh.faces.extend(((start, end, left), (start, right_tip, end)))
        return
    if lod == 1:
        a, b = vertex(.29, -1, .80), vertex(.29, 1, .80)
        c, d = vertex(.68, -1, .69), vertex(.68, 1, .69)
        mesh.faces.extend(((start, b, a), (a, b, c), (b, d, c), (c, d, end)))
        return
    prev = None
    for t, span in ((.26, .54), (.51, .66), (.76, .39)):
        row = [vertex(t, side, span) for side in (-1, 0, 1)]
        if prev:
            for a, b, c, d in zip(prev, prev[1:], row, row[1:]):
                mesh.faces.extend(((a, b, c), (b, d, c)))
        else:
            mesh.faces.extend(((start, row[1], row[0]), (start, row[2], row[1])))
        for side in (-1, 1):
            tooth = vertex(t+rnd(.055, .21 if prev else .12), side, span*rnd(1.55, 2.36))
            here = row[side+1]
            behind = prev[side+1] if prev else start
            mesh.faces.append((behind, here, tooth) if side < 0 else (behind, tooth, here))
        prev = row
    mesh.faces.extend(((prev[0], prev[1], end), (prev[1], prev[2], end)))


def _horizon_trunk(mesh):
    rings=[]
    for z,r in ((-54.,24.),(165.,17.),(460.,11.),(700.,7.),(994.,1.)):
        row=[]
        for i in range(6):
            a=tau*i/5
            row.append(mesh.vertex(_offset(_axis(z),a,r,0), (cos(a),sin(a),.025),
                                   BARK,_stem_weight(z),(i/5,z/80)))
        rings.append(row)
    mesh.column(rings)


def _horizon_spray(mesh,path,a,length,tint,weights):
    # Match a bough's root and drooping centre line. Replace its individual
    # side shoots with two small sloping wings for the distant silhouette.
    lateral=(-sin(a),cos(a),0.)
    start=mesh.vertex(path[0],(0.,0.,1.),_scale(tint,.57),weights[0],(.5,.08))
    apex=_offset(path[-1],a,length*.21,length*.085)
    end=mesh.vertex(apex,(0.,0.,1.),_scale(tint,1.16),min(1.,weights[-1]+.22),(.5,.93))
    centre=mesh.vertex(_lerp(path[1],path[2],.37),(0.,0.,1.),tint,weights[2],(.5,.46))
    for sign in (-1,1):
        p=_add(_lerp(path[1],path[2],.51),_scale(lateral,sign*length*.395))
        p=_add(p,(0.,0.,-length*.23))
        n=_add((0.,0.,1.),_scale(lateral,.83*sign))
        wing=mesh.vertex(p,n,_scale(tint,.84),min(1.,weights[2]+.18),(.5+.35*sign,.55))
        if sign>0:
            mesh.faces.extend(((start,centre,wing),(centre,end,wing)))
        else:
            mesh.faces.extend(((start,wing,centre),(centre,wing,end)))


def _fir(lod):
    mesh = _Mesh()
    if lod==3:
        _horizon_trunk(mesh)
    else:
        _trunk(mesh, lod)
    if lod < 2:
        _foot(mesh, lod)
    # All LODs consume the same sequence. Interior gaps, missing boughs and
    # upturned leaders survive simplification around a common woody skeleton.
    rng = Random(94731)
    rnd = rng.uniform
    for layer in range(17):
        h = 181+layer*48+rnd(-12, 12)
        count = rng.randint(5, 7) if layer < 12 else rng.randint(4, 6)
        for j in range(count):
            z = h+rnd(-19, 19)
            f = (z-140)/870
            a = layer*2.4+tau*j/count+rnd(-.24, .24)
            length = (16+203*(1-f)**.79)*rnd(.68, 1.19)
            if rng.random() < .09:
                length *= .46
            drop = length*rnd(-.34, -.07)+38*f
            bow = rnd(-.17, .17)
            bend = rnd(.055, .15)*length
            trunk = _stem_weight(z)
            strength = rnd(.43, .66)
            path, weights = [], []
            for u in (0., .36, .72, 1.):
                p = _offset(_axis(z), a+bow*u, length*u, u*drop-bend*4*u*(1-u))
                path.append(p)
                weights.append(trunk+strength*u*u)
            if lod < 2:
                radius = 1.1+length*.011
                _limb(mesh, path, a, (radius, radius*.64, radius*.37, .32),
                      weights, 4 if not lod else 3)
            elif lod==2:
                _far_limb(mesh, path, a, weights)
            tint = _scale((.034+.025*f, .094+.053*f, .055+.021*f), rnd(.71, 1.20))
            if lod==3:
                _horizon_spray(mesh,path,a,length,tint,weights)
            shoots = 10 if length > 123 else (8 if length > 65 else 6)
            for k in range(shoots+1):
                # Interpolate the actual parent segment and its wind weight.
                u = .12+.77*(k+rnd(-.32, .32))/shoots
                seg = min(2, int(u/.36))
                t = (u-.36*seg)/(.28 if seg == 2 else .36)
                start = _lerp(path[seg], path[seg+1], t)
                hinge = weights[seg]*(1-t)+weights[seg+1]*t
                heading = a+bow*u+(-1 if k%2 else 1)*rnd(.47, 1.27)
                reach = length*(.50-.30*u)*rnd(.77, 1.23)
                descent = reach*rnd(-.99, .05)+14*f
                if k == shoots:
                    heading, descent = a+bow, reach*.46
                tip = _offset(start, heading, reach, descent)
                width = reach*rnd(.175, .305)
                shade = _scale(tint, rnd(.74, 1.23)*(.84+.30*u))
                arch=reach*rnd(.03,.19)
                flex=min(1.,hinge+rnd(.21,.46))
                seed=rng.getrandbits(32)
                if lod<3:
                    _needles(mesh,lod,start,tip,heading,width,arch,shade,hinge,flex,seed)
    return mesh


def _dynamic(shape):
    buffers = ue.GeometryScriptSimpleMeshBuffers(
        vertices=[ue.Vector(*v) for v in shape.points],
        triangles=[ue.IntVector(*v) for v in shape.faces],
        normals=[ue.Vector(*v) for v in shape.normals],
        vertex_colors=[ue.LinearColor(*v) for v in shape.colors],
        uv0=[ue.Vector2D(*v) for v in shape.uv])
    dynamic = ue.DynamicMesh()
    ue.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic, buffers)
    return dynamic


def create_fir(distant=False):
    """Return SM_Fir without modifying existing meshes or materials."""
    path = ROOT + ("/SM_FirRange" if distant else "/SM_Fir")
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if not isinstance(existing, ue.StaticMesh):
            raise RuntimeError("Occupied path " + path)
        return existing
    material = assets.load_asset(ROOT + "/M_BreezeSpruce")
    if not isinstance(material, ue.MaterialInterface):
        raise RuntimeError("Expected M_BreezeSpruce")
    lods = []
    sizes=[1.,.40,.115,.048] if distant else [1.,.40,.115]
    for level in range(len(sizes)):
        shape = _fir(level)
        lods.append(_dynamic(shape))
        ue.log(f"FIR LOD{level} triangles={len(shape.faces)}")
    options = ue.GeometryScriptCreateNewStaticMeshAssetOptions(
        enable_collision=False, enable_nanite=False, enable_recompute_tangents=True)
    mesh, status = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(
        lods, path, options)
    if not mesh:
        raise RuntimeError(f"Creation failed {path}: {status}")
    mesh.set_material(0, material)
    for direction in ("positive", "negative"):
        mesh.set_editor_property(direction+"_bounds_extension", ue.Vector(20, 20, 0))
    editor = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    if editor.get_lod_count(mesh) != len(sizes) or not editor.set_lod_screen_sizes(mesh,sizes):
        raise RuntimeError("Check fir detail levels")
    if not assets.save_loaded_asset(mesh, False):
        raise RuntimeError("Could not save " + path)
    return mesh
