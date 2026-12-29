#include "../Quartermaster/QuartermasterPracticeBank.h"
#if !UE_BUILD_SHIPPING
#include "FirstLight.h"
#include "Leaves.h"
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
    int32 Choice=0,LeafIndex=0;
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
static FVector DeckDatum(double X,double Y){return {100.*X,220.+100.*Y,14.};}
static bool DeckRoom(AQuartermasterPracticeBank& Bank,FBankLight& T,ACharacter& Rider,
        double X,double Y,double ToX,double ToY,bool IgnoreRider,bool Tilt=false){
    const auto Transform=Bank.GetActorTransform();
    const auto A=Transform.TransformPosition(DeckDatum(X,Y));
    const auto B=Transform.TransformPosition(DeckDatum(ToX,ToY));
    FCollisionQueryParams Q(SCENE_QUERY_STAT(AetherDeckRoute),false,&Bank);
    if(IgnoreRider)Q.AddIgnoredActor(&Rider);
    // 170 cm encloses the rotating 300 x 150 cm cabin at any yaw.
    // Reserve the entire 100 cm climb and passive descent volume.
    for(double U:{-170.,0.,170.})for(double V:{-170.,0.,170.}){
        const auto At=B+Transform.TransformVectorNoScale({U,V,0});
        const auto Soil=T.Site->SampleEnvironment(At);
        if(!Soil.bValid||At.Z-Soil.FloorZ<7.||At.Z-Soil.FloorZ>30.||
           (Soil.Water.Valid&&Soil.Water.SurfaceZ>Soil.FloorZ))return false;
    }
    // At four degrees about both axes the upper rail may travel
    // another 21 cm horizontally. Cover that arc before arming tilt.
    const bool Banked=Tilt||T.Model.deck.pitch||T.Model.deck.roll;
    const auto Box=FCollisionShape::MakeBox(Banked?FVector(195,195,174):FVector(170,170,164));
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
        T.Deck->SetRelativeLocationAndRotation(DeckDatum(D.x,D.y),FRotator(0.,FMath::RadiansToDegrees(D.yaw),0.));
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
    const auto Target=DeckDatum(D.east(Now-T.Last),D.north(Now-T.Last))+FVector(0,0,double(D.heightCm));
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
        const auto Volume=FCollisionShape::MakeBox(Banked?FVector(195,195,128):FVector(170,170,110));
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
         (DeckAligned(T)&&T.Deck->GetRelativeLocation().Equals(DeckDatum(T.Model.deck.x,T.Model.deck.y),.1)));
}
bool AQuartermasterPracticeBank::SaveLight() const
{
    if(!TrialLight||!TrialLight->Model.canBookmark()||!TrialLight->Site.IsValid()||TrialLight->Site->WorldId!=TrialLight->WorldKey||TrialLight->Site->Digest!=TrialLight->Recipe)return false;
    const auto& D=TrialLight->Model.deck;
    if(D.built&&TrialLight->Model.awake&&(!TrialLight->Deck->IsVisible()||!DeckAligned(*TrialLight)||
       !TrialLight->Deck->GetRelativeLocation().Equals(DeckDatum(D.x,D.y),.1)||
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
    // One tenth scale captive model. Never a walkable or stock surface.
    T->Deck=Anchor(GetRootComponent(),DeckDatum(0,0));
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
    if(M.deck.built)Text+=FString(TEXT("\n"))+UTF8_TO_TCHAR(M.deck.status(M.lift.source).c_str());
    return Text;
}
FString AQuartermasterPracticeBank::LightSetting(int32 Field)const
{
    if(!TrialLight)return {};
    const auto& M=TrialLight->Model;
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
    if(M.deck.charging){
        const FVector Coil=T.Deck->GetComponentLocation();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DeckCharge),false,C);
        if(!T.Deck->IsVisible()||!HUD||HUD->IsFieldMenuOpen()||!Ready()||
           FVector::Dist(C->GetActorLocation(),Coil)>280.||
           GetWorld()->LineTraceTestByChannel(C->GetPawnViewLocation(),Coil+FVector(0,0,80),ECC_Visibility,Q))
            M.submit(M.log.size()+1,"isolate rig");
    }
    const auto* Wing=C->FindComponentByClass<UKestrelPractice>();
    const auto* Camera=C->FindComponentByClass<UFieldCamera>();
    if((M.deck.sailing||M.deck.vertical)&&(!HUD||HUD->IsFieldMenuOpen()||HUD->GuideOpen||HUD->IsGestureWheelOpen()||
       HUD->DeviceActive()||HUD->ConstructionActive()||PC->GetViewTarget()!=C||PC->IsPaused()||
       PC->IsMoveInputIgnored()||PC->GrappleInHand()||!C->InputEnabled()||
       (Camera&&Camera->OwnsOptics())||(Wing&&Wing->Armed())))
        M.submit(M.log.size()+1,"lost footing");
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
            M.site.aurora||M.site.iceG||(M.site.written&&!M.site.inkG&&M.site.inkJ);
        if(Timed&&!M.submit(M.log.size()+1,"advance "+std::to_string(Seconds)).ok){
            if(D.busy())M.submit(M.log.size()+1,"lost footing");
            if(HUD)HUD->Notify(TEXT("Practice journal full. Land and exit the bank."));
        }
        T.Last+=Seconds;
    }
    FollowDeck(*this,T,*C,Now);
    if(!M.awake){
        T.Berth->SetVisibility(false,true);T.Last=Now;T.Wait=true;T.Glow->SetVisibility(false,true);T.Hearth->SetVisibility(false,true);
        T.Shaft->SetVisibility(false,true);T.Twig->SetVisibility(false);T.Smooth->SetVisibility(false);T.Crystal->SetVisibility(false);
        for(auto* Petal:T.Petals)Petal->SetVisibility(false);
        for(auto* Ray:T.Curtain)Ray->SetVisibility(false);
        return;
    }
    const bool AtHelm=M.deck.busy()&&DeckContact(T,*C)&&!PC->IsPaused()&&!PC->IsMoveInputIgnored()&&
        PC->GetViewTarget()==C&&!PC->GrappleInHand()&&C->HasAuthority()&&C->InputEnabled();
    const bool Available=HUD&&(Ready()||AtHelm)&&!HUD->IsFieldMenuOpen()&&!HUD->GuideOpen&&!HUD->IsGestureWheelOpen()&&!HUD->DeviceActive()&&!HUD->ConstructionActive()&&
        (!Wing||!Wing->Armed())&&(!Camera||!Camera->OwnsOptics())&&C->GetCharacterMovement()->IsMovingOnGround();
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
                if(Steps.data()==Aether::flight||M.deck.busy()){
                    const auto& D=M.deck;
                    const bool Aboard=DeckContact(T,*C);
                    const bool Settled=DeckAligned(T)&&T.Deck->GetRelativeLocation().Equals(
                        DeckDatum(D.x,D.y)+FVector(0,0,double(D.heightCm)),.5);
                    Target={};
                    if(Action=="rig deck")Target.clear=DeckRoom(*this,T,*C,0,0,0,0,false);
                    if(Action=="strike deck")Target.clear=!Aboard&&(Settled||!T.Deck->IsVisible());
                    if(Action=="charge rig"||Action=="sun blind"||Action=="deck light"||Action=="open blind"){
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
                auto R=M.submit(M.log.size()+1,Action,Target);
                Message=UTF8_TO_TCHAR(R.reason.c_str());
                if(Action=="rig deck")Message=R.ok?TEXT("Walk to the deck on the right. Stand on the brass plate before taking the helm."):
                    TEXT("Stow the staff and check for flat, dry clearance on the right.");
                if(Action.starts_with("board deck ")&&!R.ok)Message=TEXT("Stand on the central floor and check the load.");
                if(Action=="leave deck"&&R.ok)Message=TEXT("Helm released. Walk onto dry ground before saving.");
                if(!Cancel&&R.ok)T.Choice=(T.Choice+1)%int32(Steps.size());
            }
            const auto State=M.status();
            HUD->Notify(FString::Printf(TEXT("%s   > %s\n%s"),*Message,UTF8_TO_TCHAR(Steps[T.Choice]),UTF8_TO_TCHAR(State.c_str())));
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
