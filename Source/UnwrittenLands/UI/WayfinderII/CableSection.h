#pragma once
#include "../../Engineering/CableStock.h"

namespace WayfinderII::Section
{
using namespace Ingenuity::Forge::Cable;
using Grade=Ingenuity::Forge::Copper::Grade;
enum class Edit { None,Select,Previous,Next,Tint,Gauge,Add,Remove,Keep,Back,Single,Bundle };
struct Action
{
    Edit Kind=Edit::None;
    int Value=0;
    bool operator==(const Action&) const=default;
};

// Local stock only. Once a cable is laid it keeps its own numbered recipe.
struct Draft
{
    Recipe Stock{};
    int Pick=0;
    bool Change(Action A)
    {
        if (!Stock.Valid() || Pick<0 || Pick>=Stock.Count) return false;
        const int N=Stock.Count;
        auto Item=Stock.Cores[Pick];
        switch (A.Kind)
        {
        case Edit::Select:
            if (A.Value<0 || A.Value>=N) return false;
            Pick=A.Value; return true;
        case Edit::Previous: Pick=(Pick+N-1)%N; return true;
        case Edit::Next: Pick=(Pick+1)%N; return true;
        case Edit::Tint:
            if (A.Value<0 || A.Value>=8) return false;
            Item.Color=Colour(A.Value);
            return Stock.Set(Pick,Item);
        case Edit::Gauge:
            if (A.Value<0 || A.Value>=3) return false;
            Item.Gauge=Grade(A.Value);
            return Stock.Set(Pick,Item);
        case Edit::Add:
            for (int I=0;I<8;++I)
                if (Stock.Add({Colour(I)})) { Pick=N; return true; }
            return false;
        case Edit::Remove:
            if (!Stock.Remove(Pick)) return false;
            if (Pick>=Stock.Count) --Pick;
            return true;
        default: return false;
        }
    }
    Action RotateColour(int Sign) const
    {
        if (!Stock.Valid() || Pick<0 || Pick>=Stock.Count || (Sign!=-1 && Sign!=1)) return {};
        for (int J=1;J<8;++J)
        {
            Action A{Edit::Tint,(int(Stock.Cores[Pick].Color)+8+Sign*J)%8};
            auto Trial=*this;
            if (Trial.Change(A)) return A;
        }
        return {};
    }
};
}
