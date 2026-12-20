#pragma once
#include "CableSection.h"
#include "FieldInk.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"

namespace WayfinderII
{
class FCableSectionPanel
{
    using Edit=Section::Edit;
    using Action=Section::Action;
    Section::Recipe Kept{};
    bool Refused=false;
    Section::Draft Draft{};
    std::array<std::array<double,2>,6> Centres{};
    double JacketRadius=0.;
    void MeasureSection()
    {
        const auto& StockNow=Draft.Stock;
        JacketRadius=StockNow.RadiusCm();
        for (int I=0;I<StockNow.Count;++I) Centres[I]=StockNow.CentreCm(I);
    }
    struct Zone { FVector2D Centre,Half; Action Hit; bool Round; };
    TArray<Zone,TInlineAllocator<32>> Zones;
    uint64 Binding=0,Frame=0;
    Action Down{};
    FKey Held;
    bool Painted=false;
    Action Hit(FVector2D Pixel) const
    {
        for (const auto& Z:Zones)
        {
            const auto D=Pixel-Z.Centre;
            if (Z.Round ? D.SizeSquared()<=Z.Half.X*Z.Half.X :
                FMath::Abs(D.X)<=Z.Half.X && FMath::Abs(D.Y)<=Z.Half.Y) return Z.Hit;
        }
        return {};
    }
    Action Resolve(FKey K,FVector2D Pixel) const
    {
        if (K==EKeys::LeftMouseButton || K==EKeys::Gamepad_FaceButton_Bottom) return Hit(Pixel);
        if (K==EKeys::Enter) return {Edit::Keep};
        if (K==EKeys::One) return {Edit::Single};
        if (K==EKeys::Two) return {Edit::Bundle};
        if (K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right) return {Edit::Back};
        if (K==EKeys::Left || K==EKeys::Gamepad_DPad_Left) return {Edit::Previous};
        if (K==EKeys::Right || K==EKeys::Gamepad_DPad_Right) return {Edit::Next};
        if (K==EKeys::Up || K==EKeys::Gamepad_DPad_Up) return Draft.RotateColour(-1);
        if (K==EKeys::Down || K==EKeys::Gamepad_DPad_Down) return Draft.RotateColour(1);
        if (K==EKeys::Delete || K==EKeys::Gamepad_FaceButton_Top) return {Edit::Remove};
        if (K==EKeys::Insert || K==EKeys::Gamepad_FaceButton_Left) return {Edit::Add};
        const int G=int(Draft.Stock.Cores[Draft.Pick].Gauge);
        if (K==EKeys::LeftBracket || K==EKeys::Gamepad_LeftShoulder) return {Edit::Gauge,(G+2)%3};
        if (K==EKeys::RightBracket || K==EKeys::Gamepad_RightShoulder) return {Edit::Gauge,(G+1)%3};
        return {};
    }
    bool Fresh() const {return Painted && GFrameCounter>=Frame && GFrameCounter-Frame<=1;}
    void Disarm() { Held=EKeys::Invalid; Down={}; }
public:
    bool Active() const { return Binding!=0; }
    const Section::Recipe& Stock() const { return Kept; }
    void Close() { Binding=0; Painted=false; Disarm(); Zones.Reset(); }
    void Open(uint64 Station) { Close(); Refused=false; Draft={Kept,0}; MeasureSection(); Binding=Station; }
    void Press(FKey K,FVector2D Pixel)
    {
        if (!Fresh() || Held.IsValid()) { Disarm(); return; }
        Down=Resolve(K,Pixel);
        if (Down.Kind!=Edit::None) Held=K;
    }
    void Moved(FVector2D Pixel)
    {
        if ((Held==EKeys::LeftMouseButton || Held==EKeys::Gamepad_FaceButton_Bottom) &&
            Hit(Pixel)!=Down) Disarm();
    }
    template<class Request>
    void Release(FKey K,FVector2D Pixel,uint64 Station,Request Take)
    {
        if (!Active() || Station!=Binding) {Close(); return;}
        if (Held!=K) return;
        const auto A=Down;
        Disarm();
        if (!Fresh() || Resolve(K,Pixel)!=A) return;
        if (A.Kind==Edit::Back) {Close();return;}
        if (A.Kind==Edit::Keep && Draft.Stock.Valid()) {Kept=Draft.Stock;Close();return;}
        if ((A.Kind==Edit::Single || A.Kind==Edit::Bundle) && Draft.Stock.Valid())
        {
            Refused=!Take(A.Kind==Edit::Bundle,Draft.Stock,Draft.Stock.Cores[Draft.Pick].Gauge);
            Painted=false;
            if (!Refused) Close();
            return;
        }
        if (Draft.Change(A)) { MeasureSection(); Painted=false; Refused=false; }
    }
    void Draw(AWayfinderHUD& HUD,UCanvas& Canvas,const FFieldInk& Ink,FVector2D Pixel,bool Pad,float K)
    {
        Moved(Pixel);
        Zones.Reset();
        const FVector2D Mid(Canvas.ClipX*.5,Canvas.ClipY*.5);
        const auto& R=Draft.Stock;
        const auto Item=R.Cores[Draft.Pick];
        const auto Hot=Pixel;
        auto At=[&](double X,double Y){return Mid+FVector2D(X,Y)*K;};
        auto Box=[&](FVector2D C,double W,double H,FLinearColor Tint){
            HUD.DrawRect(Tint,C.X-W*K*.5,C.Y-H*K*.5,W*K,H*K);
        };
        auto Disc=[&](FVector2D C,double Radius,FLinearColor Tint){
            Canvas.K2_DrawPolygon(nullptr,C,FVector2D(Radius*K,Radius*K),48,Tint);
        };
        auto Text=[&](FVector2D C,const FString& Label,float W,float H,FLinearColor Tint){
            auto* Font=GEngine->GetMediumFont();
            float X=0,Y=0;
            HUD.GetTextSize(Label,X,Y,Font,1.f);
            const double Size=K*FMath::Min(W/FMath::Max(X,1.f),H/FMath::Max(Y,1.f));
            FCanvasTextItem Line(C,FText::FromString(Label),Font,Tint);
            Line.bCentreX=Line.bCentreY=true;
            Line.Scale=FVector2D(Size,Size);
            Canvas.DrawItem(Line);
        };
        auto Button=[&](double X,double Y,float W,float H,const FString& Label,Action A,bool On=false){
            auto Test=Draft;
            const bool Enabled=A.Kind==Edit::Back || A.Kind==Edit::Keep || A.Kind==Edit::Single ||
                A.Kind==Edit::Bundle || Test.Change(A);
            const auto C=At(X,Y);
            if (Enabled) Zones.Add(Zone{C,FVector2D(W,H)*(.5*K),A,false});
            const bool Pointed=Enabled && Hit(Hot)==A;
            const float Inset=Pointed && Down==A && Held.IsValid() ? 7.f : 3.f;
            Box(C,W,H,Pointed ? Ink.Ivory : On ? Ink.Brass : Enabled ? Ink.Mist : Ink.Pine);
            Box(C,W-Inset,H-Inset,On ? Ink.Brass : Ink.Deep);
            Text(C,Label,W-9,H*.57f,On ? Ink.Deep : Enabled ? Ink.Ivory : Ink.Mist.CopyWithNewOpacity(.54f));
        };
        const TCHAR* Names[]={TEXT("Red"),TEXT("Blue"),TEXT("Green"),TEXT("Yellow"),
            TEXT("Black"),TEXT("White"),TEXT("Orange"),TEXT("Violet")};
        const FColor Colours[]={FColor(228,74,55),FColor(60,138,232),FColor(54,168,107),FColor(249,213,70),
            FColor(26,31,36),FColor(232,232,219),FColor(239,140,40),FColor(170,110,219)};
        auto Tint=[&](int I){return FLinearColor::FromSRGBColor(Colours[I]);};
        HUD.DrawRect(Ink.Deep.CopyWithNewOpacity(.68f),0,0,Canvas.ClipX,Canvas.ClipY);
        Box(Mid,880,490,Ink.Mist);
        Box(Mid,876,486,Ink.Deep);
        Text(At(-230,-206),TEXT("Cable   /   Wire uses selected gauge"),345,30,Ink.Ivory);
        Text(At(185,-205),FString::Printf(TEXT("Core %d    /    %s"),Draft.Pick+1,Names[int(Item.Color)]),398,27,Ink.Brass);
        const auto Centre=At(-230,-37);
        const double Scale=133./JacketRadius;
        Disc(Centre,135,Ink.Mist);
        Disc(Centre,133,Ink.Pine);
        Disc(Centre,133.-Scale*R.SkinCm,Ink.Deep);
        for (int I=0;I<R.Count;++I)
        {
            const auto& P=Centres[I];
            const auto C=Centre+FVector2D(P[0],-P[1])*(Scale*K);
            const auto SectionSize=Ingenuity::Forge::Copper::StockFor(R.Cores[I].Gauge);
            const auto Radius=SectionSize.RadiusCm()*Scale;
            const Action A{Edit::Select,I};
            Zones.Add(Zone{C,FVector2D(Radius*K,Radius*K),A,true});
            Disc(C,Radius,I==Draft.Pick ? Ink.Brass : Hit(Hot)==A ? Ink.Ivory : Ink.Mist);
            Disc(C,Radius-(I==Draft.Pick ? 4. : 1.),Tint(int(R.Cores[I].Color)));
            Disc(C,Radius*.58,Ink.Deep);
            Text(C,FString::FromInt(I+1),Radius*.76,Radius*.85,Ink.Ivory);
        }
        Text(At(-230,121),FString::Printf(TEXT("%d cores     %.1f mm outside"),int(R.Count),20.*JacketRadius),375,20,Ink.Mist);
        for (int I=0;I<8;++I)
        {
            const double X=10.+114.*(I%4),Y=-137.+53.*(I/4);
            Button(X,Y,106,39,Names[I],{Edit::Tint,I},I==int(Item.Color));
            Box(At(X,Y+14.),85,5,Tint(I));
        }
        Text(At(182,-31),TEXT("Copper area   /   mm\u00b2"),380,19,Ink.Mist);
        for (int I=0;I<3;++I)
            Button(28.+154.*I,9.,142,41,FString::Printf(TEXT("%.2f"),
                Ingenuity::Forge::Copper::StockFor(Section::Grade(I)).AreaMM2),{Edit::Gauge,I},I==int(Item.Gauge));
        Button(65,69,216,41,TEXT("Add core"),{Edit::Add});
        Button(297,69,216,41,TEXT("Remove core"),{Edit::Remove});
        Text(At(182,119),Refused ? TEXT("Roll unavailable. Check the bench.") :
            TEXT("Take a roll to leave the bench"),422,19,Refused ? Ink.Brass : Ink.Mist);
        Button(65,170,216,43,TEXT("Cancel"),{Edit::Back});
        Button(297,170,216,43,TEXT("Keep design"),{Edit::Keep},true);
        Button(-326,170,176,43,FString::Printf(TEXT("%sWire   %.2f mm\u00b2"),Pad ? TEXT("") : TEXT("1   "),
            Ingenuity::Forge::Copper::StockFor(Item.Gauge).AreaMM2),{Edit::Single});
        Button(-139,170,176,43,FString::Printf(TEXT("%sCable   %d cores"),Pad ? TEXT("") : TEXT("2   "),
            int(R.Count)),{Edit::Bundle});
        Text(At(0,219),Pad ? TEXT("D-pad   Core / colour      LB / RB   Gauge      X / Y   Add / remove      A   Select      B   Back") :
            TEXT("Left / right   Core     Up / down   Colour     [ ]   Gauge     Ins / Del   Add / remove     Enter   Keep     Esc   Back"),840,18,Ink.Ivory);
        Disc(Pixel,5.,Ink.Deep);
        Disc(Pixel,3.,Ink.Ivory);
        Frame=GFrameCounter;
        Painted=true;
    }
};
}
