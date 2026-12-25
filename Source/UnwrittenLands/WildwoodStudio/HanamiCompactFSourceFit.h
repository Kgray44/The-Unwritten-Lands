#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
namespace WildwoodStudio::HanamiCompactF
{
// Source-only candidate. Native collision, world registration, optical
// materials/wind and actual player clearance remain separate owners.
struct Support{double X,Y,Z;};
struct Profile{
    bool ActualSourceReviewed=false;
    double SeatRadiusM=0.,CrownClearanceM=0.,SourceGroundM=0.,SourceMinM=0.;
    double CapsuleRadiusM=0.,CapsuleHalfHeightM=0.,CapsuleOffsetXM=0.,CapsuleOffsetYM=0.,SourceCapsuleMarginM=0.;
    std::span<const Support> LowerSkirt{};
    bool Valid()const{
        if(!ActualSourceReviewed||LowerSkirt.empty()||LowerSkirt.size()>5000||!std::isfinite(SeatRadiusM+CrownClearanceM+SourceGroundM+SourceMinM+CapsuleRadiusM+CapsuleHalfHeightM+CapsuleOffsetXM+CapsuleOffsetYM+SourceCapsuleMarginM)||
           SeatRadiusM<=0.||CrownClearanceM<SeatRadiusM||SourceGroundM<SourceMinM||CapsuleRadiusM<.04||CapsuleHalfHeightM<CapsuleRadiusM||SourceCapsuleMarginM<.01)return false;
        for(const auto& P:LowerSkirt)if(!std::isfinite(P.X+P.Y+P.Z)||P.Z>SourceGroundM+1.e-8||P.Z<SourceMinM-1.e-8||std::hypot(P.X,P.Y)>SeatRadiusM+1.e-8)return false;
        return true;
    }
};
enum class Failure{None,Source,Habitat,RootClearance,TraversalClearance,Support};
struct FitResult{Failure Why=Failure::Source;unsigned Checked=0;double GroundM=0.,MaxGapM=0.,MaxBurialM=0.;bool Fits()const{return Why==Failure::None;}};
template<class S> bool Dry(const S& H){
    return H.Valid&&!H.Wet&&!H.Channel&&std::isfinite(H.HeightM+H.Slope+H.WaterDepthM+H.DrainageDistanceM)&&H.WaterDepthM<=.001&&H.DrainageDistanceM>=1.8&&H.Slope<=.24;
}
template<class S> bool Habitat(const S& H){
    return Dry(H)&&H.Biome.Active&&H.Biome.HanamiFloor>=.55&&H.Biome.YoshinoShare>=.25&&H.CanopyPotential>=.15&&H.CanopyPotential<=.65&&H.Exposure>=.45&&H.RockPotential<=.56;
}
// Natural static tree remains upright (no slope-tilted trunk or scale hack).
// Full lower skirt support uses real posed source vertices and centroids,
// not only root origin or a fitted AABB. Each result is only a candidate
// for actual native terrain line traces and source collider/world proof.
template<class Sample,class RootClear,class TraversalClear>
FitResult Fit(const Profile& P,double X,double Y,double Yaw,const Sample& Query,const RootClear& Root,const TraversalClear& Traversal){
    FitResult R{};if(!P.Valid()||!std::isfinite(X+Y+Yaw))return R;
    const auto H=Query(X,Y);R.Why=Failure::Habitat;if(!Habitat(H))return R;R.GroundM=H.HeightM;
    R.Why=Failure::RootClearance;if(!Root(X,Y,P.SeatRadiusM))return R;
    R.Why=Failure::TraversalClearance;if(!Traversal(X,Y,P.CrownClearanceM))return R;
    R.Why=Failure::Support;const double C=std::cos(Yaw),S=std::sin(Yaw);
    for(const auto& K:P.LowerSkirt){
        const auto Q=Query(X+C*K.X-S*K.Y,Y+S*K.X+C*K.Y);++R.Checked;
        if(!Dry(Q)||Q.HeightM>R.GroundM+.04)return R;
        const double Z=R.GroundM+K.Z-P.SourceGroundM,Gap=Z-Q.HeightM;
        if(!std::isfinite(Gap)||Gap>.01||-Gap>.20)return R;
        R.MaxGapM=std::max(R.MaxGapM,Gap);R.MaxBurialM=std::max(R.MaxBurialM,-Gap);
    }
    R.Why=Failure::None;return R;
}
}
