#include "../../Source/UnwrittenLands/Architect/Panel.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <cmath>
namespace P=Architect::Panel;
enum class Kind {Wall,Door,Window};
struct Band {double Y0,Y1,Z0,Z1;};
int main()
{
    const auto Header=P::TopHeader;
    assert(Header.CentreZ-Header.Height*.5==246. && Header.CentreZ+Header.Height*.5==260.);
    assert(Header.Width==322. && Header.Depth==18. && Header.CentreZ-Header.Height*.5>HomePhysics::DoorTop);
    unsigned Cells=0;
    for (const auto K:{Kind::Wall,Kind::Door,Kind::Window})
    {
        std::vector<Band> Parts;
        P::Boards(K,[&](double Y,double W,double Low,double H)
        {
            assert(W>0 && H>0 && Low>=0 && Low+H<=246.);
            Parts.push_back({Y-W*.5,Y+W*.5,Low,Low+H});
        });
        assert(Parts.size()==(K==Kind::Wall ? 1u : K==Kind::Door ? 3u : 4u));
        Parts.push_back({-Header.Width*.5,Header.Width*.5,Header.CentreZ-Header.Height*.5,Header.CentreZ+Header.Height*.5});
        // Envelope samples represent the actual pure bands and query closure,
        // never physical collision/character movement evidence.
        for (double Y=-160.5;Y<161.;Y+=1.) for (double Z=.5;Z<260.;Z+=1.)
        {
            const bool Open=K==Kind::Door ? std::abs(Y)<HomePhysics::DoorHalf && Z<HomePhysics::DoorTop :
                K==Kind::Window && std::abs(Y)<102. && Z>=94. && Z<HomePhysics::DoorTop;
            unsigned Hits=0;
            for (const auto& B:Parts)
                Hits+=Y>=B.Y0 && Y<B.Y1 && Z>=B.Z0 && Z<B.Z1;
            assert(Hits==(Open ? 0u : 1u));++Cells;
        }
    }
    unsigned Arch=0;
    P::DoorArch([&](unsigned Index,double Y,double Z,double Run,double Roll)
    {
        assert(Index==Arch++ && std::abs(Y)<=69. && Run>0.);
        const double DZ=std::abs(std::sin(Roll)*Run*.5);
        assert(Z-DZ-3.5>HomePhysics::DoorTop && Z+DZ+3.5<260.);
    });
    assert(Arch==13);
    std::printf("PASS %u panel envelope samples with continuous header and unfilled opening, 13 decorative arch segments; no native contact\n",Cells);
}
