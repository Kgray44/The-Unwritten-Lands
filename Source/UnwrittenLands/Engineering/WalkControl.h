#pragma once
#include "WorkshopDrive.h"

namespace Ingenuity::Forge::Spatial
{
// The station is closed. Only a visible, physically reachable control
// can issue an operation. Access to the editor is never restored here.
struct WalkControl
{
    Id Item=0;
    Operation Op=Operation::Switch;
    Vec Target{};
    bool WasTurning=false,WasClosed=false;
    Reply Gate{};
    const char* Verb() const
    {
        if (Op==Operation::Switch) return WasClosed ? "Open switch" : "Close switch";
        return WasTurning ? "Brake" : "Turn crank";
    }
    bool Same(const WalkControl& Other) const
    {
        return Item && Item==Other.Item && Op==Other.Op && WasTurning==Other.WasTurning &&
            WasClosed==Other.WasClosed && Gate.Status==Result::Available &&
            Other.Gate.Status==Result::Available && (Target-Other.Target).Norm()<=12.;
    }
    static bool Clear(const Layout& L,Vec From,Vec Target,Id Ignore,int OwnAxle=-1)
    {
        const auto Offset=Target-From;
        const double Length=Offset.Norm();
        if (!(Length>.01 && Length<3000.)) return false;
        const auto Unit=Offset*(1./Length);
        for (int I=0;I<L.Count;++I) if (L.Parts[I].Id!=Ignore && I!=OwnAxle)
        {
            const double D=SurfaceHit(From,Unit,L.Parts[I]);
            if (D>0. && D<Length-.2) return false;
        }
        return true;
    }
    static WalkControl Query(const Workbench& W,Grant Right,Vec Eye,Vec Camera,Vec Aim)
    {
        WalkControl Out;
        if (Right.Mode!=Access::Edit || !Right.Binding || !Right.Installation ||
            !(Eye.X<=-110. && Eye.X>=-405. && Camera.X< -100. && Aim.X>0.) ||
            !(std::abs(Aim.Norm()-1.)<1.e-5)) return Out;
        const auto& L=W.C.Built;
        const auto Picked=Nearest(L,Camera,Aim);
        if (!Picked.Item || Picked.Pin>=0) return Out;
        const int I=L.Index(Picked.Item);
        if (I<0) return Out;
        const auto& P=L.Parts[I];
        const bool Crank=P.Type==Kind::Crank;
        if (!Crank && P.Type!=Kind::Switch) return Out;
        if (Crank && I!=W.C.Network.Root) return Out;
        const auto Point=Camera+Aim*Picked.Distance;
        if ((Point-Eye).Norm()>250. || (Crank && (P.Pos-Eye).Norm()>185.) ||
            !Clear(L,Eye,Point,P.Id)) return Out;
        Out.Item=P.Id;
        Out.Op=Crank ? Operation::Crank : Operation::Switch;
        Out.Target=Point;
        Out.WasTurning=W.C.Power.Turning;
        Out.WasClosed=P.Closed;
        Out.Gate=W.Can(Right,Detail::Mark(Right,W.C),Out.Op,P.Id);
        return Out;
    }
};
}
