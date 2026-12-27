#include "Homestead.h"
#include "HomeRules.h"
#include "HomeRepair.h"
#include "HomeFrame.h"
#include "../Horizon.h"
#include "../Equipment/FieldCamera.h"
#include "../UI/WayfinderHUD.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/UObjectIterator.h"
#include "GameFramework/Character.h"

UHomeBuilder::UHomeBuilder()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.TickInterval=.05f;
}

void UHomeBuilder::BeginPlay()
{
    Super::BeginPlay();
    const auto* PC=CastChecked<AHorizonController>(GetOwner());
    if (PC->HasAuthority()) Author=PC->IsLocalController() ? UHomestead::Host() : FGuid::NewGuid();
#if WITH_EDITOR
    if ((FParse::Param(FCommandLine::Get(),TEXT("HomesteadCheck")) ||
         FParse::Param(FCommandLine::Get(),TEXT("HomesteadPair"))) && PC->IsLocalController())
        SetComponentTickEnabled(true);
#endif
}

void UHomeBuilder::EndPlay(const EEndPlayReason::Type Why)
{
    Cancel();
    Super::EndPlay(Why);
}

UHomestead* UHomeBuilder::Homes() const
{
    if (Domain.IsValid()) return Domain.Get();
    TActorIterator<AIsland> It(GetWorld());
    return It ? It->FindComponentByClass<UHomestead>() : nullptr;
}

bool UHomeBuilder::ControlsEnabled()
{
    return true;
}

bool UHomeBuilder::DeliveredOnly()
{
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("HomesteadTrial")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest"))) return false;
#endif
    return true;
}

bool UHomeBuilder::Offers(EHomeKind Kind)
{
    // A delivered beam has its own checked proposal path. It may never
    // enter the ordinary free-stock Apply path, even with a crafted request.
    if (Kind==EHomeKind::Beam && DeliveredOnly())
    {
        // Static catalog hint only. Begin also checks the player's island.
        if (!ControlsEnabled() || !IsInGameThread()) return false;
        for (TObjectIterator<UHomestead> H;H;++H)
            if (H->IsRegistered() && H->Repair && H->CollisionReady()) return true;
        return false;
    }
    bool Camp=true;
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("HomesteadTrial")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")))
        Camp=FParse::Param(FCommandLine::Get(),TEXT("HomesteadCamp"));
    else
#endif
    if (Kind==EHomeKind::Chest) return false;
    return ControlsEnabled() && Kind<EHomeKind::Count && (!Camp || HomeRules::InCamp(Kind));
}

bool UHomeBuilder::CanBegin(FString& Reason) const
{
    Reason.Reset();
    auto* PC=CastChecked<AHorizonController>(GetOwner());
    auto* H=Homes();
    if (!ControlsEnabled()) Reason=TEXT("Building is unavailable here");
    else if (PC->GetNetMode()!=NM_Standalone || PC->GrappleInHand() || !PC->IsLocalController() || !PC->GetCharacter() || !H || !H->CollisionReady() || H->Island().IsShowcase())
        Reason=TEXT("Wait until you land on the island");
    else if (auto* Kit=PC->GetPawn()->FindComponentByClass<UFieldCamera>();
        Kit && (Kit->CameraPhase()!=0 || Kit->HasFieldPreview()))
        Reason=TEXT("Close the photograph and stow the camera");
    else if (!PC->HasAuthority() && !H->State().Shared)
        Reason=TEXT("The host has kept this home private");
    return Reason.IsEmpty();
}

bool UHomeBuilder::Begin(EHomeKind Kind)
{
    FString Why;
    if (!Offers(Kind) || !CanBegin(Why) || !Available()) return false;
    if (Kind==EHomeKind::Beam && DeliveredOnly() && !Homes()->Repair) return false;
    Cancel();
    Domain=Homes();
    PreviewWalker=CastChecked<AHorizonController>(GetOwner())->GetCharacter();
    Choice=Kind;
    if (Choice==EHomeKind::Beam && DeliveredOnly()) Mill=MakeShared<FHomeRepairTool>();
    Angle=0;
    LastWorld=Domain->State().World;
    Open=true;
    SetComponentTickEnabled(true);
    UpdatePreview();
    return true;
}

bool UHomeBuilder::Available() const
{
    const auto* PC=CastChecked<AHorizonController>(GetOwner());
    if (PC->GetNetMode()!=NM_Standalone || PC->GrappleInHand() || !ControlsEnabled() || !PC->IsLocalController() || !PC->GetCharacter() || PC->GetViewTarget()!=PC->GetPawn()) return false;
    const auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD());
    if (!HUD || HUD->IsFieldMenuOpen() || HUD->GuideOpen || HUD->CleanView ||
        HUD->CaptureFrame==GFrameCounter || PC->IsMoveInputIgnored()) return false;
    const auto* Kit=PC->GetPawn()->FindComponentByClass<UFieldCamera>();
    if (Kit && (Kit->CameraPhase()!=0 || Kit->HasFieldPreview())) return false;
    auto* H=Homes();
    return H && H->Island().Ready && H->State().World.IsValid() &&
        H->State().World==H->Island().WorldId && !H->Island().IsShowcase();
}

void UHomeBuilder::Bind(UInputComponent& Input)
{
#if WITH_EDITOR
    if (!ControlsEnabled()) return;
    for (FKey Key : {EKeys::F6,EKeys::Equals,EKeys::Hyphen,EKeys::F7,EKeys::Enter,EKeys::F8,EKeys::F9,EKeys::Delete,EKeys::PageDown})
    {
        FInputKeyBinding Binding(FInputChord(Key),IE_Pressed);
        Binding.bConsumeInput=false;
        Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&UHomeBuilder::Press,Key);
        Input.KeyBindings.Add(MoveTemp(Binding));
    }
#endif
}

void UHomeBuilder::Press(FKey Key)
{
    const FKey Keys[]={EKeys::F6,EKeys::Equals,EKeys::Hyphen,EKeys::F7,EKeys::Enter,EKeys::F8,EKeys::F9,EKeys::Delete,EKeys::PageDown};
    for (int I=0;I<UE_ARRAY_COUNT(Keys);++I) if (Key==Keys[I]) Command(EHomeInput(I));
}

bool UHomeBuilder::RemovalPending(const FHomeLedger& State,double Now) const
{
    // A second press must refer to the same preview the builder saw.
    // An intervening server change invalidates approval even if the ID survived.
    return Open && Confirm.IsValid() && Selected==Confirm && LastWorld==State.World &&
        ConfirmSerial==State.Serial && Now<ConfirmUntil;
}

FHomeView UHomeBuilder::View() const
{
    const auto* H=Homes();
    const double Now=GetWorld()->GetTimeSeconds();
    const bool Stale=Moving.IsValid() && (!H || MovingSerial!=H->State().Serial);
    return {Open,Good && !Stale,H && H->State().Shared,H && RemovalPending(H->State(),Now),
        Choice,Selected,Moving,Stale ? FString(TEXT("Home changed. Cancel or pick again.")) :
            (Now<NotifyUntil ? Feedback : Guidance),SeatOnly};
}

void UHomeBuilder::SelectMove(const FHomePiece& Piece)
{
    ++Session;
    Alignment=EHomeAlignment::Auto;
    Moving=Piece.Id;
    MovingSerial=Domain->State().Serial;
    Choice=Piece.Kind;
    Angle=HomeRules::Snap(Choice) && Piece.Base.IsValid() ? Piece.Socket : Piece.Turn;
    UpdatePreview();
}

void UHomeBuilder::Command(EHomeInput Action)
{
    if (Action==EHomeInput::Toggle && Open) { Cancel(); return; }
    if (!Available()) { Cancel(); return; }
    Domain=Homes();
    if (Action==EHomeInput::Toggle)
    {
        FString Reason;
        if (CanBegin(Reason)) Begin(Choice);
        else if (auto* HUD=Cast<AWaymarkHUD>(CastChecked<AHorizonController>(GetOwner())->GetHUD())) HUD->Notify(Reason);
        return;
    }
    if (!Open || LastWorld!=Domain->State().World) return;
    if (Mill) return; // the repair uses the ordinary Build actions, never the trial RPC
    const double Now=GetWorld()->GetTimeSeconds();
    NotifyUntil=0.;
    if (Action!=EHomeInput::Remove) Confirm.Invalidate();
    if (Action==EHomeInput::Next || Action==EHomeInput::Previous)
    {
        Moving.Invalidate();
        Alignment=EHomeAlignment::Auto;
        ++Session;
        Choice=HomeRules::Cycle(Choice,Action==EHomeInput::Next,FParse::Param(FCommandLine::Get(),TEXT("HomesteadCamp")));
        Angle=0;
    }
    else if (Action==EHomeInput::Rotate) Angle=(Angle+1)%24;
    UpdatePreview();
    if (Action==EHomeInput::Commit)
    {
        // Explicit alignment belongs to the local adapter, never the old RPC.
        if (Good && Alignment==EHomeAlignment::Auto) Submit(Draft);
        return;
    }
    FHomeRequest R=Draft;
    if (Action==EHomeInput::Share) { R.Serial=Domain->State().Serial; R.Action=EHomeAction::Share; Submit(R); return; }
    const auto* Focus=Domain->State().Find(Selected);
    if (!Focus || !Offers(Focus->Kind) || (SeatOnly && Action!=EHomeInput::Use)) return;
    R.Target=Selected;
    R.Serial=Domain->State().Serial;
    if (Action==EHomeInput::Use && Focus->Kind==EHomeKind::Chest)
    {
        const auto* Item=Domain->State().Pieces.FindByPredicate([&](const auto& P)
            {return P.Base==Focus->Id && HomeRules::Packed(P);});
        if (Item && !Offers(Item->Kind)) return;
        if (Moving.IsValid() && MovingSerial!=Domain->State().Serial)
        {
            // A fresh press on the same chest only reselects its current contents.
            if (Item && Item->Id==Moving) SelectMove(*Item);
            return;
        }
        if (Moving.IsValid())
        {
            const auto* Source=Domain->State().Find(Moving);
            if (!Source || HomeRules::Packed(*Source)) return;
            R.Target=Moving;
            R.Container=Focus->Id;
            R.Action=EHomeAction::Move;
            Submit(R);
            return;
        }
        if (Item)
        {
            SelectMove(*Item);
            return;
        }
    }
    if (Action==EHomeInput::Move)
    {
        SelectMove(*Focus);
        return;
    }
    if (Action==EHomeInput::Remove)
    {
        if (!RemovalPending(Domain->State(),Now))
        {
            Confirm=Selected;
            ConfirmSerial=R.Serial;
            ConfirmUntil=Now+2.5;
            return;
        }
        Confirm.Invalidate();
        R.Action=EHomeAction::Remove;
        Submit(R);
    }
    else if (Action==EHomeInput::Use) { R.Action=EHomeAction::Use; Submit(R); }
}

void UHomeBuilder::Submit_Implementation(FHomeRequest Request)
{
    const double Now=GetWorld()->GetTimeSeconds();
    auto* H=Homes();
    if (GetWorld()->GetNetMode()!=NM_Standalone || !ControlsEnabled() || !H || Now<NextRequest) return;
    NextRequest=Now+.14;
    const FString Reason=H->Apply(*CastChecked<AHorizonController>(GetOwner()),Request,Author);
    const FGuid Moved=Request.Action==EHomeAction::Move ? Request.Target : FGuid();
    Result(Request.World,Request.Serial,Moved,Reason.IsEmpty() ? FString(TEXT("Done")) : Reason,Reason.IsEmpty());
}

void UHomeBuilder::Result_Implementation(FGuid World,int32 Serial,FGuid Moved,const FString& Message,bool Success)
{
    if (!Open)
    {
        // A direct request from the listen test has no on-screen preview.
        Feedback=Message;
        return;
    }
    if (World!=LastWorld) return;
    if (Moving.IsValid())
    {
        if (Moved!=Moving || Serial!=MovingSerial) return;
        if (Success) Moving.Invalidate();
    }
    else if (Moved.IsValid()) return;
    Feedback=Message;
    NotifyUntil=GetWorld()->GetTimeSeconds()+(Success ? .65 : 2.);
}

void UHomeBuilder::HideGhost()
{
    if (Ghost.IsValid()) Ghost->Destroy();
    Ghost.Reset();
}

void UHomeBuilder::Cancel()
{
    if (Mill) { Mill->Close(); Mill.Reset(); }
    ++Session;
    PreviewWalker.Reset();
    Alignment=EHomeAlignment::Auto;
    PendingRemoval={};
    HideGhost();
    Open=Good=SeatOnly=false;
    Moving.Invalidate();
    Confirm.Invalidate();
    Selected.Invalidate();
    NotifyUntil=0.;
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("HomesteadCheck"))) return;
#endif
    SetComponentTickEnabled(false);
}

void UHomeBuilder::TickComponent(float Dt,ELevelTick Tick,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt,Tick,Fn);
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("HomesteadCheck"))) Exercise();
    if (FParse::Param(FCommandLine::Get(),TEXT("HomesteadPair"))) ExercisePair();
#endif
    if (!Open) return;
    if (!Available() || PreviewWalker.Get()!=CastChecked<AHorizonController>(GetOwner())->GetCharacter() ||
        Homes()->State().World!=LastWorld || (!GetOwner()->HasAuthority() && !Homes()->State().Shared)) { Cancel(); return; }
    UpdatePreview();
}

void UHomeBuilder::UpdatePreview()
{
    if (Mill) { PreviewRepair(); return; }
    auto* PC=CastChecked<AHorizonController>(GetOwner());
    auto* H=Homes();
    if (!H || !PC->GetPawn()) return;
    const auto& L=H->State();
    const FVector Here=PC->GetPawn()->GetActorLocation();
    const FVector Origin=H->Island().GetActorLocation();
    FVector AimPoint;
    const auto* Part=HomeFrame::Trace(*PC,AimPoint);
    Selected=Part && Offers(Part->Piece.Kind) ? Part->Piece.Id : FGuid();
    SeatOnly=false;
    // A walker in position faces away from the chair. Allow the nearby seat
    // to take focus over its supporting deck, without requiring free look.
    if (!Part || HomeRules::Deck(Part->Piece.Kind))
    {
        if (const auto* Rest=HomeRules::NearbyRest(L,Here-Origin,PC->GetPawn()->GetActorForwardVector()))
        {
            SeatOnly=true;
            Selected=Rest->Id;
        }
    }
    if (SeatOnly || Confirm!=Selected || ConfirmSerial!=L.Serial) Confirm.Invalidate();
    if (PendingRemoval.Id.IsValid() && (SeatOnly || Selected!=PendingRemoval.Id || PendingRemoval.Serial!=L.Serial))
        PendingRemoval={};
    Draft.World=L.World;
    Draft.Serial=Moving.IsValid() ? MovingSerial : L.Serial;
    Draft.Kind=Choice;
    Draft.Aim=AimPoint-Origin;
    Draft.Turn=Angle;
    Draft.Action=Moving.IsValid() ? EHomeAction::Move : EHomeAction::Place;
    Draft.Target=Moving;
    // Never silently transfer a move or a chest pickup to a newer snapshot.
    // Keep the selection until the player cancels or deliberately reselects.
    if (Moving.IsValid() && MovingSerial!=L.Serial)
    {
        Good=false;
        Guidance.Reset();
        HideGhost();
        return;
    }
    FHomePiece Test;
    Guidance=H->Propose(*PC,Draft,Test,Alignment);
    PreviewSupport=Test.Base;
    PreviewSocket=Test.Socket;
    if (!PC->HasAuthority() && !L.Shared) Guidance=TEXT("The host has kept this home private");
    Good=Guidance.IsEmpty();
    if (Good) Guidance=Test.Base.IsValid() ? TEXT("Snapped") : TEXT("Ready");
    if (!Good && Test.At.IsZero()) { HideGhost(); return; }
    if (!Good && Test.At.Z==0.) Test.At.Z=H->Island().SampleEnvironment(Draft.Aim+Origin).FloorZ-Origin.Z;
    if (Ghost.IsValid() && (Ghost->Piece.Kind!=Choice || WasGood!=Good)) HideGhost();
    if (!Ghost.IsValid())
    {
        Ghost=GetWorld()->SpawnActor<AHomeAssembly>();
        if (Ghost.IsValid()) Ghost->Make(*H,Test,true,Good);
    }
    else Ghost->SetActorLocationAndRotation(Origin+Test.At,Test.Facing());
    WasGood=Good;
}

void UHomeBuilder::Draw(AWaymarkHUD& HUD,float W,float Height)
{
#if WITH_EDITOR
    if (!Open || !Available() || !FParse::Param(FCommandLine::Get(),TEXT("HomesteadTrial"))) return;
    const auto State=View();
    const float S=FMath::Min3(1.5f,W/785.f,Height/540.f);
    const FLinearColor Paper(.97f,.92f,.77f),Mint(.37f,.84f,.69f),Honey(1.f,.65f,.33f);
    const float X=W*.5f-359*S,Y=Height-113*S;
    HUD.DrawRect({.008f,.022f,.027f,.92f},X,Y,718*S,95*S);
    auto Line=[&](FString Text,float Row,FLinearColor Ink)
    { HUD.DrawText(Text,Ink,X+15*S,Y+Row*S,GEngine->GetMediumFont(),S); };
    const auto* Focus=Homes()->State().Find(Selected);
    const FString Facing=Ghost.IsValid() ? FString::Printf(TEXT("  %d\u00B0"),
        FMath::RoundToInt32(FRotator::ClampAxis(Ghost->GetActorRotation().Yaw))%360) : FString();
    const FString Hint=State.Hint==TEXT("Uneven ground") ? TEXT("Uneven ground. Turn or move the footprint.") : State.Hint;
    Line(FString::Printf(TEXT("%s%s%s    /    %s    /    %s"),Moving.IsValid()?TEXT("Moving  "):TEXT(""),
        UHomestead::NameOf(Choice),*Facing,*Hint,State.Shared ? TEXT("Shared") : TEXT("Private")),9,State.Valid ? Mint : Honey);
    Line(TEXT("- / +  Choose     F7  Turn     Enter  Place     F6  Cancel     PgDn  Sharing"),36,Paper);
    const auto* Source=Homes()->State().Find(Moving);
    const bool InChest=Source && HomeRules::Packed(*Source);
    if (Focus && State.ConfirmRemoval) Line(FString::Printf(TEXT("Press Delete again to remove %s"),UHomestead::NameOf(Focus->Kind)),61,Honey);
    else if (Moving.IsValid() && MovingSerial!=Homes()->State().Serial)
        Line(InChest ? TEXT("F8 at the original chest to pick again     F6  Cancel") :
            TEXT("F6  Cancel     F9  Pick a visible item again"),61,Honey);
    else if (Focus && SeatOnly)
        Line(TEXT("F8  Sit here     Look at the seat to move or remove it"),61,Paper);
    else if (Focus && Focus->Kind==EHomeKind::Chest)
    {
        const auto* Item=Homes()->State().Pieces.FindByPredicate([&](const auto& P)
            { return P.Base==Focus->Id && HomeRules::Packed(P); });
        if (Item && !Offers(Item->Kind)) Line(TEXT("Chest holds an item outside the camp selection"),61,Paper);
        else if (Item && Moving==Item->Id)
            Line(TEXT("Aim at a clear spot. Enter sets it down. F6 leaves it in the chest."),61,Paper);
        else if (InChest)
            Line(TEXT("Set the item down with Enter before storing it in another chest."),61,Honey);
        else if (Item)
            Line(FString::Printf(TEXT("Chest holds %s    %s"),UHomestead::NameOf(Item->Kind),
                Moving.IsValid() ? TEXT("Choose an empty chest") : TEXT("F8  Take out")),61,Paper);
        else if (Moving.IsValid() && HomeRules::Packable(Choice))
            Line(FString::Printf(TEXT("F8  Store %s in this chest"),UHomestead::NameOf(Choice)),61,Paper);
        else Line(TEXT("Empty chest    F9 on a small item, then F8 here to store it"),61,Paper);
    }
    else if (Focus)
    {
        const TCHAR* Verb=TEXT("Change finish");
        switch (Focus->Kind)
        {
        case EHomeKind::Door: Verb=Focus->Active ? TEXT("Close") : TEXT("Open"); break;
        case EHomeKind::Window: Verb=Focus->Active ? TEXT("Raise blind") : TEXT("Lower blind"); break;
        case EHomeKind::Lantern: Verb=Focus->Active ? TEXT("Turn off") : TEXT("Turn on"); break;
        case EHomeKind::Fire: Verb=Focus->Active ? TEXT("Put out") : TEXT("Light"); break;
        case EHomeKind::Mat: case EHomeKind::Chair: Verb=TEXT("Sit"); break;
        default: break;
        }
        Line(FString::Printf(TEXT("%s     F8  %s     F9  Move     Delete  Remove"),
            UHomestead::NameOf(Focus->Kind),Verb),61,Paper);
    }
    else Line(TEXT("Look down to place nearby. Aim at a piece to edit it."),61,Paper);
    HUD.DrawRect(Paper,W*.5f-2*S,Height*.5f-2*S,4*S,4*S);
#endif
}
