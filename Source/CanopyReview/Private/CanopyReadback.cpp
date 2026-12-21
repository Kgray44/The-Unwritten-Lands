#include "CanopyReadback.h"
#include "Containers/Ticker.h"
#include "FXRenderingUtils.h"
#include "GlobalShader.h"
#include "Modules/ModuleManager.h"
#include "PrimitiveSceneInfo.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderUtils.h"
#include "RHIGPUReadback.h"
#include "SceneInterface.h"
#include "ShaderParameterStruct.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, CanopyReview)

namespace CanopyReview
{
class FCanopyReadCS final : public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FCanopyReadCS);
    SHADER_USE_PARAMETER_STRUCT(FCanopyReadCS,FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters,)
        SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneUniformParameters,Scene)
        SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint4>,Trees)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float4>,Frames)
        SHADER_PARAMETER(uint32,Count)
    END_SHADER_PARAMETER_STRUCT()
    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& P)
    {
        return IsPCPlatform(P.Platform) && IsFeatureLevelSupported(P.Platform,ERHIFeatureLevel::SM6);
    }
};
IMPLEMENT_GLOBAL_SHADER(FCanopyReadCS,"/Project/CanopyRead.usf","ReadTrees",SF_Compute);

struct FRead
{
    TUniquePtr<FRHIGPUBufferReadback> Copy;
    int32 Size=0;
    int32 Age=0;
    TArray<FMatrix> Decoded;
    TArray<FPhase> Phases;
    TAtomic<bool> Done{false};
};

void Read(FSceneInterface* Scene,TArray<FSlot> Slots,TFunction<void(TArray<FMatrix>)> Finish)
{
    ReadPhases(Scene,MoveTemp(Slots),[Finish=MoveTemp(Finish)](TArray<FMatrix> Poses,TArray<FPhase>)
    {
        Finish(MoveTemp(Poses));
    });
}

void ReadPhases(FSceneInterface* Scene,TArray<FSlot> Slots,TFunction<void(TArray<FMatrix>,TArray<FPhase>)> Finish)
{
    check(IsInGameThread());
    if (!Scene || Slots.IsEmpty() || Slots.Num()>512 || Scene->GetFeatureLevel()!=ERHIFeatureLevel::SM6 ||
        !IsPCPlatform(Scene->GetShaderPlatform()))
    {
        Finish({},{});
        return;
    }
    auto Work=MakeShared<FRead>();
    Work->Size=Slots.Num();
    // Submitted while the scene is owned on the game thread. Destruction of
    // the scene follows this command. No proxy or graph survives the pass.
    ENQUEUE_RENDER_COMMAND(ReadCanopy)([Scene,Slots=MoveTemp(Slots),Work](FRHICommandListImmediate& Cmd)
    {
        TArray<FUintVector4> Rows;
        for (const auto& S:Slots)
        {
            const auto* Info=Scene->GetPrimitiveSceneInfo(S.Component);
            if (!Info || S.Row<0 || S.Row>=S.Count || Info->GetNumInstanceSceneDataEntries()!=S.Count ||
                Info->GetInstanceSceneDataOffset()<0 || Info->GetPersistentIndex().Index<0) break;
            Rows.Emplace(Info->GetInstanceSceneDataOffset()+S.Row,Info->GetPersistentIndex().Index,S.Row,S.Count);
        }
        if (Rows.Num()==Work->Size)
        {
            FRDGBuilder Graph(Cmd);
            auto* P=Graph.AllocParameters<FCanopyReadCS::FParameters>();
            auto& Uniforms=UE::FXRenderingUtils::CreateSceneUniformBuffer(Graph,Scene);
            P->Scene=UE::FXRenderingUtils::GetSceneUniformBuffer(Graph,Uniforms);
            P->Count=Rows.Num();
            P->Trees=Graph.CreateSRV(CreateStructuredBuffer(Graph,TEXT("Canopy.Indices"),Rows));
            auto* Out=Graph.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(sizeof(FVector4f),P->Count*5),TEXT("Canopy.Poses"));
            P->Frames=Graph.CreateUAV(Out);
            TShaderMapRef<FCanopyReadCS> Shader(GetGlobalShaderMap(Scene->GetFeatureLevel()));
            FComputeShaderUtils::AddPass(Graph,RDG_EVENT_NAME("CanopyRead"),Shader,P,
                FIntVector(FMath::DivideAndRoundUp(Work->Size,64),1,1));
            Work->Copy=MakeUnique<FRHIGPUBufferReadback>(TEXT("Canopy.Readback"));
            AddEnqueueCopyPass(Graph,Work->Copy.Get(),Out,0);
            Graph.Execute();
        }
    });
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Work,Finish=MoveTemp(Finish)](float)
    {
        if (Work->Done.Load())
        {
            Finish(MoveTemp(Work->Decoded),MoveTemp(Work->Phases));
            return false;
        }
        // Preserve order with submission, and map staging buffers only on
        // the render thread. A later tick delivers copied values to the owner.
        ENQUEUE_RENDER_COMMAND(DrainCanopy)([Work](FRHICommandListImmediate&)
        {
            if (Work->Done.Load()) return;
            if (!Work->Copy || ++Work->Age>180)
            {
                Work->Copy.Reset();
                Work->Done.Store(true);
                return;
            }
            if (!Work->Copy->IsReady()) return;
            const auto* Data=static_cast<const FVector4f*>(Work->Copy->Lock(Work->Size*5*sizeof(FVector4f)));
            TArray<FMatrix> Decoded;
            if (Data)
            {
                for (int32 I=0;I<Work->Size;++I)
                {
                    const FVector4f* M=Data+5*I;
                    if (M[4].W!=1.f) { Decoded.Reset(); Work->Phases.Reset(); break; }
                    Work->Phases.Add(FPhase{M[0].W,M[1].W,M[2].W});
                    auto V=[](const FVector4f& A){return FVector(A.X,A.Y,A.Z);};
                    Decoded.Emplace(V(M[0]),V(M[1]),V(M[2]),V(M[3])+V(M[4]));
                }
                Work->Copy->Unlock();
            }
            Work->Copy.Reset();
            Work->Decoded=MoveTemp(Decoded);
            Work->Done.Store(true);
        });
        return true;
    }));
}
}
