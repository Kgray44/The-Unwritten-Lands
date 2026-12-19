#include "../../Source/UnwrittenLands/UI/WayfinderII/FieldOffer.h"
using Offer=WayfinderII::FieldOffer;
using Action=Offer::Route;
constexpr Offer Empty{},Idle{10,true,false,true},Blocked{10,true,false,false},Place{10,true,true,false},Spent{10,false,true,false};
static_assert(Empty.Check(40,true,false,false,false)==Action::Submit);
static_assert(Empty.Check(40,false,true,false,true)==Action::Pass);
static_assert(Idle.Check(11,false,true,false,true)==Action::Submit);
static_assert(Idle.Check(12,false,true,false,true)==Action::Suppress);
static_assert(Idle.Check(9,false,true,false,true)==Action::Suppress);
static_assert(Idle.Check(11,false,true,false,false)==Action::Suppress);
static_assert(Idle.Check(11,false,false,true,true)==Action::Pass);
static_assert(Blocked.Check(10,false,true,false,true)==Action::Suppress);
static_assert(Place.Check(11,false,false,true,true)==Action::Submit);
static_assert(Place.Check(10,false,true,false,true)==Action::Suppress);
static_assert(Place.Check(11,true,false,false,true)==Action::Suppress);
static_assert(Spent.Check(10,false,false,true,true)==Action::Suppress);
static_assert(Offer::Wire(true,true,42,-2));
static_assert(!Offer::Wire(true,true,0,-2));
static_assert(!Offer::Wire(false,true,42,-2));
static_assert(!Offer::Wire(true,false,42,-2));
static_assert(!Offer::Wire(true,true,42,-1));
static_assert(!Offer::Wire(true,true,42,0));
static_assert(!Offer::Wire(true,true,42,1));
int main() {return 0;}
