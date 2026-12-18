#pragma once

#include <algorithm>
#include <cmath>

namespace FreeGaze
{
// Keep a live optical request across a stalled frame only when the same rig
// barely moved. A real cut (including a same-position travel notification)
// clears the walker and its request before the next solve.
inline bool KeepLensAfterGap(double Dt, double TravelSquared, bool SameRig, bool LiveOwner)
{
    return Dt>.5 && std::isfinite(Dt) && SameRig && LiveOwner &&
        TravelSquared>=0. && TravelSquared<=1.;
}

inline double Alpha(double Rate, double Dt)
{
    return Rate > 0. && std::isfinite(Dt) ? -std::expm1(-Rate * std::max(0., Dt)) : 1.;
}

inline double Approach(double Current, double Target, double Rate, double Dt)
{
    return Current+(Target-Current)*Alpha(Rate,Dt);
}

// Use the upper torso only as a forward clearance constraint when it
// folds over the legs. Neither the camera axes nor its height follow a bone.
inline double CollarClearance(double Forward, double Below, double Reach)
{
    if (!std::isfinite(Forward+Below+Reach) || Forward<4. || Below<4.) return 0.;
    // Reserve space for the fabric above the arm and the lower half-frustum.
    return std::clamp(Forward + std::min(60.,Below)*.55 + 9. - Reach,0.,24.);
}

// The full fitted reach clears the tunic when looking down or seated.
// At the horizon bring the pivot back toward the neck for turns in place.
inline double ViewReach(double Rig, double Pitch, double Seated)
{
    const double T = std::clamp((-Pitch-12.)/44.,0.,1.);
    const double Need = std::max(T*T*(3.-2.*T),std::clamp(Seated,0.,1.));
    return Rig-std::max(0.,Rig-14.)*(1.-Need);
}

inline double ShoulderArc(double Eye, double Shoulder)
{
    const double Side=std::clamp(Shoulder/22.,-1.,1.);
    return Side*550.*Eye*Eye*Eye*(1.-Eye);
}

// Blend away from a rear obstruction's inward lift as the camera approaches
// the eye. At the eye, keep the compressed horizontal reach and ask the
// world sweep to validate the posture height instead of diving into the chest.
inline double EyeHeightWeight(double Eye, double Optical)
{
    const double T=std::clamp((Eye-.70)/.25,0.,1.);
    return T*T*(3.-2.*T)*(1.-std::clamp(Optical,0.,1.));
}

// Only soften the downward travel of the boom, never optical pitch.
// Keep an unobstructed shoulder out of the grass at the walker's feet.
// Actual slopes and obstacles are still handled by the camera sweep.
inline double ArmPitch(double Aim, double DropRoom, double Distance)
{
    if (Aim <= 0. || !(Distance > 0.)) return Aim;
    constexpr double Degrees = 57.29577951308232;
    const double Limit = Degrees*std::asin(std::clamp(DropRoom/Distance,.01,1.));
    const double Range = .35*Limit;
    const double Knee = Limit-Range;
    return Aim<=Knee ? Aim : Knee+Range*std::tanh((Aim-Knee)/Range);
}

inline double PitchAtWeight(double Limited, double Weight)
{
    if (Limited<=0.) return Limited;
    const double T=std::clamp(Weight/.66,0.,1.);
    return Limited*(1.-T*T*(3.-2.*T));
}

// Integrate x' = rate * (target - x) over a linearly travelling target.
// Store x - target to keep precision far from the origin. At constant speed
// this converges to -speed / rate, independent of the sampling interval.
inline double Lag(double Offset, double Travel, double Rate, double Dt, double Limit)
{
    if (!(Rate > 0.) || !(Dt > 0.) || Dt > .5 || !std::isfinite(Offset + Travel)) return 0.;
    const double A = Alpha(Rate, Dt);
    return std::clamp(Offset * (1.-A) - Travel * (A / (Rate * Dt)), -Limit, Limit);
}

// Critically damped position following a linearly moving target. Preserve
// the world velocity through a brake or reversal. A zero response disables
// all stored momentum. Raw camera rotation never enters this calculation.
struct FFollowAxis
{
    double Velocity=0.;
    double Advance(double Offset,double Travel,double Rate,double Dt,double Limit)
    {
        if (!(Rate>0.) || Dt<0. || Dt>.5 || !std::isfinite(Offset+Travel+Rate+Dt))
        {
            Velocity=0.;
            return 0.;
        }
        if (Dt==0.) return Offset;
        const double W=2.*Rate, V=Travel/Dt, E=std::exp(-W*Dt);
        const double Steady=-2.*V/W;
        const double A=Offset-Steady, B=Velocity-V+W*A;
        const double Next=Steady+(A+B*Dt)*E;
        Velocity=std::clamp(V+(B-W*(A+B*Dt))*E,-1100.,1100.);
        if (std::abs(Next)>Limit) Velocity=std::clamp(V,-760.,760.);
        return std::clamp(Next,-Limit,Limit);
    }
};

// Slew-limit only the released free-look offset. The new input delta is
// never filtered. Integrate the capped and exponential portions analytically.
inline double ReturnAngle(double Value, double Dt, double Rate=14., double Cap=330.)
{
    if (!std::isfinite(Value) || !std::isfinite(Dt) || !(Rate>0. && Cap>0.) || Dt>.5) return 0.;
    if (Dt<=0.) return Value;
    const double A=std::abs(Value);
    const double Knee=Cap/Rate;
    const double Linear=std::max(0.,(A-Knee)/Cap);
    const double Next=Dt<Linear ? A-Cap*Dt : std::min(A,Knee)*std::exp(-Rate*(Dt-Linear));
    return std::copysign(Next,Value);
}

// The shoulder framing has mass. The turn response affects position
// only. A brisk turn leads with the view, then the boom settles behind it.
// Use actual travel speed to open the frame and ease back after braking.
struct FShoulderMotion
{
    double Drag=0., Side=0., Pace=0., Room=0.;
    // Exact response of two coupled first-order stages for a held speed
    // or turn rate. The second stage sees the whole interval, including
    // during a hitch and when forecasting several frames in one step.
    static void FollowPair(double& X, double& Y, double Goal, double A, double B, double Dt)
    {
        const double U=Alpha(A,Dt), V=Alpha(B,Dt);
        Y+=(Goal-Y)*V+(X-Goal)*(B/(B-A))*(V-U);
        X+=(Goal-X)*U;
    }
    void Advance(double Turn, double Speed, double Dt, double Rate, bool Reset)
    {
        if (Reset || !(Rate>0.) || Dt>.5 || !std::isfinite(Turn+Speed+Rate+Dt))
        {
            *this={};
            return;
        }
        if (!(Dt>0.)) return;
        const double Follow=std::clamp(Rate/22.,.5,2.);
        const double Load=std::clamp(Speed/760.,0.,1.);
        FollowPair(Pace,Room,Load*Load,8.*Follow,(Load*Load>Room ? 9. : 5.6)*Follow,Dt);
        // An angular cut says nothing about the walker's speed.
        if (std::abs(Turn)>60.) Drag=Side=0.;
        else
        {
            const double Goal=std::clamp(-Turn/(Dt*13.*Follow),-13.,13.);
            FollowPair(Drag,Side,Goal,13.*Follow,18.*Follow,Dt);
        }
    }
    double Sway(double Distance) const
    {
        return -Side*std::min(1.45,Distance*.0045);
    }
    double Pullback(double Distance) const { return Room*std::min(48.,Distance*.135); }
};

// Work in centimetres. The last evaluated pelvis and ankles time the
// weight transfer. No second animation evaluation or simulated step clock.
struct FGaitPose
{
    double PelvisZ = 0., LeftZ = 0., RightZ = 0.;
    bool Usable() const
    {
        return std::isfinite(PelvisZ+LeftZ+RightZ) &&
            PelvisZ-std::max(LeftZ,RightZ)>12. && PelvisZ-std::min(LeftZ,RightZ)<180.;
    }
};

// Read one confirmed sole contact from the character's evaluated motion.
// Pending material wetness outlasts a crossing and cannot time a step.
struct FWaterPlant
{
    double Stamp=-1., Depth=0.;
    bool Left=false;
    // The gear is live but has not yet published a contact.
    bool Ready=false;
};

struct FWadingSupport
{
    double Seen=-1., Load=0., Shift=0.;
    bool AwaitingFirst=false;
    void Advance(const FWaterPlant& Foot, double Dt, double Travel, bool Enabled)
    {
        // Ignore the stored footprint on entry, after cuts, and on clock
        // rollback. An unsupported foot has no sample to replay.
        const bool Known=std::isfinite(Foot.Stamp) && Foot.Stamp>=0.;
        const bool Fresh=Known && (Seen>=0. || AwaitingFirst) && Foot.Stamp>Seen;
        // Distinguish seeing the gear empty before a first wet step
        // from starting the camera with a footprint already stored.
        AwaitingFirst=Foot.Ready && !Known && Seen<0. && Enabled && Dt>=0. && Dt<=.5;
        // Keep the highest observed stamp until an explicit camera reset.
        // Short exposure gaps or late packets cannot re-arm an old plant.
        if (!Known || Foot.Stamp<Seen || !(Travel>0.) || !std::isfinite(Foot.Depth)) Load=0.;
        if (Known && Foot.Stamp>Seen) Seen=Foot.Stamp;
        if (!Enabled || !(Dt>=0. && Dt<=.5))
        {
            Load=Shift=0.;
            return;
        }
        if (Fresh && Travel>0. && std::isfinite(Foot.Depth))
        {
            // Start at the sole, saturate at the upper boot. Wet sand and
            // an airborne foot do not produce a second swaying cycle.
            const double Wet=std::clamp((Foot.Depth-1.)/19.,0.,1.);
            Load=(Foot.Left ? -1. : 1.)*Travel*Wet*Wet*(3.-2.*Wet);
        }
        if (Load==0. && Shift==0.) return;
        // Closed-form response to a decaying load. Shift stays continuous
        // as the other foot accepts weight. No periodic component.
        FShoulderMotion::FollowPair(Load,Shift,0.,6.,16.,Dt);
        if (std::abs(Load)+std::abs(Shift)<.0001) Load=Shift=0.;
    }
};

// All inputs come from the existing movement floor, fitted local pose and
// boot contact. No presentation clock for gait, no additional scene queries.
struct FStepContext
{
    double Run=-1., Sway=-1., Accel=-1.;
    double Grade=0., Strafe=0., Seat=0.;
    bool InWater=false, Advancing=false;
    FWaterPlant Foot{};
};

inline double GaitStrength(double Speed,double Walk,double Run)
{
    const double T=std::clamp((Speed-430.)/330.,0.,1.);
    return Walk+(Run-Walk)*T*T*(3.-2.*T);
}

struct FEyeMotion
{
    struct FAxis
    {
        double Slow = 0., Fast = 0.;
        double Follow(double Velocity, double Dt, bool Start)
        {
            // Two responses cancel at steady speed. A stop carries the
            // viewer slightly forward. A turn in place has no effect.
            if (Start) Slow = Fast = Velocity;
            Slow = Approach(Slow,Velocity,8.,Dt);
            Fast = Approach(Fast,Velocity,26.,Dt);
            return (Slow-Fast)*.009;
        }
    };
    FAxis X, Y;
    FWadingSupport Wading;
    double DriftX = 0., DriftY = 0., Side = 0., Lift = 0., Neutral = 0.;
    // Start at the neutral crossing when an override or menu releases.
    double Breath = .19, Quiet = 0., Impact = 0., Age = 0., Descent = 0.;
    double ContactPortion = 1.;
    double Grade=0., Ford=0., Balance=0., Pressure=0., RestPressure=0.;
    double Rock=0., PitchBias=0., Brace=0., Drive=0.;
    double AirDemand=0.;
    double DriveLoad=0., Incline=0., Lean=0.;
    double Exertion=0., Inhale=0., Compression=0., StepLift=0.;
    // Keep low settings light and let the top of each control use
    // substantially more of the natural motion than the middle.
    static double Strength(double Value)
    {
        const double S=std::clamp(Value,0.,1.);
        return S*(.45+.55*S);
    }
    double Sway(double Amount) const
    {
        // Spend only the lateral travel still available inside the fitted
        // gait envelope. An extra plant must not push the collar closer.
        const double Gait=Side*2.05;
        if (Wading.Shift==0.) return Gait*Strength(Amount);
        constexpr double Limit=2.05*1.45;
        const double Room=std::clamp((Limit-std::abs(Gait))/1.4,0.,1.);
        return (Gait+std::clamp(Wading.Shift*2.25,-1.4,1.4)*Room)*Strength(Amount);
    }
    double Nod(double ForwardDrift) const
    {
        // Footfall and touchdown can peak together. Ease into the limits
        // so pitch keeps moving through the bottom of a hard landing.
        const double Pitch=.295*Inhale+.22*StepLift-.165*ForwardDrift-.35*Compression+PitchBias;
        if (Pitch < -2.) return -2.+.4*std::tanh((Pitch+2.)/.4);
        if (Pitch > 1.) return 1.+.25*std::tanh((Pitch-1.)/.25);
        return Pitch;
    }

    bool Primed = false, HasPose = false;

    // Settle through the extra lift already present during descent. Do not
    // lower the neutral eye or compound the dip when walking uphill. The
    // short response decays with the existing positive correction.
    double Touchdown(double HeightLag, double Land) const
    {
        if (!(Impact>0. && HeightLag>0. && Land>0. && Age>0. && Age<.8)) return 0.;
        // On the contact step, only release the grounded share. Average
        // linear and quadratic entry to avoid a second jolt on a late hit.
        // Subsequent steps use elapsed seconds independent of cadence.
        const double Onset=.5*ContactPortion*(1.+ContactPortion)*Alpha(1./.012,Age);
        const double Tail=std::clamp((.8-Age)/.3,0.,1.);
        return HeightLag*std::clamp(Land,0.,1.)*Impact*Onset*std::exp(-Age/.18)*
            Tail*Tail*(3.-2.*Tail);
    }

    double Sample(double Dt, double Speed, double Vz, bool Ground, bool Falling,
                  double Walk, double Breathe, double Land, FGaitPose Pose = {},
                  double Vx = 0., double Vy = 0., double TravelZ = 0., FStepContext Input = {})
    {
        const double Run=Input.Run<0. ? Walk : Input.Run;
        const double SwayAmount=Input.Sway<0. ? Walk : Input.Sway;
        const double Accel=Input.Accel<0. ? Walk : Input.Accel;
        if (!(Dt>=0. && Dt<=.5) || !std::isfinite(Speed+Vz+Walk+Breathe+Land+Vx+Vy+TravelZ+
                Run+SwayAmount+Accel+Input.Grade+Input.Strafe+Input.Seat) ||
            !(Walk>0. || Run>0. || SwayAmount>0. || Accel>0. || Breathe>0. || Land>0.))
        {
            *this={};
            return 0.;
        }
        Speed=std::clamp(Speed,0.,760.);
        const double Upright=1.-std::clamp(Input.Seat,0.,1.);
        const double Travel=Ground ? Upright*std::clamp((Speed-10.)/400.,0.,1.) : 0.;
        Wading.Advance(Input.Foot,Dt,Travel,SwayAmount>0.);
        const double Stride=Strength(GaitStrength(Speed,Walk,Run));
        const double Fast=std::clamp((Speed-430.)/330.,0.,1.);
        const double Across=std::clamp(Input.Strafe,-1.,1.);
        // Settle over the front leg as running speed is sustained. Upper
        // body load lingers briefly after braking and releases in flight.
        // No fixed offset from pressing Shift or following a head bone.
        const double Demand=Input.Advancing ? Fast*Fast*(3.-2.*Fast)*Upright*(Ground ? 1. : .28) : 0.;
        FShoulderMotion::FollowPair(DriveLoad,Incline,Demand,11.,7.,Dt);
        Lean=Strength(Run)*std::clamp(Incline,0.,1.)*Upright;
        // Keep the last foot's phase across a stop. A disabled channel is
        // silent immediately, including while the underlying filter settles.
        Grade=Approach(Grade,Travel*std::clamp(Input.Grade,-.6,.6),6.,Dt);
        Ford=Approach(Ford,Input.InWater ? 1. : 0.,Input.InWater ? 7. : 4.,Dt);
        const double Idle = Ground ? std::max(0.,1.-Speed/110.) : 0.;
        Quiet = Primed ? Approach(Quiet,Idle,6.,Dt) : Idle;
        // Exertion rises while travelling and lingers through the stop.
        // A shorter inhale and longer exhale avoid a metronomic idle wave.
        const double Pace=Ground ? Speed/760. : Exertion;
        Exertion=Approach(Exertion,Pace*Pace,Pace*Pace>Exertion ? 1.15 : .34,Dt);
        // Smooth the cost of climbing and wading independently of speed.
        // Inhale briefly, then relax over the remaining breath. The chest
        // continues to work for the first few breaths after a sprint.
        AirDemand=Approach(AirDemand,Travel*(.36*std::max(0.,Grade)+.19*Ford),.85,Dt);
        const double Effort=std::min(1.2,Exertion+AirDemand);
        Breath=std::fmod(Breath+Dt*(1./4.4+.175*Effort),1.);
        const double Peak=.38+.07*Effort;
        const double Air=Breath<Peak ? Breath/Peak : (1.-Breath)/(1.-Peak);
        Inhale=Strength(Breathe)*(.35+.65*Quiet)*(1.+.8*Effort)*
            (.72+.28*Upright)*1.12*(2.*Air*Air*(3.-2.*Air)-1.);

        const bool Valid = Travel>0. && Pose.Usable() && (Stride>0. || SwayAmount>0.);
        if (Valid)
            Neutral = HasPose ? Approach(Neutral,Pose.PelvisZ,5.,Dt) : Pose.PelvisZ;
        HasPose = Valid;
        const double Rise = Valid ? std::clamp((Pose.PelvisZ-Neutral)*.34,-1.30,1.30) : 0.;
        // As the right ankle rises the weight shifts onto the left leg.
        const double Support = Valid ? std::clamp((Pose.LeftZ-Pose.RightZ)*.085,-1.45,1.45) : 0.;
        // A long single-support phase and a moment with both feet down
        // have different loading. Reject the constant component so an
        // unequal stance or a frozen pose cannot generate a repeated step.
        const double Load=std::abs(Support);
        Pressure=Approach(Pressure,Travel*Load,23.,Dt);
        RestPressure=Approach(RestPressure,Travel*Load,6.,Dt);
        const double Transfer=Pressure-RestPressure;
        const double Cushion=1.-.26*Ford-.18*std::abs(Grade);
        Lift = Approach(Lift,Travel*Rise,Cushion*(24.-5.*Fast),Dt);
        Side = Approach(Side,Travel*Support*(1.-.26*std::abs(Across)),20.-5.*Ford,Dt);
        // Sidestepping shifts the torso before the back foot catches up.
        Balance=Approach(Balance,Travel*Across*(1.45+.6*Fast),9.,Dt);
        Rock=Stride*Cushion*((1.2+.65*Fast)*Transfer+1.75*Grade);
        // A change in speed first displaces the eye relative to the body,
        // then the knees take the load. Constant speed contributes nothing.
        const double PaceNow=Speed/760.;
        Drive=Primed ? Approach(Drive,PaceNow,8.,Dt) : PaceNow;
        Brace=Approach(Brace,Ground ? Upright*std::clamp(Drive-PaceNow,-.55,.85) : 0.,16.,Dt);
        const double Dx = X.Follow(Vx,Dt,!Primed);
        const double Dy = Y.Follow(Vy,Dt,!Primed);
        const double Scale = 2.25*Upright*Strength(Accel)*1.8/std::max(1.8,std::sqrt(Dx*Dx+Dy*Dy));
        DriftX = Dx*Scale;
        DriftY = Dy*Scale;
        Primed = true;

        if (Dt>0.) ContactPortion = 1.;
        if (Ground && Descent>200.)
        {
            Impact=std::clamp((Descent-200.)/480.,0.,1.);
            // Approximate the airborne part of this step from the last
            // descent speed. A late touchdown starts almost at zero.
            Age=-std::clamp(-TravelZ/Descent,0.,Dt);
            if (Dt>0.) ContactPortion=1.+Age/Dt;
        }
        Descent=Falling ? std::max(0.,-Vz) : 0.;
        Age=std::min(1.,Age+Dt);
        const double T=Age/.065;
        const double Dip=Impact>0. && Age<.8 ? 1.6*Impact*T*std::exp(1.-T) : 0.;
        // Keep the fast correction on first contact. A slower bend and
        // recovery follows it, without imparting a second upward impulse.
        const double Bend=Age/.145;
        const double Tail=std::clamp((.8-Age)/.2,0.,1.);
        const double Settle=Impact>0. && Age<.8 ? 4.4*Impact*Bend*Bend*
            std::exp(2.-2.*Bend)*Tail*Tail*(3.-2.*Tail) : 0.;
        Land=std::clamp(Land,0.,1.);
        Compression=Dip*Land+Settle*Land*Land;
        StepLift=Lift*Stride*(2.05+.5*Fast)*Cushion;
        const double Catch=Brace*Strength(Accel);
        // Share the vertical and pitch budget with the knees at impact.
        // Even at full lean, 3.8 * .22 < 1 keeps the descent monotone.
        const double Posture=Compression>0. ? Lean*std::exp(-.22*Compression) : Lean;
        // Fold the lean into the existing nod as the knees take over.
        const double LoadShare=std::clamp(1.-Compression*.17-2.6*std::max(0.,Catch),0.,1.);
        PitchBias=Stride*(.85*Grade-.24*Transfer*Cushion)-.95*Catch-1.1*Posture*LoadShare;
        return StepLift+Inhale-Compression-2.6*std::max(0.,Catch)-3.8*Posture;
    }
};

// Full switches keep the original clock. On reversal, ease from the exact
// displayed weight instead of reflecting the current traversal velocity.
// Only the path is timed. Live look and movement still enter every solve.
struct FBlend
{
    double Phase = 0.;
    double Origin = 0., Span = 0.;
    bool Inward = false;

    double Weight() const
    {
        const auto Ease=[](double T){ return T*T*(3.-2.*T); };
        if (Span==0.) return Ease(Phase);
        const double Remaining = Inward ? 1.-Phase : Phase;
        const double T = std::clamp(1.-Remaining/Span,0.,1.);
        return Origin+((Inward ? 1. : 0.)-Origin)*Ease(T);
    }

    double Advance(bool In, double Dt, double Duration, bool Snap)
    {
        if (Snap || !(Duration>0.) || !std::isfinite(Duration) || !std::isfinite(Dt) || Dt>.5)
        {
            Phase = In ? 1. : 0.;
            Span = 0.;
        }
        else if (Dt>0.)
        {
            if (Phase>0. && Phase<1. && Inward!=In)
            {
                Origin = Weight();
                // Keep at least the remaining path fraction in time. This
                // bounds peak weight speed by the original 1.5 / Duration.
                Span = In ? 1.-std::min(Phase,Origin) : std::max(Phase,Origin);
                Phase = In ? 1.-Span : Span;
            }
            Inward = In;
            Phase = std::clamp(Phase + (In ? Dt : -Dt)/Duration, 0., 1.);
        }
        if (Phase < 1.e-6) Phase = 0.;
        if (Phase > 1.-1.e-6) Phase = 1.;
        if (Phase==0. || Phase==1.) Span = 0.;
        return Weight();
    }
};

// Constrain the eye relative to the unchanged direction of travel.
// Discard excess input at each limit so reversal is immediate.
inline double GlanceYaw(double Offset, double Delta)
{
    return std::isfinite(Offset+Delta) ? std::clamp(Offset+Delta,-82.,82.) : 0.;
}

// Clamp the residual against the signed controller pitch, before their
// sum can wrap at 180 degrees. Discard only the excess so immediately
// reversing the mouse does not have to unwind a hidden offset first.
inline double LimitOrbitPitch(double Control, double Offset)
{
    return std::clamp(Offset,std::min(0.,-89.9-Control),std::max(0.,89.9-Control));
}

// Return from free look while entering first person or raising a lens.
// A constant-speed arc joins a quadratic brake with matching velocity.
// Solve the time left from the current offset, so reversals, re-grips and
// different tick rates need no stored start pose. Only the old orbit moves.
// The controller's new look delta remains fully effective on this frame.
inline double AlignToEye(double& Yaw, double& Pitch, const FBlend& Eye, double Dt,
                         double Duration, double Rate, bool Snap)
{
    if (Yaw==0. && Pitch==0.) return Dt;
    if (Snap || !(Rate>0.) || !(Duration>0.) || Dt>.5 ||
        !std::isfinite(Yaw+Pitch+Dt+Rate+Duration))
    {
        Yaw=Pitch=0.;
        return Dt;
    }
    if (Dt<=0.) return Dt;
    // The editor permits very slow ordinary returns. Keep entry within
    // the equipment lifetime even for a near-zero custom positive rate.
    Rate=std::max(6.,Rate);
    constexpr double Speed=330.;
    const double Arc=std::sqrt(Yaw*Yaw+Pitch*Pitch);
    const double Knee=Speed/Rate;
    const double Remaining=Arc>Knee ? (Arc+Knee)/Speed : 2.*std::sqrt(Arc/(Speed*Rate));
    if (Dt>=Remaining-1.e-9)
    {
        Yaw=Pitch=0.;
        return Dt;
    }
    const double Time=Remaining-Dt;
    const double Left=Time>2./Rate ? Speed*Time-Knee : .25*Speed*Rate*Time*Time;
    const double Scale=Left/Arc;
    Yaw*=Scale;
    Pitch*=Scale;

    // For a large orbit extend only the inward leg. Never let the zoom
    // finish while the automatic turn is still sweeping past the subject.
    const double Span=Eye.Inward ? 1.-Eye.Phase : 1.-std::min(Eye.Phase,Eye.Weight());
    return Dt*std::min(1.,Duration*Span/Remaining);
}

// Keep manual input on the camera throughout a held V switch. A shoulder
// orbit may start beyond the eye limit. Do not teleport to the limit, push
// farther out, or make the player unwind the discarded mouse movement.
inline double HeldEntryYaw(double Offset, double Delta)
{
    if (!std::isfinite(Offset+Delta)) return 0.;
    return std::clamp(Offset+Delta,std::min(-82.,Offset),std::max(82.,Offset));
}

// Retain the look direction where possible and only recover the excess.
// A reversal can start close to the eye. Share the ordinary alignment
// clock so the final inward sample cannot outrun the angular correction.
inline double HeldEntry(double& Yaw, const FBlend& Eye, double Dt,
                        double Duration, double Rate, bool Snap)
{
    const double Goal=GlanceYaw(Yaw,0.);
    if (Yaw==Goal) return Dt;
    double Extra=Yaw-Goal, Pitch=0.;
    // Immediate free-look *release* does not request a cut while the
    // button is still down. Immediate perspective changes still snap.
    const double Step=AlignToEye(Extra,Pitch,Eye,Dt,Duration,Rate>0. ? Rate : 14.,Snap);
    Yaw=Goal+Extra;
    return Step;
}

// The photographic layer can never arrive before the body. A release and
// immediate re-grip can otherwise put a shorter new segment ahead of the
// original eye path. Carry its timing forward for the next reversal too.
inline double AdvanceOptics(FBlend& Lens, const FBlend& Eye, bool Raised, double Dt,
                            double Duration, bool Snap)
{
    const double Requested=Lens.Advance(Raised,Dt,Duration,Snap);
    if (Requested<=Eye.Weight()) return Requested;
    Lens=Eye;
    return Lens.Weight();
}

// A missing field means "use this frame's scene", not a synthetic lens
// default. Carry a per-field influence across a partially completed exchange.
struct FLensField
{
    float Value = 0.f, Influence = 0.f;
    bool operator==(const FLensField&) const = default;

    static FLensField Mix(FLensField From, FLensField To, double T)
    {
        if (T<=0. || From==To) return From;
        if (T>=1.) return To;
        const double A=From.Influence*(1.-T), B=To.Influence*T;
        if (!(A+B>0.)) return {};
        return {float((A*From.Value+B*To.Value)/(A+B)),float(A+B)};
    }
};

// Predict the non-transition motion at its observed speed. The known
// shoulder / optical path is bounded by its destination, including on reversal.
template<typename T>
inline T ForecastShift(const T& ObservedStep, const T& PriorPath, const T& NowPath,
                       const T& FuturePath, double HorizonOverDt)
{
    return (FuturePath-NowPath)+(ObservedStep-(NowPath-PriorPath))*HorizonOverDt;
}

struct FClearance
{
    double Length = 0.;
    double Hold = 0.;
    bool Limited = false;

    // Safe is measured along THIS frame's ray. Never interpolate positions
    // through a corner or delay an inward correction. Repeated hits on a
    // receding surface must still allow extension after the short hold.
    double Solve(double Desired, double Safe, double Dt, double Rate, bool Reset)
    {
        const double Allowed = std::clamp(Safe, 0., Desired);
        const bool Blocked = Allowed < Desired;
        if (Reset || Rate <= 0.)
        {
            Length = Allowed;
            Hold = 0.;
            Limited = Blocked;
        }
        else if (Blocked && (!Limited || Allowed < Length))
        {
            if (!Limited || Length-Allowed > .5) Hold = .055;
            Length = Allowed;
            Limited = true;
        }
        else if (Limited)
        {
            const double Step = std::max(0., Dt-Hold);
            Hold = std::max(0., Hold-Dt);
            Length = std::min(Length + (Allowed-Length)*Alpha(Rate, Step), Allowed);
            if (!Blocked && Desired-Length < .1)
            {
                Length = Desired;
                Limited = false;
            }
        }
        else Length = Desired;
        return Length;
    }
};
}
