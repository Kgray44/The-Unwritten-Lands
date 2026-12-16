"""Create original, editable grove assets once in a rendered Unreal 5.9 editor.

Geometry Script is needed only at creation. Each mesh uses one material slot.
Vertex RGB carries the palette and alpha is local flexibility. Units are cm.
"""
from math import cos, sin, sqrt, tau
from random import Random

import unreal as ue


ROOT = "/Game/UnwrittenLands/Environment"


def _add(a, b):
    return tuple(x+y for x, y in zip(a, b))


def _scale(a, s):
    return tuple(x*s for x in a)


def _offset(origin, angle, distance, height):
    return _add(origin, (cos(angle)*distance, sin(angle)*distance, height))


def _unit(v):
    return _scale(v, 1 / sqrt(sum(x*x for x in v)))


class _Mesh:
    def __init__(self):
        self.points, self.faces, self.colors, self.normals, self.uv = [], [], [], [], []

    def vertex(self, point, normal, shade, weight, uv):
        self.points.append(point)
        self.normals.append(_unit(normal))
        self.colors.append((*shade, weight))
        self.uv.append(uv)
        return len(self.points)-1

    def column(self, rings):
        # Clockwise from outside, with a duplicated seam for the bark UVs.
        for lower, upper in zip(rings, rings[1:]):
            for a, b, c, d in zip(lower, lower[1:], upper, upper[1:]):
                self.faces.extend([(a, c, b), (b, c, d)])

    def spray(self, start, end, angle, width, arch, rgb, weight, blade=False, root=0.0):
        # Narrow ridged fans make a crooked central rib and drooping edges.
        right = (-sin(angle), cos(angle), 0)
        prev = None
        for t, span in ((0, 0.38), (0.46, 1.0), (0.78, 0.59)):
            center = _add(_scale(start, 1-t), _scale(end, t))
            center = _add(center, (0, 0, arch*4*t*(1-t)))
            row = []
            for side in ((-1, 1) if blade else (-1, 0, 1)):
                point = _add(center, _scale(right, span*width*side))
                if not blade:
                    point = _add(point, (0, 0, -abs(side)*width*0.58*span))
                normal = _add(_scale(right, side*0.45), (0, 0, 1))
                if blade:
                    normal = _add(normal, (-cos(angle), -sin(angle), -0.37))
                row.append(self.vertex(point, normal, _scale(rgb, 0.53+0.65*t),
                                       weight*(t*t if blade else root+(1-root)*t),
                                       (0.5+0.5*side, t)))
            if prev:
                for a, b, c, d in zip(prev, prev[1:], row, row[1:]):
                    self.faces.extend([(a, b, c), (b, d, c)])
            prev = row
        tip = self.vertex(end, (0, 0, 1), _scale(rgb, 1.28), weight, (0.5, 1.0))
        self.faces.extend((a, b, tip) for a, b in zip(prev, prev[1:]))


def _spruce():
    rng, mesh = Random(7312), _Mesh()
    rnd = rng.uniform

    def axis(h):
        return (0.02*h + 3*sin(h*0.011), -0.009*h, h)

    rings = []
    for z, radius in ((-52, 32), (0, 25), (36, 17), (190, 14), (390, 11),
                      (580, 8), (720, 6), (850, 4), (945, 2), (999, 0.35)):
        ring = []
        for j in range(17):
            a = tau*j/16
            r = radius*(1+0.095*cos(7*a)+0.065*sin(5*a))
            bark = _scale((0.112, 0.056, 0.031), 0.93+0.28*sin(5*a+0.001*z))
            ring.append(mesh.vertex(_offset(axis(z), a, r, 0), (cos(a), sin(a), 0.05),
                                    bark, 0, (j/16, z/100)))
        rings.append(ring)
    mesh.column(rings)
    # Irregular whorls. Each primary bough carries alternating shorter fans.
    for layer in range(17):
        h = 165 + layer*49
        fraction = (h-165)/835
        count = 6 if layer < 12 else 5
        for j in range(count):
            angle = layer*2.4 + tau*j/count + rnd(-0.27, 0.27)
            z = h+rnd(-20, 20)
            base = axis(z)
            length = (19 + 191*(1-fraction)**0.79)*rnd(0.73, 1.16)
            delta = length*rnd(-0.39, -0.16) + 41*fraction
            tip = _offset(base, angle, length, delta)
            tint = _scale((0.034+0.017*fraction, 0.105+0.037*fraction, 0.061),
                          rnd(0.63, 1.17))
            flex = rnd(0.56, 0.96)
            mesh.spray(base, tip, angle, length*0.144, length*0.045, tint, flex)
            for k in range(5 if layer < 13 else 3):
                t = 0.16 + k*0.13
                joint = _offset(base, angle, t*length, t*delta + length*0.18*t*(1-t))
                bearing = angle + (-1 if k%2 else 1)*rnd(0.58, 1.04)
                reach = length*(0.56-0.37*t)*rnd(0.75, 1.12)
                end = _offset(joint, bearing, reach, reach*rnd(-0.72, 0.13))
                mesh.spray(joint, end, bearing, reach*0.33, reach*0.16,
                           _scale(tint, rnd(0.68, 1.25)), flex, root=t)
    return mesh


def _boulder():
    rng, mesh = Random(422), _Mesh()
    rings = []
    # Weathered, tilted beds with independent fracture planes at the rim.
    for z, radius, nz in ((-62, 0.65, -0.6), (-13, 1, -0.18), (19, 0.97, 0.12),
                          (58, 0.84, 0.48), (81, 0.60, 0.86), (88, 0.27, 0.98)):
        ring = []
        for j in range(19):
            a = tau*j/18
            r = radius*(1.0+0.103*sin(3*a)+0.052*cos(7*a+z*0.024))
            x, y = 103*r*cos(a), 81*r*sin(a)
            p = x+z*0.18, y, z+0.18*x-0.067*y+5*sin(5*a+z*0.13)
            normal = (cos(a)*(1-abs(nz))-0.17, sin(a)*(1-abs(nz))+0.06, nz)
            tint = (0.175, 0.182, 0.189) if z < 60 else (0.203, 0.212, 0.163)
            ring.append(mesh.vertex(p, normal, _scale(tint, rng.uniform(0.57, 1.26)),
                                    0, (j/18, z/170)))
        rings.append(ring)
    mesh.column(rings)
    cap = mesh.vertex((16, 0, 92), (-0.17, 0.06, 1), (0.24, 0.22, 0.17), 0, (0.5, 1))
    mesh.faces.extend((a, cap, b) for a, b in zip(rings[-1], rings[-1][1:]))
    return mesh


def _grass():
    rng, mesh = Random(751), _Mesh()
    rnd = rng.uniform
    for clump in range(5):
        center = _offset((0, 0, -6), clump*2.4, 0 if not clump else rnd(10, 23), 0)
        for j in range(9):
            a = tau*j/9 + rnd(-0.47, 0.47)
            start = _offset(center, a, rnd(0, 5), 0)
            end = _offset(start, a, rnd(5, 22), rnd(25, 51))
            color = (0.29, 0.244, 0.071) if j == 0 else (0.133, 0.211, 0.044)
            mesh.spray(start, end, a, rnd(0.56, 1.26), rnd(1.1, 4.6),
                       _scale(color, rnd(0.72, 1.35)), rnd(0.66, 1.0), blade=True)
    return mesh


_WIND = """
float speed = length(WindVelocity.xy);
float2 dir = WindVelocity.xy / max(0.001, speed);
float along = dot(PositionCm.xy, dir)*0.01;
float t = ClockSeconds + TimeOffset - along/12.0;
float pulse = 0.63 + 0.27*sin(t*1.8) + 0.10*sin(t*4.8 + PositionCm.z*0.02);
float amount = saturate(speed/12.0) * (1.0 + saturate(GustStrength)*0.6);
return float3(dir * pulse * amount * Flex * clamp(BendCm, 0, 12), 0);
"""


def _material(kind, bend):
    name = "M_" + kind
    path = ROOT + "/" + name
    if ue.EditorAssetLibrary.does_asset_exist(path):
        return ue.EditorAssetLibrary.load_asset(path)
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, ROOT, ue.Material, ue.MaterialFactoryNew())
    lib = ue.MaterialEditingLibrary
    lib.set_base_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, True)
    mat.set_editor_property("two_sided", bool(bend))

    def node(cls, **attrs):
        value = lib.create_material_expression(mat, getattr(ue, "MaterialExpression"+cls))
        for attr, setting in attrs.items():
            value.set_editor_property(attr, setting)
        return value

    def shader(label, code, target, **inputs):
        custom = node("Custom", description=label, code=code)
        for pin, (source, output) in inputs.items():
            lib.add_custom_input(custom, pin)
            if not lib.connect_material_expressions(source, output, custom, pin):
                raise RuntimeError(f"Cannot connect {path} input {pin}")
        if not lib.connect_material_property(custom, "", target):
            raise RuntimeError(f"Cannot connect {path} output {target}")

    def param(key, default):
        if isinstance(default, tuple):
            return node("VectorParameter", parameter_name=key,
                        default_value=ue.LinearColor(*default, 1)), ""
        return node("ScalarParameter", parameter_name=key, default_value=default), ""

    vertex = node("VertexColor")
    position = node("WorldPosition")
    shader("Local palette", """
float3 p = PositionCm.xyz*0.01;
float grain = sin(dot(p,float3(9.1,7.4,11.8)) + sin(p.z*6.2+p.y*17.7));
return saturate(Palette.rgb*Tint.rgb*(0.85+0.29*Variation+0.12*grain));
""", ue.MaterialProperty.MP_BASE_COLOR, Palette=(vertex, ""), PositionCm=(position, ""),
           Tint=param("Tint", (1, 1, 1)), Variation=(node("PerInstanceRandom"), ""))
    if not lib.connect_material_property(*param("Roughness", 0.82), ue.MaterialProperty.MP_ROUGHNESS):
        raise RuntimeError(f"Cannot set roughness for {path}")
    if bend:
        shader("Wind response", _WIND, ue.MaterialProperty.MP_WORLD_POSITION_OFFSET,
               PositionCm=(position, ""), Flex=(vertex, "A"), ClockSeconds=(node("Time"), ""),
               WindVelocity=param("WindVelocity", (5, 2, 0)), GustStrength=param("GustStrength", 0.0),
               TimeOffset=param("TimeOffset", 0.0), BendCm=param("BendCm", bend))
    lib.layout_material_expressions(mat)
    errors = lib.recompile_material(mat)
    if errors or not ue.EditorAssetLibrary.save_loaded_asset(mat, False):
        raise RuntimeError(f"Material failed {path}: {errors}")
    return mat


def _asset(kind, generate, bend=0):
    path = ROOT + "/SM_" + kind
    if ue.EditorAssetLibrary.does_asset_exist(path):
        existing = ue.EditorAssetLibrary.load_asset(path)
        if not isinstance(existing, ue.StaticMesh):
            raise RuntimeError("Occupied asset path " + path)
        return existing
    material = _material(kind, bend)
    shape = generate()
    buffers = ue.GeometryScriptSimpleMeshBuffers(
        vertices=[ue.Vector(*v) for v in shape.points],
        triangles=[ue.IntVector(*v) for v in shape.faces],
        normals=[ue.Vector(*v) for v in shape.normals],
        vertex_colors=[ue.LinearColor(*v) for v in shape.colors],
        uv0=[ue.Vector2D(*v) for v in shape.uv])
    dynamic = ue.DynamicMesh()
    ue.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic, buffers)
    options = ue.GeometryScriptCreateNewStaticMeshAssetOptions(
        enable_collision=False, enable_nanite=False, enable_recompute_tangents=True)
    mesh, status = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
        dynamic, path, options)
    if not mesh:
        raise RuntimeError(f"Creation failed {path}: {status}")
    mesh.set_material(0, material)
    if bend:
        for direction in ("positive", "negative"):
            mesh.set_editor_property(direction+"_bounds_extension", ue.Vector(20, 20, 0))
    if not ue.EditorAssetLibrary.save_loaded_asset(mesh, False):
        raise RuntimeError("Could not save " + path)
    ue.log(f"GROVE {path} authored triangles {len(shape.faces)}")
    return mesh


def create_grove_art():
    """Return spruce, boulder and grass static meshes without replacing assets."""
    return _asset("Spruce", _spruce, 8.0), _asset("Boulder", _boulder), _asset("Grass", _grass, 6.0)
