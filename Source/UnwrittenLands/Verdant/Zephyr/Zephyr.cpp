#include "Zephyr.h"
#include "Blade.h"
#include "Underlight.h"
#include "../../Horizon.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace Verdant::Zephyr
{
static V LocalVector(FVector Vector) {return {Vector.X,Vector.Y,Vector.Z};}
static FVector Native(V P) {return {P.X,P.Y,P.Z};}

struct FLocal
{
    // Sample only the same signed floor, live water and weather used
    // at this point. Time and the island transform are shared by the batch.
    static std::optional<Surface> Contact(const AIsland& Island,const FTransform& Pose,V P,double Time)
    {
        const FVector Point=Pose.TransformPosition(Native(P)*100.);
        double FloorCm;
        FVector Normal=FVector::UpVector;
        FCoastalWater Flow{};
        if (!Island.SampleGround(Point,FloorCm,Time,&Flow,nullptr,&Normal)) return {};
        const double FloorWorldZ=Pose.TransformPosition(FVector(P.X*100.,P.Y*100.,FloorCm)).Z;
        const bool Wet=Flow.Valid && Flow.SurfaceZ>FloorWorldZ;
        double Height=FloorCm*.01;
        V Current{};
        if (Wet)
        {
            Height=Pose.InverseTransformPosition(FVector(Point.X,Point.Y,Flow.SurfaceZ)).Z*.01;
            Normal=Pose.InverseTransformVectorNoScale(Flow.Normal);
            Current=LocalVector(Pose.InverseTransformVectorNoScale(Flow.ParticleVelocity))*.01;
        }
        return Surface{Height,LocalVector(Normal),Current,Wet,Island.GustAt(Point,Time),Island.RainAt(Point,Time),
                       Wet && Flow.IsCreek,Wet ? .01*(Flow.SurfaceZ-FloorWorldZ) : 0.};
    }

    Pool Drift;
    Underlight Ambient;
    FGuid World;
    uint64 Signature{};
    FTransform Pose=FTransform::Identity;
    TWeakObjectPtr<UProceduralMeshComponent> Batch;
    TArray<FVector> Points,Normals;
    TArray<FColor> Colors;
    int32 Capacity{};

    void Render(AIsland& Island,UMaterialInterface* Material,int32 Budget,V Eye,FStats& Stats)
    {
        auto* Mesh=Batch.Get();
        const int32 Count=Budget*Stride;
        Points.SetNumUninitialized(Count);
        Normals.SetNumUninitialized(Count);
        Colors.SetNumUninitialized(Count);
        int32 N=0;
        const DrawList Draw(Drift,Eye,unsigned(Budget));
        Stats.Visible=int32(Draw.Count);
        for (unsigned Index=0;Index<Draw.Count;++Index)
        {
            const auto& Item=Draw.Items[Index];
            const auto& Particle=Drift.Slots[Item.Slot];
            auto& Kinds=Particle.State==Phase::Air ? Stats.AirKinds :
                        Particle.State==Phase::Float ? Stats.WaterKinds : Stats.RestKinds;
            Kinds|=1u<<unsigned(Particle.Type);
            for (const auto& Vertex:Blade(Particle,Item.Scale))
            {
                Points[N]=Native(Vertex.Point)*100.;
                Normals[N]=Native(Vertex.Normal);
                const auto& C=Vertex.RGB;
                // M_WildPlumage uses alpha for emissive intensity.
                Colors[N]=FLinearColor(float(C.X),float(C.Y),float(C.Z),0.f).ToFColor(false);
                ++N;
            }
        }
        if (!N)
        {
            if (Mesh && Mesh->IsVisible()) Mesh->SetVisibility(false);
            return;
        }
        // Collapse unused fans into an existing point to keep bounds local.
        for (;N<Count;++N)
        {
            Points[N]=Points[0];
            Normals[N]=FVector::UpVector;
            Colors[N]=FColor(0,0,0,0);
        }
        if (!Mesh)
        {
            Mesh=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient);
            Mesh->SetupAttachment(Island.GetRootComponent());
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetGenerateOverlapEvents(false);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(false);
            Mesh->bUseAsOccluder=false;
            Mesh->RegisterComponent();
            Batch=Mesh;
            Capacity=0;
        }
        if (Mesh->GetMaterial(0)!=Material) Mesh->SetMaterial(0,Material);
        if (Capacity!=Budget)
        {
            TArray<int32> Triangles;
            Triangles.Reserve(3*Budget*Rim);
            for (int32 Base=0;Base<Count;Base+=Stride)
            for (int32 K=0;K<Rim;++K)
            {
                Triangles.Add(Base);
                Triangles.Add(Base+1+(K+1)%Rim);
                Triangles.Add(Base+1+K);
            }
            Mesh->CreateMeshSection(0,Points,Triangles,Normals,{},Colors,{},false);
            Capacity=Budget;
        }
        else Mesh->UpdateMeshSection(0,Points,Normals,{},Colors,{});
        if (!Mesh->IsVisible()) Mesh->SetVisibility(true);
        Stats.SubmittedTriangles=Budget*Rim;
    }
};

void Release(TSharedPtr<FLocal>& Local)
{
    if (!Local) return;
    if (auto* Batch=Local->Batch.Get()) Batch->DestroyComponent();
    Local.Reset();
}

void Brush(const TSharedPtr<FLocal>& Local,FVector PointCm,FVector Heading,double Pressure)
{
    if (!Local || PointCm.ContainsNaN() || Heading.ContainsNaN()) return;
    Local->Drift.Brush(LocalVector(Local->Pose.InverseTransformPosition(PointCm))*.01,
                       LocalVector(Local->Pose.InverseTransformVectorNoScale(Heading)),Pressure);
}

FStats Update(TSharedPtr<FLocal>& Local,AIsland& Island,double Time,float DeltaSeconds,
              UMaterialInterface* Material,int32 VisibleBudget,const TArray<uint8>& SeatProfiles)
{
    FStats Stats;
    const double Start=FPlatformTime::Seconds();
    const auto* Stand=Island.ReadyCanopy();
    const auto* View=Stand && IsValid(Material) && VisibleBudget>0 && Island.GetNetMode()!=NM_DedicatedServer
        ? UGameplayStatics::GetPlayerCameraManager(&Island,0) : nullptr;
    const auto* Valley=Island.ReadyValley();
    if (!View || !Valley || !FMath::IsFinite(Time) || View->GetCameraLocation().ContainsNaN())
    {
        Release(Local);
        return Stats;
    }
    if (Local && (Local->World!=Island.WorldId || Local->Signature!=Stand->Snapshot())) Release(Local);
    if (!Local)
    {
        Local=MakeShared<FLocal>();
        Local->World=Island.WorldId;
        Local->Signature=Stand->Snapshot();
    }
    if (!(DeltaSeconds>0.f)) return Stats;
    const FTransform& Pose=Island.GetActorTransform();
    Local->Pose=Pose;
    const FVector Camera=View->GetCameraLocation();
    const V Eye=LocalVector(Pose.InverseTransformPosition(Camera))*.01;
    const FVector2D Wind=Island.WindAt(Time);
    const Breeze Air{LocalVector(Pose.InverseTransformVectorNoScale(FVector(Wind,0.))),
                     Island.GustAt(Camera,Time),Island.RainAt(Camera,Time),Island.GroundWetness(Time)};
    const auto Contact=[&](V P)->std::optional<Surface>
    {
        return FLocal::Contact(Island,Pose,P,Time);
    };
    const auto Daylight=[&]()
    {
        const auto Sky=Island.ClimateAt(Time);
        return Sky.Elevation>3.f && Sky.Light>0.f;
    };
    const Profiles Seats(SeatProfiles.GetData(),static_cast<std::size_t>(SeatProfiles.Num()));
    const auto AmbientStats=Local->Ambient.Advance(Local->Drift,*Valley,*Stand,Seats,Eye,Air,
                                                   DeltaSeconds,Contact,Daylight,Island.RegionalProfiles());
    const auto FrameStats=Local->Drift.Advance(*Stand,Seats,Eye,Air,DeltaSeconds,Contact);
    Stats.ParentReads=int32(FrameStats.Reads+AmbientStats.Reads);
    Stats.Emitted=int32(FrameStats.Emitted+AmbientStats.Emitted);
    Stats.Contacts=int32(FrameStats.Queries+AmbientStats.Queries);
    Stats.Alive=int32(FrameStats.Alive);
    Stats.Resting=int32(FrameStats.Resting);
    Stats.Floating=int32(FrameStats.Floating);
    Local->Render(Island,Material,FMath::Min(VisibleBudget,int32(Pool::Budget)),Eye,Stats);
    Stats.CpuMs=1000.*(FPlatformTime::Seconds()-Start);
    return Stats;
}
}
