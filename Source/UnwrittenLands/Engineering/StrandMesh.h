#pragma once

#include "Strand.h"
#include "LineView.h"
#include "Suspension.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace Ingenuity
{
// One open tube between two fittings. All coordinates and velocities
// are in the root's frame, in cm and cm/s. The host owns the update loop.
struct FStrandMesh
{
    Flex::Span<12> Body;
    UProceduralMeshComponent* Mesh=nullptr;

    void Build(USceneComponent* Root,UMaterialInterface* Finish,double RadiusCm,FLinearColor Color)
    {
        Clear();
        if (!IsValid(Root) || !IsValid(Root->GetOwner()) || !IsValid(Finish) ||
            !FMath::IsFinite(RadiusCm) || RadiusCm<=0.) return;
        Radius=RadiusCm;
        constexpr int32 Vertices=(Links+1)*Sides;
        Points.SetNum(Vertices);
        Normals.SetNum(Vertices);
        Tangents.SetNum(Vertices);
        TArray<FLinearColor> Colors;
        Colors.Init(Color,Vertices);
        TArray<int32> Faces;
        Faces.Reserve(6*Sides*Links);
        // Reserve a hidden section with the final topology. No vertex,
        // tangent, normal or index arrays are resized while driving.
        for (int32 I=0;I<=Links;++I)
        {
            Ring(I,FVector::RightVector*double(I),FVector::RightVector,FVector::ForwardVector,Radius);
            if (I==Links) break;
            for (int32 J=0;J<Sides;++J)
            {
                const int32 A=I*Sides+J,B=I*Sides+(J+1)%Sides;
                Faces.Append({A,B+Sides,B,A,A+Sides,B+Sides});
            }
        }
        Mesh=NewObject<UProceduralMeshComponent>(Root->GetOwner());
        Registered=Mesh;
        Mesh->SetupAttachment(Root);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetMaterial(0,Finish);
        Mesh->CreateMeshSection_LinearColor(0,Points,Faces,Normals,{},Colors,Tangents,false,false);
        Mesh->SetMeshSectionVisible(0,false);
        Mesh->RegisterComponent();
        if (!Mesh->IsRegistered()) Clear();
    }

    UProceduralMeshComponent* LiveMesh() const {return Registered.Get();}
    bool Awake() const {return Registered.IsValid() && !Body.Sleeping;}
    void Kick(FVector Velocity) {Body.Kick({Velocity.X,Velocity.Y,Velocity.Z});}

    bool Simulate(FVector A,FVector B,double LengthCm,double Seconds,Flex::Point Air={},double AreaPerKg=.105)
    {
        return Registered.IsValid() && Body.Advance(Seconds,{A.X,A.Y,A.Z},{B.X,B.Y,B.Z},LengthCm,
            Flex::LineAcceleration(Air,{B.X-A.X,B.Y-A.Y,B.Z-A.Z},AreaPerKg));
    }
    bool Update(FVector A,FVector B,double LengthCm,double Seconds,Flex::Point Air={},double AreaPerKg=.105)
    {
        if (!Simulate(A,B,LengthCm,Seconds,Air,AreaPerKg)) return false;
        if (LengthCm<1.e-6 && (B-A).IsNearlyZero(1.e-6))
        {
            if (Visible) Mesh->SetMeshSectionVisible(0,false);
            Visible=false;
            return true;
        }
        return Publish();
    }
    bool Publish(LineV1::MeshView View={},Flex::Point Origin={},bool ShapeChanged=true)
    {
        return PublishUsing(View,Origin,ShapeChanged,[this]{UploadShape();});
    }
    // Two surveyed ground legs share a ring, with no ornamental coupling.
    bool PublishGround(FVector Start,FVector End)
    {
        return PublishUsing({},{},true,[this]{UploadShape();},Start,End);
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // The installed bench can replace the one upload, never append another.
    // A stationary tail reuses the exact rings from the preceding publish.
    template<class Writer>
    bool PublishBoard(bool Redraw,Writer&& Send)
    {
        if (!Registered.IsValid()) return false;
        auto Write=[&]
        {
            if (!Send(*Mesh,Points,Normals,Tangents,Visible)) UploadShape();
        };
        if (!Redraw && Visible) {Write();return true;}
        return PublishUsing({},{},true,Write);
    }
#endif
private:
    void UploadShape() {Mesh->UpdateMeshSection(0,Points,Normals,{},{},Tangents);}
    template<class Writer>
    bool PublishUsing(LineV1::MeshView View,Flex::Point Origin,bool ShapeChanged,Writer&& Write,
                      FVector Start=FVector::ZeroVector,FVector End=FVector::ZeroVector)
    {
        if (!Registered.IsValid()) return false;
        // A camera change can move an otherwise sleeping span across the
        // pixel floor. Compare against the last upload, never the last frame.
        std::array<double,Links+1> Widths;
        bool Upload=ShapeChanged || !Visible;
        for (int32 I=0;I<=Links;++I)
        {
            const double Draw=View.DrawRadius(Radius,Origin,Body.Nodes[I]);
            Widths[I]=Draw;
            Upload=Upload || std::abs(Draw-Displayed[I])>.01*Draw || (Draw==Radius && Displayed[I]!=Radius);
        }
        if (!Upload) return true;
        Displayed=Widths;
        auto At=[&](int32 I)
        {
            const auto& Node=Body.Nodes[I];
            return FVector(Node.X,Node.Y,Node.Z);
        };
        FVector Tangent=FirstTangent,Radial=FirstRadial;
        FVector Incoming=FVector::ZeroVector;
        for (int32 I=0;I<=Links;++I)
        {
            const FVector Centre=At(I);
            const FVector Leaving=I<Links ? (At(I+1)-Centre).GetSafeNormal() : FVector::ZeroVector;
            FVector Next=(Incoming+Leaving).GetSafeNormal();
            if (Next.IsNearlyZero()) Next=Leaving.IsNearlyZero() ? Tangent : Leaving;
            // Transport the first frame through time, then from one
            // tangent to the next. A straight span needs no Frenet normal.
            if (I==0 && !Start.IsNearlyZero()) Next=Start;
            if (I==Links && !End.IsNearlyZero()) Next=End;
            Radial=Transport(Tangent,Next,Radial);
            if (!Start.IsNearlyZero() || !End.IsNearlyZero())
            {
                const auto Up=FMath::Abs(Next.Z)<.97 ? FVector::UpVector : FVector::ForwardVector;
                Radial=(Up-Next*(Next|Up)).GetSafeNormal();
            }
            Tangent=Next;
            if (I==0) {FirstTangent=Tangent; FirstRadial=Radial;}
            Ring(I,Centre,Tangent,Radial,Displayed[I]);
            Incoming=Leaving;
        }
        Write();
        if (!Visible) Mesh->SetMeshSectionVisible(0,true);
        Visible=true;
        return true;
    }

public:
    void Clear()
    {
        if (auto* Current=Registered.Get()) Current->DestroyComponent();
        Mesh=nullptr;
        Registered.Reset();
        Body.Reset();
        Points.Reset(); Normals.Reset(); Tangents.Reset();
        FirstTangent=FVector::RightVector;
        FirstRadial=FVector::ForwardVector;
        Visible=false;
    }

private:
    static constexpr int32 Links=12,Sides=8;
    TWeakObjectPtr<UProceduralMeshComponent> Registered;
    TArray<FVector> Points,Normals;
    TArray<FProcMeshTangent> Tangents;
    FVector FirstTangent=FVector::RightVector,FirstRadial=FVector::ForwardVector;
    std::array<double,Links+1> Displayed{};
    double Radius=0.;
    bool Visible=false;

    static FVector Transport(FVector From,FVector To,FVector Radial)
    {
        // Minimal rotation in the plane of the two unit tangents.
        // At a reversal keep the previous radial axis as the hinge.
        const double Sum=1.+(From|To);
        if (Sum>1.e-7) Radial-=(From+To)*((Radial|To)/Sum);
        return (Radial-To*(Radial|To)).GetSafeNormal();
    }
    void Ring(int32 I,FVector Centre,FVector Tangent,FVector Radial,double DrawRadius)
    {
        static const auto Circle=[]()
        {
            std::array<FVector2D,Sides> Table{};
            for (int32 J=0;J<Sides;++J)
            {
                const double Angle=(J+.5)*(2.*UE_DOUBLE_PI/Sides);
                Table[J]=FVector2D(FMath::Cos(Angle),FMath::Sin(Angle));
            }
            return Table;
        }();
        const auto Across=Tangent^Radial;
        for (int32 J=0;J<Sides;++J)
        {
            const int32 Index=I*Sides+J;
            const FVector Normal=Radial*Circle[J].X+Across*Circle[J].Y;
            Points[Index]=Centre+Normal*DrawRadius;
            Normals[Index]=Normal;
            Tangents[Index]=FProcMeshTangent(Tangent,false);
        }
    }
};
}
