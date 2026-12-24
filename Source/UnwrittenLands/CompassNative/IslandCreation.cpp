#include "IslandCreation.h"
#include "../Horizon.h"
#include "../Compass/DomainContracts.h"
#include "Async/Async.h"
#include "Async/TaskGraphInterfaces.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include <atomic>

namespace CompassNative
{
namespace IslandHost
{
using Compass::Values;
using Compass::Creation::IslandRecipe;
std::atomic_bool SketchWorker{false};
FString IslandText(const std::string& Text){return UTF8_TO_TCHAR(Text.c_str());}
FIslandRecipe NativeRecipe(const IslandRecipe& R){FIslandRecipe N;N.Seed=R.Seed;N.Radius=float(R.RadiusM);N.Relief=float(R.ReliefM);N.Version=R.Version;N.ForestVersion=R.ForestVersion;N.BankEdition=R.BankEdition;return N;}
Values ActualRules(const IslandRecipe& R){return {{"World.Creation.Seed",std::int64_t(R.Seed)},{"World.Creation.Radius",R.RadiusM},{"World.Creation.Relief",R.ReliefM}};}
}
TSharedPtr<FIslandCreation> FIslandCreation::Open(AHorizonController* Controller)
{
    FGuid Source;int32 Version=0;AIsland* Land=nullptr;
    if(!Controller||!Controller->CompassIslandSource(Source,Version,&Land)||!Land)return nullptr;
    TSharedPtr<FIslandCreation> Result=MakeShareable(new FIslandCreation(Controller,Land,Source,Version));
    return Result->Flow?Result:TSharedPtr<FIslandCreation>{};
}
FIslandCreation::FIslandCreation(AHorizonController* Controller,AIsland* Land,FGuid Source,int32 Version)
    : PC(Controller),Pawn(Controller->GetPawn()),SourceActor(Land),SourceWorld(Controller->GetWorld()),Origin(Source),Arrival(FGuid::NewGuid()),Stamp(FDateTime::UtcNow().GetTicks()),RecipeVersion(Version)
{
    if(!Compass::Contracts::RegisterCreation(Registry,{"genesis.recipe.edit"})||!Registry.Seal())return;
    Operation=TCHAR_TO_UTF8(*Arrival.ToString());
    Compass::Creation::Draft Initial;Initial.Name="New island";Initial.Recipe.Version=Version;Initial.Recipe.Seed=int32(FGuid::NewGuid().A);Initial.Rules=IslandHost::ActualRules(Initial.Recipe);
    Compass::Creation::Owner Authority;
    Authority.Validate=[this](const Compass::Creation::Draft& D){
        if(!Current()||!IslandCreation::Valid(D.Recipe)||D.Recipe.Version!=RecipeVersion||D.Name!="New island"||D.Rules!=IslandHost::ActualRules(D.Recipe))
            return Compass::Result::Reject("The native solo island owner or admitted recipe changed. No shared rule was applied.");
        return Compass::Result::Success();};
    Authority.Create=[this](std::string_view Op,const Compass::Creation::Draft& D,const Compass::Creation::Preview& P){return Publish(Op,D,P);};
    Authority.Lookup=[this](std::string_view Op){return Lookup(Op);};
    Flow=std::make_unique<Compass::Creation::Session>(Registry,std::move(Authority),std::move(Initial));
}
FIslandCreation::~FIslandCreation(){if(Flow)Flow->CancelPreview();}
bool FIslandCreation::Current()const
{
    FGuid Source;int32 Version=0;AIsland* Land=nullptr;
    return PC.IsValid()&&Pawn.IsValid()&&SourceActor.IsValid()&&SourceWorld.IsValid()&&PC->GetPawn()==Pawn.Get()&&
        PC->GetWorld()==SourceWorld.Get()&&PC->CompassIslandSource(Source,Version,&Land)&&Land==SourceActor.Get()&&Source==Origin&&Version==RecipeVersion;
}
const Compass::Creation::Draft& FIslandCreation::Draft()const{return Flow->Pending();}
bool FIslandCreation::Edit(Compass::Creation::IslandRecipe Recipe,bool CustomSeed,FString& Reason)
{
    if(!Flow)return false;
    auto D=Flow->Pending();D.Recipe=Recipe;D.CustomSeed=CustomSeed;D.Rules=IslandHost::ActualRules(Recipe);
    if(D==Flow->Pending()){Reason.Reset();return true;}
    const auto R=Flow->Edit(std::move(D));Reason=R?FString():IslandHost::IslandText(R.Reason);if(R)Picture.reset();return bool(R);
}
bool FIslandCreation::SetPreset(int32 Index,FString& Reason)
{
    if(Index<0||Index>2)return false;
    return Edit(IslandCreation::Preset(Index,Draft().Recipe),Draft().CustomSeed,Reason);
}
bool FIslandCreation::RandomSeed(FString& Reason)
{
    auto R=Draft().Recipe;R.Seed=int32(FGuid::NewGuid().A);return Edit(R,false,Reason);
}
void FIslandCreation::Preview(TFunction<void(FString)> Done)
{
    if(!Flow||Waiting||!Current()||IslandHost::SketchWorker.exchange(true)){Done(TEXT("An isolated terrain sample is already running, or the owner is unavailable."));return;}
    const auto Ticket=Flow->BeginPreview();if(!Ticket){IslandHost::SketchWorker=false;Done(TEXT("Invalid creation draft."));return;}
    Picture.reset();Waiting=true;
    const auto Input=Draft();const auto Weak=TWeakPtr<FIslandCreation>(AsShared());
    Async(EAsyncExecution::ThreadPool,[Weak,Input,Ticket=*Ticket,Done=MoveTemp(Done)]()mutable{
        // Ordinary Genesis versions only. The worker receives immutable scalar
        // recipe data and samples the same Coast generator, never a live world.
        const auto Sample=IslandCreation::Sample(Input.Recipe);
        const uint32 Terrain=Sample?AIsland::RecipeDigest(IslandHost::NativeRecipe(Input.Recipe)):0;
        if(IsEngineExitRequested()||!FTaskGraphInterface::IsRunning()){IslandHost::SketchWorker=false;return;}
        AsyncTask(ENamedThreads::GameThread,[Weak,Input,Ticket,Done=MoveTemp(Done),Sample,Terrain]()mutable{
            IslandHost::SketchWorker=false;const auto Self=Weak.Pin();if(!Self)return;Self->Waiting=false;
            if(!Self->Current()||!Sample||!Terrain){Done(TEXT("No valid terrain preview. Nothing saved."));return;}
            Compass::Creation::Preview P;P.Ticket=Ticket;P.Inputs=Input;P.TerrainDigest=Terrain;P.LayoutDigest=Sample->Signature;
            P.Summary="Coarse generated island terrain only; no live geography, resources, trees or confirmed collision.";
            const auto Attached=Self->Flow->Attach(std::move(P));
            if(!Attached){Done(IslandHost::IslandText(Attached.Reason));return;}
            Self->Picture=Sample;Done(TEXT("Preview ready. Review the recipe and map before creating."));
        });
    });
}
bool FIslandCreation::HasPreview()const{return Flow&&Flow->Sample()&&Picture&&Current()&&!Waiting;}
FString FIslandCreation::Summary()const
{
    const auto& R=Draft().Recipe;
    FString Text=FString::Printf(TEXT("Seed %d | Radius %.0f m | Relief %.0f m | Genesis v%d\nEarth physics and the existing solo arrival rules remain unchanged. A new unique arrival is saved; your previous waymarks stay intact."),R.Seed,R.RadiusM,R.ReliefM,R.Version);
    if(HasPreview())Text+=FString::Printf(TEXT("\nCoarse terrain: %.0f%% land samples; %.1f to %.1f m ASL. Exact terrain signature %08x. This is a new sample, not a live-world map or a landing guarantee."),
        100.*Picture->LandCells/(IslandCreation::Side*IslandCreation::Side),Picture->MinCm*.01,Picture->MaxCm*.01,uint32(Flow->Sample()->TerrainDigest));
    return Text;
}
TSharedRef<SWidget> FIslandCreation::SketchWidget()const
{
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto Ink=SNew(SVerticalBox);
    if(!HasPreview())return SNew(STextBlock).Text(FText::FromString(TEXT("No current map. Generate a preview.")));
    Ink->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("N    /    COARSE ISLAND INK    /    Sea to high relief")))];
    for(int Y=0;Y<IslandCreation::Side;++Y){auto Row=SNew(SHorizontalBox);
        for(int X=0;X<IslandCreation::Side;++X){const int H=Picture->HeightCm[Y*IslandCreation::Side+X];
            const FLinearColor Color=H<=0?FLinearColor(.12f,.28f,.36f):H<500?FLinearColor(.49f,.44f,.27f):H<2400?FLinearColor(.28f,.44f,.28f):FLinearColor(.66f,.60f,.43f);
            Row->AddSlot().FillWidth(1.f).Padding(.5f)[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Color).Padding(0)[SNew(SBox).HeightOverride(8.f)]];}
        Ink->AddSlot().AutoHeight()[Row];}
    return Ink;
}
std::optional<Compass::Creation::Created> FIslandCreation::Lookup(std::string_view Op)
{
    if(Op!=Operation||!Flow||!Flow->Sample()||!PC.IsValid())return std::nullopt;
    FString Slot;const auto& P=*Flow->Sample();
    const auto Actual=IslandCreation::Sample(P.Inputs.Recipe);if(!Actual||Actual->Signature!=P.LayoutDigest)return std::nullopt;
    if(!PC->CompassIslandReceipt(Arrival,Stamp,IslandHost::NativeRecipe(P.Inputs.Recipe),uint32(P.TerrainDigest),Slot))return std::nullopt;
    Outcome=TEXT("Exact arrival already saved. No duplicate created; open it from the Journal.");Entered=false;
    return Compass::Creation::Created{Operation,TCHAR_TO_UTF8(*Arrival.ToString()),P.Inputs,P.TerrainDigest,P.LayoutDigest,true,true};
}
std::optional<Compass::Creation::Created> FIslandCreation::Publish(std::string_view Op,const Compass::Creation::Draft& D,const Compass::Creation::Preview& P)
{
    if(Op!=Operation||!Current()||!Picture||P.Inputs!=D||P.LayoutDigest!=Picture->Signature)return std::nullopt;
    const auto Actual=IslandCreation::Sample(D.Recipe);if(!Actual||Actual->Signature!=P.LayoutDigest)return std::nullopt;
    FString Slot;
    if(!PC->CreateCompassIsland(Origin,Arrival,Stamp,IslandHost::NativeRecipe(D.Recipe),uint32(P.TerrainDigest),Slot,Outcome,Entered))return std::nullopt;
    return Compass::Creation::Created{Operation,TCHAR_TO_UTF8(*Arrival.ToString()),D,P.TerrainDigest,P.LayoutDigest,true,true};
}
bool FIslandCreation::Create(FString& Note,bool& bEntered)
{
    bEntered=false;
    if(!Flow){Note=TEXT("Creation owner unavailable.");return false;}
    const auto R=Flow->Create(Operation);
    Note=Outcome.IsEmpty()?IslandHost::IslandText(R.Reason):Outcome;bEntered=R&&Entered;return bool(R);
}
}
