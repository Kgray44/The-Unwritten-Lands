#pragma once
#include "../Horizon.h"
#include "BrushYield.h"
#include "../Verdant/Biosphere/Woodland.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Engine/World.h"
#include "MaterialShared.h"
#include "SceneInterface.h"

namespace Living
{
// Optional presentation for the three existing Shore recipients. HerbBase
// stays the original material against which all mesh slots are validated.
struct FUnderbrush
{
    FSoftObjectPath Path, SwayPath;
    TWeakObjectPtr<UMaterial> Active;
    TWeakObjectPtr<UTexture> DefaultField;
    TWeakObjectPtr<UTexture2D> Bound;
    TWeakObjectPtr<UGenesisTerrain> Terrain;
    uint64 Population=0;
    bool HasGrid=false;
    double Since=0.;

    void Request(TArray<FSoftObjectPath>& Assets,bool Sway)
    {
        const TCHAR* Package=TEXT("/Game/UnwrittenLands/Landscape/M_Underbrush");
        if (!FPackageName::DoesPackageExist(Package)) return;
        Path=FSoftObjectPath(TEXT("/Game/UnwrittenLands/Landscape/M_Underbrush.M_Underbrush"));
        Assets.Add(Path);
        if (Sway && FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Landscape/M_UnderbrushSway")))
        {
            SwayPath=FSoftObjectPath(TEXT("/Game/UnwrittenLands/Landscape/M_UnderbrushSway.M_UnderbrushSway"));
            Assets.Add(SwayPath);
        }
    }

    // Optional material readiness never stalls stock planting or changes
    // survey admission. Choose once for the entire stand, before first use.
    void Choose(AIsland& Land)
    {
        if (Path.IsNull()) return;
        if (!SwayPath.IsNull())
        {
            Select(Land,SwayPath);
            UE_LOG(LogTemp,Display,TEXT("UNDERBRUSH_SWAY active=%d"),int(Active.IsValid()));
            if (Active.IsValid()) return;
        }
        Select(Land,Path);
    }

    void Select(AIsland& Land,const FSoftObjectPath& Candidate)
    {
        auto* Mat=Cast<UMaterial>(Candidate.ResolveObject());
        UTexture* Texture=nullptr;
        FMaterialParameterMetadata Pin;
        if (!Mat || FSoftObjectPath(Mat)!=Candidate)
        {
            UE_LOG(LogTemp,Warning,TEXT("UNDERBRUSH missing digest=%08x"),Land.Digest);
            return;
        }
        const auto* Scene=Land.GetWorld()->Scene;
        auto* Resource=Scene ? Mat->GetMaterialResource(Scene->GetShaderPlatform()) : nullptr;
        const auto* Map=Resource ? Resource->GetGameThreadShaderMap() : nullptr;
        // An absent resource can still pass the material-wide completeness
        // test. Always check the shader map used by this world.
        const bool Drawable=Map && Map->IsValidForRendering() &&
#if WITH_EDITOR
            Resource->GetCompileErrors().IsEmpty() && !Mat->IsCompiling();
#else
            Resource->IsGameThreadShaderMapComplete();
#endif
        bool Ready=
            Mat->GetMaxWorldPositionOffsetDisplacement()==36.f &&
            Mat->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("BrushField")),Texture) &&
            IsValid(Texture) &&
            Mat->GetParameterValue(EMaterialParameterType::Vector,FMemoryImageMaterialParameterInfo(FName(TEXT("BrushShape"))),
                Pin,EMaterialGetParameterValueFlags::CheckAll) && Pin.PrimitiveDataIndex==0 &&
            Mat->GetParameterValue(EMaterialParameterType::Vector,FMemoryImageMaterialParameterInfo(FName(TEXT("BrushCentre"))),
                Pin,EMaterialGetParameterValueFlags::CheckAll) && Pin.PrimitiveDataIndex==4;
        const bool ShapeReady=Ready;
        for (const TCHAR* Label:{TEXT("GrassLegCount"),TEXT("GrassPrintCount"),TEXT("StemClass"),
                                TEXT("RainLoad"),TEXT("ShelterResponse"),TEXT("Epoch"),TEXT("Response"),TEXT("Wetness")})
        {
            float Value=0.f;
            Ready=Ready && Mat->GetScalarParameterValue(FHashedMaterialParameterInfo(Label),Value);
        }
        FLinearColor Value;
        for (const TCHAR* Label:{TEXT("BrushGrid"),TEXT("BrushYield"),TEXT("Wind"),TEXT("GrassArea")})
            Ready=Ready && Mat->GetVectorParameterValue(FHashedMaterialParameterInfo(Label),Value);
        for (int I=0;Ready && I<8;++I)
            for (const TCHAR* Label:{TEXT("GrassLeg"),TEXT("GrassLegDir"),TEXT("GrassPrint"),TEXT("GrassPrintDir")})
            {
                const FName Name(*FString::Printf(TEXT("%s%d"),Label,I));
                Ready=Ready && Mat->GetVectorParameterValue(FHashedMaterialParameterInfo(Name),Value);
            }
        const bool Pins=Ready;
        Ready=Ready && Drawable;
        UE_LOG(LogTemp,Display,TEXT("UNDERBRUSH selected=%d digest=%08x drawable=%d all=%d shape=%d index=%d pins=%d clips=%d"),
            int(Ready),Land.Digest,int(Drawable),int(Mat->IsComplete()),int(ShapeReady),int(Pin.PrimitiveDataIndex),int(Pins),Land.WoodlandSteps.Num());
        if (!Ready) return;
        Terrain=Land.FindComponentByClass<UGenesisTerrain>();
        DefaultField=Texture;
        Active=Mat;
    }

    // One size per mesh, measured from the mesh box, before reveal. The
    // instance transform supplies the final yaw, slope and nonuniform scale.
    void Shape(UHierarchicalInstancedStaticMeshComponent& Group) const
    {
        if (!Active.IsValid()) return;
        const auto* Mesh=Group.GetStaticMesh().Get();
        // GetBoundingBox includes authored WPO padding, e.g. an extra
        // 22 cm each side of HazelFan. Only the renderer needs that.
        FBox Box=Mesh->GetBoundingBox();
        Box.Min+=Mesh->GetNegativeBoundsExtension();
        Box.Max-=Mesh->GetPositiveBoundsExtension();
        const FVector Half=Box.GetExtent(),Centre=Box.GetCenter();
        const float Data[]={float(Half.X),float(Half.Y),float(Box.Max.Z),0.f,
            float(Centre.X),float(Centre.Y),float(.35*Box.Max.Z),0.f};
        const TConstArrayView<float> Values(Data,UE_ARRAY_COUNT(Data));
        if (Group.IsRegistered()) Group.SetCustomPrimitiveDataFloatArray(0,Values);
        else Group.SetDefaultCustomPrimitiveDataFloatArray(0,Values);
    }

    // Read the exact uploaded field. Never copy, simulate or rewrite it.
    // The zero-strength path releases the stale MID references on the same
    // refresh. A replaced canopy cannot inherit an old field.
    UTexture2D* Current(const AIsland& Land,uint64 Snapshot) const
    {
        auto* Ground=Terrain.Get();
        if (!Ground || !Ground->IsRegistered() || Ground->GetOwner()!=&Land ||
            !Snapshot || (Population && Population!=Snapshot)) return nullptr;
        auto* Soil=Cast<UMaterialInstanceDynamic>(Ground->GetMaterial(0));
        if (!Soil || Soil->K2_GetScalarParameterValue(TEXT("CanopyValid"))!=1.f) return nullptr;
        const auto Origin=Soil->K2_GetVectorParameterValue(TEXT("VlOrigin"));
        const FVector P=Land.GetActorLocation();
        if (Origin.R!=float(P.X) || Origin.G!=float(P.Y)) return nullptr;
        auto* Map=Cast<UTexture2D>(Soil->K2_GetTextureParameterValue(TEXT("VlCanopy")));
        constexpr int Side=Verdant::Biosphere::Woodland::TextureSide;
        static_assert(Side==513);
        if (!IsValid(Map) || !Map->HasAnyFlags(RF_Transient) || Map->SRGB ||
            !Map->GetResource() || Map->GetSizeX()!=Side || Map->GetSizeY()!=Side ||
            Map->GetPixelFormat()!=PF_R8G8B8A8) return nullptr;
        return Map;
    }

    // At most one island-local sample at the existing weather cadence.
    // Standalone only. Prefer the weight-bearing foot over the swinging one.
    static Yield Sole(const AIsland& Land,const Terra::Valley::World& World,
                      UMaterialInstanceDynamic& Mid,float Wet,const Verdant::Biosphere::Woodland::Canopy& Trees)
    {
        const int Legs=int(Mid.K2_GetScalarParameterValue(TEXT("GrassLegCount")));
        if (Legs<1 || Legs>2) return {};
        auto P=Mid.K2_GetVectorParameterValue(TEXT("GrassLeg0"));
        bool Other=false;
        if (Legs==2)
        {
            const auto Q=Mid.K2_GetVectorParameterValue(TEXT("GrassLeg1"));
            if (Q.B>P.B) { P=Q; Other=true; }
        }
        if (!(P.B>.001f && P.B<=1.f)) return {};
        const auto H=Mid.K2_GetVectorParameterValue(Other ? TEXT("GrassLegDir1") : TEXT("GrassLegDir0"));
        const FVector Local=Land.GetActorTransform().InverseTransformPosition(FVector(P.R,P.G,H.B))*.01;
        const auto Floor=Trees.At(World,Local.X,Local.Y);
        if (!Floor) return {};
        return YieldAt(World,Local.X,Local.Y,Local.Z,Wet,Land.RegionalProfiles(),Floor->Shade);
    }

    void Refresh(AIsland& Land,TWeakObjectPtr<UMaterialInstanceDynamic> (&Mids)[3],
                 double Now,float Wet,bool Initialize)
    {
        if (!Active.IsValid()) return;
        const auto* Trees=Land.ReadyCanopy();
        const auto* World=Land.ReadyValley();
        const uint64 Snapshot=Trees && World && World->Digest==Land.Digest && Trees->Current(*World)
            ? Trees->Snapshot() : 0;
        if (!Population && Snapshot) Population=Snapshot;
        auto* Map=Current(Land,Snapshot);
        const bool Changed=Bound.Get()!=Map || (!Map && HasGrid);
        if (Changed)
        {
            Since=Now;
            Bound=Map;
            HasGrid=Map!=nullptr;
            UE_LOG(LogTemp,Display,TEXT("UNDERBRUSH grid=%d snapshot=%016llx"),int(Map!=nullptr),Population);
        }
        const FVector P=Land.GetActorLocation();
        const float Blend=Map ? float(FMath::SmoothStep(0.,.80,Now-Since)) : 0.f;
        Yield Bias;
        if (Snapshot && Population==Snapshot && World)
            for (const auto& Ref:Mids)
                if (auto* Mid=Ref.Get(); Mid && Mid->Parent==Active.Get())
                {
                    Bias=Sole(Land,*World,*Mid,Wet,*Trees);
                    break;
                }
        for (const auto& Ref:Mids)
        {
            auto* Mid=Ref.Get();
            if (!Mid || Mid->Parent!=Active.Get()) continue;
            if (Changed || Initialize)
                Mid->SetTextureParameterValue(TEXT("BrushField"),Map ? Map : DefaultField.Get());
            Mid->SetVectorParameterValue(TEXT("BrushGrid"),FLinearColor(float(P.X),float(P.Y),Blend));
            Mid->SetScalarParameterValue(TEXT("RainLoad"),Wet);
            Mid->SetVectorParameterValue(TEXT("BrushYield"),FLinearColor(Bias.Stem,Bias.Blade,Bias.Frond));
        }
    }
};
}
