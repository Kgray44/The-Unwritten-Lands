#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <numbers>

// Free spans between known contacts. The owning machine supplies anchors
// and paid length. These particles never change load, work or topology.
namespace Ingenuity::Flex
{
// Low-stretch cord on a tensioned drum. Retain transverse compliance
// even with no surplus payout between fixed points.
inline constexpr double HoistStiffness=.99999;
struct Point
{
    double X=0.,Y=0.,Z=0.;
    bool operator==(const Point&) const=default;
    Point operator+(Point P) const {return {X+P.X,Y+P.Y,Z+P.Z};}
    Point operator-(Point P) const {return {X-P.X,Y-P.Y,Z-P.Z};}
    Point operator*(double Scale) const {return {X*Scale,Y*Scale,Z*Scale};}
    double Dot(Point P) const {return X*P.X+Y*P.Y+Z*P.Z;}
    double Size() const {return std::sqrt(Dot(*this));}
};

struct Material
{
    // Centreline contacts in cm. Inflate by the jacket radius at the
    // call site. A zero normal or radius disables that collider.
    Point PlaneNormal{},SphereCenter{},Bias{-1.,0.,0.};
    double PlaneOffset=0.,SphereRadius=0.;
    double Damping=3.5;   // inverse seconds
    double Stiffness=1.; // 1 = inextensible, lower = compliant stretch
    double Bend=.25;     // 0 = freely jointed, 1 = stiffest jacket
    bool operator==(const Material&) const=default;
};

template<int N> struct Span : Material
{
    static_assert(N>=2 && N<=128);
    std::array<Point,N+1> Nodes{};
    bool Sleeping=false;

    double ArcCm() const
    {
        double Sum=0.;
        for (int I=0;I<N;++I) Sum+=(Nodes[I+1]-Nodes[I]).Size();
        return Sum;
    }
    void Reset()
    {
        Nodes={}; Velocity={}; Quiet=0.; Ready=false; Sleeping=false;
    }
    void Kick(Point Speed)
    {
        if (!Valid(Speed) || Speed.Dot(Speed)==0.) return;
        for (int I=1;I<N;++I)
        {
            const double T=double(I)/N;
            Velocity[I]=Bound(Velocity[I]+Speed*(4.*T*(1.-T)),10000.);
        }
        Sleeping=false; Quiet=0.;
    }

    // True means a new polyline is available. A zero-time call still
    // updates the mount positions and may initialise a slack strand.
    bool Advance(double Seconds,Point A,Point B,double LengthCm,Point Accel={0.,0.,-980.665})
    {
        if (!Valid(Seconds) || Seconds<0. || !Valid(A) || !Valid(B) || !Valid(Accel) ||
            !Valid(LengthCm) || LengthCm<0. || !Valid(Bias) || !Valid(SphereCenter) ||
            !Valid(PlaneNormal) || !Valid(PlaneOffset) || !Valid(SphereRadius) || SphereRadius<0. ||
            !Valid(Stiffness) || Stiffness<0. || Stiffness>1. || !Valid(Bend) || Bend<0. || Bend>1. ||
            !Valid(Damping) || Damping<0.) return false;
        const Material& Settings=*this;
        const bool First=!Ready;
        const bool Changed=First || Nodes[0]!=A || Nodes[N]!=B || Paid!=LengthCm ||
            LastAccel!=Accel || Previous!=Settings;
        if (!Changed && (Sleeping || Seconds<1.e-8)) return false;
        const auto Before=Nodes;
        const double StartLength=Paid;
        const double Chord=(B-A).Size();
        const double PreviousChord=(Nodes[N]-Nodes[0]).Size();
        Paid=LengthCm; Previous=Settings; LastAccel=Accel; Ready=true;
        if (Changed) {Sleeping=false; Quiet=0.;}
        Normal=Unit(PlaneNormal,{});
        const auto Axis=Unit(B-A,{0.,1.,0.});
        Bow=Perpendicular(Axis,Accel,Bias);
        if (Paid<=Chord+1.e-7 && (Stiffness==1. || Paid<1.e-7) && !Blocked(A,B))
        {
            // No transverse degree of freedom remains. The anchors take
            // priority if the caller asks for less than their separation.
            for (int I=1;I<N;++I) Nodes[I]=A+(B-A)*(double(I)/N);
            Nodes[0]=A; Nodes[N]=B; Velocity={}; Sleeping=true;
            return First || Nodes!=Before;
        }

        // Distributed slack has two mirror solutions at a straight pose.
        // Choose a reproducible initial bow instead of waiting for noise.
        const bool SeedNow=First || (StartLength<=PreviousChord+1.e-7 && Paid>Chord+1.e-7);
        if (SeedNow)
        {
            Seed(A,B,Axis,Chord);
            Contacts();
        }
        if (Seconds<1.e-8)
        {
            if (!SeedNow)
            {
                for (int I=1;I<N;++I)
                {
                    const double T=double(I)/N;
                    Nodes[I]=Nodes[I]+(A-Before[0])*(1.-T)+(B-Before[N])*T;
                }
                Nodes[0]=A; Nodes[N]=B;
                Solve(std::max(Paid,Chord)/N,Step);
            }
            return First || Nodes!=Before;
        }

        // Bounded visual catch-up after a hitch. Always reach the final
        // mount pose. The machine, not this span, owns elapsed work.
        const double Elapsed=std::min(Seconds,24.*Step);
        const int Count=std::max(1,int(std::ceil(Elapsed/Step-1.e-5)));
        const double Dt=Elapsed/Count;
        const double Drag=std::exp(-Damping*Dt);
        const double Flexion=.07*Bend*(Dt/Step)*(Dt/Step);
        for (int Pass=1;Pass<=Count;++Pass)
        {
            const double T=SeedNow ? 1. : double(Pass)/Count;
            const auto Old=Nodes;
            Nodes[0]=T==1. ? A : Before[0]+(A-Before[0])*T;
            Nodes[N]=T==1. ? B : Before[N]+(B-Before[N])*T;
            std::array<Point,N+1> Curve{};
            for (int I=1;I<N;++I) Curve[I]=Old[I-1]+Old[I+1]-Old[I]*2.;
            for (int I=1;I<N;++I)
            {
                // Damped position Verlet with a discrete curvature energy.
                Nodes[I]=Old[I]+Velocity[I]*(Drag*Dt)+Accel*(Dt*Dt)+
                    (Curve[I]*2.-Curve[I-1]-Curve[I+1])*Flexion;
            }
            const double Length=StartLength+(Paid-StartLength)*T;
            Solve(std::max(Length,(Nodes[N]-Nodes[0]).Size())/N,Dt);
            double Excursion=0.;
            for (int I=1;I<N;++I)
            {
                Velocity[I]=Bound((Nodes[I]-Old[I])*(1./Dt),10000.);
                const auto Offset=Nodes[I]-RestPose[I];
                Excursion=std::max(Excursion,Offset.Dot(Offset));
            }
            // Near a taut stop, substep corrections can exchange sign
            // forever. Measure motion over a whole dwell, not just the
            // last velocity. A moving anchor or kick starts a fresh dwell.
            if (Changed || !Quiet || Excursion>.02*.02)
            {
                RestPose=Nodes;
                Quiet=Changed ? 0. : Dt;
            }
            else Quiet+=Dt;
            if (Quiet>=.30) {Velocity={}; Sleeping=true; break;}
        }
        return First || Nodes!=Before;
    }

private:
    static constexpr double Step=1./120.;
    std::array<Point,N+1> Velocity{},RestPose{};
    Point LastAccel{},Normal{},Bow{};
    Material Previous{};
    double Paid=0.,Quiet=0.;
    bool Ready=false;

    static bool Valid(double V)
    {
        constexpr auto Mask=0x7ff0000000000000ULL;
        return (std::bit_cast<std::uint64_t>(V)&Mask)!=Mask && std::abs(V)<=1.e6;
    }
    static bool Valid(Point P) {return Valid(P.X) && Valid(P.Y) && Valid(P.Z);}
    static Point Unit(Point V,Point Fallback)
    {
        const auto Sq=V.Dot(V);
        return Sq>1.e-20 ? V*(1./std::sqrt(Sq)) : Fallback;
    }
    static Point Bound(Point V,double Limit)
    {
        return V.Dot(V)>Limit*Limit ? V*(Limit/V.Size()) : V;
    }
    static Point Perpendicular(Point Axis,Point Prefer,Point Second)
    {
        auto Flat=[&](Point V){return V-Axis*Axis.Dot(V);};
        const Point Base=std::abs(Axis.Y)<.8 ? Point{0.,1.,0.} : Point{1.,0.,0.};
        return Unit(Flat(Prefer),Unit(Flat(Second),Unit(Flat(Base),Base)));
    }
    void Seed(Point A,Point B,Point Axis,double Chord)
    {
        Nodes[0]=A; Nodes[N]=B;
        if (Paid<=Chord+1.e-7)
        {
            for (int I=1;I<N;++I) Nodes[I]=A+(B-A)*(double(I)/N);
            return;
        }
        // Equal chords on an arc: chord / paid = sin(a)/(N sin(a/N)).
        double Lo=0.,Hi=std::numbers::pi;
        for (int J=0;J<32;++J)
        {
            const double Mid=(Lo+Hi)*.5;
            if (Paid*std::sin(Mid)>Chord*N*std::sin(Mid/N)) Lo=Mid;
            else Hi=Mid;
        }
        const double Angle=(Hi+Lo)*.5;
        const double Radius=Paid/(2.*N*std::sin(Angle/N));
        const double End=std::cos(Angle);
        for (int I=1;I<N;++I)
        {
            const double U=Angle*(2.*I/N-1.);
            Nodes[I]=(A+B)*.5+Axis*(Radius*std::sin(U))+Bow*(Radius*(std::cos(U)-End));
        }
    }
    bool Blocked(Point A,Point B) const
    {
        if (Normal.Dot(Normal)>0. && std::min(Normal.Dot(A),Normal.Dot(B))<PlaneOffset) return true;
        if (SphereRadius==0.) return false;
        const auto D=B-A;
        const auto U=A-SphereCenter;
        const double T=std::clamp(-D.Dot(U)/std::max(1.e-18,D.Dot(D)),0.,1.);
        return (U+D*T).Size()+1.e-8<SphereRadius;
    }
    void Contacts()
    {
        const bool Plane=Normal.Dot(Normal)>0.;
        if (!Plane && SphereRadius==0.) return;
        // Project the nearest point on each segment, not just the
        // particles. A small wheel can fit between adjacent samples.
        if (SphereRadius>0.) for (int I=0;I<N;++I)
        {
            const Point Link=Nodes[I+1]-Nodes[I],U=Nodes[I]-SphereCenter;
            const double T=std::clamp(-U.Dot(Link)/std::max(1.e-18,Link.Dot(Link)),0.,1.);
            const auto D=U+Link*T;
            if (D.Dot(D)>=SphereRadius*SphereRadius) continue;
            const double A=I>0 ? 1.-T : 0.,B=I+1<N ? T : 0.;
            const double Weight=A*A+B*B;
            if (Weight<1.e-10) continue;
            const auto Shift=Unit(D,Bow)*std::min(2.*SphereRadius,(SphereRadius-D.Size())/Weight);
            Nodes[I]=Nodes[I]+Shift*A;
            Nodes[I+1]=Nodes[I+1]+Shift*B;
        }
        for (int I=1;I<N;++I)
        {
            auto& P=Nodes[I];
            if (Plane) P=P+Normal*std::max(0.,PlaneOffset-Normal.Dot(P));
            const Point D=P-SphereCenter;
            if (SphereRadius>0. && D.Dot(D)<SphereRadius*SphereRadius)
            {
                P=SphereCenter+Unit(D,Bow)*SphereRadius;
                if (Plane && Normal.Dot(P)<PlaneOffset)
                {
                    // Intersection circle when both constraints are active.
                    const double H=PlaneOffset-Normal.Dot(SphereCenter);
                    const double R=std::sqrt(std::max(0.,SphereRadius*SphereRadius-H*H));
                    P=SphereCenter+Normal*H+Perpendicular(Normal,D,Bow)*R;
                }
            }
        }
    }
    void Solve(double Rest,double Dt)
    {
        // XPBD distance gradients couple adjacent links only. Solve that
        // tridiagonal system in linear time instead of propagating stretch
        // one joint per pass. Pinned endpoints have zero inverse mass.
        const double Alpha=(1.-Stiffness)/std::max(.01,Stiffness)*(Step/Dt)*(Step/Dt);
        std::array<double,N> Lambda{},Inv{},Off{},Delta{};
        std::array<Point,N> Direction{};
        for (int Pass=0;Pass<5;++Pass)
        {
            for (int I=0;I<N;++I)
            {
                const auto D=Nodes[I+1]-Nodes[I];
                const double L=D.Size();
                Direction[I]=L>1.e-10 ? D*(1./L) : Bow;
                const double Weight=(I==0 || I==N-1) ? 1. : 2.;
                Off[I]=I ? -Direction[I].Dot(Direction[I-1]) : 0.;
                const double Pivot=Weight+Alpha+1.e-7-(I ? Off[I]*Off[I]*Inv[I-1] : 0.);
                Inv[I]=1./Pivot;
                Delta[I]=(Rest-L-Alpha*Lambda[I]-(I ? Off[I]*Delta[I-1] : 0.))*Inv[I];
            }
            for (int I=N-2;I>=0;--I) Delta[I]-=Inv[I]*Off[I+1]*Delta[I+1];
            for (int I=0;I<N;++I) Lambda[I]+=Delta[I];
            for (int I=1;I<N;++I)
                Nodes[I]=Nodes[I]+Bound(Direction[I-1]*Delta[I-1]-Direction[I]*Delta[I],Rest*.8);
            Contacts();
        }
    }
};
}
