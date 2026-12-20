#pragma once
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <optional>

// A55. Fresh province, before competition. A measured site and the stable
// cell owner determine a model. Never include winner order, tile residency,
// current weather or the eye. Preserve the authority's full precision pose.
namespace Verdant::Arbor::TreeModel
{
inline constexpr unsigned Revision=55;
inline constexpr std::uint32_t MaxVertices[4]={24000,8000,3200,900};
inline constexpr std::uint32_t MaxIndices[4]={72000,24000,9600,2700};
struct Input
{
    std::uint64_t Id{};
    unsigned Form{};
    double Scale{},Yaw{},Exposure{},Maturity{},Grade{},Solar{},Enclosure{},Moisture{};
    // Optional immutable pre-contest cues in island XY. Zero is neutral.
    // Gap and prevailing lee use a unit disk. East,North are dz/dx,dz/dy.
    double GapX{},GapY{},LeeX{},LeeY{},East{},North{};
};

struct Plan
{
    std::uint64_t Key{},Id{};
    unsigned Form{};
    // Scale thousandths, yaw tenths of degrees, remaining cues 1/10000.
    std::array<std::int16_t,14> Traits{};
    // Uniform scale multiplies every SI distance. Support and the limb
    // veto use final cut faces. Keep the stronger V3 margins in all tests.
    static constexpr double RootM=1.15, MaxGrade=.52, ReliefM=.598, CrownM=2.91;
    static constexpr double ClearanceM=1.47, HeightM=11.24, DepthM=.85;
    static constexpr bool ExistingProxy=true;
    static constexpr double TrunkRadiusM=.16, TrunkHeightM=4.67;
    static constexpr double ProxyX=.04,ProxyY=-.02,ProxyZ=1.99;
    bool operator==(const Plan&) const=default;
};
static_assert(sizeof(Plan)==48);

namespace Seed
{
constexpr std::uint64_t Mix(std::uint64_t h)
{
    h=(h^(h>>30))*0xbf58476d1ce4e5b9ull;
    h=(h^(h>>27))*0x94d049bb133111ebull;
    return h^(h>>31);
}
constexpr std::uint64_t Stamp(const Plan& p)
{
    auto h=Mix(p.Id^(std::uint64_t(Revision)<<32)^p.Form);
    for (const auto q:p.Traits) h=Mix(h+0x9e3779b97f4a7c15ull+std::uint16_t(q));
    return h ? h : 1;
}
inline bool Finite(double x)
{
    return ((std::bit_cast<std::uint64_t>(x)>>52)&2047ull)!=2047ull;
}
}

constexpr bool Valid(const Plan& p)
{
    const auto& q=p.Traits;
    if (!p.Id || p.Form!=101 || q[0]<900 || q[0]>1060 || q[1]<0 || q[1]>=3600 ||
        q[4]>5200 || p.Key!=Seed::Stamp(p)) return false;
    for (unsigned i=2;i<8;++i) if (q[i]<0 || q[i]>10000) return false;
    for (unsigned i=8;i<14;i+=2)
    {
        const std::int64_t x=q[i],y=q[i+1],limit=i==12 ? 5201 : 10001;
        if (x*x+y*y>limit*limit) return false;
    }
    return true;
}

inline std::optional<Plan> Resolve(const Input& v)
{
    if (!v.Id || v.Form!=101) return {};
    const double a[]={v.Scale,v.Yaw,v.Exposure,v.Maturity,v.Grade,v.Solar,
                      v.Enclosure,v.Moisture,v.GapX,v.GapY,v.LeeX,v.LeeY,v.East,v.North};
    for (double x:a) if (!Seed::Finite(x)) return {};
    if (a[0]<.90 || a[0]>1.06 || std::abs(a[1])>360. || a[4]>Plan::MaxGrade) return {};
    for (unsigned i=2;i<8;++i) if (a[i]<0. || a[i]>1.) return {};
    for (unsigned i=8;i<14;i+=2)
    {
        const double cap=i==12 ? Plan::MaxGrade : 1.;
        if (std::abs(a[i])>cap || std::abs(a[i+1])>cap ||
            a[i]*a[i]+a[i+1]*a[i+1]>cap*cap+1.e-12) return {};
    }
    Plan p{};
    p.Id=v.Id;
    p.Form=v.Form;
    for (unsigned i=0;i<14;++i)
    {
        const auto value=std::llround(a[i]*(i==0 ? 1000. : i==1 ? 10. : 10000.));
        p.Traits[i]=std::int16_t(i==1 ? (value+3600)%3600 : value);
    }
    p.Key=Seed::Stamp(p);
    if (!Valid(p)) return {};
    return p;
}
}
