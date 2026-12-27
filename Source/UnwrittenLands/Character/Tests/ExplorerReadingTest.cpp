// C++17, EXPLORER_TEST_MAIN. Actual procedural targets, synthetic links.
// These measurements are not skin contact, camera footage or native cost.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerReading.h"
#include "../ExplorerChairRise.h"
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

// Apply the part's local roll, then the body's pitch. Build the
// transform independently of Book::Paper just as the scene does.
static Point Mounted(const Book& b,Point palm,int part)
{
    const double angle=b.Roll+(part==0 ? -b.Cover : part==1 ? b.Cover : b.Leaf);
    const Point mark=part==2 ? Book::Corner() : Book::Hold(part);
    const double y=mark.Y*std::cos(angle)-mark.Z*std::sin(angle);
    const double z=mark.Y*std::sin(angle)+mark.Z*std::cos(angle)+(part==2 ? .24 : 0.);
    return palm+b.HingeOffset()+Point{mark.X*std::cos(b.Pitch)-z*std::sin(b.Pitch),
                                      y,mark.X*std::sin(b.Pitch)+z*std::cos(b.Pitch)};
}

// Compare the palm witness with both solids from ExplorerBook::Build.
// The cover and paper rectangles share the hinge but not their extent.
static int Hits(const Book& b)
{
    const Point p=b.Palm[1]-b.Spine;
    const double x=p.X*std::cos(b.Pitch)+p.Z*std::sin(b.Pitch);
    const double up=-p.X*std::sin(b.Pitch)+p.Z*std::cos(b.Pitch);
    int hits=0;
    for (double s:{-1.,1.})
    {
        const double y=s*p.Y*std::cos(b.Cover)+up*std::sin(b.Cover);
        const double z=up*std::cos(b.Cover)-s*p.Y*std::sin(b.Cover);
        if (std::abs(x)<9. && y>.00001 && y<11.99999 && z>-1.34999 && z<-1.01001) ++hits;
        if (std::abs(x)<8.73 && y>.14 && y<11.86 && z>-1.01999 && z<-.06001) ++hits;
    }
    return hits;
}

static void Interruptions(Cue c)
{
    double bound=0.,step=0.,worst=0.;
    int attempts=0,holds=0,hits=0;
    double earlyPeak=0.;
    Cue early=c;
    early.Turn=c.Begin+ReachTime;
    for (double scale:{.86,1.,1.14})
    {
        Point prev;
        for (int i=0;i<60;++i)
        {
            const double t=early.Turn+i/24.;
            const auto f=Evaluate(early,t,12.-t);
            const Book b(f,49.*scale,34.);
            const Point current=b.Hand(1,8.5*scale,f.Lift).Wrist;
            if (i) earlyPeak=std::max(earlyPeak,(current-prev).Length());
            prev=current;
        }
    }
    std::printf("earliest_turn_peak_cm=%.3f\n",earlyPeak);
    std::fflush(stdout);
    assert(earlyPeak<5.);
    for (double turn : {c.Begin+ReachTime,c.Turn})
    for (int i=1;i<=110;++i)
    {
        c.Turn=turn;
        c.Cancel=-1.;
        const double stop=c.Begin+i/24.;
        const Frame before=Evaluate(c,stop,12.-stop);
        c.Cancel=stop;
        auto previous=before;
        Book old(before,49.,25.);
        for (int j=0;j<=60;++j)
        {
            const double t=stop+j/24.;
            const auto f=Evaluate(c,t,12.-t);
            if (!j) assert(f.Reach==before.Reach && f.Lift==before.Lift &&
                           f.Spread==before.Spread && f.Page==before.Page);
            assert(f.Reach<=previous.Reach+1.e-8 && f.Spread<=previous.Spread+1.e-8);
            if (!f.Visible()) break;
            const Book book(f,49.,25.);
            if (f.Reach==1.) hits+=Hits(book);
            // A moving binding hand in the support frame, even at partial reach.
            const Point palm{14.+t*4.,-19.+f.Reach*8.,23.+5.*std::sin(t)};
            bound=std::max(bound,(Mounted(book,palm,0)-palm).Length());
            if (f.Spread>0. && f.Spread<1.)
            {
                assert(f.Reach==1.);
                ++holds;
            }
            const Point brace{0.,28.,-10.7};
            const Point a=brace+(old.Hand(1,8.5,previous.Lift).Wrist-brace)*previous.Reach;
            const Point b=brace+(book.Hand(1,8.5,f.Lift).Wrist-brace)*f.Reach;
            if ((b-a).Length()>step) { step=(b-a).Length(); worst=stop; }
            old=book;
            previous=f;
        }
        assert(!Evaluate(c,stop+2.5,12.-stop-2.5).Visible());
        ++attempts;
    }
    std::printf("cancellations=%d closing_holds=%d left_mount_cm=%.9f right_step_cm=%.3f cancelled_at=%.3f\n",attempts,holds,bound,step,worst);
    std::fflush(stdout);
    std::printf("interrupted solid crossings=%d\n",hits);
    assert(holds>0 && bound<1.e-6 && step<6. && !hits);
}

static void Stand(Cue c)
{
    int exits=0;
    // A cue may begin while lowering. Reaching the first nonzero cover
    // angle cannot switch the hand blend to another weight law.
    for (double w:{.3,.58,.86})
    {
        const double t=c.Begin+ReachTime;
        const auto at=Supported(Evaluate(c,t,12.-t),w);
        const auto after=Supported(Evaluate(c,t+.0001,12.-t-.0001),w);
        assert(std::abs(at.Reach-after.Reach)<1.e-6);
    }
    for (double age:{2.04,2.67,3.2,4.35,5.35})
    for (double duration:{ExplorerSeat::Stop,.28,ExplorerChair::FRise::Duration})
    {
        const auto at=Evaluate(c,age,12.-age);
        assert(at.Visible());
        Frame last=at;
        ExplorerChair::FRise chair;
        chair.Sit(0.,1.);
        bool closed=false;
        for (int i=0;i<=13;++i)
        {
            const double t=i/24.;
            const double w=duration==ExplorerChair::FRise::Duration ?
                chair.Advance(t,0.,0.,true,1./24.) :
                ExplorerSeat::Ease(ExplorerSeat::ReturnPhase(0.,12.,age,age+t,duration==ExplorerSeat::Stop));
            const auto f=Supported(at,w);
            assert(f.Reach<=last.Reach && f.Spread<=last.Spread && f.Lift<=last.Lift);
            if (f.Visible())
            {
                assert(f.Page==at.Page);
                if (f.Spread>0.) assert(f.Reach==1. && Hits(Book(f,49.,25.))==0);
                else closed=true;
            }
            last=f;
        }
        assert(closed && !last.Visible() && !last.Lift && !last.Spread);
        ++exits;
    }
    std::printf("stand up at 24 Hz: %d chair, ground and walking exits closed before release\n",exits);
}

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
    Interruptions(c);
    Stand(c);
    Cue stopped=c;
    stopped.Cancel=2.04;
    assert(Evaluate(stopped,2.04,9.96).Reach==Evaluate(c,2.04,9.96).Reach);
    assert(!Evaluate(stopped,2.61,9.39).Visible());
    assert(!Evaluate(stopped,5.,7.).Visible());
    double gap=0.,paperGap=0.;
    int loose=0,freePage=0,opening=0,moving=0,hits=0;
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
            if (frame.Reach==1.) hits+=Hits(book);
            if (frame.Reach==1. && frame.Lift==0.)
                assert((Mounted(book,book.Palm[0],1)-book.Palm[1]).Length()<1.e-6);
            if (frame.Page>0. && frame.Page<1.)
            {
                ++moving;
                const Point corner=Mounted(book,book.Palm[0],2);
                const double drift=(book.Palm[1]-corner).Length();
                if (drift>1.e-6) ++freePage;
                paperGap=std::max(paperGap,drift);
            }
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
                if (frame.Spread>0. && frame.Spread<1.)
                {
                    ++opening;
                    const double miss=(target-hand.Wrist).Length();
                    if (miss>1.e-6) ++loose;
                    gap=std::max(gap,miss);
                }
                if (frame.Reach<.999999) continue;
                if (s==0 && frame.Spread==1.) hold=std::max(hold,(target-held).Length());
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
    std::printf("moving covers ungripped=%d/%d wrist_gap_cm=%.4f moving leaf detached=%d/%d corner_gap_cm=%.4f\n",
        loose,opening,gap,freePage,moving,paperGap);
    std::fflush(stdout);
    std::printf("scheduled solid crossings=%d\n",hits);
    assert(opening>0 && moving>0 && !loose && !freePage && !hits);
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
