#pragma once
#include "DryContact.h"
#include "../../CoastRill.h"
#include "../../Landscape/Riffle.h"

namespace Verdant::Biosphere::Woodland::Bank
{
// A read of the fitted 25 cm grid after any dry-bank edits. The first
// two components are the packed BedAt W and X values, in centimetres.
// Gravel and Wet come from Banks UV. No current weather or camera state.
struct Node
{
    float StageCm,DepthCm;
    double Gravel,Wet;
    bool Valid() const
    {
        return std::isfinite(StageCm+DepthCm) && Gravel>=0. && Gravel<=1. && Wet>=0. && Wet<=1.;
    }
    double Bed() const {return .01*double(StageCm-DepthCm);}
};
struct Station
{
    Mosaic::Station Point;
    double Along;
};
struct Sample
{
    double Bed,East,North,Gravel,Wet,Depth;
};

template<class Read>
inline std::optional<Sample> At(double x,double y,const Read& read)
{
    if (!(x>=-510. && x<=510. && y>=-510. && y<=510.)) return {};
    const auto face=Coast::RillFace(4.*x,4.*y);
    const auto a=read(face.X,face.Y),b=read(face.X+face.Step,face.Y),c=read(face.X,face.Y+face.Step);
    if (!a || !b || !c || !a->Valid() || !b->Valid() || !c->Valid()) return {};
    return Sample{face.At(a->Bed(),b->Bed(),c->Bed()),4.*face.Step*(b->Bed()-a->Bed()),
        4.*face.Step*(c->Bed()-a->Bed()),face.At(a->Gravel,b->Gravel,c->Gravel),
        face.At(a->Wet,b->Wet,c->Wet),.01*face.At(a->DepthCm,b->DepthCm,c->DepthCm)};
}

// Conservatively bound both triangles in every cell touched by the
// swept disc. A wet corner or missing node rejects the pocket, even if
// all sampled roots happened to be dry. The smaller root square also
// needs a plane residual bound. This excludes the tidal tail entirely.
template<class Read>
inline std::optional<Fit> Contact(const Bud& b,const Sample& s,const Read& read)
{
    const double r=b.RadiusM;
    if (!(r>=b.SupportM && r<=.45 && b.SupportM>0. && s.Bed>=1.5 &&
        b.X>=-510. && b.X<=510. && b.Y>=-510. && b.Y<=510. &&
        std::hypot(s.East,s.North)<=b.MaxGrade)) return {};
    double error=0.;
    const auto low=[](double x,double d){return int(std::floor((x-d)*4.));};
    const auto high=[](double x,double d){return int(std::floor((x+d)*4.))+1;};
    const int left=low(b.X,b.SupportM),right=high(b.X,b.SupportM);
    const int bottom=low(b.Y,b.SupportM),top=high(b.Y,b.SupportM);
    for (int j=low(b.Y,r);j<=high(b.Y,r);++j)
    for (int i=low(b.X,r);i<=high(b.X,r);++i)
    {
        const auto p=read(i,j);
        if (!p || !p->Valid() || p->StageCm<69.f || p->DepthCm>=0.f) return {};
        if (i<left || i>right || j<bottom || j>top) continue;
        const double dz=p->Bed()-s.Bed-(.25*i-b.X)*s.East-(.25*j-b.Y)*s.North;
        error=std::max(error,std::abs(dz));
    }
    if (error>b.ReliefM) return {};
    return Fit{s.Bed,s.East,s.North,error};
}

struct Pocket
{
    Bud Plant;
    Fit Plane;
    double ChannelX,ChannelY,Gravel,Wet;
    bool operator==(const Pocket&) const=default;
};
struct Row
{
    std::array<Pocket,6> Pockets{};
    int Count=0;
};

// Call once per immutable interior station, in ascending order for the
// owner clearance index. Offer only against the same current fitted bed.
// The caller retains every ford, boat, wildlife, stone, prior root and
// construction exclusion plus Confluence contact and dry rim vetoes.
template<class Read>
inline std::optional<Row> Propose(const World& w,const Canopy& canopy,
    std::span<const Station> course,int k,std::uint64_t token,const Read& read)
{
    using Coast::Ramp;
    if (!token || !canopy.Current(w) || !read.Current(w,token) ||
        course.size()>512 || k<3 || k>=int(course.size())-3) return {};
    const auto& p=course[k].Point;
    const auto& a=course[k-3].Point;
    const auto& b=course[k+3].Point;
    if (!(course[k-3].Along<course[k].Along && course[k].Along<course[k+3].Along)) return {};
    const auto section=Mosaic::Profile(a,p,b);
    Row row;
    if (!section.Valid || p.Level<1.65) return row;
    const auto wet=At(p.X,p.Y,read);
    if (!wet || wet->Depth<=0. || std::abs(wet->Bed-p.Bed)>.0001) return {};
    const double d=std::hypot(b.X-a.X,b.Y-a.Y);
    if (!(d>.1)) return {};
    const double dx=(b.X-a.X)/d,dy=(b.Y-a.Y)/d;
    for (int side:{-1,1})
    {
        const auto roll=[&](int n){return Coast::Unit(w.Field.Seed,k,side,20900+n);};
        const double inside=Unit(.5+1.9*section.Bend*side);
        const double corridor=w.Field.Noise(p.X,p.Y,7.4,20980);
        const double grow=Unit(.71+.31*corridor+.21*inside*section.Pool-
                               .46*(1.-inside)*section.Cascade);
        if (roll(0)>=grow) continue;
        // The first dry lip comes from the fitted bed, including dry
        // gravel shifts. Do not plant a wet toe or seed on live wetness.
        double lip=0.;
        for (int n=2;n<=21;++n)
        {
            const double v=.25*n;
            const auto test=At(p.X-side*dy*v,p.Y+side*dx*v,read);
            if (!test) break;
            if (test->Depth<0. && test->Bed>p.Level+.07){lip=v;break;}
        }
        if (!lip) continue;
        const double out=lip+.37+1.51*roll(1),mix=roll(2);
        for (int n=0;n<3;++n)
        {
            const int l=8+6*n;
            const double t=.42*(n-1)+.18*(roll(l)-.5);
            const double across=side*(out+.38*(roll(l+1)-.5)+.27*t*t);
            const auto snap=[](double q){return .001*std::round(1000.*q);};
            const double x=snap(p.X+dx*t-dy*across),y=snap(p.Y+dy*t+dx*across);
            const auto s=At(x,y,read);
            const auto soil=w.At(x,y);
            const auto f=canopy.At(w,x,y);
            if (!s || !soil || !f || s->Depth>=0. || s->Bed<p.Level+.09 || s->Bed>p.Level+1.55) continue;
            const double swale=1.-Ramp(.13,1.18,s->Bed-p.Level);
            const double wash=Unit(.56*s->Gravel+.41*s->Wet+.32*section.Cascade*(1.-inside));
            const double water=Unit(.54*soil->Moisture+.53*swale+.19*s->Wet+.13*inside*section.Pool);
            const double chance=Unit(.30+.47*water+.21*soil->Soil-.71*wash-.19*soil->Bedrock);
            if (roll(l+2)>=chance) continue;
            const double pick=.61*mix+.39*roll(l+3);
            // Green sedge on damp low shelves, small fern on protected
            // cuts, tuft on the drained edge. Leave exposed gravel bare.
            // A sheltered, damp pocket can carry a fern even where the
            // gallery canopy is absent. Do not let a general wet meadow
            // choice mask every such site before testing its shelter.
            const double shelter=Unit(.32*inside+.28*section.Pool+.51*f->Shade+
                .23*(1.-soil->Exposure)+.15*swale-.42*section.Cascade-.38*wash);
            const unsigned code=water>.48 && wash<.38 && shelter>.37 && pick<.55*shelter ? 503u :
                water>.59 && pick<.70 ? 516u : 518u;
            const auto& art=*Vale::Find(code);
            const double size=snap(.56+.29*roll(l+4));
            const auto id=(std::uint64_t(w.Field.Seed)<<32)|0xb2000000ull|
                (std::uint64_t(k)<<3)|unsigned(n+(side>0 ? 4 : 0));
            Bud plant{id,0,code,art.StemClass,x,y,snap(360.*roll(l+5)),size,art.TiltedRadiusM*size,
                art.SupportM*size,.48,.26*art.BuriedM*size};
            const auto fit=Contact(plant,*s,read);
            if (fit) row.Pockets[row.Count++]={plant,*fit,p.X,p.Y,s->Gravel,s->Wet};
        }
    }
    return row;
}
}
