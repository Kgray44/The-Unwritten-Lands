#pragma once
#include "ForestArtNative.h"
#include "StudioRoute.h"
#include "StudioHanamiThe8FloorSources.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "CollisionQueryParams.h"
#include "GameFramework/Actor.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiCloverPocketPrivate.h")
#include "StudioHanamiCloverPocketPrivate.h"
#define STUDIO_CLOVER_POCKET_PIN 1
#else
#define STUDIO_CLOVER_POCKET_PIN 0
#endif
namespace WildwoodStudio::CloverPocket {
inline constexpr unsigned Cap=32;
inline constexpr double RadiusM=.055; // actual native AABB corner radius < .054m
inline constexpr const TCHAR* Contract=TEXT("1f7a27a9ff4d3d6ad573a3d9fccd8e238987e659c0d29b7164c0569c9b5014b3");
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
inline UStaticMesh* Source(){
 const auto* S=HanamiThe8FloorNative::Source(3);
 auto* M=LoadObject<UStaticMesh>(nullptr,S->Mesh);auto* Mat=M?M->GetMaterial(0):nullptr;
 if(!M||!Mat||M->IsCompiling()||!M->IsNaniteEnabled()||!M->HasValidRenderData(true)||M->GetPathName()!=S->Mesh||
    Mat->GetPathName()!=S->Material||!Mat->IsTwoSided()||Mat->GetBlendMode()!=BLEND_Opaque||M->GetStaticMaterials().Num()!=1||
    !M->GetBoundingBox().Min.Equals(S->Min,.025)||!M->GetBoundingBox().Max.Equals(S->Max,.025)||S->SupportCount!=6||S->Scale!=1.)return nullptr;
 return M;
}
#endif
inline bool Admit(){
 if(!HanamiCloverPocketRequested())return true;
#if STUDIO_CLOVER_POCKET_PIN
 static constexpr const TCHAR* Paths[]={
 TEXT("Content/CherryBlossom/Materials/MF/MF_NormalStrength.uasset"),
 TEXT("Content/CherryBlossom/Materials/Master/M_Grass.uasset"),
 TEXT("Content/CherryBlossom/Materials/Plants/Grass/MI_Grass_Clover.uasset"),
 TEXT("Content/CherryBlossom/Meshs/Plants/Grass/SM_Grass_Clover.uasset"),
 TEXT("Content/CherryBlossom/Textures/Base/T_Base_Color.uasset"),
 TEXT("Content/CherryBlossom/Textures/Base/T_Base_Normal.uasset"),
 TEXT("Content/CherryBlossom/Textures/Base/T_Base_Roughness.uasset"),
 TEXT("Content/CherryBlossom/Textures/Plants/Grass/T_Grass_D.uasset"),
 TEXT("Content/CherryBlossom/Textures/Plants/Grass/T_Grass_N.uasset"),
 TEXT("Content/CherryBlossom/Textures/Plants/Grass/T_Grass_R.uasset")};
 FString Dir;
 if(!HanamiCloverPocketScope()||!CloverPocketPrivate::ApprovedStaticResearch||!FString(CloverPocketPrivate::ContractSHA256).Equals(Contract,ESearchCase::IgnoreCase)||
 !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Dir)||UE_ARRAY_COUNT(CloverPocketPrivate::ContentSHA1)!=UE_ARRAY_COUNT(Paths))return false;
 const auto Match=[](const FString& P,const TCHAR* H){TArray<uint8> B;if(!H||FCString::Strlen(H)!=40||!FFileHelper::LoadFileToArray(B,*P)||B.IsEmpty())return false;uint8 D[20];FSHA1::HashBuffer(B.GetData(),B.Num(),D);return BytesToHex(D,20).Equals(H,ESearchCase::IgnoreCase);};
 if(!Match(Dir/TEXT("StudioHanamiCloverPocketReceipt.json"),CloverPocketPrivate::ReceiptSHA1))return false;
 for(int32 I=0;I<int32(UE_ARRAY_COUNT(Paths));++I)if(!Match(FPaths::Combine(FPaths::ProjectDir(),Paths[I]),CloverPocketPrivate::ContentSHA1[I]))return false;
 if(!Source())return false;
 UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_POCKET_SOURCE variant=3 supports=6 scale=1 static_authored=1 WPO=0 physical_stock=0 release=0"));return true;
#else
 return false;
#endif
}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// Local actual registered cherry adjacency replaces an unobserved
// absolute proposed lineage mass. The same named spring habitat and all
// moisture/light/rock/wet/grade/seat/route gates remain mandatory.
inline bool Habitat(const ForestArt::Site& H,double Light,double ActualCherryDistance){
 return H.Valid&&H.Biome.Active&&H.Biome.HanamiFloor>.45&&ActualCherryDistance<=12.&&!H.Wet&&!H.Channel&&
 H.WaterDepthM<=.001&&H.Slope<=.24&&H.NormalZ>=.95&&H.Moisture>=.28&&H.Moisture<=.80&&H.RockPotential<.42&&Light>=.25&&Light<=.82;
}
inline bool Supports(UPrimitiveComponent& Surface,const FTransform& Pose,double& Gap,double& Bury){
 const auto* S=HanamiThe8FloorNative::Source(3);Gap=Bury=0.;
 for(int32 I=0;I<S->SupportCount;++I){
 const FVector W=Pose.TransformPosition(S->Support[I]);FHitResult Hit;
 if(!Surface.LineTraceComponent(Hit,W+FVector(0,0,30),W-FVector(0,0,30),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=&Surface||Hit.ImpactNormal.Z<.95)return false;
 const double R=W.Z-Hit.ImpactPoint.Z;Gap=FMath::Max(Gap,R);Bury=FMath::Max(Bury,-R);
 }
 return Gap<=.35&&Bury<=.55;
}
template<class Sample,class Light,class Cherry,class Clear>
bool Register(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint K,uint64 Seed,const Sample& Query,const Light& L,const Cherry& CherryDistance,const Clear& Safe,ForestArt::FNativeTile& Tile){
 using namespace ForestArt;
 if(Tile.CloverPocketProcessed||!HanamiCloverPocketScope())return false;
 auto* Mesh=Source();if(!Mesh)return false;
 const auto* S=HanamiThe8FloorNative::Source(3);
 const uint64 Anchor=Mix(Seed^0x434c4f5645523031ull^Mix((uint64(uint32(K.X))<<32)|uint32(K.Y)));
 const FTransform Frame=Owner.GetActorTransform();
 TArray<FTransform> Poses;TArray<uint64> Ids;TArray<FVector2D> RootXY;unsigned Candidate=0;
 const bool Detail=FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiCloverHabitatDetail"));
 unsigned Tested=0,EligibleCount=0,WetReject=0,GradeReject=0,MoistureReject=0,LightReject=0,LineageReject=0,RockReject=0,PhysicalReject=0;

 // Fixed signed-tile anchors, not camera or residency-order scatter.
 // One bounded coherent pocket, at most 32 plants, original native scale.
 // Keep original nine authored anchor ordinals first. Additional sixteen
 // interleaved 4m micro-site anchors are search only, not extra population.
 for(unsigned A=0;A<25&&Poses.IsEmpty();++A){
 const unsigned I=A<9?(A+unsigned(Anchor%9))%9:9+(A-9+unsigned(Anchor%16))%16;
 const double CX=16.*K.X+(I<9?4.+4.*(I%3):2.+4.*((I-9)%4));
 const double CY=16.*K.Y+(I<9?4.+4.*(I/3):2.+4.*((I-9)/4));
 const auto H0=Query(CX,CY);const double Light0=L(CX,CY,H0),Cherry0=CherryDistance(CX,CY);
 const bool Eligible=Habitat(H0,Light0,Cherry0);unsigned HabitatReject=0,ClearReject=0,TerrainReject=0,SupportReject=0;
 ++Tested;EligibleCount+=unsigned(Eligible);
 WetReject+=unsigned(!H0.Valid||H0.Wet||H0.Channel||H0.WaterDepthM>.001);
 GradeReject+=unsigned(H0.Slope>.24||H0.NormalZ<.95);
 MoistureReject+=unsigned(H0.Moisture<.28||H0.Moisture>.80);
 LightReject+=unsigned(Light0<.25||Light0>.82);
 LineageReject+=unsigned(!H0.Biome.Active||H0.Biome.HanamiFloor<=.45||Cherry0>12.);
 RockReject+=unsigned(H0.RockPotential>=.42);
 if(Detail){UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_POCKET_HABITAT tile=%d,%d candidate=%u xy_m=%.6f,%.6f valid=%d active=%d wet=%d channel=%d depth_m=%.6f slope=%.6f normal_z=%.6f moisture=%.6f light=%.6f rock=%.6f floor=%.6f predicted_cherry_share=%.6f actual_cherry_distance_m=%.6f eligible=%d"),K.X,K.Y,I,CX,CY,int32(H0.Valid),int32(H0.Biome.Active),int32(H0.Wet),int32(H0.Channel),H0.WaterDepthM,H0.Slope,H0.NormalZ,H0.Moisture,Light0,H0.RockPotential,H0.Biome.HanamiFloor,H0.Biome.YoshinoShare,Cherry0,int32(Eligible));}
 if(!Eligible)continue;
 Candidate=I;
 for(unsigned N=0;N<Cap;++N){
 const uint64 Id=Mix(Anchor^Mix(uint64(I)*Cap+N+1));
 const double X=CX+(double(N%8)-3.5)*.125+(Unit(Id)-.5)*.008;
 const double Y=CY+(double(N/8)-1.5)*.125+(Unit(Id^0x35)-.5)*.008;
 const auto H=Query(X,Y);if(!Habitat(H,L(X,Y,H),CherryDistance(X,Y))){++HabitatReject;continue;}if(!Safe(X,Y,RadiusM,Id)){++ClearReject;continue;}
 const FVector P=Frame.TransformPosition(FVector(X*100.,Y*100.,H.HeightM*100.));FHitResult Hit;
 if(!Surface.LineTraceComponent(Hit,P+FVector(0,0,30),P-FVector(0,0,30),FCollisionQueryParams::DefaultQueryParam)||Hit.GetComponent()!=&Surface||FVector::Dist(P,Hit.ImpactPoint)>1.5||Hit.ImpactNormal.Z<.95){++TerrainReject;continue;}
 const double Yaw=Unit(Id^0x619)*2.*PI;const FQuat Q=FRotationMatrix::MakeFromZX(Hit.ImpactNormal,FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.)).ToQuat();
 FTransform Pose(Q,Hit.ImpactPoint-Hit.ImpactNormal*.03-Q.RotateVector(FVector(0,0,S->RootPlaneCm)),FVector::OneVector);
 double Gap=0.,Bury=0.;if(!Supports(Surface,Pose,Gap,Bury)){++SupportReject;continue;}
 Poses.Add(Pose);Ids.Add(Id);RootXY.Add(FVector2D(X,Y));
 }
 // A sparse failed candidate is not a pocket. Try the next stable anchor.
 PhysicalReject+=HabitatReject+ClearReject+TerrainReject+SupportReject;
 if(Detail){UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_POCKET_SEARCH tile=%d,%d candidate=%u tested=32 habitat_reject=%u clearance_reject=%u terrain_reject=%u support_reject=%u feasible=%d min_pocket=16"),K.X,K.Y,I,HabitatReject,ClearReject,TerrainReject,SupportReject,Poses.Num());}
 if(Poses.Num()<16){Poses.Reset();Ids.Reset();RootXY.Reset();}
 }
 UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_POCKET_HABITAT_SUMMARY tile=%d,%d tested=%u eligible=%u reject_wet=%u reject_grade=%u reject_moisture=%u reject_light=%u reject_lineage=%u reject_rock=%u root_attempt_reject=%u feasible=%d overlap_reject_counts=1 detail=%d"),K.X,K.Y,Tested,EligibleCount,WetReject,GradeReject,MoistureReject,LightReject,LineageReject,RockReject,PhysicalReject,Poses.Num(),int32(Detail));
 if(Poses.Num()>int32(Cap))return false;
 uint64 Digest=0;double MaxGap=0.,MaxBury=0.;
 if(!Poses.IsEmpty()){
 auto* Batch=NewObject<UInstancedStaticMeshComponent>(&Owner);if(!Batch)return false;
 Owner.AddInstanceComponent(Batch);Batch->SetupAttachment(&Surface);Batch->SetStaticMesh(Mesh);Batch->SetMaterial(0,Mesh->GetMaterial(0));
 Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);Batch->SetCanEverAffectNavigation(false);Batch->SetGenerateOverlapEvents(false);
 Batch->SetEvaluateWorldPositionOffset(false);Batch->SetCastShadow(true);Batch->ComponentTags.Add(TEXT("StudioHanamiCloverPocket"));
 Batch->RegisterComponent();
 const auto Fail=[&](){Owner.RemoveInstanceComponent(Batch);Batch->DestroyComponent();return false;};
 if(!Batch->IsRegistered()||Batch->IsQueryCollisionEnabled()||Batch->GetStaticMesh()!=Mesh||Batch->GetMaterial(0)!=Mesh->GetMaterial(0)||Batch->bEvaluateWorldPositionOffset)return Fail();
 for(int32 I=0;I<Poses.Num();++I){
 const int32 Index=Batch->AddInstance(Poses[I],true);FTransform Actual;double G=0.,B=0.;
 if(Index!=I||!Batch->GetInstanceTransform(Index,Actual,true)||!Actual.Equals(Poses[I],.005)||!Supports(Surface,Actual,G,B))return Fail();
 MaxGap=FMath::Max(MaxGap,G);MaxBury=FMath::Max(MaxBury,B);Digest=Mix(Digest^Ids[I]);
 const auto XY=RootXY[I];const auto Site=Query(XY.X,XY.Y);const double Light=L(XY.X,XY.Y,Site),Distance=CherryDistance(XY.X,XY.Y);
 if(!Habitat(Site,Light,Distance))return Fail();
 const FVector Heel=Actual.TransformPosition(FVector(0,0,S->RootPlaneCm));
 UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_POCKET_ITEM tile=%d,%d anchor=%llu id=%llu index=%d support=6 gap_cm=%.6f bury_cm=%.6f scale=1 actual_registered=1 xy_m=%.6f,%.6f heel_world_cm=%.6f,%.6f,%.6f actual_pose=1 dry=1 depth_m=%.6f slope=%.6f normal_z=%.6f moisture=%.6f light=%.6f rock=%.6f floor=%.6f actual_cherry_distance_m=%.6f"),K.X,K.Y,Anchor,Ids[I],Index,G,B,XY.X,XY.Y,Heel.X,Heel.Y,Heel.Z,Site.WaterDepthM,Site.Slope,Site.NormalZ,Site.Moisture,Light,Site.RockPotential,Site.Biome.HanamiFloor,Distance);
 }
 if(Batch->GetInstanceCount()!=Poses.Num())return Fail();
 Tile.Components.Add(Batch);Tile.CloverPocketComponent=Batch; // same native near-tile lifetime, canonical SeatedItems/stock/digest untouched
 }
 Tile.CloverPocketProcessed=true;Tile.CloverPocketCount=unsigned(Poses.Num());Tile.CloverPocketIds=Digest;
 UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVER_POCKET_TILE tile=%d,%d anchor=%llu candidate=%u actual=%u ids=%016llx gap_cm=%.6f bury_cm=%.6f halo=1 canonical_unchanged=1 static_only=1 biological_stock=0 optical_pending=1 release=0"),K.X,K.Y,Anchor,Candidate,Tile.CloverPocketCount,Digest,MaxGap,MaxBury);
 return true;
}
inline void Retire(AActor& Owner,ForestArt::FNativeTile& Tile){
 if(auto* C=Tile.CloverPocketComponent.Get()){
 Tile.Components.RemoveAll([&](const auto& Entry){return Entry.Get()==C;});
 Owner.RemoveInstanceComponent(C);C->DestroyComponent();
 }
 Tile.CloverPocketComponent.Reset();Tile.CloverPocketProcessed=false;Tile.CloverPocketCount=0;Tile.CloverPocketIds=0;
}
#endif
}
