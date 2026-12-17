"""Hill road clothes in cm, authored in a dedicated UE 5.9 editor session.

Run -unattended -AuthorHillOutfit with -ExecutePythonScript pointing here.
SM_* and M_HillCloth are the editable originals. A fresh checkout can bind
these to its own installed mannequin without republishing its SK_* assets.
Existing assets are preserved. No map/level, source character or Rig writes.
"""
from math import cos, sin, pi, tau, sqrt, exp, copysign, dist

ROOT = "/Game/UnwrittenLands/Characters/Tailor"
RIG = "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"

# Fabric ids in UV1.x. UV1.y stores brushed edges, wear and fold shading.
WOOL, FLAX, BREECHES, BRAID, HIDE, WAX, SOLE, BRASS, THREAD = range(9)


def mix(a, b, t):
    return a + (b-a)*t


def sample(table, x):
    """Interpolate a hand-set sequence of cross sections."""
    for a, b in zip(table, table[1:]):
        if x <= b[0]:
            t = max(0, (x-a[0])/(b[0]-a[0]))
            return [mix(u, v, t) for u, v in zip(a[1:], b[1:])]
    return table[-1][1:]


def signpow(x, power):
    return copysign(abs(x)**power, x)


def plus(a, b, scale=1):
    return tuple(v + scale*w for v, w in zip(a, b))


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def unit(a):
    n = sqrt(sum(k*k for k in a))
    assert n > 1e-7, a
    return tuple(k/n for k in a)


def delta(a, b):
    return plus(a, b, -1)


def steps(a, b, count):
    return [mix(a, b, i/count) for i in range(count+1)]


class Cloth:
    """Each patch has its own cut line and UVs following the grain of the piece."""
    def __init__(self, lod):
        self.lod = lod
        self.p, self.n, self.f, self.uv, self.data = [], [], [], [], []

    def grid(self, rows, color, closed=True, reverse=False):
        # Row vertices are (position, dye). Duplicated seam shares the same normal.
        w = len(rows[0])
        first = len(self.p)
        v = 0.
        for j, row in enumerate(rows):
            prev = rows[max(j-1, 0)]
            after = rows[min(j+1, len(rows)-1)]
            if j:
                v += sum(dist(p[0], q[0]) for p, q in zip(row, prev))/w
            u = 0.
            for i, (pos, tone) in enumerate(row):
                lo = i-1 if i else (w-2 if closed else i)
                hi = i+1 if i < w-1 else (1 if closed else i)
                a = delta(row[hi][0], row[lo][0])
                b = delta(after[i][0], prev[i][0])
                self.n.append(unit(cross(a, b) if reverse else cross(b, a)))
                self.p.append(pos)
                if i:
                    u += dist(pos, row[i-1][0])
                self.uv.append((u*.01, v*.01))
                self.data.append((color, tone))
                if j and i:
                    t = first+j*w+i
                    for face in ((t-w-1, t-w, t-1), (t-w, t, t-1)):
                        self.f.append(face[::-1] if reverse else face)

    def cut(self, profile, heights, color, segments=40, lo=-pi, hi=pi, reverse=False, split=False):
        angles = steps(lo, hi, max(8, segments >> self.lod))
        self.grid([[profile(z, a) for a in angles] for z in heights], color,
                  not split and abs(hi-lo-tau) < 1e-5, reverse)

    def cord(self, path, radius, color, count=6, tone=1.):
        """Raised piping, lacing and cast metal. Transport the frame along the line."""
        rows = []
        axis = None
        angles = steps(-pi, pi, max(4, count >> self.lod))
        for j, p in enumerate(path):
            tangent = unit(delta(path[min(len(path)-1, j+1)], path[max(0, j-1)]))
            if axis is None:
                axis = (0, 0, 1) if abs(tangent[2]) < .9 else (0, 1, 0)
            side = unit(cross(tangent, axis))
            axis = unit(cross(side, tangent))
            rows.append([(plus(plus(p, axis, radius*sin(a)), side, radius*cos(a)), tone)
                         for a in angles])
        self.grid(rows, color)

    def button(self, center, radii, color, tone=1., power=.88):
        # Soft bevels on the frame, welt and rivet heads.
        def outline(t, a):
            rx, ry, rz = radii
            r = signpow(cos(t), power)
            pos = rx*r*signpow(sin(a), power), ry*r*signpow(cos(a), power), rz*signpow(sin(t), power)
            return plus(center, pos), tone*(.91+.09*sin(t))
        self.cut(outline, steps(-1.54, 1.54, 7 if not self.lod else 4), color, 12)

# Cloth patterns in garment UVs. The tiny diagonal rib and leather pores fade out
# before Nyquist, while larger traces of fulling and hand-dye remain readable.
SURFACE = """
float k = floor(Cut.x+.5);
float3 base = k<.5 ? Madder.rgb : k<1.5 ? Linen.rgb : k<2.5 ? Slate.rgb :
              k<3.5 ? Braid.rgb : k<4.5 ? Leather.rgb : k<5.5 ? Edge.rgb :
              k<6.5 ? Sole.rgb : k<7.5 ? Metal.rgb : Thread.rgb;
float2 cm = Grain.xy * 100.;
float pixel = max(fwidth(cm.x), fwidth(cm.y));
float detail = 1.-smoothstep(.035,.16,pixel);
float coarse = 1.-smoothstep(.4,1.6,pixel);
float mid = 1.-smoothstep(.1,.55,pixel);
float2 n = cm*float2(1.3,.74);
float2 h = floor(n);
float3 p = frac(h.xyx*float3(.1031,.1030,.0973));
p += dot(p,p.yzx+33.33);
float fleck = frac((p.x+p.y)*p.z)-.5;
float weave = sin(24.*cm.x)*sin(26.*cm.y) + .5*sin(18.*cm.x+19.*cm.y);
float tide = sin(1.42*cm.y+2.1*sin(.82*cm.x))+.55*sin(1.98*cm.x+.52*cm.y);
float skin = step(3.5,k)*step(k,6.5);
float wear = .047*tide*coarse + fleck*.106*mid + detail*lerp(.112*weave,.17*fleck,skin);
if (k == 3.) {
    float chevron = abs(frac(cm.x*.4)-.5)*1.26;
    float zig = abs(frac(cm.y*.75+chevron)-.5);
    base = lerp(base,Thread.rgb,mid*.74*(1.-smoothstep(.045,.118,zig)));
}
"""

# This is shared by base color and roughness. The original material keeps
# its aggregate channel, including on machines without the local boot rig.
HILL_WATER = """
float water = lerp(saturate(Wading),saturate(Rain),smoothstep(34.,44.,Rest.z));
"""
TRACK_WATER = """
// The rig faces +Y. Bind-pose X identifies each foot through a crossover step.
float footWet = Rest.x > 0. ? LeftWet : RightWet;
float amount = saturate(footWet < 0. ? Wading : footWet);
// The welt and sole hold water longest. Ease into the rain-damp breeches.
float shaft = smoothstep(1.6,34.,Rest.z);
float water = lerp(amount*(1.-.18*shaft),saturate(Rain),smoothstep(34.,44.,Rest.z));
"""
WELT_WATER = """
// Reference-pose heights in cm keep the tide line on the hide as it flexes.
float footWet = Rest.x > 0. ? LeftWet : RightWet;
float amount = saturate(footWet < 0. ? Wading : footWet);
float markCm = Rest.x > 0. ? Levels.r : Levels.g;
float uneven = .32*sin(Rest.x*2.26+Rest.y*.43)+.18*sin(Rest.y*3.14);
float above = smoothstep(markCm-.8,markCm+3.4,Rest.z-.45+uneven);
float damp = saturate(Rain);
float water = lerp(max(amount,damp),damp,above);
water = lerp(water,damp,smoothstep(34.,44.,Rest.z));
"""
FINISH = """
float wet = water*(1.-.13*coarse*tide*(1.-water));
return saturate(base * Cut.y * (1.+wear) * (1.-(k == 7. ? .11 : lerp(.44,.36,skin))*wet));
"""

RELIEF = """
float2 cm = Grain.xy*100.;
float fade = 1.-smoothstep(.022,.13,max(fwidth(cm.x),fwidth(cm.y)));
float2 rib = cos(cm*float2(24,26)) * sin(cm.yx*float2(26,24));
float2 pore = sin(cm*23. + 3.*sin(cm.yx*11.));
float2 finish = Cut.x<3.5 ? .18*rib : Cut.x<6.5 ? .074*pore : .015*rib;
return normalize(float3(fade*finish,1.));
"""


def material(u, *, track_leather=False, welt=False):
    track_leather = track_leather or welt
    name = "M_WeltLeather" if welt else "M_TrackLeather" if track_leather else "M_HillCloth"
    assets = u.EditorAssetLibrary
    if assets.does_asset_exist(ROOT+"/"+name):
        if track_leather:
            raise RuntimeError("Preserving existing "+name)
        return assets.load_asset(ROOT+"/"+name)
    lib = u.MaterialEditingLibrary
    m = u.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT, u.Material, u.MaterialFactoryNew())
    m.set_editor_property("two_sided", True)
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    lib.set_base_material_usage(m, u.MaterialUsage.MATUSAGE_SKELETAL_MESH, True)

    def node(kind, **args):
        expr = lib.create_material_expression(m, getattr(u, "MaterialExpression"+kind))
        for key, value in args.items():
            expr.set_editor_property(key, value)
        return expr

    def scalar(label, default=0.):
        return node("ScalarParameter", parameter_name=label, default_value=default)

    def dye(label, *rgb):
        return node("VectorParameter", parameter_name=label, default_value=u.LinearColor(*rgb, 1.))

    def output(prop, label, code, **pins):
        expr = node("Custom", description=label, code=code)
        for pin, source in pins.items():
            lib.add_custom_input(expr, pin)
            assert lib.connect_material_expressions(source, "", expr, pin)
        assert lib.connect_material_property(expr, "", prop)

    rest = node("VertexInterpolator")
    assert lib.connect_material_expressions(node("PreSkinnedPosition"), "", rest, "")
    rain, wading = scalar("FabricWetness"), scalar("BootWetness")
    wet_inputs = dict(Rest=rest, Rain=rain, Wading=wading)
    water = HILL_WATER
    if track_leather:
        water = TRACK_WATER
        wet_inputs.update(LeftWet=scalar("LeftBootWetness", -1.),
                          RightWet=scalar("RightBootWetness", -1.))
        if welt:
            water = WELT_WATER
            wet_inputs["Levels"] = dye("WaterHeightCm",44.,44.,0.)
    uv = node("TextureCoordinate")
    data = node("TextureCoordinate", coordinate_index=1)
    mp = u.MaterialProperty
    output(mp.MP_BASE_COLOR, "Fulling and dye", SURFACE + water + FINISH, Grain=uv, Cut=data,
           Madder=dye("Russet", .276, .078, .036),
           Linen=dye("Flax", .442, .332, .213), Slate=dye("Breeches", .067, .066, .055),
           Braid=dye("Braid", .077, .043, .027), Leather=dye("Oxhide", .103, .038, .016),
           Edge=dye("Buffed leather", .19, .075, .029), Sole=dye("Sole", .038, .021, .012),
           Metal=dye("Old brass", .54, .307, .091), Thread=dye("Thread", .461, .261, .095),
           **wet_inputs)
    output(mp.MP_NORMAL, "Twill and pores", RELIEF, Grain=uv, Cut=data)
    output(mp.MP_METALLIC, "Brass fittings", "return .82*step(abs(Cut.x-7.),.25);", Cut=data)
    output(mp.MP_ROUGHNESS, "Absorption and polish", water + """
float dry = Cut.x<3.5 || Cut.x>7.5 ? .86 : Cut.x>6.5 ? .38 : Cut.x<4.5 ? .59 : .5;
return clamp(dry-.27*water+.2*(1.-Cut.y),.22,.98);
""", Cut=data, **wet_inputs)
    output(mp.MP_OPACITY_MASK, "First person clearance", """
return lerp(1.,step(15.,distance(Eye,Point))*(1.-step(143.,Rest.z)),NearView);
""", Eye=node("CameraPositionWS"), Point=node("WorldPosition"), Rest=rest, NearView=scalar("NearView"))
    lib.layout_material_expressions(m)
    assert not lib.recompile_material(m)
    assert assets.save_loaded_asset(m, False)
    return m

def author(u):
    assets = u.EditorAssetLibrary
    edits = u.GeometryScript_MeshEdits
    copy = u.GeometryScript_AssetUtils
    create = u.GeometryScript_NewAssetUtils
    weights = u.GeometryScript_BoneWeights
    body = assets.load_asset(RIG)
    assert body
    options = u.GeometryScriptCopyMeshFromAssetOptions()
    source, outcome = copy.copy_mesh_from_skeletal_mesh(
        body, u.DynamicMesh(), options, u.GeometryScriptMeshReadLOD())
    assert weights.mesh_has_bone_weights(source)[-1], outcome
    mat = material(u)
    for name, pattern in (("HillTunic", tunic), ("HillBoots", boots)):
        static = ROOT+"/SM_"+name
        bound = ROOT+"/SK_"+name
        if assets.does_asset_exist(bound):
            u.log("EMBODY_TAILOR preserving "+bound)
            continue

        lods = []
        if assets.does_asset_exist(static):
            # A public checkout contains the editable patterns, not private
            # binding data. Read the real source LODs, retaining any edits.
            rest = assets.load_asset(static)
            count = u.get_editor_subsystem(u.StaticMeshEditorSubsystem).get_lod_count(rest)
            for level in range(count):
                slot = u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL, lod_index=level)
                mesh, outcome = copy.copy_mesh_from_static_mesh(rest, u.DynamicMesh(), options, slot)
                assert u.GeometryScript_MeshQueries.get_vertex_count(mesh), outcome
                lods.append(mesh)
        else:
            for level in (0, 1):
                garment = Cloth(level)
                pattern(garment)
                buffers = u.GeometryScriptSimpleMeshBuffers(
                    vertices=[u.Vector(*p) for p in garment.p],
                    triangles=[u.IntVector(*f) for f in garment.f],
                    normals=[u.Vector(*n) for n in garment.n],
                    uv0=[u.Vector2D(*t) for t in garment.uv],
                    uv1=[u.Vector2D(*t) for t in garment.data])
                mesh = u.DynamicMesh()
                edits.append_buffers_to_mesh(mesh, buffers)
                lods.append(mesh)
                u.log(f"EMBODY_TAILOR {name} lod={level} verts={len(garment.p)} tris={len(garment.f)}")
            rest_options = u.GeometryScriptCreateNewStaticMeshAssetOptions(
                enable_collision=False, enable_nanite=False, enable_recompute_tangents=True)
            rest, outcome = create.create_new_static_mesh_asset_from_mesh_lods(lods, static, rest_options)
            assert rest, outcome
            rest.set_material(0, mat)
            assert assets.save_loaded_asset(rest, False)

        for mesh in lods:
            weights.transfer_bone_weights_from_mesh(source, mesh)
            assert weights.mesh_has_bone_weights(mesh)[-1]
        sk_options = u.GeometryScriptCreateNewSkeletalMeshAssetOptions(
            enable_recompute_tangents=True, materials={"Cloth": rest.get_material(0)},
            use_mesh_bone_proportions=True)
        follower, outcome = create.create_new_skeletal_mesh_asset_from_mesh_lods(
            lods, body.get_editor_property("skeleton"), bound, sk_options)
        assert follower, outcome
        assert follower.get_editor_property("skeleton") == body.get_editor_property("skeleton")
        assert assets.save_loaded_asset(follower, False)
        u.log("EMBODY_TAILOR bound "+bound)

    u.log("EMBODY_TAILOR PASS")

# Fitting blocks in the reference pose, X transverse, +Y forward, Z up.
# Each line is height, half width, front/back half-depth, centre forward.
BODICE = [
    (76, 24., 17.8, 1.), (83, 23.3, 17.2, .95), (91, 21.4, 15.6, .95),
    (96, 19.2, 13., 1.15), (101, 16.7, 11.9, 1.65), (106, 15.6, 11.4, 2.3),
    (109, 16.2, 12.9, 2.5), (113, 16., 12.5, 2.5), (118, 16.9, 13., 2.3),
    (125, 18.6, 14.1, 2.1), (131, 19.5, 14., 1.6), (137, 19.9, 12.4, .35),
    (141, 20., 10.8, -.8), (145, 17.8, 9., -1.4), (148, 13., 8.35, -1.4),
    (150, 8.6, 7.6, -1.4), (153, 8.2, 7.9, -1.4)
]


def body(z, a, ease=0):
    w, d, f = sample(BODICE, z)
    hem = min(1., max(0., (100-z)/20))
    loose = min(1., abs(z-103)/6)
    # Radial folds below the belt and two families of diagonal compression
    # wrinkles where the fabric is gathered under the belt and arms.
    flutes = .50*sin(12*a+.11*z) + .31*sin(19*a+.23*z) + .22*sin(7*a-.17*z)
    bias = sin(1.36*z-4.7*sin(a+.18)+.6*cos(4*a)) + .43*sin(2*z+7*cos(a))
    tension = (.32 + .55*exp(-((z-111)/6)**2))*max(0., min(1., (139.-z)/7.))
    relief = loose*((.34+.7*hem)*flutes + tension*.55*bias)
    r = relief+ease
    x = (w+r)*signpow(sin(a), .91)
    y = f+(d+r)*signpow(cos(a), .91)
    z += hem*(.42*sin(4*a+.01*z)-2.2*max(0., -cos(a))) - .58*sin(a)*exp(-((z-103)/6)**2)
    return (x, y, z), .94+.12*relief-.17*exp(-((z-106)/1.5)**2)


def skirt(z, a, ease=0):
    # Offset front opening follows the skirt down; no bridge across the slit.
    vent = max(0., (90-z)/14)
    theta = a+vent*.155*(1.-a/pi)+.19
    return body(z, theta, ease)


def belt(g):
    def strap(z, a):
        bevel = .64-.36*(abs(z-103.5)/2.8)**3
        p, _ = body(z, a, bevel)
        return p, .91+bevel*.22
    g.cut(strap, [100.7, 101, 101.6, 104, 105.8, 106.15, 106.3], HIDE, 56)
    if not g.lod:
        for z in (101.1, 105.9):
            g.cord([strap(z, a)[0] for a in steps(-pi, pi, 56)], .14, WAX)

    # The buckle is a continuous brass casting with an independent tongue.
    def face(x, z, stand=0.):
        return x, 14.53-.014*x*x+.015*(z-103)+stand, z-.037*x
    casting = [face(4.18*signpow(sin(a), .45), 103.5+3.04*signpow(cos(a), .45), .32)
               for a in steps(0, tau, 22 if not g.lod else 14)]
    g.cord(casting, .39, BRASS, 8)
    g.cord([face(-4., 103.5, .35), face(.5, 103.5, .69), face(4.2, 103.5, .65)], .28, BRASS)
    for x in (-6.1, 5.9):
        g.cord([face(x, z, .16) for z in (100.6, 102., 105., 106.4)], .57, WAX, 8)
        if not g.lod:
            g.button(face(x, 103.5, .61), (.39, .19, .39), BRASS)

    # Asymmetric leather purse and folded flap suspended from the belt.
    def pouch(v, a):
        span, depth, base = sample([(0, 4.1, 1., 2.1), (1, 5.5, 2.7, 2.5),
                                    (5, 6., 3.35, 2.5), (10, 5.1, 2.3, 2.),
                                    (12, 4.7, .9, 1.6), (15, 4.5, .4, .1)], v)
        angle = -.92+.037*signpow(sin(a), .56)*span
        p, _ = body(90.+v, angle, base+depth*signpow(cos(a), .57))
        return p, .78+.12*cos(a)+.042*sin(11.*a)
    g.cut(pouch, [0, .25, 1, 2.4, 5., 7., 9.2, 10., 11.5, 12., 14., 15.], WAX, 20)

    def flap(v, a):
        h = 5.4+1.7*(a/1.36)**2+v
        p, _ = pouch(h, a)
        return plus(p, (-.35, .31, .04)), .92+.07*sin(a*2.)
    g.cut(flap, [0, .35, 2.5, 4., 5., 6., 7.], HIDE, 12, -1.36, 1.36)
    g.button(plus(flap(1.3, 0)[0], (-.2, .18, 0)), (.75, .7, .81), BRASS)
    if not g.lod:
        g.cord([flap(.4, a)[0] for a in steps(-1.36, 1.36, 14)], .14, WAX)


def placket(g):
    def binding(z, a):
        t = (z-130.)/19.
        p, _ = body(z, a*(.11+.13*t), .30)
        return p, .88+.09*abs(a)
    g.cut(binding, steps(130, 149, 12), BRAID, 12, -1., 1.)
    for s in (-1, 1):
        g.cord([binding(z, s)[0] for z in steps(130, 149, 14)], .26, WAX)
        for i in range(4):
            z = 131.5+i*3.3
            line = [plus(binding(z+3.3*t, .79*s*(1-2*t))[0], (0, .3+.06*s, 0))
                    for t in steps(0., 1., 5)]
            g.cord(line, .18, FLAX)
            if not g.lod:
                g.button(line[0], (.37, .28, .37), BRASS)

    # Folded standing collar, lined in flax and edged at the throat.
    def collar(z, a):
        return body(z-.83*max(0., cos(a)), a, .62-.04*(z-149)**2)
    g.cut(collar, [146.5, 147.3, 149., 150.3, 151.7, 152.2], WOOL, 36)
    g.cut(lambda z, a: body(z, a, -.1), [151., 152.4, 153.], FLAX, 36)
    g.cord([collar(152.2, a)[0] for a in steps(-pi, pi, 36)], .24, BRAID)


def tunic(g):
    g.cut(skirt, steps(76., 90., 11 if not g.lod else 6), WOOL, 64, 0, tau, split=True)
    g.cut(lambda z, a: body(z, a+.19),
          steps(90., 149., 48 if not g.lod else 24), WOOL, 64, 0, tau)
    g.cut(lambda z, a: skirt(z, a, .3), [76., 76.4, 77.2, 78., 78.45], BRAID, 64, 0, tau, split=True)
    for a in (0, tau):
        g.cord([skirt(z, a, .22)[0] for z in steps(76., 90., 10)], .21, BRAID)
    if not g.lod:
        for z in (76.1, 78.5):
            g.cord([skirt(z, a, .32)[0] for a in steps(0., tau, 64)], .13, THREAD)
    # Seat fills the gap behind the split hem as the legs diverge.
    g.button((0., 1., 88.), (15.8, 10.4, 9.6), BREECHES, .82, .8)
    belt(g)
    placket(g)
    for side in (-1, 1):
        sleeves(g, side)
        trousers(g, side)

# Section centres in the bent arm. Construct each ring in a plane normal
# to the forearm, then transport it through the elbow to the sleeve cap.
SLEEVE = [
    # z, transverse, forward, half-width, depth
    (105., 45.84, 14.82, 4.3, 4.72), (108., 43.35, 11.8, 4.6, 5.1),
    (110., 41.7, 9.82, 5.65, 5.91), (114., 38.34, 5.78, 6.32, 6.29),
    (117., 35.91, 2.65, 6.45, 6.28), (120., 33.38, -.26, 6.03, 5.87),
    (122., 31.9, -1.63, 6.22, 5.94), (126., 28.84, -1.94, 6.48, 6.24),
    (130., 25.8, -2., 7., 6.75), (136., 21.26, -2.22, 7.44, 7.14),
    (142., 16.7, -2.48, 7.47, 7.09), (145., 14.6, -2.38, 6.28, 6.),
    (148., 11.45, -2., 3.5, 3.5)
]


def sleeves(g, side):
    def sleeve(z, a, ease=0.):
        x, y, w, d = sample(SLEEVE, z)
        t = max(0., min(1., (z-113.)/15.))
        direction = unit((mix(-.5, -.603, t), mix(-.618, -.026, t), mix(.605, .796, t)))
        radial = unit(cross((0., 1., 0.), direction))
        forward = cross(direction, radial)
        elbow = exp(-((z-120.)/4)**2)
        roll = exp(-((z-112.)/4)**2)
        gather = min(1., max(0., (z-108.)/3))
        crease = .45*sin(1.6*z+2.9*sin(a)+side*.8) + .28*sin(2.1*z+3*cos(a))
        folds = gather*(.31*sin(8*a+.2*z) + (.45+elbow+.75*roll)*crease)
        position = plus((x, y, z), radial, (w+folds+ease)*sin(a))
        u, v, h = plus(position, forward, (d+folds+ease)*cos(a))
        return (side*u, v, h), .93+.14*folds

    reverse = side < 0
    g.cut(sleeve, steps(105., 148., 42 if not g.lod else 22), FLAX, 28, reverse=reverse)
    # Gathered linen under a separate short wool sleeve, with woven turnback.
    g.cut(lambda z, a: sleeve(z, a, 1.1),
          steps(126., 148., 16 if not g.lod else 8), WOOL, 28, reverse=reverse)
    g.cut(lambda z, a: sleeve(z, a, 1.32),
          [125.8, 126., 126.7, 127.45, 128.05], BRAID, 28, reverse=reverse)
    g.cut(lambda r, a: sleeve(125.8, a, r), [-.42, .5, 1.32], BRAID, 28, reverse=reverse)

    # Narrow protective cuff with burnished lip, inset facing and brass studs.
    g.cut(lambda z, a: sleeve(z, a, .61-.27*((z-107.)/2.1)**4),
          [104.9, 105.3, 106.1, 107., 108., 108.8, 109.1], HIDE, 28, reverse=reverse)
    g.cut(lambda r, a: sleeve(104.9, a, r), [-2.6, -.75, .34], HIDE, 28, reverse=reverse)
    if not g.lod:
        for z in (105.35, 108.7, 126., 128.1):
            radius = .56 if z < 120 else 1.32
            g.cord([sleeve(z, a, radius)[0] for a in steps(-pi, pi, 28)],
                   .145, WAX if z < 120 else THREAD)
        for z in (106.1, 107.9):
            g.button(sleeve(z, .67, .64)[0], (.4, .41, .44), BRASS)


LEG = [
    # z, transverse, forward, half-width, depth
    (31, 13.85, .2, 5.7, 6.4), (35, 13.7, .4, 6.1, 7.2),
    (37, 13.6, .65, 6.8, 7.7), (40, 13.5, .9, 6.6, 7.3),
    (45, 13.26, 1.5, 6.05, 6.8), (49, 13.1, 2., 6.4, 7.3),
    (53, 12.9, 2., 6.5, 7.4), (60, 12.55, 2.1, 7.6, 8.7),
    (67, 12.22, 2., 8.85, 9.9), (74, 11.85, 1.6, 9.4, 10.45),
    (81, 10.85, .85, 9.3, 10.1), (89, 9.5, .85, 9.35, 10.5)
]


def trousers(g, side):
    def leg(z, a):
        x, y, w, d = sample(LEG, z)
        k = exp(-((z-47.)/6)**2)+exp(-((z-37.)/4)**2)
        bend = .35*sin(1.44*z+4*sin(a+.06*z)) + .21*sin(2.2*z+3.2*cos(a))
        r = .2*cos(8*a-.16*z) + (.46+k)*bend
        p = side*(x+(w+r)*sin(a)), y+(d+r)*cos(a), z
        return p, .94+.13*r-.17*exp(-((z-75.)/4)**2)

    g.cut(leg, steps(31., 89., 42 if not g.lod else 20), BREECHES, 30, reverse=side < 0)
    if not g.lod:
        g.cord([leg(z, 1.6+.03*sin(.32*z))[0] for z in steps(33., 79., 36)],
               .16, BREECHES, tone=1.18)

# The shoe last narrows at the waist and rolls up at the toe. Heel stack,
# welt, vamp, instep, calf, cuff and fastening straps have separate profiles.
LAST = [
    # z, transverse, forward, half-width, depth, toe-out in radians
    (0., 15.68, 6.87, 5.62, 14.05, .145), (1., 15.68, 6.87, 5.86, 14.26, .145),
    (2.2, 15.68, 6.87, 5.87, 14.3, .145), (2.8, 15.68, 6.87, 5.57, 14.05, .145),
    (3.4, 15.68, 6.87, 5.58, 14.11, .145), (4.5, 15.62, 6.55, 5.52, 13.76, .145),
    (5.6, 15.55, 5.9, 5.36, 13.2, .145), (6.4, 15.38, 4.76, 5.15, 12.1, .145),
    (7.5, 15., 2.4, 4.97, 9.84, .145), (9., 14.81, 1.1, 4.9, 8.3, .12),
    (11., 14.62, .58, 4.83, 7.21, .1), (13., 14.51, .22, 5.05, 6.55, .08),
    (16., 14.4, .06, 4.91, 6.15, .06), (20., 14.28, -.25, 5.27, 6.43, .05),
    (25., 14.1, -.5, 6.1, 7.31, .04), (30., 13.91, -.16, 6.54, 7.64, .03),
    (33., 13.76, .23, 6.9, 7.92, .02), (35., 13.7, .38, 7.21, 8.21, .02),
    (36., 13.65, .5, 7.13, 8.14, .02)
]


def boots(g):
    for side in (-1, 1):
        boot(g, side)


def boot(g, side):
    def shoe(z, a, ease=0., scale=1.):
        x, y, w, d, yaw = sample(LAST, z)
        sole = min(1., max(0., (10.-z)/5))
        toe = max(0., cos(a))
        flex = .29*sin(2.14*z+2.9*sin(a+.6))+.19*sin(3.2*z+4.1*cos(a))
        r = flex*(exp(-((z-16.)/4.2)**2)+.22*exp(-((z-7.3)/1.5)**2))
        # Rounder on the inside of the foot, less under the arch.
        across = signpow(sin(a), 1.-.32*sole)*(w+r+ease)*scale
        along = signpow(cos(a), 1.-.17*sole)*(d+r+ease)*scale
        across *= 1.+sole*(.12*toe-.116*exp(-((along+3.)/4.)**2))
        across -= .74*sole*(toe**5)*scale
        forward = y+along*cos(yaw)-across*sin(yaw)
        outer = x+along*sin(yaw)+across*cos(yaw)
        z += sole*(1.11*toe**7+.53*exp(-((along+2.)/4.)**2))
        return (side*outer, forward, z), .96+.16*r-.08*max(0., -cos(a))

    reverse = side < 0
    g.cut(lambda s, a: shoe(.5, a, -.2, s), [.015, .24, .56, .92, 1.], SOLE, 36, reverse=reverse)
    g.cut(lambda z, a: shoe(z, a, .09*min(1., (z-.5)*5.)),
          [.5, .74, 1., 1.68, 1.93, 2.13], SOLE, 36, reverse=reverse)
    g.cut(lambda z, a: shoe(z, a, .33-.95*(z-2.42)**2),
          [2., 2.21, 2.42, 2.65, 2.86, 3.04], WAX, 36, reverse=reverse)
    g.cut(shoe, [2.67, 3.12, 3.9, 4.5, 5.1, 5.7, 6.4, 7., 7.5, 8.4, 9.3, 10.5] +
          steps(11., 36., 23 if not g.lod else 12), HIDE, 36, reverse=reverse)
    # Block heel and segmented tread. Wear is concentrated at the edge.
    p = shoe(.5, pi)[0]
    g.button(plus(p, (side*.57, 4.1, .08)), (4.49, 3.9, .62), SOLE, power=.33)
    if not g.lod:
        for i in range(4):
            g.button((side*(15.65+.42*i), 7.9+2.62*i, .53+.19*max(0., i-2)),
                     (4.92, 1.02, .46), SOLE, .86, .42)
        # Double-stitched toe overlay and the folded welt.
        for z in (2.14, 2.81):
            g.cord([shoe(z, a, .29)[0] for a in steps(-pi, pi, 36)], .115, SOLE)
        path = [shoe(3.+4.2*cos(a*1.21), a, .11)[0] for a in steps(-1.29, 1.29, 22)]
        g.cord(path, .155, WAX)
    # Sailor's turnback, with a raised upper edge and lower fold.
    def cuff(z, a):
        return shoe(z+.44*sin(a+.3), a, .48+.34*sin((z-30.)*.53))
    g.cut(cuff, [30., 30.28, 30.7, 32., 34.5, 35.5, 36.], WAX, 32, reverse=reverse)
    g.cut(lambda r, a: shoe(36.+.44*sin(a+.3), a, r),
          [.46, -.4, -1.77], WAX, 32, reverse=reverse)
    for z in (30.1, 35.94):
        g.cord([cuff(z, a)[0] for a in steps(-pi, pi, 32)], .24, HIDE)

    # Thong over the instep. Eyelets and collar buckles sit proud of the hide.
    for s in (-1, 1):
        g.cord([shoe(z, s*.59, .26)[0] for z in steps(6.8, 18., 12)], .29, WAX)
        for i in range(4):
            z = 7.3+i*2.5
            path = [shoe(z+2.5*t, s*.48*(1.-2*t), .34+.1*s)[0] for t in steps(0., 1., 5)]
            g.cord(path, .19, WAX)
            if not g.lod:
                g.button(path[0], (.29, .28, .29), BRASS)
    for z in (19.4, 27.7):
        def strap(h, a):
            return shoe(z+h+.76*sin(a), a, .51-.21*(h/1.09)**4)
        g.cut(strap, [-1.09, -.84, 0., .84, 1.09], WAX, 32, reverse=reverse)
        frame = [strap(1.53*signpow(cos(a), .56), .96+.28*signpow(sin(a), .56))[0]
                 for a in steps(0, tau, 16 if not g.lod else 10)]
        g.cord([plus(p, (side*.47, .31, 0)) for p in frame], .235, BRASS)
        if not g.lod:
            tongue = [plus(strap(0., a)[0], (side*.46, .31, 0)) for a in steps(.68, 1.24, 4)]
            g.cord(tongue, .14, BRASS)
            g.button(strap(0., .41)[0], (.31, .34, .32), BRASS)


if __name__ == "__main__":
    import traceback
    import unreal as ue

    args = ue.SystemLibrary.get_command_line().split()
    assert "-unattended" in args and "-AuthorHillOutfit" in args
    try:
        author(ue)
    except Exception:
        ue.log_error(traceback.format_exc())
        ue.log("EMBODY_TAILOR FAIL")
    finally:
        ue.SystemLibrary.quit_editor()
