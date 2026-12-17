"""Material counterpart of CoastGust.h. Emit plain inline HLSL into native assets."""


def _cell(name,x,y,salt):
    return f"""
float {name};
{{
    float2 wfP=float2({x},{y});
    float2 wfF=frac(wfP);
    float2 wfW=wfF*wfF*(3.0-2.0*wfF);
    int2 wfI=(int2)floor(wfP);
    uint4 wfX=asuint(wfI.x)+uint4(0,1,0,1);
    uint4 wfY=asuint(wfI.y)+uint4(0,0,1,1);
    uint4 wfH=wfX*0x8da6b343u ^ wfY*0xd8163841u ^ {salt};
    wfH=(wfH^(wfH>>16u))*0x7feb352du;
    wfH=(wfH^(wfH>>15u))*0x846ca68bu;
    wfH^=wfH>>16u;
    float4 wfValues=float4(wfH>>8u)*(1.0/8388608.0)-1.0;
    float2 wfRows=lerp(wfValues.xz,wfValues.yw,wfW.x);
    {name}=lerp(wfRows.x,wfRows.y,wfW.y);
}}
"""


FIELD = """
float wfA=dot(centre,dir)*.01;
float wfB=dot(centre,side)*.01;
"""
FIELD += _cell("wfBank","(wfA-11.8*seconds+.23*wfB)/47.",
               "(wfB+1.43*seconds-.11*wfA)/31.","0x83bd9051u")
FIELD += _cell("eddy","(wfA-8.2*seconds-.31*wfB)/16.7+.41*wfBank",
               "(wfB-1.17*seconds+.22*wfA)/11.3","0x12fabc37u")
FIELD += _cell("ripple","(wfA-5.35*seconds+.56*wfB)/5.3+.32*eddy",
               "(wfB+.63*seconds-.28*wfA)/3.7+.28*wfBank","0xb9247239u")
FIELD += """
float front=smoothstep(.15,.85,.5+.40*wfBank+.26*eddy+.12*ripple);
"""
