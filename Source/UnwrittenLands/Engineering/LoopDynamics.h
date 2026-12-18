#pragma once

#include "Flexible.h"
#include "Strand.h"

namespace Ingenuity::Forge
{
// One-way presentation of a fitted drive. The shaft solver supplies travel
// and the signed difference in line pull. The strands cannot drive a shaft.
// Distances around sprockets use tooth pitch, not circular arc length.
class LoopDynamics
{
    using Point=FlexibleDetail::Point;
    static constexpr int Cuts=12;
    struct Run
    {
        Flex::Span<Cuts> Cord;
        Flex::Point A{},B{};
        std::array<double,Cuts+1> Along{};
        double Start=0.,Wrap=0.,Chord=0.,Sag=0.,Share=0.,Weight=0.;
        double PadA=0.,PadB=0.;
    };
    std::array<Run,6> Runs{};
    int Count=0;
    double Speed=0.,Previous=0.,Travel=0.,Period=0.,Load=0.,SumWeight=0.;
    bool Sampled=false,Active=false;

    // For a uniformly loaded shallow span the extra length is w^2 L^3 /
    // (24 H^2). Include the added belt's axial reaction EA * extra / L
    // so even near-zero installation tension gives a bounded elastic sag.
    static double Elastic(const Run& R,double Tension)
    {
        const double K=32000./R.Chord;
        if (R.Weight<=0.) return 0.;
        double Hi=std::cbrt(R.Weight/(K*K)),Lo=0.;
        if (Tension>0.) Hi=std::min(Hi,R.Weight/(Tension*Tension));
        for (int I=0;I<14;++I)
        {
            const double Mid=.5*(Hi+Lo),H=Tension+K*Mid;
            if (Mid*H*H>R.Weight) Hi=Mid; else Lo=Mid;
        }
        return .5*(Hi+Lo);
    }

    void Allocate(const Track& T,double Pull)
    {
        Load=Pull;
        const double Bias=Pull*T.Direction;
        auto Offset=[&](int I)
        {
            return std::abs(Bias)*(Bias>=0. ? I : Count-1-I)/(Count-1);
        };
        double Base=0.;
        if (T.SlackCm>0.)
        {
            // Find the common return tension with the prescribed pull
            // difference and the existing loop's finite slack budget.
            Base=std::sqrt(SumWeight/T.SlackCm);
            double Lo=std::sqrt(Runs[Bias>=0. ? 0 : Count-1].Weight/T.SlackCm);
            if (Bias!=0.) for (int J=0;J<18;++J)
            {
                const double Mid=.5*(Lo+Base);
                double Extra=0.;
                for (int I=0;I<Count;++I)
                {
                    const double H=Mid+Offset(I);
                    Extra+=Runs[I].Weight/(H*H);
                }
                if (Extra>T.SlackCm) Lo=Mid; else Base=Mid;
            }
        }
        double Total=0.;
        for (int I=0;I<Count;++I)
        {
            auto& R=Runs[I];
            // The driver pulls on the incoming run. Intermediate load
            // wheels share the drop when only net traction is available.
            const double Side=double(I)/(Count-1);
            if (T.SlackCm>0.)
            {
                const double H=Base+Offset(I);
                R.Share=R.Weight/(H*H);
                Total+=R.Share;
            }
            else R.Share=T.Links || !T.Engaged ? 0. :
                Elastic(R,std::max(0.,32000.*T.Strain+Bias*(Side-.5)));
        }
        if (Total>0.) for (int I=0;I<Count;++I) Runs[I].Share*=T.SlackCm/Total;
    }

    bool Shape(const Track& T,double Seconds,double DeltaSpeed,bool Initial)
    {
        // Exchange existing slack between spans. The final span takes
        // the exact residual so smoothing cannot create or lose a link.
        const double Response=Initial ? 1. : -std::expm1(-Seconds*14.);
        double Left=T.SlackCm,Offset=0.;
        bool Changed=Initial;
        Active=false;
        for (int I=0;I<Count;++I)
        {
            auto& R=Runs[I];
            const auto& L=T.Leg(I);
            R.Start=Offset;
            const double Old=R.Sag;
            R.Sag+=Response*(R.Share-Old);
            if (std::abs(R.Sag-R.Share)<1.e-6) R.Sag=R.Share;
            if (T.SlackCm>0.)
            {
                R.Sag=I+1==Count ? Left : std::min(R.Sag,Left);
                Left-=R.Sag;
            }
            // A strained belt's material station remains at the nominal
            // installed distance. Only the physical free span is longer.
            Offset+=R.Wrap+L.Span+(T.SlackCm>0. ? R.Sag : 0.);
            if (DeltaSpeed!=0. && R.Sag>0.)
            {
                // Redirected line velocity at the departure tangent.
                const double Slope=std::min(1.,std::sqrt(6.*R.Sag/R.Chord));
                const double Impulse=std::clamp(DeltaSpeed*Slope,-65.,65.);
                if (std::abs(Impulse)>.05)
                    R.Cord.Kick({0.,L.Normal.Y*Impulse,L.Normal.Z*Impulse});
            }
            if (R.Cord.Advance(Seconds,R.A,R.B,R.Chord+R.Sag) || Old!=R.Sag || Initial)
            {
                Changed=true;
                for (int K=1;K<=Cuts;++K)
                {
                    const auto& A=R.Cord.Nodes[K-1];
                    const auto& B=R.Cord.Nodes[K];
                    const double Y=B.Y-A.Y,Z=B.Z-A.Z;
                    R.Along[K]=R.Along[K-1]+std::sqrt(Y*Y+Z*Z);
                }
            }
            Active|=!R.Cord.Sleeping || std::abs(R.Sag-R.Share)>=1.e-6;
        }
        return Changed;
    }
public:
    struct Sample
    {
        Point Pos,Normal;
    };
    bool Awake() const {return Active || Speed!=0.;}
    double PhaseCm() const {return Travel;}
    double CircuitCm() const {return Period;}
    double ExtraCm(int I) const {return Runs[I].Sag;}
    double SpanArcCm(int I) const
    {
        const auto& R=Runs[I];
        return R.PadA+R.Along[Cuts]+R.PadB;
    }
    double ContactCm(int I) const {return Runs[I].Start;}
    static constexpr int Segments=Cuts+2;
    static Sample WrapAt(const Track& T,int I,double Fraction)
    {
        const auto& L=T.Leg(I);
        const double Angle=L.Angle+Fraction*T.Direction*T.Wrap[I];
        const Point N{std::cos(Angle),std::sin(Angle)};
        return {L.Centre+N*L.Radius,N};
    }
    Sample SpanAt(const Track& T,int I,int K) const
    {
        const auto& L=T.Leg(I);
        if (!K) return {L.Start,L.Normal};
        if (K==Segments) return {L.End,L.Normal};
        const auto& Nodes=Runs[I].Cord.Nodes;
        const auto& P=Nodes[K-1];
        Point N=L.Normal;
        if (K>1 && K<=Cuts)
        {
            const auto& A=Nodes[K-2];
            const auto& B=Nodes[K];
            const Point D{B.Z-A.Z,A.Y-B.Y};
            const double D2=FlexibleDetail::Dot(D,D);
            if (D2>1.e-14) N=D*(T.Direction/std::sqrt(D2));
        }
        return {{P.Y,P.Z},N};
    }
    Sample At(const Track& T,double Cm) const
    {
        if (Count!=T.Count || !Count || !FlexibleDetail::Finite(Cm)) return {};
        double S=std::fmod(Cm,Period);
        if (S<0.) S+=Period;
        int I=0;
        while (I+1<Count && Runs[I+1].Start<=S) ++I;
        const auto& R=Runs[I];
        const auto& L=T.Leg(I);
        S-=R.Start;
        if (S<R.Wrap) return WrapAt(T,I,S/R.Wrap);
        S-=R.Wrap;
        const Point Tangent=(L.End-L.Start)*(1./L.Span);
        if (S<R.PadA) return {L.Start+Tangent*S,L.Normal};
        S-=R.PadA;
        const double Free=R.Chord+(T.SlackCm>0. ? R.Sag : 0.);
        if (S>=Free) return {L.End+Tangent*(S-Free-R.PadB),L.Normal};
        S*=R.Along[Cuts]/Free;
        int K=1;
        while (K<Cuts && R.Along[K]<S) ++K;
        const auto& A=R.Cord.Nodes[K-1];
        const auto& B=R.Cord.Nodes[K];
        const double D=R.Along[K]-R.Along[K-1];
        const Point V{B.Y-A.Y,B.Z-A.Z};
        if (D<=1.e-12) return {{A.Y,A.Z},L.Normal};
        return {Point{A.Y,A.Z}+V*((S-R.Along[K-1])/D),Point{V.Z,-V.Y}*(T.Direction/D)};
    }

    bool Fit(const Track& T)
    {
        Count=0;
        Speed=Previous=Travel=SumWeight=Period=0.;
        Sampled=Active=false;
        using FlexibleDetail::Finite;
        if (!T.Valid || T.Count<2 || T.Count>int(Runs.size()) ||
            (T.Direction!=1 && T.Direction!=-1) || T.Links<0 || T.Links>4096 ||
            !Finite(T.Length) || T.Length<=0. || T.Length>200000. ||
            !Finite(T.Required) || T.Required<=0. || T.Required>200000. ||
            !Finite(T.Rest) || T.Rest<=0. || T.Rest>200000. ||
            !Finite(T.SlackCm) || T.SlackCm<0. || !Finite(T.ForceN) || T.ForceN<0. ||
            !Finite(T.Strain) || (T.Links && (!Finite(T.PitchCm) || T.PitchCm<=0.))) return false;
        for (int I=0;I<T.Count;++I)
        {
            const auto& L=T.Leg(I);
            if (!(L.Span>0. && L.Rolling>0. && T.Wrap[I]>0. && T.Wrap[I]<=FlexibleDetail::Tau)) return false;
            auto& R=Runs[I];
            R.Cord.Reset();
            R.Sag=0.;
            R.Wrap=T.Wrap[I]*L.Rolling;
            // Short straight tangent seats keep the sag away from each rim.
            const double Seat=std::min(1.,.5*std::sqrt(6.*T.SlackCm/L.Span));
            R.PadA=std::min(.2*L.Span,.15+L.Radius*Seat);
            R.PadB=std::min(.2*L.Span,.15+T.Leg((I+1)%T.Count).Radius*Seat);
            R.Chord=L.Span-R.PadA-R.PadB;
            const Point D=(L.End-L.Start)*(1./L.Span);
            const Point A=L.Start+D*R.PadA,B=L.End-D*R.PadB;
            R.A={0.,A.Y,A.Z}; R.B={0.,B.Y,B.Z};
            R.Cord.Bias={0.,L.Normal.Y,L.Normal.Z};
            // A vertical run has no transverse gravity. Seed its bow
            // away from the hub and stop it folding through the tangent.
            if (std::abs(D.Y)<.08)
            {
                R.Cord.PlaneNormal=R.Cord.Bias;
                R.Cord.PlaneOffset=FlexibleDetail::Dot(L.Normal,A)-1.e-8;
            }
            else R.Cord.PlaneNormal={};
            // Distributed masses in kg/m, lengths in cm. A small floor
            // lets parallel vertical legs share positive installation slack.
            const double W=(T.Links ? 2.35 : .55)*9.80665*.01;
            R.Weight=W*W*R.Chord*R.Chord*R.Chord*
                std::max(T.SlackCm>0. ? .01 : 0.,D.Y*D.Y)/24.;
            SumWeight+=R.Weight;
        }
        Count=T.Count;
        Period=T.Required+T.SlackCm;
        if (T.Links)
        {
            const auto& Driver=T.Leg(0);
            Travel=std::remainder(T.Direction*(.5*T.PitchCm-Driver.Angle*Driver.Rolling),T.PitchCm);
        }
        Allocate(T,0.);
        return Shape(T,0.,0.,true);
    }

    bool Advance(const Track& T,double Radians,double Seconds,double PullN=0.)
    {
        using FlexibleDetail::Finite;
        if (!Count || !T.Valid || T.Count!=Count || !Finite(Radians) || !Finite(Seconds) ||
            Seconds<0. || !Finite(PullN)) return false;
        const double Delta=Sampled ? std::remainder(Radians-Previous,FlexibleDetail::Tau) : Radians;
        const double Step=T.Engaged ? T.Direction*Delta*T.Leg(0).Rolling : 0.;
        if (!Finite(Step)) return false;
        // A zero-time refresh or a sub-step render has no velocity sample.
        // Keep the last one until the owning shaft advances its clock.
        const double NextSpeed=Sampled && Seconds>1.e-8 ? Step/Seconds : Speed;
        const double Impulse=NextSpeed-Speed;
        Previous=Radians;
        Sampled=true;
        Speed=NextSpeed;
        Travel=std::remainder(Travel+Step,Period);
        const double Pull=T.Engaged ? std::clamp(PullN,-T.ForceN,T.ForceN) : 0.;
        if (Pull==Load && !Active && !Impulse) return Step!=0.;
        if (Pull!=Load) Allocate(T,Pull);
        return Shape(T,Seconds,Impulse,false) || Step!=0.;
    }
};
}
