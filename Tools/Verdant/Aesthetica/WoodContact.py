"""Isolated V6 ground-contact experiment. No spawn, floor query, uploader or UE author.

Only a V6 451/452 event with a Terra-certified complete keel may connect
samples. All other contacts remain independent. Never infer a bridge
between two hits. Values use island metres and an immutable caller ticket.
"""
from dataclasses import dataclass
from math import dist, floor, isfinite
import struct

if __package__:
    from . import ForestFloor
    from .Surfaces import replace_once
else:
    import ForestFloor
    from Surfaces import replace_once

# PF_R8G8B8A8, linear, no mips. One directory texel per 4 m cell, then
# 13 texels per reference. Ten overlapping floor pairs cost a single load
# at any position along a log. Stored texel indices may cross row edges.
SIZE, DATA, ROWS = 512, 128, 232
MAX_BIN, MAX_RECORDS = 4, 4096
TEXELS = SIZE*ROWS
HEADER = struct.Struct("<HHHHBBBB")
PAIR = struct.Struct("<HH")
DIRECTORY = struct.Struct("<HBB")
STRIDE = HEADER.size+10*PAIR.size
assert STRIDE*MAX_RECORDS==4*SIZE*(ROWS-DATA)


@dataclass(frozen=True)
class Ticket:
    world: int
    producer: int
    terrain: int
    canopy: int
    recipe: int
    revision: int
    token: int

    def valid(self):
        return all(type(v) is int and 0<v<1<<bits for v,bits in (
            (self.world,128),(self.producer,32),(self.terrain,32),
            (self.canopy,64),(self.recipe,32),(self.revision,32),(self.token,64)))


@dataclass(frozen=True)
class Support:
    # The caller stamps each row from the original grant, before batching.
    ticket: Ticket
    event: int
    ordinal: int
    x: float
    y: float
    floor_z: float
    radius: float
    decay: float
    clearance: float
    grounded: bool


def verify_strip(ticket,form,strip):
    # Windthrow.h c0397d1a, unit scale. Measured ground heights vary.
    # The buried line at floor_z + clearance must be a straight 5 m keel.
    # The event ID ties the strip to the digest. The caller must also match
    # the full grant, producer, history and frozen canopy before admission.
    first,last = strip[0],strip[-1]
    if (ticket.recipe!=8 or ticket.revision!=1 or type(form) is not int or
            form not in (451,452) or len(strip)!=11 or first.event>>32!=ticket.terrain):
        raise ValueError("Missing V6 keel or mismatched terrain")
    def xyz(p):
        return p.x,p.y,p.floor_z+p.clearance
    a,b = xyz(first),xyz(last)
    if abs(dist(a,b)-5.)>.0001 or abs(b[2]-a[2])>1.15:
        raise ValueError("Unrecognised support scale or slope")
    for k,p in enumerate(strip):
        expected = tuple(x+(y-x)*k*.1 for x,y in zip(a,b))
        if (p.ordinal!=k or not p.grounded or not -.050<=p.clearance<=-.011 or
                p.decay!=first.decay or abs(p.radius-.035)>1.e-7 or dist(xyz(p),expected)>.0001):
            raise ValueError("Unverified strip geometry")


def groups(ticket,points,certified):
    by_event = {}
    for count,p in enumerate(points):
        if p.ticket!=ticket or not p.ticket.valid():
            raise ValueError("Stale world, contact rights or canopy")
        if (count>=11*MAX_RECORDS or type(p.event) is not int or not 0<p.event<1<<64 or
                type(p.ordinal) is not int or not 0<=p.ordinal<65536 or type(p.grounded) is not bool):
            raise ValueError("Bad support identity")
        if not (-512.<=p.x<=512. and -512.<=p.y<=512. and -32.<=p.floor_z<=223.99 and
                .02<=p.radius<=1.25 and 0.<=p.decay<=1. and isfinite(p.clearance)):
            raise ValueError("Bad surface sample")
        event = by_event.setdefault(p.event,{})
        if p.ordinal in event:
            raise ValueError("Duplicate support")
        event[p.ordinal] = p
    if not certified.keys()<=by_event.keys():
        raise ValueError("Missing supports")
    for key,event in sorted(by_event.items()):
        strip = [event[k] for k in sorted(event)]
        if key in certified:
            verify_strip(ticket,certified[key],strip)
            yield strip
        else:
            for p in strip:
                if p.grounded and p.clearance<=0.:
                    yield [p]


@dataclass(frozen=True)
class Sheet:
    ticket: Ticket
    pixels: bytes
    count: int

    def read(self,current):
        if (current!=self.ticket or not current.valid() or not 0<self.count<=MAX_RECORDS
                or len(self.pixels)!=4*TEXELS):
            return None
        return self.pixels


def pack(ticket,points,*,certified=None):
    """certified maps only full-strip grants to 451 or 452. Reject overflow."""
    if not ticket.valid():
        raise ValueError("Expected current world, terrain, canopy and rights token")
    bins = {}
    count = 0
    for strip in groups(ticket,points,{} if certified is None else certified):
        a,b = strip[0],strip[-1]
        n = len(strip)-1
        r,d = round(a.radius*200.),round(a.decay*255.)
        heights = [round((p.floor_z+32.)*256.) for p in strip]
        reach = (.39 if n else 1.2*r/200.+.10)+.001
        def cells(x,y):
            return range(max(0,floor((min(x,y)+512.-reach)/4.)),
                         min(255,floor((max(x,y)+512.+reach)/4.))+1)
        # Signed offsets relative to cell centre ±8 m, sufficient for
        # 5 m keels, the .39 m organic fringe and a 2 m half-cell.
        for j in cells(a.y,b.y):
            for i in cells(a.x,b.x):
                bucket = bins.setdefault(256*j+i,[])
                if len(bucket)>=MAX_BIN or count>=MAX_RECORDS:
                    raise ValueError("Support budget exceeded")
                xy = [round((v+518.)*4096.)-16384*k for v,k in
                      ((a.x,i),(a.y,j),(b.x,i),(b.y,j))]
                bucket.append(((*xy,r,d,n,0),heights))
                count += 1
    if not count:
        # Full rights may veto every candidate, including a valid terrain fit.
        # No data or material work is necessary on that population.
        raise ValueError("No admitted grounded support")
    data = bytearray(4*TEXELS)
    offset = 0
    for cell,bucket in sorted(bins.items()):
        DIRECTORY.pack_into(data,4*cell,offset,len(bucket),0)
        for header,heights in bucket:
            start = 4*DATA*SIZE+STRIDE*offset
            HEADER.pack_into(data,start,*header)
            for k in range(max(1,len(heights)-1)):
                PAIR.pack_into(data,start+HEADER.size+4*k,heights[k],heights[min(k+1,len(heights)-1)])
            offset += 1
    return Sheet(ticket,bytes(data),offset)


def query(sheet,current,x,y):
    """CPU decoder returning the nearest local floor position on each support."""
    data = sheet.read(current)
    if data is None or not (-512.<=x<=512. and -512.<=y<=512.):
        return None
    i,j = (min(255,floor((v+512.)/4.)) for v in (x,y))
    start,count,_ = DIRECTORY.unpack_from(data,4*(256*j+i))
    if count>MAX_BIN or start+count>sheet.count:
        return None
    out = []
    for k in range(start,start+count):
        addr = 4*DATA*SIZE+STRIDE*k
        ax,ay,bx,by,r,d,n,_ = HEADER.unpack_from(data,addr)
        if n not in (0,10):
            return None
        a,b = 4*i-518.+ax/4096.,4*j-518.+ay/4096.
        dx,dy = (bx-ax)/4096.,(by-ay)/4096.
        t = min(1.,max(0.,((x-a)*dx+(y-b)*dy)/max(.0001,dx*dx+dy*dy)))
        seg = min(9,floor(t*n))
        lo,hi = PAIR.unpack_from(data,addr+HEADER.size+4*seg)
        z = (lo+(hi-lo)*(t*n-seg))/256.-32.
        out.append((a+t*dx,b+t*dy,z,r/200.,d/255.,n,t))
    return out


# Study-only custom expression inputs FfContact (Texture2D), FfValid and
# FfFloorZCm (scalars). Current ticket and exact linear format are required
# before enabling a MID. All reads are unfiltered. No extra canopy field.
CONTACT = """
    float fwFade = 1.-smoothstep(.021,.068,vlWidth);
    uint fwW,fwH;
    FfContact.GetDimensions(fwW,fwH);
    [branch] if (FfValid>=.999 && fwW==512u && fwH==232u &&
                 ffSupport*fwFade>0. && all(abs(vlP)<=512.))
    {
        uint2 fwCell = min(uint2(255,255),uint2((vlP+512.)*.25));
        uint fwId = 256u*fwCell.y+fwCell.x;
        uint4 fwRun = uint4(round(255.*FfContact.Load(int3(fwId%512u,fwId/512u,0))));
        uint fwStart = fwRun.x+256u*fwRun.y;
        uint fwN = fwRun.z<=4u && fwStart+fwRun.z<=4096u ? fwRun.z : 0u;
        float2 fwXY = vlP+518.-4.*float2(fwCell);
        float fwZ = (PositionCm.z-FfFloorZCm)*.01;
        float2 fwTouch = 0.;
        float fwEdge = 0.;
        [loop] for (uint fwI=0u;fwI<fwN;++fwI)
        {
            uint fwA = 13u*(fwStart+fwI);
            uint fwB = fwA+1u, fwC = fwA+2u;
            float4 fwLo = round(255.*FfContact.Load(int3(fwA%512u,128u+fwA/512u,0)));
            float4 fwHi = round(255.*FfContact.Load(int3(fwB%512u,128u+fwB/512u,0)));
            float4 fwData = round(255.*FfContact.Load(int3(fwC%512u,128u+fwC/512u,0)));
            float2 fwRoot = (fwLo.xz+256.*fwLo.yw)/4096.;
            float2 fwAxis = (fwHi.xz+256.*fwHi.yw)/4096.-fwRoot;
            float fwU = dot(fwXY-fwRoot,fwAxis)/max(.0001,dot(fwAxis,fwAxis));
            float fwT = saturate(fwU);
            float2 fwDelta = fwXY-fwRoot-fwT*fwAxis;
            float fwD = length(fwDelta);
            float fwRadius = fwData.x*.005;
            float fwAge = fwData.y/255.;
            float fwReach = fwData.z==10. ? .39 : 1.2*fwRadius+.10;
            [branch] if (fwD<fwReach && fwRadius>0. && (fwData.z==0. || fwData.z==10.))
            {
                float fwSample = fwT*fwData.z;
                uint fwPair = min(9u,uint(fwSample));
                uint fwAddr = fwA+3u+fwPair;
                float4 fwBytes = round(255.*FfContact.Load(int3(fwAddr%512u,128u+fwAddr/512u,0)));
                float2 fwLevels = fwBytes.xz/256.+fwBytes.yw-32.;
                float fwHeight = lerp(fwLevels.x,fwLevels.y,fwSample-float(fwPair));
                float fwGap = abs(dot(float3(fwDelta,fwZ-fwHeight),vcN));
                float fwTol = .015+.04*fwRadius;
                float fwSeat = 1.-smoothstep(fwTol,3.*fwTol,fwGap);
                // Keep pressure inside the certified half width. Soften
                // the organic margin, never extend the shadow to its edge.
                float fwSkin = 1.-smoothstep(.80*fwRadius,fwReach,fwD);
                // Leave space for projection up to grade .23, XY quantisation
                // and the square end planes. Single pads retain radial falloff.
                float fwCore = 1.-smoothstep(.58*fwRadius,.96*fwRadius,fwD);
                if (fwData.z==10.) fwCore *= smoothstep(.00015,.003,min(fwU,1.-fwU));
                fwTouch = max(fwTouch,fwSeat*fwSkin*float2(1.,fwAge));
                fwEdge = max(fwEdge,fwSeat*fwCore);
            }
        }
        [branch] if (fwTouch.x>0.)
        {
            float fwAgeMix = fwTouch.y/max(.001,fwTouch.x);
            float fwWet = saturate(.60*ffDew+.40*ffShelter);
            float fwPad = saturate(fwTouch.x-fwEdge)*fwWet*(.38+.62*fwAgeMix);
            float3 fwBark = lerp(float3(.071,.041,.022),float3(.119,.057,.021),fwAgeMix);
            float3 fwMoss = float3(.048,.073,.021);
            float fwAmount = ffSupport*fwFade*fwTouch.x*clamp(.74+.30*ffScatter+.16*ffHollow,.40,.96);
            base = lerp(base,lerp(fwBark,fwMoss,fwPad)*ffValue,fwAmount);
            rough = lerp(rough,.79+.09*fwPad-.11*fwWet,.65*fwAmount);
            SurfaceAO *= 1.-.21*fwEdge*ffSupport*(1.-smoothstep(.008,.035,vlWidth));
            slope *= 1.+fwAmount*(.12*fwAgeMix-.19*fwPad);
        }
    }
"""


def study(source):
    graph = ForestFloor.derive(source)
    return replace_once(graph,ForestFloor.END,CONTACT+ForestFloor.END)
