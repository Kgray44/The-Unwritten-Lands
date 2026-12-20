#pragma once

// Editor-only observation of the existing channel. Never creates a site.
// Six-degree swimming stance, 37 cm immersion and 1.5 cm surface tolerance
// are from BeaverWater.py. Sample both ends of a straight 2 m swim.
namespace Wilds::BeaverWater
{
// A two-metre passage for the 0.96 s loop. Express speed relative to
// measured transport, so a fast current cannot masquerade as propulsion.
// Only inspect one clear candidate per visit, outside all timing runs.
template<class Read>
void Passage(const FGuid& Id,int32 Index,const FVector& Mid,const FQuat& Frame,
             const FVector& Along,const FVector& Side,Read Water)
{
    const FVector Up=Frame.GetUpVector();
    const FVector Tangent=Frame.GetForwardVector();
    const FVector Across=Frame.GetRightVector();
    const FVector2D Travel(Tangent.X/.96,Tangent.Y/.96);
    double Gap=1.e9,Deviation=0.,Minimum=1.e9,Maximum=-1.e9,Cross=0.;
    int32 Wet=0;
    for (int32 Row=-8;Row<=8;++Row)
    for (int32 Col=-2;Col<=2;++Col)
    {
        // Exact transformed surface grid, including the additional reach
        // of the tilted bottom and sides projected into the horizontal.
        const FVector Plane=Mid+Tangent*(21.75*Row)+Across*(17.5*Col);
        const auto Q=Water(Plane);
        if (Q.World!=Id || Q.Body!=Confluence::EBody::Channel || !Q.SurfaceM ||
            !Q.DepthMeanEstimateMps || Q.DepthMeanEstimateMps->ContainsNaN()) continue;
        ++Wet;
        Gap=FMath::Min(Gap,(Plane.Z*.01-Q.BedM)*Up.Z);
        Deviation=FMath::Max(Deviation,FMath::Abs(Plane.Z*.01-*Q.SurfaceM)*Up.Z);
        const FVector2D Relative=Travel-*Q.DepthMeanEstimateMps;
        const double Drive=Relative.X*Along.X+Relative.Y*Along.Y;
        Minimum=FMath::Min(Minimum,Drive);
        Maximum=FMath::Max(Maximum,Drive);
        Cross=FMath::Max(Cross,FMath::Abs(Relative.X*Side.X+Relative.Y*Side.Y));
        UE_LOG(LogTemp,Display,TEXT("WILDS_REACH_LINE course=%d row=%d col=%d xyz_cm=%.4f,%.4f,%.4f surface_m=%.6f bed_m=%.6f current_mps=%.6f,%.6f"),
            Index,Row,Col,Plane.X,Plane.Y,Plane.Z,*Q.SurfaceM,Q.BedM,
            Q.DepthMeanEstimateMps->X,Q.DepthMeanEstimateMps->Y);
    }
    // Report adverse drift. No speed budget, escape or habitat approval.
    UE_LOG(LogTemp,Display,TEXT("WILDS_REACH_CHECK course=%d wet=%d bed_m=%.6f residual_m=%.6f drive_mps=%.6f,%.6f cross_mps=%.6f room=%d"),
        Index,Wet,Gap,Deviation,Minimum,Maximum,Cross,int32(Wet==85 && Gap>=.37 && Deviation<=.015));
}

template<class Course,class Read>
void Inspect(UWorld& World,const Course& Creek,const FGuid& Id,uint32 Digest,Read Water)
{
    const bool Detail=FParse::Param(FCommandLine::Get(),TEXT("BeaverPassage"));
    int32 ShortFits=0,ShortOpen=0;
    int32 Stations=0,Deep=0,Channels=0,Fits=0,Open=0,Queries=0;
    const int32 Count=FMath::Min(128,Creek.Num()-1);
    for (int32 K=0;K<Count;++K)
    {
        const int32 Index=1+int32(int64(K)*(Creek.Num()-1)/Count);
        const FVector Along=(Creek[Index]-Creek[Index-1]).GetSafeNormal2D();
        if (Along.IsNearlyZero()) continue;
        const FVector Side(-Along.Y,Along.X,0.);
        const FVector Center=.5*(Creek[Index]+Creek[Index-1]);
        const auto Q=Water(Center);
        ++Stations;
        ++Queries;
        if (Q.World!=Id || Q.Body!=Confluence::EBody::Channel || !Q.SurfaceM ||
            !Q.DepthMeanEstimateMps || !(Q.DepthM>=.42)) continue;
        ++Deep;
        double Bed=Q.BedM,Deviation=0.;
        double Waterline[9][3]{},Floor[9][3]{};
        Waterline[4][1]=*Q.SurfaceM;
        Floor[4][1]=Q.BedM;
        bool Valid=true;
        for (int32 Step=-4;Step<=4 && Valid;++Step)
        for (int32 Edge=-1;Edge<=1;++Edge)
        {
            if (!Step && !Edge) continue;
            const auto S=Water(Center+Along*(42.*Step)+Side*(30.*Edge));
            ++Queries;
            if (S.World!=Q.World || S.Body!=Q.Body || !S.SurfaceM || !S.DepthMeanEstimateMps)
            {
                Valid=false;
                break;
            }
            Waterline[Step+4][Edge+1]=*S.SurfaceM;
            Floor[Step+4][Edge+1]=S.BedM;
            Bed=FMath::Max(Bed,S.BedM);
            Deviation=FMath::Max(Deviation,FMath::Abs(*S.SurfaceM-*Q.SurfaceM));
        }
        if (!Valid) continue;
        ++Channels;
        // Compare the flat control against a single tangent plane across
        // these same stations. Neither alternative grants a resident.
        const double Slope=(Waterline[8][1]-Waterline[0][1])/3.36;
        const double Bank=(Waterline[4][2]-Waterline[4][0])/.60;
        double Error=0.,Depth=Q.DepthM;
        const double NormalZ=1./FMath::Sqrt(1.+Slope*Slope+Bank*Bank);
        for (int32 I=0;I<9;++I)
        for (int32 J=0;J<3;++J)
        {
            const double Z=*Q.SurfaceM+.42*(I-4)*Slope+.30*(J-1)*Bank;
            Error=FMath::Max(Error,FMath::Abs(Z-Waterline[I][J])*NormalZ);
            Depth=FMath::Min(Depth,(Z-Floor[I][J])*NormalZ);
        }
        if (Channels<=12)
            UE_LOG(LogTemp,Display,TEXT("WILDS_POOL course=%d xy_cm=%.2f,%.2f depth_m=%.4f flat_m=%.4f variation_m=%.4f grade=%.5f cross=%.5f residual_m=%.4f bed_m=%.4f"),
                Index,Center.X,Center.Y,Q.DepthM,*Q.SurfaceM-Bed,Deviation,Slope,Bank,Error,Depth);
        // Independently screen the shorter hind stroke in this plane.
        // The shell extends 34 cm below and 20 above. Keep the original
        // centre-depth filter and count only reaches with all 27 samples.
        if (Depth>=.37 && Error<=.015 && Slope*Slope+Bank*Bank<=.11*.11)
        {
            ++ShortFits;
            const FQuat Frame=FRotationMatrix::MakeFromXY(Along+FVector::UpVector*Slope,
                Side+FVector::UpVector*Bank).ToQuat();
            const FVector Pivot=FVector(Center.X,Center.Y,100.*(*Q.SurfaceM))-7.*Frame.GetUpVector();
            const bool Clear=!World.OverlapBlockingTestByChannel(Pivot,Frame,ECC_Pawn,
                FCollisionShape::MakeBox(FVector(168.,30.,27.)));
            if (Clear) ++ShortOpen;
            const bool Selected=Clear && ShortOpen==1 && Detail;
            if (Selected)
                Passage(Id,Index,FVector(Center.X,Center.Y,100.*(*Q.SurfaceM)),Frame,Along,Side,Water);
            if (ShortFits<=12 || Selected)
                UE_LOG(LogTemp,Display,TEXT("WILDS_SHOAL course=%d xy_cm=%.2f,%.2f grade=%.6f cross=%.6f residual_m=%.6f bed_m=%.6f clear=%d"),
                    Index,Center.X,Center.Y,Slope,Bank,Error,Depth,int32(Clear));
        }
        if (!(Deviation<=.015 && *Q.SurfaceM-Bed>=.42)) continue;
        ++Fits;
        // The entire swept box at this instant. Include blocking dynamic
        // hulls, standing trees and any installed deadwood on the pawn channel.
        const FVector Volume(Center.X,Center.Y,100.*(*Q.SurfaceM)-11.);
        if (World.OverlapBlockingTestByChannel(Volume,Along.Rotation().Quaternion(),ECC_Pawn,
            FCollisionShape::MakeBox(FVector(168.,30.,29.)))) continue;
        if (++Open<=5)
            UE_LOG(LogTemp,Display,TEXT("WILDS_PADDLE course=%d xy_cm=%.2f,%.2f surface_m=%.5f depth_min_m=%.5f variation_m=%.5f flow_mps=%.4f"),
                Index,Center.X,Center.Y,*Q.SurfaceM,*Q.SurfaceM-Bed,Deviation,Q.DepthMeanEstimateMps->Size());
    }
    UE_LOG(LogTemp,Display,TEXT("WILDS_SHOAL_SUM terrain=%08x channel=%d short_fit=%d open=%d"),
        Digest,Channels,ShortFits,ShortOpen);
    UE_LOG(LogTemp,Display,TEXT("WILDS_WATERLINE terrain=%08x stations=%d deep=%d channel=%d water_only=%d open=%d reads=%d"),
        Digest,Stations,Deep,Channels,Fits,Open,Queries);
}
}
