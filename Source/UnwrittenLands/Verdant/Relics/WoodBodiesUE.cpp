// Private editor commandlet only. The author and reload phases run in separate processes.
#include "WoodBodiesUE.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StaticMeshCompiler.h"
#include "Rendering/ColorVertexBuffer.h"
#include <algorithm>
#include <array>
#include <vector>
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "UObject/SavePackage.h"
#include "UObject/StrongObjectPtr.h"

namespace Verdant::Relics::Bodies::Author
{
static constexpr unsigned Codes[]={Uprooted,Hollow,Undercut};

// Compare built triangle corners, independent of face ordering and seam
// splits. Preserve winding. Never load the control in the player or at
// registration time. This is for the private bake and cold reload only.
using Corner=std::array<float,9>; // position, rigid alpha, UV0, linear RGB bytes
using Face=std::array<Corner,3>;
static bool ReadFaces(const UStaticMesh& Mesh,int32 Level,std::vector<Face>& Out)
{
    const auto* Data=Mesh.GetRenderData();
    if (!Data || Data->LODResources.Num()!=4 || Data->GetCurrentFirstLODIdx(0)!=0) return false;
    const auto& Tier=Data->LODResources[Level];
    const auto& Pos=Tier.VertexBuffers.PositionVertexBuffer;
    const auto& UV=Tier.VertexBuffers.StaticMeshVertexBuffer;
    const auto& Colour=Tier.VertexBuffers.ColorVertexBuffer;
    const uint32 N=Pos.GetNumVertices();
    if (!N || !Pos.GetAllowCPUAccess() || !Pos.GetVertexData() ||
        !Colour.GetAllowCPUAccess() || !Colour.GetVertexData() || Colour.GetNumVertices()!=N ||
        !UV.GetAllowCPUAccess() || !UV.GetTexCoordData() || !UV.GetNumTexCoords() || UV.GetNumVertices()!=N ||
        !Tier.IndexBuffer.GetAllowCPUAccess() || Tier.Sections.Num()!=1) return false;
    const auto Indices=Tier.IndexBuffer.GetArrayView();
    if (uint32(Indices.Num())!=3u*Art::Find(Undercut)->Triangles[Level]) return false;
    for (int32 Start=0;Start<Indices.Num();Start+=3)
    {
        Face Tri;
        for (int32 I=0;I<3;++I)
        {
            const uint32 J=Indices[Start+I];
            if (J>=N) return false;
            const auto P=Pos.VertexPosition(J);
            const auto U=UV.GetVertexUV(J,0);
            const FColor C=Colour.VertexColor(J);
            if (P.ContainsNaN() || !FMath::IsFinite(U.X) || !FMath::IsFinite(U.Y)) return false;
            Tri[I]={P.X,P.Y,P.Z,float(C.A),U.X,U.Y,float(C.R),float(C.G),float(C.B)};
        }
        std::rotate(Tri.begin(),std::min_element(Tri.begin(),Tri.end()),Tri.end());
        Out.push_back(Tri);
    }
    std::sort(Out.begin(),Out.end());
    return true;
}

static bool CompareArch(UStaticMesh* Control,UStaticMesh* Source,UStaticMesh* Copy)
{
    if (!IsValid(Control) || Control->IsCompiling() || Control->GetMaterial(0)!=Source->GetMaterial(0))
        return false;
    for (int32 Level=0;Level<4;++Level)
    {
        std::vector<Face> Base,ArtFaces,Built;
        if (!ReadFaces(*Control,Level,Base) || !ReadFaces(*Source,Level,ArtFaces) ||
            !ReadFaces(*Copy,Level,Built) || ArtFaces!=Built || Base.size()!=Built.size()) return false;
        int32 UV=0,RGB=0;
        for (std::size_t I=0;I<Base.size();++I)
        for (int32 J=0;J<3;++J)
        {
            const auto& A=Base[I][J];
            const auto& B=Built[I][J];
            if (!std::equal(A.begin(),A.begin()+4,B.begin())) return false;
            UV+=int32(A[4]!=B[4] || A[5]!=B[5]);
            RGB+=int32(A[6]!=B[6] || A[7]!=B[7] || A[8]!=B[8]);
        }
        UE_LOG(LogTemp,Display,TEXT("WOOD_ARCH_CHANNELS tier=%d uv=%d rgb=%d"),Level,UV,RGB);
        constexpr int32 Affected[]={591,395,295,245};
        if (UV<=0 || RGB<=0 || FMath::Max(UV,RGB)>3*Affected[Level]) return false;
    }
    return true;
}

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
        if (RootBark())
        {
            TStrongObjectPtr<UStaticMesh> Control(LoadObject<UStaticMesh>(nullptr,
                TEXT("/Game/UnwrittenLands/Verdant/Arbor/SM_Blowdown_UndercutRib.SM_Blowdown_UndercutRib")));
            Finish(Control.Get());
            if (!Ready() || !CompareArch(Control.Get(),Originals[I].Get(),Copies[I].Get())) return false;
        }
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
