#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace WildwoodStudio::HanamiBeachRose
{
// Public source identity facts from fresh migrant native source, NOT an
// assembled render, motion, root fit or runtime admission. Geometry below
// comes exclusively from a future independently qualified private receipt.
inline constexpr unsigned Forms=4,PerNearTileCap=4;
inline constexpr std::array<unsigned,Forms> NativeBones{553,382,273,260};
inline constexpr std::array<unsigned,Forms> NativeBranchParents{99,60,46,41};
struct Form {
    bool Approved=false;
    double MinX=0.,MaxX=0.,MinY=0.,MaxY=0.,MinZ=0.,MaxZ=0.,RootRadius=0.,SeatRadius=0.,Embed=0.;
    double Radius()const{return std::hypot(std::max(std::abs(MinX),std::abs(MaxX)),std::max(std::abs(MinY),std::abs(MaxY)));}
    bool Valid()const{return Approved&&std::isfinite(MinX+MaxX+MinY+MaxY+MinZ+MaxZ+RootRadius+SeatRadius+Embed)&&MinX<0.&&MaxX>0.&&MinY<0.&&MaxY>0.&&std::abs(MinZ)<=.08&&MaxZ>MinZ&&MaxZ-MinZ>=.40&&MaxZ-MinZ<=1.6&&Radius()<=1.3&&RootRadius>.005&&RootRadius<=SeatRadius&&SeatRadius<=.30&&Embed>=.001&&Embed<=.03;}
};
// Native-scale source bounds MUST fit inside the prior canonical shrub's
// authored XY rectangle (same yaw), height and reserved rooted heel. Nothing
// new can expand the previous vegetation footprint or take another role's ID.
inline bool Fits(const Form& F,double Width,double Depth,double Height,double OldScale,double OldHeel){
    return F.Valid()&&std::isfinite(Width+Depth+Height+OldScale+OldHeel)&&Width>0.&&Depth>0.&&Height>0.&&OldScale>0.&&OldHeel>0.&&
        std::max(std::abs(F.MinX),std::abs(F.MaxX))<=.5*Width*OldScale&&std::max(std::abs(F.MinY),std::abs(F.MaxY))<=.5*Depth*OldScale&&F.MaxZ-F.MinZ<=Height*OldScale&&F.RootRadius<=OldHeel&&F.SeatRadius<=OldHeel;
}
// Rosa rugosa-like flowering shrub role: sunny/dappled, drained soil along
// grove/meadow transition; not a deep-shade fern, saturated bank or grass.
// Separate named Hanami floral opportunity, ecological proposal not real lux.
template<class Site> bool Habitat(const Site& H,double Light,double Patch){
    return H.Valid&&!H.Wet&&!H.Channel&&H.WaterDepthM>=0.&&H.WaterDepthM<=.001&&H.Biome.Active&&H.Biome.HanamiFloor>=.65&&H.Biome.Shrub>0.&&
        std::isfinite(H.Moisture+H.Exposure+H.Slope+H.NormalZ+H.DrainageDistanceM+H.RockPotential+Light+Patch)&&H.Slope>=0.&&H.Slope<=.30&&H.NormalZ>=.95&&H.DrainageDistanceM>=2.2&&H.Moisture>=.25&&H.Moisture<=.80&&H.Exposure>=.30&&H.RockPotential<=.45&&Light>=.54&&Light<=.92&&Patch>=.48&&Patch<=1.;
}
inline double Opportunity(double Light,double Patch){const double Edge=std::clamp(1.-std::abs(Light-.76)/.22,0.,1.);return std::clamp((Patch-.48)/.52,0.,1.)*(.35+.65*Edge);}
}
