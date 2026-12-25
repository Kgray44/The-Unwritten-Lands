#pragma once
#include <array>
#include <cmath>
#include <cstddef>
namespace WildwoodStudio::PveCompoundTrunk
{
// Proposal only. Each inscribed ring is justified by a true simple closed
// bark contour. Joining rings does NOT prove inter-plane surfaces/caps.
inline constexpr std::array<double,15> Heights{.05,.08,.12,.18,.25,.35,.45,.55,.65,.75,.85,1.,1.2,1.5,1.8};
inline constexpr double MarginM=.01;
struct Section{double Z=0.,CenterX=0.,CenterY=0.,MinRadius=0.,MaxRadius=0.,Uncertainty=0.;bool ClosedActual=false;};
struct Ring{double Z=0.,CenterX=0.,CenterY=0.,Radius=0.;};
struct Proposal{std::array<Ring,15> Rings{};bool Plausible=false;bool GroundAndTopCapsProven=false;bool CollisionQualified=false;};
inline Proposal Build(const std::array<Section,15>& sections)
{
    Proposal p;
    for(std::size_t i=0;i<sections.size();++i){const auto& q=sections[i];
        if(!q.ClosedActual||!std::isfinite(q.Z+q.CenterX+q.CenterY+q.MinRadius+q.MaxRadius+q.Uncertainty)||
            std::abs(q.Z-Heights[i])>1.e-7||q.Uncertainty<0.||q.Uncertainty>.0001||q.MinRadius<=MarginM+q.Uncertainty||q.MaxRadius<q.MinRadius||
            q.MaxRadius>.50||std::hypot(q.CenterX,q.CenterY)>.10)return {};
        p.Rings[i]={q.Z,q.CenterX,q.CenterY,q.MinRadius-q.Uncertainty-MarginM};
    }
    p.Plausible=true;return p; // no closed geometry below .05m or above 1.8m; no collider is created
}
}
