"""Source-only optional dielectric packet-envelope frame study.

Retain genuine atmospheric velocity, wet fetch, gravity-capillary dispersion,
WPO, shoreline and Single Layer Water volume. Not a solved wave field.
"""
from pathlib import Path
from hashlib import sha256,sha1
import math
SOURCE_PACKAGE='/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterDielectric'
DERIVATIVE_PACKAGE='/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPacketFrames'
SOURCE_ASSET_SHA='e8e6f4be6acd9ceefc288d811ab8d779b73d720227dce3af10552f73f324383b'
SOURCE_ASSET_SHA1='8046efc16f3318839311557750bf0bf2f3032dd5'
SOURCE_CODE_SHA='d7435b75eab891eaf759b92507f7ea2fc734e69dae2eb07f024d7d9c0b8a4290'
PACKET_ANGLE_STEP=0.97080551936 # golden-ratio fraction of a quarter turn
REPLACEMENTS=(
('    float2 studioLattice=(p-studioDrift*t)/studioSpacing;',
'''    // Fixed per-band envelope frame. Carrier direction, dispersion, actual
    // local wind/fetch and world-space nominal group drift stay unchanged.
    // Decorrelate packet-cell axes, not the physical wind heading.
    float studioPacketAngle=.97080551936*(float(studioWave)+.5);
    float2 studioPacketX=float2(cos(studioPacketAngle),sin(studioPacketAngle));
    float2 studioPacketY=float2(-studioPacketX.y,studioPacketX.x);
    float2 studioPacketPosition=p-studioDrift*t;
    float2 studioLattice=float2(dot(studioPacketPosition,studioPacketX),dot(studioPacketPosition,studioPacketY))/studioSpacing;
    float2 studioPacketPixelDx=float2(dot(studioPixelDx,studioPacketX),dot(studioPixelDx,studioPacketY));
    float2 studioPacketPixelDy=float2(dot(studioPixelDy,studioPacketX),dot(studioPixelDy,studioPacketY));'''),
('        float2 studioR=(studioF-studioOffsets[studioCorner])*studioSpacing;',
'''        float2 studioRLocal=(studioF-studioOffsets[studioCorner])*studioSpacing;
        float2 studioR=studioPacketX*studioRLocal.x+studioPacketY*studioRLocal.y;'''),
('        float2 studioGradW=float2(studioDX[studioCorner],studioDY[studioCorner]);',
'''        // Window derivative is local to this orthonormal envelope frame;
        // return it to world-space before adding analytic carrier slopes.
        float2 studioGradW=studioPacketX*studioDX[studioCorner]+studioPacketY*studioDY[studioCorner];'''),
('        float2 studioEnvelopeSpan=(abs(studioPixelDx)+abs(studioPixelDy))/studioSpacing;',
'        float2 studioEnvelopeSpan=(abs(studioPacketPixelDx)+abs(studioPacketPixelDy))/studioSpacing;'),
)
def normalize(code):return code.replace('\r','').strip()
def extract_source(path):
    b=Path(path).read_bytes()
    if len(b)!=78164 or sha256(b).hexdigest()!=SOURCE_ASSET_SHA or sha1(b).hexdigest()!=SOURCE_ASSET_SHA1:
        raise ValueError('Exact actual dielectric source package differs')
    marker=b'float2 p = PositionCm.xy*.01;'
    if b.count(marker)!=1:raise ValueError('Exact source Custom expression not unique')
    at=b.index(marker);code=normalize(b[b.rfind(b'\0',0,at)+1:b.index(b'\0',at)].decode())
    if sha256(code.encode()).hexdigest()!=SOURCE_CODE_SHA:raise ValueError('Exact actual dielectric HLSL differs')
    return code
def patch(code):
    code=normalize(code)
    if sha256(code.encode()).hexdigest()!=SOURCE_CODE_SHA:raise ValueError('Unexpected dielectric graph source')
    for before,after in REPLACEMENTS:
        if code.count(before)!=1:raise ValueError('Expected exact envelope seam differs')
        code=code.replace(before,after,1)
    return code
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def basis(i):
    if not 0<=i<12:raise ValueError('Exact 12 existing bands only')
    a=PACKET_ANGLE_STEP*(i+.5);return ((math.cos(a),math.sin(a)),(-math.sin(a),math.cos(a)))
def to_local(v,i):return tuple(dot(v,b) for b in basis(i))
def to_world(v,i):return tuple(sum(basis(i)[k][j]*v[k] for k in range(2)) for j in range(2))
def window(p,i,spacing,corner):
    # Same C1 old envelope; only world basis is rotated.
    q=tuple(x/spacing for x in to_local(p,i));f=tuple(x-math.floor(x) for x in q)
    th=tuple(math.pi/2*v*v*(3-2*v) for v in f)
    h=tuple(math.cos(v) for v in th);j=tuple(math.sin(v) for v in th)
    dt=tuple(3*math.pi*v*(1-v) for v in f)
    dh=tuple(-j[k]*dt[k] for k in range(2));dj=tuple(h[k]*dt[k] for k in range(2))
    a,b=corner;wx=(h[0],j[0])[a];wy=(h[1],j[1])[b]
    grad=((dh[0],dj[0])[a]*wy/spacing,wx*(dh[1],dj[1])[b]/spacing)
    local=((f[0]-a)*spacing,(f[1]-b)*spacing)
    return wx*wy,to_world(grad,i),to_world(local,i)
def envelope_span(dx,dy,i,spacing):
    a,b=to_local(dx,i),to_local(dy,i)
    return tuple((abs(a[k])+abs(b[k]))/spacing for k in range(2))
def common_axis_concentration():
    # Fourth harmonic identifies square lattice alignment modulo quarter-turn.
    a=[PACKET_ANGLE_STEP*(i+.5) for i in range(12)]
    return math.hypot(sum(math.cos(4*x) for x in a),sum(math.sin(4*x) for x in a))/len(a)
