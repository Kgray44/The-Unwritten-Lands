#include "../../Source/UnwrittenLands/UI/WayfinderII/MeterContact.h"
using WayfinderII::MeterContact;
constexpr auto A=MeterContact{5,0},B=MeterContact{5,1},C=MeterContact{6,0};
static_assert(A.Accept(A,A,true,true));
static_assert(!A.Accept(A,A,false,true) && !A.Accept(A,A,true,false));
static_assert(!A.Accept(A,B,true,true) && !A.Accept(B,A,true,true));
static_assert(!A.Accept(C,A,true,true) && !A.Accept(A,C,true,true));
static_assert(!MeterContact{0,0}.Valid() && !MeterContact{5,-1}.Valid() && !MeterContact{5,2}.Valid());
int main() {return 0;}
