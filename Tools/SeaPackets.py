"""Break up mid-size reflections using travelling, irregular triangular cells."""

# Analytic gradients of smooth compact kernels on a triangular lattice. Each
# vertex supplies a different signed amplitude, carried along a curved path.
PACKETS = """
float2 brokenSea=0.;
float whiteEdge=0.;
[unroll] for (int b=0;b<2;++b)
{
    float2 axisB=b ? float2(.42,-.9075) : float2(.86,.5103);
    float2 sideB=float2(-axisB.y,axisB.x);
    float rateB=b ? .76 : .34;
    float2 advect=uv+.42*drift+.77*wfWarp;
    float2 planeB=float2(dot(advect,axisB),dot(advect,sideB))*rateB;
    planeB.x-=t*(b ? .96 : .68);
    planeB+=.086*(b ? drive.yz : bends.zw);
    float footprintB=1.-smoothstep(.15,.62,max(fwidth(planeB.x),fwidth(planeB.y)));
    float2 cellB=floor(planeB+dot(planeB,float2(.3660254,.3660254)));
    float2 v0=planeB-cellB+dot(cellB,float2(.211324865,.211324865));
    float2 middle=v0.x>v0.y ? float2(1.,0.) : float2(0.,1.);
    float3 vx=float3(v0.x,v0.x-middle.x+.211324865,v0.x-.57735027);
    float3 vy=float3(v0.y,v0.y-middle.y+.211324865,v0.y-.57735027);
    uint3 ixB=asuint((int3)(cellB.x+float3(0.,middle.x,1.)));
    uint3 iyB=asuint((int3)(cellB.y+float3(0.,middle.y,1.)));
    uint3 hB=ixB*0x8da6b343u ^ iyB*0xd8163841u ^ (b ? 0xa20a45adu : 0x598af3cbu);
    hB=(hB^(hB>>16u))*0x7feb352du;
    hB^=hB>>15u;
    float3 weightB=max(0.,.5-vx*vx-vy*vy);
    float3 dB=weightB*weightB*(float3(hB>>8u)/8388608.-1.);
    float2 facetB=axisB*dot(vx,dB)+sideB*dot(vy,dB);
    brokenSea+=footprintB*facetB*(b ? .77 : 1.08);
    whiteEdge+=dot(dB,weightB)*footprintB;
}
chopXY=.61*chopXY+brokenSea;
"""


def transform(code):
    edits=(
        ("float2 windSea=",PACKETS+"float2 windSea="),
        ("float wfBreak = smoothstep(.25,.82,.04+", "float wfBreak = smoothstep(.21,.79,.04+2.35*whiteEdge+"),
        ("float crestFace = smoothstep(.014,.108,1.-det);",
         "float crestFace = smoothstep(.009,.091,1.-det+.068*whiteEdge);"),
        ("float foam = saturate(FoamStrength*",
         """offshoreFoam+=gale*smoothstep(.039,.136,whiteEdge)*(.12+.62*wfBreak)
              *smoothstep(.4,2.3,depthM)*(.29+.96*lace);
float foam = saturate(FoamStrength*"""))
    for old,new in edits:
        if code.count(old)!=1:
            raise ValueError("Review the chop graph near "+old)
        code=code.replace(old,new)
    return code
