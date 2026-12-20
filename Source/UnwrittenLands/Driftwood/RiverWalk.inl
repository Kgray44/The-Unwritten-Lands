// One isolated Development Editor process, one walk from the regular spawn.
// No movement mode, velocity, collision, camera possession or focus overrides.
namespace Driftwood
{
static void RiverWalk(AHorizonController& PC)
{
    static const bool Permit=[]{
        const auto* Args=FCommandLine::Get();
        FString Root;
        const bool Isolated=FParse::Param(Args,TEXT("unattended")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
            FParse::Param(Args,TEXT("DriftwoodReceipt")) && FParse::Param(Args,TEXT("SaveToUserDir")) &&
            FParse::Value(Args,TEXT("UserDir="),Root) && FPaths::GetCleanFilename(Root).StartsWith(TEXT("BookRoute-River")) &&
            FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),FPaths::ConvertRelativePathToFull(Root)) &&
            !ProofControls();
        if (!Isolated) UE_LOG(LogTemp,Warning,TEXT("RIVER_STEP refused non-isolated review"));
        return Isolated;
    }();
    if (!Permit || PC.GetNetMode()!=NM_Standalone || PC.IsPaused()) return;
    auto* Land=PC.GetWorld()->GetSubsystem<UDriftwoodTrial>();
    auto* Walker=PC.GetCharacter();
    auto* Hull=Find<ADugout>(PC.GetWorld());
    static FGuid Id;
    static int Step=0,SeatTick=-1,Reached=-1;
    static FKey Held;
    if (!Land || !Walker || !Hull || !Hull->CraftIdentity().IsValid() ||
        PC.GetViewTarget()!=Walker || !PC.LocalWalkState().bReady || Step>3000) return;
    if (Step++<48) return;
    if (!Id.IsValid())
    {
        if (!Land->Guide(Hull,true)) return;
        Id=Hull->CraftIdentity();
    }
    if (Id!=Hull->CraftIdentity()) return;
    if (Held.IsValid())
    {
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(Held,IE_Released,0.f));
        Held=FKey();
    }
    auto Press=[&](FKey Key)
    {
        Held=PC.BoundKey(Key);
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(Held,IE_Pressed,1.f));
    };
    const auto Here=Walker->GetActorLocation();
    const auto Bank=Hull->MooringPoint();
    const auto To=Bank-Here;
    const double Distance=To.Size2D();
    if (Step%48==1)
        UE_LOG(LogTemp,Display,TEXT("RIVER_STEP i=%d cm=%.1f,%.1f,%.1f bank=%.1f active=%d ready=%d ground=%d seat=%d"),
            Step,Here.X,Here.Y,Here.Z,Distance,int(Allowed(&PC)),int(Hull->CanBoard(Walker)),
            int(Walker->GetCharacterMovement()->IsMovingOnGround()),Hull->SeatOf(Walker));
    static int Ashore=-1;
    if (Hull->SeatOf(Walker)==INDEX_NONE)
    {
        if (SeatTick>=0)
        {
            if (Ashore<0) Ashore=Step;
            if (Step==Ashore+16) FScreenshotRequest::RequestScreenshot(true);
            return;
        }
        if (Reached<0 && Distance>12.)
        {
            FVector Forward=To.GetSafeNormal2D();
            FCollisionQueryParams Ignore(NAME_None,false,Walker);
            for (double Angle:{0.,30.,-30.,60.,-60.,85.,-85.})
            {
                const FVector Try=Forward.RotateAngleAxis(Angle,FVector::UpVector);
                if (!PC.GetWorld()->SweepTestByChannel(Here,Here+Try*FMath::Min(Distance,105.),
                    FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(48.f),Ignore))
                { Forward=Try; break; }
            }
            PC.SetControlRotation(FRotator(-12.,Forward.Rotation().Yaw,0.));
            Walker->AddMovementInput(Forward,FMath::Clamp(Distance/145.,.15,1.));
            if (Step==92 || Step==350 || Step==560) FScreenshotRequest::RequestScreenshot(true);
            return;
        }
        if (Reached<0)
        {
            Reached=Step;
            PC.SetControlRotation(FRotator(-17.,(Hull->GetActorLocation()-Here).Rotation().Yaw,0.));
        }
        const int At=Step-Reached;
        if (At==14) FScreenshotRequest::RequestScreenshot(true);
        if (At==24) Press(EKeys::E);
        return;
    }
    if (SeatTick<0)
    {
        SeatTick=Step;
        PC.SetControlRotation(FRotator(-16.,Hull->GetActorRotation().Yaw,0.));
    }
    const int T=Step-SeatTick;
    if (T==0 || T==299 || T==301 || T==305 || T==311 || (T>310 && T%40==0))
        UE_LOG(LogTemp,Display,TEXT("RIVER_KEYS t=%d down=%d edge=%d up=%d physical=%s yaw=%.3f"),
            T,int(PC.IsInputKeyDown(EKeys::Down)),int(PC.WasInputKeyJustPressed(EKeys::Down)),
            int(PC.WasInputKeyJustReleased(EKeys::Down)),*PC.BoundKey(EKeys::Down).ToString(),Hull->Motion().yaw);
    // A screenshot consumes field input and invalidates every held key.
    // Photograph only between commands with no key held across the capture.
    if (T==12 || T==54 || T==180 || T==280) FScreenshotRequest::RequestScreenshot(true);
    if (T>=24 && T<264 && (T-24)%40==0) Press(((T-24)/40)%2 ? EKeys::Right : EKeys::Left);
    if (T==264) Press(EKeys::Up);
    static const FString Return=[]{
        FString Keys;
        if (!FParse::Value(FCommandLine::Get(),TEXT("RiverReturn="),Keys)) Keys=TEXT("RLRLRLRLRLRLRLRLRLRL");
        return Keys.Left(38);
    }();
    const int At=T-304;
    const int End=Return.Len()*40;
    if (At==-4 || At==End-4)
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(PC.BoundKey(EKeys::Down),
            At<0 ? IE_Pressed : IE_Released,At<0 ? 1.f:0.f));
    if (At>=0 && At<End && At%40==0)
    {
        switch (Return[At/40])
        {
        case 'R': Press(EKeys::Right); break;
        case 'L': Press(EKeys::Left); break;
        case 'U': Press(EKeys::Up); break;
        default: break;
        }
    }
    if (At==End) Press(EKeys::Up);
    if (At==End+16) FScreenshotRequest::RequestScreenshot(true);
    if (At==End+40) Press(EKeys::E);
}
}
