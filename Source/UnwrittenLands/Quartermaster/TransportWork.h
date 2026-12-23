#pragma once
#include "../Engineering/Transmission.h"
#include "../Engineering/StorageDC.h"
#include <algorithm>
#include <cstdint>

namespace Quartermaster
{
// Audit actual Ingenuity transmission/electrical receipts and host-measured
// motion. This is not a tram solver or a release/brake controller.
struct TramMass {std::uint64_t Id;double Kg,StartM,EndM;};
struct TramWork
{
    double Seconds=0,KineticBeforeJ=0,KineticAfterJ=0,DriveInputJ=0,BrakeJ=0,MechanicalLossJ=0,OtherUsefulJ=0;
    Ingenuity::TransmissionWork Transmission{};
    Ingenuity::Forge::Copper::ReceiptDC Electrical{};
    bool ControlSafe=false;
};
enum class WorkStatus : std::uint8_t {Balanced,Unbalanced,Blocked,Invalid};
struct TramAudit
{
    WorkStatus Status=WorkStatus::Invalid;
    double GravityJ=0,ResidualJ=0,TransmissionResidualJ=0,ElectricalResidualJ=0;
};
inline TramAudit AuditTramWork(std::span<const TramMass> Mass,const TramWork& W)
{
    if(!W.ControlSafe)return {WorkStatus::Blocked};
    constexpr double MaxWork=1e12;
    const auto Work=[](double V){return std::isfinite(V)&&V>=0&&V<=MaxWork;};
    const auto Signed=[](double V){return std::isfinite(V)&&std::abs(V)<=MaxWork;};
    if(Mass.empty()||Mass.size()>64||!std::isfinite(W.Seconds)||W.Seconds<=0||W.Seconds>3600||
        !Work(W.KineticBeforeJ)||!Work(W.KineticAfterJ)||!Work(W.DriveInputJ)||
        !Work(W.BrakeJ)||!Work(W.MechanicalLossJ)||!Work(W.OtherUsefulJ))return {};
    const auto& T=W.Transmission;const auto& E=W.Electrical;
    if(!T.Valid||!Work(T.InputJ)||!Work(T.UsefulJ)||!Work(T.LossJ)||
        !std::isfinite(E.Seconds)||std::abs(E.Seconds-W.Seconds)>1e-6||
        !Work(E.ShaftJ)||!Signed(E.StoredChangeJ)||!Work(E.ResistiveJ)||
        !Work(E.ConversionJ)||!Work(E.ChargeLossJ))return {};
    TramAudit R;
    for(std::size_t I=0;I<Mass.size();++I) {
        const auto& M=Mass[I];
        if(!M.Id||!std::isfinite(M.Kg)||M.Kg<=0||M.Kg>1e6||
            !std::isfinite(M.StartM)||!std::isfinite(M.EndM)||
            std::abs(M.StartM)>1e5||std::abs(M.EndM)>1e5)return {};
        for(std::size_t J=0;J<I;++J)if(Mass[J].Id==M.Id)return {};
        R.GravityJ+=M.Kg*9.81*(M.StartM-M.EndM);
    }
    const auto Scale=std::max({1.,std::abs(R.GravityJ),W.DriveInputJ,W.KineticBeforeJ,
        W.KineticAfterJ,W.BrakeJ,W.MechanicalLossJ,T.InputJ,T.UsefulJ,T.LossJ,
        E.ShaftJ,std::abs(E.StoredChangeJ),E.ResistiveJ,E.ConversionJ,E.ChargeLossJ});
    const auto Tolerance=1e-6*Scale+1e-6;
    R.ResidualJ=R.GravityJ+W.KineticBeforeJ-W.KineticAfterJ+W.DriveInputJ-
        T.InputJ-W.BrakeJ-W.MechanicalLossJ;
    R.TransmissionResidualJ=T.InputJ-T.UsefulJ-T.LossJ;
    R.ElectricalResidualJ=E.BalanceJ();
    // The generator shaft work is one destination for transmission useful
    // work, not an additional source. Electrical resistive work may include
    // heaters/lamps, and must not be counted again as mechanical output.
    const auto Partition=T.UsefulJ-E.ShaftJ-W.OtherUsefulJ;
    R.Status=std::abs(R.ResidualJ)<=Tolerance&&std::abs(R.TransmissionResidualJ)<=Tolerance&&
        std::abs(R.ElectricalResidualJ)<=Tolerance&&std::abs(Partition)<=Tolerance?
        WorkStatus::Balanced:WorkStatus::Unbalanced;
    return R;
}
}
