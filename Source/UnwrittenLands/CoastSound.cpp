#include "Horizon.h"
#include "Atmosphere/WindAudio.h"
#include "Kestrel/KestrelPractice.h"
#include "CoastField.h"
#include "Verdant/CreekTone.h"
#include "CoastGust.h"
#include "WildwoodStudio/StudioWaterWeatherWitness.h"
#include "WildwoodStudio/StudioControlledGustFrontNative.h"
#include "CoastTread.h"
#include "Verdant/Biosphere/Woodland.h"
#include "Verdant/WoodlandSound.h"
#include "Verdant/Zephyr/GroundContactWitness.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Verdant/Ecoregions/Presentation.h"
#endif
#include "Verdant/WoodlandDisplay.h"
#include "Habitat.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"

float AIsland::GustAt(FVector WorldPosition, double ServerSeconds, float LagSeconds) const
{
    FVector2D SourceWind=WindVelocity;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(StudioRun)if(const auto Fixed=WildwoodStudio::WaterWeatherWitness::FixedWind(GetWorld(),HasAuthority());Fixed.IsSet())SourceWind=Fixed.GetValue();
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if(StudioRun)if(const auto Pulse=WildwoodStudio::GustFrontWitness::OwnerEnvelope(GetWorld(),HasAuthority(),WorldPosition,ServerSeconds,LagSeconds);Pulse.IsSet())return Pulse.GetValue();
#endif
    if (SourceWind.Size()<.001) return 0.f;
    const FVector2D Dir=SourceWind.GetSafeNormal();
    const FVector2D P=FVector2D(WorldPosition)*.01;
    const auto Local=Coast::Air(float(P|Dir),float(P|FVector2D(-Dir.Y,Dir.X)),float(ServerSeconds-LagSeconds));
    return Local.Front*(HasFace() ? Climate.GustAt(ServerSeconds) : 1.f);
}

void AHorizonController::EndPlay(const EEndPlayReason::Type Reason)
{
    Grapple.Reset();
    RestoreQuality();
    ReleaseEnvironmentAudio();
    Super::EndPlay(Reason);
}

void AHorizonController::ReleaseEnvironmentAudio()
{
    // SpawnSound2D auto-destroys on Stop. The two spatial components
    // are owned here and must also be unregistered on every mute cycle.
    for (auto* Handle : {&WindLoop,&SurfLoop,&RainLoop})
    {
        if (auto* Loop=Handle->Get()) Loop->Stop();
        Handle->Reset();
    }
    for (auto* Handle : {&RunnelLoop,&RiffleLoop})
    {
        if (auto* Loop=Handle->Get()) Loop->DestroyComponent();
        Handle->Reset();
    }
    Stride=WindLevel=SurfLevel=RainLevel=RunnelLevel=RiffleLevel=0.f;
    WoodTone=GrassTone=PoolTone=BreakerLevel=0.f;
    BroadleafTone=UplandTone=SoftTread=DryLeafTread=0.f;
    LastTreadTime=LastPlantTime=-1.;
}

namespace
{
bool CarryOverBank(const AIsland& Island)
{
    static const bool Original=Verdant::Wildwood::ReviewLayer(TEXT("CreekNearOnly"));
    return Island.Recipe.BankEdition==1 && !Original;
}

// A partial acoustic screen, not a visibility trace. Sample the same
// triangulated bed as the feet. A higher bank removes more of the hiss
// than the lower burble. Treat unknown ground as fully screened.
float BankScreen(const AIsland& Island,const FVector& Ear,const FVector& Water)
{
    const double Distance=FVector::Dist(Ear,Water);
    if (Distance<=400.) return 0.f;
    const auto& Pose=Island.GetActorTransform();
    const double A=Pose.InverseTransformPosition(Ear).Z;
    const double B=Pose.InverseTransformPosition(Water).Z;
    double Cut=0.;
    for (int I=1;I<=8;++I)
    {
        const double T=I/9.;
        double Ground=0.;
        if (!Island.FloorAt(FMath::Lerp(Ear,Water,T),Ground)) return 1.f;
        Cut=FMath::Max(Cut,Ground-FMath::Lerp(A,B,T));
        if (Cut>=100.) break;
    }
    return float(Coast::Ramp(0.,100.,Cut)*Coast::Ramp(400.,800.,Distance));
}
}

// The two small mono sources follow the nearest wet reach and the loudest local
// rapid. Never rebuild the river course for audio or track an individual fleck.
bool AIsland::ListenToCreek(const FVector& Ear,double Time,FVector& Source,FVector& Whitewater,
                            float& Current,float& Breakup) const
{
    Current=Breakup=0.f;
    if (!Ready || Ear.ContainsNaN() || ChannelPath.Num()<2 || !StreamWater) return false;
    const FTransform& Pose=GetActorTransform();
    const FVector Local=Pose.InverseTransformPosition(Ear);
    const bool Carry=CarryOverBank(*this);
    const double Range=Carry ? 3600. : 2200.;
    if (CreekBounds.ComputeSquaredDistanceToPoint(FVector2D(Local))>Range*Range) return false;
    int32 Reach=INDEX_NONE;
    double Best=Range*Range;
    FVector Nearest=FVector::ZeroVector;
    for (int32 I=1;I<ChannelPath.Num();++I)
    {
        const FVector A=ChannelPath[I-1], D=ChannelPath[I]-A;
        const double U=FMath::Clamp(((Local.X-A.X)*D.X+(Local.Y-A.Y)*D.Y)
                                     /FMath::Max(1.,D.SizeSquared2D()),0.,1.);
        const FVector Point=A+U*D;
        const double R2=FVector::DistSquared2D(Point,Local);
        if (R2<Best) { Best=R2; Nearest=Point; Reach=I; }
    }
    if (Reach==INDEX_NONE) return false;

    // Probe both sides of the thread so a rock on the centreline does not
    // silence the diverted water. Speed and depth are in cm/s and cm.
    const FVector Along=(ChannelPath[Reach]-ChannelPath[Reach-1]).GetSafeNormal2D();
    const FVector Across(-Along.Y,Along.X,0.);
    double Near=Range*Range, Strongest=-1.;
    auto Probe=[&](const FVector& Q)
    {
        FVector At=Pose.TransformPosition(Q);
        // The water query can only replace Z. Skip it when no surface
        // height could bring this sample into range.
        if (FVector::DistSquared2D(Ear,At)>=Range*Range) return;
        const auto Sample=WaterAt(At,Time);
        if (!Sample.Valid || !Sample.IsCreek || Sample.MeanDepth<1.) return;
        At.Z=Sample.SurfaceZ;
        const double R2=FVector::DistSquared(Ear,At);
        if (R2>=Range*Range) return;
        const double V=Sample.ParticleVelocity.Size2D();
        const double Flow=Coast::Ramp(1.,44.,V);
        if (Flow<=0.) return;
        const double Radius=FMath::Sqrt(R2);
        // A reach is an extended source. Fade into the longer response
        // beyond the near bank without increasing the level at the ford.
        const double Blend=Carry ? Coast::Ramp(400.,1600.,Radius) : 0.;
        const double NearFalloff=1.-Coast::Ramp(110.,2200.,Radius);
        const double Fade=Carry ? FMath::Lerp(NearFalloff,1.-Coast::Ramp(110.,Range,Radius),Blend) : NearFalloff;
        const double Gain=Flow*Fade/(1.+Radius*(.0015-.0006*Blend));
        if (R2<Near)
        {
            Near=R2;
            Source=At;
            Current=float(Gain);
        }
        // A shallow rapid, vertical drop or fast jet carries further.
        const double Fr=V/FMath::Sqrt(981.*FMath::Max(4.,Sample.MeanDepth));
        const double Rough=Coast::Ramp(.24,.95,Fr+.20*Coast::Ramp(5.,50.,FMath::Abs(Sample.ParticleVelocity.Z)));
        const double Power=Gain*Rough;
        if (Power>Strongest)
        {
            Whitewater=At;
            Strongest=Power;
            Breakup=float(Power);
        }
    };
    Probe(Nearest);
    Probe(Nearest+Across*52.);
    Probe(Nearest-Across*52.);
    Probe(ChannelPath[FMath::Max(0,Reach-2)]);
    Probe(ChannelPath[FMath::Min(Reach+1,ChannelPath.Num()-1)]);
    return Strongest>=0.;
}

void AHorizonController::MixCreek(AIsland* Island,const FVector& Ear,double Time,float Dt)
{
    FVector Run=Ear, Rapid=Ear;
    float Flow=0.f, Rough=0.f;
    const bool Near=Island->Ambience>0.f && (Island->Runnel || Island->Riffle)
        && Island->ListenToCreek(Ear,Time,Run,Rapid,Flow,Rough);
    const bool Carry=CarryOverBank(*Island);
    const float Screen=Carry && Near ? BankScreen(*Island,Ear,Run) : 0.f;
    const float FoamScreen=Carry && Near && Rough>0.f && Island->Riffle ?
        (Run.Equals(Rapid,1.) ? Screen : BankScreen(*Island,Ear,Rapid)) : 0.f;
    auto Source=[&](TWeakObjectPtr<UAudioComponent>& Handle,USoundBase* Clip,FVector Where,
                    float& Level,float Target,float Pitch,float Cover)
    {
        if (!Clip || !Near) Target=0.f;
        Level+=(Target-Level)*(1.f-FMath::Exp(-Dt/(Target>Level?.18f:.45f)));
        UAudioComponent* Loop=Handle.Get();
        if (!Clip || Level<.002f || Island->Ambience<=0.f)
        {
            if (Loop) Loop->DestroyComponent();
            Handle.Reset();
            // Accumulate a quiet attack across mixer updates. Resetting
            // the first sub-threshold step made onset depend on tick rate.
            if (!Carry || !Clip || Target<=0.f || Island->Ambience<=0.f) Level=0.f;
            return;
        }
        const bool Starting=!Loop;
        if (Starting)
        {
            Loop=NewObject<UAudioComponent>(this);
            Loop->bAutoActivate=false;
            Loop->bAllowSpatialization=true;
            Loop->bStopWhenOwnerDestroyed=true;
            FSoundAttenuationSettings Pan;
            Pan.bAttenuate=false; // gain falloff is already evaluated at each wet point
            Pan.bSpatialize=true;
            Pan.NonSpatializedRadiusStart=260.f;
            Pan.NonSpatializedRadiusEnd=65.f;
            Loop->SetAttenuationOverrides(Pan);
            Loop->SetOverrideAttenuation(true);
            Loop->RegisterComponent();
            Loop->SetWorldLocation(Where);
            Handle=Loop;
        }
        if (Near) Loop->SetWorldLocation(FMath::Lerp(Loop->GetComponentLocation(),Where,1.-FMath::Exp(-Dt/.16f)));
        if (Loop->GetSound()!=Clip) Loop->SetSound(Clip);
        Loop->SetVolumeMultiplier(Island->Ambience*Level);
        Loop->SetPitchMultiplier(Pitch);
        const bool Playing=Loop->IsPlaying();
        if (Near) Verdant::CreekTone::Apply(*Loop,Playing,Carry,Cover,Dt);
        if (!Playing) Loop->Play();
    };
    Source(RunnelLoop,Island->Runnel,Run,RunnelLevel,
        (.76f*Flow-.18f*FMath::Min(Flow,Rough))*(1.f-.38f*Screen),.93f+.12f*Rough,Screen);
    Source(RiffleLoop,Island->Riffle,Rapid,RiffleLevel,
        1.05f*Rough*(1.f-.66f*FoamScreen),.91f+.14f*Rough,FoamScreen);
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("CoastAudio"));
    if (Audit && Time>=NextCreekReport)
    {
        NextCreekReport=Time+.25;
        if (Island->Recipe.BankEdition==1)
        {
            const FVector Position=Island->GetActorTransform().InverseTransformPosition(Ear);
            UE_LOG(LogTemp,Display,TEXT("CREEK_BANK id=%s t=%.3f carry=%d ear_cm=%.1f,%.1f,%.1f wet=%d barrier=%.4f foam=%.4f rapid_cm=%.1f run_hz=%.1f fast_hz=%.1f"),
                *Island->WorldId.ToString(EGuidFormats::Digits),Time,int(Carry),Position.X,Position.Y,Position.Z,
                int(Near),Screen,FoamScreen,FVector::Dist(Ear,Rapid),
                Verdant::CreekTone::Cutoff(RunnelLoop.Get()),Verdant::CreekTone::Cutoff(RiffleLoop.Get()));
        }
        UE_LOG(LogTemp,Display,TEXT("GENESIS_CREEK_AUDIO t=%.3f current=%.3f rough=%.3f run=%.3f fast=%.3f voices=%d/%d range=%.1f"),
               Time,Flow,Rough,RunnelLevel,RiffleLevel,RunnelLoop.IsValid() && RunnelLoop->IsPlaying(),
               RiffleLoop.IsValid() && RiffleLoop->IsPlaying(),FVector::Dist(Ear,Run));
    }
}

namespace
{
bool DistanceTreads()
{
#if UE_BUILD_SHIPPING
    return false;
#else
    static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("DistanceTreads"));
    return Legacy;
#endif
}
}

void AHorizonController::PlayPlant(AIsland& Island,const FVector& LocalM,const Coast::FootSurface& Site,
    const Coast::FootResponse& Response,double Film,double DepthCm,double VelocityCmS,
    double FallCmS,double Time,int32 Side,bool ContactSnap)
{
    if (DistanceTreads() || !IsLocalController() || !GetPawn() || Soundscape.Get()!=&Island || ReferenceIndex!=INDEX_NONE ||
        Island.Ambience<=0.f || !GetWorld()->AllowAudioPlayback()) return;
    LastPlantTime=Time;
    Stride=0.f;
    if (!Coast::NewTread(Time,LastTreadTime)) return;
    const auto Mix=Coast::TreadAt(Site,Response,Film,DepthCm,VelocityCmS,FallCmS,uint32(Footfall));
    if (Mix.Body+Mix.Water<=0.) return;
    auto* Dry=Island.Treads.IsEmpty() ? nullptr : Island.Treads[Footfall%Island.Treads.Num()].Get();
    auto* Wet=Island.Splash.Get();
    const double BodyGain=Dry ? (Wet ? Mix.Body : Mix.Body+.75*Mix.Water) : 0.;
    const double WaterGain=Wet ? Mix.Water : 0.;
    if (BodyGain<.025 && WaterGain<.025) return;
    if (BodyGain>=.025)
    {
        const float Gain=1.f-.26f*SoftTread+.09f*DryLeafTread;
        const float Pitch=1.f-.12f*SoftTread+.15f*DryLeafTread;
        UGameplayStatics::PlaySound2D(this,Dry,Island.Ambience*float(BodyGain)*Gain,
            float(Mix.BodyPitch)*Pitch,0.f,nullptr,this,false);
        if (Island.WoodlandSteps.Num()==4 && Island.Recipe.ForestVersion==2 &&
            !Verdant::Wildwood::ReviewLayer(TEXT("ForestSoleControl")) &&
            Island.IsWildwood() && DepthCm<=0. && Site.Grass+Site.Soil>=.12)
        {
            const auto* Trees=Island.ReadyCanopy();
            const auto* Land=Island.ReadyValley();
            const auto Mat=Trees && Land ? Trees->At(*Land,LocalM.X,LocalM.Y) : std::nullopt;
            if (Mat)
            {
                const double Moisture=FMath::Max(Film,double(Island.GroundWetness(Time)));
                const uint32 Variation=Coast::Scramble(uint32(Footfall)+Island.Digest);
                auto Detail=Verdant::Sound::Sole(Mat->Leaves,Mat->Needles,0.,
                    Mat->Moss,Moisture,FMath::Min(1.,Site.Grass+Site.Soil),DepthCm,
                    double(Variation & 65535u)/65536.,double(Variation>>16)/65536.);
                if (ContactSnap && Moisture<.22) Detail={3,.45f,.95f};
                if (Detail.Clip>=0)
                {
                    auto* Layer=Island.WoodlandSteps[Detail.Clip].Get();
                    if (Layer)
                    {
                        const float Level=Island.Ambience*float(BodyGain)*Detail.Gain;
                        UGameplayStatics::PlaySound2D(this,Layer,Level,Detail.Pitch,0.f,nullptr,this,false);
                        if (ContactSnap && Detail.Clip==3 && Verdant::Zephyr::Witness::Enabled(GetWorld()))
                            UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_SNAP_SOUND clip=%d gain=%.5f asset=%s"),Detail.Clip,Level,*Layer->GetPathName());
                        if (FParse::Param(FCommandLine::Get(),TEXT("CoastAudio")))
                            UE_LOG(LogTemp,Display,TEXT("WOODLAND_SOLE foot=%d clip=%d level=%.5f pitch=%.3f wet=%.3f leaves=%.3f needles=%.3f"),
                                Footfall,Detail.Clip,Level,Detail.Pitch,Moisture,Mat->Leaves,Mat->Needles);
                    }
                }
            }
        }
    }
    if (WaterGain>=.025)
        UGameplayStatics::PlaySound2D(this,Wet,Island.Ambience*float(WaterGain),float(Mix.WaterPitch),0.f,nullptr,this,false);
    LastTreadTime=Time;
    ++Footfall;
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("CoastAudio"));
    if (Audit)
    {
        const float Gust=Island.GustAt(GetPawn()->GetActorLocation(),Time,.25f);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_AUDIO foot=%d gust=%.3f wind=%.3f surf=%.3f loops=%d"),
               Footfall,Gust,WindLevel,SurfLevel,WindLoop.IsValid() && SurfLoop.IsValid()
               && WindLoop->IsPlaying() && SurfLoop->IsPlaying());
        UE_LOG(LogTemp,Display,TEXT("GENESIS_TREAD t=%.5f side=%d cm=%.2f film=%.3f body=%.3f spray=%.3f fall=%.1f"),
               Time,Side,DepthCm,Film,BodyGain,WaterGain,FallCmS);
    }
}

void AHorizonController::Listen(ACharacter* Walker, float Delta)
{
    AudioElapsed+=Delta;
    if (AudioElapsed<.05f) return;
    const float Dt=FMath::Min(AudioElapsed,.2f);
    AudioElapsed=0.f;
    if (!Soundscape.IsValid())
    {
        TActorIterator<AIsland> It(GetWorld());
        if (!It) return;
        Soundscape=*It;
    }
    AIsland* Island=Soundscape.Get();
    const bool Muted=!GetWorld()->AllowAudioPlayback() || Island->Ambience<=0.f;
    if (Muted!=bEnvironmentMuted)
    {
        bEnvironmentMuted=Muted;
        if (Muted) ReleaseEnvironmentAudio();
        if (FParse::Param(FCommandLine::Get(),TEXT("CoastAudio")))
            UE_LOG(LogTemp,Display,TEXT("GENESIS_AMBIENCE muted=%d"),Muted);
    }
    if (Muted) return;
    bool AtView=ReferenceIndex!=INDEX_NONE && PlayerCameraManager;
#if WITH_EDITOR
    // A Verdant camera can be detached without entering a reference pose.
    // Only use this listener for the transient surveyed camera.
    const auto* Observer=GetViewTarget();
    AtView=AtView || (PlayerCameraManager && Observer && Observer!=Walker && Observer->ActorHasTag(FName(TEXT("VerdantSurvey"))));
#endif
    const FVector P=AtView ? PlayerCameraManager->GetCameraLocation() : Walker->GetActorLocation();
    const FVector2D XY=FVector2D(P-Island->GetActorLocation())*.01;
    const auto* State=GetWorld()->GetGameState();
    const double Clock=State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    MixCreek(Island,PlayerCameraManager ? PlayerCameraManager->GetCameraLocation() : P,Clock,Dt);
    if (!Island->Ready || !Island->Boughs || !Island->Swash) return;
    const FVector2D Upwind=XY-Island->WindVelocity.GetSafeNormal()*20.;
    const float Height=Island->ElevationMetres(XY);
    const float Exposure=1.f-.78f*float(Coast::Ramp(1.,9.,Island->ElevationMetres(Upwind)-Height));
    const float Gust=Island->GustAt(P,Clock,.25f);
    const float Speed=FMath::Clamp(float(Island->WindAt(Clock).Size()/10.),0.f,1.f);
    const float Beach=1.f-float(Coast::Ramp(.5,9.,Height));
    // Follow the same soil and shelter field used for scattering. This
    // predicts a grove transition, not occlusion from individual branches.
    const Coast::Field Field{uint32(Island->Recipe.Seed),Island->Recipe.Radius,Island->Recipe.Relief};
    double Ground, East, North;
    Coast::Habitat Cover{};
    if (Island->Recipe.Version>=2 && Island->FloorAt(P,Ground) &&
        Island->FloorAt(P+FVector(160.,0.,0.),East) && Island->FloorAt(P+FVector(0.,160.,0.),North))
    {
        const double Slope=FMath::Max(FMath::Abs(East-Ground),FMath::Abs(North-Ground))/160.;
        Cover=Coast::HabitatAt(Field,XY.X,XY.Y,Ground*.01,Slope);
    }
    const auto Surface=Island->WaterAt(P,Clock);
    const float Fade=1.f-FMath::Exp(-Dt/.38f);
    Verdant::Sound::Mix Local{float(Cover.Woods)*FMath::Min(1.f,Island->TreeCover/.64f),
        float(Cover.Meadow)*FMath::Min(1.f,Island->GrassCover),0.f,0.f,0.f,0.f};
    float WindTransfer=1.f,SurfTransfer=1.f;
    bool RegionalMix=false,TimberMix=false;
    if (Island->Recipe.ForestVersion>=2 && Island->IsWildwood())
    {
        const auto* Trees=Island->ReadyCanopy();
        const auto* Valley=Island->ReadyValley();
        if (Trees && Valley)
        {
            const auto Site=Valley->At(XY.X,XY.Y);
            const auto Mat=Trees->At(*Valley,XY.X,XY.Y);
            if (Site && Mat && Site->ElevationM>0.)
            {
                const Verdant::Sound::Habitat Ear{Mat->Shade,Mat->Needles,Mat->Leaves,Mat->Moss,
                    FMath::Max(.55*Site->Moisture,double(Island->RainAt(P,Clock))),
                    Site->Exposure,Site->ElevationM,Local.Grass};
                const auto Region=Verdant::Ecoregions::Sample(*Valley,XY.X,XY.Y,*Site,Mat->Shade,Island->RegionalProfiles());
                Local=Region ? Verdant::Sound::Listen(Ear,*Region) : Verdant::Sound::Listen(Ear);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                static const bool Trial=Verdant::Wildwood::ReviewLayer(TEXT("V15Audio")) &&
                    Verdant::Wildwood::ReviewLayer(TEXT("WoodlandSample"));
                if (Trial && GetNetMode()==NM_Standalone && Island->Recipe.ForestVersion==2)
                {
                    const FVector2D Airflow=Island->WindAt(Clock);
                    static const bool Grouped=Verdant::Wildwood::ReviewLayer(TEXT("V15Stand"));
                    const auto AtEar=Verdant::Ecoregions::Present(*Valley,*Trees,XY.X,XY.Y,
                        {Airflow.X,Airflow.Y,Island->RainAt(P,Clock)},Island->RegionalProfiles(),{},Grouped);
                    if (AtEar)
                    {
                        RegionalMix=true;
                        WindTransfer=AtEar->Audio.GroundWind;
                        SurfTransfer=Surface.Valid && !Surface.IsCreek ? 1.f : AtEar->Audio.SurfAt(Beach);
                        // Smooth the standing voices. Keep the actual foot contact local.
                        Local.Wood=AtEar->Voices.Wood;
                        Local.Grass=AtEar->Voices.Grass;
                        Local.Broadleaf=AtEar->Voices.Broadleaf;
                        Local.Upland=AtEar->Voices.Upland;
                    }
                }
#endif
                if (!RegionalMix && Region && Island->Digest==Verdant::CoveSelection::Wildwood.Digest &&
                    Island->Recipe.ForestVersion==2 && GetNetMode()==NM_Standalone &&
                    !Verdant::Wildwood::ReviewLayer(TEXT("WoodlandSoundControl")))
                {
                    const auto Gain=Verdant::Sound::UnderTrees(Mat->Shade,*Region,Beach);
                    TimberMix=true;
                    WindTransfer=Gain.Wind;
                    if (!Surface.Valid || Surface.IsCreek) SurfTransfer=Gain.Surf;
                }
                if (Region && Island->Showers && Clock>=NextRainReport && FParse::Param(FCommandLine::Get(),TEXT("CoastAudio")))
                {
                    unsigned Lead=0;
                    for (unsigned I=1;I<Verdant::Ecoregions::FamilyCount;++I)
                        if (Region->Weights[I]>Region->Weights[Lead]) Lead=I;
                    UE_LOG(LogTemp,Display,TEXT("WOODLAND_REGION family=%u weight=%.3f shade=%.3f rustle=%.3f mud=%.3f crunch=%.3f"),
                        Lead,Region->Weights[Lead],Region->Canopy,Region->Rustle,Region->Mud,Region->Crunch);
                }
            }
        }
    }
    WoodTone+=Fade*(Local.Wood-WoodTone);
    GrassTone+=Fade*(Local.Grass-GrassTone);
    BroadleafTone+=Fade*(Local.Broadleaf-BroadleafTone);
    UplandTone+=Fade*(Local.Upland-UplandTone);
    if (!AtView)
    {
        SoftTread+=Fade*(Local.Cushion-SoftTread);
        DryLeafTread+=Fade*(Local.Crackle-DryLeafTread);
    }
    PoolTone+=Fade*((Surface.Valid ? 1.f : 0.f)-PoolTone);
    const float WindGain=(RegionalMix || TimberMix) ? WindTransfer : 1.f-.24f*WoodTone;
    const float Shelter=Exposure*WindGain;
    float WindTarget=Shelter*Speed*(.48f+.52f*Gust);
    // The existing listener cadence/smoothing owns the sound. The glider
    // readout already contains air-relative speed from the shared solved field;
    // no second atmosphere query or physical gust multiplier is introduced.
    if(!AtView)if(const auto* Glider=Walker->FindComponentByClass<UKestrelPractice>()){
        const auto Flight=Glider->FieldReadout();
        WindTarget=float(Atmosphere::FlightWindVoice(WindTarget,Flight.AirspeedMs,Flight.Mode==Kestrel::ReadoutMode::Flying));
    }
    WindLevel=FMath::Lerp(WindLevel,WindTarget,1.f-FMath::Exp(-Dt/.35f));
    // Use the actual rising swash close to shore. Let the wash outlast
    // a retreating wave without playing the same pulse on dry inland banks.
    const float Strike=Surface.Valid && !Surface.IsCreek && Surface.HasSwell ?
        float(Coast::Ramp(4.,52.,Surface.ParticleVelocity.Z)*(1.-Coast::Ramp(65.,310.,Surface.MeanDepth))) : 0.f;
    BreakerLevel+=(Strike-BreakerLevel)*(1.f-FMath::Exp(-Dt/(Strike>BreakerLevel?.09f:.66f)));
    const float SurfGain=FMath::Clamp(.72f+.28f*Island->SwellAt(Clock),.7f,1.2f);
    const float ProfileGain=Island->HasFace() ? Island->ClimateAt(Clock).Surf : 1.f;
    const float TargetSurf=FMath::Min(1.f,(.05f+.84f*Beach)*(.8f+.2f*Speed)*SurfGain*ProfileGain);
    SurfLevel=FMath::Lerp(SurfLevel,SurfTransfer*TargetSurf,1.f-FMath::Exp(-Dt/.75f));
    auto Mix = [this,Island](TWeakObjectPtr<UAudioComponent>& Loop, USoundBase* Sound, float Volume)
    {
        const float Gain=Island->Ambience*Volume;
        if (!Loop.IsValid())
        {
            if (Gain<.001f) return;
            Loop=UGameplayStatics::SpawnSound2D(this,Sound,Gain);
        }
        else Loop->SetVolumeMultiplier(Gain);
    };
    Mix(WindLoop,Island->Boughs,WindLevel);
    Mix(SurfLoop,Island->Swash,FMath::Min(1.15f,SurfLevel*(1.f+.32f*BreakerLevel)));
    auto Tone=[](TWeakObjectPtr<UAudioComponent>& Handle,float Cutoff,float Pitch)
    {
        if (auto* Voice=Handle.Get())
        {
            Voice->SetLowPassFilterEnabled(true);
            Voice->SetLowPassFilterFrequency(Cutoff);
            Voice->SetPitchMultiplier(Pitch);
        }
    };
    // Broad leaves have a brighter rustle than needles. Wind is more exposed
    // on high rock. Retain nearby surf and both directional creek voices.
    Tone(WindLoop,7800.f-4550.f*WoodTone+3200.f*GrassTone+2400.f*BroadleafTone+950.f*UplandTone,
        .99f-.15f*WoodTone+.095f*GrassTone+.105f*BroadleafTone+.07f*UplandTone);
    Tone(SurfLoop,2600.f+Beach*(5300.f+4450.f*BreakerLevel)-780.f*(1.f-Beach)*WoodTone*
        float(Island->Recipe.ForestVersion>=2),1.f);
    if (Island->Showers)
    {
        // Follow the local shower cell, including at a fixed coast camera.
        // Keep sheltered gusts quieter and let the last drops decay.
        const float Rain=Island->RainAt(P,Clock);
        const float Target=Rain*(.58f+.14f*Exposure+.12f*Gust+.08f*Beach)*(1.f-.24f*WoodTone+.12f*PoolTone);
        RainLevel=FMath::Lerp(RainLevel,Target,1.f-FMath::Exp(-Dt/(Target>RainLevel?.28f:.62f)));
        if (RainLevel>.002f)
        {
            Mix(RainLoop,Island->Showers,RainLevel);
            Tone(RainLoop,7900.f-4200.f*WoodTone+4900.f*PoolTone,1.f+.105f*PoolTone-.07f*WoodTone);
        }
        else if (RainLoop.IsValid())
        {
            RainLoop->Stop();
            RainLoop.Reset();
        }
        if (Clock>=NextRainReport && FParse::Param(FCommandLine::Get(),TEXT("CoastAudio")))
        {
            NextRainReport=Clock+.5;
            if (Island->Recipe.ForestVersion>=2)
            {
                const FVector EarPoint=Island->GetActorTransform().InverseTransformPosition(P);
                UE_LOG(LogTemp,Display,TEXT("V15_MIX t=%.3f xy=%.2f,%.2f trial=%d grouped=%d windMul=%.4f surfMul=%.4f windGain=%.4f surfGain=%.4f windPlaying=%d surfPlaying=%d timber=%d"),
                    Clock,XY.X,XY.Y,int(RegionalMix),int(RegionalMix && Verdant::Wildwood::ReviewLayer(TEXT("V15Stand"))),WindGain,SurfTransfer,
                    Island->Ambience*WindLevel,Island->Ambience*FMath::Min(1.15f,SurfLevel*(1.f+.32f*BreakerLevel)),
                    int(WindLoop.IsValid() && WindLoop->IsPlaying()),int(SurfLoop.IsValid() && SurfLoop->IsPlaying()),int(TimberMix));
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_LISTENER view=%d xyz=%.2f,%.2f,%.2f"),int(AtView),EarPoint.X,EarPoint.Y,EarPoint.Z);
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_SOUND wood=%.3f grass=%.3f broadleaf=%.3f exposed=%.3f cushion=%.3f crackle=%.3f"),
                    WoodTone,GrassTone,BroadleafTone,UplandTone,SoftTread,DryLeafTread);
            }
            UE_LOG(LogTemp,Display,TEXT("GENESIS_RAIN_AUDIO rain=%.3f gain=%.3f playing=%d view=%d"),
                Rain,Island->Ambience*RainLevel,RainLoop.IsValid() && RainLoop->IsPlaying(),AtView);
        }
    }
    const float Move=float(Walker->GetVelocity().Size2D());
    if (AtView || !Walker->GetCharacterMovement()->IsMovingOnGround() || Move<40.f)
    {
        Stride=0.f;
        return;
    }
    // Retain a distance fallback for missing poses, long camera cuts and
    // unsupported presentation rigs. Don't play both clocks on a stride.
    if (!DistanceTreads() && LastPlantTime>=0. && Clock>=LastPlantTime && Clock-LastPlantTime<.45)
    {
        Stride=0.f;
        return;
    }
    Stride+=Move*Dt;
    const float Step=FMath::Clamp(94.f+.115f*Move,100.f,190.f);
    if (Stride<Step || Island->Treads.IsEmpty()) return;
    Stride=FMath::Fmod(Stride,Step);
    if (!DistanceTreads()) LastTreadTime=Clock;
    const int32 Index=Footfall++%Island->Treads.Num();
    const bool Wet=Island->Splash && Surface.Valid;
    if (USoundBase* Sound=Wet ? Island->Splash.Get() : Island->Treads[Index].Get())
        UGameplayStatics::PlaySound2D(this,Sound,Island->Ambience*(.45f+Move*.00042f),
            (1.02f-.16f*Beach)*(Index%2?.975f:1.025f),0.f,nullptr,this,false);
    if (FParse::Param(FCommandLine::Get(),TEXT("CoastAudio")))
        UE_LOG(LogTemp,Display,TEXT("GENESIS_AUDIO foot=%d gust=%.3f wind=%.3f surf=%.3f loops=%d"),
               Footfall,Gust,WindLevel,SurfLevel,WindLoop.IsValid() && SurfLoop.IsValid()
               && WindLoop->IsPlaying() && SurfLoop->IsPlaying());
}
