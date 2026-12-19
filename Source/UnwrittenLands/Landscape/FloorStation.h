#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "../Verdant/Biosphere/Woodland.h"
#include "../Verdant/Biosphere/Vale.h"
#include "../Verdant/WoodlandDisplay.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace Living::FloorRelief
{
// Call once per confirmed Traverse::Guidance::Reached, outside timing runs.
// Use the same nominal station in each direction, never an eye or frame
// sample. No enumeration of the population outside the nearby HISM query.
// Heights are box tops along the planted axis before WPO. Not occlusion.
template<class Route>
bool Measure(const AIsland& Island,const Route& Path,unsigned Stop)
{
    namespace V=Verdant::Biosphere::Vale;
    if (!IsInGameThread() || !Verdant::Wildwood::ReviewLayer(TEXT("WoodlandFloorWitness")) ||
        !Island.IsWildwood() || Island.GetNetMode()!=NM_Standalone || Island.Recipe.ForestVersion!=2 ||
        Stop>=Path.Stations.size() || Path.Stations[Stop]>=Path.Path.size()) return false;
    const auto* Trees=Island.ReadyCanopy();
    const auto* Terrain=Island.ReadyValley();
    if (!Trees || !Terrain || Island.Digest!=Path.Digest || Terrain->Digest!=Path.Digest ||
        !Trees->Current(*Terrain) || Trees->Snapshot()!=Path.Parents) return false;
    const auto& Q=Path.Path[Path.Stations[Stop]];
    const FVector At=FVector(Q.X,Q.Y,Q.GroundM)*100.;
    if (At.ContainsNaN()) return false;
    const auto Site=Terrain->At(Q.X,Q.Y);
    if (!Site || std::abs(Site->ElevationM-Q.GroundM)>.01) return false;

    using Batch=UHierarchicalInstancedStaticMeshComponent;
    TInlineComponentArray<Batch*> Groups(&Island);
    struct Summary { int32 Count=0; int64 Sum=0; };
    Summary Frond,Blade,Flower,Rush,Other;
    uint64 Total=0,Key=0;
    uint32 Seen=0;
    for (auto* B:Groups)
    {
        if (!IsValid(B)) continue;
        auto* Art=B->GetStaticMesh().Get();
        if (!Art || !Art->GetName().StartsWith(TEXT("SM_Vale_"))) continue;
        const auto* Form=[&]() -> const V::Form*
        {
            for (const auto& F:V::Forms)
                if (Art->GetName()==FString::Printf(TEXT("SM_Vale_%s"),UTF8_TO_TCHAR(F.Name))) return &F;
            return nullptr;
        }();
        if (!Form) continue;
        // Underwood reuses the Vale mesh on its own existing young, shade
        // and colony grants. Their seeds use the author code directly.
        // Measure only Living Landscape's primary 18 Vale groups here.
        if ((Form->Code==503 || Form->Code==504 || Form->Code==518) &&
            B->InstancingRandomSeed==int32(Coast::Scramble(uint32(Island.Recipe.Seed)^Form->Code)&0x7ffffffeu)+1)
            continue;
        const uint32 Bit=1u<<(Form->Code-501);
        if ((Seen&Bit) || B->GetOwner()!=&Island || !B->IsRegistered() || !B->IsVisible() ||
            B->IsAsyncBuilding() || B->IsPSOPrecaching() || !B->IsTreeFullyBuilt() ||
            B->IsQueryCollisionEnabled() || !B->GetMaterial(0) ||
            !B->GetComponentTransform().Equals(Island.GetActorTransform(),.001)) return false;
        Seen|=Bit;
        Summary& Category=Form->Code<=504 ? Frond :
            Form->Code==511 || Form->Code==512 ? Blade :
            Form->Code==515 || Form->Code==516 ? Rush :
            Form->StemClass==1 ? Flower : Other;
        const double Top=Art->GetBoundingBox().Max.Z-Art->GetPositiveBoundsExtension().Z;
        if (!(Top>0. && Top<150.)) return false;
        // Generous overlap query followed by an exact 8 m pivot sphere,
        // independent of the height under test. Retain zero-count groups.
        for (int32 Index:B->GetInstancesOverlappingSphere(At,1000.f,false))
        {
            FTransform Pose;
            if (!B->GetInstanceTransform(Index,Pose,false) || !Pose.IsValid()) return false;
            const FVector P=Pose.GetLocation(),S=Pose.GetScale3D();
            if (FVector::DistSquared(P,At)>800.*800.) continue;
            if (!(S.X>=.5399 && S.X<=1.4385 && FMath::Abs(S.X-S.Y)<.0001 &&
                S.Z>=.8399*S.X && S.Z<=1.1901*S.X)) return false;
            ++Category.Count;
            Category.Sum+=FMath::RoundToInt(Top*S.Z*100.);
            // Order-independent diagnostic of the original pivot, axis,
            // width and form, deliberately excluding the tested height.
            uint64 Hash=Form->Code;
            const FVector Axis=Pose.GetRotation().GetAxisX(),Up=Pose.GetRotation().GetAxisZ();
            for (double Value:{P.X,P.Y,P.Z,Axis.X*1000.,Axis.Y*1000.,Axis.Z*1000.,
                              Up.X*1000.,Up.Y*1000.,Up.Z*1000.,S.X*1000.})
                Hash=(Hash^uint32(FMath::RoundToInt(Value*10.)))*1099511628211ull;
            Key+=Hash;
            ++Total;
        }
    }
    if (Seen!=(1u<<UE_ARRAY_COUNT(V::Forms))-1u) return false;
    UE_LOG(LogTemp,Display,TEXT("V15_VALE digest=%08x parents=%016llx area=%u stop=%u count=%llu anchor=%016llx frond=%d,%lld blade=%d,%lld flower=%d,%lld rush=%d,%lld other=%d,%lld"),
        Island.Digest,uint64(Path.Parents),unsigned(Path.Area),Stop,Total,Key,Frond.Count,Frond.Sum,
        Blade.Count,Blade.Sum,Flower.Count,Flower.Sum,Rush.Count,Rush.Sum,Other.Count,Other.Sum);
    return true;
}
}
#endif
