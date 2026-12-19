#pragma once
#include "../UI/WayfinderII/FieldDevice.h"

class APlayerController;

// Read after camera update. Send the exact last displayed offer. The caller
// arbitrates input, modal ownership and focus. No camera or input takeover.
struct FFieldDevices
{
    static WayfinderII::FDeviceView Read(APlayerController& PC);
    static WayfinderII::FDeviceReply Send(APlayerController& PC,const WayfinderII::FDeviceView& Seen,
        WayfinderII::EDeviceInput Action);
    static void Cancel(APlayerController& PC,uint64 Binding);
    static void Retire(APlayerController& PC);
};
