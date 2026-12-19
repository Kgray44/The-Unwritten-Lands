#pragma once

#include "../WayfinderMenu.h"

namespace WayfinderII
{
struct FFieldInk
{
    FLinearColor Deep,Sea,Pine,Ivory,Brass,Mist;
    float Scale;
    explicit FFieldInk(const FWayfinderSession& Session)
    {
        const auto& Options=Session.Preferences->Options;
        const bool Bold=Options.HighContrast;
        auto Tint=[](int R,int G,int B){ return FLinearColor::FromSRGBColor(FColor(R,G,B)); };
        Deep=Bold ? FLinearColor::Black : Tint(15,23,26);
        Sea=Bold ? Deep : Session.HUD->SlateSea.CopyWithNewOpacity(.91f);
        Pine=Bold ? Deep : Tint(37,69,62);
        Ivory=Bold ? FLinearColor::White : Session.HUD->Paper;
        Brass=Bold ? Tint(255,220,119) : Session.HUD->Brass;
        Mist=Bold ? Ivory : Tint(193,212,209);
        Scale=Options.Scale*.01f;
    }
};
}
