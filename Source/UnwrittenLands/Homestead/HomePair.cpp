#include "Homestead.h"
#if WITH_EDITOR
#include "../Horizon.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Single-process PIE only. Use the client's own component/channel for all
// guest requests. Looking up the other world is confined to this test.
void UHomeBuilder::ExercisePair()
{
    auto* HostPC=CastChecked<AHorizonController>(GetOwner());
    if (GetWorld()->WorldType!=EWorldType::PIE || GetWorld()->GetNetMode()!=NM_ListenServer ||
        !HostPC->IsLocalController() || !FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
        !FPaths::ProjectSavedDir().Contains(TEXT("H01Trial")) || Step<0) return;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextStep || Now<1.) return;
    NextStep=Now+.25;
    auto Done=[&](bool Success,const TCHAR* Why)
    {
        const FString Verdict=Success ? TEXT("PASS") : TEXT("FAIL");
        UE_LOG(LogTemp,Display,TEXT("HOME_PAIR %s step=%d %s"),*Verdict,Step,Why);
        FFileHelper::SaveStringToFile(Verdict,*(FPaths::ProjectSavedDir()/TEXT("HomePair.txt")));
        Step=-1;
        SetComponentTickEnabled(false);
    };
    if (Now>48.) { Done(false,TEXT("pair timeout")); return; }
    auto* H=Homes();
    if (!H || !H->CollisionReady() || !HostPC->GetCharacter() ||
        !HostPC->GetCharacter()->GetCharacterMovement()->IsMovingOnGround()) return;
    UHomeBuilder* Guest=nullptr;
    for (const auto& Context : GEngine->GetWorldContexts())
    {
        auto* W=Context.World();
        if (!W || W->WorldType!=EWorldType::PIE || W->GetNetMode()!=NM_Client) continue;
        auto* Client=W->GetFirstPlayerController();
        if (Client && Client->GetCharacter() && Client->GetCharacter()->GetCharacterMovement()->IsMovingOnGround())
            Guest=Client->FindComponentByClass<UHomeBuilder>();
    }
    if (!Guest) return;
    auto* Peer=Guest->Homes();
    if (!Peer || !Peer->CollisionReady()) return;
    const auto& L=H->State();
    if (L.World!=Peer->State().World || L.Serial!=Peer->State().Serial) return;
    if (L.Pieces!=Peer->State().Pieces || L.Shared!=Peer->State().Shared)
    { Done(false,TEXT("replica diverged")); return; }
    auto* GuestPC=CastChecked<AHorizonController>(Guest->GetOwner());
    auto Request=[&](AHorizonController& PC,UHomestead& Domain0)
    {
        FHomeRequest R;
        R.World=L.World;
        R.Serial=L.Serial;
        const auto Here=PC.GetPawn()->GetActorLocation()-Domain0.Island().GetActorLocation();
        for (int I=0;I<24;++I)
        {
            R.Aim=Here+FRotator(0,15.*I,0).Vector()*135.;
            FHomePiece Preview;
            if (Domain0.Propose(PC,R,Preview).IsEmpty()) break;
        }
        return R;
    };
    auto Send=[&](FHomeRequest R)
    {
        Guest->Feedback.Reset();
        Guest->Submit(R);
        NextStep=Now+.6;
    };
    FHomeRequest Share;
    Share.World=L.World;
    Share.Serial=L.Serial;
    Share.Action=EHomeAction::Share;
    switch (Step)
    {
    case 0:
        if (!H->Apply(*HostPC,Request(*HostPC,*H),Author).IsEmpty())
        { Done(false,TEXT("host placement")); return; }
        break;
    case 1:
        if (L.Shared || L.Pieces.Num()!=1) { Done(false,TEXT("initial privacy")); return; }
        Send(Request(*GuestPC,*Peer));
        break;
    case 2:
        if (!Guest->Feedback.Contains(TEXT("private")) || L.Pieces.Num()!=1 ||
            !H->Apply(*HostPC,Share,Author).IsEmpty())
        { Done(false,TEXT("private denial and invitation")); return; }
        break;
    case 3:
        if (!L.Shared) { Done(false,TEXT("sharing")); return; }
        Guest->Draft=Request(*GuestPC,*Peer);
        Send(Guest->Draft);
        break;
    case 4:
        if (L.Pieces.Num()!=2 || L.Pieces[0].Builder==L.Pieces[1].Builder || !L.Pieces[1].Id.IsValid())
        { Done(false,TEXT("guest placement")); return; }
        Send(Guest->Draft);
        break;
    case 5:
    {
        if (L.Pieces.Num()!=2 || !Guest->Feedback.Contains(TEXT("fresh preview")))
        { Done(false,TEXT("replay")); return; }
        FHomeRequest Other=Share;
        Other.Action=EHomeAction::Remove;
        Other.Target=L.Pieces[0].Id;
        Send(Other);
        break;
    }
    case 6:
    {
        if (L.Pieces.Num()!=2 || !Guest->Feedback.Contains(TEXT("builder")))
        { Done(false,TEXT("guest removal of host piece")); return; }
        FHomeRequest Own=Share;
        Own.Action=EHomeAction::Remove;
        Own.Target=L.Pieces[1].Id;
        Send(Own);
        break;
    }
    case 7:
        if (L.Pieces.Num()!=1 || !H->Apply(*HostPC,Share,Author).IsEmpty())
        { Done(false,TEXT("guest removal or revoke")); return; }
        break;
    case 8:
        if (L.Shared || L.Pieces.Num()!=1) { Done(false,TEXT("revocation divergence")); return; }
        Done(true,TEXT("admitted pair private deny share place replay ownership remove revoke"));
        return;
    default: return;
    }
    UE_LOG(LogTemp,Display,TEXT("HOME_PAIR progress=%d"),Step);
    ++Step;
}
#endif
