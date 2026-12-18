#pragma once

#include <algorithm>
#include <cmath>

namespace ExplorerDynamics
{
// One brief look in each irregularly spaced interval. The eyes leave first,
// the shoulders settle last. Angles are in actor space, in degrees. Both
// the head pose and the material use the same clock, including on a peer.
struct FIdleAttention
{
    double EyesX=0., EyesY=0., HeadX=0., HeadY=0., Chest=0., Lift=0., Sway=0.;

    static FIdleAttention Sample(double Clock,double Phase)
    {
        if (!std::isfinite(Clock) || !std::isfinite(Phase)) return {};
        const double T=Clock+Phase;
        const double Index=std::floor(T/5.6);
        const double Pick=std::sin(Index*4.57+Phase*.86+1.2);
        const double Height=std::sin(Index*2.32+Phase*1.3-.85);
        const double Age=T-5.6*Index-1.07-.75*std::sin(Index*2.6+Phase*.57);
        const double Return=1.55+.54*std::cos(Index*1.57+Phase);
        const auto Ramp=[Age](double Start,double Span)
        {
            const double X=std::clamp((Age-Start)/Span,0.,1.);
            return X*X*(3.-2.*X);
        };
        // The eyes recentre inside the sockets as the head catches up.
        const double Look=Ramp(0.,.09)-Ramp(Return,.13);
        const double Neck=Ramp(.145,.46)-Ramp(Return+.09,.61);
        const double Shoulder=Ramp(.32,.57)-Ramp(Return+.18,.74);
        const double Breath=1.44*T+.46*std::sin(T*.47);
        const double Shift=.72*std::sin(T*.51)+.21*std::sin(T*1.13+.7);
        return {Pick*(6.4*Look-3.4*Neck),Height*(3.1*Look-1.48*Neck),
                Pick*5.3*Neck,Height*2.6*Neck,Pick*1.85*Shoulder,
                .72*std::sin(Breath)+.13*std::sin(Breath*2.+.3),Shift};
    }
};

// Exact constant-exposure solution to dW/dt = kR(1-W) - dW.
// Expm1 also retains precision for short substeps. No clock is advanced here.
inline double Wetness(double Initial, double Rain, double Seconds, double Uptake, double Drying)
{
    const double Wet = std::isfinite(Initial) ? std::clamp(Initial, 0., 1.) : 0.;
    if (!(Seconds > 0.) || !std::isfinite(Seconds) || !std::isfinite(Rain) ||
        !std::isfinite(Uptake) || !std::isfinite(Drying)) return Wet;
    const double Supply = std::clamp(Rain, 0., 1.) * std::clamp(Uptake, 0., 10.);
    const double Rate = Supply + std::clamp(Drying, 0., 10.);
    if (Rate <= 0.) return Wet;
    return std::clamp(Wet + (Supply/Rate - Wet) * -std::expm1(-Rate * Seconds), 0., 1.);
}

// Shared server seconds since the accepted cue, never a local oscillator.
// Approach with an open hand. Close only after contact, then open before
// withdrawing. All distances in cm. The actors and their roots stay put.
struct FHandshake
{
    static constexpr double Duration = 2.68;
    static constexpr double Height = 24.;
    static constexpr double HalfGap = 2.05;
    double Apart = 1.;
    double Grip = 0.;
    double Lift = 0.;

    static FHandshake Sample(double Time)
    {
        if (!std::isfinite(Time) || Time < 0. || Time >= Duration) return {};
        const auto Ease = [Time](double Begin, double End)
        {
            const double A = std::clamp((Time-Begin)/(End-Begin),0.,1.);
            return A*A*(3.-2.*A);
        };
        const double Apart = 1.-Ease(.34,.72)+Ease(1.87,2.18);
        const double Grip = Ease(.72,.91)-Ease(1.66,1.87);
        const double Lift = 3.4*Ease(.88,1.13) - 6.4*Ease(1.13,1.48) + 3.*Ease(1.48,1.76);
        return {Apart,Grip,Lift};
    }
};

// Role-specific anticipation, one shared impact clock. All distances
// are cosmetic offsets in cm. A late observer can sample any instant.
struct FContactMotion
{
    static constexpr double FiveHeight=78.;
    static constexpr double FiveDuration=1.68;
    double Body=0., Arm=0., Open=0., Drive=0., Spring=0.;
    double Apart=1., Grip=0., Lift=0., Draw=0., Nod=0., Look=0.;

    // Called only after losing the active state. Choose the time once,
    // even if walking starts or stops on the way down. A backward server
    // clock correction cannot make the released hand reach out again.
    static double Withdraw(double Age,bool Quiet,bool Finished,double& Duration,double Previous)
    {
        if (!std::isfinite(Age) || Age<0. || Previous<=0.) return 0.;
        if (Duration==0.)
        {
            if (Finished) return 0.;
            Duration=Quiet ? .39 : .22;
        }
        const double T=std::min(Age/Duration,1.);
        return std::min(Previous,1.-T*T*(3.-2.*T));
    }

    static FContactMotion Sample(double Time,bool Shake,bool Lead)
    {
        const double Duration=Shake ? FHandshake::Duration : FiveDuration;
        if (!(Time>0. && Time<Duration)) return {};
        const double Delay=Lead ? 0. : (Shake ? .106 : .079);
        const double Settle=Duration-(Lead ? .065 : .014);
        const auto Rise=[Time](double A,double B)
        {
            const double X=std::clamp((Time-A)/(B-A),0.,1.);
            return X*X*(3.-2.*X);
        };
        FContactMotion M;
        const double Start=Shake ? 1.96 : 1.035;
        M.Body=Rise(Delay,.52+Delay)*(1.-Rise(Start+.02,Duration));
        M.Arm=Rise(Delay+.036,Shake ? .57 : .535)*(1.-Rise(Start,Settle));
        M.Open=Rise(Delay+.14,Shake ? .55 : .57)*(1.-Rise(Start-.05,Settle-.045));
        if (Shake)
        {
            const auto Hands=FHandshake::Sample(Time);
            M.Apart=Hands.Apart;
            M.Grip=Hands.Grip;
            M.Lift=Hands.Lift;
            // Both players move the grip along one small inclined arc.
            M.Draw=(Lead ? 1. : -1.)*(.29*Hands.Lift-.74*Hands.Grip);
            M.Drive=Rise(.16+Delay,.78)*(1.-Rise(1.74,2.32));
            M.Nod=Rise(.61+1.6*Delay,.99+1.6*Delay)*(1.-Rise(1.03+Delay,1.52+Delay));
            M.Look=Rise(.04+Delay,.45)*(1.-Rise(.52,.91));
        }
        else
        {
            // Load the arm beside the ear. Accelerate through the last
            // part of the reach, touch for two frames at 24 Hz and recoil.
            const double Swing=Rise(.453,.762);
            const double Return=Rise(.846,1.086);
            M.Apart=1.-Swing*Swing+Return;
            M.Drive=Rise(.32+Delay,.789)*(1.-Rise(.842,1.23));
            M.Spring=Rise(.791,.967)*(1.-Rise(.967,1.29));
            M.Look=Rise(.09+Delay,.51)*(1.-Rise(.81,1.22));
            M.Nod=Rise(.79+Delay,1.01+Delay)*(1.-Rise(1.01+Delay,1.39+Delay));
        }
        return M;
    }
};

// Signed eye rotations in the portrait's local axes. Only the accepted
// handshake supplies the cue and contact point. Both players use the same
// time but look along different rays. Keep the eyes inside the lid margins.
struct FGripGaze
{
    double Yaw=0., Pitch=0., NearWeight=0.;

    static FGripGaze Sample(double Time, double Strength, double FaceYaw, double FacePitch,
                            double HandYaw, double HandPitch)
    {
        if (!(Time>=0. && Time<FHandshake::Duration && Strength>0.) || !std::isfinite(Strength) ||
            !std::isfinite(FaceYaw) || !std::isfinite(FacePitch) ||
            !std::isfinite(HandYaw) || !std::isfinite(HandPitch) ||
            std::abs(HandYaw)>72. || std::abs(FaceYaw)>72.) return {};
        const auto Ease = [Time](double A,double B)
        {
            const double Q=std::clamp((Time-A)/(B-A),0.,1.);
            return Q*Q*(3.-2.*Q);
        };
        // Lead finger closure slightly, then return to the partner
        // before the first lift. The existing eye filter smooths release.
        const double Gain=std::min(1.,Strength)*Ease(0.,.16)*(1.-Ease(2.16,2.56));
        const double Weight=Ease(.11,.32)*(1.-Ease(.56,.78));
        const auto Aim=[Gain,Weight](double Person,double Hand,double Low,double High)
        {
            return Gain*((1.-Weight)*std::clamp(Person,Low,High)+Weight*std::clamp(Hand,Low,High));
        };
        return {Aim(FaceYaw,HandYaw,-10.,10.),Aim(FacePitch,HandPitch,-13.,8.),Weight*Gain};
    }
};

// Art-directed radius in iris units and inward yaw in radians per eye.
// Ambient daylight survives shade. The direct term already includes clouds,
// rain and sun occlusion. No second trace, time source or weather system.
struct FEyeResponse
{
    static constexpr double Rest = .3175;
    double Radius = Rest;
    double Inward = 0.;
    bool Started = false;

    void Update(double Direct, double Altitude, double DistanceCm, double Dt,
                double Adaptation, double Convergence)
    {
        if (!(Dt>0.) || !std::isfinite(Dt)) return;
        const auto Unit = [](double X){return std::isfinite(X) ? std::clamp(X,0.,1.) : 0.;};
        const double Sky = Unit((Altitude+6.)/27.);
        const double Light = std::sqrt(.29*Sky+.71*Unit(Direct));
        const double Gain = Unit(Adaptation);
        const double Target = Rest+Gain*(.448-.210*Light-Rest);
        // Quick contraction, slower recovery. Seed directly at spawn.
        Radius = Started && Gain>0. ? Radius+(Target-Radius)*-std::expm1(-Dt/(Target<Radius ? .23 : 1.16)) : Target;
        Started = true;
        const double Strength = Unit(Convergence);
        const double Yaw = DistanceCm>0. && std::isfinite(DistanceCm)
            ? Strength*std::min(.05,std::atan(3.046/DistanceCm)) : 0.;
        Inward = Strength>0. ? Inward+(Yaw-Inward)*-std::expm1(-Dt/.098) : 0.;
    }
};

// The sole trace can touch running water before the capsule centre does.
// Both heights are absolute world centimetres. A bridge or dry rock above
// the surface has zero depth, even over a deep section of a creek.
inline double SoleDepth(bool WaterValid, double SurfaceZ, double SupportZ)
{
    const double Depth = SurfaceZ - SupportZ;
    return WaterValid && std::isfinite(Depth) ? std::max(0., Depth) : 0.;
}

// Boots currently share one material. A brief touch wets just a fraction
// of the pair, up to the welt at 6 cm. Keep the strongest recent imprint,
// never add two impulses or integrate the same interval a second time.
struct FBootContact
{
    double Minimum = 0.;
    double Height = 0.;

    void Record(double Depth)
    {
        if (!std::isfinite(Depth)) return;
        Height = std::max(Height, std::clamp(Depth,0.,44.));
        Minimum = std::max(Minimum, .18 * std::clamp(Depth / 6., 0., 1.));
    }

    double Apply(double Wet, double Seconds)
    {
        const double Pending = Minimum;
        Minimum = Height = 0.;
        return Seconds > 0. && Seconds <= .25 ? std::max(Wet, Pending) : Wet;
    }
};

// A dry step cannot spread moisture to the other boot. Rain and sustained
// immersion still feed both shoes on the same exposure sample. Keep the
// old scalar at the higher value for clothing without a per-side mask.
struct FBootPair
{
    FBootContact Left,Right;

    void Record(bool IsLeft, double Depth)
    {
        (IsLeft ? Left : Right).Record(Depth);
    }

    float Sample(float& L, float& R, double Rain, double Seconds,
                 double Uptake, double Drying, bool Pickup)
    {
        const bool Equal=L==R;
        L=float(Wetness(L,Rain,Seconds,Uptake,Drying));
        R=Equal ? L : float(Wetness(R,Rain,Seconds,Uptake,Drying));
        L=float(Left.Apply(L,Pickup ? Seconds : 0.));
        R=float(Right.Apply(R,Pickup ? Seconds : 0.));
        return std::max(L,R);
    }
};

// A higher water mark belongs to one boot until continuous immersion
// reaches both. Use actual heights in cm, bounded to the boot and cuff.
struct FWetLine
{
    double Left = 0., Right = 0.;

    void Update(const FBootPair& Contacts, double Depth, double Dt, double Rate, bool Pickup)
    {
        const double Water=std::isfinite(Depth) ? std::clamp(Depth,0.,44.) : 0.;
        const bool OnTime=Dt>0. && Dt<=.25;
        const bool Valid=Dt>0. && std::isfinite(Dt) && std::isfinite(Rate);
        const double Fade=Valid ? std::exp(-Dt*std::clamp(Rate,0.,1.)*.5) : 1.;
        Left=std::max(Left*Fade,Water);
        Right=std::max(Right*Fade,Water);
        if (Pickup && OnTime)
        {
            Left=std::max(Left,Contacts.Left.Height);
            Right=std::max(Right,Contacts.Right.Height);
        }
    }
};

// A discontinuous orientation correction can happen without translating
// the character. Both signs of a unit quaternion describe the same pose.
inline bool HeadCut(double RotationDot)
{
    return !(std::abs(RotationDot)>=.9238795325112867); // cos(45 degrees / 2)
}

// A lock keeps some of its angular velocity when the head changes
// direction. Use the world-space offset from the head, in cm. Its
// difference cancels translation already included in relative air.
// The change in consecutive interval velocities is the integrated
// acceleration impulse at their shared boundary. Do not divide twice.
template<class T>
struct TTurnLag
{
    T Previous = T(0.), Velocity = T(0.);
    int Samples = 0;

    T Impulse(const T& Offset, double Seconds, double Amount, double Wet,
              double Clump, bool Restart)
    {
        if (Restart || !(Seconds>=.0001 && Seconds<=.11) || !(Amount>0.))
        {
            Samples=0;
            return T(0.);
        }
        if (!Samples)
        {
            Samples=1;
            Previous=Offset;
            return T(0.);
        }
        const T Next=(Offset-Previous)*(1./Seconds);
        if (Samples==1)
        {
            // Establish the current rotation first when becoming visible.
            Samples=2;
            Velocity=Next;
        }
        const double Adhered=std::clamp(Wet,0.,1.)*std::clamp(Clump,0.,1.);
        const T Change=(Velocity-Next)*(std::clamp(Amount,0.,1.)*(1.-.84*Adhered));
        Velocity=Next;
        Previous=Offset;
        return Change;
    }
};

// Damped support at the nape (0) and temples (1 and 2). The response
// uses the same coefficients in the Unreal vector and scalar fixtures.
// Air is metres per second relative to each root. Drift is centimetres.
struct FHairSpring
{
    double Frequency, Catch, Reach;

    // Effective free length of the damped tip. Apply this only to the
    // component of gravity transverse to the head. The existing vertex
    // weights keep the root pinned. Saturated clumps have less free span.
    static double FreeLengthCm(int Group, double Amount, double Wet, double Clump)
    {
        if (Group<0 || Group>2 || !std::isfinite(Amount) || !std::isfinite(Wet) ||
            !std::isfinite(Clump)) return 0.;
        const double Joined=std::clamp(Wet,0.,1.)*std::clamp(Clump,0.,1.);
        return (Group==0 ? 1.95 : 3.25)*std::clamp(Amount,0.,1.)*(1.-.46*Joined);
    }

    FHairSpring(int Group, double Wet, double Response)
    {
        const double W=std::clamp(Wet,0.,1.);
        Frequency=(Group==0 ? 13. : Group==1 ? 19. : 16.)*(1.-.35*W);
        Catch=(Group==0 ? .207 : .162)*std::clamp(Response,0.,2.)*(1.-.58*W);
        Reach=2.5-1.1*W;
    }

    template<class T>
    void Advance(T& Drift, T& Rate, const T& Target, double Seconds) const
    {
        const T Error=Drift-Target;
        const T P=Rate+Error*Frequency;
        const double Decay=std::exp(-Frequency*Seconds);
        Drift=Target+(Error+P*Seconds)*Decay;
        Rate=(Rate-P*(Frequency*Seconds))*Decay;
    }
};

// The ball can still be travelling forward at 7 cm in the sprint clip.
// Blend to the fitted sole height only at speed on near-level ground.
// Keep the wider tolerance on changing slopes and in the walk cycle.
inline double ContactHeight(double Speed, double NormalZ, double SprintCm)
{
    if (!std::isfinite(Speed) || !std::isfinite(NormalZ) || !std::isfinite(SprintCm)) return 7.;
    const double Running = std::clamp((Speed-600.)/160., 0., 1.);
    const double Flat = std::clamp((NormalZ-.99)/.009, 0., 1.);
    return 7. - Running*Flat*(7.-std::clamp(SprintCm, 3., 7.));
}

// Only a lifted foot can touch down. Ignore stale poses and large changes of
// support, e.g. teleport, a skipped update or a step over a ledge.
struct FFootPlant
{
    bool Lifted = false;

    bool Update(double ClearanceCm, bool Supported, double Delta, double LimitCm = 7.)
    {
        if (!Supported || !std::isfinite(ClearanceCm) || !std::isfinite(LimitCm) || ClearanceCm < -6. ||
            !(Delta > 0. && Delta <= .1))
        {
            Lifted = false;
            return false;
        }
        if (ClearanceCm >= 13.) Lifted = true;
        if (!Lifted || ClearanceCm > std::clamp(LimitCm, 3., 7.)) return false;
        Lifted = false;
        return true;
    }
};

// Small critically damped rotations, in degrees. Ground acceleration is the
// world velocity difference projected onto the current forward/right axes,
// so even a constant-speed turn has a signed inward acceleration.
struct FBalance
{
    double Pitch = 0., Roll = 0., PitchRate = 0., RollRate = 0.;
    double PreviousZ = 0.;
    bool Supported = false;
    bool Primed = false;

    void Update(double Dt, double Speed, double Ahead, double Across, double Vertical, double Grade, bool Ground)
    {
        if (!(Dt > 0. && Dt <= .1) || !std::isfinite(Speed+Ahead+Across+Vertical+Grade))
        {
            *this = {};
            return;
        }
        const double Moving = std::clamp(Speed/500., 0., 1.);
        const double Travel = std::clamp((Speed-380.)/380., 0., 1.);
        double PitchGoal = 0., RollGoal = 0.;
        if (Ground)
        {
            const double Slope = std::clamp(Grade, -30., 30.)*.11*Moving;
            PitchGoal = -2.9*Travel - Slope - std::clamp(Ahead*.00165, -3., 4.);
            RollGoal = std::clamp(Across*.004, -6., 6.)*Moving;
            // A landing gives the spring a forward angular impulse rather
            // than a frame-counted pose or a root translation.
            if (Primed && !Supported)
                PitchRate -= 205.*std::clamp((-PreviousZ-110.)/530., 0., 1.);
        }
        else if (Primed && Supported && Vertical>50.)
            PitchRate -= 90.*Moving;
        auto Settle = [Dt](double& Angle, double& Rate, double Goal, double Frequency)
        {
            const double Offset = Angle-Goal;
            const double P = Rate + Offset*Frequency;
            const double Decay = std::exp(-Frequency*Dt);
            Angle = Goal + (Offset+P*Dt)*Decay;
            Rate = (Rate-Frequency*P*Dt)*Decay;
        };
        Settle(Pitch, PitchRate, PitchGoal, 15.);
        Settle(Roll, RollRate, RollGoal, 13.);
        Pitch = std::clamp(Pitch, -10., 5.);
        Roll = std::clamp(Roll, -6., 6.);
        PreviousZ = Vertical;
        Supported = Ground;
        Primed = true;
    }
};

// Cap cadence rather than scaling the whole animation graph to sprint speed.
// Airborne, slow locomotion and idles retain their authored timing.
inline double Cadence(double Speed, double JogSpeed, double Limit, bool Grounded)
{
    if (!Grounded || !(JogSpeed > 0.) || !std::isfinite(Speed) || !std::isfinite(Limit)) return 1.;
    return std::clamp(Speed/JogSpeed, 1., std::clamp(Limit, 1., 1.35));
}
}
