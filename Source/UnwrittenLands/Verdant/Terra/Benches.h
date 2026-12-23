#pragma once
#include "SpursStudy.h"
#include "BoulderSupport.h"
#include <algorithm>

#if defined(_MSC_VER)
#pragma float_control(precise, on, push)
#endif

namespace Terra::Valley::Benches
{
// Separate whole-surface identity. The four-metre digest intentionally
// matches Spurs. Never authorize a bed, placement or save by digest alone.
inline constexpr Coast::U32 Producer=0x5453010au;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return producer==Producer && Spurs::Matches(f,version,Spurs::Producer,digest);
}
inline World Generate(const Coast::Field& f)
{
    if (!Matches(f,Recipe,Producer,Spurs::Signature)) return {};
    auto w=Spurs::Generate(f);
    if (!w.Valid() || !Spurs::Matches(f,Recipe,w.Producer,w.Digest)) return {};
    w.Producer=Producer;
    return w;
}

struct Grant
{
    bool FreshUnedited=false,RebuildAllContacts=false,StockBoulderFit=false;
};

// Accumulate once per unique emitted node. Reject an incomplete or
// mismatched build before publication, including a repeat owner at a seam.
struct Receipt
{
    Coast::U32 Changed=0,Shape=0;
    bool Complete() const {return Changed==5053 && Shape==0x983ec1f2u;}
};

class Plan
{
    struct Reach
    {
        double Along,Width,Bend,Apron,Rock,Stage;
    };
    struct Seat { double X,Y,R; };
    std::vector<Reach> Curve;
    std::vector<Seat> Seats;
    Coast::Field Field{};
    static Coast::U32 CurveKey(const Coast::Rill& r)
    {
        Coast::U32 key=Producer;
        for (int i=0;i<r.Count;++i)
        {
            const auto& a=r.Path[i];
            for (double v:{a.X,a.Y,a.Z,a.Along,r.Width[i],r.Turn[i],r.Apron[i],r.Stone[i]})
            {
                if (!(std::abs(v)<1024.)) return 0;
                key=Coast::Scramble(key^Coast::U32(int(std::round(1000.*v))));
            }
        }
        return key;
    }
    Plan()=default;
public:
    Uplands::Survey Proof{};
    Coast::U32 CurveDigest=0;
    size_t Bytes() const {return sizeof(Plan)+Curve.capacity()*sizeof(Reach)+Seats.capacity()*sizeof(Seat);}

    // Build once before tidal extension from the actual signed course.
    // No retained reference to mutable course data or native objects.
    static std::optional<Plan> Prepare(const Coast::Field& f,int version,const World& w,
                                     const Coast::Rill& r,const Coast::Discharge& q,Grant grant)
    {
        if (!grant.FreshUnedited || !grant.RebuildAllContacts || !grant.StockBoulderFit ||
            !Matches(f,version,w.Producer,w.Digest)) return {};
        auto proof=Crags::Check::Aligned(Spurs::Signature,f,version,w,r,q);
        if (!proof) return {};
        Plan out;
        out.CurveDigest=CurveKey(r);
        if (out.CurveDigest!=0xdd174a87u) return {};
        out.Field=f;
        out.Proof=*proof;
        out.Curve.reserve(r.Count);
        const auto z=[&](int k){return w.HeightCm(k);};
        std::vector<unsigned char> seen(186*186);
        for (int i=0;i<r.Count;++i)
        {
            // Average the signed deflection over several channel widths.
            // Let the strongest bar develop a little downstream of the apex.
            const auto& a=r.Path[i];
            double sum=0.,weight=0.;
            for (int j=std::max(i-6,0);j<=std::min(i+4,r.Count-1);++j)
            {
                const double fraction=1.-Coast::Ramp(0.,7.,std::abs(r.Path[j].Along-a.Along+1.2));
                sum+=r.Turn[j]*fraction;
                weight+=fraction;
            }
            out.Curve.push_back({a.Along,r.Width[i],sum/weight,r.Apron[i],r.Stone[i],a.Z});
            // Include dry rock as well as the two actual water obstacles.
            // Five and a half metre source cells, with >16 m search halo.
            const int x=int(std::floor(a.X/5.5)),y=int(std::floor(a.Y/5.5));
            for (int row=y-3;row<=y+3;++row)
            for (int col=x-3;col<=x+3;++col)
            {
                if (row< -93 || row>=93 || col< -93 || col>=93) continue;
                auto& used=seen[(row+93)*186+col+93];
                if (used) continue;
                used=1;
                Coast::StoneSite s;
                if (!Coast::BoulderAt(f,col,row,true,z,s) || !BoulderSupported(version,s,z)) continue;
                // Circumsphere of the original asymmetric mesh bounds
                // plus a full 25 cm terrain triangle diagonal.
                const double radius=std::hypot(1.125*s.Scale,.911*s.ScaleY,.972*s.ScaleZ)+.36;
                out.Seats.push_back({s.X,s.Y,radius});
            }
        }
        return out;
    }

    // Immediately after Discharge::Apply, before writing ANY vertex.
    // Use the one existing RillPatch owner, i,j are signed lattice keys.
    // Only dry shelves, no change to wet triangles, tail, depth or flow.
    void Adjust(int i,int j,double floor,Coast::RillVertex& v,Receipt& receipt) const
    {
        using Coast::Ramp;
        using Coast::Mix;
        if (Curve.empty() || i< -2048 || i>2048 || j< -2048 || j>2048 || !(floor<1024. &&
            std::abs(v.Cross)<8. && v.Depth<=-.13 && v.Wet==0. && v.Bed>1.65 && v.Bed<floor &&
            v.Along>6. && v.Along<Curve.back().Along-12.)) return;
        const auto b=std::lower_bound(Curve.begin(),Curve.end(),v.Along,
            [](const Reach& a,double at){return a.Along<at;});
        if (b==Curve.begin() || b==Curve.end()) return;
        const auto& a=*(b-1);
        const double t=(v.Along-a.Along)/(b->Along-a.Along);
        const double stage=Mix(a.Stage,b->Stage,t);
        const double bank=std::abs(v.Cross)-Mix(a.Width,b->Width,t);
        const double head=v.Bed-stage-.14;
        if (bank<=.79 || bank>=3.22 || stage<=1.6 || head<=0.) return;
        const double bend=Mix(a.Bend,b->Bend,t)*std::copysign(1.,v.Cross);
        const double power=Ramp(.003,.043,std::abs(bend));
        if (power<=0.) return;
        const double x=.25*i,y=.25*j;
        double clear=1.;
        for (const auto& seat:Seats)
        {
            const double u=x-seat.X,h=y-seat.Y;
            if (std::abs(u)>seat.R+1. || std::abs(h)>seat.R+1.) continue;
            const double d=std::sqrt(u*u+h*h)-seat.R;
            if (d<=0.) return;
            clear=std::min(clear,Ramp(0.,1.,d));
        }
        const double apron=Mix(a.Apron,b->Apron,t);
        const double stone=Mix(a.Rock,b->Rock,t);
        const double silt=Field.Noise(x,y,2.1,17521);
        const double run=Field.Noise(x,y,6.7,17522);
        // Keep a triangle diagonal plus the wet fringe off the dry toe.
        // Return gradually to the floor where the original cut runs out.
        const double toe=Ramp(.79,1.38+.10*silt,bank);
        const double back=1.-Ramp(1.17+.26*apron,2.48+.27*apron+.14*run,bank);
        const double strength=clear*power*toe*back*Ramp(1.6,2.4,stage)*Ramp(6.,14.,v.Along)*
            Ramp(0.,.14,floor-v.Bed)*(.78+.16*run+.06*silt);
        // Shape inherited deposits. This does not exchange sediment with
        // a running water simulation or add any new discharge source.
        const double cut=std::min(.117-.028*stone,.43*head);
        const double fill=std::min(.16,.73*(floor-v.Bed))*Ramp(0.,.11,head);
        const double delta=.001*std::round(1000.*strength*(bend>0.?fill:-cut));
        if (!delta) return;
        v.Bed+=delta;
        const double reveal=Ramp(.006,.095,std::abs(delta))*(bend>0.?.86:.58-.28*stone);
        v.Gravel=Mix(v.Gravel,1.,reveal);
        ++receipt.Changed;
        const auto key=Coast::Scramble(Coast::U32(i*8192+j));
        const auto step=Coast::U32(int(std::round(1000.*delta)));
        receipt.Shape+=Coast::Scramble(key^step);
    }
};
}
#if defined(_MSC_VER)
#pragma float_control(pop)
#endif
