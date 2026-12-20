#pragma once
#include "CableStock.h"
#include "../UI/WayfinderII/FieldDevice.h"

class APlayerController;

// Read after camera update. Send the exact last displayed offer. The caller
// arbitrates input, modal ownership and focus. No camera or input takeover.
struct FFieldDevices
{
    static WayfinderII::FDeviceView Read(APlayerController& PC);
    static WayfinderII::FDeviceReply Send(APlayerController& PC,const WayfinderII::FDeviceView& Seen,
        WayfinderII::EDeviceInput Action);
#if WITH_EDITOR
    static bool ReadRoll(APlayerController& PC,uint64& Id,uint64& Revision,int32& Spans,int32 SpanIndex,
        double& PaidCm,double& SlackCm,int32& Number,int32& Side,bool& Installed);
    static bool RollPoint(APlayerController& PC,int32 SpanIndex,int32 Node,FVector& WorldCm);
#endif
    static bool PrepareCable(APlayerController& PC,const Ingenuity::Forge::Cable::Recipe& Stock);
    static bool PrepareWire(APlayerController& PC,Ingenuity::Forge::Copper::Grade Stock);
    static WayfinderII::FDeviceReply Adjust(APlayerController& PC,const WayfinderII::FDeviceView& Seen,bool Released);
    static void Cancel(APlayerController& PC,uint64 Binding);
    static void Retire(APlayerController& PC);
};
