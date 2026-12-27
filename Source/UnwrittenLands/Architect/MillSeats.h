#pragma once
#include "Beam.h"
#if __has_include("../Echoes/Interior.h")
#include "../Echoes/Interior.h"

namespace Architect
{
// Read the solid oak pads in the admitted Echoes room, in its local +X
// waterward frame. No dimensions inferred from wall graphics or post height.
// The site owner supplies section tolerances and the physical support check.
inline bool ReadSeats(const Echoes::Site& Site,const Echoes::Room& Room,Survey& S)
{
    if (!Site.Past.Bay.Matches(S) || !Site.ReachId || S.Socket!=0) return false;
    Opening O=S.Seats;
    unsigned Found=0;
    for (const auto& M : Room.Pieces)
    {
        if (M.Part!=Echoes::Trace::Bearing || M.Skin!=Echoes::Finish::Oak) continue;
        const auto P=M.Centre,D=M.Size;
        if (!M.Solid || !(D.X>0. && D.Y>0. && D.Z>0.) || !std::isfinite(P.Y+D.Z) ||
            D.Z>5. || std::abs(P.Y)<=D.Y*.5) return false;
        const unsigned Bit=P.Y>0. ? 1 : 2;
        if (Found&Bit) return false;
        const auto Mm=[](double V,int& Out)
        {
            const double Scaled=V*1000.;
            if (!std::isfinite(Scaled) || std::abs(Scaled)>5000. ||
                std::abs(Scaled-std::round(Scaled))>1.e-6) return false;
            Out=int(std::lround(Scaled));
            return true;
        };
        Seat& A=P.Y>0. ? O.Left : O.Right;
        if (!Mm(std::abs(P.Y)-D.Y*.5,A.Inner) || !Mm(std::abs(P.Y)+D.Y*.5,A.Outer) ||
            !Mm(P.X,A.CentreX) || !Mm(D.X,A.Width) || !Mm(P.Z+D.Z*.5,A.Top)) return false;
        A.CentreX-=Edge;
        if (!Valid(A) || A.Outer>Edge-PostHalf || std::abs(A.CentreX)*2+A.Width>2*PostHalf) return false;
        Found|=Bit;
    }
    if (Found!=3 || O.Left.Top!=O.Right.Top) return false;
    S.Seats=O;
    return true;
}

// Extra diagnostic on the local kit. Homestead still queries actual world
// collision, occupants and egress. Only a seated, unrotated member qualifies.
inline Block RoomClearance(const Echoes::Room& Room,const Survey& S,Pose P)
{
    const Check Fit=Bearing(S.Seats,P,15,S.Socket);
    if (!Fit.Ready()) return Fit.Reason;
    const auto Touch=[](double A,double B,double Half)
    {
        return std::abs(A-B)<Half-1.e-6;
    };
    for (const auto& M : Room.Pieces)
    {
        if (!M.Solid) continue;
        const auto C=M.Centre,D=M.Size;
        if (!(D.X>0. && D.Y>0. && D.Z>0.) || !std::isfinite(C.X+C.Y+C.Z+D.X+D.Y+D.Z))
            return Block::Invalid;
        if (Touch(Edge+double(P.X),1000.*C.X,500.*D.X+.5*P.Size.Width) &&
            Touch(P.Y,1000.*C.Y,500.*D.Y+.5*P.Size.Length) &&
            Touch(S.Seats.Left.Top+.5*P.Size.Depth,1000.*C.Z,500.*D.Z+.5*P.Size.Depth)) return Block::Collision;
    }
    return Block::Clear;
}

// Check the proposed shed against the retained kit, including visible slats
// with no collision. Report the first conflict. All coordinates are local cm.
inline Block PatchClearance(const Echoes::Room& Room,int CurbMm)
{
    if (CurbMm<=0 || CurbMm>200) return Block::Invalid;
    for (const auto& Part : Patch(CurbMm))
    {
        const double Margin=Part.Slope>0. ? 2. : 0.;
        for (const auto& M : Room.Pieces)
        {
            const auto C=M.Centre,D=M.Size;
            if (!(D.X>0. && D.Y>0. && D.Z>0.) || !std::isfinite(C.X+C.Y+C.Z+D.X+D.Y+D.Z))
                return Block::Invalid;
            const double Y=100.*C.Y-Part.Y,Z=100.*C.Z-Part.Z-BearingHeight*.1;
            const double H=Part.Slope,Scale=std::hypot(1.,H);
            if (std::abs(Part.X-100.*C.X)>=Part.Width*.5+50.*D.X-1.e-6 ||
                std::abs(Y)>=Part.HalfY()+Margin*(1.+H)/Scale+50.*D.Y-1.e-6 ||
                std::abs(Z)>=Part.HalfZ()+Margin*(1.+H)/Scale+50.*D.Z-1.e-6) continue;
            // Test the two sheet axes as well as the room axes. The high
            // side is open underneath, even inside the enclosing box.
            if (H>0. && (std::abs(Y+H*Z)>=(Part.Length*.5+Margin)*Scale+50.*(D.Y+H*D.Z)-1.e-6 ||
                         std::abs(Z-H*Y)>=(Part.Depth*.5+Margin)*Scale+50.*(D.Z+H*D.Y)-1.e-6)) continue;
            return Block::Collision;
        }
    }
    return Block::Clear;
}
}
#endif
