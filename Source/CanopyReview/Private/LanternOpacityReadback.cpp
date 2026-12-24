#include "LanternOpacityReadback.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "IMaterialBakingModule.h"
#include "MaterialBakingStructures.h"
#include "Modules/ModuleManager.h"
#include "Misc/Base64.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

FString ULanternOpacityReadback::InspectBranchMask(UStaticMesh* Mesh, int32 Resolution)
{
    // Verified exact native 343 derivative, not an editable source art project.
    if (!Mesh || !Mesh->GetPathName().StartsWith(TEXT("/Game/Foundry/LanternRTProxy/SM_RT_SKM_Branch_Norway_Spruce_04.")) ||
        (Resolution != 512 && Resolution != 1024)) return {};
    const FMeshDescription* Desc = Mesh->GetMeshDescription(0);
    if (!Desc || Mesh->GetStaticMaterials().Num() != 2) return {};
    UMaterialInterface* Foliage = Mesh->GetMaterial(0);
    UMaterialInterface* Bark = Mesh->GetMaterial(1);
    if (!Foliage || !Bark || Foliage->GetBlendMode() != BLEND_Masked ||
        Foliage->GetName() != TEXT("MI_Norway_Spruce_Foliage_01") ||
        Bark->GetName() != TEXT("MI_Norway_Spruce_Bark_01")) return {};
    FMaterialAnalysisResult Analysis;
    Foliage->AnalyzeMaterialPropertyEx(MP_OpacityMask, Analysis);
    // A UV0-only static bake cannot represent per-vertex/world-dependent masks.
    if (Analysis.bRequiresVertexData || Analysis.bRequiresWorldPosition ||
        !Analysis.TextureCoordinates.IsValidIndex(0) || !Analysis.TextureCoordinates[0]) return {};
    for (int32 I = 1; I < Analysis.TextureCoordinates.Num(); ++I)
        if (Analysis.TextureCoordinates[I]) return {};
    const float Clip = Foliage->GetOpacityMaskClipValue();
    if (!FMath::IsFinite(Clip) || Clip <= 0.f || Clip >= 1.f) return {};

    FMaterialData Mat;
    Mat.Material = Foliage;
    Mat.PropertySizes.Add(MP_OpacityMask, FIntPoint(Resolution, Resolution));
    Mat.bPerformBorderSmear = false;
    Mat.bPerformShrinking = false;
    Mat.BlendMode = BLEND_Opaque;
    FMeshData Quad; // Engine material bake, UV0 over [0,1], not guessed alpha channel.
    TArray<FMaterialData*> Materials{&Mat};
    TArray<FMeshData*> Meshes{&Quad};
    TArray<FBakeOutput> Bakes;
    auto& Baker = FModuleManager::LoadModuleChecked<IMaterialBakingModule>("MaterialBaking");
    Baker.SetLinearBake(true); // isolated commandlet only
    Baker.BakeMaterials(Materials, Meshes, Bakes);
    if (Bakes.Num() != 1) return {};
    const auto* Pixels = Bakes[0].PropertyData.Find(MP_OpacityMask);
    const auto* Size = Bakes[0].PropertySizes.Find(MP_OpacityMask);
    const auto* Linear = Bakes[0].PropertyIsLinearColor.Find(MP_OpacityMask);
    if (!Pixels || !Size || !Linear || !*Linear || *Size != FIntPoint(Resolution, Resolution) ||
        Pixels->Num() != Resolution * Resolution) return {};
    TArray<uint8> Mask;
    Mask.Reserve(Pixels->Num());
    int32 Opaque = 0;
    for (const FColor& Pixel : *Pixels)
    {
        if (Pixel.R != Pixel.G || Pixel.G != Pixel.B) return {};
        Mask.Add(Pixel.R);
        Opaque += Pixel.R / 255.f >= Clip ? 1 : 0;
    }
    if (Opaque == 0 || Opaque == Mask.Num()) return {}; // no real cutout evidence

    const FStaticMeshConstAttributes Attr(*Desc);
    const auto UVs = Attr.GetVertexInstanceUVs();
    const auto Positions = Attr.GetVertexPositions();
    const auto SlotNames = Attr.GetPolygonGroupMaterialSlotNames();
    if (UVs.GetNumChannels() < 1) return {};
    const FName FoliageSlot = Mesh->GetStaticMaterials()[0].MaterialSlotName;
    const FName BarkSlot = Mesh->GetStaticMaterials()[1].MaterialSlotName;
    if (FoliageSlot == BarkSlot) return {};
    int32 FoliageCount = 0, BarkCount = 0;
    TArray<TSharedPtr<FJsonValue>> Samples;
    for (const FTriangleID Tri : Desc->Triangles().GetElementIDs())
    {
        const FName Slot = SlotNames[Desc->GetTrianglePolygonGroup(Tri)];
        if (Slot == BarkSlot) { ++BarkCount; continue; }
        if (Slot != FoliageSlot) return {};
        // 512 deterministic samples across all source foliage triangles.
        if ((FoliageCount++ % 223) != 0 || Samples.Num() >= 512) continue;
        const auto Instances = Desc->GetTriangleVertexInstances(Tri);
        if (Instances.Num() != 3) return {};
        TArray<TSharedPtr<FJsonValue>> Values;
        for (FVertexInstanceID V : Instances)
        {
            const FVector2f UV = UVs.Get(V, 0);
            const FVector3f P = Positions[Desc->GetVertexInstanceVertex(V)];
            if (!FMath::IsFinite(UV.X) || !FMath::IsFinite(UV.Y) ||
                UV.X < 0.f || UV.X > 1.f || UV.Y < 0.f || UV.Y > 1.f) return {};
            for (double N : {double(UV.X), double(UV.Y), double(P.X), double(P.Y), double(P.Z)})
                Values.Add(MakeShared<FJsonValueNumber>(N));
        }
        Samples.Add(MakeShared<FJsonValueArray>(Values));
    }
    if (FoliageCount != 113911 || BarkCount != 130071 || Samples.Num() < 500) return {};
    auto Out = MakeShared<FJsonObject>();
    Out->SetStringField(TEXT("asset"), Mesh->GetPathName());
    Out->SetStringField(TEXT("material"), Foliage->GetPathName());
    Out->SetNumberField(TEXT("resolution"), Resolution);
    Out->SetNumberField(TEXT("clip"), Clip);
    Out->SetNumberField(TEXT("opaque_pixels"), Opaque);
    Out->SetNumberField(TEXT("foliage_triangles"), FoliageCount);
    Out->SetNumberField(TEXT("exact_bark_triangles"), BarkCount);
    Out->SetStringField(TEXT("mask_u8_base64"), FBase64::Encode(Mask));
    Out->SetArrayField(TEXT("triangles_uv0_xyz"), Samples);
    FString Json;
    const auto Writer = TJsonWriterFactory<>::Create(&Json);
    return FJsonSerializer::Serialize(Out.ToSharedRef(), Writer) ? Json : FString();
}
