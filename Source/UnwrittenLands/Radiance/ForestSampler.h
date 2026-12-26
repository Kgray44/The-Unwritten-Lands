#pragma once

#include "ForestReading.h"
#include "Containers/StridedView.h"
#include "Math/Float16Color.h"
#include "RHIGPUReadback.h"
#include "SceneManagement.h"
#include "SceneTexturesConfig.h"
#include "ScreenPass.h"

namespace Radiance
{
// One small point-sampled grid. Do not use the post-tonemap image or
// normalize with the current frame's exposure when an older grid arrives.
class FForestSampler
{
    static constexpr int32 W=64,H=36;
    struct FSlot
    {
        FRHIGPUTextureReadback Read{TEXT("ForestReading")};
        FForestReading Data;
        uint32 Serial=0;
#if WITH_EDITOR
        bool GroundMaterialPhysicsLit=false;
#endif
    };
    FSlot Slots[2];
    uint32 Serial=0,Key=0;
    uint64 Last=0;
    const FSceneInterface* Scene=nullptr;
    const FRenderTarget* Target=nullptr;
    FIntPoint Size=FIntPoint::ZeroValue,Input=FIntPoint::ZeroValue;
    FForestReading Latest;

    // Log bins keep the cost bounded on the render thread. Fractional bin
    // interpolation avoids quantizing the exposure into quarter stops.
    struct FDistribution
    {
        int32 Count[112]={},Total=0;
        void Add(int32 Bin) { ++Count[Bin]; ++Total; }
        float At(float P) const
        {
            float N=P*Total;
            for (int32 I=0;I<112;++I)
            {
                if (N<Count[I]) return FMath::Exp2(-22.f+.25f*(I+N/Count[I]));
                N-=Count[I];
            }
            return 64.f;
        }
    };
    static bool Measure(FSlot& Slot)
    {
        int32 Pitch=0,Rows=0;
        const auto* Pixels=static_cast<const FFloat16Color*>(Slot.Read.Lock(Pitch,&Rows));
        if (!Pixels) return false;
        auto& R=Slot.Data;
        const float Scale=1.f/R.Pre;
        FDistribution All,Path,Middle,ReferenceAll,ReferencePath,ReferenceMiddle;
        double ReferenceSum=0.;
#if WITH_EDITOR
        FDistribution Bark,Grass,Top;
        FVector3d LeftRGB=FVector3d::ZeroVector,RightRGB=FVector3d::ZeroVector;
        int32 LeftCount=0,RightCount=0;
        // Optional existing readback only, no extra texture, render pass or GPU copy.
        constexpr int32 ReviewX0=16,ReviewX1=48,ReviewY0=8,ReviewY1=28;
        FString GroundRows[ReviewY1-ReviewY0];
        const bool GroundGrid=Slot.GroundMaterialPhysicsLit&&R.Frame%12<3;
#endif
        if (Pitch>=W && Rows>=H)
        for (int32 Y=0;Y<H;++Y)
        for (int32 X=0;X<W;++X)
        {
            const auto& C=Pixels[Y*Pitch+X];
            const float L=(.2126f*float(C.R)+.7152f*float(C.G)+.0722f*float(C.B))*Scale;
            if (!FMath::IsFinite(L)) continue;
            const int32 B=FMath::Clamp(FMath::FloorToInt(4.f*(22.f+FMath::Log2(FMath::Max(1.e-7f,L)))),0,111);
            All.Add(B);
            if(R.ReferenceRatio>0.f){
                const float N=FMath::Max(0.f,L/R.ReferenceRatio);
                const int32 NB=FMath::Clamp(FMath::FloorToInt(4.f*(22.f+FMath::Log2(FMath::Max(1.e-7f,N)))),0,111);
                ReferenceAll.Add(NB);ReferenceSum+=N;
                if(X>=12&&X<52&&Y>=21&&Y<33)ReferencePath.Add(NB);
                if(X>=16&&X<48&&Y>=9&&Y<27)ReferenceMiddle.Add(NB);
                R.ReferenceDark+=1.f-FMath::SmoothStep(.00005f,.00020f,N);
                R.ReferenceOpen+=FMath::SmoothStep(.003f,.012f,N);
                R.ReferenceLit+=FMath::SmoothStep(.025f,.1f,N);
            }
#if WITH_EDITOR
            if(GroundGrid&&X>=ReviewX0&&X<ReviewX1&&Y>=ReviewY0&&Y<ReviewY1){
                auto& Row=GroundRows[Y-ReviewY0];
                if(!Row.IsEmpty())Row+=TEXT(";");
                // Signed scene-linear radiance, exactly this submitted frame's pre-exposure.
                Row+=FString::Printf(TEXT("%.8g,%.8g,%.8g"),float(C.R)*Scale,float(C.G)*Scale,float(C.B)*Scale);
            }
            // Review regions only, never part of the exposure response.
            if (X>=15 && X<21 && Y>=2 && Y<20) Bark.Add(B);
            if (X>=41 && X<59 && Y>=19 && Y<32) Grass.Add(B);
            if (X>=45 && X<63 && Y>=2 && Y<14) Top.Add(B);
            // Fixed lower-side scene patches avoid the central character;
            // diagnostic only, divide RGB by the pre-exposure of this exact frame.
            if(Y>=22 && Y<32){
                const FVector3d RGB(double(float(C.R))*Scale,double(float(C.G))*Scale,double(float(C.B))*Scale);
                if(X>=10 && X<26){LeftRGB+=RGB;++LeftCount;}
                if(X>=38 && X<54){RightRGB+=RGB;++RightCount;}
            }
#endif
            if (X>=12 && X<52 && Y>=21 && Y<33) Path.Add(B);
            if (X>=16 && X<48 && Y>=9 && Y<27) Middle.Add(B);
            R.Dark+=1.f-FMath::SmoothStep(.00005f,.00020f,L);
            R.Open+=FMath::SmoothStep(.003f,.012f,L);
            R.Lit+=FMath::SmoothStep(.025f,.1f,L);
        }
        Slot.Read.Unlock();
        if (All.Total!=W*H) return false;
#if WITH_EDITOR
        if(GroundGrid)
            for(int32 Y=ReviewY0;Y<ReviewY1;++Y)
                UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_SCENE_LINEAR_GRID frame=%llu pre=%.8g row=%d x0=%d grid=64,36 eye=%.4f,%.4f,%.4f aim=%.7f,%.7f,%.7f rgb=%s"),
                    R.Frame,R.Pre,Y,ReviewX0,R.Eye.X,R.Eye.Y,R.Eye.Z,R.Aim.X,R.Aim.Y,R.Aim.Z,*GroundRows[Y-ReviewY0]);
        if (FParse::Param(FCommandLine::Get(),TEXT("LanternLightingReadback")) && R.Frame%24<3 && LeftCount==160 && RightCount==160)
        {
            LeftRGB/=double(LeftCount);RightRGB/=double(RightCount);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_SCENE_LINEAR frame=%llu pre=%.8g eye=%.3f,%.3f,%.3f aim=%.5f,%.5f,%.5f left=%.8g,%.8g,%.8g right=%.8g,%.8g,%.8g"),R.Frame,R.Pre,R.Eye.X,R.Eye.Y,R.Eye.Z,R.Aim.X,R.Aim.Y,R.Aim.Z,LeftRGB.X,LeftRGB.Y,LeftRGB.Z,RightRGB.X,RightRGB.Y,RightRGB.Z);
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("HeightStudy")))
            UE_LOG(LogTemp,Display,TEXT("WOOD_SAMPLE source=%llu pre=%.8g trunk50=%.8g trunk90=%.8g grass50=%.8g grass90=%.8g gap90=%.8g"),
                R.Frame,R.Pre,Bark.At(.50f),Bark.At(.90f),Grass.At(.50f),Grass.At(.90f),Top.At(.90f));
#endif
        R.Low=All.At(.1f); R.Mid=All.At(.5f); R.High=All.At(.9f);
        R.Ground=Path.At(.75f); R.Centre=Middle.At(.75f);
        R.Dark/=All.Total; R.Open/=All.Total; R.Lit/=All.Total;
        if(R.ReferenceRatio>0.f){
            if(ReferenceAll.Total!=All.Total)return false;
            R.ReferenceMean=float(ReferenceSum/ReferenceAll.Total);R.ReferenceHigh=ReferenceAll.At(.9f);
            R.ReferenceGround=ReferencePath.At(.75f);R.ReferenceCentre=ReferenceMiddle.At(.75f);
            R.ReferenceDark/=ReferenceAll.Total;R.ReferenceOpen/=ReferenceAll.Total;R.ReferenceLit/=ReferenceAll.Total;
        }
        return true;
    }

public:
    void Observe(FRDGBuilder& Graph,const FSceneView& V,bool Requested,float ReferenceRatio=0.f)
    {
        const auto& F=*V.Family;
        const auto Frame=F.FrameCounter;
        const auto Rect=UE::FXRenderingUtils::GetRawViewRectUnsafe(V);
        if (!Requested || V.bCameraCut || !V.State || Key!=V.GetViewKey() ||
            Scene!=F.Scene || Target!=F.RenderTarget || Size!=V.UnscaledViewRect.Size() ||
            Input!=Rect.Size() || Frame>Last+12)
        {
            ++Serial;
            Latest={};
            Scene=F.Scene; Target=F.RenderTarget; Size=V.UnscaledViewRect.Size();
            Input=Rect.Size(); Key=V.GetViewKey();
            Last=0;
        }
        FSlot* Free=nullptr;
        for (auto& Slot:Slots)
        {
            if (Slot.Data.Frame && Slot.Data.Frame<Frame && Slot.Read.IsReady())
            {
                if (Slot.Serial==Serial && Slot.Data.Frame>Latest.Frame && Measure(Slot))
                    Latest=Slot.Data;
                Slot.Data={};
            }
            if (!Slot.Data.Frame) Free=&Slot;
        }
        if (!Requested || !Free || !Key || !V.State || Frame<Last+3 || Rect.Min!=FIntPoint::ZeroValue ||
            Rect.Width()<W || Rect.Height()<H || V.GetFeatureLevel()<ERHIFeatureLevel::SM5) return;
        const float Pre=V.State->GetPreExposure();
        if (!(Pre>0.f && FMath::IsFinite(Pre))) return;
        const auto* Textures=UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(
            Graph,MakeStridedView(sizeof(FSceneView),&V,1),V.GetFeatureLevel(),ESceneTextureSetupMode::SceneColor);
        FRDGTextureRef Color=Textures ? (*Textures)->SceneColorTexture : nullptr;
        if (!Color || !Color->HasBeenProduced() || Color->Desc.NumSamples!=1 ||
            Color->Desc.Dimension!=ETextureDimension::Texture2D || Color->Desc.Extent.X<Rect.Max.X ||
            Color->Desc.Extent.Y<Rect.Max.Y || Color->Desc.Format!=PF_FloatRGBA) return;
        RDG_EVENT_SCOPE(Graph,"ForestMeter");
        const auto Desc=FRDGTextureDesc::Create2D(FIntPoint(W,H),PF_FloatRGBA,
            FClearValueBinding::None,TexCreate_ShaderResource|TexCreate_RenderTargetable);
        auto* Grid=Graph.CreateTexture(Desc,TEXT("Radiance.ForestMeter"));
        AddDrawTexturePass(Graph,FScreenPassViewInfo(V),FScreenPassTexture(Color,Rect),
            FScreenPassRenderTarget(Grid,ERenderTargetLoadAction::ENoAction));
        AddEnqueueCopyPass(Graph,&Free->Read,Grid);
        Last=Frame;
        Free->Serial=Serial;
        Free->Data.Frame=Frame; Free->Data.Pre=Pre; Free->Data.ReferenceRatio=ReferenceRatio;
#if WITH_EDITOR
        const TCHAR* ReviewArgs=FCommandLine::Get();
        Free->GroundMaterialPhysicsLit=FParse::Param(ReviewArgs,TEXT("StudioGroundMaterialPhysicsWitness"))&&
            FParse::Param(ReviewArgs,TEXT("StudioGroundTransmissionWitness"))&&FParse::Param(ReviewArgs,TEXT("StudioGroundAccentMacro"))&&
            FParse::Param(ReviewArgs,TEXT("RenderOffscreen"))&&F.ExposureSettings.bFixed&&
            FMath::IsNearlyEqual(F.ExposureSettings.FixedEV100,-4.614979f,.0001f)&&!F.EngineShowFlags.VisualizeBuffer;
#endif
        Free->Data.Eye=V.ViewLocation; Free->Data.Aim=V.ViewRotation.Vector();
    }

    FForestReading Get(const FSceneView& V) const
    {
        return V.GetViewKey()==Key && V.Family->Scene==Scene && V.Family->RenderTarget==Target &&
            V.UnscaledViewRect.Size()==Size ? Latest : FForestReading{};
    }
};
}
