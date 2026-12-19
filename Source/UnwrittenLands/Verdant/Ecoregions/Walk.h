#pragma once
#include "Traverse.h"

namespace Verdant::Ecoregions::Traverse
{
// Private V15 driver for Core. Island metres from the grounded pawn's
// feet, never a view origin. The caller owns movement, floor checks and
// cancellation if the world, collision or clearance ticket changes.
struct Guidance
{
    double East,North,RemainingM;
    unsigned Target;
    bool Finished;
    std::optional<Stop> Reached;
};

class Walk
{
    unsigned Next=0;
    std::uint64_t Ticket=0;
    double LastX=0.,LastY=0.;
    bool Failed=false,Reverse=false;
    const Route* Bound=nullptr;

public:
    explicit Walk(bool Backward=false):Reverse(Backward) {}

    // Bind a single Walk to one immutable selected route. An unexpected
    // jump, missed corridor, airborne sample or changed ticket ends the run.
    std::optional<Guidance> Step(const Route& R,std::uint64_t CurrentTicket,
        double X,double Y,double FeetM,bool Grounded)
    {
        auto StopRun=[&]() -> std::optional<Guidance> { Failed=true; return {}; };
        if (Failed || !Grounded || !CurrentTicket || R.Path.size()<2 || Next>=R.Path.size() ||
            !std::isfinite(X+Y+FeetM)) return StopRun();
        const unsigned Last=unsigned(R.Path.size()-1);
        auto Index=[&](unsigned StepIndex){return Reverse ? Last-StepIndex : StepIndex;};
        std::optional<Stop> Reached;
        if (!Next)
        {
            const auto& Start=R.Path[Index(0)];
            if (std::hypot(X-Start.X,Y-Start.Y)>.30 || std::abs(FeetM-Start.GroundM)>.35)
                return StopRun();
            Bound=&R;
            Reached=Reverse ? Stop::Upland : Stop::Bank;
            Ticket=CurrentTicket;
            Next=1;
        }
        else if (Bound!=&R || CurrentTicket!=Ticket || std::hypot(X-LastX,Y-LastY)>1.) return StopRun();
        LastX=X; LastY=Y;
        const auto& A=R.Path[Index(Next-1)];
        const auto& B=R.Path[Index(Next)];
        const double U=B.X-A.X,Vv=B.Y-A.Y;
        if (std::abs(U)+std::abs(Vv)!=4. || U*Vv!=0.) return StopRun();
        const double T=std::clamp(((X-A.X)*U+(Y-A.Y)*Vv)/16.,0.,1.);
        if (std::hypot(X-A.X-T*U,Y-A.Y-T*Vv)>.45 ||
            std::abs(FeetM-std::lerp(A.GroundM,B.GroundM,T))>.52) return StopRun();
        if (std::hypot(X-B.X,Y-B.Y)<=.24)
        {
            for (unsigned I=1;I+1<Stops;++I)
                if (R.Stations[I]==Index(Next)) Reached=Stop(I);
            if (++Next==R.Path.size())
                return Guidance{0.,0.,0.,Index(Last),true,Reverse ? Stop::Bank : Stop::Upland};
        }
        const auto& Aim=R.Path[Index(Next)];
        const double D=std::hypot(Aim.X-X,Aim.Y-Y);
        return Guidance{(Aim.X-X)/D,(Aim.Y-Y)/D,D+4.*double(R.Path.size()-Next-1),Index(Next),false,Reached};
    }
};
}
