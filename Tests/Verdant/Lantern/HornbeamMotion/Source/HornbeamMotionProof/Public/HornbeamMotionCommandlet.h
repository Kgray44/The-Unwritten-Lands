#pragma once
#include "Commandlets/Commandlet.h"
#include "HornbeamMotionCommandlet.generated.h"
UCLASS()
class UHornbeamMotionCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UHornbeamMotionCommandlet();
    virtual int32 Main(const FString& Params) override;
};
