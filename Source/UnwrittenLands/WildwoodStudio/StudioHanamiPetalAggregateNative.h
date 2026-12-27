#pragma once
#include "HanamiPetalAggregateSurface.h"
#include "StudioHanamiAggregateVisualNative.h"
#include "HAL/FileManager.h"
#include "StudioAdaptiveMesh.h"
#include "HanamiCrownFallFloor.h"
#include "HanamiSpringHabitatV8.h"
#include "Materials/Material.h"
#include "CoreMinimal.h"
#include "Async/Async.h"
#include "CollisionQueryParams.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/SecureHash.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiPetalAggregatePrivate.h")
#include "StudioHanamiPetalAggregatePrivate.h"
#define STUDIO_HANAMI_AGGREGATE_PIN 1
#else
#define STUDIO_HANAMI_AGGREGATE_PIN 0
#endif

namespace Verdant::Zephyr::HanamiGround::AggregateNative {
namespace A=WildwoodStudio::PetalAggregate;
namespace B=WildwoodStudio::BedrockTriangleSeat;
namespace CF=SpringCarpet::DepositUndercoat::CrownFall;
using Group=UHierarchicalInstancedStaticMeshComponent;
using RoutePoint=WildwoodStudio::HanamiSpringHabitat::RoutePoint;
// One compact real 56cm patch per three frozen mapped fixture tiles. No
// distance LOD, no camera-derived location, no broad carpet claim.
inline constexpr int Side=56,MaximumPatches=3,MaximumTriangles=Side*Side*2,MaximumAttempts=3;
enum class Step:uint8 {Waiting,Ready,Hold};
struct Snapshot {
    std::vector<CF::CrownFootprint> Crowns;
    std::vector<Bloom::CoverRect> Cover,Solid,Overlays;
};
struct Choice {int X=0,Y=0;uint64 Id=0;double Rank=0.;};
struct Prepared {bool Valid=false,Empty=false;Choice Selected;A::Mesh Mesh;std::array<uint8,20> TerrainDigest{};unsigned Candidates=0,Attempts=0,ActualOverlayBounds=0,ActualCrowns=0;double CpuMs=0.;};
struct FOwner {
    const WildwoodStudio::AdaptiveMesh* Terrain=nullptr;
    A::Atlas Atlas;
    TStrongObjectPtr<UMaterialInterface> Material;
    std::array<RoutePoint,5> Route{};
    TSet<FIntPoint> Targets;
    struct Resident {Choice Selected;TWeakObjectPtr<UProceduralMeshComponent> Component;};
    TMap<FIntPoint,Resident> Live;
    // Frozen first actual ecological selection for each of the three tiles;
    // reentry never rerolls location or returns a different source ID.
    TMap<FIntPoint,Choice> Frozen;
    TMap<FIntPoint,FString> FrozenMask,FrozenTerrain;
    TFuture<Prepared> Job;
    FIntPoint JobKey=FIntPoint::ZeroValue;
    bool Discard=false,Enabled=false;
    static bool Match(const FString& Path,const TCHAR* Expected,TArray<uint8>* Out=nullptr){
        TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
        uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);
        if(!BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase))return false;
        if(Out)*Out=MoveTemp(Bytes);return true;
    }
    bool Begin(const WildwoodStudio::AdaptiveMesh& Mesh,FVector2D Spawn,double Yaw,const RoutePoint& Approach,const RoutePoint& Grove,const RoutePoint& Bank){
#if STUDIO_HANAMI_AGGREGATE_PIN
        if(Enabled||!HanamiPetalAggregatePrivate::Approved||Mesh.Vertices().empty()||Mesh.Indices().empty())return false;
        FString Dir;if(!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||!Match(Dir/TEXT("StudioHanamiPetalAggregateReceipt.json"),HanamiPetalAggregatePrivate::ReceiptSHA1))return false;
        TArray<uint8> Bytes;if(!Match(Dir/TEXT("StudioHanamiPetalAggregateLattice.bin"),HanamiPetalAggregatePrivate::LatticeSHA1,&Bytes)||Bytes.Num()!=64+int32(2*sizeof(Atlas.HeightM)))return false;
        FMemory::Memcpy(Atlas.SourceDigest.data(),Bytes.GetData(),32);FMemory::Memcpy(Atlas.MaterialAtlasDigest.data(),Bytes.GetData()+32,32);
        FMemory::Memcpy(Atlas.HeightM.data(),Bytes.GetData()+64,sizeof(Atlas.HeightM));FMemory::Memcpy(Atlas.AlphaArea.data(),Bytes.GetData()+64+sizeof(Atlas.HeightM),sizeof(Atlas.AlphaArea));
        Atlas.ExactSourceProof=true;if(!Atlas.Valid()||!BytesToHex(Atlas.SourceDigest.data(),32).Equals(HanamiPetalAggregatePrivate::SourceSHA256,ESearchCase::IgnoreCase)||!BytesToHex(Atlas.MaterialAtlasDigest.data(),32).Equals(HanamiPetalAggregatePrivate::AtlasSHA256,ESearchCase::IgnoreCase))return false;
        if(UE_ARRAY_COUNT(HanamiPetalAggregatePrivate::ContentFiles)!=4||UE_ARRAY_COUNT(HanamiPetalAggregatePrivate::ContentSHA1)!=4)return false;
        const TSet<FString> Allowed={
            TEXT("Content/Foundry/StudioHanami/PetalAggregate/M_HanamiPetalAggregate.uasset"),
            TEXT("Content/Foundry/StudioTerrain/HanamiPetalDeposit/T_PetalDepositColorAlpha.uasset"),
            TEXT("Content/Foundry/StudioTerrain/HanamiPetalDeposit/T_PetalDepositNormal.uasset"),
            TEXT("Content/Foundry/StudioTerrain/HanamiPetalDeposit/T_PetalDepositRoughness.uasset")};
        TSet<FString> Seen;for(int32 I=0;I<4;++I){const FString File=HanamiPetalAggregatePrivate::ContentFiles[I];
            if(!Allowed.Contains(File)||Seen.Contains(File)||!Match(FPaths::ProjectDir()/File,HanamiPetalAggregatePrivate::ContentSHA1[I]))return false;Seen.Add(File);}
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,HanamiPetalAggregatePrivate::MaterialObject);
        // This new private direct material is NOT a Megaplant foliage
        // instance. Read its own actual effective surface, not that
        // unrelated runtime-parent-only helper.
        const auto* Base=Cast<UMaterial>(Mat);
        if(!Mat||!Base||Mat->GetMaterial()!=Base||Mat->GetPathName()!=HanamiPetalAggregatePrivate::MaterialObject||Base->GetPathName()!=HanamiPetalAggregatePrivate::MaterialParent||
           !Mat->GetPathName().StartsWith(TEXT("/Game/Foundry/StudioHanami/PetalAggregate/")))return false;
        const auto Shading=Mat->GetShadingModels();const double Clip=Mat->GetOpacityMaskClipValue();
        if(!Shading.IsValid()||int32(Mat->GetBlendMode())!=HanamiPetalAggregatePrivate::ExpectedBlend||Mat->GetBlendMode()!=BLEND_Masked||!Mat->IsTwoSided()||
           uint32(Shading.GetShadingModelField())!=HanamiPetalAggregatePrivate::ExpectedShadingMask||!FMath::IsFinite(Clip)||!FMath::IsNearlyEqual(Clip,HanamiPetalAggregatePrivate::ExpectedOpacityClip,.000001))return false;
        const double Heading=FMath::DegreesToRadians(Yaw);
        Route={RoutePoint{Spawn.X,Spawn.Y},RoutePoint{Spawn.X+12.*FMath::Cos(Heading),Spawn.Y+12.*FMath::Sin(Heading)},Approach,Grove,Bank};
        const auto Tile=[](double X,double Y){return FIntPoint(FMath::FloorToInt(X/16.),FMath::FloorToInt(Y/16.));};
        Targets.Add(Tile(Grove.X,Grove.Y));Targets.Add(Tile(Approach.X,Approach.Y));Targets.Add(Tile(-72.,-72.)); // prior actual geographic Forest fixture anchor
        Terrain=&Mesh;Material.Reset(Mat);Enabled=true;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_AGGREGATE_OWNER material=%s source=%s atlas=%s target_tiles=%d pitch_m=.01 patch_side_cm=%d triangle_cap=%d same_ground_owner=1 camera_fixed=1 collision=0 stock=0 release=0"),*Mat->GetPathName(),HanamiPetalAggregatePrivate::SourceSHA256,HanamiPetalAggregatePrivate::AtlasSHA256,Targets.Num(),Side,MaximumTriangles);
        return true;
#else
        (void)Mesh;(void)Spawn;(void)Yaw;(void)Approach;(void)Grove;(void)Bank;return false;
#endif
    }
    bool IsTarget(FIntPoint K)const{return Enabled&&Targets.Contains(K);}
    bool Blocks(double X,double Y)const{
        if(!Enabled)return false;for(const auto& Pair:Live){const auto& V=Pair.Value;const auto* C=V.Component.Get();if(!C||!C->IsRegistered())continue;
            const double x=V.Selected.X*A::PitchM,y=V.Selected.Y*A::PitchM;if(X>=x-.02&&X<=x+Side*A::PitchM+.02&&Y>=y-.02&&Y<=y+Side*A::PitchM+.02)return true;}
        return false;
    }
    static bool CaptureOverlay(const TArray<TWeakObjectPtr<Group>>& Groups,const FTransform& Frame,Snapshot& S){
        for(const auto& W:Groups){auto* G=W.Get();if(!G||!G->IsRegistered()||!G->GetStaticMesh())return false;
            for(int32 I=0;I<G->GetInstanceCount();++I){FTransform P;if(!G->GetInstanceTransform(I,P,true)||P.ContainsNaN())return false;
                const FBox Box=G->GetStaticMesh()->GetBoundingBox().TransformBy(P.GetRelativeTransform(Frame));
                if(!Box.IsValid||Box.Min.ContainsNaN()||Box.Max.ContainsNaN()||S.Overlays.size()>=4096)return false;
                S.Overlays.push_back({Box.Min.X*.01-.02,Box.Min.Y*.01-.02,Box.Max.X*.01+.02,Box.Max.Y*.01+.02});}}
        return true;
    }
    static bool Overlap(const Bloom::CoverRect& R,double X0,double Y0,double X1,double Y1){return R.MinX<X1&&R.MaxX>X0&&R.MinY<Y1&&R.MaxY>Y0;}
    static bool Clear(const Snapshot& S,double X0,double Y0,double X1,double Y1){
        const auto Any=[&](const auto& List){return std::any_of(List.begin(),List.end(),[&](const auto& R){return Overlap(R,X0,Y0,X1,Y1);});};
        return !Any(S.Solid)&&!Any(S.Overlays)&&!Any(S.Cover);
    }
    // Exact source mesh indexed by immutable 1m cells, including appended
    // physical microrelief subfaces. Never scan the full world per triangle.
    static bool Facets(const WildwoodStudio::AdaptiveMesh& M,const B::Box& Range,std::vector<B::Facet>& Out,std::array<uint8,20>& Digest){
        const int N=M.Cells();const double E=M.HalfExtent();const auto& V=M.Vertices();const auto& I=M.Indices();const auto& Starts=M.CellFaceOffsets();const auto& Extra=M.CellExtraFaceOffsets();
        if(N<=0||Range.X0<-E||Range.Y0<-E||Range.X1>E||Range.Y1>E||Starts.size()!=size_t(N)*N+1||(!Extra.empty()&&Extra.size()!=Starts.size()))return false;
        const int X0=FMath::Clamp(FMath::FloorToInt(Range.X0+E),0,N-1),Y0=FMath::Clamp(FMath::FloorToInt(Range.Y0+E),0,N-1);
        const int X1=FMath::Clamp(FMath::FloorToInt(Range.X1+E),0,N-1),Y1=FMath::Clamp(FMath::FloorToInt(Range.Y1+E),0,N-1);
        FSHA1 Hash;
        for(int y=Y0;y<=Y1;++y)for(int x=X0;x<=X1;++x){const size_t Cell=size_t(y)*N+x;
            for(unsigned Pass=0;Pass<(Extra.empty()?1u:2u);++Pass){const auto& O=Pass?Extra:Starts;
                if(O[Cell]>O[Cell+1]||O[Cell+1]>I.size()||(O[Cell+1]-O[Cell])%3)return false;
                for(size_t K=O[Cell];K<O[Cell+1];K+=3){B::Facet F;
                    for(unsigned J=0;J<3;++J){if(I[K+J]>=V.size())return false;const auto& Q=V[I[K+J]];
                        F[J]={{M.X(Q),M.Y(Q),Q.HeightM},Q.WaterM,Q.DrainageM,Q.Channel};
                        const double values[]={F[J].Position.X,F[J].Position.Y,F[J].Position.Z,F[J].Water,F[J].Drainage};const uint8 channel=F[J].Channel?1:0;
                        Hash.Update(reinterpret_cast<const uint8*>(values),sizeof(values));Hash.Update(&channel,1);}
                    if(Out.size()>=512)return false;Out.push_back(F);}}}
        Hash.Final();Hash.GetHash(Digest.data());return !Out.empty();
    }
    template<class Sample> static Prepared Plan(FIntPoint Key,const WildwoodStudio::AdaptiveMesh& Mesh,const A::Atlas& Data,const std::array<RoutePoint,5>& Protected,const Snapshot& S,const Sample& Query,TOptional<Choice> Fixed){
        const double Start=FPlatformTime::Seconds();Prepared Out;Out.ActualOverlayBounds=unsigned(S.Overlays.size());Out.ActualCrowns=unsigned(S.Crowns.size());std::vector<Choice> Ranked;
        const auto RouteClear=[&](double X,double Y){return WildwoodStudio::HanamiSpringHabitat::MediumShrubRouteClear({X,Y},.40,Protected[0],Protected[1],Protected[2],Protected[3],Protected[4]);};
        const Bloom::CoverField Cover(S.Cover,S.Solid);
        const auto Ecology=[&](double X,double Y){const auto H=Query(X,Y);const double Crown=CF::CrownOpportunity(X,Y,S.Crowns);
            return Bloom::Dry(H)&&H.Biome.Active&&H.Biome.HanamiFloor>=.25&&A::EcologicalCell({Crown,Cover.Lee(X,Y),H.Moisture,H.Exposure,H.RockPotential,!S.Crowns.empty(),!Cover.Hidden(X,Y)},CF::Field(X,Y,CF::PatchM,0x434852525946414cull),CF::Field(X,Y,CF::DetailPatchM,0x4445504f53495431ull));};
        if(Fixed.IsSet()){if(!Fixed.GetValue().Id){Out.Valid=Out.Empty=true;return Out;}Ranked.push_back(Fixed.GetValue());}
        else for(int y=100;y<=1500;y+=100)for(int x=100;x<=1500;x+=100){
            const int X=Key.X*1600+x-Side/2,Y=Key.Y*1600+y-Side/2;const double cx=(X+Side/2)*A::PitchM,cy=(Y+Side/2)*A::PitchM;
            if(!RouteClear(cx,cy)||!Clear(S,X*A::PitchM,Y*A::PitchM,(X+Side)*A::PitchM,(Y+Side)*A::PitchM)||!Ecology(cx,cy))continue;
            const uint64 Id=WildwoodStudio::Mix64((uint64(uint32(X))<<32)|uint32(Y))^0x5045544147414747ull;
            if(!Id)continue;Ranked.push_back({X,Y,Id,CF::CrownOpportunity(cx,cy,S.Crowns)+.18*Cover.Lee(cx,cy)});}
        Out.Candidates=unsigned(Ranked.size());std::sort(Ranked.begin(),Ranked.end(),[](const Choice& L,const Choice& R){return L.Rank==R.Rank?L.Id<R.Id:L.Rank>R.Rank;});
        for(const auto& C:Ranked){if(Out.Attempts>=MaximumAttempts)break;++Out.Attempts;
            const B::Box Range{C.X*A::PitchM,C.Y*A::PitchM,(C.X+Side)*A::PitchM,(C.Y+Side)*A::PitchM};
            if(!RouteClear((Range.X0+Range.X1)*.5,(Range.Y0+Range.Y1)*.5)||!Clear(S,Range.X0,Range.Y0,Range.X1,Range.Y1))continue;
            A::Patch P{C.Id,C.X,C.Y,Side,Side};std::vector<B::Facet> F;if(!Facets(Mesh,Range,F,P.TerrainDigest))continue;
            const auto Site=[&](double x,double y){const auto H=Query(x,y);return A::Site{Bloom::Dry(H),H.Wet,H.Channel,H.HeightM,H.Slope,H.NormalZ};};
            const auto Permit=[&](double x,double y,double u,double v){return Ecology((x+u)*.5,(y+v)*.5);};
            const auto Visit=[&](B::Box Box,auto Fn){for(const auto& Q:F){B::Triangle T{Q[0].Position,Q[1].Position,Q[2].Position};const auto Bounds=B::Bounds(T);
                        if(Bounds.X1<Box.X0||Bounds.X0>Box.X1||Bounds.Y1<Box.Y0||Bounds.Y0>Box.Y1)continue;if(!Fn(Q))return false;}return true;};
            auto M=A::Build(P,Data,P.TerrainDigest,1,Site,Permit,Visit);
            if(!M.Valid||M.FineCells<Side*Side/3||M.Triangles.size()>MaximumTriangles)continue;
            Out.Selected=C;Out.Mesh=std::move(M);Out.TerrainDigest=P.TerrainDigest;Out.Valid=true;break;
        }
        Out.CpuMs=(FPlatformTime::Seconds()-Start)*1000.;if(!Out.Valid&&!Fixed.IsSet()){Out.Valid=Out.Empty=true;}return Out;
    }
    static bool ExportVisualGeometry(UProceduralMeshComponent& C,const Prepared& P,const FTransform& Frame){
        if(!WildwoodStudio::HanamiAggregateVisual::Scope())return true;
        const auto NativeFrame=C.GetComponentTransform();if(!NativeFrame.Equals(Frame,.001))return false;
        const auto* Sec=C.GetProcMeshSection(0);if(!Sec||Sec->ProcVertexBuffer.Num()!=int32(P.Mesh.Vertices.size()))return false;
        TArray<uint8> Bytes;auto Add=[&](const auto& V){Bytes.Append(reinterpret_cast<const uint8*>(&V),sizeof(V));};
        const uint32 Magic=0x31564150,Vertices=Sec->ProcVertexBuffer.Num(),Faces=Sec->ProcIndexBuffer.Num()/3,Cells=P.Mesh.CanonicalCells.size();
        Add(Magic);Add(P.Selected.Id);Add(P.Selected.X);Add(P.Selected.Y);Add(Vertices);Add(Faces);Add(Cells);
        FBox Bounds(ForceInit);
        for(uint32 I=0;I<Vertices;++I){const auto& V=Sec->ProcVertexBuffer[I];const auto& Source=P.Mesh.Vertices[I];const FVector W=NativeFrame.TransformPosition(V.Position),G=NativeFrame.TransformPosition(FVector(V.Position.X,V.Position.Y,Source.GroundM*100.));Bounds+=W;const double Data[]={W.X,W.Y,W.Z,G.X,G.Y,G.Z,V.UV0.X,V.UV0.Y};for(double X:Data)Add(X);}
        for(uint32 Index:Sec->ProcIndexBuffer)Add(Index);Bytes.Append(P.Mesh.CanonicalCells.data(),Cells);
        const FString Id=FString::Printf(TEXT("%016llx"),static_cast<unsigned long long>(P.Selected.Id));const FString Dir=FPaths::ProjectSavedDir()/TEXT("AggregateVisual");const FString File=Dir/(Id+TEXT(".bin"));
        if(!IFileManager::Get().DirectoryExists(*Dir)&&!IFileManager::Get().MakeDirectory(*Dir,true))return false;
        if(FPaths::FileExists(File)){TArray<uint8> Old;if(!FFileHelper::LoadFileToArray(Old,*File)||Old!=Bytes)return false;}
        else if(!FFileHelper::SaveArrayToFile(Bytes,*File))return false;
        C.ComponentTags.AddUnique(FName(*(TEXT("HanamiAggregateId_")+Id)));
        uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_AGGREGATE_VISUAL_GEOMETRY patch=%s vertices=%u faces=%u cells=%u sha1=%s bounds_min_cm=%.6f,%.6f,%.6f bounds_max_cm=%.6f,%.6f,%.6f actual_native_section=1 complete_indices=1 support_vertices=1 mask=1 release=0"),*Id,Vertices,Faces,Cells,*BytesToHex(Digest,20),Bounds.Min.X,Bounds.Min.Y,Bounds.Min.Z,Bounds.Max.X,Bounds.Max.Y,Bounds.Max.Z);
        return true;
    }
    bool Submit(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const Prepared& P){
        if(P.Empty){Frozen.Add(Key,Choice{});UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_AGGREGATE_EMPTY tile=%d,%d candidates=%u attempts=%u no_fit=1 fixed_world=1 release=0"),Key.X,Key.Y,P.Candidates,P.Attempts);return true;}
        if(!P.Valid||!P.Mesh.Valid||!Material.Get()||Live.Num()>=MaximumPatches||Live.Contains(Key)||P.Mesh.Triangles.empty()||P.Mesh.Triangles.size()>MaximumTriangles)return false;
        uint8 MaskHash[20];FSHA1::HashBuffer(P.Mesh.CanonicalCells.data(),P.Mesh.CanonicalCells.size(),MaskHash);
        const FString MaskDigest=BytesToHex(MaskHash,20),TerrainDigest=BytesToHex(P.TerrainDigest.data(),20);
        if(const auto* Prior=Frozen.Find(Key);Prior&&Prior->Id){const auto* M=FrozenMask.Find(Key);const auto* T=FrozenTerrain.Find(Key);if(Prior->Id!=P.Selected.Id||!M||!T||*M!=MaskDigest||*T!=TerrainDigest)return false;}
        const auto Frame=Surface.GetComponentTransform();if(!Surface.IsRegistered()||!Surface.IsQueryCollisionEnabled()||Surface.GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block||!Frame.GetScale3D().Equals(FVector(1.),.0001)||!Frame.GetRotation().GetAxisZ().Equals(FVector::UpVector,.0001))return false;
        const double Start=FPlatformTime::Seconds();TArray<FVector> Pos,Normals;TArray<int32> Indices;TArray<FVector2D> UV;TArray<FLinearColor> Colors;TArray<FProcMeshTangent> Tangents;
        const double UOrigin=std::floor(double(P.Selected.X)/A::PeriodCells),VOrigin=std::floor(double(P.Selected.Y)/A::PeriodCells);
        for(const auto& V:P.Mesh.Vertices){Pos.Emplace(V.Position.X*100.,V.Position.Y*100.,V.Position.Z*100.);UV.Emplace(V.U-UOrigin,V.V-VOrigin);Colors.Add(FLinearColor::White);}
        Normals.Init(FVector::ZeroVector,Pos.Num());
        for(const auto& T:P.Mesh.Triangles){const int32 a=int32(T[0]),b=int32(T[1]),c=int32(T[2]);if(!Pos.IsValidIndex(a)||!Pos.IsValidIndex(b)||!Pos.IsValidIndex(c))return false;
            const FVector N=FVector::CrossProduct(Pos[b]-Pos[a],Pos[c]-Pos[a]);if(N.Z<=0.)return false;
            Normals[a]+=N;Normals[b]+=N;Normals[c]+=N;Indices.Add(a);Indices.Add(c);Indices.Add(b);}
        for(auto& N:Normals){N=N.GetSafeNormal();if(N.Z<=.25)return false;Tangents.Emplace(FVector(1.,0.,-N.X/N.Z).GetSafeNormal(),false);}
        double MaxTrace=0.;for(unsigned i=0;i<9;++i){const auto& V=P.Mesh.Vertices[P.Mesh.Triangles[size_t(i)*(P.Mesh.Triangles.size()-1)/8][0]];
            const FVector W=Frame.TransformPosition(FVector(V.Position.X*100.,V.Position.Y*100.,V.GroundM*100.));FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(HanamiPetalAggregate),true);
            if(!Surface.LineTraceComponent(Hit,W+FVector(0,0,5),W-FVector(0,0,5),Params)||Hit.GetComponent()!=&Surface)return false;
            MaxTrace=FMath::Max(MaxTrace,FVector::Dist(W,Hit.ImpactPoint));if(MaxTrace>.15)return false;}
        auto* C=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!C)return false;Owner.AddInstanceComponent(C);C->SetupAttachment(&Surface);C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetCastShadow(true);C->ComponentTags.Add(TEXT("StudioHanamiPetalAggregate"));
        C->CreateMeshSection_LinearColor(0,Pos,Indices,Normals,UV,{},{},{},Colors,Tangents,false,false);C->SetMaterial(0,Material.Get());C->RegisterComponent();
        const auto* Sec=C->GetProcMeshSection(0);bool Exact=C->IsRegistered()&&Sec&&Sec->ProcVertexBuffer.Num()==Pos.Num()&&Sec->ProcIndexBuffer.Num()==Indices.Num()&&C->GetMaterial(0)==Material.Get()&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!C->GetGenerateOverlapEvents()&&!C->CanEverAffectNavigation();
        if(Exact)for(int32 i=0;i<Pos.Num()&&Exact;++i)Exact=Sec->ProcVertexBuffer[i].Position.Equals(Pos[i],.001)&&Sec->ProcVertexBuffer[i].UV0.Equals(UV[i],.0001);
        if(Exact)for(int32 i=0;i<Indices.Num()&&Exact;++i)Exact=Sec->ProcIndexBuffer[i]==unsigned(Indices[i]);
        if(!Exact){Owner.RemoveInstanceComponent(C);C->DestroyComponent();return false;}
        if(!ExportVisualGeometry(*C,P,Frame)){UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_AGGREGATE_VISUAL_HOLD reason=actual_geometry_export release=0"));}
        Frozen.Add(Key,P.Selected);FrozenMask.Add(Key,MaskDigest);FrozenTerrain.Add(Key,TerrainDigest);Live.Add(Key,Resident{P.Selected,C});
        const FVector WorldAnchor=Frame.TransformPosition(Pos[0]);
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PETAL_AGGREGATE_PATCH tile=%d,%d id=%016llx xy_cm=%d,%d world_cm=%.4f,%.4f,%.4f material=%s actual_crowns=%u actual_overlay_bounds=%u actual_vertices=%d actual_triangles=%d actual_cells=%u actual_area_m2=%.8f source_alpha_m2=%.8f max_thickness_m=%.9f max_trace_cm=%.6f plan_ms=%.3f commit_ms=%.3f attempts=%u actual_registered=1 exact_native_section=1 terrain_facets=1 terrain_sha1=%s mask_sha1=%s physical_owner=1 no_collision=1 stock=0 no_lod_claim=1 overlay_excluded=1 optical=0 release=0"),Key.X,Key.Y,static_cast<unsigned long long>(P.Selected.Id),P.Selected.X,P.Selected.Y,WorldAnchor.X,WorldAnchor.Y,WorldAnchor.Z,*Material.Get()->GetPathName(),P.ActualCrowns,P.ActualOverlayBounds,Pos.Num(),Indices.Num()/3,P.Mesh.FineCells,P.Mesh.AreaM2,P.Mesh.SourceAlphaAreaM2,P.Mesh.MaximumThicknessM,MaxTrace,P.CpuMs,(FPlatformTime::Seconds()-Start)*1000.,P.Attempts,*TerrainDigest,*MaskDigest);
        return true;
    }
    void PollDiscard(){if(Discard&&Job.IsValid()&&Job.IsReady()){Job.Consume();Discard=false;}}
    template<class Sample> Step Advance(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,Snapshot&& S,const Sample& Query){
        if(!IsTarget(Key)||Live.Contains(Key))return Step::Ready;PollDiscard();if(Discard)return Step::Waiting;
        if(Job.IsValid()){if(JobKey!=Key||!Job.IsReady())return Step::Waiting;auto P=Job.Consume();return P.Valid&&Submit(Owner,Surface,Key,P)?Step::Ready:Step::Hold;}
        if(const auto* C=Frozen.Find(Key);C&&!C->Id)return Step::Ready;
        if(!Terrain)return Step::Hold;TOptional<Choice> Fixed;if(const auto* C=Frozen.Find(Key))Fixed=*C;
        const auto* Mesh=Terrain;const auto Data=Atlas;const auto Protected=Route;JobKey=Key;
        Job=Async(EAsyncExecution::ThreadPool,[Key,Mesh,Data,Protected,S=MoveTemp(S),Query,Fixed](){return Plan(Key,*Mesh,Data,Protected,S,Query,Fixed);});return Step::Waiting;
    }
    void Retire(FIntPoint Key){
        if(Job.IsValid()&&JobKey==Key)Discard=true;
        if(auto* V=Live.Find(Key))if(auto* C=V->Component.Get()){if(auto* Owner=C->GetOwner())Owner->RemoveInstanceComponent(C);C->DestroyComponent();}
        Live.Remove(Key);
    }
    void End(){if(Job.IsValid()){Job.Wait();Job.Reset();}Discard=false;TArray<FIntPoint> Keys;Live.GetKeys(Keys);for(const auto& K:Keys)Retire(K);Frozen.Reset();FrozenMask.Reset();FrozenTerrain.Reset();Targets.Reset();Material.Reset();Terrain=nullptr;Enabled=false;}
    ~FOwner(){if(Job.IsValid())Job.Wait();}
};
}
