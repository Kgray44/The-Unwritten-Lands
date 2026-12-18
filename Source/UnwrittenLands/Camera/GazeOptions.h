#pragma once

// Values from a Wayfinder draft. No profile, device, UObject or disk state.
// Zero response is immediate. Preset 1 is the original Windward trial.
namespace FreeGaze
{
struct FCameraOptions
{
    int Shoulder = 22, BlendMs = 400, Response = 1;
    int BobPercent = 75, SprintFov = 0, AnticipationCm = 0;
    int EyeDegrees = 0, BreathPercent = 50, LandingPercent = 75, PivotCm = 38;
    int Vertical = 1, Recovery = 1, Recenter = 1;

    // Ordered as Wayfinder v8. Older profiles split the walking strength
    // into the three channels it previously controlled.
    int RunPercent = 75, SwayPercent = 75, AccelPercent = 75, RotationPercent = 100;

    constexpr bool Valid() const
    {
        auto Between = [](int N, int Min, int Max){ return N>=Min && N<=Max; };
        return Between(Shoulder,-55,55) && Between(BlendMs,0,1000) &&
            Between(Response,0,2) && Between(BobPercent,0,100) && Between(SprintFov,0,4) &&
            Between(AnticipationCm,0,60) && (EyeDegrees==0 || Between(EyeDegrees,65,110)) &&
            Between(BreathPercent,0,100) && Between(LandingPercent,0,100) &&
            Between(PivotCm,0,65) && Between(Vertical,0,2) &&
            Between(Recovery,0,2) && Between(Recenter,0,2) &&
            Between(RunPercent,0,100) && Between(SwayPercent,0,100) &&
            Between(AccelPercent,0,100) && Between(RotationPercent,0,100);
    }

    constexpr float FollowRate() const { return Response==0 ? 0.f : Response==1 ? 22.f : 16.f; }
    constexpr float HeightRate() const { return Vertical==0 ? 0.f : Vertical==1 ? 14.f : 10.f; }
    constexpr float RestoreRate() const { return Recovery==0 ? 0.f : Recovery==1 ? 12.f : 9.f; }
    constexpr float ReturnRate() const { return Recenter==0 ? 0.f : Recenter==1 ? 14.f : 10.f; }
};
}
