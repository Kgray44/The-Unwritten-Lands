#pragma once
#if WITH_EDITOR
#include "Composer.h"
#include "ForgeSwitch.h"
#include "StrandMesh.h"
#include "ForgeArt.h"
#include "ForgeLoopArt.h"
#include "ForgeRecord.h"
#include "ForgeWiringArt.h"
#include "FlumeView.h"
#include "TackleView.h"
#include "Camera/CameraActor.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace Ingenuity::Forge
{
inline FVector World(Vec V) {return FVector(V.X,V.Y,V.Z);}
inline FQuat HousingRotation(const Part& P)
{
    return FQuat(FVector::UpVector,P.Yaw)*FQuat(FVector::RightVector,P.Tilt);
}
inline FString Words(const char* Label) {return FString(UTF8_TO_TCHAR(Label));}
inline FLinearColor StatusColor(State S)
{
    switch (S)
    {
    case State::Good:return {.19f,.95f,.45f};
    case State::Limited:return {1.f,.56f,.055f};
    case State::Block:return {1.f,.15f,.10f};
    case State::Near:return {.10f,.79f,1.f};
    default:return {.85f,.82f,.65f};
    }
}
inline const TCHAR* StatusLabel(State S)
{
    switch (S)
    {
    case State::Good:return TEXT("FIT");
    case State::Limited:return TEXT("LIMIT");
    case State::Block:return TEXT("BLOCK");
    case State::Near:return TEXT("NEAR");
    default:return TEXT("FREE");
    }
}
struct FStation
{
    Composer C;
    Knife SwitchMotion;
    Flex::Point Probe{}; // review sample of a real free cable node
    Fittings::FPlateView Water;
    bool WaterMode=false;
    Rigging::FTackleView Tackle;
    bool TackleMode=false;
    USceneComponent* Root=nullptr;
    UMaterialInterface* Finish=nullptr;
    struct FModel
    {
        UProceduralMeshComponent* Solid=nullptr;
        UProceduralMeshComponent* Housing=nullptr;
        UPointLightComponent* Glow=nullptr;
        UStaticMeshComponent* Bulb=nullptr;
        UMaterialInstanceDynamic* Glass=nullptr;
        Part Shape{};
        Slide Filament,Blade;
        void Clear()
        {
            if (Solid) Solid->DestroyComponent();
            if (Housing) Housing->DestroyComponent();
            if (Glow) Glow->DestroyComponent();
            if (Bulb) Bulb->DestroyComponent();
            *this=FModel{};
        }
    };
    FModel Bodies[MaxParts+1];
    FLoopArt Paths[MaxRoutes+1];
    TWeakObjectPtr<UProceduralMeshComponent> Leads[MaxWires+1];
    struct FCord
    {
        FStrandMesh Span;
        FVector A{},B{};
        Vec Start{},End{};
        double Length=0.;
        std::uint32_t Id=0;
        bool Positive=false;
        void Pluck()
        {
            // Pull across the cable in the board plane and out toward
            // the hand. Vertical leads can move sideways as well.
            const auto Side=(FVector::ForwardVector^(B-A)).GetSafeNormal();
            Span.Kick(Side*180.-FVector::ForwardVector*90.);
        }
    };
    FCord Cords[MaxWires+1];
    bool Cooling=false;
    bool Awake() const
    {
        if (Cooling || SwitchMotion.Pending) return true;
        for (const auto& Path:Paths) if (Path.Awake()) return true;
        for (const auto& Cord:Cords) if (Cord.Span.Awake()) return true;
        return false;
    }
    std::uint32_t Shown=0,MovingId=0;
    std::vector<uint8> Stored;
    static constexpr uint32 OwnerId=0x49474633,SiteId=0x42454433;
    bool Follow=false,Dirty=false,SaveAfterStep=false;
    int Frame=0;
    bool Failed=false,Automated=false,Restart=false;
    double Look=0.;
    double TackleLook=-.32;
    void View(APlayerController& PC)
    {
        auto* Cam=Cast<ACameraActor>(PC.GetViewTarget());
        if (!Cam) return;
        const FVector Eye(-590.*FMath::Cos(Look),-590.*FMath::Sin(Look),185.);
        const auto Forward=(FVector(0.,0.,140.)-Eye).Rotation()+FRotator(0.,9.7,0.);
        Cam->SetActorLocationAndRotation(Eye,Forward);
    }
    bool Open(APlayerController& PC)
    {
        if (PC.GetNetMode()!=NM_Standalone || !PC.IsLocalController() || !PC.HasAuthority()) return false;
        FString Dir;
        if (!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir) || Dir.IsEmpty() || FPaths::IsRelative(Dir)) return false;
        FPaths::NormalizeDirectoryName(Dir);
        const FString Leaf=FPaths::GetCleanFilename(Dir);
        if (Leaf.Len()!=27 || !Leaf.StartsWith(TEXT("IGE03-Forge-")) || Leaf[20]!='-' ||
            !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir)) return false;
        for (int I=12;I<27;++I) if (I!=20 && !FChar::IsDigit(Leaf[I])) return false;
        Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
        if (!Finish) return false;
        auto* Stand=PC.GetWorld()->SpawnActor<AActor>();
        if (!Stand) return false;
        Root=NewObject<USceneComponent>(Stand);
        Stand->SetRootComponent(Root);
        Root->RegisterComponent();
        namespace Art=Millwright;
        Art::FJoinery Board;
        // Dressing rails sit behind the common bearing plane x = 40 cm.
        for (int K=0;K<20;++K)
        {
            const double Y=-237.5+K*25.;
            Board.Rail({43.,Y,0.},{43.,Y,280.},6.,24.86,Art::Grain(FLinearColor(.026f,.063f,.064f,.74f),K));
            for (double Z : {6.,274.}) Board.Rim({39.,Y,Z},.1,1.3,1.7,Art::Bronze,8);
        }
        for (double Side : {-1.,1.})
        {
            Board.Rail({40.,253.*Side,0.},{40.,253.*Side,280.},13.,12.,Art::Heart);
            Board.Rail({11.,235.*Side,0.},{40.,235.*Side,28.},14.,9.,Art::Oak);
        }
        for (double Z : {-3.,283.})
        {
            Board.Rail({40.,-261.,Z},{40.,261.,Z},13.,10.,Art::Oak);
            Board.Rail({33.,-261.,Z},{33.,261.,Z},1.,2.,Art::Bronze);
        }
        for(int I=-24;I<=24;++I)
            Board.Rail({39.,10.*I,1.},{39.,10.*I,I%5==0 ? 9. : 5.},1.,.55,Art::Cream);
        Board.FinishOn(Root,Finish);
        Automated=FParse::Param(FCommandLine::Get(),TEXT("ForgeReview")) &&
            FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
            FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
        Restart=Automated && FParse::Param(FCommandLine::Get(),TEXT("ForgeRestart"));
        PC.SetShowMouseCursor(!Automated);
        if (!Automated) PC.SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
        View(PC);
        return true;
    }
    void PartView(FModel& Model,const Part& P,bool Ghost,double Watts,bool Show=true,double Seconds=0.)
    {
        const auto& Old=Model.Shape;
        if (!Model.Solid || Old.Type!=P.Type || Old.Teeth.Count!=P.Teeth.Count ||
            Old.Radius!=P.Radius || Old.Length!=P.Length || Old.Id!=P.Id)
        {
            Model.Clear();
            auto Mount=[&](Millwright::FJoinery& Geometry)
            {
                if (Ghost)
                    for (auto& Color:Geometry.Colors)
                    {
                        Color.R=.14f+.44f*Color.R;
                        Color.G=.39f+.40f*Color.G;
                        Color.B=.43f+.35f*Color.B;
                    }
                return Geometry.FinishOn(Root,Finish);
            };
            Millwright::FJoinery Body;
            if (P.PlateDevice())
            {
                DrawDevice(Body,P);
                DrawPosts(Body);
                if (P.Type==Kind::Switch)
                {
                    Millwright::FJoinery Lever;
                    DrawKnife(Lever);
                    Model.Housing=Mount(Lever);
                    Model.Blade.At=double(P.Closed);
                }
            }
            else DrawPart(Body,P);
            Model.Solid=Mount(Body);
            Model.Shape=P;
            if (P.Type==Kind::Generator)
            {
                Millwright::FJoinery Bracket;
                DrawPosts(Bracket);
                DrawPilotBridge(Bracket);
                Model.Housing=Mount(Bracket);
            }
            if (P.Type==Kind::Generator || P.Type==Kind::Lamp)
            {
                auto* Lamp=NewObject<UStaticMeshComponent>(Root->GetOwner());
                Lamp->SetupAttachment(Root);
                Lamp->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
                Lamp->SetRelativeScale3D(FVector(P.Type==Kind::Lamp ? .11 : .054));
                Lamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Lamp->SetCanEverAffectNavigation(false);
                Lamp->RegisterComponent();
                Model.Bulb=Lamp;
            }
            if (Model.Bulb && !Ghost)
            {
                Model.Glass=Model.Bulb->CreateDynamicMaterialInstance(0,LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial")));
                auto* Light=NewObject<UPointLightComponent>(Root->GetOwner());
                Light->SetupAttachment(Root);
                Light->SetAttenuationRadius(95.f);
                Light->SetCastShadows(false);
                Light->SetLightColor(FLinearColor(1.f,.51f,.16f));
                Light->SetVisibility(false);
                Light->RegisterComponent();
                Model.Glow=Light;
            }
        }
        // Part::Post() uses the housing frame. Spin rotates only the rotor.
        const FVector Centre=World(P.Pos);
        const FQuat Fixed=HousingRotation(P);
        Model.Solid->SetRelativeLocationAndRotation(Centre,
            P.PlateDevice() ? Fixed : Fixed*FQuat(FVector::ForwardVector,P.Spin));
        Model.Solid->SetVisibility(Show);
        if (Model.Housing)
        {
            if (P.Type==Kind::Switch)
            {
                if (!Ghost && SwitchMotion.Id==P.Id && SwitchMotion.Revision==C.Revision)
                    Model.Blade=SwitchMotion.Blade;
                else Model.Blade.To(double(P.Closed),23.,Seconds);
                Cooling|=Model.Blade.Moving(double(P.Closed));
                Model.Housing->SetRelativeLocationAndRotation(Centre+Fixed.RotateVector(KnifePivot),
                    Fixed*FQuat(FVector::RightVector,(2.*Model.Blade.At-1.)*KnifeAngle));
            }
            else Model.Housing->SetRelativeLocationAndRotation(Centre,Fixed);
            Model.Housing->SetVisibility(Show);
        }
        if (Model.Bulb)
        {
            const FVector Lamp=Centre+Fixed.RotateVector(P.Type==Kind::Lamp ? FVector(-4.,0.,0.) : PilotCentre);
            Model.Bulb->SetRelativeLocation(Lamp);
            Model.Bulb->SetVisibility(Show);
            if (!Model.Glow) return;
            Model.Filament.To(Watts,35.,Seconds);
            Cooling|=Model.Filament.Moving(Watts);
            Watts=Model.Filament.At;
            Model.Glow->SetRelativeLocation(Lamp);
            Model.Glow->SetIntensity(float(Watts*28.));
            const float Bright=float(Watts*60.);
            if (Model.Glass) Model.Glass->SetVectorParameterValue(TEXT("Color"),FLinearColor(Bright,.53f*Bright,.15f*Bright));
            Model.Glow->SetVisibility(Show && Watts>0.);
        }
    }
    void LeadView(int Slot,const Wire* W)
    {
        auto& Mesh=Leads[Slot];
        auto& Cord=Cords[Slot];
        auto Clear=[&]()
        {
            if (auto* Previous=Mesh.Get()) Previous->DestroyComponent();
            Mesh.Reset();
            Cord.Span.Clear();
            Cord.Id=0;
        };
        if (!W) {Clear();return;}
        const auto& L=C.Built;
        const int A=L.Index(W->A),B=L.Index(W->B);
        if (A<0 || B<0) {Clear();return;}
        const auto& Start=L.Parts[A];
        const auto& End=L.Parts[B];
        WireDetail::Lead Route;
        if (!Route.Set(Start,End,*W)) {Clear();return;}
        // Colour identifies the generator post (or starting post away
        // from a generator). Only actual lamp power drives illumination.
        const bool Positive=End.Type==Kind::Generator && Start.Type!=Kind::Generator ? !W->To : !W->From;
        if (Slot<MaxWires && Mesh.IsValid() && Cord.Id==W->Id && Cord.Positive==Positive &&
            World(Cord.Start)==World(Route.P[1]) && World(Cord.End)==World(Route.P[4])) return;
        Clear();
        Millwright::FJoinery Jacket;
        if (Slot==MaxWires) DrawLead(Jacket,Route.P[1],Route.P[4],true,Positive);
        else
        {
            Cord.Id=W->Id; Cord.Positive=Positive;
            Cord.Start=Route.P[1]; Cord.End=Route.P[4];
            double Slack=0.;
            DrawLead(Jacket,Cord.Start,Cord.End,false,Positive,&Cord.A,&Cord.B,&Slack);
            const double Direct=(Cord.A-Cord.B).Size();
            if (Direct>.001)
            {
                Cord.Length=Direct+Slack;
                const auto Ends=World(Cord.Start)-World(Cord.End);
                Cord.Span.Build(Root,Finish,FMath::Min(WireDetail::Radius,.14*std::hypot(Ends.Y,Ends.Z)),
                    Positive ? WiringArt::LiveRed : WiringArt::ReturnBlue);
                Cord.Span.Body.PlaneNormal={-1.,0.,0.};
                Cord.Span.Body.PlaneOffset=-WireDetail::Plane-3.;
                Cord.Span.Update(Cord.A,Cord.B,Cord.Length,0.);
                Cord.Span.Kick({-42.,0.,-13.});
            }
        }
        if (!Jacket.Points.IsEmpty()) Mesh=Jacket.FinishOn(Root,Finish);
    }
    void Present(double Seconds,double ShaftSeconds)
    {
        Cooling=false;
        const auto& L=C.Built;
        const bool Changed=Shown!=C.GeometryRevision;
        const auto Held=C.Holding ? C.Ghost.Id : 0u;
        for(int I=0;I<L.Count;++I)
        {
            auto& Model=Bodies[I];
            const auto& P=L.Parts[I];
            const double Share=C.Network.Generator>0. ? C.Network.Lamps[I]/C.Network.Generator : 0.;
            PartView(Model,P,false,C.Power.OutputW*Share,Held!=P.Id,Seconds);
        }
        if (Changed)
        {
            for(int I=L.Count;I<MaxParts;++I) Bodies[I].Clear();
            for(int I=0;I<MaxWires;++I) LeadView(I,I<L.Wires ? &L.Cables[I] : nullptr);
            for(int R=0;R<MaxRoutes;++R)
            {
                Paths[R].Clear();
                if (R>=L.Routes || !C.Network.Tracks[R].Valid) continue;
                const int Driver=L.Index(L.Paths[R].Wheel[0]);
                if (Driver<0 || Driver>=L.Count) continue;
                const auto& P=L.Parts[Driver];
                Paths[R].Build(Root,Finish,C.Network.Tracks[R],P.Pos.X,P.Type==Kind::Sprocket);
            }
            Shown=C.GeometryRevision;
        }
        if (Changed || Held!=MovingId)
        {
            for (int I=0;I<L.Wires;++I)
            {
                const bool Show=Held!=L.Cables[I].A && Held!=L.Cables[I].B;
                if (auto* Mesh=Leads[I].Get()) Mesh->SetVisibility(Show);
                if (auto* Mesh=Cords[I].Span.Mesh) Mesh->SetVisibility(Show);
            }
            MovingId=Held;
        }
        for (int I=0;I<L.Wires;++I)
        {
            auto& Cord=Cords[I];
            if (Cord.Span.Awake()) Cord.Span.Update(Cord.A,Cord.B,Cord.Length,Seconds);
        }
        for(int R=0;R<L.Routes;++R)
            if (C.Network.Tracks[R].Valid)
            {
                const int Driver=L.Index(L.Paths[R].Wheel[0]);
                if (Driver>=0 && Driver<L.Count)
                    Paths[R].Update(C.Network.Tracks[R],L.Parts[Driver].Spin,ShaftSeconds,C.Power.PullN[R]);
            }
        if (Paths[MaxRoutes].Awake() && C.Preview.Valid && C.Draft.Count>=2)
        {
            const int Driver=L.Index(C.Draft.Wheel[0]);
            if (Driver>=0) Paths[MaxRoutes].Update(C.Preview,L.Parts[Driver].Spin,Seconds);
        }
        if (C.Holding) PartView(Bodies[MaxParts],C.Ghost,true,0.);
        else Bodies[MaxParts].Clear();
    }
    void PreviewPath()
    {
        const bool Ready=!C.Holding && C.Lead.A && C.CanLand && C.WireRevision==C.Revision &&
            C.Lead.B==C.Focus() && C.Lead.To==C.Pin;
        LeadView(MaxWires,Ready ? &C.Lead : nullptr);
        auto& Model=Paths[MaxRoutes];
        Model.Clear();
        if (C.Draft.Count>=2 && C.Preview.Valid)
        {
            const int Driver=C.Built.Index(C.Draft.Wheel[0]);
            if (Driver<0 || Driver>=C.Built.Count) return;
            const auto& P=C.Built.Parts[Driver];
            Model.Build(Root,Finish,C.Preview,P.Pos.X,P.Type==Kind::Sprocket);
            Model.Update(C.Preview,P.Spin);
        }
    }
    bool Record(bool Saving);
    bool Key(APlayerController& PC,const FInputKeyEventArgs& Event);
    void Tick(APlayerController& PC,float Seconds);
    void Review(APlayerController& PC);
    void Draw(AHUD& Panel,UCanvas& Canvas) const;
};
}
#endif
