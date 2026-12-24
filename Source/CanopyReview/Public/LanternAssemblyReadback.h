#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LanternAssemblyReadback.generated.h"

class USkeletalMesh;
class UStaticMesh;

// Editor-only native data accessor. The assembly is source artwork; never
// emit this private result to Git, a shipping binary, or a public report.
UCLASS()
class CANOPYREVIEW_API ULanternAssemblyReadback : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="Private Lantern diagnostics")
    static FString Inspect(USkeletalMesh* Mesh);
    UFUNCTION(BlueprintCallable,Category="Private Lantern diagnostics")
    static FString InspectStaticDistanceField(UStaticMesh* Mesh);
    UFUNCTION(BlueprintCallable,Category="Private Lantern diagnostics")
    static bool ConfigureStaticAssembly(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts);
    UFUNCTION(BlueprintCallable,Category="Private Lantern diagnostics")
    static bool VerifyStaticAssembly(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts);
    UFUNCTION(BlueprintCallable,Category="Private Lantern diagnostics")
    static FString InspectMatureTreeRepresentation(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts);
    UFUNCTION(BlueprintCallable,Category="Private Lantern diagnostics")
    static FString ConfigureMatureQualityProxy(UStaticMesh* Original,UStaticMesh* Candidate);
    UFUNCTION(BlueprintCallable,Category="Private Lantern diagnostics")
    static FString InspectMatureQualityProxy(USkeletalMesh* Source,UStaticMesh* Target,const TArray<UStaticMesh*>& Parts,UStaticMesh* Candidate);
};
