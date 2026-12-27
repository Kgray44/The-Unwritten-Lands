#include "Fixture.h"

#ifdef HEARTH_TOUCHSTONE
#include <Touchstone/FieldActions.h>
#include <Touchstone/SharedPage.h>
#include <string_view>

#ifdef HEARTH_READING
#include "Hearth/Reading.h"
#include <Keepsake/JournalLink.h>
#include <Touchstone/Seated.h>
#include <Character/ExplorerReading.h>
#endif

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
        const auto Object=Painted.Id.A;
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
    T::PageAccess Page{Together,{301,10,1,9001,71,1,31,101},70,true,false,true,true};
    T::SharedPage Share;
    assert(Share.Show(Reader.Actor,Page,501,10));
    assert(!Share.View(Guest.Actor,501,Page,11));
    assert(Share.Answer({T::Activity::Page,501,Guest.Actor,Reader.Actor},true,Page,12));
    assert(Share.View(Guest.Actor,501,Page,13)==9001);
#ifdef HEARTH_READING
    namespace K=Keepsake;
    namespace R=ExplorerReading;
    const K::Binding Book{71,Reader.Actor.Identity,301,99};
    const K::Flower Visit{Book,{31,101}};
    const K::Memory Memory{Visit};
    const Quartermaster::MemberStack Loose{71,40,1,90};
    const Quartermaster::InstalledSet Album{71,301,1};
    const K::Id Leaves[]{10,11};
    const K::Custody Stock{Loose,Album,{},Leaves};
    const K::Reading Open{Guest.Actor.Identity,501,Page.Rights,true};
    K::Edition E{{Book,10,1,{}, {14,12,11,8}}, {Book,Open.Profile,Open.Session,10,1,1,Page.Rights,Visit.Root}};
    K::Permission Permission{E.For,true,false,false,0,0,E.Entry.Picture};
    const auto Grant=T::Audience(Share,Guest.Actor,E,9001,Page,13,Permission);
    const auto Loaded=K::RequestFrame(E,Open,Grant,Memory,Visit,Stock);
    auto ReadPage=[&](T::Id When)
    {
        return GuestPage(Share,Guest.Actor,Page,When,9001,E,Open,Permission,Memory,Visit,Stock,2,Loaded);
    };
    assert(ReadPage(13).Print==K::Picture::Photograph && !ReadPage(13).Own);
    ++E.For.Subject.History;
    Permission.Scope=E.For;
    assert(!T::Audience(Share,Guest.Actor,E,9001,Page,13,Permission).Read);
    E.For.Subject=Visit.Root;
    E.For.Session=502;
    Permission.Scope=E.For;
    assert(!T::Audience(Share,Guest.Actor,E,9001,Page,13,Permission).Read);
    E.For.Session=501;
    Permission.Scope=E.For;
    assert(!T::Audience(Share,Guest.Actor,E,9002,Page,13,Permission).Read);
    E.Entry.Page=E.For.Page=Permission.Scope.Page=11;
    assert(!ReadPage(13).Open);
    E.Entry.Page=E.For.Page=Permission.Scope.Page=10;
    Permission.PermittedPrint={};
    assert(ReadPage(13).Print==K::Picture::Unavailable);
    Permission.PermittedPrint=E.Entry.Picture;
    const R::Cue Cue{0.,1.5,-1.,0.,true,true,First,true};
    assert(R::Evaluate(Cue,1.,11.).State==R::Result::Reading);
#endif
    assert(!Share.View({12,999},501,Page,14));
    assert(!Share.View(Guest.Actor,502,Page,15));
    auto Other=Page;
    Other.Selected={301,11,1,9002};
    assert(!Share.View(Guest.Actor,501,Other,16));
    assert(!Share.View(Guest.Actor,501,Page,17));
#ifdef HEARTH_READING
    assert(!ReadPage(17).Open);
    assert(R::Evaluate(Cue,2.,10.).State==R::Result::Turning);
#endif
    assert(Share.Show(Reader.Actor,Page,502,1011));
    assert(Share.Answer({T::Activity::Page,502,Guest.Actor,Reader.Actor},true,Page,1012));
    ++Page.Rights;
    assert(!Share.View(Guest.Actor,502,Page,1013));

    Live.Exit=false;
    assert(Press(B,Guest,202) && H.Uses.size()==1 && Page.Open);
#ifdef HEARTH_READING
    assert(R::Evaluate(Cue,4.,8.).State==R::Result::Reading);
#endif
    assert(Press(A,Reader,201) && H.Uses.empty());
}

int main()
{
    for (bool First:{false,true})
        for (Binding B:{Binding::Use,Binding::Controller}) Evening(First,B);
#ifdef HEARTH_READING
    std::puts("Reading PASS | selected print, withheld neighbour, neutral fallback, turn, independent reader");
#endif
    std::puts("Touchstone PASS | 4 view/input contexts, focus cancel, blocked entry, independent exit, scoped spread, revoke");
}
#else
int main() { std::puts("Touchstone NOT RUN | supply --touchstone with a reviewed local commit"); }
#endif
