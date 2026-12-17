// Small CPU adapters for this exact material. Use supplied nonnegative UV
// derivatives and the scalar reference hash. No pixel-quad or driver emulation.
struct float2
{
    float x,y;
    float2(float a,float b):x(a),y(b) {}
    float2(float v):x(v),y(v) {}
};
struct float3
{
    float x,y,z;
    float3(float a,float b,float c):x(a),y(b),z(c) {}
    float3(float v):x(v),y(v),z(v) {}
    float3(const RGB& a):x(a[0]),y(a[1]),z(a[2]) {}
};
float2 operator+(float2 a,float2 b) { return {a.x+b.x,a.y+b.y}; }
float2 operator-(float2 a,float2 b) { return {a.x-b.x,a.y-b.y}; }
float2 operator*(float2 a,float2 b) { return {a.x*b.x,a.y*b.y}; }
float3 operator*(float3 a,float3 b) { return {a.x*b.x,a.y*b.y,a.z*b.z}; }
using std::abs;
using std::clamp;
using std::floor;
using std::max;
using std::min;
using std::sin;
float dot(float3 a,float3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
float step(float edge,float v) { return v>=edge ? 1.f : 0.f; }
float2 floor(float2 v) { return {std::floor(v.x),std::floor(v.y)}; }
float2 frac(float2 v) { return {frac(v.x),frac(v.y)}; }
float saturate(float v) { return sat(v); }
float3 saturate(float3 v) { return {sat(v.x),sat(v.y),sat(v.z)}; }
float smoothstep(float a,float b,float v) { return smooth(a,b,v); }
float lerp(float a,float b,float v) { return mix(a,b,v); }
float3 lerp(float3 a,float3 b,float v) { return {mix(a.x,b.x,v),mix(a.y,b.y,v),mix(a.z,b.z,v)}; }
float3 normalize(float3 v) { return v*(1.f/std::sqrt(dot(v,v))); }

float2 plateRows(float2 cell,float w)
{
    const int i=int(cell.x), j=int(cell.y);
    return {mix(corner(i,j),corner(i+1,j),w),mix(corner(i,j+1),corner(i+1,j+1),w)};
}
