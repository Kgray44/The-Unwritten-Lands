#include "../../Source/UnwrittenLands/UI/WayfinderII/SectionQuote.h"
using WayfinderII::SectionQuote;

constexpr SectionQuote First{41,73,11,2.341014,3};
static_assert(First.Matches(First));
static_assert(!SectionQuote{}.Matches({}));
static_assert(!First.Matches({41,73,11,2.3410141,3})); // identical at display precision
static_assert(!First.Matches({42,73,11,2.341014,3}));
static_assert(!First.Matches({41,74,11,2.341014,3}));
static_assert(!First.Matches({41,73,12,2.341014,3}));
static_assert(!First.Matches({41,73,11,2.341014,2}));
static_assert(!SectionQuote{0,73,11,1.,0}.Valid());
static_assert(!SectionQuote{1,73,0,1.,0}.Valid());
static_assert(!SectionQuote{1,73,11,0.,0}.Valid());
static_assert(!SectionQuote{1,73,11,1.,-1}.Valid());
static_assert(!SectionQuote{1,73,11,std::numeric_limits<double>::infinity(),0}.Valid());
static_assert(!SectionQuote{1,73,11,std::numeric_limits<double>::quiet_NaN(),0}.Valid());
int main() {}
