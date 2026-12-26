#pragma once
#include "../../WildwoodStudio/HanamiFloralHabitat.h"
#include <vector>
namespace Verdant::Zephyr::HanamiGround
{
// Authored INITIAL season state, not measured prior shedding, not inventory.
// Visual tokens remain stable under residency; finite reserve per actual
// registered flowering tree. No independent timer or second wind owner.
inline constexpr unsigned InitialSeasonReserve=4096,TileVisualCap=2048;
inline constexpr double SignedTileM=16.;
// FNA Yoshino petals about 13-15 mm long; reviewed source forms ~30 mm.
// One uniform runtime instance scale preserves authored geometry/UV normals.
inline constexpr double IndividualPetalScale=.48;
struct Crown{std::uint64_t Tree=0;double X=0.,Y=0.;bool ActualRegistered=false;};
struct Token{std::uint64_t Id=0,Tree=0;double X=0.,Y=0.,Yaw=0.,Priority=0.;unsigned Variant=0;std::uint64_t Pocket=0;bool Core=false;};
inline double U(std::uint64_t I){return double(WildwoodStudio::Mix64(I)>>11)*(1./9007199254740992.);}
template<class Surface,class Clear> std::vector<Token> Plan(int TX,int TY,const std::vector<Crown>& Crowns,Surface&& Sample,Clear&& Allowed)
{
    std::vector<Token> Result;
    for(const auto& C:Crowns){
        if(!C.Tree||!C.ActualRegistered||!std::isfinite(C.X+C.Y))continue;
        const double MinX=TX*SignedTileM,MinY=TY*SignedTileM;
        if(C.X+7.<MinX||C.X-7.>MinX+SignedTileM||C.Y+7.<MinY||C.Y-7.>MinY+SignedTileM)continue;
        // Distinct irregular drifts rather than a uniform pink floor. Petals
        // follow sheltered local ground, not grass availability. Only an
        // actual registered cherry in the private named spring profile gets
        // compact drifts. Ordinary source study remains byte-equivalent.
        double Spring=0.;
        if constexpr(requires{Sample(C.X,C.Y).Biome.HanamiFloor;})Spring=std::clamp(Sample(C.X,C.Y).Biome.HanamiFloor,0.,1.);
        for(unsigned I=0;I<InitialSeasonReserve;++I){
            const auto Id=WildwoodStudio::Mix64(C.Tree^WildwoodStudio::Mix64(0x48414e414d49ull+I));if(!Id)continue;
            const bool Compact=Spring>.25&&U(Id^8)<.76*Spring;
            const unsigned Patch=Compact?I%5u:I%7u;const auto Key=WildwoodStudio::Mix64(C.Tree^WildwoodStudio::Mix64(0x504554414cull+Patch));
            const double A=6.283185307179586*U(Key^1),Radius=Compact?.90+2.55*U(Key^2):.7+3.7*U(Key^2);
            // Same finite IDs and actual 14-15 mm meshes. Small irregular
            // pockets keep visible pink drifts without a synthetic decal or
            // uniformly increasing the number of petals.
            const double Spread=Compact?.06+(.25+.48*U(Key^9))*std::sqrt(U(Id^3)):.12+2.25*std::sqrt(U(Id^3)),Theta=6.283185307179586*U(Id^4);
            const double X=C.X+std::cos(A)*Radius+std::cos(Theta)*Spread,Y=C.Y+std::sin(A)*Radius+std::sin(Theta)*Spread;
            if(std::floor(X/SignedTileM)!=TX||std::floor(Y/SignedTileM)!=TY||std::hypot(X-C.X,Y-C.Y)<.55||!Allowed(X,Y))continue;
            const auto H=Sample(X,Y);
            if(!H.Valid||H.Wet||H.Channel||H.WaterDepthM>.001||H.Slope>.45||H.NormalZ<.90||H.RockPotential>.75)continue;
            const double Catch=std::clamp((1.-H.RockPotential)*(.35+.65*H.Moisture)*(.45+.55*(1.-H.Exposure)),0.,1.);
            if(U(Id^5)>Catch)continue;
            Result.push_back({Id,C.Tree,X,Y,6.283185307179586*U(Id^6),U(Id^7),unsigned(Id%3u)});
        }
    }
    std::sort(Result.begin(),Result.end(),[](const Token& A,const Token& B){return A.Priority==B.Priority?A.Id<B.Id:A.Priority>B.Priority;});
    if(Result.size()>TileVisualCap)Result.resize(TileVisualCap);
    std::sort(Result.begin(),Result.end(),[](const Token& A,const Token& B){return A.Id<B.Id;});
    return Result;
}
}
