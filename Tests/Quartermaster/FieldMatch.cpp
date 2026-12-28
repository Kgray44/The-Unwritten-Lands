#include "../../Source/UnwrittenLands/Quartermaster/FieldMatch.h"
#include <cassert>
using namespace Quartermaster;
int main()
{
    FieldCard C;
    C.Group={1,90,7}; C.Revision=3; C.Summary={true,5,3,1,0}; C.Restricted=1;
    for (std::uint64_t I=0; I<5; ++I)
    {
        FieldRow R;
        R.Member.Ref={100+I,200+I};
        R.Facts={KnownMass|KnownLength|KnownMoisture|KnownCondition,100+I,20+I*10,I*100,1000000-I*100};
        C.Rows.push_back(R);
    }
    C.Rows[0].Member.Protected=true;
    C.Rows[1].Restriction=FieldRestriction::OtherOwner;
    C.Rows[2].Facts={}; // unknown is not zero.
    const auto Before=C.Rows;
    auto M=FindLoose(C,Preference::Longest);
    assert(M.Ref.Item==104 && M.Rank==1 && M.Total==2);
    assert(FindLoose(C,Preference::Longest,M.Ref).Ref.Item==103);
    assert(FindLoose(C,Preference::Longest,{103,203}).Ref.Item==104);
    assert(FindLoose(C,Preference::Lightest).Ref.Item==103);
    assert(FindLoose(C,Preference::Driest).Ref.Item==103);
    assert(FindLoose(C,Preference::Condition).Ref.Item==103);
    assert(!ValidRef(FindLoose(C,Preference::Nearest,{},C.Rows[1].Member.Ref).Ref));
    assert(!ValidRef(FindLoose(C,Preference::Nearest,{},C.Rows[2].Member.Ref).Ref));
    assert(FindLoose(C,Preference::Nearest,{},C.Rows[0].Member.Ref).Ref.Item==103);
    for (std::size_t I=0; I<C.Rows.size(); ++I)
        assert(C.Rows[I].Member==Before[I].Member && C.Rows[I].Facts==Before[I].Facts);
    auto Bad=C; Bad.Rows[4].Member.Ref=Bad.Rows[3].Member.Ref;
    assert(!ValidRef(FindLoose(Bad,Preference::Longest).Ref));
    Bad=C; Bad.Rows[4].Member.Ref.History=Bad.Rows[3].Member.Ref.History;
    assert(!ValidRef(FindLoose(Bad,Preference::Longest).Ref));
    Bad=C; Bad.Rows[2].Facts.LengthMm=1;
    assert(!ValidRef(FindLoose(Bad,Preference::Longest).Ref));
    Bad=C; Bad.Rows[1].Restriction=static_cast<FieldRestriction>(99);
    assert(!ValidRef(FindLoose(Bad,Preference::Nearest,{},Bad.Rows[1].Member.Ref).Ref));
    Bad=C; ++Bad.Summary.Available;
    assert(!ValidRef(FindLoose(Bad,Preference::Longest).Ref));
    Bad=C; Bad.Group.World=0;
    assert(!ValidRef(FindLoose(Bad,Preference::Longest).Ref));
    assert(!ValidRef(FindLoose(C,static_cast<Preference>(99)).Ref));
}
