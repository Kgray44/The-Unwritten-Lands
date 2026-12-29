#include "QuartermasterPracticeBank.h"
#include "CoilPresentation.h"
#include "BankGuide.h"
#include "PracticeResume.h"
#include "../Integration/MaterialJournalOrder.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"
#include "Components/BoxComponent.h"
#include "../Horizon.h"
#include "../UI/WayfinderHUD.h"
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

namespace
{
    FString ReceiptFolder(){return FPaths::ProjectSavedDir()/TEXT("QuartermasterPractice");}
    TArray<FString> ReceiptNames(){
        TArray<FString> Names;IFileManager::Get().FindFiles(Names,*(ReceiptFolder()/TEXT("*.delivery")),true,false);
        Names.RemoveAll([](const FString& Name){
            if(Name.Len()!=61||Name[19]!=TEXT('-')||!Name.EndsWith(TEXT(".delivery")))return true;
            for(int32 I=0;I<19;++I)if(!FChar::IsDigit(Name[I]))return true;
            for(int32 I=20;I<52;++I)if(!FChar::IsHexDigit(Name[I]))return true;
            return false;
        });Names.Sort([](const FString& A,const FString& B){return A>B;});return Names;
    }
    bool ReadReceipt(const FString& Selection,bool Explicit,TArray<uint8>& Bytes,Quartermaster::State& State,Quartermaster::PracticeRecovery& Recovery){
        const auto Names=ReceiptNames();
        const auto* Name=Quartermaster::SelectPracticeReceipt(Names,Selection,Explicit,
            [](const FString& A,const FString& B){return A.Equals(B,ESearchCase::CaseSensitive);});
        if(!Name)return false;
        const FString Path=ReceiptFolder()/(*Name);
        if(IFileManager::Get().FileSize(*Path)!=int64(Quartermaster::DeliveryRecordSize)||
           !FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()!=int32(Quartermaster::DeliveryRecordSize))return false;
        Recovery=Quartermaster::RecoverPractice({Bytes.GetData(),std::size_t(Bytes.Num())},State);
        return Recovery.Accepted;
    }
}
AQuartermasterPracticeBank::AQuartermasterPracticeBank()
{
    PrimaryActorTick.bCanEverTick=true; SetReplicates(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BankRoot")));
    Delivery=CreateDefaultSubobject<UQuartermasterDeliveryComponent>(TEXT("Delivery"));
    Presentation=CreateDefaultSubobject<UQuartermasterBankPresentation>(TEXT("Presentation"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Board(TEXT("/Engine/BasicShapes/Cube.Cube"));Cube=Board.Object;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Round(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));Cylinder=Round.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Stain(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));Finish=Stain.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Weave(TEXT("/Game/UnwrittenLands/Characters/M_TrailCanvas.M_TrailCanvas"));Canvas=Weave.Object;
}
AQuartermasterPracticeBank* AQuartermasterPracticeBank::Find(ACharacter& Player)
{
    if(!Player.GetWorld())return nullptr;
    for(TActorIterator<AQuartermasterPracticeBank> It(Player.GetWorld());It;++It)if(It->Walker.Get()==&Player)return *It;
    return nullptr;
}
AQuartermasterPracticeBank* AQuartermasterPracticeBank::Create(ACharacter& Player,AIsland& Island,bool Resume,const FString& ReceiptName)
{
    return Place(Player,Island,Resume,ReceiptName,nullptr);
}
AQuartermasterPracticeBank* AQuartermasterPracticeBank::Place(ACharacter& Player,AIsland& Island,bool Resume,const FString& ReceiptName,const FTransform* Saved)
{
    if(!Resume&&!ReceiptName.IsEmpty())return nullptr;
    auto* World=Player.GetWorld();auto* PC=Cast<AHorizonController>(Player.GetController());
    if(!World||Island.GetWorld()!=World||!Island.Ready||World->GetNetMode()!=NM_Standalone||!PC||!PC->IsLocalController()||!Player.HasAuthority()||!Player.GetCharacterMovement()||!Player.GetCharacterMovement()->IsMovingOnGround()||PC->GrappleInHand()||Find(Player))return nullptr;
    if(const auto* Glider=Player.FindComponentByClass<UKestrelPractice>();Glider&&Glider->Armed())return nullptr;
    if(Saved&&(!Saved->IsValid()||FVector::Dist(Player.GetActorLocation(),Saved->GetLocation())>500.||
        FVector::Dist2D(Player.GetActorLocation(),Saved->GetLocation())<160.))return nullptr;
    const FVector F=Saved?Saved->Rotator().Vector().GetSafeNormal2D():Player.GetActorForwardVector().GetSafeNormal2D();
    const FVector R=FVector::CrossProduct(FVector::UpVector,F);
    const FVector C=Saved?Saved->GetLocation():Player.GetActorLocation()+F*255.;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(QMBankPlacement),false,&Player);
    FHitResult Floor;if(!World->LineTraceSingleByChannel(Floor,C+FVector(0,0,150),C-FVector(0,0,220),ECC_Visibility,Q)||Floor.ImpactNormal.Z<.94)return nullptr;
    const FVector Ground=Floor.ImpactPoint;
    const auto Dry=[&](FVector P){const auto S=Island.SampleEnvironment(P);return S.bValid&&(!S.Water.Valid||S.Water.SurfaceZ<=P.Z+2.);};
    if(!Dry(Ground))return nullptr;
    for(const FVector D:{F*50.+R*105.,F*50.-R*105.,-F*50.+R*105.,-F*50.-R*105.}){
        FHitResult H;const auto P=Ground+D;
        if(!World->LineTraceSingleByChannel(H,P+FVector(0,0,65),P-FVector(0,0,65),ECC_Visibility,Q)||H.ImpactNormal.Z<.90||FMath::Abs(H.ImpactPoint.Z-Ground.Z)>9.||!Dry(H.ImpactPoint))return nullptr;
    }
    if(Saved&&FVector::Dist(Ground+FVector(0,0,3),Saved->GetLocation())>1.)return nullptr;
    const FRotator Rotation(0,Saved?Saved->Rotator().Yaw:Player.GetActorRotation().Yaw,0);
    if(World->OverlapBlockingTestByChannel(Ground+FVector(0,0,78),Rotation.Quaternion(),ECC_Visibility,FCollisionShape::MakeBox(FVector(48,108,68)),Q))return nullptr;
    FActorSpawnParameters Params;Params.ObjectFlags|=RF_Transient;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Bank=World->SpawnActor<AQuartermasterPracticeBank>(Ground+FVector(0,0,3),Rotation,Params);
    if(Bank&&(!Bank->Initialize(Player)||(Resume&&!Bank->RestorePractice(ReceiptName)))){Bank->Destroy();Bank=nullptr;}return Bank;
}
bool AQuartermasterPracticeBank::HasPracticeReceipt(){return !ReceiptNames().IsEmpty();}
TArray<FString> AQuartermasterPracticeBank::PracticeReceiptNames(){return ReceiptNames();}
bool AQuartermasterPracticeBank::PreviewPracticeReceipt(const FString& ReceiptName,uint64& Revision,Quartermaster::State* Snapshot)
{
    TArray<uint8> Bytes;Quartermaster::State State;Quartermaster::PracticeRecovery Recovery;
    if(!ReadReceipt(ReceiptName,true,Bytes,State,Recovery))return false;
    Revision=State.Revision;if(Snapshot)*Snapshot=State;return true;
}
bool AQuartermasterPracticeBank::SavePractice() const
{
    return SavePracticeAt(FDateTime::UtcNow().GetTicks());
}
bool AQuartermasterPracticeBank::SavePracticeAt(int64 RequestedTick) const
{
    if(!Walker.IsValid()||!Walker->IsLocallyControlled()||!Walker->HasAuthority()||GetNetMode()!=NM_Standalone)return false;
    TArray<uint8> Bytes;if(!Delivery->ExportRecord(Bytes)||Bytes.Num()!=int32(Quartermaster::DeliveryRecordSize))return false;
    Quartermaster::State Accepted; if(!Quartermaster::RecoverPractice({Bytes.GetData(),std::size_t(Bytes.Num())},Accepted).Accepted)return false;
    auto& Platform=FPlatformFileManager::Get().GetPlatformFile();const FString Folder=ReceiptFolder();
    if(!Platform.CreateDirectoryTree(*Folder))return false;
    const auto Existing=ReceiptNames();
    const int64 Last=Existing.IsEmpty()?-1:FCString::Atoi64(*Existing[0].Left(19));
    std::int64_t Tick=0;
    if(!MaterialJournal::NextTick(RequestedTick,Last,FDateTime::MaxValue().GetTicks(),Tick))return false;
    const FString Stem=FString::Printf(TEXT("%019lld-%s"),int64(Tick),*FGuid::NewGuid().ToString(EGuidFormats::Digits));
    const FString Partial=Folder/(Stem+TEXT(".partial")),Final=Folder/(Stem+TEXT(".delivery"));
    // No replace or deletion of older receipts. The authoritative game save is untouched.
    return !Platform.FileExists(*Final)&&FFileHelper::SaveArrayToFile(Bytes,*Partial)&&Platform.MoveFile(*Final,*Partial);
}
#if UE_BUILD_DEVELOPMENT
bool AQuartermasterPracticeBank::ProbeSavePracticeAt(int64 RequestedTick) const
{
    return FApp::IsUnattended()&&SavePracticeAt(RequestedTick);
}
bool AQuartermasterPracticeBank::ProbeReceiptOrder(int64 FirstTick,const TArray<uint64>& Revisions) const
{
    if(!FApp::IsUnattended())return false;
    const auto Names=ReceiptNames();
    if(Names.Num()!=Revisions.Num())return false;
    for(int32 I=0;I<Revisions.Num();++I){
        const auto& Name=Names[Names.Num()-1-I];
        if(FCString::Atoi64(*Name.Left(19))!=FirstTick+I)return false;
        const FString Path=ReceiptFolder()/Name;
        if(IFileManager::Get().FileSize(*Path)!=int64(Quartermaster::DeliveryRecordSize))return false;
        TArray<uint8> Bytes;if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()!=int32(Quartermaster::DeliveryRecordSize))return false;
        Quartermaster::State State;
        if(!Quartermaster::RecoverPractice({Bytes.GetData(),std::size_t(Bytes.Num())},State).Accepted||State.Revision!=Revisions[I])return false;
    }
    return true;
}
#endif
bool AQuartermasterPracticeBank::RestorePractice(const FString& ReceiptName)
{
    TArray<uint8> Bytes;Quartermaster::State State;Quartermaster::PracticeRecovery Recovery;
    if(!ReadReceipt(ReceiptName,!ReceiptName.IsEmpty(),Bytes,State,Recovery)||!Delivery->RestoreRecord(Bytes))return false;
    Command=Recovery.LastCommand;bOffer=false;Refresh();return true;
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
    // A real side table on the existing delivery bank. Its material samples
    // are visual cues; exact selected stock remains in the authoritative pack.
    CraftingTray=Piece(Root,{0,-57,95},{62,34,7},FColor(164,114,63));
    Piece(Root,{-25,-57,47},{7,8,89},Wood,false);
    Piece(Root,{25,-57,47},{7,8,89},Wood,false);
    for(int32 I=0;I<4;++I){
        auto* Twig=Piece(Root,{-15+I*3.,-61+I*2.,100},{23,1.2,1.2},FColor(98,65,36),false,true);
        if(Twig)Twig->SetRelativeRotation(FRotator(0,0,90));
    }
    for(int32 I=0;I<3;++I)Piece(Root,{-17+I*2.,-48,100},{10,2,1.5},FColor(200,169,105),false);
    Bindings.Drawer=Anchor(Root,{-27,0,62});Piece(Bindings.Drawer,{0,0,0},{21,66,17},Wood);Piece(Bindings.Drawer,{-14,0,0},{7,24,5},Brass);
    Bindings.CrateVisual=Anchor(Bindings.Pad,{0,0,0});CrateMesh=Piece(Bindings.CrateVisual,{0,0,16},{48,48,32},Wood);
    for(double Y:{-24.,24.}){Piece(Bindings.CrateVisual,{0,Y,17},{48,5,32},Iron,false);for(double Z:{7.,16.,25.})Piece(Bindings.CrateVisual,{0,Y*1.015,Z},{46,.65,.8},FColor(71,46,30),false);}
    for(double X:{-16.,0.,16.})Piece(Bindings.CrateVisual,{X,0,1},{4,47,2},Pale,false);
    Bindings.LidVisual=Anchor(Bindings.CrateVisual,{0,0,33});Piece(Bindings.LidVisual,{0,0,0},{51,51,6},Pale,false);
    Bindings.BoardAndPegsVisual=Anchor(Bindings.CrateVisual,{0,0,27});Piece(Bindings.BoardAndPegsVisual,{0,0,4},{38,12,4},Pale,false);Piece(Bindings.BoardAndPegsVisual,{0,14,5},{7,7,10},Pale,false);Piece(Bindings.BoardAndPegsVisual,{14,14,5},{7,7,10},Pale,false);
    Bindings.CrateSpareAnchor=Anchor(Bindings.CrateVisual,{-12,-9,31});Bindings.DrawerSpareAnchor=Anchor(Bindings.Drawer,{-15,20,14});
    Bindings.SpareVisual=Anchor(Bindings.CrateSpareAnchor,{0,0,0});Piece(Bindings.SpareVisual,{0,0,0},{9,9,7},Brass,false,true);
    Bindings.RailVisual=Anchor(Bindings.WallBay,{-12,0,14});RailMesh=Piece(Bindings.RailVisual,{0,0,0},{10,57,9},Pale);
    for(double Y:{-19.,0.,19.}){auto* Peg=Piece(Bindings.RailVisual,{-8,Y,0},{7,7,19},Pale,false,true);Peg->SetRelativeRotation(FRotator(90,0,0));}
    Bindings.RailLineAnchor=Anchor(Bindings.RailVisual,{-20,0,-20});Bindings.LineVisual=Anchor(Bindings.RailLineAnchor,{0,0,0});
    const auto Coil=Quartermaster::CoilFor(Delivery->Snapshot().LineMillimeters);
    if(!Coil.Valid)return false;
    LineMesh=NewObject<UBoxComponent>(this,NAME_None,RF_Transient);AddInstanceComponent(LineMesh);LineMesh->SetupAttachment(Bindings.LineVisual);LineMesh->SetBoxExtent(FVector(Coil.HalfWidthCm,Coil.OuterRadiusCm,Coil.OuterRadiusCm));
    LineMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);LineMesh->SetCollisionResponseToAllChannels(ECR_Ignore);LineMesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);LineMesh->RegisterComponent();
    auto* RopeMesh=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);AddInstanceComponent(RopeMesh);RopeMesh->SetupAttachment(Bindings.LineVisual);RopeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);RopeMesh->RegisterComponent();
    TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Tri;TArray<FLinearColor> Colors;TArray<FProcMeshTangent> Tangents;
    const auto Point=[&](std::size_t I){const auto P=Coil.Points[I];return FVector(P.X,P.Y,P.Z);};constexpr int Sides=8;
    for(std::size_t I=0;I<Coil.Points.size();++I){const FVector P=Point(I),Dir=(Point(FMath::Min(I+1,Coil.Points.size()-1))-Point(I?I-1:0)).GetSafeNormal();
        const FVector U=FVector::CrossProduct(Dir,FVector::ForwardVector).GetSafeNormal(),W=FVector::CrossProduct(Dir,U).GetSafeNormal();
        for(int J=0;J<Sides;++J){const double A=2.*PI*J/Sides;const FVector Normal=U*FMath::Cos(A)+W*FMath::Sin(A);V.Add(P+Normal*Coil.RopeRadiusCm);N.Add(Normal);UV.Add({double(I)*.04,double(J)/Sides});Colors.Add(FLinearColor::FromSRGBColor(Rope));Tangents.Emplace(Dir,false);}
        if(I){const int32 Base=int32(I*Sides);for(int J=0;J<Sides;++J){const int32 K=(J+1)%Sides;Tri.Append({Base-Sides+J,Base+K,Base-Sides+K,Base-Sides+J,Base+J,Base+K});}}
    }
    RopeMesh->CreateMeshSection_LinearColor(0,V,Tri,N,UV,Colors,Tangents,false,false);if(Canvas)RopeMesh->SetMaterial(0,Canvas);else if(Finish){if(auto* Mat=UMaterialInstanceDynamic::Create(Finish,RopeMesh)){Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Rope));RopeMesh->SetMaterial(0,Mat);}}
    auto PlayerAnchor=[&](FVector Offset){auto* C=NewObject<USceneComponent>(&Player,NAME_None,RF_Transient);Player.AddInstanceComponent(C);C->SetupAttachment(Player.GetRootComponent());C->SetRelativeLocation(Offset);C->RegisterComponent();return C;};
    Hands=PlayerAnchor({52,0,10});Belt=PlayerAnchor({-7,36,-16});Refresh();return true;
}
bool AQuartermasterPracticeBank::CanUseCrafting(const ACharacter& Player) const
{
#if !UE_BUILD_SHIPPING
    if(TrialLight)return false;
#endif
    const auto* PC=Cast<AHorizonController>(Player.GetController());
    if(Walker.Get()!=&Player||!PC||!PC->IsLocalController()||!Player.HasAuthority()||GetNetMode()!=NM_Standalone||
       !CraftingTray||!Player.GetCharacterMovement()||!Player.GetCharacterMovement()->IsMovingOnGround()||
       PC->GetViewTarget()!=&Player||PC->GrappleInHand()||
       FVector::DistSquared(Player.GetActorLocation(),CraftingTray->GetComponentLocation())>FMath::Square(360.))return false;
    if(const auto* Glider=Player.FindComponentByClass<UKestrelPractice>();Glider&&Glider->Armed())return false;
    // A wall cannot make an otherwise nearby station usable.
    FCollisionQueryParams Q(SCENE_QUERY_STAT(FieldCraftReach),false,&Player);Q.AddIgnoredActor(this);
    return !GetWorld()->LineTraceTestByChannel(Player.GetPawnViewLocation(),CraftingTray->GetComponentLocation()+FVector(0,0,8),ECC_Visibility,Q);
}
FVector AQuartermasterPracticeBank::CraftingOutputLocation() const
{
    return GetActorTransform().TransformPosition(FVector(12,-57,101));
}
bool AQuartermasterPracticeBank::CraftingFocused() const
{
    const auto* C=Walker.Get();
    if(!C||!Ready()||!CanUseCrafting(*C))return false;
    auto* PC=CastChecked<AHorizonController>(C->GetController());FVector Eyes;FRotator Aim;PC->GetPlayerViewPoint(Eyes,Aim);
    FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(FieldCraftFocus),false,C);
    return GetWorld()->LineTraceSingleByChannel(Hit,Eyes,Eyes+Aim.Vector()*650.,ECC_Visibility,Q)&&Hit.GetComponent()==CraftingTray.Get();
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
#if !UE_BUILD_SHIPPING
    if(TrialLight){bOffer=false;TickLight();return;}
#endif
    ++Frame;const auto Fresh=Focus();const auto Offer=Delivery->PaintOffer(Fresh,Frame);bOffer=Offer.Visible;
    const auto Guide=Quartermaster::BankGuide(Delivery->Snapshot(),Offer,Fresh);
    if(CraftingFocused()){
        auto* OwnerPC=Cast<AHorizonController>(Walker->GetController());auto* OwnerHUD=OwnerPC?Cast<AWaymarkHUD>(OwnerPC->GetHUD()):nullptr;
        if(OwnerHUD&&ActivePrompt!=TEXT("E - Open weaving bench")){
            OwnerHUD->DismissNotification(ActivePrompt);ActivePrompt=TEXT("E - Open weaving bench");OwnerHUD->Notify(ActivePrompt);
        }
        bOffer=false;LastPromptOffer={};return;
    }
    auto* PC=Cast<AHorizonController>(Walker->GetController());auto* HUD=PC?Cast<AWaymarkHUD>(PC->GetHUD()):nullptr;
    if(!Guide.Visible||!HUD){
        if(HUD)HUD->DismissNotification(ActivePrompt);
        ActivePrompt.Reset();LastPromptOffer={};return;
    }
    const double Now=GetWorld()->GetTimeSeconds();
    if(ActivePrompt.IsEmpty()||Offer.Revision!=LastPromptOffer.Revision||Offer.Action!=LastPromptOffer.Action||Offer.Target!=LastPromptOffer.Target||Guide.Blocked!=LastPromptBlocked||Now>=PromptRefreshAt){
        HUD->DismissNotification(ActivePrompt);
        const FString Caption=FString::Printf(TEXT("%s | %s%s"),*PC->KeyLabel(EKeys::E),UTF8_TO_TCHAR(Guide.Caption),Guide.Blocked?TEXT(" (placement blocked)"):TEXT(""));
        ActivePrompt=Caption+FString::Printf(TEXT("\n%s | %s | %s | %s"),UTF8_TO_TCHAR(Guide.Crate),UTF8_TO_TCHAR(Guide.Rail),UTF8_TO_TCHAR(Guide.Coil),UTF8_TO_TCHAR(Guide.Fitting));
        LastPromptOffer=Offer;LastPromptBlocked=Guide.Blocked;PromptRefreshAt=Now+6.;HUD->Notify(ActivePrompt);
    }
}
bool AQuartermasterPracticeBank::Interact(ACharacter& Player)
{
#if !UE_BUILD_SHIPPING
    if(TrialLight)return false;
#endif
    if(Walker.Get()==&Player&&CraftingFocused()){
        auto* PC=Cast<AHorizonController>(Player.GetController());
        if(auto* HUD=PC?Cast<AWayfinderHUD>(PC->GetHUD()):nullptr;HUD&&HUD->OpenFieldCrafting())return true;
    }
    if(Walker.Get()!=&Player||!bOffer||!Ready()||Command==MAX_uint64)return false;
    const auto R=Delivery->UsePaintedOffer(Focus(),Frame,++Command);bOffer=false;
    auto* PC=Cast<AHorizonController>(Player.GetController());auto* HUD=PC?Cast<AWaymarkHUD>(PC->GetHUD()):nullptr;
    if(HUD)HUD->DismissNotification(ActivePrompt);ActivePrompt.Reset();
    if(R==Quartermaster::Result::Applied){Refresh();UE_LOG(LogTemp,Display,TEXT("QUARTERMASTER_PRACTICE revision=%llu"),Delivery->Snapshot().Revision);}
    else if(HUD)HUD->Notify(TEXT("Placement blocked. Clear the target and try again."));
    return true;
}
void AQuartermasterPracticeBank::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Walker.IsValid())if(auto* PC=Cast<AHorizonController>(Walker->GetController()))if(auto* HUD=Cast<AWaymarkHUD>(PC->GetHUD()))HUD->DismissNotification(ActivePrompt);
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
