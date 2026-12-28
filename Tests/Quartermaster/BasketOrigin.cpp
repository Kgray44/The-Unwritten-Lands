#include "Quartermaster/BasketOrigin.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace Quartermaster;
int main()
{
    BasketReading Page;
    auto& Card=Page.Card;
    Card.Group={3,9000,91}; Card.Revision=21; Card.Summary={true,100,96,1,1}; Card.Restricted=2;
    auto& Note=Page.Note;
    Note.Frame={1,301}; Note.Basket={2,302}; Note.Fibers[0]={3,303}; Note.Fibers[1]={4,304};
    Note.Tree=7; Note.Place=4; Note.Source=601; Note.Bench=602; Note.FiberStack=603;
    Note.Plants={701,702}; Note.Transaction=801; Note.Recipe=802; Note.HarvestPlace=803;
    Note.LeftAtWeave=39; Note.FrameFacts.Known=KnownLength; Note.FrameFacts.LengthMm=150;
    for (std::uint64_t N=0;N<100;++N) {
        FieldRow Row; Row.Member.Ref={10+N,1010+N}; Row.Facts=Note.FrameFacts;
        Row.Facts.LengthMm+=N%3; Row.Tree=7; Row.Origin=4; Card.Rows.push_back(Row);
    }
    Card.Rows[0].Member.Protected=true; Card.Rows[1].Member.Reserved=true;
    Card.Rows[2].Restriction=FieldRestriction::OtherOwner; Card.Rows[3].Restriction=FieldRestriction::Unsuitable;
    Page.Selected=Card.Rows[4].Member.Ref; Card.Rows[5].Tree=8; Card.Rows[6].Origin=9;
    const auto Original=Page; assert(ValidBasketReading(Page));
    const auto Tree=BasketOriginMatch(Page,BasketLink::Tree), Place=BasketOriginMatch(Page,BasketLink::Place);
    assert(Tree&&Tree->Count==94&&Tree->Index==6&&Tree->Rank==1);
    assert(Place&&Place->Count==94&&Place->Index==9&&Place->Rank==1);
    unsigned visited=0;
    for (auto Link:{BasketLink::Tree,BasketLink::Place}) {
        std::array<bool,100> Visited{};ItemRef Prior{};
        for (std::size_t I=0;I<94;++I) {
            const auto Next=BasketOriginMatch(Page,Link,Prior);
            assert(Next&&Next->Index<Visited.size()&&Next->Index>=5&&!Visited[Next->Index]&&Next->Rank==I+1);
            assert(Next->Ref==Card.Rows[Next->Index].Member.Ref);
            assert(Card.Rows[Next->Index].Eligible()&&Next->Ref!=Page.Selected);
            Visited[Next->Index]=true;Prior=Next->Ref;++visited;
        }
        auto Wrapped=BasketOriginMatch(Page,Link,Prior);
        assert(Wrapped&&Wrapped->Ref==(Link==BasketLink::Tree?Tree->Ref:Place->Ref));
    }
    assert(SameBasketView(Original,Page)&&Note.LeftAtWeave==39&&Page.Selected==Card.Rows[4].Member.Ref);
    auto Changed=Page;Changed.Card.Rows.back().Restriction=FieldRestriction::OtherOwner;
    assert(!SameBasketView(Page,Changed)&&!ValidBasketReading(Changed));
    Changed=Page;Changed.Note.Fibers[1].History++;assert(!SameBasketView(Page,Changed));
    Changed=Page;Changed.Card.Rows[6].Member.Ref.History+=400;
    assert(!BasketOriginMatch(Changed,BasketLink::Tree,Tree->Ref));
    Changed=Page;Changed.Card.Rows.back().Member.Ref.History=Note.Frame.History;
    assert(!BasketOriginMatch(Changed,BasketLink::Tree));
    Changed=Page;Changed.Note.Source=0;assert(!BasketOriginMatch(Changed,BasketLink::Place));
    Changed=Page;Changed.Card.Rows.back().GrainDegrees=std::numeric_limits<double>::quiet_NaN();
    assert(!ValidBasketReading(Changed));
    Changed=Page;Changed.Card.Rows.back().Facts.LengthMm+=1;assert(!SameBasketView(Page,Changed));
    Changed=Page;Changed.Selected=Card.Rows[0].Member.Ref;assert(!ValidBasketReading(Changed));
    Changed=Page;Changed.Card.Rows[9].Member.Ref.History=Changed.Card.Rows[8].Member.Ref.History;
    assert(!ValidBasketReading(Changed));
    assert(!BasketOriginMatch(Page,static_cast<BasketLink>(99)));
    std::cout<<"PASS "<<visited<<" distinct current-origin visits, separate tree/place ranking and wrap, spent/stale/held disclosure refusal\n";
}
