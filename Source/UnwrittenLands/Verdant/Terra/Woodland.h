#pragma once
#include "../Journey.h"
#include <array>

namespace Terra::Woodland
{
// Read-only on a current, signed 4 m world. Caller owns lifetime, version of
// the population, post-carve coverage, authored edits and all placement vetoes.
inline constexpr unsigned Revision=1;
inline bool Supported(const Valley::World& w)
{
    namespace J=Verdant::CoveSelection;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.TrialFloor) return false;
#endif
    return w.Valid() && w.Course.Count<=int(std::size(w.Course.Points)) &&
        J::ForestSeed(w.Field.Seed) && J::MatchesProducer(w.Field,Valley::Recipe,w.Producer,w.Digest);
}

struct Land
{
    // 0..1 preferences. SoilDepthM estimates weathered cover and fine fill.
    // No inferred water stage, tunnelling permission or physical bearing strength.
    double Bench,Pocket,Shelter,SoilDepthM,ExposedRoot,WetHollow;
    bool operator==(const Land&) const=default;
};

namespace Detail
{
inline std::optional<Land> ReadLand(const Valley::World& w,double x,double y,const Valley::Site* s)
{
    using Coast::Ramp;
    if (!(s->ElevationM>0. && s->Soil>=0. && s->Soil<=1. && s->Bedrock>=0. &&
        s->Bedrock<=1. && s->Exposure>=0. && s->Exposure<=1. && s->Moisture>=0. &&
        s->Moisture<=1. && s->SedimentM>=0. && s->TalusM>=0. && s->AreaM2>=0. &&
        std::isfinite(s->ScourM+s->SedimentM+s->TalusM+s->AreaM2))) return {};
    // Opposing horizons distinguish a tread between two breaks in slope
    // from an open flat, and a pocket pinched between ribs from a crest.
    // Use differences of interpolated heights to keep the fields continuous.
    const auto dz=[&](double u,double v){return w.PaintAt(x+u,y+v)->ElevationM-s->ElevationM;};
    const double grade=std::hypot(dz(4.,0.)-dz(-4.,0.),dz(0.,4.)-dz(0.,-4.))*.125;
    constexpr double d=.7071067811865475;
    double rise=0.,drop=0.,walls=0.,lee=0.,bowl=0.;
    for (const auto& [a,b]:std::array<std::array<double,2>,4>{{{1.,0.},{d,d},{0.,1.},{-d,d}}})
    {
        const double u=dz(a*8.,b*8.),v=dz(-a*8.,-b*8.);
        const double p=dz(a*16.,b*16.),q=dz(-a*16.,-b*16.);
        rise=std::max({rise,p,q});
        drop=std::max({drop,-p,-q});
        walls=std::max(walls,std::min(u,v));
        lee+=Ramp(.3,6.,p)+Ramp(.3,6.,q);
        bowl+=u+v;
    }
    const auto unit=[](double a){return std::clamp(a,0.,1.);};
    const double fine=std::max(0.,s->SedimentM-s->TalusM);
    const double gentle=1.-Ramp(.16,.57,grade),cover=Ramp(.19,.76,s->Soil);
    const double concave=Ramp(-.22,.84,bowl/8.);
    const double shelter=unit(.42*(1.-s->Exposure)+.46*lee/8.+.12*concave);
    const double bench=gentle*Ramp(1.4,7.8,rise)*Ramp(.5,5.8,drop)*(.48+.52*cover);
    const double pocket=cover*(1.-Ramp(.36,.80,grade))*
        (.46*Ramp(.08,1.9,walls)+.26*concave+.28*Ramp(.012,.27,fine));
    const double depth=s->Soil*(.12+.33*gentle+.21*concave+.16*shelter)*
        (1.-.62*s->Bedrock)+std::min(.56,fine)*(.58+.42*cover);
    const double exposed=unit(.52*s->Bedrock+.27*Ramp(.22,.76,grade)+
        .21*Ramp(.012,.19,s->ScourM))*(1.-Ramp(.12,.68,depth));
    const double wet=gentle*Ramp(.33,.71,s->Moisture)*
        (.45*concave+.31*Ramp(32.,680.,s->AreaM2)+.24*Ramp(.02,.20,fine));
    // Weighted sums can round past a unit endpoint under reassociation.
    // Depth is measured in metres and must not be normalized.
    return Land{unit(bench),unit(pocket),shelter,depth,unit(exposed),unit(wet)};
}

}

// The site must be the value just sampled on this world at (x,y).
inline std::optional<Land> FromSite(const Valley::World& w,double x,double y,const Valley::Site& site)
{
    if (!Supported(w) || !(std::abs(x)<=496. && std::abs(y)<=496.)) return {};
    return Detail::ReadLand(w,x,y,&site);
}

inline std::optional<Land> At(const Valley::World& w,double x,double y)
{
    if (!Supported(w) || !(std::abs(x)<=496. && std::abs(y)<=496.)) return {};
    const auto s=w.At(x,y);
    return s ? Detail::ReadLand(w,x,y,&*s) : std::nullopt;
}

namespace Support
{
// Right triangle, local coordinates from (X,Y) along the two signed legs.
// H in metres. East, North are world dz/dx, dz/dy.
struct Face
{
    double X,Y,H,Sign,East,North;
    double Height(double x,double y) const {return H+East*(x-X)+North*(y-Y);}
};
template<class Visit>
inline bool Faces(const Valley::World& w,double left,double bottom,double right,double top,Visit&& visit)
{
    if (!(left>=-508. && right<=508. && bottom>=-508. && top<=508. &&
        right>=left && top>=bottom && right-left<=16. && top-bottom<=16.)) return false;
    for (int j=int(std::ceil(bottom*.25))-1;j<=int(std::floor(top*.25));++j)
    for (int i=int(std::ceil(left*.25))-1;i<=int(std::floor(right*.25));++i)
    {
        const int k=Valley::Index(i+128,j+128);
        const double a=w.HeightCm(k),b=w.HeightCm(k+1);
        const double c=w.HeightCm(k+257),d=w.HeightCm(k+258);
        if (!visit(Face{4.*i,4.*j,.01*a,1.,(b-a)/400.,(c-a)/400.}) ||
            !visit(Face{4.*i+4.,4.*j+4.,.01*d,-1.,(d-c)/400.,(d-b)/400.})) return false;
    }
    return true;
}
inline bool Inland(const Valley::Site& s,double r)
{
    return s.ChannelM>=13.+r && s.CoastM>=5.+r && s.ElevationM>=2.9 && s.ElevationM<=89.;
}
}

struct Patch
{
    double Z,Grade,Above,Below;
    bool operator==(const Patch&) const=default;
};

// Closed disc. An affine height extremum lies at a clipped edge endpoint
// or a point on the circle in the positive or negative gradient direction.
// Include point contacts on an edge when reporting worst touched grade.
inline std::optional<Patch> CrownFootprint(const Valley::World& w,double x,double y,double r)
{
    if (!Supported(w) || !(r>0. && r<=6.)) return {};
    const auto s=w.At(x,y);
    if (!s || !Support::Inland(*s,r)) return {};
    Patch out{s->ElevationM,0.,0.,0.};
    bool found=false;
    const bool valid=Support::Faces(w,x-r,y-r,x+r,y+r,[&](const Support::Face& f)
    {
        const double a=f.Sign*(x-f.X),b=f.Sign*(y-f.Y),g=std::hypot(f.East,f.North);
        bool hit=false;
        const auto take=[&](double u,double v)
        {
            const double z=f.H+f.Sign*(u*f.East+v*f.North)-out.Z;
            out.Above=std::max(out.Above,z);
            out.Below=std::max(out.Below,-z);
            hit=true;
        };
        const auto edge=[&](double u,double v,double du,double dv)
        {
            const double q=du*du+dv*dv;
            const double t=((a-u)*du+(b-v)*dv)/q;
            const double cross=(a-u)*dv-(b-v)*du;
            const double h=r*r-cross*cross/q;
            if (h< -1.e-12) return;
            const double half=std::sqrt(std::max(0.,h)/q);
            const double lo=std::max(0.,t-half),hi=std::min(4.,t+half);
            if (lo>hi+1.e-12) return;
            take(u+lo*du,v+lo*dv);
            take(u+hi*du,v+hi*dv);
        };
        edge(0.,0.,1.,0.);
        edge(0.,0.,0.,1.);
        edge(4.,0.,-1.,1.);
        if (a>=0. && b>=0. && a+b<=4.) take(a,b);
        if (g>0.)
            for (double t:{-r/g,r/g})
            {
                const double u=a+t*f.East,v=b+t*f.North;
                if (u>=0. && v>=0. && u+v<=4.) take(u,v);
            }
        if (hit)
        {
            found=true;
            out.Grade=std::max(out.Grade,g);
        }
        return true;
    });
    if (!valid || !found || out.Z-out.Below<=1.2) return {};
    return out;
}

// Keep the existing root-screen contract, including its 4 m rejection.
inline std::optional<Patch> Footprint(const Valley::World& w,double x,double y,double r)
{
    if (!(r>0. && r<=4.)) return {};
    return CrownFootprint(w,x,y,r);
}
}
