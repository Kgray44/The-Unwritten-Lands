#pragma once
#include "ClovirenBladeTopology.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace WildwoodStudio::Ecology::ClovirenBladeConformNative
{
// Source-only optional actual UE adapter. Caller must independently prove full
// vendor graph has no existing UV1 consumers, exact source/derivative packages,
// and fresh native material/mesh readback before any use. No owner default.
#if WITH_EDITOR
inline bool AddPrivateBladeOrdinalUV(FMeshDescription& MD,const std::vector<ClovirenBladeTopology::P>& Roots,unsigned ExpectedTriangles)
{
    namespace T=ClovirenBladeTopology;namespace G=ClovirenBladeConform;
    if(unsigned(MD.Triangles().Num())!=ExpectedTriangles)return false;
    FStaticMeshAttributes A(MD);auto UV=A.GetVertexInstanceUVs();
    if(UV.GetNumChannels()!=1)return false;
    std::vector<T::Triangle> Positions;std::vector<FTriangleID> Ids;
    Positions.reserve(ExpectedTriangles);Ids.reserve(ExpectedTriangles);
    for(const FTriangleID Id:MD.Triangles().GetElementIDs()){
        const auto VI=MD.GetTriangleVertexInstances(Id);if(VI.Num()!=3)return false;T::Triangle Tri{};
        for(int32 I=0;I<3;++I){const auto P=MD.GetVertexPosition(MD.GetVertexInstanceVertex(VI[I]));Tri[std::size_t(I)]={double(P.X),double(P.Y),double(P.Z)};}
        Positions.push_back(Tri);Ids.push_back(Id);
    }
    const auto Ord=T::Assign(Positions,Roots);if(Ord.size()!=Ids.size())return false;
    TMap<FVertexInstanceID,unsigned> Owners;
    for(std::size_t I=0;I<Ids.size();++I)for(const auto V:MD.GetTriangleVertexInstances(Ids[I])){
        if(const unsigned* Prev=Owners.Find(V)){if(*Prev!=Ord[I])return false;}else Owners.Add(V,Ord[I]);
    }
    if(Owners.Num()!=MD.VertexInstances().Num())return false;
    TMap<FVertexInstanceID,FVector2f> OriginalUV;
    for(const auto& Row:Owners)OriginalUV.Add(Row.Key,UV.Get(Row.Key,0));
    // Exact direct mutation of the DUPLICATED MeshDescription, not a
    // GeometryScript re-export that could repack or regenerate attributes.
    UV.SetNumChannels(2);
    for(const auto& Row:Owners)UV.Set(Row.Key,1,FVector2f(float(Row.Value),G::OrdinalMarker));
    for(const auto& Row:Owners){const auto Old=UV.Get(Row.Key,0),New=UV.Get(Row.Key,1);
        if(Old!=OriginalUV.FindChecked(Row.Key)||G::DecodeOrdinal(New.X,New.Y)!=Row.Value)return false;}
    return true;
}
#endif
inline bool PrepareCustomData(UInstancedStaticMeshComponent& Batch)
{
    // Must be called on an empty privately owned trial component.
    if(Batch.GetInstanceCount()!=0||Batch.IsRegistered())return false;
    Batch.SetNumCustomDataFloats(int32(ClovirenBladeConform::CustomFloats));
    return Batch.NumCustomDataFloats==int32(ClovirenBladeConform::CustomFloats);
}
inline bool UploadAndReadBack(UInstancedStaticMeshComponent& Batch,int32 Instance,const ClovirenBladeConform::Seat& S)
{
    namespace G=ClovirenBladeConform;
    if(!S.Valid||Instance<0||Instance>=Batch.GetInstanceCount()||Batch.NumCustomDataFloats!=int32(G::CustomFloats))return false;
    if(!Batch.SetCustomData(Instance,MakeArrayView(S.Data.data(),int32(S.Data.size())),false))return false;
    const int32 Begin=Instance*int32(G::CustomFloats);
    if(!Batch.PerInstanceSMCustomData.IsValidIndex(Begin+int32(G::CustomFloats)-1))return false;
    for(unsigned I=0;I<G::CustomFloats;++I)if(Batch.PerInstanceSMCustomData[Begin+int32(I)]!=S.Data[I])return false;
    return true;
}
inline bool ActualPhysicalRootWitness(UInstancedStaticMeshComponent& Batch,int32 Instance,UPrimitiveComponent& Surface,
                                     const AuthoredGrassFamily::Source& Source,const ClovirenBladeConform::Seat& S,double* MaxHitCM=nullptr)
{
    namespace G=ClovirenBladeConform;
    FTransform Actual;const FTransform Frame=Surface.GetComponentTransform();
    if(!S.Valid||Source.Roots.size()!=S.RootGround.size()||!Batch.GetInstanceTransform(Instance,Actual,false)||
       !Frame.GetScale3D().Equals(FVector::OneVector,.000001)||!Frame.TransformVectorNoScale(FVector::UpVector).Equals(FVector::UpVector,.000001)||
       !Actual.GetScale3D().Equals(FVector::OneVector,.000001))return false;
    double Max=0.;
    for(unsigned I=0;I<S.RootCount;++I){
        const auto& R=Source.Roots[I];const auto& Q=S.RootGround[I];
        const FVector P=Frame.TransformPosition(Actual.TransformPosition(FVector(100.*R.X,100.*R.Y,100.*R.Z)))+FVector(0.,0.,G::DecodeWorldZM(S,I)*100.);
        const FVector Expected=Frame.TransformPosition(FVector(100.*Q.X,100.*Q.Y,100.*Q.Z));
        FHitResult Hit;
        if(FVector::Dist(P,Expected)>.001||
           !Surface.LineTraceComponent(Hit,P+FVector(0,0,20.),P-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)||
           FVector::Dist(Hit.ImpactPoint,P)>.81)return false;
        Max=FMath::Max(Max,FVector::Dist(Hit.ImpactPoint,P));
    }
    if(MaxHitCM)*MaxHitCM=Max;
    // This proves CPU owner/actual trace and custom-data bytes, never that the
    // Nanite vertex shader consumed them. Actual GPU calm root and gust tip
    // image/readback must be separate and positive before promotion.
    return true;
}
}
