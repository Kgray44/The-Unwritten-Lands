#include "Verdant/Terra/Shore.h"
#include "Horizon.h"
#include "Verdant/Zephyr/Zephyr.h"
#include "Verdant/WoodlandDisplay.h"
#include "Camera/FreeGazeCamera.h"
#include "Equipment/FieldCamera.h"
#include "Spindrift.h"
#include "CoastStep.h"
#include "WildwoodStudio/StudioShoreAuthority.h"
#include "Verdant/Zephyr/GroundContactWitness.h"
#include "CoastSwash.h"
#include "Landscape/LivingLandscape.h"
#include "Character/ExplorerGear.h"
#include "Character/ExplorerMotion.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"

void AHorizonController::ClientReturnToShore_Implementation(bool Nearby)
{
    ++ShoreRecoverySerial;
    if (FieldTrial() && GetPawn())
        if (auto* Kit=GetPawn()->FindComponentByClass<UFieldCamera>()) Kit->Interrupt();
    if (auto* Gaze=UFreeGazeCamera::Find(this)) Gaze->Discontinuity();
    Notify(Nearby ? TEXT("Deep water. Returned to shore.") : TEXT("Deep water. Returned to the clearing."));
}

namespace
{
// Both sides of the comparison use the same fitted water and walker.
bool MovingContactEnabled()
{
    static const bool Control=FParse::Param(FCommandLine::Get(),TEXT("NoDriftwoodContact"));
    return !Control;
}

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

static bool SurveyingTerrain(const ACharacter* Walker)
{
    const auto* PC=Cast<AHorizonController>(Walker->GetController());
    return PC && PC->IsProvinceVisit(Walker);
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
        if (SurveyingTerrain(Walker)) continue;
        FShoreTrack& Track=ShoreTracks.FindOrAdd(Walker);
        if (!HasAuthority()) continue;
        auto* Move=Walker->GetCharacterMovement();
        const FVector Location=Walker->GetActorLocation();
        const FVector Relative=Location-GetActorLocation();
        const float Half=Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const double Feet=Relative.Z-Half;
        const bool Walking=Move->IsMovingOnGround();
        const bool Within=Relative.Size2D()<Recipe.Radius*98.;
        // Studio has its own exact square registered triangle domain. The old
        // island radius would return a real dry corner (e.g. -200,168m) to
        // the previous shore even when the capsule and floor are valid.
        const auto StudioPosition=[&](const FVector& Point){
            WildwoodStudio::FShorePosition Result;
            FCoastalWater Contact;double GroundHeight=0.;
            Result.SampleValid=SampleGround(Point,GroundHeight,Time,&Contact);
            FVector Local=GetActorTransform().InverseTransformPosition(Point);Local.Z=GroundHeight;
            Result.FloorZ=GetActorTransform().TransformPosition(Local).Z;
            Result.FeetZ=Point.Z-Half;
            Result.Wet=Contact.Valid;Result.MeanSurfaceZ=Contact.SurfaceZ;Result.WadeLimitCm=WadeLimit;
            return Result;
        };
        const auto StudioState=StudioWorld?StudioPosition(Location):WildwoodStudio::FShorePosition{};
        if (StudioWorld && StudioState.Safe())
        {
            const auto& Floor=Move->CurrentFloor;
            if (StudioState.DryGrounded(Walking,Floor.IsWalkableFloor()&&Floor.HitResult.GetComponent()==Surface,Floor.HitResult.ImpactNormal.Z))
            {
                Track.HasLanding=true;
                Track.DryPosition=Location;
            }
            continue;
        }
        if (!StudioWorld && Within && Feet>-WadeLimit)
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
        if (AHorizonController::FieldTrial() && Walker->IsLocallyControlled())
            if (auto* Kit=Walker->FindComponentByClass<UFieldCamera>()) Kit->Interrupt();
        if (Track.HasLanding)
        {
            FHitResult Hit;
            FCollisionQueryParams Params;
            Params.AddIgnoredActor(Walker);
            const FVector Span(0,0,Half+35.);
            if (GetWorld()->LineTraceSingleByChannel(Hit,Track.DryPosition+Span,Track.DryPosition-Span,ECC_Visibility,Params)
                && Hit.GetComponent()==Surface && Hit.ImpactNormal.Z>.84 &&
                (StudioWorld ? [&]{
                    const auto Dry=StudioPosition(Track.DryPosition);
                    return Dry.Safe()&&!Dry.Wet&&FMath::Abs(Hit.ImpactPoint.Z-Dry.FloorZ)<=3.;
                }() : Hit.ImpactPoint.Z>GetActorLocation().Z+24.))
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
        if (auto* Spray=ShoreSpray.Get()) Spray->CancelFootfall(*Walker);
        // Discard contact history even for a nearby return. Keep the
        // previously verified recovery point until the next grounded tick.
        FShoreTrack Returned;
        Returned.HasLanding=Track.HasLanding;
        Returned.DryPosition=Track.DryPosition;
        Track=Returned;
        if (auto* PC=Cast<AHorizonController>(Walker->GetController())) PC->ClientReturnToShore(Nearby);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_RETURN nearby=%d feet_cm=%.1f"),Nearby,Feet);
        if(StudioWorld)UE_LOG(LogTemp,Display,TEXT("STUDIO_SHORE_RETURN valid=%d wet=%d floor_world_cm=%.3f feet_world_cm=%.3f mean_surface_world_cm=%.3f limit_cm=%.3f nearby=%d"),
            int32(StudioState.SampleValid),int32(StudioState.Wet),StudioState.FloorZ,StudioState.FeetZ,StudioState.MeanSurfaceZ,StudioState.WadeLimitCm,int32(Nearby));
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
    UpdateFooting(Time,Spray);
    for (auto& Entry : ShoreTracks)
    {
        ACharacter* Walker=Entry.Key.Get();
        if (!Walker || (!Walker->IsPlayerControlled() && !Walker->GetPlayerState())) continue;
        if (SurveyingTerrain(Walker)) continue;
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

// Keep actor-local films and stationary contact independent of the four impulse
// slots. Cosmetic only. Either side can be wet while the other stands on land.
void AIsland::UpdateFooting(double Time, USpindrift* Spray)
{
    const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
    if (!Camera) return;
    const FVector Eye=Camera->GetCameraLocation();
    const bool MovingContact=MovingContactEnabled();
    struct FReviewContact
    {
        FCoastalWater Sample;
        FVector2D Transport=FVector2D::ZeroVector; // m/s
        bool DryBank=false;
        FVector Limb=FVector::ZeroVector; // cm/s, before projecting onto the waterline
        double Column=0.,Immersion=0.,Strike=0.,ImpactDepth=0.;
    };
    // Same Confluence ground triangle, signed outlet transport and instant
    // as WaterAt. Avoid a second query or a second environmental clock.
    auto Read=[&](const FVector& Where,FReviewContact& Row)
    {
        double FloorCm=0.;
        if (!SampleGround(Where,FloorCm,Time,&Row.Sample,&Row.Transport)) return false;
        if (!Row.Sample.Valid)
        {
            Row.DryBank=FMath::IsFinite(FloorCm);
            return false;
        }
        Row.Column=Row.Sample.SurfaceZ-GetActorLocation().Z-FloorCm;
        if (Row.Sample.IsCreek) Row.Transport=FVector2D(Row.Sample.ParticleVelocity)*.01;
        return Row.Column>0. && FMath::IsFinite(Row.Column) && !Row.Transport.ContainsNaN() &&
               !Row.Sample.Normal.ContainsNaN() && Row.Sample.Normal.Z>.1 && !Row.Sample.ParticleVelocity.ContainsNaN();
    };
    auto UpdateStrike=[Time](Driftwood::Contact::Crossing& Edge,const FVector& At,
                         FReviewContact& Row,bool Valid)
    {
        const auto& S=Row.Sample;
        const double Gap=(At.Z-S.SurfaceZ)*S.Normal.Z;
        const double Closing=(S.ParticleVelocity-Row.Limb)|S.Normal;
        const double Penetration=S.SurfaceZ-At.Z;
        Row.Strike=100.*Edge.sample(Time,Valid,.01*Gap,.01*Closing,.01*Penetration,.01*Row.Column);
        // A stepping toe can lead the capsule into the water.
        if (Row.Strike>0.) Row.ImpactDepth=Penetration;
    };
    static const FName Ball[]={TEXT("ball_l"),TEXT("ball_r")};
    static const FName FootBone[]={TEXT("foot_l"),TEXT("foot_r")};
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("LegAudit"));
    const Coast::Field Field{uint32(Recipe.Seed),FMath::Clamp(Recipe.Radius,256.f,1024.f),
        FMath::Clamp(Recipe.Relief,10.f,150.f)};
    BootMarks.RemoveAll([Time](const FBootMark& M){return Time<M.Start || Time-M.Start>M.Duration;});
    for (auto& Pair : ShoreTracks)
    {
        auto* Walker=Pair.Key.Get();
        auto& Track=Pair.Value;
        if (!Walker || (!Walker->IsPlayerControlled() && !Walker->GetPlayerState()) ||
            SurveyingTerrain(Walker) || FVector::DistSquared(Eye,Walker->GetActorLocation())>2400.*2400.)
        {
            for (auto& Foot:Track.Feet) Foot.Weight=Foot.Pressure=0.;
            Track.Trail={};
            Track.Impacts={};
            Track.HadChest=false;
            Track.Sampled=-10.;
            Track.PhaseTime=-1.;
            continue;
        }
        auto* Movement=Walker->GetCharacterMovement();
        const FVector Origin=Walker->GetActorLocation();
        const FVector Base=Origin-FVector(0.,0.,Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        const FVector LocalBase=GetActorTransform().InverseTransformPosition(Base);
        const bool NearWater=(Water && HasRings && LocalBase.Z<5.+110.*SwashReach) ||
            (StreamWater && CreekPitch>0. && CreekBounds.ExpandBy(95.).IsInside(FVector2D(LocalBase)));
        const FVector Velocity=Walker->GetVelocity();
        const double Speed=Velocity.Size2D();
        const bool Grounded=Movement->IsMovingOnGround();
        const double Elapsed=Time-Track.Sampled;
        const double Travel=FVector::DistSquared(Origin,Track.LastSample);
        const bool Continuous=Elapsed>0. && Elapsed<.25 && Travel<150.*150.;
        const bool Aboard=MovingContact && Walker->GetAttachParentActor()!=nullptr;
        if (MovingContact)
        {
            const double Dt=Time-Track.PhaseTime;
            if (Aboard || !Continuous)
            {
                Track.Impacts={};
                Track.HadChest=false;
                Track.ChestSide=INDEX_NONE;
                Track.Trail={};
            }
            else if (Track.Trail.live() && Dt>0.)
            {
                // Resample transported water only, never accumulate wave
                // particle motion as drift. Keep a valid crest on exit.
                Track.Trail.advance(Dt,[&](double X,double Y,double& U,double& V,double& Column,bool& Creek)
                {
                    FReviewContact Check;
                    if (!Read(FVector(100.*X,100.*Y,Base.Z),Check)) return false;
                    U=Check.Transport.X;
                    V=Check.Transport.Y;
                    Column=Check.Column*.01;
                    Creek=Check.Sample.IsCreek;
                    return true;
                });
                Track.TrailPhase.Advance(Dt,FMath::Sqrt(FMath::Square(Track.Trail.slipX)+FMath::Square(Track.Trail.slipY)));
            }
        }
        const auto* Motion=Walker->FindComponentByClass<UExplorerMotion>();
        const bool Plant=Motion && Track.ObservedPlants!=Motion->Contacts &&
            FVector::DistSquared2D(Motion->LastSupport,Origin)<85.*85.;
        // Integrate the previous sample over the elapsed interval. Even when
        // the pose is stationary and the next water query is deferred, keep
        // advancing the pattern without rescaling its accumulated history.
        if (Track.PhaseTime>=0.)
            for (auto& Foot:Track.Feet)
                if (Foot.Weight>.001) Foot.Phase.Advance(Time-Track.PhaseTime,Foot.Slip.Size2D());
        Track.PhaseTime=Time;
        if (!Aboard && Continuous && Grounded && Track.Grounded && Speed<3. && Travel<1. && Elapsed<.075 &&
            !Plant && (!MovingContact || !Track.Impacts.waiting())) continue;
        const double Landing=Grounded ? Track.LastFallSpeed : 0.;
        const bool Fallback=Grounded && Speed>38. && Time-Track.LastStamp>.32 &&
            FVector::DistSquared2D(Track.LastStep,Base)>88.*88.;
        const int32 Side=Plant ? (Motion->LastPlantLeft ? 0 : 1) : Fallback ? 1-Track.LastSide : INDEX_NONE;
        const auto& Floor=Movement->CurrentFloor.HitResult;
        const auto* Mesh=Walker->GetMesh();
        FReviewContact Rows[2];
        const FVector Ahead=Walker->GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER,FVector::ForwardVector);
        for (int32 I=0;I<2;++I)
        {
            auto& F=Track.Feet[I];
            const bool HadContact=F.Weight>0.;
            F.Weight=F.Pressure=0.;
            FVector Heel=Base+Walker->GetActorRightVector()*(I ? 13. : -13.);
            FVector Toe=Heel+Ahead*12.;
            bool SocketPose=false;
            if (Mesh && Mesh->IsRegistered() && Mesh->DoesSocketExist(Ball[I]) && Mesh->DoesSocketExist(FootBone[I]))
            {
                const FVector A=Mesh->GetSocketLocation(FootBone[I]), B=Mesh->GetSocketLocation(Ball[I]);
                if (!A.ContainsNaN() && !B.ContainsNaN() && FVector::DistSquared(B,Base)<88.*88. &&
                    FVector::DistSquared(A,B)<32.*32.)
                {
                    Heel=A;
                    Toe=B;
                    SocketPose=true;
                }
            }
            const FVector Heading=(Toe-Heel).GetSafeNormal2D(UE_SMALL_NUMBER,Ahead);
            FVector Centre=FMath::Lerp(Heel,Toe,.4);
            Centre.Z=Toe.Z-4.;
            if (Grounded && Floor.ImpactNormal.Z>.4)
            {
                const double Lift=((Centre-Floor.ImpactPoint)|Floor.ImpactNormal)/Floor.ImpactNormal.Z;
                F.Brush=Centre-FVector(0.,0.,Lift);
                F.Heading=Velocity.GetSafeNormal2D(1.,Heading);
                F.Pressure=1.-FMath::SmoothStep(4.,34.,Lift);
            }
            auto& Row=Rows[I];
            FCoastalWater WaterHere;
            if (MovingContact)
            {
                const bool Wet=NearWater && !Aboard && Read(Centre,Row);
                auto& Edge=Track.Impacts.limb[I];
                if (Wet)
                {
                    WaterHere=Row.Sample;
                    Row.Immersion=WaterHere.SurfaceZ-Base.Z;
                    const bool SamePose=Continuous && Track.SocketSole[I]==SocketPose;
                    Row.Limb=SamePose ? (Centre-Track.PreviousSole[I])/Elapsed : Velocity;
                    const bool Follow=SamePose && Row.Limb.SizeSquared()<1200.*1200.;
                    const FVector WaterPoint(Centre.X,Centre.Y,WaterHere.SurfaceZ);
                    Edge.approach(Follow,.01*((Track.PreviousSole[I]-WaterPoint)|WaterHere.Normal));
                    UpdateStrike(Edge,Centre,Row,Follow);
                }
                else Edge.leave(Row.DryBank);
                Track.SocketSole[I]=SocketPose;
                Track.PreviousSole[I]=Centre;
            }
            else if (NearWater) WaterHere=WaterAt(Centre,Time);
            const double Depth=WaterHere.Valid ? WaterHere.SurfaceZ-Centre.Z : -100.;
            if (Depth>0.)
            {
                FVector At=Centre;
                const double Immersed=WaterHere.SurfaceZ-Base.Z;
                FVector Line;
                if (Mesh && FindWadeContact(*Mesh,I,FVector(Centre.X,Centre.Y,WaterHere.SurfaceZ),WaterHere.Normal,Line))
                    At=FMath::Lerp(Centre,Line,FMath::SmoothStep(4.,19.,Depth));
                const double Merge=MovingContact ? 0. : FMath::SmoothStep(68.,94.,Immersed);
                At=FMath::Lerp(At,Base,Merge);
                At.Z=WaterHere.SurfaceZ;
                const FVector LimbVelocity=Continuous && HadContact && F.Creek==WaterHere.IsCreek ?
                    FMath::Lerp(Velocity,((At-F.Previous)/Elapsed).GetClampedToMaxSize2D(850.),.62) : Velocity;
                const FVector Slip=(WaterHere.ParticleVelocity-LimbVelocity)*.01;
                F.Slip=Continuous && HadContact && F.Creek==WaterHere.IsCreek ?
                    FMath::Lerp(F.Slip,Slip,1.-FMath::Exp(-Elapsed*18.)) : Slip;
                F.Previous=F.Point=At;
                F.Creek=WaterHere.IsCreek;
                F.Radius=.079+.031*FMath::SmoothStep(24.,66.,Immersed)+.112*Merge;
                F.Weight=FMath::SmoothStep(0.,3.5,Depth)*(I ? 1.-Merge : 1.);
                F.Sole={1.,Time};
                const double Force=F.Weight*FMath::SmoothStep(.28,2.6,F.Slip.Size2D());
                // Wash owns the local film. Simulated proxies still need
                // their original beads without consuming the local pool.
                if ((!MovingContact || !Walker->IsLocallyControlled()) && Spray && Force>.04 && Time>=F.NextBead)
                {
                    const FVector Front=-F.Slip.GetSafeNormal2D();
                    Spray->ScatterFoot(At+Front*(100.*F.Radius),Front,0.,.12+.88*Force,true);
                    F.NextBead=Time+.036+.083*(1.-Force);
                }
            }
            if (!Grounded || (I!=Side && Landing<=140.) || !Floor.bBlockingHit) continue;
            const bool Supported=Plant && Side==I;
            FVector Normal=Supported ? Motion->LastSupportNormal : Floor.ImpactNormal;
            FVector PlantPos=Supported ? Motion->LastSupport-Heading*7. : F.Brush;
            if (!Supported || FVector::DistSquared(PlantPos,F.Brush)>26.*26.)
            {
                FHitResult Hit;
                FCollisionQueryParams Params(SCENE_QUERY_STAT(SoleSupport),false,Walker);
                if (!GetWorld()->LineTraceSingleByChannel(Hit,Centre+FVector(0,0,9),Centre-FVector(0,0,17),
                    ECC_Visibility,Params) || !Movement->IsWalkable(Hit)) continue;
                Normal=Hit.ImpactNormal;
                PlantPos=Hit.ImpactPoint;
            }
            if (Normal.Z<.4) continue;
            if (Supported) PlantPos.Z-=((PlantPos-Motion->LastSupport)|Normal)/Normal.Z;
            Track.LastStamp=Time;
            Track.LastStep=Base;
            Track.LastSide=I;
            const auto Local=GetActorTransform().InverseTransformPosition(PlantPos)*.01;
            const bool Stone=Floor.GetComponent()!=Surface;
            const auto Site=Coast::FootSurfaceAt(Field,Recipe.SurfaceVersion(),Local.X,Local.Y,Local.Z,Normal.Size2D()/Normal.Z,Stone);
            const double WetDepth=WaterHere.Valid ? WaterHere.SurfaceZ-PlantPos.Z : 0.;
            const auto Fx=Coast::PlantFoot(F.Sole,Site,Time,GroundWetness(Time),RainAt(PlantPos,Time),WetDepth,Speed,Landing);
            // Local presentation only. A landing can have two supported
            // soles in this update. The controller coalesces their sound.
            if (Continuous && Walker->IsLocallyControlled())
            {
                const unsigned Snaps=ZephyrLocal && !Stone && !Verdant::Wildwood::ReviewLayer(TEXT("ZephyrOff")) ?
                    Verdant::Zephyr::Plant(*this,ZephyrLocal,PlantPos,Heading,Speed,Landing,WetDepth,F.Sole.Wetness,Time) : 0;
                if (auto* PC=Cast<AHorizonController>(Walker->GetController()))
                    PC->PlayPlant(*this,Local,Site,Fx,F.Sole.Wetness,WetDepth,Speed,Landing,Time,I,Snaps!=0);
            }
            // Preserve coastal dust and wet spray; woodland soil dust is small and
            // strictly suppressed during wet ground or measurable local rain.
            const double GroundDust=IsWildwood() ? (Site.Soil>.10 && GroundWetness(Time)<.16 &&
                RainAt(PlantPos,Time)<.025 ? Fx.Dust*.55 : 0.) : Fx.Dust;
            if (Spray && (GroundDust>.04 || Fx.Droplets>.04)) Spray->ScatterFoot(PlantPos,Heading,GroundDust,Fx.Droplets);
            if (Walker->IsLocallyControlled() && Verdant::Zephyr::Witness::Enabled(GetWorld()))
                UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_SOLE side=%d speed=%.3f landing=%.3f wet=%.3f rain=%.3f soil=%.3f depth=%.3f dust=%.3f spray=%d"),I,Speed,Landing,GroundWetness(Time),RainAt(PlantPos,Time),Site.Soil,WetDepth,GroundDust,int(Spray!=nullptr));
            if (!Stone && (Fx.Imprint>0. || Fx.Bend>0.))
            {
                if (BootMarks.Num()==8) BootMarks.RemoveAt(0,1,EAllowShrinking::No);
                BootMarks.Add({PlantPos,Heading,Time,FMath::Max(1.65,Fx.Duration),Fx.Imprint,Fx.Bend});
            }
            if (Audit) UE_LOG(LogTemp,Display,TEXT("GENESIS_PLANT side=%d dust=%.3f beads=%.3f print=%.3f grass=%.3f film=%.3f"),
                I,Fx.Dust,Fx.Droplets,Fx.Imprint,Fx.Bend,F.Sole.Wetness);
        }
        if (MovingContact && !Aboard)
        {
            // Work from the actual torso when horizontal. Sampling just
            // the left toe used to lose the entire merged contact when
            // that toe emerged in a stride or lay on a sloping bank.
            const bool Swimming=Movement->IsSwimming();
            const bool Tall=Rows[0].Immersion>68. || Rows[1].Immersion>68.;
            bool ChestNow=false;
            const int32 PreviousSide=Track.ChestSide;
            Track.ChestSide=INDEX_NONE;
            if (NearWater && (Swimming || Tall))
            {
                static const FName Spine(TEXT("spine_04"));
                static const FName Hips(TEXT("pelvis"));
                FVector Chest=Swimming ? Origin : Base+FVector(0.,0.,137.);
                FVector Pelvis=Origin;
                if (Mesh && Mesh->IsRegistered() && Mesh->DoesSocketExist(Spine) && Mesh->DoesSocketExist(Hips))
                {
                    const FVector C=Mesh->GetSocketLocation(Spine),P=Mesh->GetSocketLocation(Hips);
                    if (!C.ContainsNaN() && !P.ContainsNaN() && FVector::DistSquared(C,Origin)<130.*130. &&
                        FVector::DistSquared(P,Origin)<85.*85.)
                    {
                        Chest=C;
                        Pelvis=P;
                    }
                }
                // For an upright walker, estimate the intersection along
                // the trunk from the higher of the two wet readings.
                const double Top=Base.Z+FMath::Max(Rows[0].Immersion,Rows[1].Immersion);
                const double T=Swimming ? 1. : FMath::Clamp((Top-Pelvis.Z)/FMath::Max(1.,Chest.Z-Pelvis.Z),0.,1.);
                const FVector Torso=FMath::Lerp(Pelvis,Chest,T);
                FReviewContact Body;
                if (Read(Torso,Body))
                {
                    const auto& S=Body.Sample;
                    Body.Immersion=S.SurfaceZ-Base.Z;
                    const double Cover=S.SurfaceZ-Chest.Z;
                    const double Blend=Driftwood::Contact::torso(Body.Immersion*.01,Cover*.01,Swimming);
                    ChestNow=true;
                    const bool Follow=Continuous && Track.HadChest;
                    Body.Limb=Follow ? (Chest-Track.PreviousChest)/Elapsed : Velocity;
                    UpdateStrike(Track.Impacts.limb[2],Chest,Body,Follow && Body.Limb.SizeSquared()<1200.*1200.);
                    Track.PreviousChest=Chest;
                    // Retain the same phase in the chosen pin. At full
                    // immersion a single point represents the shoulder line.
                    const int32 Main=Driftwood::Contact::pin(Blend,PreviousSide,
                        Track.Feet[0].Weight,Track.Feet[1].Weight);
                    auto& F=Track.Feet[Main];
                    if (Swimming)
                        Track.Feet[0].Weight=Track.Feet[1].Weight=0.;
                    if (Blend>.001)
                    {
                        if (Follow && PreviousSide!=INDEX_NONE && PreviousSide!=Main)
                            F.Phase=Track.Feet[PreviousSide].Phase;
                        Track.ChestSide=Main;
                        const bool Joined=F.Weight>.001 && F.Creek==S.IsCreek;
                        const double Mix=Joined ? Blend:1.;
                        const FVector P(Torso.X,Torso.Y,S.SurfaceZ);
                        const FVector Slip=(S.ParticleVelocity-FMath::Lerp(Velocity,Body.Limb.GetClampedToMaxSize(850.),.62))*.01;
                        F.Point=FMath::Lerp(F.Point,P,Mix);
                        F.Point.Z=S.SurfaceZ;
                        F.Slip=FMath::Lerp(F.Slip,Slip,Mix);
                        F.Radius=FMath::Lerp(F.Radius,.222,Mix);
                        F.Weight=FMath::Lerp(Joined ? F.Weight : 0.,FMath::SmoothStep(.5,5.,Body.Column),Blend);
                        F.Creek=S.IsCreek;
                        Track.Feet[1-Main].Weight*=1.-Blend;
                        if (Joined)
                        {
                            Body.Limb=FMath::Lerp(Rows[Main].Limb,Body.Limb,Mix);
                            if (Blend<.5)
                            {
                                Body.Strike=Rows[Main].Strike;
                                Body.ImpactDepth=Rows[Main].ImpactDepth;
                            }
                        }
                        Rows[Main]=Body;
                    }
                    // Do not split back into two bright feet as the
                    // shoulders slide below the surface.
                    const double Visibility=Driftwood::Contact::exposed(Cover*.01);
                    for (auto& Foot:Track.Feet) Foot.Weight*=Visibility;
                }
                else if (Swimming) Track.Feet[0].Weight=Track.Feet[1].Weight=0.;
            }
            Track.HadChest=ChestNow;
            if (!ChestNow) Track.Impacts.limb[2]={};
            // One measured normal strike, in cm/s, or zero. Only the
            // shared spray owner consumes the event. Never restart a ring.
            const int32 Hit=Track.Impacts.choose(Time,
                Track.Impacts.score(Rows[0].Strike,Track.Feet[0].Weight,Rows[0].Column*.01),
                Track.Impacts.score(Rows[1].Strike,Track.Feet[1].Weight,Rows[1].Column*.01));
            double Best=.0;
            int32 Source=INDEX_NONE;
            for (int32 I=0;I<2;++I)
            {
                auto& F=Track.Feet[I];
                const auto& Row=Rows[I];
                if (F.Weight<=.001) continue;
                const double ImpactCmS=Hit==I ? Row.Strike:0.;
                unsigned Emitted=0;
                if (Spray && Continuous && Walker->IsLocallyControlled() && Row.Sample.Valid && Row.Column>0.)
                {
                    const double Depth=ImpactCmS>0. ? FMath::Max(Row.Immersion,Row.ImpactDepth) : Row.Immersion;
                    const double Wet=Track.ChestSide==I ? 1. : F.Sole.Wetness;
                    Emitted=Spray->Wash.Contact(Time,I,F.Point,Row.Limb,Velocity,ImpactCmS,
                        FMath::Clamp(Depth,0.,Row.Column),F.Weight,Wet,Row.Sample);
                }
                if (Hit==I) Track.Impacts.record(Time,Emitted);
                if (Audit && Walker->IsLocallyControlled() && (ImpactCmS>0. || int32(Time*4.)!=int32(Track.Sampled*4.)))
                    UE_LOG(LogTemp,Display,TEXT("DRIFT_CONTACT side=%d impact_cm_s=%.2f depth_cm=%.2f radius_cm=%.2f slip=%.3f drift=%.3f spray=%u t=%.3f creek=%d ux=%.3f uy=%.3f speed_cm_s=%.1f"),
                           I,ImpactCmS,Row.Column,F.Radius*100.,F.Slip.Size2D(),Row.Transport.Size(),Emitted,
                           Time,int(F.Creek),Row.Transport.X,Row.Transport.Y,Speed);
                const double Energy=(Row.Transport-FVector2D(Velocity)*.01).Size()*F.Weight*F.Radius;
                if (Energy>Best) { Best=Energy; Source=I; }
            }
            if (Source!=INDEX_NONE && !Track.Trail.live() && Continuous)
            {
                const auto& F=Track.Feet[Source];
                const auto& Row=Rows[Source];
                const auto Flow=Row.Transport;
                const auto Slip=Flow-FVector2D(Velocity)*.01;
                Track.Trail.release(F.Point.X*.01,F.Point.Y*.01,Flow.X,Flow.Y,Slip.X,Slip.Y,
                    F.Radius,F.Weight,Row.Column*.01,F.Creek);
                if (Track.Trail.live()) Track.TrailPhase=F.Phase;
            }
        }
        if (Audit && (int32(Time*4.)!=int32(Track.Sampled*4.) || !Continuous))
            UE_LOG(LogTemp,Display,TEXT("GENESIS_LIMB t=%.3f speed=%.2f left=%.3f right=%.3f creek=%d slip=%.3f"),
                Time,Speed,Track.Feet[0].Weight,Track.Feet[1].Weight,int(Track.Feet[0].Creek),Track.Feet[0].Slip.Size2D());
        Track.Sampled=Time;
        Track.LastSample=Origin;
        Track.Grounded=Grounded;
    }

    // Set named pins only when their value changes. A zero count immediately
    // clears remote departures, shore returns, dry boots and expired prints.
    struct FNames
    {
        FName Count, P[8], D[8];
        FNames(const TCHAR* Label,const TCHAR* Point,const TCHAR* Direction) : Count(Label)
        {
            for (int32 I=0;I<8;++I)
            {
                P[I]=FName(*FString::Printf(TEXT("%s%d"),Point,I));
                D[I]=FName(*FString::Printf(TEXT("%s%d"),Direction,I));
            }
        }
    };
    static const FNames WaterPins(TEXT("LegCount"),TEXT("LegPoint"),TEXT("LegFlow"));
    static const FNames BladePins(TEXT("GrassLegCount"),TEXT("GrassLeg"),TEXT("GrassLegDir"));
    static const FNames PressPins(TEXT("GrassPrintCount"),TEXT("GrassPrint"),TEXT("GrassPrintDir"));
    static const FNames TreadPins(TEXT("SoilPrintCount"),TEXT("SoilPrint"),TEXT("SoilPrintDir"));
    auto Bind=[](FContactBuffer& B,UMaterialInstanceDynamic* Mat,const FNames& Pins)
    {
        if (Mat!=B.Material.Get())
        {
            B.Material=Mat;
            float Value;
            B.Count=Mat && Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(Pins.Count),Value) ? -1 : -2;
        }
    };
    Bind(CreekLegs,StreamWater,WaterPins);
    Bind(SeaLegs,Water,WaterPins);
    Bind(GrassLegs,MeadowWind,BladePins);
    Bind(PressedGrass,MeadowWind,PressPins);
    Bind(BootPrints,Soil,TreadPins);
    // The same eight feet and fading stamps drive all three plant materials,
    // including late-arriving batches. No second search or per-plant tick.
    UMaterialInstanceDynamic* Targets[3]{};
    if (auto* Layer=GetWorld()->GetSubsystem<ULivingLandscape>()) Layer->ContactSurfaces(*this,Targets);
    int32 Brushes[3]{},Presses[3]{};
    for (int32 I=0;I<3;++I)
    {
        Bind(Herbs[I].Legs,Targets[I],BladePins);
        Bind(Herbs[I].Prints,Targets[I],PressPins);
    }
    auto Put=[](FContactBuffer& B,const FNames& Names,int32& N,FLinearColor P,FLinearColor D)
    {
        auto* Mat=B.Material.Get();
        if (!Mat || B.Count==-2 || N>=8) return;
        if (N>=B.Count || !B.Points[N].Equals(P,.00001f)) Mat->SetVectorParameterValue(Names.P[N],B.Points[N]=P);
        if (N>=B.Count || !B.Directions[N].Equals(D,.0001f)) Mat->SetVectorParameterValue(Names.D[N],B.Directions[N]=D);
        ++N;
    };
    auto End=[](FContactBuffer& B,const FNames& Pins,int32 N)
    {
        if (auto* Mat=B.Material.Get(); Mat && B.Count!=-2 && B.Count!=N)
        {
            B.Count=N;
            Mat->SetScalarParameterValue(Pins.Count,float(N));
        }
    };
    int32 CreekCount=0,OceanCount=0,BrushCount=0,PressCount=0,PrintCount=0;
    // The compacted material index can change as another foot leaves the
    // water. Copy the phase from the same limb as the position and flow.
    FLinearColor Phases[2][3]{};
    // Each live contact gets first choice on its own material. Where a
    // shader footprint straddles the fitted outlet let the second material
    // see the same phase, slip and position. Do not issue a second strike.
    auto PutWater=[&](bool Creek,FLinearColor P,FLinearColor D,double Phase)
    {
        auto& Count=Creek ? CreekCount : OceanCount;
        if (Count>=8) return;
        Phases[int32(Creek)][Count/3].Component(Count%3)=float(Phase);
        Put(Creek ? CreekLegs : SeaLegs,WaterPins,Count,P,D);
    };
    FBox2D GrassBox(ForceInit),SoilBox(ForceInit);
    for (const auto& Pair:ShoreTracks)
    for (const auto& F:Pair.Value.Feet)
    {
        if (F.Weight>.001)
        {
            PutWater(F.Creek,FLinearColor(F.Point.X*.01,F.Point.Y*.01,F.Radius),
                     FLinearColor(F.Slip.X,F.Slip.Y,F.Weight),F.Phase.Angle);
        }
        if (F.Pressure>.001)
        {
            GrassBox+=FVector2D(F.Brush);
            const FLinearColor Point(F.Brush.X,F.Brush.Y,F.Pressure),Axis(F.Heading.X,F.Heading.Y,F.Brush.Z);
            Put(GrassLegs,BladePins,BrushCount,Point,Axis);
            if (ZephyrLocal) Verdant::Zephyr::Brush(ZephyrLocal,F.Brush,F.Heading,F.Pressure);
            for (int32 I=0;I<3;++I) if (Targets[I]) Put(Herbs[I].Legs,BladePins,Brushes[I],Point,Axis);
        }
    }
    const bool AtMouth=MovingContact && Outflow.Rate>0. && CreekLegs.Count!=-2 && SeaLegs.Count!=-2;
    // Keep the secondary contact on the same wet plume as SampleGround,
    // even after rain stops. Do not tie it to spray or the view position.
    TOptional<Coast::Plume> ContactPlume;
    auto Joint=[&](double X,double Y)
    {
        if (!ContactPlume.IsSet())
        {
            if (!(std::abs(X-Outflow.X)<30. && std::abs(Y-Outflow.Y)<30.)) return 0.;
            ContactPlume=Outflow.WithRunoff(GroundWetness(Time));
        }
        return Coast::MouthContact(*ContactPlume,X,Y);
    };
    int32 Shared=0;
    if (AtMouth)
    for (const auto& Pair:ShoreTracks)
    for (const auto& F:Pair.Value.Feet)
    {
        if (F.Weight<=.001) continue;
        const double X=F.Point.X*.01,Y=F.Point.Y*.01;
        const double Weight=F.Weight*Joint(X,Y);
        const int32 Before=CreekCount+OceanCount;
        if (Weight>.001)
            PutWater(!F.Creek,FLinearColor(X,Y,F.Radius),FLinearColor(F.Slip.X,F.Slip.Y,Weight),F.Phase.Angle);
        Shared+=CreekCount+OceanCount-Before;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        static const bool Banks=FParse::Param(FCommandLine::Get(),TEXT("DriftwoodBanks"));
        if (Audit && Banks && ContactPlume.IsSet())
            UE_LOG(LogTemp,Display,TEXT("DRIFT_EDGE t=%.4f x=%.4f y=%.4f before=%.5f actual=%.5f sent=%d rate=%.5f wet_rate=%.5f"),
                Time,X,Y,F.Weight*Coast::MouthContact(Outflow,X,Y),Weight,CreekCount+OceanCount-Before,
                Outflow.Rate,ContactPlume->Rate);
#endif
    }
    const int32 Live=CreekCount+OceanCount;
    // Every live foot and torso wins its pin first. Old, fading skin
    // friction uses only spare capacity, never extra material parameters.
    if (MovingContact)
    for (const auto& Pair:ShoreTracks)
    {
        const auto& Track=Pair.Value;
        const auto& T=Track.Trail;
        if (!T.live()) continue;
        double Weight=T.weight();
        for (const auto& F:Track.Feet)
        {
            if (F.Weight<=.001) continue;
            const double Span=FVector2D(F.Point.X*.01-T.x,F.Point.Y*.01-T.y).Size();
            Weight*=T.separation(Span,F.Radius);
        }
        if (Weight<.006) continue;
        const FLinearColor P(T.x,T.y,T.radius);
        PutWater(T.creek,P,FLinearColor(T.slipX,T.slipY,Weight),Track.TrailPhase.Angle);
        if (AtMouth)
        {
            const double Other=Weight*Joint(T.x,T.y);
            if (Other>.006)
                PutWater(!T.creek,P,FLinearColor(T.slipX,T.slipY,Other),Track.TrailPhase.Angle);
        }
    }
    if (Audit && (Live || CreekCount || OceanCount))
        UE_LOG(LogTemp,Display,TEXT("DRIFT_PINS t=%.4f active=%d river=%d sea=%d shared=%d trail=%d"),
               Time,int(MovingContact),CreekCount,OceanCount,Shared,CreekCount+OceanCount-Live);
    for (const auto& Mark:BootMarks)
    {
        const double Age=Time-Mark.Start;
        const auto& P=Mark.Position;
        const FLinearColor D(Mark.Heading.X,Mark.Heading.Y,P.Z);
        const double Bend=Mark.Bend*(1.-FMath::SmoothStep(.12,1.65,Age));
        if (Bend>.005)
        {
            GrassBox+=FVector2D(P);
            const FLinearColor Stamp(P.X,P.Y,Bend);
            Put(PressedGrass,PressPins,PressCount,Stamp,D);
            for (int32 I=0;I<3;++I) if (Targets[I]) Put(Herbs[I].Prints,PressPins,Presses[I],Stamp,D);
        }
        const double Print=Mark.Strength*(1.-FMath::SmoothStep(.18,1.,Age/Mark.Duration));
        if (Print>.005)
        {
            SoilBox+=FVector2D(P);
            Put(BootPrints,TreadPins,PrintCount,FLinearColor(P.X,P.Y,Print),D);
        }
    }
    auto Enclose=[](FContactBuffer& B,FName Name,const FBox2D& Box)
    {
        if (!Box.bIsValid || !B.Material.IsValid() || B.Count==-2) return;
        const auto C=Box.GetCenter();
        const FLinearColor Bounds(C.X,C.Y,Box.GetExtent().Size()+1.);
        if (B.Count<0 || !B.Area.Equals(Bounds,.1f)) B.Material->SetVectorParameterValue(Name,B.Area=Bounds);
    };
    Enclose(GrassLegs,TEXT("GrassArea"),GrassBox);
    Enclose(BootPrints,TEXT("SoilArea"),SoilBox);
    static const FName PhasePins[]={TEXT("LegPhase0"),TEXT("LegPhase1"),TEXT("LegPhase2")};
    for (int32 I=0;I*3<CreekCount;++I) StreamWater->SetVectorParameterValue(PhasePins[I],Phases[1][I]);
    for (int32 I=0;I*3<OceanCount;++I) Water->SetVectorParameterValue(PhasePins[I],Phases[0][I]);
    End(CreekLegs,WaterPins,CreekCount);
    End(SeaLegs,WaterPins,OceanCount);
    End(GrassLegs,BladePins,BrushCount);
    End(PressedGrass,PressPins,PressCount);
    End(BootPrints,TreadPins,PrintCount);
    for (int32 I=0;I<3;++I) if (Targets[I])
    {
        Enclose(Herbs[I].Legs,TEXT("GrassArea"),GrassBox);
        End(Herbs[I].Legs,BladePins,Brushes[I]);
        End(Herbs[I].Prints,PressPins,Presses[I]);
    }
}
