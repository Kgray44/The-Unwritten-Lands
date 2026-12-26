#pragma once
#include "Commandlets/Commandlet.h"
#include "LanternPivotAuditCommandlet.generated.h"

UCLASS()
class ULanternPivotAuditCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    virtual int32 Main(const FString& Params) override;
};
