// 043 CPU arithmetic check. Route positions come from CoastRill. Pixel
// footprints are synthetic, not camera captures or a GPU instruction count.
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <limits>

namespace
{
using U = std::uint32_t;
using Triple = std::array<float,3>;
static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559);

void Require(bool ok, const char* message)
{
    if (!ok) { std::fprintf(stderr,"FAIL %s\n",message); std::exit(1); }
}

struct XY
{
    float x=0.f,y=0.f;
    XY operator+(XY b) const { return {x+b.x,y+b.y}; }
    XY operator*(float k) const { return {x*k,y*k}; }
};

float Dot(XY a,XY b) { return a.x*b.x+a.y*b.y; }
float Dot(Triple a,Triple b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
constexpr U Bits(U x,U y,U band)
{
    U h=(x*0x8da6b343u)^(y*0xd8163841u)^((band+1u)*0x9e3779b9u);
    h=(h^(h>>16u))*0x7feb352du;
    return h^(h>>15u);
}
static_assert(Bits(0,0,0)==0x641ed1cau && Bits(~0u,~0u,2)==0xa88eda0cu);
static_assert(Bits(5u,0u-6u,3)==0x42282ffau);

U Cell(float coordinate)
{
    Require(std::isfinite(coordinate) && std::abs(coordinate)<2147483648.f,"invalid skew");
    return static_cast<U>(static_cast<std::int32_t>(std::floor(coordinate)));
}

float Visible(float v)
{
    const float t=std::clamp((v-.24f)/(.84f-.24f),0.f,1.f);
    return 1.f-t*t*(3.f-2.f*t);
}

struct Sample
{
    std::array<float,4> field{};
    XY slope,delta,bedTilt;
    int bands=0;
    // Post-gravel mask input. The limiter also operates on coarse-only slopes.
    XY Limited(float turf,float relief) const
    {
        XY p=slope+delta;
        p=p*(1.f/std::sqrt(1.f+4.5f*Dot(p,p)));
        return slope+(p+slope*(-1.f))*(turf*std::clamp(relief,0.f,1.f));
    }
};

Sample Shade(XY uv,float footprint,bool early)
{
    Sample out{};
    XY axis{.8f,.6f};
    float frequency=.214f;
    for (U i=0;i<4;++i)
    {
        float visible=0.f;
        if (early)
        {
            visible=Visible(footprint*frequency);
            if (i>=2 && visible==0.f) break;
        }
        ++out.bands;
        const XY side{-axis.y,axis.x};
        const XY q=XY{Dot(uv,axis),Dot(uv,side)}*frequency;
        const XY skew{q.x-.57735027f*q.y,1.15470054f*q.y};
        const U cx=Cell(skew.x),cy=Cell(skew.y);
        const XY f{skew.x-std::floor(skew.x),skew.y-std::floor(skew.y)};
        const U top=f.x+f.y>=1.f ? 1u : 0u;
        Triple x{},y{},w{},weight{},h{},rise{},gx{},gy{},tilt{},normWeight{},deltaRise{};
        for (U j=0;j<3;++j)
        {
            const U ex=j==0 ? top : U(j==1),ey=j==0 ? top : U(j==2);
            x[j]=f.x-float(ex)+.5f*(f.y-float(ey));
            y[j]=.8660254f*(f.y-float(ey));
            w[j]=std::max(0.f,.75f-x[j]*x[j]-y[j]*y[j]);
            weight[j]=w[j]*w[j]*w[j];
            const U bits=Bits(cx+ex,cy+ey,i);
            h[j]=float(bits>>8u)*(1.f/16777216.f)-.5f;
            if (i>=2)
            {
                gx[j]=float(bits & 255u)*(2.f/255.f)-1.f;
                gy[j]=float((bits>>8u) & 255u)*(2.f/255.f)-1.f;
                tilt[j]=gx[j]*x[j]+gy[j]*y[j];
            }
        }
        const float sum=weight[0]+weight[1]+weight[2];
        Require(sum>0.f && std::isfinite(sum),"triangle weights");
        const float inv=1.f/sum,z=Dot(h,weight)*inv;
        for (U j=0;j<3;++j) rise[j]=(-6.f*inv)*w[j]*w[j]*(h[j]-z);
        if (!early) visible=Visible(footprint*frequency);
        const float k=.11f+.136f*float(i);
        out.field[i]=z*visible;
        out.slope=out.slope+(axis*Dot(x,rise)+side*Dot(y,rise))*visible*k;
        if (i>=2)
        {
            for (U j=0;j<3;++j) normWeight[j]=weight[j]*inv;
            const float mean=Dot(tilt,normWeight);
            // Additional StreamDeposits compatibility probe outside 043.
            (i==2 ? out.bedTilt.x : out.bedTilt.y)=visible*mean;
            for (U j=0;j<3;++j)
            {
                const float dr=(-6.f*inv)*w[j]*w[j]*(tilt[j]-mean);
                deltaRise[j]=.86f*dr-.62f*rise[j];
            }
            const XY correction=XY{Dot(x,deltaRise),Dot(y,deltaRise)}
                               +XY{Dot(gx,normWeight),Dot(gy,normWeight)}*.86f;
            out.delta=out.delta+(axis*correction.x+side*correction.y)*visible*k;
        }
        frequency*=4.57f;
        axis={.28f*axis.x-.96f*axis.y,.96f*axis.x+.28f*axis.y};
    }
    return out;
}

struct Counts
{
    int samples=0,skipped[3]{},zeros=0,zeroSamples=0,coarseLimited=0;
    void Compare(float a,float b)
    {
        Require(std::isfinite(a) && std::isfinite(b),"non-finite output");
        Require(a==b,"numeric mismatch");
        if (std::bit_cast<U>(a)!=std::bit_cast<U>(b))
        {
            Require(a==0.f && b==0.f,"unexpected bit mismatch");
            ++zeros;
        }
    }
    void Compare(XY a,XY b) { Compare(a.x,b.x); Compare(a.y,b.y); }
    void Run(XY uv,float footprint)
    {
        const Sample a=Shade(uv,footprint,false),b=Shade(uv,footprint,true);
        Require(a.bands==4 && b.bands>=2 && b.bands<=4,"invalid band count");
        const int before=zeros;
        ++skipped[4-b.bands];
        for (U i=0;i<4;++i) Compare(a.field[i],b.field[i]);
        Compare(a.slope,b.slope);
        Compare(a.delta,b.delta);
        Compare(a.bedTilt,b.bedTilt);
        for (const float turf : {0.f,.35f,1.f})
            for (const float relief : {0.f,.5f,1.f})
                Compare(a.Limited(turf,relief),b.Limited(turf,relief));
        const XY limited=b.Limited(1.f,1.f);
        if (b.bands==2 && Dot(limited,limited)<Dot(b.slope,b.slope)) ++coarseLimited;
        if (before!=zeros) ++zeroSamples;
        ++samples;
    }
};

void FadeEdges(Counts& counts)
{
    // Test both ends of each cubic ramp, including rounding just inside
    // full extinction. Include a vertex, mixed signs and negative cells.
    constexpr XY uv[]={{0.f,0.f},{.1f,-.2f},{-512.f,512.f},{-512.f,-512.f},
                       {-.001f,-.001f},{214.f,109.f},{15.f,0.f},{0.f,-1.f}};
    float frequency=.214f;
    for (int i=0;i<4;++i)
    {
        for (float edge : {.24f,.84f})
        {
            const U center=std::bit_cast<U>(edge/frequency);
            for (U key=center-1024u;key<=center+1024u;++key)
                for (XY p : uv) counts.Run(p,std::bit_cast<float>(key));
        }
        frequency*=4.57f;
    }
}

void Windward(Counts& counts)
{
    const Coast::Field field{1166u,512.,84.};
    const auto height=[&](int k)
    {
        return 100.*Coast::TerrainHeight(field,3,(k%257-128)*4.,(k/257-128)*4.);
    };
    Coast::Rill creek;
    creek.Build(field,Coast::TraceCreek(field,3,true,height),height);
    Require(creek.Count==152,"Windward course changed");

    // Sample the carved floor from the analytic reach search. No UE mesh,
    // region ownership, material graph, view transforms or gameplay timing.
    const auto floorAt=[&](int i,int j)
    {
        const double x=i*creek.Pitch,y=j*creek.Pitch;
        const auto tri=Coast::RillFace(x/4.,y/4.);
        const int k=(tri.Y+128)*257+tri.X+128;
        const double z=tri.At(height(k),height(k+tri.Step),height(k+257*tri.Step))*.01;
        return creek.Vertex(field,x,y,z);
    };
    int stations=0,ford=0,narrow=0,wide=0,minWet=82,maxWet=-1;
    double nearest=std::numeric_limits<double>::max();
    for (int i=1;i<creek.Count;++i)
    {
        const auto& a=creek.Path[i-1];
        const auto& b=creek.Path[i];
        if (b.Z<1.3) continue;
        ++stations;
        const double mx=(a.X+b.X)*.5,my=(a.Y+b.Y)*.5;
        const double d=mx*mx+my*my;
        if (d<nearest) { nearest=d; ford=i; }
        const double len=std::hypot(b.X-a.X,b.Y-a.Y);
        Require(len>0.,"empty reach");
        int wet=0;
        // CreekReview.py sweeps the ford and both banks every 10 cm.
        // Vary footprint independently from close detail to grazing views.
        for (int j=-40;j<=40;++j)
        {
            const double x=mx-(b.Y-a.Y)*(.1*j/len),y=my+(b.X-a.X)*(.1*j/len);
            const auto tri=Coast::RillFace(x/creek.Pitch,y/creek.Pitch);
            const auto u=floorAt(tri.X,tri.Y),v=floorAt(tri.X+tri.Step,tri.Y),
                       w=floorAt(tri.X,tri.Y+tri.Step);
            if (tri.At(u.Depth,v.Depth,w.Depth)>0.) ++wet;
            const float z=float(tri.At(u.Bed,v.Bed,w.Bed)*100.)*.01f;
            const XY uv{float(x*100.)*.01f+.14f*z,float(y*100.)*.01f-.19f*z};
            for (float footprint : {0.f,.001f,.004f,.009f,.017f,.035f,.04f,.042f,
                                    .06f,.12f,.18f,.19f,.25f,.5f,1.f,4.f})
                counts.Run(uv,footprint);
        }
        if (wet<minWet) { minWet=wet; narrow=i; }
        if (wet>maxWet) { maxWet=wet; wide=i; }
    }
    Require(stations>0 && minWet<maxWet,"bank coverage");
    std::printf("Windward stations=%d ford=%d narrow=%d wide=%d route_samples=%d\n",
                stations,ford,narrow,wide,counts.samples);
}
}

int main()
{
    Counts counts;
    Windward(counts);
    FadeEdges(counts);
    Require(counts.samples<500000 && counts.skipped[0] && counts.skipped[1] &&
            counts.skipped[2] && counts.coarseLimited,"incomplete exposure");
    std::printf("PASS pairs=%d skip_0=%d skip_1=%d skip_2=%d coarse_limited=%d "
                "numeric_mismatches=0 signed_zero_components=%d signed_zero_pairs=%d\n",
                counts.samples,counts.skipped[0],counts.skipped[1],counts.skipped[2],
                counts.coarseLimited,counts.zeros,counts.zeroSamples);
}
