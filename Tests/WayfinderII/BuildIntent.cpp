#include "BuildIntent.h"
#include "Bearing.h"
#include <cassert>
#include <initializer_list>

struct Id
{
    int Value;
    bool IsValid() const { return Value!=0; }
    bool operator==(const Id&) const=default;
};
struct Target
{
    Id World{1},Id{2},Builder{3};
    int Walker=4,Serial=54,Session=20,Kind=7;
    bool Shared=false,Active=true,RemovalArmed=false;
    EHomeVerb Verb=EHomeVerb::Open;
    EHomeBlock EditBlock=EHomeBlock::None;
    double SeatStart=0.;
};

int main()
{
    using namespace WayfinderII;
    Workshop::RemovalChoice<Target> Choice;
    Target Shown,Answer=Shown;
    ++Answer.Session;
    Answer.RemovalArmed=true;
    assert(!Choice.Consume(Answer,true));
    assert(!Choice.Begin(Answer,Answer));
    assert(Choice.Begin(Shown,Answer));
    assert(Choice.Observe(Answer,true) && Choice.Consume(Answer,true));
    assert(!Choice.Consume(Answer,true));
    assert(Choice.Begin(Shown,Answer));
    assert(Choice.Armed());
    assert(!Choice.Observe(Answer,false) && !Choice.Armed() && !Choice.Consume(Answer,true));
    assert(Choice.Begin(Shown,Answer));
    Choice.Clear();
    assert(!Choice.Consume(Answer,true));
    for (int Test=0;Test<13;++Test)
    {
        auto Other=Answer;
        switch (Test)
        {
        case 0: ++Other.World.Value; break;
        case 1: ++Other.Id.Value; break;
        case 2: ++Other.Builder.Value; break;
        case 3: ++Other.Walker; break;
        case 4: ++Other.Serial; break;
        case 5: ++Other.Kind; break;
        case 6: Other.Shared=true; break;
        case 7: Other.Active=false; break;
        case 8: Other.Verb=EHomeVerb::Close; break;
        case 9: Other.EditBlock=EHomeBlock::Protected; break;
        case 10: Other.SeatStart=1.; break;
        case 11: Other.RemovalArmed=false; break;
        case 12: ++Other.Session; break;
        }
        if (Test!=12) assert(!Choice.Begin(Shown,Other));
        assert(Choice.Begin(Shown,Answer));
        assert(!Choice.Observe(Other,true));
        assert(!Choice.Consume(Answer,true));
    }
    // The host independently expires approval at the boundary.
    assert(HomeIntent::Armed(Answer,Answer,2.499,2.5));
    assert(!HomeIntent::Armed(Answer,Answer,2.5,2.5));
    for (int Piece=0;Piece<27;++Piece)
    {
        ConfirmPress Press;
        Press.Begin(Piece,true);
        assert(Press.Matches(Piece));
        Press.Observe((Piece+1)%27,true);
        Press.Observe(Piece,true);
        assert(!Press.Matches(Piece));
        Press.Begin(Piece,true);
        Press={};
        assert(!Press.Matches(Piece));
    }
}
