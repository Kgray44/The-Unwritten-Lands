#include "Horizon.h"
#include "CoastSwash.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Verdant/Terra/CorriesFloor.h"
#endif
#include "CoastRill.h"

TArray<FVector> AIsland::TraceCreekCourse() const
{
    TArray<FVector> Path;
    if (!Ready || !Surface || !Coast::HasCoves(Recipe.SurfaceVersion())) return Path;
    const FProcMeshSection* Section=Surface->GetProcMeshSection(0);
    if (!Section || Section->ProcVertexBuffer.Num()<257*257) return Path;
    if (!ChannelPath.IsEmpty())
    {
        for (const auto& P:ChannelPath) Path.Add(GetActorTransform().TransformPosition(P));
        return Path;
    }
    // New maps only expose the channel that survived fitting and carving.
    if (Recipe.Version>=5) return Path;
    const auto& Points=Section->ProcVertexBuffer;
    const Coast::Field Field{uint32(Recipe.Seed),FMath::Clamp(Recipe.Radius,256.f,1024.f),
                             FMath::Clamp(Recipe.Relief,10.f,150.f)};
    const auto Route=Coast::TraceCreek(Field,Recipe.Version,true,[&](int K){return Points[K].Position.Z;});
    Path.Reserve(Route.Count);
    for (int I=0; I<Route.Count; ++I)
    {
        const auto& Step=Route.Points[I];
        FVector P=Points[Step.Index].Position;
        if (I && Step.Fraction<1.)
            P=FMath::Lerp(Points[Route.Points[I-1].Index].Position,P,Step.Fraction);
        Path.Add(GetActorTransform().TransformPosition(P));
    }
    return Path;
}

bool AIsland::FloorAt(const FVector& WorldPosition, double& Height) const
{
    return SampleGround(WorldPosition,Height,0.,nullptr);
}

bool AIsland::SupportsRootCone(const FTransform& Pose,double RadiusCm,double MinimumDrop) const
{
    if (!Ready || !Surface || !Pose.IsValid() || !(RadiusCm>0.) || !(MinimumDrop>0.)) return false;
    const auto* Section=Surface->GetProcMeshSection(0);
    if (!Section || Section->ProcVertexBuffer.Num()<257*257) return false;
    const FVector P=Pose.GetLocation();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (ReliefJob && (!ReliefJob->Ready ||
        !ReliefJob->Ready->Preserved(.01*P.X,.01*P.Y,.01*RadiusCm))) return false;
#endif
    double Ground;
    if (!FloorAt(GetActorTransform().TransformPosition(P),Ground) || !(Ground>=P.Z)) return false;
    const double Cell=Recipe.Radius*100./128.;
    const auto Index=[Cell](double Coord){return FMath::FloorToInt(Coord/Cell+128.);};
    const int32 X0=Index(P.X-RadiusCm),X1=Index(P.X+RadiusCm);
    const int32 Y0=Index(P.Y-RadiusCm),Y1=Index(P.Y+RadiusCm);
    if (X0<8 || Y0<8 || X1>=248 || Y1>=248) return false;
    const int32 Divisions=CreekPitch>0. ? FMath::RoundToInt(Cell/CreekPitch) : 0;
    const auto Supported=[&](double DX,double DY)
    {
        // Transpose maps the triangle's height inequality into the rolled,
        // nonuniformly scaled tree. Along any root ray the floor can never
        // fall faster than the cone, including across cell diagonals.
        const FVector N=Pose.GetRotation().UnrotateVector(FVector(-DX,-DY,Cell))*Pose.GetScale3D();
        return N.Z>0. && N.SizeSquared2D()<=FMath::Square(MinimumDrop*N.Z);
    };
    for (int32 Y=Y0;Y<=Y1;++Y)
    for (int32 X=X0;X<=X1;++X)
    {
        // The channel emits a complete subgrid in each refined cell.
        if (Divisions>0 && CreekNodes.Contains(FIntPoint((X-128)*Divisions,(Y-128)*Divisions))) return false;
        const auto Z=[&](int I){return Section->ProcVertexBuffer[257*Y+X+I].Position.Z;};
        if (!Supported(Z(1)-Z(0),Z(257)-Z(0)) ||
            !Supported(Z(258)-Z(257),Z(258)-Z(1))) return false;
    }
    return true;
}

FCoastalWater AIsland::WaterAt(FVector WorldPosition,double ServerSeconds) const
{
    FCoastalWater Sample;
    double Height;
    if (FMath::IsFinite(ServerSeconds)) SampleGround(WorldPosition,Height,ServerSeconds,&Sample);
    return Sample;
}

Coast::Plume AIsland::NearbyOutflow(const FVector& Eye,double ServerSeconds) const
{
    if (Outflow.Rate<=0. || MouthSpray<=0.f) return {};
    const FVector Origin(100.*Outflow.X,100.*Outflow.Y,GetActorLocation().Z);
    if (FVector::DistSquared(Eye,Origin)>3200.*3200.) return {};
    return Outflow.WithRunoff(GroundWetness(ServerSeconds));
}

bool AIsland::SampleGround(const FVector& WorldPosition,double& Height,double ServerSeconds,FCoastalWater* Contact,
                           FVector2D* CoastalDriftMps,FVector* FloorNormal) const
{
    if (CoastalDriftMps) *CoastalDriftMps=FVector2D::ZeroVector;
    if (Contact) *Contact=FCoastalWater{};
    if (!Ready || !Surface || WorldPosition.ContainsNaN()) return false;
    if(StudioWorld)return StudioGround(WorldPosition,Height,Contact,FloorNormal);
    // The gameplay domain ends before the horizon skirt. Interpolate the same
    // triangle as the walker to distinguish shallow wet points from dry sand.
    const FProcMeshSection* Section=Surface->GetProcMeshSection(0);
    if (!Section || Section->ProcVertexBuffer.Num()<257*257) return false;
    const FVector Local=GetActorTransform().InverseTransformPosition(WorldPosition);
    const double Cell=FMath::Clamp(Recipe.Radius,256.f,1024.f)*100./128.;
    const double X=Local.X/Cell+128., Y=Local.Y/Cell+128.;
    if (X<8. || X>=248. || Y<8. || Y>=248.) return false;
    const bool Carved=BedAt(Local,Height,ServerSeconds,Contact,FloorNormal);
    // Inland water and dry banks both use the refined mesh. Only the
    // tidal overlap needs the original floor to maintain wave phase.
    const auto Inland=[&] { return Height>=120. || (Height>=0. && (!HasSwell || SwashReach<=0.f)); };
    if (Carved && (!Contact || Inland())) return true;
    const int32 I=int32(X), J=int32(Y), K=J*257+I;
    const double U=X-I, V=Y-J;
    auto Z=[Section,K](int32 Offset){return Section->ProcVertexBuffer[K+Offset].Position.Z;};
    const double Original=U+V<=1. ? Z(0)*(1.-U-V)+Z(1)*U+Z(257)*V
                              : Z(258)*(U+V-1.)+Z(1)*(1.-V)+Z(257)*(1.-U);
    if (!Carved)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (ReliefJob)
        {
            if (!ReliefJob->Ready) return false;
            const auto Hit=ReliefJob->Ready->SampleCm(Local.X,Local.Y);
            if (!Hit) return false;
            if (Hit->Refined)
            {
                Height=Hit->HeightCm;
                if (FloorNormal) *FloorNormal=FVector(Hit->NX,Hit->NY,Hit->NZ);
                return Height>120.;
            }
        }
#endif
        Height=Original;
        if (FloorNormal)
        {
            const bool First=U+V<=1.;
            const double DX=First ? Z(0)-Z(1) : Z(257)-Z(258);
            const double DY=First ? Z(0)-Z(257) : Z(1)-Z(258);
            *FloorNormal=FVector(DX,DY,Cell).GetSafeNormal();
        }
    }
    if (!Contact || Inland()) return true;
    FCoastalWater Sample;
    Sample.MeanDepth=FMath::Max(0.,-Height);
    // Jet support ends 20 m offshore. Leave ample room for wave offsets
    // without querying the rainfall history for every open sea sample.
    const bool NearJet=Outflow.Rate>0. && FMath::Abs(WorldPosition.X*.01-Outflow.X)<30. &&
        FMath::Abs(WorldPosition.Y*.01-Outflow.Y)<30.;
    double JetSpeed=0.;
    const auto S=Coast::ShorePoint(WorldPosition.X*.01,WorldPosition.Y*.01,ServerSeconds,
                                -Original*.01,HasSwell ? SwellAt(ServerSeconds) : 0.,Choppiness,HasSpectrum,SwashReach,
                                (Original-Height)*.01,NearJet ? Outflow.WithRunoff(GroundWetness(ServerSeconds)) : Outflow,
                                CoastalDriftMps ? &JetSpeed : nullptr);
    Sample.Valid=Original==Height ? S.Wet : 100.*S.Height>Height;
    Sample.HasSwell=HasSwell;
    Sample.SurfaceZ=GetActorLocation().Z+100.*S.Height;
    Sample.Normal=FVector(-S.SlopeX,-S.SlopeY,1.).GetSafeNormal();
    Sample.ParticleVelocity=FVector(S.VX,S.VY,S.VZ)*100.;
    if (!Contact->Valid || (Sample.Valid && Contact->SurfaceZ<=Sample.SurfaceZ))
    {
        *Contact=Sample;
        if (CoastalDriftMps && Sample.Valid)
            *CoastalDriftMps=FVector2D(Outflow.U,Outflow.V)*JetSpeed;
    }
    return true;
}
