#pragma once
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"

namespace CompassEditableInk {
// Immutable per-contrast styles outlive every actual Slate editable widget,
// including a rebuilt folio or owner-backed profile/preset instrument.
inline const FEditableTextBoxStyle& Style(bool Contrast){
    const auto Build=[](bool High){
        auto S=FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
        const auto SRgb=[](uint8 R,uint8 G,uint8 B){return FLinearColor::FromSRGBColor(FColor(R,G,B));};
        const auto Ink=High?FLinearColor::White:SRgb(42,37,28);
        const auto Paper=High?FLinearColor::Black:SRgb(250,239,208);
        const auto Hovered=High?FLinearColor::Black:SRgb(255,245,217);
        const auto ReadOnly=High?FLinearColor::Black:SRgb(235,217,180);
        const auto Edge=High?FLinearColor::White:SRgb(163,130,77);
        const auto Focus=High?SRgb(255,219,119):SRgb(24,63,53);
        S.SetBackgroundImageNormal(FSlateRoundedBoxBrush(Paper,3.f,Edge,1.f))
         .SetBackgroundImageHovered(FSlateRoundedBoxBrush(Hovered,3.f,Focus,1.5f))
         .SetBackgroundImageFocused(FSlateRoundedBoxBrush(Paper,3.f,Focus,2.f))
         .SetBackgroundImageReadOnly(FSlateRoundedBoxBrush(ReadOnly,3.f,Edge,1.f))
         .SetForegroundColor(Ink).SetFocusedForegroundColor(Ink).SetReadOnlyForegroundColor(Ink)
         .SetBackgroundColor(FLinearColor::White).SetPadding(FMargin(7,4));
        auto Text=S.TextStyle;Text.SetColorAndOpacity(Ink).SetShadowOffset(FVector2f::ZeroVector);
        S.SetTextStyle(Text);
        return S;
    };
    static const FEditableTextBoxStyle Parchment=Build(false),Accessible=Build(true);
    return Contrast?Accessible:Parchment;
}
}
