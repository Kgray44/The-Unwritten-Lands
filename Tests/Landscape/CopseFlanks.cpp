#include "../../Source/UnwrittenLands/Landscape/CopseEdge.h"
#include <cassert>
#include <cmath>

namespace C=Verdant::CopseEdge;
int main()
{
    // Signed V15 opening (32,0) and shaded flank (48,-8). Duff below
    // is a test variable. The original survey did not capture it.
    static_assert(C::First+C::Trials==64);
    assert(!C::Margin(.615113,.289084,0.));
    assert(C::Sheltered(.544032579,.16,.904197,0.));
    assert(!C::Sheltered(.544032579,.04,.904197,0.));
    assert(!C::Sheltered(0.,.16,.986725,0.));
    assert(C::Shoulder(48.,8.)==C::Shoulder(48.,-8.));
    assert(C::Shoulder(48.,21.)==0. && C::Shoulder(90.,0.)==0.);
    double ground[18]{};
    for (int i=0;i<18;++i)
    {
        // Straight downhill and uphill traversals, fixed 1.58 m eye.
        for (int d:{-1,1})
        {
            for (int j=0;j<18;++j) ground[j]=j*d*.1;
            const double x=4.*i;
            C::Sight a;
            a.Record(x+8.,-6.,ground[i],2.,.46,ground);
            assert((a.Negative[0]&(1u<<i)) && !(a.Negative[1]&(1u<<i)));
            a.Record(x-8.,6.,ground[i],2.,.46,ground);
            assert((a.Positive[1]&(1u<<i)) && !(a.Positive[0]&(1u<<i)));
            C::Sight miss;
            miss.Record(x+8.,-9.,ground[i],2.,.46,ground);
            miss.Record(x+8.,-6.,ground[i]+1.2,2.,.46,ground);
            miss.Record(x+8.,-6.,ground[i]-.5,2.,.46,ground);
            assert(!(miss.Negative[0]&(1u<<i)));
        }
    }
    for (unsigned i=0;i<C::Trials;++i)
    {
        C::Point first{10.,8.};
        const auto q=C::Bend(first,.4,i,.625,double(i)/C::Trials,&first);
        const auto d=std::hypot(q.X-first.X,q.Y-first.Y);
        assert(d>1.399 && d<4.351);
    }
}
