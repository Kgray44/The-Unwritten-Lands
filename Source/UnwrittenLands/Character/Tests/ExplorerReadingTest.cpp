// C++17, EXPLORER_TEST_MAIN. Actual procedural targets, synthetic links.
// These measurements are not skin contact, camera footage or native cost.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerReading.h"
#include "../ExplorerSupport.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>

using namespace ExplorerReading;

#if defined(EXPLORER_TOUCHSTONE_TEST)
// Optional C++20 owner check. Add Touchstone's Source/UnwrittenLands
// include root. This does not link that private branch into the game.
#include "Touchstone/Seated.h"
static void CheckOwnerCue()
{
    namespace T=Touchstone;
    const T::Sitting seat{1,{2,3},4,5,6};
    Cue current;
    assert(T::ReadingCue(current,seat,seat,T::Hand::None,1.62,3.55,false)==T::ReadingPose::BoundBook);
    assert(Refresh(nullptr,current)==Update::Show);
    assert(Evaluate(current,4.35,7.65).State==Result::Turning);
    for (auto busy:{T::Hand::Left,T::Hand::Right,T::Hand::Both})
    {
        Cue next=current;
        const auto pose=T::ReadingCue(next,seat,seat,busy,1.62,3.55,false);
        assert(pose==(busy==T::Hand::Both ? T::ReadingPose::Unavailable : T::ReadingPose::Lap));
        assert(Refresh(&current,next)==Update::Hide);
    }
    for (int fault=0;fault<4;++fault)
    {
        auto changed=seat;
        if (fault==0) ++changed.Version;
        if (fault==1) ++changed.Intent;
        if (fault==2) ++changed.Who.Connection;
        if (fault==3) ++changed.World;
        Cue next=current;
        assert(T::ReadingCue(next,seat,changed,T::Hand::None,1.62,3.55,false)==T::ReadingPose::Unavailable);
        assert(Refresh(&current,next)==Update::Hide);
    }
    std::puts("Touchstone ReadingCue: 1 active, 3 busy masks, 4 stale seat identities cleared");
}
#endif

int main()
{
#if defined(EXPLORER_TOUCHSTONE_TEST)
    CheckOwnerCue();
#endif
    Cue c;
    c.Begin=1.62;
    c.Turn=3.55;
    assert(Evaluate(c,3.,9.).State==Result::Occupied);
    c.FreeLeft=true;
    assert(Evaluate(c,3.,9.).State==Result::Occupied);
    c.FreeRight=true;
    Cue empty,early=c;
    early.Turn=-1.;
    assert(Refresh(nullptr,early)==Update::Show);
    assert(Refresh(&early,c)==Update::Show);
    assert(Refresh(&c,early)==Update::Ignore);
    assert(Refresh(&c,empty)==Update::Hide);
    Cue revoked=c;
    revoked.FreeLeft=false;
    assert(Refresh(&revoked,c)==Update::Ignore);
    Cue cancel=early;
    cancel.Cancel=4.35;
    assert(Refresh(&c,cancel)==Update::Show && cancel.Turn==c.Turn);
    assert(Refresh(&cancel,c)==Update::Ignore);
    Cue later=c;
    later.Begin=6.;
    later.Turn=-1.;
    assert(Refresh(&revoked,later)==Update::Show);
    Cue bad=c;
    bad.Turn=1.7;
    assert(Evaluate(bad,3.,9.).State==Result::Invalid);
    assert(Evaluate(c,std::numeric_limits<double>::quiet_NaN(),3.).State==Result::Invalid);
    assert(!Fits(2.,26.,23.) && !Fits(30.,30.,61.) && !Fits(32.,20.,8.));
    assert(!Evaluate(c,3.,0.).Visible());
    Cue stopped=c;
    stopped.Cancel=2.04;
    assert(Evaluate(stopped,2.04,9.96).Reach==Evaluate(c,2.04,9.96).Reach);
    assert(!Evaluate(stopped,2.61,9.39).Visible());
    assert(!Evaluate(stopped,5.,7.).Visible());
    double separation=100.;
    double residual=0.,peak=0.,turnPeak=0.,hold=0.,maxCancel=0.;
    int contacts=0,refused=0;
    for (int fps:{24,30,60,90,120})
    for (double scale:{.86,1.,1.14})
    for (double layers:{0.,3.})
    for (double knee:{0.,34.})
    {
        c.Padding=layers;
        Point prior[2]{};
        const auto settled=Book(Evaluate(c,3.,9.),49.*scale,knee);
        const Point held=settled.Hand(0,8.5*scale,0.).Wrist;
        for (int i=0;i<=12*fps;++i)
        {
            const double t=double(i)/fps;
            auto frame=Evaluate(c,t,12.-t);
            const Book book(frame,49.*scale,knee);
            if (frame.State==Result::Turning)
                separation=std::min(separation,(book.Palm[0]-book.Palm[1]).Length());
            assert(book.Leaf>=book.Cover && book.Leaf<=Pi-book.Cover+1.e-8);
            for (int s=0;s<2;++s)
            {
                const auto hand=book.Hand(s,8.5*scale,frame.Lift);
                const Point shoulder={6.*scale,(s ? 19. : -19.)*scale,49.*scale};
                const Point brace=s ? Point{0.,28.,-10.7} : Point{24.,-15.,knee+10.};
                const Point target=brace+(hand.Wrist-brace)*frame.Reach;
                const double step=(target-prior[s]).Length();
                prior[s]=target;
                if (i) peak=std::max(peak,step);
                if (frame.State==Result::Turning) turnPeak=std::max(turnPeak,step);
                if (frame.Reach<.999999) continue;
                if (s==0) hold=std::max(hold,(target-held).Length());
                const double a=31.*scale,b=27.*scale;
                const Point ray=target-shoulder;
                if (!Fits(a,b,ray.Length())) { ++refused; continue; }
                ExplorerSeat::Reach arc;
                assert(arc.Solve(a,b,ray.Length()));
                const Point pole={-.55,s ? .91 : -.91,-.78};
                const Point bend=ray.Cross(pole).Cross(ray).Unit();
                const Point elbow=shoulder+ray.Unit()*arc.Along+bend*arc.Height;
                const Point wrist=elbow+(target-elbow).Unit()*b;
                assert(std::abs((elbow-shoulder).Length()-a)<1.e-7);
                const Point measured=wrist+hand.Along*(.78*8.5*scale)+hand.Across.Cross(hand.Along)*(s ? 2.35 : -2.35);
                residual=std::max(residual,(measured-book.Palm[s]).Length());
                ++contacts;
            }
        }
        double last=0.;
        for (int i=0;i<3*fps;++i)
        {
            const double t=double(i)/fps;
            const auto f=Evaluate(stopped,t,12.-t);
            if (t>=stopped.Cancel+1./fps) assert(f.Reach<=last);
            maxCancel=std::max(maxCancel,std::abs(f.Reach-last));
            last=f.Reach;
        }
    }
    std::printf("contact samples=%d refused=%d residual=%.9f cm left_drift=%.9f cm peak_target_step=%.3f cm turn=%.3f cm cancel_delta=%.4f\n",
        contacts,refused,residual,hold,peak,turnPeak,maxCancel);
    assert(contacts>10000 && !refused && residual<1.e-6 && hold<1.e-6);
    std::printf("minimum palm spacing on turn %.3f cm\n",separation);
    assert(separation>8.);
    assert(peak<6. && turnPeak<5. && maxCancel<.09);
    c.Padding=0.;
    for (double t:{1.62,2.04,2.48,3.55,4.35,5.15,6.1,10.1,10.7})
    {
        const auto f=Evaluate(c,t,12.-t);
        Cue reduced=c;
        reduced.Reduced=true;
        const auto r=Evaluate(reduced,t,12.-t);
        assert(r.Look<=f.Look && r.Page==f.Page && r.Reach==f.Reach);
        std::printf("t=%.2f reach=%.3f turn=%.3f gaze=%.3f\n",t,f.Reach,f.Page,f.Look);
    }
    assert(Evaluate(c,4.35,7.65).State==Result::Turning);
    assert(Evaluate(c,5.15,6.85).Page==1.);
    constexpr int count=200000;
    double sum=0.;
    const auto before=std::chrono::steady_clock::now();
    for (int i=0;i<count;++i)
    {
        const double t=(i%720)/60.;
        const auto f=Evaluate(c,t,12.-t);
        const Book b(f,49.,34.);
        sum+=b.Hand(0,8.5,f.Lift).Wrist.Y+b.Hand(1,8.5,f.Lift).Wrist.Z;
    }
    const auto dt=std::chrono::duration<double>(std::chrono::steady_clock::now()-before).count();
    std::printf("cue + book + two targets only: %.3f us/sample, checksum %.2f\n",1.e6*dt/count,sum);
}
#endif
