#pragma once
#include "Bodies.h"
#include "../Arbor/Epiphytes.h"

namespace Verdant::Relics::NurseLog
{
// One disposable woodland trial, keyed to the original storm. No new
// grants and no second population. V3 owns all rooted plants.
inline constexpr std::uint64_t Treefall=9537249463940356182ull;
inline constexpr std::uint64_t Wood=0x935b84b7db428fe9ull;
struct Growth
{
    std::uint64_t Id;
    unsigned Code;
    double X,Y,Radius;
    bool operator==(const Growth&) const=default;
};
// Match Colonies::Snap's multiplication, including the one-ULP
// distinction from parsing the rounded decimal for the second Y.
inline constexpr std::array<Growth,3> Regrowth={{
    {879127717239ull,503,-205.742,126.471,.21039999999999998},
    {879127717240ull,503,-206.297,.001*126588,.20199999999999999},
    {879127733646ull,412,-208.340,130.330,.38731005589262857}
}};

static_assert(Regrowth[1].Y==126.58800000000001 && Regrowth[1].Y!=126.588);

// Arbor A33 upward shell in all four tiers. Host-relative metres.
// Each growth must span the entire signed bark interval and stop within
// the existing closed band. No WPO, extra scale, new body or ground root.
namespace A48=Arbor::Epiphytes;
static_assert(A48::Host==Uprooted && A48::Community==455 && A48::Spall.Code==456);
inline constexpr auto Patches=std::to_array(A48::Seats);
static_assert(Patches.size()==3);
inline constexpr unsigned Epiphytes=A48::Community;
inline constexpr double HalfX=A48::HalfX,HalfY=A48::HalfY,Ceiling=A48::Top;
inline constexpr double Radius=.166,Depth=.016;
struct Volume
{
    Point Centre;
    double RadiusM,LowM,HighM;
    bool operator==(const Volume&) const=default;
};
struct Community
{
    std::uint64_t SourceToken,Token;
    Frame Pose;
    History Past;
    std::array<Contact,11> Strip;
    Soil Scar;
    std::array<Volume,3> BarkHolds;
    bool operator==(const Community&) const=default;
};

inline bool Within(const FirstGrowth::Candidates& sites,const Volume& v)
{
    // One single signed part must enclose the entire projected cylinder.
    // Its existing claim also excludes hidden and later grants.
    for (const auto& p:sites.Parts)
        if (p.Event==Treefall && p.Form==Uprooted && p.LowM<=v.LowM && p.HighM>=v.HighM &&
            std::hypot(v.Centre.X-p.X,v.Centre.Y-p.Y)+v.RadiusM<=p.RadiusM) return true;
    return false;
}

inline Volume Enclose(const Frame& f,A48::Seat b)
{
    const double low=b.Bottom;
    const auto p=f.At(b.X,b.Y,(low+Ceiling)*.5);
    const double r=std::hypot(HalfX,HalfY)+.5*(Ceiling-low)*std::hypot(f.Up.X,f.Up.Y);
    const double dz=HalfX*std::abs(f.Forward.Z)+HalfY*std::abs(f.Side.Z)+.5*(Ceiling-low)*f.Up.Z;
    return {p,r,p.Z-dz,p.Z+dz};
}

// Survey only. Ground includes current root, rock, lane, water and large
// holds. Permit checks all other final rights, including hidden plants.
// Realized confirms the exact bound, visible V3 entry on this generation.
// A soil change needs a new complete terrain and physical recheck.
template<class Ground,class Permit,class Realized>
std::optional<Community> SurveySite(const World& w,const Canopy& trees,std::uint64_t token,
    const FirstGrowth::Candidates& sites,const Bodies::Item& item,const Ground& ground,
    const Permit& permit,const Realized& realized)
{
    if (token<=sites.Token || !Bodies::Exact(sites) || sites.Frame.Expected!=Wood ||
        item.Event!=Treefall || item.Form!=Uprooted || item.Shelter) return {};
    const Address key{Treefall,sites.Frame.Snapshot,w.Producer,Revision};
    unsigned index=0;
    const auto held=[&](double x,double y,double r,double low,double high){
        for (const auto& p:sites.Parts)
            if (p.Event==Treefall && p.Ordinal==index)
            {
                ++index;
                return p.Form==Uprooted && p.Count==73 && p.X==x && p.Y==y &&
                       p.RadiusM==r && p.LowM==low && p.HighM==high;
            }
        return false;
    };
    const auto e=Revisit(w,trees,sites.Token,key,ground,held);
    if (!e || index!=73 || e->Bed.Pose!=item.Pose || !e->RootPit ||
        e->Past.Stage!=Phase::Humus || !(e->Past.Moss>0. && e->Past.Fungi>0.) ||
        std::count(sites.Logs.begin(),sites.Logs.end(),*e)!=1) return {};
    Community result{sites.Token,token,item.Pose,e->Past,e->Keel,*e->RootPit,{}};
    auto& scar=result.Scar;
    scar.RadiusM=Radius;
    const auto centre=scar.Centre;
    const auto& f=result.Pose;
    // Preserve support and the unused side entrance. Include projected
    // lateral slope and the maximum allowed displacement of the scar.
    const double vertical=(Radius*std::hypot(f.Up.X,f.Up.Y)+Art::MaxResidual)/f.Up.Z;
    const auto local=Bodies::LocalPoint(f,centre);
    const double extent=Radius+vertical*std::hypot(f.Up.X,f.Up.Y);
    for (const auto& pad:Art::PlateFeet)
        if (std::hypot(local.X-pad.X,local.Y-pad.Y)<=extent+pad.Radius) return {};
    if (!(local.X-extent>-.50 && local.X+extent<0. && local.Y-extent>-1.07 && local.Y+extent<.75 &&
          std::abs(local.Z)+Depth<=Art::MaxResidual && ground(centre.X,centre.Y,Radius)==true)) return {};
    const Volume pit{centre,Radius,centre.Z-vertical,centre.Z+vertical};
    if (!Within(sites,pit) || permit(pit,token)!=true) return {};
    for (std::size_t i=0;i<Patches.size();++i)
    {
        const auto v=Enclose(f,Patches[i]);
        if (!Within(sites,v) || permit(v,token)!=true) return {};
        result.BarkHolds[i]=v;
    }
    for (const auto& g:Regrowth)
        if (realized(g,token)!=true) return {};
    return result;
}

// Check actual V3 regrowth and admission separately. Resolving a plan
// does not imply a realized stand or a registered physical body.
template<class Ground,class Permit,class Visible,class Live>
std::optional<Community> Resolve(const Woods::Rights& rights,const FirstGrowth::Candidates& sites,
    const Bodies::Item& item,const Ground& ground,const Permit& permit,const Visible& visible,const Live& live)
{
    const auto token=rights.Token;
    if (!rights.Current() || live(item,token,Wood)!=true) return {};
    const auto rows=rights.Prior.Resolve(rights.Trees,rights.Land,token);
    if (!rows) return {};
    const auto realized=[&](const Growth& g,std::uint64_t generation){
        const Woods::Bud* found=nullptr;
        for (const auto& b:*rows)
            if (b.Id==g.Id)
            {
                if (found || Growth{b.Id,b.Code,b.X,b.Y,b.RadiusM}!=g) return false;
                found=&b;
            }
        return found && visible(*found,generation)==true;
    };
    auto result=SurveySite(rights.Land,rights.Trees,token,sites,item,ground,permit,realized);
    if (!result || !rights.Current() || live(item,token,Wood)!=true) return {};
    return result;
}
}
