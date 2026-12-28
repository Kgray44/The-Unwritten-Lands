#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <limits>

// A plotting board. Inputs are marked chart locations corrected for the
// eye-to-station offset, plus camera azimuths. No observer position input.
namespace Meridian::Survey
{
struct XY
{
    double N=0.,E=0.;
    XY operator+(XY B) const { return {N+B.N,E+B.E}; }
    XY operator-(XY B) const { return {N-B.N,E-B.E}; }
    XY operator*(double K) const { return {N*K,E*K}; }
    double Dot(XY B) const { return N*B.N+E*B.E; }
    double Cross(XY B) const { return N*B.E-E*B.N; }
    double Length() const { return std::hypot(N,E); }
};
struct Ray { XY Mark; int Heading=0; };
enum class Solution { Single,Parallel,Behind,Disagree,Estimate };
struct Fix
{
    Solution Result=Solution::Single;
    XY At;
    double SpreadM=0.,Residual=0.;
    std::array<XY,15> Rim{};
    int Count=0;
};
inline constexpr double Rad=.017453292519943295;
inline XY Back(double Degrees)
{
    return {-std::cos(Degrees*Rad),-std::sin(Degrees*Rad)};
}

// Two-degree pencil bands are a plotting assumption, not a confidence
// guarantee. Intersect all forward half-planes. If three centre lines miss
// one another, report the centroid of the feasible corners and its residual.
inline Fix Intersect(const Ray* R,int Count)
{
    Fix F;
    if (!R || Count<2 || Count>3) return F;
    std::array<XY,3> Centre{};
    std::array<XY,6> Edge{};
    double Spread=0.;
    for (int I=0;I<Count;++I)
    {
        if (R[I].Heading<0 || R[I].Heading>=360 || !(R[I].Mark.Length()<6000.))
        { F.Result=Solution::Disagree; return F; }
        Centre[I]=Back(R[I].Heading);
        Edge[2*I]=Back(R[I].Heading-2.);
        Edge[2*I+1]=Back(R[I].Heading+2.);
        for (int J=0;J<I;++J)
            Spread=std::max(Spread,std::abs(Centre[I].Cross(Centre[J])));
    }
    if (Spread<std::sin(15.*Rad)) { F.Result=Solution::Parallel; return F; }
    const auto Inside=[&](XY P){
        for (int I=0;I<Count;++I)
        {
            const XY D=P-R[I].Mark;
            if (Edge[2*I].Cross(D)<-1.e-7 || Edge[2*I+1].Cross(D)>1.e-7) return false;
        }
        return true;
    };
    XY Mean;
    for (int A=0;A<2*Count;++A)
    for (int B=0;B<A;++B)
    {
        const double Den=Edge[A].Cross(Edge[B]);
        if (std::abs(Den)<1.e-9) continue;
        const auto Along=(R[B/2].Mark-R[A/2].Mark).Cross(Edge[B])/Den;
        const XY P=R[A/2].Mark+Edge[A]*Along;
        if (!Inside(P)) continue;
        bool Duplicate=false;
        for (int J=0;J<F.Count;++J) if ((P-F.Rim[J]).Length()<1.e-6) Duplicate=true;
        if (Duplicate) continue;
        F.Rim[F.Count++]=P;
        Mean=Mean+P;
    }
    if (F.Count<3) { F.Result=Count==2 ? Solution::Behind : Solution::Disagree; return F; }
    Mean=Mean*(1./F.Count);
    std::sort(F.Rim.begin(),F.Rim.begin()+F.Count,[&](XY A,XY B){
        return std::atan2(A.E-Mean.E,A.N-Mean.N)<std::atan2(B.E-Mean.E,B.N-Mean.N);
    });
    // Perpendicular least squares. Keep the central intersection for a
    // consistent pair, even when the possible area is asymmetric.
    double NN=0.,NE=0.,EE=0.,SN=0.,SE=0.;
    for (int I=0;I<Count;++I)
    {
        const XY Normal{-Centre[I].E,Centre[I].N};
        NN+=Normal.N*Normal.N;
        NE+=Normal.N*Normal.E;
        EE+=Normal.E*Normal.E;
        SN+=Normal.N*Normal.Dot(R[I].Mark);
        SE+=Normal.E*Normal.Dot(R[I].Mark);
    }
    const double Determinant=NN*EE-NE*NE;
    if (Determinant<1.e-8) { F.Result=Solution::Parallel; return F; }
    F.At={(SN*EE-SE*NE)/Determinant,(SE*NN-SN*NE)/Determinant};
    if (!Inside(F.At)) F.At=Mean;
    for (int I=0;I<Count;++I)
    {
        const auto D=F.At-R[I].Mark;
        if (D.Dot(Centre[I])<.5) { F.Result=Solution::Behind; return F; }
        F.Residual=std::max(F.Residual,std::abs(std::atan2(D.Cross(Centre[I]),D.Dot(Centre[I]))/Rad));
    }
    for (int I=0;I<F.Count;++I) F.SpreadM=std::max(F.SpreadM,(F.At-F.Rim[I]).Length());
    F.Result=Solution::Estimate;
    return F;
}

// The inverse field problem. Instead of locating the observer from
// known landmarks, intersect forward sightings from two or three eyes.
// Keep the whole feasible outline. This cannot test what the player saw.
struct ViewRay
{
    XY Eye;
    double Z=0.;
    int Bearing=0,Pitch=0;
};
struct SightBand
{
    double Near=0.,Far=0.,Low=0.,High=0.;
};
struct Detail
{
    Fix Plan;
    std::array<SightBand,3> Bands{};
    double Low=0.,High=0.;
    bool InRange=false;
    bool Joint() const {return InRange && Low<=High;}
};
inline Detail CrossDetail(const ViewRay* V,int Count)
{
    Detail D;
    if (!V || Count<2 || Count>3) return D;
    Ray Backward[3]{};
    for (int I=0;I<Count;++I)
    {
        if (V[I].Bearing<0 || V[I].Bearing>=360 || V[I].Pitch< -87 || V[I].Pitch>87 ||
            !(std::abs(V[I].Z)<=4108.) || !(V[I].Eye.Length()<6000.)) return D;
        Backward[I]={V[I].Eye,(V[I].Bearing+180)%360};
    }
    D.Plan=Intersect(Backward,Count);
    if (D.Plan.Result!=Solution::Estimate) return D;
    for (int I=0;I<Count;++I)
    {
        const auto& Sight=V[I];
        auto& Bounds=D.Bands[I];
        Bounds.Near=1.e9;
        for (int K=0;K<D.Plan.Count;++K)
        {
            // A minimum range can occur partway along an edge. The
            // farthest corner suffices only for the upper bound.
            const XY A=D.Plan.Rim[K]-Sight.Eye;
            const XY B=D.Plan.Rim[(K+1)%D.Plan.Count]-Sight.Eye;
            const XY Edge=B-A;
            const double L2=Edge.Dot(Edge);
            const double T=L2>0. ? std::clamp(-A.Dot(Edge)/L2,0.,1.) : 0.;
            Bounds.Near=std::min(Bounds.Near,(A+Edge*T).Length());
            Bounds.Far=std::max(Bounds.Far,A.Length());
        }
        if (Bounds.Near<2. || !(Bounds.Far<=2000.)) return D;
        const double Low=std::tan((Sight.Pitch-.5)*Rad),High=std::tan((Sight.Pitch+.5)*Rad);
        Bounds.Low=Sight.Z+Low*(Low<0. ? Bounds.Far : Bounds.Near);
        Bounds.High=Sight.Z+High*(High<0. ? Bounds.Near : Bounds.Far);
        D.Low=I ? std::max(D.Low,Bounds.Low) : Bounds.Low;
        D.High=I ? std::min(D.High,Bounds.High) : Bounds.High;
    }
    D.InRange=true;
    return D;
}

// Local level plane only. Horizontal range is from an explicitly matched
// chart station, never a trace through the hill or a hidden target height.
struct Reduction
{
    double Level=0.,Low=0.,High=0.;
    bool Valid=false;
};
inline Reduction Reduce(double Datum,double Eye,double Range,double Pitch)
{
    if (!(std::abs(Datum)<=4096. && Eye>0. && Eye<=12. && Range>=.5 &&
          Range<=2000. && std::abs(Pitch)<=87.)) return {};
    const auto H=[&](double Angle){return Datum+Eye+Range*std::tan(Angle*Rad);};
    return {H(Pitch),H(Pitch-.5),H(Pitch+.5),true};
}

// A movable divider tests one horizontal range in a sight's pencil
// envelope. No other station is adjusted to make this trial fit.
struct Trial
{
    double Run=0.,Rise=0.,SlopeLength=0.;
    Reduction Height;
};
inline Trial TryRange(const SightBand& Band,double Ground,double EyeZ,int Pitch,int Notch)
{
    if (!(Band.Near>=2. && Band.Near<=Band.Far && Band.Far<=2000.) || Notch<0 || Notch>20) return {};
    const double Run=Notch==20 ? Band.Far : Band.Near+(Band.Far-Band.Near)*Notch/20.;
    const auto H=Reduce(Ground,EyeZ-Ground,Run,Pitch);
    if (!H.Valid) return {};
    return {Run,H.Level-EyeZ,std::hypot(Run,H.Level-EyeZ),H};
}

// Rise from A to B and the independently measured return rise from B
// to A should add to zero. Only angular quantisation is modelled here.
// In particular, even overlapping bands cannot verify a visible target.
struct Closure
{
    double Difference=0.,Low=0.,High=0.;
    bool Valid=false;
    bool Overlap() const { return Valid && Low<=0. && High>=0.; }
};
inline Closure CompareLevels(Reduction Out,Reduction Backward)
{
    const auto Valid=[](Reduction R){
        return R.Valid && std::isfinite(R.Low) && std::isfinite(R.Level) &&
            std::isfinite(R.High) && R.Low<=R.Level && R.Level<=R.High;
    };
    if (!Valid(Out) || !Valid(Backward) ||
        !std::isfinite(Out.Level+Backward.Level) ||
        !std::isfinite(Out.Low+Backward.Low) ||
        !std::isfinite(Out.High+Backward.High)) return {};
    return {Out.Level+Backward.Level,Out.Low+Backward.Low,Out.High+Backward.High,true};
}

// Three consecutive fixes give a local plan bend, never a construction
// radius or a prediction of the path beyond the recorded points.
struct BendReading
{
    double In=0.,Out=0.,Turn=0.,Radius=0.;
    bool Valid=false;
};
inline BendReading ReadBend(XY Before,XY At,XY After)
{
    const auto A=At-Before,B=After-At;
    const double In=A.Length(),Out=B.Length(),Chord=(After-Before).Length();
    if (!(In>=.5 && Out>=.5 && Chord>=.5 && std::isfinite(In+Out+Chord))) return {};
    const double Angle=std::atan2(A.Cross(B),A.Dot(B));
    // Nearly collinear fixes make circle estimates unstable. A turn can
    // still be read even when a useful radius cannot.
    const double Sine=std::abs(std::sin(Angle));
    const double Radius=Sine>=std::sin(Rad) ? Chord/(2.*Sine) : 0.;
    return {In,Out,Angle/Rad,Radius,true};
}

struct Section
{
    double Horizontal=0.,Walked=0.,Ascent=0.,Descent=0.;
    double Steepest=0.,Baseline=0.;
    int Gaps=0,Steps=0;
    void Add(double Run,double Rise,bool Continuous)
    {
        const auto Gap=[&](){if (Gaps<std::numeric_limits<int>::max()) ++Gaps;};
        if (!Continuous || !(Run>=0.) || !std::isfinite(Run) || !std::isfinite(Rise) ||
            Steps==std::numeric_limits<int>::max() || !std::isfinite(Horizontal+Run) ||
            !std::isfinite(Walked+std::hypot(Run,Rise)) ||
            !std::isfinite(Ascent+std::max(0.,Rise)) || !std::isfinite(Descent+std::max(0.,-Rise)) ||
            (Run>=.5 && !std::isfinite(Rise/Run*100.))) { Gap(); return; }
        ++Steps;
        Horizontal+=Run;
        Walked+=std::hypot(Run,Rise);
        if (Rise>0.) Ascent+=Rise;
        else Descent-=Rise;
        // No smoothing or invented samples. State the actual step baseline.
        if (Run>=.5 && (!Baseline || std::abs(Rise/Run*100.)>std::abs(Steepest)))
        {
            Steepest=Rise/Run*100.;
            Baseline=Run;
        }
    }
};
}
