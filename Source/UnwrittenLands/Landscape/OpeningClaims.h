#pragma once
#include "../Verdant/Biosphere/Interlock.h"
#include <algorithm>
#include <cmath>
#include <span>
#include <string_view>
#include <vector>

namespace Living::OpeningClaims
{
namespace W=Verdant::Biosphere::Woodland;
using I=W::Interlock;
enum class Kind : unsigned char { Approach,Opening };
struct End { double X,Y,CeilingM; };
struct Segment { Kind Use; End A,B; double RadiusM; };

// Each approach sweeps a horizontal disc. Supply an absolute upper bound
// for required clear height over that ENTIRE disc, interpolated along AB.
// Split at terrain breaks or use a constant conservative ceiling. Openings
// reserve the vertical column. A==B is a disc. All units are island metres.
// No camera, regenerated path, installed tree, or selected test pose here.
inline constexpr unsigned MaxSegments=512;
inline constexpr double Guard=2.*I::Pad; // host pad on each object
static_assert(I::Pad>=W::CrownContest::ReadbackM);
namespace Detail
{
inline bool Valid(const Segment& s)
{
    const auto inside=[](End p){
        return std::abs(p.X)<=512. && std::abs(p.Y)<=512. && std::isfinite(p.CeilingM);
    };
    return (s.Use==Kind::Approach || s.Use==Kind::Opening) &&
        inside(s.A) && inside(s.B) && s.RadiusM>0. && s.RadiusM<=1024. &&
        std::isfinite(s.A.CeilingM-s.B.CeilingM);
}

// Clip the station interval by height first. A rising trail can reach
// the limb beyond the closest point on the original segment. Checking
// height only at that closest point would miss an actual obstruction.
inline bool Hits(const Segment& s,double x,double y,double radius,double bottom,bool column)
{
    const auto& a=s.A;
    const auto& b=s.B;
    const double dx=b.X-a.X,dy=b.Y-a.Y,d2=dx*dx+dy*dy;
    constexpr double slack=1.e-9;
    double first=0.,last=1.;
    if (!column)
    {
        const double cut=bottom-Guard-slack;
        if (cut>std::max(a.CeilingM,b.CeilingM)) return false;
        if (cut>a.CeilingM) first=(cut-a.CeilingM)/(b.CeilingM-a.CeilingM);
        if (cut>b.CeilingM) last=(a.CeilingM-cut)/(a.CeilingM-b.CeilingM);
    }
    const double t=d2>0. ? std::clamp(((x-a.X)*dx+(y-a.Y)*dy)/d2,first,last) : first;
    const double u=x-(a.X+t*dx),v=y-(a.Y+t*dy);
    const double reach=s.RadiusM+radius+Guard+slack;
    return u*u+v*v<=reach*reach;
}
}

class Deck
{
    I::Ticket Stamp{};
    const W::World* Land=nullptr;
    std::vector<Segment> Holds;
public:
    Deck()=default;
    Deck(const Deck&)=delete;
    Deck& operator=(const Deck&)=delete;

    // Host supplies an independently stamped, complete immutable claim set.
    // A deliberately empty set still needs a matching nonzero stamp.
    bool Bind(const I::Ticket& k,const W::World& w,std::uint64_t claimsStamp,
              std::size_t expected,std::span<const Segment> segments)
    {
        if (Land || !w.Valid() || !k.Claims || !k.Generation || !k.Art ||
            !W::CrownContest::Allows(k.Policy,I::Meeting::Apart) ||
            k.Seed!=w.Field.Seed || k.Producer!=w.Producer || k.Digest!=w.Digest ||
            claimsStamp!=k.Claims || expected!=segments.size() || expected>MaxSegments ||
            !std::all_of(segments.begin(),segments.end(),Detail::Valid)) return false;
        if (expected) Holds.assign(segments.begin(),segments.end());
        Land=&w;
        Stamp=k;
        return true;
    }
    bool Current(const I::Ticket& k,const W::World& w) const
    {
        return Land==&w && k==Stamp && w.Valid() && k.Seed==w.Field.Seed &&
               k.Digest==w.Digest && k.Producer==w.Producer;
    }

    // Tail of the sole host.Check. Prior includes every external right
    // and, at both readbacks, the measured bound for this exact proposal.
    // Never create a Clear, lower a reported error or substitute a pose.
    I::Sample Screen(const I::Ticket& k,const W::World& w,const I::Winner& a,
                     I::Phase phase,I::Sample prior) const
    {
        using A=I::Answer;
        using P=I::Phase;
        if (!Current(k,w) || (phase!=P::Offer && phase!=P::Registered && phase!=P::Packed))
            return {};
        if (prior.Result!=A::Clear) return prior;
        if (!(prior.ErrorM>=0. && prior.ErrorM<=W::CrownContest::ReadbackM) ||
            (phase==P::Offer && prior.ErrorM!=0.)) return {};
        const auto& p=a.Plant.Tree;
        const auto& shape=a.Shape;
        if (!p.Id || !(p.Scale>0. && std::isfinite(p.Scale) && std::abs(p.X)<=512. &&
            std::abs(p.Y)<=512. && std::isfinite(p.Z) && shape.Root>0. &&
            shape.Radius>=shape.Root && std::isfinite(shape.Radius))) return {};
        // Interlock supplies the sealed Measure result. The optional
        // oriented tip planes may be absent, never truncate to Hard.
        if (!shape.Model || shape.Model->Code!=p.Form || !shape.Model->Mesh) return {};
        const std::string_view name=a.Plant.Slope && p.Form==203 ?
            "SM_Scaffold_Reach" : shape.Model->Mesh;
        if (shape.Mesh!=name) return {};
        const auto full=shape.Model->Bands;
        if (full.empty() || full.size()>32 || full.size()!=shape.Hard.size()) return {};
        for (const auto& s:Holds)
        {
            // The body's .16 m radius and offset are inside the full
            // adult root hold. Every sapling also retains its real root.
            if (!Detail::Hits(s,p.X,p.Y,shape.Radius,0.,true)) continue;
            if (s.Use==Kind::Opening || Detail::Hits(s,p.X,p.Y,shape.Root,0.,true))
                return {A::Blocked,prior.ErrorM};
            // Use full moving tissue, even where the ecological contest
            // permits overlap between the soft tips of two trees.
            for (const auto& b:full)
            {
                const double r=b.RadiusM*p.Scale,low=p.Z+b.LowM*p.Scale;
                if (!(r>0. && r<=shape.Radius && std::isfinite(low))) return {};
                if (Detail::Hits(s,p.X,p.Y,r,low,false)) return {A::Blocked,prior.ErrorM};
            }
        }
        return prior;
    }
};
}
