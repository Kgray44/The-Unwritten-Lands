"""Non-foam dielectric surface experiment: exact authored V6 only.
Preserve wave derivatives, WPO, specular, actual contact, volume and owner.
"""
from hashlib import sha256
from pathlib import Path
V6_PACKAGE="/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPixelFootprint"
V6_ASSET_SHA="ccb8152742865e187bc1801f8af060c436175a8cf8892251ff07d236af7e955d"
V6_CODE_SHA="422b311eba5d1b1f25b80e6e4d47572717167ccb3db00192d6e44505550db052"
DERIVATIVE_PACKAGE="/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterDielectric"
OLD_OPACITY="SurfaceOpacity = saturate(.10+.13*water+foam*.71+.31*sparkle);"
OLD_COLOR="return lerp(float3(.023,.081,.083)*saturate(ClearFilmDiffuse),float3(.72,.79,.76),saturate(foam+.56*sparkle));"
NEW_OPACITY="""// Clear dielectric water has no opaque diffuse interface. The existing
// SLW volume handles actual scene depth/bed, absorption and scattering.
// Real foam retains an interface contribution; rain sparkle already
// affects the unchanged optical normal and roughness fields.
SurfaceOpacity = saturate(foam*.71);"""
NEW_COLOR="return lerp(float3(0.,0.,0.),float3(.72,.79,.76),saturate(foam));"
def patch(code):
    if sha256(code.encode()).hexdigest()!=V6_CODE_SHA:raise ValueError("Exact prior native V6 HLSL required")
    if code.count(OLD_OPACITY)!=1 or code.count(OLD_COLOR)!=1:raise ValueError("Exact surface terminal outputs required")
    return code.replace(OLD_OPACITY,NEW_OPACITY,1).replace(OLD_COLOR,NEW_COLOR,1)
def extract(path):
    b=Path(path).read_bytes()
    if sha256(b).hexdigest()!=V6_ASSET_SHA:raise ValueError("Exact prior native V6 package required")
    marker=b"float2 p = PositionCm.xy*.01;"
    if b.count(marker)!=1:raise ValueError("Exact surface custom text marker required")
    at=b.index(marker)
    code=b[b.rfind(b"\0",0,at)+1:b.index(b"\0",at)].decode().replace("\r","").strip()
    if sha256(code.encode()).hexdigest()!=V6_CODE_SHA:raise ValueError("Exact source hash required")
    return code
