#include "IngenuityBench.h"
#include "Record.h"
#include "../Hydrology/WaterQuery.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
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

bool AIngenuityBench::Operate(Ingenuity::Action Action)
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !Wheel) return false;
    if (Action==Ingenuity::Action::WindClutch && !Rig.Wind &&
        (!IsValid(Site) || !Site->Ready || !Site->WorldId.IsValid())) return false;
    if (!Rig.Command(Action)) return false;
    UpdateSchedule();
    return true;
}

void AIngenuityBench::Tick(float Seconds)
{
    Super::Tick(Seconds);
    WindMps=-1.;
    if (Rig.Wind && IsValid(Site) && Site->Ready && Site->GetWorld()==GetWorld())
    {
        const auto Sample=Confluence::At(*Site,GetActorLocation());
        if (Sample.Body!=Confluence::EBody::Outside && (!SampleWorld.IsValid() || SampleWorld==Sample.World))
        {
            SampleWorld=Sample.World;
            WindMps=Sample.WindMps.Size();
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
        (IsValid(Site) && Site->WorldId!=World) ||
        !Ingenuity::Encode(Rig,KeyOf(World),KeyOf(StructureId),Bytes)) return false;
    Out.Reset();
    Out.Append(Bytes.data(),int32(Bytes.size()));
    return true;
}

bool AIngenuityBench::RestorePayload(FGuid World, const TArray<uint8>& In)
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !Wheel ||
        (IsValid(Site) && Site->WorldId!=World) ||
        !Ingenuity::DecodeBytes({In.GetData(),size_t(In.Num())},KeyOf(World),KeyOf(StructureId),Rig))
        return false;
    SampleWorld=World;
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

    Groups.SetNum(5);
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
    Piece({0,-30,0},{190,440,12},Wood);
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
    Piece({0,0,0},{5,30,5},Red,true,AlongY,GateHandle);
    Piece({12,0,0},{4,4,25},Brass,true,AlongX,GateHandle);

    Stage=2;
    Piece({30,-65,55},{20,22,106},Wood);
    Piece({0,-65,105},{15,15,94},Iron,true,AlongX);
    Stream=Piece({0,-114,110},{6,6,80},Water,true);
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
    Piece({-45,76,105},{24,24,43},Iron,true,AlongY);
    Piece({-45,76,105},{28,28,26},Brass,true,AlongY);
    Piece({-45,76,50},{14,16,100},Iron);
    Piece({-45,76,22},{38,43,30},Iron);
    Piece({-45,76,25},{40,44,5},Red);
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
}

void AIngenuityBench::Present()
{
    if (!Wheel) return;
    if (Rig.Parts!=Shown)
    {
        Shown=Rig.Parts;
        for (int I=1; I<=4; ++I)
            for (auto* C : Groups[I]) C->SetVisibility(I<=Shown);
        Marker->SetVisibility(Shown<4);
        if (Shown<4)
        {
            const int Indices[]={0,2,6,8};
            const auto& Port=Ingenuity::Ports[Indices[Shown]];
            Marker->SetRelativeLocation(FVector(Port.Xcm-8,Port.Ycm,Port.Zcm));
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
    Lamp->SetIntensity(float(95.*Rig.Meter.Electric.LampJ/Ingenuity::Machine::Step));
}
