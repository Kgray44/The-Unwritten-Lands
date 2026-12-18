#pragma once
#include <algorithm>
#include <cmath>

namespace Coast
{
// Presentation only. Resample the accepted wet trajectory in centimetres.
// Each parcel carries its own history through array compaction. No scene
// queries, timer, allocation or random-stream use in the ribbon.
template<class Point>
struct FoamRibbon
{
    struct Knot
    {
        Point Position;
        float Age;
    };
    // Longest rendered tail is 6.615 sizes. Nine complete intervals
    // cover 7.56 sizes even when a knot lands exactly on the tip.
    static constexpr int Limit=10;
    Knot Knots[Limit]{};
    int Count=0, Head=0;
    double Pending=0.;

    void Push(const Point& P,float Age)
    {
        Head=(Head+1)%Limit;
        Knots[Head]={P,Age};
        Count=std::min(Count+1,Limit);
    }

    // Every accepted transport step, including subdivisions of long frames.
    void Carry(const Point& Start,const Point& End,double Age,double Dt,double Size)
    {
        if (Dt<=0. || Size<=0.) return;
        if (!Count) Push(Start,float(Age-Dt));
        const Point Delta=End-Start;
        const double Length=Delta.Size2D();
        if (Length<1.e-7) return;
        const double Step=.84*Size;
        if (Length>std::max(50.,Step*Limit))
        {
            // A discontinuity should not draw a stripe across a dry bank.
            Count=0;
            Pending=0.;
            Push(End,float(Age));
            return;
        }
        const double Span=Length+Pending;
        const int Crossed=static_cast<int>(Span/Step);
        // A fast current can replace the entire trail in one accepted
        // substep. Keep its newest knots without looping over old ones.
        for (int I=std::max(1,Crossed-Limit+1);I<=Crossed;++I)
        {
            const double T=std::clamp((I*Step-Pending)/Length,0.,1.);
            Push(Start+Delta*T,float(Age-Dt*(1.-T)));
        }
        Pending=std::clamp(Span-Step*Crossed,0.,Step);
    }

    // Walk back along the actual path, blending the tangent through turns.
    // Return zero for missing history and for stagnant, stale surface samples.
    double Locate(const Point& Tip,double Age,double Back,Point& At,Point& Tangent) const
    {
        Point P=Tip;
        Point Ahead=Tip;
        double Time=Age;
        for (int I=0;I<Count;++I)
        {
            const auto& K=Knots[(Head+Limit-I)%Limit];
            const Point Edge=P-K.Position;
            const double Length=Edge.Size2D();
            if (Length>1.e-6 && Back<=Length)
            {
                const double T=Back/Length;
                const double Lag=Age-(Time+(K.Age-Time)*T);
                if (Lag>=.48) return 0.;
                At=P-Edge*T;
                Tangent=Edge*(1./Length);
                const double Fraction=T*.5;
                const Point Next=Ahead-P;
                const double NextLength=Next.Size2D();
                if (NextLength>1.e-6)
                    Tangent=Tangent*(.5+Fraction)+Next*((.5-Fraction)/NextLength);
                if (I+1<Count)
                {
                    const Point Prev=K.Position-Knots[(Head+Limit-I-1)%Limit].Position;
                    const double Run=Prev.Size2D();
                    if (Run>1.e-6) Tangent=Tangent+(Prev*(1./Run)-Edge*(1./Length))*Fraction;
                }
                const double Tail=I+1==Count ? std::min(1.,(Length-Back)/.6) : 1.;
                return Tail*std::clamp((.48-Lag)/.22,0.,1.);
            }
            Back-=Length;
            Ahead=P;
            P=K.Position;
            Time=K.Age;
        }
        return 0.;
    }
};
}
