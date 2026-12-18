#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

// Standard external spur gears on parallel axes. Distances in cm and
// pressure / misalignment in degrees. Tooth profiles use radians.
namespace Ingenuity::Forge
{
struct Tooth
{
    int Count=20;
    double Module=2., Width=8., Pressure=20.;
};

struct Mesh
{
    bool Engaged=false, Blocked=false, Near=false, Partial=false;
    double Distance=0., Overlap=0., Ratio=0., Backlash=0., Contact=0., ForceN=0., PhaseError=0.;
    const char* Why="";
};

inline double Pitch(const Tooth& T) { return .5*T.Count*T.Module; }

namespace SpurDetail
{
constexpr double Pi=std::numbers::pi_v<double>;
constexpr double Rad=Pi/180.;
constexpr double Trim=.03; // reduce each tooth's circular thickness by .03 module

inline bool Valid(const Tooth& T)
{
    // Bounded workshop blanks. A low count also needs a pair-specific
    // interference check at the chosen centre distance.
    return T.Count>=8 && T.Count<=1024 && T.Module>=.001 && T.Module<=1000. &&
           T.Width>=.001 && T.Width<=10000. && T.Pressure>=14.5 && T.Pressure<=25.;
}

inline double Involute(double Angle) { return std::tan(Angle)-Angle; }

// Distance along a tangent from its base-circle foot to the given radius.
inline double Reach(double Radius,double Base)
{
    return std::sqrt((std::max)(0.,(Radius-Base)*(Radius+Base)));
}

inline double Lewis(const Tooth& T)
{
    // Full-depth 14.5 and 20 degree Lewis approximations, interpolated
    // between the two profiles. Give no extra credit above 20 degrees.
    const double Low=.124-.684/T.Count, High=.154-.912/T.Count;
    return Low+(High-Low)*(std::min)(1.,(T.Pressure-14.5)/5.5);
}
}

// Angle from tooth centre to one flank at Radius. From the root up to
// the base circle use a straight radial continuation, without a fillet.
// Sample the flank from Pitch(T)-1.25*T.Module to Pitch(T)+T.Module.
inline double HalfTooth(const Tooth& T,double Radius)
{
    using namespace SpurDetail;
    if (!Valid(T) || !std::isfinite(Radius) || Radius<=0.) return 0.;
    const double Alpha=T.Pressure*Rad, Base=Pitch(T)*std::cos(Alpha);
    const double Local=Radius>Base ? std::acos(Base/Radius) : 0.;
    const double Half=(.5*Pi-Trim)/T.Count+Involute(Alpha)-Involute(Local);
    // Where the involute is buried inside the solid blank, adjacent
    // tooth profiles cannot extend past their shared valley.
    return std::clamp(Half,0.,Pi/T.Count);
}

// Distance is transverse shaft separation. Axial is the signed separation
// of face centres. Phase is the sum of tooth advances at the line of centres,
// in pitches relative to a tooth opposite a space (0 aligned, .5 tip to tip).
// A mesh reports B's angular speed divided by A's. Uncoupled pairs have no
// drive ratio. Near means the two blanks are within one module of contact.
inline Mesh Evaluate(const Tooth& A,const Tooth& B,double Distance,double Axial,double TiltDeg,double Phase)
{
    using namespace SpurDetail;
    Mesh R;
    auto Stop=[&](const char* Why,bool Blocked=true)
    {
        R.Blocked=Blocked;
        R.Why=Why;
        return R;
    };
    if (!Valid(A) || !Valid(B)) return Stop("Invalid gear dimensions");
    if (!std::isfinite(Distance) || Distance<0. || !std::isfinite(Axial) ||
        !std::isfinite(TiltDeg) || std::abs(TiltDeg)>180. || !std::isfinite(Phase))
        return Stop("Invalid shaft placement");

    R.Distance=Distance;
    R.PhaseError=std::remainder(Phase,1.);
    const double PA=Pitch(A), PB=Pitch(B), TipA=PA+A.Module, TipB=PB+B.Module;
    const double Face=(std::min)(A.Width,B.Width);
    const double EndGap=std::abs(Axial)-.5*(A.Width+B.Width);
    R.Overlap=std::clamp(-EndGap,0.,Face);
    // Ignore the rounding left by projecting onto nominally parallel unit
    // vectors, especially acos(dot(axis,axis)) just below dot = 1.
    if (Face-R.Overlap<1.e-10*Face) R.Overlap=Face;
    const double Gap=Distance-(TipA+TipB);
    const double Angle=std::abs(TiltDeg);
    const double Tilt=Angle<=2.e-6 ? 0. : (std::min)(Angle,180.-Angle)*Rad;
    // Axis tilt has no azimuth in this interface. Bound the swept envelope
    // conservatively. Do not block unrelated components across the workshop.
    const double Sweep=std::sin(.5*Tilt);
    const double FaceShift=Sweep*(TipA+TipB);
    const double AxialRoom=EndGap-FaceShift;
    const double RadialRoom=Gap-.5*Sweep*(A.Width+B.Width);
    R.Near=(std::max)(AxialRoom,RadialRoom)<=(std::max)(A.Module,B.Module);
    if (AxialRoom>=0.) return Stop("Faces separated",false);
    if (RadialRoom>=0.) return Stop("Teeth out of reach",false);
    if (Angle>=90.) return Stop("Reverse or realign one axle");
    // At a sliver of overlap, lead alone would incorrectly allow steep
    // angles. Require continuous face overlap even at the worst azimuth.
    const double CommonFace=(std::min)(Face,-EndGap-FaceShift);
    if (CommonFace<=0. || Gap>=0.) return Stop("Tilted rim may collide");
    if (A.Module!=B.Module) return Stop("Different modules");
    if (A.Pressure!=B.Pressure) return Stop("Different pressure angles");

    const double M=A.Module, Alpha=A.Pressure*Rad, C=std::cos(Alpha);
    const double BaseA=PA*C, BaseB=PB*C, SumBase=BaseA+BaseB;
    const double RootA=PA-1.25*M, RootB=PB-1.25*M;
    if (Distance<=(std::max)(TipA+RootB,TipB+RootA)) return Stop("Teeth bottom out");
    if (Distance<=SumBase) return Stop("Base circles overlap");

    // Transverse contact ratio: length of action divided by base pitch.
    // SDP/SI Elements of Metric Gear Technology, section 3.2.1, eq. 3-4.
    const double Line=Reach(Distance,SumBase);
    const double ArmA=Reach(TipA,BaseA), ArmB=Reach(TipB,BaseB);
    R.Contact=(std::max)(0.,(ArmA+ArmB-Line)/(Pi*M*C));
    const double Working=std::acos(SumBase/Distance);
    const double OperatingPitch=2.*Pi*Distance/(A.Count+B.Count);
    // Circular pitch minus both operating tooth thicknesses. Signed, so
    // a negative reading tells the player how tightly the teeth bind.
    R.Backlash=2.*Distance*(2.*Trim/(A.Count+B.Count)+Involute(Working)-Involute(Alpha));
    if (R.Backlash<=1.e-10*M) return Stop("No running clearance");
    if (ArmA+Reach(RootB,BaseB)>Line || ArmB+Reach(RootA,BaseA)>Line)
        return Stop("Tip enters mating root");
    // A rigid skewed axle uses up flank clearance across the common face.
    // Treat lead error as tangential and use the mid-face phase as datum.
    const double Lead=R.Overlap*std::tan(Tilt);
    if (Lead>=R.Backlash) return Stop("Axles bind at face edge");
    if (2.*std::abs(R.PhaseError)*OperatingPitch+Lead>R.Backlash+1.e-10*M)
        return Stop("Teeth interfere in phase");
    if (R.Contact<1.) return Stop("Intermittent tooth contact",false);

    // Static Lewis beam model: Ft = stress * b * circular pitch * y.
    // Assumed 2 MPa workshop stock (200 N/cm²). Reduce section modulus
    // for thinned teeth and effective width for lead error. This is a
    // game load estimate, excluding fatigue, impact and flank durability.
    constexpr double Thickness=1.-2.*Trim/Pi;
    const double ActiveFace=(Tilt>0. ? CommonFace : R.Overlap)*(1.-Lead/R.Backlash);
    R.ForceN=200.*ActiveFace*Pi*M*(std::min)(Lewis(A),Lewis(B))*Thickness*Thickness;
    R.Ratio=-double(A.Count)/B.Count;
    R.Engaged=true;
    R.Partial=ActiveFace<Face;
    R.Why=R.Partial ? "Partial face contact" : R.Contact<1.2 ? "Low contact ratio" : "Meshed";
    return R;
}
}
