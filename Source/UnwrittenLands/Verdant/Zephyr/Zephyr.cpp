#include "Zephyr.h"
#include "TrunkAir.h"
#include "CoreGlobals.h"
#include "../WoodlandDisplay.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../../Landscape/LivingLandscape.h"
#endif
#include "WaterLanding.h"
#include "GoldenAir.h"
#include "../../Radiance/ForestSun.h"
#include "Underlight.h"
#include "../../Horizon.h"
#include "GroundContactUE.h"
#include "../../Atmosphere/LivingField.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

namespace Verdant::Zephyr
{
static V LocalVector(FVector Vector) {return {Vector.X,Vector.Y,Vector.Z};}
static FVector Native(V P) {return {P.X,P.Y,P.Z};}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
static bool BranchTrace()
{
    static const bool Enabled=Wildwood::ReviewLayer(TEXT("ZephyrBranch")) &&
        Wildwood::ReviewLayer(TEXT("ZephyrAudit")) && Wildwood::ReviewLayer(TEXT("ZephyrSight"));
    return Enabled;
}

static void TraceFall(const Flake& F,unsigned Slot,Phase Before,V Incoming,const Surface& Hit,
                      const Biosphere::Woodland::Canopy& Stand,Profiles Seats,double Dt)
{
    if (!WaterLanding::Natural(F)) return;
    if (F.Age<=Dt+1.e-7 && F.CrownRow<Seats.size())
    {
        const auto Tree=Stand.Parent(F.CrownRow);
        if (!Tree || Tree->Id!=F.Parent) return;
        const Branch Source{*Tree,Seats[F.CrownRow],F.CrownRow};
        if (!Source.Matched()) return;
        const auto& Model=Arbor::ShedPoints::Forms[Source.Profile];
        if ((RestPoint(*Tree,Model.Seats[F.CrownSeat-1])-F.Anchor).Squared()>1.e-16) return;
        UE_LOG(LogTemp,Display,TEXT("ZEPHYR_CROWN tick=%llu slot=%u parent=%llu kind=%d form=%u mesh=%s seat=%d row=%u tree=%.8f,%.8f,%.8f,%.8f,%.8f xyz=%.8f,%.8f,%.8f"),
            GFrameCounter,Slot,uint64(F.Parent),int(F.Type),unsigned(Tree->Form),UTF8_TO_TCHAR(Model.Mesh),
            int(F.CrownSeat),F.CrownRow,Tree->X,Tree->Y,Tree->Z,Tree->Scale,Tree->Yaw,F.Anchor.X,F.Anchor.Y,F.Anchor.Z);
    }
    UE_LOG(LogTemp,Display,TEXT("ZEPHYR_FALL tick=%llu slot=%u parent=%llu kind=%d age=%.7f prior=%d phase=%d xyz=%.7f,%.7f,%.7f incoming=%.7f,%.7f,%.7f creek=%d height=%.7f depth=%.7f current=%.7f,%.7f velocity=%.7f,%.7f fold=%d"),
        GFrameCounter,Slot,uint64(F.Parent),int(F.Type),F.Age,int(Before),int(F.State),F.P.X,F.P.Y,F.P.Z,
        Incoming.X,Incoming.Y,Incoming.Z,int(Hit.WoodedBank),Hit.Height,Hit.Depth,
        Hit.Current.X,Hit.Current.Y,F.Velocity.X,F.Velocity.Y,int(F.WetFold));
}
#endif

struct FLocal
{
    // Sample only the same signed floor, live water and weather used
    // at this point. Time and the island transform are shared by the batch.
    static std::optional<Surface> Contact(const AIsland& Island,const FTransform& Pose,V P,double Time)
    {
        const FVector Point=Pose.TransformPosition(Native(P)*100.);
        double FloorCm;
        FVector Normal=FVector::UpVector;
        FCoastalWater Flow{};
        if (!Island.SampleGround(Point,FloorCm,Time,&Flow,nullptr,&Normal)) return {};
        const V BedNormal=LocalVector(Normal);
        const double FloorWorldZ=Pose.TransformPosition(FVector(P.X*100.,P.Y*100.,FloorCm)).Z;
        const bool Wet=Flow.Valid && Flow.SurfaceZ>FloorWorldZ;
        double Height=FloorCm*.01;
        V Current{};
        if (Wet)
        {
            Height=Pose.InverseTransformPosition(FVector(Point.X,Point.Y,Flow.SurfaceZ)).Z*.01;
            Normal=Pose.InverseTransformVectorNoScale(Flow.Normal);
            Current=LocalVector(Pose.InverseTransformVectorNoScale(Flow.ParticleVelocity))*.01;
        }
        static const bool StockBank=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrOldBank"));
        return Surface{Height,LocalVector(Normal),Current,Wet,Island.GustAt(Point,Time),Island.RainAt(Point,Time),
                       Wet && Flow.IsCreek,Wet ? .01*(Flow.SurfaceZ-FloorWorldZ) : 0.,
                       Wet && Flow.IsCreek && Island.Recipe.BankEdition==1 && !StockBank,BedNormal};
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    using FlowerOwner=TWeakObjectPtr<UProceduralMeshComponent>;
    TUniquePtr<Lupines<FlowerOwner>> Buds;

    static TSharedPtr<FLocal>& Handle(AIsland& Island){return Island.ZephyrLocal;}

    Bud NextBloom(V Eye,double Dt)
    {
        if (!Buds) return {};
        const auto Registered=[](const FlowerOwner& Patch)
        {
            const auto* Mesh=Patch.Get();
            return Mesh && Mesh->IsRegistered() && Mesh->IsVisible();
        };
        for (auto& Particle:Drift.Slots)
        {
            if (!Particle.Active() || Particle.Type!=Kind::Bee) continue;
            if (!Buds->Valid(Particle.Bloom,Registered) || (Particle.Anchor-Eye).Squared()>36.) Particle={};
            return {};
        }
        if (Ambient.Delay>Dt || Ambient.Step.Speed>0.) return {};
        return Buds->Nearest(Eye,Registered);
    }
#endif

    FGroundContact Ground;
    Pool Drift;
    Underlight Ambient;
    FGuid World;
    uint64 Signature{};
    FTransform Pose=FTransform::Identity;
    TWeakObjectPtr<UProceduralMeshComponent> Batch;
    TArray<FVector> Points,Normals;
    TArray<FColor> Colors;
    int32 Capacity{};
#if UE_BUILD_DEVELOPMENT
    // Private matched replay of already-existing natural airborne matter.
    Pool CueCold{},CueWarm{};int32 CueStage=0;FVector CueCamera{};FRotator CueAim{};int32 CueBudget=0;
#endif

    void Render(AIsland& Island,UMaterialInterface* Material,int32 Budget,V Eye,FStats& Stats,const APlayerCameraManager& View,
                TrunkAir::Motion Motion,const Terra::Valley::World& Valley,
                const Biosphere::Woodland::Canopy& Stand)
    {
        auto* Mesh=Batch.Get();
        const int32 Count=Budget*Stride;
        Points.SetNumUninitialized(Count);
        Normals.SetNumUninitialized(Count);
        Colors.SetNumUninitialized(Count);
        int32 N=0;
        const DrawList Draw(Drift,Eye,unsigned(Budget));
        Stats.Visible=int32(Draw.Count);
        Sunbeam Beam;
        Beam.Strength=0.;
        if (const auto* Key=Island.Sun.Get(); Key && Key->IsVisible() && Draw.Count)
        {
            Beam.Toward=LocalVector(Pose.InverseTransformVectorNoScale(-Key->GetForwardVector()));
            Beam.Strength=Coast::Ramp(.05,.17,Beam.Toward.Z)*Coast::Ramp(.05,6.,Key->Intensity);
        }
#if WITH_EDITOR
        static const bool Measure=FParse::Param(FCommandLine::Get(),TEXT("ZephyrAudit")) &&
                                  FParse::Param(FCommandLine::Get(),TEXT("ZephyrSight"));
        Framing Lens;
        unsigned InAir=0,OnWater=0,AtRest=0;
        if (Measure || (Motion.Observed && Motion.Observed->Sliding))
        {
            const auto Aim=View.GetCameraRotation().Quaternion();
            const auto Axis=[&](FVector Basis){return LocalVector(Pose.InverseTransformVectorNoScale(Aim.RotateVector(Basis)));};
            Lens={Eye,Axis(FVector::ForwardVector),Axis(FVector::RightVector),Axis(FVector::UpVector),
                  std::tan(View.GetFOVAngle()*Tau/720.)};
        }
#endif
        static const bool Requested=::Radiance::ForestSun::Extra(TEXT("RadianceAir")) &&
            !FParse::Param(FCommandLine::Get(),TEXT("NoRadianceAir"));
        const unsigned AirBudget=Requested && Island.IsWildwood() && Island.GetNetMode()==NM_Standalone ? unsigned(Budget) : 0u;
        const auto Direct=Beam;
        for (unsigned Index=0;Index<Draw.Count;++Index)
        {
            const auto& Item=Draw.Items[Index];
            const auto& Particle=Drift.Slots[Item.Slot];
            if (Motion.Site) Beam=Motion.Filter(Particle,Direct);
            auto& Kinds=Particle.State==Phase::Air ? Stats.AirKinds :
                        Particle.State==Phase::Float ? Stats.WaterKinds : Stats.RestKinds;
            Kinds|=1u<<unsigned(Particle.Type);
            const auto Light=GoldenAir::At(Particle,AirBudget,
                [&](double X,double Y){return Stand.At(Valley,X,Y);});
            const auto Fan=Light.Draw(Particle,Item.Scale,Beam,Eye);
#if !UE_BUILD_SHIPPING
            static const bool WitnessAir=FParse::Param(FCommandLine::Get(),TEXT("ZephyrAudit")) &&
                FParse::Param(FCommandLine::Get(),TEXT("ZephyrSight"));
            if (WitnessAir && GoldenAir::Eligible(Particle))
                UE_LOG(LogTemp,Display,TEXT("ZEPHYR_AIRLIGHT tick=%llu slot=%u kind=%d budget=%u material=%s age=%.6f xyz=%.6f,%.6f,%.6f source=%.5f here=%.5f key=%.5f mm=%.5f fade=%.5f"),
                    GFrameCounter,Item.Slot,int(Particle.Type),AirBudget,*GetNameSafe(Material),
                    Particle.Age,Particle.P.X,Particle.P.Y,Particle.P.Z,Particle.SunAccess,
                    Light.Sun,Beam.Strength,1000.*Particle.Length*Light.Scale(Particle,Beam),Item.Scale);
#endif
#if WITH_EDITOR
#if UE_BUILD_DEVELOPMENT
            if (Particle.WetFold && Particle.Age==Particle.Landed && Particle.Length>Stats.LeafLength &&
                Wildwood::ReviewLayer(TEXT("ZephyrLeafRing")))
            {
                const FVector Impact=Pose.TransformPosition(Native(Particle.P)*100.)*.01;
                const FVector Speed=Pose.TransformVectorNoScale(Native(Particle.Velocity));
                Stats.LeafParent=Particle.Parent;
                Stats.LeafSlot=Item.Slot;
                Stats.LeafXY=FVector2D(Impact);
                Stats.LeafVelocity=FVector2D(Speed);
                Stats.LeafLength=Particle.Length;
            }
#endif
            if (Motion.Observed && Beam.Strength<Direct.Strength)
            {
                const auto Unshadowed=Light.Amount>0. ? Light.Draw(Particle,Item.Scale,Direct,Eye) :
                    Blade(Particle,Item.Scale,Direct);
                const auto Color8=[](const V& C)
                {
                    return FLinearColor(float(C.X),float(C.Y),float(C.Z),0.f).ToFColor(false);
                };
                for (unsigned I=0;I<Fan.size();++I)
                    if (Color8(Fan[I].RGB)!=Color8(Unshadowed[I].RGB))
                    {
                        ++Motion.Observed->ChangedFans;
                        break;
                    }
            }
            if (Motion.Observed && Motion.Observed->Sliding)
            {
#if UE_BUILD_DEVELOPMENT
                const unsigned Before=Motion.Observed->Framed;
#endif
                Motion.Observed->ObserveFan(Particle,Fan,Lens,Motion.Site);
#if UE_BUILD_DEVELOPMENT
                // Identify the exact airborne particle across two camera passes.
                // Keep this independent of the creek-only landing trace.
                if (Motion.Observed->Framed>Before && Particle.CrownSeat && Particle.CrownSeat<=4 &&
                    !Particle.ArrivedByWater && !Particle.Lifted && Wildwood::ReviewLayer(TEXT("ZephyrBarkFilm")))
                {
                    UE_LOG(LogTemp,Display,TEXT("ZEPHYR_BARK_FILM tick=%llu slot=%u parent=%llu kind=%d row=%u seat=%d age=%.8f anchor=%.8f,%.8f,%.8f xyz=%.8f,%.8f,%.8f length=%.8f scale=%.7f"),
                        GFrameCounter,Item.Slot,uint64(Particle.Parent),int(Particle.Type),Particle.CrownRow,
                        int(Particle.CrownSeat),Particle.Age,Particle.Anchor.X,Particle.Anchor.Y,Particle.Anchor.Z,
                        Particle.P.X,Particle.P.Y,Particle.P.Z,Particle.Length,Item.Scale);
                }
#endif
            }
            if (Measure && Lens.Contains(Fan))
            {
                auto& Framed=Particle.State==Phase::Air ? InAir : Particle.State==Phase::Float ? OnWater : AtRest;
                Framed|=1u<<unsigned(Particle.Type);
#if UE_BUILD_DEVELOPMENT
                if (BranchTrace() && Island.Recipe.BankEdition==1 && WaterLanding::Natural(Particle))
                    UE_LOG(LogTemp,Display,TEXT("ZEPHYR_BRANCH_VIEW tick=%llu slot=%u parent=%llu kind=%d age=%.7f scale=%.7f low_mm=%.7f"),
                        GFrameCounter,Item.Slot,uint64(Particle.Parent),int(Particle.Type),Particle.Age,Item.Scale,
                        1000.*WaterLanding::Low(Fan,Particle.P,Particle.Up));
#endif
                if (Particle.ArrivedByWater && Island.Recipe.BankEdition==1)
                    UE_LOG(LogTemp,Display,TEXT("ZEPHYR_BANK tick=%llu parent=%llu slot=%u kind=%d age=%.5f xy=%.5f,%.5f floating=%d"),
                        GFrameCounter,uint64(Particle.Parent),Item.Slot,int(Particle.Type),Particle.Age,
                        Particle.P.X,Particle.P.Y,int(Particle.State==Phase::Float));
            }
#endif
            for (const auto& Vertex:Fan)
            {
                Points[N]=Native(Vertex.Point)*100.;
                Normals[N]=Native(Vertex.Normal);
                const auto& C=Vertex.RGB;
                // M_WildPlumage uses alpha for emissive intensity.
                Colors[N]=FLinearColor(float(C.X),float(C.Y),float(C.Z),0.f).ToFColor(false);
                ++N;
            }
        }
#if WITH_EDITOR
        if (Measure)
            UE_LOG(LogTemp,Display,TEXT("ZEPHYR_SIGHT air=%x water=%x rest=%x"),InAir,OnWater,AtRest);
#endif
        if (!N)
        {
            if (Mesh && Mesh->IsVisible()) Mesh->SetVisibility(false);
            return;
        }
        // Collapse unused fans into an existing point to keep bounds local.
        for (;N<Count;++N)
        {
            Points[N]=Points[0];
            Normals[N]=FVector::UpVector;
            Colors[N]=FColor(0,0,0,0);
        }
        if (!Mesh)
        {
            Mesh=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient);
            Mesh->SetupAttachment(Island.GetRootComponent());
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetGenerateOverlapEvents(false);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(false);
            Mesh->bUseAsOccluder=false;
            Mesh->RegisterComponent();
            Batch=Mesh;
            Capacity=0;
        }
        if (Mesh->GetMaterial(0)!=Material) Mesh->SetMaterial(0,Material);
        if (Capacity!=Budget)
        {
            TArray<int32> Triangles;
            Triangles.Reserve(3*Budget*Rim);
            for (int32 Base=0;Base<Count;Base+=Stride)
            for (int32 K=0;K<Rim;++K)
            {
                Triangles.Add(Base);
                Triangles.Add(Base+1+(K+1)%Rim);
                Triangles.Add(Base+1+K);
            }
            Mesh->CreateMeshSection(0,Points,Triangles,Normals,{},Colors,{},false);
            Capacity=Budget;
        }
        else Mesh->UpdateMeshSection(0,Points,Normals,{},Colors,{});
        if (!Mesh->IsVisible()) Mesh->SetVisibility(true);
        Stats.SubmittedTriangles=Budget*Rim;
    }
};

void Bloom(AIsland& Island,UProceduralMeshComponent* Mesh,FVector BudLocalCm)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool Trial=FParse::Param(FCommandLine::Get(),TEXT("ZephyrBlooms"));
    if (!Trial || Island.GetNetMode()!=NM_Standalone || !IsValid(Mesh) || Mesh->GetOwner()!=&Island ||
        !Mesh->IsRegistered() || !Mesh->IsVisible() || BudLocalCm.ContainsNaN()) return;
    auto& Local=FLocal::Handle(Island);
    if (!Local)
    {
        const auto* Stand=Island.ReadyCanopy();
        if (!Stand) return;
        Local=MakeShared<FLocal>();
        Local->World=Island.WorldId;
        Local->Signature=Stand->Snapshot();
        Local->Pose=Island.GetActorTransform();
    }
    if (Local->World!=Island.WorldId) return;
    if (!Local->Buds) Local->Buds=MakeUnique<Lupines<FLocal::FlowerOwner>>();
    Local->Buds->Add(LocalVector(BudLocalCm)*.01,FLocal::FlowerOwner(Mesh));
#endif
}

void Release(TSharedPtr<FLocal>& Local)
{
    if (!Local) return;
    Local->Ground.Release();
    if (auto* Batch=Local->Batch.Get()) Batch->DestroyComponent();
    Local.Reset();
}

void Brush(const TSharedPtr<FLocal>& Local,FVector PointCm,FVector Heading,double Pressure)
{
    if (!Local || PointCm.ContainsNaN() || Heading.ContainsNaN()) return;
    Local->Drift.Brush(LocalVector(Local->Pose.InverseTransformPosition(PointCm))*.01,
                       LocalVector(Local->Pose.InverseTransformVectorNoScale(Heading)),Pressure);
}

unsigned Plant(AIsland& Island,const TSharedPtr<FLocal>& Local,FVector PointCm,FVector Heading,double SpeedCmS,double Landing,double DepthCm,double SoleWetness,double Time)
{
    if (!Local || PointCm.ContainsNaN() || Heading.ContainsNaN() || !FMath::IsFinite(SpeedCmS) ||
        !(DepthCm<=0. && SoleWetness>=0.)) return 0;
    const auto Point=LocalVector(Local->Pose.InverseTransformPosition(PointCm))*.01;
    const auto Axis=LocalVector(Local->Pose.InverseTransformVectorNoScale(Heading).GetSafeNormal2D());
    if (Axis.Squared()<.99 || std::abs(Point.X)>=512. || std::abs(Point.Y)>=512.) return 0;
    const int32 Before=Local->Ground.Active.Num();
    const unsigned Snaps=Local->Ground.Plant(Island,PointCm,Heading,SpeedCmS,Landing,FMath::Max(SoleWetness,double(Island.GroundWetness(Time))),Island.RainAt(PointCm,Time),DepthCm,Time);
    const auto Moved=Local->Drift.Plant(Point,Axis,.01*SpeedCmS,DepthCm,SoleWetness);
    if (Before==Local->Ground.Active.Num() && !Moved.Leaves && SoleWetness<.48) Local->Ambient.Queue({Point,Axis,.01*SpeedCmS});
#if WITH_EDITOR
    static const bool AuditPlant=FParse::Param(FCommandLine::Get(),TEXT("ZephyrAudit"));
    if (AuditPlant) UE_LOG(LogTemp,Display,TEXT("ZEPHYR_PLANT speed=%.2f leaves=%u scatter=%u ground=%d brittle=%u"),
        SpeedCmS,Moved.Leaves,Moved.Insects,Local->Ground.Active.Num()-Before,Snaps);
#endif
    return Snaps;
}

FStats Update(TSharedPtr<FLocal>& Local,AIsland& Island,double Time,float DeltaSeconds,
              UMaterialInterface* Material,int32 VisibleBudget,const TArray<uint8>& SeatProfiles)
{
    FStats Stats;
    const double Start=FPlatformTime::Seconds();
    const auto* Stand=Island.ReadyCanopy();
    const auto* View=Stand && IsValid(Material) && VisibleBudget>0 && Island.GetNetMode()!=NM_DedicatedServer
        ? UGameplayStatics::GetPlayerCameraManager(&Island,0) : nullptr;
    const auto* Valley=Island.ReadyValley();
    if (!View || !Valley || !FMath::IsFinite(Time) || View->GetCameraLocation().ContainsNaN())
    {
        Release(Local);
        return Stats;
    }
    if (Local && (Local->World!=Island.WorldId || Local->Signature!=Stand->Snapshot())) Release(Local);
    if (!Local)
    {
        Local=MakeShared<FLocal>();
        Local->World=Island.WorldId;
        Local->Signature=Stand->Snapshot();
    }
    if (!(DeltaSeconds>0.f)) return Stats;
    Local->Ground.Tick(DeltaSeconds,View->GetCameraLocation());
    const FTransform& Pose=Island.GetActorTransform();
    Local->Pose=Pose;
    const FVector Camera=View->GetCameraLocation();
    const V Eye=LocalVector(Pose.InverseTransformPosition(Camera))*.01;
    const FVector2D Wind=Island.WindAt(Time);
    Breeze Air{LocalVector(Pose.InverseTransformVectorNoScale(FVector(Wind,0.))),
                     Island.GustAt(Camera,Time),Island.RainAt(Camera,Time),Island.GroundWetness(Time)};
    // Existing horizontal/gust motion is untouched. One local authoritative
    // query supplies signed vertical motion for nearby real airborne matter.
    const auto Field=Island.SampleAtmosphere(Camera);
    if(Field.Valid&&Field.TerrainAvailable){Air.VerticalMs=Field.Wind.z;Air.VerticalOrigin=Eye;}
    const auto Contact=[&](V P)->std::optional<Surface>
    {
        return FLocal::Contact(Island,Pose,P,Time);
    };
    const auto Daylight=[&]()
    {
        const auto Sky=Island.ClimateAt(Time);
        return Sky.Elevation>3.f && Sky.Light>0.f;
    };
    const Profiles Seats(SeatProfiles.GetData(),static_cast<std::size_t>(SeatProfiles.Num()));
    Bud Flower;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Flower=Local->NextBloom(Eye,DeltaSeconds);
#endif
    const auto AmbientStats=Local->Ambient.Advance(Local->Drift,*Valley,*Stand,Seats,Eye,Air,
                                                   DeltaSeconds,Contact,Daylight,Island.RegionalProfiles(),Flower);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool BankAudit=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrAudit"));
    if (BankAudit && Island.Recipe.BankEdition==1 && AmbientStats.IncomingParent)
    {
        for (unsigned Slot=0;Slot<Local->Drift.Slots.size();++Slot)
        {
            const auto& Incoming=Local->Drift.Slots[Slot];
            if (Incoming.Age==0. && Incoming.ArrivedByWater && Incoming.Parent==AmbientStats.IncomingParent)
                UE_LOG(LogTemp,Display,TEXT("ZEPHYR_INCOMING tick=%llu parent=%llu slot=%u kind=%d xy=%.5f,%.5f current=%.5f,%.5f"),
                    GFrameCounter,uint64(Incoming.Parent),Slot,int(Incoming.Type),Incoming.P.X,Incoming.P.Y,
                    Incoming.Velocity.X,Incoming.Velocity.Y);
        }
    }
#endif
    TrunkAir::Motion Motion{};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool CheckGap=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrTrunkAir"));
    TrunkAir::Borrow Trunk{};
    TrunkAir::Effect Effect{};
    static const bool Witness=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrStormWitness"));
    if (CheckGap && Island.GetNetMode()==NM_Standalone && Island.GetWorld())
    {
        const auto* Forest=Island.GetWorld()->GetSubsystem<ULivingLandscape>();
        if (Forest && Forest->StormAir(Island,FVector(Eye.X,Eye.Y,Eye.Z),Trunk))
            Motion.Site=Trunk.For(static_cast<AActor*>(&Island),GFrameCounter,Stand->Snapshot());
        static const bool CatchLeaves=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrLeafSlide"));
        static const bool FitLeaves=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrLeafFit"));
        Motion.CatchLeaves=Motion.Site && CatchLeaves;
        Motion.FitLeaves=Motion.CatchLeaves && FitLeaves;
        if (Motion.Site && Witness) Motion.Observed=&Effect;
    }
#endif
    const auto Support=[&](Flake& Particle,const Surface& Hit)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        const auto Before=Particle.State;
        const V Incoming=Particle.P;
        static const bool Snap=Wildwood::ReviewLayer(TEXT("ZephyrSnap"));
        if (Snap) Wrack::Settle(Particle,Hit);
        else
#endif
        WaterLanding::Settle(Particle,Hit);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (BranchTrace() && Island.Recipe.BankEdition==1)
            TraceFall(Particle,unsigned(&Particle-Local->Drift.Slots.data()),Before,Incoming,Hit,*Stand,Seats,
                      std::min(double(DeltaSeconds),1./15.));
        if (BankAudit && Hit.WoodedBank && Particle.Active() && Particle.Parent && Particle.Type<=Kind::Twig &&
            Particle.State!=Before && (Particle.State==Phase::Rest || Before==Phase::Rest))
            UE_LOG(LogTemp,Display,TEXT("ZEPHYR_STRAND tick=%llu parent=%llu kind=%d age=%.5f xy=%.5f,%.5f pinned=%d depth_mm=%.5f current=%.5f,%.5f velocity=%.5f,%.5f"),
                GFrameCounter,uint64(Particle.Parent),int(Particle.Type),Particle.Age,Particle.P.X,Particle.P.Y,
                int(Particle.State==Phase::Rest),Hit.Depth*1000.,Hit.Current.X,Hit.Current.Y,
                Particle.Velocity.X,Particle.Velocity.Y);
#endif
    };
    const auto FrameStats=Motion.Site ?
        Local->Drift.Advance(*Stand,Seats,Eye,Air,DeltaSeconds,Contact,Motion,Support) :
        Local->Drift.Advance(*Stand,Seats,Eye,Air,DeltaSeconds,Contact,&Verdant::Zephyr::Move,Support);
    Stats.ParentReads=int32(FrameStats.Reads+AmbientStats.Reads);
    Stats.Emitted=int32(FrameStats.Emitted+AmbientStats.Emitted);
    Stats.Contacts=int32(FrameStats.Queries+AmbientStats.Queries);
    Stats.Alive=int32(FrameStats.Alive);
    Stats.Resting=int32(FrameStats.Resting);
    Stats.Floating=int32(FrameStats.Floating);
    Local->Render(Island,Material,FMath::Min(VisibleBudget,int32(Pool::Budget)),Eye,Stats,*View,Motion,*Valley,*Stand);
#if UE_BUILD_DEVELOPMENT
    static const bool CueAudit=[](){FString Mode,Dir;const auto* Args=FCommandLine::Get();
        return FApp::IsUnattended()&&FParse::Param(Args,TEXT("GenesisPackageSmoke"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
            FParse::Value(Args,TEXT("GenesisKestrelProbe="),Mode)&&Mode==TEXT("LivingThermalCues")&&FParse::Value(Args,TEXT("UserDir="),Dir)&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Kestrel-"));}();
    if(CueAudit&&Local->CueStage==0&&GFrameCounter%30==0&&IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("LivingAirCue-ready.txt")))){
        const int32 Budget=FMath::Min(VisibleBudget,int32(Pool::Budget));const DrawList Draw(Local->Drift,Eye,unsigned(Budget));
        unsigned Fine=0;for(unsigned I=0;I<Draw.Count;++I){const auto& F=Local->Drift.Slots[Draw.Items[I].Slot];if(F.State==Phase::Air&&(F.Type==Kind::Pollen||F.Type==Kind::Dust||F.Type==Kind::Tuft)&&(F.P-Eye).Squared()<25.)++Fine;}
        if(Fine){
            auto Snapshot=Island.SampleEnvironment(Camera);Atmosphere::Result Cold{},Warm{};
            for(double Offset:{120.,240.,360.,480.,600.}){
                auto Heat=Snapshot;Heat.ServerSeconds+=Offset;Heat.Wind=Island.WindAt(Heat.ServerSeconds);Heat.Gust=Island.GustAt(Camera,Heat.ServerSeconds);
                Heat.Climate=Island.ClimateAt(Heat.ServerSeconds);Heat.Climate.Elevation=70.f;Heat.Climate.CloudCover=-1.f;Heat.Wetness=0.;
                auto NoHeat=Heat;NoHeat.Climate.Elevation=-10.f;
                const auto H=Island.SampleAtmosphere(Camera,Heat),L=Island.SampleAtmosphere(Camera,NoHeat);
                if(H.Valid&&L.Valid&&H.ThermalMs>=.20&&H.ThermalMs<=1.0&&H.Wind.z>.1&&H.Wind.z>L.Wind.z+.1&&std::abs(H.RidgeMs-L.RidgeMs)<.001&&std::abs(H.ThermalMs-L.ThermalMs)>.2){Warm=H;Cold=L;break;}
            }
            if(Warm.Valid&&Cold.Valid){
                Local->CueCold=Local->Drift;Local->CueWarm=Local->Drift;Breeze Low=Air,High=Air;Low.VerticalMs=Cold.Wind.z;High.VerticalMs=Warm.Wind.z;Low.VerticalOrigin=High.VerticalOrigin=Eye;
                // Same initial physical slots, same timestep, support facts,
                // drift and gust. No particles spawned, no flight state touched.
                const auto Replay=[&](Pool& P,Breeze B){for(int Step=0;Step<60;++Step)for(auto& F:P.Slots)if(F.Active()){Move(F,B,1./60.);if(F.Active()){if(auto Hit=Contact(F.P))WaterLanding::Settle(F,*Hit);else F={};}}};
                Replay(Local->CueCold,Low);Replay(Local->CueWarm,High);
                unsigned Matched=0;double Delta=0.;for(unsigned I=0;I<Draw.Count;++I){const unsigned Slot=Draw.Items[I].Slot;const auto& A=Local->CueCold.Slots[Slot];const auto& B=Local->CueWarm.Slots[Slot];if(A.Active()&&B.Active()&&A.State==Phase::Air&&B.State==Phase::Air&&(A.Type==Kind::Pollen||A.Type==Kind::Dust||A.Type==Kind::Tuft)){++Matched;Delta+=B.P.Z-A.P.Z;}}
                if(Matched&&Delta>0.){
                    Local->CueCamera=Camera;Local->CueAim=View->GetCameraRotation();Local->CueBudget=Budget;Local->CueStage=1;
                    UE_LOG(LogTemp,Display,TEXT("LIVING_CUE_PAIR matched=%u mean_delta_m=%.4f cold_total=%.3f warm_total=%.3f cold_thermal=%.3f warm_thermal=%.3f ridge=%.3f camera=%s natural_slots=1 replay_s=1"),Matched,Delta/Matched,Cold.Wind.z,Warm.Wind.z,Cold.ThermalMs,Warm.ThermalMs,Warm.RidgeMs,*Camera.ToCompactString());
                }
            }
        }
    }
    if(CueAudit&&Local->CueStage>=1&&Local->CueStage<=4){
        if(FVector::Dist(Camera,Local->CueCamera)>50.||!View->GetCameraRotation().Equals(Local->CueAim,1.)){
            UE_LOG(LogTemp,Display,TEXT("LIVING_CUE_UNQUALIFIED camera moved after pairing"));Local->CueStage=5;
        }else{
            const TCHAR* Files[]={TEXT("LivingAirCue-cold.png"),TEXT("LivingAirCue-warm.png"),TEXT("LivingAirCue-cold-low.png"),TEXT("LivingAirCue-warm-low.png")};
            const int32 Arm=Local->CueStage-1;const bool WarmArm=(Arm%2)==1;const int32 Budget=Arm>=2?FMath::Max(1,Local->CueBudget/4):Local->CueBudget;
            const auto Path=FPaths::ProjectSavedDir()/Files[Arm];
            if(IFileManager::Get().FileExists(*Path)&&!FScreenshotRequest::IsScreenshotRequested()){
                UE_LOG(LogTemp,Display,TEXT("LIVING_CUE_CAPTURE arm=%d warm=%d budget=%d actual_file=1"),Arm,int(WarmArm),Budget);++Local->CueStage;
                if(Local->CueStage==5&&FFileHelper::SaveStringToFile(TEXT("Matched native snapshots; visual review required.\n"),*(FPaths::ProjectSavedDir()/TEXT("LivingAirCue-receipt.txt"))))
                    UE_LOG(LogTemp,Display,TEXT("LIVING_CUE_NATIVE PASS matched rendered snapshots; human visibility review required"));
            }else{
                // Render saved physical snapshot without changing the running
                // particle pool, world weather, camera or any flight state.
                const auto Live=Local->Drift;Local->Drift=WarmArm?Local->CueWarm:Local->CueCold;
                FStats CueWitness;Local->Render(Island,Material,Budget,Eye,CueWitness,*View,Motion,*Valley,*Stand);Local->Drift=Live;
                if(!FScreenshotRequest::IsScreenshotRequested())FScreenshotRequest::RequestScreenshot(Path,false,false,false);
            }
        }
    }
#endif
    Stats.CpuMs=1000.*(FPlatformTime::Seconds()-Start);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Motion.Observed && Motion.CatchLeaves && (Effect.Sliding || Effect.Embedded))
        UE_LOG(LogTemp,Display,TEXT("ZEPHYR_BARK generation=%llu event=%llu tick=%llu sliding=%u embedded=%u drawn=%u framed=%u parent=%llu fitted=%d min_mm=%.5f max_mm=%.5f"),
            uint64(Trunk.Generation),uint64(Trunk.SourceEvent),uint64(Trunk.Tick),Effect.Sliding,Effect.Embedded,
            Effect.Drawn,Effect.Framed,uint64(Effect.FirstParent),int(Motion.FitLeaves),
            1000.*Effect.NearestM,1000.*Effect.FarthestM);
    if (Motion.Observed)
        UE_LOG(LogTemp,Display,TEXT("ZEPHYR_STORM generation=%llu event=%llu tick=%llu roots=%d lee=%u peak=%.8f retain=%u extra=%.9f colors=%u cross=%.8f neg=%u pos=%u"),
            uint64(Trunk.Generation),uint64(Trunk.SourceEvent),uint64(Trunk.Tick),int(Motion.Site->Roots!=nullptr),
            Effect.Sheltered,Effect.PeakLee,Effect.Retained,Effect.PeakCling,Effect.ChangedFans,
            Motion.Site->Axes(V{Air.Wind.X,Air.Wind.Y,0.}).Y,Effect.NegativeY,Effect.PositiveY);
#endif
#if WITH_EDITOR
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("ZephyrAudit"));
    if (Audit && AmbientStats.Released) UE_LOG(LogTemp,Display,TEXT("ZEPHYR_LITTER lift=%u"),AmbientStats.Released);
    if (Audit && (AmbientStats.Drips || FrameStats.Impacts || FrameStats.Settled ||
                  FrameStats.Released || FrameStats.WaterEntries || AmbientStats.WaterEntries))
    {
        UE_LOG(LogTemp,Display,TEXT("ZEPHYR_EVENT t=%.3f rain=%.3f drip=%u impact=%u settle=%u lift=%u enter=%u"),
            Time,Air.Rain,AmbientStats.Drips,FrameStats.Impacts,FrameStats.Settled,
            FrameStats.Released,FrameStats.WaterEntries+AmbientStats.WaterEntries);
    }
#endif
    return Stats;
}
}
