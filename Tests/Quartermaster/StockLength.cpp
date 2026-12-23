#include "../../Source/UnwrittenLands/Quartermaster/StockLength.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* What) { if(!b) { std::fprintf(stderr,"%s\n",What); std::exit(1); } }
int main()
{
    const Segment blocked[]{ {3000,5000}, {6500,7000} };
    const StockPiece pieces[]{ {4,10000,blocked,false,true}, {2,6000,{},false,true}, {1,6000,{},true,true} };
    Check(SelectContinuous(pieces,6500).Status==Selection::Unavailable,"short remnants do not add up");
    const auto match=SelectContinuous(pieces,2800);
    Check(match.Status==Selection::Found && match.Piece==4 && match.Hold==Segment{0,2800},"best fit; earliest equal gap");
    const StockPiece inaccessible[]{ {5,9000,{},false,false} };
    Check(SelectContinuous(inaccessible,1000).Status==Selection::Unavailable,"remote or unauthorized stock ignored");
    const Segment overlapping[]{ {100,300}, {200,400} };
    const StockPiece corrupt[]{ {1,500,overlapping,false,true} };
    Check(SelectContinuous(corrupt,10).Status==Selection::Invalid,"overlap rejected");
    const StockPiece duplicate[]{ {1,500,{},false,true}, {1,500,{},false,true} };
    Check(SelectContinuous(duplicate,10).Status==Selection::Invalid,"duplicate stock rejected");
    const std::int64_t cuts[]{1000,800};
    const auto c=PlanLinearCut(3000,cuts,3);
    Check(c.Valid && c.Finished==1800 && c.KerfLoss==6 && c.Offcut==1194,"3000 mm balance");
    Check(!PlanLinearCut(1800,cuts,3).Valid,"kerf cannot be ignored");
    const std::int64_t exact[]{3000};
    Check(PlanLinearCut(3000,exact,3).Offcut==0 && PlanLinearCut(3000,exact,3).KerfLoss==0,"whole stock requires no cut");
    std::puts("PASS Quartermaster StockLength: continuous stock, access, claims, kerf conservation");
}
