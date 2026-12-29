#include "../Quartermaster/QuartermasterPracticeBank.h"
#if !UE_BUILD_SHIPPING
#include "FirstLight.h"
#include "../UI/WayfinderHUD.h"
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

struct FBankLight
{
    Aether::Session Model;
    USceneComponent* Shaft=nullptr;
    UPointLightComponent* Glow=nullptr;
    UPointLightComponent* Hearth=nullptr;
    FVector Socket;
    double Last=0;
    int32 Choice=0;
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
FString LightSlot(int32 Index){return FString::Printf(TEXT("AetherSolo_v1_%d"),Index);}
bool ReadLight(int32 Index,Aether::Session& Out)
{
    TArray<uint8> Bytes;
    return UGameplayStatics::LoadDataFromSlot(Bytes,LightSlot(Index),0)&&Bytes.Num()>0&&Bytes.Num()<=900000&&
        Out.restore(std::string(reinterpret_cast<const char*>(Bytes.GetData()),Bytes.Num()));
}
int32 LatestLight(Aether::Session& Out)
{
    Aether::Session Other;
    const bool First=ReadLight(0,Out);
    if(ReadLight(1,Other)&&(!First||Other.log.size()>Out.log.size())){Out=MoveTemp(Other);return 1;}
    return First?0:-1;
}
}
bool AQuartermasterPracticeBank::SaveLight() const
{
    if(!TrialLight||TrialLight->Model.mote||TrialLight->Model.aiming)return false;
    Aether::Session Prior;
    const int32 Latest=LatestLight(Prior);
    const auto Data=TrialLight->Model.save();
    if(Latest>=0&&Prior.log.size()>=TrialLight->Model.log.size())return Data==Prior.save();
    if(Latest<0&&(UGameplayStatics::DoesSaveGameExist(LightSlot(0),0)||UGameplayStatics::DoesSaveGameExist(LightSlot(1),0)))return false;
    const int32 Slot=Latest==0?1:0;
    TArray<uint8> Bytes;Bytes.Append(reinterpret_cast<const uint8*>(Data.data()),int32(Data.size()));
    return UGameplayStatics::SaveDataToSlot(Bytes,LightSlot(Slot),0)&&ReadLight(Slot,Prior)&&Prior.save()==Data;
}
bool AQuartermasterPracticeBank::StartLight(bool Resume)
{
    if(TrialLight||!Walker.IsValid()||GetNetMode()!=NM_Standalone||!HasAuthority()||!Cylinder||!Cube)return false;
    auto T=MakeShared<FBankLight>();
    if(Resume){
        if(LatestLight(T->Model)<0||T->Model.mote||T->Model.aiming)return false;
    }else{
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
    T->Shaft=Anchor(GetRootComponent(),FVector::ZeroVector);
    Piece(T->Shaft,{0,0,-18},{3,3,115},Cherry,false,true);
    Piece(T->Shaft,{2,0,48},{3,3,19},Cherry,false,true)->SetRelativeRotation(FRotator(12,0,0));
    for(int Z=30;Z<=38;Z+=2)Piece(T->Shaft,{0,0,Z},{4,4,1},Brass,false,true);
    Piece(T->Shaft,{4,0,59},{5,5,6},{255,191,86},false,true);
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
    TrialLight=T;return true;
}
void AQuartermasterPracticeBank::TickLight()
{
    auto& T=*TrialLight;auto& M=T.Model;
    auto* C=Walker.Get();auto* PC=C?Cast<AHorizonController>(C->GetController()):nullptr;
    if(!PC||!PC->IsLocalController()||PC->GetPawn()!=C){Destroy();return;}
    auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD());
    const double Now=GetWorld()->GetTimeSeconds();
    const int32 Seconds=FMath::FloorToInt(Now-T.Last);
    if(Seconds>0){
        if((M.mote||M.lamp)&&!M.submit(M.log.size()+1,"advance "+std::to_string(Seconds)).ok){Destroy();return;}
        T.Last+=Seconds;
    }
    const auto* Wing=C->FindComponentByClass<UKestrelPractice>();
    const auto* Camera=C->FindComponentByClass<UFieldCamera>();
    const bool Available=HUD&&Ready()&&!HUD->IsFieldMenuOpen()&&!HUD->GuideOpen&&
        (!Wing||!Wing->Armed())&&(!Camera||!Camera->OwnsOptics())&&C->GetCharacterMovement()->IsMovingOnGround();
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
    static const char* Steps[]={"inspect","sketch","recover","gather 101","assemble","equip","light","aim","cast","steer","bind","unbind","recharge","stow"};
    if(Available){
        const bool Next=PC->WasInputKeyJustPressed(T.Next),Confirm=PC->WasInputKeyJustPressed(T.Confirm);
        const bool Cancel=PC->WasInputKeyJustPressed(T.Cancel);
        if(T.Wait){
            T.Wait=PC->IsInputKeyDown(T.Next)||PC->IsInputKeyDown(T.Confirm)||PC->IsInputKeyDown(T.Cancel);
            if(!T.Wait)HUD->Notify(FString::Printf(TEXT("First Light   %s next   %s confirm   %s cancel\n%s"),
                *T.Next.ToString(),*T.Confirm.ToString(),*T.Cancel.ToString(),UTF8_TO_TCHAR(Steps[T.Choice])));
        }else if(Next||Confirm||Cancel){
            FString Message;
            if(Next)T.Choice=(T.Choice+1)%UE_ARRAY_COUNT(Steps);
            else{
                auto R=M.submit(M.log.size()+1,Cancel?"cancel":Steps[T.Choice],Sight);
                Message=UTF8_TO_TCHAR(R.reason.c_str());
                if(!Cancel&&R.ok)T.Choice=(T.Choice+1)%UE_ARRAY_COUNT(Steps);
            }
            const auto State=M.status();
            HUD->Notify(FString::Printf(TEXT("%s   > %s\n%s"),*Message,UTF8_TO_TCHAR(Steps[T.Choice]),UTF8_TO_TCHAR(State.c_str())));
        }
    }
    T.Shaft->SetVisibility(Available&&M.equipped,true);
    T.Glow->SetVisibility(Available&&M.mote!=0,true);
    T.Hearth->SetVisibility(M.bound&&M.lamp>0,true);
    T.Hearth->SetIntensity(850.f+24.f*FMath::Sin(Now*2.));
    if(M.mote){
        const FVector Goal=M.mote==2?T.Socket:Tip+View.Vector()*45.;
        T.Glow->SetWorldLocation(Clear(Tip,Goal)?Goal:Tip);
        T.Glow->SetIntensity(480.f);
    }
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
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
    TestEqual(TEXT("Core J"),Reader.core,300);
    return true;
}
#endif
