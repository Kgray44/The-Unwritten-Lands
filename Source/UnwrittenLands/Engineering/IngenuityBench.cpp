#include "IngenuityBench.h"
#include "Record.h"
#include "../Hydrology/WaterQuery.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
Ingenuity::Identity KeyOf(const FGuid& Id) { return {Id.A,Id.B,Id.C,Id.D}; }
}

AIngenuityBench::AIngenuityBench()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Bed")));
}

void AIngenuityBench::BeginPlay()
{
    Super::BeginPlay();
    // An isolated experiment, never simulate a second copy on a peer.
    if (!HasAuthority() || GetNetMode()!=NM_Standalone) return;
    MakeParts();
    Present();
}

void AIngenuityBench::UpdateSchedule()
{
    SetActorTickEnabled(!Rig.Quiet());
    Present();
}

bool AIngenuityBench::AttachToSupport(APlayerController* Builder,AIsland* Island,FGuid Left,FGuid Right,
                                     TFunction<bool()> SupportsPresent)
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !Wheel || !IsValid(Builder) ||
        !Builder->IsLocalController() || Builder->GetWorld()!=GetWorld() || !IsValid(Island) ||
        Island->GetWorld()!=GetWorld() || !Island->Ready || !Island->WorldId.IsValid() ||
        !Left.IsValid() || !Right.IsValid() || Left==Right ||
        !StructureId.IsValid() || Support.IsValid() || Rig.Parts) return false;
    if (!SupportsPresent || !SupportsPresent()) return false;
    ValidateMount=MoveTemp(SupportsPresent);
    SetOwner(Builder);
    Site=Island;
    SiteDigest=Island->Digest;
    SampleWorld=Island->WorldId;
    Support=Left;
    FarSupport=Right;
    Installation=FGuid::NewGuid();
    ++Revision;
    return true;
}

bool AIngenuityBench::MountedIn(FGuid World) const
{
    return Support.IsValid() && FarSupport.IsValid() && IsValid(Site) && Site->Ready &&
           World==SampleWorld && Site->WorldId==World && Site->Digest==SiteDigest &&
           ValidateMount && ValidateMount();
}

bool AIngenuityBench::CanReach(APlayerController* PC) const
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !IsValid(PC) || PC!=GetOwner() ||
        !PC->IsLocalController() || !IsValid(PC->GetPawn()) || !MountedIn(SampleWorld))
        return false;
    const FVector Target=GateGrip().GetLocation();
    if (FVector::DistSquared(PC->GetPawn()->GetActorLocation(),Target)>FMath::Square(220.)) return false;
    FCollisionQueryParams Filter;
    Filter.AddIgnoredActor(PC->GetPawn());
    Filter.AddIgnoredActor(this);
    return !GetWorld()->LineTraceTestByChannel(PC->GetPawn()->GetPawnViewLocation(),Target,ECC_Visibility,Filter);
}

bool AIngenuityBench::InspectFor(APlayerController* PC,Ingenuity::FInspection& Out) const
{
    Out={};
    if (!CanReach(PC)) return false;
    Out.World=SampleWorld;
    Out.Structure=StructureId;
    Out.Support=Support;
    Out.FarSupport=FarSupport;
    Out.Installation=Installation;
    Out.Revision=Revision;
    Out.Describe(Rig,WindMps);
    return true;
}

bool AIngenuityBench::Request(APlayerController* PC,const Ingenuity::FInspection& Seen,Ingenuity::Action Op)
{
    return CanReach(PC) && Revision<MAX_uint64 && Installation.IsValid() &&
        Seen.Installation==Installation && Seen.World==SampleWorld && Seen.Structure==StructureId &&
        Seen.Support==Support && Seen.FarSupport==FarSupport && Seen.Revision==Revision && Operate(Op);
}

bool AIngenuityBench::Operate(Ingenuity::Action Action)
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !Wheel) return false;
    if (Action==Ingenuity::Action::WindClutch && !Rig.Wind &&
        (!IsValid(Site) || !Site->Ready || !Site->WorldId.IsValid())) return false;
    if (!Rig.Command(Action)) return false;
    ++Revision;
    if (!Rig.Wind) WindMps=-1.;
    UpdateSchedule();
    return true;
}

void AIngenuityBench::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (Support.IsValid() && !MountedIn(SampleWorld))
    {
        // Invalidate old inspection tickets and close the drive once. Preserve
        // both reservoirs, battery and load for host reconciliation.
        Rig.Stop();
        Rig.Wind=false;
        Rig.Gate=0;
        Rig.Mode=Ingenuity::Lift;
        // The mount cannot vouch for any of the unprocessed interval.
        // Advance that interval at rest with the gate isolated. Keeping
        // whole steps in a non-ticking machine would lock all controls.
        Rig.Advance(0.);
        ++Revision;
        WindMps=-1.;
        UpdateSchedule();
        return;
    }
    WindMps=-1.;
    if (Rig.Wind && IsValid(Site) && Site->Ready && Site->GetWorld()==GetWorld())
    {
        const auto Sample=Confluence::At(*Site,GetActorLocation());
        if (Sample.Body!=Confluence::EBody::Outside && (!SampleWorld.IsValid() || SampleWorld==Sample.World))
        {
            SampleWorld=Sample.World;
            // Estimated local exposure. Gust is normalized, never itself a speed.
            WindMps=Sample.WindMps.Size()*(.8+.2*FMath::Clamp(Sample.Gust,0.,1.));
        }
    }
    if (!Rig.Advance(Seconds,WindMps))
    {
        UE_LOG(LogTemp,Error,TEXT("INGENUITY clock out of range, fixture suspended"));
        SetActorTickEnabled(false);
        return;
    }
    if (Rig.Quiet()) Rig.Meter={};
    UpdateSchedule();
}

bool AIngenuityBench::SavePayload(FGuid World, TArray<uint8>& Out) const
{
    Ingenuity::Payload Bytes;
    if (!HasAuthority() || GetNetMode()!=NM_Standalone ||
        (Support.IsValid() && !MountedIn(World)) ||
        !Ingenuity::Encode(Rig,KeyOf(World),KeyOf(StructureId),Bytes)) return false;
    Out.Reset();
    Out.Append(Bytes.data(),int32(Bytes.size()));
    return true;
}

bool AIngenuityBench::RestorePayload(FGuid World, const TArray<uint8>& In)
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !Wheel ||
        (Support.IsValid() && !MountedIn(World)) ||
        !Ingenuity::DecodeBytes({In.GetData(),size_t(In.Num())},KeyOf(World),KeyOf(StructureId),Rig))
        return false;
    SampleWorld=World;
    if (Support.IsValid()) Installation=FGuid::NewGuid();
    ++Revision;
    WindMps=-1.;
    UpdateSchedule();
    return true;
}

FTransform AIngenuityBench::GateGrip() const
{
    return GateHandle ? GateHandle->GetComponentTransform() : GetActorTransform();
}

void AIngenuityBench::MakeParts()
{
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Round=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UMaterialInterface* Paint=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Cube || !Round || !Paint) return;

    Groups.SetNum(6);
    TArray<UMaterialInstanceDynamic*> Finishes;
    for (FLinearColor C : {Timber,FLinearColor(.055f,.09f,.12f),FLinearColor(.84f,.46f,.12f),
            FLinearColor(.03f,.46f,.63f),FLinearColor(.84f,.73f,.48f),FLinearColor(.8f,.16f,.04f)})
    {
        auto* M=UMaterialInstanceDynamic::Create(Paint,this);
        M->SetVectorParameterValue(TEXT("Color"),C);
        Finishes.Add(M);
    }
    enum { Wood, Iron, Brass, Water, Linen, Red };
    int Stage=0;
    auto Pivot=[&](FVector P)
    {
        auto* C=NewObject<USceneComponent>(this);
        C->SetupAttachment(GetRootComponent());
        C->SetRelativeLocation(P);
        C->RegisterComponent();
        return C;
    };
    auto Piece=[&](FVector P,FVector Size,int Finish,bool Circular=false,
                   FRotator Rot=FRotator::ZeroRotator,USceneComponent* Parent=nullptr)
    {
        auto* C=NewObject<UStaticMeshComponent>(this);
        C->SetupAttachment(Parent ? Parent : GetRootComponent());
        C->SetStaticMesh(Circular ? Round : Cube);
        C->SetMaterial(0,Finishes[Finish]);
        C->SetRelativeTransform(FTransform(Rot,P,Size*.01));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        C->RegisterComponent();
        Groups[Stage].Add(C);
        return C;
    };
    const FRotator AlongX(90,0,0), AlongY(0,0,90);
    Marker=Piece({0,0,0},{18,18,18},Brass,true,AlongX);
    Stage=1;
    Piece({13,-30,0},{220,440,12},Wood);
    for (int Y : {-225,-145})
    {
        Piece({0,double(Y),80},{26,15,154},Wood);
        Piece({0,double(Y),151},{112,12,10},Iron);
    }
    auto Tank=[&](double X,double Y,double Base)
    {
        for (int Side : {-1,1})
        {
            Piece({X,Y+Side*51,Base+50},{104,5,102},Iron);
            Piece({X-51,Y+Side*46,Base+50},{6,9,102},Wood);
        }
        for (int Z : {0,100})
            Piece({X,Y,Base+Z},{107,108,6},Iron);
        return Piece({X,Y,Base+50},{100,98,100},Water);
    };
    Upper=Tank(0,-185,150);
    Lower=Tank(70,-110,0);
    Piece({0,-126,150},{12,12,22},Brass,true,AlongY);
    GateHandle=Pivot({-60,-128,124});
    // Cylinder length is local Z before the roll onto the Y axis.
    Piece({0,0,0},{5,5,30},Red,true,AlongY,GateHandle);
    Piece({12,0,0},{4,4,25},Brass,true,AlongX,GateHandle);

    Stage=2;
    Piece({30,-65,55},{20,22,106},Wood);
    Piece({0,-65,105},{15,15,94},Iron,true,AlongX);
    Piece({0,-120,109},{12,12,82},Brass,true);
    Stream=Piece({-7,-120,109},{3,11,82},Water);
    Piece({16,-114,65},{48,15,6},Brass);
    for (int Side : {-1,1}) Piece({16,-114.+Side*8,69},{48,3,10},Iron);
    Wheel=Pivot({0,-65,105});
    for (int K=0; K<12; ++K)
    {
        const FRotator R(0,0,K*30.);
        Piece(R.RotateVector({0,0,44}),{37,16,6},K==0 ? Red : Wood,false,R,Wheel);
        Piece(R.RotateVector({-17,0,40}),{5,23,5},Brass,false,R,Wheel);
        if (K<6) Piece({0,0,0},{8,6,84},Wood,false,R,Wheel);
    }
    Piece({-19,0,0},{26,26,12},Brass,true,AlongX,Wheel);

    Stage=3;
    auto Cog=[&](double Y,int Teeth,double Radius,int Finish)
    {
        auto* Hub=Pivot({-45,Y,105});
        Piece({0,0,0},{2*Radius-4,2*Radius-4,8},Finish,true,AlongX,Hub);
        Piece({-6,0,0},{15,15,10},Brass,true,AlongX,Hub);
        for (int K=0;K<Teeth;++K)
        {
            const FRotator R(0,0,(K+.5)*360./Teeth);
            Piece(R.RotateVector({0,0,Radius}),{8,6,6},Finish,false,R,Hub);
        }
        for (int K=0;K<3;++K)
        {
            const FRotator R(0,0,K*120.);
            Piece(R.RotateVector({-5,0,Radius*.54}),{3,4,Radius*.68},Brass,false,R,Hub);
        }
        return Hub;
    };
    Pinion=Cog(-65,8,20,Iron);
    Gear=Cog(15,24,60,Wood);
    Piece({-10,15,105},{20,20,60},Iron,true,AlongX);
    Piece({13,15,109},{16,15,218},Wood);
    Piece({13,74,215},{16,148,15},Wood);
    for (int Y : {25,115})
        Piece({-9,double(Y),215},{20,20,34},Brass,true,AlongX);
    Piece({-10,25,160},{2,2,110},Linen);
    Piece({-10,70,225},{2,90,2},Linen);
    Line=Piece({-10,115,125},{2,2,165},Linen);
    Crate=Pivot({-10,115,32});
    Piece({0,0,0},{42,54,44},Wood,false,FRotator::ZeroRotator,Crate);
    for (int Y : {-19,19})
        Piece({0,double(Y),0},{44,5,46},Brass,false,FRotator::ZeroRotator,Crate);
    Piece({-22,0,0},{4,52,5},Iron,false,FRotator(0,0,34),Crate);

    Stage=4;
    Piece({-16,45,105},{9,9,60},Iron,true,AlongY);
    Piece({-16,67,105},{24,24,37},Iron,true,AlongY);
    Piece({-16,67,105},{28,28,26},Brass,true,AlongY);
    Piece({-16,67,50},{14,16,100},Iron);
    Piece({-16,67,22},{38,39,30},Iron);
    Piece({-16,67,25},{40,40,5},Red);
    Piece({56,-148,100},{8,8,171},Brass,true);
    Piece({56,-148,38},{25,25,22},Iron,true,AlongX);
    Piece({56,-178,55},{9,9,60},Brass,true,AlongY);
    Piece({-55,-208,104},{10,10,98},Iron,true);
    Piece({0,-208,55},{9,9,116},Brass,true,AlongX);
    Piece({-55,-208,154},{9,9,20},Brass,true,AlongX);
    PumpIndicator=Piece({-61,-208,103},{4,6,92},Water);
    Piece({-10,155,218},{10,65,8},Iron);
    Piece({-10,177,203},{20,20,24},Linen,true);
    Piece({-10,177,217},{28,28,6},Brass,true);
    Lamp=NewObject<UPointLightComponent>(this);
    Lamp->SetupAttachment(GetRootComponent());
    Lamp->SetRelativeLocation({-40,173,191});
    Lamp->SetLightColor(FLinearColor(1.f,.58f,.14f));
    Lamp->SetAttenuationRadius(245.f);
    Lamp->SetCastShadows(false);
    Lamp->SetIntensity(0.f);
    Lamp->RegisterComponent();

    // Optional bench attachment. Open belt, radii 5 and 10 cm, centres 60 cm.
    Stage=5;
    MotorPulley=Pivot({-80,-60,29});
    Crank=Pivot({-80,0,29});
    Piece({0,0,0},{10,10,6},Brass,true,AlongX,MotorPulley);
    Piece({-4,2,0},{3,3,3},Red,false,FRotator::ZeroRotator,MotorPulley);
    Piece({0,0,0},{20,20,6},Brass,true,AlongX,Crank);
    Piece({-4,8,0},{4,4,8},Red,true,AlongX,Crank);
    for (double Sign : {-1.,1.})
        Piece({-80,-30.625,29.+Sign*7.474},{5,59.79,1.3},Iron,false,FRotator(0,0,-Sign*4.780));
    Piece({-70,-28,14},{12,96,16},Wood);
    for (int Y : {-60,0})
    {
        Piece({-70,double(Y),25},{10,9,15},Iron);
        Piece({-75,double(Y),29},{5,5,12},Iron,true,AlongX);
    }
    Piece({-77,55,20},{20,74,6},Iron);
    Linkage=Piece({-87,0,0},{4,30,4},Iron);
    Slider=Pivot({-87,0,29});
    Piece({0,0,0},{9,12,12},Red,false,FRotator::ZeroRotator,Slider);
    Piece({0,31,0},{3,52,5},Linen,false,FRotator::ZeroRotator,Slider);
    for (int K=0;K<12;++K)
        Piece({0,10.+4*K,-2.4},{3,2.8,2.8},Linen,false,FRotator(0,0,45),Slider);
}

void AIngenuityBench::Present()
{
    if (!Wheel) return;
    if (Rig.Parts!=Shown)
    {
        Shown=Rig.Parts;
        GateHandle->SetVisibility(Shown>=1);
        for (int I=1; I<=4; ++I)
            for (auto* C : Groups[I]) C->SetVisibility(I<=Shown);
        Marker->SetVisibility(Shown<4);
        if (Shown<4)
        {
            const int Indices[]={0,2,6,8};
            const auto& Port=Ingenuity::Ports[Indices[Shown]];
            Marker->SetRelativeLocation(FVector(Shown==3 ? -77 : Port.Xcm-24,Port.Ycm,Port.Zcm));
        }
    }
    const double Degrees=FMath::RadiansToDegrees(Rig.Angle);
    Wheel->SetRelativeRotation(FRotator(0,0,-Degrees));
    Pinion->SetRelativeRotation(FRotator(0,0,-Degrees));
    // Visible mesh is always 8:24. The optional low range is inside the winch.
    Gear->SetRelativeRotation(FRotator(0,0,7.5+Degrees/3.));
    GateHandle->SetRelativeLocation({-60,-128,124.+Rig.Gate*8.});
    Crate->SetRelativeLocation({-10,115,32.+100.*Rig.Height});
    auto Column=[](USceneComponent* C,double Bottom,double Length)
    {
        FVector P=C->GetRelativeLocation(), Size=C->GetRelativeScale3D();
        P.Z=Bottom+Length*.5;
        Size.Z=FMath::Max(.0001,Length*.01);
        C->SetRelativeLocation(P);
        C->SetRelativeScale3D(Size);
    };
    Column(Upper,150,100.*Rig.Tanks.UpperM3);
    Column(Lower,0,100.*Rig.Tanks.LowerM3);
    Column(Line,54.+100.*Rig.Height,161.-100.*Rig.Height);
    Stream->SetVisibility(Rig.Parts>=2 && Rig.Meter.Water.FlowM3s>0.);
    if (Rig.Meter.Water.FlowM3s>0.)
        Stream->SetRelativeScale3D({.03,.11*FMath::Sqrt(Rig.Meter.Water.FlowM3s/.025),.82});
    PumpIndicator->SetVisibility(Rig.Parts==4 && Rig.Meter.Return.FlowM3s<0.);
    const bool Saw=Rig.Parts==4 && Rig.Mode==Ingenuity::Saw;
    if (Saw!=ShowingSaw)
    {
        ShowingSaw=Saw;
        for (auto* C : Groups[5]) C->SetVisibility(Saw);
    }
    if (Saw)
    {
        const double Theta=Rig.Tool.Angle;
        const double Y=100.*Rig.Tool.Radius*FMath::Cos(Theta);
        const double Z=100.*Rig.Tool.Radius*FMath::Sin(Theta);
        const double Guide=100.*Rig.Tool.Position(Theta);
        MotorPulley->SetRelativeRotation(FRotator(0,0,-FMath::RadiansToDegrees(Theta*Rig.Tool.Ratio)));
        Crank->SetRelativeRotation(FRotator(0,0,-FMath::RadiansToDegrees(Theta)));
        Linkage->SetRelativeLocationAndRotation({-87,.5*(Guide+Y),29.+.5*Z},
            FRotator(0,0,FMath::RadiansToDegrees(FMath::Atan2(Z,Guide-Y))));
        Slider->SetRelativeLocation({-87,Guide,29});
    }
    Lamp->SetIntensity(float(95.*Rig.Meter.Electric.LampJ/Ingenuity::Machine::Step));
}
