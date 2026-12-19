#pragma once

#include "../Engineering/ReelAssembly.h"

namespace Tether
{
// The host owns the inventory and supplies Inspect() of the installed kit.
// A measured load trial or a drive from another owner cannot arm a shot.
struct FFittedLine
{
    using FReport = Ingenuity::Reel::Report;
    using FId = Ingenuity::Reel::Id;
    static bool Ready(const FReport* R, FId Owner)
    {
        return R && R->State==Ingenuity::Reel::Result::Ready && Owner && R->Device && R->Revision &&
            R->Motor.Owner==Owner && R->Motor.Device==R->Device && R->Motor.Revision==R->Revision &&
            R->Motor.Valid() && R->Motor.RadiusM==R->RadiusM && R->Motor.InertiaKgM2>0. &&
            R->ReachM>0. && R->ReachM<=10000. && R->DiameterM>0. && R->DiameterM<=.1 &&
            R->RadiusM>0. && R->RadiusM<R->RimM && R->RimM<=1. &&
            R->DistanceM==0. && R->InputJ==0.;
    }

    // Equipment generation is separate from the parts revision. A rejected
    // binding has no valid mount and will fail the normal launch admission.
    static Ingenuity::LineV1::End Mount(const FReport& R, FId Owner, Ingenuity::Flex::Point Tip)
    {
        if (!Ready(&R,Owner)) return {};
        return {Owner,R.Device,R.Revision,{},Tip};
    }
};
}
