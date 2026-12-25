#pragma once
#include "CoreMinimal.h"
class AActor;class UStaticMeshComponent;
namespace WildwoodStudio::ShrubOptical
{
struct FSource {const TCHAR* Path;FVector ActualRoot;double HeightCm;FVector Basal[6];FVector LowerStem;FVector Upper[2];};
const FSource* Source(int32 Variant);
bool Scope(AActor& Owner,FString& Dir);
bool VerifyPrivateAssets(AActor& Owner);
UStaticMeshComponent* MakeSpecimen(AActor& Owner,int32 Variant,const FVector& Root);
bool ReadSpecimen(const UStaticMeshComponent& C,int32 Variant,const FVector& ExpectedRoot);
void ReleaseShrub(TWeakObjectPtr<UStaticMeshComponent>& C);
}
