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
#include "StudioGroundNative.h"
#include "ForestArt.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/Float16.h"
#include "UObject/StrongObjectPtr.h"

namespace WildwoodStudio::PhotographicRelief {
// Explicit disposable diagnostic, never normal gameplay or menu authority.
inline constexpr TCHAR SourceFieldSHA1[]=TEXT("bc9dcd8268ce59af84a054e71f0a47dc63ca7735");
inline bool WitnessScope(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Line=FCommandLine::Get();FString Dir;
    return DuffBedsScope(Line)&&FParse::Param(Line,TEXT("StudioPhotographicReliefWitness"))&&FParse::Param(Line,TEXT("StudioDuffBedsMaterial"))&&!FParse::Param(Line,TEXT("StudioDuffBedsGeometry"))&&
        FParse::Value(Line,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-DuffBeds-PhotoRelief-"));
#else
    return false;
#endif
}
inline constexpr TCHAR RebasedMaterialPath[]=TEXT("/Game/Foundry/StudioTerrain/PhotoReliefUV/M_WildwoodStudioGroundPhotoReliefUV.M_WildwoodStudioGroundPhotoReliefUV");
inline const TCHAR* ActiveRebasedMaterial(){return FParse::Param(FCommandLine::Get(),TEXT("StudioDuffTileableRockTrial"))?DuffTileablePhotoMaster:RebasedMaterialPath;}
inline const TCHAR* ActiveBaseMaterial(){return FParse::Param(FCommandLine::Get(),TEXT("StudioDuffTileableRockTrial"))?DuffTileableMaster:TEXT("/Game/Foundry/StudioTerrain/DuffBeds/MI_WildwoodStudioGroundDuffBeds.MI_WildwoodStudioGroundDuffBeds");}
inline bool CandidateScope(){return WitnessScope()&&FParse::Param(FCommandLine::Get(),TEXT("StudioPhotographicReliefTrial"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioPhotographicReliefUVRebase"));}
inline bool SamePBR(UMaterialInterface& Base,UMaterialInterface& Derivative){
    for(const TCHAR* Layer:{TEXT("Soil"),TEXT("Moss"),TEXT("Leaf"),TEXT("Needle"),TEXT("Rock")})for(const TCHAR* Suffix:{TEXT("Base"),TEXT("Normal"),TEXT("ORH")}){
        const FHashedMaterialParameterInfo Key(FName(*(FString(Layer)+Suffix)));
        UTexture* A=nullptr;UTexture* B=nullptr;
        if(!Base.GetTextureParameterValue(Key,A)||!Derivative.GetTextureParameterValue(Key,B)||!A||A!=B)return false;
    }
    for(const TCHAR* Name:{TEXT("StudioBlendStrength"),TEXT("StudioHeightBlend"),TEXT("StudioWetResponse"),TEXT("StudioDuffBeds")}){
        float A=0.f,B=0.f;const FHashedMaterialParameterInfo Key(Name);
        if(!Base.GetScalarParameterValue(Key,A)||!Derivative.GetScalarParameterValue(Key,B)||!FMath::IsNearlyEqual(A,B,.000001f))return false;
    }
    return true;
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
    if(!CandidateScope()||Patches.size()!=1||PrivateDuffMaterial.GetPathName()!=ActiveRebasedMaterial())return nullptr;
    // The dense 3cm grid cannot store large absolute UV0 in the engine's
    // default binary16 procedural render vertex buffer. Keep local UV0
    // near zero and reconstruct the exact original absolute coordinate
    // inside the unchanged photographic PBR graph via per-patch uniform.
    const FVector2D Origin(Patches.front().Anchor.X*.5,Patches.front().Anchor.Y*.5);
    double MaxHalfUVError=0.;
    auto* Material=UMaterialInstanceDynamic::Create(&PrivateDuffMaterial,&Actor);
    if(!Material)return nullptr;
    Material->SetVectorParameterValue(TEXT("ReliefUVOrigin"),FLinearColor(float(Origin.X),float(Origin.Y),0.f,0.f));
    FLinearColor OriginRead;
    if(!Material->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("ReliefUVOrigin")),OriginRead)||
       !FMath::IsNearlyEqual(double(OriginRead.R),Origin.X,.00001)||!FMath::IsNearlyEqual(double(OriginRead.G),Origin.Y,.00001))return nullptr;
    TArray<FVector> Pos,Normals;TArray<FVector2D> UV,Metres;TArray<int32> Tri;TArray<FLinearColor> Color;TArray<FProcMeshTangent> Tangents;
    const auto Frame=Physical.GetComponentTransform();
    double MaxNativeSeatDeltaCm=0.;
    for(const auto& Entry: Patches){
        if(Entry.Indices.empty()||Entry.Indices.size()%3||Entry.MaxRise>MaxRiseM+.000001||Entry.Vertices.size()>(Steps+1)*(Steps+1))return nullptr;
        const int32 Begin=Pos.Num();
        for(const auto& V:Entry.Vertices){
            if(!std::isfinite(V.X+V.Y+V.Z+V.ActualFloor)||V.Z-V.ActualFloor<0.||V.Z-V.ActualFloor>MaxRiseM+.000001)return nullptr;
            const FVector Local(V.X*100.,V.Y*100.,V.ActualFloor*100.);const FVector World=Frame.TransformPosition(Local);
            FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(PhotoDuffSurface),false);
            if(!Physical.LineTraceComponent(Hit,World+FVector(0,0,5.),World-FVector(0,0,5.),Params)||FVector::Dist(Hit.ImpactPoint,World)>.4)return nullptr;
            MaxNativeSeatDeltaCm=FMath::Max(MaxNativeSeatDeltaCm,FVector::Dist(Hit.ImpactPoint,World));
            const FVector ActualLocal=Frame.InverseTransformPosition(Hit.ImpactPoint);
            Pos.Emplace(V.X*100.,V.Y*100.,ActualLocal.Z+(V.Z-V.ActualFloor)*100.);UV.Emplace(V.U-Origin.X,V.V-Origin.Y);
            const FVector2D LocalUV=UV.Last();
            if(FMath::Abs(LocalUV.X)>.300001||FMath::Abs(LocalUV.Y)>.300001)return nullptr;
            const double HalfU=double(FFloat16(float(LocalUV.X)).GetFloat())+double(OriginRead.R);
            const double HalfV=double(FFloat16(float(LocalUV.Y)).GetFloat())+double(OriginRead.G);
            MaxHalfUVError=FMath::Max(MaxHalfUVError,FMath::Max(FMath::Abs(HalfU-V.U),FMath::Abs(HalfV-V.V)));
            if(MaxHalfUVError>.00015)return nullptr;
            Metres.Emplace(V.X,V.Y);Color.Emplace(float(V.Moisture),float(V.Canopy),float(V.Rock),float(V.Exposure));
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
    Mesh->CreateMeshSection_LinearColor(0,Pos,Tri,Normals,UV,Metres,{},{},Color,Tangents,false,false);
    Mesh->SetMaterial(0,Material);Mesh->RegisterComponent();
    const auto* Section=Mesh->GetProcMeshSection(0);
    if(!Mesh->IsRegistered()||!Section||Section->ProcVertexBuffer.Num()!=Pos.Num()||Section->ProcIndexBuffer.Num()!=Tri.Num()||Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Mesh->CanEverAffectNavigation()||Mesh->GetGenerateOverlapEvents()||Mesh->GetMaterial(0)!=Material){
        Actor.RemoveInstanceComponent(Mesh);Mesh->DestroyComponent();return nullptr;
    }
    for(int32 I=0;I<Pos.Num();++I){
        const auto& V=Section->ProcVertexBuffer[I];
        if(!V.Position.Equals(Pos[I],.001)||!V.UV0.Equals(UV[I],.00001)||!V.UV1.Equals(Metres[I],.00001)){
            Actor.RemoveInstanceComponent(Mesh);Mesh->DestroyComponent();return nullptr;
        }
    }
    for(int32 I=0;I<Tri.Num();++I)if(Section->ProcIndexBuffer[I]!=unsigned(Tri[I])){
        Actor.RemoveInstanceComponent(Mesh);Mesh->DestroyComponent();return nullptr;
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_UV_REBASE id=%016llx origin=%.6f,%.6f max_half_uv_error=%.9f max_world_error_cm=%.6f local_uv_bound=.300001 scalar_origin_readback=1 exact_material=%s"),
        static_cast<unsigned long long>(Patches.front().Anchor.Id),double(OriginRead.R),double(OriginRead.G),MaxHalfUVError,MaxHalfUVError*200.,*PrivateDuffMaterial.GetPathName());
    for(const auto& Entry:Patches){UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_PATCH id=%016llx parent=%016llx parent_kind=%u x_m=%.6f y_m=%.6f triangles=%d envelope_m2=%.6f max_rise_m=%.6f"),static_cast<unsigned long long>(Entry.Anchor.Id),static_cast<unsigned long long>(Entry.Anchor.ParentId),Entry.Anchor.ParentKind,Entry.Anchor.X,Entry.Anchor.Y,int32(Entry.Indices.size()/3),Entry.SurfaceEnvelopeM2,Entry.MaxRise);}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_CANDIDATE actual_component=1 vertices=%d triangles=%d patches=%d no_collision=1 no_navigation=1 exact_buffer=1 native_vertex_seats=%d max_native_seat_delta_cm=%.6f exact_material=%s"),Pos.Num(),Tri.Num()/3,int32(Patches.size()),Pos.Num(),MaxNativeSeatDeltaCm,*PrivateDuffMaterial.GetPathName());
    return Mesh;
}

// Per-world opt-in owner. Entries are copied only AFTER real successful native
// tile registration and count reconciliation. Cache no default-world data.
struct FOwner{
    bool Active=false,Witness=false,Settled=false;
    double Next=0.;
    FVector2D LastFocus=FVector2D(1.e8,1.e8);
    TWeakObjectPtr<UMaterialInterface> ExactMaterial;
    TStrongObjectPtr<UMaterialInterface> ReliefMaterial;
    NativeHeightField Field;
    using FPhysicalMap=TMap<FIntPoint,std::vector<ForestArt::Placement>>;
    FPhysicalMap Near,Far;
    struct FResident{Candidate Anchor;TWeakObjectPtr<UProceduralMeshComponent> Mesh;unsigned Faces=0;};
    TMap<uint64,FResident> Resident;
    TSet<uint64> Attempted;
    unsigned Selected=0,Rejected=0,Retired=0,Registered=0;

    bool Begin(AActor& Actor,UMaterialInterface& Ground){
        const bool Trial=FParse::Param(FCommandLine::Get(),TEXT("StudioPhotographicReliefTrial"));
        const bool Check=FParse::Param(FCommandLine::Get(),TEXT("StudioPhotographicReliefWitness"));
        if(!Trial&&!Check)return true;
        if(!WitnessScope()||!Actor.HasAuthority()||!Actor.GetWorld()||Actor.GetWorld()->GetNetMode()!=NM_Standalone||
           Ground.GetPathName()!=ActiveBaseMaterial())return false;
        Witness=true;ExactMaterial=&Ground;
        if(!Trial){Settled=true;UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_CONTROL exact_material=%s source_geometry=0"),*Ground.GetPathName());return true;}
        if(!CandidateScope()||!Field.ReadExactPrivateField(FPaths::ProjectSavedDir()/TEXT("StudioPhotographicReliefHeight16.raw")))return false;
        auto* Derivative=LoadObject<UMaterialInterface>(nullptr,ActiveRebasedMaterial());
        if(!Derivative||Derivative->GetPathName()!=ActiveRebasedMaterial()||!SamePBR(Ground,*Derivative))return false;
        ReliefMaterial.Reset(Derivative);Active=true;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_UV_ADMISSION material=%s original_pbr_texture_count=15 original_scalar_count=4 local_uv=1 source_unchanged=1"),ActiveRebasedMaterial());
        UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_ADMISSION source_sha1=%s bytes=%d source_relative=1 authored_max_m=%.6f material=%s near_cap=%u triangle_cap=%u physical_terrain_mutation=0"),
            SourceFieldSHA1,Field.Bytes.Num(),MaxRiseM,*Ground.GetPathName(),NearPatchCap,TriangleCap);
        return true;
    }
    void Remember(FIntPoint Key,bool Canopy,const ForestArt::TilePlan& Plan){
        if(!Active)return;
        auto& Items=(Canopy?Far:Near).FindOrAdd(Key);
        Items.clear();
        for(const auto& P:Plan.Items)if(P.Interaction==ForestArt::Contact::Trunk||P.Interaction==ForestArt::Contact::Obstacle)Items.push_back(P);
    }
    void Remove(AActor& Actor,uint64 Id){
        if(auto* Entry=Resident.Find(Id)){
            if(auto* Mesh=Entry->Mesh.Get()){Actor.RemoveInstanceComponent(Mesh);Mesh->DestroyComponent();}
            Resident.Remove(Id);++Retired;
            UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_RETIRE id=%016llx remaining=%d"),static_cast<unsigned long long>(Id),Resident.Num());
        }
    }
    void Forget(AActor& Actor,FIntPoint Key,bool Canopy){
        if(!Active)return;
        (Canopy?Far:Near).Remove(Key);
        TArray<uint64> RemoveIds;
        for(const auto& E:Resident)if(FMath::Abs(E.Value.Anchor.TX-Key.X)<=1&&FMath::Abs(E.Value.Anchor.TY-Key.Y)<=1)RemoveIds.Add(E.Key);
        for(uint64 Id:RemoveIds){Remove(Actor,Id);Attempted.Remove(Id);}
        Settled=false;
    }
    bool TileHalo(double X,double Y)const{
        if(!std::isfinite(X+Y)||std::abs(X)>=256.||std::abs(Y)>=256.)return false;
        const int32 TX=int32(std::floor(X/16.)),TY=int32(std::floor(Y/16.));
        for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX){
            const FIntPoint K(TX+DX,TY+DY);
            if(!Near.Contains(K)||!Far.Contains(K))return false;
        }
        return true;
    }
    template<class Sampler>
    void Advance(AActor& Actor,UPrimitiveComponent& Physical,const FVector2D& Focus,const FVector2D& Spawn,double SpawnYaw,double Now,uint64 Seed,const Sampler& Sample){
        if(!Active||Now<Next)return;
        Next=Now+.25;Settled=false;
        if(!ExactMaterial.IsValid()||!ReliefMaterial.IsValid()||!CandidateScope())return;
        if(FVector2D::DistSquared(Focus,LastFocus)>FMath::Square(1.5)){Attempted.Reset();LastFocus=Focus;}
        std::vector<ForestArt::Placement> Obstacles;
        std::vector<Shelter> Shelters;
        const auto Gather=[&](const FPhysicalMap& Map){
            for(const auto& Cell:Map)for(const auto& P:Cell.Value){
                if(std::hypot(P.X-Focus.X,P.Y-Focus.Y)>NearM+10.)continue;
                Obstacles.push_back(P);
                const unsigned Kind=P.Kind==ForestArt::Role::Stump?3u:ForestArt::DeadfallRole(P.Kind)?2u:P.Interaction==ForestArt::Contact::Trunk?1u:0u;
                if(Kind&&P.Id)Shelters.push_back({P.Id,Kind,P.X,P.Y,std::max(P.HeelRadiusM,std::hypot(P.HalfLengthM,P.HalfWidthM))});
            }
        };Gather(Near);Gather(Far);
        const double Yaw=FMath::DegreesToRadians(SpawnYaw);
        const FVector2D Fwd(FMath::Cos(Yaw),FMath::Sin(Yaw));
        const auto Clear=[&](double X,double Y,double Radius){
            if(!TileHalo(X,Y))return false;
            const FVector2D D=FVector2D(X,Y)-Spawn;
            if(D.SizeSquared()<FMath::Square(2.+Radius)||
                (FVector2D::DotProduct(D,Fwd)>-Radius&&FVector2D::DotProduct(D,Fwd)<12.+Radius&&FMath::Abs(Fwd.X*D.Y-Fwd.Y*D.X)<.80+Radius))return false;
            ForestArt::Placement Loose;Loose.X=X;Loose.Y=Y;Loose.HeelRadiusM=Radius;
            for(const auto& Old:Obstacles)if(ForestArt::PhysicalConflict(Loose,Old))return false;
            return true;
        };
        const auto Wanted=SelectNearby(Seed,Focus.X,Focus.Y,Sample,Clear,Shelters);
        Selected=unsigned(Wanted.size());
        TSet<uint64> Desired;for(const auto& A:Wanted)Desired.Add(A.Id);
        TArray<uint64> Away;for(const auto& E:Resident)if(!Desired.Contains(E.Key))Away.Add(E.Key);
        for(uint64 Id:Away){Remove(Actor,Id);Attempted.Remove(Id);}
        for(const auto& A:Wanted){
            if(Resident.Contains(A.Id)||Attempted.Contains(A.Id))continue;
            Attempted.Add(A.Id);
            const double Started=FPlatformTime::Seconds();
            auto P=Build(A,Sample,Clear,[&](double U,double V){return Field.Sample(U,V);});
            const unsigned Faces=unsigned(P.Indices.size()/3);
            UProceduralMeshComponent* Mesh=nullptr;
            if(Faces){std::vector<Patch> One;One.push_back(std::move(P));Mesh=SubmitCandidate(Actor,Physical,One,*ReliefMaterial.Get());}
            if(Mesh){Resident.Add(A.Id,FResident{A,Mesh,Faces});++Registered;}
            else{++Rejected;UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_REJECT id=%016llx portable_faces=%u native_registered=0"),
                static_cast<unsigned long long>(A.Id),Faces);}
            UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_COST id=%016llx total_ms=%.3f portable_faces=%u actual_registered=%d"),
                static_cast<unsigned long long>(A.Id),1000.*(FPlatformTime::Seconds()-Started),Faces,int32(Mesh!=nullptr));
            // One new patch, including true physical traces, per bounded slice.
            return;
        }
        Settled=true;
    }
    bool Ready(const FString& Stage,bool Log)const{
        if(!Witness)return true;
        unsigned Faces=0;
        bool bGood=ExactMaterial.IsValid()&&Resident.Num()<=int32(NearPatchCap);
        for(const auto& E:Resident){
            auto* Mesh=E.Value.Mesh.Get();const auto* S=Mesh?Mesh->GetProcMeshSection(0):nullptr;
            bGood=bGood&&Mesh&&Mesh->IsRegistered()&&S&&Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
                !Mesh->CanEverAffectNavigation()&&!Mesh->GetGenerateOverlapEvents()&&Mesh->GetMaterial(0)&&ReliefMaterial.IsValid()&&Mesh->GetMaterial(0)->GetMaterial()==ReliefMaterial->GetMaterial()&&S->ProcIndexBuffer.Num()==int32(E.Value.Faces*3);
            Faces+=E.Value.Faces;
        }
        bGood=bGood&&Faces<=TriangleCap;
        if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_RESIDENCY stage=%s ready=%d settled=%d selected=%u resident=%d triangles=%u registered_total=%u rejected_total=%u retired_total=%u verified_buffers=%d physical_owner_unchanged=1"),
            *Stage,int32(bGood),int32(Settled),Selected,Resident.Num(),Faces,Registered,Rejected,Retired,int32(bGood));
        return bGood&&Settled;
    }
    void End(AActor& Actor){
        if(!Witness)return;
        TArray<uint64> Ids;Resident.GetKeys(Ids);for(uint64 Id:Ids)Remove(Actor,Id);
        Near.Reset();Far.Reset();Attempted.Reset();Field.Bytes.Reset();ExactMaterial.Reset();ReliefMaterial.Reset();
        UE_LOG(LogTemp,Display,TEXT("STUDIO_PHOTOGRAPHIC_RELIEF_END resident=%d registered_total=%u rejected_total=%u retired_total=%u"),Resident.Num(),Registered,Rejected,Retired);
        Active=false;Witness=false;Settled=false;
    }
};

}
