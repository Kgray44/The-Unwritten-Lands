#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "TrunkAir.h"
#include "../Relics/WoodBodiesUE.h"
#include "../Relics/Survivor.h"
#include "../WoodlandDisplay.h"
#include "CoreGlobals.h"

namespace Verdant::Zephyr::TrunkAir::Detail
{
// Shared by the physical-only 3303 and the independent 3303+4802 arm.
// No new authority. A current host and an approved source are prerequisites.
inline std::optional<Borrow> FromPose(AActor& island,const Relics::Canopy& trees,
                                      const Relics::Frame& pose)
{
    namespace B=Relics::Bodies;
    static_assert(Event==Relics::Survivor::StormLog && Receipt==Relics::Survivor::Receipt);
    static_assert(B::OverturnBody.Count>=6);
    const auto vec=[](Relics::Point p){return V{p.X,p.Y,p.Z};};
    Sample s{vec(pose.Origin),vec(pose.Forward),vec(pose.Side),vec(pose.Up),{}};
    if (!B::Trial3303::Selected || !std::isfinite(s.Origin.Squared()) ||
        !(std::abs(s.Forward.Squared()-1.)<1.e-6 && std::abs(s.Side.Squared()-1.)<1.e-6 &&
          std::abs(s.Up.Squared()-1.)<1.e-6 &&
          (s.Forward.Cross(s.Side)-s.Up).Squared()<1.e-8)) return {};
    for (unsigned i=0;i<s.Bole.size();++i)
    {
        const auto& c=B::OverturnBody.Segments[i];
        if (!(c.B.X>c.A.X && c.Radius>0.)) return {};
        s.Bole[i]={vec(c.A),vec(c.B),c.Radius};
    }
    static constexpr auto pad=RootPad::Read(B::OverturnBody);
    static_assert(B::OverturnBody.Count==56 && pad.Parts[0].Radius==.01*6.8 &&
                  pad.Parts[7].Radius==.01*6.2);
    static const bool roots=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrRootPad"));
    if (roots) s.Roots=&pad;
    return Borrow{s,&island,GFrameCounter,trees.Snapshot()};
}
}
#endif
