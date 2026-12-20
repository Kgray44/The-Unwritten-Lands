#include "../../Source/UnwrittenLands/Landscape/SpruceFrame.h"
#include <cassert>
#include <limits>

namespace S=Living::SpruceFrame;
namespace F=S::F;
namespace I=S::I;
namespace M=S::M;
int main()
{
    constexpr F::Ticket k{204,2,3,4,5,6};
    F::Row r{};
    r.Tree={F::Id(k.Seed,-1,0),101,-.10,1.0,12.,1.03,90.};
    r.RootM=M::Plan::RootM*r.Tree.Scale;
    r.CrownM=M::Plan::CrownM*r.Tree.Scale;
    r.HeightM=M::Plan::HeightM*r.Tree.Scale;
    r.Solid=true;
    r.Mount=F::Seat::Canopy101;
    const S::View nearEye{0.,1.,13.58,720.},farEye{200.,1.,13.58,720.};
    const std::array pair{farEye,nearEye};
    std::array rows{r};
    std::array models{M::Resolve({r.Tree.Id,101,1.03,90.,0.,0.,0.,.36,.67,.42})};
    assert(models[0]);
    const auto key=models[0]->Key;
    I::Batch b{k,-1,0,rows,models};
    S::Snapshot first,second;
    assert(first.Capture(k,b,pair,S::Quality::Full));
    assert(first.Orders().size()==1 && first.Orders()[0].Lod==0);
    assert(second.Capture(k,b,std::span(pair).first(1),S::Quality::Full,&first));
    assert(second.Orders()[0].Lod==3 && *second.Read().Models[0]==*first.Read().Models[0]);
    const auto bad=[&](){S::Snapshot tmp;return !tmp.Capture(k,b,pair,S::Quality::Full);};
    ++b.Key.Water;assert(bad());--b.Key.Water;
    ++b.X;assert(bad());--b.X;
    models[0]->Key^=1;assert(bad());models[0]->Key^=1;
    rows[0].Mount=F::Seat::Escarpment;assert(bad());rows[0]=r;
    rows[0].Tree.X=0.;assert(bad());rows[0]=r;
    rows[0].Solid=false;assert(bad());rows[0]=r;
    models[0].reset();assert(bad());
    assert(first.Read().Matches(k,0,r.Tree.Id,key));
    const S::Basis basis(r,key,-1,0);
    const auto xyz=basis.Point(100.,0.,50.);
    assert(std::abs(xyz[0]-1590.)<1.e-7 && std::abs(xyz[1]-203.)<1.e-7 && xyz[2]==1251.5);
    assert(basis.Phase>=0. && basis.Phase<1.);
    auto invalid=pair;
    invalid[0].X=std::numeric_limits<double>::infinity();
    assert(!S::Detail(r,key,invalid,S::Quality::Full));
    for (unsigned i=0;i<3;++i)
    {
        const double threshold=std::array{490.,185.,84.}[i];
        const double focal=threshold*10./(r.HeightM*(.94+.12*double(key&1023u)/1023.));
        const std::array views{S::View{9.90,1.,13.58,focal}};
        assert(S::Detail(r,key,views,S::Quality::Full,i)==i);
        assert(S::Detail(r,key,views,S::Quality::Full,i+1)==i+1);
    }
}
