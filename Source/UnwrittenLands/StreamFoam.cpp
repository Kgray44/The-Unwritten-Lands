#include "Spindrift.h"
#include "Horizon.h"
#include "CoastFleck.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Verdant/WoodlandDisplay.h"
#endif
#include "CoastRill.h"
#include "Materials/MaterialInterface.h"
#include "ProfilingDebugging/CsvProfiler.h"

void USpindrift::CarryFoam(AIsland& Island,const FVector& Eye,const FVector& Forward,
                           float Delta,double Now,float Light)
{
    const float Density=FMath::Clamp(Island.StreamFoam,0.f,1.f);
    const float BootOpacity=FMath::Clamp(Island.BootTrailOpacity,0.f,1.f);
    const auto& Path=Island.ChannelPath;
    const auto& Pose=Island.GetActorTransform();
    const bool Enabled=Density>0.f && Path.Num()>1 && Island.StreamWater;
    if (!Enabled || Delta>.2f)
    {
        Flecks.Reset();
        Sources.Reset();
        SourceAge=1.f;
        SpawnCredit=0.f;
    }
    // Refresh even on a still camera. Keep incoming reaches just beyond
    // the frustum populated so turning does not reset existing paths.
    SourceAge+=Delta;
    if (Enabled && SourceAge>=.25f)
    {
        Sources.Reset();
        SourceAge=0.f;
        const FVector LocalEye=Pose.InverseTransformPosition(Eye);
        if (Island.CreekBounds.ComputeSquaredDistanceToPoint(FVector2D(LocalEye))<1400.*1400.)
            for (int32 I=1;I<Path.Num();++I)
                if (FVector::DistSquared(Path[I],LocalEye)<1400.*1400.) Sources.Add(I);
    }
    if (!Enabled || (Flecks.IsEmpty() && Sources.IsEmpty()))
    {
        if (FoamVisible) SetMeshSectionVisible(2,false);
        FoamVisible=false;
        return;
    }
    TRACE_CPUPROFILER_EVENT_SCOPE(WindwardStreamFoam);
    CSV_SCOPED_TIMING_STAT_GLOBAL(StreamFoamTotal);
    // All probes here share this island and timestamp. Discard before the
    // next tick so an interrupted rain transition takes effect immediately.
    const float Wet=Island.GroundWetness(Now);
    AIsland::FCreekFace* Batch=nullptr;
#if !UE_BUILD_SHIPPING
    static const bool TraceTail=!FParse::Param(FCommandLine::Get(),TEXT("StraightFoam"));
    static const bool BreakFoam=!FParse::Param(FCommandLine::Get(),TEXT("QuietRiffles"));
#else
    constexpr bool TraceTail=true;
    constexpr bool BreakFoam=true;
#endif
#if WITH_EDITOR
    static const bool RibbonAudit=FParse::Param(FCommandLine::Get(),TEXT("RibbonAudit"));
    int32 Drawn=0,Trimmed=0,LegPieces=0;
    double PeakTurn=0.;
    AIsland::FCreekFace Cached;
    static const bool Cache=FParse::Param(FCommandLine::Get(),TEXT("FleckFaceCache"));
    if (Cache) Batch=&Cached;
    static const bool Detail=FParse::Param(FCommandLine::Get(),TEXT("FleckSteps"));
    static const bool BendAudit=Detail && FParse::Param(FCommandLine::Get(),TEXT("FleckTurn"));
    static const bool Slim=FParse::Param(FCommandLine::Get(),TEXT("FleckSlim"));
    FVector Raw;
    static const bool Verify=FParse::Param(FCommandLine::Get(),TEXT("CheckFleckWater"));
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("StreamFoamAudit"));
    static const bool Profile=FParse::Param(FCommandLine::Get(),TEXT("FleckCost"));
    static const bool HideLegs=FParse::Param(FCommandLine::Get(),TEXT("HideLegFoam"));
    static const bool OriginalRim=FParse::Param(FCommandLine::Get(),TEXT("FleckOriginalRim"));
    int32 RimSamples=0;
    double PeakNormal=0.,PeakResidual=0.;
    Coast::RillTriangle Previous{};
    int32 Probes=0,Repeats=0;
#endif
    auto Sample=[&](FVector& P,FVector& V,FVector& N)
    {
        const FVector Point=Pose.InverseTransformPosition(P);
        double Bed=0.;
        FCoastalWater Water;
        // Project once, after leg deflection, so the blended rim keeps its intended weight.
        constexpr auto RawGrid=AIsland::ECreekCurrent::InterpolatedGrid;
        [[maybe_unused]] const bool Carved=Island.BedAt(Point,Bed,Now,&Water,nullptr,&Wet,Batch,RawGrid);
#if WITH_EDITOR
        if (Profile)
        {
            const auto Face=Coast::RillFace(Point.X/Island.CreekPitch,Point.Y/Island.CreekPitch);
            Repeats+=Face.X==Previous.X && Face.Y==Previous.Y && Face.Step==Previous.Step;
            Previous=Face;
        }
        if (Profile || Verify) ++Probes;
        if (Verify)
        {
            FCoastalWater Reference;
            double Floor=0.;
            const bool Found=Island.BedAt(Point,Floor,Now,&Reference,nullptr,nullptr,nullptr,RawGrid);
            ensureAlwaysMsgf(Found==Carved && (!Found || Floor==Bed) &&
                Reference.Valid==Water.Valid && Reference.MeanDepth==Water.MeanDepth &&
                Reference.SurfaceZ==Water.SurfaceZ && Reference.Normal==Water.Normal &&
                Reference.ParticleVelocity==Water.ParticleVelocity,TEXT("Fleck water mismatch at %.5f"),Now);
        }
#endif
        if (!Water.Valid || Water.MeanDepth<2.) return false;
        P.Z=Water.SurfaceZ;
        const FVector Local=Pose.InverseTransformPosition(P)*.01;
        V=Water.ParticleVelocity;
#if WITH_EDITOR
        if (Detail) Raw=V;
#endif
        N=Water.Normal;
        const auto& Legs=Island.CreekLegs;
        for (int I=0;I<Legs.Count;++I)
        {
            const auto& Q=Legs.Points[I];
            const auto& D=Legs.Directions[I];
            if (!Coast::SkirtLeg(P.X-100.*Q.R,P.Y-100.*Q.G,100.*Q.B,
                                 100.*D.R,100.*D.G,D.B,V.X,V.Y)) return false;
        }
        // Apply the stone boundary after the leg wake so a nearby foot
        // cannot push foam into an exposed rock. Preserve along-rim motion.
        for (const auto& Rock:Island.FlowRocks)
        {
            const bool Outside=Rock.Waterline(Local.X,Local.Y,Local.Z,Island.CreekPitch*.01,
                [&](double X,double Y,double Weight)
                {
                    const FVector Out=Pose.TransformVectorNoScale(FVector(X,Y,0.));
                    const double Across=V.X*Out.X+V.Y*Out.Y;
#if WITH_EDITOR
                    if (Verify)
                    {
                        ++RimSamples;
                        PeakNormal=FMath::Max(PeakNormal,FMath::Abs(Across)*Weight);
                    }
                    if (OriginalRim) return;
#endif
                    V.X-=Weight*Across*Out.X;
                    V.Y-=Weight*Across*Out.Y;
#if WITH_EDITOR
                    if (Verify)
                        PeakResidual=FMath::Max(PeakResidual,FMath::Abs(V.X*Out.X+V.Y*Out.Y-Across*(1.-Weight)));
#endif
                });
            if (!Outside) return false;
        }
        return true;
    };
    // Split a slow frame at most four ways. Midpoint integration follows
    // turning jets. Retire at a dry sample instead of projecting onto soil.
    const int Steps=FMath::Clamp(FMath::CeilToInt(Delta*20.f),1,4);
    const double Dt=double(Delta)/Steps;
    int ActiveLegs=0;
    {
        CSV_SCOPED_TIMING_STAT_GLOBAL(StreamFoamTransport);
        for (int I=Flecks.Num()-1;I>=0;--I)
        {
            FFleck& F=Flecks[I];
            F.Age+=Delta;
            bool Alive=F.Age<F.Life && FVector::DistSquared(Eye,F.P)<1650.*1650.;
            for (int J=0;Alive && J<Steps;++J)
            {
                FVector Mid=F.P+F.Velocity*(.5*Dt),V,N;
                Alive=Sample(Mid,V,N);
                if (!Alive) break;
#if WITH_EDITOR
                if ((Detail && F.FromLeg && (F.Id&0x7FFFFFFFu)%16u==8u) ||
                    (BendAudit && F.Id==87 && F.Age>=3.95f && F.Age<=4.32f))
                    UE_LOG(LogTemp,Display,TEXT("GENESIS_FOAM_STEP id=%u t=%.6f dt=%.8f raw=%.5f,%.5f v=%.5f,%.5f"),
                        F.Id,Now-Delta+(J+1)*Dt,Dt,Raw.X,Raw.Y,V.X,V.Y);
#endif
                const FVector Start=F.P;
                F.P+=V*Dt;
                Alive=Sample(F.P,F.Velocity,F.Normal);
                if (Alive && BreakFoam && !F.FromLeg)
                    F.Riffle=Coast::RiffleFoam(F.Riffle,Mid.Z-F.P.Z,V.SizeSquared2D(),F.Velocity.SizeSquared2D(),Dt);
                if (Alive && TraceTail)
                    F.Ribbon.Carry(Start,F.P,F.Age-(Steps-J-1)*Dt,Dt,F.Size);
            }
            if (!Alive) Flecks.RemoveAtSwap(I,1,EAllowShrinking::No);
            else if (F.FromLeg) ++ActiveLegs;
        }
        if (!Sources.IsEmpty())
        {
            const int Limit=FMath::RoundToInt(FleckLimit*Density);
            SpawnCredit=FMath::Min(6.f,SpawnCredit+Delta*(Flecks.Num()-ActiveLegs<Limit/2 ? 82.f : 25.f));
            const int Reserved=Island.CreekLegs.Count>0 ? FMath::RoundToInt(8.f*Density) : 0;
            const int Ambient=FMath::Min(Limit,FleckLimit-Reserved);
            while (Flecks.Num()-ActiveLegs<Ambient && Flecks.Num()<FleckLimit && SpawnCredit>=1.f)
            {
                --SpawnCredit;
                const int I=Sources[FoamStream.RandRange(0,Sources.Num()-1)];
                const FVector Edge=Path[I]-Path[I-1];
                const FVector Side=FVector::UpVector^Edge.GetSafeNormal2D();
                FVector P=Pose.TransformPosition(Path[I-1]+Edge*FoamStream.FRand()+Side*FoamStream.FRandRange(-185.f,185.f));
                FVector V,N;
                if (!Sample(P,V,N) || V.SizeSquared2D()<36. || FVector::DistSquared(P,Eye)>1420.*1420.) continue;
                const float Size=FoamStream.FRandRange(1.25f,3.4f);
                Flecks.Add({P,V,N,0.f,float(FoamStream.FRandRange(4.2f,8.6f)),Size,
                            float(FoamStream.FRandRange(-1.f,1.f)),++NextFleck});
            }
        }
        // Seed at the accelerated shoulders of a submerged leg. Let them go
        // downstream independently of the walker from the very next update.
        // Never displace ambient trails or share emission randomness with them.
        const auto& Legs=Island.CreekLegs;
        if (Legs.Count>0 && Delta>0.f && Delta<=.2f)
        {
            int Attempts=0;
            for (int K=0;K<Legs.Count && Attempts<2 && ActiveLegs<10 && Flecks.Num()<FleckLimit;++K)
            {
                const int I=(FirstLeg+K)%Legs.Count;
                const auto& Q=Legs.Points[I];
                const auto& D=Legs.Directions[I];
                const FVector Foot(100.*Q.R,100.*Q.G,0.);
                if (FVector::DistSquared2D(Foot,Eye)>850.*850.) continue;
                const FVector Slip(D.R,D.G,0.);
                const double Rate=Coast::SheddingRate(Slip.Size2D(),D.B,Density);
                if (Rate<=0. || LegStream.FRand()>=1.-FMath::Exp(-Rate*Delta)) continue;
                ++Attempts;
                const FVector Axis=Slip.GetSafeNormal();
                const double Side=(LegStream.FRand()<.5 ? -1. : 1.)*LegStream.FRandRange(1.10f,1.33f);
                FVector P=Foot+(Axis*LegStream.FRandRange(-.35f,.42f)+(FVector::UpVector^Axis)*Side)*(100.*Q.B);
                FVector V,N;
                if (!Sample(P,V,N) || FVector::DistSquared(P,Eye)>900.*900.) continue;
                const uint32 Id=0x80000000u|(++NextLegFleck);
                Flecks.Add({P,V,N,0.f,float(LegStream.FRandRange(.53f,1.14f)),float(LegStream.FRandRange(.86f,2.05f)),
                            float(LegStream.FRandRange(-1.f,1.f)),Id,true});
                ++ActiveLegs;
#if WITH_EDITOR
                if (Audit) UE_LOG(LogTemp,Display,TEXT("GENESIS_LEG_FOAM id=%u t=%.4f leg=%d side=%.2f slip=%.3f"),
                    Id,Now,I,Side,Slip.Size2D());
#endif
            }
            FirstLeg=(FirstLeg+1)%Legs.Count;
        }
    }

#if WITH_EDITOR
    if (Profile)
    {
        CSV_CUSTOM_STAT_GLOBAL(StreamFoamProbes,Probes,ECsvCustomStatOp::Accumulate);
        CSV_CUSTOM_STAT_GLOBAL(StreamFoamRepeat,Repeats,ECsvCustomStatOp::Accumulate);
        CSV_CUSTOM_STAT_GLOBAL(StreamFoamHits,Cached.Hits,ECsvCustomStatOp::Accumulate);
        CSV_CUSTOM_STAT_GLOBAL(StreamFoamLegs,ActiveLegs,ECsvCustomStatOp::Accumulate);
    }
    if (Verify && Probes)
        UE_LOG(LogTemp,Display,TEXT("GENESIS_FOAM_BATCH t=%.5f wet=%.6f probes=%d"),Now,Wet,Probes);
    if (Verify && RimSamples)
        UE_LOG(LogTemp,Display,TEXT("GENESIS_FOAM_RIM t=%.5f count=%d normal_cm_s=%.6f error_cm_s=%.9f control=%d"),
            Now,RimSamples,PeakNormal,PeakResidual,int(OriginalRim));
#endif
    constexpr int Pieces=4;
#if WITH_EDITOR
    // Isolated creek comparison. Only bubbles emitted at boots participate.
    static const bool Separate=FParse::Param(FCommandLine::Get(),TEXT("SeparateBootFoam"));
    const bool CheckIntersections=Separate && ActiveLegs>1;
    struct FBubble
    {
        FVector Centre;
        double Radius;
        uint32 Track;
        int32 Vertex;
        float Alpha,Nearby;
    };
    TArray<FBubble,TInlineAllocator<10*Pieces>> Bubbles;
#endif
    const FTransform& Frame=GetComponentTransform();
    const bool First=FoamVertices.IsEmpty();
    int Count=0;
    for (const FFleck& F:Flecks)
    {
#if WITH_EDITOR
        if (F.FromLeg && HideLegs) continue;
#endif
        const FVector Offset=F.P-Eye;
        const double Depth=Offset|Forward;
        if (Depth<20.) continue;
        const float Fade=FMath::SmoothStep(0.f,F.FromLeg ? .085f : .52f,F.Age)*
            FMath::SmoothStep(0.f,F.FromLeg ? .38f : .88f,F.Life-F.Age)*
            float(FMath::SmoothStep(20.,95.,Depth)*(1.-FMath::SmoothStep(850.,1380.,Offset.Size())));
        if (Fade<=.01f) continue;
        if (FoamVertices.IsEmpty())
        {
            FoamVertices.SetNumUninitialized(FleckLimit*Pieces*4);
            FoamColors.SetNumUninitialized(FoamVertices.Num());
        }
        const FVector P=Frame.InverseTransformPosition(F.P+F.Normal*.42);
        const FVector Side=(F.Normal^F.Velocity).GetSafeNormal();
        const FVector X=Frame.InverseTransformVector((Side^F.Normal)*F.Size);
        const FVector Y=Frame.InverseTransformVector(Side*F.Size);
        const double Stretch=1.+FMath::Min(1.1,F.Velocity.Size2D()*.006);
        const float Tint=(.105f+.035f*F.Skew)*Light;
        const double Split=FMath::Sin(F.Skew*9.+F.Age*1.7);
        for (int J=0;J<Pieces;++J)
        {
            // A leading patch, broken thread and two escaping bubbles.
            const double Trail=J*(.52+.043*F.Age+.14*Split);
            const double Bend=J==2 ? -1. : .58;
            FVector Centre,Axis=X,Across=Y;
            double Visibility=1.;
            if (TraceTail && J)
            {
                // Each fragment follows the same wet route as the leading
                // patch. Shorten a stranded trail instead of painting dry land.
                const double Back=J*(.93+.12*Split)*F.Size*Stretch;
                FVector At,Direction;
                Visibility=F.Ribbon.Locate(F.P,F.Age,Back,At,Direction);
                if (Visibility<=.01)
                {
#if WITH_EDITOR
                    if (RibbonAudit) ++Trimmed;
#endif
                    continue;
                }
                const FVector Cross=(F.Normal^Direction).GetSafeNormal();
                if (Cross.IsNearlyZero())
                {
#if WITH_EDITOR
                    if (RibbonAudit) ++Trimmed;
#endif
                    continue;
                }
                Across=Frame.InverseTransformVector(Cross*F.Size);
                Axis=Frame.InverseTransformVector((Cross^F.Normal)*F.Size);
                Centre=Frame.InverseTransformPosition(At+F.Normal*.42)
                    +Across*(.34*Bend*(F.Skew+.41*Split));
#if WITH_EDITOR
                if (RibbonAudit)
                {
                    ++Drawn;
                    LegPieces+=int32(F.FromLeg);
                    PeakTurn=FMath::Max(PeakTurn,FMath::Abs((At-F.P)|Side));
                }
#endif
            }
            else Centre=P-X*(Trail*Stretch)+Y*(J*Bend*(F.Skew+.41*Split));
            const double R=1.-J*.16;
            FVector U=(Axis*Stretch+Across*(.46*Bend*Split))*R;
            FVector W=Across*(R*(.94+.23*F.Skew));
#if WITH_EDITOR
            if (Slim && F.FromLeg && J==0) W*=.85;
#endif
            W*=1.+F.Riffle*(J==0 ? .24 : .26);
            float Opacity=Fade*(.47f-.065f*J)*(J>=2 ? .75f : 1.f)*float(Visibility);
            Opacity*=1.f+.48f*F.Riffle;
            // The first trailing patch overlaps the leading bubble at shin
            // scale. Let water show through without shortening the wake.
            if (F.FromLeg && J==1) Opacity*=.65f;
            if (TraceTail && F.FromLeg && J>0) Opacity*=BootOpacity;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            static const bool Fragments=Verdant::Wildwood::ReviewLayer(TEXT("CreekFragments"));
            if (Fragments && TraceTail && Island.Recipe.BankEdition==1 && !F.FromLeg)
            {
                const auto Part=Coast::Fragment(J,F.Skew,Split,F.Riffle);
                U*=Part.Along;
                W*=Part.Across;
                Opacity*=float(Part.Density);
            }
#endif
            const FColor Color=FLinearColor(.82f*Tint,.95f*Tint,Tint,Opacity).ToFColor(false);
#if WITH_EDITOR
            if (CheckIntersections && F.FromLeg && Color.A)
            {
                // The soft perimeter of a stretched quad should not dim a
                // neighbouring trail. Compare the compact bright centres.
                const double Radius=.8*FMath::Min(U.Size(),W.Size());
                Bubbles.Add(FBubble{Centre,Radius,F.Id,Count,Color.A/255.f,0.f});
            }
#endif
            for (int K=0;K<4;++K)
            {
                FoamVertices[Count]=Centre+(K&1 ? U:-U)+(K&2 ? W:-W);
                FoamColors[Count++]=Color;
            }
        }
#if WITH_EDITOR
        const float Samples=F.FromLeg ? 20.f : 4.f;
        if (BreakFoam && Audit && F.Riffle>.05f &&
            FMath::FloorToInt(4.f*F.Age)!=FMath::FloorToInt(4.f*(F.Age-Delta)))
            UE_LOG(LogTemp,Display,TEXT("GENESIS_RIFFLE id=%u t=%.4f strength=%.4f"),F.Id,Now,F.Riffle);
        if (Audit && FMath::FloorToInt(Samples*F.Age)!=FMath::FloorToInt(Samples*(F.Age-Delta)))
            UE_LOG(LogTemp,Display,TEXT("GENESIS_FLECK id=%u t=%.4f age=%.4f x=%.3f y=%.3f z=%.3f vx=%.3f vy=%.3f fade=%.3f"),
                F.Id,Now,F.Age,F.P.X,F.P.Y,F.P.Z,F.Velocity.X,F.Velocity.Y,Fade);
#endif
    }
#if WITH_EDITOR
    if (Bubbles.Num()>1)
    {
        int32 Overlaps=0,Changed=0,Removed=0,Peak=0;
        for (int32 I=0;I<Bubbles.Num();++I)
        {
            FBubble& A=Bubbles[I];
            for (int32 J=0;J<I;++J)
            {
                FBubble& B=Bubbles[J];
                if (A.Track==B.Track) continue;
                const float Amount=Coast::BubbleCoverage(FVector::DistSquared(A.Centre,B.Centre),A.Radius+B.Radius);
                if (Amount<=0.f) continue;
                A.Nearby+=Amount*B.Alpha;
                B.Nearby+=Amount*A.Alpha;
                ++Overlaps;
            }
        }
        for (const FBubble& A:Bubbles)
        {
            if (A.Nearby<=0.f) continue;
            const uint8 Alpha=uint8(FMath::RoundToInt(255.f*Coast::SharedBubbleAlpha(A.Alpha,A.Nearby)));
            const int32 Reduction=int32(FoamColors[A.Vertex].A)-int32(Alpha);
            if (!Reduction) continue;
            if (RibbonAudit && Now>=18.59 && Now<18.98)
            {
                const FVector WorldPoint=Frame.TransformPosition(A.Centre);
                UE_LOG(LogTemp,Display,TEXT("GENESIS_BUBBLE_POINT t=%.5f id=%u reduction=%d x=%.3f y=%.3f z=%.3f"),
                    Now,A.Track,Reduction,WorldPoint.X,WorldPoint.Y,WorldPoint.Z);
            }
            Removed+=Reduction;
            Peak=FMath::Max(Peak,Reduction);
            for (int K=0;K<4;++K) FoamColors[A.Vertex+K].A=Alpha;
            ++Changed;
        }
        if (RibbonAudit && Overlaps)
            UE_LOG(LogTemp,Display,TEXT("GENESIS_BUBBLES t=%.5f pairs=%d changed=%d pieces=%d sum=%d max=%d"),
                Now,Overlaps,Changed,Bubbles.Num(),Removed,Peak);
    }
    if (RibbonAudit && Count)
        UE_LOG(LogTemp,Display,TEXT("GENESIS_RIBBON t=%.5f drawn=%d trimmed=%d legs=%d turn_cm=%.4f vertices=%d"),
            Now,Drawn,Trimmed,LegPieces,PeakTurn,Count);
#endif
    if (!Count)
    {
        if (FoamVisible) SetMeshSectionVisible(2,false);
        FoamVisible=false;
        return;
    }
    for (;Count<FoamVertices.Num();++Count)
    {
        FoamVertices[Count]=FoamVertices[0];
        FoamColors[Count]=FColor::Transparent;
    }
    CSV_SCOPED_TIMING_STAT_GLOBAL(StreamFoamSubmit);
    if (First)
    {
        TArray<int32> Faces;
        TArray<FVector2D> UV;
        for (int I=0;I<FoamVertices.Num();I+=4)
        {
            Faces.Append({I,I+2,I+1,I+1,I+2,I+3});
            UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(0,1),FVector2D(1,1)});
        }
        SetMaterial(2,GetMaterial(0));
        CreateMeshSection(2,FoamVertices,Faces,{},UV,FoamColors,{},false);
    }
    else
    {
        if (!FoamVisible) SetMeshSectionVisible(2,true);
        UpdateMeshSection(2,FoamVertices,{}, {},FoamColors,{});
    }
    FoamVisible=true;
}
