#pragma once
#include "TrunkAir.h"
#include "../Relics/Bodies.h"
#include "../Relics/Survivor.h"

namespace Verdant::Zephyr::TrunkAir
{
// A pure projection of the resolved windfall for both replay and rendering.
// The caller still verifies live installation and generation before use.
inline std::optional<Sample> Shape(const Relics::Event& event,bool roots,bool pine=false)
{
    if (event.Id!=(pine ? Relics::Survivor::SpruceLog : Event) || event.Code!=Relics::Uprooted || !event.RootPit ||
        event.Neighbour!=(pine ? 876185976927ull : 876186304598ull) || !event.Token) return {};
    const auto& pose=event.Bed.Pose;
    namespace B=Relics::Bodies;
    static_assert(Event==Relics::Survivor::StormLog && Receipt==Relics::Survivor::Receipt);
    static_assert(B::OverturnBody.Count>=6);
    const auto vec=[](Relics::Point p){return V{p.X,p.Y,p.Z};};
    Sample s{vec(pose.Origin),vec(pose.Forward),vec(pose.Side),vec(pose.Up),{}};
    if (!std::isfinite(s.Origin.Squared()) ||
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
    if (roots) s.Roots=&pad;
    return s;
}
}
