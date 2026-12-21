#include "CableGround.h"
#include "CableCut.h"
#include <cstdio>
#include <cstdlib>

namespace C=Ingenuity::Forge::Cable;
namespace GL=C::GroundLay;
namespace Cut=C::Cutter;
using Pt=Ingenuity::Flex::Point;
using Chain=Ingenuity::Flex::Span<C::Path::Links>;
#define GROUND(X) do { if (!(X)) {std::fprintf(stderr,"Ground %d: %s\n",__LINE__,#X);std::exit(1);} } while(false)

struct Floor
{
    // Symmetric low ridge, with its summit optionally between stations.
    double Peak=0.,Centre=60.;
    bool Foreign=false,Blocked=false,Lost=false;
    double Z(double X) const
    {
        return Peak*std::max(0.,1.-std::abs(X-Centre)/45.);
    }
    C::Surface Mark(unsigned Id,double X,double Y,bool Clip=false) const
    {
        return {{Id,1,{X,Y,Z(X)}},{0.,0.,1.},Clip};
    }
    bool Current(const C::Surface& S) const {return S.Mount.Id && S.Mount.Revision==1 && !Lost;}
    bool Edge(Pt A,Pt B,double R,double& U) const
    {
        if (Blocked) {U=-1.;return false;}
        U=std::abs(B.X-A.X)>1.e-9 ? std::clamp((Centre-A.X)/(B.X-A.X),0.,1.) : .5;
        auto Free=[&](Pt P) {return P.Z>=Z(P.X)+R-.04;};
        return Free(A) && Free(B) && Free(A+(B-A)*U);
    }
    bool Clear(Pt A,Pt B,double R) const {double U=.5;return Edge(A,B,R,U);}
    bool BedSpan(C::Path& L,int I,GL::Pay How) const
    {
        auto Read=[&](Pt At,double& Height,Pt& N)
        {
            N={0.,0.,1.}; Height=Z(At.X)+L.RadiusCm()+.012;
            return !Foreign;
        };
        return GL::Fit(L,I,How,Read,[&](Pt A,Pt B,double& U){return Edge(A,B,L.RadiusCm(),U);});
    }
    bool Drape(C::Path& L,int I,double Stock) const {return GL::Append(L,I,Stock,true,*this);}
    bool Reshape(C::Path& L,int I,bool Held) const
    {
        return GL::Adjust(L,I,Original,Held,*this);
    }
    double Original=0.;
};

static void Turns(C::Path::Material Jacket)
{
    Floor F;
    C::Draft D(Jacket,600.);
    GROUND(D.Begin(7,F.Mark(1,0.,0.),F));
    GROUND(D.Place(7,F.Mark(2,120.,0.),0.,F));
    GROUND(D.Read().LengthCm[0]>120.);
    GROUND(D.Place(7,F.Mark(3,120.,120.),0.,F));
    const auto L=D.Read();
    GROUND(L.Valid() && L.Beds[0] && L.Beds[1] && Cut::Clips(L)==0);
    std::array<Chain,2> Body{};
    for (int I=0;I<2;++I)
    {
        GROUND(L.Seed(I,Body[I]) && Body[I].Sleeping);
        GROUND(Body[I].Nodes==L.Beds[I]->Nodes);
        GROUND(std::abs(Body[I].ArcCm()-L.LengthCm[I])<1.e-6);
    }
    auto Awake=Body[0];
    const auto& Survey=L.Beds[0]->Nodes;
    Ingenuity::Flex::ContactSet Foot;
    GROUND(!Foot.TouchesLink(Survey[10],Survey[11]));
    GROUND(Foot.AddSphere(Survey[10],.5) && Foot.TouchesLink(Survey[10],Survey[11]));
    auto Wrong=Survey;
    Wrong[0].Z+=.5;
    Awake.WakeForContact();
    Awake.Bend=0.;
    GROUND(!Awake.AdvanceResting(1./120.,Wrong,{}));
    Awake.AdvanceResting(1./120.,Survey,{});
    for (int J=0;J<=12;++J) GROUND((Awake.Nodes[J]-Survey[J]).Size()<1.e-7);
    Awake.Kick({0.,0.,5.});
    GROUND(Awake.AdvanceResting(1./120.,Survey,{}) && Awake.Nodes[6].Z>Survey[6].Z);
    GROUND(std::abs(Awake.ArcCm()-L.LengthCm[0])<.001);
    // A common corner after one short click and a longer pull.
    C::Draft Mixed(Jacket,500.);
    GROUND(Mixed.Begin(19,F.Mark(1,0.,0.),F));
    GROUND(Mixed.Place(19,F.Mark(2,35.,0.),0.,F));
    GROUND(Mixed.Place(19,F.Mark(3,35.,220.),0.,F));
    const auto& Unequal=Mixed.Read();
    GROUND(Unequal.Beds[0] && Unequal.Beds[1] && Unequal.Check(F));
    const auto A0=Unequal.Pins[1].At-Unequal.Beds[0]->Nodes[11];
    const auto B0=Unequal.Beds[1]->Nodes[1]-Unequal.Pins[1].At;
    GROUND(A0.Dot(B0)>.999*A0.Size()*B0.Size());
    const auto In=Body[0].Nodes[12]-Body[0].Nodes[11],Out=Body[1].Nodes[1]-Body[1].Nodes[0];
    const double Along=In.Dot(Out)/(In.Size()*Out.Size());
    GROUND(Along>.98 && L.TotalCm()>240. && L.TotalCm()<270.);
    // Pull outward on a visible material station. The other leg must
    // stay byte-identical in a preview, release, tighten and a later turn.
    C::Drag Hand;
    F.Original=L.LengthCm[1];
    auto Move=[&](double Offset)
    {
        const auto At=Body[1].Nodes[6];
        const auto Shift=At+Pt{(At.X<120. ? -1. : 1.)*Offset,0.,0.};
        GROUND(Hand.PressWorld(D.Read(),Body,At,.2));
        GROUND(Hand.Update(D,.35,Shift,nullptr,F) && Hand.Preview());
        GROUND(Hand.Preview()->Beds[0]==L.Beds[0] && D.Read().LengthCm[1]==F.Original);
        GROUND(Hand.Release(D,.4,Shift,nullptr,F));
        GROUND(D.Read().LengthCm[0]==L.LengthCm[0] && D.Read().Beds[0]==L.Beds[0]);
        GROUND(D.Read().Seed(1,Body[1]));
    };
    Move(4.);
    GROUND(D.Read().LengthCm[1]>F.Original+3.9);
    F.Original=D.Read().LengthCm[1];
    Move(-2.);
    GROUND(D.Read().LengthCm[1]<F.Original-1.9);
    const auto Paid=D.Read();
    GROUND(Paid.Beds[1]->Adjusted && D.Place(7,F.Mark(4,230.,120.),0.,F));
    GROUND(D.Read().Beds[1]==Paid.Beds[1] && D.Read().LengthCm[1]==Paid.LengthCm[1]);
    const auto Final=D.Read();
    F.Lost=true;
    GROUND(!D.Place(7,F.Mark(5,260.,120.),0.,F) && D.Read()==Final);
    F.Lost=false;
    // Cut one of the fast-changing links. A count-based fraction would
    // quote the wrong metres here. Both children keep the receipt.
    constexpr int J=10;
    const auto& N=Body[0].Nodes;
    const C::Grip Grip{0,J,.5,(N[J]+N[J+1])*.5};
    Cut::Interval M;
    GROUND(Cut::Locate(Final,Grip,M) && M.PivotIndex<0);
    double Through=.5*(N[J+1]-N[J]).Size();
    for (int I=1;I<=J;++I) Through+=(N[I]-N[I-1]).Size();
    GROUND(std::abs(M.PaidCm-Through)<1.e-7 && std::abs(Through-Final.LengthCm[0]*10.5/12.)>.1);
    C::Path A,B;
    auto Settle=[&](int Side,Pt Here,const C::Pivot& Fix,double,C::Pivot& Tip)
    {
        const auto D0=Fix.At-Here;
        const auto Drop=Here+D0*(2./D0.Size());
        return C::Seat(F.Mark(10+Side,Drop.X,Drop.Y),Final.RadiusCm(),Tip);
    };
    GROUND(Cut::Divide(Final,Grip,21,22,Settle,A,B));
    GROUND(F.BedSpan(A,0,GL::Pay::Severed) && F.BedSpan(B,0,GL::Pay::Severed));
    GROUND(A.Check(F) && B.Check(F) && B.Beds[1]==Paid.Beds[1]);
    GROUND(std::abs(A.TotalCm()+B.TotalCm()-Final.TotalCm())<1.e-7);
    std::printf("r=%.3f turn=%.8f arc=%.6f cut=%.6f retained=%.6f\n",
        L.RadiusCm(),Along,L.TotalCm(),A.TotalCm(),B.TotalCm());
}

static void Crest(C::Path::Material Stock)
{
    Floor F;
    F.Peak=3.; F.Centre=55.;
    C::Draft D(Stock,400.);
    GROUND(D.Begin(1,F.Mark(1,0.,0.),F));
    const auto Start=D.Read();
    F.Foreign=true;
    GROUND(!D.Place(1,F.Mark(2,120.,0.),0.,F) && D.Read()==Start);
    F.Foreign=false; F.Blocked=true;
    GROUND(!D.Place(1,F.Mark(2,120.,0.),0.,F) && D.Read()==Start);
    F.Blocked=false;
    GROUND(D.Place(1,F.Mark(2,120.,0.),0.,F));
    const auto L=D.Read();
    GROUND(!F.Clear(L.Pins[0].At,L.Pins[1].At,L.RadiusCm()) && L.Check(F) && L.TotalCm()>120.);
    GROUND(std::abs(L.TotalCm()+D.RemainingCm()-400.)<1.e-8);
    auto TooShort=L;
    TooShort.LengthCm[0]=120.;
    GROUND(!TooShort.Valid() && !F.BedSpan(TooShort,0,GL::Pay::Severed));
    C::Draft Empty(Stock,120.);
    GROUND(Empty.Begin(4,F.Mark(7,0.,0.),F) && !Empty.Place(4,F.Mark(8,120.,0.),0.,F));
    GROUND(Empty.RemainingCm()==120.);
    Floor Flat;
    C::Draft Clip(Stock,300.);
    GROUND(Clip.Begin(3,Flat.Mark(5,0.,0.,true),Flat));
    GROUND(Clip.Place(3,Flat.Mark(6,120.,0.,true),0.,Flat));
    GROUND(!Clip.Read().Beds[0] && Cut::Clips(Clip.Read())==2);
}

int main()
{
    C::Recipe Six;
    Six.Count=6;
    for (int J=0;J<6;++J) Six.Cores[J]={static_cast<C::Colour>(J),Ingenuity::Forge::Copper::Grade::Heavy};
    for (const C::Path::Material& Material:std::array<C::Path::Material,3>{
        Ingenuity::Forge::Copper::Grade::Standard,C::Recipe{},Six})
    {
        Turns(Material);
        Crest(Material);
    }
}
