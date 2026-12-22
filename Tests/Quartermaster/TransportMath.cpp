#include "../../Source/UnwrittenLands/Quartermaster/TransportMath.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* What){if(!b){std::fprintf(stderr,"%s\n",What);std::exit(1);}}
int main()
{
    const CargoLoad forward[]={{10,40000,1000}}, aft[]={{10,40000,-1000}}, center[]={{10,40000,0}};
    const auto f=LongitudinalLoad(200000,forward), a=LongitudinalLoad(200000,aft), c=LongitudinalLoad(200000,center);
    Check(f.Valid && a.Valid && c.Valid && f.GrossGrams==240000,"one cargo mass included");
    Check(f.GramMillimeters==40000000 && a.GramMillimeters==-f.GramMillimeters && !c.GramMillimeters,"fore and aft mirror");
    const CargoLoad duplicate[]={{10,40000,1000},{10,40000,1000}};
    Check(!LongitudinalLoad(200000,duplicate).Valid,"duplicate load cannot be counted twice");
    const auto order=ProposeResupply(12000,5000,20000,50000,22000,30000);
    Check(order.Valid && order.Dispatch==22000 && order.Outstanding==11000,"17 m projected supply fixture");
    const auto next=ProposeResupply(12000,27000,20000,50000,22000,30000);
    Check(next.Valid && !next.Dispatch,"confirmed inbound stops repeated low-stock trigger");
    const auto full=ProposeResupply(12000,5000,20000,50000,22000,0);
    Check(full.Valid && !full.Dispatch && full.Outstanding==33000,"full receiver does not allocate stock");
    Check(!ProposeResupply(5,10,20,10,22,30).Valid,"reject inverted policy");
    std::puts("PASS Quartermaster TransportMath: signed load balance and bounded replenishment proposal");
}
