#pragma once

#include "Spatial.h"
#include "ForgeLoopArt.h"
#include "ForgeWiringArt.h"
#include "StrandMesh.h"
#include "WireContact.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/UObjectGlobals.h"

namespace Ingenuity::Forge
{
// Game-thread presentation for one fixed jig. The host owns the root,
// material and lifetime. All positions stay in the jig's local cm frame.
// Rebind after replacing a station or restoring its revision counters.
struct FWorkshopArt
{
    FWorkshopArt()=default;
    FWorkshopArt(const FWorkshopArt&)=delete;
    FWorkshopArt& operator=(const FWorkshopArt&)=delete;

    bool Build(AActor& Bench,UMaterialInterface* Finish)
    {
        Clear();
        auto* Parent=Bench.GetRootComponent();
        if (!IsValid(Parent) || !Parent->IsRegistered() || Parent->GetOwner()!=&Bench ||
            !IsValid(Finish)) return false;
        Root=Parent;
        Coating=Finish;
        return true;
    }

    void Clear()
    {
        for (auto& Piece:Bodies) Piece.Clear();
        for (auto& Cord:Cords) Cord.Clear();
        for (auto& Belt:Loops) Belt.Clear();
        ClearDraft();
        Shown=MovingId=0;
        Cooling=false;
        Root.Reset();
        Coating.Reset();
    }

    // Present on edits, input/air changes and while the shaft or any
    // visual tail is moving. This object owns no independent clock.
    bool Awake() const
    {
        if (!Root.IsValid() || !Coating.IsValid()) return false;
        if (Cooling) return true;
        for (const auto& Belt:Loops) if (Belt.Awake()) return true;
        for (const auto& Cord:Cords) if (Cord.Exposed && Cord.Span.Awake()) return true;
        return false;
    }

    void Present(const Composer& C,const Knife& SwitchMotion,const Spatial::Proposal* Preview,
                 double Seconds,double ShaftSeconds,Flex::Point Air)
    {
        auto* Parent=Root.Get();
        if (!Parent || !Parent->IsRegistered() || !Coating.IsValid()) return;
        const auto& L=C.Built;
        if (L.Count<0 || L.Count>MaxParts || L.Routes<0 || L.Routes>MaxRoutes ||
            L.Wires<0 || L.Wires>MaxWires || !C.GeometryRevision ||
            !(Seconds>=0. && Seconds<=3600.) || !(ShaftSeconds>=0. && ShaftSeconds<=3600.)) return;
        const bool Changed=Shown!=C.GeometryRevision;
        const auto* Ghost=ValidGhost(L,Preview);
        const bool Accepted=Preview && Preview->State.Status==Spatial::Result::Preview;
        const auto Held=Accepted && Ghost ? Ghost->Id : 0u;
        Cooling=SwitchMotion.Pending;
        for (int I=0;I<L.Count;++I)
        {
            const auto& P=L.Parts[I];
            // Divide only the last work actually paid for by the machine.
            // An unplugged generator can light its own pilot. A socketed
            // generator cannot use that same power for a second light.
            const double Share=C.Network.Valid && C.Network.Generator>0. ?
                C.Network.Lamps[I]/C.Network.Generator : 0.;
            PartView(Bodies[I],P,0,Held!=P.Id,C,SwitchMotion,Seconds,C.Power.OutputW*Share);
        }
        if (Ghost) PartView(Bodies[MaxParts],*Ghost,Accepted ? 1 : -1,true,C,SwitchMotion,Seconds,0.);
        else if (Bodies[MaxParts].Solid.IsValid()) Bodies[MaxParts].Clear();
        if (Changed)
        {
            for (int I=L.Count;I<MaxParts;++I) Bodies[I].Clear();
            for (int I=0;I<MaxRoutes;++I)
            {
                auto& Belt=Loops[I];
                Belt.Clear();
                if (I>=L.Routes || !C.Network.Tracks[I].Valid) continue;
                const auto& Route=L.Paths[I];
                const int Driver=L.Index(Route.Wheel[0]);
                if (Driver<0) continue;
                const auto& Wheel=L.Parts[Driver];
                const bool Chain=Wheel.Type==Kind::Sprocket;
                Belt.Build(Parent,Coating.Get(),C.Network.Tracks[I],Wheel.Pos.X,Chain,
                    LoopSolids::From(L,Route,Wheel.Pos.X,Chain));
            }
            Shown=C.GeometryRevision;
        }
        if (Changed || Held!=MovingId)
        {
            for (int I=0;I<MaxWires;++I)
                if (I<L.Wires) LeadView(L,I,Held);
                else Cords[I].Clear();
            for (int I=0;I<L.Routes;++I)
            {
                const auto& Wheels=L.Paths[I].Wheel;
                const bool Show=!Held || std::find(Wheels.begin(),Wheels.end(),Held)==Wheels.end();
                if (auto* Mesh=Loops[I].BandMesh()) Mesh->SetVisibility(Show);
                if (auto* Mesh=Loops[I].MovingMesh()) Mesh->SetVisibility(Show);
            }
            MovingId=Held;
        }
        bool Redraw[MaxWires]{};
        for (int I=0;I<L.Wires;++I)
        {
            auto& Cord=Cords[I];
            if (!Cord.Exposed) continue;
            Cord.Trace.Begin(Cord.Span.Body);
            Redraw[I]=Cord.Span.Simulate(Cord.A,Cord.B,Cord.Length,Seconds,Air);
        }
        Jacket::Resolve(Cords,L.Wires,Redraw,Seconds);
        for (int I=0;I<L.Wires;++I) if (Redraw[I]) Cords[I].Span.Publish();
        for (int I=0;I<L.Routes;++I)
        {
            const auto& T=C.Network.Tracks[I];
            const int Driver=L.Index(L.Paths[I].Wheel[0]);
            if (T.Valid && Driver>=0)
                Loops[I].Update(T,L.Parts[Driver].Spin,C.Power.Turning ? ShaftSeconds : Seconds,
                                C.Power.PullN[I],Air);
        }
        DrawDraft(L,Preview,Ghost,Changed);
    }

private:
    using FMesh=TWeakObjectPtr<UProceduralMeshComponent>;
    static void Drop(FMesh& Mesh)
    {
        if (auto* PartMesh=Mesh.Get()) PartMesh->DestroyComponent();
        Mesh.Reset();
    }
    struct FModel
    {
        FMesh Solid,Housing,Bulb;
        TWeakObjectPtr<UPointLightComponent> Glow;
        TWeakObjectPtr<UMaterialInstanceDynamic> Glass;
        Part Shape{};
        Slide Filament,Blade;
        double Brightness=-1.;
        int Tint=0;
        void Clear()
        {
            if (auto* Light=Glow.Get()) Light->DestroyComponent();
            Drop(Bulb); Drop(Housing); Drop(Solid);
            *this=FModel{};
        }
    };
    struct FCord
    {
        FMesh Ends;
        FStrandMesh Span;
        Jacket::Sweep<12> Trace;
        FVector A{},B{};
        Vec Start{},End{};
        double Length=0.,Gauge=0.;
        std::uint32_t Id=0;
        bool Positive=false,Exposed=false;
        void Clear()
        {
            Drop(Ends);
            Span.Clear();
            Trace={};
            Id=0; Gauge=0.; Exposed=false;
        }
    };
    TWeakObjectPtr<USceneComponent> Root;
    TWeakObjectPtr<UMaterialInterface> Coating;
    FModel Bodies[MaxParts+1];
    FCord Cords[MaxWires];
    FLoopArt Loops[MaxRoutes],DraftLoop;
    FMesh DraftLead;
    Spatial::Token DraftKey{};
    std::uint32_t Shown=0,MovingId=0;
    bool Cooling=false;

    static FVector Local(Vec V) {return {V.X,V.Y,V.Z};}
    static const Part* ValidGhost(const Layout& L,const Spatial::Proposal* Preview)
    {
        if (!Preview || !Preview->Ghost) return nullptr;
        auto Test=*Preview->Ghost;
        if (!Test.Id) Test.Id=L.Next;
        // Rejected previews may carry raw stock far outside the station.
        // Keep in-bounds interference visible, never draw a malformed part.
        return Test.Fits() ? &*Preview->Ghost : nullptr;
    }
    UProceduralMeshComponent* Mount(Millwright::FJoinery& Geometry,int Tint=0)
    {
        if (Tint)
        {
            const auto Dye=Tint>0 ? WiringArt::Guide : Millwright::Vermilion;
            for (auto& Color:Geometry.Colors) Color=Color*.28f+Dye*.72f;
        }
        return Geometry.FinishOn(Root.Get(),Coating.Get());
    }

    void MakeGlobe(FModel& Model,double Radius)
    {
        // Revolved glass remains present in a cook without the engine
        // emissive shader. The real point light is independent of that shader.
        Millwright::FJoinery Globe;
        ForgeArt::FPattern Turn{Globe,Radius};
        constexpr int Rings=14;
        // Close both poles with flat facets to avoid coincident quads.
        Turn.Pin(FVector::ZeroVector,Radius*FMath::Sin(UE_DOUBLE_PI/Rings),
            2.*Radius*FMath::Cos(UE_DOUBLE_PI/Rings),Millwright::Cream,24);
        for (int I=1;I<Rings-1;++I)
        {
            const double A=UE_DOUBLE_PI*I/Rings,B=UE_DOUBLE_PI*(I+1)/Rings;
            Turn.Skin(-Radius*FMath::Cos(A),Radius*FMath::Sin(A),
                      -Radius*FMath::Cos(B),Radius*FMath::Sin(B),Millwright::Cream,24);
        }
        auto* Orb=Mount(Globe,Model.Tint);
        Model.Bulb=Orb;
        if (Model.Tint || !Orb) return;
        Orb->SetCastShadow(false);
        if (auto* GlowMaterial=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"),nullptr,LOAD_NoWarn))
            Model.Glass=Orb->CreateDynamicMaterialInstance(0,GlowMaterial);
        auto* Light=NewObject<UPointLightComponent>(Root->GetOwner());
        Light->SetupAttachment(Orb);
        // If the glow material was stripped, light the visible side of
        // the opaque glass instead of placing the emitter inside it.
        if (!Model.Glass.IsValid()) Light->SetRelativeLocation(FVector(-1.6*Radius,0.,0.));
        Light->SetAttenuationRadius(95.f);
        Light->SetCastShadows(false);
        Light->SetLightColor(FLinearColor(1.f,.51f,.16f));
        Light->SetVisibility(false);
        Light->SetIntensity(0.f);
        Light->RegisterComponent();
        Model.Glow=Light;
    }

    void PartView(FModel& Model,const Part& P,int Tint,bool Show,const Composer& C,
                  const Knife& SwitchMotion,double Seconds,double Watts)
    {
        const auto& Old=Model.Shape;
        const bool MakeBody=!Model.Solid.IsValid() || Model.Tint!=Tint || Old.Id!=P.Id ||
            Old.Type!=P.Type || Old.Teeth.Count!=P.Teeth.Count ||
            Old.Radius!=P.Radius || Old.Length!=P.Length;
        const bool Moved=MakeBody || Local(Old.Pos)!=Local(P.Pos) ||
            Old.Yaw!=P.Yaw || Old.Tilt!=P.Tilt;
        const bool Spun=Moved || Old.Spin!=P.Spin;
        if (MakeBody)
        {
            Model.Clear();
            Model.Tint=Tint;
            Millwright::FJoinery Body,Fixture;
            if (P.PlateDevice())
            {
                DrawDevice(Body,P);
                DrawPosts(Body);
                if (P.Type==Kind::Switch)
                {
                    DrawKnife(Fixture);
                    Model.Blade.At=double(P.Closed);
                }
            }
            else DrawPart(Body,P);
            if (P.Type==Kind::Generator)
            {
                DrawPosts(Fixture);
                DrawPilotBridge(Fixture);
            }
            Model.Solid=Mount(Body,Tint);
            if (!Fixture.Points.IsEmpty()) Model.Housing=Mount(Fixture,Tint);
            if (P.Type==Kind::Generator || P.Type==Kind::Lamp)
                MakeGlobe(Model,P.Type==Kind::Lamp ? 5.5 : 2.7);
        }
        Model.Shape=P;
        const auto Centre=Local(P.Pos);
        const auto Fixed=FQuat(FVector::UpVector,P.Yaw)*FQuat(FVector::RightVector,P.Tilt);
        if (auto* Solid=Model.Solid.Get())
        {
            if (Spun) Solid->SetRelativeLocationAndRotation(Centre,
                P.PlateDevice() ? Fixed : Fixed*FQuat(FVector::ForwardVector,P.Spin));
            if (Solid->IsVisible()!=Show) Solid->SetVisibility(Show);
        }
        if (auto* Housing=Model.Housing.Get())
        {
            if (P.Type==Kind::Switch)
            {
                const double Before=Model.Blade.At;
                if (!Tint && SwitchMotion.Id==P.Id && SwitchMotion.Revision==C.Revision)
                    Model.Blade=SwitchMotion.Blade;
                else Model.Blade.To(double(P.Closed),23.,Seconds);
                Cooling|=Model.Blade.Moving(double(P.Closed));
                if (Moved || Before!=Model.Blade.At)
                    Housing->SetRelativeLocationAndRotation(Centre+Fixed.RotateVector(KnifePivot),
                        Fixed*FQuat(FVector::RightVector,(2.*Model.Blade.At-1.)*KnifeAngle));
            }
            else if (Moved) Housing->SetRelativeLocationAndRotation(Centre,Fixed);
            if (Housing->IsVisible()!=Show) Housing->SetVisibility(Show);
        }
        if (auto* Orb=Model.Bulb.Get())
        {
            if (Moved) Orb->SetRelativeLocationAndRotation(Centre+Fixed.RotateVector(
                P.Type==Kind::Lamp ? FVector(-4.,0.,0.) : PilotCentre),Fixed);
            if (Orb->IsVisible()!=Show) Orb->SetVisibility(Show);
        }
        if (auto* Light=Model.Glow.Get())
        {
            Model.Filament.To(Watts,35.,Seconds);
            Cooling|=Model.Filament.Moving(Watts);
            const double Power=FMath::Max(0.,Model.Filament.At);
            if (Model.Brightness!=Power)
            {
                Model.Brightness=Power;
                Light->SetIntensity(float(Power*28.));
                const float Bright=float(Power*60.);
                if (auto* Glass=Model.Glass.Get())
                    Glass->SetVectorParameterValue(TEXT("Color"),FLinearColor(Bright,.53f*Bright,.15f*Bright));
            }
            if (Light->IsVisible()!=(Show && Power>0.)) Light->SetVisibility(Show && Power>0.);
        }
    }

    void LeadView(const Layout& L,int I,std::uint32_t Held)
    {
        auto& Cord=Cords[I];
        const auto& W=L.Cables[I];
        const int A=L.Index(W.A),B=L.Index(W.B);
        WireDetail::Lead Route;
        if (A<0 || B<0 || !Route.Set(L.Parts[A],L.Parts[B],W)) {Cord.Clear();return;}
        const bool Positive=L.Parts[B].Type==Kind::Generator && L.Parts[A].Type!=Kind::Generator ?
            !W.To : !W.From;
        if (W.Id!=Cord.Id || Positive!=Cord.Positive || Local(Cord.Start)!=Local(Route.P[1]) ||
            Local(Cord.End)!=Local(Route.P[4]))
        {
            Cord.Clear();
            Cord.Id=W.Id;
            Cord.Positive=Positive;
            Cord.Start=Route.P[1]; Cord.End=Route.P[4];
            Millwright::FJoinery Boots;
            double Slack=0.;
            DrawLead(Boots,Cord.Start,Cord.End,false,Positive,&Cord.A,&Cord.B,&Slack);
            if (!Boots.Points.IsEmpty()) Cord.Ends=Mount(Boots);
            const double Direct=(Cord.A-Cord.B).Size();
            if (Direct>.001)
            {
                Cord.Length=Direct+Slack;
                const auto Delta=Cord.End-Cord.Start;
                Cord.Gauge=FMath::Min(WireDetail::Radius,.14*std::hypot(Delta.Y,Delta.Z));
                Cord.Span.Build(Root.Get(),Coating.Get(),Cord.Gauge,
                    Positive ? WiringArt::LiveRed : WiringArt::ReturnBlue);
                Cord.Span.Body.PlaneNormal={0.,0.,1.};
                Cord.Span.Body.PlaneOffset=3.+Cord.Gauge;
            }
        }
        const bool Show=W.A!=Held && W.B!=Held;
        if (auto* Mesh=Cord.Ends.Get()) Mesh->SetVisibility(Show);
        Cord.Exposed=Show && Cord.Gauge>0. && Cord.Span.LiveMesh();
        if (auto* Mesh=Cord.Span.LiveMesh()) Mesh->SetVisibility(Show);
        if (Cord.Exposed)
        {
            const auto& U=Cord.A;
            const auto& V=Cord.B;
            auto Nearby=Jacket::Nearby(L,I,{U.X,U.Y,U.Z},{V.X,V.Y,V.Z},Cord.Length,Cord.Gauge,Held);
            // The front-plane bridge has only the fillet savings as slack.
            // Its reachable ellipse stays well within the jig depth. Check
            // the side and ceiling rails only when the bow can reach them.
            const double Bow=.5*std::sqrt(std::max(0.,Cord.Length*Cord.Length-(V-U).SizeSquared()))+Cord.Gauge;
            if (std::max(U.Z,V.Z)+Bow>277.)
                Nearby.AddBox({-29.,0.,297.-Cord.Gauge},{75.,260.,20.});
            for (double Side:{-1.,1.})
                if (std::max(Side*U.Y,Side*V.Y)+Bow>245.)
                    Nearby.AddBox({-29.,Side*(265.-Cord.Gauge),140.},{75.,20.,150.});
            Cord.Span.Body.SetContacts(Nearby);
        }
    }

    void ClearDraft()
    {
        Drop(DraftLead);
        DraftLoop.Clear();
        DraftKey={};
    }
    void DrawDraft(const Layout& L,const Spatial::Proposal* Preview,const Part* Ghost,bool Changed)
    {
        if (!Preview || Preview->State.Status!=Spatial::Result::Preview)
        {
            if (DraftKey.Sequence) ClearDraft();
            return;
        }
        if (!Changed && DraftKey==Preview->Key) return;
        ClearDraft();
        DraftKey=Preview->Key;
        Millwright::FJoinery Guide;
        if (Preview->Lead)
        {
            const auto& P=Preview->Lead->P;
            DrawLead(Guide,P[1],P[4],true,false);
        }
        if (Preview->Path)
        {
            const auto& T=*Preview->Path;
            DraftLoop.Build(Root.Get(),Coating.Get(),T,Preview->PlaneXcm,T.Links>0,{},1);
        }
        // Show attached conductors and a fitted loop at the moved part's
        // proposed pose. Neither the jig nor its live dynamics are edited.
        const int Slot=Ghost && Ghost->Id ? L.Index(Ghost->Id) : -1;
        if (Slot>=0)
        {
            auto Trial=L;
            Trial.Parts[Slot]=*Ghost;
            for (int I=0;I<L.Wires;++I)
            {
                const auto& W=L.Cables[I];
                if (W.A!=Ghost->Id && W.B!=Ghost->Id) continue;
                WireDetail::Lead Route;
                const int A=Trial.Index(W.A),B=Trial.Index(W.B);
                if (A>=0 && B>=0 && Route.Set(Trial.Parts[A],Trial.Parts[B],W))
                    DrawLead(Guide,Route.P[1],Route.P[4],true,false);
            }
            for (int I=0;I<L.Routes;++I)
            {
                const auto& Route=L.Paths[I];
                if (std::find(Route.Wheel.begin(),Route.Wheel.end(),Ghost->Id)==Route.Wheel.end()) continue;
                const auto T=Trial.EvaluatePath(Route);
                const int Driver=Trial.Index(Route.Wheel[0]);
                if (T.Valid && Driver>=0)
                {
                    const double Plane=Trial.Parts[Driver].Pos.X;
                    DraftLoop.Build(Root.Get(),Coating.Get(),T,Plane,T.Links>0,
                        LoopSolids::From(Trial,Route,Plane,T.Links>0),T.Engaged ? 1 : -1);
                }
                break;
            }
        }
        if (!Guide.Points.IsEmpty()) DraftLead=Mount(Guide);
    }
};
}
