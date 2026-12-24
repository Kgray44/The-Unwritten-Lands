#include "LanternOpacityReadback.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#include "StaticMeshCompiler.h"
#include "HAL/IConsoleManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

namespace
{
constexpr int32 Grid=64;

// Deterministic orthogonal sample-ray silhouettes. Record the complete source
// vs *actual* resident CPU fallback/RT proxy buffers, never a synthetic mask.
// No assertion that the sampled projection is exact optical transport.
struct FCoverage
{
    TBitArray<> Sample[3];
    TArray<float> Near[3],Far[3];
    int64 Triangles=0,OutsideVertices=0;
    FCoverage()
    {
        for(int32 Axis=0;Axis<3;++Axis)
        {
            Sample[Axis].Init(false,Grid*Grid);
            Near[Axis].Init(TNumericLimits<float>::Max(),Grid*Grid);
            Far[Axis].Init(-TNumericLimits<float>::Max(),Grid*Grid);
        }
    }
    bool Add(const FVector3f& A,const FVector3f& B,const FVector3f& C,const FBox& Bounds)
    {
        if(A.ContainsNaN()||B.ContainsNaN()||C.ContainsNaN())return false;
        ++Triangles;
        for(const FVector3f& Position:{A,B,C})
            OutsideVertices+=int64(!Bounds.ExpandBy(.01).IsInsideOrOn(FVector(Position)));
        for(int32 Axis=0;Axis<3;++Axis)
        {
            const int32 X=(Axis+1)%3,Y=(Axis+2)%3;
            const double SX=Bounds.Max[X]-Bounds.Min[X],SY=Bounds.Max[Y]-Bounds.Min[Y];
            if(SX<=0||SY<=0)return false;
            auto Project=[&](const FVector3f& P){return FVector2d((P[X]-Bounds.Min[X])/SX*Grid,(P[Y]-Bounds.Min[Y])/SY*Grid);};
            const FVector2d P=Project(A),Q=Project(B),R=Project(C);
            auto Cross=[](const FVector2d& U,const FVector2d& V){return U.X*V.Y-U.Y*V.X;};
            const double Area=Cross(Q-P,R-P);
            if(FMath::Abs(Area)<1e-12)continue;
            const int32 X0=FMath::Clamp(FMath::FloorToInt32(FMath::Min3(P.X,Q.X,R.X)),0,Grid-1);
            const int32 X1=FMath::Clamp(FMath::FloorToInt32(FMath::Max3(P.X,Q.X,R.X)),0,Grid-1);
            const int32 Y0=FMath::Clamp(FMath::FloorToInt32(FMath::Min3(P.Y,Q.Y,R.Y)),0,Grid-1);
            const int32 Y1=FMath::Clamp(FMath::FloorToInt32(FMath::Max3(P.Y,Q.Y,R.Y)),0,Grid-1);
            for(int32 J=Y0;J<=Y1;++J)for(int32 I=X0;I<=X1;++I)
            {
                const FVector2d T(I+.5,J+.5);
                const double U=Cross(Q-P,T-P)/Area,V=Cross(R-Q,T-Q)/Area,W=Cross(P-R,T-R)/Area;
                if(U>=-1e-9&&V>=-1e-9&&W>=-1e-9)
                {
                    const int32 Pixel=J*Grid+I;
                    // V/W/U are barycentric at original vertex A/B/C.
                    const float Depth=float(V*A[Axis]+W*B[Axis]+U*C[Axis]);
                    Sample[Axis][Pixel]=true;
                    Near[Axis][Pixel]=FMath::Min(Near[Axis][Pixel],Depth);
                    Far[Axis][Pixel]=FMath::Max(Far[Axis][Pixel],Depth);
                }
            }
        }
        return true;
    }
};

TSharedPtr<FJsonObject> Compare(const FCoverage& Source,const FCoverage& Candidate)
{
    auto Out=MakeShared<FJsonObject>();
    Out->SetNumberField(TEXT("source_triangles"),Source.Triangles);
    Out->SetNumberField(TEXT("candidate_triangles"),Candidate.Triangles);
    Out->SetNumberField(TEXT("grid"),Grid);
    Out->SetNumberField(TEXT("source_outside_bounds_vertices"),Source.OutsideVertices);
    Out->SetNumberField(TEXT("candidate_outside_bounds_vertices"),Candidate.OutsideVertices);
    TArray<TSharedPtr<FJsonValue>> Axes;
    for(int32 Axis=0;Axis<3;++Axis)
    {
        int32 S=0,C=0,Extra=0,Missing=0,Shared=0;
        double SumDepth=0,MaxDepth=0;
        for(int32 I=0;I<Grid*Grid;++I)
        {
            const bool A=Source.Sample[Axis][I],B=Candidate.Sample[Axis][I];
            S+=int32(A);C+=int32(B);Extra+=int32(B&&!A);Missing+=int32(A&&!B);
            if(A&&B)
            {
                ++Shared;
                const double NearDelta=FMath::Abs(double(Source.Near[Axis][I])-Candidate.Near[Axis][I]);
                const double FarDelta=FMath::Abs(double(Source.Far[Axis][I])-Candidate.Far[Axis][I]);
                SumDepth+=NearDelta+FarDelta;
                MaxDepth=FMath::Max3(MaxDepth,NearDelta,FarDelta);
            }
        }
        auto Row=MakeShared<FJsonObject>();
        Row->SetNumberField(TEXT("axis"),Axis);Row->SetNumberField(TEXT("source_hits"),S);
        Row->SetNumberField(TEXT("candidate_hits"),C);Row->SetNumberField(TEXT("extra_occluding_samples"),Extra);
        Row->SetNumberField(TEXT("missing_source_samples"),Missing);
        Row->SetNumberField(TEXT("shared_hits"),Shared);
        if(Shared>0)
        {
            Row->SetNumberField(TEXT("mean_bidirectional_first_hit_delta_cm"),SumDepth/(2.*Shared));
            Row->SetNumberField(TEXT("max_bidirectional_first_hit_delta_cm"),MaxDepth);
        }
        Axes.Add(MakeShared<FJsonValueObject>(Row));
    }
    Out->SetArrayField(TEXT("axes"),Axes);return Out;
}

TSharedPtr<FJsonObject> Buffers(const FStaticMeshVertexBuffers* VB,const FRawStaticIndexBuffer* IB,
    const FStaticMeshSectionArray* Sections,const FBox& Bounds,const FCoverage (&Source)[2])
{
    auto Out=MakeShared<FJsonObject>();
    Out->SetBoolField(TEXT("measured"),false);
    if(!VB||!IB||!Sections){Out->SetStringField(TEXT("reason"),TEXT("missing_buffers"));return Out;}
    const auto& Positions=VB->PositionVertexBuffer;
    Out->SetNumberField(TEXT("indices"),IB->GetNumIndices());
    Out->SetNumberField(TEXT("vertices"),Positions.GetNumVertices());
    if(!Positions.GetVertexData()||IB->GetIndexDataSize()<=0||IB->GetNumIndices()%3!=0)
    {Out->SetStringField(TEXT("reason"),TEXT("cpu_buffers_unavailable"));return Out;}
    const auto Indices=IB->GetArrayView();
    if(Indices.Num()!=IB->GetNumIndices()){Out->SetStringField(TEXT("reason"),TEXT("index_count_mismatch"));return Out;}
    FCoverage Candidate[2];
    int64 Count=0;
    for(const auto& Section:*Sections)
    {
        if(uint32(Section.MaterialIndex)>=2||
            int64(Section.FirstIndex)+3ll*Section.NumTriangles>Indices.Num())
        {Out->SetStringField(TEXT("reason"),TEXT("section_mismatch"));return Out;}
        for(uint32 I=0;I<Section.NumTriangles;++I)
        {
            const uint32 J=Section.FirstIndex+3*I;
            const uint32 A=Indices[J],B=Indices[J+1],C=Indices[J+2];
            if(A>=Positions.GetNumVertices()||B>=Positions.GetNumVertices()||C>=Positions.GetNumVertices()||
                !Candidate[Section.MaterialIndex].Add(Positions.VertexPosition(A),Positions.VertexPosition(B),Positions.VertexPosition(C),Bounds))
            {Out->SetStringField(TEXT("reason"),TEXT("invalid_vertex"));return Out;}
            ++Count;
        }
    }
    if(Count*3!=Indices.Num()){Out->SetStringField(TEXT("reason"),TEXT("section_total_mismatch"));return Out;}
    Out->SetBoolField(TEXT("measured"),true);
    Out->SetObjectField(TEXT("foliage"),Compare(Source[0],Candidate[0]));
    Out->SetObjectField(TEXT("bark"),Compare(Source[1],Candidate[1]));
    return Out;
}
}

FString ULanternOpacityReadback::InspectBranchRepresentation(UStaticMesh* Mesh)
{
    auto Out=MakeShared<FJsonObject>();
    Out->SetBoolField(TEXT("source_geometry_verified"),false);
    Out->SetBoolField(TEXT("representation_complete"),false);
    auto Report=[&](const TCHAR* Reason)
    {
        Out->SetStringField(TEXT("reason"),Reason);
        UE_LOG(LogTemp,Display,TEXT("LANTERN_NEEDLE_RESULT reason=%s source_geometry=%d complete=%d"),
            Reason,int32(Out->GetBoolField(TEXT("source_geometry_verified"))),int32(Out->GetBoolField(TEXT("representation_complete"))));
        FString Json;const auto Writer=TJsonWriterFactory<>::Create(&Json);
        if(!FJsonSerializer::Serialize(Out,Writer))return FString();
        return Json;
    };
    Out->SetStringField(TEXT("asset"),Mesh?Mesh->GetPathName():TEXT("null"));
    if(!Mesh)return Report(TEXT("null_mesh"));
    const FString Expected=TEXT("/Game/Foundry/LanternRTProxy/SM_RT_SKM_Branch_Norway_Spruce_04.SM_RT_SKM_Branch_Norway_Spruce_04");
    if(Mesh->GetPathName()!=Expected)return Report(TEXT("asset_path_mismatch"));
    Out->SetBoolField(TEXT("mesh_compiling_on_entry"),Mesh->IsCompiling());
    Out->SetNumberField(TEXT("material_slots"),Mesh->GetStaticMaterials().Num());
    if(Mesh->GetStaticMaterials().Num()!=2)return Report(TEXT("material_slot_count"));
    auto* Foliage=Mesh->GetMaterial(0);auto* Bark=Mesh->GetMaterial(1);
    Out->SetStringField(TEXT("foliage"),GetNameSafe(Foliage));
    Out->SetStringField(TEXT("bark"),GetNameSafe(Bark));
    if(!Foliage||!Bark||Foliage->GetName()!=TEXT("MI_Norway_Spruce_Foliage_01")||Bark->GetName()!=TEXT("MI_Norway_Spruce_Bark_01"))return Report(TEXT("material_identity"));
    Out->SetBoolField(TEXT("material_verified"),true);
    Out->SetNumberField(TEXT("foliage_effective_blend"),int32(Foliage->GetBlendMode()));
    Out->SetNumberField(TEXT("bark_effective_blend"),int32(Bark->GetBlendMode()));
    Out->SetBoolField(TEXT("foliage_two_sided"),Foliage->IsTwoSided());
    Out->SetNumberField(TEXT("foliage_clip"),Foliage->GetOpacityMaskClipValue());
    FMaterialAnalysisResult Analysis;
    Foliage->AnalyzeMaterialPropertyEx(MP_OpacityMask,Analysis);
    Out->SetBoolField(TEXT("mask_requires_vertex"),Analysis.bRequiresVertexData);
    Out->SetBoolField(TEXT("mask_requires_world"),Analysis.bRequiresWorldPosition);
    FString UV;for(int32 I=0;I<Analysis.TextureCoordinates.Num();++I)UV.AppendChar(Analysis.TextureCoordinates[I]?TEXT('1'):TEXT('0'));
    Out->SetStringField(TEXT("mask_uv_channels"),UV);
    const auto& N=Mesh->GetNaniteSettings();const auto& R=Mesh->GetRayTracingProxySettings();
    Out->SetNumberField(TEXT("nanite_fallback_target"),int32(N.FallbackTarget));
    Out->SetNumberField(TEXT("nanite_fallback_fraction"),N.FallbackPercentTriangles);
    Out->SetNumberField(TEXT("nanite_fallback_error"),N.FallbackRelativeError);
    Out->SetBoolField(TEXT("rt_proxy_requested"),R.bEnabled);
    Out->SetBoolField(TEXT("support_ray_tracing"),Mesh->bSupportRayTracing);
    const auto* Enabled=IConsoleManager::Get().FindConsoleVariable(TEXT("r.StaticMesh.RayTracingProxies"));
    Out->SetNumberField(TEXT("rt_proxy_cvar"),Enabled?Enabled->GetInt():-1);
    Out->SetNumberField(TEXT("rt_proxy_target"),int32(R.FallbackTarget));
    Out->SetNumberField(TEXT("rt_proxy_fraction"),R.FallbackPercentTriangles);
    Out->SetNumberField(TEXT("rt_proxy_error"),R.FallbackRelativeError);
    Out->SetNumberField(TEXT("rt_proxy_foliage_bias"),R.FoliageOverOcclusionBias);
    const auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing.Nanite.Mode"));
    Out->SetNumberField(TEXT("rt_nanite_mode"),Mode?Mode->GetInt():-1);
    const auto* Desc=Mesh->GetMeshDescription(0);
    Out->SetBoolField(TEXT("mesh_description_exists"),Desc!=nullptr);
    if(!Desc)return Report(TEXT("mesh_description_missing"));
    const FStaticMeshConstAttributes Attr(*Desc);
    const auto Positions=Attr.GetVertexPositions();
    const auto SlotNames=Attr.GetPolygonGroupMaterialSlotNames();
    FBox Bounds(ForceInit);
    for(const FVertexID V:Desc->Vertices().GetElementIDs())
    {
        const FVector3f P=Positions[V];
        if(P.ContainsNaN())return Report(TEXT("source_vertex_nonfinite"));
        Bounds+=FVector(P);
    }
    if(!Bounds.IsValid)return Report(TEXT("source_bounds_invalid"));
    FCoverage Source[2];
    for(const FTriangleID Tri:Desc->Triangles().GetElementIDs())
    {
        const FName Slot=SlotNames[Desc->GetTrianglePolygonGroup(Tri)];
        const int32 Role=Slot==Mesh->GetStaticMaterials()[0].MaterialSlotName?0:
            Slot==Mesh->GetStaticMaterials()[1].MaterialSlotName?1:INDEX_NONE;
        const auto V=Desc->GetTriangleVertexInstances(Tri);
        if(Role==INDEX_NONE){Out->SetStringField(TEXT("unknown_slot"),Slot.ToString());return Report(TEXT("source_polygon_slot_unknown"));}
        if(V.Num()!=3)return Report(TEXT("source_triangle_arity"));
        if(!Source[Role].Add(Positions[Desc->GetVertexInstanceVertex(V[0])],
            Positions[Desc->GetVertexInstanceVertex(V[1])],Positions[Desc->GetVertexInstanceVertex(V[2])],Bounds))
            return Report(TEXT("source_triangle_invalid"));
    }
    Out->SetNumberField(TEXT("source_foliage_triangles"),Source[0].Triangles);
    Out->SetNumberField(TEXT("source_bark_triangles"),Source[1].Triangles);
    if(Source[0].Triangles!=113911||Source[1].Triangles!=130071)return Report(TEXT("source_triangle_counts"));
    Out->SetBoolField(TEXT("source_geometry_verified"),true);
    Out->SetObjectField(TEXT("source_foliage_projection"),Compare(Source[0],Source[0]));
    Out->SetObjectField(TEXT("source_bark_projection"),Compare(Source[1],Source[1]));
    UE_LOG(LogTemp,Display,TEXT("LANTERN_NEEDLE_STAGE source_geometry=1 foliage=%lld bark=%lld"),Source[0].Triangles,Source[1].Triangles);

    // Finish only this exact already-requested mesh's asynchronous build.
    // Never start a new asset build or wait on the global compiler.
    const bool bAlreadyCompiling=Mesh->IsCompiling();
    Out->SetBoolField(TEXT("mesh_compiling_before_scoped_wait"),bAlreadyCompiling);
    if(bAlreadyCompiling)
    {
        UE_LOG(LogTemp,Display,TEXT("LANTERN_NEEDLE_STAGE waiting_existing_exact_mesh_only=1"));
        UStaticMesh* ExactMeshes[]={Mesh};
        FStaticMeshCompilingManager::Get().FinishCompilation(ExactMeshes);
    }
    Out->SetBoolField(TEXT("mesh_compiling_after_scoped_wait"),Mesh->IsCompiling());
    if(Mesh->IsCompiling())return Report(TEXT("exact_mesh_compilation_unfinished"));
    const auto* Data=Mesh->GetRenderData();
    Out->SetBoolField(TEXT("render_data_exists"),Data!=nullptr);
    Out->SetNumberField(TEXT("render_lod_count"),Data?Data->LODResources.Num():0);
    if(!Data||Data->LODResources.Num()==0)return Report(TEXT("render_data_or_lods_missing"));
    const auto& L=Data->LODResources[0];
    Out->SetObjectField(TEXT("render_fallback"),Buffers(&L.VertexBuffers,&L.IndexBuffer,&L.Sections,Bounds,Source));
    const auto* Proxy=Data->RayTracingProxy;
    Out->SetBoolField(TEXT("rt_proxy_exists"),Proxy!=nullptr);
    if(Proxy)
    {
        Out->SetBoolField(TEXT("rt_proxy_uses_render_lods"),Proxy->bUsingRenderingLODs);
        TArray<TSharedPtr<FJsonValue>> Lods;
        if(Proxy->LODs.Num()>8)return Report(TEXT("proxy_lod_count_exceeds_bound"));
        for(const auto& P:Proxy->LODs)
            Lods.Add(MakeShared<FJsonValueObject>(Buffers(P.VertexBuffers,P.IndexBuffer,P.Sections,Bounds,Source)));
        Out->SetArrayField(TEXT("rt_proxy_lods"),Lods);
    }
    bool bMeasured=false;
    const auto Fallback=Out->GetObjectField(TEXT("render_fallback"));
    if(Fallback)bMeasured=Fallback->GetBoolField(TEXT("measured"));
    bool bActualProxyMeasured=false;
    if(Proxy)
        for(const auto& Row:Out->GetArrayField(TEXT("rt_proxy_lods")))
            bActualProxyMeasured|=Row->AsObject()->GetBoolField(TEXT("measured"));
    Out->SetBoolField(TEXT("render_fallback_measured"),bMeasured);
    Out->SetBoolField(TEXT("actual_rt_proxy_buffer_measured"),bActualProxyMeasured);
    Out->SetBoolField(TEXT("representation_complete"),bMeasured&&bActualProxyMeasured);
    if(!bMeasured&&!bActualProxyMeasured)return Report(TEXT("all_geometry_buffers_unmeasured"));
    if(!bActualProxyMeasured)return Report(TEXT("actual_rt_proxy_buffers_unmeasured"));
    if(!bMeasured)return Report(TEXT("render_fallback_unmeasured"));
    UE_LOG(LogTemp,Display,TEXT("LANTERN_NEEDLE_REPRESENTATION actual_mesh=1 read_only=1 projected_grid=%d"),Grid);
    return Report(TEXT("none"));
}
