#include "Homestead.h"
#include "HomeRules.h"
#include "HomeRepair.h"
#include "HomePose.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerState.h"
#include "../Horizon.h"
#include "Components/PrimitiveComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Math/Float16Color.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Crc.h"
#include "Net/UnrealNetwork.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "UObject/ConstructorHelpers.h"

UHomestead::UHomestead()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.TickInterval=.2f;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Board(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Stone(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Stain(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> PrintSurface(TEXT("/Engine/EngineMaterials/EmissiveTexturedMaterial.EmissiveTexturedMaterial"));
    Paper=PrintSurface.Object;
    Timber=Board.Object;
    Round=Stone.Object;
    FinishMaterial=Stain.Object;
}

const TCHAR* UHomestead::NameOf(EHomeKind Kind)
{
    static const TCHAR* Names[]={
        TEXT("Storm lantern"),TEXT("Stone hearth"),TEXT("Canvas tent"),TEXT("Woven sitting mat"),
        TEXT("Camp table"),TEXT("Copper kettle"),TEXT("Stone footing"),TEXT("Sliding door"),
        TEXT("Cedar wall"),TEXT("Picture window"),TEXT("Folded roof"),TEXT("Floor"),
        TEXT("Deck"),TEXT("Railing"),TEXT("Steps"),TEXT("Corner post"),TEXT("Tie beam"),
        TEXT("Raised platform"),TEXT("Footbridge"),TEXT("Pier"),TEXT("Chair"),TEXT("Bed"),
        TEXT("Shelves"),TEXT("Storage chest"),TEXT("Wildflower vase"),TEXT("Picture frame"),TEXT("Workbench")};
    static_assert(UE_ARRAY_COUNT(Names)==int(EHomeKind::Count));
    return Kind<EHomeKind::Count ? Names[int(Kind)] : TEXT("Unknown");
}

AIsland& UHomestead::Island() const { return *CastChecked<AIsland>(GetOwner()); }

UMaterialInterface* UHomestead::Finish(FColor Colour)
{
    auto& Material=Palette.FindOrAdd(Colour);
    if (!Material && FinishMaterial)
    {
        Material=UMaterialInstanceDynamic::Create(FinishMaterial,this);
        if (Material) Material->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Colour));
    }
    return Material;
}

UMaterialInterface* UHomestead::LanternGlass()
{
    if (!Luminous && Paper)
    {
        // One scene-linear warm emitter shared by all active lanterns.
        const FFloat16Color Pixel(FLinearColor(10.f,6.2f,2.3f));
        auto* LightMap=UTexture2D::CreateTransient(1,1,PF_FloatRGBA,NAME_None,
            TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(&Pixel),sizeof(Pixel)));
        if (LightMap)
        {
            LightMap->SRGB=false;
            LightMap->NeverStream=true;
            LightMap->UpdateResource();
            Luminous=UMaterialInstanceDynamic::Create(Paper,this);
            if (Luminous) Luminous->SetTextureParameterValue(TEXT("Texture"),LightMap);
        }
    }
    return Luminous ? Luminous.Get() : Finish(FColor(250,202,116));
}

void UHomestead::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UHomestead,Ledger);
    DOREPLIFETIME(UHomestead,Uses);
}

void UHomestead::BeginPlay()
{
    Super::BeginPlay();
    if (GetOwner()->HasAuthority()) SetComponentTickEnabled(true);
}

void UHomestead::EndPlay(const EEndPlayReason::Type Why)
{
    RetireParts();
    Super::EndPlay(Why);
}

bool UHomestead::ClearForTravel()
{
    if (!GetOwner()->HasAuthority() || InUse.IsBound()) return false;
    RetireParts();
    return true;
}

void UHomestead::RetireParts()
{
    for (auto& Pair : Parts) if (IsValid(Pair.Value)) Pair.Value->Destroy();
    Parts.Reset();
    Pads.Reset();
    PrintCount=PackedCount=0;
    ShelterCells.Reset();
    if (GetOwner()->HasAuthority()) Uses.Reset();
    Lamps.Reset();
    SetComponentTickEnabled(false);
}

void UHomestead::Replace(FHomeLedger State)
{
    if (!GetOwner()->HasAuthority()) return;
    State.Serial=Ledger.Serial+1;
    Ledger=MoveTemp(State);
    Refresh();
    GetOwner()->ForceNetUpdate();
}

bool UHomestead::CollisionReady() const
{
    return Ledger.World.IsValid() && Island().Ready && Ledger.World==Island().WorldId &&
        Ledger.Serial>0 && Parts.Num()+PackedCount==Ledger.Pieces.Num();
}

FHomeGroundPad::FHomeGroundPad(const FHomePiece& Piece)
    : Id(Piece.Id),At(Piece.At),Turn(Piece.Turn),Tent(Piece.Kind==EHomeKind::Tent)
{
    const FVector Axis=Piece.Facing().Vector();
    const auto B=HomeRules::Bounds(Piece.Kind);
    Shape={{At.X,At.Y,B.X,B.Y,Axis.X,Axis.Y},At.Z};
    Bounds=FBox(FVector(At.X-Shape.ReachX(),At.Y-Shape.ReachY(),Shape.Low()),
                FVector(At.X+Shape.ReachX(),At.Y+Shape.ReachY(),Shape.High()));
}

bool FHomeGroundPad::Covers(const FBox& Box,double ExtraClearance) const
{
    if (!Box.IsValid || !(ExtraClearance>=0.) ||
        Box.Max.X+ExtraClearance<Bounds.Min.X || Box.Min.X-ExtraClearance>Bounds.Max.X ||
        Box.Max.Y+ExtraClearance<Bounds.Min.Y || Box.Min.Y-ExtraClearance>Bounds.Max.Y) return false;
    const FVector C=Box.GetCenter(),E=Box.GetExtent();
    return Shape.Covers(C.X,C.Y,E.X,E.Y,Box.Min.Z,Box.Max.Z,ExtraClearance);
}

TConstArrayView<FHomeGroundPad> UHomestead::GroundPads() const
{
    if (!CollisionReady()) return {};
    return MakeArrayView(Pads);
}

bool UHomestead::CoversGroundHerb(const FBox& IslandLocalBoundsCm) const
{
    for (const auto& Pad : GroundPads())
        if (Pad.Covers(IslandLocalBoundsCm)) return true;
    return false;
}

void UHomestead::Refresh()
{
    if (!Island().Ready || Island().WorldId!=Ledger.World)
    {
        RetireParts();
        SetComponentTickEnabled(true);
        return;
    }
    // Revoking guest access also removes that viewer's transient surfaces.
    // A late worker reply will fail the independent world and serial checks.
    if (PrintCount && !GetOwner()->HasAuthority() && !Ledger.Shared)
        for (const auto& Pair : Parts) ClearPrint(Pair.Key);
    PrintCount=0;
    for (auto It=Parts.CreateIterator();It;++It)
    {
        const FHomePiece* P=Ledger.Find(It.Key());
        if (IsValid(It.Value()) && P && (*P==It.Value()->Piece || It.Value()->SwitchLantern(*this,*P)))
        {
            if (IsValid(It.Value()->Print.Get())) ++PrintCount;
            continue;
        }
        if (IsValid(It.Value())) It.Value()->Destroy();
        It.RemoveCurrent();
    }
    Lamps.Reset();
    Pads.Reset();
    PackedCount=0;
    ShelterCells.Reset();
    for (const auto& P : Ledger.Pieces)
    {
        if (HomeRules::Packed(P)) { ++PackedCount; continue; }
        if (P.Kind==EHomeKind::Tent || HomeRules::Deck(P.Kind)) Pads.Emplace(P);
        if (P.Kind==EHomeKind::Tent || P.Kind==EHomeKind::Roof) IndexCover(P);
        if (!Parts.Contains(P.Id))
        {
            auto* Part=GetWorld()->SpawnActor<AHomeAssembly>();
            if (!Part) continue;
            Part->Make(*this,P);
            Parts.Add(P.Id,Part);
        }
        if (HomeRules::Light(P.Kind) && P.Active) Lamps.Add(P.Id);
    }
    // Lantern brightness depends only on the rebuilt shelter index. Only
    // hearths need weather and audio updates between ledger changes.
    const bool Fires=Illuminate(true);
    SetComponentTickEnabled(Fires || !Uses.IsEmpty() || PrintCount>0 ||
        Parts.Num()+PackedCount!=Ledger.Pieces.Num());
}

void UHomestead::TickComponent(float Dt,ELevelTick Tick,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt,Tick,Fn);
    if (GetOwner()->HasAuthority() && Island().Ready && !Ledger.World.IsValid())
    {
        Ledger.World=Island().WorldId;
        GetOwner()->ForceNetUpdate();
    }
    if (!Island().Ready || Island().WorldId!=Ledger.World) return;
    if (GetOwner()->HasAuthority() && Uses.RemoveAll([](const FHomeUse& Use)
        {
            auto* Walker=Use.Player ? Cast<ACharacter>(Use.Player->GetPawn()) : nullptr;
            FHomePose Pose;
            return !Walker || !Walker->GetController() || !ReadHomePose(*Walker,Pose);
        })) GetOwner()->ForceNetUpdate();
    if (PrintCount && (!GetWorld()->GetGameInstance() || GetWorld()->GetGameInstance()->GetNumLocalPlayers()!=1))
        for (const auto& Pair : Parts) ClearPrint(Pair.Key);
    if (Parts.Num()+PackedCount!=Ledger.Pieces.Num()) Refresh();
    else if (!Illuminate(false) && Uses.IsEmpty() && !PrintCount) SetComponentTickEnabled(false);
}

bool UHomestead::Illuminate(bool IncludeLanterns)
{
    bool Fires=false;
    for (FGuid Id : Lamps)
    {
        auto* Part=Parts.FindRef(Id).Get();
        if (!IsValid(Part)) continue;
        if (Part->Piece.Kind==EHomeKind::Fire) Fires=true;
        else if (!IncludeLanterns) continue;
        Part->Weather(Island(),CoverAt(Part->GetActorLocation()));
    }
    return Fires;
}

namespace HomeCover
{
inline FIntPoint Cell(FVector P) { return {FMath::FloorToInt32(P.X/512.),FMath::FloorToInt32(P.Y/512.)}; }
}

void UHomestead::IndexCover(const FHomePiece& P)
{
    const auto Position=Island().GetActorLocation()+P.At;
    const auto Lo=HomeCover::Cell(Position-FVector(270.));
    const auto Hi=HomeCover::Cell(Position+FVector(270.));
    const FShade Shade{Position,P.Facing().Vector(),P.Kind==EHomeKind::Tent,P.CurbMm>0};
    for (int X=Lo.X;X<=Hi.X;++X)
        for (int Y=Lo.Y;Y<=Hi.Y;++Y)
            ShelterCells.FindOrAdd(FIntPoint(X,Y)).Add(Shade);
}

float UHomestead::CoverAt(FVector WorldPoint) const
{
    if (ShelterCells.IsEmpty() || WorldPoint.ContainsNaN()) return 0.f;
    const auto* Cells=ShelterCells.Find(HomeCover::Cell(WorldPoint));
    if (!Cells) return 0.f;
    float Cover=0.f;
    for (const auto& S : *Cells)
    {
        const auto V=WorldPoint-S.Origin;
        if (FMath::Abs(V.Z)>460.) continue;
        const double X=V|S.Axis,Y=V.Y*S.Axis.X-V.X*S.Axis.Y;
        if (S.Tent)
        {
            if (HomePhysics::TentInterior(X,Y,V.Z)) Cover=.8f;
        }
        else if (HomeSpan::UnderRoof(X,Y,V.Z,S.Patched)) return 1.f;
    }
    return Cover;
}

bool UHomestead::Floor(const UPrimitiveComponent* Hit) const
{
    const auto* Part=Hit ? Cast<AHomeAssembly>(Hit->GetOwner()) : nullptr;
    return Part && Parts.FindRef(Part->Piece.Id)==Part && (HomeRules::Deck(Part->Piece.Kind) ||
        Part->Piece.Kind==EHomeKind::Mat || Part->Piece.Kind==EHomeKind::Stairs);
}

TArray<FHomeConnection> UHomestead::Connections(FGuid Entity) const
{
    const auto* P=Ledger.Find(Entity);
    TArray<FHomeConnection> Result;
    if (!P || HomeRules::Packed(*P)) return Result;
    auto Add=[&](int Slot,EHomePort Type,double X,double Y,double Z,double Angle=0.)
    {
        auto& C=Result.AddDefaulted_GetRef();
        C.Entity=Entity;
        C.Socket=Slot;
        C.Type=Type;
        C.WorldTransform=FTransform(FRotator(0.,P->Facing().Yaw+Angle,0.),Island().GetActorLocation()+P->Point(X,Y,Z));
    };
    using K=EHomeKind;
    if (HomeRules::Deck(P->Kind) || P->Kind==K::Bench)
    {
        const double Z=P->Kind==K::Bench ? 88. : 0.;
        Add(0,EHomePort::Mount,0,0,Z);
        Add(1,EHomePort::Fluid,0,-36,Z,-90.);
        Add(2,EHomePort::Shaft,72,0,Z);
        Add(3,EHomePort::Conductor,0,36,Z,90.);
    }
    if (P->Kind==K::Dock) Add(4,EHomePort::Mount,180,0,0);
    if (P->Kind==K::Frame) Add(5,EHomePort::Mount,3,0,21);
    if (P->Kind==K::Chair || P->Kind==K::Mat) Add(6,EHomePort::Mount,0,0,P->Kind==K::Chair ? 46 : 5);
    if (P->Kind==K::Door) Add(7,EHomePort::Mount,-10,HomePhysics::HandleY(P->Active),HomePhysics::PullHeight);
    if (P->Kind==K::Lantern) Add(8,EHomePort::Mount,0,0,48);
    return Result;
}

namespace HomeSave
{
// Compact, fixed-length records. Never deserialize an untrusted array length.
constexpr uint32 Version=0x01014d48;
void Record(FArchive& Ar,FHomePiece& P)
{
    uint8 Kind=uint8(P.Kind),Active=P.Active ? 1 : 0;
    Ar << P.Id << P.Builder << P.Base << P.At.X << P.At.Y << P.At.Z << Kind << P.Turn << P.Socket << Active << P.Finish;
    if (Ar.IsLoading())
    {
        P.Kind=EHomeKind(Kind);
        P.Active=Active==1;
        if (Active>1) Ar.SetError();
    }
}
}

bool UHomestead::Store(TArray<uint8>& Data) const
{
    // HomeSave v1 alone cannot distinguish fitted timber from a legacy beam.
    Data.Reset();
    if (Ledger.Pieces.ContainsByPredicate([](const auto& P){return P.Fitted();})) return false;
    return EncodeHome(Ledger,Data);
}

bool UHomestead::StoreWithRepair(TArray<uint8>& Data) const
{
    Data.Reset();
    if (!IsInGameThread() || !Repair || !GetOwner()->HasAuthority()) return false;
    FHomeOffer Binding;
    TArray<uint8> Encoded;
    if (!Repair->CurrentBinding(Ledger.World,Binding) ||
        !HomeRepair::Check(Ledger,Binding,HomeRepair::EPhase::Installed) || !EncodeHome(Ledger,Encoded))
        return false;
    Data=MoveTemp(Encoded);
    return true;
}

bool UHomestead::EncodeHome(const FHomeLedger& From,TArray<uint8>& Data) const
{
    Data.Reset();
    if (!GetOwner()->HasAuthority() || !From.World.IsValid() || From.World!=Island().WorldId ||
        !HomeRules::Supported(From)) return false;
    if (From.Pieces.IsEmpty()) return true;
    FMemoryWriter Ar(Data);
    uint32 Version=HomeSave::Version;
    FGuid World=From.World;
    uint8 Count=uint8(From.Pieces.Num());
    Ar << Version << World << Count;
    for (auto P : From.Pieces) HomeSave::Record(Ar,P);
    uint32 Check=FCrc::MemCrc32(Data.GetData(),Data.Num());
    Ar << Check;
    return !Ar.IsError() && Data.Num()<=8192;
}

bool UHomestead::Restore(FGuid World,const TArray<uint8>& Data)
{
    return ReadHome(World,Data,nullptr);
}

bool UHomestead::RestoreWithRepair(FGuid World,const TArray<uint8>& Data,const FHomeOffer& Binding)
{
    return IsInGameThread() && Repair && Repair->MatchesReceipt(Binding,Data) && ReadHome(World,Data,&Binding);
}

bool UHomestead::ReadHome(FGuid World,const TArray<uint8>& Data,const FHomeOffer* Binding)
{
    if (!GetOwner()->HasAuthority() || InUse.IsBound() || !World.IsValid() || World!=Island().WorldId) return false;
    FHomeLedger Next;
    Next.World=World;
    if (!Data.IsEmpty())
    {
        if (Data.Num()<25 || Data.Num()>8192) return false;
        FMemoryReader Ar(Data);
        uint32 Version=0,Check=0;
        uint8 Count=0;
        Ar << Version << Next.World << Count;
        if (Ar.IsError() || Version!=HomeSave::Version || Next.World!=World ||
            !HomePhysics::ValidLength(Count,Data.Num())) return false;
        for (int I=0;I<Count;++I)
        {
            FHomePiece P;
            HomeSave::Record(Ar,P);
            if (Ar.IsError() || !P.Id.IsValid() || Next.Find(P.Id) || !P.Builder.IsValid() ||
                P.At.ContainsNaN() || P.At.GetAbsMax()>110000. || P.Kind>=EHomeKind::Count ||
                P.Turn>=24 || P.Socket>=4 || P.Finish>2) return false;
            Next.Pieces.Add(P);
        }
        Ar << Check;
        if (Ar.IsError() || Check!=FCrc::MemCrc32(Data.GetData(),Data.Num()-4)) return false;
    }
    if (Binding)
    {
        if (!HomeRepair::Check(Next,*Binding,HomeRepair::EPhase::IncomingV1)) return false;
        for (auto& Item : Next.Pieces)
            if (Item.Id==Binding->Piece)
            {
                Item.MemberMm=HomeRepair::Size(Binding->Site.Stock);
                Item.AcrossMm=Binding->AcrossMm;
                Item.SeatDropMm=HomeSpan::BearingHeight-Binding->Site.Seats.Left.Top;
            }
        for (auto& Item : Next.Pieces)
            if (Item.Kind==EHomeKind::Roof) Item.CurbMm=HomeRules::Curb(Next,Item.Base);
        if (!HomeRepair::Check(Next,*Binding,HomeRepair::EPhase::Installed)) return false;
    }
    if (!HomeRules::Supported(Next)) return false;
    int32 ActiveLights=0;
    for (const auto& P : Next.Pieces)
    {
        if (!P.Active) continue;
        if (HomeRules::Light(P.Kind)) ++ActiveLights;
        else if (P.Kind!=EHomeKind::Door && P.Kind!=EHomeKind::Window && P.Kind!=EHomeKind::Chest) return false;
    }
    if (ActiveLights>FMath::Clamp(LightLimit,0,12)) return false;
    // Test against the destination terrain and all saved peers before realizing anything.
    FHomeLedger Previous=MoveTemp(Ledger);
    Ledger=MoveTemp(Next);
    for (const auto& Saved : Ledger.Pieces)
    {
        FHomePiece P=Saved;
        if (!Fit(P,true).IsEmpty() || !P.At.Equals(Saved.At,.2) || P.Turn!=Saved.Turn || !Clear(P,true))
        {
            Ledger=MoveTemp(Previous);
            return false;
        }
    }
    Ledger.Serial=Previous.Serial+1;
    Refresh();
    if (!CollisionReady())
    {
        // A late actor spawn failure must not leave a partial replacement
        // visible to a direct caller. Visit also rolls back the world itself.
        Ledger=MoveTemp(Previous);
        Refresh();
        return false;
    }
    Dirty=false;
    return true;
}
