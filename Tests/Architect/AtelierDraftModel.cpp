#include "../../Source/UnwrittenLands/Architect/AtelierDraftModel.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace Architect::AtelierDraft;
enum class Kind : int {Foundation,Wall,Window,Roof,Count};
enum class UnsignedKind : std::uint8_t {Wall,Count};

int main()
{
    GroundScope G;G.Grid=G.Hit=G.FreeStudio=true;
    for (int N=-3000;N<=3000;++N)
    {
        Point A{double(N)/7.,-double(N)/11.,123.45};
        const auto B=GroundAim(A,G);
        assert(B && (*B)[0]==std::floor((A[0]+5.)/10.)*10. && (*B)[1]==std::floor((A[1]+5.)/10.)*10.);
        assert(std::abs((*B)[0]-A[0])<=5.00001 && std::abs((*B)[1]-A[1])<=5.00001 && (*B)[2]==A[2]);
    }
    assert((GroundAim({-5.,5.,7.},G)==Point{0.,10.,7.}));
    for (auto Flag:{&GroundScope::Part,&GroundScope::Moving,&GroundScope::Ruler,&GroundScope::Plan,&GroundScope::Refitting,
        &GroundScope::Returning,&GroundScope::TableEdge,&GroundScope::Socket,&GroundScope::MillBed})
    {auto A=G;A.*Flag=true;assert(!GroundAim({0,0,0},A));}
    auto Ground=G;Ground.Hit=false;assert(!GroundAim({0,0,0},Ground));
    Ground=G;Ground.FreeStudio=false;assert(!GroundAim({0,0,0},Ground));
    assert(!GroundAim({0,std::numeric_limits<double>::infinity(),0},G));
    for (int X=-40;X<=40;++X) for (int Y=-40;Y<=40;++Y)
    {
        Point P{double(X),double(Y),double(-X-Y)};
        const auto B=Snap(P,true);assert(B);
        for (std::size_t I=0;I<3;++I)assert(std::abs((*B)[I]-P[I])<=5.);
    }
    RepeatScope R;R.Enabled=R.Accepted=R.Atelier=R.FreeStudio=R.Live=true;
    assert(RequestFreshPreview(R));
    for (auto Flag:{&RepeatScope::CameraBusy,&RepeatScope::Moving,&RepeatScope::Plan,&RepeatScope::PriorPanel,
        &RepeatScope::Finish,&RepeatScope::Ruler,&RepeatScope::Joined,&RepeatScope::TopAxis,&RepeatScope::PuttingBack,
        &RepeatScope::Kit,&RepeatScope::Floating})
    {auto A=R;A.*Flag=true;assert(!RequestFreshPreview(A));}
    for (auto Flag:{&RepeatScope::Enabled,&RepeatScope::Accepted,&RepeatScope::Atelier,&RepeatScope::FreeStudio,&RepeatScope::Live})
    {auto A=R;A.*Flag=false;assert(!RequestFreshPreview(A));}
    Draft<Kind> D;DraftScope S{true,true,true,true,false,10,11};
    assert(D.DepthMetres()==3 && D.GridOn() && D.Rotation()==0);
    assert(D.Rotate(-1) && D.Rotation()==23 && D.Rotate(1) && D.Rotation()==0);
    for (int I=0;I<24;++I)assert(D.Rotate(1));
    assert(D.Rotation()==0);
    for (int I=0;I<6;++I)D.NextDepth();
    assert(D.DepthMetres()==3);
    const auto M=D.Aim({-5.,5.,17.},{1.,0.,0.},Kind::Wall);
    assert((M && M->At==Point{300.,10.,20.}));
    assert(!D.Aim({0,0,0},{2,0,0},Kind::Wall));
    assert(!D.Aim({0,0,0},{1,0,0},static_cast<Kind>(-1)));
    auto Stale=S;Stale.Frame=12;assert(!D.Accept(Stale,*M,*M));
    Stale=S;Stale.Frame=9;assert(!D.Accept(Stale,*M,*M));
    Stale=S;Stale.SameSite=false;assert(!D.Accept(Stale,*M,*M));
    Stale=S;Stale.CameraBusy=true;assert(!D.Accept(Stale,*M,*M));
    Draft<UnsignedKind> Unsigned;
    assert(Unsigned.Aim({0,0,0},{1,0,0},UnsignedKind::Wall));
    assert(!Unsigned.Aim({0,0,0},{1,0,0},UnsignedKind::Count));
    auto Shift=*M;Shift.At[0]+=.11;assert(!D.Accept(S,*M,Shift));
    assert(!D.Accept(S,*M,*M)); // failed input consumes this painted frame
    for (std::size_t I=0;I<D.Limit;++I)
    {
        ++S.Painted;++S.Frame;auto P=*M;P.At[1]+=double(I)*10.;assert(D.Accept(S,P,P));
        assert(!D.Accept(S,P,P));
    }
    assert(D.Read().size()==24 && !D.Accept(S,*M,*M));
    for (int I=0;I<24;++I)assert(D.Undo());
    assert(D.Read().empty() && D.RedoCount()==24 && !D.Undo());
    for (int I=0;I<24;++I)assert(D.Again());
    assert(D.Read().size()==24 && !D.Again());
    for (std::size_t I=0;I<D.Read().size();++I)assert(D.Read()[I].At[1]==M->At[1]+double(I)*10.);
    ++S.Painted;++S.Frame;assert(D.Undo() && D.Accept(S,*M,*M) && !D.Again());
    assert(!D.Clear() && D.Armed());D.ToggleGrid();assert(!D.Armed() && !D.GridOn());
    assert(!D.Clear() && D.Clear() && D.Read().empty() && !D.RedoCount());
    const auto Free=D.Aim({1,2,3},{0,0,1},Kind::Roof);
    assert((Free && Free->At==Point{1,2,303}));
    std::puts("PASS 6001 ground XY, 6561 floating XYZ, 24 rotations and marks, signed tie, undo/redo, stale frames, repeat fresh preview only");
}
