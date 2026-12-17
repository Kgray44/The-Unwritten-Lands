"""Native Windward surface with a directional swell spectrum and crossing chop."""
from pathlib import Path
import re


def spectrum(pixel):
    header = Path(__file__).resolve().parents[1] / "Source/UnwrittenLands/CoastSwell.h"
    table = header.read_text().split("Spectrum[] = {", 1)[1].split("};", 1)[0]
    waves = [tuple(map(float, row.split(","))) for row in re.findall(r"{([^{}]+)}", table)]
    assert len(waves) == 16 and all(len(row) == 4 for row in waves)
    code = "" if pixel else """
float2 p = PositionCm.xy*.01;
float t = ClockSeconds + TimeOffset;
float depthM = 8.*saturate(VertexData.r);
"""
    code += """
float q = .76*saturate(Choppiness);
float scale = clamp(SwellGain,0.,2.)*smoothstep(0.,4.,depthM)*saturate(VertexData.b);
float raw=0.;
float2 travel=0.;
"""
    if pixel:
        code += "float xx=1., xy=0., yy=1., zx=0., zy=0.;\n"
    for i in range(0, len(waves), 4):
        code += "{\n"
        for name,col in zip(("wx","wy","amp","shift"),zip(*waves[i:i+4])):
            code += f"float4 {name}=float4({', '.join(map(str,col))});\n"
        code += """
float4 k=sqrt(wx*wx+wy*wy);
float4 phi=wx*p.x+wy*p.y-sqrt(9.81*k)*t+shift;
float4 s,c;
sincos(phi,s,c);
"""
        if pixel:
            code += """
float4 filterWave=saturate(1.25-.58*fwidth(phi));
s*=filterWave;
c*=filterWave;
"""
        code += """
raw+=dot(s,amp);
float4 shiftXY=c*amp/k;
travel+=float2(dot(shiftXY,wx),dot(shiftXY,wy));
"""
        if pixel:
            code += """
float4 derivative=q*scale*s*amp/k;
xx-=dot(derivative,wx*wx);
xy-=dot(derivative,wx*wy);
yy-=dot(derivative,wy*wy);
zx+=dot(c*amp,wx);
zy+=dot(c*amp,wy);
"""
        code += "}\n"
    code += """
float r2=(raw/.58)*(raw/.58);
float divisor=1.+r2*r2;
float limitHeight=rsqrt(sqrt(divisor));
"""
    if not pixel:
        return code + "return 100.*scale*float3(q*travel,raw*limitHeight);\n"
    return code + """
float det=xx*yy-xy*xy;
float2 slope=float2(yy*zx-xy*zy,xx*zy-xy*zx)*(scale*limitHeight/divisor)/max(.25,det);
float3 crest=clamp(float3(raw*2.3,travel.x*3.,travel.y*4.),-1.,1.);
float2 drift=3.*travel;
float compression=1.-smoothstep(.82,.925,det);
"""


# Packet phase is continuous in world space. Local wind changes the steepness
# and bends the wavefronts without restarting any band's clock.
CHOP = """
float2 localSea=uv+.31*drift+.64*wfWarp;
float4 tilt=float4(.43,-.21,.35,-.57)*wfShear+float4(.24,.51,-.61,.39)*wfShiver;
float4 patternA=float4(.58,.97,1.42,2.29);
float4 ax=float4(.64,.98,-.21,.47), ay=float4(.768,-.199,.978,-.883);
float4 phaseA=patternA*(ax*localSea.x+ay*localSea.y)-sqrt(9.81*patternA)*t+tilt;
float4 visibleBand=1.-smoothstep(.4,1.85,fwidth(phaseA));
float4 bends=sin(phaseA)*visibleBand;
float4 drive=cos(phaseA)*visibleBand;
float4 energyA=saturate(.55+.44*bends.wxyz+tilt*.44);
float4 chopA=drive*energyA*float4(.046,.041,.047,.038);
float2 chopXY=float2(dot(chopA,ax),dot(chopA,ay));
float4 bx=float4(.87,-.68,.51,.96), by=float4(-.493,-.733,.86,.28);
float4 patternB=float4(1.18,1.87,2.91,3.62);
float4 phaseB=patternB*(bx*localSea.x+by*localSea.y)-sqrt(9.81*patternB)*t
             +1.37*bends.yxwz-.68*drive.zwxy-tilt.ywzx+float4(2.8,4.9,.73,1.81);
float4 seenB=1.-smoothstep(.4,1.85,fwidth(phaseB));
float4 chopB=cos(phaseB)*seenB*saturate(.68-.45*drive.yzwx+tilt.zwxy*.51)*float4(.05,.041,.032,.024);
chopXY+=float2(dot(chopB,bx),dot(chopB,by));
float4 cx=float4(.17,.77,-.94,.31), cy=float4(-.985,.638,.341,.951);
float4 patternC=float4(2.16,2.58,3.95,5.7);
float4 phaseC=patternC*(cx*localSea.x+cy*localSea.y)-sqrt(9.81*patternC)*t
             +1.53*drive.wzxy+.68*bends.zxyw+tilt.zxyw+float4(3.47,.29,5.3,4.51);
float4 seenC=1.-smoothstep(.45,1.85,fwidth(phaseC));
float4 chopC=cos(phaseC)*seenC*saturate(.62+.53*bends.yzwx-tilt*.3)*float4(.031,.037,.023,.017);
chopXY+=float2(dot(chopC,cx),dot(chopC,cy));
float2 windSea=(dir*chopXY.x+across*chopXY.y)*clamp(CrossChopRelief,0.,2.);
"""


def transform(code):
    code = code.replace("\r\n","\n")
    code = code[:code.index("float3 wx =")] + spectrum(True) + code[code.index("float detail = saturate(CoastalDetail);"):]
    code = code[:code.index("float4 along =")] + CHOP + code[code.index("float lift = (0.72"):]
    for old,new in (("0.51*dot(wet, side)", ".83*dot(wet, side)"),
                    ("0.51*grad.y", ".83*grad.y"),
                    ("0.82*axis.x+0.572*axis.y, -0.572*axis.x+0.82*axis.y",
                     ".46*axis.x+.888*axis.y, -.888*axis.x+.46*axis.y"),
                    ("wfWarp*.39 + drift*(0.19 / frequency)",
                     "wfWarp*.62 + drift*(.31/frequency) + (patches.yx-.5)*(.56/frequency)")):
        if code.count(old)!=1:
            raise ValueError(old)
        code=code.replace(old,new)
    return code


def create_spread_sea():
    import unreal as ue
    from CoastMaterials import MEL, ROOT
    from Spindrift import assets, tools, finish

    if assets.does_asset_exist(ROOT+"/MI_SpreadSea"):
        return assets.load_asset(ROOT+"/MI_SpreadSea")
    source=assets.load_asset(ROOT+"/M_RainSea")
    prop=ue.MaterialProperty.MP_BASE_COLOR
    wpo=ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
    code=transform(MEL.get_material_property_input_node(source,prop).get_editor_property("code"))
    vertex=spectrum(False)
    master=tools.duplicate_asset("M_SpreadSea",ROOT,source)
    assert master and master!=source
    surface=MEL.get_material_property_input_node(master,prop)
    offset=MEL.get_material_property_input_node(master,wpo)
    assert surface!=MEL.get_material_property_input_node(source,prop)
    assert offset and offset!=MEL.get_material_property_input_node(source,wpo)
    relief=MEL.create_material_expression(master,ue.MaterialExpressionScalarParameter)
    relief.set_editor_property("parameter_name","CrossChopRelief")
    relief.set_editor_property("group","Weather")
    relief.set_editor_property("default_value",1.)
    MEL.add_custom_input(surface,"CrossChopRelief")
    assert MEL.connect_material_expressions(relief,"",surface,"CrossChopRelief")
    surface.set_editor_property("code",code)
    offset.set_editor_property("code",vertex)
    finish(master)
    old=assets.load_asset(ROOT+"/MI_RainSea")
    inst=tools.duplicate_asset("MI_SpreadSea",ROOT,old)
    assert inst and inst!=old
    MEL.set_material_instance_parent(inst,master)
    MEL.update_material_instance(inst)
    assert assets.save_loaded_asset(inst,False)
    return inst
