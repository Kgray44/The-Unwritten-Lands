#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "FieldRuntime.generated.h"

struct FGroundMachine;
struct FFieldSpool;
struct FFieldDevices;

UCLASS()
class UFieldRuntime final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
    friend struct FFieldDevices;
    TSharedPtr<FGroundMachine> Machine;
    TSharedPtr<FFieldSpool> Spool;
    void EndSession();
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual bool IsTickable() const override;
    virtual void Tick(float Seconds) override;
    virtual TStatId GetStatId() const override;
    virtual void Deinitialize() override;
    virtual void OnWorldEndPlay(UWorld& World) override;
};
