#pragma once

#include "LooseLine.h"

namespace Ingenuity::Forge::Jacket
{
// An optional contact adapter for the exposed twelve links between the
// two fixed, curved crimp sleeves. All inputs are stand-local centimetres.
// No authority over the cut, electrical state, player or supporting objects.
struct FieldCable
{
    static constexpr int N=WireDetail::Lead::Links;
    using BodyType=Flex::Span<N>;
    using Poses=std::array<Point,N+1>;
    bool Fresh=true,OnPlayer=false,OnScene=false;
    Point Start{},End{};
    Sweep<N> Contact;

    void SetSleeves(const WireDetail::Lead& Shape)
    {
        constexpr int A=WireDetail::Lead::First,B=WireDetail::Lead::Last;
        Start=At(Shape.Path[A]-Shape.Path[A-1]);
        End=At(Shape.Path[B]-Shape.Path[B+1]);
    }

    static void Configure(BodyType& Body)
    {
        static_cast<Flex::Material&>(Body)=Flex::Material{};
        Body.Bend=.56;
        Body.Damping=4.25;
        Body.Friction=.46;
    }

    // A taut span cannot accommodate an arbitrary pawn displacement.
    // Bound each correction by the slack ellipse and one link of travel.
    static double Allowance(const BodyType& Body,double Length)
    {
        const Point D=Body.Nodes[N]-Body.Nodes[0];
        if (!(Length>0. && Length<=1000.) || Length<=D.Size()+1.e-7) return 0.;
        return std::min(Length/N,.5*std::sqrt(std::max(0.,Length*Length-D.Dot(D))));
    }
    static bool Push(BodyType& Body,int I,double T,Point Normal,double Depth,double Limit,Point Drift={})
    {
        if (!(Depth>.0001 && Limit>0. && T>=0. && T<=1.) ||
            !Flex::ContactDetail::FiniteCm(Depth) || !Flex::ContactDetail::FiniteCm(Normal)) return false;
        const double A=I>0 ? 1.-T : 0.,B=I+1<N ? T : 0.;
        if (A*A+B*B<1.e-5) return false;
        const double Travel=std::min(Depth,Limit);
        const auto Slip=Drift-Normal*Drift.Dot(Normal);
        const auto Correction=Normal*Travel+Slip*std::min(.42,Body.Friction*Travel/std::max(1.e-8,Slip.Size()));
        const auto Offset=Correction*(1./std::max(.25,A*A+B*B));
        const bool Left=Body.ShiftNode(I,Offset*A);
        return Body.ShiftNode(I+1,Offset*B) || Left;
    }

    // The existing swept jacket test also accepts a moving capsule spine.
    // Break history on placement and teleport, never sweep across the map.
    bool Brush(BodyType& Body,const Poses& Old,Flex::WalkerShape Before,Flex::WalkerShape Now,
               double Length,double Gauge)
    {
        if (!Now.Valid() || !Now.Radius) Now={};
        if (Fresh || !Before.Valid() || !Before.Radius ||
            (Now.Base-Before.Base).Size()>180. || (Now.Top-Before.Top).Size()>180.) Before=Now;
        if (Body.Sleeping && Before==Now && !Fresh && Old==Body.Nodes && Now.Radius) return false;
        const double Limit=Allowance(Body,Length);
        const double R=std::max(Before.Radius,Now.Radius)+Gauge;
        const Bounds Crowd(Lower(Lower(Before.Base,Before.Top),Lower(Now.Base,Now.Top)),
                           Upper(Upper(Before.Base,Before.Top),Upper(Now.Base,Now.Top)),R);
        const auto DC=Now.Base-Before.Base,DD=Now.Top-Before.Top;
        bool Changed=false;
        if (Limit>0. && Now.Radius>0. && Gauge>0.) for (int I=0;I<N;++I)
        {
            const auto U=Body.Nodes[I],V=Body.Nodes[I+1];
            if (!Crowd.Near(Lower(Lower(Old[I],Old[I+1]),Lower(U,V)),
                            Upper(Upper(Old[I],Old[I+1]),Upper(U,V)))) continue;
            Touch Hit;
            if (!Hit.Find(Old[I],Old[I+1],Before.Base,Before.Top,U-Old[I],V-Old[I+1],DC,DD,R)) continue;
            const auto Drift=DC+(DD-DC)*Hit.Across-(U-Old[I])*(1.-Hit.Along)-(V-Old[I+1])*Hit.Along;
            Changed|=Push(Body,I,Hit.Along,Hit.Normal,Hit.Depth,Limit,Drift);
        }
        if (!Changed && OnPlayer) Body.WakeForContact();
        OnPlayer=Changed;
        return Changed;
    }

    template<class SceneType>
    bool Objects(BodyType& Body,const Poses& Old,SceneType& Scene,double Length,double Gauge)
    {
        const double Limit=Allowance(Body,Length);
        const double Margin=Body.Sleeping && OnScene ? .035 : 0.;
        bool Supported=false,Changed=false;
        if (Limit>0.) for (int I=0;I<N;++I)
        {
            double T=0.,Depth=0.;
            Point Normal{};
            if (!Scene.Project(Old[I],Old[I+1],Body.Nodes[I],Body.Nodes[I+1],
                               Gauge+Margin,T,Normal,Depth)) continue;
            Supported=true;
            Changed|=Push(Body,I,T,Normal,Depth-Margin-.0001,Limit);
        }
        if (!Supported) Release(Body);
        OnScene=Supported;
        return Changed;
    }
    void Release(BodyType& Body)
    {
        if (OnScene) Body.WakeForContact();
        OnScene=false;
    }

    template<class FloorType>
    static bool Ground(BodyType& Body,FloorType&& Floor,double Length,double Gauge)
    {
        const double Limit=Allowance(Body,Length);
        bool Moved=false;
        if (Limit>0.) for (int I=1;I<N;++I)
        {
            const Point P=Body.Nodes[I];
            double Z=0.;
            if (!Floor(P,Z) || !Flex::ContactDetail::FiniteCm(Z)) continue;
            const double Rise=Z+Gauge-P.Z;
            if (Rise>.0001 && Rise<=Length) Moved|=Body.ShiftNode(I,{0.,0.,std::min(Rise,Limit)});
        }
        return Moved;
    }

    void Finish(BodyType& Body,bool Moved,double Seconds)
    {
        if (Moved) Body.RefitAfterContact();
        Contact.Pressed=Moved;
        Contact.Settle(Body,Seconds);
        Fresh=false;
    }
};
}
