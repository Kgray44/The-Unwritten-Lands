#pragma once
#include "../Hydrology/WaterQuery.h"

namespace Verdant
{
inline constexpr uint32 Version=1;

// Server world identity stays distinct from the rendering tier and the
// random stream. Fresh instances of one recipe can share the same scenery.
struct FRegion
{
    FGuid World;
    uint32 TerrainDigest=0;
    int32 Seed=0;
    float RadiusM=0., ReliefM=0.;
    int32 RecipeVersion=0, AuthoredRevision=0;
    bool operator==(const FRegion&) const = default;
};
inline FRegion Region(const AIsland& Land)
{
    return {Land.WorldId,Land.Digest,Land.Recipe.Seed,Land.Recipe.Radius,Land.Recipe.Relief,
            Land.Recipe.Version,Land.AuthoredRevision};
}

enum class ESource : uint8 { Missing, Terrain, Derived, ArtisticProxy, Authored };
struct FField
{
    double Value=0.;
    ESource Source=ESource::Missing;
    uint32 Revision=0;
};
struct FSite
{
    FRegion RegionKey;
    FVector LocalM=FVector::ZeroVector;
    FVector GroundNormal=FVector::UpVector;
    double SlopeRad=0.;
    TOptional<double> DownhillRad; // +X toward +Y. Absent on a flat.
    Coast::FootSurface Substrate{}; // existing terrain model, Damp is a shore proxy
    FField Drainage, Sediment, Exposure, SoilMoisture;
    Confluence::FWaterQuery Water; // world SI, including the shared wetness clock
};

// One game thread snapshot. At stays cheap for wildlife and hull queries.
// Sample only admitted sites, never an entire per-frame ecological grid.
inline TOptional<FSite> Sample(const AIsland& Land,const FVector2D& LocalM)
{
    if (!IsInGameThread() || !Land.Ready || !Land.WorldId.IsValid() || LocalM.ContainsNaN()) return {};
    const auto& T=Land.GetActorTransform();
    const auto ToWorld=[&](double X,double Y){return T.TransformPosition(FVector(X*100.,Y*100.,0.));};
    const auto P=ToWorld(LocalM.X,LocalM.Y);
    FSite S;
    S.Water=Confluence::AtReach(Land,P);
    if (S.Water.Body==Confluence::EBody::Outside || S.Water.World!=Land.WorldId) return {};
    S.RegionKey=Region(Land);
    S.LocalM=T.InverseTransformPosition(FVector(P.X,P.Y,S.Water.BedM*100.))*.01;
    double L,R,D,U;
    // FloorAt returns local cm from the same carved triangle as the walker.
    constexpr double H=.25;
    if (!Land.FloorAt(ToWorld(LocalM.X-H,LocalM.Y),L) ||
        !Land.FloorAt(ToWorld(LocalM.X+H,LocalM.Y),R) ||
        !Land.FloorAt(ToWorld(LocalM.X,LocalM.Y-H),D) ||
        !Land.FloorAt(ToWorld(LocalM.X,LocalM.Y+H),U)) return {};
    const double X=(L-R)/(200.*H), Y=(D-U)/(200.*H);
    const double Grade=std::hypot(X,Y);
    if (!std::isfinite(Grade)) return {};
    S.GroundNormal=FVector(X,Y,1.).GetSafeNormal();
    S.SlopeRad=std::atan(Grade);
    if (Grade>1.e-6) S.DownhillRad=std::atan2(Y,X);
    const Coast::Field Field{uint32(Land.Recipe.Seed),FMath::Clamp(Land.Recipe.Radius,256.f,1024.f),
                             FMath::Clamp(Land.Recipe.Relief,10.f,150.f)};
    S.Substrate=Coast::FootSurfaceAt(Field,Land.Recipe.Version,LocalM.X,LocalM.Y,S.LocalM.Z,Grade);
    return S;
}

enum class EIntent : uint8 { Decorative, ExistingProxy, RequiresAuthority };
struct FAsset
{
    FName Species, Variant, Stage, WindProfile, LicenseRecord;
    uint32 Revision=0;
    FSoftObjectPath Mesh, Material, Fallback;
    FBox BoundsCm{ForceInit};
    FVector AnchorCm=FVector::ZeroVector;
    EIntent Intent=EIntent::Decorative;
};

struct FCandidate
{
    FRegion RegionKey;
    // Global integer cell, never batch or instance index. The emitting
    // tile owns its half-open interior, halo candidates compete only.
    FIntPoint Cell=FIntPoint::ZeroValue;
    uint32 Stage=0, Ordinal=0, RuleRevision=0, AssetRevision=0;
    FName Species, Variant;
    FTransform IslandCm=FTransform::Identity;
    double RadiusM=0., Suitability=0.;
    uint32 Exclusions=0;
};
inline bool EligibleDecoration(const FCandidate& C,const FSite& Site,const FAsset& A)
{
    return C.RegionKey==Site.RegionKey && C.RegionKey.World.IsValid() &&
        Site.Water.World==C.RegionKey.World && Site.Water.Body==Confluence::EBody::Dry &&
        C.Stage && C.RuleRevision && !C.Exclusions && C.RadiusM>0. && std::isfinite(C.RadiusM) &&
        C.Suitability>0. && C.Suitability<=1. && C.IslandCm.IsValid() &&
        C.AssetRevision && C.AssetRevision==A.Revision && C.Species==A.Species && C.Variant==A.Variant &&
        !A.Species.IsNone() && !A.Variant.IsNone() && !A.LicenseRecord.IsNone() &&
        A.Intent==EIntent::Decorative && A.BoundsCm.IsValid && A.Mesh.IsValid() && A.Fallback.IsValid() &&
        C.IslandCm.TransformPosition(A.AnchorCm).Equals(Site.LocalM*100.,1.);
}
}
