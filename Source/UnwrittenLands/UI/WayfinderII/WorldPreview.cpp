#include "WorldPreview.h"
#include "ProvincePreview.h"
#include "WorldSheet.h"
#include "ContactSheet.h"
#include "Headland.h"
#include "../WayfinderPreferences.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "Styling/CoreStyle.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace WayfinderII
{
bool AttachProvince(FWorldPreview& Out,const ProvinceInk::Print& Image,uint64 Layout,uint64 Terrain,
    TOptional<FVector2D> Landing)
{
    if (!IsInGameThread() || !Out.Ticket || !Layout || !Terrain ||
        Image.Layout!=Layout || Image.Terrain!=Terrain || Image.Pixels.size()!=128*128 ||
        !Out.Pixels.IsEmpty() || !Out.SkylineTenths.IsEmpty() || Out.SpawnUV.IsSet()) return false;
    if (Landing.IsSet() && !WorldSheet::Shape(2048,128*128,true,Landing->X,Landing->Y)) return false;
    Out.WidthMetres=2048;
    Out.Pixels.Reserve(128*128);
    for (const auto C:Image.Pixels) Out.Pixels.Emplace(C.R,C.G,C.B,255);
    Out.SpawnUV=Landing;
    // A fallback landing can share the same terrain but has another horizon.
    if (Landing.IsSet() && Image.Angles &&
        Landing->Equals(FVector2D(Image.U,Image.V),1.e-7))
        for (int A:*Image.Angles) Out.SkylineTenths.Add(A);
    return true;
}

bool Detail::AttachSurvey(FWorldPreview& Out,const ProvincePreview& Survey,const ProvinceReceipt& Retained,
    TOptional<FVector2D> Landing)
{
    if (!Retained.Valid() || Retained!=Survey.Receipt || Survey.LandPercent>100 ||
        Retained.ChartRevision!=Verdant::Province::Revision ||
        !AttachProvince(Out,Survey.Image,Retained.Layout,Retained.Ground,Landing)) return false;
    Out.Receipt=Retained;
    Out.Title=TEXT("New world");
    Out.Summary=FString::Printf(TEXT("2,048 m across     %u%% land     1 m terrain grid"),
        Survey.LandPercent);
    return true;
}

// Measured vertical angles every ten degrees, clockwise from north.
// A ground profile, without invented trees, landmarks or a camera view.
class SArrivalRelief final : public SLeafWidget
{
    TArray<int32> Angles;
    FLinearColor Line,Rule;
public:
    SLATE_BEGIN_ARGS(SArrivalRelief) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,const TArray<int32>& Samples,const FFieldInk& Ink)
    {
        Angles=Samples;
        Line=Ink.Brass;
        Rule=Ink.Mist;
        SetCanTick(false);
    }
    FVector2D ComputeDesiredSize(float) const override { return {360.,48.}; }
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        if (Angles.Num()!=36) return Layer;
        const float W=G.GetLocalSize().X,H=G.GetLocalSize().Y;
        const auto Geometry=G.ToPaintGeometry();
        auto Draw=[&](int32 Z,TArray<FVector2f> Points,FLinearColor Ink,float Weight)
        {
            FSlateDrawElement::MakeLines(Out,Z,Geometry,MoveTemp(Points),ESlateDrawEffect::None,
                Ink*Style.GetColorAndOpacityTint(),true,Weight);
        };
        const auto Subtle=Rule.CopyWithNewOpacity(.45f);
        Draw(Layer,{{0,H-6},{W,H-6}},Subtle,1.f);
        for (int I=0;I<=4;++I)
        {
            const float X=I*W*.25f;
            Draw(Layer,{{X,H-10},{X,H-1}},Rule,1.f);
        }
        TArray<FVector2f> Ridge;
        Ridge.Reserve(37);
        // A common scale across rolls, compressed at high angles.
        for (int I=0;I<=36;++I)
        {
            const float A=Angles[I%36]*.1f;
            const float Rise=(H-10.f)*(1.2f*A/(18.f+A));
            Ridge.Add(FVector2f(W*I/36.f,H-6.f-Rise));
        }
        Draw(Layer+1,MoveTemp(Ridge),Line,2.f);
        return Layer+1;
    }
};

// The same 128 samples span the whole map. An eight-cell ruler therefore
// measures 128 metres. Only the generator's optional arrival point is marked.
class SSurveyFrame final : public SLeafWidget
{
    TOptional<FVector2D> Spawn;
    FLinearColor Paper,Dark;
public:
    SLATE_BEGIN_ARGS(SSurveyFrame) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TOptional<FVector2D> UV,const FFieldInk& Ink)
    {
        Spawn=UV;
        Paper=Ink.Brass;
        Dark=Ink.Deep;
        SetCanTick(false);
    }
    FVector2D ComputeDesiredSize(float) const override {return {420.,420.};}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const float W=G.GetLocalSize().X,H=G.GetLocalSize().Y;
        auto Stroke=[&](const TArray<FVector2f>& Line)
        {
            for (int Pass=0;Pass<2;++Pass)
            {
                TArray<FVector2f> Points=Line;
                FSlateDrawElement::MakeLines(Out,Layer+Pass,G.ToPaintGeometry(),MoveTemp(Points),
                    ESlateDrawEffect::None,(Pass ? Paper : Dark)*Style.GetColorAndOpacityTint(),true,Pass ? 2.f : 5.f);
            }
        };
        Stroke({{17,32},{17,12},{12,22},{17,18},{22,22},{17,12}});
        Stroke({{12,46},{12,37},{21,46},{21,37}});
        Stroke({{16,H-21},{16,H-16},{16+W/16,H-16},{16+W/16,H-21}});
        if (Spawn.IsSet())
        {
            const float X=Spawn->X*W,Y=Spawn->Y*H;
            // Keep the mark centred on the actual landing even at a margin.
            const float R=FMath::Clamp(FMath::Min(FMath::Min(X,W-X),FMath::Min(Y,H-Y))-3.f,2.f,10.f);
            Stroke({{X,Y-R},{X+R*.8f,Y},{X,Y+R},{X-R*.8f,Y},{X,Y-R}});
            Stroke({{X-2,Y},{X+2,Y}});
        }
        return Layer+1;
    }
};

class SWorldPreview final : public SCompoundWidget
{
    enum class Choice : uint8 { Back, Roll, Begin, Saved, Reveal, EnterSeed, UseSeed, Erase,
        Digit0,Digit1,Digit2,Digit3,Digit4,Digit5,Digit6,Digit7,Digit8,Digit9, Walk, OpenPlace, NextPlace };
    TArray<FString> Places;
    int32 PlaceIndex=0;
    TOptional<FSurveyPlace> SavedPlace;
    FString PlacesFolder() const
    {
        return Owner->Preferences->Directory()/(FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) ?
            TEXT("SurveyProbe") : TEXT("SurveyPlaces"));
    }
    void RefreshPlaces()
    {
        Places.Reset();
        PlaceIndex=0;
        if (!Actions.Remember || !Owner->Preferences.IsValid()) return;
        IFileManager::Get().FindFiles(Places,*(PlacesFolder()/TEXT("*.view")),true,false);
        Places.Sort([](const FString& A,const FString& B){return A>B;});
    }
    void KeepView()
    {
        if (!Actions.Remember || !Live() || !PhotoPath.IsEmpty()) return;
        if (High) PhotoNotice=TEXT("Return to ground level to save this view");
        else if (!Owner->Preferences->CanWrite) PhotoNotice=TEXT("This profile is read only");
        else
        {
            const auto Mark=Actions.Remember(Sheet.Ticket,Receipt);
            FString Name;
            if (Mark.IsSet() && Mark->Save(PlacesFolder(),Name))
            {
                RefreshPlaces();
                PhotoNotice=TEXT("View saved   ·   Open it from Survey a world");
                UE_LOG(LogTemp,Display,TEXT("PROVINCE_BOOKMARK site=%u tree=%llu feet=%.4f,%.4f,%.4f pitch=%.5f yaw=%.5f"),
                    unsigned(Mark->Site),Mark->Spruce,Mark->Here.Feet.X,Mark->Here.Feet.Y,Mark->Here.Feet.Z,
                    Mark->Here.Look.Pitch,Mark->Here.Look.Yaw);
            }
            else PhotoNotice=TEXT("Could not save this viewpoint");
        }
        PhotoUntil=FPlatformTime::Seconds()+2.4;
    }
    ProvinceReceipt Receipt;
    ProvinceDigits Digits;
    TOptional<uint32> Requested;
    FString Input;
    bool TooLarge=false,Editing=false,Revealed=false,Travelling=false;
    uint64 Submitted=0;
    bool Surveying() const {return bool(Actions.Survey) && bool(Actions.Cancel) && bool(Actions.Current);}
    bool CanLeave() const
    {
        return Map && Sheet.State==Stage::Preview && !Travelling && !Editing &&
            (Actions.Survey ? (Receipt.Valid() && Spawn.IsSet() && bool(Actions.Commit)) : bool(Actions.Start));
    }
    using Stage=WorldSheet::Stage;
    WorldSheet Sheet;
    TSharedPtr<FWayfinderSession> Owner;
    TWeakObjectPtr<AHorizonController> Player;
    TWeakObjectPtr<AWayfinderHUD> HUD;
    FWorldActions Actions;
    FString Title,Summary;
    TOptional<FVector2D> Spawn;
    TSharedPtr<SWidget> Map;
    TArray<int32> Skyline;
    TArray<Choice> Order;
    Choice Selected=Choice::Back;
    bool Stick=false;
    uint64 LayoutId=0;
    bool Preparing=false,Walking=false,Exploring=false,High=false,ChangeSite=false,VisitSpruce=false;
    TSet<FKey> Held;
    FVector2D MoveAxis=FVector2D::ZeroVector,LookAxis=FVector2D::ZeroVector;
    FString Readout,PhotoPath,PhotoNotice;
    bool Shutter=false;
    double PhotoUntil=0.;
    void UpdatePhoto()
    {
        const double Now=FPlatformTime::Seconds();
        if (!PhotoPath.IsEmpty())
        {
            const bool Saved=IFileManager::Get().FileSize(*PhotoPath)>0;
            if (Saved || Now>PhotoUntil)
            {
                PhotoNotice=Saved ? FString(TEXT("Saved   "))+FPaths::GetCleanFilename(PhotoPath) :
                    FString(TEXT("Photograph could not be verified"));
                UE_LOG(LogTemp,Display,TEXT("PROVINCE_PHOTO saved=%d file=%s"),int(Saved),*FPaths::GetCleanFilename(PhotoPath));
                PhotoPath.Reset();
                PhotoUntil=Now+2.4;
            }
        }
        if (Shutter)
        {
            Shutter=false;
            if (!FScreenshotRequest::IsScreenshotRequested() && PhotoPath.IsEmpty() && Player.IsValid())
            {
                Player->Photograph();
                if (FScreenshotRequest::IsScreenshotRequested())
                {
                    PhotoPath=FScreenshotRequest::GetFilename();
                    PhotoNotice=TEXT("Taking photograph…");
                    PhotoUntil=Now+5.;
                }
                else
                {
                    PhotoNotice=TEXT("Camera unavailable");
                    PhotoUntil=Now+2.;
                }
            }
        }
        if (Now<PhotoUntil && !PhotoNotice.IsEmpty()) Readout=PhotoNotice;
    }
    bool Dragging=false;
    FVector2D Mouse=FVector2D::ZeroVector;
    void StopLooking()
    {
        Dragging=false;
        Mouse=FVector2D::ZeroVector;
        if (DoesSharedInstanceExist() && FSlateApplication::IsInitialized() && HasMouseCapture())
            if (const auto User=FSlateApplication::Get().GetCursorUser()) User->ReleaseCursorCapture();
    }
    void EndWalk()
    {
        StopLooking();
        if (!Walking) return;
        Preparing=Walking=Exploring=High=ChangeSite=VisitSpruce=Shutter=false;
        PhotoPath.Reset();
        PhotoNotice.Reset();
        Selected=Choice::Back;
        ChildSlot.HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(0);
        Held.Reset();
        MoveAxis=LookAxis=FVector2D::ZeroVector;
        Actions.LeaveWalk();
    }

    bool Live() const
    {
        return Sheet.State!=Stage::Closed && Owner && Player.IsValid() && HUD.IsValid() &&
            Owner->PC==Player && Owner->HUD==HUD && Player->GetHUD()==HUD.Get() &&
            HUD->Session==Owner && HUD->IsFieldMenuOpen() && Owner->Preferences.IsValid() &&
            // The map still owns the visit while home waymarks are suspended.
            (Owner->Solo() || (Walking && Exploring && Player->IsProvinceVisit(Player->GetCharacter()))) &&
            (!Actions.Current || Actions.Current());
    }
    void Drop(bool Close)
    {
        if (Sheet.State==Stage::Closed) return;
        EndWalk();
        const bool Pending=Sheet.State==Stage::Loading;
        const uint64 Released=Sheet.Release(Close);
        Map.Reset();
        Receipt={};
        Digits={};
        Input.Reset();
        TooLarge=Editing=Revealed=false;
        Spawn.Reset();
        Skyline.Reset();
        if ((Pending || Released) && Actions.Cancel) Actions.Cancel(Released);
    }
    void Request(TOptional<uint32> Seed={},TOptional<FSurveyPlace> Reopen={})
    {
        if (!Live() || Sheet.State==Stage::Loading) return;
        Drop(false);
        Requested=Seed;
        SavedPlace=MoveTemp(Reopen);
        const uint64 Id=Sheet.Begin();
        if (!Id) return;
        Title=TEXT("New world");
        Summary=TEXT("Surveying the landscape…");
        Layout();
        if (Actions.Survey ? !Surveying() : (!Actions.Request || !Actions.Start || !Actions.Cancel))
        {
            Sheet.Finish(Id,0);
            Summary=TEXT("World generation is unavailable.");
            Layout();
            return;
        }
        const auto Weak=TWeakPtr<SWorldPreview>(SharedThis(this));
        // Keep the first delivered ticket with the callback, even after
        // travel has destroyed the widget. A replay must not cancel it.
        const auto Delivered=MakeShared<uint64>(0);
        FPreviewReady Ready=[Weak,Id,Delivered,Release=Actions.Cancel](FWorldPreview Data,FString Error)
        {
            if (Data.Ticket && Data.Ticket==*Delivered) return;
            if (Data.Ticket && !*Delivered) *Delivered=Data.Ticket;
            auto Self=Weak.Pin();
            if (!Self || !Self->Sheet.Awaiting(Id) || !Self->Live())
            {
                if (Data.Ticket && (!Self || (Data.Ticket!=Self->Submitted && Data.Ticket!=Self->Sheet.Ticket)))
                    Release(Data.Ticket);
                return;
            }
            Self->Receive(Id,MoveTemp(Data),MoveTemp(Error));
        };
        if (Actions.Survey) Actions.Survey(Seed,SavedPlace,MoveTemp(Ready));
        else Actions.Request(MoveTemp(Ready));
    }
    void Receive(uint64 Id,FWorldPreview Data,FString Error)
    {
        if (Actions.Survey && Error.IsEmpty() && (!Data.Receipt.Valid() ||
            Data.Receipt.ChartRevision!=Verdant::Province::Revision ||
            (Requested.IsSet() && Requested.GetValue()!=Data.Receipt.Seed)))
            Error=TEXT("This survey no longer matches the requested world.");
        if (SavedPlace.IsSet() && Error.IsEmpty() && Data.Receipt!=SavedPlace->World)
            Error=TEXT("This saved view belongs to another landscape edition.");
        const auto UV=Data.SpawnUV.Get(FVector2D::ZeroVector);
        if (Error.IsEmpty() && Data.Ticket && WorldSheet::Shape(Data.WidthMetres,Data.Pixels.Num(),
            Data.SpawnUV.IsSet(),UV.X,UV.Y))
        {
            FieldAtlas::FFrame Frame;
            Frame.Size=FIntPoint(128,128);
            Frame.BGRA.SetNumUninitialized(128*128*4);
            for (int I=0;I<Data.Pixels.Num();++I)
            {
                const auto C=Data.Pixels[I];
                Frame.BGRA[4*I]=C.B;
                Frame.BGRA[4*I+1]=C.G;
                Frame.BGRA[4*I+2]=C.R;
                Frame.BGRA[4*I+3]=255;
            }
            Map=ContactImage(Frame);
        }
        if (Map)
        {
            Sheet.Finish(Id,Data.Ticket);
            Receipt=Data.Receipt;
            Revealed=Requested.IsSet() && !SavedPlace.IsSet();
            Spawn=Data.SpawnUV;
            if (Spawn.IsSet() && Data.SkylineTenths.Num()==36 &&
                !Data.SkylineTenths.ContainsByPredicate([](int32 Angle){return Angle<0 || Angle>900;}))
                Skyline=MoveTemp(Data.SkylineTenths);
            Title=Data.Title.IsEmpty() ? FString(TEXT("New world")) : Data.Title.Left(60);
            Summary=Data.Summary.Left(180);
        }
        else
        {
            Sheet.Finish(Id,0);
            if (Data.Ticket) Actions.Cancel(Data.Ticket);
            Summary=Error.IsEmpty() ? FString(TEXT("The landscape preview could not be shown.")) : Error.Left(180);
        }
        Layout();
    }
    void Digit(int Index,bool Typing=false)
    {
        if (!Editing || !Live()) return;
        TooLarge=!Digits.Add(Index);
        if (!TooLarge)
        {
            Input.AppendChar(TCHAR('0'+Index));
            if (Typing) Selected=Choice::UseSeed;
        }
        Layout();
    }
    void StartSurvey()
    {
        // This exact draft becomes the host's responsibility before it can
        // synchronously close the menu. A refusal must release it there.
        const auto Identity=Receipt;
        Submitted=Sheet.Release(false);
        if (!Submitted) return;
        Travelling=true;
        Title=TEXT("Preparing your journey");
        Summary=TEXT("Checking the landing and preparing the world…");
        Layout();
        const auto Weak=SharedThis(this).ToWeakPtr();
        Actions.Commit(Submitted,Identity,[Weak,Key=Submitted](bool Accepted,FString Reason)
        {
            const auto Self=Weak.Pin();
            if (!Self || !Self->Travelling || Self->Submitted!=Key || !Self->Live()) return;
            Self->Travelling=false;
            if (Accepted)
            {
                Self->Drop(true);
                if (Self->Actions.Back) Self->Actions.Back();
                return;
            }
            Self->Drop(false);
            const auto Id=Self->Sheet.Begin();
            Self->Sheet.Finish(Id,0);
            Self->Title=TEXT("Journey not started");
            Self->Summary=Reason.IsEmpty() ? FString(TEXT("Survey the landscape again.")) : Reason.Left(180);
            Self->Layout();
        });
    }
    void Choose(Choice What,uint64 Page)
    {
        if (Page!=LayoutId || Travelling || Sheet.State==Stage::Closed || !Order.Contains(What)) return;
        const auto KeepAlive=SharedThis(this);
        (void)KeepAlive;
        if (!Live()) {Drop(true);if (Actions.Back) Actions.Back();return;}
        if (Editing)
        {
            if (What>=Choice::Digit0) {Digit(int(What)-int(Choice::Digit0));return;}
            if (What==Choice::Erase)
            {
                TooLarge=false;
                if (Digits.Count) {Digits.Erase(); Input.LeftChopInline(1);}
                Layout();
                return;
            }
            if (What==Choice::UseSeed)
            {
                if (Digits.Count && !TooLarge) Request(TOptional<uint32>(Digits.Value));
                return;
            }
            Editing=TooLarge=false;
            Digits={};
            Input.Reset();
            Layout();
            return;
        }
        if (What==Choice::NextPlace && Places.Num()>1)
        {
            PlaceIndex=(PlaceIndex+1)%Places.Num();
            Layout();
            Selected=Choice::NextPlace;
            return;
        }
        if (What==Choice::OpenPlace && Places.IsValidIndex(PlaceIndex))
        {
            const auto Place=FSurveyPlace::Read(PlacesFolder()/Places[PlaceIndex]);
            if (Place.IsSet()) Request(TOptional<uint32>(Place->World.Seed),Place);
            else {Summary=TEXT("This saved view is damaged or from a different edition."); Layout();}
            return;
        }
        if (What==Choice::Reveal) {Revealed=!Revealed;Layout();return;}
        if (What==Choice::EnterSeed) {Editing=true;Layout();return;}
        if (What==Choice::Back || What==Choice::Saved)
        {
            Drop(true);
            if (What==Choice::Saved && Actions.Saved) Actions.Saved();
            else if (Actions.Back) Actions.Back();
            return;
        }
        if (What==Choice::Walk && Actions.Walk && Actions.Advance && Actions.LeaveWalk)
        {
            auto* Island=Owner->Island();
            if (Island && Map && Receipt.Valid() && Actions.Walk(Sheet.Ticket,Receipt,*Player.Get(),*Island,SavedPlace))
            {
                Walking=true;
                Preparing=bool(Actions.PrepareWalk);
                if (Preparing)
                {
                    ++LayoutId;
                    Readout=TEXT("Checking footing");
                    const FFieldInk Ink(*Owner);
                    ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(12)
                    [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                        [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                            .BorderBackgroundColor(Ink.Deep.CopyWithNewOpacity(.96f)).Padding(20)
                            [ SNew(SVerticalBox)
                            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                                [ SNew(SBox).WidthOverride(440).HeightOverride(440)[Map.ToSharedRef()] ]
                            +SVerticalBox::Slot().AutoHeight().Padding(0,14,0,4).HAlign(HAlign_Center)
                                [ SNew(STextBlock).ColorAndOpacity(Ink.Ivory).Font(FCoreStyle::GetDefaultFontStyle("Bold",14))
                                    .Text_Lambda([this]{return FText::FromString(Readout);}) ]
                            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                                [ SNew(STextBlock).ColorAndOpacity(Ink.Brass).Font(FCoreStyle::GetDefaultFontStyle("Regular",12))
                                    .Text(FText::FromString(TEXT("Esc / B   Cancel and return to map"))) ]
                            ] ] ];
                }
                else ShowWalk();
                FSlateApplication::Get().SetKeyboardFocus(SharedThis(this));
            }
            else { Summary=TEXT("This ground could not be opened. Choose another landscape."); Layout(); }
            return;
        }
        if (What==Choice::Roll) {Request();return;}
        if (What!=Choice::Begin || !CanLeave()) return;
        if (Actions.Survey) {StartSurvey();return;}
        if (Map && Actions.Start)
        {
            const uint64 Ticket=Sheet.Take(Sheet.Generation);
            if (Ticket) Actions.Start(Ticket);
        }
    }
    void ShowWalk()
    {
        Readout=TEXT("Terrain survey");
        ++LayoutId;
        const FFieldInk Ink(*Owner);
        ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(10,20)
        [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(Ink.Deep.CopyWithNewOpacity(.86f)).Padding(20,10)
                [ SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                        [ SNew(STextBlock).ColorAndOpacity(Ink.Ivory).Font(FCoreStyle::GetDefaultFontStyle("Bold",14))
                            .Text_Lambda([this]{return FText::FromString(Readout);}) ]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)
                        [ SNew(STextBlock).ColorAndOpacity(Ink.Brass).Font(FCoreStyle::GetDefaultFontStyle("Regular",12))
                            .Text_Lambda([this]{
                                FString Keys=TEXT("WASD / LS   Walk      Drag RMB / Arrows / RS   Look      ");
                                if (Exploring) Keys+=TEXT("V / RS click   View      E / A   Survey      ");
                                else
                                {
                                    Keys+=TEXT("Space / Y   View      ");
                                    if (Actions.Expedition && !High) Keys+=TEXT("E / A   On foot      ");
                                }
                                return FText::FromString(Keys+TEXT("O / RB   Photo      K / D-pad up   Save view      Esc / B   Map"));
                            }) ]
                ] ] ];
    }
    void Step(int Direction)
    {
        if (Order.Num()) Selected=Order[(Order.IndexOfByKey(Selected)+Order.Num()+Direction)%Order.Num()];
    }
    void Layout()
    {
        if (!Live()) return;
        const uint64 Page=++LayoutId;
        const FFieldInk Ink(*Owner);
        const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        const auto* Flat=&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
        const auto Font=[&](FName Face,int Points)
        {
            return FCoreStyle::GetDefaultFontStyle(Face,FMath::RoundToInt(Points*FMath::Clamp(Ink.Scale,.9f,1.3f)));
        };
        const auto Label=[&](const FString& Text,int Size,FLinearColor Colour,float Wrap=0.f)
        {
            return SNew(STextBlock).Font(Font("Regular",Size)).ColorAndOpacity(Colour).WrapTextAt(Wrap)
                .Text(FText::FromString(Text));
        };
        const auto Chart=SNew(SOverlay);
        if (Editing)
        {
            const auto Pad=SNew(SUniformGridPanel).SlotPadding(FMargin(3));
            for (int D=0;D<10;++D)
            {
                const Choice What=Choice(int(Choice::Digit0)+D);
                Pad->AddSlot(D%5,D/5)
                    [ SNew(SBox).WidthOverride(65).HeightOverride(60)
                        [ SNew(SButton).ButtonStyle(Flat).IsFocusable(false).ContentPadding(0)
                            .OnClicked_Lambda([this,What,Page]{Choose(What,Page);return FReply::Handled();})
                            [ SNew(SBorder).BorderImage(White).HAlign(HAlign_Center).VAlign(VAlign_Center)
                                .BorderBackgroundColor_Lambda([this,What,Ink]{
                                    return Selected==What ? Ink.Brass : Ink.Pine;
                                })
                                [ SNew(STextBlock).Font(Font("Bold",18))
                                    .ColorAndOpacity_Lambda([this,What,Ink]{
                                        return FSlateColor(Selected==What ? Ink.Deep : Ink.Ivory);
                                    }).Text(FText::AsNumber(D)) ] ] ] ];
            }
            Chart->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
                [ SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                        [Label(TEXT("WORLD SEED"),12,Ink.Brass)]
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,8,0,26)
                        [Label(Input.IsEmpty() ? FString(TEXT("—")) : Input,26,Ink.Ivory)]
                    +SVerticalBox::Slot().AutoHeight()[Pad] ];
        }
        else if (Map)
        {
            Chart->AddSlot()[Map.ToSharedRef()];
            Chart->AddSlot()[SNew(SSurveyFrame,Spawn,Ink).Visibility(EVisibility::HitTestInvisible)];
        }
        else
        {
            Chart->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
                [ SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[SNew(SHeadland,Ink.Brass)]
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                        [Label(Sheet.State==Stage::Loading ? TEXT("Preparing map") : TEXT("No preview"),12,Ink.Ivory)] ];
        }
        const auto Relief=SNew(SVerticalBox);
        if (!Editing && Map && Skyline.Num()==36)
        {
            Relief->AddSlot().AutoHeight().Padding(0,4,0,0)
                [Label(TEXT("Terrain at arrival     /     North clockwise"),11,Ink.Mist)];
            Relief->AddSlot().AutoHeight()[SNew(SArrivalRelief,Skyline,Ink).Visibility(EVisibility::HitTestInvisible)];
            const auto Bearings=SNew(SHorizontalBox);
            for (const TCHAR* Name:{TEXT("N"),TEXT("E"),TEXT("S"),TEXT("W")})
                Bearings->AddSlot().FillWidth(1.f).HAlign(HAlign_Left)[Label(Name,10,Ink.Mist)];
            Bearings->AddSlot().AutoWidth()[Label(TEXT("N"),10,Ink.Mist)];
            Relief->AddSlot().AutoHeight()[Bearings];
        }
        const auto Options=SNew(SVerticalBox);
        const auto Prior=Selected;
        Order.Reset();
        Selected=Choice::Back;
        const FVector2D OpenCursor=FSlateApplication::Get().GetCursorPos();
        const auto Add=[&](Choice What,const FString& Name)
        {
            Order.Add(What);
            Options->AddSlot().AutoHeight().Padding(0,3)
                [ SNew(SBox).HeightOverride(44)
                    [ SNew(SButton).ButtonStyle(Flat).IsFocusable(false)
                        .ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
                        .IsEnabled(What!=Choice::UseSeed || !TooLarge)
                        .OnHovered_Lambda([this,What,Page,OpenCursor]{
                            if (LayoutId==Page && !FSlateApplication::Get().GetCursorPos().Equals(OpenCursor,1.)) Selected=What;
                        })
                        .OnClicked_Lambda([this,What,Page]{ Choose(What,Page); return FReply::Handled(); })
                        [ SNew(SBorder).BorderImage(White).Padding(2)
                            .BorderBackgroundColor_Lambda([this,What,Ink]{
                                return Selected==What ? Ink.Brass : Ink.Mist.CopyWithNewOpacity(.24f);
                            })
                            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Pine)
                                .Padding(FMargin(14,0)).VAlign(VAlign_Center)
                                [ SNew(STextBlock).Font(Font("Bold",13)).ColorAndOpacity(Ink.Ivory)
                                    .Text_Lambda([this,What,Name]{
                                        return FText::FromString((Selected==What ? FString(TEXT("›   ")) : FString())+Name);
                                    }) ] ] ] ] ];
        };
        // A completed request never moves keyboard focus onto an action
        // that can leave the current world.
        if (Editing)
        {
            Add(Choice::Back,TEXT("Back to survey"));
            Add(Choice::Erase,TEXT("Erase last digit"));
            if (Digits.Count) Add(Choice::UseSeed,TEXT("Preview this seed"));
            for (int I=0;I<10;++I) Order.Add(Choice(int(Choice::Digit0)+I));
            if (Order.Contains(Prior)) Selected=Prior;
        }
        else if (!Travelling)
        {
            Add(Choice::Back,TEXT("Back"));
            if (CanLeave()) Add(Choice::Begin,Actions.Survey ? TEXT("Create world and travel") : TEXT("Start and save arrival"));
            if (Sheet.State!=Stage::Loading && (Surveying() || (Actions.Request && Actions.Cancel && Actions.Start)))
            {
                Add(Choice::Roll,Map ? TEXT("Another landscape") : TEXT("Try again"));
                if (Surveying())
                {
                    if (Receipt.Valid()) Add(Choice::Reveal,Revealed ? TEXT("Hide seed") : TEXT("Show seed"));
                    Add(Choice::EnterSeed,TEXT("Enter a seed"));
                }
            }
            if (Map && Receipt.Valid() && Actions.Walk && Actions.Advance && Actions.LeaveWalk)
                Add(Choice::Walk,SavedPlace.IsSet() ? TEXT("Return to saved view") : TEXT("Walk the terrain"));
            if (Sheet.State!=Stage::Loading && Places.IsValidIndex(PlaceIndex))
            {
                const auto& Name=Places[PlaceIndex];
                Add(Choice::OpenPlace,FString::Printf(TEXT("Open view   %s-%s-%s   %s:%s:%s UTC"),
                    *Name.Left(4),*Name.Mid(4,2),*Name.Mid(6,2),*Name.Mid(9,2),*Name.Mid(11,2),*Name.Mid(13,2)));
                if (Places.Num()>1) Add(Choice::NextPlace,FString::Printf(TEXT("Next view   %d / %d"),PlaceIndex+1,Places.Num()));
            }
            if (Actions.Saved) Add(Choice::Saved,TEXT("Saved journeys"));
            else if (Actions.NoSavedJourneys)
                Options->AddSlot().AutoHeight().Padding(0,8,0,0)[Label(TEXT("No saved journeys yet"),11,Ink.Mist)];
        }
        FString Caption=Editing ? FString(TEXT("Type a number or choose digits on the keypad.")) :
            Map ? FString(TEXT("North up     128 m scale")) : FString(TEXT("Your current journey is unchanged."));
        if (!Editing && Map && Spawn.IsSet()) Caption+=TEXT("     Diamond marks arrival");
        if (!Editing && Revealed && Receipt.Valid())
            Caption+=FString::Printf(TEXT("\nSeed   %u"),Receipt.Seed);
        const FString Head=Editing ? FString(TEXT("Choose a landscape")) : Title;
        const FString Info=Editing ? (TooLarge ? FString(TEXT("That seed is too large. Erase a digit and try again.")) :
            FString(TEXT("Enter a number from 0 to 4294967295. Matching seeds recreate geography within the same edition."))) : Summary;
        const FString Notice=Editing ? FString(TEXT("Previewing a seed does not create a save.")) :
            Travelling ? FString(TEXT("Waiting for the world to open…")) :
            Map && Actions.Survey && !CanLeave() ? FString(Spawn.IsSet() ?
                TEXT("Preview only. World creation is unavailable.") : Actions.Walk ? TEXT("Explore on dry ground. Save a viewpoint with K. Your character and journey stay at home.") : TEXT("Preview only. You can compare landscapes here. Travel is unavailable.")) :
            CanLeave() ? FString(TEXT("Leaving will discard unsaved progress. Earlier saves stay in your journal.")) :
                FString(TEXT("Earlier saves stay in your journal."));
        const auto Columns=SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [ SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()
                        [SNew(SBox).WidthOverride(424).HeightOverride(424)
                            [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Brass).Padding(2)
                                [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Deep).Padding(0)[Chart]]]]
                    +SVerticalBox::Slot().AutoHeight().Padding(4,10,0,0)[Label(Caption,11,Ink.Mist,408.f)] ]
            +SHorizontalBox::Slot().Padding(32,0,0,0).VAlign(VAlign_Center)
                [ SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[Label(TEXT("NEW WORLD     /     TERRAIN SURVEY"),11,Ink.Brass)]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,6,0,10)
                        [SNew(SBox).HeightOverride(50)
                            [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                                .HAlign(HAlign_Left)
                                [SNew(STextBlock).Font(Font("Light",27)).ColorAndOpacity(Ink.Ivory)
                                    .Text(FText::FromString(Head))]]]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
                        [Label(Info,13,Ink.Ivory,390.f)]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,Skyline.IsEmpty() ? 0.f : 8.f)[Relief]
                    +SVerticalBox::Slot().AutoHeight()[Options]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)
                        [Label(Notice,12,Ink.Mist,390.f)] ];
        ChildSlot
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Deep.CopyWithNewOpacity(.65f)).Padding(16)
                [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                    [ SNew(SBox).WidthOverride(916)
                        [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Deep).Padding(28)
                            [ SNew(SVerticalBox)
                                +SVerticalBox::Slot().AutoHeight()[Columns]
                                +SVerticalBox::Slot().AutoHeight().Padding(0,20,0,0)
                                    [Label(TEXT("Arrows / D-pad   Browse         Enter / A   Select         Esc / B   Back"),11,Ink.Brass)] ] ] ] ] ];
    }
public:
    SLATE_BEGIN_ARGS(SWorldPreview) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FWayfinderSession> Session,FWorldActions In)
    {
        Owner=Session;
        HUD=Session->HUD;
        Player=Session->PC;
        Actions=MoveTemp(In);
        RefreshPlaces();
        Request();
    }
    ~SWorldPreview() override { Drop(true); }
    bool SupportsKeyboardFocus() const override { return true; }
    void Tick(const FGeometry&,const double,const float Seconds) override
    {
        if (Sheet.State!=Stage::Closed && !Live())
        {
            Drop(true);
            ChildSlot[SNullWidget::NullWidget];
            if (Actions.Back) Actions.Back();
        }
        else if (Walking)
        {
            if (Preparing)
            {
                bool Ready=false;
                if (!Actions.PrepareWalk(Readout,Ready))
                {
                    EndWalk();
                    Summary=TEXT("This ground could not be opened. Choose another landscape.");
                    Layout();
                }
                else if (Ready)
                {
                    Preparing=false;
                    ShowWalk();
                    // This subtree was swapped after Slate's layout pass.
                    const float Scale=GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale();
                    SlatePrepass(Scale>0.f ? Scale : 1.f);
                }
                return;
            }
            auto Axis=[&](const FKey& Pos,const FKey& Neg){ return double(Held.Contains(Pos))-double(Held.Contains(Neg)); };
            const FVector2D Move=MoveAxis+FVector2D(Axis(EKeys::W,EKeys::S),Axis(EKeys::D,EKeys::A));
            const FVector2D Turn=LookAxis+FVector2D(Axis(EKeys::Right,EKeys::Left),Axis(EKeys::Up,EKeys::Down));
            const FVector2D Drag=Mouse;
            Mouse=FVector2D::ZeroVector;
            if (!Actions.Advance(Move,Turn,Drag,Seconds,High,ChangeSite,VisitSpruce,Readout)) {EndWalk();Layout();}
            else UpdatePhoto();
            ChangeSite=VisitSpruce=false;
        }
    }
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& Event) override
    {
        if (!Walking || Preparing || Event.GetEffectingButton()!=EKeys::RightMouseButton)
            return FReply::Unhandled();
        Dragging=true;
        return FReply::Handled().UseHighPrecisionMouseMovement(SharedThis(this));
    }
    FReply OnMouseMove(const FGeometry&,const FPointerEvent& Event) override
    {
        if (!Dragging || !HasMouseCapture()) return FReply::Unhandled();
        if (!Event.IsMouseButtonDown(EKeys::RightMouseButton))
        {
            Dragging=false;
            return FReply::Handled().ReleaseMouseCapture();
        }
        const FVector2D Delta=Event.GetCursorDelta();
        if (!Delta.ContainsNaN()) Mouse+=Delta;
        return FReply::Handled();
    }
    FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& Event) override
    {
        if (!Dragging || Event.GetEffectingButton()!=EKeys::RightMouseButton) return FReply::Unhandled();
        Dragging=false;
        return FReply::Handled().ReleaseMouseCapture();
    }
    void OnMouseCaptureLost(const FCaptureLostEvent&) override { Dragging=false; }
    FCursorReply OnCursorQuery(const FGeometry&,const FPointerEvent&) const override
    {
        return Dragging ? FCursorReply::Cursor(EMouseCursor::None) : FCursorReply::Unhandled();
    }
    void OnFocusLost(const FFocusEvent&) override
    {
        StopLooking();
        Held.Reset();
        VisitSpruce=ChangeSite=Shutter=false;
        MoveAxis=LookAxis=FVector2D::ZeroVector;
    }
    FReply OnKeyUp(const FGeometry&,const FKeyEvent& Event) override
    {
        Held.Remove(Event.GetKey());
        return FReply::Handled();
    }
    FReply OnKeyChar(const FGeometry&,const FCharacterEvent& Event) override
    {
        const auto Key=Event.GetCharacter();
        if (Editing && Key>='0' && Key<='9' && !Event.IsControlDown() && !Event.IsAltDown())
            Digit(int(Key-'0'),true);
        return FReply::Handled();
    }
    FReply OnKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        const auto K=Event.GetKey();
        if (Walking)
        {
            if (!Event.IsRepeat())
            {
                if (K==EKeys::Escape || K==EKeys::F10 || K==EKeys::Gamepad_FaceButton_Right || K==EKeys::Gamepad_Special_Right)
                {
                    EndWalk();
                    Layout();
                }
                else if (Preparing) return FReply::Handled();
                else if (K==EKeys::K || K==EKeys::Gamepad_DPad_Up) KeepView();
                else if (K==EKeys::O || K==EKeys::Gamepad_RightShoulder) Shutter=true;
                else if (Actions.Expedition && !High && (K==EKeys::E || K==EKeys::Gamepad_FaceButton_Bottom))
                {
                    ChangeSite=VisitSpruce=false;
                    Held.Reset();
                    MoveAxis=LookAxis=FVector2D::ZeroVector;
                    const bool Was=Exploring;
                    Exploring=Actions.Expedition(!Was);
                    if (!Was && !Exploring)
                    {
                        PhotoNotice=TEXT("Stand still on clear, dry ground before going on foot");
                        PhotoUntil=FPlatformTime::Seconds()+3.;
                    }
                }
                else if (Exploring && (K==EKeys::V || K==EKeys::Gamepad_RightThumbstick)) Player->ToggleView();
                else if (Exploring) Held.Add(K);
                else if (K==EKeys::SpaceBar || K==EKeys::Gamepad_FaceButton_Top) High=!High;
                else if (K==EKeys::F || K==EKeys::Gamepad_FaceButton_Left) ChangeSite=true;
                else if (K==EKeys::T || K==EKeys::Gamepad_LeftShoulder)
                {
                    VisitSpruce=true;
                    High=false;
                }
                else Held.Add(K);
            }
            return FReply::Handled();
        }
        if (Editing && Selected>=Choice::Digit0 &&
            (K==EKeys::Up || K==EKeys::Gamepad_DPad_Up || K==EKeys::Down || K==EKeys::Gamepad_DPad_Down))
        {
            const int D=int(Selected)-int(Choice::Digit0);
            const int Next=D+((K==EKeys::Up || K==EKeys::Gamepad_DPad_Up) ? -5 : 5);
            Selected=Next<0 || Next>9 ? (Order.Contains(Choice::UseSeed) ? Choice::UseSeed : Choice::Back) :
                Choice(int(Choice::Digit0)+Next);
        }
        else if (Editing && K==EKeys::BackSpace) Choose(Choice::Erase,LayoutId);
        else if (K==EKeys::Up || K==EKeys::Left || K==EKeys::Gamepad_DPad_Up || K==EKeys::Gamepad_DPad_Left ||
            (K==EKeys::Tab && Event.IsShiftDown())) Step(-1);
        else if (K==EKeys::Down || K==EKeys::Right || K==EKeys::Tab ||
            K==EKeys::Gamepad_DPad_Down || K==EKeys::Gamepad_DPad_Right) Step(1);
        else if (!Event.IsRepeat())
        {
            if (K==EKeys::Enter || K==EKeys::SpaceBar || K==EKeys::Gamepad_FaceButton_Bottom)
                Choose(Selected,LayoutId);
            if (K==EKeys::Escape || K==EKeys::F10 || K==EKeys::Gamepad_FaceButton_Right || K==EKeys::Gamepad_Special_Right)
                Choose(Choice::Back,LayoutId);
        }
        return FReply::Handled();
    }
    FReply OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent& Event) override
    {
        if (Walking)
        {
            const FKey K=Event.GetKey();
            if (Preparing) return FReply::Handled();
            const float V=FMath::Abs(Event.GetAnalogValue())>.22f ? Event.GetAnalogValue() : 0.f;
            if (K==EKeys::Gamepad_LeftY) MoveAxis.X=V;
            if (K==EKeys::Gamepad_LeftX) MoveAxis.Y=V;
            if (K==EKeys::Gamepad_RightX) LookAxis.X=V;
            if (K==EKeys::Gamepad_RightY) LookAxis.Y=V;
            return FReply::Handled();
        }
        if (Event.GetKey()==EKeys::Gamepad_LeftY)
        {
            const float Axis=Event.GetAnalogValue();
            if (FMath::Abs(Axis)<.3f) Stick=false;
            if (!Stick && FMath::Abs(Axis)>.68f) { Step(Axis>0 ? -1 : 1); Stick=true; }
        }
        return FReply::Handled();
    }
};
TSharedRef<SWidget> WorldPreview(TSharedRef<FWayfinderSession> Session,FWorldActions Actions)
{
    return SNew(SWorldPreview,Session,MoveTemp(Actions));
}
}
