#if !defined(UE_BUILD_DEVELOPMENT)
#include "../FieldAccess.h"
#include <cassert>
#include <limits>

int main()
{
    using namespace FieldKit;
    FFieldAccess S;
    assert(S.BlocksNewInteraction() && !S.CanTryEquip(true) && !S.CanTryShutter());
    S.Local=true;
    assert(!S.BlocksNewInteraction() && !S.CanTryEquip(true));
    S.CaptureFrame=true; // quick O with no camera
    assert(S.BlocksNewInteraction());
    S.CaptureFrame=false;
    S.Installed=S.InputAllowed=true;
    assert(S.CanTryEquip(true) && !S.CanTryEquip(false));
    for (auto Flag : {&FFieldAccess::CommandDown,&FFieldAccess::InspectReserved,&FFieldAccess::CaptureFrame})
    {
        S.*Flag=true;
        assert(S.BlocksNewInteraction() && !S.CanTryEquip(true));
        S.*Flag=false;
    }
    // Actual mechanism: the goal is already stowed while the hands are busy.
    Mechanism M;
    auto Read=[&]()
    {
        S.Phase=M.State;
        S.InspectReserved=M.Goal!=Intent::Stowed;
    };
    M.Set(Intent::Raised);
    M.Advance(1.);
    M.Set(Intent::Stowed);
    Read();
    assert(S.Phase==Phase::Lowering && S.BlocksNewInteraction());
    M.Advance(.3);
    Read();
    assert(!S.InspectReserved && S.Phase==Phase::Stowing && S.BlocksNewInteraction());
    M.Interrupt();
    Read();
    assert(!S.Active() && !S.BlocksNewInteraction());
    S.Reviewing=true;
    assert(!S.PreviewReady && S.BlocksNewInteraction());
    S.Reviewing=false;
    S.Finder=S.ShutterIdle=true;
    S.Phase=Phase::Viewing;
    assert(!S.HasReadings() && !S.CanTryShutter());
    S.HorizontalDegrees=S.Settings.Degrees();
    S.AppliedFocusCm=1234.;
    S.AppliedFStop=4.;
    assert(S.HasReadings() && S.CanTryShutter());
    for (Phase P : {Phase::Equipping,Phase::Held,Phase::Raising,Phase::Viewing,Phase::Focusing,
                    Phase::Capturing,Phase::Lowering,Phase::Stowing})
    {
        S.Phase=P;
        assert(S.BlocksNewInteraction() && !S.CanTryEquip(true));
        assert(S.CanTryShutter()==(P==Phase::Viewing));
    }
    S.Phase=Phase::Viewing;
    for (auto Flag : {&FFieldAccess::Local,&FFieldAccess::Installed,&FFieldAccess::InputAllowed,
                      &FFieldAccess::Finder,&FFieldAccess::ShutterIdle,&FFieldAccess::Saving,
                      &FFieldAccess::CaptureFrame,&FFieldAccess::Reviewing})
    {
        S.*Flag=!(S.*Flag);
        assert(!S.CanTryShutter());
        S.*Flag=!(S.*Flag);
    }
    S.HorizontalDegrees+=.06;
    assert(!S.HasReadings());
    S.HorizontalDegrees=S.Settings.Degrees();
    S.AppliedFocusCm=std::numeric_limits<double>::quiet_NaN();
    assert(!S.CanTryShutter());
    S.AppliedFocusCm=30.;
    S.AppliedFStop=0.;
    assert(!S.HasReadings());
}
#endif
