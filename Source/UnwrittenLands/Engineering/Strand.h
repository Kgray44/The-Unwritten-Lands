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

namespace ContactDetail
{
inline bool FiniteCm(double V)
{
    constexpr auto Exponent=0x7ff0000000000000ULL;
    return (std::bit_cast<std::uint64_t>(V)&Exponent)!=Exponent && std::abs(V)<=1.e6;
}
inline bool FiniteCm(Point P) {return FiniteCm(P.X) && FiniteCm(P.Y) && FiniteCm(P.Z);}
inline Point Cross(Point A,Point B)
{
    return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
}
inline Point Lower(Point A,Point B)
{
    return {std::min(A.X,B.X),std::min(A.Y,B.Y),std::min(A.Z,B.Z)};
}
inline Point Upper(Point A,Point B)
{
    return {std::max(A.X,B.X),std::max(A.Y,B.Y),std::max(A.Z,B.Z)};
}
inline Point Magnitude(Point A) {return {std::abs(A.X),std::abs(A.Y),std::abs(A.Z)};}

struct Witness
{
    Point Outward;
    double Gap,Along; // signed separation in cm, barycentric weight of second node
};

struct Solid
{
    // Round shapes store the two cap centres. A box has radius zero,
    // a centre, half dimensions and three orthonormal world-space axes.
    Point Origin{},Other{},AxisX{},AxisY{},AxisZ{},Low{},High{};
    double Radius=0.;
    bool operator==(const Solid&) const=default;

    bool Overlaps(Point Lo,Point Hi) const
    {
        return Hi.X>=Low.X && Lo.X<=High.X && Hi.Y>=Low.Y && Lo.Y<=High.Y &&
            Hi.Z>=Low.Z && Lo.Z<=High.Z;
    }
    Witness Query(Point A,Point B,Point Prefer) const
    {
        const Point Edge=B-A,Base=A-Origin;
        if (Radius==0.) return BoxQuery(Base,Edge,Prefer);

        // Closest points on two finite segments. A sphere is the
        // zero-length capsule. Re-clamp on either end cap.
        const Point Spine=Other-Origin;
        const double LL=Edge.Dot(Edge),SS=Spine.Dot(Spine),LS=Edge.Dot(Spine);
        const double LE=Edge.Dot(Base),SE=Spine.Dot(Base);
        const double Det=LL*SS-LS*LS;
        double T=0.,U=0.;
        if (LL>1.e-18)
        {
            T=Det>1.e-12*LL*SS ? (LS*SE-SS*LE)/Det : (.5*LS-LE)/LL;
            T=std::clamp(T,0.,1.);
        }
        if (SS>1.e-18)
        {
            U=std::clamp((SE+T*LS)/SS,0.,1.);
            if (LL>1.e-18) T=std::clamp((U*LS-LE)/LL,0.,1.);
        }
        const auto Offset=Base+Edge*T-Spine*U;
        const double Distance=Offset.Size();
        if (Distance>1.e-10) return {Offset*(1./Distance),Distance-Radius,T};
        // At the exact axis use a normal transverse to both segments.
        Point Side=Cross(Edge,Spine);
        if (Side.Dot(Side)<1.e-16)
        {
            const auto Longer=LL>=SS ? Edge : Spine;
            const double L2=std::max(LL,SS);
            Side=Prefer;
            if (L2>1.e-18)
            {
                Side=Prefer-Longer*(Prefer.Dot(Longer)/L2);
                if (Side.Dot(Side)<1.e-16)
                    Side=Cross(Longer,Longer.X*Longer.X<.5*L2 ? Point{1.,0.,0.} : Point{0.,1.,0.});
            }
        }
        if (Side.Dot(Prefer)<0.) Side=Side*(-1.);
        return {Side*(1./std::max(1.e-18,Side.Size())),-Radius,T};
    }

    Witness BoxQuery(Point Start,Point Edge,Point Prefer) const
    {
        // Segment vs oriented box SAT. The three face normals alone miss
        // edge-edge separation near a corner. The largest signed gap is
        // also a conservative lower bound on travel to first contact.
        const double L2=Edge.Dot(Edge);
        Witness Best{{},-1.e30,0.};
        auto TestAxis=[&](Point Axis)
        {
            const double Along=Axis.Dot(Edge),Mid=Axis.Dot(Start)+.5*Along;
            const double Half=Other.X*std::abs(Axis.Dot(AxisX))+
                Other.Y*std::abs(Axis.Dot(AxisY))+Other.Z*std::abs(Axis.Dot(AxisZ));
            const double Gap=std::abs(Mid)-.5*std::abs(Along)-Half;
            if (Gap<=Best.Gap) return;
            const double Sign=Mid<0. || (Mid==0. && Prefer.Dot(Axis)<0.) ? -1. : 1.;
            const double T=std::abs(Along)>1.e-9 ? (Sign*Along>0. ? 0. : 1.) :
                (L2>1.e-18 ? std::clamp(-Start.Dot(Edge)/L2,0.,1.) : 0.);
            Best={Axis*Sign,Gap,T};
        };
        TestAxis(AxisX); TestAxis(AxisY); TestAxis(AxisZ);
        if (L2>1.e-18) for (Point Direction : {AxisX,AxisY,AxisZ})
        {
            const Point Side=Cross(Edge,Direction);
            const double Sq=Side.Dot(Side);
            if (Sq>1.e-16*L2) TestAxis(Side*(1./std::sqrt(Sq)));
        }
        return Best;
    }
};
}

// Cache a small, stable set of nearby rigid parts per free span. Supply
// centreline clearance (include jacket radius) in the span's local cm.
// Rejected entries leave the previous set untouched.
class ContactSet
{
    template<int> friend struct Span;
public:
    static constexpr int Capacity=12;
private:
    std::array<ContactDetail::Solid,Capacity> Shapes{};
    int Used=0;
public:
    int Size() const {return Used;}
    bool TouchesLink(Point A,Point B) const
    {
        for (int I=0;I<Used;++I)
            if (Shapes[I].Query(A,B,{}).Gap<0.) return true;
        return false;
    }
    void Clear() {Used=0;}
    bool operator==(const ContactSet& Other) const
    {
        if (Used!=Other.Used) return false;
        for (int I=0;I<Used;++I) if (Shapes[I]!=Other.Shapes[I]) return false;
        return true;
    }
    bool AddSphere(Point Center,double Radius) {return AddCapsule(Center,Center,Radius);}
    bool AddCapsule(Point A,Point B,double Radius)
    {
        using namespace ContactDetail;
        if (Used==Capacity || !FiniteCm(A) || !FiniteCm(B) || !FiniteCm(Radius) || Radius<=0.) return false;
        const Point Pad{Radius,Radius,Radius};
        Shapes[Used++]={A,B,{},{},{},Lower(A,B)-Pad,Upper(A,B)+Pad,Radius};
        return true;
    }
    bool AddBox(Point Center,Point HalfSize,Point AxisX={1.,0.,0.},Point AxisY={0.,1.,0.})
    {
        using namespace ContactDetail;
        if (Used==Capacity || !FiniteCm(Center) || !FiniteCm(HalfSize) ||
            HalfSize.X<=0. || HalfSize.Y<=0. || HalfSize.Z<=0. ||
            !FiniteCm(AxisX) || !FiniteCm(AxisY) || AxisX.Size()<1.e-9 || AxisY.Size()<1.e-9) return false;
        AxisX=AxisX*(1./AxisX.Size());
        AxisY=AxisY*(1./AxisY.Size());
        if (std::abs(AxisX.Dot(AxisY))>1.e-5) return false;
        auto AxisZ=Cross(AxisX,AxisY);
        AxisZ=AxisZ*(1./AxisZ.Size());
        AxisY=Cross(AxisZ,AxisX);
        const Point Pad=Magnitude(AxisX)*HalfSize.X+Magnitude(AxisY)*HalfSize.Y+Magnitude(AxisZ)*HalfSize.Z;
        Shapes[Used++]={Center,HalfSize,AxisX,AxisY,AxisZ,Center-Pad,Center+Pad,0.};
        return true;
    }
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
    double Friction=.36; // dimensionless Coulomb coefficient
    bool operator==(const Material&) const=default;
};

template<int N> struct Span : Material
{
    static_assert(N>=2 && N<=128);
    std::array<Point,N+1> Nodes{};
    bool Sleeping=false;

    // Reuse precomputed axes and broad-phase bounds until the host moves
    // or replaces a nearby part. Re-submitting a stable set is sleep-safe.
    bool SetContacts(const ContactSet& Nearby)
    {
        if (Solids==Nearby) return false;
        Solids=Nearby; ContactChanged=true; Quiet=0.; Sleeping=false;
        return true;
    }
    // An external pair solver may separate strands after integration.
    // Preserve pins and tangential motion, cancel only inward velocity.
    bool ShiftNode(int I,Point Delta)
    {
        if (!Ready || I<=0 || I>=N || !Valid(Delta)) return false;
        const double Sq=Delta.Dot(Delta);
        if (Sq<1.e-20) return false;
        const Point Next=Nodes[I]+Delta;
        if (!Valid(Next) || Next==Nodes[I]) return false;
        Nodes[I]=Next;
        const double Into=Velocity[I].Dot(Delta);
        if (Into<0.) Velocity[I]=Velocity[I]-Delta*(Into/Sq);
        if (Sq>.02*.02) {Quiet=0.; Sleeping=false;}
        return true;
    }

    // A harness resolves contact after the free-motion solve. Its final
    // resting configuration can be stable even under persistent pressure.
    void Park()
    {
        if (!Ready) return;
        Velocity={}; Sleeping=true; RestPose=Nodes; Quiet=0.;
    }
    void RecheckSolids()
    {
        if (Ready) Contacts();
    }
    // Opt-in host contact after the integration step. Reuse the same
    // pinned distance constraints without advancing gravity or time.
    void RefitAfterContact()
    {
        if (Ready) Solve(std::max(Paid,(Nodes[N]-Nodes[0]).Size())/N,Step);
    }
    void WakeForContact()
    {
        Sleeping=false; Quiet=0.;
    }
    // Optional jacket bending at fixed sleeves. Apply the transverse
    // part of the end curvature to the adjacent movable node only.
    // Advance handles distance, damping, collisions and both anchors.
    void GuideEnds(Point Start,Point End,double Seconds)
    {
        if (!Ready || Sleeping || !(Seconds>0. && Seconds<=3600.) || Bend<=0. ||
            Paid<=(Nodes[N]-Nodes[0]).Size()+1.e-7) return;
        const double Gain=.025*Bend*std::min(Seconds,4.*Step)/(Step*Step);
        auto Guide=[&](int Pin,int I,Point Exit)
        {
            if (!Valid(Exit) || Exit.Dot(Exit)<1.e-12) return;
            const auto Axis=Unit(Nodes[I]-Nodes[Pin],{});
            const auto Direction=Unit(Exit,{});
            const auto Turn=Direction-Axis*Axis.Dot(Direction);
            Velocity[I]=Bound(Velocity[I]+Turn*(std::min(8.,Paid/N)*Gain),10000.);
        };
        Guide(0,1,Start);
        Guide(N,N-1,End);
    }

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
        return Integrate(Seconds,A,B,LengthCm,Accel,nullptr);
    }
    // Only for an already seated, fixed-length span. Stations are physical
    // material coordinates. A footfall must not redistribute the copper
    // evenly between links or slide the cut distance around a turn.
    bool AdvanceResting(double Seconds,const std::array<Point,N+1>& Survey,Point Accel)
    {
        if (!Ready || !(Seconds>0.) || Survey[0]!=Nodes[0] || Survey[N]!=Nodes[N] ||
            Stiffness!=1.) return false;
        std::array<double,N> Segment{};
        double Arc=0.;
        for (int I=0;I<N;++I)
        {
            Segment[I]=(Survey[I+1]-Survey[I]).Size();
            if (!Valid(Segment[I]) || Segment[I]<=1.e-6) return false;
            Arc+=Segment[I];
        }
        if (std::abs(Arc-Paid)>1.e-5) return false;
        return Integrate(Seconds,Survey[0],Survey[N],Paid,Accel,&Segment);
    }
private:
    bool Integrate(double Seconds,Point A,Point B,double LengthCm,Point Accel,
                   const std::array<double,N>* Segment)
    {
        if (!Valid(Seconds) || Seconds<0. || !Valid(A) || !Valid(B) || !Valid(Accel) ||
            !Valid(LengthCm) || LengthCm<0. || !Valid(Bias) || !Valid(SphereCenter) ||
            !Valid(PlaneNormal) || !Valid(PlaneOffset) || !Valid(SphereRadius) || SphereRadius<0. ||
            !Valid(Stiffness) || Stiffness<0. || Stiffness>1. || !Valid(Bend) || Bend<0. || Bend>1. ||
            !Valid(Damping) || Damping<0. || !Valid(Friction) || Friction<0.) return false;
        const Material& Settings=*this;
        const bool First=!Ready;
        const bool Changed=First || ContactChanged || Nodes[0]!=A || Nodes[N]!=B || Paid!=LengthCm ||
            LastAccel!=Accel || Previous!=Settings;
        if (!Changed && (Sleeping || Seconds<1.e-8)) return false;
        const auto Before=Nodes;
        const double StartLength=Paid;
        const double Chord=(B-A).Size();
        const double PreviousChord=(Nodes[N]-Nodes[0]).Size();
        Paid=LengthCm; ContactChanged=false; Previous=Settings; LastAccel=Accel; Ready=true;
        if (Changed) {Sleeping=false; Quiet=0.;}
        Normal=Unit(PlaneNormal,{});
        const auto Axis=Unit(B-A,{0.,1.,0.});
        Bow=Perpendicular(Axis,Accel,Bias);
        if (!Segment && Paid<=Chord+1.e-7 && (Stiffness==1. || Paid<1.e-7) && !Blocked(A,B))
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
            if (!Segment)
            {
                for (int I=1;I<N;++I) Curve[I]=Old[I-1]+Old[I+1]-Old[I]*2.;
            }
            else for (int I=1;I<N;++I)
            {
                const double L=(*Segment)[I-1],R=(*Segment)[I];
                Curve[I]=((Old[I-1]-Old[I])*R+(Old[I+1]-Old[I])*L)*(2./(L+R));
            }
            for (int I=1;I<N;++I)
            {
                // Damped position Verlet with a discrete curvature energy.
                Nodes[I]=Old[I]+Velocity[I]*(Drag*Dt)+Accel*(Dt*Dt)+
                    (Curve[I]*2.-Curve[I-1]-Curve[I+1])*Flexion;
            }
            const double Length=StartLength+(Paid-StartLength)*T;
            Solve(std::max(Length,(Nodes[N]-Nodes[0]).Size())/N,Dt,&Old,Segment);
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
    ContactSet Solids;
    bool ContactChanged=false;
    double Paid=0.,Quiet=0.;
    bool Ready=false;

    static bool Valid(double V) {return ContactDetail::FiniteCm(V);}
    static bool Valid(Point P) {return ContactDetail::FiniteCm(P);}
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
        for (int K=0;K<Solids.Used;++K)
        {
            const auto& Shape=Solids.Shapes[K];
            if (Shape.Overlaps(ContactDetail::Lower(A,B),ContactDetail::Upper(A,B)) &&
                Shape.Query(A,B,Bow).Gap< -1.e-8) return true;
        }
        if (SphereRadius==0.) return false;
        const auto D=B-A;
        const auto U=A-SphereCenter;
        const double T=std::clamp(-D.Dot(U)/std::max(1.e-18,D.Dot(D)),0.,1.);
        return (U+D*T).Size()+1.e-8<SphereRadius;
    }
    using Poses=std::array<Point,N+1>;

    // Position-level Coulomb friction. The available slip correction is
    // limited by the normal correction. No extra damping in free flight.
    Point Push(Point Direction,double Depth,Point Slip) const
    {
        const Point Tangential=Slip-Direction*Slip.Dot(Direction);
        return Direction*Depth-Bound(Tangential,Friction*Depth);
    }
    void Separate(int I,double T,Point Direction,double Depth,const Poses* Old)
    {
        if (Depth<=1.e-10) return;
        const double A=I>0 ? 1.-T : 0.,B=I+1<N ? T : 0.;
        const double Mass=A*A+B*B;
        if (Mass<1.e-10) return;
        Point Move=Direction*Depth;
        if (Old && Friction>0.)
        {
            const Point Slip=(Nodes[I]-(*Old)[I])*(1.-T)+(Nodes[I+1]-(*Old)[I+1])*T;
            Move=Push(Direction,Depth,Slip);
        }
        // Limit leverage near an immovable anchor. Incompatible contact
        // sets may stretch the strand, but can never displace either pin.
        Move=Move*(1./std::max(.0625,Mass));
        Nodes[I]=Nodes[I]+Move*A;
        Nodes[I+1]=Nodes[I+1]+Move*B;
    }
    void SweepEdge(int I,const ContactDetail::Solid& Shape,const Poses& Old)
    {
        const auto DA=Nodes[I]-Old[I],DB=Nodes[I+1]-Old[I+1];
        if (std::max(DA.Dot(DA),DB.Dot(DB))<1.e-14) return;
        // Conservative advancement of a whole edge against a static
        // convex obstacle. Limit work for nearly grazing trajectories.
        // Each separating plane bounds the earliest possible crossing.
        double Time=0.;
        for (int Attempt=0;Attempt<8;++Attempt)
        {
            const auto Q=Shape.Query(Old[I]+DA*Time,Old[I+1]+DB*Time,Bow);
            const double VA=-DA.Dot(Q.Outward),VB=-DB.Dot(Q.Outward);
            const double Closing=std::max(VA,VB);
            if (Closing<=1.e-10 || Q.Gap>Closing*(1.-Time)) return;
            if (Q.Gap<=1.e-7)
            {
                if (Q.Gap>=-1.e-5)
                    Separate(I,Q.Along,Q.Outward,(1.-Time)*(VA+(VB-VA)*Q.Along),&Old);
                return;
            }
            Time+=Q.Gap/Closing;
        }
    }
    void NearbyContacts(const Poses* Old,bool Sweep)
    {
        using namespace ContactDetail;
        if (!Solids.Used) return;
        Point Lo=Nodes[0],Hi=Lo;
        for (int I=0;I<=N;++I)
        {
            Lo=Lower(Lo,Nodes[I]); Hi=Upper(Hi,Nodes[I]);
            if (Sweep && Old) {Lo=Lower(Lo,(*Old)[I]); Hi=Upper(Hi,(*Old)[I]);}
        }
        for (int K=0;K<Solids.Used;++K)
        {
            const auto& Shape=Solids.Shapes[K];
            if (!Shape.Overlaps(Lo,Hi)) continue;
            for (int I=0;I<N;++I)
            {
                const Point A=Lower(Nodes[I],Nodes[I+1]),B=Upper(Nodes[I],Nodes[I+1]);
                if (Sweep && Old && Shape.Overlaps(Lower(A,Lower((*Old)[I],(*Old)[I+1])),
                    Upper(B,Upper((*Old)[I],(*Old)[I+1])))) SweepEdge(I,Shape,*Old);
                if (!Shape.Overlaps(A,B)) continue;
                const auto Q=Shape.Query(Nodes[I],Nodes[I+1],Bow);
                if (Q.Gap<0.) Separate(I,Q.Along,Q.Outward,-Q.Gap,Old);
            }
            // A neighbouring edge may have pushed a particle back in.
            for (int I=1;I<N;++I) if (Shape.Overlaps(Nodes[I],Nodes[I]))
            {
                const auto Q=Shape.Query(Nodes[I],Nodes[I],Bow);
                if (Q.Gap<0.) Separate(I-1,1.,Q.Outward,-Q.Gap,Old);
            }
        }
    }
    void Contacts(const Poses* Old=nullptr,bool Sweep=false)
    {
        NearbyContacts(Old,Sweep);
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
            if (Plane)
            {
                const double Depth=PlaneOffset-Normal.Dot(P);
                if (Depth>0.) P=P+Push(Normal,Depth,Old ? P-(*Old)[I] : Point{});
            }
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
    void Solve(double Rest,double Dt,const Poses* Old=nullptr,const std::array<double,N>* Segment=nullptr)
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
                const double Target=Segment ? (*Segment)[I] : Rest;
                Delta[I]=(Target-L-Alpha*Lambda[I]-(I ? Off[I]*Delta[I-1] : 0.))*Inv[I];
            }
            for (int I=N-2;I>=0;--I) Delta[I]-=Inv[I]*Off[I+1]*Delta[I+1];
            for (int I=0;I<N;++I) Lambda[I]+=Delta[I];
            for (int I=1;I<N;++I)
                Nodes[I]=Nodes[I]+Bound(Direction[I-1]*Delta[I-1]-Direction[I]*Delta[I],Rest*.8);
            Contacts(Old,Pass==0 || Pass==4);
        }
        // A moving short fall can become ill-conditioned near a straight
        // chord. Limit elastic extension to 0.02% of taut paid length.
        // Convex interpolation with a straight configuration bounds the
        // arc without changing either pin. Contacts have final priority.
        if (Stiffness>=HoistStiffness && Stiffness<1.)
        {
            const auto D=Nodes[N]-Nodes[0];
            const double Chord=D.Size();
            if (Chord>=Rest*N-1.e-6)
            {
                const double Excess=ArcCm()-Chord,Limit=Chord*.0002;
                if (Excess>Limit && !Blocked(Nodes[0],Nodes[N]))
                {
                    for (int I=1;I<N;++I)
                    {
                        const auto Straight=Nodes[0]+D*(double(I)/N);
                        Nodes[I]=Straight+(Nodes[I]-Straight)*(Limit/Excess);
                    }
                    Contacts(Old,false);
                }
            }
        }
    }
};
}
