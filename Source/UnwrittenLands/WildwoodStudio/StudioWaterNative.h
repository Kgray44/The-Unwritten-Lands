#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "StudioRapids.h"
#include "../CoastRunoff.h"
namespace WildwoodStudio {
inline constexpr int32 HydraulicSectionCount=3;
inline constexpr const TCHAR* HydraulicSectionRole(int32 Role){return Role==0?TEXT("ordinary"):Role==1?TEXT("rapid"):TEXT("shallow_edge");}
inline const std::vector<std::uint32_t>& HydraulicSectionIndices(const RapidGeometry& Geometry,int32 Role){
    return Role==0?Geometry.OrdinaryIndices:Role==1?Geometry.RapidIndices:Geometry.RapidEdgeIndices;
}
// Independent sections share the exact physical source mesh. Each local
// index is a compact remap, never a copied face or a second wet surface.
struct FHydraulicSectionMap {
    TArray<uint32> SourceVertices;
    TArray<int32> LocalIndices;
};
inline bool MakeHydraulicSectionMap(const WaterMesh& Source,const std::vector<std::uint32_t>& Indices,FHydraulicSectionMap& Out,bool OptionalEmptyShallow=false){
    Out=FHydraulicSectionMap{};
    // A physically classified shallow edge is optional, unlike ordinary or
    // true rapid. Preserve exact empty slot; never fabricate geometry.
    if(Indices.empty())return OptionalEmptyShallow;
    if(Indices.size()%3||Indices.size()>std::size_t(MAX_int32)||Source.Vertices.size()>std::size_t(MAX_int32))return false;
    TArray<int32> Remap;Remap.Init(INDEX_NONE,int32(Source.Vertices.size()));
    Out.LocalIndices.Reserve(int32(Indices.size()));
    for(const uint32 SourceIndex:Indices){
        if(SourceIndex>=uint32(Remap.Num()))return false;
        auto& LocalIndex=Remap[int32(SourceIndex)];
        if(LocalIndex==INDEX_NONE){LocalIndex=Out.SourceVertices.Num();Out.SourceVertices.Add(SourceIndex);}
        Out.LocalIndices.Add(LocalIndex);
    }
    return true;
}
inline bool VerifyHydraulicSectionSource(UProceduralMeshComponent& Component,int32 Role,const WaterMesh& Source,
                                          const FHydraulicSectionMap& Expected){
    const auto* Actual=Component.GetProcMeshSection(Role);
    if(!Actual||!Actual->bSectionVisible||Actual->bEnableCollision||Actual->ProcVertexBuffer.Num()!=Expected.SourceVertices.Num()||
       Actual->ProcIndexBuffer.Num()!=Expected.LocalIndices.Num())return false;
    for(int32 I=0;I<Actual->ProcIndexBuffer.Num();++I)if(Actual->ProcIndexBuffer[I]!=uint32(Expected.LocalIndices[I]))return false;
    for(int32 I=0;I<Actual->ProcVertexBuffer.Num();++I){
        const auto& A=Actual->ProcVertexBuffer[I];const auto& P=Source.Vertices[Expected.SourceVertices[I]];
        if(FVector::Dist(A.Position,FVector(P.X*100.,P.Y*100.,P.Z*100.))>.0001||FMath::Abs(A.UV2.X-P.Depth)>.0001||FMath::Abs(A.UV2.Y)>1.e-6)return false;
    }
    return true;
}
inline bool BindHydraulicSections(UProceduralMeshComponent& Component,const WaterMesh& Source,const RapidGeometry& Geometry,
                                  int32& SubmittedVertices,int32& SubmittedFaces){
    SubmittedVertices=SubmittedFaces=0;
    if(Source.Faces==0||Geometry.Faces.size()!=Source.Faces||Geometry.UnsupportedFaceCount!=0||
       !Geometry.UnsupportedIndices.empty()||Geometry.OrdinaryIndices.size()+Geometry.RapidIndices.size()+Geometry.RapidEdgeIndices.size()!=Source.Indices.size())return false;
    for(int32 Role=0;Role<HydraulicSectionCount;++Role){
        FHydraulicSectionMap Expected;
        if(!MakeHydraulicSectionMap(Source,HydraulicSectionIndices(Geometry,Role),Expected,Role==2))return false;
        TArray<FVector> Pos,Normals;TArray<FVector2D> UV,Area,DepthRole;TArray<FLinearColor> Tints;TArray<FProcMeshTangent> Axes;
        Pos.Reserve(Expected.SourceVertices.Num());Normals.Reserve(Expected.SourceVertices.Num());UV.Reserve(Expected.SourceVertices.Num());
        Area.Reserve(Expected.SourceVertices.Num());DepthRole.Reserve(Expected.SourceVertices.Num());Tints.Reserve(Expected.SourceVertices.Num());Axes.Reserve(Expected.SourceVertices.Num());
        for(const uint32 Index:Expected.SourceVertices){
            const auto& P=Source.Vertices[Index];const FVector N(P.NX,P.NY,P.NZ);
            Pos.Emplace(P.X*100.,P.Y*100.,P.Z*100.);Normals.Add(N);
            // Native section ID supplies geometric role. Preserve every
            // existing material channel, including UV2.y=0; neutral RG, true
            // depth and A=0. No transport or shader role effect is solved.
            UV.Emplace(-2.,0.);Area.Emplace(Coast::WetAreaGain(P.Depth),1.);DepthRole.Emplace(P.Depth,0.);
            Tints.Emplace(.5f,.5f,float(FMath::Clamp(P.Depth/.11,0.,1.)),0.f);
            const auto Axis=FVector::VectorPlaneProject(FVector::ForwardVector,N).GetSafeNormal();
            Axes.Emplace(Axis.IsNearlyZero()?FVector::RightVector:Axis,false);
        }
        Component.CreateMeshSection_LinearColor(Role,Pos,Expected.LocalIndices,Normals,UV,Area,DepthRole,{},Tints,Axes,false);
        if(!VerifyHydraulicSectionSource(Component,Role,Source,Expected))return false;
        const auto* Actual=Component.GetProcMeshSection(Role);SubmittedVertices+=Actual->ProcVertexBuffer.Num();SubmittedFaces+=Actual->ProcIndexBuffer.Num()/3;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HYDRAULIC_ROLE section=%d role=%s vertices=%d faces=%d source_indices=1 collision=0 actual_section=1 flow_solved=0"),
            Role,HydraulicSectionRole(Role),Actual->ProcVertexBuffer.Num(),Actual->ProcIndexBuffer.Num()/3);
    }
    return Component.GetNumSections()==HydraulicSectionCount&&SubmittedFaces==int32(Source.Faces);
}
}
