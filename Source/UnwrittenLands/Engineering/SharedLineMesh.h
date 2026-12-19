#pragma once
#include "SharedLine.h"
#include "StrandMesh.h"

namespace Ingenuity::LineV1
{
// Game-thread companion, one per visible shot. Build once, Present on
// accepted changes and while awake. Clear before owner teardown. Rebuild
// after an offscreen interval using the latest accepted State.
class FLineMesh
{
    FStrandMesh Tube;
    TWeakObjectPtr<USceneComponent> Parent;
    Point Origin{};
    Stamp Last{};
    Phase Previous=Phase::Empty;
    bool Hidden=true;
    void Hide()
    {
        if (auto* Mesh=Tube.LiveMesh()) Mesh->SetVisibility(false);
        Hidden=true;
        Tube.Body.Reset();
    }
public:
    FLineMesh()=default;
    ~FLineMesh() {Clear();}
    FLineMesh(const FLineMesh&)=delete;
    FLineMesh& operator=(const FLineMesh&)=delete;
    Result Build(USceneComponent* Root,UMaterialInterface* Finish,double RadiusCm,FLinearColor Tint)
    {
        Clear();
        if (!IsValid(Root) || !Root->IsRegistered() || !IsValid(Finish) ||
            !Flex::ContactDetail::FiniteCm(RadiusCm) || RadiusCm<=0.)
            return {false,"Missing root, radius or material"};
        Tube.Build(Root,Finish,RadiusCm,Tint);
        auto* Mesh=Tube.LiveMesh();
        if (!Mesh) return {false,"Strand registration failed"};
        // Attach for lifetime only. Don't carry old particles along when
        // a hand translates, pitches or turns, or rotate world gravity.
        Mesh->SetAbsolute(true,true,true);
        Parent=Root;
        Hide();
        return {true,"Built"};
    }
    bool Awake() const {return !Hidden && Tube.Awake();}
    // Presentation diagnostics only. Copy both pins and the eleven interior
    // nodes from the last successful Present, including a sleeping span.
    // Never use these positions to approve a route or calculate reactions.
    bool ReadNodes(const Stamp& Expected,std::array<Point,13>& WorldCm) const
    {
        if (!IsInGameThread() || Hidden || !Last.Step || Last!=Expected) return false;
        const auto* Mesh=Tube.LiveMesh();
        if (!Mesh || !Parent.IsValid() || !Parent->IsRegistered() || !Mesh->IsRegistered() ||
            Mesh->GetAttachParent()!=Parent.Get() || !Mesh->IsVisible() || Mesh->bHiddenInGame ||
            !Mesh->IsMeshSectionVisible(0) || !IsValid(Mesh->GetOwner()) || Mesh->GetOwner()->IsHidden())
            return false;
        auto Copy=Tube.Body.Nodes;
        const auto& ToWorld=Mesh->GetComponentTransform();
        for (auto& P:Copy)
        {
            const auto V=ToWorld.TransformPosition(FVector(P.X,P.Y,P.Z));
            P={V.X,V.Y,V.Z};
            if (!Detail::WorldPoint(P)) return false;
        }
        WorldCm=Copy;
        return true;
    }
    Result Present(const State& View,double Seconds,Point WindCmS={},MeshView Camera={})
    {
        auto* Mesh=Tube.LiveMesh();
        if (!Mesh || !Parent.IsValid() || !Parent->IsRegistered() ||
            !Mesh->IsRegistered() || Mesh->GetAttachParent()!=Parent.Get())
        {
            Clear();
            return {false,"Lost strand owner"};
        }
        const auto& S=View.Current;
        if (View.Mode==Phase::Empty) {Clear();return {true,"Destroyed"};}
        if (Last.Step && (S.Tag.Identity!=Last.Identity || S.Tag.Step<Last.Step || S.Tag.Route<Last.Route ||
            (S.Tag.Step==Last.Step && Previous==Phase::Released && View.Live())))
            return {false,"Stale strand view"};
        if (!View.Live() || S.PaidM==0.)
        {
            Hide();
            Last=S.Tag; Previous=View.Mode;
            return {true,"Hidden"};
        }
        if (!Flex::ContactDetail::FiniteCm(WindCmS)) {Hide();return {false,"Invalid wind"};}
        if (!Flex::ContactDetail::FiniteCm(S.A.WorldCm-Origin) ||
            !Flex::ContactDetail::FiniteCm(S.B.WorldCm-Origin)) Hide();
        if (Hidden) Origin=S.A.WorldCm;
        bool Changed=false;
        const auto Air=Flex::LineAcceleration(WindCmS,S.B.WorldCm-S.A.WorldCm,.105);
        const auto Status=Shape(Tube.Body,View,Origin,Seconds,Changed,Air);
        if (!Status.Ok) {Hide();return Status;}
        if (Hidden) Mesh->SetWorldTransform(FTransform(FVector(Origin.X,Origin.Y,Origin.Z)));
        if (!Tube.Publish(Camera,Origin,Hidden || Changed)) {Clear();return {false,"Strand mesh lost"};}
        if (Hidden) Mesh->SetVisibility(true);
        Hidden=false;
        Last=S.Tag; Previous=View.Mode;
        return Status;
    }
    void Clear()
    {
        Tube.Clear();
        Parent.Reset();
        Hidden=true;
        Last={};
        Previous=Phase::Empty;
        Origin={};
    }
};
}
