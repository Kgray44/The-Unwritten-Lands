#pragma once
#include "TreeModel.h"

// Fresh Province, separately versioned 302 only. Hold the full Bankwood
// volume before any competition. Never use catalogue height slices.
namespace Verdant::Arbor::BirchModel
{
namespace T=TreeModel;
inline constexpr unsigned Revision=63;
struct Profile
{
    static constexpr double CrownM=4.25,ClearanceM=2.35,HeightM=14.11,DepthM=.56;
    static constexpr double RootM=1.,HoldM=1.15,MaxGrade=.52,ReliefM=.52;
    static constexpr double TrunkRadiusM=.16,TrunkHeightM=4.67;
    static constexpr double ProxyX=.04,ProxyY=-.02,ProxyZ=1.99;
    static constexpr bool ExistingProxy=true;
};
inline constexpr Profile Lantern{};
constexpr const Profile* Find(unsigned form){return form==302 ? &Lantern : nullptr;}
struct Plan
{
    std::uint64_t Key{},Id{};
    unsigned Form{};
    std::array<std::int16_t,14> Traits{};
    bool operator==(const Plan&) const=default;
};
static_assert(sizeof(Plan)==48);

namespace Detail
{
constexpr std::uint64_t Stamp(const Plan& p)
{
    auto h=T::Seed::Mix(p.Id^(std::uint64_t(Revision)<<32)^p.Form);
    for (auto v:p.Traits) h=T::Seed::Mix(h+0x9e3779b97f4a7c15ull+std::uint16_t(v));
    return h ? h : 1;
}
}
constexpr bool Valid(const Plan& p)
{
    if (!Find(p.Form) || p.Key!=Detail::Stamp(p)) return false;
    // Reuse A55's input domain only. Never emit that interim identity.
    T::Plan domain{0,p.Id,101,p.Traits};
    domain.Key=T::Seed::Stamp(domain);
    return T::Valid(domain);
}
inline std::optional<Plan> Resolve(const T::Input& site)
{
    if (!Find(site.Form)) return {};
    auto in=site;
    in.Form=101;
    const auto q=T::Resolve(in);
    if (!q) return {};
    Plan p{0,q->Id,site.Form,q->Traits};
    p.Key=Detail::Stamp(p);
    return p;
}
}
