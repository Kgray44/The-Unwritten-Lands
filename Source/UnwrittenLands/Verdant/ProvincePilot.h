#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "ProvinceTile.h"
#include "Terra/ProvincePassage.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeExit.h"

namespace Verdant::Province::Pilot
{
namespace Land=Terra::Province;
namespace Contact=Land::Passage;
using Key=Land::Upper::Key;

// A bounded window of the actual menu draft. Only the worker packs vertices.
// No coverage is implied beyond these sections.
struct Window
{
    std::array<Tile,15> Parts{};
    static int Index(int U,int V)
    {
        return U>=3 && U<6 && V>=0 && V<5 ? U-3+3*V : INDEX_NONE;
    }
    template<class Keep>
    bool Prepare(const Chart& Layout,const Land::Ground& Terrain,const Keep& Current)
    {
        if (Layout.Seed!=232 || !Terrain.Valid()) return false;
        for (int V=0;V<5;++V) for (int U=3;U<6;++U)
        {
            auto Packed=MakeTile(Layout,Terrain,U,V,Current);
            if (!Packed || Packed->Nodes.size()!=Edge*Edge) return false;
            Parts[Index(U,V)]=std::move(*Packed);
        }
        return Current();
    }
};

// Isolated collision check in a private standalone editor session. No save,
// no travel and no replacement of the current island's surface. The offset
// keeps the test outside all existing shore and island colliders.
inline bool Inspect(UWorld& World,const Chart& Layout,const Land::Ground& Ground,
                    const Window& Area,uint64 Ticket,const std::atomic_bool& Cancelled)
{
    const Key Stamp{Layout.Signature(),Ground.Digest(),Ticket,Ticket};
    if (!IsInGameThread() || Layout.Seed!=232 || Ground.Seed()!=Layout.Seed ||
        !Stamp.Matches(Ground) || Cancelled.load() || World.GetNetMode()!=NM_Standalone) return false;
    FActorSpawnParameters Spawn;
    Spawn.ObjectFlags|=RF_Transient;
    auto* Holder=World.SpawnActor<AActor>(Spawn);
    if (!Holder) return false;
    ON_SCOPE_EXIT {Holder->Destroy();};
    const FVector Origin(400000.,0.,0.);
    TArray<int32> Faces;
    Faces.Append(Topology().data(),int32(Topology().size()));
    std::array<UProceduralMeshComponent*,15> Meshes{};
    for (int I=0;I<15;++I)
    {
        const Tile& Part=Area.Parts[I];
        if (Window::Index(Part.U,Part.V)!=I || Part.Layout!=Stamp.Layout ||
            Part.Ground!=Stamp.Terrain || Part.Nodes.size()!=Edge*Edge) return false;
        auto* Mesh=NewObject<UProceduralMeshComponent>(Holder,NAME_None,RF_Transient);
        Meshes[I]=Mesh;
        Mesh->SetWorldLocation(Origin);
        Mesh->SetVisibility(false);
        Mesh->SetCollisionObjectType(ECC_WorldStatic);
        Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mesh->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->bUseAsyncCooking=false;
        Mesh->bUseComplexAsSimpleCollision=true;
        TArray<FVector> Positions;
        Positions.Reserve(Edge*Edge);
        for (int Y=0;Y<Edge;++Y) for (int X=0;X<Edge;++X)
            Positions.Emplace(100.*(Part.U*TileM+X),100.*(Part.V*TileM+Y),Part.At(X,Y).HeightCm);
        Mesh->CreateMeshSection_LinearColor(0,Positions,Faces,{},{},{},{},true);
        Mesh->RegisterComponent();
        if (!Mesh->IsRegistered() || !Mesh->IsPhysicsStateCreated() ||
            !Mesh->GetComponentLocation().Equals(Origin,.001)) return false;
    }
    const auto Current=[&](Key K){return K==Stamp && !Cancelled.load() && IsValid(Holder);};
    const auto Read=[&](Key K,Contact::Address A)->std::optional<Contact::Registered>{
        const int I=Window::Index(A.U,A.V);
        if (!Current(K) || I==INDEX_NONE || A.Primitive<0 || A.Primitive>=8192) return {};
        auto* Mesh=Meshes[I];
        if (!IsValid(Mesh) || !Mesh->IsRegistered() || !Mesh->IsPhysicsStateCreated() ||
            Mesh->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) return {};
        const auto* Section=Mesh->GetProcMeshSection(0);
        if (!Section || !Section->bEnableCollision || Section->ProcIndexBuffer.Num()!=24576 ||
            Section->ProcVertexBuffer.Num()!=Edge*Edge) return {};
        Contact::Registered Row{K,A,{}};
        for (int J=0;J<3;++J)
        {
            const int N=int(Section->ProcIndexBuffer[3*A.Primitive+J]);
            if (!Section->ProcVertexBuffer.IsValidIndex(N)) return {};
            const FVector P=Section->ProcVertexBuffer[N].Position;
            if (P.X!=100.*(A.U*TileM+N%Edge) || P.Y!=100.*(A.V*TileM+N/Edge)) return {};
            Row.Face.Nodes[J]=N;
            Row.HeightCm[J]=float(P.Z);
        }
        return Row;
    };
    // Static chart only. Cover the entire one-metre cell by its circumdisc.
    // Reject every channel or coastline intersection before using sea level.
    const auto Water=[&](Key K,Land::Triangle T)->std::optional<Land::Upper::Envelope>{
        const auto Disc=Ground.Footprint(T.X+.5*T.Step,T.Y+.5*T.Step,.708);
        if (!Disc || Disc->MinBankM<=0. || Disc->MinCoastM<=0.) return {};
        return Land::Upper::Envelope{K,T,{0.,0.,0.}};
    };
    const std::array<Point,6> Path{{Layout.Start,{319,264},{320,264},{320,149},{321,149},{321,121}}};
    int Steps=0;
    double Error=0.,Grade=0.;
    const auto Member=[&](const FHitResult& Hit){
        return Hit.bBlockingHit && !Hit.bStartPenetrating && Hit.GetActor()==Holder &&
            std::find(Meshes.begin(),Meshes.end(),Hit.GetComponent())!=Meshes.end();
    };
    for (int Dir:{1,-1}) for (int Leg=0;Leg<5;++Leg)
    {
        const int I=Dir>0 ? Leg : 5-Leg;
        auto A=Path[I];
        const auto B=Path[I+Dir];
        const int Count=std::max(1,int(std::ceil(std::hypot(B.X-A.X,B.Y-A.Y))));
        for (int N=Count;N>0;--N)
        {
            const double X=A.X+(B.X-A.X)/N,Y=A.Y+(B.Y-A.Y)/N;
            const auto Support=Contact::Check(Ground,Stamp,A.X,A.Y,X,Y,.44,Read,Water,Current);
            const auto T=Ground.Face(X,Y);
            if (!T || !Support || !Support->Dry(Stamp,.02) || Support->MaxGrade>.35)
            {
                UE_LOG(LogTemp,Warning,TEXT("PROVINCE_SUPPORT step=%d at=%.4f,%.4f"),Steps,X,Y);
                return false;
            }
            Grade=std::max(Grade,Support->MaxGrade);
            const FVector P=Origin+FVector(100.*X,100.*Y,100.*T->Height(X,Y));
            FHitResult Hit;
            if (!World.LineTraceSingleByChannel(Hit,P+FVector(0,0,100),P-FVector(0,0,100),ECC_Pawn) ||
                !Member(Hit)) return false;
            Error=std::max(Error,std::abs(Hit.ImpactPoint.Z-P.Z));
            if (!World.SweepSingleByChannel(Hit,P+FVector(0,0,150),P+FVector(0,0,50),
                FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44.f,96.f)) ||
                !Member(Hit) || Hit.ImpactNormal.Z<.90 || Hit.Location.Z-P.Z<95. ||
                Hit.Location.Z-P.Z>100.) return false;
            ++Steps;
            A={X,Y};
        }
    }
    UE_LOG(LogTemp,Display,TEXT("PROVINCE_CONTACT terrain=%016llx sections=15 steps=%d grade=%.8f error_cm=%.6f"),
           static_cast<unsigned long long>(Stamp.Terrain),Steps,Grade,Error);
    return Current(Stamp) && Steps==292 && Error<=.05;
}
}
#endif
