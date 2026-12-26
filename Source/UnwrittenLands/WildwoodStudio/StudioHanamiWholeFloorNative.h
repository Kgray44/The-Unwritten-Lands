#pragma once
#include "HanamiWholeFloorGeometry.h"
#include "StudioHanamiWholeFloorPrivate.h"
#include "StudioHanamiGreenWholeFloorPrivate.h"
#include "StudioHanamiSpringFloorScope.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "Engine/Texture.h"
#include "GameFramework/Actor.h"
#include "Misc/CommandLine.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Misc/Paths.h"
#include "Math/Float16.h"
#include "UObject/StrongObjectPtr.h"

namespace WildwoodStudio::WholeFloorGeometry {
inline constexpr TCHAR MaterialPath[]=TEXT("/Game/Foundry/StudioTerrain/HanamiWholeFloor/M_HanamiWholeFloor.M_HanamiWholeFloor");
inline bool ExactFile(const FString& path,const char* seal){
    if(!seal||FCStringAnsi::Strlen(seal)!=40)return false;
    TArray<uint8> bytes;if(!FFileHelper::LoadFileToArray(bytes,*path)||bytes.IsEmpty())return false;
    return FSHA1::HashBuffer(bytes.GetData(),bytes.Num()).ToString().Equals(UTF8_TO_TCHAR(seal),ESearchCase::IgnoreCase);
}
inline constexpr TCHAR GreenMaterialPath[]=TEXT("/Game/Foundry/StudioTerrain/HanamiGreenWholeFloor/M_HanamiGreenWholeFloor.M_HanamiGreenWholeFloor");
inline bool SamePBR(UMaterialInterface& a,UMaterialInterface& b,bool green=false){
    for(const TCHAR* layer:{TEXT("Soil"),TEXT("MossLitter"),TEXT("Leaf"),TEXT("Needle"),TEXT("Rock"),TEXT("GreenMoss"),TEXT("SpringCover")})
        for(const TCHAR* suffix:{TEXT("Base"),TEXT("Normal"),TEXT("ORH")}){
            const FHashedMaterialParameterInfo key(FName(*(FString(layer)+suffix)));UTexture* x=nullptr;UTexture* y=nullptr;
            if(!a.GetTextureParameterValue(key,x)||!b.GetTextureParameterValue(key,y)||!x||x!=y)return false;
        }
    for(const TCHAR* name:{TEXT("StudioBlendStrength"),TEXT("StudioHeightBlend"),TEXT("StudioWetResponse"),TEXT("StudioGreenMossMax"),TEXT("StudioRockPatchMax"),TEXT("StudioSpringCoverMax"),TEXT("StudioWeightDebug")}){
        const FHashedMaterialParameterInfo key(name);float x=0,y=0;if(!a.GetScalarParameterValue(key,x)||!b.GetScalarParameterValue(key,y)||!FMath::IsNearlyEqual(x,y,.000001f))return false;
    }
    if(green){
        for(const TCHAR* suffix:{TEXT("Base"),TEXT("Normal"),TEXT("ORH")}){
            const FHashedMaterialParameterInfo key(FName(*(FString(TEXT("Meadow"))+suffix)));UTexture* x=nullptr;UTexture* y=nullptr;
            if(!a.GetTextureParameterValue(key,x)||!b.GetTextureParameterValue(key,y)||!x||x!=y)return false;
        }
        for(const TCHAR* name:{TEXT("StudioMappedPigmentActive"),TEXT("StudioMeadowSurfaceActive")}){
            const FHashedMaterialParameterInfo key(name);float x=-1,y=-1;
            if(!a.GetScalarParameterValue(key,x)||!b.GetScalarParameterValue(key,y)||x!=0.f||y!=0.f)return false;
        }
    }
    return true;
}
// Interpolate actual emitted physical terrain vertex UV2, using the same
// triangle selected by the physical query. No separate habitat sample.
inline bool ParentUV2(const FProcMeshSection& section,unsigned face,double x,double y,FVector2D& out){
    if(face>=unsigned(section.ProcIndexBuffer.Num()/3))return false;
    const auto k=face*3u;const auto ia=section.ProcIndexBuffer[k],ib=section.ProcIndexBuffer[k+1],ic=section.ProcIndexBuffer[k+2];
    if(ia>=unsigned(section.ProcVertexBuffer.Num())||ib>=unsigned(section.ProcVertexBuffer.Num())||ic>=unsigned(section.ProcVertexBuffer.Num()))return false;
    const auto& a=section.ProcVertexBuffer[ia];const auto& b=section.ProcVertexBuffer[ib];const auto& c=section.ProcVertexBuffer[ic];
    const double bx=(b.Position.X-a.Position.X)*.01,by=(b.Position.Y-a.Position.Y)*.01;
    const double cx=(c.Position.X-a.Position.X)*.01,cy=(c.Position.Y-a.Position.Y)*.01;
    const double dx=x-a.Position.X*.01,dy=y-a.Position.Y*.01,den=bx*cy-by*cx;
    if(den==0.||!std::isfinite(den))return false;
    const double vb=(dx*cy-dy*cx)/den,vc=(bx*dy-by*dx)/den,va=1.-vb-vc;
    if(std::min({va,vb,vc})< -1.e-8)return false;
    out=a.UV2*va+b.UV2*vb+c.UV2*vc;
    return FMath::IsFinite(out.X)&&FMath::IsFinite(out.Y)&&out.X>=-1.e-8&&out.Y>=-1.e-8&&out.X<=1.+1.e-8&&out.Y<=1.+1.e-8;
}
struct FOwner {
    bool Active=false,Witness=false,Failed=false,Settled=false,Green=false;
    TWeakObjectPtr<UMaterialInstanceDynamic> BaseMID;
    unsigned CurrentFaces=0,Builds=0,Retired=0;
    Sources Data;
    TStrongObjectPtr<UMaterialInterface> ExactMaterial;
    struct Resident {unsigned LOD=0,Faces=0;double Area=0;TWeakObjectPtr<UProceduralMeshComponent> Component;};
    TMap<FIntPoint,Resident> Tiles;
    bool Begin(AActor& actor,UMaterialInterface& base,UMaterialInstanceDynamic* parentMID=nullptr){
        FString arm;if(!FParse::Value(FCommandLine::Get(),TEXT("StudioHanamiWholeFloorGeometry="),arm))return !FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiWholeFloorGeometry"));
        Green=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiGreenWholeFloor"));
        if(!actor.HasAuthority()||!Private::Approved||base.GetPathName()!=(Green?HanamiMeadowSurfaceMaster:HanamiSpringFloorMaster))return false;
        if(Green){
            if(!GreenPrivate::Approved||!parentMID||parentMID->GetMaterial()!=&base)return false;
            for(const TCHAR* name:{TEXT("StudioMappedPigmentActive"),TEXT("StudioMeadowSurfaceActive")}){
                float value=-1;if(!parentMID->GetScalarParameterValue(FHashedMaterialParameterInfo(name),value)||value!=1.f)return false;
            }
            BaseMID=parentMID;
        }
        Witness=true;if(arm==TEXT("control")){Settled=true;return true;}
        if(arm!=TEXT("candidate"))return false;
        const FString raw=FPaths::ProjectSavedDir()/TEXT("StudioHanamiWholeFloorHeight16.raw");
        if(!ExactFile(raw,Private::FieldSHA1)||
           !ExactFile(FPaths::ProjectContentDir()/(Green?TEXT("Foundry/StudioTerrain/HanamiMeadowSurface/M_HanamiMeadowSurface.uasset"):TEXT("Foundry/StudioTerrain/HanamiSpringFloor/M_HanamiSpringFloor.uasset")),Green?GreenPrivate::BaseSHA1:Private::BaseSHA1)||
           !ExactFile(FPaths::ProjectContentDir()/(Green?TEXT("Foundry/StudioTerrain/HanamiGreenWholeFloor/M_HanamiGreenWholeFloor.uasset"):TEXT("Foundry/StudioTerrain/HanamiWholeFloor/M_HanamiWholeFloor.uasset")),Green?GreenPrivate::DerivativeSHA1:Private::DerivativeSHA1))return false;
        TArray<uint8> bytes;if(!FFileHelper::LoadFileToArray(bytes,*raw)||bytes.Num()!=4*3*HeightSide*HeightSide*2)return false;
        // Exact reviewed source: Ground037 2.1m, forest_leaves_02 3.001m,
        // Moss001 .45m, Grass001 1.4m. Relative-height amplitudes authored,
        // not calibrated metres. Grass geometry enabled only by its true material.
        const std::array<std::array<double,4>,4> meta{{{{2.1,.45513,.59144,.006}},{{3.001,11511./65535.,49126./65535.,.006}},{{.45,.30230,.58364,.0025}},{{1.4,.17046,.57534,.002}}}};
        int32 i=0;for(unsigned k=0;k<4;++k){auto& f=Data.Maps[k];f.TileMetres=meta[k][0];f.P10=meta[k][1];f.P90=meta[k][2];f.AuthoredAmplitudeM=meta[k][3];
            for(auto& a:f.Filtered){a.reserve(HeightSide*HeightSide);for(int n=0;n<HeightSide*HeightSide;++n){a.push_back(std::uint16_t(bytes[i])|(std::uint16_t(bytes[i+1])<<8));i+=2;}}}
        const TCHAR* path=Green?GreenMaterialPath:MaterialPath;
        auto* mat=LoadObject<UMaterialInterface>(nullptr,path);
        if(!mat||mat->GetPathName()!=path||!SamePBR(base,*mat,Green)||!Data.Valid())return false;
        Data.GrassMaterialAdmitted=Green;
        ExactMaterial.Reset(mat);Active=true;
        if(Green)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GREEN_WHOLE_FLOOR admitted=1 textures=24 mapped_scalar=1 green_scalar=1 parent_face_uv2=1 grass_height_role=1 source_tile_cm=140 release=0"));
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WHOLE_FLOOR admitted=1 source_uint16=1 roles=%d grass_role=%d real_triangles=1 no_collision_veneer=1 max_rise_m=.008 near_cap=25 face_cap=145000 release=0"),Green?4:3,int32(Green));return true;
    }
    static void Destroy(AActor& actor,Resident& r){if(auto* c=r.Component.Get()){actor.RemoveInstanceComponent(c);c->DestroyComponent();}}
    UProceduralMeshComponent* Submit(AActor& actor,UPrimitiveComponent& physical,const Patch& p){
        if(p.I.empty()||!ExactMaterial.Get())return nullptr;
        auto* material=UMaterialInstanceDynamic::Create(ExactMaterial.Get(),&actor);if(!material)return nullptr;
        const FVector2D origin(double(p.Tile.X)*2.+1.,double(p.Tile.Y)*2.+1.);
        material->SetVectorParameterValue(TEXT("ReliefUVOrigin"),FLinearColor(float(origin.X),float(origin.Y),0.f,0.f));
        FLinearColor read;if(!material->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("ReliefUVOrigin")),read)||read.R!=float(origin.X)||read.G!=float(origin.Y))return nullptr;
        if(Green){
            if(!BaseMID.IsValid())return nullptr;
            for(const TCHAR* name:{TEXT("StudioMappedPigmentActive"),TEXT("StudioMeadowSurfaceActive")}){
                float value=-1,actual=-1;const FHashedMaterialParameterInfo key(name);
                if(!BaseMID->GetScalarParameterValue(key,value)||value!=1.f)return nullptr;
                material->SetScalarParameterValue(name,value);
                if(!material->GetScalarParameterValue(key,actual)||actual!=value)return nullptr;
            }
        }
        TArray<FVector> pos,norm;TArray<FVector2D> uv,metres,mapped;TArray<int32> indices;TArray<FLinearColor> color;TArray<FProcMeshTangent> tangents;
        double maxUV=0.,maxSeat=0.;
        for(const auto& v:p.V){
            if(!std::isfinite(v.X+v.Y+v.Z))return nullptr;
            pos.Emplace(v.X*100.,v.Y*100.,v.Z*100.);uv.Emplace(v.X*.5-origin.X,v.Y*.5-origin.Y);
            metres.Emplace(v.X,v.Y);if(Green)mapped.Emplace(v.Habitat.MappedRegion,v.Habitat.MappedGrass);color.Emplace(float(v.Habitat.Moisture),float(v.Habitat.Canopy),float(v.Habitat.Rock),float(v.Habitat.Exposure));
            maxUV=std::max({maxUV,std::abs(double(FFloat16(float(uv.Last().X)).GetFloat())-uv.Last().X),std::abs(double(FFloat16(float(uv.Last().Y)).GetFloat())-uv.Last().Y)});
        }
        if(maxUV>.00025)return nullptr;
        for(unsigned v:p.I){if(v>=p.V.size())return nullptr;indices.Add(int32(v));}
        norm.Init(FVector::ZeroVector,pos.Num());
        for(int32 k=0;k<indices.Num();k+=3){
            const int32 a=indices[k],b=indices[k+1],c=indices[k+2];
            const FVector n=FVector::CrossProduct(pos[b]-pos[c],pos[a]-pos[c]);if(n.Z<=0.)return nullptr;
            norm[a]+=n;norm[b]+=n;norm[c]+=n;
        }
        for(auto& n:norm){n=n.IsNearlyZero()?FVector::UpVector:n.GetSafeNormal();if(n.Z<=.25)return nullptr;tangents.Emplace(FVector(1.,0.,-n.X/n.Z).GetSafeNormal(),false);}
        // Actual installed physics line traces across each nonempty tile,
        // deterministic nine samples. Full vertex plane support is separately
        // proved by the exact same emitted physical mesh sampler in Build().
        for(unsigned j=0;j<9;++j){
            const auto& q=p.V[p.I[std::size_t(j)*(p.I.size()-1)/8]];
            const FVector w=physical.GetComponentTransform().TransformPosition(FVector(q.X*100.,q.Y*100.,q.Floor*100.));
            FHitResult hit;FCollisionQueryParams params(SCENE_QUERY_STAT(HanamiWholeFloor),false);
            if(!physical.LineTraceComponent(hit,w+FVector(0,0,5.),w-FVector(0,0,5.),params))return nullptr;
            maxSeat=std::max(maxSeat,FVector::Dist(hit.ImpactPoint,w));if(maxSeat>.4)return nullptr;
        }
        auto* c=NewObject<UProceduralMeshComponent>(&actor,NAME_None,RF_Transient|RF_DuplicateTransient);if(!c)return nullptr;
        actor.AddInstanceComponent(c);c->SetupAttachment(&physical);c->SetMobility(EComponentMobility::Movable);
        c->SetCollisionEnabled(ECollisionEnabled::NoCollision);c->SetGenerateOverlapEvents(false);c->SetCanEverAffectNavigation(false);c->SetCastShadow(true);
        c->CreateMeshSection_LinearColor(0,pos,indices,norm,uv,metres,mapped,{},color,tangents,false,false);c->SetMaterial(0,material);c->RegisterComponent();
        auto* section=c->GetProcMeshSection(0);
        if(!c->IsRegistered()||!section||section->ProcVertexBuffer.Num()!=pos.Num()||section->ProcIndexBuffer.Num()!=indices.Num()||c->GetMaterial(0)!=material||c->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||c->CanEverAffectNavigation()){
            actor.RemoveInstanceComponent(c);c->DestroyComponent();return nullptr;
        }
        for(int32 i=0;i<pos.Num();++i)if(!section->ProcVertexBuffer[i].Position.Equals(pos[i],.001)||(Green&&!section->ProcVertexBuffer[i].UV2.Equals(mapped[i],.00001))){actor.RemoveInstanceComponent(c);c->DestroyComponent();return nullptr;}
        for(int32 i=0;i<indices.Num();++i)if(section->ProcIndexBuffer[i]!=unsigned(indices[i])){actor.RemoveInstanceComponent(c);c->DestroyComponent();return nullptr;}
        if(Green)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_GREEN_WHOLE_FLOOR_UV2 tile=%d,%d vertices=%d exact=%d"),p.Tile.X,p.Tile.Y,pos.Num(),mapped.Num());
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WHOLE_FLOOR_TILE tile=%d,%d lod=%u faces=%d area_m2=%.6f rejected=%u max_rise_m=%.6f max_plane_residual_m=%.6f max_trace_cm=%.6f max_uv_error=%.8f exact_native_mesh=1 no_collision=1"),
            p.Tile.X,p.Tile.Y,p.LOD,indices.Num()/3,p.EnvelopeM2,p.RejectedFaces,p.MaxRise,p.MaxSupportResidual,maxSeat,maxUV);return c;
    }
    template<class Sample> bool Advance(AActor& actor,UPrimitiveComponent& physical,double x,double y,const Sample& sample){
        if(!Active)return true;if(Failed)return false;
        const auto center=TileAt(x,y);Settled=false;
        for(auto it=Tiles.CreateIterator();it;++it){
            const auto k=it.Key();if(std::max(std::abs(k.X-center.X),std::abs(k.Y-center.Y))>2){CurrentFaces-=it.Value().Faces;Destroy(actor,it.Value());it.RemoveCurrent();++Retired;}
        }
        // One tile per tick, never synchronous full window rebuild. Highest
        // detail first, reentry deterministic with fixed world tile keys.
        for(int phase=0;phase<2;++phase)for(int ring=0;ring<=2;++ring)for(int dy=-ring;dy<=ring;++dy)for(int dx=-ring;dx<=ring;++dx){
            if(std::max(std::abs(dx),std::abs(dy))!=ring)continue;
            const Key k{center.X+dx,center.Y+dy};const FIntPoint key(k.X,k.Y);const unsigned tier=Tier(k,center);
            auto* old=Tiles.Find(key);if(old&&old->LOD==tier)continue;
            const bool demote=old&&old->LOD>tier;if((phase==0)!=demote)continue;
            const auto patch=Build(k,tier,Data,sample);const unsigned faces=unsigned(patch.I.size()/3);
            if(Failed||!patch.Complete||CurrentFaces-(old?old->Faces:0)+faces>FaceCap){Failed=true;return false;}
            UProceduralMeshComponent* comp=nullptr;if(faces){comp=Submit(actor,physical,patch);if(!comp){Failed=true;return false;}}
            if(old){CurrentFaces-=old->Faces;Destroy(actor,*old);}
            Resident next;next.LOD=tier;next.Faces=faces;next.Area=patch.EnvelopeM2;next.Component=comp;Tiles.Add(key,next);CurrentFaces+=faces;++Builds;return true;
        }
        Settled=Tiles.Num()==int32(ResidentCap);return true;
    }
    bool Ready(const TCHAR* stage,bool log)const{
        if(!Witness)return true;
        double area=0.;for(const auto& row:Tiles)area+=row.Value.Area;
        if(log)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_WHOLE_FLOOR_READY stage=%s candidate=%d settled=%d tiles=%d actual_faces=%u dry_surface_m2=%.6f built=%u retired=%u no_collision=1 release=0"),stage,int32(Active),int32(Settled),Tiles.Num(),CurrentFaces,area,Builds,Retired);
        return !Failed&&Settled&&(!Active||(CurrentFaces>0&&area>0.));
    }
    void End(AActor& actor){for(auto& row:Tiles)Destroy(actor,row.Value);Tiles.Empty();ExactMaterial.Reset();Active=Witness=Settled=Green=false;BaseMID.Reset();CurrentFaces=0;}
};
} // namespace WildwoodStudio::WholeFloorGeometry
