#include "Spindrift.h"
#include "Horizon.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "CoastRain.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProfilingDebugging/CsvProfiler.h"

void USpindrift::Rainfall(const FVector& Eye,const FVector& Forward,const FVector& Wind,
                          float Density,float Gust,float Illumination,float Delta,double Now)
{
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("RainRoute")) ||
                            FParse::Param(FCommandLine::Get(),TEXT("RainAudit"));
    auto Report=[this]()
    {
        const auto& S=RainStats;
        UE_LOG(LogTemp,Display,TEXT("GENESIS_RAIN_COST view=%s frames=%d peak_quads=%d capacity=%d mean_ms=%.4f peak_ms=%.4f submit_mean_ms=%.4f submit_peak_ms=%.4f ground=%d character=%d"),
               *GetWorld()->GetName(),S.Samples,S.PeakQuads,RainVertices.Num()/4,
               S.TotalMs/S.Samples,S.PeakMs,S.SubmitMs/S.Samples,S.PeakSubmitMs,S.SoilHits,S.PlayerHits);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_RAIN_WATER mode=%d frames=%d probes=%d creek=%d ocean=%d peak_beads=%d"),
               int32(GetWorld()->GetNetMode()),S.Samples,S.WetQueries,S.RiverHits,S.SeaHits,S.PeakBeads);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_RAIN_SLOTS mode=%d frames=%d tickets=%d blocked=%d recoverable=%d"),
               int32(GetWorld()->GetNetMode()),S.Samples,S.WaterRequests,S.BlockedRequests,S.RecoverableRequests);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_RAIN_BOUND mode=%d frames=%d rejected=%d saved=%d"),
               int32(GetWorld()->GetNetMode()),S.Samples,S.RejectedBeforeProbe,S.SavedProbes);
    };
    if (Density<.002f)
    {
        if (Raining) SetMeshSectionVisible(1,false);
        if (Audit && Raining && RainStats.Samples) Report();
        Raining=false;
        Splashes.Reset();
        WaterBeads.Reset();
        WaterCredit=0.f;
        return;
    }
    const double Start=Audit ? FPlatformTime::Seconds() : 0.;
    const int32 PreviousVertices=RainVertices.Num();

    // A second, bounded section uses the same translucent material as spray.
    // Keep a separate stream so a squall never changes crest emitter timing.
    constexpr int32 Streaks=7200, Beads=Coast::RainBeadCapacity, Capacity=Streaks+Beads;
    constexpr double Radius=1080., ImpactRadius=820., ForwardBias=200.;
    static_assert(ImpactRadius+ForwardBias<Radius);
    if (Rain.IsEmpty())
    {
        FRandomStream Seed(18859);
        Rain.Reserve(Streaks);
        Splashes.Reserve(Beads);
        for (int32 I=0;I<Streaks;++I)
        {
            const float Size=Seed.FRand();
            const FVector Offset{Seed.FRandRange(-1.f,1.f),Seed.FRandRange(-1.f,1.f),Seed.FRandRange(-1.f,1.f)};
            Rain.Add({Eye+Offset*Radius,500.f+Size*410.f,float(Seed.FRandRange(.42f,.85f)),
                      .44f+.68f*Size,float(Seed.FRandRange(.29f,.72f))});
        }
        // Simulate the entire cube, submit only the smaller forward volume.
        int32 InitialQuads=2048;
#if WITH_EDITOR
        // Exercise growth on a normal route without changing the drop field.
        if (Audit && FParse::Param(FCommandLine::Get(),TEXT("RainSmallMesh"))) InitialQuads=64;
#endif
        RainVertices.SetNumUninitialized(InitialQuads*4);
        RainColors.SetNumUninitialized(InitialQuads*4);
        SetMaterial(1,GetMaterial(0));
    }
    const FVector Drift=Wind*(55.+45.*Gust);
    const FTransform& Local=GetComponentTransform();
    // Move only the wrap boundaries and distant fade. Interior trajectories
    // remain in world space through camera turns, including all soil impacts.
    const FVector WrapCenter=Eye+Forward*ForwardBias;
    const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
    const double HalfFov=Camera ? Camera->GetFOVAngle()*.5 : 45.;
    const double ShoulderScale=Coast::ShoulderScale(HalfFov);
    const double StreakScale=Coast::StreakBudget(ShoulderScale);
    // Allow for the diagonal and a streak crossing a viewport edge. Fade in
    // the overscan region so lens transitions never switch whole bands on.
    const double FullAngle=FMath::Clamp(HalfFov+11.,43.,75.);
    const double FullCos2=FMath::Square(FMath::Cos(FMath::DegreesToRadians(FullAngle)));
    const double OuterCos2=FMath::Square(FMath::Cos(FMath::DegreesToRadians(FullAngle+7.)));
    int32 Written=0;
    auto Quad=[&](FVector Center,FVector X,FVector Y,float Alpha,float Light)
    {
        const FColor Tint=FLinearColor(.74f*Light,.86f*Light,Light,Alpha).ToFColor(false);
        if (Written==RainVertices.Num())
        {
            const int32 Next=FMath::Min(Capacity*4,FMath::Max(8192,Written*2));
            RainVertices.SetNumUninitialized(Next);
            RainColors.SetNumUninitialized(Next);
        }
        for (int J=0;J<4;++J)
        {
            RainVertices[Written]=Center+(J&1 ? X:-X)+(J&2 ? Y:-Y);
            RainColors[Written++]=Tint;
        }
    };
    auto Rand=[&](float A,float B){return float(ImpactStream.FRandRange(A,B));};
    auto Strike=[&](FVector P,bool Body)
    {
        const int32 Count=Body ? 4 : 3;
        if (Splashes.Num()+Count>Beads) return;
        if (Audit) { if (Body) ++RainStats.PlayerHits; else ++RainStats.SoilHits; }
        for (int32 J=0;J<Count;++J)
        {
            const double Angle=Rand(0.f,6.2832f);
            const FVector V=Drift*Rand(.035f,.12f)+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)*Rand(23.f,94.f)
                           +FVector::UpVector*Rand(53.f,128.f);
            Splashes.Add({P,V,0.f,Rand(.09f,.21f),Rand(.71f,1.64f),Body});
        }
    };
    // Sample the exposed animated skeleton separately. The small area of a
    // shoulder rarely intersects the much coarser visible streak population.
    NextShoulder-=Delta*Density;
    if (NextShoulder<=0.f)
    {
        NextShoulder=Rand(.024f,.084f);
        if (ACharacter* Walker=UGameplayStatics::GetPlayerCharacter(this,0))
        {
            USkeletalMeshComponent* Mesh=Walker->GetMesh();
            const FVector ToWalker=Walker->GetActorLocation()-Eye;
            if (Mesh && (ToWalker|Forward)>75. && ToWalker.SizeSquared()<900.*900.)
            {
                static const FName Bones[]={TEXT("head"),TEXT("upperarm_l"),TEXT("upperarm_r")};
                const int32 Index=ImpactStream.RandRange(0,2);
                if (Mesh->DoesSocketExist(Bones[Index]))
                {
                    const FVector Skin=Mesh->GetSocketLocation(Bones[Index])+FVector(Rand(-6,6),Rand(-6,6),Index ? 9. : 17.);
                    Strike(Skin,true);
                }
            }
        }
    }
    const AIsland* Coast=CastChecked<AIsland>(GetOwner());
    const double Base=Coast->GetActorLocation().Z;
    for (auto& Drop : Rain)
    {
        const FVector V=Drift*Drop.Carry-FVector::UpVector*Drop.Terminal;
        auto& P=Drop.Location;
        P+=V*Delta;
        P.X=Coast::NearEye(P.X,WrapCenter.X,Radius);
        P.Y=Coast::NearEye(P.Y,WrapCenter.Y,Radius);
        P.Z=Coast::NearEye(P.Z,WrapCenter.Z,Radius);
        const FVector Offset=P-Eye;
        const double Along=Offset|Forward;
        if (Along<65.) continue;
        const double R2=Offset.SizeSquared();
        const bool InCone=Along*Along>OuterCos2*R2;
        // Keep the original impact sample set and random stream, even if a
        // splash originates just outside the frame and drifts into view.
        if (!InCone && R2>=ImpactRadius*ImpactRadius) continue;
        const double Distance2=(P-WrapCenter).SizeSquared();
        if (Distance2>=Radius*Radius) continue;
        double Z;
        if (Coast->FloorAt(P,Z) && P.Z<=Base+Z)
        {
            // A single crossing of the real supporting terrain triangle.
            // Suppress streaks that wrapped underneath the visible surface.
            if (Z>0. && R2<ImpactRadius*ImpactRadius && P.Z-V.Z*Delta>Base+Z && Rand(0,1)<Density)
            {
                // Only query drops chosen for an actual hit, not the entire rain sheet.
                const auto Contact=Coast->WaterAt(P,Now);
                Strike(FVector(P.X,P.Y,(Contact.Valid ? Contact.SurfaceZ : Base+Z)+1.5),false);
            }
            continue;
        }
        if (!InCone) continue;
        const float ViewFade=Along*Along>=FullCos2*R2 ? 1.f :
            float(FMath::SmoothStep(OuterCos2,FullCos2,Along*Along/R2));
        const float Fade=ViewFade*FMath::SmoothStep(65.f,235.f,float(Along))*
                         (1.f-FMath::SmoothStep(.54f,1.f,float(Distance2/(Radius*Radius))));
        // Close streaks cover more pixels. Soften them while retaining
        // thinner, more distant streaks against both slopes and ocean.
        const float Alpha=Drop.Opacity*Density*Fade*(.38f+.55f*FMath::SmoothStep(250.f,850.f,float(Along)));
        if (Alpha<.004f) continue;
        // A short shutter interval gives foreshortening looking along the fall.
        const FVector Travel=V-Forward*(Forward|V);
        const auto Lens=Coast::ProjectStreak(Drop.Size,Along*StreakScale);
        const FVector X=Local.InverseTransformVector(Travel*(.011*Lens.Scale));
        const FVector Y=Local.InverseTransformVector((Forward ^ Travel).GetSafeNormal()*(Drop.Size*Lens.Scale));
        const FVector Center=Local.InverseTransformPosition(P);
        Quad(Center,X,Y,Alpha*float(Lens.Opacity),Illumination);
    }
    for (int32 I=Splashes.Num()-1;I>=0;--I)
    {
        auto& B=Splashes[I];
        if (B.Age>=B.Life) { Splashes.RemoveAtSwap(I,1,EAllowShrinking::No); continue; }
        const FVector P=B.P+B.V*B.Age-FVector::UpVector*(490.*B.Age*B.Age);
        const FVector V=B.V-FVector::UpVector*(980.*B.Age);
        const double Along=(P-Eye)|Forward;
        if (Along>46.)
        {
            const auto Shape=Coast::ProjectSplash(B.bBody,Along,ShoulderScale,B.Size,V.Size());
            const FVector Axis=(Forward ^ V).GetSafeNormal();
            const FVector Span=(Axis ^ Forward)*Shape.Length;
            Quad(Local.InverseTransformPosition(P),Local.InverseTransformVector(Span),
                 Local.InverseTransformVector(Axis*Shape.Width),
                 .92f*(1.f-B.Age/B.Life)*FMath::Sqrt(Density)*float(Shape.Opacity),.75f*Illumination);
        }
        B.Age+=Delta;
    }
    // Sample the water directly. A wet bed crossing can lie metres below
    // the visible wave or entirely outside the simulated rain volume.
    // Independent of streaks, the two cosmetic beads follow local flow.
    const int32 Available=Coast::WaterSlots((RainVertices.Num()-Written)/4,Splashes.Num());
    const int32 Tickets=Coast::WaterTickets(WaterCredit,Density,Delta,Coast->RainImpactRate);
    const FVector RainAxis=Forward.GetSafeNormal2D();
    const FVector Across=FVector::UpVector ^ RainAxis;
    auto Range=[&](float Low,float High){return float(RainWaterStream.FRandRange(Low,High));};
    int32 Tried=0;
    for (; Tried<Tickets && WaterBeads.Num()+2<=Available; ++Tried)
    {
        const float Angle=Range(-1.f,1.f)*(1.1f+2.05f*FMath::SmoothStep(.52f,1.f,float(-Forward.Z)));
        const FVector Dir=RainAxis.IsNearlyZero() ? FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)
            : RainAxis*FMath::Cos(Angle)+Across*FMath::Sin(Angle);
        FVector Hit=Eye+Dir*Range(90.f,606.f);
        const FVector Plane=Hit-Eye;
        const bool Rejected=!Coast::MaySeeWater(Plane.X*Forward.X+Plane.Y*Forward.Y,Plane.SizeSquared2D(),
                                                Forward.Z,ImpactRadius,OuterCos2);
        if (Rejected)
        {
            if (Audit) ++RainStats.RejectedBeforeProbe;
#if WITH_EDITOR
            static const bool Verify=Audit && FParse::Param(FCommandLine::Get(),TEXT("VerifyWaterBounds"));
            if (!Verify)
#endif
            {
                if (Audit) ++RainStats.SavedProbes;
                continue;
            }
        }
        const auto Water=Coast->WaterAt(Hit,Now);
        if (Audit) ++RainStats.WetQueries;
        if (!Water.Valid || Eye.Z-Water.SurfaceZ<Coast::MinRainClearance) continue;
        Hit.Z=Water.SurfaceZ+Coast::BeadLift;
        const FVector Offset=Hit-Eye;
        const double Along=Offset|Forward;
        if (Along<Coast::MinWaterAlong || Offset.SizeSquared()>ImpactRadius*ImpactRadius ||
            Along*Along<OuterCos2*Offset.SizeSquared()) continue;
#if WITH_EDITOR
        ensureAlwaysMsgf(!Rejected,TEXT("Visible rain contact rejected by the water bound"));
#endif
        const FVector Carry=FVector(Water.ParticleVelocity.X,Water.ParticleVelocity.Y,0.)*.43+Drift*.035;
        const float Azimuth=Range(0.f,6.2832f);
        const FVector Spread(FMath::Cos(Azimuth),FMath::Sin(Azimuth),0.);
        // Stagger contacts within the step. Both fragments start from
        // the same point on the moving surface at the instant of impact.
        const float Age=Range(0.f,FMath::Min(.025f,Delta));
        Hit-=Water.ParticleVelocity*Age;
        for (int32 Side : {-1,1})
        {
            const float Lift=Range(45.f,89.f);
            const FVector V=Carry+Spread*(Side*Range(15.f,47.f))+FVector::UpVector*(Water.ParticleVelocity.Z+Lift);
            WaterBeads.Add({Hit,V,Age,Coast::WaterLifetime(Lift,Range(.067f,.135f)),Range(.49f,1.07f),false});
        }
        if (Audit)
        {
            if (Water.IsCreek) ++RainStats.RiverHits; else ++RainStats.SeaHits;
            RainStats.PeakBeads=FMath::Max(RainStats.PeakBeads,WaterBeads.Num());
        }
    }
    if (Audit)
    {
        RainStats.WaterRequests+=Tickets;
        const int32 Blocked=Tickets-Tried;
        RainStats.BlockedRequests+=Blocked;
        if (Blocked)
        {
            // Upper bound on probes if expired fragments were retired first.
            // A recovered probe can still miss the water.
            int32 Live=0;
            for (const auto& B: WaterBeads) Live+=int32(B.Age<B.Life);
            RainStats.RecoverableRequests+=FMath::Clamp((Available-Live)/2,0,Blocked);
        }
    }
    // Submit last and only use spare capacity. Never grow the mesh or
    // push a more important character or land splash out of its slot.
#if WITH_EDITOR
    static const bool HideWaterBeads=Audit && FParse::Param(FCommandLine::Get(),TEXT("HideWaterBeads"));
    static const bool ProjectBeads=Audit && FParse::Param(FCommandLine::Get(),TEXT("WaterBeadAudit"));
#endif
    for (int32 I=WaterBeads.Num()-1; I>=0; --I)
    {
        auto& B=WaterBeads[I];
        if (B.Age>=B.Life || I>=Available) { WaterBeads.RemoveAtSwap(I,1,EAllowShrinking::No); continue; }
        const FVector P=B.P+B.V*B.Age-FVector::UpVector*(490.*B.Age*B.Age);
        const FVector V=B.V-FVector::UpVector*(980.*B.Age);
        const double Along=(P-Eye)|Forward;
        if (Along>65.)
        {
#if WITH_EDITOR
            // In a fixed-camera comparison, look where a live bead actually
            // projected instead of attributing every bright pixel to rain.
            if (ProjectBeads && B.Age<.055f)
            {
                FVector2D Pixel;
                if (UGameplayStatics::ProjectWorldToScreen(UGameplayStatics::GetPlayerController(this,0),P,Pixel,true))
                    UE_LOG(LogTemp,Display,TEXT("GENESIS_BEAD t=%.4f x=%.1f y=%.1f age=%.4f hidden=%d"),
                        Now,Pixel.X,Pixel.Y,B.Age,int32(HideWaterBeads));
            }
            if (HideWaterBeads) { B.Age+=Delta; continue; }
#endif
            const auto Shape=Coast::ProjectSplash(true,Along,ShoulderScale,B.Size,V.Size());
            const FVector Axis=(Forward ^ V).GetSafeNormal();
            Quad(Local.InverseTransformPosition(P),Local.InverseTransformVector((Axis ^ Forward)*Shape.Length),
                 Local.InverseTransformVector(Axis*Shape.Width),
                 .81f*(1.f-B.Age/B.Life)*FMath::Sqrt(Density)*float(Shape.Opacity),Illumination);
        }
        B.Age+=Delta;
    }
    const FVector Anchor=Local.InverseTransformPosition(Eye);
    for (int32 I=Written; I<RainVertices.Num(); ++I)
    {
        RainVertices[I]=Anchor;
        RainColors[I]=FColor::Transparent;
    }
    const double Submit=Audit ? FPlatformTime::Seconds() : 0.;
    const bool Rebuild=PreviousVertices!=RainVertices.Num();
    if (Rebuild)
    {
        // UE requires an unchanged vertex count for UpdateMeshSection.
        TArray<int32> Indices;
        TArray<FVector2D> UV;
        Indices.Reserve(RainVertices.Num()/4*6);
        UV.Reserve(RainVertices.Num());
        for (int32 B=0; B<RainVertices.Num(); B+=4)
        {
            Indices.Append({B,B+2,B+1,B+1,B+2,B+3});
            UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(0,1),FVector2D(1,1)});
        }
        CreateMeshSection(1,RainVertices,Indices,{},UV,RainColors,{},false);
    }
    else
    {
        UpdateMeshSection(1,RainVertices,{}, {},RainColors,{});
        if (!Raining) SetMeshSectionVisible(1,true);
    }
    Raining=true;
    if (Audit)
    {
        // Game-thread time, including section creation but excluding logging.
        const double End=FPlatformTime::Seconds();
        const double TotalMs=(End-Start)*1000., SubmitMs=(End-Submit)*1000.;
        auto& S=RainStats;
        ++S.Samples;
        S.PeakQuads=FMath::Max(S.PeakQuads,Written/4);
        S.TotalMs+=TotalMs;
        S.SubmitMs+=SubmitMs;
        S.PeakMs=FMath::Max(S.PeakMs,TotalMs);
        S.PeakSubmitMs=FMath::Max(S.PeakSubmitMs,SubmitMs);
        // Both PIE worlds contribute to one engine frame. Accumulate their
        // work directly in the capture alongside GameThreadTime.
        CSV_CUSTOM_STAT_GLOBAL(GenesisRainPrepareMs,float(TotalMs-SubmitMs),ECsvCustomStatOp::Accumulate);
        CSV_CUSTOM_STAT_GLOBAL(GenesisRainSubmitMs,float(SubmitMs),ECsvCustomStatOp::Accumulate);
        CSV_CUSTOM_STAT_GLOBAL(GenesisRainRebuilds,int32(Rebuild),ECsvCustomStatOp::Accumulate);
        // The paired views share a map name. Mark the first allocation, any
        // growth and slow updates with the specific world role and frame.
        if (Rebuild || TotalMs>=4.)
        {
            UE_LOG(LogTemp,Display,TEXT("GENESIS_RAIN_FRAME frame=%llu mode=%d sample=%d quads=%d old_capacity=%d capacity=%d prepare_ms=%.4f submit_ms=%.4f total_ms=%.4f"),
                static_cast<unsigned long long>(GFrameCounter),int32(GetWorld()->GetNetMode()),S.Samples,
                Written/4,PreviousVertices/4,RainVertices.Num()/4,TotalMs-SubmitMs,SubmitMs,TotalMs);
        }
        if (Rebuild || S.Samples%120==0) Report();
    }
}
