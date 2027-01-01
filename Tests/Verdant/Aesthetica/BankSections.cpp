// Standalone source controls, no engine or licensed content.
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/BankSections.h"
#include <cassert>
#include <limits>
#include <set>
#include <tuple>

int main() {
    namespace A = Verdant::Aesthetica::BankSections;
    const A::Profile wide{.25, 12., .6, .8, .1, .1};
    const auto back = A::ReturnRow(wide, 3.1, 2.7, false);
    assert(back > 5.35 && back <= 9.55);
    auto narrow = wide;
    narrow.width = .625;
    narrow.shallow = 6.;
    assert(A::ReturnRow(narrow, 3.1, 2.7, false) < 0);
    auto cove = wide;
    cove.cove = .65;
    assert(A::ReturnRow(cove, 3.1, 2.7, false) < 0);
    assert(A::ReturnRow(wide, 1.7, 1.2, true) > 2.9);
    assert(A::GapCost(.16, false) < A::GapCost(1.65, false));
    assert(A::GapCost(.095, true) < A::GapCost(.55, true));
    assert(A::GapCost(-1., false) > A::GapCost(.3, false));
    auto malformed = wide;
    malformed.width = std::numeric_limits<double>::quiet_NaN();
    assert(!A::Valid(malformed) && A::FrontCost(malformed) > A::FrontCost(wide));

    for (unsigned n = 1; n <= 16; ++n) {
        std::set<std::tuple<unsigned,unsigned,unsigned>> seen;
        for (unsigned i = 0; i < n * 7 * 12; ++i) {
            const auto t = A::ToeTrial(i, n, 7, 5);
            assert(t.station < n && t.model < 7 && t.pose < 12);
            assert(seen.emplace(t.station, t.model, t.pose).second);
        }
    }

    A::Habitat h{.6, .1, .5, .8, .9, true, false, false, false};
    const auto a = A::Retention(h);
    assert(a.herbs > 0 && a.roots > 0 && a.petals > 0);
    h.height = .12;
    assert(A::Retention(h).roots == 0 && A::Retention(h).petals > 0);
    h.bloom = 0.;
    assert(A::Retention(h).petals == 0);
    for (int test = 0; test < 4; ++test) {
        const auto q = A::Retention({.6,.1,.5,.8,.9,test!=0,test==1,test==2,test==3});
        assert(q.herbs == 0 && q.roots == 0 && q.petals == 0);
    }
    assert(A::DriftRadius(0., 0., 0.) < A::DriftRadius(1., 0., 0.));
    assert(A::DriftRadius(0., 1., 0.) > 1.);
}
