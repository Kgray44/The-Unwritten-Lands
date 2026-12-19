#pragma once

#include "Suspension.h"
#include "WireContact.h"

namespace Ingenuity::Flex
{
// A real free end, not the fixed-length bridge used between two sheaves.
// Local centimetres, seconds. All inverse masses are relative to a cable
// particle. The character retains complete control of its own movement.
struct WalkerShape
{
    Point Base{},Top{};
    double Radius=0.;
    bool operator==(const WalkerShape&) const=default;
    bool Valid() const
    {
        return ContactDetail::FiniteCm(Base) && ContactDetail::FiniteCm(Top) &&
            Radius>=0. && Radius<=250. && (Top-Base).Size()<=500.;
    }
};

struct LooseLine
{
    static constexpr int Count=16;
    using Positions=std::array<Point,Count+1>;
    Positions Nodes{},Velocity{},Old{};
    double Pitch=11.5,Radius=.85,MassInv=1.,Bend=.012,AreaPerKg=.125,Damping=1.15;
    void Hang(Point Anchor,int KindIndex,double Cm)
    {
        Pitch=Cm;
        if (KindIndex==1) {Radius=1.3;MassInv=.65;Bend=.006;AreaPerKg=.083;Damping=.98;}
        if (KindIndex==2) {Radius=2.45;MassInv=.15;Bend=.002;AreaPerKg=.021;Damping=.81;}
        for (int I=0;I<=Count;++I) Nodes[I]=Anchor-Point{0.,0.,Pitch*I};
        Old=Nodes;
        Velocity={};
    }
    double Inv(int I) const {return I==0 ? 0. : I==Count ? MassInv*.48 : MassInv;}
    double Gauge(int I) const {return I==Count-1 ? 3. : Radius;}
    void Integrate(double Dt,Point Air)
    {
        Old=Nodes;
        const double Decay=std::exp(-Damping*Dt);
        const Point Gravity{0.,0.,-980.665};
        for (int I=1;I<=Count;++I)
        {
            const auto Axis=Old[I]-Old[I-1],Rel=Air-Velocity[I];
            const auto Cross=Rel-Axis*(Axis.Dot(Rel)/std::max(1.e-9,Axis.Dot(Axis)));
            const auto Force=Gravity+Drag(Cross,AreaPerKg);
            const auto Curve=I<Count ? Old[I+1]+Old[I-1]-Old[I]*2. : Point{};
            Nodes[I]=Old[I]+Velocity[I]*(Decay*Dt)+(Force+Curve*(14400.*Bend))*(Dt*Dt);
        }
    }
    // Solve linearised joint lengths together, with zero root mass
    // response and a weighted end fitting. One forward and back sweep.
    void Tension()
    {
        std::array<double,Count> InvD{},Lower{},Right{};
        std::array<Point,Count> Axis{};
        for (int I=0;I<Count;++I)
        {
            const auto Delta=Nodes[I+1]-Nodes[I];
            const double D=Delta.Size();
            Axis[I]=D>1.e-8 ? Delta*(1./D) : Point{0.,0.,-1.};
            const double L=I ? -Inv(I)*Axis[I].Dot(Axis[I-1]) : 0.;
            Lower[I]=L;
            InvD[I]=1./(Inv(I)+Inv(I+1)+1.e-7-(I ? L*L*InvD[I-1] : 0.));
            Right[I]=(Pitch-D-(I ? L*Right[I-1] : 0.))*InvD[I];
        }
        for (int I=Count-2;I>=0;--I) Right[I]-=InvD[I]*Lower[I+1]*Right[I+1];
        for (int I=1;I<=Count;++I)
        {
            auto Move=Axis[I-1]*Right[I-1];
            if (I<Count) Move=Move-Axis[I]*Right[I];
            Move=Move*Inv(I);
            Nodes[I]=Nodes[I]+Move*std::min(1.,.7*Pitch/std::max(1.e-9,Move.Size()));
        }
    }
    double Response(int I,double U) const {return Inv(I)*(1.-U)*(1.-U)+Inv(I+1)*U*U;}
    void Apply(int I,double U,Point Delta)
    {
        if (I) Nodes[I]=Nodes[I]+Delta*(Inv(I)*(1.-U));
        Nodes[I+1]=Nodes[I+1]+Delta*(Inv(I+1)*U);
    }
    void Push(int I,double T,Point N,double Depth,Point Motion={})
    {
        const auto Slide=(Nodes[I]-Old[I])*(1.-T)+(Nodes[I+1]-Old[I+1])*T-Motion;
        const auto Slip=Slide-N*Slide.Dot(N);
        const Point Travel=N*Depth-Slip*std::min(.48,.24*Depth/std::max(1.e-8,Slip.Size()));
        Apply(I,T,Travel*(1./std::max(.15*MassInv,Response(I,T))));
    }
    void Finish(double Dt)
    {
        for (int I=1;I<=Count;++I)
        {
            const auto V=(Nodes[I]-Old[I])*(1./Dt);
            Velocity[I]=V*std::min(1.,550./std::max(1.e-8,V.Size()));
        }
    }
};

struct HangingSet
{
    using Poses=LooseLine::Positions;
    static constexpr int Count=LooseLine::Count;
    static constexpr int Lines=3;
    static constexpr double X=-187.,Z=261.;
    static constexpr Point Pin(int I) {return {X,25.*I,Z};}
    std::array<LooseLine,Lines> Line{};
    bool Sleeping=false;
    int BodyMask=0,PairMask=0; // Contacted materials during the last physical step
    WalkerShape Prior{};
    HangingSet()
    {
        for (int I=0;I<Lines;++I) Line[I].Hang(Pin(I),I,11.5);
    }

    void Wake() {RestTime=0.; Sleeping=false;}
    void BreakSweep() {Prior={};Wake();}
    bool Still(WalkerShape Body,Point Air) const {return Sleeping && Air==LastAir && Body==Prior;}
    // Track the last capsule even while the mill sleeps. This keeps the
    // first frame of a fast approach swept, without ticking for distant steps.
    bool MayTouch(WalkerShape Body) const
    {
        if (!Body.Valid() || !Body.Radius) return false;
        const auto From=Prior.Radius ? Prior : Body;
        using ContactDetail::Lower;
        using ContactDetail::Upper;
        const Forge::Jacket::Bounds Box(
            Lower(Lower(From.Base,From.Top),Lower(Body.Base,Body.Top)),
            Upper(Upper(From.Base,From.Top),Upper(Body.Base,Body.Top)),std::max(From.Radius,Body.Radius)+3.1);
        if (!Box.Near({X-200.,-200.,Z-200.},{X+200.,250.,Z+200.})) return false;
        // A grazing shoulder can meet the middle of a link first.
        for (const auto& Cable:Line) for (int I=0;I<Count;++I)
        {
            const auto A=Cable.Nodes[I],B=Cable.Nodes[I+1];
            if (Box.Near(Lower(A,B),Upper(A,B))) return true;
        }
        return false;
    }

    // No UE sweeps during solver iterations. Cache one local supporting
    // plane per hit link for this frame. Do not retain a stale scene hit.
    template<class Scene>
    bool Advance(double Seconds,WalkerShape Body,Point Air,Scene& World)
    {
        BodyMask=PairMask=0;
        if (!Body.Valid() || !ContactDetail::FiniteCm(Air) || !(Seconds>0. && Seconds<=3600.)) return false;
        const bool Moving=Body!=Prior && (MayTouch(Body) || (Prior.Radius && !Body.Radius));
        if (Sleeping && !Moving && Air==LastAir && !World.Nearby()) {Prior=Body;return false;}
        const bool Probe=Sleeping && !Moving && Air==LastAir;
        if (Sleeping && !Probe) Wake();
        if (!Prior.Radius || !Body.Radius) Prior=Body;
        const double Time=std::min(Seconds,.125);
        const int Steps=std::clamp(int(std::ceil(std::max(Time*120.-1.e-6,(Body.Base-Prior.Base).Size()/7.))),1,20);
        const double Dt=Time/Steps;
        const auto FrameStart=std::array{Line[0].Nodes,Line[1].Nodes,Line[2].Nodes};
        WalkerShape Prev=Prior;
        for (int S=1;S<=Steps;++S)
        {
            const double T=double(S)/Steps;
            const WalkerShape Now{Prior.Base+(Body.Base-Prior.Base)*T,Prior.Top+(Body.Top-Prior.Top)*T,
                Prior.Radius+(Body.Radius-Prior.Radius)*T};
            for (auto& Cable:Line) Cable.Integrate(Dt,Air);
            // Spend extra iterations only on a deep pinch, e.g. when a
            // moving shoulder pushes the jacket against two other lines.
            for (int Pass=0;Pass<12;++Pass)
            {
                for (auto& Cable:Line) Cable.Tension();
                const bool Pinched=Contacts(Pass ? Now : Prev,Now,Pass==0);
                if (Pass>=3 && !Pinched) break;
            }
            if (S==Steps && World.Nearby())
            {
                int WorldMask=0;
                for (int I=0;I<Lines;++I)
                    if (ProjectScene(Line[I],FrameStart[I],World,Hits[I])) WorldMask|=1<<I;
                if (WorldMask)
                {
                    // The body and the wall can sandwich one line. Resolve
                    // both constraints against the same contact planes.
                    for (int Pass=0;Pass<4;++Pass)
                    {
                        for (auto& Cable:Line) Cable.Tension();
                        Contacts(Now,Now,false);
                        for (int I=0;I<Lines;++I) if (WorldMask&(1<<I)) ProjectPlanes(Line[I],Hits[I]);
                    }
                }
            }
            for (auto& Cable:Line) Cable.Finish(Dt);
            Prev=Now;
        }
        Prior=Body;
        LastAir=Air;
        double Excursion=0.;
        for (int I=0;I<Lines;++I) for (int J=1;J<=Count;++J)
        {
            const auto Drift=Line[I].Nodes[J]-Rest[I][J];
            Excursion=std::max(Excursion,Drift.Dot(Drift));
        }
        if (!RestTime || Excursion>.035*.035)
        {
            for (int I=0;I<Lines;++I) Rest[I]=Line[I].Nodes;
            Sleeping=false;
            RestTime=0.;
        }
        RestTime+=std::min(.05,Time);
        if (RestTime>.5)
        {
            for (auto& Cable:Line) Cable.Velocity={};
            Sleeping=true;
        }
        return !Probe || !Sleeping;
    }
private:
    std::array<Poses,Lines> Rest{};
    Point LastAir{};
    double RestTime=0.;
    using Bounds=Forge::Jacket::Bounds;

    bool Contacts(WalkerShape Prev,WalkerShape Body,bool Sweep)
    {
        using ContactDetail::Lower;
        using ContactDetail::Upper;
        bool Pinched=false;
        std::array<Bounds,Lines> Whole;
        Bounds Edge[Lines][Count];
        const Bounds Capsule(Lower(Lower(Prev.Base,Prev.Top),Lower(Body.Base,Body.Top)),
                             Upper(Upper(Prev.Base,Prev.Top),Upper(Body.Base,Body.Top)),std::max(Prev.Radius,Body.Radius));
        for (int K=0;K<Lines;++K)
        {
            auto& Cable=Line[K];
            auto& Shape=Whole[K];
            Shape=Bounds(Cable.Nodes[0],Cable.Nodes[0],0.);
            for (int I=0;I<Count;++I)
            {
                auto& Box=Edge[K][I];
                const auto& M=Cable.Nodes;
                const auto& O=Sweep ? Cable.Old : Cable.Nodes;
                Box=Bounds(Lower(Lower(M[I],M[I+1]),Lower(O[I],O[I+1])),
                           Upper(Upper(M[I],M[I+1]),Upper(O[I],O[I+1])),Cable.Gauge(I));
                if (Body.Radius && Box.Near(Capsule.Lo,Capsule.Hi))
                {
                    Forge::Jacket::Touch Q;
                    if (Q.Find(O[I],O[I+1],Prev.Base,Prev.Top,M[I]-O[I],M[I+1]-O[I+1],
                        Body.Base-Prev.Base,Body.Top-Prev.Top,std::max(Body.Radius,Prev.Radius)+Cable.Gauge(I)))
                    {
                        Pinched|=Q.Depth>.025;
                        BodyMask|=1<<K;
                        Cable.Push(I,Q.Along,Q.Normal,Q.Depth,Body.Base-Prev.Base);
                    }
                }
                Shape.Lo=Lower(Shape.Lo,Box.Lo);
                Shape.Hi=Upper(Shape.Hi,Box.Hi);
            }
        }
        for (int K=0;K<Lines;++K) for (int H=K+1;H<Lines;++H)
        {
            if (!Whole[K].Near(Whole[H].Lo,Whole[H].Hi)) continue;
            auto& L=Line[K]; auto& R=Line[H];
            for (int I=0;I<Count;++I)
            {
                if (!Edge[K][I].Near(Whole[H].Lo,Whole[H].Hi)) continue;
                for (int J=0;J<Count;++J)
                {
                    if (!Edge[K][I].Near(Edge[H][J].Lo,Edge[H][J].Hi)) continue;
                    const auto& A=Sweep ? L.Old : L.Nodes;
                    const auto& B=Sweep ? R.Old : R.Nodes;
                    Forge::Jacket::Touch Q;
                    if (!Q.Find(A[I],A[I+1],B[J],B[J+1],L.Nodes[I]-A[I],L.Nodes[I+1]-A[I+1],
                        R.Nodes[J]-B[J],R.Nodes[J+1]-B[J+1],L.Gauge(I)+R.Gauge(J))) continue;
                    const double Total=L.Response(I,Q.Along)+R.Response(J,Q.Across);
                    const Point Delta=Q.Normal*(Q.Depth/std::max(.05,Total));
                    PairMask|=(1<<K)|(1<<H);
                    L.Apply(I,Q.Along,Delta);
                    R.Apply(J,Q.Across,Delta*(-1.));
                    Pinched|=Q.Depth>.025;
                }
            }
        }
        return Pinched;
    }
    struct Contact {Point N;double U=0.,Offset=0.;};
    using Planes=std::array<Contact,Count>;
    std::array<Planes,Lines> Hits{};
    template<class Scene>
    static bool ProjectScene(LooseLine& Cable,const Poses& Old,Scene& World,Planes& Surfaces)
    {
        Surfaces={};
        bool Found=false;
        for (int I=0;I<Count;++I)
        {
            auto& Q=Surfaces[I];
            double Depth=0.;
            if (!World.Project(Old[I],Old[I+1],Cable.Nodes[I],Cable.Nodes[I+1],Cable.Gauge(I),Q.U,Q.N,Depth) ||
                !(Depth>0. && Q.U>=0. && Q.U<=1.) || !ContactDetail::FiniteCm(Q.N) ||
                std::abs(Q.N.Dot(Q.N)-1.)>1.e-4) {Q={};continue;}
            const auto Hit=Cable.Nodes[I]*(1.-Q.U)+Cable.Nodes[I+1]*Q.U;
            Q.Offset=Hit.Dot(Q.N)+std::min(30.,Depth);
            Found=true;
        }
        return Found;
    }
    static void ProjectPlanes(LooseLine& Cable,const Planes& Surfaces)
    {
        for (int I=0;I<Count;++I)
        {
            const auto& Q=Surfaces[I];
            const auto Hit=Cable.Nodes[I]*(1.-Q.U)+Cable.Nodes[I+1]*Q.U;
            const double Depth=Q.Offset-Hit.Dot(Q.N);
            if (Depth>1.e-6) Cable.Push(I,Q.U,Q.N,Depth);
            // A link can rotate about the hit as tension returns. Keep
            // its full thickness on the free side of this local plane.
            for (int J=std::max(I,1);J<=I+1;++J)
            {
                auto& P=Cable.Nodes[J];
                P=P+Q.N*std::max(0.,Q.Offset-P.Dot(Q.N));
            }
        }
    }
};
}
