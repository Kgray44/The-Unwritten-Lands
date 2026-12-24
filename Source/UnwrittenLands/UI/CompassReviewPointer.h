#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Framework/Application/SlateApplication.h"
#include "Input/HittestGrid.h"
#include "Layout/Children.h"
#include "Layout/WidgetPath.h"
#include "Widgets/SWindow.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

namespace CompassReviewInput {
// Private offscreen test input only. The exact visible hit path owns a
// genuine Slate pointer enter/move, press, capture and release. In UE5.9
// DownAndUp buttons return Handled even if unhovered, without OnClicked.
inline bool Click(FSlateApplication& Slate,const TSharedRef<SWidget>& Root,const TCHAR* Text){
    const auto Contains=[&](auto&& Self,SWidget& W)->bool{
        if(W.GetType()==FName(TEXT("STextBlock"))&&static_cast<STextBlock&>(W).GetText().ToString()==Text)return true;
        if(auto* Children=W.GetChildren())for(int32 I=0;I<Children->Num();++I)if(Self(Self,Children->GetChildAt(I).Get()))return true;
        return false;};
    const auto Find=[&](auto&& Self,SWidget& W)->SButton*{
        if(W.GetType()==FName(TEXT("SButton"))&&W.IsEnabled()&&W.GetVisibility().IsVisible()&&Contains(Contains,W))return &static_cast<SButton&>(W);
        if(auto* Children=W.GetChildren())for(int32 I=0;I<Children->Num();++I)if(auto* Found=Self(Self,Children->GetChildAt(I).Get()))return Found;
        return nullptr;};
    auto* Target=Find(Find,Root.Get());if(!Target){UE_LOG(LogTemp,Error,TEXT("COMPASS_INPUT no enabled visible button=%s"),Text);return false;}
    const auto Keep=Target->AsShared();const auto G=Target->GetCachedGeometry();
    if(G.GetLocalSize().X<5.||G.GetLocalSize().Y<5.)return false;
    const FVector2D Position=G.GetAbsolutePositionAtCoordinates(FVector2D(.5,.5));
    const TSet<FKey> Empty,Left={EKeys::LeftMouseButton};
    const FPointerEvent Move(0,Position,Position,Empty,EKeys::Invalid,0.f,FModifierKeysState());
    const auto Window=Slate.FindWidgetWindow(Keep);if(!Window)return false;
    auto Hits=Window->GetHittestGrid().GetBubblePath(Position,0.f,false,Move.GetUserIndex());
    if(!Hits.ContainsByPredicate([&](const FWidgetAndPointer& Hit){return Hit.Widget==Keep;})){
        UE_LOG(LogTemp,Error,TEXT("COMPASS_INPUT button not in visible hit path=%s at %.1f,%.1f size=%.1f,%.1f"),Text,Position.X,Position.Y,G.GetLocalSize().X,G.GetLocalSize().Y);return false;
    }
    const FWidgetPath Path(MakeArrayView(Hits));
    Slate.RoutePointerMoveEvent(Path,Move,false);
    if(!Target->IsHovered()){
        UE_LOG(LogTemp,Error,TEXT("COMPASS_INPUT no actual hover button=%s"),Text);
        return false;
    }
    const FPointerEvent Press(0,Position,Position,Left,EKeys::LeftMouseButton,0.f,FModifierKeysState());
    const FPointerEvent Release(0,Position,Position,Empty,EKeys::LeftMouseButton,0.f,FModifierKeysState());
    const bool Down=Slate.RoutePointerDownEvent(Path,Press).IsEventHandled();
    const bool Captured=Target->HasMouseCapture();
    const bool WasHovered=Target->IsHovered();
    // Always release the actual routed press even if capture verification
    // failed. KeepAlive protects the widget if the real callback closes it.
    const bool Up=Slate.RoutePointerUpEvent(Path,Release).IsEventHandled();
    UE_LOG(LogTemp,Display,TEXT("COMPASS_INPUT pointer button=%s hover=%d capture=%d down=%d up=%d"),Text,WasHovered,Captured,Down,Up);
    return Down&&Up&&WasHovered&&Captured;
}
}
#endif
