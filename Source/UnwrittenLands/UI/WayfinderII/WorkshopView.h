#pragma once

#if __has_include("../../Engineering/Spatial.h")
#include "../../Engineering/Spatial.h"
#include "RimRoute.h"
#include "PartsTray.h"
#include "Engine/Canvas.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "SceneView.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "../../Equipment/FieldAccess.h"
#include "FieldInk.h"
#include "GameFramework/PlayerController.h"

namespace WayfinderII::Jig
{
inline bool InView(AWayfinderHUD& HUD)
{
    auto* PC=Cast<AHorizonController>(HUD.GetOwningPlayerController());
    if (!PC || !PC->IsLocalController() || PC->IsPaused() || !HUD.Session ||
        HUD.Session->PC.Get()!=PC || !HUD.Session->Preferences.IsValid() || HUD.GuideOpen ||
        HUD.IsFieldMenuOpen() || HUD.IsGestureWheelOpen() || HUD.ConstructionActive() || HUD.CleanView ||
        HUD.CaptureFrame==GFrameCounter || (FScreenshotRequest::IsScreenshotRequested() &&
        !FScreenshotRequest::ShouldShowUI())) return false;
    const auto Camera=FFieldAccess::Read(*PC);
    const bool WithUI=FScreenshotRequest::IsScreenshotRequested() && FScreenshotRequest::ShouldShowUI() &&
        !GIsHighResScreenshot && !GIsDumpingMovie;
    return Camera.Local && !Camera.Active() && !Camera.InspectReserved && (!Camera.HideHUD || WithUI);
}

// Brass end pins and an inset edge shared by the tool rail and the parts roll.
inline void Stud(AWayfinderHUD& HUD,double X,double Y,double R,FLinearColor Colour)
{
    HUD.DrawLine(X-R,Y,X,Y-R,Colour,R);
    HUD.DrawLine(X,Y-R,X+R,Y,Colour,R);
    HUD.DrawLine(X+R,Y,X,Y+R,Colour,R);
    HUD.DrawLine(X,Y+R,X-R,Y,Colour,R);
}
inline void Inlay(AWayfinderHUD& HUD,const FFieldInk& Ink,double X,double Y,double Half,double H,double K)
{
    const double L=X-Half,R=X+Half;
    HUD.DrawRect(Ink.Deep.CopyWithNewOpacity(.60f),L-3*K,Y+3*K,2*Half+6*K,H+3*K);
    HUD.DrawRect(Ink.Sea,L,Y,2*Half,H);
    HUD.DrawLine(L,Y,R,Y,Ink.Brass,1.25*K);
    HUD.DrawLine(L,Y+H,R,Y+H,Ink.Brass,1.25*K);
    for (double End:{L,R})
    {
        HUD.DrawLine(End,Y,End,Y+H,Ink.Brass,K);
        Stud(HUD,End,Y+.5*H,3*K,Ink.Brass);
    }
}

// Absolute viewport pixels as supplied by the station's local pointer or reticle.
inline std::optional<Sight> AimAt(AWayfinderHUD& HUD,const FTransform& Frame,FVector2D Pixel)
{
    if (!InView(HUD) || !Frame.IsValid() || Pixel.ContainsNaN()) return {};
    // The standard deproject helper truncates to an integer pixel. The
    // controller reticle and Slate pointer both carry fractional positions.
    // Use the same constrained viewport and keep that precision through the jig.
    auto* Local=HUD.GetOwningPlayerController()->GetLocalPlayer();
    auto* Client=Local ? Local->ViewportClient.Get() : nullptr;
    FSceneViewProjectionData View;
    if (!Client || !Client->Viewport || !Local->GetProjectionData(Client->Viewport,View)) return {};
    const auto Rect=View.GetConstrainedViewRect();
    if (Rect.Width()<=0 || Rect.Height()<=0) return {};
    const double U=2.*(Pixel.X-Rect.Min.X)/Rect.Width()-1.;
    const double V=1.-2.*(Pixel.Y-Rect.Min.Y)/Rect.Height();
    const FMatrix Inverse=View.ComputeViewProjectionMatrix().InverseFast();
    const auto Near=Inverse.TransformFVector4(FVector4(U,V,1.,1.));
    const auto Mid=Inverse.TransformFVector4(FVector4(U,V,.5,1.));
    if (!(Near.W>0.) || !(Mid.W>0.)) return {};
    const FVector Origin=FVector(Near)/Near.W;
    const FVector Ray=FVector(Mid)/Mid.W-Origin;
    const auto A=Frame.InverseTransformPosition(Origin);
    const auto D=Frame.InverseTransformVector(Ray).GetSafeNormal();
    if (D.IsNearlyZero() || A.ContainsNaN() || D.ContainsNaN()) return {};
    return Sight{{A.X,A.Y,A.Z},{D.X,D.Y,D.Z}};
}

// The station supplies its jig transform and a depth/occlusion predicate.
// Keep both in the local player's view. Never query an unobserved station.
template<class Visible>
bool Draw(AWayfinderHUD& HUD,const FTransform& Jig,const Model::Snapshot& S,
    Model::Stamp Seen,const Model::Proposal& Proposal,Visible CanSee,
    FVector2D ProfileBounds=FVector2D::ZeroVector)
{
    auto* PC=HUD.GetOwningPlayerController();
    if (!InView(HUD) || !Jig.IsValid()) return false;
    const FFieldInk Ink(*HUD.Session);
    bool VisibleBody=false,Reuse=false;
    Vec Last{};
    FVector End=FVector::ZeroVector;
    FVector2D Screen=FVector2D::ZeroVector;
    const bool Valid=Preview(S,Seen,Proposal,[&](Vec A,Vec B,Trace T){
        // Consecutive ring and track segments share one projected endpoint.
        // The cache is scoped to this paint and never bypasses occlusion.
        const bool Joined=Reuse && Last.X==A.X && Last.Y==A.Y && Last.Z==A.Z;
        const auto From=Joined ? End : Jig.TransformPosition(FVector(A.X,A.Y,A.Z));
        const auto U=Screen;
        End=Jig.TransformPosition(FVector(B.X,B.Y,B.Z));
        Last=B;
        Reuse=PC->ProjectWorldLocationToScreen(End,Screen,true);
        FVector2D Begin=U,V=Screen;
        if (!Reuse || (!Joined && !PC->ProjectWorldLocationToScreen(From,Begin,true)) ||
            !CanSee(From,End)) return;
        if (!VisibleBody && ProfileBounds.X>0.)
            VisibleBody=BodyVisible(T,Begin.X,Begin.Y,V.X,V.Y,ProfileBounds.X,ProfileBounds.Y);
        const auto Color=T==Trace::Blocked ? FLinearColor(1,.32f,.15f) :
            T==Trace::Connected || T==Trace::Socket || T==Trace::Lead ? Ink.Brass :
            T==Trace::Near || T==Trace::Profile ? Ink.Mist : Ink.Ivory;
        if (T==Trace::Chain || T==Trace::Limited) V=Begin+(V-Begin)*(T==Trace::Chain ? .72 : .38);
        HUD.DrawLine(Begin.X,Begin.Y,V.X,V.Y,Ink.Deep,4.5f*Ink.Scale);
        HUD.DrawLine(Begin.X,Begin.Y,V.X,V.Y,Color,Ink.Scale*(T==Trace::Profile ? 1.f : T==Trace::Chain ? 3.5f : 2.3f));
    });
    return Valid && (ProfileBounds.X<=0. || VisibleBody);
}

// The host owns the active input context. Return these exact screen bounds
// for pointer hits. A hidden or read-only tray cannot retain a pressed part.
inline TrayLayout DrawTray(AWayfinderHUD& HUD,UCanvas& Canvas,const Model::Snapshot& S,
    PartsTray& Tray,const FString& Controls)
{
    if (!InView(HUD) || S.Read.Status!=Model::Result::Available)
    { Tray.Cancel(); return {}; }
    Tray.Refresh(S);
    const FFieldInk Ink(*HUD.Session);
    const auto Bar=TrayLayout::Fit(Canvas.ClipX,Canvas.ClipY,Ink.Scale);
    if (!Bar.Cell) { Tray.Cancel(); return {}; }
    const bool Editable=Tray.Available(S);
    const float K=float(Bar.Cell/70.);
    const float Mid=Canvas.ClipX*.5f;
    Inlay(HUD,Ink,Mid,Bar.Top,Bar.Cell*Bar.Count*.5,Bar.Cell*1.02,K);
    for (int I=0;I<Bar.Count;++I)
    {
        const double X=Bar.Left+(I+.5)*Bar.Cell,Y=Bar.Top+.5*Bar.Cell;
        const bool Focus=I==Tray.Selection();
        if (I)
        {
            const double Edge=X-.5*Bar.Cell;
            HUD.DrawLine(Edge,Y-11*K,Edge,Y+11*K,Ink.Brass.CopyWithNewOpacity(.44f),K);
        }
        if (Focus && Editable)
        {
            HUD.DrawRect(Ink.Pine,X-.47*Bar.Cell,Bar.Top+2*K,.94*Bar.Cell,Bar.Cell-3*K);
            HUD.DrawLine(X-.4*Bar.Cell,Bar.Top,X+.4*Bar.Cell,Bar.Top,Ink.Brass,4*K);
            HUD.DrawLine(X-4*K,Y+26*K,X,Y+22*K,Ink.Ivory,2*K);
            HUD.DrawLine(X+4*K,Y+26*K,X,Y+22*K,Ink.Ivory,2*K);
        }
        Silhouette(Model::Catalog[I],[&](double A,double B,double C,double D){
            HUD.DrawLine(X+A*K*1.18,Y+B*K*1.18,X+C*K*1.18,Y+D*K*1.18,
                !Editable ? Ink.Mist : Focus ? Ink.Brass : Ink.Ivory,(Focus ? 2.4f : 1.8f)*K);
        });
    }
    FString Status;
    const auto* Bank=ActiveBattery(S);
    const bool HasEnergy=Bank && Bank->StoredJ && std::isfinite(*Bank->StoredJ) && *Bank->StoredJ>=0.;
    if (S.Turning)
    {
        // Display the drive owner's per-lamp output, including an open circuit.
        std::optional<double> Speed;
        double Watts=0.;
        int Lamps=0;
        for (int I=0;I<S.Installed.Count;++I)
        {
            const auto& Reading=S.BySlot[I];
            if (S.Installed.Parts[I].Type==Kind::Crank && !Speed) Speed=Reading.Rpm;
            if (Reading.LampW) { Watts+=*Reading.LampW; ++Lamps; }
        }
        Status=Speed ? FString::Printf(TEXT("Hand crank    %.0f rpm"),*Speed) : FString(TEXT("Drive running"));
        if (S.Overcurrent) Status+=TEXT("       Circuit tripped");
        else if (Lamps) Status+=FString::Printf(TEXT("       %s    %.2f W"),Lamps==1 ? TEXT("Lamp") : TEXT("Lamps"),Watts);
        if (HasEnergy)
            Status+=FString::Printf(TEXT("     Battery  %.1f J   %.2f A %s"),*Bank->StoredJ,
                FMath::Abs(*Bank->BatteryA),*Bank->BatteryA>0. ? TEXT("in") : TEXT("out"));
    }
    else if (!Editable && Bank && *Bank->BatteryA<0.)
        Status=HasEnergy ? FString::Printf(TEXT("Battery  %.1f J   %.2f A out     Open load switch to edit"),
            *Bank->StoredJ,-*Bank->BatteryA) : FString(TEXT("Battery supplying power     Open the load switch before editing"));
    else if (!Editable)
        Status=S.Write.Status!=Model::Result::Available ? FString(UTF8_TO_TCHAR(S.Write.Detail)) : FString(TEXT("Part limit reached"));
    else
    {
        Status=Tray.Selection()>=0 ? FString(UTF8_TO_TCHAR(Name(Model::Catalog[Tray.Selection()]))) : FString(TEXT("Choose a part"));
        if (!Controls.IsEmpty()) Status+=TEXT("      ")+Controls;
    }
    auto* TrayFont=GEngine->GetMediumFont();
    float TextW=0.f,TextH=0.f;
    HUD.GetTextSize(Status,TextW,TextH,TrayFont,1.f);
    const double TextScale=FMath::Min((Bar.Cell*Bar.Count-32.*K)/FMath::Max(TextW,1.f),
        19.*K/FMath::Max(TextH,1.f));
    const double HalfStatus=TextW*TextScale*.5+16.*K;
    HUD.DrawRect(Ink.Deep,Mid-HalfStatus,Bar.Top+1.08*Bar.Cell,2.*HalfStatus,.44*Bar.Cell);
    FCanvasTextItem Label(FVector2D(Mid,Bar.Top+1.30*Bar.Cell),FText::FromString(Status),TrayFont,Ink.Ivory);
    Label.Scale=FVector2D(TextScale,TextScale);
    Label.bCentreX=Label.bCentreY=true;
    Canvas.DrawItem(Label);
    // A visible tray still occludes the workbench while editing is locked.
    return Bar;
}

// Retreat the tray during placement. The carrier returns a key only for
// the current visible preview. Every pose or fitting change replaces it.
template<class Station,class Visible>
Model::Token DrawStock(AWayfinderHUD& HUD,UCanvas& Canvas,const FTransform& Frame,
    const Model::Snapshot& S,CarriedPart& Hand,Station& Host,Visible CanSee,const FString& Controls,FString& Failure)
{
    if (!InView(HUD) || !Frame.IsValid()) { Hand.Cancel(Host); return {}; }
    const auto* Trial=Hand.Show(S,Host);
    if (!Trial) return {};
    const auto& Settings=Hand.Settings();
    const FFieldInk Ink(*HUD.Session);
    const float K=FMath::Min3(Canvas.ClipX/760.f,Canvas.ClipY/440.f,Ink.Scale*1.3f);
    auto* Font=GEngine->GetMediumFont();
    auto Legend=[&](float Y,const FString& Text,FLinearColor Color){
        const FVector2D Mid(Canvas.ClipX*.5,Canvas.ClipY-Y*K);
        HUD.DrawRect(Ink.Deep,Mid.X-350*K,Mid.Y-15*K,700*K,30*K);
        FCanvasTextItem Item(Mid,FText::FromString(Text),Font,Color);
        float W=0.f,H=0.f;
        HUD.GetTextSize(Text,W,H,Font,1.f);
        const float Fit=FMath::Min(670.f*K/FMath::Max(W,1.f),19.f*K/FMath::Max(H,1.f));
        Item.Scale=FVector2D(Fit,Fit);
        Item.bCentreX=Item.bCentreY=true;
        Canvas.DrawItem(Item);
    };
    if (!Controls.IsEmpty()) Legend(15,Controls,Ink.Mist);
    Failure=UTF8_TO_TCHAR(Trial->State.Detail);
    if (!Trial->Ghost)
    {
        Legend(46,Failure,Ink.Brass);
        return {};
    }
    const auto& PartShown=*Trial->Ghost;
    // Keep the measurement visible even when a blocked or hidden outline
    // cannot be offered for placement.
    const auto Depth=FString::Printf(TEXT("Depth %.1f cm"),PartShown.Pos.X);
    if (Trial->State.Why==Model::Reason::Collision)
        for (int I=0;I<Trial->Neighbours.Count;++I)
        {
            const auto& Touch=Trial->Neighbours.Items[I];
            const int J=S.Installed.Index(Touch.Other);
            if (J<0 || Touch.Fit.Status!=State::Block) continue;
            const auto& Other=S.Installed.Parts[J];
            if (Touch.Fit.Radial<.1 && Touch.Fit.Tilt<=.025 && !Other.PlateDevice() &&
                !PartShown.PlateDevice() && Other.Type!=Kind::Shaft && PartShown.Type!=Kind::Shaft)
                Failure=FString::Printf(TEXT("Alt + wheel along shaft. Allow %.1f cm between centres"),
                    .5*(Other.Length+PartShown.Length));
            else if ((Other.Type==Kind::Sprocket && PartShown.Type==Kind::Gear) ||
                     (Other.Type==Kind::Gear && PartShown.Type==Kind::Sprocket))
                Failure=TEXT("Mesh two spur gears. Join two sprockets with a chain.");
            break;
        }
    const auto Pos=Frame.TransformPosition(FVector(PartShown.Pos.X,PartShown.Pos.Y,PartShown.Pos.Z));
    FVector2D Spot;
    auto* PC=HUD.GetOwningPlayerController();
    if (!PC->ProjectWorldLocationToScreen(Pos,Spot,true) || Spot.X<8*K || Spot.X>Canvas.ClipX-8*K ||
        Spot.Y<8*K || Spot.Y>Canvas.ClipY-100*K || !StockVisible(S,*Trial,[&](Vec V){
            const auto Point=Frame.TransformPosition(FVector(V.X,V.Y,V.Z));
            FVector2D Pixel;
            return PC->ProjectWorldLocationToScreen(Point,Pixel,true) && Pixel.X>=0. && Pixel.X<Canvas.ClipX &&
                Pixel.Y>=0. && Pixel.Y<Canvas.ClipY-100*K && CanSee(Point,Point);
        }))
    {
        if (Trial->State.Status==Model::Result::Preview) Failure=TEXT("Part hidden. Orbit to expose its rim.");
        Legend(75,Failure,Ink.Brass);
        Legend(45,Depth,Ink.Mist);
        return {};
    }
    // Alignment cues at the displayed height. They never satisfy the profile
    // visibility test or substitute for the station's token and clearance.
    if (Settings.Magnet && (PartShown.Type==Kind::Load || PartShown.Type==Kind::Limit))
    {
        auto Mark=[&](const Part& Candidate){
            const auto& P=Candidate.Pos;
            const auto At=Frame.TransformPosition(FVector(P.X,P.Y,P.Z));
            FVector2D Pixel;
            if (!PC->ProjectWorldLocationToScreen(At,Pixel,true) || Pixel.X<9*K ||
                Pixel.X>=Canvas.ClipX-9*K || Pixel.Y<88*K || Pixel.Y>=Canvas.ClipY-105*K ||
                !CanSee(At,At)) return;
            const auto Tint=FMath::Abs(P.Y-PartShown.Pos.Y)<.01 ? Ink.Brass : Ink.Ivory;
            for (int Sign:{-1,1})
            {
                const double Y=Pixel.Y+Sign*7.*K;
                HUD.DrawLine(Pixel.X-4.*K,Y,Pixel.X+4.*K,Y,Ink.Deep,4.*K);
                HUD.DrawLine(Pixel.X-4.*K,Y,Pixel.X+4.*K,Y,Tint,2.*K);
            }
        };
        for (int I=0;I<S.Installed.Count;++I)
        {
            const auto& Other=S.Installed.Parts[I];
            if (PartShown.Type==Kind::Load && Other.Type==Kind::Drum)
                for (int Sign:{-1,1})
                {
                    auto Probe=PartShown;
                    Probe.Pos.Y=Other.Pos.Y+Sign*Other.BarrelCm;
                    if (RopeSeat(Other,Probe)) Mark(Probe);
                }
            if (PartShown.Type==Kind::Limit && Other.Type==Kind::Load)
            {
                auto Probe=PartShown;
                Probe.Pos.Y=Other.Pos.Y;
                if (LimitSeat(Other,Probe)) Mark(Probe);
                Probe.Pos={33.,Other.Pos.Y+22.,Other.Pos.Z};
                Probe.Spin=Tau*.5;
                if (BedSeat(Other,Probe)) Mark(Probe);
            }
        }
    }
    const bool Painted=Draw(HUD,Frame,S,S.Seen,*Trial,CanSee,FVector2D(Canvas.ClipX,Canvas.ClipY-100*K));
    const bool Ready=Painted && Trial->State.Status==Model::Result::Preview && Trial->Key.Sequence;
    FString Caption=UTF8_TO_TCHAR(Name(PartShown.Type));
    if (PartShown.Type==Kind::Gear || PartShown.Type==Kind::Sprocket)
        Caption+=FString::Printf(TEXT("   %d teeth"),PartShown.Teeth.Count);
    if (PartShown.Type==Kind::Gear)
        Caption+=FString::Printf(TEXT("   module %.1f cm"),PartShown.Teeth.Module);
    if (PartShown.Type==Kind::Shaft)
        Caption+=FString::Printf(TEXT("   %.1f cm"),PartShown.Length);
    if (PartShown.Type==Kind::Pulley)
        Caption+=FString::Printf(TEXT("   radius %.1f cm"),PartShown.Radius);
    if (PartShown.Type==Kind::Drum)
        Caption+=FString::Printf(TEXT("   %.0f cm radius"),PartShown.BarrelCm);
    if (PartShown.Type==Kind::Load)
        Caption+=FString::Printf(TEXT("   %.0f kg"),PartShown.PayloadKg);
    Caption+=TEXT("     /     ");
    if (Ready) Failure.Reset();
    else if (!Painted && Trial->State.Status==Model::Result::Preview) Failure=TEXT("Bring the outline into view");
    Caption+=Ready ? FString(UTF8_TO_TCHAR(Trial->State.Detail)) : Failure;
    Legend(75,Caption,Ready ? Ink.Ivory : Ink.Brass);
    FString Aids=Depth+FString::Printf(TEXT("    Y %.1f   Z %.1f"),PartShown.Pos.Y,PartShown.Pos.Z);
    if (PartShown.Type==Kind::Load || PartShown.Type==Kind::Limit)
        for (int I=0;I<S.Installed.Count;++I)
        {
            const auto& Other=S.Installed.Parts[I];
            if (RopeSeat(Other,PartShown))
                Aids+=PartShown.Pos.Y>Other.Pos.Y ? TEXT("    Right rim") : TEXT("    Left rim");
            if (PartShown.BedRoller() && BedSeat(Other,PartShown)) Aids+=TEXT("    Bed stop    0 right");
            else if (LimitSeat(Other,PartShown)) Aids+=TEXT("    Top stop    0 left");
        }
    if (PartShown.Type==Kind::Sprocket) Aids+=TEXT("    Chain to a second sprocket");
    if (PartShown.Type==Kind::Gear) Aids+=TEXT("    Mesh with a spur gear");
    if (PartShown.Type==Kind::Pulley) Aids+=TEXT("    Belt to a second pulley");
    if (Settings.Grid) Aids+=TEXT("    Grid 5 cm");
    if (Settings.Angular) Aids+=TEXT("    Angles 15 deg");
    if (Settings.Surface) Aids+=TEXT("    On plate");
    if (Settings.Magnet)
        Aids+=Trial->SnapCount ? FString::Printf(TEXT("    Snap %d / %d"),Settings.Candidate+1,Trial->SnapCount) :
            FString(TEXT("    No snap in reach"));
    if (!Settings.Grid && !Settings.Angular && !Settings.Surface && !Settings.Magnet) Aids+=TEXT("    Free");
    Legend(45,Aids,Ink.Mist);
    return Ready ? Trial->Key : Model::Token{};
}

// Paint the selected order even for a refused path. Never invent the
// missing belt segment or offer a key while a marker is out of sight.
template<class Station,class Visible>
Model::Token DrawRoute(AWayfinderHUD& HUD,UCanvas& Canvas,const FTransform& Frame,
    const Model::Snapshot& S,RimRoute& Route,Station& Host,Visible CanSee)
{
    if (!InView(HUD) || !Frame.IsValid()) { Route.Cancel(Host); return {}; }
    const FFieldInk Ink(*HUD.Session);
    const float K=FMath::Min3(Canvas.ClipX/660.f,Canvas.ClipY/440.f,Ink.Scale*1.3f);
    const auto Font=FCoreStyle::GetDefaultFontStyle("Bold",FMath::Max(9,FMath::RoundToInt(12*K)));
    auto Label=[&](FVector2D At,const FString& Value,float Width,FLinearColor Tint){
        HUD.DrawRect(Ink.Deep,At.X-Width*K,At.Y-15*K,2*Width*K,30*K);
        FCanvasTextItem Item(At,FText::FromString(Value),Font,Tint);
        Item.Font=GEngine->GetMediumFont();
        Item.bCentreX=Item.bCentreY=true;
        Canvas.DrawItem(Item);
    };
    bool Complete=true;
    int Count=0;
    const auto* Trial=Route.Show(S,Host,[&](const Part& R,int Order){
        const auto Pos=Frame.TransformPosition(FVector(R.Pos.X,R.Pos.Y,R.Pos.Z));
        FVector2D At;
        ++Count;
        if (!HUD.GetOwningPlayerController()->ProjectWorldLocationToScreen(Pos,At,true) ||
            At.X<16*K || At.X>Canvas.ClipX-16*K || At.Y<16*K || At.Y>Canvas.ClipY-92*K)
        { Complete=false; return; }
        Label(At,FString::FromInt(Order),15,Order==1 ? Ink.Brass : Ink.Ivory);
    });
    if (!Count) return {};
    const FVector2D Footer(Canvas.ClipX*.5,Canvas.ClipY-45*K);
    if (!Trial || !Complete)
    {
        Label(Footer,Complete ? TEXT("Choose the next rim") : TEXT("Bring all rims into view"),148,Ink.Ivory);
        return {};
    }
    int Painted=0;
    if (!Draw(HUD,Frame,S,S.Seen,*Trial,[&](FVector A,FVector B){
        if (!CanSee(A,B)) return false;
        ++Painted;
        return true;
    })) return {};
    FString Status=UTF8_TO_TCHAR(Trial->State.Detail);
    if (Trial->Path)
    {
        const auto& T=*Trial->Path;
        Status+=T.Links ? FString::Printf(TEXT("    %d links"),T.Links) :
            FString::Printf(TEXT("    Belt %.1f cm"),T.Rest);
        if (T.SlackCm>0.) Status+=FString::Printf(TEXT("    %.1f cm slack"),T.SlackCm);
    }
    const bool Ready=Painted>0 && Trial->State.Status==Model::Result::Preview;
    if (!Painted && Trial->Key.Sequence) Status=TEXT("Bring the path into view");
    Label(Footer,Status,312,Ready ? Ink.Ivory : Ink.Brass);
    return Ready ? Trial->Key : Model::Token{};
}

inline void InstrumentRows(AWayfinderHUD& HUD,UCanvas& Canvas,const FFieldInk& Ink,
    double PointerY,double TrayTop,float Unit,const FString& Upper,const FString& Lower,
    const FString* Torque=nullptr,const FString* Output=nullptr)
{
    const double Mid=Canvas.ClipX*.5;
    const bool Expanded=Torque && Output;
    // Leave room for the tool rail, pointer and tray even at 480 x 270.
    const double Height=(Expanded ? 94. : 50.)*Unit;
    const double Split=Expanded ? .5*(TrayTop+73.*Unit) : .5*TrayTop;
    const double Top=PointerY<Split ? TrayTop-Height-11.*Unit : 84.*Unit;
    auto Line=[&](const FString& Text,double Row,FLinearColor Tint){
        auto* Font=GEngine->GetMediumFont();
        float W=0.f,H=0.f;
        HUD.GetTextSize(Text,W,H,Font,1.f);
        const float Factor=FMath::Min3(1.25f*Ink.Scale,610.f*Unit/FMath::Max(W,1.f),21.f*Unit/FMath::Max(H,1.f));
        FCanvasTextItem Item(FVector2D(Mid,Top+Row*Unit),FText::FromString(Text),Font,Tint);
        Item.bCentreX=Item.bCentreY=true;
        Item.Scale=FVector2D(Factor,Factor);
        Canvas.DrawItem(Item);
    };
    Inlay(HUD,Ink,Mid,Top,322*Unit,Height,Unit);
    Line(Upper,14.,Ink.Brass);
    Line(Lower,36.,Ink.Ivory);
    if (Expanded)
    {
        Line(*Torque,58.,Ink.Ivory);
        Line(*Output,80.,Ink.Ivory);
    }
}

// Only the hovered motor owns this readout. Its post convention is positive
// current into post 0 and voltage from post 0 to post 1. Converted power is
// electromagnetic torque times angular velocity, before mechanical losses.
inline void DrawMotor(AWayfinderHUD& HUD,UCanvas& Canvas,const FFieldInk& Ink,const Model::Reading& V,
    double PointerY,double TrayTop,float Unit)
{
    const auto Signed=[](const std::optional<double>& Value){
        return Value && std::isfinite(*Value) ? FString::Printf(TEXT("%+.3f"),*Value) : FString(TEXT("--"));
    };
    const auto Power=ConvertedWatts(V);
    const FString Terminals=FString::Printf(TEXT("DC motor    %s V     %s A       Converted    %s W"),
        *Signed(V.MotorV),*Signed(V.MotorA),*Signed(Power));
    const FString Rotor=FString::Printf(TEXT("Rotor    %s rpm       Torque    %s N\u00b7m"),
        *Signed(V.Rpm),*Signed(V.MotorNm));
    InstrumentRows(HUD,Canvas,Ink,PointerY,TrayTop,Unit,Terminals,Rotor);
}

inline void DrawHoist(AWayfinderHUD& HUD,UCanvas& Canvas,const FFieldInk& Ink,const Part& Body,
    const Model::Reading& V,
    double PointerY,double TrayTop,float Unit)
{
    auto Value=[](const std::optional<double>& Reading){
        return Reading && std::isfinite(*Reading) ? FString::Printf(TEXT("%.2f"),*Reading) : FString(TEXT("--"));
    };
    const auto State=V.HoistStatus ? FString(UTF8_TO_TCHAR(V.HoistStatus)) : FString(TEXT("Status unavailable"));
    const auto Measures=FString::Printf(TEXT("Height %s m     %s m/s     Tension %s N     Lift %s J"),
        *Value(V.HeightM),*Value(V.LineMps),*Value(V.TensionN),*Value(V.LiftJ));
    if (Body.Type!=Kind::Drum || !Body.Id || Body.Id!=V.Owner ||
        (!V.StartNm && !V.DriveNm && !V.DrumRatio && !V.LineW))
    {
        InstrumentRows(HUD,Canvas,Ink,PointerY,TrayTop,Unit,State,Measures);
        return;
    }
    auto Signed=[](const std::optional<double>& Number){
        if (!Number || !std::isfinite(*Number)) return FString(TEXT("--"));
        if (*Number==0.) return FString(TEXT("0.00"));
        return FString::Printf(TEXT("%+.2f"),*Number);
    };
    // The motor torque pair estimates pull from rest, including when
    // the rotor is moving. Only line power is an instantaneous reading.
    const auto Header=FString::Printf(TEXT("%s     Drum radius %.0f cm"),*State,Body.BarrelCm);
    const TCHAR* Drive=!V.DriveNm || !std::isfinite(*V.DriveNm) || *V.DriveNm==0. ? TEXT("Drive") :
        *V.DriveNm>0. ? TEXT("Pull") : TEXT("Reverse");
    const auto Torque=FString::Printf(TEXT("Motor start estimate     Need %s Nm     %s %s Nm"),
        *Value(V.StartNm),Drive,*Signed(V.DriveNm));
    const TCHAR* Rotation=!V.DrumRatio || !std::isfinite(*V.DrumRatio) || *V.DrumRatio==0. ? TEXT("") :
        *V.DrumRatio<0. ? TEXT(" opposite") : TEXT(" same direction");
    const TCHAR* Flow=!V.LineW || !std::isfinite(*V.LineW) || *V.LineW==0. ? TEXT("Line") :
        *V.LineW>0. ? TEXT("Lifting") : TEXT("Lowering");
    const auto Output=FString::Printf(TEXT("Drum / motor %s%s     %s %s W"),
        *Signed(V.DrumRatio),Rotation,Flow,*Signed(V.LineW));
    InstrumentRows(HUD,Canvas,Ink,PointerY,TrayTop,Unit,Header,Measures,&Torque,&Output);
}

inline void DrawBattery(AWayfinderHUD& HUD,UCanvas& Canvas,const FFieldInk& Ink,const Model::Reading& V,
    double PointerY,double TrayTop,float Unit)
{
    // Voltage and current have independent availability. A measured zero
    // is idle, never an inference about how much energy is left.
    const bool HasA=V.BatteryA && std::isfinite(*V.BatteryA);
    const auto Flow=!HasA ? TEXT("Current unavailable") : *V.BatteryA>0. ? TEXT("Charging") :
        *V.BatteryA<0. ? TEXT("Discharging") : TEXT("Idle");
    const FString Amps=HasA ? FString::Printf(TEXT("%+.3f A"),*V.BatteryA) : TEXT("-- A");
    const FString Volts=V.BatteryV && std::isfinite(*V.BatteryV) ?
        FString::Printf(TEXT("%.3f V"),*V.BatteryV) : TEXT("-- V");
    const FString Joules=V.StoredJ && std::isfinite(*V.StoredJ) && *V.StoredJ>=0. ?
        FString::Printf(TEXT("%.2f J"),*V.StoredJ) : TEXT("-- J");
    const FString Percent=V.ChargePct && *V.ChargePct>=0. && *V.ChargePct<=100. ?
        FString::Printf(TEXT("%.1f%%"),*V.ChargePct) : TEXT("--%");
    const TCHAR* State=V.StoredJ && *V.StoredJ==0. ? TEXT("Empty") :
        V.StoredJ && *V.StoredJ==Copper::PackDC::CapacityJ ? TEXT("Full") : TEXT("Battery");
    const auto Upper=FString::Printf(TEXT("%s     %s       %s / %.0f J"),State,*Percent,*Joules,Copper::PackDC::CapacityJ);
    const auto Lower=FString::Printf(TEXT("%s     %s       %s"),Flow,*Amps,*Volts);
    InstrumentRows(HUD,Canvas,Ink,PointerY,TrayTop,Unit,Upper,Lower);
}

inline FString Readings(const Model::Snapshot& S,Model::Id PartId)
{
    const auto Pick=S.Inspect(PartId);
    if (Pick.State.Status!=Model::Result::Available) return UTF8_TO_TCHAR(Pick.State.Detail);
    FString Text=UTF8_TO_TCHAR(Name(Pick.Shape.Type));
    const auto& V=Pick.Measures;
    if (V.Rpm) Text+=FString::Printf(TEXT("    %.1f rpm"),*V.Rpm);
    if (V.GeneratorA) Text+=FString::Printf(TEXT("    %.3f A"),*V.GeneratorA);
    if (V.LampW) Text+=FString::Printf(TEXT("    %.2f W"),*V.LampW);
    if (const auto Force=Pull(S,PartId)) Text+=FString::Printf(TEXT("    %.1f N pull"),*Force);
    return Text;
}
}
#endif
