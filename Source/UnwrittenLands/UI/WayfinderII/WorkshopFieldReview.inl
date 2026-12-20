// Include in AWayfinderHUD::ReviewWorkshop before the widget focus guard.
    // A held console key synthesizes another press every update and releasing
    // it flushes all keys. Use exactly one physical edge for each walk action.
    if (Command.StartsWith(TEXT("BenchWalkKey")))
    {
        auto* PC=Cast<AHorizonController>(GetOwningPlayerController());
        const bool Down=Command.EndsWith(TEXT("Down"));
        if (!PC || Workshop || Menu || (!Down && !Command.EndsWith(TEXT("Up")))) return false;
        const FString Which=Command.LeftChop(Down ? 4 : 2);
        const FKey Key=Which==TEXT("BenchWalkKeyView") ? EKeys::V :
            Which==TEXT("BenchWalkKeyRight") ? EKeys::D :
            Which==TEXT("BenchWalkKeyUse") ? EKeys::E : EKeys::Invalid;
        if (!Key.IsValid() || PC->IsInputKeyDown(Key)==Down) return false;
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(PC->BoundKey(Key),
            Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        return true;
    }
    if (Command==TEXT("BenchTowardSwitch") || Command==TEXT("BenchTowardGrip"))
    {
        auto* PC=Cast<AHorizonController>(GetOwningPlayerController());
        auto* H=GetWorld() ? GetWorld()->GetSubsystem<UWindwardWorkshop>() : nullptr;
        if (!PC || !H || Workshop || Menu || !PC->FirstPersonWalk() || !PC->GetCharacter() ||
            !DeviceReady() || H->Active(*PC)) return false;
        const FVector Site=Command==TEXT("BenchTowardSwitch") ? FVector(26.,55.,211.) : FVector(-29.,-69.3,142.);
        FVector Eye;
        FRotator View;
        PC->GetPlayerViewPoint(Eye,View);
        const auto Frame=H->Frame();
        const auto At=Frame.InverseTransformPosition(Eye);
        UE_LOG(LogTemp,Display,TEXT("BENCH_APPROACH x=%.2f y=%.2f z=%.2f"),At.X,At.Y,At.Z);
        const auto Aim=(Frame.TransformPosition(Site)-Eye).Rotation();
        if (Aim.ContainsNaN()) return false;
        PC->SetControlRotation(Aim);
        return true;
    }
    if (Command==TEXT("BenchFrontStep") || Command==TEXT("BenchRearStep"))
        return Workshop && Workshop->HasKeyboardFocus() &&
            Tap(Command==TEXT("BenchFrontStep") ? EKeys::PageUp : EKeys::PageDown);
