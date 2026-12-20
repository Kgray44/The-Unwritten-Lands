#pragma once
#include "FirstGrowth.h"

namespace Verdant::Relics::Bodies
{
// Island metres, unit scale. A33 c9ead4c6 / 6d7d6a41. A capsule's
// endpoints are hemisphere centres. The same simple body serves all LODs.
struct Capsule
{
    Point A,B;
    double Radius;
};
struct Den
{
    std::uint64_t Event,Tree,Token,Receipt,SourceToken;
    std::uint32_t Key;
    Frame Pose;
    double WidthM,HeightM,DepthM,TurnRadiusM;
    bool operator==(const Den&) const=default;
};

inline Point Delta(Point a,Point b){return {a.X-b.X,a.Y-b.Y,a.Z-b.Z};}
inline Point Along(Point a,Point d,double t){return {a.X+t*d.X,a.Y+t*d.Y,a.Z+t*d.Z};}
inline double Dot(Point a,Point b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
inline Point LocalPoint(const Frame& f,Point p)
{
    const auto q=Delta(p,f.Origin);
    return {Dot(q,f.Forward),Dot(q,f.Side),Dot(q,f.Up)};
}
inline Capsule Place(const Frame& f,const Capsule& c)
{
    const auto at=[&](Point p){return f.At(p.X,p.Y,p.Z);};
    return {at(c.A),at(c.B),c.Radius};
}

// Closed segment distance, including parallel axes and sphere sweeps.
inline double Gap(const Capsule& p,const Capsule& q)
{
    const auto a=Delta(p.B,p.A),b=Delta(q.B,q.A),c=Delta(p.A,q.A);
    const double aa=Dot(a,a),bb=Dot(b,b),ab=Dot(a,b),ac=Dot(a,c),bc=Dot(b,c);
    const double det=aa*bb-ab*ab;
    const auto clamp=[](double t){return std::clamp(t,0.,1.);};
    double u=det>1.e-18 ? clamp((ab*bc-ac*bb)/det) : 0.;
    const double v=bb>0. ? clamp((ab*u+bc)/bb) : 0.;
    if (aa>0.) u=clamp((ab*v-ac)/aa);
    const auto d=Along(Along(c,a,u),b,-v);
    return std::sqrt(Dot(d,d))-p.Radius-q.Radius;
}

struct Layout
{
    std::array<Capsule,56> Segments{};
    unsigned Count=0;
    // Prototype authors work in cm. All public geometry is SI.
    constexpr void Add(double x,double y,double z,double u,double v,double w,double r)
    {
        Segments[Count++]={{.01*x,.01*y,.01*z},{.01*u,.01*v,.01*w},.01*r};
    }
    constexpr void Chamber(double x,double y)
    {
        // Feet, side forks, overhead ribs, roof and split rear root.
        for (double s:{-1.,1.})
        {
            for (double i:{6.,79.}) Add(x+i,y+39*s,-1,x+i-2,y+39*s,53,6.8);
            Add(x+6,y+39*s,13,x+78,y+40*s,16,5.8);
            Add(x+6,y+39*s,48,x+78,y+40*s,45,5.6);
            Add(x+33,y+42*s,32,x+76,y+39*s,38,4.5);
            Add(x+7,y+27*s,64,x+94,y+25*s,63,5.8);
            Add(x+95,y+24*s,61,x+109,y+10*s,34,6.5);
        }
        for (double i:{6.,79.}) Add(x+i,y-33,63,x+i,y+33,63,6.);
        Add(x+7,y-1,69,x+96,y-3,66,6.5);
        Add(x+10,y+12,67,x+91,y+14,66,4.3);
        Add(x+96,y-3,66,x+109,y-1,33,6.);
        Add(x+109,y,34,x+111.5,y,-1.5,6.2);
    }
    constexpr void Plate()
    {
        Add(10,0,5.5,6,-12,57,13);
        Add(5,-14,55,-4,-8,83.5,10);
        Add(5,0,28,7,-35,34,11);
        Add(7,-33,34,8,-56,21,9);
        Add(8,-56,21,8,-56,0,7);
        Add(4,5,33,-19,65,63,8);
        // Persistent major broken roots. The fine whiskers remain visual.
        Add(2,8,46,-30,50,90,3.4);
        Add(2,5,51,-28,38,110,3.5);
        Add(2,-2,52,-29,16,113,3.5);
        Add(1,-8,53,-27,-5,117,3.6);
        Add(-1,-18,47,-30,-41,94,3.4);
        Add(-1,-24,46,-30,-60,92,3.4);
        Add(3,-31,44,-30,-84,85,3.5);
        Add(2,-28,35,-31,-75,56,3.4);
        Add(1,-36,32,-31,-102,45,3.4);
        // Lifted root 6, from the third section through the elbow.
        // The tip sphere ends just inside the torn end at every tier.
        Add(-7.88,-16.75,65.55,-17.32,-20.02,81.87,3.4);
        Add(-17.32,-20.02,81.87,-32.24,-23.51,99.22,1.55);
    }
    constexpr void Bole(bool hollow)
    {
        if (hollow)
        {
            // Fourteen longitudinal staves around the 13 cm open bore.
            for (int i=0;i<14;++i)
            {
                constexpr double ring[][2]={{20,0},{18.02,8.68},{12.47,15.64},{4.45,19.50},
                    {-4.45,19.50},{-12.47,15.64},{-18.02,8.68},{-20,0},{-18.02,-8.68},
                    {-12.47,-15.64},{-4.45,-19.50},{4.45,-19.50},{12.47,-15.64},{18.02,-8.68}};
                Add(5,ring[i][0],23+ring[i][1],72,ring[i][0],23+ring[i][1],4.6);
            }
        }
        Add(hollow ? 89 : 24,0,23,147,.7,22.1,23.6);
        Add(148,.7,22.1,241,0,20,22.0);
        Add(240,0,20,360,-.9,18.2,20.);
        Add(357,-.9,18.2,474,0,18,19.);
        Add(471,0,18,553,.8,17.3,18.5);
        Add(551,.8,17.3,581,.9,18.8,17.6);
        Add(50,0,.2,550,0,.2,3.2);
        // Persisting side pegs from the actual A33 stem centre lines.
        // Stop inside the last broken face, leaving fine tips visual.
        if (hollow)
        {
            Add(79.98,13.32,27.64,95.66,43.39,40.42,2);
            Add(104.71,-3.61,35.44,120.33,-11.86,66.9,2);
            Add(145.16,18.91,26.26,152.12,32.93,29.98,2);
            Add(195.48,18.87,24.24,202.07,32.36,26.81,2);
            Add(229.49,-2.1,34.69,242.25,-5.93,61,2);
            Add(263.82,5.61,29.23,281.38,24.24,60.7,2);
            Add(313.02,-17.11,25.16,319.15,-29.17,29.35,2);
            Add(351.51,2.56,25.98,372.38,17.01,67,2);
            Add(401.66,-1.31,27.93,418.4,-5.93,62.5,2);
            Add(464.04,-14.01,24.76,470.87,-26.63,31.37,2);
            Add(510.77,-6.28,24.47,525.56,-25.81,48.31,2);
            Add(543.17,0.21,29.24,553.1,0.54,49.91,2);
        }
        else
        {
            Add(53.56,-6.28,34.76,70.47,-22.14,66.22,2);
            Add(88.39,8.04,41.27,94.3,12.76,52.64,2);
            Add(133.4,12.19,35.25,142.19,24.27,49.01,2);
            Add(193.55,-14.6,28.18,204.29,-34.49,38.45,2);
            Add(237.43,2.36,34.05,250.79,7.01,61.49,2);
            Add(272.81,-16.22,28.55,279.11,-27.74,34.84,2);
            Add(312.34,-14.38,25.66,321.97,-32.71,33.87,2);
            Add(358.09,6.11,23.32,378.86,40.43,49.66,2);
            Add(404.58,9.89,25.44,417.67,31.79,41.72,2);
            Add(458.56,-11.52,27.62,466.2,-23.45,38.14,2);
            Add(493.24,-6.16,31.47,499.77,-11.52,43.99,2);
            Add(550.83,-6.73,26.09,562.03,-19.99,45.3,2);
        }
    }
    constexpr std::span<const Capsule> All() const {return {Segments.data(),Count};}
    double Clearance(const Capsule& local) const
    {
        double g=1.e6;
        for (const auto& c:All()) g=std::min(g,Gap(c,local));
        return g;
    }
};
inline constexpr auto OverturnBody=[](){Layout l;l.Bole(false);l.Plate();l.Chamber(-26,99);return l;}();
inline constexpr auto MapleBody=[](){Layout l;l.Bole(true);return l;}();
inline constexpr auto ArchBody=[](){Layout l;l.Chamber(0,0);return l;}();
inline constexpr const Layout* For(unsigned code)
{
    return code==Uprooted ? &OverturnBody : code==Hollow ? &MapleBody : code==Undercut ? &ArchBody : nullptr;
}

// A hemisphere's swept centre can only touch this X slab inside its
// radius-expanded interval. Enclose all such centres plus the full
// radius in Y and Z, across BOTH bands at each shared boundary.
inline bool Covered(unsigned code)
{
    const auto* layout=For(code);
    const auto* art=Art::Find(code);
    if (!layout || !art || art->Bands.empty()) return false;
    for (const auto& c:layout->All())
    {
        const double r=c.Radius;
        auto a=c.A,b=c.B;
        if (a.X>b.X) std::swap(a,b);
        if (!(r>0. && a.X-r>=art->Bands.front().X0 && b.X+r<=art->Bands.back().X1)) return false;
        const auto v=Delta(b,a);
        for (const auto& band:art->Bands)
        {
            if (band.X0>b.X+r || band.X1<a.X-r) continue;
            const double lo=v.X>0. ? std::max(0.,(band.X0-r-a.X)/v.X) : 0.;
            const double hi=v.X>0. ? std::min(1.,(band.X1+r-a.X)/v.X) : 1.;
            for (double t:{lo,hi})
            {
                const auto p=Along(a,v,t);
                if (!(p.Y-r>=band.Y0 && p.Y+r<=band.Y1 && p.Z-r>=band.Z0 && p.Z+r<=band.Z1)) return false;
            }
        }
    }
    return true;
}

// Only the four named entrances and the original thirteen log addresses.
// Do not re-elect on observer change, time of day, loading, or reentry.
inline constexpr std::uint64_t RidgeReceipt=0xd83e805d757882c0ull;
inline constexpr std::uint64_t Removed=16247572673260448576ull;
inline bool Exact(const FirstGrowth::Candidates& batch)
{
    const auto& f=batch.Frame;
    if (!batch.Token || f.Version!=3 || f.Parts!=batch.Parts.size() ||
        f.Groups!=batch.Logs.size()+batch.Arches.size() || f.Expected!=FirstGrowth::Detail::Stamp(batch)) return false;
    for (const auto& r:FirstGrowth::Detail::Recipes)
    {
        const auto& ref=r.Frame;
        if (ref.Snapshot!=f.Snapshot || ref.Seed!=f.Seed || ref.Digest!=f.Digest ||
            ref.Producer!=f.Producer) continue;
        const bool ridge=f.Digest==0xcdc194a5u;
        return f.Expected==(ridge ? RidgeReceipt : ref.Expected) && f.Groups==ref.Groups-unsigned(ridge) &&
               f.Parts==ref.Parts-(ridge ? 24u : 0u);
    }
    return false;
}

struct Item
{
    std::uint64_t Event;
    unsigned Form;
    Frame Pose;
    std::optional<Den> Shelter;
};

// Refit each site from the actual signed stand. Bind the transforms to
// the same exact ordered packet, not just its ID or an array of poses.
// Run before plant Step, stage privately, then commit only on the
// corresponding final floor generation after all prior bodies clear.
template<class Prior,class Ground,class Lane,class Authorized>
std::optional<std::vector<Item>> Prepare(const World& w,const Canopy& trees,const Woods::CanopyLayer& early,
    FirstGrowth::Request request,const Prior& prior,const Ground& ground,const Lane& lane,
    const Authorized& external,const FirstGrowth::Candidates& sites,std::uint64_t generation)
{
    if (!Covered(Uprooted) || !Covered(Hollow) || !Covered(Undercut)) return {};
    if (generation<=sites.Token || !Exact(sites) || sites.Token!=request.Token) return {};
    const auto live=FirstGrowth::ResolveFresh(w,trees,early,request,prior,ground,lane,external);
    if (!live || !Exact(*live) || live->Frame.Expected!=sites.Frame.Expected ||
        live->Arches!=sites.Arches || live->Logs!=sites.Logs) return {};
    std::vector<Item> ready;
    for (const auto& a:live->Arches)
    {
        if (a.Code!=Undercut || a.Id==Removed || a.Key==1103724533) return {};
        const auto& f=a.Bed.Pose;
        const Den proof{a.Id,a.TreeId,generation,sites.Frame.Expected,sites.Token,a.Key,f,.42,.44,.82,.23};
        ready.push_back({a.Id,a.Code,f,proof});
    }
    for (const auto& e:live->Logs)
    {
        if ((e.Code!=Uprooted && e.Code!=Hollow) || e.Token!=sites.Token) return {};
        for (const auto& p:e.Keel)
            if (!(p.ClearanceM>=-.050 && p.ClearanceM<=-.011 && p.RadiusM==.035)) return {};
        ready.push_back({e.Id,e.Code,e.Bed.Pose,{}});
    }
    return ready;
}
}
