#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CollisionQueryParams.h"
#include "StudioAdaptiveField.h"
#include "../CoastRunoff.h"
namespace WildwoodStudio {
struct FHydraulicReadback {
    int32 Vertices=0,Faces=0,RegionFaces=0,ProbeCount=0,ContactWet=0,Shallow=0;
    double WaterErrorCm=0.,GroundErrorCm=0.,ContactErrorCm=0.,GlobalAreaM2=0.,GlobalSteepM2=0.,GlobalGrade=0.;
    double LocalAreaM2=0.,LocalSteepM2=0.,LocalWetSteepM2=0.,LocalCrossSteepM2=0.,LocalGrade=0.;
    bool FilmABI=false;
};
inline bool HydraulicFilmReadback(UProceduralMeshComponent& Sea)
{
    auto* Mat=Cast<UMaterialInstanceDynamic>(Sea.GetMaterial(0));if(!Mat)return false;
    for(const TCHAR* Name:{TEXT("Runoff"),TEXT("SwellGain"),TEXT("SwashReach")}){
        float Value=-1.f;if(!Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(Name),Value)||!FMath::IsNearlyZero(Value,1.e-6f))return false;
    }
    FLinearColor Jet;if(!Mat->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("RiverJet")),Jet)||!FMath::IsNearlyZero(Jet.R)||!FMath::IsNearlyZero(Jet.G)||!FMath::IsNearlyZero(Jet.B))return false;
    return true;
}
// Exact live registered procedural section, not a second reconstruction of
// the source water positions. Geometry and material ABI readback precede
// independent sampled terrain collision and actual public water contact.
template<class Contact> bool ReadHydraulicSection(UProceduralMeshComponent& Sea,UPrimitiveComponent& Terrain,
    const FTransform& ActorFrame,const AdaptiveMesh& Mesh,const TerrainField& Field,const FVector2D& CenterM,
    bool Full,Contact CheckContact,FHydraulicReadback& Out)
{
    Out=FHydraulicReadback{};
    const auto* Section=Sea.GetProcMeshSection(0);
    if(!Sea.IsRegistered()||Sea.IsQueryCollisionEnabled()||!Terrain.IsPhysicsStateCreated()||!Section||
       Section->bEnableCollision||!Section->bSectionVisible||Section->ProcVertexBuffer.IsEmpty()||
       Section->ProcIndexBuffer.IsEmpty()||Section->ProcIndexBuffer.Num()%3)return false;
    Out.Vertices=Section->ProcVertexBuffer.Num();Out.Faces=Section->ProcIndexBuffer.Num()/3;
    Out.FilmABI=HydraulicFilmReadback(Sea);if(!Out.FilmABI)return false;
    TArray<FVector> Points;Points.Reserve(Out.Vertices);
    const FTransform SeaFrame=Sea.GetComponentTransform();
    const auto NativeQuery=[&](const FVector& Local){
        const double Extent=Mesh.HalfExtent(),X=Local.X*.01,Y=Local.Y*.01;
        if(FMath::Abs(X)>Extent+.00001||FMath::Abs(Y)>Extent+.00001)return AdaptiveQuery{};
        return Mesh.Query(FMath::Clamp(X,-Extent,Extent),FMath::Clamp(Y,-Extent,Extent));
    };
    for(const auto& Actual:Section->ProcVertexBuffer){
        const FVector Local=ActorFrame.InverseTransformPosition(SeaFrame.TransformPosition(Actual.Position));
        if(Local.ContainsNaN())return false;
        Points.Add(Local);
        if(!Full)continue;
        const auto Query=NativeQuery(Local);
        if(!Query.Valid||!Actual.Normal.IsNormalized()||Actual.Normal.Z<=0.)return false;
        const double Error=FMath::Abs(Local.Z-Query.WaterM*100.);
        Out.WaterErrorCm=FMath::Max(Out.WaterErrorCm,Error);
        if(Error>1.5||Query.WaterM<Query.HeightM-.0002||FMath::Abs(Actual.UV0.X+2.)>1.e-6||
            FMath::Abs(Actual.UV1.X-Coast::WetAreaGain(Query.DepthM))>.0002||FMath::Abs(Actual.UV2.X-Query.DepthM)>.001||
            FMath::Abs(int32(Actual.Color.R)-128)>1||FMath::Abs(int32(Actual.Color.G)-128)>1||
            FMath::Abs(int32(Actual.Color.B)-FMath::RoundToInt(FMath::Clamp(Query.DepthM/.11,0.,1.)*255.))>2||Actual.Color.A!=0)return false;
    }
    struct FHydraulicProbe {FVector Local;AdaptiveQuery Query;};
    TArray<FHydraulicProbe> Probes;
    for(int32 I=0;I<Section->ProcIndexBuffer.Num();I+=3){
        const auto A=Section->ProcIndexBuffer[I],B=Section->ProcIndexBuffer[I+1],C=Section->ProcIndexBuffer[I+2];
        if(A>=uint32(Points.Num())||B>=uint32(Points.Num())||C>=uint32(Points.Num()))return false;
        const FVector P0=Points[int32(A)],P1=Points[int32(B)],P2=Points[int32(C)],P=(P0+P1+P2)/3.;
        const FVector Cross=FVector::CrossProduct(P2-P0,P1-P0);
        if(Cross.Z<=0.||Cross.ContainsNaN())return false;
        const double Area=.5*Cross.Z*.0001,Grade=FMath::Sqrt(Cross.X*Cross.X+Cross.Y*Cross.Y)/Cross.Z;
        if(Full){Out.GlobalAreaM2+=Area;Out.GlobalGrade=FMath::Max(Out.GlobalGrade,Grade);if(Grade>1.)Out.GlobalSteepM2+=Area;}
        const bool InRegion=FMath::Abs(P.X*.01-CenterM.X)<=24.&&FMath::Abs(P.Y*.01-CenterM.Y)<=24.;
        if(!Full&&!InRegion)continue;
        const auto Q=NativeQuery(P);
        if(!Q.Valid||Q.WaterM<Q.HeightM-.0002)return false;
        const double Error=FMath::Abs(P.Z-Q.WaterM*100.);
        Out.WaterErrorCm=FMath::Max(Out.WaterErrorCm,Error);if(Error>1.5)return false;
        if(!InRegion)continue;
        ++Out.RegionFaces;Out.LocalAreaM2+=Area;Out.LocalGrade=FMath::Max(Out.LocalGrade,Grade);
        if(Grade>1.){
            Out.LocalSteepM2+=Area;
            if(Section->ProcVertexBuffer[int32(A)].UV2.X>.025&&Section->ProcVertexBuffer[int32(B)].UV2.X>.025&&Section->ProcVertexBuffer[int32(C)].UV2.X>.025)Out.LocalWetSteepM2+=Area;
        }
        const auto Stage=Field.SurfaceSample(P.X*.01,P.Y*.01);
        const double SourceGrade=FMath::Sqrt(Stage.MeshWaterStageDX*Stage.MeshWaterStageDX+Stage.MeshWaterStageDY*Stage.MeshWaterStageDY);
        const double Gx=-Cross.X/Cross.Z,Gy=-Cross.Y/Cross.Z;
        const double CrossGrade=SourceGrade>1.e-6?FMath::Abs(Gx*Stage.MeshWaterStageDY-Gy*Stage.MeshWaterStageDX)/SourceGrade:Grade;
        if(CrossGrade>1.)Out.LocalCrossSteepM2+=Area;
        Probes.Add({P,Q});
    }
    // Spread actual collision/contact probes across the whole signed region.
    // An empty dry region stays empty; it is never a reported water pass.
    const int32 Count=FMath::Min(32,Probes.Num());
    for(int32 I=0;I<Count;++I){
        const auto& P=Probes[I*Probes.Num()/Count];const auto& Q=P.Query;
        const FVector Floor=ActorFrame.TransformPosition(FVector(P.Local.X,P.Local.Y,Q.HeightM*100.));
        FHitResult Hit;
        if(!Terrain.LineTraceComponent(Hit,Floor+FVector(0,0,200.),Floor-FVector(0,0,200.),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=&Terrain)return false;
        const double GroundError=FVector::Dist(Floor,Hit.ImpactPoint);
        Out.GroundErrorCm=FMath::Max(Out.GroundErrorCm,GroundError);
        if(GroundError>1.5||!CheckContact(ActorFrame.TransformPosition(P.Local),Q,Out.ContactErrorCm))return false;
        ++Out.ProbeCount;if(Q.DepthM>.025)++Out.ContactWet;else ++Out.Shallow;
    }
    return true;
}
}
#endif
