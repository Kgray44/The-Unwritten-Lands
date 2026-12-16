"""Four short-lived wading pulses on the existing moving surface."""
from Surf import surf_inputs
from CoastMaterials import _create

RINGS = """
// Coordinates in metres. The event clock is the same as the long waves.
float3 rings[4] = {WakeA.rgb, WakeB.rgb, WakeC.rgb, WakeD.rgb};
float disturbance = 0.0;
[unroll] for(int r=0;r<4;r++)
{
    float age=t-rings[r].z;
    float2 off=p-rings[r].xy;
    float d2=dot(off,off);
    if(age>=0.0 && age<1.2 && d2<4.)
    {
        float radius=sqrt(d2+.0001);
        float frontR=radius-.09-1.35*age;
        float envelope=exp2(-42.*frontR*frontR)*(1.-smoothstep(.08,1.2,age));
        slope+=off/radius*(.23*sin(32.*frontR)*envelope*closeDetail);
        disturbance+=envelope*closeDetail*(.35+.5*froth);
    }
}
foam=saturate(foam+disturbance*WakeGain);
"""


def create_wash():
    code, params, displacement = surf_inputs()
    if code.count("SurfaceNormal =") != 1:
        raise ValueError("Review shore normal input")
    for suffix in "ABCD":
        params["Wake"+suffix] = (0.,0.,-10.)
    params["WakeGain"] = .82
    return _create("M_ShoreWash", code.replace("SurfaceNormal =",RINGS+"SurfaceNormal ="),
                   params, ocean=True, displacement=displacement)
