#include "../Source/UnwrittenLands/CoastSteering.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

namespace
{
using Coast::KeyboardDirection;
using Coast::KeyboardSteering;

void Near(KeyboardDirection A, KeyboardDirection B)
{
    assert(std::abs(A.Forward-B.Forward) < 1.e-10);
    assert(std::abs(A.Right-B.Right) < 1.e-10);
}

void Unit(KeyboardDirection A)
{
    assert(std::abs(A.Forward*A.Forward+A.Right*A.Right-1.) < 1.e-10);
}
}

int main()
{
    constexpr double D = .7071067811865475244;
    for (const int Hz : {30,60,90,120,240})
    {
        KeyboardSteering Keys;
        const double Dt = 1./Hz;
        for (int F : {-1,1}) for (int R : {-1,1})
        {
            KeyboardSteering Tap;
            KeyboardDirection Held;
            Tap.Step(F,0,Dt);
            assert(!Tap.HoldDiagonal(F,R,Held));
            const auto AfterTap=Tap.Step(F,R,Dt);
            assert(!Tap.HoldDiagonal(-F,R,Held));
            assert(!Tap.HoldDiagonal(F,-R,Held));
            assert(!Tap.HoldDiagonal(F,.9*R,Held));
            assert(!Tap.HoldDiagonal(0.,0.,Held));
            assert(Tap.HoldDiagonal(F,R,Held));
            Near(AfterTap,Held);
            assert(!Tap.HoldDiagonal(F,R,Held));
            const auto Back=Tap.Step(F,0,Dt);
            assert(Back.Right*R>0. && Back.Right*R<Held.Right*R);
        }
        auto Current = Keys.Step(1,0,Dt);
        Near(Current,{1.,0.});
        for (int I=0; I<Hz/10; ++I)
        {
            const auto Next = Keys.Step(1,1,Dt);
            Unit(Next);
            assert(Next.Right > Current.Right && Next.Right < D);
            Current = Next;
        }
        KeyboardSteering Reference;
        Reference.Step(1,0,0.);
        Near(Current,Reference.Step(1,1,.1));
        Keys.EmptySample();
        assert(Keys.HasHeading());
        for (int I=0; I<Hz/10; ++I)
        {
            const auto Next = Keys.Step(1,0,Dt);
            Unit(Next);
            assert(Next.Right > 0. && Next.Right < Current.Right);
            Current = Next;
        }
        Near(Current,Reference.Step(1,0,.1));
        Keys.EmptySample();
        Keys.EmptySample();
        assert(!Keys.HasHeading());
        Near(Keys.Step(1,0,1.),{1.,0.});
        Near(Keys.Step(0,0,Dt),{});
        Near(Keys.Step(-1,1,Dt),{-D,D});
        Near(Keys.Step(1,-1,Dt),{D,-D});
    }

    KeyboardSteering Keys;
    Keys.Step(1,0,.016);
    const auto Left = Keys.Step(1,-1,.016);
    assert(Left.Right < 0. && Left.Right > -D);
    Near(Keys.Step(1,-1,0.),Left);
    Near(Keys.Step(1,-1,-.01),Left);
    Near(Keys.Step(-1,1,.016),{-D,D});
    Keys.Reset();
    Near(Keys.Step(0,1,.016),{0.,1.});
    const auto Corner = Keys.Step(1,0,.016);
    assert(Corner.Forward > 0. && Corner.Right > 0.);
    Near(Keys.Step(0,0,0.),{});
    Near(Keys.Step(0,-1,.016),{0.,-1.});
    Near(Keys.Step(2,0,.016),{});
    std::puts("PASS keyboard steering at 30-240 Hz, reversal, stop and restart");
}
