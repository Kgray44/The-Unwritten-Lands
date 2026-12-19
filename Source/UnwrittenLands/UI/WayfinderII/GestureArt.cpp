#include "GestureWheel.h"
#include "FieldInk.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace WayfinderII
{
using V2=FVector2f;
static V2 Ray(float A) { return V2(FMath::Sin(A),-FMath::Cos(A)); }

// Original figure studies in a 48-unit square. The same strokes serve both
// normal and high contrast. Position and outer crown carry focus in silhouette.
static void Figure(EMark Mark,TFunctionRef<void(TArray<V2>,float)> Stroke)
{
    auto Head=[&](float X,float Y){
        TArray<V2> Line;
        for (int I=0;I<=12;++I) Line.Add(V2(X,Y)+Ray(UE_TWO_PI*I/12.f)*4.2f);
        Stroke(MoveTemp(Line),3.3f);
    };
    auto Person=[&](float X){
        Head(X,-9);
        Stroke({{X-8,13},{X-7,4},{X-4,1},{X+4,1},{X+7,4},{X+8,13}},3);
    };
    switch (Mark)
    {
    case EMark::Wave:
        Head(-4,-8);
        Stroke({{-17,15},{-16,6},{-10,1},{3,1},{11,-4},{11,-15}},3.5f);
        Stroke({{16,-14},{17,-10},{16,-6}},2);
        Stroke({{20,-17},{22,-10},{21,-4}},1.6f);
        Stroke({{3,2},{4,16}},3);
        break;
    case EMark::Point:
        Head(-9,-10);
        Stroke({{-19,16},{-18,5},{-14,0},{-4,0},{12,-5},{21,-5}},3.6f);
        Stroke({{-3,16},{-3,6},{13,0}},3);
        break;
    case EMark::View:
    case EMark::Share:
        Stroke({{-22,10},{-8,-9},{-1,0},{8,-13},{22,10},{-22,10}},2.8f);
        Stroke({{-7,7},{-1,0}},2.6f);
        if (Mark==EMark::View) Head(-1,-15);
        else Stroke({{-18,16},{-4,16},{2,19},{17,19}},2);
        break;
    case EMark::Sit:
        Head(-9,-15);
        Stroke({{-10,-6},{-12,6},{-9,11},{-4,11},{6,1},{14,15},{19,15}},3.5f);
        Stroke({{-8,-4},{-3,3},{7,1}},3);
        Stroke({{-20,16},{2,16}},2);
        break;
    case EMark::Rest:
        Head(5,-9);
        Stroke({{-18,-16},{-5,-16},{-3,-5},{-11,2},{-5,12},{10,12},{17,17}},3);
        Stroke({{-4,2},{-1,6},{12,6},{20,12}},3);
        break;
    case EMark::Pose:
    case EMark::Portrait:
        if (Mark==EMark::Pose) Person(0);
        else { Person(-9); Person(9); }
        Stroke({{-21,-6},{-21,-19},{-10,-19}},2.5f);
        Stroke({{10,19},{21,19},{21,6}},2.5f);
        break;
    case EMark::Greet:
        Person(-12); Person(12);
        Stroke({{-3,-16},{0,-11},{3,-16}},2);
        break;
    case EMark::Five:
        Stroke({{-21,16},{-11,6},{-4,1},{-3,-12}},3.5f);
        Stroke({{21,16},{11,6},{4,1},{3,-12}},3.5f);
        Stroke({{-14,-16},{-10,-12}},2);
        Stroke({{14,-16},{10,-12}},2);
        Stroke({{0,-17},{0,-22}},2);
        break;
    case EMark::Handshake:
        Stroke({{-23,-4},{-12,-10},{0,-9},{6,-11},{23,-5}},3);
        Stroke({{-23,4},{-14,6},{-2,15},{5,13},{13,6},{22,3}},3);
        Stroke({{0,-9},{-7,-1},{-3,2},{2,-2},{12,6}},2.8f);
        Stroke({{-1,6},{5,12}},2);
        break;
    case EMark::Stand:
        Head(-6,-14);
        Stroke({{-7,-5},{-7,5},{-13,18}},3.5f);
        Stroke({{-7,5},{1,18}},3.5f);
        Stroke({{-16,7},{-13,-2},{-3,-2},{3,3}},3);
        Stroke({{8,-9},{14,-16},{20,-9}},3);
        Stroke({{14,-15},{14,7}},3);
        break;
    case EMark::Accept: Stroke({{-16,0},{-4,12},{17,-12}},4); break;
    case EMark::End:
        Stroke({{-12,-12},{12,12}},4);
        Stroke({{-12,12},{12,-12}},4);
        break;
    }
}

int32 SWheel::OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& Out,
    int32 Layer,const FWidgetStyle&,bool) const
{
    if (Closing || !Session->HUD.IsValid() || !Session->Preferences.IsValid()) return Layer;
#if WITH_EDITOR
    if (!FirstPaint) FirstPaint=FPlatformTime::Seconds();
#endif
    const FFieldInk Ink(*Session);
    const V2 Size(Geo.GetLocalSize());
    // Windward 720p: the walker's head sits just above the centre line.
    // Keep a clear aperture there. Mouse and stick aim remain relative.
    const float Unit=FMath::Min3(Size.X/790.f,Size.Y/644.f,Ink.Scale);
    const V2 Origin(Size.X*.5f,Size.Y*.435f);
    auto Point=[&](V2 P){ return Origin+P*Unit; };
    auto Renderer=FSlateApplication::Get().GetRenderer();
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    TArray<FSlateVertex> Vertices;
    TArray<SlateIndex> Indices;
    Vertices.Reserve(1080);
    Indices.Reserve(3100);
    auto Band=[&](float Start,float Arc,float Inner,float Outer,FLinearColor In,FLinearColor Rim){
        const int N=FMath::CeilToInt(Arc*20);
        const auto A=In.ToFColor(true),B=Rim.ToFColor(true);
        for (int I=0;I<=N;++I)
        {
            const auto U=Ray(Start+Arc*I/N);
            const int K=Vertices.Num();
            auto Put=[&](float R,FColor C){
                Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Geo.GetAccumulatedRenderTransform(),
                    Point(U*R),V2(.5f,.5f),C));
            };
            Put(Inner,A);
            Put(Outer,B);
            if (I) for (int Offset:{-2,-1,0,0,-1,1}) Indices.Add(SlateIndex(K+Offset));
        }
    };
    auto Line=[&](TArray<V2> Points,FLinearColor Color,float Width){
        for (auto& P:Points) P=Point(P);
        FSlateDrawElement::MakeLines(Out,Layer+1,Geo.ToPaintGeometry(),MoveTemp(Points),
            ESlateDrawEffect::None,Color,true,Width*Unit);
    };
    auto Label=[&](FString Text,float Y,int FontSize,float Max,FLinearColor Color,bool Bold=false,bool Plate=false){
        auto Font=FCoreStyle::GetDefaultFontStyle(Bold ? "Bold" : "Regular",FontSize);
        const auto Measure=Renderer->GetFontMeasureService();
        V2 Box(Measure->Measure(Text,Font));
        if (Box.X>Max)
        {
            Font.Size=FMath::Max(10,FMath::FloorToInt(FontSize*Max/Box.X));
            Box=V2(Measure->Measure(Text,Font));
        }
        const V2 Pos=V2(0,Y)-Box*.5f;
        if (Plate)
        {
            const V2 PadSize(17,7);
            FSlateDrawElement::MakeBox(Out,Layer,Geo.ToPaintGeometry((Box+2.f*PadSize)*Unit,
                FSlateLayoutTransform(Point(Pos-PadSize))),White,ESlateDrawEffect::None,Ink.Deep);
        }
        FSlateDrawElement::MakeText(Out,Layer+2,Geo.ToPaintGeometry(Box,FSlateLayoutTransform(Unit,Point(Pos))),
            Text,Font,ESlateDrawEffect::None,Color);
    };
    const bool Replying=Original==EExplorerGesture::Invited;
    const bool Focus=Choices.IsValidIndex(Selected);
    const bool Blocked=!Reason.IsEmpty();
    const float Bloom=Session->Preferences->Options.ReducedMotion ? 1.f :
        FMath::Clamp(float((FPlatformTime::Seconds()-Changed)*9.),0.f,1.f);
    const float Slice=UE_TWO_PI/Choices.Num();
    const bool Full=Choices.Num()>2;
    // Back the slim gaps with ink. Sky and grass used to cut through them.
    if (Full)
    {
        Band(0,UE_TWO_PI,103,197,Ink.Deep,Ink.Deep);
        Band(0,UE_TWO_PI,105,107,Ink.Mist,Ink.Mist);
    }
    for (int I=0;I<Choices.Num();++I)
    {
        const bool Hot=I==Selected;
        const float Mid=I*Slice;
        const float Arc=FMath::Min(Slice,2.5f)-.026f;
        const float Start=Mid-.5f*Arc;
        const float Radius=Hot ? 199.f+5.f*Bloom : 194.f;
        if (!Full)
        {
            Band(Start-.012f,Arc+.024f,103,197,Ink.Deep,Ink.Deep);
            Band(Start,Arc,105,107,Ink.Mist,Ink.Mist);
        }
        Band(Start,Arc,111,Radius,Hot ? Ink.Pine : Ink.Sea,Hot ? Ink.Pine : Ink.Deep);
        if (Hot)
        {
            Band(Start,Arc,Radius-5,Radius,Ink.Brass,Ink.Brass);
            Line({Ray(Mid-.047f)*114,Ray(Mid)*121,Ray(Mid+.047f)*114},Ink.Brass,2.8f);
        }
        else Band(Start,Arc,Radius-2,Radius,Ink.Mist,Ink.Mist);
        if (Full)
        {
            const auto Edge=Mid+.5f*Slice;
            Line({Ray(Edge)*182,Ray(Edge)*195},Ink.Brass,2.2f);
        }
        const auto Center=Ray(Mid)*(Replying ? 140.f : Hot ? 155.f : 147.f);
        if (Replying) Label(Choices[I].Label,I==0 ? -172.f : 172.f,14,128,Hot ? Ink.Brass : Ink.Ivory,true);
        Figure(Choices[I].Mark,[&](TArray<V2> Paths,float W){
            for (auto& P:Paths) P=Center+P*(Replying ? 1.f : Hot ? 1.33f : 1.17f);
            Line(MoveTemp(Paths),Hot ? Ink.Brass : Ink.Ivory,W);
        });
    }
    FSlateDrawElement::MakeCustomVerts(Out,Layer,Renderer->GetResourceHandle(*White,V2(1,1),1.f),
        Vertices,Indices,nullptr,0,0);
    FString Title=Original==EExplorerGesture::Sit ? TEXT("Stand") : Original==EExplorerGesture::Invited ? TEXT("Reply") :
        Original!=EExplorerGesture::Idle ? Choices.Last().Label : Social ? TEXT("Together") : TEXT("Gestures");
    const FString Action=Focus ? Choices[Selected].Label : Title;
    const TCHAR* Hint=Blocked ? TEXT("Unavailable") : !Focus ? TEXT("Aim to choose") : Latched ?
        (Pad ? TEXT("A to confirm") : TEXT("Enter to confirm")) : TEXT("Release");
    // The single Stand arc leaves room above the seated walker's head.
    const float At=Choices.Num()==1 ? -28.f : 243.f;
    Label(Action+TEXT("    /    ")+Hint,At,19,650,Blocked ? Ink.Brass : Ink.Ivory,true,true);
    if (Social || Invitation!=EExplorerInvitation::None)
    {
        const auto Time=SecondsLeft>0 ? FString::Printf(TEXT("    %d s left"),SecondsLeft) : FString();
        Label((Social ? FString(TEXT("Invite")) : FieldActions::Activity(Invitation))+TEXT("    /    ")+Subject+Time,
            -244,16,684,Ink.Ivory,true,true);
    }
    else if (Peer.IsValid())
        Label((Pad ? TEXT("Y   Together with ") : Opener==EKeys::Q ? TEXT("F2   Together with ") : TEXT("Q   Together with "))+Subject,-244,15,600,Ink.Ivory,false,true);
    const bool TabBound=Opener==EKeys::Tab;
    const FString Controls=Pad ? TEXT("Right stick / D-pad     ·     X  More actions     ·     B  Cancel") :
        TabBound ? TEXT("Mouse / arrows     ·     F1  More actions     ·     Esc  Cancel") :
        TEXT("Mouse / arrows     ·     Tab  More actions     ·     Esc  Cancel");
    if (Blocked) Label(Reason,At+47,15,720,Ink.Brass,false,true);
    Label(Controls,At+(Blocked ? 89 : 47),15,720,Ink.Mist,false,true);
    return Layer+2;
}
}
