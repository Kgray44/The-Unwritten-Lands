#include "../Quartermaster/QuartermasterPracticeBank.h"
#if !UE_BUILD_SHIPPING
#include "FirstLight.h"
#include "Leaves.h"
#include "LiftCard.h"
#include "../Character/ExplorerDrape.h"
#include "../UI/WayfinderHUD.h"
#include "../UI/WayfinderPreferences.h"
#include "Engine/LocalPlayer.h"
#include "Materials/MaterialInterface.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/StrongObjectPtr.h"
#include "../Equipment/FieldCamera.h"
#include "../Kestrel/KestrelPractice.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Misc/Crc.h"

struct FBankLight
{
    Aether::Session Model;
    FString Journal;
    TWeakObjectPtr<const AIsland> Site;
    uint32 Recipe=0;
    FGuid WorldKey;
    UStaticMeshComponent* Accent=nullptr;
    UStaticMeshComponent* Crystal=nullptr;
    UStaticMeshComponent* Twig=nullptr;
    UStaticMeshComponent* Smooth=nullptr;
    TStrongObjectPtr<UMaterialInterface> DefaultFinish;
    TMap<FName,TWeakObjectPtr<UMaterialInterface>> Palette;
    FName LastCue;
    void MapCues()
    {
        DefaultFinish.Reset(Accent->GetMaterial(0));
        for(const TCHAR* Event:{TEXT("ChargeStart"),TEXT("WindingPulse"),TEXT("TipReady"),TEXT("Release"),
            TEXT("GuidedMote"),TEXT("SocketSettle"),TEXT("Depleted"),TEXT("WindImpulse"),TEXT("IceGrowth"),
            TEXT("RitualTrace"),TEXT("Shutdown")}){
            FString Path;
            if(GConfig->GetString(TEXT("AetherVeil"),Event,Path,GGameUserSettingsIni)&&Path.StartsWith(TEXT("/Game/"))){
                // Only a resident material may override the built-in accent. Never load a package here.
                if(auto* Material=Cast<UMaterialInterface>(FSoftObjectPath(Path).ResolveObject()))
                    Palette.Add(FName(Event),Material);
            }
        }
    }
    void Cue(FName Event)
    {
        if(Event==LastCue)return;
        LastCue=Event;
        auto* Optional=Palette.FindRef(Event).Get();
        Accent->SetMaterial(0,Optional?Optional:DefaultFinish.Get());
    }
    USceneComponent* Berth=nullptr;
    UStaticMeshComponent* Sail=nullptr;
    UStaticMeshComponent* Rudder=nullptr;
    USceneComponent* Shaft=nullptr;
    UPointLightComponent* Glow=nullptr;
    UPointLightComponent* Hearth=nullptr;
    USceneComponent* Deck=nullptr;
    USceneComponent* HullEnds=nullptr;
    USceneComponent* InkTable=nullptr;
    UStaticMeshComponent* InkArm=nullptr;
    UStaticMeshComponent* InkScript[2]{};
    UStaticMeshComponent* InkTime[2]{};
    USceneComponent* CutList=nullptr;
    UStaticMeshComponent* Bobbin[2]{};
    USceneComponent* Windings[2]{};
    UStaticMeshComponent* Polarity[2]{};
    UStaticMeshComponent* YardStock=nullptr;
    UStaticMeshComponent* YardBlade=nullptr;
    UStaticMeshComponent* Floor=nullptr;
    UStaticMeshComponent* Blind=nullptr;
    UStaticMeshComponent* DeckCloth=nullptr;
    UStaticMeshComponent* Tiller=nullptr;
    UStaticMeshComponent* LoadNeedles[2]{};
    UStaticMeshComponent* ChargeNeedle=nullptr;
    UPointLightComponent* Beacon=nullptr;
    FVector Socket;
    TArray<UStaticMeshComponent*> Petals;
    double Last=0;
    TArray<UStaticMeshComponent*> Curtain;
    int32 Choice=0,LeafIndex=0,PartIndex=0;
    bool Wait=true;
    FKey Next=EKeys::Semicolon,Confirm=EKeys::Backslash,Cancel=EKeys::Apostrophe;

    void Keys()
    {
        auto Read=[](const TCHAR* Name,FKey& Key){
            FString Value;
            if(GConfig->GetString(TEXT("AetherPractice"),Name,Value,GGameUserSettingsIni)){
                FKey Candidate{FName(*Value)};
                if(Candidate.IsValid()&&!Candidate.IsAnalog())Key=Candidate;
            }
        };
        Read(TEXT("Next"),Next);Read(TEXT("Confirm"),Confirm);Read(TEXT("Cancel"),Cancel);
    }
};

// Separate practice slot. Keep the last verified generation until the next one reads back.
namespace {
uint64 BankWorld(const FGuid& Id)
{
    return Aether::channel((uint64(Id.A)<<32)|Id.B,(uint64(Id.C)<<32)|Id.D,7);
}
FString BankJournal(const AIsland& Land)
{
    return FString::Printf(TEXT("AetherSolo_v2_%s_%u_Bank7_"),*Land.WorldId.ToString(EGuidFormats::Digits),Land.Digest);
}
FString LightSlot(const FString& Name,int32 Index){return Name+FString::FromInt(Index);}
struct FLightRecord {
    FTransform Pose;
    int64 Generation=0;
    Aether::Session Model;
};
bool ReadLight(const FString& Name,int32 Index,FLightRecord& Out)
{
    TArray<uint8> Bytes;
    if(!UGameplayStatics::LoadDataFromSlot(Bytes,LightSlot(Name,Index),0)||Bytes.Num()<100||Bytes.Num()>901000)return false;
    FMemoryReader In(Bytes);
    uint32 Checksum=0;
    In<<Checksum;
    if(Checksum!=FCrc::MemCrc32(Bytes.GetData()+4,Bytes.Num()-4))return false;
    In<<Out.Generation<<Out.Pose;
    if(In.IsError()||In.AtEnd()||Out.Generation<=0||!Out.Pose.IsValid()||!Out.Pose.GetScale3D().Equals(FVector::OneVector))return false;
    return Out.Model.restore(std::string(reinterpret_cast<const char*>(Bytes.GetData()+In.Tell()),Bytes.Num()-In.Tell()));
}
int32 LatestLight(const FString& Name,FLightRecord& Out)
{
    FLightRecord Other;
    const bool First=ReadLight(Name,0,Out);
    if(ReadLight(Name,1,Other)&&(!First||Other.Generation>Out.Generation)){Out=MoveTemp(Other);return 1;}
    return First?0:-1;
}
}
// Coordinates in the practice bank frame. Every accepted route includes
// clearance for passive descent at the destination and along the stroke.
static FVector DeckDatum(double X,double Y,bool Built=false){
    return {100.*X,(Built?420.:220.)+100.*Y,14.};
}
static bool DeckRoom(AQuartermasterPracticeBank& Bank,FBankLight& T,ACharacter& Rider,
        double X,double Y,double ToX,double ToY,bool IgnoreRider,bool Tilt=false,bool LaunchHull=false){
    const bool LongHull=LaunchHull||T.Model.yard.step==Aether::Slipway::Mounted;
    const double Extent=LongHull?240.:170.;
    // The bank itself is ignored by world sweeps. Keep the longer
    // rotating hull out of the bank's own occupied strip as well.
    if(LongHull&&FMath::Min(Y,ToY)<-0.6)return false;
    const auto Transform=Bank.GetActorTransform();
    const auto A=Transform.TransformPosition(DeckDatum(X,Y,LongHull));
    const auto B=Transform.TransformPosition(DeckDatum(ToX,ToY,LongHull));
    FCollisionQueryParams Q(SCENE_QUERY_STAT(AetherDeckRoute),false,&Bank);
    if(IgnoreRider)Q.AddIgnoredActor(&Rider);
    // 170 cm encloses the rotating 300 x 150 cm cabin at any yaw.
    // Reserve the entire 100 cm climb and passive descent volume.
    for(double U:{-Extent,0.,Extent})for(double V:{-Extent,0.,Extent}){
        const auto At=B+Transform.TransformVectorNoScale({U,V,0});
        const auto Soil=T.Site->SampleEnvironment(At);
        if(!Soil.bValid||At.Z-Soil.FloorZ<7.||At.Z-Soil.FloorZ>30.||
           (Soil.Water.Valid&&Soil.Water.SurfaceZ>Soil.FloorZ))return false;
    }
    // At four degrees about both axes the upper rail may travel
    // another 21 cm horizontally. Cover that arc before arming tilt.
    const bool Banked=Tilt||T.Model.deck.pitch||T.Model.deck.roll;
    const double Width=Extent+(Banked?25.:0.);
    const auto Box=FCollisionShape::MakeBox(FVector(Width,Width,Banked?174.:164.));
    const FVector Offset(0,0,Banked?168.:158.);
    for(auto Channel:{ECC_Pawn,ECC_Visibility}){
        if(Bank.GetWorld()->OverlapBlockingTestByChannel(B+Offset,Transform.GetRotation(),Channel,Box,Q))return false;
        if(A!=B&&Bank.GetWorld()->SweepTestByChannel(A+Offset,B+Offset,Transform.GetRotation(),Channel,Box,Q))return false;
    }
    return true;
}

static bool DeckAligned(const FBankLight& T){
    const auto Pose=T.Deck->GetRelativeRotation();
    return FMath::Abs(Pose.Pitch-T.Model.deck.pitch)<.05&&FMath::Abs(Pose.Roll-T.Model.deck.roll)<.05&&
        FMath::Abs(FRotator::NormalizeAxis(Pose.Yaw-
        FMath::RadiansToDegrees(T.Model.deck.yaw)))<.05;
}

static bool DeckContact(const FBankLight& T,const ACharacter& Rider){
    const auto* Move=Rider.GetCharacterMovement();
    return T.Floor&&Move&&Move->IsMovingOnGround()&&Move->CurrentFloor.IsWalkableFloor()&&
        Move->CurrentFloor.HitResult.GetComponent()==T.Floor;
}

static void FollowDeck(AQuartermasterPracticeBank& Bank,FBankLight& T,ACharacter& Rider,double Now){
    auto& M=T.Model;
    const auto& D=M.deck;
    const bool Show=M.awake&&D.built;
    if(!Show){
        if(!T.Deck->IsVisible())return;
        T.Deck->SetVisibility(false,true);
        T.Floor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return;
    }
    if(!T.Deck->IsVisible()){
        if(!DeckRoom(Bank,T,Rider,D.x,D.y,D.x,D.y,false))return;
        T.Deck->SetRelativeLocationAndRotation(DeckDatum(D.x,D.y,D.extent>2.),FRotator(0.,FMath::RadiansToDegrees(D.yaw),0.));
        T.Deck->SetVisibility(true,true);
        T.Floor->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    }
    auto Submit=[&](const char* Cmd){return M.submit(M.log.size()+1,Cmd).ok;};
    if(D.busy()){
        const auto Local=T.Deck->GetComponentTransform().InverseTransformPosition(Rider.GetActorLocation());
        const int U=Local.X>35?1:Local.X< -35?-1:0;
        const int V=Local.Y>20?1:Local.Y< -20?-1:0;
        if(!DeckContact(T,Rider)||FMath::Abs(Local.X)>135||FMath::Abs(Local.Y)>62||
           FMath::RoundToInt(Rider.GetCharacterMovement()->Mass)!=D.riderKg||
           (D.fore!=U&&!Submit(U>D.fore?"walk fore":"walk aft"))||
           (D.side!=V&&!Submit(V>D.side?"walk right":"walk left")))Submit("lost footing");
    }
    const auto Target=DeckDatum(D.east(Now-T.Last),D.north(Now-T.Last),D.extent>2.)+FVector(0,0,double(D.heightCm));
    const auto Prior=T.Deck->GetRelativeLocation();
    const double Frame=FMath::Min(.1,double(Bank.GetWorld()->GetDeltaSeconds()));
    auto Next=Prior+(Target-Prior).GetClampedToMaxSize(105.*Frame);
    // Smooth accepted five-centimetre lift pulses and governor steps.
    // Initial takeoff and the emergency brake retain the fast catch.
    const double Rise=Target.Z-Prior.Z;
    if(FMath::Abs(Rise)<=10.01){
        const double Limit=(D.approaching||!D.aloft?10.5:5.5)*Frame;
        Next.Z=Prior.Z+FMath::Clamp(Rise,-Limit,Limit);
    }
    // Recheck moved scenery and new occupants. Never move the actor or
    // disable pawn collision. CharacterMovement owns the walking base.
    const double CurrentYaw=T.Deck->GetRelativeRotation().Yaw;
    const double Gap=FRotator::NormalizeAxis(FMath::RadiansToDegrees(D.yaw)-CurrentYaw);
    const double Step=40.*Frame;
    const auto Old=T.Deck->GetRelativeRotation();
    const auto Tilt=[&](double From,double To){return From+FMath::Clamp(To-From,-Step,Step);};
    const FRotator Heading(Tilt(Old.Pitch,D.pitch),CurrentYaw+FMath::Clamp(Gap,-Step,Step),Tilt(Old.Roll,D.roll));
    const bool Banked=D.pitch||D.roll||FMath::Abs(Old.Pitch)>.001||FMath::Abs(Old.Roll)>.001;
    // Level before descending through the last foot of clearance.
    if(Banked&&Next.Z<Prior.Z)Next.Z=Prior.Z;
    if(!Next.Equals(Prior,.001)||!Old.Equals(Heading,.001)){
        const auto Delta=Bank.GetActorTransform().TransformVectorNoScale(Next-Prior);
        FCollisionQueryParams Q(SCENE_QUERY_STAT(AetherDeckStep),false,&Bank);
        if(DeckContact(T,Rider))Q.AddIgnoredActor(&Rider);
        const FVector From=T.Deck->GetComponentLocation()+FVector(0,0,105);
        const double Width=D.extent*100.+(Banked?25.:0.);
        const auto Volume=FCollisionShape::MakeBox(FVector(Width,Width,Banked?128.:110.));
        bool Blocked=false;
        for(auto Channel:{ECC_Pawn,ECC_Visibility})
            Blocked|=Bank.GetWorld()->SweepTestByChannel(From,From+Delta,Bank.GetActorQuat(),Channel,Volume,Q);
        if(!Blocked)T.Deck->SetRelativeLocationAndRotation(Next,Heading);
        else if(D.busy())Submit("lost footing");
    }
    // The two slide indicators follow the accepted trim. They remain
    // readable with the light and the motion effects switched off.
    for(int I=0;I<2;++I){
        const double Load=I?D.rightN:D.leftN;
        T.LoadNeedles[I]->SetRelativeLocation({I?119.:-119.,64,25.+75.*Load/1350.});
    }
    T.ChargeNeedle->SetRelativeLocation({-85.+170.*M.lift.source/2500.,64.,29.});
    const bool LongHull=M.yard.step==Aether::Slipway::Mounted;
    if(T.HullEnds->IsVisible()!=LongHull)T.HullEnds->SetVisibility(LongHull,true);
    T.DeckCloth->SetVisibility(D.sailing);
    T.Tiller->SetRelativeRotation(FRotator(0.,D.rudder*36.,0.));
    T.Beacon->SetVisibility(D.light>0);
    const auto Sky=T.Site->SampleEnvironment(T.Deck->GetComponentLocation());
    const auto Sun=Sky.bValid?ExplorerDrape::Sun(Sky.Climate.Light,Sky.Climate.Elevation,Sky.Climate.CloudDensity,Sky.Rain):0.f;
    T.Blind->SetVisibility(D.opening(Sun)<1.);
}

bool AQuartermasterPracticeBank::CanPackLight() const
{
    if(!TrialLight)return true;
    const auto& T=*TrialLight;
    return !T.Model.deck.busy()&&!T.Model.deck.charging&&Walker.IsValid()&&!DeckContact(T,*Walker.Get())&&
        (!T.Model.deck.built||!T.Deck->IsVisible()||
         (DeckAligned(T)&&T.Deck->GetRelativeLocation().Equals(DeckDatum(T.Model.deck.x,T.Model.deck.y,T.Model.deck.extent>2.),.1)));
}
bool AQuartermasterPracticeBank::SaveLight() const
{
    if(!TrialLight||!TrialLight->Model.canBookmark()||!TrialLight->Site.IsValid()||TrialLight->Site->WorldId!=TrialLight->WorldKey||TrialLight->Site->Digest!=TrialLight->Recipe)return false;
    const auto& D=TrialLight->Model.deck;
    if(D.built&&TrialLight->Model.awake&&(!TrialLight->Deck->IsVisible()||!DeckAligned(*TrialLight)||
       !TrialLight->Deck->GetRelativeLocation().Equals(DeckDatum(D.x,D.y,D.extent>2.),.1)||
       !Walker.IsValid()||DeckContact(*TrialLight,*Walker.Get())))return false;
    const auto& Name=TrialLight->Journal;
    FLightRecord Prior;
    const int32 Latest=LatestLight(Name,Prior);
    if(Latest<0&&(UGameplayStatics::DoesSaveGameExist(LightSlot(Name,0),0)||UGameplayStatics::DoesSaveGameExist(LightSlot(Name,1),0)))return false;
    if(Prior.Generation==MAX_int64)return false;
    int64 Generation=Prior.Generation+1;
    FTransform Pose=GetActorTransform();
    const int32 Slot=Latest==0?1:0;
    auto Data=TrialLight->Model.save();
    if(Data.empty())return false;
    TArray<uint8> Bytes;
    FMemoryWriter Out(Bytes);
    uint32 Checksum=0;
    Out<<Checksum<<Generation<<Pose;
    Out.Serialize(Data.data(),Data.size());
    Checksum=FCrc::MemCrc32(Bytes.GetData()+4,Bytes.Num()-4);
    Out.Seek(0);Out<<Checksum;
    return !Out.IsError()&&UGameplayStatics::SaveDataToSlot(Bytes,LightSlot(Name,Slot),0)&&ReadLight(Name,Slot,Prior)&&
        Prior.Generation==Generation&&Prior.Pose.Equals(Pose)&&Prior.Model.save()==Data;
}
AQuartermasterPracticeBank* AQuartermasterPracticeBank::CreateLight(ACharacter& Player,AIsland& Island,bool Resume)
{
    if(!Island.Ready||!Island.WorldId.IsValid()||Island.GetNetMode()!=NM_Standalone)return nullptr;
    const auto Name=BankJournal(Island);
    if(!Resume&&(UGameplayStatics::DoesSaveGameExist(LightSlot(Name,0),0)||
        UGameplayStatics::DoesSaveGameExist(LightSlot(Name,1),0)))return nullptr;
    FLightRecord Record;
    if(Resume&&(LatestLight(BankJournal(Island),Record)<0||!Record.Model.canBookmark()||
        Record.Model.origin!=uint32(Island.Recipe.Seed)||Record.Model.stock.graph.World!=BankWorld(Island.WorldId)))return nullptr;
    auto* Bank=Place(Player,Island,false,FString(),Resume?&Record.Pose:nullptr);
    if(!Bank)return nullptr;
    if(!Bank->StartLight(Island,Resume)){Bank->Destroy();return nullptr;}
    if(Resume)Bank->TrialLight->Model=MoveTemp(Record.Model);
    return Bank;
}
bool AQuartermasterPracticeBank::StartLight(const AIsland& Land,bool Resume)
{
    if(TrialLight||!Walker.IsValid()||GetNetMode()!=NM_Standalone||!HasAuthority()||!Cylinder||!Cube)return false;
    auto T=MakeShared<FBankLight>();
    T->Site=&Land;T->Recipe=Land.Digest;T->WorldKey=Land.WorldId;
    T->Journal=BankJournal(Land);
    if(!Resume){
        T->Model=Aether::Session(uint32(Land.Recipe.Seed),BankWorld(Land.WorldId));
        T->Model.submit(1,"awakening");T->Model.submit(2,"bank");
    }
    T->Keys();
    if(T->Next==T->Confirm||T->Next==T->Cancel||T->Confirm==T->Cancel)return false;
    T->Last=GetWorld()->GetTimeSeconds();
    const FVector Base(12,-57,103);
    const FColor Brass(183,115,44),Cherry(114,52,31);
    T->Socket=GetActorTransform().TransformPosition(Base+FVector(0,0,14));
    for(int Z:{0,28})Piece(GetRootComponent(),Base+FVector(0,0,Z),{20,20,3},Brass,false,true);
    for(int X:{-6,6})for(int Y:{-6,6})
        Piece(GetRootComponent(),Base+FVector(X,Y,14),{1,1,26},Brass,false);
    T->Crystal=Piece(GetRootComponent(),{-12,-28,111},{6,6,11},{124,193,192},false,true);
    T->Twig=Piece(GetRootComponent(),{-36,30,7},{4,4,136},{102,43,24},false,true);
    T->Twig->SetRelativeRotation(FRotator(0,0,90));
    T->Smooth=Piece(GetRootComponent(),{-44,30,7},{4,4,136},{134,76,41},false,true);
    T->Smooth->SetRelativeRotation(FRotator(0,0,90));
    // The walkable floor is full scale. Only the centre carries passengers.
    T->Deck=Anchor(GetRootComponent(),DeckDatum(0,0));
    // A measured cut diagram at one tenth scale. Never count the
    // presentation pieces as loose or harvestable material.
    // A bench diagram. The marks remain after the two exposure bars run out.
    T->InkTable=Anchor(GetRootComponent(),{4,12,101});
    Piece(T->InkTable,{0,0,4},{10,10,8},Brass,false,true);
    T->InkArm=Piece(T->InkTable,{0,0,9},{12,2,1},Cherry,false);
    for(int I=0;I<2;++I){
        const double X=I?15.:-15.;
        Piece(T->InkTable,{X,0,1},{16,21,1},{243,219,163},false);
        T->InkScript[I]=Piece(T->InkTable,{X,-3,2},{10,1,.5},{60,39,28},false);
        T->InkTime[I]=Piece(T->InkTable,{X,3,2},{1,1.5,.5},{239,165,48},false);
    }
    T->InkTable->SetVisibility(false,true);
    T->CutList=Anchor(GetRootComponent(),{4,12,101});
    T->YardStock=Piece(T->CutList,{0,0,8},{46,15,14},Cherry,false);
    T->YardBlade=Piece(T->CutList,{0,11,3},{14,2,1},Brass,false);
    for(int Mark=-23;Mark<=23;Mark+=2)
        Piece(T->CutList,{double(Mark),-9,1},{.3,Mark%5==0?4.:2.,.4},Brass,false);
    for(int I=0;I<2;++I){
        const double X=I?10.:-10.;
        T->Bobbin[I]=Piece(T->CutList,{X,0,11},{10,10,20},Cherry,false,true);
        T->Windings[I]=Anchor(T->CutList,{X,0,11});
        for(int Turn=-3;Turn<=3;++Turn)
            Piece(T->Windings[I],{0,0,Turn*2.},{10.6,10.6,1.4},Brass,false,true);
        T->Polarity[I]=Piece(T->Windings[I],{0,0,11},{11,1.5,1.5},{250,208,103},false);
    }
    T->CutList->SetVisibility(false,true);
    T->HullEnds=Anchor(T->Deck,{0,0,0});
    for(double End:{-1.,1.}){
        Piece(T->HullEnds,{End*185.,0,-3},{70,75,6},Cherry,false);
        Piece(T->HullEnds,{End*225.,0,9},{10,45,30},Cherry,false);
        for(double Side:{-1.,1.})Piece(T->HullEnds,{End*185.,Side*36.,10},{70,3,24},Cherry,false);
    }
    T->Floor=Piece(T->Deck,{0,0,-3},{300,150,6},Cherry,false);
    T->Floor->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    T->Floor->SetCanEverAffectNavigation(false);
    for(double X:{-140.,140.})for(double Y:{-68.,68.}){
        Piece(T->Deck,{X,Y,103},{5,5,206},Brass,false);
        Piece(T->Deck,{X,Y,8},{12,12,16},Brass,false,true);
    }
    for(double Side:{-1.,1.})Piece(T->Deck,{140*Side,0,52},{4,138,6},Cherry,false);
    Piece(T->Deck,{0,0,208},{298,148,4},{134,91,56},false);
    for(int I=0;I<2;++I){
        const double X=I?119.:-119.;
        Piece(T->Deck,{X,67,63},{2,2,80},Cherry,false);
        Piece(T->Deck,{X,66,100},{10,2,2},{178,50,28},false);
        T->LoadNeedles[I]=Piece(T->Deck,{X,64,25},{9,3,4},Brass,false);
    }
    Piece(T->Deck,{0,68,29},{174,3,4},Cherry,false);
    T->ChargeNeedle=Piece(T->Deck,{0,64,29},{4,4,10},Brass,false);
    Piece(T->Deck,{0,0,.4},{65,36,.6},Brass,false);
    T->Blind=Piece(T->Deck,{0,68,146},{275,2,120},{68,98,81},false);
    // Inside the existing swept volume. Keep the forward sightline open.
    T->DeckCloth=Piece(T->Deck,{-144,0,141},{2,124,108},{221,198,156},false);
    T->Tiller=Piece(T->Deck,{-133,0,74},{32,5,6},Brass,false);
    T->Beacon=NewObject<UPointLightComponent>(this,NAME_None,RF_Transient);
    AddInstanceComponent(T->Beacon);
    T->Beacon->SetMobility(EComponentMobility::Movable);T->Beacon->SetupAttachment(T->Deck);T->Beacon->SetRelativeLocation({0,0,182});
    T->Beacon->SetLightColor(FLinearColor(1.f,.52f,.16f));T->Beacon->SetIntensity(170.f);
    T->Beacon->SetAttenuationRadius(280.f);T->Beacon->SetCastShadows(false);
    T->Beacon->SetVisibility(false);T->Beacon->RegisterComponent();T->Deck->SetVisibility(false,true);
    T->Berth=Anchor(GetRootComponent(),{8,28,109});
    Piece(T->Berth,{0,0,0},{40,12,4},Cherry,false);
    for(double Side:{-15.,15.})Piece(T->Berth,{Side,0,3},{5,10,5},Brass,false);
    Piece(T->Berth,{0,0,13},{1,1,24},Cherry,false);
    T->Sail=Piece(T->Berth,{0,0,16},{1,16,10},{218,198,157},false);
    T->Rudder=Piece(T->Berth,{-18,0,7},{7,1,10},Cherry,false);
    T->Berth->SetVisibility(false,true);
    T->Shaft=Anchor(GetRootComponent(),FVector::ZeroVector);
    Piece(T->Shaft,{0,0,-18},{3,3,115},Cherry,false,true);
    Piece(T->Shaft,{2,0,48},{3,3,19},Cherry,false,true)->SetRelativeRotation(FRotator(12,0,0));
    for(int Z=30;Z<=38;Z+=2)Piece(T->Shaft,{0,0,Z},{4,4,1},Brass,false,true);
    T->Accent=Piece(T->Shaft,{4,0,59},{5,5,6},{255,191,86},false,true);
    T->MapCues();
    auto Light=[this](){
        auto* L=NewObject<UPointLightComponent>(this,NAME_None,RF_Transient);
        AddInstanceComponent(L);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(GetRootComponent());
        L->SetLightColor(FLinearColor(1.f,.49f,.14f));L->SetAttenuationRadius(320);
        L->SetCastShadows(false);L->SetVisibility(false);L->RegisterComponent();return L;
    };
    T->Glow=Light();T->Hearth=Light();
    for(auto* Source:{T->Glow,T->Hearth}){
        Piece(Source,{0,0,0},{3,3,5},{255,207,111},false,true);
        for(int I=0;I<3;++I)
            Piece(Source,FVector(I-1,1-I,I*3-3),{1,1,1},{255,236,151},false,true);
        Source->SetVisibility(false,true);
    }
    T->Hearth->SetWorldLocation(T->Socket);
    for(int I=0;I<18;++I){
        auto* Petal=Piece(GetRootComponent(),{0,0,5},{5,2,.35},{238,168,149},false,true);
        Petal->SetVisibility(false);T->Petals.Add(Petal);
    }
    // Miniature optical instrument over the workshop, with no collision.
    for(int I=0;I<15;++I){
        auto* Ray=Piece(GetRootComponent(),{0,0,0},{1,3,12},FColor(68+I*5,206,151+I*6),false,true);
        Ray->SetCastShadow(false);Ray->SetVisibility(false);T->Curtain.Add(Ray);
    }
    TrialLight=T;return true;
}
FString AQuartermasterPracticeBank::LightPage() const
{
    if(!TrialLight||!TrialLight->Model.sketch)return TEXT("An empty leaf. Inspect and sketch the broken fitting.");
    const auto& M=TrialLight->Model;
    const auto Page=M.book.page(M.air.draft,M.stock.core.joules);
    FString Text=UTF8_TO_TCHAR(Page.c_str());
    if(Aether::leaves[TrialLight->LeafIndex].actions.data()==Aether::inkSteps){
        const auto Sheet=M.site.press.page(M.site);
        return Text+FString(TEXT("\nFace the brass cup. Repeat Guide ink or choose individual strokes.\n"))+
            UTF8_TO_TCHAR(Sheet.c_str());
    }
    if(Aether::leaves[TrialLight->LeafIndex].actions.data()==Aether::liftSteps){
        const auto Sheet=M.yard.shop.report();
        Text+=TEXT("\nLift shop · detached stock and supplied cradle. Two strokes per form. Align both brass needles before testing.");
        if(M.yard.shop.active())Text+=FString(TEXT("\n"))+UTF8_TO_TCHAR(Sheet.c_str());
        if(M.yard.shop.proved)Text+=TEXT("\nChoose Slipway. Cycle to sling log or rig hull after refitting.");
        return Text;
    }
    if(M.yard.step!=Aether::Slipway::Empty||Aether::leaves[TrialLight->LeafIndex].actions.data()==Aether::yardSteps){
        const auto Sheet=M.yard.report(M.stock);
        Text+=FString(TEXT("\nSlipway · one surveyed practice trunk. Light walls 20 mm, stout 30 mm.\n"))+UTF8_TO_TCHAR(Sheet.c_str());
        Text+=TEXT("\nStow. Face the bench scale for cuts. Take the helm from the brass plate. Return empty on rollers.");
    }
    if(M.deck.built)Text+=FString(TEXT("\n"))+UTF8_TO_TCHAR(M.deck.status(M.lift.source).c_str());
    return Text;
}
FString AQuartermasterPracticeBank::LightSetting(int32 Field)const
{
    if(!TrialLight)return {};
    const auto& M=TrialLight->Model;
    if(Field==9){
        const auto Record=Aether::liftCard(M.yard,M.stock,TrialLight->PartIndex,
            M.awake&&M.sketch&&Walker.IsValid()&&HasAuthority()&&GetNetMode()==NM_Standalone);
        return UTF8_TO_TCHAR(Record.c_str());
    }
    if(Field==8)return UTF8_TO_TCHAR(Aether::leaves[TrialLight->LeafIndex].name);
    if(Field!=5&&!M.sketch)return TEXT("Sketch first");
    if(Field==0)return FString::Printf(TEXT("%d W"),M.book.light.watts);
    if(Field==1)return FString::Printf(TEXT("%d s"),M.book.light.seconds);
    if(Field==2)return FString::Printf(TEXT("%d m"),M.air.draft.radius);
    if(Field==3)return FString::Printf(TEXT("%d s"),M.air.draft.duration);
    if(Field==4)return M.air.draft.spin==1?TEXT("Clockwise"):TEXT("Counterclockwise");
    return UTF8_TO_TCHAR(M.profile.c_str());
}
FString AQuartermasterPracticeBank::EditLight(int32 Field,int32 Delta)
{
    if(!TrialLight||!Walker.IsValid()||!HasAuthority()||GetNetMode()!=NM_Standalone||!TrialLight->Site.IsValid()||
        TrialLight->Site->WorldId!=TrialLight->WorldKey)return TEXT("Return to your bank.");
    auto& M=TrialLight->Model;
    if(Field==8&&(M.deck.busy()||M.deck.charging))return TEXT("Land and leave the deck before changing exercises.");
    const int D=Delta>0?1:-1;
    if(Field==9){
        const int32 Count=int32(Aether::liftParts.size());
        TrialLight->PartIndex=(TrialLight->PartIndex+D+Count)%Count;
        return LightSetting(9);
    }
    const auto& P=M.air.draft;
    const auto& L=M.book.light;
    std::string Command;
    if(Field==8){
        constexpr int32 Count=int32(UE_ARRAY_COUNT(Aether::leaves));
        TrialLight->LeafIndex=(TrialLight->LeafIndex+D+Count)%Count;
        TrialLight->Choice=0;TrialLight->Wait=true;
        return LightSetting(8);
    }
    if(Field==5&&DeckContact(*TrialLight,*Walker.Get()))return TEXT("Step off the deck before changing rules.");
    if(Field==5){
        const auto& Profiles=Aether::RuleSet::names;
        const int At=int(std::find(Profiles.begin(),Profiles.end(),M.profile)-Profiles.begin());
        Command=Profiles[(At+D+6)%6];
    }else if(!M.sketch||!M.awake)return TEXT("Awaken and sketch the fitting first.");
    else if(Field==6)Command="pin";
    else if(Field==7)Command="favorite";
    else if(Field<2)Command="inscribe "+L.name+" "+std::to_string(L.watts+(Field==0?D:0))+" "+std::to_string(L.seconds+(Field==1?5*D:0));
    else Command="edit "+P.name+" "+std::to_string(P.radius+(Field==2?D:0))+" "+
        std::to_string(P.duration+(Field==3?D:0))+" "+std::to_string(Field==4?-P.spin:P.spin);
    auto R=M.submit(M.log.size()+1,Command);
    return R.ok?LightPage():FString(UTF8_TO_TCHAR(R.reason.c_str()));
}
bool AQuartermasterPracticeBank::PracticeAir(const FVector& At,const FVector2D& Wind,double Exposure,FVector& Out) const
{
    if(!TrialLight||!TrialLight->Site.IsValid()||!TrialLight->Model.air.left)return false;
    const auto& T=*TrialLight;
    const double Fraction=GetWorld()->GetTimeSeconds()-T.Last;
    const FVector Local=(At-GetActorLocation())*.01;
    const auto Air=T.Model.air.sample({1,1,GetWorld()->GetTimeSeconds(),{Wind.X,Wind.Y,0},Exposure,0,0,0,1},
        {Local.X,Local.Y,Local.Z},true,Fraction);
    if(!Air.Valid)return false;
    Out=FVector(Air.Wind.x,Air.Wind.y,Air.Wind.z);return true;
}
void AQuartermasterPracticeBank::TickLight()
{
    auto& T=*TrialLight;auto& M=T.Model;
    auto* C=Walker.Get();auto* PC=C?Cast<AHorizonController>(C->GetController()):nullptr;
    if(!T.Site.IsValid()||!T.Site->Ready||T.Site->Digest!=T.Recipe||T.Site->WorldId!=T.WorldKey||!PC||!PC->IsLocalController()||PC->GetPawn()!=C){Destroy();return;}
    auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD());
    const double Now=GetWorld()->GetTimeSeconds();
    const int32 Seconds=FMath::FloorToInt(Now-T.Last);
    const bool HadControl=M.deck.busy();
    const bool WasFlying=M.deck.aloft;
    const bool Charging=M.deck.charging!=0;
    const auto PriorLoad=M.deck.leftN;
    const auto* Wing=C->FindComponentByClass<UKestrelPractice>();
    const auto* Camera=C->FindComponentByClass<UFieldCamera>();
    const bool Controlling=HUD&&!HUD->IsFieldMenuOpen()&&!HUD->GuideOpen&&!HUD->IsGestureWheelOpen()&&
        !HUD->DeviceActive()&&!HUD->ConstructionActive()&&PC->GetViewTarget()==C&&!PC->IsPaused()&&
        !PC->IsMoveInputIgnored()&&!PC->GrappleInHand()&&C->HasAuthority()&&C->InputEnabled()&&
        (!Camera||!Camera->OwnsOptics())&&(!Wing||!Wing->Armed())&&GetNetMode()==NM_Standalone;
    // Service reach follows the deployed coil, including away from the bench.
    const auto AtCoil=[&](){
        const FVector Coil=T.Deck->GetComponentLocation();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DeckCharge),false,C);
        return Controlling&&T.Deck->IsVisible()&&C->GetCharacterMovement()->IsMovingOnGround()&&
            FVector::Dist(C->GetActorLocation(),Coil)<=280.&&
            !GetWorld()->LineTraceTestByChannel(C->GetPawnViewLocation(),Coil+FVector(0,0,80),ECC_Visibility,Q);
    };
    if(M.deck.charging&&!AtCoil())M.submit(M.log.size()+1,"isolate rig");
    if(M.deck.busy()&&!Controlling)M.submit(M.log.size()+1,"lost footing");
    if(Seconds>0&&M.awake){
        const auto& D=M.deck;
        if(D.busy()&&(!DeckContact(T,*C)||(D.remaining&&
           !DeckRoom(*this,T,*C,D.x,D.y,D.x+D.dx,D.y+D.dy,true))))
            M.submit(M.log.size()+1,"lost footing");
        if(D.aloft&&!D.sailing&&!D.remaining&&!DeckRoom(*this,T,*C,D.x,D.y,D.x,D.y,true))
            M.submit(M.log.size()+1,"lost footing");
        if(D.sailing){
            const auto Sky=T.Site->SampleEnvironment(T.Deck->GetComponentLocation());
            const auto Flow=GetActorTransform().InverseTransformVectorNoScale(FVector(Sky.Wind.X,Sky.Wind.Y,0));
            bool Safe=Seconds==1&&Sky.bValid&&FMath::Abs(Flow.X)<=12.&&FMath::Abs(Flow.Y)<=12.;
            if(Safe){
                const auto Observation="breeze "+std::to_string(FMath::RoundToInt(Flow.X*100.))+" "+
                    std::to_string(FMath::RoundToInt(Flow.Y*100.));
                Safe=M.submit(M.log.size()+1,Observation).ok;
                auto Preview=D;
                int Supply=M.lift.source;
                Preview.tick(1,Supply,M.air);
                Safe=Safe&&FMath::Square(Preview.x-D.x)+FMath::Square(Preview.y-D.y)<=1.&&
                    DeckRoom(*this,T,*C,D.x,D.y,Preview.x,Preview.y,true);
            }
            if(!Safe)M.submit(M.log.size()+1,"lost footing");
        }
        const bool Timed=D.aloft||D.light||D.shade||D.charging||M.mote||M.lamp||M.air.left||
            M.site.press.glowing()||M.elapsed<M.site.press.ready||
            M.site.aurora||M.site.iceG||(M.site.written&&!M.site.inkG&&M.site.inkJ);
        if(Timed&&!M.submit(M.log.size()+1,"advance "+std::to_string(Seconds)).ok){
            if(D.busy())M.submit(M.log.size()+1,"lost footing");
            if(HUD)HUD->Notify(TEXT("Practice journal full. Land and exit the bank."));
        }
        T.Last+=Seconds;
    }
    FollowDeck(*this,T,*C,Now);
    const auto YardStage=M.yard.step;
    const auto& Press=M.site.press;
    const bool InkOpen=M.awake&&Aether::leaves[T.LeafIndex].actions.data()==Aether::inkSteps;
    if(T.InkTable->IsVisible()!=InkOpen)T.InkTable->SetVisibility(InkOpen,true);
    if(InkOpen){
        T.InkArm->SetRelativeRotation(FRotator(0.,Press.turnJ*11.25,0.));
        for(int I=0;I<2;++I){
            const auto& Page=Press.leaves[I];
            T.InkScript[I]->SetVisibility(Page.lot!=0);
            T.InkTime[I]->SetVisibility(Press.open&&Page.left>0);
            T.InkTime[I]->SetRelativeScale3D(FVector(.008*FMath::Max(1,Page.left),.015,.005));
        }
    }
    const bool ShopOpen=Aether::leaves[T.LeafIndex].actions.data()==Aether::liftSteps;
    const bool ShowCuts=M.awake&&(ShopOpen||Aether::leaves[T.LeafIndex].actions.data()==Aether::yardSteps);
    if(T.CutList->IsVisible()!=ShowCuts)T.CutList->SetVisibility(ShowCuts,true);
    if(ShowCuts){
        for(int I=0;I<2;++I){
            const auto& Shop=M.yard.shop;
            const bool Show=ShopOpen&&Shop.active()&&!M.deck.built;
            T.Bobbin[I]->SetVisibility(Show);
            const double Scale=I<Shop.job.Done?.09:.10;
            T.Bobbin[I]->SetRelativeScale3D(FVector(Scale,Scale,.20));
            const bool Wound=Show&&I<Shop.pairs;
            if(T.Windings[I]->IsVisible()!=Wound)T.Windings[I]->SetVisibility(Wound,true);
            T.Polarity[I]->SetRelativeRotation(FRotator(0.,I&&Shop.reversed?90.:0.,0.));
        }
        T.YardStock->SetVisibility(!ShopOpen&&YardStage!=Aether::Slipway::Mounted);
        T.YardBlade->SetVisibility(!ShopOpen&&YardStage>=Aether::Slipway::Carved&&YardStage<Aether::Slipway::Mounted);
        T.YardStock->SetRelativeLocation(FVector(0,0,YardStage==Aether::Slipway::Sling?12.:8.));
        T.YardStock->SetRelativeScale3D(YardStage<Aether::Slipway::Sawn?FVector(.46,.15,.14):
            YardStage==Aether::Slipway::Sawn?FVector(.46,.10,.06):FVector(.46,.075,.03));
    }
    if(!M.awake){
        T.Berth->SetVisibility(false,true);T.Last=Now;T.Wait=true;T.Glow->SetVisibility(false,true);T.Hearth->SetVisibility(false,true);
        T.Shaft->SetVisibility(false,true);T.Twig->SetVisibility(false);T.Smooth->SetVisibility(false);T.Crystal->SetVisibility(false);
        for(auto* Petal:T.Petals)Petal->SetVisibility(false);
        for(auto* Ray:T.Curtain)Ray->SetVisibility(false);
        return;
    }
    const bool AtHelm=M.deck.busy()&&DeckContact(T,*C);
    const auto* Page=Aether::leaves[T.LeafIndex].actions.data();
    const bool Alongside=M.awake&&M.deck.built&&T.Deck->IsVisible()&&
        (Page==Aether::yardSteps||Page==Aether::flight)&&
        FVector::Dist(C->GetActorLocation(),T.Deck->GetComponentLocation())<=330.;
    const bool Available=Controlling&&(Ready()||AtHelm||Alongside)&&C->GetCharacterMovement()->IsMovingOnGround();
    if(Available&&!T.Wait){
        if(HadControl&&!M.deck.busy())HUD->Notify(TEXT("Helm released. Check footing, balance and overhead clearance."));
        else if(WasFlying&&!M.deck.aloft)HUD->Notify(TEXT("Automatic landing. Let the deck settle before stepping off."));
        else if(Charging&&!M.deck.charging)HUD->Notify(FString::Printf(TEXT("Charger stopped · rig %d J · core %d J"),M.lift.source,M.stock.core.joules));
        else if(M.deck.busy()&&PriorLoad!=M.deck.leftN)HUD->Notify(FString::Printf(
            TEXT("Lift stations · %.0f N / %.0f N · limit 1350 N each"),M.deck.leftN,M.deck.rightN));
    }
    if(!Available){
        T.Wait=true;
        if(M.equipped)M.submit(M.log.size()+1,"stow");
    }
    FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
    auto* Body=C->GetMesh();
    const FVector Grip=Body&&Body->DoesSocketExist(TEXT("hand_r"))?Body->GetSocketLocation(TEXT("hand_r")):
        C->GetActorLocation()+C->GetActorRightVector()*30.+C->GetActorForwardVector()*30.;
    T.Shaft->SetWorldLocationAndRotation(Grip,C->GetActorRotation());
    const FVector Tip=T.Shaft->GetComponentTransform().TransformPosition({4,0,62});
    FCollisionQueryParams Query(SCENE_QUERY_STAT(AetherTip),false,C);
    const auto Clear=[&](FVector From,FVector To){return !GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,Query);};
    const bool Facing=FVector::DotProduct(View.Vector(),(T.Socket-Eye).GetSafeNormal())>.985;
    const Aether::Focus Sight{Clear(Grip,Tip)&&Clear(Tip,T.Socket),FVector::Dist(Tip,T.Socket)<480.,Facing};
    const auto Steps=Aether::leaves[T.LeafIndex].actions;
    if(Available){
        const bool Next=PC->WasInputKeyJustPressed(T.Next),Confirm=PC->WasInputKeyJustPressed(T.Confirm);
        const bool Cancel=PC->WasInputKeyJustPressed(T.Cancel);
        if(T.Wait){
            T.Wait=PC->IsInputKeyDown(T.Next)||PC->IsInputKeyDown(T.Confirm)||PC->IsInputKeyDown(T.Cancel);
            if(!T.Wait)HUD->Notify(FString::Printf(TEXT("First Light   %s next   %s confirm   %s cancel\n%s"),
                *T.Next.ToString(),*T.Confirm.ToString(),*T.Cancel.ToString(),UTF8_TO_TCHAR(Steps[T.Choice])));
        }else if(Next||Confirm||Cancel){
            FString Message;
            if(Next)T.Choice=(T.Choice+1)%int32(Steps.size());
            else{
                std::string Action=Cancel?(M.deck.aloft?"land ship":M.deck.busy()?"leave deck":"cancel"):Steps[T.Choice];
                auto Target=Sight;
                if(Action=="recover"||Action=="inspect"||Action=="sketch"||Action=="gather 101"||Action=="gather 102"){
                    const auto* Item=Action=="gather 101"?T.Twig:Action=="gather 102"?T.Smooth:T.Crystal;
                    const FVector Object=Item->GetComponentLocation();
                    Target.near=FVector::Dist(C->GetActorLocation(),Object)<=340.;
                    Target.clear=Clear(C->GetPawnViewLocation(),Object)&&
                        FVector::DotProduct(View.Vector(),(Object-Eye).GetSafeNormal())>.96;
                }
                if(ShopOpen||Steps.data()==Aether::flight||Steps.data()==Aether::yardSteps||M.deck.busy()){
                    const auto& D=M.deck;
                    const bool Aboard=DeckContact(T,*C);
                    const bool Settled=DeckAligned(T)&&T.Deck->GetRelativeLocation().Equals(
                        DeckDatum(D.x,D.y,D.extent>2.)+FVector(0,0,double(D.heightCm)),.5);
                    Target={};
                    if(Aether::Slipway::action(Action)){
                        const bool Service=Action=="haul home"||Action=="pack hull"||Action=="reset catches";
                        const FVector Work=Service?T.Deck->GetComponentLocation()+FVector(0,0,60):T.CutList->GetComponentLocation()+FVector(0,0,8);
                        Target.near=FVector::Dist(C->GetActorLocation(),Work)<=330.;
                        Target.aimed=FVector::DotProduct(View.Vector(),(Work-Eye).GetSafeNormal())>.93;
                        Target.clear=Clear(Eye,Work)&&Clear(Grip,Work)&&!Aboard&&(!Service||(Settled&&T.Deck->IsVisible()));
                        if(Action=="rig hull")Target.clear=Target.clear&&DeckRoom(*this,T,*C,0,0,0,0,false,false,true);
                        if(Action=="haul home"){
                            const double Range=FMath::Sqrt(D.x*D.x+D.y*D.y);
                            const double Ratio=Range>1.?1.-1./Range:0.;
                            Target.clear=Target.clear&&DeckRoom(*this,T,*C,D.x,D.y,D.x*Ratio,D.y*Ratio,false);
                        }
                    }
                    if(Action=="rig deck")Target.clear=DeckRoom(*this,T,*C,0,0,0,0,false);
                    if(Action=="strike deck")Target.clear=!Aboard&&(Settled||!T.Deck->IsVisible());
                    if(Action=="charge rig")Target.clear=AtCoil();
                    if(Action=="sun blind"||Action=="deck light"||Action=="open blind"){
                        Target.near=Aboard||(T.Deck->IsVisible()&&FVector::Dist(C->GetActorLocation(),T.Deck->GetComponentLocation())<=280.);
                        Target.clear=Aboard||Clear(Eye,T.Deck->GetComponentLocation()+FVector(0,0,80));
                    }
                    if(Action=="take helm"){
                        const auto Local=T.Deck->GetComponentTransform().InverseTransformPosition(C->GetActorLocation());
                        Target.near=Aboard&&Settled&&FMath::Abs(Local.X)<=35.&&FMath::Abs(Local.Y)<=20.;
                        Action="board deck "+std::to_string(FMath::RoundToInt(C->GetCharacterMovement()->Mass));
                    }
                    if(Action=="launch ship"||Action.starts_with("fly ")){
                        const int DX=int(Action=="fly fore")-int(Action=="fly aft");
                        const int DY=int(Action=="fly right")-int(Action=="fly left");
                        Target.clear=Aboard&&Settled&&DeckRoom(*this,T,*C,D.x,D.y,D.x+DX,D.y+DY,true);
                    }
                    if(Action=="snub rope"){
                        auto Preview=D;
                        int Supply=M.lift.source;
                        Target.clear=Aboard&&Preview.command(Action,M.site,Supply)&&
                            DeckRoom(*this,T,*C,D.x,D.y,Preview.x,Preview.y,true);
                    }
                    if(Action=="spread sail")Target.clear=Aboard&&Settled;
                    if(Aether::AirDeck::control(Action)){
                        Target.near=Aboard;
                        const bool Tilt=Aether::AirDeck::tilt(Action)&&Action!="trim level";
                        Target.clear=(!Tilt&&Action!="climb")||DeckRoom(*this,T,*C,D.x,D.y,D.x,D.y,true,Tilt);
                    }
                    if(Action=="leave deck")Target.clear=Settled;
                }
                if(InkOpen&&Aether::InkPress::action(Action)){
                    const FVector Cup=T.InkTable->GetComponentLocation()+FVector(0,0,10);
                    Target.near=FVector::Dist(C->GetActorLocation(),Cup)<=330.;
                    Target.clear=!M.deck.busy()&&Clear(Eye,Cup)&&(M.equipped?
                        Clear(Grip,Tip)&&Clear(Tip,Cup):Clear(Grip,Cup));
                    Target.aimed=FVector::DotProduct(View.Vector(),(Cup-Eye).GetSafeNormal())>.93;
                }
                auto R=M.submit(M.log.size()+1,Action,Target);
                Message=UTF8_TO_TCHAR(R.reason.c_str());
                if(Action=="rig hull"&&R.ok)Message=TEXT("Hull fitted 4.2 m to the right. Stand on the brass plate.");
                if(Action=="rig deck")Message=R.ok?TEXT("Walk to the deck on the right. Stand on the brass plate before taking the helm."):
                    TEXT("Stow the staff and check for flat, dry clearance on the right.");
                if(Action.starts_with("board deck ")&&!R.ok)
                    Message=M.yard.check?TEXT("Step off and reset both catches for 5 J before boarding."):
                        TEXT("Stand on the central floor and check the load.");
                if(Aether::Slipway::action(Action)&&!R.ok&&(!Target.near||!Target.clear||!Target.aimed))
                    Message=M.deck.built?TEXT("Step onto dry ground. Face the hull and clear both ends."):
                        TEXT("Face the scale on the workbench. The launch needs clear, level ground to the right.");
                if(Action=="leave deck"&&R.ok)Message=TEXT("Helm released. Walk onto dry ground before saving.");
                if(!Cancel&&R.ok){
                    T.Choice=(T.Choice+1)%int32(Steps.size());
                    // Never advance directly from commissioning to dismantling.
                    if(InkOpen&&Aether::InkPress::action(Action)){
                        const auto Suggest=[&](std::string_view Command){
                            const auto Item=std::find(Steps.begin(),Steps.end(),Command);
                            if(Item!=Steps.end())T.Choice=int32(Item-Steps.begin());
                        };
                        if(Action=="guide ink"&&Press.active())Suggest("guide ink");
                        if(Action=="ink1 long")Suggest("guide ink");
                        if(Action.starts_with("grind ")){
                            if(Press.job.Done)Suggest("blend ink");
                            else Suggest(Press.job.ProgressJ==12?"grind slow":Action.c_str());
                        }
                        if(Action=="charge ink")Suggest(Press.next(M.site));
                        if(Action=="print ink")Suggest("open folio");
                        Message=Press.active()?TEXT("Lot clamped. Wait one second after each powered step."):
                            TEXT("Check both leaves in the Grimoire.");
                    }
                    if(Action=="prove coils")T.Choice=0;
                    if(Action=="carve light")++T.Choice;
                    if(Action=="leave deck"&&Steps.data()==Aether::yardSteps&&!M.deck.x&&!M.deck.y)
                        T.Choice+=M.yard.check?1:2;
                    if(Action=="haul home"&&(M.deck.x||M.deck.y))--T.Choice;
                    else if(Action=="haul home"&&!M.yard.check)++T.Choice;
                }
            }
            if(InkOpen){
                HUD->Notify(FString::Printf(TEXT("%s   > %s\nGrind %d / 16 J · cup %d J · core %d J · leaves %d and %d s"),
                    *Message,UTF8_TO_TCHAR(Steps[T.Choice]),Press.job.Done?16:int(Press.job.ProgressJ),
                    M.site.inkJ,M.stock.core.joules,Press.leaves[0].left,Press.leaves[1].left));
            }else if(ShopOpen){
                const auto& Shop=M.yard.shop;
                if(Message.StartsWith(TEXT("Yard |"))||Message.StartsWith(TEXT("Lift shop |")))
                    Message=Shop.reversed?TEXT("Opposed fields. Swap leads at the right coil."):
                        Shop.proved?TEXT("Both coils tested. Choose Slipway and skip survey log."):
                        Shop.job.Active?TEXT("Half cut. Finish the stroke before releasing."):
                        TEXT("Read the lift sheet in your Grimoire.");
                HUD->Notify(FString::Printf(TEXT("%s   > %s\n%d / 2 forms · %d windings · core %d J"),
                    *Message,UTF8_TO_TCHAR(Steps[T.Choice]),Shop.job.Done,Shop.pairs,M.stock.core.joules));
            }else if(Steps.data()==Aether::yardSteps){
                // The detailed mass statement stays on the Grimoire leaf.
                const auto& D=M.deck;
                const auto Stage=M.yard.step;
                if(Confirm&&!Cancel&&!Next&&Message.StartsWith(TEXT("Yard |")))
                    Message=Stage==Aether::Slipway::Sawn?TEXT("Light for a passenger, stout for thicker walls."):
                        Stage==Aether::Slipway::Sling?TEXT("Gantry locked. Land at the saw or return the log."):
                        Stage==Aether::Slipway::Carved?TEXT("The side blank is reserved for your rudder."):
                        Stage==Aether::Slipway::Ready?TEXT("Hull, rudder and rig on the rack."):
                        Stage==Aether::Slipway::Mounted?(D.x||D.y?TEXT("Rollers advanced. Keep hauling."):TEXT("At the rack. Check catches before packing.")):TEXT("See the cut list in your Grimoire.");
                HUD->Notify(FString::Printf(TEXT("%s   > %s\n%.1f kg   ·   %.0f / %.0f N   ·   %d J   ·   %d cm"),
                    *Message,UTF8_TO_TCHAR(Steps[T.Choice]),Stage>=Aether::Slipway::Ready?M.yard.kilograms(M.stock):0.,
                    D.leftN,D.rightN,M.lift.source,D.heightCm));
            }else{
                const auto State=M.status();
                HUD->Notify(FString::Printf(TEXT("%s   > %s\n%s"),*Message,UTF8_TO_TCHAR(Steps[T.Choice]),UTF8_TO_TCHAR(State.c_str())));
            }
        }
    }
    const bool ShowBerth=!M.deck.built&&(M.site.canvas||M.site.suspendedJ||M.site.helm!=0);
    if(ShowBerth!=T.Berth->IsVisible())T.Berth->SetVisibility(ShowBerth,true);
    T.Sail->SetVisibility(ShowBerth&&M.site.canvas);
    T.Berth->SetRelativeLocationAndRotation(FVector(8+10*M.site.surge,28,M.site.suspendedJ?110:109),
        FRotator(0,FMath::RadiansToDegrees(M.site.yaw),0));
    T.Rudder->SetRelativeRotation(FRotator(0,FMath::RadiansToDegrees(M.site.helm),0));
    T.Crystal->SetVisibility(M.stock.parent(41)==Aether::Custody::Workshop);
    T.Smooth->SetVisibility(M.stock.parent(102)==Aether::Custody::Bank);
    T.Twig->SetVisibility(M.stock.parent(101)==Aether::Custody::Bank);
    T.Shaft->SetVisibility(Available&&M.equipped,true);
    T.Glow->SetVisibility(Available&&M.mote!=0,true);
    T.Hearth->SetVisibility(M.bound&&M.lamp>0,true);
    const auto* Pref=PC->GetLocalPlayer()?PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>():nullptr;
    const bool Still=Pref&&Pref->Options.ReducedMotion;
    T.Hearth->SetIntensity(Still?850.f:850.f+24.f*FMath::Sin(Now*2.));
    for(int I=0;I<T.Petals.Num();++I){
        auto* Petal=T.Petals[I];
        if(!M.air.left||Still){Petal->SetVisibility(false);continue;}
        const double Age=M.air.life-M.air.left+Now-T.Last;
        const double Angle=I*2.39996-Age*.45*M.air.pulse.spin;
        const double Radius=M.air.anchored?80.+I*7.:100.*M.air.pulse.front(Age);
        FVector P=GetActorLocation()+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0.);
        const auto Environment=T.Site->SampleEnvironment(P);
        P.Z=Environment.FloorZ+15.+(M.air.anchored?200.:40.)*FMath::Sin(UE_PI*Age/M.air.life);
        FVector Breeze;
        const bool Valid=Environment.bValid&&PracticeAir(P,Environment.Wind,1.,Breeze);
        Petal->SetVisibility(Valid);
        if(Valid)Petal->SetWorldLocationAndRotation(P+Breeze*8.,FRotator(15.,FMath::RadiansToDegrees(Angle),Age*85.));
    }
    for(int I=0;I<T.Curtain.Num();++I){
        auto* Ray=T.Curtain[I];
        Ray->SetVisibility(M.site.aurora>0);
        if(!M.site.aurora)continue;
        const double Phase=.47*I+(Still?0.:Now*.9);
        const double Fade=Still?1.:FMath::Clamp((M.site.aurora-(Now-T.Last))*.5,0.,1.);
        Ray->SetRelativeLocation(FVector(4.*FMath::Cos(Phase),4.*(I-7),147.+6.*FMath::Sin(Phase)));
        Ray->SetRelativeScale3D(FVector(.01,.03,(.12+.05*FMath::Cos(Phase))*Fade));
    }
    T.Cue(FName(M.site.aurora?TEXT("RitualTrace"):M.air.left?TEXT("WindImpulse"):!M.equipped?TEXT("Shutdown"):!M.stock.core.joules?TEXT("Depleted"):M.mote==2?TEXT("GuidedMote"):
        M.mote?TEXT("Release"):M.aiming?TEXT("TipReady"):M.bound?TEXT("SocketSettle"):
        M.selected?TEXT("WindingPulse"):TEXT("ChargeStart")));
    if(M.mote){
        const FVector Goal=M.mote==2?T.Socket:Tip+View.Vector()*45.;
        T.Glow->SetWorldLocation(Clear(Tip,Goal)?Goal:Tip);
        T.Glow->SetIntensity(480.f);
    }
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherScribeMill,"Unwritten.Aether.Alchemy.ScribeMill",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherScribeMill::RunTest(const FString&)
{
    auto Book=MakeUnique<Aether::Session>();
    const auto Do=[&](const char* Cmd){return Book->submit(Book->log.size()+1,Cmd).ok;};
    for(auto Cmd:{"awakening","bank","inspect","sketch","recover","gather 101","assemble","equip"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Do(Cmd)))return false;
    for(int Recipe:{1,5}){
        if(!Do(Aether::inkSteps[Recipe]))return false;
        for(int Step=0;Step<7;++Step){
            if(!Do(Aether::inkSteps[2]))return false;
            if(!Book->site.press.active())break;
            if(Book->elapsed<Book->site.press.ready&&(!TestFalse(TEXT("Wait for drive"),Do("guide ink"))||!Do("advance 1")))return false;
        }
    }
    if(!Do("open folio")||!Do("advance 8"))return false;
    auto Copy=MakeUnique<Aether::Session>();
    if(!Copy->restore(Book->save()))return false;
    TestTrue(TEXT("One spent page, eight seconds left on the other"),Copy->site.press.leaves[0].left==0&&
        Copy->site.press.leaves[1].left==8&&Copy->stock.core.joules==530);
    TestFalse(TEXT("No third lot"),Copy->submit(Copy->log.size()+1,"reserve ink").ok);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherLiftShop,"Unwritten.Aether.LiftShop",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherLiftShop::RunTest(const FString&)
{
    auto Shop=MakeUnique<Aether::Session>();
    const auto Do=[&](const char* Cmd){return Shop->submit(Shop->log.size()+1,Cmd).ok;};
    if(!Do("awakening")||!Do("prepared"))return false;
    for(auto Cmd:Aether::liftSteps){
        if(std::string_view(Cmd)=="retire kit")break;
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Do(Cmd)))return false;
    }
    TestTrue(TEXT("Two windings and one test"),Shop->yard.shop.proved&&Shop->stock.core.joules==590&&!Do("prove coils"));
    TestTrue(TEXT("Return original cloth"),Do("retire kit")&&Shop->stock.parent(825)==803);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherSlipway,"Unwritten.Aether.Slipway",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherSlipway::RunTest(const FString&)
{
    auto Work=MakeUnique<Aether::Session>();
    for(auto Cmd:{"awakening","bank","inspect","sketch","recover","gather 101","assemble",
                  "survey log","sling log","land log","saw billet","carve light","shape rudder","rig hull"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Work->submit(Work->log.size()+1,Cmd).ok))return false;
    auto Restored=MakeUnique<Aether::Session>();
    if(!TestTrue(TEXT("Reconstruct timber claims"),Restored->restore(Work->save())&&
        Restored->yard.claims==Work->yard.claims&&Restored->stock.graph==Work->stock.graph))return false;
    TestTrue(TEXT("Full fitted mass"),FMath::Abs(Restored->site.mass-107.676)<1.e-7);
    for(auto Cmd:{"board deck 80","launch ship","spread sail","nose down","advance 2","lost footing",
                  "reset catches","haul home","pack hull"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Restored->submit(Restored->log.size()+1,Cmd).ok))return false;
    TestTrue(TEXT("Single recovery"),Restored->stock.parent(813)==803&&
        !Restored->stock.parent(810)&&!Restored->submit(Restored->log.size()+1,"pack hull").ok);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherDeckModel,"Unwritten.Aether.DeckModel",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherDeckModel::RunTest(const FString&)
{
    Aether::Session S;
    for(auto Cmd:{"awakening","prepared","rig deck","board deck 100","walk fore","launch ship","deck light"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),S.submit(S.log.size()+1,Cmd).ok))return false;
    TestFalse(TEXT("Occupied"),S.canBookmark());
    const auto Serial=S.log.size()+1;
    TestFalse(TEXT("Blocked"),S.submit(Serial,"fly fore",{false}).ok);
    TestTrue(TEXT("Clear"),S.submit(Serial,"fly fore").ok);
    TestTrue(TEXT("Retry"),S.submit(Serial,"fly fore").ok);
    for(auto Cmd:{"advance 2","fly right","advance 2","land ship","leave deck"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),S.submit(S.log.size()+1,Cmd).ok))return false;
    Aether::Session Reader;
    if(!TestTrue(TEXT("Restore"),Reader.restore(S.save())))return false;
    TestTrue(TEXT("Landing retained"),!Reader.deck.busy()&&Reader.deck.x==1&&Reader.deck.y==1);
    TestEqual(TEXT("Rig J"),Reader.lift.source,953);
    TestEqual(TEXT("Beacon seconds"),Reader.deck.light,26);
    Aether::Session Sailing;
    for(auto Cmd:{"awakening","prepared","rig deck","board deck 80","launch ship","spread sail",
                  "turn port","breeze 400 0","advance 10","land ship","leave deck"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Sailing.submit(Sailing.log.size()+1,Cmd).ok))return false;
    TestTrue(TEXT("Wind carries past the old pad"),Sailing.deck.x>5.&&Sailing.deck.y<0.);
    TestTrue(TEXT("Brake absorbs remaining work"),FMath::Abs(Sailing.deck.windJ-Sailing.deck.dissipated)<1.e-7);
    Aether::Session Steering;
    for(auto Cmd:{"awakening","prepared","rig deck","board deck 80","launch ship","spread sail",
                  "free yaw","turn port","breeze 400 0","climb","advance 5"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Steering.submit(Steering.log.size()+1,Cmd).ok))return false;
    TestTrue(TEXT("Yaw and lift"),Steering.deck.yaw<0.&&Steering.deck.heightCm==75&&Steering.lift.source==791);
    for(auto Cmd:{"approach","advance 7"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Steering.submit(Steering.log.size()+1,Cmd).ok))return false;
    TestTrue(TEXT("Final five centimetres"),Steering.deck.aloft&&Steering.deck.heightCm==5);
    TestTrue(TEXT("Passive touchdown"),Steering.submit(Steering.log.size()+1,"advance 1").ok&&!Steering.deck.aloft);
    Aether::Session Trim;
    for(auto Cmd:{"awakening","prepared","rig deck","board deck 80","launch ship","spread sail",
                  "nose down","bank right","advance 2"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Trim.submit(Trim.log.size()+1,Cmd).ok))return false;
    TestTrue(TEXT("Finite two-axis thrust"),Trim.deck.x>.6&&Trim.deck.y>.6&&Trim.lift.source==1261);
    TestTrue(TEXT("Contact release"),Trim.submit(Trim.log.size()+1,"lost footing").ok&&
        !Trim.deck.pitch&&!Trim.deck.roll&&!Trim.deck.busy());
    TestTrue(TEXT("Empty continuous landing"),Reader.restore(Sailing.save())&&!Reader.deck.busy()&&
        Reader.deck.x==Sailing.deck.x&&Reader.deck.y==Sailing.deck.y);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherPracticeModel,"Unwritten.Aether.PracticeModel",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherPracticeModel::RunTest(const FString&)
{
    Aether::Session Trial;
    TestFalse(TEXT("Natural rejects"),Trial.submit(1,"cast").ok);
    for(auto Cmd:{"awakening","prepared","equip","light","aim","cast","steer","bind","advance 20"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Trial.submit(Trial.log.size()+1,Cmd).ok))return false;
    Aether::Session Reader;
    TestTrue(TEXT("Journal"),Reader.restore(Trial.save()));
    TestEqual(TEXT("Lamp J"),Reader.lamp,200);
    TestEqual(TEXT("Core J"),Reader.stock.core.joules,300);
    TestFalse(TEXT("Foreign world"),Reader.readExtension(Trial.save(),31,2));
    TestTrue(TEXT("Old Waymark"),Reader.readExtension({},31,2));
    TestFalse(TEXT("No extension is Natural"),Reader.awake);
    for(auto Cmd:{"awakening","bank","inspect","sketch","recover","gather 101","assemble","equip","light","aim"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Reader.submit(Reader.log.size()+1,Cmd).ok))return false;
    const auto Next=Reader.log.size()+1;
    TestFalse(TEXT("Occlusion"),Reader.submit(Next,"cast",{false}).ok);
    TestTrue(TEXT("Release"),Reader.submit(Next,"cast").ok);
    TestTrue(TEXT("Retry"),Reader.submit(Next,"cast").ok);
    TestFalse(TEXT("Conflicting retry"),Reader.submit(Next,"cancel").ok);
    return true;
}
#endif
