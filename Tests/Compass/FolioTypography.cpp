#include "../../Source/UnwrittenLands/Compass/FolioTypography.h"
#include <cassert>
#include <limits>
#include <iostream>
using namespace Compass::Folio;
int main()
{
    assert(ScaledPoints(14,1.)==14);
    assert(ScaledPoints(14,1.6)==22);
    assert(ScaledPoints(32,1.6)==51);
    assert(ScaledPoints(14,0.)==14);
    assert(ScaledPoints(14,std::numeric_limits<double>::quiet_NaN())==14);
    assert(ReadingRole(12,true)==ReadingFace::Utility);
    assert(ReadingRole(14,true)==ReadingFace::Book);
    assert(ReadingRole(32,false)==ReadingFace::Utility);
    for(auto f:{ReadingFace::Utility,ReadingFace::Book,ReadingFace::Script}){
        assert(AdmittedFace(f,true,true,true)==ReadingFace::Utility);
        assert(AdmittedFace(f,false,false,false)==ReadingFace::Utility);
    }
    assert(AdmittedFace(ReadingFace::Book,false,true,false)==ReadingFace::Book);
    assert(AdmittedFace(ReadingFace::Script,false,false,true)==ReadingFace::Script);
    for(double p:{0.,.25,1.,2.,5.,12.,24.}){
        const auto g=BindingGutter(p);
        assert(g.Art>=1.&&g.Art<=5.&&g.EachSide>=0.&&std::abs(g.Width()-(1.+2.*p))<1.e-9);
    }
    std::cout<<"folio manuscript face selection, scale, fallback and exact gutter span PASS\n";
}
