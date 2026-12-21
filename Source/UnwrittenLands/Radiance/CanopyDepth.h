#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Readback.h"
#include "GameTime.h"
#include "Misc/Base64.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"

namespace Radiance::Canopy
{
struct FPlan
{
    TArray<uint64> Frames;
    bool Sight=false;

    static FPlan Parse()
    {
        const TCHAR* Args=FCommandLine::Get();
        for (const TCHAR* Flag : {TEXT("game"),TEXT("BookRoute"),TEXT("unattended"),
            TEXT("RenderOffscreen"),TEXT("RadianceClarity"),TEXT("CanopyDepth")})
            if (!FParse::Param(Args,Flag)) return {};
        FPlan Plan;
        FString List;
        TArray<FString> Parts;
        if (!FParse::Value(Args,TEXT("-CanopyDepthFrames="),List) || List.Len()>96 ||
            List.ParseIntoArray(Parts,TEXT("+"),false)>16) return {};
        for (const FString& Token : Parts)
        {
            if (Token.IsEmpty() || Token.Len()>5)
                return {};
            for (TCHAR C : Token) if (C<TEXT('0') || C>TEXT('9')) return {};
            const uint64 N=uint64(FCString::Atoi(*Token));
            if (!N || (!Plan.Frames.IsEmpty() && N<Plan.Frames.Last()+8)) return {};
            Plan.Frames.Add(N);
        }
        Plan.Sight=FParse::Param(Args,TEXT("CanopySight"));
        return Plan;
    }
};

struct FSample
{
    FRHIGPUTextureReadback Read{TEXT("CanopyDepth")};
    uint64 Frame=0;
    uint32 Key=0;
    FIntPoint Size=FIntPoint::ZeroValue;
    FString Stamp;
    FString EyeRow;

    void Report()
    {
        int32 Pitch=0, Height=0;
        const float* Depth=static_cast<const float*>(Read.Lock(Pitch,&Height));
        bool Valid=Depth && Pitch>=Size.X && Height>=Size.Y;
        TArray<uint8> Mask;
        Mask.SetNumZeroed((Size.X*Size.Y+7)/8);
        int32 Hits=0;
        for (int32 Y=0;Valid && Y<Size.Y;++Y)
        for (int32 X=0;X<Size.X;++X)
        {
            const float Z=Depth[Y*Pitch+X];
            if (!(Z>=0.f && Z<=1.f)) { Valid=false; break; }
            if (Z==0.f) continue;
            const int32 At=Y*Size.X+X;
            Mask[At>>3]|=uint8(1u<<(At&7));
            ++Hits;
        }
        // Reuse the same validated R32 map. Keep raw device Z for the single
        // central raster row, including sky zeroes. Never add a second copy pass.
        TArray<uint8> Line;
        if (Valid && !EyeRow.IsEmpty())
            Line.Append(reinterpret_cast<const uint8*>(Depth+(Size.Y/2)*Pitch),Size.X*int32(sizeof(float)));
        if (Depth) Read.Unlock();
        if (!Valid)
        {
            UE_LOG(LogTemp,Warning,TEXT("RAD_CANOPY_DROP f=%llu reason=map"),Frame);
            return;
        }
        constexpr int32 Chunk=768;
        if (!Line.IsEmpty())
        {
            UE_LOG(LogTemp,Display,TEXT("GROVE_DEPTH f=%llu key=%u row=%d %s crc=%u"),
                Frame,Key,Size.Y/2,*EyeRow,FCrc::MemCrc32(Line.GetData(),Line.Num()));
            for (int32 I=0;I<Line.Num();I+=Chunk)
            {
                const FString Part=FBase64::Encode(Line.GetData()+I,uint32(FMath::Min(Chunk,Line.Num()-I)));
                UE_LOG(LogTemp,Display,TEXT("GROVE_Z f=%llu key=%u at=%d bits=%s"),Frame,Key,I,*Part);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("RAD_CANOPY f=%llu key=%u %s pitch=%d hits=%d bytes=%d crc=%u"),
            Frame,Key,*Stamp,Pitch,Hits,Mask.Num(),FCrc::MemCrc32(Mask.GetData(),Mask.Num()));
        for (int32 I=0;I<Mask.Num();I+=Chunk)
        {
            const FString Encoded=FBase64::Encode(Mask.GetData()+I,uint32(FMath::Min(Chunk,Mask.Num()-I)));
            UE_LOG(LogTemp,Display,TEXT("RAD_CANOPY_BITS f=%llu key=%u at=%d bits=%s"),Frame,Key,I,*Encoded);
        }
    }
};

// Only one outstanding full-resolution read. Never wait on the GPU in play.
struct FQueue
{
    TUniquePtr<FSample> Pending;
    void Drain(uint64 Now)
    {
        if (Pending && Pending->Frame<Now && Pending->Read.IsReady())
        {
            Pending->Report();
            Pending.Reset();
        }
        if (Pending && Now==MAX_uint64)
            UE_LOG(LogTemp,Warning,TEXT("RAD_CANOPY_DROP f=%llu reason=pending"),Pending->Frame);
    }

    void Observe(FRDGBuilder& Graph,const FSceneView& V,const FIntRect& Rect)
    {
        static const FPlan Plan=FPlan::Parse();
        const uint64 F=V.Family->FrameCounter;
        if (Pending) Drain(F);
        if (!Plan.Frames.Contains(F)) return;
        if (Pending || !V.GetViewKey() || V.bCameraCut || !V.ViewMatrices.IsPerspectiveProjection() ||
            V.GetFeatureLevel()<ERHIFeatureLevel::SM5 || V.StereoPass!=EStereoscopicPass::eSSP_FULL ||
            Rect.Min!=FIntPoint::ZeroValue || Rect.Size()!=FIntPoint(1600,900) ||
            V.UnscaledViewRect!=Rect)
        {
            UE_LOG(LogTemp,Warning,TEXT("RAD_CANOPY_DROP f=%llu reason=view"),F);
            return;
        }
        const auto* Textures=UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(
            Graph,MakeStridedView(sizeof(FSceneView),&V,1),V.GetFeatureLevel(),ESceneTextureSetupMode::SceneDepth);
        FRDGTextureRef Depth=Textures ? (*Textures)->SceneDepthTexture : nullptr;
        if (!Depth || !Depth->HasBeenProduced() || Depth->Desc.NumSamples!=1 ||
            Depth->Desc.Dimension!=ETextureDimension::Texture2D ||
            Depth->Desc.Extent.X<Rect.Max.X || Depth->Desc.Extent.Y<Rect.Max.Y)
        {
            UE_LOG(LogTemp,Warning,TEXT("RAD_CANOPY_DROP f=%llu reason=texture"),F);
            return;
        }
        Pending=MakeUnique<FSample>();
        FSample& S=*Pending;
        S.Frame=F;
        S.Key=V.GetViewKey();
        S.Size=Rect.Size();
        const FVector Eye=V.ViewMatrices.GetViewOrigin();
        // Preserve the jittered inverse projection. Rays are affine in NDC
        // before normalizing. +Y is up, image rows descend.
        const auto Ray=[&V,&Eye](double X,double Y)
        {
            const FVector4 H=V.ViewMatrices.GetClipToWorld().TransformFVector4(FVector4(X,Y,1.,1.));
            return FVector(H.X,H.Y,H.Z)-Eye*H.W;
        };
        const FVector C=Ray(0.,0.), U=Ray(1.,0.)-C, W=Ray(0.,1.)-C;
        static const bool Groves=FParse::Param(FCommandLine::Get(),TEXT("LivingCanopyGroves"));
        if (Groves && Plan.Sight)
        {
            // Four homogeneous W coefficients from this precise jittered view.
            const auto& Clip=V.ViewMatrices.GetClipToWorld();
            S.EyeRow=FString::Printf(TEXT("iw=%.15g,%.15g,%.15g,%.15g"),
                Clip.TransformFVector4(FVector4(1.,0.,0.,0.)).W,
                Clip.TransformFVector4(FVector4(0.,1.,0.,0.)).W,
                Clip.TransformFVector4(FVector4(0.,0.,1.,0.)).W,
                Clip.TransformFVector4(FVector4(0.,0.,0.,1.)).W);
        }
        const auto J=V.ViewMatrices.GetTemporalAAJitter();
        const auto& A=V.ViewRotation;
        const auto& T=V.Family->Time;
        S.Stamp=FString::Printf(TEXT("sight=%d candidate=%d sim=%.9f dt=%.9f rect=0,0,%d,%d eye=%.5f,%.5f,%.5f aim=%.6f,%.6f,%.6f jitter=%.8f,%.8f c=%.12g,%.12g,%.12g u=%.12g,%.12g,%.12g v=%.12g,%.12g,%.12g"),
            int32(Plan.Sight),int32(FParse::Param(FCommandLine::Get(),TEXT("ShoulderCanopy")) ?
                (FParse::Param(FCommandLine::Get(),TEXT("SugarLiftCanopy")) ? 6 : 5) :
                FParse::Param(FCommandLine::Get(),TEXT("PalmateCanopy")) ? 4 :
                FParse::Param(FCommandLine::Get(),TEXT("SugarLiftCanopy")) ? 3 : FParse::Param(FCommandLine::Get(),TEXT("MantleCanopy")) ? 2 : FParse::Param(FCommandLine::Get(),TEXT("LivingCanopy"))),
            T.GetWorldTimeSeconds(),T.GetDeltaWorldTimeSeconds(),S.Size.X,S.Size.Y,
            Eye.X,Eye.Y,Eye.Z,A.Pitch,A.Yaw,A.Roll,J.X,J.Y,C.X,C.Y,C.Z,U.X,U.Y,U.Z,W.X,W.Y,W.Z);
        const auto Desc=FRDGTextureDesc::Create2D(S.Size,PF_R32_FLOAT,FClearValueBinding::None,
            TexCreate_ShaderResource | TexCreate_RenderTargetable);
        FRDGTextureRef Tile=Graph.CreateTexture(Desc,TEXT("Radiance.CanopyDepth"));
        AddDrawTexturePass(Graph,V,Depth,Tile,Rect.Min,FIntPoint::ZeroValue,S.Size);
        AddEnqueueCopyPass(Graph,&S.Read,Tile);
    }
};
}
#endif
