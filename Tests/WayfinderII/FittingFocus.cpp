#include "FittingFocus.h"
#include <cassert>
#include <vector>

using namespace WayfinderII;
using C=FitControl;
struct Layout
{
    FitFocus Search;
    std::vector<FitKey> Widgets;
    explicit Layout(FitKey Key):Search{Key} {}
    void Add(FitKey Key,bool Selected=false,bool Enabled=true)
    {
        Search.Offer(int(Widgets.size()),Key,Selected,Enabled);
        Widgets.push_back(Key);
    }
    FitKey Destination() const
    {
        assert(Search.Best>=0 && Search.Best<int(Widgets.size()));
        return Widgets[Search.Best];
    }
};

static Layout Outfits(int Total,int Selected,FitKey Wanted,int Disabled=-1)
{
    Layout Page(Wanted);
    for (int I=0;I<3;++I) Page.Add({C::Tab,I},I==2);
    Page.Add({C::Save},false,Total<6);
    if (Selected>=0)
    {
        Page.Add({C::Rename,Selected});
        Page.Add({C::Replace,Selected});
    }
    for (int I=0;I<Total;++I) Page.Add({C::Outfit,I},Selected==I,I!=Disabled);
    Page.Add({C::Undo});
    Page.Add({C::Discard});
    Page.Add({C::Apply});
    return Page;
}

int main()
{
    assert(Outfits(0,-1,{C::Outfit}).Destination()==FitKey{C::Save});
    for (int Count=1;Count<=6;++Count)
    for (int I=0;I<Count;++I)
    {
        const FitKey Pick{C::Outfit,I};
        const auto Before=Outfits(Count,-1,Pick);
        const auto After=Outfits(Count,I,Pick);
        assert(Before.Destination()==Pick && After.Destination()==Pick);
        assert(After.Search.Best==Before.Search.Best+2);
        const FitKey Return{C::Rename,I};
        assert(Outfits(Count,I,Return).Destination()==Return);
        struct Control { FitKey Key; int User; };
        Control Moved[]={{Pick,1},{Return,0}};
        FitFocus UndoFocus{Pick};
        UndoFocus.Remember(Moved,[](const Control& Ctl){return Ctl.User==0;});
        assert(Outfits(Count,I,UndoFocus.Wanted).Destination()==Return);
        UndoFocus.Remember(Moved,[](const Control& Ctl){return Ctl.User==1;});
        assert(Outfits(Count,I,UndoFocus.Wanted).Destination()==Pick);
        assert(Outfits(Count,I,Pick,I).Destination()!=Pick);
        const auto Undo=Outfits(Count-1,-1,FitKey{C::Outfit,Count-1}).Destination();
        assert(Undo.Control==C::Save || Undo.Control==C::Outfit);
    }
    for (int Slot=0;Slot<11;++Slot)
    {
        const FitKey Selected{C::Variant,1,Slot};
        Layout Page(Selected);
        Page.Add({C::Tab,1},true);
        Page.Add({C::Category,Slot},true);
        Page.Add({C::Variant,1,(Slot+1)%11},true);
        Page.Add({C::Variant,0,Slot});
        Page.Add(Selected,true);
        assert(Page.Destination()==Selected);
        Layout Missing(Selected);
        Missing.Add(Selected,true,false);
        Missing.Add({C::Variant,0,Slot});
        Missing.Add({C::Apply});
        assert(Missing.Destination().Control==C::Variant && !Missing.Destination().Item);
    }
    Layout Disabled({C::Undo});
    Disabled.Add({C::Discard});
    Disabled.Add({C::Apply});
    Disabled.Add({C::Undo},false,false);
    Disabled.Add({C::Category,5},true);
    assert(Disabled.Destination().Control==C::Category);
    assert(FitActionCurrent(false,81,81));
    assert(!FitActionCurrent(true,81,81));
    assert(!FitActionCurrent(false,82,81));
}
