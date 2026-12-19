#include "WildCoveUE.h"
#include "WildCove.h"
#include "../Verdant/Contracts.h"
#include "../Verdant/StoneFilter.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/World.h"

namespace Wilds
{
bool AdmitsHabitat(const AIsland& Land)
{
    const int Version=Land.Recipe.Version;
    if (Version!=Cove::Valley::Recipe) return Unwritten::Expedition::HasHabitat(Version);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // ReadyValley verifies game thread, owner GUID, recipe field and digest.
    // A normal editor session, a cooked build or a client cannot opt in.
    static const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("LivingWilds")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("NoLivingWilds")) &&
        FParse::Param(FCommandLine::Get(),TEXT("ValleyFooting"));
    return Cove::Policy(Version,Requested && Land.GetNetMode()==NM_Standalone &&
        Land.HasAuthority() && Cove::Reference(Land.ReadyValley(),Land.AuthoredRevision));
#else
    return false;
#endif
}

namespace Cove
{
using Batch=UHierarchicalInstancedStaticMeshComponent;

bool Ready(const AIsland& Land,Batch* Trees,Batch* Stones)
{
    const auto Built=[](Batch* Group)
    {
        return IsValid(Group) && Group->IsRegistered() && Group->IsQueryCollisionEnabled() &&
            Group->IsPhysicsStateCreated() && Group->GetInstanceCount()>0 &&
            !Group->IsAsyncBuilding() && Group->IsTreeFullyBuilt();
    };
    return Built(Trees) && Built(Stones) && Verdant::CheckStoneSupport(Land.Recipe.Version,Land.Boulder.Get());
}

TOptional<SiteConditions> Habitat(const AIsland& Land,FVector P,Batch* Trees)
{
    const auto* World=Land.ReadyValley();
    if (!Reference(World,Land.AuthoredRevision) || !Trees) return {};
    const auto M=Land.GetActorTransform().InverseTransformPosition(P)*.01;
    const auto Contact=Verdant::Sample(Land,FVector2D(M));
    if (!Contact || Contact->RegionKey!=Verdant::Region(Land)) return {};
    const auto& Q=Contact->Water;
    const auto& N=Contact->GroundNormal;
    const bool Dry=Q.Body==Confluence::EBody::Dry && Q.DepthM==0. && !Q.DischargeM3s.IsSet();
    if (!Dry) return {};
    // P may be on top of a boulder. Use its supporting soil, not its top,
    // for the regional description. Keep the perch trace as the actual seat.
    const auto Ground=FVector(P.X,P.Y,100.*Q.BedM);
    auto Near=Trees->GetInstancesOverlappingSphere(Ground,950.f,true);
    Near.Sort();
    double Cover=0.;
    for (int32 Index:Near)
    {
        FTransform Pose;
        if (!Trees->GetInstanceTransform(Index,Pose,true) || !Pose.IsValid()) return {};
        Cover+=Shade(.01*FVector::Dist2D(Pose.GetLocation(),Ground));
        if (Cover>=1.) { Cover=1.; break; }
    }
    const auto C=Read(*World,M.X,M.Y,{Contact->LocalM.Z,N.Size2D()/N.Z,Cover,Land.GrassCover,Dry});
    if (!C) return {};
    return *C;
}

bool Pool(const AIsland& Land,FVector P,int32 Points)
{
    // Project only a candidate which has already passed the swim envelope.
    const auto Q=Confluence::AtReach(Land,P);
    return Q.World==Land.WorldId && Q.Body==Confluence::EBody::Channel &&
        Q.Reach.IsSet() && Q.DischargeM3s.IsSet() && Fitted(Points,*Q.Reach,*Q.DischargeM3s);
}

double Browse(const AIsland& Land,FVector P)
{
    // Only after DryLeg accepts a feeding option (at most two per bout).
    TInlineComponentArray<Batch*> Groups(&Land);
    for (auto* B:Groups)
        if (B->GetStaticMesh()==Land.Spruce && B->IsQueryCollisionEnabled())
        {
            const auto C=Habitat(Land,P,B);
            if (C) return Fitness(Rabbit,*C);
            break;
        }
    return -1.;
}
}
}
