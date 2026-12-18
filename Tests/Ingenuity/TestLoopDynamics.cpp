#include "LoopDynamics.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace Ingenuity::Forge;
using Point=FlexibleDetail::Point;
constexpr double FixtureDt=1./60.;
void Require(bool OK,int Line)
{
    if (OK) return;
    std::fprintf(stderr,"Loop check failed at line %d\n",Line);
    std::exit(1);
}
#define CHECK(X) Require((X),__LINE__)
bool Near(double A,double B,double E=1.e-7) {return std::abs(A-B)<=E;}
double Gap(Point A,Point B) {return std::hypot(A.Y-B.Y,A.Z-B.Z);}
Sheave Cog(double Y,double Z,int Teeth=20,double Pitch=4.)
{
    return {Y,Z,SprocketRadius(Teeth,Pitch),0.,Teeth,Pitch};
}

void Contacts(const Track& T,const LoopDynamics& Model)
{
    double Extra=0.;
    for (int I=0;I<T.Count;++I)
    {
        const auto& Leg=T.Leg(I);
        Extra+=Model.ExtraCm(I);
        CHECK(Model.ExtraCm(I)>=0.);
        CHECK(Near(Gap(Model.SpanAt(T,I,0).Pos,Leg.Start),0.));
        CHECK(Near(Gap(Model.SpanAt(T,I,LoopDynamics::Segments).Pos,Leg.End),0.));
        const double Start=Model.ContactCm(I);
        const auto A=Model.At(T,Start).Pos;
        CHECK(Near(Gap(A,Leg.Centre),Leg.Radius));
        CHECK(Near(Gap(A,Model.At(T,Start-Model.CircuitCm()).Pos),0.));
        if (T.Links) CHECK(Near(Gap(A,Model.At(T,Start+T.PitchCm).Pos),T.PitchCm));
        const auto B=Model.At(T,Start+T.Wrap[I]*Leg.Rolling).Pos;
        CHECK(Near(Gap(B,Leg.Start),0.));
    }
    if (T.Links || T.SlackCm>0.) CHECK(Near(Extra,T.SlackCm));
}

void Chain()
{
    const std::array Wheels{Cog(0.,0.),Cog(67.2,0.)};
    const auto T=Route(Wheels,true);
    LoopDynamics Model;
    CHECK(T.Engaged && Near(T.SlackCm,1.6) && Model.Fit(T));
    Contacts(T,Model);
    CHECK(Near(Model.CircuitCm(),T.Rest));
    CHECK(Near(Model.ExtraCm(0),.8));
    CHECK(Near(Model.SpanArcCm(0),68.,1.e-5));
    const auto Middle=Model.SpanAt(T,0,LoopDynamics::Segments/2).Pos;
    CHECK(Middle.Z<T.Leg(0).Start.Z-1.);
    const double Start=Model.PhaseCm();
    Model.Advance(T,0.,FixtureDt);
    for (int I=1;I<=480;++I)
    {
        const double Angle=I*FlexibleDetail::Tau/20.;
        const double Spin=std::remainder(Angle,FlexibleDetail::Tau);
        CHECK(Model.Advance(T,Spin,FixtureDt,I<=240 ? 85. : -85.));
        CHECK(Near(std::remainder(Model.PhaseCm()-Start-I*T.PitchCm,T.Rest),0.));
        if (I==240) CHECK(Model.ExtraCm(0)>Model.ExtraCm(1)*2.);
        if (I==480) CHECK(Model.ExtraCm(1)>Model.ExtraCm(0)*2.);
        Contacts(T,Model);
    }
    const double Parked=Model.PhaseCm();
    for (int I=0;I<600 && Model.Awake();++I) Model.Advance(T,0.,FixtureDt);
    CHECK(!Model.Awake() && !Model.Advance(T,0.,FixtureDt));
    CHECK(Near(Model.ExtraCm(0),.8) && Near(Model.PhaseCm(),Parked));
    CHECK(Near(Model.SpanArcCm(0),68.,.005));
    CHECK(!Model.Advance(T,0.,-FixtureDt));
    CHECK(!Model.Advance(T,std::numeric_limits<double>::infinity(),FixtureDt));
    CHECK(Near(Model.PhaseCm(),Parked));
    const auto Loose=Route(Wheels,true,T.Rest+8.);
    CHECK(Loose.Valid && !Loose.Engaged && Model.Fit(Loose));
    const double Master=Model.PhaseCm();
    for (int I=0;I<20;++I) Model.Advance(Loose,I*.2,FixtureDt,95.);
    CHECK(Model.PhaseCm()==Master);
    Contacts(Loose,Model);
    CHECK(!Model.Fit(Track{}) && !Model.Advance(T,0.,FixtureDt));
}

void Mill()
{
    LoopDynamics Model;
    const std::array Wheels{Cog(-65.,105.,12,4.5),Cog(-65.,37.,12,4.5)};
    const auto T=Route(Wheels,true);
    CHECK(T.Engaged && T.Links==43 && Near(T.SlackCm,3.5) && Model.Fit(T));
    Contacts(T,Model);
    auto Fast=Model;
    for (int I=0;I<180;++I)
    {
        Model.Advance(T,-I*.07,FixtureDt,-32.);
        Fast.Advance(T,-I*.07,FixtureDt,-32.);
        Fast.Advance(T,-I*.07,0.,-32.);
        CHECK(Near(Model.PhaseCm(),Fast.PhaseCm()));
        CHECK(Gap(Model.SpanAt(T,1,5).Pos,Fast.SpanAt(T,1,5).Pos)<1.e-7);
        for (int R=0;R<2;++R)
        {
            const auto& L=T.Leg(R);
            for (int K=0;K<=LoopDynamics::Segments;++K)
            {
                const Point D=Model.SpanAt(T,R,K).Pos-L.Start;
                CHECK(FlexibleDetail::Dot(L.Normal,D)>=-1.e-6);
            }
        }
        Contacts(T,Model);
    }
    CHECK(Model.ExtraCm(1)>Model.ExtraCm(0));
    const std::array Belt{Sheave{0.,0.,5.},Sheave{60.,0.,10.}};
    const auto B=Route(Belt,false);
    CHECK(B.Engaged && Model.Fit(B));
    CHECK(Near(Model.CircuitCm(),B.Required) && Model.ExtraCm(0)>0.);
    for (int I=0;I<120;++I) Model.Advance(B,I*.03,FixtureDt,220.);
    CHECK(Model.ExtraCm(0)>Model.ExtraCm(1));
    CHECK(Model.ExtraCm(0)<.01 && Near(Model.PhaseCm(),119.*.03*5.));
    Contacts(B,Model);
    const auto Slack=Route(Belt,false,B.Required+2.);
    CHECK(Slack.Valid && !Slack.Engaged && Model.Fit(Slack));
    Model.Advance(Slack,2.,FixtureDt,200.);
    CHECK(Model.PhaseCm()==0. && Near(Model.CircuitCm(),Slack.Rest));
    Contacts(Slack,Model);
    const auto Short=Route(Belt,false,B.Required-20.);
    CHECK(Short.Valid && !Short.Engaged && Model.Fit(Short));
    CHECK(!Model.Awake() && !Model.Advance(Short,2.,FixtureDt,100.));
    CHECK(Gap(Model.At(Short,Short.Rest).Pos,Model.At(Short,0.).Pos)>10.);
}

void Idler()
{
    const std::array Wheels{Cog(0.,0.),Cog(0.,65.),Cog(75.,0.)};
    const auto T=Route(Wheels,true);
    LoopDynamics Model;
    CHECK(T.Engaged && T.Direction==-1 && Model.Fit(T));
    const double Initial=Model.PhaseCm();
    Model.Advance(T,.4,FixtureDt,15.);
    CHECK(Near(Model.PhaseCm()-Initial,-.4*T.Leg(0).Rolling));
    Contacts(T,Model);
    const std::array Exact{Cog(0.,0.),Cog(80.,0.)};
    const auto Taut=Route(Exact,true);
    CHECK(Taut.Engaged && Near(Taut.SlackCm,0.) && Model.Fit(Taut));
    Model.Advance(Taut,.15,FixtureDt,120.);
    CHECK(Near(Model.SpanArcCm(0),80.) && Near(Model.SpanArcCm(1),80.));
}
}

int main()
{
    Chain();
    Mill();
    Idler();
    std::puts("Loop contacts, pitch, pull reversal, slack, sleep and mill paths passed");
}
