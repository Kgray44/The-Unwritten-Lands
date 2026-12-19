#pragma once
#include "FieldRig.h"
#include "FieldFeet.h"
#include "ForgeWiringArt.h"
#include "Components/BoxComponent.h"

namespace Ingenuity::Forge::Field
{
inline FVector UEPoint(Vec P) {return {P.X,P.Y,P.Z};}
inline Vec LocalPoint(FVector P) {return {P.X,P.Y,P.Z};}

struct Footing
{
    TWeakObjectPtr<UProceduralMeshComponent> Timber;
    TWeakObjectPtr<UBoxComponent> Case;
    void Clear()
    {
        if (Timber.IsValid()) Timber->DestroyComponent();
        if (Case.IsValid()) Case->DestroyComponent();
        Timber.Reset();
        Case.Reset();
    }
    bool Create(AActor& Actor,UMaterialInterface* Finish,const Stand& F,const double* Drops)
    {
        Millwright::FJoinery Frame;
        FieldFeet(Frame,F.Type,Drops);
        auto* Mesh=Frame.FinishOn(Actor.GetRootComponent(),Finish);
        Timber=Mesh;
        if (!IsValid(Mesh) || !Mesh->IsRegistered()) {Clear();return false;}
        Mesh->SetRelativeLocation(UEPoint(F.Sole));
        const auto H=UEPoint(Half(F.Type));
        auto* Block=NewObject<UBoxComponent>(&Actor);
        Case=Block;
        Block->SetupAttachment(Actor.GetRootComponent());
        Block->InitBoxExtent(H);
        Block->SetRelativeLocation(UEPoint(F.Sole)+FVector(0.,0.,H.Z));
        Block->SetCanEverAffectNavigation(false);
        Block->SetGenerateOverlapEvents(false);
        Block->CanCharacterStepUpOn=ECB_No;
        Block->SetCollisionObjectType(ECC_WorldDynamic);
        Block->SetCollisionResponseToAllChannels(ECR_Ignore);
        Block->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Block->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
        Block->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Block->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Block->RegisterComponent();
        if (!Block->IsRegistered()) {Clear();return false;}
        return true;
    }
};

// Preview uses the same turned metal, posts and oak geometry as the installed
// stand. All preview sections are unlit by the circuit and non-colliding.
struct Ghost
{
    TWeakObjectPtr<UProceduralMeshComponent> Body,Leads;
    Millwright::FJoinery Guide;
    FVector Cached=FVector::ZeroVector;
    double CachedSpin=0.;
    int Vertices=0;
    void ClearLeads()
    {
        if (Leads.IsValid()) Leads->DestroyComponent();
        Leads.Reset(); Vertices=0;
    }
    // Show the proposed cut lengths without disturbing the currently
    // connected installation or advancing a second cable simulation.
    void ShowLeads(AActor& Actor,UMaterialInterface* Finish,const Plan& Proposed)
    {
        const auto& L=Proposed.Next;
        const auto& Stand=Proposed.Fixture;
        const auto Target=UEPoint(Stand.Sole);
        if (Leads.IsValid() && Target.Equals(Cached,.005) && Spin==CachedSpin) return;
        Cached=Target;
        CachedSpin=Spin;
        Guide.Points.Reset(); Guide.Faces.Reset(); Guide.Colors.Reset(); Guide.Normals.Reset();
        for (int I=0;I<L.Wires;++I)
        {
            const auto& W=L.Cables[I];
            if (!Stand.Owns(W.A) && !Stand.Owns(W.B)) continue;
            WireDetail::Lead Route;
            if (Route.Set(L.Parts[L.Index(W.A)],L.Parts[L.Index(W.B)],W))
                DrawHarnessLead(Guide,Route,true,false);
        }
        if (Guide.Points.IsEmpty()) {ClearLeads();return;}
        if (Leads.IsValid() && Guide.Points.Num()==Vertices)
            Leads->UpdateMeshSection(0,Guide.Points,Guide.Normals,{},{},{});
        else
        {
            ClearLeads();
            Vertices=Guide.Points.Num();
            Leads=Guide.FinishOn(Actor.GetRootComponent(),Finish);
            if (Leads.IsValid()) Leads->SetCastShadow(false);
        }
    }
    Kind Type{};
    bool Allowed=false;
    double Spin=0.;
    double Legs[4]{};
    void Clear()
    {
        if (Body.IsValid()) Body->DestroyComponent();
        Body.Reset();
        ClearLeads();
    }
    void Show(AActor& Actor,UMaterialInterface* Finish,const FTransform& Pose,
              Kind K,const double* Drops,double Angle,bool Valid)
    {
        bool Reuse=Body.IsValid() && Type==K && Allowed==Valid && Spin==Angle;
        for (int I=0;I<4;++I) Reuse=Reuse && FMath::Abs(Legs[I]-Drops[I])<.5;
        if (!Reuse)
        {
            Clear();
            Type=K; Allowed=Valid; Spin=Angle;
            for (int I=0;I<4;++I) Legs[I]=Drops[I];
            Millwright::FJoinery G;
            FieldFeet(G,K,Legs);
            auto Add=[&](Kind T)
            {
                const int Start=G.Points.Num();
                auto P=Make(T,T==Kind::Pulley && K==Kind::Generator ? 40 : 20);
                if (T==Kind::Flywheel) P.Pos.X=17.;
                if (P.PlateDevice())
                {
                    P.Pos.X=0.;
                    DrawDevice(G,P);
                    DrawPosts(G);
                }
                else
                {
                    DrawPart(G,P);
                    if (T==Kind::Generator) {DrawPosts(G);DrawPilotBridge(G);}
                }
                const FQuat Turn(FVector::ForwardVector,P.PlateDevice() ? Angle : 0.);
                for (int I=Start;I<G.Points.Num();++I)
                {
                    G.Points[I]=Turn.RotateVector(G.Points[I])+FVector(P.Pos.X,0.,102.);
                    G.Normals[I]=Turn.RotateVector(G.Normals[I]);
                }
            };
            if (Rotor(K)) {Add(Kind::Shaft);Add(Kind::Bearing);Add(Kind::Pulley);}
            if (K==Kind::Crank) Add(Kind::Flywheel);
            Add(K);
            for (auto& C:G.Colors) C=C*.38f+(Valid ? WiringArt::Guide : Millwright::Vermilion)*.62f;
            Body=G.FinishOn(Actor.GetRootComponent(),Finish);
            if (Body.IsValid()) Body->SetCastShadow(false);
        }
        if (Body.IsValid()) Body->SetWorldTransform(Pose);
    }
};
}
