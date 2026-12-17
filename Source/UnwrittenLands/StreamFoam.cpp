#include "Spindrift.h"
#include "Horizon.h"
#include "CoastFleck.h"
#include "Materials/MaterialInterface.h"

void USpindrift::CarryFoam(AIsland& Island,const FVector& Eye,const FVector& Forward,
                           float Delta,double Now,float Light)
{
    const float Density=FMath::Clamp(Island.StreamFoam,0.f,1.f);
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
    // All probes here share this island and timestamp. Discard before the
    // next tick so an interrupted rain transition takes effect immediately.
    const float Wet=Island.GroundWetness(Now);
#if WITH_EDITOR
    static const bool Verify=FParse::Param(FCommandLine::Get(),TEXT("CheckFleckWater"));
    int32 Probes=0;
#endif
    auto Sample=[&](FVector& P,FVector& V,FVector& N)
    {
        const FVector Point=Pose.InverseTransformPosition(P);
        double Bed;
        FCoastalWater Water;
        Island.BedAt(Point,Bed,Now,&Water,nullptr,&Wet);
#if WITH_EDITOR
        if (Verify)
        {
            ++Probes;
            const auto Reference=Island.CreekAt(P,Now);
            ensureAlwaysMsgf(Reference.Valid==Water.Valid && Reference.MeanDepth==Water.MeanDepth &&
                Reference.SurfaceZ==Water.SurfaceZ && Reference.Normal==Water.Normal &&
                Reference.ParticleVelocity==Water.ParticleVelocity,TEXT("Fleck water mismatch at %.5f"),Now);
        }
#endif
        if (!Water.Valid || Water.MeanDepth<2.) return false;
        P.Z=Water.SurfaceZ;
        const FVector Local=Pose.InverseTransformPosition(P)*.01;
        for (const auto& Rock:Island.FlowRocks)
        {
            if (Local.Z>Rock.Top) continue;
            const double X=Local.X-Rock.X,Y=Local.Y-Rock.Y;
            const double A=(X*Rock.U+Y*Rock.V)/Rock.A,B=(Y*Rock.U-X*Rock.V)/Rock.B;
            if (A*A+B*B<1.) return false;
        }
        V=Water.ParticleVelocity;
        N=Water.Normal;
        const auto& Legs=Island.CreekLegs;
        for (int I=0;I<Legs.Count;++I)
        {
            const auto& Q=Legs.Points[I];
            const auto& D=Legs.Directions[I];
            if (!Coast::SkirtLeg(P.X-100.*Q.R,P.Y-100.*Q.G,100.*Q.B,
                                 100.*D.R,100.*D.G,D.B,V.X,V.Y)) return false;
        }
        return true;
    };
    // Split a slow frame at most four ways. Midpoint integration follows
    // turning jets. Retire at a dry sample instead of projecting onto soil.
    const int Steps=FMath::Clamp(FMath::CeilToInt(Delta*20.f),1,4);
    const double Dt=double(Delta)/Steps;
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
            F.P+=V*Dt;
            Alive=Sample(F.P,F.Velocity,F.Normal);
        }
        if (!Alive) Flecks.RemoveAtSwap(I,1,EAllowShrinking::No);
    }
    if (!Sources.IsEmpty())
    {
        const int Limit=FMath::RoundToInt(FleckLimit*Density);
        SpawnCredit=FMath::Min(6.f,SpawnCredit+Delta*(Flecks.Num()<Limit/2 ? 82.f : 25.f));
        while (Flecks.Num()<Limit && SpawnCredit>=1.f)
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

#if WITH_EDITOR
    if (Verify && Probes)
        UE_LOG(LogTemp,Display,TEXT("GENESIS_FOAM_BATCH t=%.5f wet=%.6f probes=%d"),Now,Wet,Probes);
#endif
    constexpr int Pieces=4;
    const FTransform& Frame=GetComponentTransform();
    const bool First=FoamVertices.IsEmpty();
    int Count=0;
    for (const FFleck& F:Flecks)
    {
        const FVector Offset=F.P-Eye;
        const double Depth=Offset|Forward;
        if (Depth<20.) continue;
        const float Fade=FMath::SmoothStep(0.f,.52f,F.Age)*FMath::SmoothStep(0.f,.88f,F.Life-F.Age)*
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
            const FVector Centre=P-X*(Trail*Stretch)+Y*(J*Bend*(F.Skew+.41*Split));
            const double R=1.-J*.16;
            const FVector U=(X*Stretch+Y*(.46*Bend*Split))*R,W=Y*(R*(.94+.23*F.Skew));
            const float Opacity=Fade*(.47f-.065f*J)*(J>=2 ? .75f : 1.f);
            const FColor Color=FLinearColor(.82f*Tint,.95f*Tint,Tint,Opacity).ToFColor(false);
            for (int K=0;K<4;++K)
            {
                FoamVertices[Count]=Centre+(K&1 ? U:-U)+(K&2 ? W:-W);
                FoamColors[Count++]=Color;
            }
        }
#if WITH_EDITOR
        static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("StreamFoamAudit"));
        if (Audit && FMath::FloorToInt(4.*F.Age)!=FMath::FloorToInt(4.*(F.Age-Delta)))
            UE_LOG(LogTemp,Display,TEXT("GENESIS_FLECK id=%u t=%.4f age=%.4f x=%.3f y=%.3f z=%.3f vx=%.3f vy=%.3f fade=%.3f"),
                F.Id,Now,F.Age,F.P.X,F.P.Y,F.P.Z,F.Velocity.X,F.Velocity.Y,Fade);
#endif
    }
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
