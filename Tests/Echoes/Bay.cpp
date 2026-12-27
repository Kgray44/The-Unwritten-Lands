#include "Echoes/Willowbend.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Echoes;
    static_assert(Willowbend.Matches(Willowbend));
    for (auto Field : {&BayRef::World,&BayRef::Site,&BayRef::SiteVersion,&BayRef::SiteTile,
                       &BayRef::Assembly,&BayRef::Slot,&BayRef::Neighbor})
    {
        auto Other=Willowbend;
        ++(Other.*Field);
        assert(!Willowbend.Matches(Other));
    }
    auto Other=Willowbend;
    Other.Right=Other.Left;
    assert(!Other.Valid() && !Willowbend.Matches(Other));
    Other=Willowbend;
    Other.OpenSocket=Other.Socket;
    assert(!Other.Valid() && !Willowbend.Matches(Other));
    std::puts("PASS W01 historical address and conflicting pins");
}
