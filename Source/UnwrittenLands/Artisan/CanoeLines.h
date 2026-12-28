#pragma once
#include "Dugout.h"

// Survey-only layout projection; no owner, inventory, receipt or launch authority.
namespace Artisan::Cradle
{
using Mm=std::int32_t;

// This family has a straight datum, five or seven constant sections, solid ends
// and one continuous opening. No hydrostatic or launch approval follows.
struct Lines
{
    Mm Beam=0,Floor=0,Wall=0,Seat=0;
    Mm Bow=0,Stern=0; // inset per cheek over the outer half of a solid end
    bool operator==(const Lines&) const=default;
};
enum class Fault { None,Source,Inspect,Knot,Short,Narrow,Shallow,Wall,Floor,Seat,Room,Budget,End };
inline const char* Note(Fault F)
{
    switch (F)
    {
    case Fault::Source:return "Recheck the trunk, tool and hauling receipt.";
    case Fault::Inspect:return "Have the inside of this piece surveyed first.";
    case Fault::Knot:return "A defect crosses the working stock. Keep this trunk whole.";
    case Fault::Short:return "Too short for these ends and the open seat.";
    case Fault::Narrow:return "Too narrow for seat, walls and a separate paddle. Keep the beam option.";
    case Fault::Shallow:return "Too shallow for the opening and the floor.";
    case Fault::Wall:return "Leave more wood at both sides of the opening.";
    case Fault::Floor:return "Keep the floor intact and leave room above it.";
    case Fault::Seat:return "Move the seat clear of the shoulders.";
    case Fault::End:return "Keep each cheek cut between zero and 90 mm in 10 mm steps.";
    case Fault::Room:return "Check space on the cradle and in the shavings catch.";
    case Fault::Budget:return "Check the claim, hand tool and remaining work allowance.";
    case Fault::None:return "Fits this blank. The hull stays on the cradle for a separate launch check.";
    default:return "Unknown layout result. Recheck the blank.";
    }
}
inline Lines FitTo(const Billet& B)
{
    if (!ValidBillet(B)) return {};
    return {std::min(760,std::max(0,B.WidthMm-205)),55,45,B.LengthMm/2};
}
struct Drawing
{
    Fault Why=Fault::Source;
    DugoutShape Shape{};
    DugoutAssessment Cut{};
};
// Adjacent centred sections must share solid bearing on both cheeks
// as well as a continuous floor. Two locally valid walls may not meet.
inline bool Joined(const DugoutShape& D)
{
    if ((D.Count!=5 && D.Count!=7) || D.MinWallMm<30 || D.MinFloorMm<35) return false;
    for (std::size_t N=0;N<D.Count;++N)
    {
        const auto& P=D.Parts[N];
        if (P.LengthMm<=0 || P.OuterWidthMm<=0 || P.OuterDepthMm<=0 ||
            P.HollowWidthMm<0 || P.HollowDepthMm<0 ||
            bool(P.HollowWidthMm)!=bool(P.HollowDepthMm) ||
            std::int64_t(P.OuterWidthMm)-P.HollowWidthMm<2LL*D.MinWallMm ||
            std::int64_t(P.OuterDepthMm)-P.HollowDepthMm<D.MinFloorMm) return false;
    }
    for (std::size_t N=1;N<D.Count;++N)
    {
        const auto& A=D.Parts[N-1];
        const auto& B=D.Parts[N];
        const auto Common=std::min(A.OuterWidthMm,B.OuterWidthMm);
        const auto Opening=std::max(A.HollowWidthMm,B.HollowWidthMm);
        if (std::int64_t(Common)-Opening<2LL*D.MinWallMm ||
            std::int64_t(A.OuterDepthMm)-A.HollowDepthMm<D.MinFloorMm ||
            std::int64_t(B.OuterDepthMm)-B.HollowDepthMm<D.MinFloorMm) return false;
    }
    return true;
}
inline Drawing Draw(const Billet& B,Lines L)
{
    if (!ValidBillet(B)) return {};
    if (!B.InteriorKnown) return {Fault::Inspect};
    for (const auto& D:B.Defects) if (D!=Defect{}) return {Fault::Knot};
    if (B.LengthMm<2600) return {Fault::Short};
    // Reserve 200 mm down the far side with a separate 5 mm allowance.
    // Only the first 1400 x 200 x 40 becomes the paddle blank.
    if (L.Beam<490 || L.Beam>850 || L.Beam>B.WidthMm-205) return {Fault::Narrow};
    if (B.DepthMm<255) return {Fault::Shallow};
    if (L.Wall<30 || L.Wall>85 || L.Beam-2*L.Wall<400) return {Fault::Wall};
    const Mm Depth=std::min(490,B.DepthMm);
    if (L.Floor<35 || L.Floor>100 || Depth-L.Floor<200) return {Fault::Floor};
    const Mm End=B.LengthMm/10,Shoulder=B.LengthMm/5,Middle=B.LengthMm-2*(End+Shoulder);
    if (L.Seat<End+Shoulder+250 || L.Seat>End+Shoulder+Middle-250) return {Fault::Seat};
    DugoutShape D;
    D.Count=5;
    D.MinWallMm=30;
    D.MinFloorMm=35;
    D.PaddleLengthMm=1400;
    D.PaddleWidthMm=200;
    D.PaddleDepthMm=40;
    D.SeatMm=L.Seat;
    const Mm Cap=3*L.Beam/4;
    const Mm Side=L.Beam-2*std::min(15,L.Wall-D.MinWallMm);
    const Mm Throat=std::min(Side-2*L.Wall,Cap-2*D.MinWallMm);
    D.Parts[0]=D.Parts[4]={End,Cap,Depth,0,0};
    D.Parts[1]=D.Parts[3]={Shoulder,Side,Depth,Throat,Depth-L.Floor};
    D.Parts[2]={Middle,L.Beam,Depth,L.Beam-2*L.Wall,Depth-L.Floor};
    // Leave the entire shoulder joint intact. Only the two outboard
    // half caps are pared down. A narrower nose cannot replace a wall.
    if (L.Bow<0 || L.Stern<0 || L.Bow>90 || L.Stern>90 || L.Bow%10 || L.Stern%10)
        return {Fault::End};
    if (L.Bow || L.Stern)
    {
        const Mm Tip=End/2;
        for (size_t I=5;I>0;--I) D.Parts[I]=D.Parts[I-1];
        D.Count=7;
        D.Parts[1].LengthMm=D.Parts[5].LengthMm=End-Tip;
        D.Parts[0]={Tip,Cap-2*L.Bow,Depth,0,0};
        D.Parts[6]={Tip,Cap-2*L.Stern,Depth,0,0};
    }
    if (!Joined(D)) return {Fault::Wall};
    auto G=AssessDugout(B,D,true);
    if (G.Status!=FitStatus::Ready) return {};
    return {Fault::None,D,G};
}

}
