#include "../WayfinderHUD.h"

#if __has_include("../../Homestead/HomeIntent.h")
#include "Placement.h"
#include "TimerManager.h"

void AWayfinderHUD::ConfigureConstruction(FKey Use,const TArray<FKey>& Commands)
{
    CancelConstruction();
    Construction.Reset();
    WayfinderII::FBuildKeys Keys;
    if (Commands.Num()!=UE_ARRAY_COUNT(Keys.Commands)) return;
    Keys.Use=Use;
    for (int I=0;I<Commands.Num();++I) Keys.Commands[I]=Commands[I];
    Construction=MakeShared<WayfinderII::FPlacement>(Keys);
}

void AWayfinderHUD::UseFieldTarget()
{
    if (Construction && Session) Construction->Use(*Session);
}

void AWayfinderHUD::OpenConstruction()
{
    if (Construction && Session) Construction->Open(Session.ToSharedRef());
}

void AWayfinderHUD::ConstructionInput(int32 Command)
{
    if (Construction && Command>=0 && Command<int32(WayfinderII::EBuildControl::Count))
        Construction->Command(WayfinderII::EBuildControl(Command));
}

bool AWayfinderHUD::ConstructionActive() const
{
    return Construction && Construction->Active();
}

void AWayfinderHUD::CancelConstruction()
{
    if (ConstructionTimer.IsValid() && GetWorld()) GetWorldTimerManager().ClearTimer(ConstructionTimer);
    if (Construction) Construction->Cancel();
}

void AWayfinderHUD::DrawConstruction()
{
    if (Construction && Session) Construction->Draw(*Session,Canvas);
}
#else
// No input registration, component creation or trial startup on stock builds.
void AWayfinderHUD::ConfigureConstruction(FKey,const TArray<FKey>&) {}
void AWayfinderHUD::UseFieldTarget() {}
void AWayfinderHUD::OpenConstruction() {}
void AWayfinderHUD::ConstructionInput(int32) {}
bool AWayfinderHUD::ConstructionActive() const { return false; }
void AWayfinderHUD::CancelConstruction() {}
void AWayfinderHUD::DrawConstruction() {}
#endif
