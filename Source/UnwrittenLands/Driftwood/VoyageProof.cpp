#if WITH_EDITOR
#include "Dugout.h"
#include "../Horizon.h"
#include "../Character/ExplorerExpression.h"
#include "Engine/Engine.h"
#include "Containers/Ticker.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

namespace DriftwoodProof
{
struct Trial
{
    double Start=-1., Deadline=0., Last=-1., PairStart=-1., Peak=0., PeakForce=0., Pose=0.;
    FString Directory;
    int32 Frame=0;
    bool Outlet=false,Film=false,Pair=false,Peer=false,Left=false,First=false,Shared=false;
    bool Boarded=false, Reboarded=false, Rigged=false, Braked=false, Recovered=false;
    FKey Held;
    FVector From=FVector::ZeroVector;
    bool Finish(bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("DRIFT end=%s why=%s range=%.3f peakBlade=%.3f pose=%.3f shore=%d view=%d shared=%d frames=%d"),
               Pass?TEXT("PASS"):TEXT("FAIL"),Why,Peak,PeakForce,Pose,Left,First,Shared,Frame);
        FPlatformMisc::RequestExit(false);
        return false;
    }
    bool Tick(float)
    {
        if (FPlatformTime::Seconds()>Deadline) return Finish(false,TEXT("deadline"));
        if (!GEngine) return true;
        for (auto& Context:GEngine->GetWorldContexts())
        {
            UWorld* World=Context.World();
            if (!World || Context.WorldType!=EWorldType::Game || !World->HasBegunPlay()) continue;
            if (Pair && World->GetNetMode()!=(Peer ? NM_Client:NM_ListenServer)) continue;
            auto* PC=Cast<AHorizonController>(World->GetFirstPlayerController());
            auto* Walker=PC ? PC->GetCharacter():nullptr;
            TActorIterator<ADugout> It(World);
            if (!Walker || !It || !PC->FindComponentByClass<UDriftwoodInput>())
            {
                if (Walker && Outlet && World->GetTimeSeconds()>12.) return Finish(false,TEXT("no_current_landing"));
                continue;
            }
            auto* Boat=*It;
            const double Now=World->GetTimeSeconds();
            if (Start<0)
            {
                if (!Boat->CraftIdentity().IsValid() || !Boat->Island() ||
                    Boat->WorldIdentity()!=Boat->Island()->WorldId) continue;
                if (!Walker->GetCharacterMovement()->IsMovingOnGround()) return true;
                if (Pair && Peer && !Boat->CanBoard(Walker)) return true;
                Start=Now;
                From=Boat->GetActorLocation();
                UE_LOG(LogTemp,Display,TEXT("DRIFT identity world=%s craft=%s digest=%08x revision=%d"),
                    *Boat->WorldIdentity().ToString(),*Boat->CraftIdentity().ToString(),
                    Boat->Island()->Digest,Boat->Island()->AuthoredRevision);
                UE_LOG(LogTemp,Display,TEXT("DRIFT begin peer=%d separation=%.2f canboard=%d"),Peer,
                       FVector::Dist2D(From,Walker->GetActorLocation()),Boat->CanBoard(Walker));
                if (!Peer && Boat->Island()) Boat->Island()->SelectFace(0);
            }
            const double T=Now-Start;
            const bool Seated=Walker->GetAttachParentActor()==Boat && Boat->SeatOf(Walker)>=0;
            Peak=FMath::Max(Peak,.01*FVector::Dist2D(From,Boat->GetActorLocation()));
            PeakForce=FMath::Max(PeakForce,FMath::Abs(Boat->Forces().bladeN));
            if (auto* Layer=Walker->FindComponentByClass<UExplorerExpression>())
                Pose=FMath::Max(Pose,double(Layer->SeatedAmount()));
            if (Held.IsValid())
            {
                PC->InputKey(FInputKeyEventArgs::CreateSimulated(Held,IE_Released,0.f));
                Held=FKey();
            }
            auto Tap=[&](FKey Key)
            {
                Held=PC->BoundKey(Key);
                PC->InputKey(FInputKeyEventArgs::CreateSimulated(Held,IE_Pressed,1.f));
            };
            auto Due=[&](double At){return Last<At && T>=At;};
            if (Outlet)
            {
                if (Due(1.)) Tap(EKeys::U);
                if (Seated) Boarded=true;
                if (T>1.7 && T<9.4 && !Seated) return Finish(false,TEXT("outlet_seat"));
                if (Due(9.5)) Tap(EKeys::Delete);
                if (T>10.5)
                {
                    const auto& Path=Boat->OutletRun;
                    const FVector Travel=(Boat->GetActorLocation()-From)*.01;
                    const Driftwood::V Delta{Travel.X,Travel.Y,0.};
                    const double Down=Delta.dot(Path.axis);
                    const double Across=Delta.y*Path.axis.x-Delta.x*Path.axis.y;
                    UE_LOG(LogTemp,Display,TEXT("DRIFT free steps=%d seconds=%.4f measured=%.4f transport_m=%.4f particle_m=%.4f down_m=%.4f across_m=%.4f hits=%d strokes=%d rescue=%d"),
                        Path.steps,Path.seconds,Path.observed,Path.transport,Path.particle,Down,Across,
                        Boat->Hits,Boat->StrokeCount,Boat->Rescues);
                    return Finish(Boarded && !Seated && !Boat->UnderSail() && !Boat->Rescues &&
                        !Boat->StrokeCount && !Boat->Hits && Walker->GetCharacterMovement()->IsMovingOnGround() &&
                        Path.pass(Delta),TEXT("outlet"));
                }
                Last=T;
                return true;
            }
            if (Pair)
            {
                // Keep the boat moored until both controllers have reached
                // the landing. A slow peer cannot lose its seat to drift.
                if (Peer && Due(1.)) Tap(EKeys::U);
                if (!Peer && !Boarded && T>=1.)
                {
                    for (FConstPlayerControllerIterator P=World->GetPlayerControllerIterator();P;++P)
                    {
                        APlayerController* Other=P->Get();
                        if (Other && Other!=PC && Other->FindComponentByClass<UDriftwoodInput>())
                        {
                            Tap(EKeys::U);
                            Boarded=true;
                            break;
                        }
                    }
                }
                if (Boat->Crew()==2 && Seated)
                {
                    if (PairStart<0.)
                    {
                        PairStart=T;
                        From=Boat->GetActorLocation();
                        Peak=PeakForce=0.;
                    }
                    const double Elapsed=T-PairStart;
                    if (Elapsed>.3 && Last<PairStart+.3) Tap(Peer ? EKeys::Left:EKeys::Right);
                    if (Elapsed>1.45 && Last<PairStart+1.45) Tap(Peer ? EKeys::Left:EKeys::Right);
                    if (Peer && Due(PairStart+2.30))
                        PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::A),IE_Pressed,1.f));
                    if (Peer && Due(PairStart+3.05))
                        PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(EKeys::A),IE_Released,0.f));
                    if (Elapsed>2.7 && Peak>.15) Shared=true;
                    if (Elapsed>3.4 && Peer) return Finish(Shared,TEXT("peer_disconnect"));
                }
                if (!Peer && Shared && Boat->Crew()==1 && Seated)
                    return Finish(Boat->StrokeCount==4 && Boat->Rescues==0,TEXT("disconnect"));
                Last=T;
                return true;
            }
            if (Due(1.8) || Due(3.5) || Due(4.6)) Tap(EKeys::U);
            auto Shift=[&](FKey Key,double At,double Until)
            {
                if (Due(At) && Seated) PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(Key),IE_Pressed,1.f));
                if (Due(Until)) PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(Key),IE_Released,0.f));
            };
            Shift(EKeys::D,1.90,2.49);
            Shift(EKeys::A,2.54,3.13);
            Shift(EKeys::W,4.72,5.33);
            Shift(EKeys::S,13.37,14.);
            if (T<3.5 && Seated) Boarded=true;
            if (T>4.6 && T<5.5 && Seated && Left) Reboarded=true;
            if (T>15.2 && Boat->UnderSail()) Rigged=true;
            if (T>14.35 && T<15.15 && Boat->Forces().bladeN<-.01) Braked=true;
            if (T>21.35 && !Seated && FVector::Dist2D(From,Walker->GetActorLocation())<300.) Recovered=true;
            if (Boarded && T>3.75 && T<4.5 && !Seated && Walker->GetCharacterMovement()->IsMovingOnGround()) Left=true;
            // A pair of strokes on each side, then two corrective pulls.
            // Leave room for the exchange and the key release between actions.
            for (double At:{5.50,6.59,10.46}) if (Due(At)) Tap(EKeys::Right);
            for (double At:{7.67,9.33,12.10}) if (Due(At)) Tap(EKeys::Left);
            if (Due(7.) || Due(8.85)) Tap(EKeys::V);
            if (Seated && PC->FirstPersonWalk()) First=true;
            // Set a port sheet before hoisting so the sail is broadside
            // from the bank. All changes use the same controller as play.
            for (int I=0;I<7;++I) if (Due(12.50+.23*I)) Tap(EKeys::NumPadSeven);
            if (Due(14.1)) Tap(EKeys::Up);
            if (Due(15.2)) Tap(EKeys::NumPadZero);
            if (Due(16.1)) Tap(EKeys::NumPadSix);
            if (Due(16.5)) Tap(EKeys::NumPadNine);
            if (Due(17.6)) { Tap(EKeys::NumPadZero); if (Boat->Island()) Boat->Island()->SelectFace(3); }
            if (Due(18.04)) Tap(EKeys::Right);
            if (Due(19.70)) Tap(EKeys::Left);
            if (Due(21.35)) Tap(EKeys::Delete);
            if (T<21.35)
            {
                const double Angle=Boat->GetActorRotation().Yaw;
                // After the sail demonstration move the normal third-person
                // view ahead of Wren so the stern and its wake stay in shot.
                const double Orbit= T<7. ? -72.+72.*FMath::SmoothStep(5.96,7.,T) :
                    T<14. ? 72.*FMath::SmoothStep(8.8,9.7,T) : 72.+64.*FMath::SmoothStep(16.6,19.05,T);
                const double RigView=FMath::SmoothStep(14.,15.2,T)*(1.-FMath::SmoothStep(17.6,18.8,T));
                PC->SetControlRotation(FRotator(-21.+15.*RigView-16.*FMath::SmoothStep(17.9,19.25,T),Angle+Orbit,0.));
            }
            if (Film && T>.45 && T<22.6 && Frame<550 && !FScreenshotRequest::IsScreenshotRequested())
            {
                const FString Path=Directory/FString::Printf(TEXT("frame%04d.png"),Frame++);
                FScreenshotRequest::RequestScreenshot(Path,false,false);
            }
            if (T>22.6)
            {
                if (Film)
                {
                    // A requested screenshot is written after the ticker. Never
                    // exit on the request tick or count an unwritten frame.
                    if (!Frame) return Finish(false,TEXT("no_frames"));
                    const FString Tail=Directory/FString::Printf(TEXT("frame%04d.png"),Frame-1);
                    if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*Tail)<=0)
                        return true;
                }
                FDriftwoodState Reading;
                if (!Boat->Observe(Reading) || Reading.OccupiedMask || !Reading.WetSamples)
                    return Finish(false,TEXT("readback"));
                UE_LOG(LogTemp,Display,TEXT("DRIFT gates boarded=%d shore=%d reboard=%d rigged=%d brake=%d recover=%d strokes=%d rescue=%d"),
                       Boarded,Left,Reboarded,Rigged,Braked,Recovered,Boat->StrokeCount,Boat->Rescues);
                return Finish(Reboarded && Rigged && Braked && Recovered && (!Film || Pose>.9) &&
                    Boat->StrokeCount==9 && Left && First && Peak>.6 && PeakForce>10. && Boat->Rescues==0 &&
                    !Seated && Walker->GetCharacterMovement()->IsMovingOnGround(),TEXT("solo"));
            }
            Last=T;
            break;
        }
        return true;
    }
};

static void Run()
{
    const TCHAR* Args=FCommandLine::Get();
    if (GIsEditor || !FParse::Param(Args,TEXT("game")) || !FParse::Param(Args,TEXT("unattended")) ||
        !FParse::Param(Args,TEXT("WaymarkTest")) || !FParse::Param(Args,TEXT("DriftwoodLanding")) ||
        FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty()) return;
    Trial Proof;
    FString Session;
    FGuid Id;
    if (!FParse::Value(Args,TEXT("DriftwoodRun="),Session) ||
        !FGuid::ParseExact(Session,EGuidFormats::Digits,Id)) return;
    Proof.Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Local/Voyages")/Session);
    Proof.Film=FParse::Param(Args,TEXT("DriftwoodFilm"));
    Proof.Deadline=FPlatformTime::Seconds()+(Proof.Film ? 210.:145.);
    Proof.Outlet=FParse::Param(Args,TEXT("DriftwoodOutlet"));
    Proof.Pair=FParse::Param(Args,TEXT("DriftwoodPair"));
    Proof.Peer=FParse::Param(Args,TEXT("DriftwoodPeer"));
    FTSTicker::GetCoreTicker().AddTicker(TEXT("Driftwood.Voyage"),0.f,
        [Proof](float Dt) mutable {return Proof.Tick(Dt);});
}
struct Install
{
    Install()
    {
        if (FCommandLine::IsInitialized() && FParse::Param(FCommandLine::Get(),TEXT("DriftwoodProof")))
            FCoreDelegates::GetOnPostEngineInit().AddStatic(Run);
    }
};
static Install Register;
}
#endif
