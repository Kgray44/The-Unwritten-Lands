#pragma once

#include "Flexible.h"
#include "Strand.h"

namespace Ingenuity::Forge
{
// Solid footprints in the loop's YZ plane, in cm. A mill can provide
// local fixtures directly. Player assemblies use the finite axial extent
// of the actual hardware. Recompute only on mounting or route edits.
class LoopSolids
{
    using Point=FlexibleDetail::Point;
    struct Body
    {
        Point A,B;
        double Radius=0.; // zero denotes a box with opposite corners A,B
    };
    std::array<Body,32> Bodies{};
    int Count=0;

    bool Add(Point A,Point B,double Radius)
    {
        using FlexibleDetail::Finite;
        if (Count>=int(Bodies.size()) || !Finite(A.Y) || !Finite(A.Z) || !Finite(B.Y) ||
            !Finite(B.Z) || !Finite(Radius) || Radius<0. || Radius>10000. ||
            std::max({std::abs(A.Y),std::abs(A.Z),std::abs(B.Y),std::abs(B.Z)})>50000.) return false;
        Bodies[Count++]={A,B,Radius};
        return true;
    }
public:
    int Size() const {return Count;}
    bool Disc(double Y,double Z,double Radius)
    {
        return Radius>0. && Add({Y,Z},{Y,Z},Radius);
    }
    bool Capsule(double Y0,double Z0,double Y1,double Z1,double Radius)
    {
        return Radius>0. && Add({Y0,Z0},{Y1,Z1},Radius);
    }
    bool Box(double Y,double Z,double HalfY,double HalfZ)
    {
        return HalfY>0. && HalfZ>0. && Add({Y-HalfY,Z-HalfZ},{Y+HalfY,Z+HalfZ},0.);
    }

    // A tilted spindle projects as a clipped capsule. Use the same axial
    // margins as the placement sweep for pins and belt tabs. The routed
    // wheels themselves are represented by the exact pitch circles below.
    template<class Bed,class Path>
    static LoopSolids From(const Bed& L,const Path& RouteData,double PlaneX,bool Chain)
    {
        LoopSolids Result;
        if (!FlexibleDetail::Finite(PlaneX) || L.Count<0 || L.Count>int(L.Parts.size()) ||
            RouteData.Count<2 || RouteData.Count>int(RouteData.Wheel.size())) return Result;
        for (int I=0;I<L.Count;++I)
        {
            const auto& P=L.Parts[I];
            const auto Last=RouteData.Wheel.begin()+RouteData.Count;
            if (!P.Fits() || std::find(RouteData.Wheel.begin(),Last,P.Id)!=Last) continue;
            const auto Axis=P.Axis();
            const double Radius=P.Outside();
            const double Half=(Chain ? 4.8 : 2.1)+Radius*std::hypot(Axis.Y,Axis.Z);
            const double Delta=PlaneX-P.Pos.X;
            double Hi=.5*P.Length,Lo=-Hi;
            if (std::abs(Delta)>Half+Hi*std::abs(Axis.X)) continue;
            if (std::abs(Axis.X)>1.e-10)
            {
                const double Mid=Delta/Axis.X,Extra=Half/std::abs(Axis.X);
                Lo=std::max(Lo,Mid-Extra);
                Hi=std::min(Hi,Mid+Extra);
            }
            Result.Capsule(P.Pos.Y+Lo*Axis.Y,P.Pos.Z+Lo*Axis.Z,
                           P.Pos.Y+Hi*Axis.Y,P.Pos.Z+Hi*Axis.Z,Radius);
        }
        return Result;
    }

    Flex::ContactSet Nearby(const Track& T,int Index) const
    {
        Flex::ContactSet Set;
        if (!T.Valid || Index<0 || Index>=T.Count || T.Count>int(T.Wrap.size())) return Set;
        const auto& L=T.Leg(Index);
        if (!(L.Span>0.)) return Set;
        // All points of an inextensible free span lie inside the ellipse
        // with the tangent seats as foci. The broad phase allows the
        // entire slack budget on this run and additional belt compliance.
        const double Spare=T.SlackCm+(T.Links ? 0. : .02*L.Span);
        const double Reach=.5*std::sqrt(Spare*(2.*L.Span+Spare));
        const auto Along=(L.End-L.Start)*(1./L.Span);
        auto Clearance=[&](Point Centre,Point Extent,double Radius)
        {
            const auto D=Centre-L.Start;
            const double U=FlexibleDetail::Dot(D,Along);
            const double V=std::abs(FlexibleDetail::Dot(D,L.Normal));
            const double H=std::abs(Extent.Y*Along.Y)+std::abs(Extent.Z*Along.Z);
            const double W=std::abs(Extent.Y*L.Normal.Y)+std::abs(Extent.Z*L.Normal.Z);
            return std::max(std::max(-U,U-L.Span)-H,V-W)-Radius;
        };
        for (int I=0;I<T.Count;++I)
        {
            const auto& Rim=T.Leg(I);
            if (Clearance(Rim.Centre,{},Rim.Radius)<=Reach+1.e-6)
                Set.AddSphere({0.,Rim.Centre.Y,Rim.Centre.Z},Rim.Radius);
        }
        const double Skin=T.Links ? 1.2 : .9;
        struct Hit {double Gap;int Slot;};
        std::array<Hit,32> Hits{};
        int Used=0;
        for (int I=0;I<Count;++I)
        {
            const auto& B=Bodies[I];
            const double Gap=Clearance((B.A+B.B)*.5,(B.B-B.A)*.5,B.Radius+Skin);
            if (Gap<=Reach) Hits[Used++]={Gap,I};
        }
        // Preserve the rim seats, then keep the closest interfering
        // hardware if a dense assembly exceeds the fixed contact budget.
        std::sort(Hits.begin(),Hits.begin()+Used,[](Hit A,Hit B)
        {
            return A.Gap<B.Gap || (A.Gap==B.Gap && A.Slot<B.Slot);
        });
        for (int I=0;I<Used && Set.Size()<Flex::ContactSet::Capacity;++I)
        {
            const auto& B=Bodies[Hits[I].Slot];
            const Flex::Point A{0.,B.A.Y,B.A.Z},End{0.,B.B.Y,B.B.Z};
            if (B.Radius==0.)
            {
                Set.AddBox((A+End)*.5,{100000.,.5*(End.Y-A.Y)+Skin,.5*(End.Z-A.Z)+Skin});
                continue;
            }
            const double Length=(End-A).Size(),Radius=B.Radius+Skin;
            if (Length<=1.e-6) {Set.AddSphere(A,Radius);continue;}
            // At an exact crossing two coplanar segments have a common
            // normal along X. A deep prismatic middle and two round ends
            // keep the contact response in the loop's plane instead.
            const bool Round=Set.Size()+3<=Flex::ContactSet::Capacity;
            const double Half=.5*Length+(Round ? 0. : Radius);
            Set.AddBox((A+End)*.5,{100000.,Half,Radius},{1.,0.,0.},(End-A)*(1./Length));
            if (Round)
            {
                Set.AddSphere(A,Radius);
                Set.AddSphere(End,Radius);
            }
        }
        return Set;
    }
};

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
        Flex::Point A{},B{},Acceleration{};
        std::array<double,Cuts+1> Along{};
        double Start=0.,Wrap=0.,Chord=0.,Sag=0.,Share=0.,Weight=0.;
        double PadA=0.,PadB=0.;
    };
    std::array<Run,6> Runs{};
    int Count=0;
    double Speed=0.,Previous=0.,Travel=0.,Period=0.,Load=0.,SumWeight=0.;
    bool Sampled=false,Active=false;
    Flex::Point Air{};

    // Local air velocity in cm/s. Only cross-flow normal to the run
    // within the wheel plane can bend the strand. CD=1.1, density 1.225
    // kg/m^3. Limit the lateral force to 15% of the line's own weight.
    void Weather(const Track& T,Flex::Point Wind)
    {
        Air=Wind;
        const double KgM=T.Links ? 2.35 : .55;
        const double WidthM=T.Links ? .045 : .04;
        const double Coefficient=100.*.5*1.225*1.1*WidthM/KgM;
        SumWeight=0.;
        for (int I=0;I<Count;++I)
        {
            auto& R=Runs[I];
            const auto N=T.Leg(I).Normal;
            const double V=.01*(Air.Y*N.Y+Air.Z*N.Z);
            const double Drag=std::clamp(Coefficient*V*std::abs(V),-147.09975,147.09975);
            R.Acceleration={0.,Drag*N.Y,Drag*N.Z-980.665};
            const double Normal=Drag/980.665-N.Z;
            const double W=KgM*9.80665*.01;
            // Keep a small share on fully vertical legs with slack.
            R.Weight=W*W*R.Chord*R.Chord*R.Chord*
                std::max(T.SlackCm>0. ? .01 : 0.,Normal*Normal)/24.;
            SumWeight+=R.Weight;
        }
    }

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
            if (R.Cord.Advance(Seconds,R.A,R.B,R.Chord+R.Sag,R.Acceleration) || Old!=R.Sag || Initial)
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

    bool Fit(const Track& T,const LoopSolids& Solids={})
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
            R.Cord.SetContacts(Solids.Nearby(T,I));
            R.Cord.Friction=T.Links ? .28 : .46;
        }
        Count=T.Count;
        Period=T.Required+T.SlackCm;
        if (T.Links)
        {
            const auto& Driver=T.Leg(0);
            Travel=std::remainder(T.Direction*(.5*T.PitchCm-Driver.Angle*Driver.Rolling),T.PitchCm);
        }
        Weather(T,{});
        Allocate(T,0.);
        return Shape(T,0.,0.,true);
    }

    bool Advance(const Track& T,double Radians,double Seconds,double PullN=0.,Flex::Point Wind={})
    {
        using FlexibleDetail::Finite;
        if (!Count || !T.Valid || T.Count!=Count || !Finite(Radians) || !Finite(Seconds) ||
            Seconds<0. || !Finite(PullN) || !Finite(Wind.X) || !Finite(Wind.Y) || !Finite(Wind.Z)) return false;
        Wind={0.,std::clamp(Wind.Y,-5000.,5000.),std::clamp(Wind.Z,-5000.,5000.)};
        const bool Breeze=Wind!=Air;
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
        if (Pull==Load && !Active && !Impulse && !Breeze) return Step!=0.;
        if (Breeze) Weather(T,Wind);
        if (Breeze || Pull!=Load) Allocate(T,Pull);
        return Shape(T,Seconds,Impulse,false) || Step!=0.;
    }
};
}
