#include "QuartermasterPracticeBank.h"
#include "../Horizon.h"
#include "../Kestrel/KestrelPractice.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AQuartermasterPracticeBank::AQuartermasterPracticeBank()
{
    PrimaryActorTick.bCanEverTick=true; SetReplicates(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BankRoot")));
    Delivery=CreateDefaultSubobject<UQuartermasterDeliveryComponent>(TEXT("Delivery"));
    Presentation=CreateDefaultSubobject<UQuartermasterBankPresentation>(TEXT("Presentation"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Board(TEXT("/Engine/BasicShapes/Cube.Cube"));Cube=Board.Object;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Round(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));Cylinder=Round.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Stain(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));Finish=Stain.Object;
}
AQuartermasterPracticeBank* AQuartermasterPracticeBank::Find(ACharacter& Player)
{
    if(!Player.GetWorld())return nullptr;
    for(TActorIterator<AQuartermasterPracticeBank> It(Player.GetWorld());It;++It)if(It->Walker.Get()==&Player)return *It;
    return nullptr;
}
AQuartermasterPracticeBank* AQuartermasterPracticeBank::Create(ACharacter& Player,AIsland& Island)
{
    auto* World=Player.GetWorld();auto* PC=Cast<AHorizonController>(Player.GetController());
    if(!World||Island.GetWorld()!=World||!Island.Ready||World->GetNetMode()!=NM_Standalone||!PC||!PC->IsLocalController()||!Player.HasAuthority()||!Player.GetCharacterMovement()||!Player.GetCharacterMovement()->IsMovingOnGround()||PC->GrappleInHand()||Find(Player))return nullptr;
    if(const auto* Glider=Player.FindComponentByClass<UKestrelPractice>();Glider&&Glider->Armed())return nullptr;
    const FVector F=Player.GetActorForwardVector().GetSafeNormal2D();const FVector R=FVector::CrossProduct(FVector::UpVector,F);const FVector C=Player.GetActorLocation()+F*255.;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(QMBankPlacement),false,&Player);
    FHitResult Floor;if(!World->LineTraceSingleByChannel(Floor,C+FVector(0,0,150),C-FVector(0,0,220),ECC_Visibility,Q)||Floor.ImpactNormal.Z<.94)return nullptr;
    const FVector Ground=Floor.ImpactPoint;
    const auto Dry=[&](FVector P){const auto S=Island.SampleEnvironment(P);return S.bValid&&(!S.Water.Valid||S.Water.SurfaceZ<=P.Z+2.);};
    if(!Dry(Ground))return nullptr;
    for(const FVector D:{F*50.+R*105.,F*50.-R*105.,-F*50.+R*105.,-F*50.-R*105.}){
        FHitResult H;const auto P=Ground+D;
        if(!World->LineTraceSingleByChannel(H,P+FVector(0,0,65),P-FVector(0,0,65),ECC_Visibility,Q)||H.ImpactNormal.Z<.90||FMath::Abs(H.ImpactPoint.Z-Ground.Z)>9.||!Dry(H.ImpactPoint))return nullptr;
    }
    const FRotator Rotation(0,Player.GetActorRotation().Yaw,0);
    if(World->OverlapBlockingTestByChannel(Ground+FVector(0,0,78),Rotation.Quaternion(),ECC_Visibility,FCollisionShape::MakeBox(FVector(48,108,68)),Q))return nullptr;
    FActorSpawnParameters Params;Params.ObjectFlags|=RF_Transient;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Bank=World->SpawnActor<AQuartermasterPracticeBank>(Ground+FVector(0,0,3),Rotation,Params);
    if(Bank&&!Bank->Initialize(Player)){Bank->Destroy();Bank=nullptr;}return Bank;
}
USceneComponent* AQuartermasterPracticeBank::Anchor(USceneComponent* Parent,FVector Location)
{
    auto* C=NewObject<USceneComponent>(this,NAME_None,RF_Transient);AddInstanceComponent(C);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Parent);C->SetRelativeLocation(Location);C->RegisterComponent();return C;
}
UStaticMeshComponent* AQuartermasterPracticeBank::Piece(USceneComponent* Parent,FVector Location,FVector Size,FColor Colour,bool Hit,bool Round)
{
    auto* M=NewObject<UStaticMeshComponent>(this,NAME_None,RF_Transient);AddInstanceComponent(M);M->SetMobility(EComponentMobility::Movable);M->SetupAttachment(Parent);M->SetRelativeLocation(Location);M->SetRelativeScale3D(Size/100.);
    M->SetStaticMesh(Round?Cylinder:Cube);M->SetCollisionEnabled(Hit?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);M->SetCollisionResponseToAllChannels(ECR_Ignore);M->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);M->SetGenerateOverlapEvents(false);M->RegisterComponent();
    if(Finish){if(auto* Mat=UMaterialInstanceDynamic::Create(Finish,M)){Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Colour));M->SetMaterial(0,Mat);}}
    return M;
}
bool AQuartermasterPracticeBank::Initialize(ACharacter& Player)
{
    if(!Cube||!Cylinder||!Delivery||!Presentation||!Player.GetRootComponent())return false;
    Walker=&Player;auto* Root=GetRootComponent();const FColor Wood(118,76,44),Pale(179,135,76),Iron(72,78,73),Rope(181,150,94),Brass(183,139,55);
    // Bench, loading pad, upright bay and drawer at real spatial supports.
    Bindings.Pad=Anchor(Root,{0,-78,25});Piece(Bindings.Pad,{0,0,-5},{62,62,10},Wood);
    Bindings.Cradle=Anchor(Root,{0,0,91});Piece(Bindings.Cradle,{0,0,-7},{76,93,14},Pale);
    for(double X:{-30.,30.})for(double Y:{-38.,38.})Piece(Root,{X,Y,38},{9,9,76},Wood,false);
    Bindings.WallBay=Anchor(Root,{30,72,105});Piece(Bindings.WallBay,{0,0,0},{9,66,90},Wood);
    Bindings.Drawer=Anchor(Root,{-27,0,62});Piece(Bindings.Drawer,{0,0,0},{21,66,17},Wood);Piece(Bindings.Drawer,{-14,0,0},{7,24,5},Brass);
    Bindings.CrateVisual=Anchor(Bindings.Pad,{0,0,0});CrateMesh=Piece(Bindings.CrateVisual,{0,0,16},{48,48,32},Wood);
    for(double Y:{-24.,24.})Piece(Bindings.CrateVisual,{0,Y,17},{48,5,32},Iron,false);
    Bindings.LidVisual=Anchor(Bindings.CrateVisual,{0,0,33});Piece(Bindings.LidVisual,{0,0,0},{51,51,6},Pale,false);
    Bindings.BoardAndPegsVisual=Anchor(Bindings.CrateVisual,{0,0,27});Piece(Bindings.BoardAndPegsVisual,{0,0,4},{38,12,4},Pale,false);Piece(Bindings.BoardAndPegsVisual,{0,14,5},{7,7,10},Pale,false);Piece(Bindings.BoardAndPegsVisual,{14,14,5},{7,7,10},Pale,false);
    Bindings.CrateSpareAnchor=Anchor(Bindings.CrateVisual,{-12,-9,31});Bindings.DrawerSpareAnchor=Anchor(Bindings.Drawer,{-15,20,14});
    Bindings.SpareVisual=Anchor(Bindings.CrateSpareAnchor,{0,0,0});Piece(Bindings.SpareVisual,{0,0,0},{9,9,7},Brass,false,true);
    Bindings.RailVisual=Anchor(Bindings.WallBay,{-12,0,14});RailMesh=Piece(Bindings.RailVisual,{0,0,0},{10,57,9},Pale);
    for(double Y:{-19.,0.,19.})Piece(Bindings.RailVisual,{-7,Y,0},{17,7,9},Iron,false);
    Bindings.RailLineAnchor=Anchor(Bindings.RailVisual,{-20,0,-20});Bindings.LineVisual=Anchor(Bindings.RailLineAnchor,{0,0,0});
    LineMesh=Piece(Bindings.LineVisual,{0,0,0},{13,25,31},Rope,true,true);for(double Z:{-10.,0.,10.})Piece(Bindings.LineVisual,{0,0,Z},{16,29,6},Rope,false,true);
    auto PlayerAnchor=[&](FVector Offset){auto* C=NewObject<USceneComponent>(&Player,NAME_None,RF_Transient);Player.AddInstanceComponent(C);C->SetupAttachment(Player.GetRootComponent());C->SetRelativeLocation(Offset);C->RegisterComponent();return C;};
    Hands=PlayerAnchor({52,0,10});Belt=PlayerAnchor({-7,36,-16});Refresh();return true;
}
bool AQuartermasterPracticeBank::Ready() const
{
    const auto* C=Walker.Get();const auto* PC=C?Cast<AHorizonController>(C->GetController()):nullptr;
    return C&&PC&&PC->IsLocalController()&&C->HasAuthority()&&!PC->IsPaused()&&!PC->IsMoveInputIgnored()&&PC->GetViewTarget()==C&&!PC->GrappleInHand()&&GetNetMode()==NM_Standalone&&FVector::DistSquared(C->GetActorLocation(),GetActorLocation())<FMath::Square(550.);
}
bool AQuartermasterPracticeBank::ClearTarget(Quartermaster::DeliveryTarget Target) const
{
    if(!Walker.IsValid())return false;USceneComponent* A=nullptr;FVector Half(12,12,12);
    using Quartermaster::DeliveryTarget;switch(Target){case DeliveryTarget::Cradle:A=Bindings.Cradle;Half=FVector(26,26,18);break;case DeliveryTarget::WallBay:A=Bindings.RailVisual;Half=FVector(13,31,9);break;case DeliveryTarget::Rail:A=Bindings.RailLineAnchor;Half=FVector(11,16,18);break;case DeliveryTarget::Drawer:A=Bindings.DrawerSpareAnchor;Half=FVector(8);break;case DeliveryTarget::Crate:if(Delivery->Snapshot().Crate==Quartermaster::Support::Pad)A=Hands;else A=Bindings.DrawerSpareAnchor;Half=FVector(9);break;default:return false;}
    if(!A)return false;FCollisionQueryParams Q(SCENE_QUERY_STAT(QMBankClear),false,this);Q.AddIgnoredActor(Walker.Get());
    const FVector Center=A->GetComponentLocation()+(Target==DeliveryTarget::Cradle?FVector(0,0,20):FVector::ZeroVector);
    return !GetWorld()->OverlapBlockingTestByChannel(Center,A->GetComponentQuat(),ECC_Visibility,FCollisionShape::MakeBox(Half),Q);
}
Quartermaster::DeliveryFocus AQuartermasterPracticeBank::Focus() const
{
    using namespace Quartermaster;if(!Ready())return {};
    const auto* C=Walker.Get();auto* PC=CastChecked<AHorizonController>(C->GetController());FVector Eyes;FRotator Aim;PC->GetPlayerViewPoint(Eyes,Aim);
    FCollisionQueryParams Q(SCENE_QUERY_STAT(QMBankFocus),false,C);FHitResult Hit;
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Eyes,Eyes+Aim.Vector()*650.,ECC_Visibility,Q)||Hit.GetActor()!=this||FVector::DistSquared(C->GetActorLocation(),Hit.ImpactPoint)>FMath::Square(330.))return {};
    const auto Target=Presentation->FocusTarget(*Delivery,Bindings,Hit.GetComponent());
    if(Target==DeliveryTarget::None)return {};
    return {uint64(GetUniqueID()),uint64(C->GetUniqueID()),Target,{true,true,ClearTarget(Target)}};
}
void AQuartermasterPracticeBank::Refresh()
{
    if(!Walker.IsValid()||!Hands||!Belt)return;
    if(!Presentation->Synchronize(*Delivery,Bindings,*Walker.Get(),*Hands,*Belt))return;
    using Quartermaster::Support;const auto S=Delivery->Visual();CrateMesh->SetCollisionEnabled(S.Crate==Support::Hands?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
    RailMesh->SetCollisionEnabled(S.RailInstalled?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    LineMesh->SetCollisionEnabled(S.Line==Support::Rail?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
}
void AQuartermasterPracticeBank::Tick(float Dt)
{
    Super::Tick(Dt);if(!Walker.IsValid()){Destroy();return;}
    ++Frame;const auto Offer=Delivery->PaintOffer(Focus(),Frame);bOffer=Offer.Visible;
    if(bOffer&&GEngine)GEngine->AddOnScreenDebugMessage(int32(GetUniqueID()),.13f,FColor(224,198,137),FString::Printf(TEXT("%s  Ã‚Â·  %s"),*CastChecked<AHorizonController>(Walker->GetController())->BoundKey(EKeys::E).GetDisplayName().ToString(),UTF8_TO_TCHAR(Offer.Caption)));
}
bool AQuartermasterPracticeBank::Interact(ACharacter& Player)
{
    if(Walker.Get()!=&Player||!bOffer||!Ready())return false;
    const auto R=Delivery->UsePaintedOffer(Focus(),Frame,++Command);bOffer=false;
    if(R==Quartermaster::Result::Applied){Refresh();UE_LOG(LogTemp,Display,TEXT("QUARTERMASTER_PRACTICE revision=%llu"),Delivery->Snapshot().Revision);}
    else if(GEngine)GEngine->AddOnScreenDebugMessage(-1,1.8f,FColor(224,198,137),TEXT("The selected fixture or its placement is obstructed. Re-aim and try again."));
    return true;
}
void AQuartermasterPracticeBank::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Hands)Hands->DestroyComponent();
    if(Belt)Belt->DestroyComponent();Super::EndPlay(Reason);
}

#if UE_BUILD_DEVELOPMENT
FVector AQuartermasterPracticeBank::ProbePoint(Quartermaster::DeliveryTarget Target) const
{
    using Quartermaster::DeliveryTarget;switch(Target){
    case DeliveryTarget::Crate:return CrateMesh->GetComponentLocation();
    case DeliveryTarget::Cradle:return Bindings.Cradle->GetComponentLocation()-FVector(0,0,7);
    case DeliveryTarget::WallBay:return Bindings.WallBay->GetComponentLocation();
    case DeliveryTarget::Rail:return RailMesh->GetComponentLocation();
    case DeliveryTarget::Drawer:return Bindings.Drawer->GetComponentLocation()-GetActorForwardVector()*13;
    default:return GetActorLocation();}
}
#endif
