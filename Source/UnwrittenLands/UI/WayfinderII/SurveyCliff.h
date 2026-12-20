#pragma once
#include "../../Verdant/Aesthetica/FallRock.h"
#include "Materials/MaterialInstance.h"
#include "Misc/PackageName.h"
#include "UObject/SoftObjectPath.h"
#include "Materials/Material.h"
#include "Engine/Texture.h"
#include "ProceduralMeshComponent.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../../../../Tests/Verdant/Aesthetica/FallRockReplay.h"
#endif

namespace WayfinderII::SurveyHost
{
namespace Stone=Verdant::Aesthetica::FallRock;

// Pick on the complete surface before splitting into culling regions.
// The wall and its neutral edge can cross an arbitrary number of regions.
struct FSurveyCliff
{
    TArray<int32> First;
    TArray<float> Rim;
    int32 Faces=0;

    template<class Keep,class Site>
    bool Select(const FProcMeshSection& Rock,const TArray<uint8>& Wet,const Keep& Current,const Site& Fall)
    {
        const auto& V=Rock.ProcVertexBuffer;
        const auto& F=Rock.ProcIndexBuffer;
        const auto Read=[&](uint32 I){
            const auto& P=V[I];
            return Stone::Sample{P.Position.X,P.Position.Y,P.Position.Z,P.Normal.Z,
                P.Color.G,P.Color.B,P.Color.A,Wet[I]!=0};
        };
        const std::span<const uint32> Order(F.GetData(),size_t(F.Num()));
        const auto Plan=Stone::Build(V.Num(),Order,Read,Current);
        if (!Plan || Plan->Moved.empty()) return Current();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")) &&
            !Stone::Test::Replay(*Plan,V.Num(),Order,Read,Current)) return false;
#endif
        First.Init(INDEX_NONE,F.Num()/3);
        Rim.Init(-1.f,V.Num());
        int32 NearWall=0;
        for (const auto& Copy:Plan->Vertices) Rim[Copy.Original]=Copy.BankY;
        for (uint32 I:Plan->Moved)
        {
            First[I/3]=int32(I);
            const auto& P=V[F[I]].Position;
            if (Fall && FMath::Square(P.X-100.*Fall->Wall.X)+FMath::Square(P.Y-100.*Fall->Wall.Y)<90000.)
                ++NearWall;
        }
        Faces=int32(Plan->Moved.size());
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_CLIFF moved=%d near=%d source=%d"),Faces,NearWall,F.Num()/3);
        return Current();
    }

    bool Uses(int32 I) const {return Faces && First[I/3]==I;}

    static UMaterialInterface* Material()
    {
        check(IsInGameThread());
        const TCHAR* Name=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F4B/MI_Bedrock.MI_Bedrock");
        if (!FPackageName::DoesPackageExist(FSoftObjectPath(Name).GetLongPackageName())) return nullptr;
        auto* M=LoadObject<UMaterialInstance>(nullptr,Name);
        float Mix=0.f,Tile=0.f;
        if (!IsValid(M) || M->GetPathName()!=Name || !IsValid(M->Parent) ||
            M->Parent->GetPathName()!=TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F4B/M_Bedrock.M_Bedrock") ||
            !M->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("CliffMix")),Mix) || Mix!=1.f ||
            !M->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("CliffTileCm")),Tile) || Tile!=128.f) return nullptr;
        for (const TCHAR* S:{TEXT("Base"),TEXT("Normal"),TEXT("ORH")})
        {
            UTexture* T=nullptr;
            const FHashedMaterialParameterInfo Key(FName(*FString::Printf(TEXT("Vc%sMap"),S)));
            if (!M->GetTextureParameterValue(Key,T)) return nullptr;
            const FString Path=FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Aesthetica/F1/T_Gneiss_%s.T_Gneiss_%s"),S,S);
            if (!IsValid(T) || T->GetPathName()!=Path) return nullptr;
        }
        return M;
    }
};
}
