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
    // Diagnostics only: every original acceptance gate remains unchanged.
    auto Reject = [Resolution](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Warning,TEXT("LANTERN_OPACITY_REJECT n=%d reason=%s"),Resolution,Reason);
        return FString();
    };
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=input asset=%s"),Resolution,*GetNameSafe(Mesh));
    // Verified exact native 343 derivative, not an editable source art project.
    if (!Mesh || !Mesh->GetPathName().StartsWith(TEXT("/Game/Foundry/LanternRTProxy/SM_RT_SKM_Branch_Norway_Spruce_04.")) ||
        (Resolution != 512 && Resolution != 1024)) return Reject(TEXT("asset_or_resolution"));
    const FMeshDescription* Desc = Mesh->GetMeshDescription(0);
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=source desc=%d slots=%d"),
        Resolution,int(Desc!=nullptr),Mesh->GetStaticMaterials().Num());
    if (!Desc || Mesh->GetStaticMaterials().Num() != 2) return Reject(TEXT("source_mesh_description_or_slots"));
    UMaterialInterface* Foliage = Mesh->GetMaterial(0);
    UMaterialInterface* Bark = Mesh->GetMaterial(1);
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=material foliage=%s bark=%s blend=%d"),
        Resolution,*GetNameSafe(Foliage),*GetNameSafe(Bark),Foliage?int(Foliage->GetBlendMode()):-1);
    if (!Foliage || !Bark || Foliage->GetBlendMode() != BLEND_Masked ||
        Foliage->GetName() != TEXT("MI_Norway_Spruce_Foliage_01") ||
        Bark->GetName() != TEXT("MI_Norway_Spruce_Bark_01")) return Reject(TEXT("material_identity_or_blend"));
    FMaterialAnalysisResult Analysis;
    Foliage->AnalyzeMaterialPropertyEx(MP_OpacityMask, Analysis);
    FString UVChannels;
    for (int32 I=0; I<Analysis.TextureCoordinates.Num(); ++I)
        UVChannels.AppendChar(Analysis.TextureCoordinates[I]?TEXT('1'):TEXT('0'));
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=graph uv_bits=%s vertex=%d world=%d"),
        Resolution,*UVChannels,int(Analysis.bRequiresVertexData),int(Analysis.bRequiresWorldPosition));
    // A UV0-only static bake cannot represent per-vertex/world-dependent masks.
    if (Analysis.bRequiresVertexData || Analysis.bRequiresWorldPosition ||
        !Analysis.TextureCoordinates.IsValidIndex(0) || !Analysis.TextureCoordinates[0]) return Reject(TEXT("graph_not_uv0_only"));
    for (int32 I = 1; I < Analysis.TextureCoordinates.Num(); ++I)
        if (Analysis.TextureCoordinates[I]) return Reject(TEXT("graph_uses_additional_uv"));
    const float Clip = Foliage->GetOpacityMaskClipValue();
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=clip value=%.9f"),Resolution,Clip);
    if (!FMath::IsFinite(Clip) || Clip <= 0.f || Clip >= 1.f) return Reject(TEXT("clip_invalid"));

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
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=bake_start"),Resolution);
    Baker.BakeMaterials(Materials, Meshes, Bakes);
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=bake_return count=%d"),Resolution,Bakes.Num());
    if (Bakes.Num() != 1) return Reject(TEXT("bake_result_count"));
    const auto* Pixels = Bakes[0].PropertyData.Find(MP_OpacityMask);
    const auto* Size = Bakes[0].PropertySizes.Find(MP_OpacityMask);
    const auto* Linear = Bakes[0].PropertyIsLinearColor.Find(MP_OpacityMask);
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=bake_layout pixels=%d size=%dx%d linear=%d"),
        Resolution,Pixels?Pixels->Num():-1,Size?Size->X:-1,Size?Size->Y:-1,Linear?int(*Linear):-1);
    if (!Pixels || !Size || !Linear || !*Linear || *Size != FIntPoint(Resolution, Resolution) ||
        Pixels->Num() != Resolution * Resolution) return Reject(TEXT("bake_pixels_size_or_encoding"));
    TArray<uint8> Mask;
    Mask.Reserve(Pixels->Num());
    int32 Opaque = 0;
    for (const FColor& Pixel : *Pixels)
    {
        if (Pixel.R != Pixel.G || Pixel.G != Pixel.B) return Reject(TEXT("bake_not_grayscale"));
        Mask.Add(Pixel.R);
        Opaque += Pixel.R / 255.f >= Clip ? 1 : 0;
    }
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=bake_mask opaque=%d pixels=%d"),Resolution,Opaque,Mask.Num());
    if (Opaque == 0 || Opaque == Mask.Num()) return Reject(TEXT("bake_uniform")); // no real cutout evidence

    const FStaticMeshConstAttributes Attr(*Desc);
    const auto UVs = Attr.GetVertexInstanceUVs();
    const auto Positions = Attr.GetVertexPositions();
    const auto SlotNames = Attr.GetPolygonGroupMaterialSlotNames();
    if (UVs.GetNumChannels() < 1) return Reject(TEXT("source_uv_channel_absent"));
    const FName FoliageSlot = Mesh->GetStaticMaterials()[0].MaterialSlotName;
    const FName BarkSlot = Mesh->GetStaticMaterials()[1].MaterialSlotName;
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=source_slots foliage=%s bark=%s uv_channels=%d"),
        Resolution,*FoliageSlot.ToString(),*BarkSlot.ToString(),UVs.GetNumChannels());
    if (FoliageSlot == BarkSlot) return Reject(TEXT("source_duplicate_slot"));
    int32 FoliageCount = 0, BarkCount = 0;
    TArray<TSharedPtr<FJsonValue>> Samples;
    for (const FTriangleID Tri : Desc->Triangles().GetElementIDs())
    {
        const FName Slot = SlotNames[Desc->GetTrianglePolygonGroup(Tri)];
        if (Slot == BarkSlot) { ++BarkCount; continue; }
        if (Slot != FoliageSlot)
        {
            UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=unknown_slot slot=%s"),Resolution,*Slot.ToString());
            return Reject(TEXT("source_unknown_polygon_slot"));
        }
        // 512 deterministic samples across all source foliage triangles.
        if ((FoliageCount++ % 223) != 0 || Samples.Num() >= 512) continue;
        const auto Instances = Desc->GetTriangleVertexInstances(Tri);
        if (Instances.Num() != 3) return Reject(TEXT("source_triangle_arity"));
        TArray<TSharedPtr<FJsonValue>> Values;
        for (FVertexInstanceID V : Instances)
        {
            const FVector2f UV = UVs.Get(V, 0);
            const FVector3f P = Positions[Desc->GetVertexInstanceVertex(V)];
            if (!FMath::IsFinite(UV.X) || !FMath::IsFinite(UV.Y) ||
                UV.X < 0.f || UV.X > 1.f || UV.Y < 0.f || UV.Y > 1.f)
            {
                UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=source_uv_reject sample=%d finite=%d u_low=%d u_high=%d v_low=%d v_high=%d"),
                    Resolution,Samples.Num(),int(FMath::IsFinite(UV.X)&&FMath::IsFinite(UV.Y)),
                    int(UV.X<0.f),int(UV.X>1.f),int(UV.Y<0.f),int(UV.Y>1.f));
                return Reject(TEXT("source_uv_outside_unit_domain"));
            }
            for (double N : {double(UV.X), double(UV.Y), double(P.X), double(P.Y), double(P.Z)})
                Values.Add(MakeShared<FJsonValueNumber>(N));
        }
        Samples.Add(MakeShared<FJsonValueArray>(Values));
    }
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=source_counts foliage=%d bark=%d samples=%d"),
        Resolution,FoliageCount,BarkCount,Samples.Num());
    if (FoliageCount != 113911 || BarkCount != 130071 || Samples.Num() < 500) return Reject(TEXT("source_triangle_or_sample_counts"));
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
    if (!FJsonSerializer::Serialize(Out, Writer)) return Reject(TEXT("json_serialize"));
    UE_LOG(LogTemp,Display,TEXT("LANTERN_OPACITY_STAGE n=%d stage=accepted"),Resolution);
    return Json;
}
