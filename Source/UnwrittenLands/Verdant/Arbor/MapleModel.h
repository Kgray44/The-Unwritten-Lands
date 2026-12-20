#pragma once
#include "TreeModel.h"

// A56. Separate fresh-edition Bankwood trial. Keep the physical hold
// at 1.15 m even though the maple root artwork only uses the inner metre.
// No registry edit, A55 substitution, legacy bands or placement eligibility.
namespace Verdant::Arbor::MapleModel
{
inline constexpr unsigned Revision=56;
struct Profile
{
    double CrownM,ClearanceM,HeightM,DepthM;
    static constexpr double RootM=1., HoldM=1.15, MaxGrade=.52, ReliefM=.52;
    static constexpr double TrunkRadiusM=.16, TrunkHeightM=4.67;
    static constexpr double ProxyX=.04,ProxyY=-.02,ProxyZ=1.99;
    static constexpr bool ExistingProxy=true;
};
inline constexpr Profile Vault{3.75,2.52,11.95,.61},Reach{4.40,2.54,10.15,.62};
constexpr const Profile* Find(unsigned form)
{
    return form==202 ? &Vault : form==203 ? &Reach : nullptr;
}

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
// The private canonicalizer has the same quantization and domain as the
// signed 101 input. Never persist or return its intermediate spruce key.
constexpr std::uint64_t Stamp(const Plan& p)
{
    auto h=TreeModel::Seed::Mix(p.Id^(std::uint64_t(Revision)<<32)^p.Form);
    for (auto q:p.Traits)
        h=TreeModel::Seed::Mix(h+0x9e3779b97f4a7c15ull+std::uint16_t(q));
    return h ? h : 1;
}
}

constexpr bool Valid(const Plan& p)
{
    if (!Find(p.Form) || p.Key!=Detail::Stamp(p)) return false;
    TreeModel::Plan domain{0,p.Id,101,p.Traits};
    domain.Key=TreeModel::Seed::Stamp(domain);
    return TreeModel::Valid(domain);
}

inline std::optional<Plan> Resolve(const TreeModel::Input& v)
{
    if (!Find(v.Form)) return {};
    auto in=v;
    in.Form=101;
    const auto canonical=TreeModel::Resolve(in);
    if (!canonical) return {};
    Plan p{0,v.Id,v.Form,canonical->Traits};
    p.Key=Detail::Stamp(p);
    return p;
}
}
