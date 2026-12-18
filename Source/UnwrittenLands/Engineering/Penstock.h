#pragma once

#include "Fittings.h"
#include "../Hydrology/PortV1.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace Ingenuity::Fittings
{
struct Meter
{
    bool Valid=false;
    const char* Why="Invalid transfer";
    // Signed A to B. Head and DropPa are the mean free-surface difference
    // and its hydrostatic equivalent, not local pipe pressure readings.
    // SpeedMs is the magnitude of the accepted mean bore velocity.
    double FlowM3s=0.,HeadM=0.,LossM=0.,SpeedMs=0.,HeatJ=0.,LengthM=0.,DropPa=0.;
    int64 SignedUL=0;
};

namespace PenstockDetail
{
inline constexpr double TankArea=.30, Bore=.08, PipeArea=std::numbers::pi*Bore*Bore/4.;
inline constexpr double Gravity=9.80665, Weight=1000.*Gravity;
inline constexpr int64 Capacity=240000000;

using FitDetail::Finite;

inline bool Fits(const Confluence::PortV1::FStore& S,const Piece& Tank)
{
    return Confluence::PortV1::Valid(S) && S.World!=S.Id && S.CapacityUL==Capacity &&
        Finite(S.AreaM2) && S.AreaM2==TankArea && Finite(S.FloorM) &&
        std::abs(S.FloorM-.01*Tank.Pos.Z)<1.e-10;
}

inline bool Current(const Route& Path,const Route& Fresh)
{
    return Fresh.Valid && Path.Valid && Fresh.Count>=2 && Path.Count==Fresh.Count &&
        Path.Order==Fresh.Order && Path.Entry==Fresh.Entry && Path.Snapshot==Fresh.Snapshot &&
        Path.Forward==Fresh.Forward && Path.Reverse==Fresh.Reverse;
}
}

// The host binds the ordered IDs to the placed tanks and serializes calls.
// Revalidate the cached path including valve settings and piece identities.
// Only Commit can change a volume. There is no stored pipe volume or runner.
inline Meter Transfer(Confluence::PortV1::FStore& A,Confluence::PortV1::FStore& B,
                      const Bed& L,const Route& Path,double Seconds)
{
    using namespace PenstockDetail;
    auto Reject=[](const char* Why) { Meter Bad; Bad.Why=Why; return Bad; };
    if (!Finite(Seconds) || Seconds<=0. || Seconds>1.) return Reject("Invalid step");
    if (L.Count<2 || L.Count>int(L.Parts.size()) || !Current(Path,Trace(L)))
        return Reject("Recheck the pipe route");
    if (&A==&B || A.Id==B.Id || A.World!=B.World || !Fits(A,L.Parts[Path.Order[0]]) ||
        !Fits(B,L.Parts[Path.Order[Path.Count-1]])) return Reject("Check tank binding");

    Meter M;
    // Fixture coefficients for a primed constant-bore line. Darcy factor
    // 0.025, entry 0.5, discharge 1, two 20 cm legs per sharp bend.
    double K=.5+1.;
    bool Closed=false;
    for (int I=1;I<Path.Count-1;++I)
    {
        const auto& P=L.Parts[Path.Order[I]];
        M.LengthM+=P.Type==Kind::Pipe ? .01*P.Length : .4;
        switch (P.Type)
        {
            case Kind::Pipe: break;
            case Kind::Elbow: K+=.9; break;
            case Kind::Check: K+=2.; break;
            case Kind::Valve:
                if (P.Opening<0 || P.Opening>4) return Reject("Invalid valve setting");
                if (!P.Opening) Closed=true;
                else
                {
                    // Approximate gate contraction at one to four quarter turns.
                    const double Contraction=4./P.Opening-1.;
                    K+=.2+Contraction*Contraction;
                }
                break;
            default: return Reject("Invalid connection");
        }
    }
    K+=.025*M.LengthM/Bore;
    const double Head=(A.FloorM-B.FloorM)+double(A.VolumeUL-B.VolumeUL)/1.e9/TankArea;
    const bool Reverse=Head<0.;
    const auto& Source=Reverse ? B : A;
    const auto& Sink=Reverse ? A : B;
    const char* Hold=nullptr;
    if (Closed) Hold="Valve closed";
    else if (Head==0.) Hold="Equal water levels";
    else if (Reverse ? !Path.Reverse : !Path.Forward) Hold="Check valve seated";
    else if (!Source.VolumeUL) Hold="Source empty";
    else if (Sink.VolumeUL==Sink.CapacityUL) Hold="Receiver full";

    // Q = Rate*sqrt(|H|). Both equal-area free surfaces move, so sqrt(|H|)
    // falls linearly at Rate/TankArea until equilibrium. Integrate over
    // this step before PortV1 limits by available space and whole microlitres.
    const double Rate=PipeArea*std::sqrt(2.*Gravity/K);
    const double Root=std::sqrt(std::abs(Head));
    const double Fall=std::min(Root,Rate*Seconds/TankArea);
    const double Mean=Hold ? 0. : TankArea*Fall*(Root-.5*Fall)/Seconds;
    // K already throttles the volume. Reserve no extra head and set shaft
    // efficiency to zero: all accepted potential becomes dissipation.
    const Confluence::PortV1::FRequest Request{
        A.World,A.Id,B.Id,A.Revision,B.Revision,Seconds,Reverse ? -Mean : Mean,Rate*Root,0.,0.};
    auto NextA=A,NextB=B;
    const auto Receipt=Confluence::PortV1::Commit(NextA,NextB,Request);
    if (!Receipt || Receipt->AvailableJ!=0. || Receipt->SignedUL!=A.VolumeUL-NextA.VolumeUL ||
        Receipt->SignedUL!=NextB.VolumeUL-B.VolumeUL) return Reject("Transfer refused");

    M.Valid=true;
    M.SignedUL=Receipt->SignedUL;
    M.FlowM3s=Receipt->SignedM3s;
    M.SpeedMs=std::abs(M.FlowM3s)/PipeArea;
    M.LossM=Receipt->NetHeadM;
    M.HeadM=M.SignedUL ? (Reverse ? -M.LossM : M.LossM) : Head;
    M.DropPa=Weight*M.HeadM;
    M.HeatJ=Weight*M.LossM*std::abs(Receipt->SignedM3);
    M.Why=Hold ? Hold : !M.SignedUL ? "Below one microlitre" : Reverse ? "B to A" : "A to B";
    if (!Finite(M.HeatJ) || M.HeatJ<0. || !Finite(M.DropPa) || !Finite(M.SpeedMs))
        return Reject("Invalid receipt");
    if (M.SignedUL)
    {
        A=NextA;
        B=NextB;
    }
    return M;
}
}
