#pragma once

#include "Spatial.h"
#include "ForgeLoopArt.h"
#include "ForgeWiringArt.h"
#include "WinchArt.h"
#include "StrandMesh.h"
#include "WireContact.h"
#include "WorkshopContinuity.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Radiance/Review.h"
#include "WorkshopVelocity.h"
#endif
#include "FieldCable.h"
#include "SceneContact.h"
#include "../Horizon.h"
#include "Components/CapsuleComponent.h"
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

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FWorkshopVelocity Motion;
    void SuspendVelocity()
    {
        if (!Motion.Camera.IsSet()) return;
        Motion.Camera.Reset();
        for (auto& Cord:Cords)
        {
            // A pause or lost trial shader can suspend the adapter without
            // a Present this frame. Invalidate only its previously bound tag.
            if (Cord.Velocity.History && Cord.Id && Observing())
                Radiance::Track(Cord.Span.LiveMesh(),0,48,FName(TEXT("Lead"),int32(Cord.Id)+1),true);
            Cord.Velocity.Stop(Cord.Span,Coating.Get());
        }
    }
#endif

    // Optional, once between Build and the first Present. The host polls
    // for new contacts at rest. This rig does not create an actor or tick.
    void SetField(ACharacter* Walker,AIsland* Island)
    {
        if (Shown || !Root.IsValid() || !IsValid(Walker) || !IsValid(Island) ||
            Root->GetWorld()!=Walker->GetWorld() || Walker->GetWorld()!=Island->GetWorld()) return;
        Field=MakeUnique<FFieldContext>();
        Field->Player=Walker;
        Field->Terrain=Island;
        for (int I=0;I<MaxWires;++I) Cords[I].FieldSlot=uint8(I);
    }

    void Clear()
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (!Field && Observing())
            for (const auto& Cord:Cords) if (Cord.Id) ForgetLead(Cord.Id);
        Motion.Camera.Reset();
        Motion.Finish.Reset();
#endif
        Continuity={};
        for (auto& Piece:Bodies) Piece.Clear();
        for (auto& Cord:Cords) Cord.Clear();
        for (auto& Belt:Loops) Belt.Clear();
        ClearDraft();
        Field.Reset();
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
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Motion.Camera.IsSet())
            for (const auto& Cord:Cords) if (Cord.Exposed && Cord.Velocity.NeedsFlush()) return true;
#endif
        for (const auto& Belt:Loops) if (Belt.Awake()) return true;
        for (const auto& Cord:Cords) if (Cord.Exposed && Cord.Span.Awake()) return true;
        return false;
    }

    bool ReadLead(const Composer& C,int Slot,Spatial::Polyline& PointsCm,double* SlackCm=nullptr,bool* Positive=nullptr) const
    {
        if (MovingId || Shown!=C.GeometryRevision || Slot<0 || Slot>=C.Built.Wires || Slot>=MaxWires)
            return false;
        const auto& Cord=Cords[Slot];
        if (!Cord.Exposed || Cord.Id!=C.Built.Cables[Slot].Id || !Cord.Ends.IsValid() ||
            !Cord.Span.LiveMesh() || !Cord.Span.LiveMesh()->IsVisible()) return false;
        PointsCm=Cord.Path;
        if (SlackCm) *SlackCm=Cord.SlackCm;
        if (Positive) *Positive=Cord.Positive;
        const auto& Nodes=Cord.Span.Body.Nodes;
        for (int I=0;I<=WireDetail::Lead::Links;++I)
        {
            const auto& P=Nodes[I];
            PointsCm[WireDetail::Lead::First-1+I]={P.X,P.Y,P.Z};
        }
        return true;
    }

    void Present(const Composer& C,const Knife& SwitchMotion,const Spatial::Proposal* Preview,
                 double Seconds,double ShaftSeconds,Flex::Point Air,[[maybe_unused]] Spatial::Serial Binding=0)
    {
        auto* Parent=Root.Get();
        if (!Parent || !Parent->IsRegistered() || !Coating.IsValid()) return;
        const auto& L=C.Built;
        if (L.Count<0 || L.Count>MaxParts || L.Routes<0 || L.Routes>MaxRoutes ||
            L.Wires<0 || L.Wires>MaxWires || !C.GeometryRevision ||
            !(Seconds>=0. && Seconds<=3600.) || !(ShaftSeconds>=0. && ShaftSeconds<=3600.)) return;
        const bool Changed=Shown!=C.GeometryRevision;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        static const bool OptIn=FParse::Param(FCommandLine::Get(),TEXT("RadianceContinuity"));
        const bool Review=!Field && Observing();
        const bool Trial=Field ? Binding!=0 : (!Review || OptIn);
#else
        constexpr bool Review=false;
        const bool Trial=!Field || Binding!=0;
#endif
        const bool Comparing=Trial || Review;
        const bool Rebound=Comparing && Continuity.Bind(Binding);
        const auto Previous=Shown;
        const auto* Ghost=ValidGhost(L,Preview);
        const bool Accepted=Preview && Preview->State.Status==Spatial::Result::Preview;
        const auto Held=Accepted && Ghost ? Ghost->Id : 0u;
        // Use the real installed mesh and its live strands for a valid
        // move. Only the display copy travels. The controller continues
        // to see the original assembly until it consumes the permit.
        const int MovedSlot=Held ? L.Index(Held) : -1;
        bool Retarget=Changed || Held!=MovingId;
        if (MovedSlot>=0)
        {
            const auto& Old=Bodies[MovedSlot].Shape;
            Retarget=Retarget || Local(Old.Pos)!=Local(Ghost->Pos) || Old.Spin!=Ghost->Spin ||
                Old.Yaw!=Ghost->Yaw || Old.Tilt!=Ghost->Tilt || Old.Length!=Ghost->Length ||
                Old.Radius!=Ghost->Radius;
        }
        Cooling=SwitchMotion.Pending;
        for (int I=0;I<L.Count;++I)
        {
            const auto& P=I==MovedSlot ? *Ghost : L.Parts[I];
            // Divide only the last work actually paid for by the machine.
            // An unplugged generator can light its own pilot. A socketed
            // generator cannot use that same power for a second light.
            const double Watts=C.Power.LightWatts(C.Network,I);
            PartView(Bodies[I],P,0,true,C,SwitchMotion,Seconds,Watts);
        }
        if (Ghost && MovedSlot<0) PartView(Bodies[MaxParts],*Ghost,Accepted ? 1 : -1,true,C,SwitchMotion,Seconds,0.);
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
        if (Retarget && (L.Wires || Changed))
        {
            auto Display=L;
            if (MovedSlot>=0) Display.Parts[MovedSlot]=*Ghost;
            const Jacket::Sleeves Ends(Display,!Field);
            if (Changed && Comparing)
            {
                // Resolve every survivor before LeadView can clear its old slot.
                // LeadView still rebuilds nearby contacts in current layout order.
                Continuity.Prepare(Cords,Display,Trial,Previous,C.GeometryRevision,Rebound || Held || MovingId,
                    [&](const FCord& Old,int Slot)
                    {
                        const auto& W=Display.Cables[Slot];
                        auto* Mesh=Old.Span.LiveMesh();
                        return Ends.Valid[Slot] && Old.Exposed && Old.Ends.IsValid() && Old.Ends->IsRegistered() &&
                            Mesh && Mesh->IsRegistered() && Mesh->IsVisible() && Mesh->IsMeshSectionVisible(0) &&
                            Old.Positive==SignalLead(Display.Parts[Display.Index(W.A)],Display.Parts[Display.Index(W.B)],W) &&
                            SameEnds(Old,Ends.Paths[Slot]);
                    },
                    [&](std::uint32_t Id) {if (Review) ForgetLead(Id);});
            }
            for (int I=0;I<MaxWires;++I)
                if (I<L.Wires) LeadView(Display,I,Ends,!Field && Changed && !Rebound && !Held && !MovingId &&
                    Previous && C.GeometryRevision-Previous==1);
                else Cords[I].Clear();
        }
        if (Changed || Held!=MovingId)
        {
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
            if (Field)
            {
                const auto& Line=Field->Lines[Cord.FieldSlot];
                Cord.Span.Body.GuideEnds(Line.Start,Line.End,Seconds);
            }
            Redraw[I]=Cord.Span.Simulate(Cord.A,Cord.B,Cord.Length,Seconds,Air,
                Copper::StockFor(L.Cables[I].Stock).WindAreaPerKg) || Cord.Resized;
            Cord.Resized=false;
        }
        if (Field && L.Wires) Field->Apply(*Parent,Cords,L.Wires,Redraw,Seconds);
        Jacket::Resolve(Cords,L.Wires,Redraw,Seconds);
        for (int I=0;I<L.Wires;++I)
        {
            auto& Cord=Cords[I];
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            const auto& W=L.Cables[I];
            const auto& Move=Continuity.Items[I];
            const bool Boundary=Rebound || (Retarget && !(Trial && Changed && Move.Retained));
            FWorkshopLead::FSubmission Submission;
            bool Published=false;
            if (!Field && Motion.Camera.IsSet() && Binding && !Held && Cord.Exposed && Cord.Id==W.Id)
            {
                // Defer the flush decision until after pair contacts. A final
                // motion and a zero-motion flush must never race in one frame.
                Published=Cord.Velocity.Publish(Cord.Span,Redraw[I],Coating.Get(),Motion.Finish.Get(),
                    {GFrameCounter,Binding,W.Id,0,Boundary || Motion.Cut},Submission);
            }
            else
            {
                if (Motion.Camera.IsSet()) Cord.Velocity.Stop(Cord.Span,Coating.Get());
                Published=Redraw[I] && Cord.Span.Publish();
            }
            if (Review)
            {
                const bool Installed=!Held && Cord.Exposed && Cord.Id==W.Id &&
                    (Published || !Redraw[I]);
                const bool Retained=Changed && Installed && Move.Retained;
                // Keep the original broad reset in the control. Never pair
                // a restored, moved, recut or previewed lead across a gap.
                const bool Reset=Boundary || (!Installed && Retarget);
                // Physical continuity is independent of the previous-shape
                // sample. A stale screen stamp must not masquerade as an edit.
                const bool TrackReset=Reset || Submission.Reset;
                Radiance::Track(Installed ? Cord.Span.LiveMesh() : nullptr,0,48,
                    FName(TEXT("Lead"),int32(W.Id)+1),TrackReset);
                if (Changed)
                    UE_LOG(LogTemp,Display,TEXT("MOTION_REBIND f=%llu id=%u fromSlot=%d toSlot=%d retained=%d"),
                        GFrameCounter,W.Id,Move.From,I,int32(Retained));
                if (Installed && (Retarget || Rebound || Published))
                    UE_LOG(LogTemp,Display,TEXT("MOTION_LEAD f=%llu id=%u from=%u.%d to=%u.%d reset=%d awake=%d trackReset=%d screenGap=%d"),
                        GFrameCounter,W.Id,W.A,int32(W.From),W.B,int32(W.To),int32(Reset),int32(Cord.Span.Awake()),
                        int32(TrackReset),int32(Submission.ScreenGap));
            }
#else
            if (Redraw[I]) Cord.Span.Publish();
#endif
            if (Comparing && Changed) Cord.Installed=L.Cables[I];
        }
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
        FMesh Solid,Housing,Bulb,FlowNeedle,Fall;
        TWeakObjectPtr<UPointLightComponent> Glow;
        TWeakObjectPtr<UMaterialInstanceDynamic> Glass;
        Part Shape{};
        bool HasLug=false;
        Slide Filament,Blade;
        double Brightness=-1.;
        int Tint=0;
        void Clear()
        {
            if (auto* Light=Glow.Get()) Light->DestroyComponent();
            Drop(Bulb); Drop(Housing); Drop(Solid); Drop(FlowNeedle); Drop(Fall);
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
        Spatial::Polyline Path{};
        double Length=0.,Gauge=0.,SlackCm=0.;
        std::uint32_t Id=0;
        bool Positive=false,Exposed=false,Resized=false;
        // The terrain/player contact record moves with this cord through
        // BenchContinuity swaps. Clear keeps the reservation. NewCord resets it.
        uint8 FieldSlot=0;
        Wire Installed{};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        FWorkshopLead Velocity;
#endif
        void Clear()
        {
            Installed={};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            Velocity={};
#endif
            Drop(Ends);
            Span.Clear();
            Trace={};
            Id=0; Gauge=0.; Exposed=false; Resized=false;
        }
    };
    struct FFieldContext
    {
        TWeakObjectPtr<ACharacter> Player;
        TWeakObjectPtr<AIsland> Terrain;
        FSceneContact Scene;
        Jacket::FieldCable Lines[MaxWires]{};
        Flex::WalkerShape Last{};
        int Cursor=0;

        static Flex::Point LocalPoint(FVector P) {return {P.X,P.Y,P.Z};}
        static Flex::WalkerShape Capsule(ACharacter& Walker,const FTransform& Frame)
        {
            const auto* Shape=Walker.GetCapsuleComponent();
            if (!IsValid(Shape) || !Shape->IsRegistered() || !Shape->IsQueryCollisionEnabled()) return {};
            const auto Centre=Frame.InverseTransformPosition(Shape->GetComponentLocation());
            const double R=Shape->GetScaledCapsuleRadius(),H=Shape->GetScaledCapsuleHalfHeight();
            const auto Axis=Frame.InverseTransformVectorNoScale(Shape->GetUpVector())*std::max(0.,H-R);
            return {LocalPoint(Centre-Axis),LocalPoint(Centre+Axis),R};
        }
        void Apply(USceneComponent& Parent,FCord* Harness,int Count,bool* Redraw,double Seconds)
        {
            AActor* Bench=Parent.GetOwner();
            auto* Walker=Player.Get();
            auto* Land=Terrain.Get();
            const FTransform Frame=Parent.GetComponentTransform();
            if (!IsValid(Bench) || !Walker || !Frame.IsValid() || Count<=0) return;
            const auto Now=Capsule(*Walker,Frame);
            auto Floor=[&](Flex::Point P,double& Z)
            {
                if (!Land || !Land->Ready) return false;
                const auto World=Frame.TransformPosition(FVector(P.X,P.Y,P.Z));
                const auto& IslandPose=Land->GetActorTransform();
                auto Sample=IslandPose.InverseTransformPosition(World);
                double Height=0.;
                if (!Land->FloorAt(World,Height)) return false;
                Sample.Z=Height;
                Z=Frame.InverseTransformPosition(IslandPose.TransformPosition(Sample)).Z;
                return true;
            };
            bool Active=false,Any=false;
            bool Touched[MaxWires]{};
            Flex::Point Low{},High{};
            for (int I=0;I<Count;++I)
            {
                auto& Cord=Harness[I];
                if (!Cord.Exposed) continue;
                auto& Line=Lines[Cord.FieldSlot];
                auto& Body=Cord.Span.Body;
                if (Line.Fresh) Cord.Trace.Begin(Body);
                Touched[I]=Line.Brush(Body,Cord.Trace.Old,Last,Now,Cord.Length,Cord.Gauge);
                Active|=Touched[I] || Redraw[I] || !Body.Sleeping;
                for (int J=0;J<=Line.N;++J)
                {
                    const Jacket::Bounds Sweep(Cord.Trace.Old[J],Body.Nodes[J],Cord.Gauge+.1);
                    Low=Any ? Jacket::Lower(Low,Sweep.Lo) : Sweep.Lo;
                    High=Any ? Jacket::Upper(High,Sweep.Hi) : Sweep.Hi;
                    Any=true;
                }
            }
            Last=Now;
            if (!Any) return;
            Scene.Begin(*Bench,*Walker,Frame,(Low+High)*.5,(High-Low)*.5,Seconds,!Active,true);
            // One broad phase per rig. Four leads of twelve links each
            // fit the scene adapter's hard cap of 144 casts per update.
            if (Scene.Nearby())
            {
                int Used=0;
                for (int J=0;J<Count && Used<4;++J)
                {
                    const int I=Cursor%Count;
                    Cursor=(I+1)%Count;
                    auto& Cord=Harness[I];
                    if (!Cord.Exposed) continue;
                    Touched[I]|=Lines[Cord.FieldSlot].Objects(Cord.Span.Body,Cord.Trace.Old,Scene,Cord.Length,Cord.Gauge);
                    ++Used;
                }
            }
            for (int I=0;I<Count;++I)
            {
                auto& Cord=Harness[I];
                if (!Cord.Exposed) continue;
                auto& Line=Lines[Cord.FieldSlot];
                auto& Body=Cord.Span.Body;
                if (Scene.LostSupport()) Line.Release(Body);
                if (Line.Fresh || Redraw[I] || Touched[I])
                    Touched[I]|=Line.Ground(Body,Floor,Cord.Length,Cord.Gauge);
                Line.Finish(Body,Touched[I],Seconds);
                Redraw[I]|=Touched[I];
            }
        }
    };
    TUniquePtr<FFieldContext> Field;
    TWeakObjectPtr<USceneComponent> Root;
    TWeakObjectPtr<UMaterialInterface> Coating;
    FModel Bodies[MaxParts+1];
    FCord Cords[MaxWires];
    Jacket::BenchContinuity Continuity;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static bool Observing()
    {
        static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("RadianceReview"));
        return Enabled;
    }
    static void ForgetLead(std::uint32_t Id)
    {
        Radiance::Track(nullptr,0,48,FName(TEXT("Lead"),int32(Id)+1),true);
    }
#else
    static void ForgetLead(std::uint32_t) {}
#endif
    FLoopArt Loops[MaxRoutes],DraftLoop;
    FMesh DraftLead;
    Millwright::FJoinery BootScratch;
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
        const bool Lug=P.Type==Kind::Load && C.Network.Lift.Bed>=0 && C.Network.Lift.MaxM>0.;
        const bool MakeBody=Lug!=Model.HasLug || Old.BedRoller()!=P.BedRoller() || !Model.Solid.IsValid() || Model.Tint!=Tint || Old.Id!=P.Id ||
            Old.Type!=P.Type || Old.Teeth.Count!=P.Teeth.Count ||
            Old.Radius!=P.Radius || Old.Length!=P.Length || Old.PayloadKg!=P.PayloadKg;
        const bool Moved=MakeBody || Local(Old.Pos)!=Local(P.Pos) ||
            Old.Yaw!=P.Yaw || Old.Tilt!=P.Tilt || (P.PlateDevice() && Old.Spin!=P.Spin);
        const bool Spun=Moved || Old.Spin!=P.Spin;
        if (MakeBody)
        {
            Model.Clear();
            Model.Tint=Tint;
            Millwright::FJoinery Body,Fixture;
            if (P.Type==Kind::Drum) WinchArt::Barrel(Body,P);
            else if (P.Type==Kind::Load)
            {
                Millwright::FJoinery Rope;
                WinchArt::LoadShoe(Body,Fixture,Rope,P,Lug);
                Model.Fall=Mount(Rope,Tint);
            }
            else if (P.Type==Kind::Limit)
            {
                WinchArt::Roller(Body,Fixture,P.BedRoller());
                DrawPosts(Body);
            }
            else if (P.PlateDevice())
            {
                DrawDevice(Body,P);
                DrawPosts(Body);
                if (P.Type==Kind::Battery)
                {
                    DrawChargeNeedle(Fixture);
                    Millwright::FJoinery Flow;
                    const auto Pivot=-FVector::ForwardVector*6.77;
                    Flow.Rail(Pivot,Pivot-FVector::UpVector*3.83,.48,.33,Millwright::Gunmetal);
                    Model.FlowNeedle=Mount(Flow,Tint);
                }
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
            if (P.Type==Kind::Motor)
            {
                ForgeArt::FPattern Shell{Fixture,P.Length*.5};
                Shell.MotorShell();
                DrawPosts(Fixture);
            }
            Model.Solid=Mount(Body,Tint);
            if (!Fixture.Points.IsEmpty()) Model.Housing=Mount(Fixture,Tint);
            if (P.Type==Kind::Generator || P.Type==Kind::Lamp)
                MakeGlobe(Model,P.Type==Kind::Lamp ? 5.5 : 2.7);
        }
        Model.HasLug=Lug;
        Model.Shape=P;
        const auto Centre=Local(P.Pos);
        const auto Basis=FQuat(FVector::UpVector,P.Yaw)*FQuat(FVector::RightVector,P.Tilt);
        const auto Rotated=Basis*FQuat(FVector::ForwardVector,P.Spin);
        const auto Fixed=P.PlateDevice() ? Rotated : Basis;
        if (auto* Solid=Model.Solid.Get())
        {
            if (Spun) Solid->SetRelativeLocationAndRotation(Centre,Rotated);
            if (Solid->IsVisible()!=Show) Solid->SetVisibility(Show);
        }
        if (auto* Housing=Model.Housing.Get())
        {
            if (P.Type==Kind::Load)
            {
                const auto& H=C.Network.Lift;
                const auto& L=C.Built;
                const bool Rigged=!Tint && C.Network.Valid && H.MaxM>0. && H.Drum>=0 &&
                    H.Load>=0 && P.Id==L.Parts[H.Load].Id && Local(P.Pos)==Local(L.Parts[H.Load].Pos);
                const double Height=Rigged ? C.Power.HeightM*100. : 0.;
                const auto Shoe=Centre+FVector::UpVector*Height;
                if (Moved || Model.Blade.At!=Height) Housing->SetRelativeLocationAndRotation(Shoe,Fixed);
                Model.Blade.At=Height;
                if (auto* Line=Model.Fall.Get())
                {
                    if (Show && Rigged)
                    {
                        const auto& Hub=L.Parts[H.Drum];
                        const auto Exit=Local(Hub.Pos)+FVector::RightVector*
                            (P.Pos.Y>Hub.Pos.Y ? Hub.BarrelCm : -Hub.BarrelCm);
                        const auto Eye=Shoe+FVector::UpVector*7.8;
                        const auto D=Exit-Eye;
                        const FTransform Span(FQuat::FindBetweenNormals(FVector::UpVector,D.GetSafeNormal()),
                            Eye,FVector(1.,1.,D.Size()));
                        if (!Line->GetRelativeTransform().Equals(Span)) Line->SetRelativeTransform(Span);
                    }
                    if (Line->IsVisible()!=(Show && Rigged)) Line->SetVisibility(Show && Rigged);
                }
            }
            else if (P.Type==Kind::Limit)
            {
                const auto& H=C.Network.Lift;
                // First contact is exactly 7.8 cm above the shoe and
                // 2.5 + 1.7 cm below the limit. Follow the physical lift
                // continuously, including a reload under the holding brake.
                // Contact hysteresis is electrical and cannot lift the arm.
                const double Rise=!Tint && H.Limit>=0 && H.RollerM>0. &&
                    P.Id==C.Built.Parts[H.Limit].Id ? (C.Power.HeightM-H.RollerM)*100. : 0.;
                constexpr double Arm=44.5-6.6,Drop=2.5;
                const bool AtShoe=!Tint && H.Bed>=0 && H.MaxM>0. && P.Id==C.Built.Parts[H.Bed].Id;
                const double Compression=AtShoe ? std::clamp(.8-C.Power.HeightM*100.,0.,.8) : 0.;
                const double Goal=AtShoe ?
                    std::asin((1.7+Compression)/std::hypot(Arm,1.7))-std::atan2(1.7,Arm) :
                    Rise<=0. ? 0. : FMath::Min(.45,
                    std::atan2(Drop,Arm)+std::asin(std::clamp((Rise-Drop)/std::hypot(Arm,Drop),-1.,1.)));
                if (Moved || Model.Blade.At!=Goal)
                {
                    const FVector Pivot(-6.6,0.,0.);
                    const FQuat Rotation(FVector::RightVector,Goal);
                    Housing->SetRelativeLocationAndRotation(
                        Centre+Fixed.RotateVector(Pivot-Rotation.RotateVector(Pivot)),Fixed*Rotation);
                    Model.Blade.At=Goal;
                }
            }
            else if (P.Type==Kind::Switch)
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
            else if (P.Type==Kind::Battery)
            {
                const double Fraction=P.Id && C.Power.CellId==P.Id ? C.Power.StoredJ/Copper::PackDC::CapacityJ : 0.;
                if (Moved || Model.Blade.At!=Fraction)
                    Housing->SetRelativeLocationAndRotation(Centre,Fixed*FQuat(FVector::ForwardVector,1.08-2.16*Fraction));
                Model.Blade.At=Fraction;
            }
            else if (Moved) Housing->SetRelativeLocationAndRotation(Centre,Fixed);
            if (Housing->IsVisible()!=Show) Housing->SetVisibility(Show);
        }
        if (auto* Needle=Model.FlowNeedle.Get())
        {
            const auto& Power=C.Power;
            const bool Live=!Tint && C.Network.Valid && !Power.Trip && P.Id==Power.CellId;
            const double Amps=Live ? C.Network.Motor.Mode(Power.Omega,Power.RotorRadS,Power.StoredJ)
                .CellA(Power.Omega,Power.RotorRadS) : 0.;
            const double Goal=.61*FMath::Atan(2.*Amps),Before=Model.Filament.At;
            Model.Filament.To(Goal,24.,Seconds);
            Cooling|=Model.Filament.Moving(Goal);
            if (Moved || Before!=Model.Filament.At)
                Needle->SetRelativeLocationAndRotation(Centre,Fixed*FQuat(FVector::ForwardVector,Model.Filament.At));
            if (Needle->IsVisible()!=Show) Needle->SetVisibility(Show);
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

    static bool SameEnds(const FCord& Cord,const WireDetail::Lead& Route)
    {
        return Local(Cord.Start)==Local(Route.P[1]) && Local(Cord.End)==Local(Route.P[4]) &&
            Cord.A==Local(Route.P[2]) && Cord.B==Local(Route.P[3]) && Cord.Length==Route.FreeCm;
    }
    static bool SignalLead(const Part& A,const Part& B,const Wire& W)
    {
        return B.Type==Kind::Generator && A.Type!=Kind::Generator ? !W.To : !W.From;
    }
    void LeadView(const Layout& L,int I,const Jacket::Sleeves& Ends,bool Adjacent)
    {
        auto& Cord=Cords[I];
        const auto& W=L.Cables[I];
        const int A=L.Index(W.A),B=L.Index(W.B);
        if (A<0 || B<0 || !Ends.Valid[I]) {Cord.Clear();return;}
        const auto& Route=Ends.Paths[I];
        const bool Positive=SignalLead(L.Parts[A],L.Parts[B],W);
        const bool NewCord=W.Id!=Cord.Id || Positive!=Cord.Positive || Cord.Gauge!=Route.JacketCm ||
            !Cord.Span.LiveMesh() || !Cord.Ends.IsValid();
        if (NewCord || !SameEnds(Cord,Route))
        {
            WireDetail::Lead Shape;
            if (!Shape.Set(L.Parts[A],L.Parts[B],W)) {Cord.Clear();return;}
            auto& Boots=BootScratch;
            Boots.Points.Reset(); Boots.Normals.Reset(); Boots.Colors.Reset(); Boots.Faces.Reset();
            DrawHarnessLead(Boots,Shape,false,Positive);
            if (NewCord)
            {
                // Retain motion only for a change of stock on the exact
                // same cut. The new mesh still starts fresh render history.
                auto Prior=Cord.Installed;
                Prior.Stock=W.Stock;
                std::optional<Flex::Span<12>> Moving;
                if (Adjacent && Prior==W && Cord.Exposed && Cord.Id==W.Id && Cord.Gauge!=Route.JacketCm &&
                    SameEnds(Cord,Route) && Cord.Span.LiveMesh() && Cord.Ends.IsValid())
                    Moving=Cord.Span.Body;
                Cord.Clear();
                Cord.Id=W.Id;
                Cord.Positive=Positive;
                Cord.Ends=Mount(Boots);
                Cord.Gauge=Route.JacketCm;
                const auto JacketFinish=Positive ? FLinearColor(.39f,.036f,.019f,.69f) :
                    FLinearColor(.019f,.136f,.318f,.70f);
                Cord.Span.Build(Root.Get(),Coating.Get(),Cord.Gauge,
                    Field ? JacketFinish : Positive ? WiringArt::Signal : WiringArt::Return);
                if (Field)
                {
                    Field->Lines[Cord.FieldSlot]={};
                    Jacket::FieldCable::Configure(Cord.Span.Body);
                }
                else
                {
                    if (Moving) {Cord.Span.Body=*Moving; Cord.Span.Body.WakeForContact(); Cord.Resized=true;}
                    static_cast<Flex::Material&>(Cord.Span.Body)=Flex::Material{};
                    Cord.Span.Body.Bend=Copper::StockFor(W.Stock).Bend;
                    Cord.Span.Body.PlaneNormal={0.,0.,1.};
                    Cord.Span.Body.PlaneOffset=3.+Cord.Gauge;
                }
            }
            else
            {
                // The same ten bend intervals, eight sides and colours.
                // Preserve particle history through a continuous drag.
                Cord.Ends->UpdateMeshSection(0,Boots.Points,Boots.Normals,{},{},{});
            }
            if (Field) Field->Lines[Cord.FieldSlot].SetSleeves(Shape);
            std::copy_n(Shape.Path+1,Cord.Path.size(),Cord.Path.begin());
            Cord.Start=Route.P[1]; Cord.End=Route.P[4];
            Cord.A=Local(Route.P[2]); Cord.B=Local(Route.P[3]);
            Cord.Length=Route.FreeCm;
            Cord.SlackCm=std::max(0.,Route.FreeCm-(Route.P[2]-Route.P[3]).Norm());
        }
        Cord.Exposed=Cord.Gauge>0. && Cord.Span.LiveMesh();
        if (Cord.Exposed)
        {
            const auto& U=Cord.A;
            const auto& V=Cord.B;
            auto Nearby=Jacket::Nearby(L,I,{U.X,U.Y,U.Z},{V.X,V.Y,V.Z},Cord.Length,Cord.Gauge,0,&Ends);
            if (Field)
            {
                // Contacts on the wood use actual mast thickness. A cabinet
                // or a stand's full pawn blocker would trap the jacket.
                for (int J=0;J<L.Count && Nearby.Size()<Flex::ContactSet::Capacity;++J)
                {
                    const auto& P=L.Parts[J];
                    const bool Bearing=P.Type==Kind::Bearing;
                    if (!Bearing && !P.Pedestal) continue;
                    const double Z=Bearing ? 44. : 56.;
                    const Flex::Point Mast{P.Pos.X+(Bearing ? 0. : 11.5),P.Pos.Y,P.Pos.Z-102.+Z};
                    Nearby.AddBox(Mast,{(Bearing ? 5. : 3.5)+Cord.Gauge,
                        (Bearing ? 6. : 4.)+Cord.Gauge,Z+Cord.Gauge});
                }
                Cord.Span.Body.SetContacts(Nearby);
                return;
            }
            // Only add rail contacts that the free length could reach.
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
            DrawHarnessLead(Guide,*Preview->Lead,true,false);
        }
        if (Preview->Path)
        {
            const auto& T=*Preview->Path;
            DraftLoop.Build(Root.Get(),Coating.Get(),T,Preview->PlaneXcm,T.Links>0,{},1);
        }
        // Attached conductors already follow the moving part above.
        const int Slot=Ghost && Ghost->Id ? L.Index(Ghost->Id) : -1;
        if (Slot>=0 && Ghost->Wheel())
        {
            auto Trial=L;
            Trial.Parts[Slot]=*Ghost;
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
