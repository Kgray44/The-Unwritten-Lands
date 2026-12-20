#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Verdant/Arbor/ShedPoints.h"
#include "../Verdant/Arbor/Riparian.h"
#include "../Verdant/Arbor/Brushwood.h"
#include <algorithm>
#include "../Verdant/Biosphere/BankStand.h"
#include "../Verdant/WoodlandDisplay.h"
#include "../Horizon.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/BodyInstance.h"

namespace Living::WoodlandWalk
{
namespace W=Verdant::Biosphere::Woodland;
namespace SS=Verdant::Arbor::ShedPoints;
using Group=UHierarchicalInstancedStaticMeshComponent;
using Bank=W::BankStand;

// Observer only. The island already signed the sorted body subsequence and
// validated bank mounts. Re-read actual registered bodies against local
// rendered instances here. Never use broad-phase bounds as occlusion.
struct Seat
{
    W::Stem Parent;
    FTransform Actual;
    bool Found=false;
};

struct Strip
{
    // 36 five-degree bins, centred on actual facing. These are horizontal
    // envelopes at standing height and overhead potential, not photo pixels.
    uint64 Crown=0,Shaft=0,Young=0,Mid=0,Section=0;
    void Disc(double x,double y,double radius,double heading,uint64& bits)
    {
        const double d=std::hypot(x,y);
        if (d<=radius) {bits|=(uint64(1)<<36)-1;return;}
        const double delta=FMath::FindDeltaAngleDegrees(heading,FMath::RadiansToDegrees(std::atan2(y,x)));
        const double extent=FMath::RadiansToDegrees(std::asin(radius/d));
        for (int k=0;k<36;++k)
            if (std::abs(FMath::FindDeltaAngleDegrees(delta,-87.5+5.*k))<=extent) bits|=uint64(1)<<k;
    }
};

// Keep the old broad mask for the control. Read the thinner closed
// interval crossing the actual eye for each registered nursery profile.
// Brushwood uses the identical band table. The profile includes woody
// tissue and allowed wind at all tiers. This still overestimates foliage.
namespace C=Verdant::Arbor::Compact;
inline const C::Profile* Named(const FString& Name)
{
    const bool Alt=Name.StartsWith(TEXT("SM_Brushwood_"));
    const bool Small=Name.StartsWith(TEXT("SM_Compact_"));
    for(const auto& Art:Verdant::Arbor::Brushwood::Forms)
    {
        if (!Alt && Small!=(C::Find(Art.Code)!=nullptr)) continue;
        const TCHAR* Prefix=Alt ? TEXT("SM_Brushwood_") : Small ? TEXT("SM_Compact_") : TEXT("SM_Pocket_");
        if (Name==FString(Prefix)+UTF8_TO_TCHAR(Art.Name)) return &Art;
    }
    return nullptr;
}
inline double Width(const C::Profile& Art,double localM)
{
    double radius=0.;
    for (size_t j=0;j<Art.BandRadiusM.size();++j)
        if (localM>=C::EdgesM[j]-.00001 && localM<=C::EdgesM[j+1]+.00001)
            radius=std::max(radius,Art.BandRadiusM[j]);
    return radius;
}

// Permutation-invariant receipt for registered candidate poses only. Pose
// columns include scale, so the receipt also checks facing and slope. Group
// order and species intentionally do not enter this diagnostic.
struct Fronds
{
    int32 Fans=0,Air=0,Drop=0;
    uint64 Poses=0;
    bool Read(const FString& Name,const FTransform& P)
    {
        if (Name==TEXT("SM_Vale_ForkedFan")) ++Fans;
        else if (Name==TEXT("SM_Vale_SilverAir")) ++Air;
        else if (Name==TEXT("SM_Vale_BronzeDrop")) ++Drop;
        else return true;
        const auto S=P.GetScale3D();
        const auto Up=P.GetUnitAxis(EAxis::Z);
        if (!(S.X>=.53999 && S.X<=1.43841 && std::abs(S.Y-S.X)<.00001 &&
            S.Z>=.83999*S.X && S.Z<=1.19001*S.X && Up.Z>0. &&
            std::hypot(Up.X,Up.Y)<=.61001*Up.Z)) return false;
        uint64 H=14695981039346656037ull;
        const auto Add=[&](const FVector& V,double Q)
        {
            for (int j=0;j<3;++j)
                H=(H^uint64(FMath::RoundToInt64(V[j]*Q)))*1099511628211ull;
        };
        Add(P.GetLocation(),100.);
        Add(P.GetScaledAxis(EAxis::X),100000.);
        Add(P.GetScaledAxis(EAxis::Y),100000.);
        Add(P.GetScaledAxis(EAxis::Z),100000.);
        Poses+=H;
        return true;
    }
};

struct Record
{
    TArray<int32> Lookup;
    uint64 Stamp=0;
    FVector Last=FVector::ZeroVector;
    double LastYaw=0.;
    int32 Taken=0;
    bool Failed=false;
    TWeakObjectPtr<ACharacter> Subject;
    using LocalSeats=TArray<Seat,TInlineAllocator<48>>;

    bool Bodies(AIsland& A,const W::Canopy& Trees,Group& B,const FVector& At,LocalSeats& Nearby)
    {
        if (!B.IsRegistered() || B.GetOwner()!=&A || B.IsAsyncBuilding() || !B.IsTreeFullyBuilt() ||
            !B.IsQueryCollisionEnabled() ||
            B.GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block || B.GetInstanceCount()!=A.WildwoodBodies() ||
            !B.GetComponentTransform().Equals(A.GetActorTransform(),.001)) return false;
        if (!Stamp)
        {
            Stamp=Trees.Snapshot();
            for (size_t i=0;i<Trees.Count();++i)
            {
                const auto P=Trees.Parent(i);
                const auto* Form=P ? W::TreeArt::Find(P->Form) : nullptr;
                if (!Form) return false;
                if (Form->Intent==W::TreeArt::Collision::ExistingProxy) Lookup.Add(int32(i));
            }
        }
        if (!Stamp || Trees.Snapshot()!=Stamp || Lookup.Num()!=B.GetInstanceCount()) return false;
        for (int32 I:B.GetInstancesOverlappingSphere(At,2400.f,false))
        {
            if (!Lookup.IsValidIndex(I)) return false;
            const auto P=Trees.Parent(Lookup[I]);
            if (!P) return false;
            const FVector Pos=FVector(P->X,P->Y,P->Z)*100.;
            if (FVector::DistSquared(At,Pos)>1600.*1600.) continue;
            const auto* Body=B.GetBodyInstance(NAME_None,false,I);
            if (!Body || !Body->IsValidBodyInstance() || !Body->Scale3D.Equals(FVector(P->Scale),.00001)) return false;
            auto Actual=Body->GetUnrealWorldTransform().GetRelativeTransform(A.GetActorTransform());
            Actual.SetScale3D(Body->Scale3D);
            if (!Actual.IsValid() || !Actual.GetLocation().Equals(Pos,.05)) return false;
            Nearby.Add(Seat{*P,Actual,false});
        }
        return true;
    }

    static bool CheckSeat(Seat& Q,const FTransform& Shown,const FKSphylElem& Shape)
    {
        if (Q.Found) return false;
        const auto Vec=[](const FVector& V)->W::PlantContact::Vector{return {V.X,V.Y,V.Z};};
        const auto& P=Q.Parent;
        const auto Axis=Q.Actual.TransformVectorNoScale(Shape.Rotation.RotateVector(FVector::UpVector));
        const Bank::Mounted M{{P.Id,P.Form,Vec(Shown.GetLocation()*.01),Vec(Shown.GetScaledAxis(EAxis::X)),
            Vec(Shown.GetScaledAxis(EAxis::Y)),Vec(Shown.GetScaledAxis(EAxis::Z))},
            Vec(Q.Actual.TransformPosition(Shape.Center)*.01),Vec(Axis),
            .01*Shape.Radius*Q.Actual.GetScale3D().X,.01*(Shape.Length+2.*Shape.Radius)*Q.Actual.GetScale3D().Z};
        Q.Found=Bank::Aligned(P,M);
        return Q.Found;
    }

    bool Survey(AIsland& A,const W::Canopy& Trees,const W::Floor& Floor,const FVector& At,
                double Yaw,double Channel)
    {
        auto* Carrier=A.WildwoodCarrier();
        LocalSeats Nearby;
        if (!Carrier || !Bodies(A,Trees,*Carrier,At,Nearby) || !Carrier->GetStaticMesh()) return false;
        const auto* Setup=Carrier->GetStaticMesh()->GetBodySetup();
        if (!Setup || Setup->AggGeom.GetElementCount()!=1 || Setup->AggGeom.SphylElems.Num()!=1) return false;
        const auto& Shape=Setup->AggGeom.SphylElems[0];
        Strip Bands;
        Fronds Ground;
        int32 Mature=0,Regrowth=0,YoungEye=0,BankYoung=0,Middle=0,FloorCount=0,Fern=0,LowShrubs=0;
        int32 FloorGroups=0,BrushGroups=0,Litter=0,Wet=0;
        uint64 Ids=0;
        TInlineComponentArray<Group*> Groups(&A);
        for (auto* B:Groups)
        {
            if (!IsValid(B) || B==Carrier || !B->GetStaticMesh() || !B->IsVisible()) continue;
            const auto* Model=B->GetStaticMesh().Get();
            const FString Name=Model->GetName();
            const auto* Profile=SS::Find(TCHAR_TO_UTF8(*Name));
            const auto* Art=Profile ? W::TreeArt::Find(Profile->Code) : nullptr;
            const bool Adult=Art && Art->Intent==W::TreeArt::Collision::ExistingProxy;
            const bool Low=Name.StartsWith(TEXT("SM_Vale_")) || Name.StartsWith(TEXT("SM_Young_"));
            const bool Duff=Name.StartsWith(TEXT("SM_Litter_")),Wetland=Name.StartsWith(TEXT("SM_Wetland_"));
            const bool Shrub=Name.StartsWith(TEXT("SM_Bower_")) || Name.StartsWith(TEXT("SM_Copse_")) ||
                Name.StartsWith(TEXT("SM_LowCrown_")) || Name.StartsWith(TEXT("SM_Underspray_")) ||
                Name.StartsWith(TEXT("SM_Juvenile_"));
            const auto* MiddleArt=Profile ? Verdant::Arbor::Midstory::Find(Profile->Code) : nullptr;
            // A35 replaces A32 in the same midstory slots. ShedPoints
            // describes the stock names only. Do not count these trees
            // as near-floor shrubs or drop their 6–16 m sightlines.
            if (Name.StartsWith(TEXT("SM_Layered_")))
            {
                for (const auto& M:Verdant::Arbor::Midstory::Forms)
                    if (Name==FString(TEXT("SM_Layered_"))+UTF8_TO_TCHAR(M.Name)) MiddleArt=&M;
                if (!MiddleArt) return false;
            }
            const auto* BankArt=Name==TEXT("SM_Riparian_Speckled") ? Verdant::Arbor::Riparian::Find(312) :
                Name==TEXT("SM_Riparian_Sallow") ? Verdant::Arbor::Riparian::Find(313) : nullptr;
            const bool Brush=Name.StartsWith(TEXT("SM_Brushwood_")) || Name.StartsWith(TEXT("SM_Pocket_")) ||
                             Name.StartsWith(TEXT("SM_Compact_"));
            if (!(Adult || Low || Brush || MiddleArt || BankArt || Shrub || Duff || Wetland)) continue;
            const auto* Cohort=Brush ? Named(Name) : nullptr;
            if (Brush && !Cohort) return false;
            FloorGroups+=Low;
            BrushGroups+=Brush;
            if (!B->IsRegistered() || B->GetOwner()!=&A || B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() ||
                B->IsPSOPrecaching() || !B->GetMaterial(0) || B->IsQueryCollisionEnabled() ||
                !B->GetComponentTransform().Equals(A.GetActorTransform(),.001)) return false;
            const double Top=Model->GetBoundingBox().Max.Z-Model->GetPositiveBoundsExtension().Z;
            if (!(Top>0. && Top<2500.)) return false;
            for (int32 I:B->GetInstancesOverlappingSphere(At,(Low || Shrub || Duff || Wetland) ? 850.f : 2400.f,false))
            {
                FTransform P;
                if (!B->GetInstanceTransform(I,P,false) || !P.IsValid()) return false;
                const FVector D=(P.GetLocation()-At)*.01;
                if (Shrub || Duff || Wetland)
                {
                    if (D.SizeSquared()<=36.)
                    {
                        LowShrubs+=Shrub;
                        Litter+=Duff;
                        Wet+=Wetland;
                    }
                    continue;
                }
                if (Low)
                {
                    if (D.SizeSquared()<=36.)
                    {
                        if (!Ground.Read(Name,P)) return false;
                        ++FloorCount;
                        Fern+=Name==TEXT("SM_Young_CopperCurl") || Name==TEXT("SM_Young_ForkedFan") ||
                              Name==TEXT("SM_Vale_SpringVase") || Name==TEXT("SM_Vale_HollowVase") ||
                              Name==TEXT("SM_Vale_CopperCurl") || Name==TEXT("SM_Vale_ForkedFan");
                    }
                    continue;
                }
                const double K=P.GetScale3D().Z;
                const double H=1.58-D.Z;
                if (Adult)
                {
                    // Use signed pivot for exact boundary inclusion on each side.
                    auto* Q=Nearby.FindByPredicate([&](const Seat& S){
                        return S.Parent.Form==Profile->Code &&
                            FVector(S.Parent.X,S.Parent.Y,S.Parent.Z).Equals(P.GetLocation()*.01,.001);
                    });
                    if (!Q && D.Size()>15.999) continue;
                    if (!Q || !CheckSeat(*Q,P,Shape)) return false;
                    Mature+=Art->Class==W::TreeArt::Age::Mature;
                    Ids^=Q->Parent.Id;
                    if (Top*.01*K>=H)
                        Bands.Disc(D.X,D.Y,Art->CrownM*K,Yaw,Bands.Crown);
                    const auto T=(Q->Actual.TransformPosition(Shape.Center)-At)*.01;
                    const double Half=.005*(Shape.Length+2.*Shape.Radius)*K;
                    if (std::abs(T.Z-1.58)<=Half)
                        Bands.Disc(T.X,T.Y,.01*Shape.Radius*K,Yaw,Bands.Shaft);
                }
                else if (D.SizeSquared()<=256.)
                {
                    if (!(K>.899 && K<1.061 && P.GetScale3D().Equals(FVector(K),.0001))) return false;
                    if (const auto* Young=BankArt ? BankArt : MiddleArt)
                    {
                        if (BankArt) ++BankYoung; else ++Middle;
                        if (H>=Young->BranchM*K && H<=Top*.01*K)
                            Bands.Disc(D.X,D.Y,Young->RadiusM*K,Yaw,Bands.Mid);
                        continue;
                    }
                    ++Regrowth;
                    if (!Cohort) return false;
                    if (H>=Cohort->BranchM*K && H<=Top*.01*K)
                    {
                        ++YoungEye;
                        const double R=Width(*Cohort,H/K);
                        if (!(R>0. && R<=.60)) return false;
                        Bands.Disc(D.X,D.Y,.60*K,Yaw,Bands.Young);
                        Bands.Disc(D.X,D.Y,R*K,Yaw,Bands.Section);
                    }
                }
            }
        }
        for (const auto& Q:Nearby) if (!Q.Found) return false;
        if (!FloorGroups || !BrushGroups) return false;
        UE_LOG(LogTemp,Display,TEXT("LL_STRATA n=%d world=%s digest=%08x edition=%d stamp=%016llx xy=%.3f,%.3f z=%.3f yaw=%.2f route_m=%.2f shade=%.5f duff=%.5f bodies=%d mature=%d seats=%016llx shoots=%d eye=%d bank=%d vale=%d fern=%d shrub=%d litter=%d wetland=%d leaders=%d mid=%09llx crowns=%09llx stems=%09llx growth=%09llx section=%09llx fans=%d air=%d drop=%d poses=%016llx"),
            Taken,*A.WorldId.ToString(),A.Digest,int(A.Recipe.BankEdition),Stamp,At.X*.01,At.Y*.01,At.Z*.01,Yaw,
            Channel,Floor.Shade,Floor.Duff,Nearby.Num(),Mature,Ids,Regrowth,YoungEye,BankYoung,FloorCount,Fern,LowShrubs,Litter,Wet,Middle,Bands.Mid,
            Bands.Crown,Bands.Shaft,Bands.Young,Bands.Section,Ground.Fans,Ground.Air,Ground.Drop,Ground.Poses);
        return true;
    }

    void Step(AIsland& A)
    {
        if (Failed || Taken>=384 || A.GetNetMode()!=NM_Standalone || !A.IsWildwood() ||
            A.Recipe.ForestVersion!=2 || !A.GetWorld()) return;
        auto* PC=A.GetWorld()->GetFirstPlayerController();
        auto* Walker=PC ? PC->GetCharacter() : nullptr;
        const auto* Motion=Walker ? Walker->GetCharacterMovement() : nullptr;
        // A review can load the stand while the character is still at the
        // landing. Start only on grounded travel. After the first station
        // reject a pawn swap or lost ground rather than stitching two visits.
        if (!Motion || !Motion->IsMovingOnGround() || (Taken && Subject.Get()!=Walker))
        {
            if (Taken)
            {
                Failed=true;
                UE_LOG(LogTemp,Warning,TEXT("LL_STRATA invalid n=%d ground=0"),Taken);
            }
            return;
        }
        if (!Taken && Walker->GetVelocity().SizeSquared2D()<25.*25.) return;
        const FTransform Origin=A.GetActorTransform();
        FVector Eye; FRotator Aim;
        PC->GetPlayerViewPoint(Eye,Aim);
        const double Heading=Origin.InverseTransformVectorNoScale(Aim.Vector()).Rotation().Yaw;
        auto At=Origin.InverseTransformPosition(Walker->GetActorLocation());
        if (Taken && FVector::DistSquared2D(At,Last)<200.*200. &&
            std::abs(FMath::FindDeltaAngleDegrees(LastYaw,Heading))<85.) return;
        const auto* Trees=A.ReadyCanopy();
        const auto* Valley=A.ReadyValley();
        double Z=0.;
        if (Trees && Valley && Trees->Current(*Valley) && A.FloorAt(Walker->GetActorLocation(),Z))
        {
            At.Z=Z;
            const auto S=Valley->At(At.X*.01,At.Y*.01);
            const auto F=Trees->At(*Valley,At.X*.01,At.Y*.01);
            if (S && F && Survey(A,*Trees,*F,At,Heading,S->ChannelM))
            {
                Subject=Walker;
                ++Taken;
                Last=At;
                LastYaw=Heading;
                return;
            }
        }
        Failed=true;
        UE_LOG(LogTemp,Warning,TEXT("LL_STRATA invalid n=%d"),Taken);
    }
};
}
#endif
