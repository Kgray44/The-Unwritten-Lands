// Private editor commandlet only. The author and reload phases run in separate processes.
#include "WoodBodiesUE.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StaticMeshCompiler.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "UObject/SavePackage.h"
#include "UObject/StrongObjectPtr.h"

namespace Verdant::Relics::Bodies::Author
{
static constexpr unsigned Codes[]={Uprooted,Hollow,Undercut};

static bool Visit(bool Create)
{
    const auto* Cmd=FCommandLine::Get();
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
    const FString Stop=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD"));
    const FString Project=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
    if (!Trial3303::Selected || !IsInGameThread() || !IsRunningCommandlet() ||
        FApp::IsGame() || !FApp::IsUnattended() || !FParse::Param(Cmd,TEXT("RenderOffscreen")) ||
        Root.IsEmpty() || Stop.IsEmpty() || !FPaths::IsUnderDirectory(Project,Root/TEXT("Tests")) ||
        !FPaths::FileExists(Project/TEXT("ArborWindfall.uproject"))) return false;

    if (FParse::Param(Cmd,TEXT("WoodlandRootBark"))!=RootBark()) return false;
    const int32 Begin=RootBark() ? 2 : 0;
    const auto Ready=[&](){return !FPaths::FileExists(Stop);};
    const auto Check=[](UStaticMesh* Mesh,unsigned Code,bool Copy)
    {
        FBarkMiss Miss;
        if (BarkFits(Mesh,Code,Copy,Miss) && (!Copy || Matches(Mesh,Code))) return true;
        UE_LOG(LogTemp,Error,TEXT("WOOD_BAKE rejected=%u copy=%d tier=%d vertex=%u face=%d tips=%u rib=%.5f"),
            Code,int(Copy),Miss.Tier,Miss.Index,Miss.Face,Miss.FoundTips,Miss.RibCm);
        return false;
    };
    TStrongObjectPtr<UStaticMesh> Originals[3],Copies[3];
    FString Files[3];
    // Only the inspected mesh needs completed CPU render data. Leave unrelated
    // material and project compilation to the editor.
    const auto Finish=[](UStaticMesh* Mesh)
    {
        if (Mesh) FStaticMeshCompilingManager::Get().FinishCompilation(MakeArrayView(&Mesh,1));
    };
    for (int32 I=Begin;I<3;++I)
    {
        if (!Ready()) return false;
        const unsigned Code=Codes[I];
        const FString Target=FPackageName::ObjectPathToPackageName(Path(Code));
        Files[I]=FPackageName::LongPackageNameToFilename(Target,FPackageName::GetAssetPackageExtension());
        if (!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Files[I]),
            Project/TEXT("Content/UnwrittenLands/Verdant/Relics")) ||
            FPaths::FileExists(Files[I])==Create || FindPackage(nullptr,*Target)) return false;
        Originals[I].Reset(LoadObject<UStaticMesh>(nullptr,*Path(Code,false)));
        Finish(Originals[I].Get());
        if (!Check(Originals[I].Get(),Code,false)) return false;
        Copies[I].Reset(Create ? StageCopy(Originals[I].Get(),Code) : LoadObject<UStaticMesh>(nullptr,*Path(Code)));
        Finish(Copies[I].Get());
        if (!Copies[I].IsValid() || Copies[I]->GetMaterial(0)!=Originals[I]->GetMaterial(0)) return false;
        if (Create)
        {
            if (!AuthorNew(Originals[I].Get(),Copies[I].Get(),Code)) return false;
            Finish(Copies[I].Get());
        }
        if (!Check(Copies[I].Get(),Code,true)) return false;
        UE_LOG(LogTemp,Display,TEXT("WOOD_BAKE code=%u levels=4 capsules=%d"),Code,int(For(Code)->Count));
    }
    if (!Create) return Ready();
    FSavePackageArgs Save;
    Save.TopLevelFlags=RF_Public|RF_Standalone;
    for (int32 I=Begin;I<3;++I)
    {
        UPackage* Package=Copies[I]->GetOutermost();
        if (!Ready() || FPackageName::DoesPackageExist(Package->GetName()) ||
            FPaths::FileExists(Files[I]) || !UPackage::SavePackage(Package,Copies[I].Get(),*Files[I],Save))
            return false;
    }
    return true;
}

static FAutoConsoleCommand Command(TEXT("Genesis.WoodBodies"),
    TEXT("Inspect all three private windfall derivatives, or prepare an entirely new set."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        const bool Create=FParse::Param(FCommandLine::Get(),TEXT("AuthorWoodBodies"));
        const bool Read=FParse::Param(FCommandLine::Get(),TEXT("CheckWoodBodies"));
        if (Create==Read || !Visit(Create))
        {
            UE_LOG(LogTemp,Error,TEXT("WOOD_BAKE refused"));
            return;
        }
        if (RootBark())
        {
            UE_LOG(LogTemp,Display,TEXT("WOOD_BAKE version=3303 create=%d forms=1 levels=4 surface=7901"),int(Create));
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("WOOD_BAKE version=3303 create=%d forms=3 levels=12"),int(Create));
        }
    }));
}
#endif
