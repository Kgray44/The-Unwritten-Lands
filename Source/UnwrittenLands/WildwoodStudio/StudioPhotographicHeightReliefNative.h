#pragma once
#include "StudioPhotographicHeightRelief.h"
#include "StudioDuffBedsScope.h"
#include "Misc/CommandLine.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace WildwoodStudio::PhotographicRelief {
// Candidate owner seam only. Not wired into default generation or menu.
// Future isolated native route must verify private scope, true source material,
// physical surface, actual receiver contacts and bounded resident scene first.
inline constexpr TCHAR SourceFieldSHA1[]=TEXT("bc9dcd8268ce59af84a054e71f0a47dc63ca7735");
inline bool CandidateScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Line=FCommandLine::Get();FString Dir;
    return DuffBedsScope(Line)&&FParse::Param(Line,TEXT("StudioPhotographicReliefTrial"))&&FParse::Param(Line,TEXT("StudioDuffBedsMaterial"))&&
        FParse::Value(Line,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-DuffBeds-PhotoRelief-"));
#else
    return false;
#endif
}
struct NativeHeightField{
    TArray<uint8> Bytes;
    bool ReadExactPrivateField(const FString& Path){
        if(!CandidateScope()||!FPaths::IsSamePath(Path,FPaths::ProjectSavedDir()/TEXT("StudioPhotographicReliefHeight16.raw")))return false;
        TArray<uint8> Raw;
        if(!FFileHelper::LoadFileToArray(Raw,*Path)||Raw.Num()!=8388608||
            !FSHA1::HashBuffer(Raw.GetData(),Raw.Num()).ToString().Equals(SourceFieldSHA1,ESearchCase::IgnoreCase))return false;
        Bytes=MoveTemp(Raw);return true;
    }
    double Sample(double U,double V)const{
        if(Bytes.Num()!=8388608||!std::isfinite(U+V)||U<0.||U>=1.||V<0.||V>=1.)return -1.;
        const int32 X=int32(U*2048.),Y=int32(V*2048.),I=(Y*2048+X)*2;
        return double(uint16(Bytes[I])|(uint16(Bytes[I+1])<<8))/65535.;
    }
};
// World owner supplies only already approved exact terrain sampler/clearance;
// native caller must obtain actual physical terrain seats at vertex & midpoint.
// No collision body, owner/gameplay save, nav, terrain mesh or water mutation.
inline UProceduralMeshComponent* SubmitCandidate(AActor& Actor,UPrimitiveComponent& Physical,const std::vector<Patch>& Patches,UMaterialInterface& PrivateDuffMaterial){
    if(!CandidateScope()||Patches.empty()||Patches.size()>NearPatchCap||
      PrivateDuffMaterial.GetPathName()!=TEXT("/Game/Foundry/StudioTerrain/DuffBeds/MI_WildwoodStudioGroundDuffBeds.MI_WildwoodStudioGroundDuffBeds"))return nullptr;
    TArray<FVector> Pos,Normals;TArray<FVector2D> UV;TArray<int32> Tri;TArray<FLinearColor> Color;TArray<FProcMeshTangent> Tangents;
    const auto Frame=Physical.GetComponentTransform();
    for(const auto& Entry: Patches){
        if(Entry.Indices.empty()||Entry.Indices.size()%3||Entry.MaxRise>MaxRiseM+.000001||Entry.Vertices.size()>(Steps+1)*(Steps+1))return nullptr;
        const int32 Begin=Pos.Num();
        for(const auto& V:Entry.Vertices){
            if(!std::isfinite(V.X+V.Y+V.Z+V.ActualFloor)||V.Z-V.ActualFloor<0.||V.Z-V.ActualFloor>MaxRiseM+.000001)return nullptr;
            const FVector Local(V.X*100.,V.Y*100.,V.ActualFloor*100.);const FVector World=Frame.TransformPosition(Local);
            FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(PhotoDuffSurface),false);
            if(!Physical.LineTraceComponent(Hit,World+FVector(0,0,5.),World-FVector(0,0,5.),Params)||FVector::Dist(Hit.ImpactPoint,World)>.4)return nullptr;
            Pos.Emplace(V.X*100.,V.Y*100.,V.Z*100.);UV.Emplace(V.U,V.V);Color.Emplace(float(V.Moisture),float(V.Canopy),float(V.Rock),float(V.Exposure));
        }
        for(const unsigned I:Entry.Indices){if(I>=Entry.Vertices.size())return nullptr;Tri.Add(Begin+int32(I));}
    }
    if(Tri.Num()/3>int32(TriangleCap))return nullptr;
    // Indexed O(vertices+triangles) normal accumulation. UE's stock
    // ProceduralMesh overlap search is quadratic for this many vertices.
    Normals.Init(FVector::ZeroVector,Pos.Num());Tangents.Reserve(Pos.Num());
    for(int32 I=0;I<Tri.Num();I+=3){
        const int32 A=Tri[I],B=Tri[I+1],C=Tri[I+2];
        const FVector N=FVector::CrossProduct(Pos[B]-Pos[C],Pos[A]-Pos[C]);
        if(!FMath::IsFinite(N.Z)||N.Z<=0.)return nullptr;
        Normals[A]+=N;Normals[B]+=N;Normals[C]+=N;
    }
    for(auto& N:Normals){N=N.IsNearlyZero()?FVector::UpVector:N.GetSafeNormal();Tangents.Emplace(FVector(1.,0.,-N.X/N.Z).GetSafeNormal(),false);}
    for(int32 I:Tri)if(!Normals.IsValidIndex(I)||Normals[I].Z<=.5)return nullptr;
    auto* Mesh=NewObject<UProceduralMeshComponent>(&Actor,NAME_None,RF_Transient|RF_DuplicateTransient);
    if(!Mesh)return nullptr;
    Actor.AddInstanceComponent(Mesh);Mesh->SetupAttachment(&Physical);Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetGenerateOverlapEvents(false);Mesh->SetCanEverAffectNavigation(false);Mesh->SetCastShadow(true);
    Mesh->CreateMeshSection_LinearColor(0,Pos,Tri,Normals,UV,Color,Tangents,false,false);
    Mesh->SetMaterial(0,&PrivateDuffMaterial);Mesh->RegisterComponent();
    const auto* Section=Mesh->GetProcMeshSection(0);
    if(!Mesh->IsRegistered()||!Section||Section->ProcVertexBuffer.Num()!=Pos.Num()||Section->ProcIndexBuffer.Num()!=Tri.Num()||Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Mesh->CanEverAffectNavigation()){
        Actor.RemoveInstanceComponent(Mesh);Mesh->DestroyComponent();return nullptr;
    }
    for(const auto& Entry:Patches){UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_PATCH id=%016llx parent=%016llx parent_kind=%u x_m=%.6f y_m=%.6f triangles=%d envelope_m2=%.6f max_rise_m=%.6f"),static_cast<unsigned long long>(Entry.Anchor.Id),static_cast<unsigned long long>(Entry.Anchor.ParentId),Entry.Anchor.ParentKind,Entry.Anchor.X,Entry.Anchor.Y,int32(Entry.Indices.size()/3),Entry.SurfaceEnvelopeM2,Entry.MaxRise);}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_CANDIDATE actual_component=1 vertices=%d triangles=%d patches=%d no_collision=1 no_navigation=1 exact_material=%s"),Pos.Num(),Tri.Num()/3,int32(Patches.size()),*PrivateDuffMaterial.GetPathName());
    return Mesh;
}
}
