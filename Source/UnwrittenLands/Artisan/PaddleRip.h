#pragma once
#include "FirstPaddle.h"

// Read-only surveyed game billet guidance; no claim, cut or inventory mutation.
namespace Artisan::PaddleRip
{
inline Billet Orient(Billet B,bool Turn,bool OtherEdge=false)
{
    if ((!Turn && !OtherEdge) || !ValidBillet(B)) return B;
    // The pattern may be mirrored without rolling the blank or moving a
    // knot. Express the survey in pattern coordinates for the stock owner.
    for (auto& D:B.Defects) if (D!=Defect{})
    {
        const auto Seen=D;
        if (Turn) { D.BeginMm=B.LengthMm-Seen.EndMm; D.EndMm=B.LengthMm-Seen.BeginMm; }
        if (Turn!=OtherEdge) { D.LeftMm=B.WidthMm-Seen.RightMm; D.RightMm=B.WidthMm-Seen.LeftMm; }
    }
    return B;
}
// Keep the longest sound full-width run, even on a narrow strip that
// cannot become a billet. Positions stay on the original blank in mm.
struct RipGuide
{
    std::int32_t Begin=0,End=0;
    bool ClearCut=false;
    std::int32_t Length() const {return End-Begin;}
};
inline RipGuide ReadRip(const Billet& B,bool Turn,bool OtherEdge)
{
    const auto Local=Orient(B,Turn,OtherEdge);
    const auto Shape=DefaultPaddle(Local);
    if (!Shape.Count || AssessPaddle(Local,Shape,true).Status!=FitStatus::Ready) return {};
    using Range=std::array<std::int32_t,2>;
    std::array<Range,8> Knots{};
    std::size_t Count=0;
    const bool Low=Turn!=OtherEdge;
    for (const auto& D:B.Defects)
    {
        if (D==Defect{} || (Low ? D.LeftMm>=Shape.StripMm : D.RightMm<=B.WidthMm-Shape.StripMm)) continue;
        Knots[Count++]={D.BeginMm,D.EndMm};
    }
    // At most eight observed defects; bounded stable insertion order.
    for (std::size_t I=1;I<Count;++I)
    {
        const auto K=Knots[I];
        std::size_t J=I;
        while (J>0 && K<Knots[J-1]) { Knots[J]=Knots[J-1]; --J; }
        Knots[J]=K;
    }
    RipGuide Best{0,0,true};
    std::int32_t Start=0;
    for (std::size_t I=0;I<=Count;++I)
    {
        const auto Stop=I==Count ? B.LengthMm : Knots[I][0];
        if (Stop-Start>Best.Length()) { Best.Begin=Start; Best.End=Stop; }
        if (I<Count) Start=std::max(Start,Knots[I][1]);
    }
    return Best;
}
inline bool PreferOtherEdge(const Billet& B,bool Turn)
{
    const auto First=ReadRip(B,Turn,false);
    const auto Other=ReadRip(B,Turn,true);
    return Other.ClearCut && (!First.ClearCut || Other.Length()>First.Length());
}

// The knife takes a single pass. Choose the sounder spare first and
// keep the near blade on ties. Aiming at the bed still chooses the end.
inline bool PreferFarEnd(const Billet& B)
{
    const auto Near=ReadRip(B,false,PreferOtherEdge(B,false));
    const auto Far=ReadRip(B,true,PreferOtherEdge(B,true));
    return Far.ClearCut && (!Near.ClearCut || Far.Length()>Near.Length());
}

}
