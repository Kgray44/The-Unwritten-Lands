"""Authentic V1 leaf scans in coherent patches; old Moss slot is forest_leaves_02, not green moss."""
from StudioGroundMaterial import HLSL as V1, PARAMS as OLD, LAYERS, TILE_METRES, smooth, sat
import math
PARAMS={**OLD,"StudioDuffBeds":1.}
def hash_cell(x,y):
    h=(x*0x9e3779b9+y*0x85ebca6b+0x61c88647)&0xffffffff
    h=((h^(h>>16))*0x7feb352d)&0xffffffff
    h=((h^(h>>15))*0x846ca68b)&0xffffffff
    h^=h>>16
    return (h&0xffffff)/16777215.
def noise(x,y,scale):
    x,y=x/scale,y/scale;i,j=math.floor(x),math.floor(y)
    a,b=smooth(0,1,x-i),smooth(0,1,y-j)
    return (1-b)*((1-a)*hash_cell(i,j)+a*hash_cell(i+1,j))+b*((1-a)*hash_cell(i,j+1)+a*hash_cell(i+1,j+1))
def mask(x,y,m,c,r,e):
    h=smooth(.18,.48,c)*smooth(.16,.48,m)*(1-smooth(.18,.58,r))*(1-.65*sat(e))
    n=.77*noise(x,y,2.4)+.23*noise(x,y,.65);q=1-.68*h
    return smooth(q-.055,q+.055,n)*smooth(.07,.20,h)
def transfer(w,x,y,m,c,r,e):
    a=.93*mask(x,y,m,c,r,e);out=[v*(1-a) for v in w[:4]]+[w[4]]
    out[1]+=(1-w[4])*a
    return out
# Custom expression local struct avoids illegal nested HLSL functions.
PREFIX="""struct DuffField {
float hashCell(int2 p) {uint h=uint(p.x)*0x9e3779b9u+uint(p.y)*0x85ebca6bu+0x61c88647u; h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;return float(h&0xffffffu)/16777215.;}
float noiseCell(float2 p,float scale) {p/=scale;int2 i=int2(floor(p));float2 f=smoothstep(0.,1.,frac(p));return lerp(lerp(hashCell(i),hashCell(i+int2(1,0)),f.x),lerp(hashCell(i+int2(0,1)),hashCell(i+int2(1,1)),f.x),f.y);}
}; DuffField field;
float habitat=smoothstep(.18,.48,c)*smoothstep(.16,.48,m)*(1.-smoothstep(.18,.58,r))*(1.-.65*e);
float2 metres=UV0*2.;
float n=.77*field.noiseCell(metres,2.4)+.23*field.noiseCell(metres,.65);
float q=1.-.68*habitat;
float a=.93*smoothstep(q-.055,q+.055,n)*smoothstep(.07,.20,habitat)*saturate(StudioDuffBeds);
SoilW*=1.-a; MossW=MossW*(1.-a)+(1.-RockW)*a; LeafW*=1.-a; NeedleW*=1.-a;
"""
assert V1.count("RockW/=total;")==1
HLSL=V1.replace("RockW/=total;","RockW/=total;\n"+PREFIX)
