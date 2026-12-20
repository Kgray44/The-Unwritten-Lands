// Private, unattended BookRoute evidence. One collision-checked start for
// the test pawn. After setup use movement input and ordinary view rotation.
// Never place an animal, change its state, steer its path or fake a visitor.
#include "LivingWilds.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WildEcology.h"
#include "WildBrushWalk.h"
#include <iterator>
#include "../Horizon.h"
#include "../Verdant/WoodlandDisplay.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "UnrealClient.h"

namespace Wilds::Walk
{
enum class Leg { In, ReadTracks, Pause, Inspect, NearRoof, LookAway, LookBack, Back, Return, Clear, Outside, Arm, Caught, Blocked };
enum class Goal { Interrupt, Withdraw, Control };

static bool Allowed(UWorld* World)
{
    if (!World || World->WorldType!=EWorldType::Game || World->GetNetMode()!=NM_Standalone ||
        !Verdant::Wildwood::ReviewLayer(TEXT("WarrenWalk"))) return false;
    const TCHAR* Cmd=FCommandLine::Get();
    FString Dir;
    const auto Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
    return !Root.IsEmpty() && FParse::Param(Cmd,TEXT("WildsAudit")) &&
        FParse::Param(Cmd,TEXT("BookRoute")) && FParse::Value(Cmd,TEXT("UserDir="),Dir) &&
        FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests")) &&
        FPaths::GetCleanFilename(Dir).StartsWith(TEXT("BookRoute-")) &&
        FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir);
}

static void Run(const TArray<FString>& Args,UWorld* World)
{
    if (!Allowed(World)) return;
    auto* Registry=World->GetSubsystem<UWildlifeWorld>();
    if (!Registry || Args.Num()!=2 || !Args[0].IsNumeric() ||
        !Registry->ReviewWarren(Args[0],Args[1]))
        UE_LOG(LogTemp,Display,TEXT("WILDS_WALK reject=setup"));
}

static FAutoConsoleCommandWithWorldAndArgs Command(TEXT("Genesis.WarrenWalk"),
    TEXT("Private wildlife route: resident and Interrupt, Withdraw, Block or Control"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run),ECVF_Cheat);
}

struct FWildWalk
{
    TWeakObjectPtr<ACharacter> Walker;
    FGuid World;
    uint64 Generation;
    int32 Index;
    uint32 Key;
    double Start,Since;
    FVector Lip,Out;
    Wilds::Walk::Goal Test;
    Wilds::Walk::Leg Phase=Wilds::Walk::Leg::In;
    bool Turning=false;
    bool Looking=false,Photographed=false,Inspect=false;
    TOptional<uint64> ReturnFrame;
    FVector FeetAtTurn=FVector::ZeroVector;
    double UnseenSince=-1.;
    bool Entered=false,Emerged=false;
    bool CheckBlock=false;
    bool RigBlock=false;
    bool NearTracks=false;
    TWeakObjectPtr<UBoxComponent> Obstacle;
    FVector LastFeet=FVector::ZeroVector,EndFeet=FVector::ZeroVector;
    FRotator Before=FRotator::ZeroRotator;
};

// Borrow the existing route's component on this draw only. No search,
// component cache, world mutation or change to the obstruction test.
bool FWildBrushWalk::ReadBarrier(const FWildWalk* Walk,const FWildSite& Site,bool& Trial,const UBoxComponent*& Box)
{
    using Wilds::Walk::Leg;
    if (!Walk || Walk->Key!=Site.Key || Walk->Generation!=Site.ShelterGeneration) return false;
    Trial=Walk->RigBlock;
    Box=Walk->Obstacle.Get();
    const bool Required=Walk->Phase==Leg::Caught || Walk->Phase==Leg::Blocked;
    if (Trial!=Walk->CheckBlock || Required!=(Box!=nullptr) || (!Trial && Required)) return false;
    return !Box || (Box->IsRegistered() && Box->IsPhysicsStateCreated() &&
        Box->IsQueryCollisionEnabled() && Box->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block &&
        Box->GetCollisionObjectType()==ECC_WorldDynamic &&
        Box->GetScaledBoxExtent().Equals(FVector(4.,20.,16.),.001) &&
        Box->GetComponentLocation().Equals(Walk->EndFeet+Walk->Out*18.+FVector(0.,0.,19.),.001) &&
        Box->GetForwardVector().Equals(Walk->Out,.00001) && Box->GetUpVector().Equals(FVector::UpVector,.00001));
}

// Only the private Block route owns this transient shape. No root, floor,
// pawn, resident, input, or asset is edited. Tear it down on every exit.
void ALivingWilds::RemoveWalkBlock()
{
    if (!WalkCase) return;
    if (auto* Box=WalkCase->Obstacle.Get()) Box->DestroyComponent();
    WalkCase->Obstacle.Reset();
}

bool UWildlifeWorld::ReviewWarren(const FString& Name,const FString& Mode)
{
    using namespace Wilds;
    UWorld* World=GetWorld();
    auto* Actor=Host.Get();
    if (!Walk::Allowed(World) || !Actor || Actor->WalkCase || !Actor->HasAuthority()) return false;
    const auto* Land=Actor->Island.Get();
    auto* PC=World->GetFirstPlayerController();
    ACharacter* Walker=PC ? PC->GetCharacter() : nullptr;
    const auto* Clock=World->GetGameState();
    const bool Block=Mode==TEXT("Block") && FParse::Param(FCommandLine::Get(),TEXT("WarrenBlock"));
    if (!Land || !Walker || !Clock || !PC->IsLocalController() || PC->GetViewTarget()!=Walker ||
        !Walker->GetCharacterMovement() || !Walker->GetCapsuleComponent() ||
        !(Block || Mode==TEXT("Interrupt") || Mode==TEXT("Withdraw") || Mode==TEXT("Control"))) return false;
    const auto Recipe=std::find_if(std::begin(Warren::Forests),std::end(Warren::Forests),
        [&](const auto& F){return F.Digest==Land->Digest;});
    if (Recipe==std::end(Warren::Forests)) return false;
    const auto Key=FCString::Strtoui64(*Name,nullptr,10);
    if (!Key || Key>MAX_uint32 || std::find(Recipe->Keys.begin(),Recipe->Keys.end(),uint32(Key))==Recipe->Keys.end())
        return false;
    const int32 Index=Actor->Census.Sites.IndexOfByPredicate([&](const auto& S)
        {return S.Key==Key && S.Kind==Rabbit && S.Den.Home.Id;});
    TArray<Warren::Mouth> Live;
    if (Index==INDEX_NONE || !ReadWarrens(*Land,Live)) return false;
    const auto& S=Actor->Census.Sites[Index];
    const auto& M=S.Den.Home;
    const bool Control=Mode==TEXT("Control");
    if (S.bAlarm || S.Den.Phase!=Warren::Step::Free ||
        (Control ? bool(S.ShelterGeneration || Actor->Shelters) :
         (!S.ShelterGeneration || !Actor->SheltersCurrent()))) return false;
    const auto Map=Land->GetActorTransform();
    const auto Lip=Map.TransformPosition(100.*FVector(M.X,M.Y,M.Z));
    const auto Out=Map.TransformVectorNoScale(FVector(M.OutX,M.OutY,0.)).GetSafeNormal2D();
    const double Now=Clock->GetServerWorldTimeSeconds();
    const auto Offset=S.RabbitPoint(Now)-Lip;
    // Choose a viewpoint beyond the stationary alarm radius, still on
    // the surveyed axis. Fail if normal grazing has taken it too far away.
    const double Along=(Offset|Out)*.01;
    const double Across=FMath::Abs((Offset^Out).Z)*.01;
    if (Along<.56 || Along>4.8 || Across>1.45) return false;
    // A second real approach, with the same location and generation
    // guards as the axial control. Reject an obstructed start outright.
    const bool Inspect=!Control && FParse::Param(FCommandLine::Get(),TEXT("WarrenCover"));
    const double OffsetCm=Inspect && Mode==TEXT("Withdraw") ? 180. : 0.;
    const auto Start=Lip+Out*FMath::Max(810.,100.*Along+660.)+
        (FVector::UpVector^Out)*OffsetCm;
    double Height;
    if (!Land->FloorAt(Start,Height)) return false;
    auto Local=Map.InverseTransformPosition(Start);
    Local.Z=Height;
    const auto Ground=Map.TransformPosition(Local);
    const auto* Capsule=Walker->GetCapsuleComponent();
    const float Half=Capsule->GetScaledCapsuleHalfHeight();
    const auto Position=Ground+FVector(0.,0.,Half+5.);
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(Walker);
    FHitResult Hit;
    if (Land->WaterAt(Ground,Now).Valid ||
        !World->LineTraceSingleByChannel(Hit,Position,Ground-FVector(0.,0.,10.),ECC_Visibility,Params) ||
        FMath::Abs(Hit.ImpactPoint.Z-Ground.Z)>3. || Hit.ImpactNormal.Z<.84 ||
        World->OverlapBlockingTestByChannel(Position,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Half),Params)) return false;
    const auto Facing=(Lip-Position).GetSafeNormal2D().Rotation();
    if (!Walker->TeleportTo(Position,Facing) ||
        FVector::DistSquared2D(Position,Walker->GetActorLocation())>25.) return false;
    Walker->GetCharacterMovement()->StopMovementImmediately();
    PC->SetControlRotation(FRotator(-10.,Facing.Yaw,0.));
    auto Test=MakeShared<FWildWalk>();
    Test->Walker=Walker;
    Test->Inspect=Inspect;
    Test->NearTracks=Inspect && !Block && FParse::Param(FCommandLine::Get(),TEXT("WarrenSigns")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WarrenReadTracks"));
    Test->CheckBlock=Block;
    if (Inspect)
    {
        const auto Relative=Walker->GetNavAgentLocation()-Lip;
        UE_LOG(LogTemp,Display,TEXT("WILDS_ANGLE key=%u generation=%llu lateral=%.3f"),
            S.Key,S.ShelterGeneration,.01*(Relative|(FVector::UpVector^Out)));
    }
    Test->World=Land->WorldId;
    Test->Generation=S.ShelterGeneration;
    Test->Key=S.Key;
    Test->Index=Index;
    Test->Lip=Lip;
    Test->Out=Out;
    Test->Since=Test->Start=Now;
    Test->Test=Control ? Walk::Goal::Control : Mode==TEXT("Withdraw") ?
        Walk::Goal::Withdraw : Walk::Goal::Interrupt;
    Actor->WalkCase=Test;
    // A review can fail independently of the original route. No change
    // to its physical tests, timing, camera, movements or success criteria.
    const auto* Cmd=FCommandLine::Get();
    Test->RigBlock=Block && FParse::Param(Cmd,TEXT("WarrenRigBlock"));
    if (Inspect && (!Block || Test->RigBlock) && Key==2712963596u && FParse::Param(Cmd,TEXT("WarrenRig")) &&
        FParse::Param(Cmd,TEXT("WarrenSupport")) && FParse::Param(Cmd,TEXT("WarrenSight")) &&
        FParse::Param(Cmd,TEXT("WarrenRib")) && FParse::Param(Cmd,TEXT("WildTravel")) &&
        Actor->BrushFloor(Index)) Actor->BrushIndex=Index;
    // Process lifetime is evidence only. It never seeds a resident,
    // enters a save, or stands in for a fresh physical admission.
    UE_LOG(LogTemp,Display,TEXT("WILDS_VISIT app=%s world=%s key=%u member=%u site=%llu parent=%llu generation=%llu"),
        *FApp::GetInstanceId().ToString(EGuidFormats::Digits),*Land->WorldId.ToString(EGuidFormats::Digits),
        S.Key,Member(S.Key,0),uint64(M.Id),uint64(M.TreeId),S.ShelterGeneration);
    UE_LOG(LogTemp,Display,TEXT("WILDS_WALK start=%u mode=%s generation=%llu clock=%.3f along=%.3f across=%.3f"),
        S.Key,*Mode,S.ShelterGeneration,Now,Along,Across);
    return true;
}

void ALivingWilds::WalkShelter(double Now,int32& CheckSite,const TCHAR*& CheckView)
{
    using namespace Wilds;
    using Warren::Step;
    using Walk::Leg;
    using Walk::Goal;
    auto& Test=*WalkCase;
    CheckSite=Test.Index;
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Walker=Test.Walker.Get();
    const auto Stop=[&](const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("WILDS_WALK stop=%s key=%u clock=%.3f"),Why,Test.Key,Now);
        if (Test.Looking && PC && Walker && PC->GetCharacter()==Walker)
            PC->SetControlRotation(Test.Before);
        RemoveWalkBlock();
        BrushIndex=INDEX_NONE;
        WalkCase.Reset();
    };
    if (!Walker || !PC || PC->GetCharacter()!=Walker || PC->GetViewTarget()!=Walker ||
        !Island || Island->WorldId!=Test.World || Census.World!=Test.World ||
        !Census.Sites.IsValidIndex(Test.Index) || Now<Test.Start || Now-Test.Start>43.)
        return Stop(TEXT("invalid"));
    const auto& S=Census.Sites[Test.Index];
    if (S.Key!=Test.Key || S.ShelterGeneration!=Test.Generation) return Stop(TEXT("stale"));
    const auto Stage=S.Den.Phase;
    const auto Player=Walker->GetNavAgentLocation();
    const auto Body=S.RabbitPoint(Now);
    const double Along=((Player-Test.Lip)|Test.Out)*.01;
    const double Gap=FVector::Dist2D(Player,Body)*.01;
    if (Test.CheckBlock && Stage==Step::Leave) Test.LastFeet=Body;
    const auto Record=[&](const TCHAR* Event,bool Photo=true)
    {
        UE_LOG(LogTemp,Display,TEXT("WILDS_WALK event=%s key=%u generation=%llu clock=%.3f player=%.3f gap=%.3f stage=%d"),
            Event,Test.Key,Test.Generation,Now,Along,Gap,int(S.Den.Phase));
        if (Photo) FScreenshotRequest::RequestScreenshot(false);
    };
    const auto Move=[&](double GoalM)
    {
        const FVector Delta=Test.Lip+Test.Out*(100.*GoalM)-Player;
        if (Delta.SizeSquared2D()>16.)
            Walker->AddMovementInput(Delta.GetSafeNormal2D(),float(FMath::Clamp(Delta.Size2D()*.009,.16,1.)));
    };
    const auto Advance=[&](Leg Next){Test.Phase=Next;Test.Since=Now;};
    const auto FinishGuard=[&]()
    {
        Record(TEXT("guarded"),false);
        if (Test.Test==Goal::Withdraw)
        {
            auto* Registry=GetWorld()->GetSubsystem<UWildlifeWorld>();
            if (!Registry) return Stop(TEXT("lost"));
            Registry->WithdrawWarrens(*Island,Test.Generation-1);
            if (!SheltersCurrent()) return Stop(TEXT("stale_withdraw"));
            Registry->WithdrawWarrens(*Island,Test.Generation);
            if (Shelters || S.ShelterGeneration || S.Den.Phase!=Step::Free ||
                !S.RabbitPoint(Now).Equals(Body,.01)) return Stop(TEXT("withdraw"));
            Record(TEXT("revoked"),false);
            return Stop(TEXT("pass"));
        }
        Advance(Leg::Back);
    };
    if (Now-Test.Start<.4) return;
    if (Test.Test==Goal::Control && Stage!=Step::Free) return Stop(TEXT("uncertified"));
    if (Test.Inspect && S.RabbitLeg.Num()==1)
    {
        // Freeze neither world nor camera. Capture the actual crossing,
        // not just the stationary endpoints. Ignore a cancelled turn.
        const bool Inward=!Test.Entered && Stage==Step::Enter && Test.Phase==Leg::In;
        const bool Outward=!Test.Emerged && Stage==Step::Leave && Test.Phase==Leg::Outside;
        const auto& Hop=S.RabbitLeg[0];
        const double AcrossLip=.01*((Body-Test.Lip)|Test.Out);
        if ((Inward || Outward) && Hop.bLow && FMath::Abs(AcrossLip)<.31 &&
            Now>=Hop.Start && Now<Hop.Start+Hop.Duration)
        {
            UE_LOG(LogTemp,Display,TEXT("WILDS_PASSAGE key=%u generation=%llu inward=%d along=%.4f clock=%.3f"),
                S.Key,Test.Generation,int(Inward),AcrossLip,Now);
            FScreenshotRequest::RequestScreenshot(false);
            if (Inward) Test.Entered=true;
            else Test.Emerged=true;
        }
    }
    if (Test.Phase==Leg::In)
    {
        if (Test.Test==Goal::Control && S.bAlarm && S.RabbitLeg.Num() &&
            !S.RabbitLeg[0].bFeeding && FVector::DistSquared2D(S.RabbitLeg[0].From,S.RabbitLeg[0].To)>100.)
        {
            Record(TEXT("flight"));
            return Stop(TEXT("pass"));
        }
        if (Stage==Step::Wait && Along<4.65)
        {
            if (Test.Inspect)
            {
                FVector Eye;
                FRotator Look;
                PC->GetPlayerViewPoint(Eye,Look);
                if (!InspectShelter(Test.Index,Now,Eye,TEXT("approach"))) return Stop(TEXT("approach_fit"));
                CheckView=TEXT("approach");
            }
            Record(TEXT("inside"));
            Advance(Test.NearTracks?Leg::ReadTracks:Leg::Pause);
        }
        else Move(4.25);
    }
    else if (Test.Phase==Leg::ReadTracks)
    {
        // Approach on the same walk to the roof. Keep the approach
        // photo, actual standing eye, lens and all existing vegetation.
        if (Stage!=Step::Wait || Now-Test.Since>5. || !SheltersCurrent() ||
            S.FeedingSite!=S.Den.Home.Id) return Stop(TEXT("tracks_approach"));
        if (Now-Test.Since<.20) return;
        const FVector View=S.Origin+Test.Out*72.;
        if (FVector::DistSquared2D(View,Player)>64.) Move(Warren::Reach+.72);
        else if (Walker->GetVelocity().SizeSquared2D()<100.) Advance(Leg::Pause);
    }
    else if (Test.Phase==Leg::Pause && Now-Test.Since<1. &&
             FParse::Param(FCommandLine::Get(),TEXT("WarrenSigns")))
    {
        // Optional evidence only. Use the actual standing player's eye.
        // Neither view rotation nor the photograph steers the resident.
        if (Stage!=Step::Wait || !S.FeedingSite || S.FeedingSite!=S.Den.Home.Id)
            return Stop(TEXT("lost_site"));
        FVector Eye;
        FRotator Look;
        PC->GetPlayerViewPoint(Eye,Look);
        const FVector Target=S.Origin+FVector(0.,0.,1.);
        if (!Test.Looking && Now-Test.Since>.12)
        {
            Test.Before=PC->GetControlRotation();
            Test.Looking=true;
            PC->SetControlRotation((Target-Eye).Rotation());
        }
        if (!Test.Photographed && Now-Test.Since>.68)
        {
            if (!InspectFeeding(Test.Index,*PC,Eye)) return Stop(TEXT("missing_feeding_signs"));
            FCollisionQueryParams Params;
            Params.AddIgnoredActor(Walker);
            const double Dot=Look.Vector()|(Target-Eye).GetSafeNormal();
            const bool Clear=!GetWorld()->LineTraceTestByChannel(Eye,Target,ECC_Visibility,Params);
            UE_LOG(LogTemp,Display,TEXT("WILDS_SIGN_EYE key=%u animal=%u site=%llu generation=%llu dot=%.4f clear=%d"),
                   S.Key,Member(S.Key,0),S.FeedingSite,Test.Generation,Dot,int(Clear));
            if (Test.NearTracks)
            {
                const FVector Delta=Player-S.Origin;
                const double Axial=Delta|Test.Out;
                const double Lateral=(Delta^Test.Out).Z;
                const double Slant=FVector::Dist(Eye,Target);
                if (!(Clear && Dot>.98 && Axial>=60. && Axial<=84. && FMath::Abs(Lateral)<=12. &&
                      Slant>100. && Slant<=230. && Walker->GetVelocity().SizeSquared2D()<100.))
                    return Stop(TEXT("tracks_view"));
                UE_LOG(LogTemp,Display,TEXT("WILDS_TRACKS_CLOSE key=%u generation=%llu along_cm=%.3f side_cm=%.3f range_cm=%.3f clock=%.6f"),
                    S.Key,Test.Generation,Axial,Lateral,Slant,Now);
            }
            FScreenshotRequest::RequestScreenshot(false);
            Test.Photographed=true;
        }
    }
    else if (Test.Phase==Leg::Pause && Now-Test.Since>=1.)
    {
        if (Stage!=Step::Wait) return Stop(TEXT("left_early"));
        if (Test.NearTracks && !Test.Photographed) return Stop(TEXT("tracks_lost"));
        if (Test.Looking)
        {
            PC->SetControlRotation(Test.Before);
            Test.Looking=false;
        }
        if (Test.Inspect)
        {
            Test.Before=PC->GetControlRotation();
            Test.Looking=true;
            Advance(Leg::Inspect);
            return;
        }
        FinishGuard();
    }
    else if (Test.Phase==Leg::Inspect || Test.Phase==Leg::NearRoof || Test.Phase==Leg::LookAway)
    {
        if (Stage!=Step::Wait || !SheltersCurrent()) return Stop(TEXT("lost_interior"));
        FVector Eye;
        FRotator Look;
        PC->GetPlayerViewPoint(Eye,Look);
        const auto ToRabbit=Body+FVector(0.,0.,12.)-Eye;
        if (Test.Phase==Leg::LookAway)
        {
            if (!Test.FeetAtTurn.Equals(Body,.01)) return Stop(TEXT("moved_offscreen"));
            if (Now-Test.Since<.16) return; // keep the roof screenshot facing the rabbit
            PC->SetControlRotation(FRotator(0.,Test.Out.Rotation().Yaw,0.));
            const double Dot=Look.Vector()|ToRabbit.GetSafeNormal();
            if (Dot>-.4)
            {
                if (Now-Test.Since>1.) return Stop(TEXT("still_in_view"));
                Test.UnseenSince=-1.;
                return;
            }
            if (Test.UnseenSince<0.) Test.UnseenSince=Now;
            if (Now-Test.UnseenSince<.75) return;
            UE_LOG(LogTemp,Display,TEXT("WILDS_UNSEEN key=%u generation=%llu dot=%.3f held=%.3f"),
                S.Key,Test.Generation,Dot,Now-Test.UnseenSince);
            CheckView=TEXT("away");
            PC->SetControlRotation(ToRabbit.Rotation());
            Advance(Leg::LookBack);
            return;
        }
        PC->SetControlRotation(ToRabbit.Rotation());
        if (Test.Phase==Leg::Inspect)
        {
            if (Now-Test.Since>6.) return Stop(TEXT("blocked_approach"));
            if (FVector::DistSquared2D(Player,Test.Lip+Test.Out*66.)>100.) Move(.66);
            else Advance(Leg::NearRoof);
        }
        else if (Now-Test.Since>=.42)
        {
            if ((Look.Vector()|ToRabbit.GetSafeNormal())<.96 || Along<.32 || Along>1. ||
                !InspectShelter(Test.Index,Now,Eye,TEXT("roof"))) return Stop(TEXT("roof_fit"));
            CheckView=TEXT("roof");
            FScreenshotRequest::RequestScreenshot(false);
            Test.FeetAtTurn=Body;
            Advance(Leg::LookAway);
        }
    }
    else if (Test.Phase==Leg::LookBack && Now-Test.Since>=.4)
    {
        if (Stage!=Step::Wait) return Stop(TEXT("unguarded"));
        if (Test.Inspect)
        {
            FVector Eye;
            FRotator Look;
            PC->GetPlayerViewPoint(Eye,Look);
            if ((Look.Vector()|(Body+FVector(0.,0.,12.)-Eye).GetSafeNormal())<.96 ||
                !Test.FeetAtTurn.Equals(Body,.01) || !SheltersCurrent()) return Stop(TEXT("lost_on_turn"));
            if (!Test.ReturnFrame.IsSet())
            {
                if (FScreenshotRequest::IsScreenshotRequested() ||
                    !InspectShelter(Test.Index,Now,Eye,TEXT("return"))) return Stop(TEXT("return_capture"));
                CheckView=TEXT("return");
                Test.ReturnFrame=GFrameCounter;
                FScreenshotRequest::RequestScreenshot(false);
                return;
            }
            // Keep the verified eye through the viewport draw on both visits.
            if (Now-Test.Since>1.5) return Stop(TEXT("return_pending"));
            if (GFrameCounter==Test.ReturnFrame.GetValue() || FScreenshotRequest::IsScreenshotRequested()) return;
            PC->SetControlRotation(Test.Before);
            Test.Looking=false;
        }
        FinishGuard();
    }
    else if (Test.Phase==Leg::Back)
    {
        if (Stage==Step::Leave)
        {
            if (Gap<7.95) return Stop(TEXT("premature"));
            Record(TEXT("turn"));
            if (Test.CheckBlock) Advance(Leg::Arm);
            else
            {
                Advance(Leg::Return);
                Move(4.25);
            }
        }
        // Clear the whole departure, not just the concealed position.
        // The interrupt must come from actual movement back to the lip.
        else Move(8.85);
    }
    else if (Test.Phase==Leg::Arm)
    {
        if (Stage!=Step::Leave || S.RabbitLeg.Num()!=1 || Gap<8.) return Stop(TEXT("missed_arm"));
        const auto& Hop=S.RabbitLeg[0];
        const double End=Hop.Start+Hop.Duration;
        const double Distance=FVector::Dist2D(Hop.To,Body);
        // At the 24 Hz route this falls after the last ordinary 10 Hz
        // leg check, with about 6.6 cm left before the end of the hop.
        if (Distance>10.) return;
        if (!(Distance>=6. && Now<End && NextSense>End && Hop.bLow && Hop.bLeaving))
            return Stop(TEXT("cadence"));
        const FVector Up(0.,0.,19.);
        const auto Shape=FCollisionShape::MakeSphere(15.f);
        if (GetWorld()->SweepTestByChannel(Body+Up,Hop.To+Up,FQuat::Identity,ECC_Pawn,Shape))
            return Stop(TEXT("already_blocked"));
        auto* Box=NewObject<UBoxComponent>(this,NAME_None,RF_Transient);
        Test.Obstacle=Box;
        Box->SetCanEverAffectNavigation(false);
        Box->SetGenerateOverlapEvents(false);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionObjectType(ECC_WorldDynamic);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Box->InitBoxExtent(FVector(4.,20.,16.));
        Box->SetWorldLocationAndRotation(Hop.To+Test.Out*18.+Up,Test.Out.Rotation());
        Box->RegisterComponent();
        FHitResult Hit;
        if (!Box->IsRegistered() || !Box->IsPhysicsStateCreated() ||
            !GetWorld()->SweepSingleByChannel(Hit,Body+Up,Hop.To+Up,FQuat::Identity,ECC_Pawn,Shape) ||
            Hit.bStartPenetrating || Hit.GetComponent()!=Box || Hit.Time<=0.)
            return Stop(TEXT("no_late_hit"));
        Test.EndFeet=Hop.To;
        UE_LOG(LogTemp,Display,TEXT("WILDS_BLOCK armed=%u generation=%llu clock=%.6f end=%.6f sense=%.6f remaining_cm=%.4f hit=%.6f"),
            S.Key,Test.Generation,Now,End,NextSense,Distance,Hit.Time);
        Advance(Leg::Caught);
    }
    else if (Test.Phase==Leg::Caught)
    {
        if (!Test.Obstacle.IsValid() || Gap<8. || Now-Test.Since>.25) return Stop(TEXT("late_hold"));
        if (Stage==Step::Leave) return;
        if (Stage!=Step::Retry || S.RabbitLeg.Num()!=1 ||
            !S.RabbitLeg[0].From.Equals(Test.LastFeet,.01) || !Body.Equals(Test.LastFeet,.01) ||
            FVector::Dist2D(Body,Test.EndFeet)<.01) return Stop(TEXT("through_block"));
        Record(TEXT("stopped"));
        Advance(Leg::Blocked);
    }
    else if (Test.Phase==Leg::Blocked)
    {
        if (!Test.Obstacle.IsValid() || Gap<8. || Stage==Step::Leave || Stage==Step::Free ||
            Now-Test.Since>11.) return Stop(TEXT("block_lost"));
        if (Stage==Step::Enter && S.RabbitLeg.Num()==1)
        {
            const auto& Hop=S.RabbitLeg[0];
            const double Age=Now-Hop.Start;
            const double Error=FMath::Abs(FMath::FindDeltaAngleDegrees(
                S.RabbitYaw(Now),(Hop.To-Hop.From).Rotation().Yaw));
            double Lift=0.;
            S.RabbitPoint(Now,&Lift);
            UE_LOG(LogTemp,Display,TEXT("WILDS_PIVOT key=%u generation=%llu age=%.6f lead=%.6f moved=%.5f error=%.5f lift=%.5f fold=%.5f"),
                S.Key,Test.Generation,Age,Hop.PivotLead(),FVector::Dist2D(Body,Test.LastFeet),
                Error,Lift,Hop.Crouch(Now));
        }
        // Require a return to the real pocket and the first refused
        // departure after its quiet interval, while the box is still live.
        if (Stage!=Step::Wait || S.Den.RetryAt<Now+.5) return;
        const FVector Up(0.,0.,19.);
        FHitResult Hit;
        const auto Shape=FCollisionShape::MakeSphere(15.f);
        if (FMath::Abs(((Body-Test.Lip)|Test.Out)+52.)>3. ||
            !GetWorld()->SweepSingleByChannel(Hit,Body+Up,Test.EndFeet+Up,FQuat::Identity,ECC_Pawn,Shape) ||
            Hit.GetComponent()!=Test.Obstacle.Get()) return Stop(TEXT("wrong_block"));
        Record(TEXT("blocked"));
        RemoveWalkBlock();
        if (GetWorld()->SweepTestByChannel(Body+Up,Test.EndFeet+Up,FQuat::Identity,ECC_Pawn,Shape))
            return Stop(TEXT("still_blocked"));
        UE_LOG(LogTemp,Display,TEXT("WILDS_BLOCK removed=%u generation=%llu clock=%.6f"),S.Key,Test.Generation,Now);
        Advance(Leg::Clear);
    }
    else if (Test.Phase==Leg::Return)
    {
        if (Stage==Step::Free) return Stop(TEXT("missed"));
        if (Stage==Step::Enter || Stage==Step::Retry) Test.Turning=true;
        if (Stage==Step::Wait && Test.Turning && Gap<7.5)
        {
            Record(TEXT("interrupted"));
            Advance(Leg::Clear);
        }
        else Move(4.25);
    }
    else if (Test.Phase==Leg::Clear)
    {
        Move(8.85);
        if (Stage==Step::Leave)
        {
            Record(TEXT("clear"),false);
            Advance(Leg::Outside);
        }
    }
    else if (Test.Phase==Leg::Outside && Stage==Step::Free)
    {
        if (FMath::Abs(((Body-Test.Lip)|Test.Out)*.01-Warren::Threshold)>.02)
            return Stop(TEXT("exit"));
        Record(TEXT("outside"));
        return Stop(TEXT("pass"));
    }
}
#endif
