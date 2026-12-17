#include "Horizon.h"
#include "Spindrift.h"
#include "CoastStep.h"
#include "Character/ExplorerGear.h"
#include "Character/ExplorerMotion.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void AHorizonController::ClientReturnToShore_Implementation(bool Nearby)
{
    Notify(Nearby ? TEXT("Deep water. Returned to shore.") : TEXT("Deep water. Returned to the clearing."));
}

namespace
{
bool FindWadeContact(const USkeletalMeshComponent& Mesh,int32 Foot,const FVector& Surface,
                     const FVector& Normal,FVector& Result)
{
    static const FName Bones[][5]={
        {TEXT("foot_l"),TEXT("calf_l"),TEXT("thigh_l"),TEXT("pelvis"),TEXT("spine_04")},
        {TEXT("foot_r"),TEXT("calf_r"),TEXT("thigh_r"),TEXT("pelvis"),TEXT("spine_04")}};
    FVector Points[5];
    double Heights[5];
    const FVector Up=Normal.Z>.5 ? Normal : FVector::UpVector;
    for (int32 I=0;I<5;++I)
    {
        const FName Bone=Bones[Foot][I];
        if (!Mesh.DoesSocketExist(Bone)) return false;
        Points[I]=Mesh.GetSocketLocation(Bone);
        if (Points[I].ContainsNaN() || FVector::DistSquared2D(Points[I],Surface)>95.*95.) return false;
        Heights[I]=(Points[I]-Surface)|Up;
    }
    const auto W=Coast::Waterline(Heights[0],Heights[1],Heights[2],Heights[3],Heights[4]);
    Result=Points[0]*W.ankle+Points[1]*W.knee+Points[2]*W.hip+Points[3]*W.pelvis+Points[4]*W.chest;
    return true;
}
}

void AIsland::UpdateShore(double Time)
{
    if (!Ready || !Surface) return;
    for (auto It=ShoreTracks.CreateIterator(); It; ++It)
        if (!It.Key().IsValid()) It.RemoveCurrent();
    for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
    {
        ACharacter* Walker=*It;
        if (!Walker->IsPlayerControlled() && !Walker->GetPlayerState()) continue;
        FShoreTrack& Track=ShoreTracks.FindOrAdd(Walker);
        if (!HasAuthority()) continue;
        auto* Move=Walker->GetCharacterMovement();
        const FVector Location=Walker->GetActorLocation();
        const FVector Relative=Location-GetActorLocation();
        const float Half=Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const double Feet=Relative.Z-Half;
        const bool Walking=Move->IsMovingOnGround();
        const bool Within=Relative.Size2D()<Recipe.Radius*98.;
        if (Within && Feet>-WadeLimit)
        {
            const auto& Floor=Move->CurrentFloor;
            if (Walking && Feet>=35. && Floor.IsWalkableFloor() && !CreekAt(Location,Time).Valid &&
                Floor.HitResult.GetComponent()==Surface && Floor.HitResult.ImpactNormal.Z>.84)
            {
                Track.HasLanding=true;
                Track.DryPosition=Location;
            }
            continue;
        }
        bool Nearby=false, Restored=false;
        if (Track.HasLanding)
        {
            FHitResult Hit;
            FCollisionQueryParams Params;
            Params.AddIgnoredActor(Walker);
            const FVector Span(0,0,Half+35.);
            if (GetWorld()->LineTraceSingleByChannel(Hit,Track.DryPosition+Span,Track.DryPosition-Span,ECC_Visibility,Params)
                && Hit.GetComponent()==Surface && Hit.ImpactPoint.Z>GetActorLocation().Z+24. && Hit.ImpactNormal.Z>.84)
            {
                const FVector Target=Hit.ImpactPoint+FVector(0,0,Half+12.);
                const float Radius=Walker->GetCapsuleComponent()->GetScaledCapsuleRadius();
                if (!GetWorld()->OverlapBlockingTestByChannel(Target,FQuat::Identity,ECC_Pawn,
                    FCollisionShape::MakeCapsule(Radius,Half),Params))
                    Nearby=Restored=Walker->TeleportTo(Target,Walker->GetActorRotation());
            }
        }
        FVector Safe;
        for (int32 i=0; !Restored && i<8; ++i)
            if (Landing(Safe,i)) Restored=Walker->TeleportTo(Safe,Walker->GetActorRotation());
        if (!Restored) continue;
        Move->StopMovementImmediately();
        if (auto* PC=Cast<AHorizonController>(Walker->GetController())) PC->ClientReturnToShore(Nearby);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_RETURN nearby=%d feet_cm=%.1f"),Nearby,Feet);
    }
    // Authored levels can omit the spray material but retain water rings.
    if (!ShoreSpray.IsValid() && GetNetMode()!=NM_DedicatedServer)
        UpdateWakes(Time,nullptr);
}

// Normal Windward presentation runs in TG_PostUpdateWork. Keep all authority,
// dry landing selection and recovery in the island's original tick.
void AIsland::UpdateWakes(double Time, USpindrift* Spray)
{
    if (!Ready || !Surface || Spray!=ShoreSpray.Get()) return;
    for (auto& Entry : ShoreTracks)
    {
        ACharacter* Walker=Entry.Key.Get();
        if (!Walker || (!Walker->IsPlayerControlled() && !Walker->GetPlayerState())) continue;
        FShoreTrack& Track=Entry.Value;
        auto* Move=Walker->GetCharacterMovement();
        const FVector Location=Walker->GetActorLocation();
        const FVector Relative=Location-GetActorLocation();
        const float Half=Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const double Feet=Relative.Z-Half;
        const bool Walking=Move->IsMovingOnGround();
        const auto* Motion=Walker->FindComponentByClass<UExplorerMotion>();
        const bool Planted=Motion && Motion->Contacts!=Track.ObservedPlants;
        if (Motion) Track.ObservedPlants=Motion->Contacts;
        const double LandingSpeed=Walking ? Track.LastFallSpeed : 0.;
        Track.LastFallSpeed=Move->IsFalling() ? FMath::Max(0.,-Walker->GetVelocity().Z) : 0.;
        const bool Impact=LandingSpeed>140.;
        // Cosmetic rings originate from locally observed positions, including
        // simulated proxies. No per-step traffic or authority over client water.
        if ((StreamWater || (Water && HasRings && Feet<5.+110.*SwashReach)) && Walking && Feet>=-WadeLimit &&
            (Impact || Walker->GetVelocity().Size2D()>30.) && Time-Track.RingTime>.17 &&
            (Impact || Planted || Time-Track.RingTime>.75 || FVector::DistSquared2D(Track.LastRing,Location)>85.*85.))
        {
            const FCoastalWater Here=WaterAt(Location,Time);
            auto* TargetWater=Here.IsCreek ? StreamWater.Get() : (HasRings ? Water.Get() : nullptr);
            if (TargetWater && Here.Valid && Here.SurfaceZ>Location.Z-Half-3.)
            {
                FVector Contact=Location;
                FCoastalWater WaterSample=Here;
                int32 Foot=INDEX_NONE;
                bool HasPose=false;
                static const FName Toes[]={TEXT("ball_l"),TEXT("ball_r")};
                // Prefer a supported animated foot, with a distance fallback
                // for hidden or throttled poses. Keep land recovery independent.
                if (!Impact && Planted && FVector::DistSquared2D(Motion->LastSupport,Location)<85.*85.)
                {
                    const auto AtPlant=WaterAt(Motion->LastSupport,Time);
                    if (AtPlant.Valid && AtPlant.SurfaceZ>Motion->LastSupport.Z)
                    {
                        Contact=Motion->LastSupport;
                        WaterSample=AtPlant;
                        HasPose=true;
                        Foot=Motion->LastPlantLeft ? 0 : 1;
                    }
                }
                const bool Supported=HasPose;
                auto* Mesh=Walker->GetMesh();
                const USkeletalMeshComponent* Display=Mesh;
                if (!HasPose && !Impact && Mesh && Mesh->bOwnerNoSee && Walker->IsLocallyControlled())
                {
                    // First-person legs use the same evaluated bones as the
                    // hidden leader. Only use them while the follower is drawn.
                    const auto* Gear=Walker->FindComponentByClass<UExplorerGear>();
                    const auto* Near=Gear ? Gear->NearBody.Get() : nullptr;
                    Display=IsValid(Near) && Near->GetAttachParent()==Mesh ? Near : nullptr;
                }
                if (!HasPose && !Impact && Display && Display->IsRegistered() &&
                    Display->IsVisible() && Display->WasRecentlyRendered(.2f))
                {
                    double Best=1.e30;
                    for (int32 I=0;I<2;++I)
                    {
                        if (!Mesh->DoesSocketExist(Toes[I])) continue;
                        const FVector Toe=Mesh->GetSocketLocation(Toes[I]);
                        if (Toe.ContainsNaN() || FVector::DistSquared2D(Toe,Location)>85.*85. ||
                            FMath::Abs(Toe.Z-(Location.Z-Half))>42.) continue;
                        HasPose=true;
                        const auto AtToe=WaterAt(Toe,Time);
                        if (!AtToe.Valid || Toe.Z>AtToe.SurfaceZ+7.) continue;
                        const double AboveBed=Toe.Z-(Location.Z-Half);
                        const double Score=FMath::Abs(AboveBed-5.)+(Track.LastFoot==I ? 4. : 0.);
                        if (Score>=Best) continue;
                        Best=Score;
                        Contact=Toe;
                        WaterSample=AtToe;
                        Foot=I;
                    }
                }
                if (!HasPose || Foot!=INDEX_NONE)
                {
                    // Follow the animated limb where it breaks the surface.
                    // One additional sample per deep strike, never per drop.
                    const double Depth=Here.SurfaceZ-(Location.Z-Half);
                    const double Weight=Coast::Immersion(Depth);
                    FVector Line;
                    if (Weight>0. && Foot!=INDEX_NONE && Mesh &&
                        FindWadeContact(*Mesh,Foot,FVector(Location.X,Location.Y,Here.SurfaceZ),Here.Normal,Line))
                    {
                        const FVector Anchor=FMath::Lerp(Contact,Line,Weight);
                        const auto AtLine=WaterAt(Anchor,Time);
                        if (AtLine.Valid && AtLine.IsCreek==WaterSample.IsCreek && AtLine.SurfaceZ>Location.Z-Half)
                        {
                            if (FParse::Param(FCommandLine::Get(),TEXT("WadeTest")))
                                UE_LOG(LogTemp,Display,TEXT("GENESIS_WATERLINE depth_cm=%.1f weight=%.3f toe_cm=%.2f final_cm=%.2f shift_cm=%.2f"),
                                    Depth,Weight,FVector::Dist2D(Contact,Location),FVector::Dist2D(Anchor,Location),FVector::Dist2D(Contact,Anchor));
                            Contact=Anchor;
                            WaterSample=AtLine;
                        }
                    }
                    static const FName Rings[] = {TEXT("WakeA"),TEXT("WakeB"),TEXT("WakeC"),TEXT("WakeD")};
                    const FLinearColor Wave(Contact.X*.01,Contact.Y*.01,Time);
                    // Let the same wave cross the tidal seam. Both materials
                    // use the same positions, slot indices and server clock.
                    if (Water && HasRings && WaterSample.SurfaceZ-GetActorLocation().Z<350.)
                        Water->SetVectorParameterValue(Rings[NextRing],Wave);
                    if (StreamWater && (WaterSample.IsCreek || CreekBounds.IsInside(FVector2D(Relative))))
                        StreamWater->SetVectorParameterValue(Rings[NextRing],Wave);
                    NextRing=(NextRing+1)%4;
                    Track.LastFoot=Foot;
                    Contact.Z=WaterSample.SurfaceZ+3.;
                    if (Spray)
                    {
                        FVector Strike=Walker->GetVelocity();
                        Strike.Z=-LandingSpeed;
                        if (!WaterSample.IsCreek)
                            WaterSample.MeanDepth=FMath::Max(0.,WaterSample.SurfaceZ-(Location.Z-Half));
                        Spray->Footfall(*Walker,Contact,Strike,WaterSample,Weight);
                    }
                    if (FParse::Param(FCommandLine::Get(),TEXT("WadeTest")))
                    {
                        UE_LOG(LogTemp,Display,TEXT("GENESIS_RING x_cm=%.1f depth_cm=%.1f foot=%d offset_cm=%.1f"),
                            Relative.X,WaterSample.MeanDepth,Foot,FVector::Dist2D(Contact,Location));
                        if (Foot!=INDEX_NONE && Walker->GetMesh())
                        {
                            const auto* Body=Walker->GetMesh();
                            const FVector Toe=Body->GetSocketLocation(Toes[Foot]);
                            const FVector Local=Body->GetComponentTransform().InverseTransformPosition(Toe);
                            UE_LOG(LogTemp,Display,TEXT("GENESIS_WAKE_CONTACT frame=%llu time=%.4f bone=%s source=%s delta_cm=%.4f world=(%.3f,%.3f) local=(%.3f,%.3f)"),
                                static_cast<unsigned long long>(GFrameCounter),Time,*Toes[Foot].ToString(),
                                Supported ? TEXT("support") : TEXT("socket"),FVector::Dist2D(Contact,Toe),Toe.X,Toe.Y,Local.X,Local.Y);
                        }
                    }
                }
                Track.LastRing=Location;
                Track.RingTime=Time;
            }
        }
    }
}
