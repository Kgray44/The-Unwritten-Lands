#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/WorldSubsystem.h"
#include "IngenuityField.generated.h"

class AHorizonController;
class AIngenuityBench;
class AIsland;
class USceneComponent;

// Private editor-game trial only. No map edits, replicated state or save slot.
UCLASS()
class UIngenuityField : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void OnWorldEndPlay(UWorld& InWorld) override;
private:
#if WITH_EDITOR
    FTSTicker::FDelegateHandle Timer;
    TWeakObjectPtr<AIngenuityBench> Stand;
    TWeakObjectPtr<USceneComponent> WalkerRoot;
    FDelegateHandle Moved;
    double Deadline=0.;
    bool Automatic=false;
    int32 Attempts=0;
    bool Pulse(float Seconds);
    bool Install(AHorizonController& PC,AIsland& Island);
    void Retire();
    bool Stop(const TCHAR* Reason);

    int32 ReviewStep=0;
    float ReviewTime=0.f;
    void Review(AHorizonController& PC,AIngenuityBench& Bench);
#endif
};
