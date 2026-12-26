#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StudioSurfaceWindNative.h"
#include "StudioWaveActionPreviewNative.h"
#include "StudioGustStreamline.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RenderCommandFence.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/Crc.h"
namespace WildwoodStudio::SurfaceWind {
// Private, bounded triple buffer. Never writes physical water/air or any
// persistent asset. Game thread samples; render commands own frozen bytes.
class FTextureOwner {
    struct FUpload {
        FUpdateTextureRegion2D Region{0,0,0,0,Field::Side,Field::Side};
        std::array<Pixel,Field::Side*Field::Side> Data{};
    };
    struct FSlot {
        TStrongObjectPtr<UTexture2D> Texture;
        Field Owner;
        uint32 CRC=0;
    };
    FSlot Slots[3];
    FArtWaterGeometryCache ArtGeometry;
    WaveActionPreviewNative::FPreviewOwner WaveActionStudy;
    FRenderCommandFence UploadFence;
    int32 Before=INDEX_NONE,After=INDEX_NONE,Pending=INDEX_NONE,BoundBefore=INDEX_NONE,BoundAfter=INDEX_NONE;
    double Next=0.;
    uint32 Uploads=0;
    bool bBound=false;
    bool bStationSeriesActive=false,bStationSeriesFailed=false;
    double StationSeriesNext=0.,StationSeriesStart=0.;
    uint32 StationSeriesCount=0;
    static constexpr double Period=.5;
    static bool TextureReady(UTexture2D* T){
        return T&&T->GetResource()&&!T->HasPendingInitOrStreaming()&&!T->IsDefaultTexture()&&T->GetSizeX()==Field::Side&&T->GetSizeY()==Field::Side;
    }
    static UTexture2D* Create(){
        static_assert(sizeof(Pixel)==sizeof(float)*4);
        const std::array<Pixel,Field::Side*Field::Side> Zero{};
        auto* T=UTexture2D::CreateTransient(Field::Side,Field::Side,PF_A32B32G32R32F,NAME_None,TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Zero.data()),sizeof(Zero)));
        if(T){T->SRGB=false;T->NeverStream=true;T->Filter=TF_Nearest;T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;T->UpdateResource();}
        return T;
    }
    void Disable(UMaterialInstanceDynamic& MID){if(bBound)MID.SetScalarParameterValue(TEXT("StudioLocalAirValid"),0.f);bBound=false;}
    void PublishPending(){
        if(Pending==INDEX_NONE||!UploadFence.IsFenceComplete())return;
        if(After!=INDEX_NONE&&Compatible(Slots[After].Owner,Slots[Pending].Owner))Before=After;
        else Before=INDEX_NONE;
        After=Pending;Pending=INDEX_NONE;
    }
public:
    ~FTextureOwner(){if(Pending!=INDEX_NONE)UploadFence.Wait();}
    bool Begin(UMaterialInstanceDynamic& MID){
        // Graph parameters must exist; fail closed without exact graph author.
        float Valid=1.f,Blend=1.f;FLinearColor Grid;
        UTexture* Found=nullptr;
        if(!MID.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirValid"))),Valid)||Valid!=0.f||
           !MID.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirBlend"))),Blend)||
           !MID.GetVectorParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirGrid"))),Grid)||
           !MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirBefore"))),Found)||
           !MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirAfter"))),Found))return false;
        for(auto& Slot:Slots){Slot.Texture.Reset(Create());if(!Slot.Texture.IsValid())return false;}
        MID.SetScalarParameterValue(TEXT("StudioLocalAirValid"),0.f);return WaveActionStudy.BeginGpu(MID);
    }
    void Tick(const AIsland& Isle,const FVector& Center,UMaterialInstanceDynamic& MID){
        if(!WitnessScope(Isle.GetWorld(),Isle.HasAuthority())){Disable(MID);WaveActionStudy.StopGpu(MID);return;}
        const bool Detail=DetailRequested();if(Detail&&!DetailScope(Isle)){Disable(MID);WaveActionStudy.StopGpu(MID);return;}
        const auto* Clock=Isle.GetWorld()->GetGameState();
        const double Now=Clock?Clock->GetServerWorldTimeSeconds():Isle.GetWorld()->GetTimeSeconds();
        PublishPending();
        WaveActionStudy.TickGpu(MID,Now);
        double Blend=0.;
        if(Before==INDEX_NONE||After==INDEX_NONE||!TextureReady(Slots[Before].Texture.Get())||!TextureReady(Slots[After].Texture.Get())||
           !BlendAt(Slots[Before].Owner,Slots[After].Owner,Now,Blend)){Disable(MID);}
        else {const auto& Grid=Slots[After].Owner;
        if(BoundBefore!=Before||BoundAfter!=After||!bBound){
            MID.SetTextureParameterValue(TEXT("StudioLocalAirBefore"),Slots[Before].Texture.Get());
            MID.SetTextureParameterValue(TEXT("StudioLocalAirAfter"),Slots[After].Texture.Get());
            MID.SetVectorParameterValue(TEXT("StudioLocalAirGrid"),FLinearColor(float(Grid.OriginX),float(Grid.OriginY),float(Grid.GridSpacingM),float(Field::Side)));
            BoundBefore=Before;BoundAfter=After;
            if(Detail)UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_DETAIL_GRID clock=%.6f origin_m=%.3f,%.3f spacing_m=%.3f delay_s=%.3f side=%d texture_binding_requested=1 prediction=0"),
                Now,Grid.OriginX,Grid.OriginY,Grid.GridSpacingM,Grid.DisplayDelayS,Field::Side);
        }
        MID.SetScalarParameterValue(TEXT("StudioLocalAirBlend"),float(Blend));
        MID.SetScalarParameterValue(TEXT("StudioLocalAirValid"),1.f);bBound=true;}

        if(Pending==INDEX_NONE&&Now>=Next){
            Next=Now+(Detail?.25:Period);int32 Free=INDEX_NONE;
            for(int32 I=0;I<3;++I)if(I!=Before&&I!=After){Free=I;break;}
            if(Free!=INDEX_NONE&&TextureReady(Slots[Free].Texture.Get())){
                FVector Focus=Center;
                // Keep the prior world grid until crossing its central 32m.
                // The Art owner supplied an exact native wet point, not
                // the floor-aligned grid midpoint (which can be dry shore).
                if(!Detail&&!ArtLocalScope(Isle.GetWorld(),Isle.HasAuthority())&&After!=INDEX_NONE){const auto& Old=Slots[After].Owner;
                    const double X=Old.OriginX+4.*Old.GridSpacingM,Y=Old.OriginY+4.*Old.GridSpacingM;
                    if(FMath::Abs(Center.X*.01-X)<=16.&&FMath::Abs(Center.Y*.01-Y)<=16.){Focus.X=(X+.1)*100.;Focus.Y=(Y+.1)*100.;}}
                const double Began=FPlatformTime::Seconds();Field New;
                if(BuildOwnerGrid(Isle,Focus,New,&ArtGeometry)){
                    if(WaveActionPreviewNative::Requested())WaveActionStudy.Observe(Isle,New);
                    auto Bytes=MakeShared<FUpload,ESPMode::ThreadSafe>();Bytes->Data=Pixels(New);
                    auto& Slot=Slots[Free];Slot.Owner=New;Slot.CRC=FCrc::MemCrc32(Bytes->Data.data(),int32(sizeof(Bytes->Data)));
                    Slot.Texture->UpdateTextureRegions(0,1,&Bytes->Region,Field::Side*sizeof(Pixel),sizeof(Pixel),reinterpret_cast<uint8*>(Bytes->Data.data()),[Bytes](uint8*,const FUpdateTextureRegion2D*){(void)Bytes;});
                    UploadFence.BeginFence();Pending=Free;++Uploads;
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_WATER_LOCAL_AIR_UPLOAD serial=%u seconds=%.6f grid_origin=%.3f,%.3f valid_nodes=%u wet_nodes=%u cpu_crc=%08x sample_ms=%.3f signed_rgba32f=1"),Uploads,New.Seconds,New.OriginX,New.OriginY,New.ValidCount,New.WetCount,Slot.CRC,1000.*(FPlatformTime::Seconds()-Began));
                }
            }
        }
        // Independent actual world owner tick. No screenshot/HUD throttle,
        // no interpolated or synthetic catch-up samples when a frame hitches.
        if(bStationSeriesActive&&Now<StationSeriesStart+24.&&Now>=StationSeriesNext){
            // More headroom for the existing <=.18 s evidence cadence.
            // Real world tick timestamps only, no catch-up or fake samples.
            // The island owner ticks at nominal .1s. A .1s reset deadline can skip a real tick
            // due to sub-frame rounding; mapped optical witnesses use .06s headroom.
            const bool bMappedCadence=MappedWaveNative::Scope(Isle.GetWorld(),Isle.HasAuthority());
            const double SamplePeriod=(bMappedCadence||GustFrontWitness::CPUStudyScope(Isle.GetWorld(),Isle.HasAuthority()))?.06:.1;
            StationSeriesNext=Now+SamplePeriod;
            if(!StationSeries(Isle,MID,Now)){
                bStationSeriesFailed=true;bStationSeriesActive=false;
                UE_LOG(LogTemp,Error,TEXT("STUDIO_GUST_TELEMETRY_REJECT clock=%.6f"),Now);
            }else ++StationSeriesCount;
        }
    }
    bool BeginStationSeries(double Now){
        if(bStationSeriesActive||bStationSeriesFailed||StationSeriesCount||!bBound||!Finite(Now))return false;
        bStationSeriesActive=true;StationSeriesStart=StationSeriesNext=Now;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_TELEMETRY_BEGIN clock=%.6f authoritative_world_tick=1"),Now);return true;
    }
    bool EndStationSeries(double Now){
        if(!bStationSeriesActive||bStationSeriesFailed||Now<StationSeriesStart+24.)return false;
        bStationSeriesActive=false;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_TELEMETRY_END clock=%.6f samples=%u authoritative_world_tick=1"),Now,StationSeriesCount);
        return StationSeriesCount>0;
    }
    // Fixed actual wet stations. This reads the existing uploaded pair and
    // actual AIsland owner separately, never reapplies gust or predicts.
    bool StationSeries(const AIsland& Isle,const UMaterialInstanceDynamic& MID,double Now) const{
        if(!WaveActionStudy.ReadbackGpu(MID,Now,TEXT("GustStationSeries"))){UE_LOG(LogTemp,Error,TEXT("STUDIO_GUST_DETAIL_SERIES_HOLD reason=gpu_owner_readback release=0"));return false;}
        const auto Mean=Isle.WindAt(Now);
        if(!GustStreamline::HasCorridor()||!GustStreamline::MeanMatches(Mean))return false;
        if(!WitnessScope(Isle.GetWorld(),Isle.HasAuthority()))return false;
        const bool PairAvailable=bBound&&Before!=INDEX_NONE&&After!=INDEX_NONE;
        double BlendExpected=0.;
        float Valid=0.,Blend=0.;UTexture* ReadA=nullptr;UTexture* ReadB=nullptr;FLinearColor Origin;
        bool PairBound=false;
        if(PairAvailable){
            const auto& A=Slots[Before];const auto& B=Slots[After];
            PairBound=BlendAt(A.Owner,B.Owner,Now,BlendExpected)&&
                MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirBefore"))),ReadA)&&ReadA==A.Texture.Get()&&
                MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirAfter"))),ReadB)&&ReadB==B.Texture.Get()&&
                MID.GetVectorParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirGrid"))),Origin)&&Origin.Equals(FLinearColor(float(B.Owner.OriginX),float(B.Owner.OriginY),float(B.Owner.GridSpacingM),float(Field::Side)),.001f)&&
                MID.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirValid"))),Valid)&&Valid==1.f&&
                MID.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirBlend"))),Blend)&&FMath::IsNearlyEqual(double(Blend),BlendExpected,.15);
        }
        if(DetailRequested()){
            if(!DetailScope(Isle)||!PairBound){UE_LOG(LogTemp,Error,TEXT("STUDIO_GUST_DETAIL_SERIES_HOLD reason=scope_or_pair scope=%d pair=%d release=0"),int32(DetailScope(Isle)),int32(PairBound));return false;}
            const auto& A=Slots[Before].Owner;const auto& B=Slots[After].Owner;
            // Preserve the fixed old corridor (20,8)m. The explicit mapped-water fixture
            // constructs its genuine grid from the sealed actual native wet corridor center.
            // Derive the same floor-aligned 4m grid origin that Field::Build uses;
            // never accept arbitrary data from the uploaded atlas or the camera.
            FVector2D ExpectedCenter(20.,8.);
            const bool bMapped=MappedWaveNative::Scope(Isle.GetWorld(),Isle.HasAuthority());
            if(bMapped){if(!MappedWaveNative::Prepared(Isle.GetWorld()))return false;ExpectedCenter=FVector2D(MappedWaveNative::State.Center.X*.01,MappedWaveNative::State.Center.Y*.01);}
            if(!FMath::IsFinite(ExpectedCenter.X)||!FMath::IsFinite(ExpectedCenter.Y))return false;
            const FVector2D ExpectedOrigin(std::floor(ExpectedCenter.X/4.)*4.-16.,std::floor(ExpectedCenter.Y/4.)*4.-16.);
            const bool ExactGrid=A.GridSpacingM==4.&&B.GridSpacingM==4.&&A.DisplayDelayS==.25&&B.DisplayDelayS==.25&&A.OriginX==ExpectedOrigin.X&&A.OriginY==ExpectedOrigin.Y&&B.OriginX==ExpectedOrigin.X&&B.OriginY==ExpectedOrigin.Y;
            if(!ExactGrid){UE_LOG(LogTemp,Error,TEXT("STUDIO_GUST_DETAIL_SERIES_HOLD reason=owner_grid mapped=%d expected=%.3f,%.3f actual_before=%.3f,%.3f actual_after=%.3f,%.3f release=0"),int32(bMapped),ExpectedOrigin.X,ExpectedOrigin.Y,A.OriginX,A.OriginY,B.OriginX,B.OriginY);return false;}
            for(int32 I=0;I<3;++I){const FVector2D XY=GustStreamline::Station(I);if(!FMath::IsFinite(XY.X)||!FMath::IsFinite(XY.Y)||XY.X<ExpectedOrigin.X||XY.X>ExpectedOrigin.X+32.||XY.Y<ExpectedOrigin.Y||XY.Y>ExpectedOrigin.Y+32.)return false;}
            if(bMapped)UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_DETAIL_SERIES_GRID clock=%.6f center_m=%.6f,%.6f expected_origin=%.3f,%.3f actual_before=%.3f,%.3f actual_after=%.3f,%.3f actual_owner=1 release=0"),Now,ExpectedCenter.X,ExpectedCenter.Y,ExpectedOrigin.X,ExpectedOrigin.Y,A.OriginX,A.OriginY,B.OriginX,B.OriginY);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_DETAIL_SAMPLE clock=%.6f before_t=%.6f after_t=%.6f blend=%.6f origin_m=%.3f,%.3f spacing_m=%.3f delay_s=%.3f side=%d actual_mid_readback=1 prediction=0 gpu_pixels_verified=0"),
                Now,A.Seconds,B.Seconds,double(Blend),B.OriginX,B.OriginY,B.GridSpacingM,B.DisplayDelayS,Field::Side);
        }
        for(int32 I=0;I<3;++I){
            const FVector2D XY=GustStreamline::Station(I);
            const auto Wet=Isle.WaterAt(FVector(XY.X*100.,XY.Y*100.,0.),Now);
            if(!Wet.Valid)return false;
            const auto Live=SampleOwnerNode(Isle,XY.X,XY.Y,Now,Wet.SurfaceZ+50.,Mean);
            if(!Live.Valid||!Live.Wet)return false;
            Node Display;double ATime=0.,BTime=0.;uint32 ACRC=0,BCRC=0;double GX=0.,GY=0.;
            if(PairBound){
                const auto& A=Slots[Before];const auto& B=Slots[After];
                ATime=A.Owner.Seconds;BTime=B.Owner.Seconds;ACRC=A.CRC;BCRC=B.CRC;GX=B.Owner.OriginX;GY=B.Owner.OriginY;
                const auto Q0=A.Owner.Query(Live.X,Live.Y,ATime,Live.Id),Q1=B.Owner.Query(Live.X,Live.Y,BTime,Live.Id);
                if(Q0.Valid&&Q1.Valid&&Q0.Wet&&Q1.Wet)
                    Display=Interpolate(Q0,Q1,std::lerp(ATime,BTime,double(Blend)));
            }
            UE_LOG(LogTemp,Display,TEXT("STUDIO_GUST_STATION station=%d xy_m=%.3f,%.3f clock=%.6f world=%llu terrain=%llu weather=%llu canopy=%llu owner_wind=%.6f,%.6f owner_gust=%.6f owner_fetch=%.3f display_valid=%d display_clock=%.6f display_wind=%.6f,%.6f display_fetch=%.3f before_t=%.6f after_t=%.6f before_crc=%08x after_crc=%08x origin=%.3f,%.3f blend=%.6f fallback=%d gpu_pixels_verified=0 flow_solved=0"),
                I,Live.X,Live.Y,Now,uint64(Live.Id.World),uint64(Live.Id.Terrain),uint64(Live.Id.Weather),uint64(Live.Id.Canopy),Live.WindX,Live.WindY,Live.Gust,Live.FetchM,
                int32(Display.Valid),Display.Seconds,Display.WindX,Display.WindY,Display.FetchM,ATime,BTime,ACRC,BCRC,GX,GY,Blend,int32(!Display.Valid));
        }
        return true;
    }
    bool Readback(const UMaterialInstanceDynamic& MID,double Now,const FString& Stage) const{
        if(!bBound||Before==INDEX_NONE||After==INDEX_NONE)return false;
        const auto& A=Slots[Before];const auto& B=Slots[After];double Expected=0.;
        if(!BlendAt(A.Owner,B.Owner,Now,Expected))return false;
        const auto& Grid=B.Owner;FLinearColor P;float Valid=0.f,Blend=0.f;UTexture* ReadA=nullptr;UTexture* ReadB=nullptr;
        const bool Bound=MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirBefore"))),ReadA)&&
            MID.GetTextureParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirAfter"))),ReadB)&&ReadA==A.Texture.Get()&&ReadB==B.Texture.Get()&&
            MID.GetVectorParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirGrid"))),P)&&P.Equals(FLinearColor(float(Grid.OriginX),float(Grid.OriginY),float(Grid.GridSpacingM),float(Field::Side)),.001f)&&
            MID.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirValid"))),Valid)&&Valid==1.f&&
            MID.GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("StudioLocalAirBlend"))),Blend)&&FMath::IsNearlyEqual(double(Blend),Expected,.15);
        unsigned Wet=0,Changed=0;double MaxWind=0.,MaxDelta=0.,MaxGust=0.;
        for(std::size_t K=0;K<Grid.Nodes.size();++K){
            const auto& X=A.Owner.Nodes[K];const auto& Y=Grid.Nodes[K];
            if(!X.Valid||!Y.Valid||!X.Wet||!Y.Wet)continue;
            ++Wet;const double Delta=std::hypot(X.WindX-Y.WindX,X.WindY-Y.WindY);
            Changed+=unsigned(Delta>.001);
            MaxDelta=std::max(MaxDelta,Delta);MaxWind=std::max(MaxWind,std::hypot(Y.WindX,Y.WindY));MaxGust=std::max(MaxGust,std::abs(X.Gust-Y.Gust));
            UE_LOG(LogTemp,Display,TEXT("STUDIO_WATER_LOCAL_AIR_PAIR_NODE stage=%s xy_m=%.3f,%.3f t0=%.6f t1=%.6f wind0=%.6f,%.6f wind1=%.6f,%.6f gust0=%.6f gust1=%.6f fetch0_m=%.3f fetch1_m=%.3f"),*Stage,X.X,X.Y,A.Owner.Seconds,Grid.Seconds,X.WindX,X.WindY,Y.WindX,Y.WindY,X.Gust,Y.Gust,X.FetchM,Y.FetchM);
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_WATER_LOCAL_AIR_TEXTURE stage=%s bound=%d uploads=%u before_crc=%08x after_crc=%08x blend=%.6f wet_pairs=%u changed_pairs=%u max_wind_ms=%.6f max_delta_ms=%.6f max_gust_delta=%.6f cpu_render_enqueue=1 gpu_pixels_verified=0 flow_solved=0"),*Stage,int32(Bound),Uploads,A.CRC,B.CRC,Blend,Wet,Changed,MaxWind,MaxDelta,MaxGust);
        return Bound&&Wet>=2&&Uploads>=2&&WaveActionStudy.ReadbackGpu(MID,Now,Stage);
    }
};
}
#endif
