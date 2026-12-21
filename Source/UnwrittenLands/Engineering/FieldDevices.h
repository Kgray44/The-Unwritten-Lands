#pragma once
#include "CableStock.h"
#include "../UI/WayfinderII/FieldDevice.h"

class APlayerController;

// Read after camera update. Send the exact last displayed offer. The caller
// arbitrates input, modal ownership and focus. No camera or input takeover.
#if WITH_EDITOR
namespace Ingenuity::Forge { enum class Kind : unsigned char; }
#endif
struct FFieldDevices
{
    static WayfinderII::FDeviceView Read(APlayerController& PC);
    static WayfinderII::FDeviceReply Send(APlayerController& PC,const WayfinderII::FDeviceView& Seen,
        WayfinderII::EDeviceInput Action,bool FromWorkshop=false);
#if WITH_EDITOR
    // One cut run on a four-stand rig. Never generate or consume an offer.
    struct FCircuit
    {
        uint64 Id=0,Revision=0;
        uint32 Part[2][6]{};
        int32 Pin[2][6]{};
        double Amps[6]{},Ohms[6]{},LampW=0.,Omega=0.,LeadOhms=0.,BalanceJ=0.;
        int32 Cores=0,Complete=0,Energized=0,Wires=0;
        bool Metered[6]{},Closed=false,Turning=false,Trip=false;
    };
    static bool ReadCircuit(APlayerController& PC,FCircuit& Out);
    static bool RollTip(APlayerController& PC,int32 Side,int32 Number,FVector& WorldCm);
    static bool FieldPart(APlayerController& PC,Ingenuity::Forge::Kind Wanted,uint32& Id,
        FVector& Body,FVector& Post0,FVector& Post1,FTransform& Base);
    static bool GroundPreview(APlayerController& PC,bool Cancelled);
    static bool InspectLoad(APlayerController& PC,FVector* Aim);
    static bool InspectCuts(APlayerController& PC,int32 Index,FVector& Aim,bool Passive=false);
    static bool ReadRoll(APlayerController& PC,uint64& Id,uint64& Revision,int32& Spans,int32 SpanIndex,
        double& PaidCm,double& SlackCm,int32& Number,int32& Side,bool& Installed);
    static bool RollPoint(APlayerController& PC,int32 SpanIndex,int32 Node,FVector& WorldCm);
#endif
    static bool PrepareCable(APlayerController& PC,const Ingenuity::Forge::Cable::Recipe& Stock);
    static bool PrepareWire(APlayerController& PC,Ingenuity::Forge::Copper::Grade Stock);
    static WayfinderII::FDeviceReply Adjust(APlayerController& PC,const WayfinderII::FDeviceView& Seen,bool Released);
    static void Cancel(APlayerController& PC,uint64 Binding);
    static bool EquipCutter(APlayerController& PC);
    static bool CutterHeld(APlayerController& PC);
    static void StowCutter(APlayerController& PC);
    static void Retire(APlayerController& PC);
};
