#pragma once

#if WITH_EDITOR
// Editor diagnostic only, excluded from actor timings and film. One frozen
// Windward outlet transect sampled at 10 cm spacing. All twelve hull points
// cross exactly the same wet/dry and body transitions at both rates.
namespace Driftwood
{
inline void OutletProbe(const AIsland& Island,double Now)
{
    using namespace Confluence;
    const auto Path=Island.TraceCreekCourse();
    if (Path.Num()<2) return;
    const FVector Mouth=Path.Last();
    const FVector Forward=(Mouth-Path[FMath::Max(Path.Num()-9,0)]).GetSafeNormal2D();
    if (Forward.IsNearlyZero()) return;
    const double Heading=FMath::DegreesToRadians(Forward.Rotation().Yaw);
    Hull Shape;
    Shape.count=1;
    HullV1::FColumn Points[Contacts]{};
    HullV1::FBatch Batch;
    struct FSection { Water Cells[Contacts]{}; };
    TArray<FSection> Profile;
    int32 River=0,Sea=0,Dry=0;
    bool BadWorld=false,BadPoint=false;
    for (int I=0;I<=100;++I)
    {
        const FVector P=Mouth+Forward*(I*10.-500.);
        for (int J=0;J<Contacts;++J)
        {
            Points[J].BottomWorldCm=P+Point3(Shape.station(J).yaw(Heading))*100.;
            Points[J].HeightM=Shape.freeHeight;
        }
        if (!I)
        {
            BadWorld=!HullV1::Sample(Island,FGuid(),Points,Batch) && !Batch.Count;
            auto Original=Points[3];
            Points[3].BottomWorldCm+=FVector(1.e7,0,0);
            BadPoint=!HullV1::Sample(Island,Island.WorldId,Points,Batch) && !Batch.Count;
            Points[3]=Original;
        }
        if (!HullV1::Sample(Island,Island.WorldId,Points,Batch)) return;
        auto& CrossSection=Profile.AddDefaulted_GetRef();
        for (int J=0;J<Contacts;++J)
        {
            const auto& Q=Batch.Points[J].Water;
            if (!Read(Q,Island.WorldId,Now,CrossSection.Cells[J])) return;
            River+=Q.Body==EBody::Channel;
            Sea+=Q.Body==EBody::Coast;
            Dry+=Q.Body==EBody::Dry;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("DRIFT transect channel=%d coast=%d dry=%d rejectWorld=%d rejectOutside=%d"),
        River,Sea,Dry,BadWorld,BadPoint);
    for (int Hz:{30,60})
    {
        State Test;
        Test.yaw=Heading;
        Test.velocity=Vec(Forward);
        Test.keel.z=Profile[0].Cells[0].surface-Shape.draft();
        double PeakDz=0.,PeakHeel=0.,Ground=0.;
        bool Stable=true;
        for (int Step=0;Step<10*Hz;++Step)
        {
            const double Start=Test.keel.z;
            const auto& CrossSection=Profile[Step*10/Hz];
            Stroke Strokes[2]{};
            Water Blades[2]{};
            for (int K=0;K<120/Hz;++K)
            {
                // Prescribed survey path at one m/s. Only vertical and
                // angular response are free. No player or live boat edits.
                Test.velocity.x=Forward.X;
                Test.velocity.y=Forward.Y;
                Test.yaw=Heading;
                Test.rates.z=0.;
                const auto R=advance(Test,Shape,CrossSection.Cells,Strokes,Blades,{},1./120.);
                if (R.ground>0.) Ground+=1./120.;
            }
            PeakDz=FMath::Max(PeakDz,FMath::Abs(Test.keel.z-Start));
            PeakHeel=FMath::Max(PeakHeel,FMath::Abs(Test.heel));
            if (PeakHeel>.53 || FMath::Abs(Test.trim)>.35 || !FMath::IsFinite(Test.keel.z))
            { Stable=false; break; }
        }
        UE_LOG(LogTemp,Display,TEXT("DRIFT tow hz=%d stable=%d maxDz=%.5f maxHeel=%.5f contact_s=%.3f endZ=%.5f"),
               Hz,Stable,PeakDz,PeakHeel,Ground,Test.keel.z);
    }
}
}
#endif
