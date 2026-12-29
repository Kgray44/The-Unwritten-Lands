#pragma once

#include "../Horizon.h"
#include "Millwright.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"

namespace Ingenuity::Forge
{
// One temporary, level fixture. The caller owns the actor and its lifetime.
// Dimensions are centimetres in the actor's frame. +X looks into the cabinet.
struct FWorkshopSite
{
    FTransform Pose=FTransform::Identity;
    const char* Why="No workshop site surveyed";

    bool Find(AIsland& Island,ACharacter& Player,double ViewYaw,const FVector* Saved=nullptr)
    {
        if (Cabinet.IsValid()) return Fail("Workshop already installed");
        *this=FWorkshopSite{};
        if (!IsValid(&Island) || !IsValid(&Player) || !Island.Ready || !Island.WorldId.IsValid() ||
            Island.IsShowcase() || !Island.GetWorld() || Island.GetWorld()!=Player.GetWorld() ||
            !FMath::IsFinite(ViewYaw)) return Fail("Island unavailable");

        auto* Body=Player.GetCapsuleComponent();
        auto* Movement=Player.GetCharacterMovement();
        if (!IsValid(Movement) || !Movement->IsMovingOnGround() || !IsValid(Body) ||
            !Body->IsRegistered() || !Body->IsQueryCollisionEnabled() ||
            Body->GetScaledCapsuleRadius()<20. || Body->GetScaledCapsuleRadius()>55. ||
            Body->GetScaledCapsuleHalfHeight()>112.) return Fail("Stable footing required");
        const FVector Here=Player.GetActorLocation();
        const auto Start=Island.SampleEnvironment(Here);
        if (!Dry(Start,Island) || FMath::Abs(Here.Z-Body->GetScaledCapsuleHalfHeight()-Start.FloorZ)>12.)
            return Fail("Stand on dry island ground");

        // Keep the player in place. Try the sight line first, then fan out
        // to either side, with a fixed bound even on a crowded shoreline.
        for (int I=0;I<(Saved?1:24);++I)
        {
            const double Yaw=ViewYaw+((I+1)/2)*(I%2 ? 15. : -15.);
            if (!Survey(Island,Player,FRotator(0.,Yaw,0.).Quaternion(),Saved)) continue;
            if (Saved && !Pose.GetLocation().Equals(*Saved,1.)) return Fail("Saved footing changed");
            Site=&Island;
            WorldId=Island.WorldId;
            Digest=Island.Digest;
            Revision=Island.AuthoredRevision;
            Version=Island.Recipe.Version;
            Base=Island.GetActorTransform();
            GroundPose=Ground->GetComponentTransform();
            Why="Dry workshop site";
            return true;
        }
        return false;
    }

    bool Build(AActor& Bench,UMaterialInterface* Finish)
    {
        if (Cabinet.IsValid() || !Site.IsValid() || !Supported(*Site.Get()) || !IsValid(&Bench) ||
            !IsValid(Finish) || Bench.GetWorld()!=Site->GetWorld() || !Bench.GetActorEnableCollision() ||
            !IsValid(Bench.GetRootComponent()) || !Bench.GetRootComponent()->IsRegistered() ||
            !Bench.GetActorTransform().Equals(Pose,.01)) return Fail("Workshop mount changed");

        Millwright::FJoinery Frame;
        Dress(Frame);
        auto* Skin=Frame.FinishOn(Bench.GetRootComponent(),Finish);
        if (!IsValid(Skin) || !Skin->IsRegistered())
        {
            if (IsValid(Skin)) Skin->DestroyComponent();
            return Fail("Cabinet could not register");
        }
        auto* Case=NewObject<UBoxComponent>(&Bench);
        Case->SetupAttachment(Bench.GetRootComponent());
        Case->InitBoxExtent(Half);
        Case->SetRelativeLocation(Centre);
        Case->SetCanEverAffectNavigation(false);
        Case->SetGenerateOverlapEvents(false);
        Case->CanCharacterStepUpOn=ECB_No;
        Case->SetCollisionObjectType(ECC_WorldDynamic);
        Case->SetCollisionResponseToAllChannels(ECR_Ignore);
        Case->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Case->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
        Case->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Case->RegisterComponent();
        Blocker=Case;
        Cabinet=Skin;
        if (!Site.IsValid() || !Valid(*Site.Get()))
        {
            Case->DestroyComponent();
            Skin->DestroyComponent();
            Blocker.Reset();
            Cabinet.Reset();
            return Fail("Workshop blocker unavailable");
        }
        Why="Workshop ready";
        return true;
    }

    // Cheap lifetime check. No per-frame terrain survey or scene search.
    bool Valid(AIsland& Island) const
    {
        const auto* Case=Blocker.Get();
        const auto* Skin=Cabinet.Get();
        const auto* Bench=Case ? Case->GetOwner() : nullptr;
        return Supported(Island) && IsValid(Bench) && Bench->GetWorld()==Island.GetWorld() &&
            Bench->GetActorEnableCollision() && Bench->GetActorTransform().Equals(Pose,.01) &&
            Skin && Skin->GetOwner()==Bench && Skin->IsRegistered() &&
            Skin->GetComponentTransform().Equals(Pose,.01) &&
            Case->IsRegistered() && Case->IsQueryCollisionEnabled() &&
            Case->GetRelativeTransform().Equals(FTransform(Centre),.01) &&
            Case->GetUnscaledBoxExtent().Equals(Half,.01) &&
            Case->GetAttachParent()==Bench->GetRootComponent() &&
            Case->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block &&
            Case->GetCollisionResponseToChannel(ECC_Camera)==ECR_Block;
    }

private:
    TWeakObjectPtr<AIsland> Site;
    TWeakObjectPtr<UGenesisTerrain> Ground;
    TWeakObjectPtr<UBoxComponent> Blocker;
    TWeakObjectPtr<UProceduralMeshComponent> Cabinet;
    FTransform Base=FTransform::Identity,GroundPose=FTransform::Identity;
    FGuid WorldId;
    uint32 Digest=0;
    int32 Revision=0,Version=0;
    FVector Feet[6]{},Centre{},Half{};

    bool Fail(const char* Detail) {Why=Detail;return false;}
    static bool Dry(const FIslandSample& Sample,const AIsland& Island)
    {
        return Sample.bValid && !Sample.Water.Valid && FMath::IsFinite(Sample.FloorZ) &&
            Sample.FloorZ>=Island.GetActorLocation().Z+120.;
    }
    bool Supported(const AIsland& Island) const
    {
        const auto* Floor=Ground.Get();
        return Site.Get()==&Island && Island.Ready && Island.WorldId==WorldId && Island.Digest==Digest &&
            Island.AuthoredRevision==Revision && Island.Recipe.Version==Version &&
            Island.GetActorTransform().Equals(Base,.01) && Floor && Floor->IsRegistered() &&
            Floor->GetOwner()==&Island && Floor->IsQueryCollisionEnabled() &&
            Floor->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block &&
            Floor->GetComponentTransform().Equals(GroundPose,.01);
    }

    bool Survey(AIsland& Island,ACharacter& Player,FQuat Facing,const FVector* Saved)
    {
        UWorld& Scene=*Island.GetWorld();
        FVector Origin=Saved?*Saved:Player.GetActorLocation()+Facing.RotateVector({180.,128.,0.});
        FCollisionQueryParams Filter;
        Filter.AddIgnoredActor(&Player);
        UGenesisTerrain* Terrain=nullptr;
        // Keep the actual hit for each shoe. A stone, trunk or different
        // generated floor is never a substitute for the sampled surface.
        auto Probe=[&](double X,double Y,double& Z,bool Physical)
        {
            const FVector P=Origin+Facing.RotateVector({X,Y,0.});
            const auto Sample=Island.SampleEnvironment(P);
            if (!Dry(Sample,Island)) return false;
            Z=Sample.FloorZ;
            if (!Physical) return true;
            FHitResult Hit;
            if (!Scene.LineTraceSingleByChannel(Hit,{P.X,P.Y,Z+315.},{P.X,P.Y,Z-16.},ECC_Visibility,Filter) ||
                Hit.GetActor()!=&Island || Hit.ImpactNormal.Z<.95 ||
                FMath::Abs(Hit.ImpactPoint.Z-Z)>2.) return false;
            if (!Terrain) Terrain=Cast<UGenesisTerrain>(Hit.GetComponent());
            if (!Terrain || Hit.GetComponent()!=Terrain) return false;
            Z=Hit.ImpactPoint.Z;
            return true;
        };
        double Low=MAX_dbl,High=-MAX_dbl;
        auto Level=[&](double Z)
        {
            Low=FMath::Min(Low,Z);
            High=FMath::Max(High,Z);
            return High-Low<=52.;
        };
        for (double X : {-112.,-26.,60.}) for (double Y : {-262.,-131.,0.,131.,262.})
        {
            double Z;
            if (!Probe(X,Y,Z,false) || !Level(Z)) return Fail("Move to flatter, dry ground");
        }
        int Index=0;
        for (double X : {-93.,46.}) for (double Y : {-249.,0.,249.})
        {
            double Z;
            if (!Probe(X,Y,Z,true) || !Level(Z)) return Fail("Uneven or obstructed footings");
            Feet[Index++]={X,Y,Z};
        }

        // A level base supported on six individually cut shoes. The upper
        // face of the bed is at +2, below the lowest editable part at +3.
        Origin.Z=High+16.;
        const FTransform Frame(Facing,Origin);
        const double Bottom=Low-Origin.Z-5.;
        Centre={-26.,0.,(294.+Bottom)*.5};
        Half={86.,262.,(294.-Bottom)*.5};
        const auto Blocked=[&](FVector C,FVector Extent,ECollisionChannel Channel)
        {
            return Scene.OverlapBlockingTestByChannel(Frame.TransformPosition(C),Facing,Channel,
                FCollisionShape::MakeBox(Extent),Filter);
        };
        if (Blocked({-26.,0.,142.},{86.,262.,152.},ECC_Pawn))
            return Fail("Cabinet or bed obstructed");

        // The walk starts at (-180,-128). Survey both shoulders and
        // physically trace the centre under the lines at X=-187.
        for (double X : {-237.,-180.,-123.})
            for (double Y : {-184.,-128.,-80.,-40.,0.,25.,50.,100.,150.,205.})
            {
                double Z;
                if (!Probe(X,Y,Z,X==-180.) || Z<Origin.Z-70. || Z>Origin.Z+2.)
                    return Fail("Uneven or wet approach under the hanging lines");
            }
        const auto Eye=Frame.TransformPosition({-590.,0.,163.});
        if (Blocked({-590.,0.,163.},{12.,12.,12.},ECC_Camera) ||
            Scene.LineTraceTestByChannel(Player.GetPawnViewLocation(),
                Frame.TransformPosition({-60.,-128.,140.}),ECC_Visibility,Filter))
            return Fail("Workshop approach or viewpoint blocked");
        for (double Y : {-245.,0.,245.}) for (double Z : {3.,140.,277.})
            if (Scene.LineTraceTestByChannel(Eye,Frame.TransformPosition({40.,Y,Z}),ECC_Visibility,Filter))
                return Fail("Step away from rocks or trees to see the workbench");

        // Test down to soil level without suppressing any other island
        // component. Include the overhead rack, but leave its walk open.
        Filter.AddIgnoredComponent(Terrain);
        for (auto Channel : {ECC_Pawn,ECC_Visibility,ECC_Camera})
        {
            if (Blocked(Centre,Half,Channel)) return Fail("Find a clear patch six metres across");
            if (Blocked({-166.,26.,256.},{54.,40.,32.},Channel) ||
                Blocked({-182.,11.,78.},{64.,198.,154.},Channel))
                return Fail("Leave a clear path beside the workbench");
        }
        for (auto& Foot:Feet) Foot.Z-=Origin.Z;
        Pose=Frame;
        Ground=Terrain;
        return true;
    }

    void Dress(Millwright::FJoinery& Frame) const
    {
        namespace M=Millwright;
        const FLinearColor Paint(.045f,.097f,.112f,.78f),Stone(.225f,.178f,.137f,.93f);
        // Recessed, painted tongue-and-groove boards. Their working face
        // is exactly X=40. Carry the seams over a continuous dark lining.
        Frame.Rail({48.,0.,2.},{48.,0.,278.},4.,492.,M::Heart);
        for (int K=0;K<20;++K)
        {
            const double Y=(K-9.5)*24.5;
            Frame.Rail({43.,Y,2.},{43.,Y,278.},6.,24.38,M::Grain(Paint,K));
        }
        for (double Z : {48.,230.})
            Frame.Rail({54.,-245.,Z},{54.,245.,Z},8.,13.,M::Oak);

        // Deep oak stiles and knee braces flank the entire legal volume.
        for (double Sign : {-1.,1.})
        {
            const double Y=253.*Sign;
            Frame.Rail({46.,Y,2.},{46.,Y,278.},24.,14.,M::Oak);
            Frame.Rail({33.,Y,2.},{33.,Y,278.},2.,9.,M::Heart);
            Frame.Rail({-85.,Y,-4.},{41.,Y,125.},11.,15.,M::Oak,FVector::RightVector);
            for (double Z : {153.,267.})
            {
                Frame.Rail({31.,Y,Z-5.},{31.,Y,Z+5.},2.5,12.,M::Gunmetal);
                Frame.Rim({29.,Y,Z},.22,2.6,2.1,M::Bronze,8);
            }
        }
        for (double X : {-93.,46.})
            Frame.Rail({X,-261.,-4.},{X,261.,-4.},19.,12.,M::Heart);
        for (double Y : {-249.,0.,249.})
            Frame.Rail({-84.,Y,-4.},{37.,Y,-4.},17.,12.,M::Oak);
        for (const auto& Foot:Feet)
        {
            Frame.Rail(Foot-FVector(0.,0.,4.),{Foot.X,Foot.Y,-12.},23.,23.,M::Grain(Stone,Foot.Y));
            Frame.Rail({Foot.X,Foot.Y,-12.},{Foot.X,Foot.Y,-10.},24.,24.,M::Gunmetal);
        }
        // A brass rule on the near sill, with long marks every half metre.
        Frame.Rail({-103.,-246.,-5.},{-103.,246.,-5.},1.4,7.,M::Gunmetal);
        for (int K=-24;K<=24;++K)
        {
            const double Y=10.*K;
            Frame.Rail({-104.,Y,-2.},{-104.,Y,K%5==0 ? -8. : -5.},.75,1.1,K ? M::Bronze : M::Cream);
        }
        Frame.Rail({46.,-261.,284.},{46.,261.,284.},24.,12.,M::Oak);
        Frame.Rail({33.,-259.,284.},{33.,259.,284.},2.,2.4,M::Bronze);
        Frame.Rail({45.,-262.,291.},{45.,262.,291.},29.,2.,M::Gunmetal);
        // The two iron saddles bear down onto the ends of the removable
        // rack timbers at Z=278. No part of the cabinet enters the jig.
        for (double Y : {24.,50.})
        {
            Frame.Rail({7.,Y,282.},{36.,Y,282.},14.,8.,M::Gunmetal);
            Frame.Rail({14.,Y,286.},{14.,Y,289.},9.,10.,M::Bronze);
            Frame.Rim({6.,Y,282.},.12,2.3,2.2,M::Bronze,8);
        }
    }
};
}
