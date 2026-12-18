#include "IngenuityField.h"

#if WITH_EDITOR && __has_include("../UI/WayfinderWorkshop.cpp")
#include "IngenuityBench.h"
#include "../UI/WayfinderHUD.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "UnrealClient.h"

// Exercise Wayfinder's actual Slate menu callbacks. Only the unattended
// private test calls this function. No direct state edits or injected power.
void UIngenuityField::Review(AHorizonController& PC,AIngenuityBench& Bench)
{
    if (!Automatic || IsEngineExitRequested() || FScreenshotRequest::IsScreenshotRequested()) return;
    auto* Hud=Cast<AWayfinderHUD>(PC.GetHUD());
    if (!Hud || !PC.GetPawn() || !PC.LocalWalkState().bReady) return;
    const double Now=PC.GetWorld()->GetTimeSeconds();
    if (Now<ReviewTime) return;
    const auto& M=Bench.Read();
    if (!M.Valid()) { Stop(TEXT("invalid machine")); return; }
    // A hitch can leave the machine paying off earlier steps. Keep the
    // watchdog alive but do not sample an unavailable action mid-catchup.
    if (M.Debt>=M.Step) return;
    Ingenuity::FInspection Seen;
    if (!Bench.InspectFor(&PC,Seen)) { Stop(TEXT("gate unavailable")); return; }
    auto Choose=[&](const TCHAR* Label)
    {
        if (!Hud->ReviewFieldChoice(Label))
        {
            UE_LOG(LogTemp,Error,TEXT("INGENUITY FIELD missing action %s"),Label);
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("INGENUITY FIELD chose %s parts=%d gate=%d layout=%d"),Label,
            M.Parts,M.Gate,int32(M.Circuit));
        return true;
    };
    auto Photo=[&](const TCHAR* Label,bool UI)
    {
        UE_LOG(LogTemp,Display,TEXT("INGENUITY FIELD shot=%s upper_L=%.6f rpm=%.6f watts=%.6f a_W=%.6f b_W=%.6f battery_J=%.6f wind_mps=%.6f residual_J=%.12f c_W=%.6f hz=%.6f return_L_s=%.6f motor_W=%.6f"),
            Label,M.Tanks.UpperM3*1000.,M.Speed*30./UE_DOUBLE_PI,M.Meter.Electric.GeneratedJ/M.Step,
            M.LampW(0),M.LampW(1),M.Cell.StoredJ,Bench.WindSample(),M.ResidualJ(),M.LampW(2),
            M.Meter.Alternating.Hz,M.Meter.Return.FlowM3s*1000.,M.Meter.Motor.InputJ/M.Step);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            (FString(TEXT("Field-"))+Label+TEXT(".png")),UI,false);
    };
    auto BrakeReading=[&]()
    {
        UE_LOG(LogTemp,Display,TEXT("INGENUITY FIELD brake step=%d shaft_rad_s=%.9f pump_rad_s=%.9f settling=%d residual_J=%.12f"),
            ReviewStep,M.Speed,M.Motion.Pump.Speed,int32(M.Settling()),M.ResidualJ());
    };
    bool Ok=true;
    float Delay=.23f;
    using Ingenuity::Action;
    using Ingenuity::Wiring;
    switch (ReviewStep)
    {
    case 0:
    {
        PC.SetControlRotation(FRotator(-7.,Bench.GetActorRotation().Yaw-8.,0.));
        TArray<uint8> Out;
        Ok=M.Motion.Enabled && M.Parts==4 && M.Gate==0 && Seen.Rows.Num()==28 && !Bench.SavePayload(Seen.World,Out);
        if (M.Motion.Enabled) UE_LOG(LogTemp,Display,TEXT("INGENUITY FIELD motion active"));
        const auto Frame=Bench.GetActorTransform();
        FCollisionQueryParams Filter;
        Filter.AddIgnoredActor(PC.GetPawn());
        for (const auto Channel : {ECC_Pawn,ECC_Camera})
        {
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit,Frame.TransformPosition(FVector(-150,-30,100)),
                    Frame.TransformPosition(FVector(0,-30,100)),Channel,Filter) || Hit.GetActor()!=&Bench) Ok=false;
        }
        Delay=1.25f;
        break;
    }
    case 1: Photo(TEXT("Arrival"),false); break;
    case 2: Ok=Choose(TEXT("Open")); break;
    case 3: Ok=Choose(TEXT("Inspect machine")); break;
    case 4: Photo(TEXT("Readings"),true); break;
    case 5: Ok=Choose(TEXT("Readings")); break;
    case 6: Ok=Choose(TEXT("Refresh")); break;
    case 7: Ok=Choose(TEXT("Operate")); break;
    case 8: Photo(TEXT("Operate"),true); break;
    case 9: Ok=Choose(TEXT("Brake")) && !Bench.Request(&PC,Seen,Action::Open); break;
    case 10: Ok=Choose(TEXT("Remove last module")) && M.Parts==4; break;
    case 11: Ok=Choose(TEXT("Remove module")) && M.Parts==3; break;
    case 12: Ok=Choose(TEXT("Fit next module")) && M.Parts==4; break;
    case 13: Ok=Choose(TEXT("Change circuit")) && M.Circuit==Wiring::Single; break;
    case 14: case 15: case 16: case 17:
        Ok=Choose(TEXT("Open gate one step")) && M.Gate==ReviewStep-13;
        break;
    case 18: Ok=Choose(TEXT("Change circuit")) && M.Circuit==Wiring::Series; break;
    case 19: Ok=Choose(TEXT("Change circuit")) && M.Circuit==Wiring::Parallel; break;
    case 20: Ok=Choose(TEXT("Read instruments")); break;
    case 21: Ok=Choose(TEXT("Back")); break;
    case 22: Ok=Choose(TEXT("Back")) && !Hud->IsFieldMenuOpen(); Delay=2.f; break;
    case 23:
        Ok=M.Speed>0. && M.Meter.Board.A.LampJ>0. && M.Meter.Board.B.LampJ>0. &&
            M.Tanks.UpperM3<.9 && M.Cell.StoredJ>0. && M.Meter.Electric.GeneratedJ>0.;
        Photo(TEXT("Lanterns"),false);
        break;
    case 24: Ok=Choose(TEXT("Open")); break;
    case 25: Ok=Choose(TEXT("Inspect machine")); break;
    case 26: case 27: case 28: case 29: Ok=Choose(TEXT("Readings")); break;
    case 30: Photo(TEXT("Output"),true); break;
    case 31: Ok=Choose(TEXT("Operate")); break;
    case 32: case 33: case 34: case 35:
        Ok=Choose(TEXT("Close gate one step")) && M.Gate==35-ReviewStep;
        break;
    case 36: Ok=Choose(TEXT("Wind clutch")) && M.Wind; Delay=.65f; break;
    case 37: Ok=Choose(TEXT("Back")); break;
    case 38: Ok=Choose(TEXT("Back")); Delay=.6f; break;
    case 39:
        Ok=Bench.WindSample()>=0. && M.Meter.WindW==Ingenuity::WindPowerW(Bench.WindSample()) &&
            M.Gate==0 && M.Meter.Water.FlowM3s==0.;
        Photo(TEXT("Wind"),false);
        break;
    case 40: Ok=Choose(TEXT("Open")); break;
    case 41: Ok=Choose(TEXT("Inspect machine")); break;
    case 42: Ok=Choose(TEXT("Operate")); break;
    case 43: Ok=Choose(TEXT("Load clutch")) && M.Unloaded && M.Wind; break;
    case 44: Ok=Choose(TEXT("Back")); break;
    case 45: Ok=Choose(TEXT("Back")); Delay=.7f; break;
    case 46: case 47:
        Ok=M.Unloaded && M.Gate==0 && M.Wind && M.Meter.Electric.GeneratedJ==0. &&
            Bench.WindSample()>=0. && M.Meter.WindW==Ingenuity::WindPowerW(Bench.WindSample());
        Photo(ReviewStep==46 ? TEXT("Freewind") : TEXT("Windturn"),false);
        Delay=.65f;
        break;
    case 48: Ok=Choose(TEXT("Open")); break;
    case 49: Ok=Choose(TEXT("Inspect machine")); break;
    case 50: Ok=Choose(TEXT("Operate")); break;
    case 51:
    {
        const double Wind=Bench.WindSample(),Before=M.Speed;
        Ok=M.Wind && M.Unloaded && !M.Gate && !M.Aperture() && Wind>=0. &&
            (Wind<3.5 || Wind>=25. || Before>0.) && Choose(TEXT("Brake")) &&
            !M.Wind && !M.Gate && (Before==0. || (M.Speed>0. && M.Motion.Braking));
        BrakeReading();
        Delay=.65f;
        break;
    }
    // Charge again from water, then isolate the cell for the AC run.
    // This route uses the action names in Wayfinder's 7d2c4726 adapter.
    case 52:
        BrakeReading();
        Ok=!M.Speed && !M.Settling() && Choose(TEXT("Change load")) && M.Mode==Ingenuity::Charge;
        break;
    case 53: case 54: case 55: case 56:
        Ok=Choose(TEXT("Open gate one step")) && M.Gate==ReviewStep-52;
        if (ReviewStep==56) Delay=3.5f;
        break;
    case 57:
        Ok=M.Cell.StoredJ>200. && Choose(TEXT("Cycle alternator wiring")) && M.Mode==Ingenuity::SinglePhase;
        Delay=1.2f;
        break;
    case 58:
        Ok=M.LampW(0)>0. && !M.LampW(2) && Choose(TEXT("Cycle alternator wiring")) && M.Mode==Ingenuity::StarBank;
        break;
    case 59:
        Ok=M.LampW(2)>0. && Choose(TEXT("Cycle alternator wiring")) && M.Mode==Ingenuity::DeltaBank;
        break;
    case 60: Ok=Choose(TEXT("Back")); break;
    case 61: Ok=Choose(TEXT("Back")); Delay=.65f; break;
    case 62:
        Ok=M.Meter.Alternating.Energized && !M.Meter.Electric.Valid && M.LampW(2)>0.;
        Photo(TEXT("Delta"),false);
        break;
    case 63: Ok=Choose(TEXT("Open")); break;
    case 64: Ok=Choose(TEXT("Inspect machine")); break;
    case 65: Ok=Choose(TEXT("Operate")); break;
    case 66: case 67: case 68: case 69:
        Ok=Choose(TEXT("Close gate one step")) && M.Gate==69-ReviewStep;
        break;
    case 70: Ok=Choose(TEXT("Drive pump with DC motor")) && M.Mode==Ingenuity::Centrifugal; break;
    case 71: Ok=Choose(TEXT("Back")); break;
    case 72: Ok=Choose(TEXT("Back")); break;
    case 73:
        Ok=M.Meter.Motor.SpeedRadS>0. && M.Meter.Return.FlowM3s<0. && !M.Gate && !M.Speed;
        Photo(TEXT("Return"),false);
        break;
    case 74: Ok=Choose(TEXT("Open")); break;
    case 75: Ok=Choose(TEXT("Inspect machine")); break;
    case 76: Ok=Choose(TEXT("Operate")); break;
    case 77:
    {
        const double Before=M.Motion.Pump.Speed;
        Ok=M.Mode==Ingenuity::Centrifugal && Choose(TEXT("Brake")) && !M.Wind &&
            !M.Gate && !M.Speed && M.Motion.Pump.Speed==Before;
        BrakeReading();
        Delay=1.5f; // The isolated impeller has its own inertia.
        break;
    }
    case 78:
        BrakeReading();
        Ok=!M.Speed && !M.Settling() && Choose(TEXT("Back"));
        break;
    case 79: Ok=Choose(TEXT("Back")); break;
    case 80:
    {
        const auto Frame=Bench.GetActorTransform();
        Retire();
        FCollisionQueryParams Filter;
        Filter.AddIgnoredActor(PC.GetPawn());
        for (const auto Channel : {ECC_Pawn,ECC_Camera})
            if (GetWorld()->LineTraceTestByChannel(Frame.TransformPosition(FVector(-150,-30,100)),
                Frame.TransformPosition(FVector(0,-30,100)),Channel,Filter)) Ok=false;
        if (!Ok) break;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY FIELD PASS menu=1 rebuild=1 stale=1 lamps=2 wind=1 released=1 ac=3 motor=1 motion=1"));
        FPlatformMisc::RequestExitWithStatus(false,0);
        return;
    }
    default: Ok=false; break;
    }
    if (!Ok) { Stop(TEXT("unexpected action or device state")); return; }
    ReviewTime=Now+Delay;
    ++ReviewStep;
}
#endif
