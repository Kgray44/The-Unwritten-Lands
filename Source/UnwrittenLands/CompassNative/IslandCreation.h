#pragma once
#include "CoreMinimal.h"
#include "IslandSketch.h"
#include <memory>
class AHorizonController;
class APawn;
class AIsland;
class UWorld;
class SWidget;

namespace CompassNative
{
// One menu-scoped creation draft, tied to a real solo Genesis owner and held
// separately from the current journey, settings metadata and save records.
class FIslandCreation : public TSharedFromThis<FIslandCreation>
{
public:
    static TSharedPtr<FIslandCreation> Open(AHorizonController* Controller);
    ~FIslandCreation();
    bool Current()const;
    const Compass::Creation::Draft& Draft()const;
    bool Edit(Compass::Creation::IslandRecipe Recipe,bool CustomSeed,FString& Reason);
    bool SetPreset(int32 Index,FString& Reason);
    bool RandomSeed(FString& Reason);
    void Preview(TFunction<void(FString)> Done);
    bool HasPreview()const;
    bool Busy()const {return Waiting;}
    FString Summary()const;
    TSharedRef<SWidget> SketchWidget()const;
    bool Create(FString& Note,bool& Entered);
private:
    FIslandCreation(AHorizonController* Controller,AIsland* Land,FGuid Source,int32 Version);
    std::optional<Compass::Creation::Created> Lookup(std::string_view Operation);
    std::optional<Compass::Creation::Created> Publish(std::string_view Operation,const Compass::Creation::Draft&,const Compass::Creation::Preview&);
    Compass::Registry Registry;
    std::unique_ptr<Compass::Creation::Session> Flow;
    TWeakObjectPtr<AHorizonController> PC;
    TWeakObjectPtr<APawn> Pawn;
    TWeakObjectPtr<AIsland> SourceActor;
    TWeakObjectPtr<UWorld> SourceWorld;
    FGuid Origin,Arrival;
    int64 Stamp=0;
    int32 RecipeVersion=0;
    std::string Operation;
    std::optional<IslandCreation::Sketch> Picture;
    FString Outcome;
    bool Waiting=false,Entered=false;
};
}
