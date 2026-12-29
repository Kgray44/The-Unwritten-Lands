#include "WayfinderMenu.h"
#include "../Aether/Riverbank.h"
#include "WayfinderII/FieldInk.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Async/Async.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Input/SEditableTextBox.h"

namespace FieldJournal
{
static FLinearColor Colour(uint8 R,uint8 G,uint8 B)
{
    return FLinearColor::FromSRGBColor(FColor(R,G,B));
}

// A compass card with the actual view bearing. No world texture or capture.
class SBearing final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SBearing) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,float InBearing,FLinearColor InInk,FLinearColor InNeedle)
    { Bearing=InBearing; Ink=InInk; Needle=InNeedle; }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(168,168); }
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const auto C=FVector2f(G.GetLocalSize())*.5f;
        auto At=[C](float D,float Radius){
            const float A=FMath::DegreesToRadians(D);
            return C+FVector2f(FMath::Sin(A),-FMath::Cos(A))*Radius;
        };
        auto Line=[&](TArray<FVector2f> Points,FLinearColor Colour,float Width){
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Points),
                ESlateDrawEffect::None,Colour*Style.GetColorAndOpacityTint(),true,Width);
        };
        TArray<FVector2f> Circle;
        for (int32 I=0;I<=72;++I)
        {
            Circle.Add(At(5.f*I,70));
            if (I<72) Line({At(5.f*I,70),At(5.f*I,I%9 ? (I%3 ? 67.f : 62.f) : 55.f)},Ink,I%9 ? .8f : 1.8f);
        }
        Line(MoveTemp(Circle),Ink,1.f);
        Line({At(Bearing+180,48),C},Ink,2.f);
        Line({At(Bearing-90,6),At(Bearing,61),At(Bearing+90,6),At(Bearing-90,6)},Needle,2.4f);
        Line({C,At(Bearing,56)},Needle,3.f);
        Line({At(-9,78),At(0,82),At(9,78)},Needle,2.f);
        return Layer;
    }
private:
    float Bearing=0;
    FLinearColor Ink,Needle;
};

static FString ReadLatest(const FString& Folder,const FString& Leaf)
{
    if (Leaf.IsEmpty()) return {};
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*(Folder/Leaf)));
    if (!Reader || Reader->TotalSize()<=0 || Reader->TotalSize()>1024) return {};
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(Reader->TotalSize());
    Reader->Serialize(Bytes.GetData(),Bytes.Num());
    if (Reader->IsError()) return {};
    FString Text;
    FFileHelper::BufferToString(Text,Bytes.GetData(),Bytes.Num());
    if (Text.Len()>180 || Text.Contains(TEXT("\n")) || Text.Contains(TEXT("\r"))) return {};
    return Text;
}
}

void SWayfinderMenu::CancelRead()
{
    if (ReadCancel) ReadCancel->store(true);
    ReadCancel.Reset();
}

void SWayfinderMenu::ReadNotes()
{
    if (NotesReady || ReadCancel) return;
    const FString Folder=Session->Preferences->Directory()/TEXT("Notes-v1");
    ReadCancel=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
    const TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
    Async(EAsyncExecution::ThreadPool,[Folder,Weak,Stop=ReadCancel,Version=Generation]{
        TArray<FString> Names;
        constexpr int32 Limit=32768;
        auto Sort=[&]{
            Names.Sort([](const FString& A,const FString& B){ return A>B; });
            if (Names.Num()>Limit) Names.SetNum(Limit,EAllowShrinking::No);
        };
        bool Limited=false;
        IFileManager::Get().IterateDirectory(*Folder,[&](const TCHAR* Path,bool Directory){
            if (Stop->load()) return false;
            if (Directory) return true;
            FString Leaf=FPaths::GetCleanFilename(Path);
            if (Leaf.StartsWith(TEXT("Note_")) && Leaf.EndsWith(TEXT(".txt")))
            {
                Names.Add(MoveTemp(Leaf));
                if (Names.Num()>Limit) Limited=true;
                if (Names.Num()>=Limit*2) Sort();
            }
            return true;
        });
        if (Stop->load()) return;
        Sort();
        FString Last=Names.IsEmpty() ? FString() : FieldJournal::ReadLatest(Folder,Names[0]);
        TArray<int32> Wildlife,Weather;
        for (int32 I=0;I<Names.Num();++I)
        {
            if (Stop->load()) return;
            if (Names[I].EndsWith(TEXT(".wildlife.txt"))) Wildlife.Add(I);
            else if (Names[I].EndsWith(TEXT(".conditions.txt"))) Weather.Add(I);
        }
        AsyncTask(ENamedThreads::GameThread,[Weak,Stop,Version,Limited,Last=MoveTemp(Last),Names=MoveTemp(Names),
            Wildlife=MoveTemp(Wildlife),Weather=MoveTemp(Weather)]() mutable {
            auto Menu=Weak.Pin();
            if (!Menu || Stop->load() || Menu->Generation!=Version || !Menu->Session->HUD.IsValid() ||
                !Menu->Session->HUD->IsFieldMenuOpen()) return;
            Menu->ReadCancel.Reset();
            Menu->NoteFiles=MoveTemp(Names);
            Menu->Sightings=MoveTemp(Wildlife);
            Menu->Conditions=MoveTemp(Weather);
            Menu->Latest=MoveTemp(Last);
            Menu->NotesReady=true;
            Menu->LimitedNotes=Limited;
            Menu->Show(Menu->Page,Menu->Page==EFieldPage::Notes ? 0 : Menu->Focus);
        });
    });
}

void SWayfinderMenu::Journal()
{
    using namespace FieldJournal;
    auto* PC=Session->PC.Get();
    auto* Island=Session->Island();
    if (!Session->Preferences.IsValid() || !Island || !Session->IsReady() || !PC->PlayerCameraManager) return;
    const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
    const auto Sample=Island->SampleEnvironment(View.Location);
    if (!Sample.bValid) return;
    const int32 Bearing=FMath::RoundToInt(FRotator::ClampAxis(View.Rotation.Yaw))%360;
    const TCHAR* Points[]={TEXT("North"),TEXT("Northeast"),TEXT("East"),TEXT("Southeast"),
        TEXT("South"),TEXT("Southwest"),TEXT("West"),TEXT("Northwest")};
    const FString Wind=FString::Printf(TEXT("Wind   %.1f m/s"),Sample.Wind.Size());
    const FString Rain=FString::Printf(TEXT("Rain intensity   %.0f%%"),Sample.Rain*100.f);
    const FString Angle=FString::Printf(TEXT("%03d°    %s"),Bearing,Points[((Bearing+22)/45)%8]);
    const FString Observation=FString::Printf(TEXT("Windward   ·   %03d°   ·   Wind %.1f m/s   ·   Rain %.0f%%"),Bearing,Sample.Wind.Size(),Sample.Rain*100.f);
    Add(TEXT("Record conditions"),[this,Observation]{
        DraftNote=Observation;
        NoteError.Reset();
        Show(EFieldPage::Write);
        Choose(0);
    });
    Rows.Last().Hint=TEXT("Start a private field note with the bearing, wind and rain shown here.");
    ReadNotes();
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const bool Contrast=Session->Preferences->Options.HighContrast;
    const WayfinderII::FFieldInk Palette(*Session);
    const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("LegacyJournal"));
    const auto Paper=Classic && !Contrast ? Colour(242,232,205) : Contrast ? Palette.Deep : Colour(25,48,50);
    const auto Ink=Classic && !Contrast ? Colour(27,56,59) : Palette.Ivory;
    const auto Rust=Classic && !Contrast ? Colour(132,61,37) : Palette.Brass;
    auto Words=[&](FString S,FName Face,int32 Size,FLinearColor Tint,int32 Tracking=0){
        auto Type=FCoreStyle::GetDefaultFontStyle(Face,FMath::RoundToInt(Size*(Classic ? 1.f : Palette.Scale)));
        Type.LetterSpacing=Tracking;
        return SNew(STextBlock).Text(FText::FromString(S)).ColorAndOpacity(Tint).Font(Type)
            .WrapTextAt(516).LineHeightPercentage(1.12f);
    };
    auto Rule=[&](){
        return SNew(SBox).HeightOverride(1)
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.CopyWithNewOpacity(.36f)).Padding(0) ];
    };
    const FString Date=FDateTime::UtcNow().ToString(TEXT("%d   /   %m   /   %Y      %H:%M UTC"));
    const int32 Heading=FMath::RoundToInt(FRotator::ClampAxis(
        FMath::RadiansToDegrees(FMath::Atan2(Sample.Wind.Y,Sample.Wind.X))))%360;
    const FString Direction=Sample.Wind.Size()<.05 ? FString(TEXT("Calm")) :
        FString::Printf(TEXT("towards %s"),Points[((Heading+22)/45)%8]);
    Folio=SNew(SBorder).BorderImage(White).BorderBackgroundColor(Palette.Brass.CopyWithNewOpacity(.55f)).Padding(FMargin(2,0,0,0))
        [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Paper).Padding(FMargin(46,40))
            [ SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [ SNew(SHorizontalBox)
                    + SHorizontalBox::Slot()[ Words(TEXT("WINDWARD"),"Bold",12,Rust,185) ]
                    + SHorizontalBox::Slot().AutoWidth()[ Words(Date,"Regular",12,Ink,40) ] ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,13)[ Rule() ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,8,0,15)
                [ Words(TEXT("Field observations"),"Light",30,Ink) ]
                + SVerticalBox::Slot().AutoHeight()
                [ SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().Padding(0,0,32,0)[ SNew(SBearing,float(Bearing),Ink,Rust) ]
                    + SHorizontalBox::Slot().VAlign(VAlign_Center)
                    [ SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()[ Words(Angle,"Bold",19,Rust) ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0,12,0,6)[ Words(Wind,"Regular",16,Ink) ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)[ Words(Direction,"Regular",13,Rust) ]
                        + SVerticalBox::Slot().AutoHeight()[ Words(Rain,"Regular",16,Ink) ] ] ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,20)[ Rule() ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)
                [ Words(Latest.IsEmpty() ? TEXT("FIELD NOTES") : TEXT("LATEST FIELD NOTE"),"Bold",11,Rust,150) ]
                + SVerticalBox::Slot()
                [ SNew(SScaleBox).HAlign(HAlign_Left).VAlign(VAlign_Top).Stretch(EStretch::ScaleToFit)
                    .StretchDirection(EStretchDirection::DownOnly)
                    [ Words(!NotesReady ? TEXT("Opening field notes…") :
                        Latest.IsEmpty() ? TEXT("Write your first entry in Field notes.") : Latest,"Italic",16,Ink) ] ]
                + SVerticalBox::Slot().AutoHeight()[ Rule() ]
                + SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)
                [ Words(TEXT("Readings at opening     ·     Notes from all journeys"),"Regular",12,Ink) ]
            ] ];
}

namespace FieldJournal
{
// First the waterline and an empty setting. Ink the seat and each
// fitting as the traveller learns them. The three lamp traces below
// share a five-minute time base and show the quoted power by height.
class SFirstSketch final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SFirstSketch) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,FLinearColor ColourIn,const FirstLight::FTrace& Study){
        Ink=ColourIn;Trace=Study;
    }
    FVector2D ComputeDesiredSize(float)const override{return FVector2D(400,Trace.CanStudy||Trace.WatchBound?166:94);}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                  int32 Layer,const FWidgetStyle& Style,bool)const override
    {
        const float Scale=FMath::Min(1.f,float(G.GetLocalSize().X)/400.f);
        auto Pen=[&](TArray<FVector2f> P,float Weight=1.3f){
            for(auto& V:P)V.X*=Scale;
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(P),
                ESlateDrawEffect::None,Ink*Style.GetColorAndOpacityTint(),true,Weight);
        };
        Pen({{3,63},{26,60},{49,64},{76,61},{91,63},{114,58}});
        Pen({{16,72},{45,71},{64,73},{93,69}},.8f);
        Pen({{39,26},{51,20},{61,23},{65,30},{55,35},{42,33},{39,26}},2.f);
        Pen({{123,45},{133,64},{155,64},{162,47},{155,42}});
        if(!Trace.HasSketch)return Layer;
        Pen({{129,43},{139,21},{148,18},{157,39},{146,55},{129,43}},Trace.HasCore?2.4f:1.f);
        Pen({{139,21},{145,43},{146,55},{151,36}},.8f);
        const int Fit=Trace.HasStaff?4:Trace.DryFit;
        Pen({{188,74},{227,70},{296,56},{346,46},{380,26}},Fit?2.7f:1.f);
        if(Fit>=2)Pen({{359,29},{376,17},{387,30},{369,42},{359,29}},2.f);
        if(Fit>=3)for(int I=0;I<7;++I){
            const float X=308.f+5.f*I,Y=54.f-I;
            Pen({{X-3,Y-7},{X+3,Y+6}},1.7f);
        }
        if(Fit>=4)Pen({{213,65},{257,58},{261,69},{216,78},{213,65}},2.f);
        for(int I=0;I<Trace.TrialTicks;++I){
            const float X=330.f+22.f*I;
            Pen({{X,65},{X+4,73},{X,81},{X-4,73},{X,65}},1.7f);
        }
        if(Trace.WatchBound){
            // The first strokes compare equal four-second windows. The
            // two lower steps share a four-minute axis, high then low.
            const float Span=158.f/FMath::Max(1,FMath::Max(Trace.WatchBright,Trace.WatchLow));
            Pen({{16,99},{178,99}},.65f);Pen({{204,99},{366,99}},.65f);
            if(Trace.WatchBright)Pen({{16,99},{16+Span*Trace.WatchBright,99}},3.f);
            if(Trace.WatchLow)Pen({{204,99},{204+Span*Trace.WatchLow,99}},3.f);
            for(int I=0;I<2;++I){
                const float Y=127.f+27.f*I;
                const float X=16.f+180.f*(I+1);
                Pen({{16,Y},{X,Y}},.6f);
                if(Trace.WatchLead[I]<0)continue;
                const float Bend=16.f+1.5f*Trace.WatchLead[I];
                if(Bend>16.f)Pen({{16,Y},{16,Y-18},{Bend,Y-18},{Bend,Y-6}},2.f);
                Pen({{Bend,Y-6},{X,Y-6},{X,Y}},1.7f);
            }
        }
        else if(Trace.CanStudy)for(int I=0;I<3;++I){
            const float Y=109.f+24.f*I;
            const float X=16.f+(I==0?72.f:I==1?144.f:360.f);
            const float H=17.f*Trace.Fuel[I]/FMath::Max(1,Trace.FirstWatts);
            Pen({{16,Y},{376,Y}},.55f);
            if(H>0)Pen({{16,Y},{16,Y-H},{X,Y-H},{X,Y}},2.f);
        }
        return Layer;
    }
private:
    FLinearColor Ink;
    FirstLight::FTrace Trace;
};
// Three cloth ends in the page margin. The raised, double-stitched
// ribbon is also named in text for readers using high contrast.
class SFieldRibbons final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SFieldRibbons) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,FLinearColor ColourIn,const FirstLight::FTrace& Study){
        Ink=ColourIn;Selected=Study.RibbonSlot;
        for(int32 I=0;I<3;++I)Kinds[I]=Study.RibbonKinds[I];
    }
    FVector2D ComputeDesiredSize(float)const override{return FVector2D(300,60);}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                  int32 Layer,const FWidgetStyle& Style,bool)const override
    {
        const float Span=float(G.GetLocalSize().X)/3.f;
        for(int32 I=0;I<3;++I){
            const float X=Span*(I+.5f),Y=Selected==I+1?23.f:29.f;
            auto Draw=[&](TArray<FVector2f> P,float Width=1.5f){
                for(auto& V:P){V.X+=X;V.Y+=Y;}
                FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(P),
                    ESlateDrawEffect::None,Ink*Style.GetColorAndOpacityTint(),true,Width);
            };
            Draw({{-20,-19},{-18,24},{0,15},{18,24},{20,-19},{-20,-19}},Kinds[I]?1.6f:.6f);
            if(Selected==I+1)Draw({{-15,17},{0,10},{15,17}},2.f);
            switch(Kinds[I]){
                case 1: Draw({{0,-14},{3,-6},{11,-3},{3,0},{0,7},{-3,0},{-11,-3},{-3,-6},{0,-14}});break;
                case 2: Draw({{0,-14},{-7,-4},{-8,2},{-4,6},{3,6},{8,1},{7,-4},{0,-14}});break;
                case 3: Draw({{-9,6},{-9,-5},{-5,-11},{0,-13},{6,-10},{9,-5},{9,6}});break;
                case 4: Draw({{-13,-4},{6,-4},{9,-8},{7,-12},{3,-12},{1,-10}});
                    Draw({{-10,0},{8,0},{12,3},{9,7},{4,6}});break;
                default: Draw({{-6,-3},{6,-3}},.8f);
            }
            for(int32 J=0;J<=I;++J){
                const float Mark=5.f*J-2.5f*I;
                Draw({{Mark,24},{Mark,28}});
            }
        }
        return Layer;
    }
private:
    FLinearColor Ink;
    int32 Selected=0,Kinds[3]{};
};
class SCrystalPlate final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SCrystalPlate) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,FLinearColor ColourIn,FirstLight::FTrace Samples){Ink=ColourIn;Trace=MoveTemp(Samples);}
    FVector2D ComputeDesiredSize(float)const override{return FVector2D(420,(Trace.Petals.IsEmpty()?94:274)+(Trace.KnowsPath?122:0)+(Trace.HasPool?156:0)+(Trace.ScoreSpan?128:0)+(Trace.HasStudy?150:0));}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool)const override
    {
        auto Stroke=[&](TArray<FVector2f> Points,float Width=1.4f){
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Points),
                ESlateDrawEffect::None,Ink*Style.GetColorAndOpacityTint(),true,Width);
        };
        if(!Trace.Reading.IsEmpty()){
            Stroke({{10,40},{410,40}},.5f);
            Stroke({{10,85},{410,85}},.5f);
            if(!Trace.Supply.IsEmpty()){Stroke(Trace.Supply,2.f);Stroke(Trace.Load);}
            return Layer;
        }
        if(Trace.HasStudy){
            const float Base=(Trace.Petals.IsEmpty()?94.f:274.f)+(Trace.KnowsPath?122.f:0.f)+
                (Trace.HasPool?156.f:0.f)+(Trace.ScoreSpan?128.f:0.f);
            // Depth sets the width of the etched wave. Exposure fills it.
            for(int I=0;I<9;++I){
                const float X=77.f+128.f*(I%3),Y=Base+24.f+47.f*(I/3);
                const int32 Dose=Trace.StudyDose[I],Depth=Trace.StudyDepth[I];
                if(!Depth){Stroke({{X-6,Y},{X+6,Y}},1.f);continue;}
                const float W=43.f*Depth/(Depth+12.f);
                Stroke({{X-W,Y},{X,Y-16},{X+W,Y},{X,Y+16},{X-W,Y}},.8f);
                for(int K=0;K<10&&K*140<Dose;++K){
                    const float D=K*3.f-13.5f;
                    const float Span=W*(1.f-FMath::Abs(D)/16.f);
                    Stroke({{X-Span,Y+D},{X,Y+D-1},{X+Span,Y+D}},Dose<500?.65f:1.7f);
                }
                if(Dose>1400)Stroke({{X-W-4,Y+16},{X+W+4,Y-16}},2.f);
            }
        }
        if(Trace.ScoreSpan>0){
            const float Y=(Trace.Petals.IsEmpty()?94.f:274.f)+(Trace.KnowsPath?122.f:0.f)+(Trace.HasPool?156.f:0.f);
            const float Step=384.f/Trace.ScoreSpan;
            Stroke({{14,Y+37},{398,Y+37}},.6f);
            Stroke({{14,Y+78},{398,Y+78}},.6f);
            Stroke({{14,Y+114},{398,Y+114}},.6f);
            for(int32 I=0;I<Trace.ScoreLanes.Num();++I){
                const auto Cue=Trace.ScoreLanes[I];
                const float X=14.f+Step*(I+.5f);
                if(Cue.X>0)Stroke({{X,Y+37},{X,Y+33-Cue.X}},2.8f);
                if(Cue.Y>0)Stroke({{X-2,Y+78},{X+2,Y+74-3*Cue.Y}},1.8f);
                using Mark=FirstLight::FTrace::EMark;
                const auto Sign=Trace.ScoreWater[I];
                if(Sign==Mark::Spire)Stroke({{X,Y+114},{X,Y+90},{X+2,Y+95}},1.6f);
                if(Sign==Mark::Fan)Stroke({{X-3,Y+98},{X,Y+114},{X+3,Y+98}},1.6f);
                if(Sign==Mark::Bell)Stroke({{X,Y+93},{X-3,Y+107},{X+3,Y+107},{X,Y+93}},1.6f);
                if(Sign==Mark::Leaf)Stroke({{X,Y+114},{X-3,Y+100},{X+3,Y+91},{X,Y+114}},1.6f);
                if(I==Trace.ScoreCursor)Stroke({{X-3,Y+1},{X,Y+4},{X+3,Y+1}},2.f);
            }
        }
        if(Trace.HasPool){
            const float Top=(Trace.Petals.IsEmpty()?94.f:274.f)+(Trace.KnowsPath?122.f:0.f);
            // Three rows of soundings. Line length marks relative depth.
            // A compass diamond follows the cursor even without colour.
            int32 Deep=1;
            for(int D:Trace.PoolDepth)Deep=FMath::Max(Deep,D);
            Stroke({{18,Top+4},{400,Top+4}},.65f);
            for(int I=0;I<9;++I){
                const float X=77.f+128.f*(I%3),Y=Top+26.f+46.f*(I/3);
                const float Span=42.f*Trace.PoolDepth[I]/Deep;
                if(Span>0.f)Stroke({{X-Span,Y+14},{X,Y+16},{X+Span,Y+14}},1.f);
                else Stroke({{X-4,Y-4},{X+4,Y+4},{X,Y},{X-4,Y+4},{X+4,Y-4}});
                if(Trace.StarCursor==I+1)
                    Stroke({{X-18,Y},{X,Y-14},{X+18,Y},{X,Y+14},{X-18,Y}},1.f);
                if(Trace.StarMask&(1<<I)){
                    const float R=Trace.StarPulse==I?12.f:8.f;
                    Stroke({{X,Y-R},{X+2,Y-2},{X+R,Y},{X+2,Y+2},{X,Y+R},
                            {X-2,Y+2},{X-R,Y},{X-2,Y-2},{X,Y-R}},1.8f);
                }
            }
        }
        if(Trace.KnowsPath){
            // Compare both jets at the same scale. The dashed lip is 20 cm up.
            const float Baseline=Trace.Petals.IsEmpty()?200.f:380.f;
            for(int Jet=0;Jet<2;++Jet){
                const float X=Jet?230.f:18.f;
                const float Apex=Jet?Trace.SpireCm:Trace.FanCm;
                TArray<FVector2f> Line;
                for(int K=0;K<=40;++K){
                    const float U=K/40.f;
                    Line.Add(FVector2f(X+148.f*U,Baseline-4.f*U*(1.f-U)*Apex));
                }
                Stroke(MoveTemp(Line),Trace.FlowMl==(Jet?100:200)?2.8f:1.f);
                for(int K=0;K<10;++K)
                    Stroke({{X+15*K,Baseline-20},{X+15*K+8,Baseline-20}},.65f);
                Stroke({{X,Baseline},{X+15,Baseline+6},{X+135,Baseline+6},{X+148,Baseline}});
            }
            for(int J=0;J<6;++J){
                const float Y=Baseline-14.f*J;
                Stroke({{195,Y},{214,Y}},Trace.SpringJ>=J+1?4.f:.6f);
            }
        }
        if(!Trace.Petals.IsEmpty()){
            // North-up sketch on the facing leaf. Fit only surveyed
            // points, keeping their true aspect and the brass origin.
            float Left=0,Right=0,Top=0,Bottom=0;
            for(auto P:Trace.Petals){
                Left=FMath::Min(Left,P.X);Right=FMath::Max(Right,P.X);
                Top=FMath::Min(Top,P.Y);Bottom=FMath::Max(Bottom,P.Y);
            }
            const float Scale=FMath::Min(320.f/FMath::Max(1.f,Right-Left),
                124.f/FMath::Max(1.f,Bottom-Top));
            const FVector2f Origin(197.f-(Left+Right)*Scale*.5f,181.f-(Top+Bottom)*Scale*.5f);
            auto Tip=Origin;
            Stroke({{15,102},{406,102}},.6f);
            Stroke({{388,145},{388,115},{381,132},{388,126},{395,132},{388,115}});
            Stroke({Origin+FVector2f(-7,0),Origin+FVector2f(0,-8),Origin+FVector2f(7,0),
                    Origin+FVector2f(0,8),Origin+FVector2f(-7,0)},2.f);
            for(int32 I=0;I<Trace.Petals.Num();++I){
                const FVector2f Next=Origin+Trace.Petals[I]*Scale;
                const auto Mid=(Tip+Next)*.5f;
                Stroke({Tip,Next},1.f);
                const FVector2f D=(Next-Tip).GetSafeNormal();
                const FVector2f Cross(-D.Y,D.X);
                Stroke({Mid+D*4.f+Cross*3.f,Mid-D*2.f,Mid+D*4.f-Cross*3.f},1.f);
                for(int J=0;J<5;++J){
                    const float A=J*1.25663706f;
                    const FVector2f V(FMath::Cos(A),FMath::Sin(A)),B(-V.Y,V.X);
                    Stroke({Next,Next+V*5.f+B*2.f,Next+V*8.f,Next+V*5.f-B*2.f,Next},.9f);
                }
                if(Trace.Departure>=0&&(I==0||I==Trace.Petals.Num()-1)){
                    const float W=I==Trace.Departure?2.5f:1.f;
                    Stroke({{Next.X-12,Next.Y+9},{Next.X-12,Next.Y-7},{Next.X,Next.Y-16},
                        {Next.X+12,Next.Y-7},{Next.X+12,Next.Y+9}},W);
                }
                if(I==Trace.GuidingPetal){
                    TArray<FVector2f> Halo;
                    for(int J=0;J<=32;++J)
                        Halo.Add(Next+FVector2f(FMath::Cos(J*.19634954f),FMath::Sin(J*.19634954f))*12.f);
                    Stroke(MoveTemp(Halo),2.f);
                }
                Tip=Next;
            }
        }
        if(Trace.WaterStudy){
            // A droplet, three rings in notebook order, and one new
            // pair of leaves for each irrigation accepted by the plot.
            Stroke({{14,52},{42,48},{64,52},{93,49},{126,55},{170,50},{212,52},{291,49},{320,52}},.8f);
            Stroke({{23,5},{18,20},{14,29},{16,35},{23,39},{30,34},{31,28},{23,5}});
            const int32 Highest=FMath::Max(1,FMath::Max3(Trace.EchoMJ[0],Trace.EchoMJ[1],Trace.EchoMJ[2]));
            for(int32 I=0;I<3;++I){
                const float Centre=83.f+92.f*I;
                const float Response=float(Trace.EchoMJ[I])/float(Highest);
                if(!Trace.EchoMJ[I]){
                    Stroke({{Centre-6,65},{Centre+6,65}},1.f);
                    continue;
                }
                for(int32 Band=1;Band<=3;++Band){
                    TArray<FVector2f> Ring;
                    const float Radius=Band*(6.f+7.f*Response);
                    for(int32 K=0;K<=40;++K){
                        const float A=K*.15707963f;
                        Ring.Emplace(Centre+Radius*FMath::Cos(A),56.f+Radius*.35f*FMath::Sin(A));
                    }
                    Stroke(MoveTemp(Ring),Band==1?2.f:.8f);
                }
                Stroke({{Centre,38},{Centre,38.f-30.f*Response}},2.f);
            }
            Stroke({{320,76},{351,66},{374,72},{409,70}},1.f);
            Stroke({{352,86},{358,71},{372,82},{360,70},{365,47},{361,34}});
            for(int32 I=0;I<Trace.RootDoses;++I){
                const float Y=51.f-18.f*I;
                Stroke({{363,Y},{342,Y-3},{333,Y-17},{351,Y-14},{363,Y}});
                Stroke({{363,Y-4},{376,Y-18},{396,Y-22},{386,Y-8},{363,Y-4}});
            }
            return Layer;
        }
        Stroke({{19,67},{22,34},{45,6},{66,28},{61,70},{39,86},{19,67}});
        Stroke({{45,6},{39,38},{39,86},{53,65},{56,32},{45,6}},.9f);
        Stroke({{22,34},{39,38},{56,32},{66,28}},.9f);
        Stroke({{101,69},{193,62},{272,47},{344,44},{380,26},{383,34},{346,51},{273,56},{194,71},{101,75},{101,69}},2.f);
        for(int X=290;X<325;X+=5)Stroke({{float(X),45},{float(X+3),55}});
        Stroke({{382,29},{393,16},{414,18},{403,31},{382,32}});
        Stroke({{227,55},{248,25},{267,18},{272,20},{263,33},{248,37},{227,55}});
        Stroke({{248,36},{267,20}},.8f);
        return Layer;
    }
private:
    FLinearColor Ink;
    FirstLight::FTrace Trace;
};
}

void SWayfinderMenu::Grimoire()
{
    Title=TEXT("Grimoire");Kicker=TEXT("FIRST LIGHT");
    auto* Land=Session->Island();
    if(Land&&Session->Solo()&&!FirstLight::Active(*Land)){
        const auto History=FirstLight::FieldLeaves(*Land);
        if(!History.IsEmpty()){
            Title=TEXT("Field leaves");Kicker=TEXT("PRIVATE NOTES");
            Add(TEXT("Return to the journal"),[this]{Back();});
            const WayfinderII::FFieldInk ArchiveInk(*Session);
            Folio=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(ArchiveInk.Deep).Padding(32)
                [ SNew(SScrollBox) + SScrollBox::Slot()
                    [ SNew(STextBlock).Text(FText::FromString(History)).ColorAndOpacity(ArchiveInk.Ivory)
                      .Font(FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(16*ArchiveInk.Scale)))
                      .AutoWrapText(true).LineHeightPercentage(1.2f) ] ];
            return;
        }
    }
    if(!Land||!FirstLight::Active(*Land)){
        Add(TEXT("Return to the journal"),[this]{Back();});return;
    }
    Detail=LeafMessage.IsEmpty()?TEXT("Edit the next cast. A bound lantern keeps its own edition."):
        LeafMessage.Len()>120?TEXT("Read the full instrument entry on the facing leaf."):LeafMessage;
    const bool Learned=FirstLight::Sketched(*Land);
    auto Change=[this,Learned](FString Label,FString Action,int D){
        if(!Learned&&!Action.StartsWith(TEXT("follow "))&&Action!=TEXT("continue lesson"))return;
        Add(MoveTemp(Label),[this,Action,D]{
            auto* Current=Session->Island();
            if(!Current||!Session->Solo())return;
            LeafMessage=FirstLight::Edit(*Current,Action,D);
            Show(Page,Focus);
        });
        Rows.Last().Hint=Detail;
    };
    const auto Study=FirstLight::Scope(*Land);
    if(Learned)Change(TEXT("Field leaves · my observations"),TEXT("field leaves"),0);
    if(Study.HasRoute)Change(TEXT("Continue First Light"),TEXT("continue lesson"),0);
    if(!Study.HasStaff&&!Study.DryFit){
        Change(TEXT("Scarred cherry · assisted"),TEXT("follow scarred"),0);
        Change(TEXT("Smooth cherry · assisted"),TEXT("follow smooth"),0);
        Change(TEXT("Scarred cherry · by hand"),TEXT("follow hand scarred"),0);
        Change(TEXT("Smooth cherry · by hand"),TEXT("follow hand smooth"),0);
    }else if(!Study.HasRoute)Change(TEXT("Study my staff"),TEXT("measure staff"),0);
    if(Study.CanStudy)for(int I=0;I<3;++I){
        const int Seconds=I==0?60:I==1?120:300;
        if(Study.Fuel[I])Change(FString::Printf(TEXT("Homecoming · %d s at %d W"),Seconds,Study.Fuel[I]),
            FString::Printf(TEXT("study %d"),Seconds),0);
    }
    if(Study.HasRoute)Change(TEXT("Put field notes away"),TEXT("follow off"),0);
    if(!Learned){
        Detail=TEXT("Choose a loose branch and a fitting method. Close the book and confirm each step in the world.");
        for(auto& Entry:Rows)Entry.Hint=Detail;
    }
    for(int32 I=0;I<3;++I)if(!Study.RibbonLabels[I].IsEmpty()){
        Change(FString::Printf(TEXT("Draw %d · %s"),I+1,*Study.RibbonLabels[I].Left(24)),
            FString::Printf(TEXT("draw %d"),I+1),0);
        Rows.Last().Hint=Study.RibbonLabels[I];
    }
    Change(FString::Printf(TEXT("Choose ribbon · %d"),Study.Editing),TEXT("choose tie"),0);
    Change(TEXT("Previous field spell"),TEXT("browse"),-1);
    Change(TEXT("Next field spell"),TEXT("browse"),1);
    Change(FString::Printf(TEXT("Tie here · %s"),*Study.Browsing.Left(22)),TEXT("tie here"),0);
    Change(TEXT("Untie this ribbon"),TEXT("untie"),0);
    Change(TEXT("Light · toggle following on the path"),TEXT("escort"),0);
    Change(TEXT("Set Light to Wick · 1 W for 1 s"),TEXT("wick"),0);
    Change(TEXT("Score · change reading depth"),TEXT("score depth"),0);
    Change(TEXT("Pair Light and Autumn"),TEXT("arrange Dusk"),0);
    Change(TEXT("Rehearse at two seconds"),TEXT("rehearse 2"),0);
    Change(TEXT("Undo last cue"),TEXT("undo cue"),0);
    Change(TEXT("Seal a new edition"),TEXT("seal score"),0);
    Change(TEXT("Perform at a dark bound lamp"),TEXT("ready perform"),0);
    Change(TEXT("Sunprint · expose a pool study at the lamp"),TEXT("ready expose"),0);
    Change(TEXT("End score and recover"),TEXT("ready end score"),0);
    Change(TEXT("Read mill and garden"),TEXT("station"),0);
    Change(TEXT("Cascade · find the next reading"),TEXT("ready read falls"),0);
    Change(TEXT("Sight the lip · stow and face the inlet"),TEXT("ready sight lip"),0);
    Change(TEXT("Scout left · aim at ground beside the lip"),TEXT("ready scout left"),0);
    Change(TEXT("Scout right · aim at ground beside the lip"),TEXT("ready scout right"),0);
    Change(TEXT("Sight the tail · follow the bank downhill"),TEXT("ready sight tail"),0);
    Change(TEXT("Prove practice wheel · hold at brass by worktable"),TEXT("ready prove wheel"),0);
    Change(TEXT("Fill header · hold at brass"),TEXT("ready fill header"),0);
    if(Study.Petals.Num()>=3){
        Change(TEXT("Wayfold · check round trip at an end petal"),TEXT("ready check arch"),0);
        Change(TEXT("Weave arch · reserve both passages"),TEXT("ready weave arch"),0);
        Change(TEXT("Step through · confirm at the tall petals"),TEXT("ready step through"),0);
        Change(TEXT("Fold arch · return unused charge"),TEXT("ready fold arch"),0);
    }
    if(!Study.HasPool)Change(TEXT("Poolglass · measure the stream, 3 J"),TEXT("ready sound pool"),0);
    else{
        Change(TEXT("Previous sounding"),TEXT("pool cursor"),-1);
        Change(FString::Printf(TEXT("Toggle star %d · %d cm"),Study.StarCursor,Study.PoolDepth[Study.StarCursor-1]),
            FString::Printf(TEXT("ready star %d"),Study.StarCursor),0);
        Change(TEXT("Next sounding"),TEXT("pool cursor"),1);
        Change(TEXT("Ripple · shallow to deep"),TEXT("ready ripple"),0);
        Change(TEXT("Light the pool for 20 s"),TEXT("ready light pool"),0);
        Change(TEXT("Swallow · return at 1 W"),TEXT("ready send swallow"),0);
        Change(TEXT("Twins · /wing 125 · return at 3 W"),TEXT("ready send twins"),0);
        Change(TEXT("Fold light into the core"),TEXT("ready fold pool"),0);
        Change(TEXT("Clear the sounding"),TEXT("ready clear pool"),0);
    }
    if(Study.KnowsPath){
        Change(TEXT("Kingfisher · fan, 200 mL/s"),TEXT("ready fan spray"),0);
        Change(TEXT("Kingfisher · spire, 100 mL/s"),TEXT("ready spire spray"),0);
        Change(TEXT("Close the siphon"),TEXT("ready stop spray"),0);
        Change(TEXT("Strike the bell from the cup"),TEXT("ready ring cup"),0);
        Change(TEXT("Lift basin water to the header"),TEXT("ready return spray"),0);
        Change(TEXT("Afterrain · mark at my feet, 3 J"),TEXT("ready mark path"),0);
        Change(TEXT("Lantern · open path, +1 W"),TEXT("ready open path"),0);
        Change(TEXT("Brass · pour lens to roots, 4 J"),TEXT("ready pour path"),0);
        Change(TEXT("Brass · release lens"),TEXT("ready close path"),0);
        Change(TEXT("Brass · erase marks"),TEXT("ready erase path"),0);
    }
    if(Study.WaterStudy){
        Change(TEXT("Fall · slow pulse, 640 ms"),TEXT("ready pulse slow"),0);
        Change(TEXT("Fall · even pulse, 256 ms"),TEXT("ready pulse even"),0);
        Change(TEXT("Fall · quick pulse, 128 ms"),TEXT("ready pulse quick"),0);
        Change(TEXT("Sketch · slow"),TEXT("ready sketch slow"),0);
        Change(TEXT("Sketch · even"),TEXT("ready sketch even"),0);
        Change(TEXT("Sketch · quick"),TEXT("ready sketch quick"),0);
        Change(TEXT("Dew Stitch · 100 mL to roots"),TEXT("ready dew stitch"),0);
    }
    Change(TEXT("Water drive · hold at battery post 0"),TEXT("ready drive mill"),0);
    Change(TEXT("Garden ward · charge"),TEXT("ready shield"),0);
    Change(TEXT("Garden ward · arm rain sensor"),TEXT("ready arm garden"),0);
    Change(TEXT("Garden ward · disarm"),TEXT("ready disarm garden"),0);
    Change(TEXT("Hearth · open regulated flue"),TEXT("ready open flue"),0);
    Change(TEXT("Hearth · close flue"),TEXT("ready close flue"),0);
    Change(TEXT("Garden · use 100 mL"),TEXT("ready water garden"),0);
    Change(TEXT("Stream runner · hold one second"),TEXT("ready run stream"),0);
    Change(TEXT("Test river float · 1 J + 10 J alarm"),TEXT("ready test float"),0);
    Change(TEXT("Prepare · staff"),TEXT("ready equip"),0);
    Change(TEXT("Survey · berth 4.2 m ahead"),TEXT("ready survey berth"),0);
    Change(TEXT("Prepare · fit wheel"),TEXT("ready fit wheel"),0);
    Change(TEXT("Prepare · regulator"),TEXT("ready lay pair"),0);
    if(Study.WatchBound){
        Change(TEXT("Nightwatch · bright for four seconds"),TEXT("ready test bright"),0);
        Change(TEXT("Nightwatch · low for four seconds"),TEXT("ready test low"),0);
        if(Study.WatchPaired&&!Study.WatchLearned){
            Change(TEXT("Predict · twice the bright reading"),TEXT("ready predict high"),0);
            Change(TEXT("Predict · sum of both readings"),TEXT("ready predict split"),0);
            Change(TEXT("Predict · twice the low reading"),TEXT("ready predict low"),0);
        }
        if(Study.WatchLearned){
            Change(TEXT("Keep watch · two minutes"),TEXT("ready watch 120"),0);
            Change(TEXT("Keep watch · four minutes"),TEXT("ready watch 240"),0);
        }
        if(Study.WatchHeld)Change(TEXT("Open shutter · resume full light"),TEXT("ready stop watch"),0);
    }
    if(Study.GripService){
        Change(TEXT("Wash seam · 50 mL to basin and cup"),TEXT("ready wash grip"),0);
        Change(TEXT("Probe grip · spend 4 J"),TEXT("ready probe grip"),0);
        Change(TEXT("Drain cup into basin"),TEXT("ready drain cuff"),0);
        Change(TEXT("Cross wrap · reuse the same strip"),TEXT("ready cross wrap"),0);
        Change(TEXT("Refit tested grip"),TEXT("ready refit grip"),0);
        Change(TEXT("Cancel · restore original fit"),TEXT("ready cancel cuff"),0);
    }else if(Study.HasStaff&&!Study.SharedCradle){
        Change(TEXT("Rainproof · stow and strip grip at stand"),TEXT("ready strip grip"),0);
    }
    if(Study.SharedCradle){
        Change(TEXT("Trim coil · 5 W limit"),TEXT("ready trim coil"),0);
        Change(TEXT("Raise coil · 10 W limit"),TEXT("ready raise coil"),0);
        Change(TEXT("Turn coil · compare losses"),TEXT("ready turn coil"),0);
        Change(TEXT("Align coil · restore coupling"),TEXT("ready align coil"),0);
        Change(TEXT("Open lamp switch · charge alone"),TEXT("ready open lamp"),0);
        Change(TEXT("Close lamp switch · share power"),TEXT("ready close lamp"),0);
        Change(TEXT("Release pair · return core to staff"),TEXT("ready release pair"),0);
        Change(TEXT("Wind generator · hold at brass"),TEXT("ready crank"),0);
    }else{
        Change(TEXT("Dock pair · share lamp and crystal"),TEXT("ready dock pair"),0);
        Change(TEXT("Isolate · recover the lamp pair"),TEXT("ready unplug line"),0);
    }
    Change(TEXT("Wheel · release brake"),TEXT("ready release brake"),0);
    Change(TEXT("Wheel · attach sensor"),TEXT("ready attach probe"),0);
    Change(TEXT("Strike the mill bell · 10 J from cell"),TEXT("ready bell"),0);
    Change(TEXT("Workshop · hold at battery post 0"),TEXT("ready workshop charge"),0);
    Change(TEXT("Prepare · wind"),TEXT("ready autumn"),0);
    Change(TEXT("Enable stern assist · at brass"),TEXT("ready enable jet"),0);
    Change(TEXT("Stern assist · solo · hold for 15 W"),TEXT("ready stern jet"),0);
    Change(TEXT("Lock stern assist · at brass"),TEXT("ready disable jet"),0);
    Change(TEXT("Bow light · solo helm · hold for 5 W"),TEXT("ready bow light"),0);
    Change(TEXT("Fair wind · aim downriver · 200 J"),TEXT("ready fairwind"),0);
    Change(TEXT("Prepare · heat and water"),TEXT("ready ember"),0);
    Change(TEXT("Prepare · cold store"),TEXT("ready fridge"),0);
    Change(TEXT("Prepare · stop freight"),TEXT("ready stop cart"),0);
    Change(TEXT("Prepare · lifting"),TEXT("ready raise weight"),0);
    Change(TEXT("Prepare · freight line"),TEXT("ready fit track"),0);
    Change(TEXT("Mill · feed from staff"),TEXT("ready feed"),0);
    Change(TEXT("Spar · gather scarred branch"),TEXT("ready gather 101"),0);
    Change(TEXT("Spar · gather smooth branch"),TEXT("ready gather 102"),0);
    Change(TEXT("Crane · bank 500 g of soil"),TEXT("ready bank soil"),0);
    Change(TEXT("Crane · use scarred branch"),TEXT("ready mount crane 101"),0);
    Change(TEXT("Crane · use smooth branch"),TEXT("ready mount crane 102"),0);
    Change(TEXT("Courier · use scarred branch"),TEXT("ready mount courier 101"),0);
    Change(TEXT("Courier · use smooth branch"),TEXT("ready mount courier 102"),0);
    Change(TEXT("Thread · detach crystal"),TEXT("ready detach core"),0);
    Change(TEXT("Thread · sling crystal"),TEXT("ready sling core"),0);
    Change(TEXT("Thread · catch at departure"),TEXT("ready catch spar"),0);
    Change(TEXT("Thread · lower here"),TEXT("ready lower core"),0);
    Change(TEXT("Thread · dock on arrival"),TEXT("ready dock core"),0);
    Change(TEXT("Thread · run the stream"),TEXT("ready run stream"),0);
    Change(TEXT("Thread · charge 8 J"),TEXT("ready charge dock"),0);
    Change(TEXT("Thread · seat in staff"),TEXT("ready seat core"),0);
    Change(TEXT("Spar · sling parcel"),TEXT("ready sling parcel"),0);
    Change(TEXT("Spar · cross in three seconds"),TEXT("ready cross span"),0);
    Change(TEXT("Spar · unload here"),TEXT("ready receive parcel"),0);
    Change(TEXT("Spar · return branch to pack"),TEXT("ready unlash"),0);
    Change(TEXT("Prepare · linked pads"),TEXT("ready mark pad"),0);
    Change(TEXT("Light   +1 W"),TEXT("Power"),1);
    Change(TEXT("Light   −1 W"),TEXT("Power"),-1);
    Change(TEXT("Lantern   +5 s"),TEXT("Time"),1);
    Change(TEXT("Lantern   −5 s"),TEXT("Time"),-1);
    Change(TEXT("Autumn radius   +1 m"),TEXT("Radius"),1);
    Change(TEXT("Autumn radius   −1 m"),TEXT("Radius"),-1);
    Change(TEXT("Sweep   +1 s"),TEXT("Sweep"),1);
    Change(TEXT("Sweep   −1 s"),TEXT("Sweep"),-1);
    Change(TEXT("Reverse the spiral"),TEXT("Spin"),1);
    Change(TEXT("Copy this edition"),TEXT("duplicate"),0);
    Change(TEXT("Bookmark both patterns"),TEXT("pin"),0);
    Change(TEXT("Recall bookmark"),TEXT("favorite"),0);
    Change(Study.GripService?TEXT("Grip probes / sketch"):TEXT("Regulator probes / sketch"),TEXT("scope"),0);
    Change(TEXT("Freeze / follow"),TEXT("freeze"),0);
    Change(Study.GripService?TEXT("Time base · 8 or 32 grip samples"):TEXT("Time base · 8 or 32 active seconds"),TEXT("zoom"),0);
    Change(Study.GripService?TEXT("Trigger · falling edge / start"):TEXT("Trigger · charge to load / recent"),TEXT("trigger"),0);
    Add(TEXT("Return to the journal"),[this]{Back();});
    WaymarksBegin=Rows.Num();
    const WayfinderII::FFieldInk Palette(*Session);
    const bool Contrast=Session->Preferences->Options.HighContrast;
    const auto Paper=Contrast?Palette.Deep:FieldJournal::Colour(242,232,205);
    const auto Ink=Contrast?Palette.Ivory:FieldJournal::Colour(27,56,59);
    auto Words=[&](const FString& Text,int32 Pt){
        return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Ink)
            .Font(FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(Pt*Palette.Scale)))
            .WrapTextAt(490).LineHeightPercentage(1.15f);
    };
    if(!Learned){
        Folio=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Paper).Padding(32)
            [ SNew(SScrollBox)
              + SScrollBox::Slot().Padding(0,8)[ Words(TEXT("A stone above the stream"),24) ]
              + SScrollBox::Slot()[ SNew(FieldJournal::SFirstSketch,Ink,Study) ]
              + SScrollBox::Slot().Padding(0,8)[ Words(Study.Lesson,16) ]
              + SScrollBox::Slot()[ Words(LeafMessage.IsEmpty()?Detail:LeafMessage,14) ]
              + SScrollBox::Slot().Padding(0,10)[ Words(FirstLight::Page(*Land),14) ] ];
        return;
    }
    const auto Epoch=Generation;
    Folio=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Paper).Padding(32)
        [ SNew(SScrollBox).AlwaysShowScrollbar(true)
          + SScrollBox::Slot()[ SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0,8)[ Words(TEXT("A light beside the water"),24) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,6)[ Words(LeafMessage.IsEmpty()?Detail:LeafMessage,14) ]
            + SVerticalBox::Slot().AutoHeight()[ SNew(FieldJournal::SFirstSketch,Ink,Study)
                .Visibility((Study.HasRoute||Study.WatchBound)?EVisibility::Visible:EVisibility::Collapsed) ]
            + SVerticalBox::Slot().AutoHeight()[ Words(Study.WatchPage,15) ]
            + SVerticalBox::Slot().AutoHeight()[ Words(Study.HasRoute?Study.Lesson:FString(),15) ]
            + SVerticalBox::Slot().AutoHeight()[ SNew(FieldJournal::SFieldRibbons,Ink,Study)
                .Visibility(Learned?EVisibility::Visible:EVisibility::Collapsed) ]
            + SVerticalBox::Slot().AutoHeight()[ Words(Study.RibbonPage,15) ]
            + SVerticalBox::Slot().AutoHeight()[ Words(Learned?FString::Printf(
                TEXT("Tie to %d · %s\nDraw here or hold Next outside and release. Confirm each step. /find lift · /ribbon 2 whisper · /draw 2"),
                Study.Editing,*Study.Browsing):FString(),14) ]
            + SVerticalBox::Slot().AutoHeight()[ SNew(SBox)
                .Visibility(Study.ScoreSpan?EVisibility::Visible:EVisibility::Collapsed)
                [ Words(TEXT("Score · light, air, then water. Each stroke spans one second. Draft first."),13) ] ]
            + SVerticalBox::Slot().AutoHeight()[ SNew(FieldJournal::SCrystalPlate,Ink,Study)
                .Visibility(Learned?EVisibility::Visible:EVisibility::Hidden) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,14)[ Words(FirstLight::Page(*Land),15) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5)[ Words(TEXT("Copy a pattern · no private notes"),13) ]
            + SVerticalBox::Slot().AutoHeight()[ SNew(SEditableTextBox).IsReadOnly(true)
                .Text(FText::FromString(FirstLight::Share(*Land))) ]
            + SVerticalBox::Slot().AutoHeight()[ SNew(SEditableTextBox).IsReadOnly(true)
                .Visibility(Study.ScoreCode.IsEmpty()?EVisibility::Collapsed:EVisibility::Visible)
                .Text(FText::FromString(Study.ScoreCode)) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5)[ Words(TEXT("/score Dawn · /cue 0 lamp 5 4 · /cue 0 ring 12 4 1 · /rehearse 2 · /revise score 1 · /replace cue 2 0 ring 12 4 -1 · /select score 1 · /discard score"),13) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5)[ Words(TEXT("Sound a pool. Bind a short wick and let it fade. /meter Print or /score Amber · /cue 0 lamp 3 2 · /cue 3 lamp 3 2 · /cue 6 lamp 3 2 · seal and expose. Slashes across ink mark clipping."),13) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5)[ Words(TEXT("At the wheel · learn Dew Stitch, then /score Rainwright · /cue 0 spire 8 or /cue 0 fan 8 · /cue 8 chime 1 · /cue 9 dew 1 · /rehearse 9"),13) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5)[ Words(TEXT("Note, /stars1 r2468, /wing 125, /learn leaf1 … or /ready feed"),13) ]
            + SVerticalBox::Slot().AutoHeight()[ SNew(SEditableTextBox).IsEnabled(Learned)
                .HintText(FText::FromString(TEXT("Note, /light Dusk, /wind East or /recall 1")))
                .OnTextCommitted_Lambda([this,Epoch](const FText& Text,ETextCommit::Type Reason){
                    if(Reason!=ETextCommit::OnEnter||Generation!=Epoch||Page!=EFieldPage::Grimoire)return;
                    if(auto* Current=Session->Island()){
                        const FString Input=Text.ToString();
                        const bool Score=Input.StartsWith(TEXT("/meter "))||Input.StartsWith(TEXT("/score "))||Input.StartsWith(TEXT("/cue "))||
                            Input.StartsWith(TEXT("/replace cue "))||Input.StartsWith(TEXT("/rehearse "))||
                            Input.StartsWith(TEXT("/arrange "))||Input.StartsWith(TEXT("/select score "))||
                            Input.StartsWith(TEXT("/revise score "))||Input==TEXT("/discard score");
                        const FString Edit=(Score||Input.StartsWith(TEXT("/study "))||Input.StartsWith(TEXT("/find "))||Input.StartsWith(TEXT("/ribbon "))||
                            Input.StartsWith(TEXT("/draw "))||Input.StartsWith(TEXT("/wing "))||Input.StartsWith(TEXT("/stars1 "))||Input.StartsWith(TEXT("/learn "))||Input.StartsWith(TEXT("/ready ")))?
                            Input.Mid(1):Input.StartsWith(TEXT("/light "))?FString(TEXT("name "))+Input.Mid(7):
                            Input.StartsWith(TEXT("/recall "))?Input.Mid(1):
                            Input.StartsWith(TEXT("/wind "))?FString(TEXT("wind "))+Input.Mid(6):FString(TEXT("note "))+Input;
                        LeafMessage=FirstLight::Edit(*Current,Edit);
                        Show(Page,Focus);
                    }
                }) ]
          ]
        ];
}
