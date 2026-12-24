#pragma once
#include "CoreMinimal.h"
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UWorld;
namespace Verdant::Lantern
{
enum class Kind : uint8 { Alder,Spruce,Sapling,SpruceSapling,Grass,Fern,Flower,Moss,Roots,Stone,Cliff,Stump,Log,Twig,Litter,Unsupported,Aspen,AspenSapling };
// Physical identities and random streams never depend on these presentation keys.
bool Available();
// Explicit private native trial only, never activates merely from files.
bool AspenTrialRequested();
bool CanUseAspenYoung(double StockHeightCm);
bool Validate();
Kind ForName(const FString& Name);
Kind ForUnderwood(unsigned Code);
UStaticMesh* Static(Kind Role,uint64 Key);
// Select the native regular renderer before registering unsupported Nanite blends.
void ConfigureStaticRendering(UStaticMeshComponent& Component,UStaticMesh* Mesh);
// Exact private derived material mapping only; original reference untouched.
bool BindStaticSourceMaterials(UStaticMeshComponent& Component);
bool StaticSourceMaterialsMatch(const UStaticMeshComponent& Component);
UStaticMesh* StaticYoung(double StockHeightCm,uint64 Key);
UStaticMesh* StaticGroundTwig(double TargetLengthCm,uint64 Key);
FTransform Fit(const FTransform& Original,const FBox& OriginalBounds,const FBox& ArtworkBounds,bool Tree);
bool TryFitGroundTwig(const FTransform& Original,const FBox& StockBounds,const FBox& ScannedBounds,FTransform& Out);
void Record(const FString& Role,const FString& Asset,const TArray<FTransform>& Poses);
UMaterialInterface* ComparisonFloor(UMaterialInterface* Canonical);
bool ConfigureFloor(UMaterialInstanceDynamic* Ground);
double DynamicWindAmplitude(UWorld* World);
void ApplyWind(UWorld* World,const FVector2D& Wind,double ReferenceSpeed);
}
