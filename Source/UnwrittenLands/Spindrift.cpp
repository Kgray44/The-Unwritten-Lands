#include "Spindrift.h"
#include "Horizon.h"
#include "CoastGust.h"
#include "CoastRain.h"
#include "CoastStep.h"
#include "CoastBreak.h"
#include "CoastObstacle.h"
#include "CoastRunoff.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"

void USpindrift::RetirePlunge(bool bWorldChanged)
{
    FallSource.Retire(Drops,bWorldChanged);
    if (bWorldChanged) FallWorld.Invalidate();
    FallTerrain=0;
    FallReach=INDEX_NONE;
}

int32 USpindrift::PlungeSpray(FGuid World,uint64 Terrain,int32 Reach,double Now,FVector Eye,FVector Lip,
                              FVector Impact,FVector Incoming,double RateM3s,double Humidity,const FCoastalWater& Pool)
{
    const AIsland* Land=Cast<AIsland>(GetOwner());
    if (!Land || !Land->Ready || Land->GetNetMode()==NM_DedicatedServer ||
        !World.IsValid() || Land->WorldId!=World || !Terrain || Reach<0 || Reach>=3 ||
        !Pool.Valid || !Pool.IsCreek) return 0;
    // A new water sample on the same physical lip is still the same
    // selection. Retire pending droplets on replacement even at capacity.
    if (FallWorld.IsValid() && World!=FallWorld) RetirePlunge(true);
    else if (FallReach!=INDEX_NONE && (FallReach!=Reach || FallTerrain!=Terrain)) RetirePlunge(false);
    FallWorld=World;
    FallTerrain=Terrain;
    FallReach=Reach;
    if (Drops.Num()>=Budget-64) return 0;
    using namespace Verdant::Zephyr;
    const auto Cm=[](FVector V){return Wading::Point{V.X,V.Y,V.Z};};
    const Plunge::Feed Sample{Cm(Lip),Cm(Impact),Cm(Incoming),RateM3s,Humidity,
        {Pool.Valid,Pool.SurfaceZ,Cm(Pool.Normal),Cm(Pool.ParticleVelocity)},Pool.IsCreek};
    const auto Submit=[&](const Plunge::Launch& D)
    {
        const auto Native=[](Wading::Point P){return FVector(P.X,P.Y,P.Z);};
        auto& Drop=Drops.Add_GetRef(FDrop{Native(D.Start),Native(D.Velocity),D.Age,D.Life,D.Size,D.Opacity,D.Carry,D.Shear,D.Mist});
        Drop.FallStrike=true;
    };
    const unsigned Added=FallSource.Emit(Now,Sample,Cm(Eye),Land->SprayDensity,Budget-Drops.Num(),Submit);
#if !UE_BUILD_SHIPPING
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("LegAudit"));
    if (Audit && Added)
        UE_LOG(LogTemp,Display,TEXT("ZEPHYR_FALL t=%.4f height_cm=%.2f rate_m3s=%.4f speed_cm_s=%.2f emitted=%u used=%d"),
               Now,Lip.Z-Impact.Z,RateM3s,Incoming.Size(),Added,Drops.Num());
#endif
    return int32(Added);
}

USpindrift::USpindrift(const FObjectInitializer& Initializer) : Super(Initializer)
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
    SetCastShadow(false);
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetCanEverAffectNavigation(false);
}

#if WITH_EDITOR
void USpindrift::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // One receipt per PIE world after capture. Zeroes distinguish an
    // inactive dry route from a missed counter in the paired comparison.
    if (GetWorld() && (FParse::Param(FCommandLine::Get(),TEXT("PairAudit")) ||
        FParse::Param(FCommandLine::Get(),TEXT("WadeTest"))))
    {
        int32 Remaining=0;
        for (const auto& Sheet:Bows) Remaining+=Sheet.Pending;
        UE_LOG(LogTemp,Display,TEXT("GENESIS_SHEET_TOTAL mode=%d queued=%d released=%d cancelled=%d pending=%d"),
            int32(GetWorld()->GetNetMode()),BowQueued,BowReleased,BowCancelled,Remaining);
    }
    Super::EndPlay(EndPlayReason);
}
#endif

void USpindrift::CancelFootfall(const AActor& Walker)
{
    // Retire only this traveller's unreleased drops. The normal drop pass
    // owns Pending and cancellation accounting, including same-tick queues.
    for (auto& Sheet:Bows)
        if (Sheet.Pending && Sheet.Walker.Get()==&Walker)
        {
            Sheet.Walker.Reset();
            Sheet.Fresh=false;
        }
}

void USpindrift::Footfall(AActor& Walker,FVector Contact,FVector Velocity,const FCoastalWater& Water,double Immersion)
{
    const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
    if (!Camera || FVector::DistSquared(Camera->GetCameraLocation(),Contact)>2400.*2400.) return;
    // The existing shore query already includes runoff, local heading
    // and backflow. Spray inherits current only at release, then air
    // drag, wind and gravity take over as for wave spray.
    const auto& Flow=Water.ParticleVelocity;
    const auto Splash=Coast::WaterStrike(Velocity.X,Velocity.Y,-Velocity.Z,Flow.X,Flow.Y,Water.MeanDepth);
    const FVector Ahead=(Velocity-Flow).GetSafeNormal2D(UE_SMALL_NUMBER,FVector::ForwardVector);
    const FVector Side=FVector::UpVector^Ahead;
    const bool Landing=Velocity.Z< -140.;
    const double Bow=Landing ? 0. : Immersion;
    const FVector Carry(Splash.CarryX,Splash.CarryY,0.);
    const int32 Number=FMath::Min(Budget-Drops.Num(),Splash.Count);
    uint8 Slot=0;
    if (Bow>0. && Number>1)
    {
        for (uint8 I=0;I<UE_ARRAY_COUNT(Bows);++I)
        {
            FBow& Sheet=Bows[I];
            if (Sheet.Pending) continue;
            Sheet.Walker=&Walker;
            Sheet.Start=Walker.GetActorLocation();
            Sheet.Flow=Flow;
            Sheet.Normal=Water.Normal;
            Sheet.Pending=Number;
#if WITH_EDITOR
            BowQueued+=Number;
#endif
            Sheet.Age=0.f;
            Sheet.Offset=FVector::ZeroVector;
            Sheet.Fresh=true;
            Slot=I+1;
            break;
        }
    }
    // Changing gait or observing another player must not reroll the rain.
    auto Rand=[&](float A,float B){return float(BootStream.FRandRange(A,B));};
    const double Momentum=Bow*FMath::Min(115.,.23*(Velocity-Flow).Size2D());
    for (int32 I=0; I<Number; ++I)
    {
        // A low, heavy bow sheet followed by finer, higher fragments.
        // A landing displaces a crown in every direction around both boots.
        const bool Fine=Rand(0.f,1.f)<.36f;
        // As the boots submerge, part the water around the body in two
        // lower fans. Keep the same number of random draws and particles.
        const float Sample=Rand(-1.f,1.f);
        const float U=Slot && Bow>=.99 ? (I%2 ? 1.f : -1.f)*FMath::Abs(Sample) : Sample;
        const float Spread=Landing ? UE_PI : Fine ? 2.65f : 1.87f;
        const float Angle=U*Spread+float(Bow)*((U<0.f ? -.62f : .62f)+U*(1.27f-Spread));
        const float Lateral=FMath::Sin(Angle);
        const FVector Rim=Ahead*FMath::Cos(Angle)+Side*Lateral;
        const FVector Origin=Contact+Rim*(Landing ? 13. : 6.+12.*Bow)+Ahead*Rand(-7.f,8.f);
        const double Lift=Splash.Gain*(Fine ? Rand(142.f,268.f) : Rand(64.f,151.f))*(1.-.38*Bow);
        const double Push=Splash.Gain*(Fine ? Rand(50.f,142.f) : Rand(94.f,203.f))*(1.+.16*Bow);
        const FVector V=Carry+Rim*Push+FVector::UpVector*(Lift+FMath::Clamp(Flow.Z,-95.,95.))
            +Ahead*Momentum;
        const float Life=float(Coast::Reentry(Lift));
        const float Size=(Fine ? Rand(.36f,.84f) : Rand(.76f,1.54f))*(1.f+.33f*float(Bow));
        const float Jitter=Rand(0.f,1.f);
        const float Delay=float(Coast::BowDelay(I,Number,Jitter,Jitter*(Fine ? .071f : .029f),Slot ? Bow : 0.));
        Drops.Add({Origin,V,-Delay,Life,Size,
                   Rand(.56f,.92f),Fine ? .29f : .095f,Lateral*.34f,false,true,false,Slot});
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("WadeTest")))
    {
        if (Slot)
            UE_LOG(LogTemp,Display,TEXT("GENESIS_BOW_QUEUE count=%d weight=%.3f"),Number,Bow);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_FOOTFALL emitted=%d speed=%.1f creek=%d depth_cm=%.2f current_cm_s=%.2f/%.2f along_cm_s=%.2f carry_cm_s=%.2f/%.2f gain=%.4f"),
            Number,Velocity.Size2D(),Water.IsCreek,Water.MeanDepth,Flow.X,Flow.Y,Flow|Ahead,Carry.X,Carry.Y,Splash.Gain);
    }
}

void USpindrift::BreakOnRock(AIsland& Island,const FVector& Eye,const FVector& Forward,double Now)
{
    if (Island.RockLips.IsEmpty() || Island.BoulderSpray<=0.f || Island.SprayDensity<=0.f ||
        Now<NextRock || Drops.Num()>=Budget-16) return;
    // Take at most one water sample per opportunity. Off-camera rocks
    // stay part of the current without processing spray at every vertex.
    NextRock=Now+.1;
    const auto& Pose=Island.GetActorTransform();
    const FVector LocalEye=Pose.InverseTransformPosition(Eye);
    const FVector LocalView=Pose.InverseTransformVectorNoScale(Forward);
    const AIsland::FRockLip* Chosen=nullptr;
    double Total=0.;
    for (const auto& Lip:Island.RockLips)
    {
        const FVector To=Lip.Local-LocalEye;
        if (To.SizeSquared()>1800.*1800. || (To|LocalView)<-.05*To.Size()) continue;
        const double Weight=Coast::Whitewater(Lip.Energy,1.)/(40000.+To.SizeSquared());
        Total+=Weight;
        if (RockStream.FRand()*Total<Weight) Chosen=&Lip;
    }
    if (!Chosen) return;
    const FVector Point=Pose.TransformPosition(Chosen->Local);
    const auto Water=Island.CreekAt(Point,Now);
    if (!Water.Valid || Water.MeanDepth<3. || Water.SurfaceZ>=Island.GetActorLocation().Z+Chosen->Top) return;
    const double Wet=Island.GroundWetness(Now);
    const double Speed=Island.Outflow.Rate>0. ? Coast::ChannelScale(Wet,Coast::WetAreaGain(Water.MeanDepth*.01)) : 1.+.2*Wet;
    const double Force=Coast::Whitewater(Chosen->Energy,Speed);
    NextRock=Now+RockStream.FRandRange(.079f,.19f)*(1.45-.75*Force);
    if (RockStream.FRand()>=Force*Island.BoulderSpray*Island.SprayDensity) return;
    const FVector Away=Pose.TransformVectorNoScale(Chosen->Normal);
    const FVector Side=FVector::UpVector^Away;
    const FVector Origin(Point.X,Point.Y,Water.SurfaceZ+3.);
    const double Lateral=FMath::Clamp(Water.ParticleVelocity|Side,-115.,115.);
    const int32 Count=2+int32(Force*7.)+RockStream.RandRange(0,2);
    auto Random=[&](float A,float B){return float(RockStream.FRandRange(A,B));};
    const double Pulse=Random(-1.f,1.f);
    for (int32 I=0;I<Count;++I)
    {
        const double Flank=Random(-1.f,1.f);
        const double Lift=(.35+.65*Force)*Random(92.f,212.f);
        const FVector Start=Origin+Side*(Flank*9.)+Away*Random(0.f,5.f);
        const FVector Launch=Away*(Random(20.f,91.f)*Force)+Side*(Lateral*.58+Force*(Pulse*38.+Flank*68.))
                             +FVector::UpVector*Lift;
        Drops.Add({Start,Launch,-Random(0.f,.042f),float(Coast::Reentry(Lift)),
                   Random(.45f,1.38f),float(.44+.45*Force),Random(.04f,.16f),float(Flank*.19),false});
    }
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("RockSprayAudit")))
        UE_LOG(LogTemp,Display,TEXT("GENESIS_ROCK_SPRAY t=%.4f wet=%.3f force=%.4f count=%d used=%d"),
            Now,Wet,Force,Count,Drops.Num());
#endif
}

void USpindrift::ScatterFoot(const FVector& Point,const FVector& Travel,double Dust,double Droplets,bool Waterline)
{
    const FVector Across=FVector::UpVector^Travel;
    auto Range=[this](float A,float B){ return float(FootStream.FRandRange(A,B)); };
    // Reserve the last part of the shared pool for large strikes and breakers.
    const int32 Grains=FMath::RoundToInt(Dust*9.);
    const int32 Count=FMath::Min(Budget-64-Drops.Num(),Grains+FMath::RoundToInt(Droplets*(Waterline ? 4. : 15.)));
    for (int32 I=0;I<Count;++I)
    {
        const bool Dry=I<Grains;
        const FVector Offset=Across*Range(-6,6)+Travel*Range(-5,5)+FVector(0,0,2.);
        const FVector Kick=Travel*Range(-54,22)+Across*Range(-81,81)+FVector(0,0,Dry ? Range(21,54) : Range(48,156));
        FDrop& Drop=Drops.Add_GetRef({Point+Offset,Kick,-Range(0,.028f),Dry ? Range(.32f,.69f) : Range(.11f,.27f),
            Dry ? Range(2.8f,6.1f) : Range(.42f,1.04f),Dry ? .15f : .79f,Dry ? .18f : .09f,Range(-.2f,.2f),Dry,true});
        Drop.Dust=Dry;
    }
}

int32 USpindrift::StudioDust(const FVector& Point,const FVector& Travel,double Dust)
{
    if(!StudioFootOnly||Dust<=0.||Drops.Num()>=48)return 0;
    const int32 Before=Drops.Num();
    ScatterFoot(Point,Travel,FMath::Min(Dust,double(48-Before)/9.),0.);
    return Drops.Num()-Before;
}

void USpindrift::Prepare()
{
    TArray<int32> Indices;
    TArray<FVector2D> UV;
    for (int32 i=0;i<Budget;++i)
    {
        const int32 B=i*4;
        Indices.Append({B,B+2,B+1,B+1,B+2,B+3});
        UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(0,1),FVector2D(1,1)});
    }
    Positions.Init(FVector::ZeroVector,4*Budget);
    Colors.Init(FColor::Transparent,4*Budget);
    CreateMeshSection(0,Positions,Indices,{},UV,Colors,{},false);
}

void USpindrift::TickComponent(float Delta,ELevelTick Kind,FActorComponentTickFunction* Task)
{
    Super::TickComponent(Delta,Kind,Task);
    AIsland* Coast=Cast<AIsland>(GetOwner());
    const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
    if (FallWorld.IsValid() && (!Coast || Coast->WorldId!=FallWorld)) RetirePlunge(true);
    if (!Coast || !Coast->Ready || !Camera)
    {
        if (FallReach!=INDEX_NONE) RetirePlunge(false);
        return;
    }
    const auto* State=GetWorld()->GetGameState();
    const double Now=State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    // The walker mesh and ExplorerMotion have evaluated this frame's pose.
    // Place the ring before emitting the first sheet of droplets.
    if(!StudioFootOnly)Coast->UpdateWakes(Now,this);
    const FVector Wind(Coast->WindAt(Now),0.);
    const FVector Axis=Wind.GetSafeNormal2D();
    const FVector Crosswind=FVector::UpVector ^ Axis;
    const float Strength=FMath::SmoothStep(Coast->SprayOnset,FMath::Max(17.f,Coast->SprayOnset+4.f),float(Wind.Size()));
    const FVector Eye=Camera->GetCameraLocation();
    const FVector Forward=Camera->GetCameraRotation().Vector();
    const FVector Right=FRotationMatrix(Camera->GetCameraRotation()).GetUnitAxis(EAxis::Y);
    if(!StudioFootOnly)BreakOnRock(*Coast,Eye,Forward,Now);
    const float Shower=Coast->RainAt(Eye,Now);
    const float Light=Coast->HasFace() && (Shower>0.f || Wash.Active() || Drops.Num() || Strength>.005f || Flecks.Num() || Sources.Num())
        ? FMath::Clamp(Coast->ClimateAt(Now).Light/8.f,.04f,1.f) : 1.f;
    if(!StudioFootOnly)CarryFoam(*Coast,Eye,Forward,Delta,Now,Light);
    if (!StudioFootOnly&&(Shower>0.f || Raining))
        Rainfall(Eye,Forward,Wind,Shower,Coast->GustAt(Eye,Now,.15f),Light,Delta,Now);
    auto Rand=[&](float A,float B){return float(Stream.FRandRange(A,B));};
    if (!StudioFootOnly&&Strength>.005f && Coast->SprayDensity>0 && Now>=NextEmit)
    {
        const float Local=Coast->GustAt(Eye,Now,.35f);
        NextEmit=Now+Rand(.046f,.128f)*(1.26f-.54f*Local);
        int32 Bursts=0;
        const FVector Ahead=Forward.GetSafeNormal2D();
        const FVector Across=FVector::UpVector ^ Ahead;
        const int32 Limit=FMath::CeilToInt(Coast->SprayDensity*(1.f+4.f*Strength)*Rand(.48f,1.3f));
        const auto Outlet=Coast->NearbyOutflow(Eye,Now);
        const bool TryMouth=Outlet.Rate>0. && MouthStream.FRand()<Coast->MouthSpray;
        const double FirstSide=TryMouth && MouthStream.FRand()<.5f ? -1. : 1.;
        bool Released=false;
        for (int32 n=0;n<42 && Bursts<Limit && Drops.Num()<Budget-5;++n)
        {
            // Prefer the first few visible crest lines. Keep a few seeds
            // outside the view so spray can blow into the frame.
            const float R=Rand(600,3000);
            FVector Point=Eye+(n%4 && !Ahead.IsNearlyZero()
                ? Ahead+Across*Rand(-.85f,.85f) : FVector(Rand(-1,1),Rand(-1,1),0))*R;
            // Redirect at most two attempts, never the entire crest pass.
            // The first eligible shoulder wins this emission window.
            bool Shoulder=false;
            double Flank=0.;
            if (TryMouth && !Released && n<2)
            {
                Flank=(n==0 ? FirstSide : -FirstSide)*MouthStream.FRandRange(1.28f,2.58f);
                const double Out=MouthStream.FRandRange(1.f,5.f);
                const FVector Target(100.*(Outlet.X+Outlet.U*Out-Outlet.V*Flank),
                                     100.*(Outlet.Y+Outlet.V*Out+Outlet.U*Flank),
                                     Coast->GetActorLocation().Z);
                const FVector Relative=Target-Eye;
                if ((Relative|Forward)>130. && (Relative|Forward)>.48*Relative.Size())
                {
                    Point=Target;
                    Shoulder=true;
                }
            }
            const auto S=Coast->WaterAt(Point,Now);
            if (!S.Valid || S.IsCreek || S.MeanDepth<10.) continue;
            const float Rise=S.SurfaceZ-Coast->GetActorLocation().Z;
            if (Shoulder)
            {
                const float Lift=float(::Coast::BreakLift(Outlet,Point.X*.01,Point.Y*.01,
                    S.MeanDepth*.01,Rise*.01,S.ParticleVelocity.Z*.01));
                if (Lift<.07f || MouthStream.FRand()>.25f+.75f*Lift) continue;
                const FVector Cross(-Outlet.V,Outlet.U,0.);
                const FVector Seed(Point.X,Point.Y,S.SurfaceZ+3.);
                const FVector Carry(S.ParticleVelocity.X,S.ParticleVelocity.Y,0.);
                const int32 Number=FMath::Min(Budget-Drops.Num(),MouthStream.RandRange(6,10));
                auto Scatter=[&](float A,float B){return float(MouthStream.FRandRange(A,B));};
                for (int32 J=0; J<Number; ++J)
                {
                    const float Side=Scatter(-1.f,1.f);
                    const FVector Velocity=Carry*.65+Wind*Scatter(3.f,8.f)+Cross*(Side*86.)+
                        FVector::UpVector*(Scatter(135.f,266.f)*(.6f+.4f*Lift)+.38*S.ParticleVelocity.Z);
                    Drops.Add({Seed+Cross*(Side*13.),Velocity,-Scatter(0.f,.035f),Scatter(.19f,.41f),
                               Scatter(.62f,1.62f),Strength*(.34f+.45f*Lift),Scatter(.36f,.69f),.17f*Side,false,false,true});
                }
                ++Bursts;
                Released=true;
                if (FParse::Param(FCommandLine::Get(),TEXT("OutletSprayAudit")))
                    UE_LOG(LogTemp,Display,TEXT("GENESIS_BREAK_SPRAY t=%.4f side_m=%.2f rise_cm=%.2f up_cm_s=%.2f lift=%.3f count=%d used=%d"),
                        Now,Flank,Rise,S.ParticleVelocity.Z,Lift,Number,Drops.Num());
                continue;
            }
            const bool Shore=S.MeanDepth<155.;
            // Short shore wash and rising, compressed open-water crests.
            if (Shore ? Rise<-.2 : Rise<14. || S.ParticleVelocity.Z<0.) continue;
            const float Gust=Coast->GustAt(Point,Now,.35f);
            if (Rand(0,1)>.08f+Strength*.24f+Gust*.68f) continue;
            ++Bursts;
            const auto Air=::Coast::Air(float((Point|Axis)*.01),float((Point|Crosswind)*.01),float(Now-.35));
            const FVector Seed(Point.X,Point.Y,S.SurfaceZ+3.);
            const float Force=Strength*(.68f+.56f*Gust)*(Shore?.74f:1.f);
            const int32 Number=FMath::Min(Budget-Drops.Num(),Stream.RandRange(6,16)+int32(Gust*11.f));
            const float Spread=Rand(14,90);
            const float Lift=Rand(.78f,1.18f);
            const float Shear=.22f*Air.Eddy+.18f*Air.Ripple;
            for (int32 i=0;i<Number;++i)
            {
                const bool Mist=Rand(0,1)<.25f+.24f*Gust;
                const float Width=Mist ? Rand(3,13) : Rand(.55f,2.f);
                const FVector Velocity=Wind*Rand(5,19)+FVector(Rand(-84,84),Rand(-84,84),Rand(135,420)*Lift)*Force;
                const FVector P=Seed+Crosswind*Rand(-Spread,Spread)+Axis*Rand(-18,18);
                // Scatter the release time and carry. A single crest sheds
                // a fan of droplets instead of a line of identical puffs.
                Drops.Add({P,Velocity,-Rand(0,.105f),Mist ? Rand(.64f,1.22f) : Rand(.29f,.77f),Width,
                           Strength*(Mist?.085f:.86f),Rand(.59f,1.05f)+.22f*Gust,Shear+Rand(-.11f,.11f),Mist});
            }
        }
    }
    if (!Drops.Num() && !Wash.Active())
    {
        if (Active) SetMeshSectionVisible(0,false);
        Active=false;
        return;
    }
    if (!Positions.Num()) Prepare();
    if (!Active) SetMeshSectionVisible(0,true);
    Active=true;
    const double MistDrag=FMath::Exp(-4.7*Delta);
    const double LiftDrag=FMath::Exp(-1.8*Delta);
    const double DropDrag=FMath::Exp(-1.45*Delta);
    const FTransform& Transform=GetComponentTransform();
    int32 Count=0;
#if WITH_EDITOR
    // Keep particle history, wind and ordinary breaking spray identical in
    // the visibility control. Only omit the submitted mixing-edge quads.
    static const bool HideMouth=FParse::Param(FCommandLine::Get(),TEXT("OutletSprayAudit")) &&
                                FParse::Param(FCommandLine::Get(),TEXT("HideOutletSpray"));
    static const bool HideSteps=FParse::Param(FCommandLine::Get(),TEXT("StepBurst")) &&
                                FParse::Param(FCommandLine::Get(),TEXT("HideStepSpray"));
#endif
    // The strike is stamped at the end of this pose tick. Start its
    // release clock on the next interval, including after a capture hitch.
    for (auto& Sheet:Bows)
    {
        if (!Sheet.Pending || Sheet.Fresh) continue;
        const auto* Source=Sheet.Walker.Get();
        if (!Source) continue;
        const FVector Travel=Source->GetActorLocation()-Sheet.Start;
        if (Travel.SizeSquared()>175.*175.)
        {
            Sheet.Walker.Reset();
            continue;
        }
        const FVector& F=Sheet.Flow;
        const FVector& N=Sheet.Normal;
        Sheet.Previous=Sheet.Offset;
        Sheet.Age+=Delta;
        Sheet.Offset=FVector(Travel.X,Travel.Y,Coast::BowRise(Travel.X,Travel.Y,Sheet.Age,F.X,F.Y,F.Z,N.X,N.Y,N.Z));
    }
    int32 Released=0,Cancelled=0;
    for (int32 i=Drops.Num()-1;i>=0;--i)
    {
        FDrop& D=Drops[i];
        if (D.BowSlot)
        {
            FBow& Sheet=Bows[D.BowSlot-1];
            if (Sheet.Fresh) continue;
            // Never drag a queued droplet along a teleport or shore return.
            if (!Sheet.Walker.IsValid())
            {
                --Sheet.Pending;
                ++Cancelled;
                Drops.RemoveAtSwap(i,1,EAllowShrinking::No);
                continue;
            }
        }
        D.Age+=Delta;
        if (D.Age<=0.) continue;
        const float Flight=FMath::Min(D.Age,Delta);
        if (D.BowSlot)
        {
            FBow& Sheet=Bows[D.BowSlot-1];
            --Sheet.Pending;
            D.BowSlot=0;
            ++Released;
            D.P+=FMath::Lerp(Sheet.Previous,Sheet.Offset,1.f-Flight/Delta);
        }
        const float T=D.Age/D.Life;
        if (T>=1 || D.P.Z<Coast->GetActorLocation().Z-60.)
        {
            Drops.RemoveAtSwap(i,1,EAllowShrinking::No);
            continue;
        }
        // Fine mist picks up wind sooner and settles more slowly.
        // Integrate drag over the whole frame, including a long capture
        // frame. Mist lifts above the wave as it picks up horizontal speed.
        const FVector Drift=(Wind+Crosswind*(D.Shear*Wind.Size()))*(D.Mist?58.:34.)*D.Carry;
        const double RestZ=D.Mist ? -165./1.8 : -980./1.45;
        const FVector Relative(D.V.X-Drift.X,D.V.Y-Drift.Y,0.);
        const double Vertical=D.V.Z-RestZ;
        const double Retain=Flight<Delta ? FMath::Exp(-Flight*(D.Mist?4.7:1.45)) : (D.Mist ? MistDrag : DropDrag);
        const double Lift=Flight<Delta ? FMath::Exp(-Flight*(D.Mist?1.8:1.45)) : (D.Mist ? LiftDrag : DropDrag);
        D.P+=Drift*Flight+Relative*((1.-Retain)/(D.Mist?4.7:1.45));
        D.P.Z+=RestZ*Flight+Vertical*((1.-Lift)/(D.Mist?1.8:1.45));
        D.V=Drift+Relative*Retain;
        D.V.Z=RestZ+Vertical*Lift;
        if(StudioFootOnly&&D.Dust){
            double Floor=0.;
            const auto Frame=Coast->GetActorTransform();const FVector Local=Frame.InverseTransformPosition(D.P);
            if(!Coast->SampleGround(D.P,Floor,Now,nullptr)||D.P.Z<Frame.TransformPosition(FVector(Local.X,Local.Y,Floor)).Z){
                Drops.RemoveAtSwap(i,1,EAllowShrinking::No);continue;
            }
        }
#if WITH_EDITOR
        if (HideMouth && D.MouthStrike) continue;
        if (HideSteps && D.CreekStrike) continue;
#endif
        const float Size=D.Size*(D.Mist ? 1.f+1.6f*T : 1.f);
        const float Fade=FMath::SmoothStep(0.f,.13f,T)*(1.f-FMath::SmoothStep(.22f,1.f,T));
        // Stretch each wisp along the projected flight path. Streaks shorten
        // when the wind blows directly at the observer.
        const FVector Projected=D.V-Forward*(D.V|Forward);
        const double Speed=Projected.Size();
        const FVector Along=Speed>1. ? Projected/Speed : Right;
        const double Stretch=FMath::Min(1.,Speed/560.);
        const FVector P=Transform.InverseTransformPosition(D.P);
        const FVector X=Transform.InverseTransformVector(Along*Size*(1.+Stretch));
        const FVector Y=Transform.InverseTransformVector((Forward ^ Along)*Size*(.78-.39*Stretch));
        // Let thin veils blend with the distant hillside. Very close
        // droplets fade away instead of covering the observer's view.
        const float EyeDepth=float((D.P-Eye)|Forward);
        const float NearFade=D.CreekStrike ? FMath::SmoothStep(38.f,145.f,EyeDepth)
                                          : FMath::SmoothStep(80.f,350.f,EyeDepth);
        // Dry grains use the mist flight model, but the spray material is
        // emissive. Keep soil visible through dust on a shaded trail.
        const float Tint=Light*(D.Dust ? .06f : D.Mist ? .56f : D.CreekStrike ? .55f : 1.f);
        const FColor C=FLinearColor(Tint*(D.Dust ? .79f : .82f),Tint*(D.Dust ? .54f : .91f),
            Tint*(D.Dust ? .31f : 1.f),D.Opacity*Fade*NearFade).ToFColor(false);
        for (int j=0;j<4;++j)
        {
            Positions[Count]=P+(j&1 ? X:-X)+(j&2 ? Y:-Y);
            Colors[Count++]=C;
        }
    }
    for (auto& Sheet:Bows) Sheet.Fresh=false;
#if WITH_EDITOR
    BowReleased+=Released;
    BowCancelled+=Cancelled;
#endif
    static const bool ReportBow=FParse::Param(FCommandLine::Get(),TEXT("WadeTest"));
    if (ReportBow && (Released || Cancelled))
        UE_LOG(LogTemp,Display,TEXT("GENESIS_BOW frame=%llu released=%d cancelled=%d"),
            static_cast<unsigned long long>(GFrameCounter),Released,Cancelled);
    // Collapse unused quads so they cannot rasterize or extend bounds
    // back to the previous camera after a cut.
    if (Wash.Active()) Wash.Draw(*Coast,Now,Delta,Eye,Forward,Right,Wind,Light,Transform,Positions,Colors,Count);
    for (int j=Count;j<Colors.Num();++j)
    {
        Positions[j]=Positions[0];
        Colors[j]=FColor::Transparent;
    }
    UpdateMeshSection(0,Positions,{}, {},Colors,{});
    if (Now-LastLog>=1. && FParse::Param(FCommandLine::Get(),TEXT("WindMotion")))
    {
        LastLog=Now;
        UE_LOG(LogTemp,Display,TEXT("GENESIS_SPRAY count=%d wind=%.2f"),Count/4,Wind.Size());
    }
}
