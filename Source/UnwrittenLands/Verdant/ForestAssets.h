#pragma once
#include "Arbor/Broadleaf.h"
#include "WoodlandDisplay.h"
#include "Arbor/Leader.h"
#include "Arbor/SpruceFlush.h"
#include "Arbor/Folia.h"
#include "Arbor/Hillwood.h"
#include "Arbor/Competition.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Arbor/Living.h"
#include "Arbor/Mantle101.h"
#include "Arbor/SugarLift.h"
#include "Arbor/Shoulder.h"
#endif
#include "Arbor/Scaffold.h"
#include "Arbor/Palmate.h"
#include "Arbor/Underspray.h"
#include "Engine/AssetManager.h"
#include "Misc/PackageName.h"
#include "Engine/StreamableManager.h"

namespace Verdant::Wildwood
{
inline FString ForestPath(const FString& Name)
{
    return FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),*Name,*Name);
}
inline constexpr const TCHAR* BoughNames[]={TEXT("M_BoughSpruce"),TEXT("M_BoughMaple"),TEXT("M_BoughBirch")};
inline constexpr const TCHAR* LeafNames[]={TEXT("M_SunleafSpruce"),TEXT("M_SunleafMaple"),TEXT("M_SunleafBirch")};
inline FString BoughPath(int Index,bool Leaves=false)
{
    const auto* Name=Leaves ? LeafNames[Index] : BoughNames[Index];
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Leaves && Index==1 && ReviewLayer(TEXT("OrdinalMaple"))) Name=TEXT("M_OrdinalMaple");
#endif
    return FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Bough/%s.%s"),Name,Name);
}

inline bool MovingBoughs()
{
    return NewStand() && WideCanopy() && !ReviewLayer(TEXT("WoodlandBoughControl"));
}

inline FString TreeMesh(unsigned Code,const Arbor::Stand::CrownMesh* Crown)
{
    if (Crown) return FString::Printf(TEXT("SM_Broadleaf_%s"),UTF8_TO_TCHAR(Crown->Name));
    if (Code==202) return TEXT("SM_SugarMapleCove_Vault");
    const auto* Row=Arbor::Stand::MeshFor(Code);
    return FString::Printf(TEXT("SM_%s_%s"),UTF8_TO_TCHAR(Row->MeshStem),UTF8_TO_TCHAR(Row->Variant));
}

// Same placement, contact, trunk and weather as the original form.
inline const uint32* DisplayMesh(unsigned Code,const Arbor::Stand::CrownMesh* Crown,FString& Name)
{
    if (Code<200 && DisplayLayer(TEXT("WildwoodLeader")))
    {
        if (const auto* Tree=Arbor::Stand::LeaderFor(Code))
        {
            Name=UTF8_TO_TCHAR(Tree->Mesh);
            return Tree->Triangles;
        }
    }
    if (Code>=200 && DisplayLayer(TEXT("WildwoodFolia")))
    {
        if (const auto* Tree=Arbor::Stand::FoliaFor(Code,Crown ? Crown->Slot : 0u))
        {
            Name=FString::Printf(TEXT("SM_Folia_%s"),UTF8_TO_TCHAR(Tree->Name));
            return Tree->Triangles;
        }
    }
    return nullptr;
}

// The same three physical slots also carry the hillside split. Do not
// request a partial set, or switch individual trees as a view moves.
inline bool CompetitionAvailable()
{
    if (!ReviewLayer(TEXT("WoodlandCompetition")) || !NewStand() || !WideCanopy()) return false;
    for (const auto& Form:Arbor::Stand::Competition101)
        if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(
                ForestPath(UTF8_TO_TCHAR(Form.Mesh))))) return false;
    return true;
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
inline bool MantleAvailable()
{
    if (!ReviewLayer(TEXT("MantleCanopy")) || !ReviewLayer(TEXT("O11CanopyAudit")) ||
        ReviewLayer(TEXT("LivingCanopy")) || ReviewLayer(TEXT("WoodlandCompetition")) ||
        !NewStand() || !WideCanopy() || !ShowMidstory()) return false;
    for (const auto& Form:Arbor::Stand::Mantle101)
        if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(
                ForestPath(UTF8_TO_TCHAR(Form.Mesh))))) return false;
    return true;
}

inline bool SugarReview()
{
    return ReviewLayer(TEXT("O11CanopyAudit")) &&
        (ReviewLayer(TEXT("SugarLiftCanopy")) != ReviewLayer(TEXT("PalmateCanopy"))) &&
        !ReviewLayer(TEXT("MantleCanopy")) && !ReviewLayer(TEXT("LivingCanopy")) &&
        !ReviewLayer(TEXT("WoodlandCompetition")) &&
        NewStand() && WideCanopy() && ShowMidstory();
}

inline bool ShoulderReview()
{
    // SugarLift on 11202 is the only paired treatment. Keep the walk,
    // region diagnostics and hidden-canopy depth control available.
    return ReviewLayer(TEXT("ShoulderCanopy")) && ReviewLayer(TEXT("O11CanopyAudit")) &&
        !ReviewLayer(TEXT("PalmateCanopy")) && !ReviewLayer(TEXT("MantleCanopy")) &&
        !ReviewLayer(TEXT("LivingCanopy")) && !ReviewLayer(TEXT("WoodlandCompetition")) &&
        !ReviewLayer(TEXT("WoodlandShoulderControl")) && !ReviewLayer(TEXT("V15Stand")) &&
        !ReviewLayer(TEXT("LivingCanopyGroves")) && !ReviewLayer(TEXT("WoodlandHillside")) &&
        !ReviewLayer(TEXT("WoodlandOriginalLeaves")) && MovingBoughs() && UprightMaple() && ShowMidstory();
}

inline bool LivingAvailable()
{
    if (!ReviewLayer(TEXT("LivingCanopy")) || ReviewLayer(TEXT("WoodlandCompetition")) ||
        !NewStand() || !WideCanopy()) return false;
    for (const auto& Form:Arbor::Stand::Living101)
        if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(
                ForestPath(UTF8_TO_TCHAR(Form.Mesh))))) return false;
    return true;
}
#endif

// The timing walk uses the regular asset path without per-tree observation.
// Archive comparisons retain their original tree set.
inline bool FieldVault()
{
    return UprightMaple() && ShowMidstory() && MovingBoughs() &&
        (ReviewLayer(TEXT("CanopyPace")) || ReviewLayer(TEXT("HeightStudy")) ||
         (!ReviewLayer(TEXT("O11CanopyAudit")) && !ReviewLayer(TEXT("LivingCanopyWalk")))) &&
        !ReviewLayer(TEXT("OriginalVault")) &&
        !ReviewLayer(TEXT("LivingCanopy")) && !ReviewLayer(TEXT("MantleCanopy")) &&
        !ReviewLayer(TEXT("ShoulderCanopy")) && !ReviewLayer(TEXT("SugarLiftCanopy")) &&
        !ReviewLayer(TEXT("PalmateCanopy")) && !ReviewLayer(TEXT("WoodlandCompetition"));
}

inline TSharedPtr<FStreamableHandle> PrefetchTrees()
{
    TArray<FSoftObjectPath> Paths;
    Paths.Emplace(ForestPath(TEXT("M_RedSpruceCove")));
    if (MovingBoughs())
        for (int I=0;I<3;++I)
        {
            const auto Path=BoughPath(I,!ReviewLayer(TEXT("WoodlandOriginalLeaves")));
            if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))
                Paths.Emplace(Path);
            else
                Paths.Emplace(BoughPath(I));
        }
    auto Add=[&](unsigned Code,const Arbor::Stand::CrownMesh* Crown)
    {
        Paths.Emplace(ForestPath(TreeMesh(Code,Crown)));
        FString Candidate;
        if (DisplayMesh(Code,Crown,Candidate)) Paths.Emplace(ForestPath(Candidate));
    };
    for (unsigned Code:{101u,102u,103u,201u,202u,203u,301u,302u}) Add(Code,nullptr);
    for (const auto& Crown:Arbor::Stand::Broadleaf) Add(Crown.Code,&Crown);
    if (DisplayLayer(TEXT("WildwoodSpire")))
    {
        for (const auto& Shape:Arbor::Stand::SpireCrowns)
            Paths.Emplace(ForestPath(UTF8_TO_TCHAR(Shape.Mesh)));
        if (DisplayLayer(TEXT("WildwoodSpruceFlush")))
            for (const auto& Shape:Arbor::Stand::SpruceFlush)
                Paths.Emplace(ForestPath(UTF8_TO_TCHAR(Shape.Mesh)));
    }
    if (NewStand())
    {
        Paths.Emplace(ForestPath(UTF8_TO_TCHAR(Arbor::Hillside::Mesh)));
        for (const auto& Tree:Arbor::Hillside::Hillwood)
            Paths.Emplace(ForestPath(UTF8_TO_TCHAR(Tree.Mesh)));
        // All three crown slots are required. Retain the previous complete
        // display for legacy saves and for an unavailable replacement set.
        if (WideCanopy())
            for (const auto& Tree:Arbor::Stand::Canopy101)
                Paths.Emplace(ForestPath(UTF8_TO_TCHAR(Tree.Mesh)));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (MantleAvailable())
            for (const auto& Tree:Arbor::Stand::Mantle101)
                Paths.Emplace(ForestPath(UTF8_TO_TCHAR(Tree.Mesh)));
        if (SugarReview())
        {
            const auto& Form=ReviewLayer(TEXT("PalmateCanopy")) ? Arbor::Hillside::Palmate : Arbor::Hillside::SugarLift;
            const auto Path=ForestPath(UTF8_TO_TCHAR(Form.Mesh));
            if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))
                Paths.Emplace(Path);
        }
        if (ShoulderReview())
        {
            const auto Path=ForestPath(UTF8_TO_TCHAR(Arbor::Hillside::Shoulder.Mesh));
            if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))
                Paths.Emplace(Path);
        }
        if (LivingAvailable())
            for (const auto& Tree:Arbor::Stand::Living101)
                Paths.Emplace(ForestPath(UTF8_TO_TCHAR(Tree.Mesh)));
#endif
        if (CompetitionAvailable())
            for (const auto& Tree:Arbor::Stand::Competition101)
                Paths.Emplace(ForestPath(UTF8_TO_TCHAR(Tree.Mesh)));
        for (const auto& Tree:Arbor::Hillside::Bankwood)
            Paths.Emplace(ForestPath(UTF8_TO_TCHAR(Tree.Mesh)));
        if (FieldVault())
        {
            const auto Path=ForestPath(UTF8_TO_TCHAR(Arbor::Hillside::Palmate.Mesh));
            if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))
                Paths.Emplace(Path);
        }
        if (UprightMaple())
        {
            const auto Path=ForestPath(UTF8_TO_TCHAR(Arbor::Hillside::ScaffoldReach.Mesh));
            if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))
                Paths.Emplace(Path);
        }
    }
    if (RunningWater() && FPackageName::DoesPackageExist(RunPackage))
        Paths.Emplace(RunObject);
    if (YoungForest())
    {
        for (const auto& Form:Arbor::Underspray::Forms)
        {
            const auto Path=ForestPath(FString::Printf(TEXT("SM_Underspray_%s"),UTF8_TO_TCHAR(Form.Name)));
            if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))
                Paths.Emplace(Path);
        }
    }
    // Start the checked material chain with the trees while the destination
    // is highlighted. Keep the existing handle, residency and release owner.
    if (!Comparison())
    {
        for (const TCHAR* Layer : {TEXT("Escarpment"),TEXT("Fracture"),TEXT("Catchment"),
                                   TEXT("Litter"),TEXT("Drift"),TEXT("Swale"),TEXT("Mulch")})
        {
            const FString Package=FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/%s/MI_%s"),Layer,Layer);
            if (FPackageName::DoesPackageExist(Package))
                Paths.Emplace(Package+TEXT(".MI_")+Layer);
        }
    }
    return UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
}
}
