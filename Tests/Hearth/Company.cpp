#include "Fixture.h"

#ifdef HEARTH_TOUCHSTONE
#include <Touchstone/FieldActions.h>
#include <Touchstone/SharedPage.h>
#include <string_view>

namespace T=Touchstone;
using namespace Trial;
enum class Binding { Use, Controller };

void Evening(bool First,Binding KeyPressed)
{
    House H;
    Checks Live{H};
    Builder Host{H,11,{7}},Visitor{H,12,{8}};
    Seats A{Host,Mill,Live}, B{Visitor,Mill,Live};
    T::Context Reader{1,{11,101},7,0,0,T::Hand::None,true,First};
    T::Context Guest{1,{12,102},7,0,0,T::Hand::None,true,!First};
    T::UseFocus<Binding> Focus;
    T::Id Frame=10;
    auto Press=[&](auto& Owner,T::Context C,T::Id Slot,bool Cancel=false,bool Switch=false)
    {
        const auto Painted=Owner.Inspect();
        const auto Object=Painted.Id.N;
        T::Candidate Sweep[]{T::HomeChoice(Object,Painted,1.,C.Busy,Slot)};
        const auto Next=++Frame;
        const auto Prompt=Focus.Draw(Next,KeyPressed,C,Sweep);
        if (!Prompt.Ready()) return false;
        if (C.OwnSeat) assert(Prompt.Key.Action==T::Verb::Stand);
        else assert(std::string_view(T::Hint(Prompt)).starts_with("Sit"));
        assert(Focus.Press(Next,KeyPressed,KeyPressed,Next,C,Sweep)==T::Edge::Locked);
        if (Cancel) Focus.Cancel();
        if (Switch) { ++C.Epoch; C.FirstPerson=!C.FirstPerson; }
        const auto Request=Focus.Finish(KeyPressed,KeyPressed,C,Sweep);
        return T::SubmitHome(Request,C,Owner,Object,Painted,Slot);
    };
    assert(!Press(A,Reader,0,true) && !Press(A,Reader,0,false,true));
    Live.Outside=false;
    assert(!Press(A,Reader,0) && H.Uses.empty());
    Live.Outside=true;
    assert(Press(A,Reader,0));
    Reader.OwnSeat=201;
    Visitor.Selected=Host.Selected;
    assert(!Press(B,Guest,0));
    Visitor.Selected={8};
    assert(Press(B,Guest,0) && H.Uses.size()==2);
    Guest.OwnSeat=202;

    // Actual seat spacing and facing from the same readback. Session
    // handles, mutual visibility and authorized image are owner fixtures.
    Corner C;
    assert(Read<Kind>(H,Mill,Vec{},Bounds,C));
    const auto& Left=C.Chairs[0];
    const auto& Right=C.Chairs[1];
    const T::Neighbours Pair{{1,Reader.Actor,7,4,201},{1,Guest.Actor,8,4,202}};
    T::Together Together{Pair,Right.Y-Left.Y,Right.X-Left.X,0.,
        Left.Cos*Right.Cos+Left.Sin*Right.Sin,true,true,true,true};
    T::PageAccess Page{Together,{301,10,1,9001},70,true,false,true,true};
    T::SharedPage Share;
    assert(Share.Show(Reader.Actor,Page,501,10));
    assert(!Share.View(Guest.Actor,501,Page,11));
    assert(Share.Answer({T::Activity::Page,501,Guest.Actor,Reader.Actor},true,Page,12));
    assert(Share.View(Guest.Actor,501,Page,13)==9001);
    assert(!Share.View({12,999},501,Page,14));
    assert(!Share.View(Guest.Actor,502,Page,15));
    auto Other=Page;
    Other.Selected={301,11,1,9002};
    assert(!Share.View(Guest.Actor,501,Other,16));
    assert(!Share.View(Guest.Actor,501,Page,17));
    assert(Share.Show(Reader.Actor,Page,502,1011));
    assert(Share.Answer({T::Activity::Page,502,Guest.Actor,Reader.Actor},true,Page,1012));
    ++Page.Rights;
    assert(!Share.View(Guest.Actor,502,Page,1013));

    Live.Exit=false;
    assert(Press(B,Guest,202) && H.Uses.size()==1 && Page.Open);
    assert(Press(A,Reader,201) && H.Uses.empty());
}

int main()
{
    for (bool First:{false,true})
        for (Binding B:{Binding::Use,Binding::Controller}) Evening(First,B);
    std::puts("Touchstone PASS | 4 view/input contexts, focus cancel, blocked entry, independent exit, scoped spread, revoke");
}
#else
int main() { std::puts("Touchstone NOT RUN | supply --touchstone with a reviewed local commit"); }
#endif
