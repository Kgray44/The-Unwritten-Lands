// Included in SWorkshop. Contacts belong to the active bench binding.
    bool Measuring=false;
    Bench::ProbeSide Tip=Bench::ProbeSide::Red;
    MeterContact MeterAim{},MeterDown{};
    bool TipMoved=false;
    static bool MeterKey(FKey K) {return K==EKeys::P || K==EKeys::Gamepad_LeftThumbstick;}
    static bool ClipKey(FKey K)
    {
        return K==EKeys::LeftMouseButton || K==EKeys::Gamepad_FaceButton_Bottom || K==EKeys::Enter;
    }
    void EndMeter()
    {
        if (!Measuring) return;
        Measuring=false;
        if (Host.IsValid() && Binding && Host->Read().Seen.Binding==Binding) Host->ClearProbes();
        MeterAim=MeterDown={};
        HeldKey=EKeys::Invalid;
        Tip=Bench::ProbeSide::Red;
        Ready=false;
        Until=0.;
    }
    MeterContact UnderTip()
    {
        if (!Host.IsValid() || !Owner.IsValid() || Pointer.Y<76.*Unit || Pointer.Y>Extent.Y-40.*Unit) return {};
        auto& Station=*Host.Get();
        const auto Aim=Jig::AimAt(*Owner.Get(),Station.Frame(),Pointer);
        if (!Aim) return {};
        int Pin=-1;
        const auto Item=Station.Hit(Aim->Eye,Aim->Direction,Pin);
        const auto& Board=Station.Read().Installed;
        const int Index=Board.Index(Item);
        if (!Item || Pin<0 || Pin>1 || Index<0 || !Board.Parts[Index].Terminal() ||
            !Station.Clear(Board.Parts[Index].Post(Pin))) return {};
        return {Item,Pin};
    }
    bool MeterPress(FKey K)
    {
        if (!Measuring)
        {
            if (!MeterKey(K)) return false;
            if (!IdleTool() || Pull.Held() || HeldKey.IsValid() || ViewPending() || ViewButton.IsValid() ||
                !Ready || !Current() || !HasMouseCapture() || !Jig::InView(*Owner.Get())) return true;
            ResetTools();
            Measuring=true;
            return true;
        }
        if (K==EKeys::F10 || K==EKeys::Gamepad_Special_Right)
        { EndMeter(); return false; }
        if (MeterKey(K) || K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right || K==EKeys::RightMouseButton)
        { EndMeter(); return true; }
        if (HeldKey.IsValid() || !Ready || !Current() || !HasMouseCapture() ||
            !Jig::InView(*Owner.Get()) || !Fresh(Painted,Host->Read().Seen)) return true;
        if (K==EKeys::Tab || K==EKeys::Gamepad_FaceButton_Top)
        {
            Tip=Tip==Bench::ProbeSide::Red ? Bench::ProbeSide::Black : Bench::ProbeSide::Red;
            Until=0.;
        }
        else if (K==EKeys::BackSpace || K==EKeys::Gamepad_FaceButton_Left)
        {
            Host->LiftProbe(Tip);
            Until=0.;
        }
        else if (ClipKey(K) && Pointer==LastPointer && MeterAim.Same(UnderTip()))
        {
            HeldKey=K;
            Pressed=Painted;
            PressPoint=Pointer;
            MeterDown=MeterAim;
            TipMoved=false;
        }
        return true;
    }
    void MeterRelease(FKey K)
    {
        if (K!=HeldKey || !ClipKey(K)) return;
        HeldKey=EKeys::Invalid;
        if (!Ready || !Current() || !HasMouseCapture() || !Jig::InView(*Owner.Get())) { EndMeter(); return; }
        auto& Station=*Host.Get();
        const auto NowSeen=Station.Read().Seen;
        // Live input and heat can change while a finger is down. Require the
        // original binding, installed layout and terminal on a fresh ray.
        if (!MeterDown.Accept(MeterAim,UnderTip(),Fresh(Pressed,NowSeen),!TipMoved && Pointer==PressPoint))
        { Say(TEXT("Aim at the same post and try again")); return; }
        const auto Result=Station.PlaceProbe(NowSeen,Tip,PostOwner(MeterDown),MeterDown.Pin);
        if (Result.Status!=Bench::Result::Committed)
        { Say(UTF8_TO_TCHAR(Result.Detail)); return; }
        Tip=Tip==Bench::ProbeSide::Red ? Bench::ProbeSide::Black : Bench::ProbeSide::Red;
        Until=0.;
    }
    static Bench::Id PostOwner(MeterContact Contact) {return static_cast<Bench::Id>(Contact.Item);}
    bool DrawMeter(AWayfinderHUD& HUD,UCanvas& Surface,const FFieldInk& Ink,double Now)
    {
        if (!HasMouseCapture()) {EndMeter(); return true;}
        auto& Station=*Host.Get();
        const auto Sample=Station.ReadProbes(Painted);
        MeterAim=UnderTip();
        if (HeldKey.IsValid() && (Pointer!=PressPoint || !MeterDown.Same(MeterAim))) TipMoved=true;
        const bool Red=Tip==Bench::ProbeSide::Red;
        const auto Copper=FLinearColor(1.f,.35f,.24f);
        const auto Pale=FLinearColor(.74f,.88f,.97f);
        const double X=Extent.X*.5;
        const double Y=Extent.Y;
        auto Text=[&](double At,double Top,const FString& Value,FLinearColor Colour,double MaxWidth,double Scale){
            auto* Font=GEngine->GetMediumFont();
            float W=0,H=0;
            HUD.GetTextSize(Value,W,H,Font,1.f);
            const double Fit=FMath::Min3(Scale,MaxWidth/FMath::Max(1.f,W),20./FMath::Max(1.f,H))*Unit;
            FCanvasTextItem Row(FVector2D(At,Top),FText::FromString(Value),Font,Colour);
            Row.bCentreX=Row.bCentreY=true;
            Row.Scale=FVector2D(Fit,Fit);
            Surface.DrawItem(Row);
        };
        using Status=Bench::ProbeStatus;
        FString Reading=TEXT("Unavailable");
        if (Sample.Status==Status::Reading && Sample.Volts && FMath::IsFinite(*Sample.Volts))
            Reading=FString::Printf(TEXT("%+.3f V"),*Sample.Volts);
        else if (Sample.Status==Status::Disconnected) Reading=TEXT("Clip both leads");
        else if (Sample.Status==Status::Floating) Reading=TEXT("Floating circuit");
        else if (Sample.Status==Status::Overrange) Reading=TEXT("Beyond 60 V");
        auto Name=[&](Bench::Id Item,int Pin){
            const auto& Board=Station.Read().Installed;
            const int Index=Board.Index(Item);
            if (!Item || Index<0 || Pin<0 || Pin>1) return FString(TEXT("free"));
            return FString::Printf(TEXT("%s  %s"),UTF8_TO_TCHAR(Jig::Name(Board.Parts[Index].Type)),Pin ? TEXT("-") : TEXT("+"));
        };
        HUD.DrawRect(Ink.Deep,X-330*Unit,5*Unit,660*Unit,65*Unit);
        HUD.DrawRect(Red ? Copper : Pale,X+(Red ? -320. : 116.)*Unit,6*Unit,204*Unit,3*Unit);
        Text(X-218*Unit,25*Unit,FString(TEXT("RED   "))+Name(Sample.Red.Owner,Sample.Red.Pin),Copper,202,1.);
        Text(X+218*Unit,25*Unit,FString(TEXT("BLACK   "))+Name(Sample.Black.Owner,Sample.Black.Pin),Pale,202,1.);
        Text(X,25*Unit,Reading,Ink.Ivory,212,1.25);
        const FString Focus=MeterAim.Valid() ? Name(PostOwner(MeterAim),MeterAim.Pin) : FString(TEXT("aim at a terminal"));
        Text(X,52*Unit,Now<Until ? Note : FString(Red ? TEXT("Place red     ") : TEXT("Place black     "))+Focus,Ink.Brass,630,.95);
        HUD.DrawRect(Ink.Deep,X-360*Unit,Y-36*Unit,720*Unit,30*Unit);
        Text(X,Y-21*Unit,Pad ? TEXT("A   Clip      Y   Change lead      X   Lift      B   Close meter") :
            TEXT("Click   Clip      Tab   Change lead      Backspace   Lift      Esc   Close meter"),Ink.Ivory,700,1.);
        Jig::Stud(HUD,Pointer.X,Pointer.Y,7*Unit,Ink.Deep);
        Jig::Stud(HUD,Pointer.X,Pointer.Y,5*Unit,Red ? Copper : Pale);
        if (MeterAim.Valid()) Jig::Stud(HUD,Pointer.X,Pointer.Y,2*Unit,Ink.Deep);
        Ready=true;
        return true;
    }
