"""V8 derivative. A folded rock section in place of continuous line cuts."""
if __package__:
    from . import Surfaces, Watershed
    from .Ridge import reviewed
else:
    import Surfaces
    import Watershed
    from Ridge import reviewed

BASE = "e968ea9619ec46c95e0013f0a51521e641174794932ccfb0be0d68540ba8442a"
PARAMS = {"SectionM": 24., "SectionRelief": .91}
# Strike and joint axes, Terra dip z + .09*x - .118*y. The projected
# area against the actual smooth normal chooses which section survives.
AXES = ((1., .32, -.17), (-.32, 1., .14))
DIP = (.09, -.118, 1.)


def chart(index):
    weight = "vfA" if index == 0 else "1.-vfA"
    offset = ".37,.21" if index == 0 else ".68,.87"
    return f"""
        [branch] if ({weight}>0.)
        {{
            float w = {weight};
            float3 u = vfU{index};
            float2 q = float2(dot(p,u),dot(p,vfD));
            // World warp with an analytic Jacobian. Neither the phase
            // nor the gradient basis is tied to distance or view angle.
            float3 du = .187*u+.093*vfD, dv = -.137*u+.269*vfD;
            float2 fold, rate;
            sincos(float2(dot(p,du),dot(p,dv)),fold,rate);
            q += float2(.88,.52)*fold;
            float3 a = u+.88*rate.x*du;
            float3 b = vfD+.52*rate.y*dv;
            float2 x = float2(dot(vcDx,a),dot(vcDx,b))*vfInv;
            float2 y = float2(dot(vcDy,a),dot(vcDy,b))*vfInv;
            float2 st = q*vfInv+float2({offset});
            float4 small = VfField.SampleGrad(VfFieldSampler,st,x,y);
            // A second, much larger, reflected exposure. Its layers
            // follow the same dip. Change the normal sign with the chart.
            float2 mirror = float2(-.437,.437);
            float4 large = VfField.SampleGrad(VfFieldSampler,st*mirror+float2(.17,.56),x*mirror,y*mirror);
            float2 tilt = small.rg*2.-1.;
            float2 slope2 = (large.rg*2.-1.)*float2(-1.,1.);
            float2 grad = .79*tilt*rsqrt(max(.28,1.-dot(tilt,tilt)))
                        + .59*slope2*rsqrt(max(.28,1.-dot(slope2,slope2)));
            veTilt += (a*grad.x+b*grad.y)*w;
            vfMatter += (.58*small.ba+.42*large.ba)*w;
        }}
"""


WALL = f"""
    float3 veTilt = 0.;
    [branch] if (veRegion>0.)
    {{
        float vfInv = rcp(max(SectionM,1.));
        float3 vfU0 = normalize(float3{AXES[0]});
        float3 vfU1 = normalize(float3{AXES[1]});
        float3 vfD = normalize(float3{DIP});
        float2 vfCross = float2(dot(cross(vfU0,vfD),vcN),dot(cross(vfU1,vfD),vcN));
        float2 vfArea = vfCross*vfCross;
        float vfA = smoothstep(.225,.775,vfArea.x/max(1.e-6,vfArea.x+vfArea.y));
        float2 vfMatter = 0.;
        {chart(0)}
        {chart(1)}
        // No directional light in the relief map. The normal rotates
        // with the island tangent frame and live rain still fills hollows.
        veTilt *= 1.52*veRegion*clamp(SectionRelief,0.,1.5);
        float vfCleft = saturate(2.4*(.938-vfMatter.y));
        vcSplit = lerp(vcSplit,saturate(Bedding)*vfCleft,veRegion);
        vcPack.r *= lerp(1.,vfMatter.y,veRegion);
        vcPack.g += veRegion*(.052*vfCleft+.044*(.5-vfMatter.x));
        vdValue *= lerp(1.,clamp(.36+1.17*vfMatter.x,.42,1.41),veRegion);
    }}
"""


def derive(source):
    swap = Surfaces.replace_once
    code = swap(reviewed(source,BASE), Watershed.WALL, WALL)
    # The old yellow plane was prominent under the actual morning sun.
    # Leave soil, shingle, exposure and the Five Faces alone. Change only
    # the exposed rock reflectance and bridge the old distant sward gap.
    key = "vcRockColor *= lerp(float3(1.,1.,1.),veMineral,veRegion);"
    code = swap(code,key,"""float3 vfStone = veSandstone*float3(1.06,.985,.932)
                   + veSlate*float3(.69,.79,.89)+veQuartz*float3(.988,1.035,1.11);
    vcRockColor *= lerp(float3(1.,1.,1.),vfStone,veRegion);""")
    return swap(code,"veEarth*smoothstep(.055,.21,footprint)", "veEarth*(1.-veNear)")
