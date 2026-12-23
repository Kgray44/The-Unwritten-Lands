#if !defined(UE_BUILD_DEVELOPMENT)
#include "../FieldMechanism.h"
#include "../FieldSubject.h"
#include "../FieldHistogram.h"
#include <cassert>
#include <limits>

int main()
{
    using namespace FieldKit;
    {
        FocusMotion M;
        auto Measure=[&](int I,double Depth,double Dt=.02,bool Same=true) {
            return M.Measure(Depth,8.,Depth-2.,Dt,I,Same);
        };
        assert(Measure(1,200.)==200. && M.Active);
        assert(Measure(2,198.)==198.);
        assert(Measure(3,196.,.03)==193.);
        assert(Measure(4,193.,.02)==191.);
        assert(Measure(5,195.)==195.); // reversal
        assert(Measure(6,195.)==195.); // stationary
        assert(Measure(7,196.)==196.);
        assert(Measure(8,197.,.02,false)==197.); // changed target or manual lock
        assert(Measure(9,198.)==198.);
        assert(Measure(11,200.)==200.); // missing frame
        assert(Measure(12,201.)==201.);
        assert(Measure(13,202.,.09)==202. && !M.Active);
        assert(M.Measure(4900.,8.,4300.,.02,14,true)==4900. && !M.Active);
        assert(Measure(15,300.)==300.);
        assert(Measure(16,299.)==299.);
        assert(Measure(17,298.,.004)==298.);
        assert(Measure(18,297.,.004)==297.);
        assert(M.Measure(296.,.6,295.,.004,19,true)==295.4);
        assert(Measure(20,30.)==30.);
        assert(Measure(21,32.)==32.);
        assert(Measure(22,34.)==35.36);
        assert(Measure(23,32.)==32.);
        assert(Measure(24,30.)==30.);
        assert(Measure(25,31.,std::numeric_limits<double>::quiet_NaN())==31. && !M.Active);
        assert(Measure(26,200.)==200.);
        assert(Measure(27,213.)==213.);
        assert(Measure(28,224.)==224.); // previous jump too fast
        assert(Measure(29,225.)==225.);
        assert(Measure(30,225.9)==225.9); // comfortably inside depth of field
    }
    {
        struct Direction { double X,Y,Z; };
        struct Old {};
        struct New
        {
            mutable int Calls=0;
            mutable double Max=0.;
            bool Available=true;
            double Head=0.;
            bool BloomDepth(const Direction& Eye,const Direction& Ray,double Limit,double& Depth) const
            {
                assert(Eye.Z==150. && Ray.X==1.);
                ++Calls;
                Max=Limit;
                Depth=Head;
                return Available;
            }
        };
        static_assert(!HasBloomDepth<Old,Direction> && HasBloomDepth<New,Direction>);
        const Direction Eye{0.,0.,150.},Ray{1.,0.,0.};
        const Old Plain;
        New Flowers;
        assert(FocusBloom(&Plain,Eye,Ray,167.)==167.);
        assert(FocusBloom(static_cast<const New*>(nullptr),Eye,Ray,154.)==154.);
        auto Point=[&](double Head,double Scene)
        {
            Flowers.Head=Head;
            return FocusBloom(&Flowers,Eye,Ray,Scene);
        };
        assert(Point(38.,0.)==0. && Point(30.,30.)==30. && Flowers.Calls==0);
        assert(Point(30.,60.)==30. && Flowers.Max==60.);
        assert(Point(500.,1000001.)==500. && Flowers.Max==501.);
        assert(Point(500.01,20000.)==20000.);
        assert(Point(205.,193.)==193. && Flowers.Max==193.);
        assert(Point(45.,45.)==45. && Point(29.99,45.)==45.);
        assert(Point(std::numeric_limits<double>::quiet_NaN(),80.)==80.);
        assert(Point(174.,249.)==174.);
        Flowers.Available=false;
        assert(Point(174.,249.)==249.);
    }
    for (int Hz : {15,30,60,90,120,240})
    {
        using Step=RingMeter::Step;
        RingMeter Meter;
        for (int I=0; I<Hz; ++I)
            assert(Meter.Update(double(I)/Hz,false)==Step::Anchor);
        int Samples=0;
        double Last=0.;
        for (int I=Hz; I<Hz*2; ++I)
        {
            const double Now=double(I)/Hz;
            const Step Decision=Meter.Update(Now,true);
            if (Decision==Step::Measure)
            {
                assert(Now-Last>=.125 && Now>=1.15-1./Hz);
                ++Samples;
                Last=Now;
            }
            else assert(Decision==(Samples ? Step::Hold : Step::Hide));
        }
        assert(Samples>=4 && Samples<=8);
        assert(Meter.Update(2.,false)==Step::Anchor);
        assert(Meter.Update(2.01,true)==Step::Hide);
        for (int I=1; I<=Hz; ++I)
        {
            Meter.Invalidate();
            assert(Meter.Update(2.+double(I)/Hz,true)==Step::Anchor);
        }
        assert(Meter.Update(4.,true)==Step::Anchor);
        assert(Meter.Update(4.05,true)==Step::Hide);
        assert(Meter.Update(4.16,true)==Step::Measure);
    }
    {
        using Cue=Optics::Correction;
        Optics Beach;
        Beach.Mm=99.;
        Beach.FocusCm=500.;
        assert(Beach.Assist(6648.8)==Cue::Farther);
        assert(Beach.Assist(0.)==Cue::None && Beach.Assist(1000001.)==Cue::None);
        assert(Beach.Assist(std::numeric_limits<double>::quiet_NaN())==Cue::None);
        // At macro distances a normal tap can jump past the whole band.
        Beach.FocusCm=184.1;
        Beach.Mm=200.;
        Beach.FStop=1.8;
        assert(Beach.Assist(184.)==Cue::None);
        assert(Beach.Assist(180.)==Cue::FineNearer && Beach.Assist(186.)==Cue::FineFarther);
        assert(Beach.Assist(100.)==Cue::Nearer && Beach.Assist(400.)==Cue::Farther);
        for (double Mm : {24.,50.,99.,120.,200.})
        for (double Iris : {1.8,4.,8.,16.})
        for (double Distance : {30.,50.,180.,500.,3000.,1000000.})
        {
            Optics Test{Mm,Iris,Distance};
            const auto Depth=Test.FocusRange();
            assert(Test.Assist(Depth.NearCm)==Cue::None && Test.Assist(Depth.FarCm)==Cue::None);
            for (double Target : {30.,45.,180.,500.,6600.,1000000.})
            {
                const Cue Change=Test.Assist(Target);
                if (Change==Cue::None)
                {
                    assert(Target>=Depth.NearCm && (!Depth.FarCm || Target<=Depth.FarCm));
                    continue;
                }
                const bool Near=Change==Cue::Nearer || Change==Cue::FineNearer;
                assert(Near==(Target<Distance));
                Optics After=Test;
                if (Change==Cue::FineNearer || Change==Cue::FineFarther) After.FineFocus(Near?-1.:1.);
                else After.FocusCm=std::clamp(Distance*(Near ? 1./Optics::RingRatio : Optics::RingRatio),30.,1000000.);
                const auto Limits=After.FocusRange();
                assert(Near ? !Limits.FarCm || Target<=Limits.FarCm : Target>=Limits.NearCm);
                assert(Test.FocusCm==Distance);
            }
        }
    }
    {
        struct Bird { int World,Id; double Right; };
        Bird Flock[]={{1,42,0.},{1,43,0.},{2,42,0.}};
        const auto Find=[&](int Count,int Slot){return SubjectRay::Presented(Flock,Count,Slot,1,42);};
        assert(!Find(0,0) && Find(3,0)==Flock);
        // A different animal occupies the old slot and the selected one
        // has travelled 10 m/s for one 60 Hz frame. Reproject its new body.
        std::swap(Flock[0],Flock[1]);
        Flock[1].Right=-1000./60.;
        assert(Find(3,0)==Flock+1 && Find(3,8)==Flock+1 && Find(3,-1)==Flock+1);
        assert(!Find(1,1));
        const auto Live=SubjectRay::Project(4977.,Find(3,0)->Right,0.,16.74,120.,1014./550.,true);
        assert(SubjectRay::DetailStart(1014,512,1014,Live.U)==240);
        Flock[1].World=2;
        assert(!Find(3,1)); // Same ID on another island.
    }
    {
        // A branch passes briefly between the lens and a bird on the
        // right third. Keep the old focus until it is visible again.
        SubjectWindow Track;
        Track.Seen(20.,1);
        assert(!Track.Waiting && Track.CanResume(20.060));
        assert(Track.Obscured(20.060) && Track.Waiting);
        assert(std::abs(Track.Retry(20.060)-20.090)<1.e-8);
        assert(Track.Obscured(20.090));
        // A 120 ms interruption starts 55 ms after the clear sample.
        // Even if the retry lands at +181 ms, it can resume the same bird.
        assert(Track.Obscured(20.150) && Track.CanResume(20.181));
        Track.Seen(20.181,1);
        assert(!Track.Waiting && Track.Obscured(20.241));
        assert(Track.Obscured(20.411) && Track.Retry(20.411)==20.241+.18);
        assert(!Track.CanResume(20.241+.18) && !Track.Obscured(20.45));
        assert(!Track.CanResume(21.) && !Track.CanResume(19.));
        assert(!Track.CanResume(std::numeric_limits<double>::quiet_NaN()));
        for (int Hz : {15,24,30,60,90,120,165,240})
        {
            Track.Seen(0.,1);
            assert(!Track.Obscured(.4)); // First miss after a hitch.
            Track.Seen(0.,1);
            const double Expiry=std::ceil(.06*Hz)/Hz+.18;
            for (int Frame=1;Frame<=Hz;++Frame)
            {
                const double Now=double(Frame)/Hz;
                if (Now<.06) continue;
                assert(Track.Obscured(Now)==(Now<Expiry));
                if (Now<Expiry) assert(Track.Retry(Now)>Now && Track.Retry(Now)<=Expiry);
                else assert(!Track.CanResume(Now));
            }
        }
    }
    for (double Mm : {24.,50.,99.,135.,200.})
    {
        for (double Depth : {30.,800.,2000.,25000.})
        {
            const double Width=Depth*36./Mm;
            const auto Test=[&](double U,double V,bool Held)
            {
                return SubjectRay::Project(Depth,U*Width,-V*Width,Width*.01,Mm,16./9.,Held);
            };
            assert(Test(0.,0.,false).Depth==Depth);
            assert(Test(.009,0.,false).Depth==Depth);
            assert(Test(.018,0.,false).Depth==Depth);
            assert(!Test(.020,0.,false).Depth);
            const auto Cross=Test(.08,-.05,true);
            assert(Cross.Depth==Depth && std::abs(Cross.U-.08)<1.e-6 && std::abs(Cross.V+.05)<1.e-6);
            assert(!Cross.Eligible(false,Depth*.8));
            assert(Cross.Eligible(true,Depth*.8));
            assert(Cross.Eligible(false,Depth+5.));
            assert(Test(.10,.10,true).Eligible(true,Depth+5.));
            assert(!Test(.211,0.,true).Depth);
            for (double Aspect : {.75,1.,1.5,16./9.,21./9.})
            for (double X : {-1.,1.}) for (double Y : {-1.,1.})
            {
                const auto Aim=[&](double U,double V,bool Held)
                {
                    return SubjectRay::Project(Depth,U*Width,-V*Width/Aspect,Width*.01,Mm,Aspect,Held);
                };
                assert(Aim(X/6.,Y/6.,true).Depth==Depth);
                assert(!Aim(X/6.,Y/6.,false).Depth);
                assert(!Aim(X*.211,0.,true).Depth);
                assert(!Aim(0.,Y*.211,true).Depth);
            }
            assert(!Test(.211,0.,true).Eligible(true,Depth+5.));
            assert(!Test(.211,0.,true).Depth);
            // Recompose from the centre to each grid intersection while
            // the subject approaches, crosses another and recedes.
            for (double Aspect : {.75,1.,1.5,16./9.,21./9.})
            for (double X : {-1.,1.}) for (double Y : {-1.,1.})
            {
                for (int Frame=0;Frame<=60;++Frame)
                {
                    const double At=Depth+(3000.-Depth)*std::sin(Frame*3.141592653589793/60.);
                    const double Span=At*36./Mm;
                    const double U=X*Frame/360., V=Y*Frame/(360.*Aspect);
                    const auto Aim=[&](double A,double B,bool Held)
                    {
                        return SubjectRay::Project(At,Span*A,-Span*B,16.74,Mm,Aspect,Held);
                    };
                    const auto Follow=Aim(U,V,Frame!=0);
                    assert(Follow.Depth==At && std::abs(Follow.U-U)<1.e-6 && std::abs(Follow.V-V)<1.e-6);
                    if (Frame==60)
                    {
                        assert(!Aim(U,V,false).Depth);
                        assert(!Aim(.211*X,V,true).Depth);
                        assert(!Aim(U,.211*Y/Aspect,true).Depth);
                    }
                }
            }
        }
    }
    for (int W : {320,512,1014,1536,1920,2048,3840,4095,8192})
    for (int H : {180,288,550,864,1080,1280,2160,4095})
    {
        if (W*H>9*1024*1024 || W*1.0/H>=16.) continue;
        for (int Axis : {0,1})
        {
            const int Extent=Axis ? H : W;
            const int Tile=std::min(Extent,Axis ? 288 : 512);
            const auto Start=[&](double Offset){return SubjectRay::DetailStart(Extent,Tile,W,Offset);};
            assert(Start(0.)==(Extent-Tile)/2);
            assert(Start(std::numeric_limits<double>::quiet_NaN())==Start(0.));
            for (int Step=-21;Step<=21;++Step)
            {
                const double Offset=.01*Step*Extent/W;
                const int Origin=Start(Offset);
                assert(Origin>=0 && Origin+Tile<=Extent);
                const double Pixel=Extent*.5+Offset*W;
                assert(Origin<=Pixel && Pixel<Origin+Tile);
                if (Origin && Origin+Tile<Extent) assert(std::abs(Pixel-Origin-Tile*.5)<=1.01);
                const int Visible=std::min(Tile,int(Extent*(Axis ? .36 : .41)));
                const int VisibleStart=SubjectRay::DetailStart(Extent,Visible,W,Offset);
                assert(VisibleStart>=Origin && VisibleStart+Visible<=Origin+Tile);
                assert(VisibleStart<=Pixel && Pixel<VisibleStart+Visible);
            }
        }
    }
    // 10 m/s lateral motion over one 30 Hz frame. The gull overlaps
    // the centre bracket at 120 mm. Reject insects well outside the body.
    assert(SubjectRay::Project(7500.,33.34,0.,16.74,120.,1.6,false).Depth);
    assert(!SubjectRay::Project(7500.,33.34,0.,1.,120.,1.6,false).Depth);
    for (double Depth : {-100.,0.,29.,25001.,std::numeric_limits<double>::quiet_NaN()})
        assert(!SubjectRay::Project(Depth,0.,0.,6.,200.,1.,true).Depth);
    assert(!SubjectRay::Project(2000.,0.,40.,6.,200.,5.,true).Depth);
    assert(!SubjectRay::Project(2000.,0.,0.,6.,200.,0.,true).Depth);
    for (int Hz : {24,30,60,90,120,165})
    {
        Mechanism M;
        assert(!M.Set(static_cast<Intent>(9)));
        assert(!M.Start(Phase::Capturing));
        M.Set(Intent::Raised);
        for (int I=0; I<Hz; ++I) M.Advance(1./Hz);
        assert(M.State==Phase::Viewing && M.Eye==1.);
        auto Request=M.Start(Phase::Capturing);
        assert(Request && !M.Start(Phase::Capturing));
        M.Set(Intent::Held);
        M.Advance(.1);
        double Current=M.Eye;
        M.Set(Intent::Raised);
        assert(M.Eye==Current && !M.Finish(Request));
        M.Advance(.4);
        auto Focus=M.Start(Phase::Focusing);
        assert(M.Finish(Focus) && !M.Finish(Focus));
        M.Interrupt();
        M.Interrupt();
        assert(!M.Lift && !M.Eye && !M.Finish(Request));
        for (int I=0; I<50000; ++I)
        {
            if (I%7==0) M.Set(Intent((I*31/17)%3));
            M.Advance(1./Hz);
            assert(M.Lift>=0. && M.Lift<=1. && M.Eye>=0. && M.Eye<=1.);
            assert(M.Eye==0. || M.Lift==1.);
        }
    }
    ForegroundGate Window;
    using Decision=ForegroundGate::Decision;
    assert(Window.Sample(true,true)==Decision::Process);
    for (auto Request : {Intent::Held,Intent::Raised})
    {
        Mechanism M;
        M.Set(Request);
        M.Advance(0.,true);
        const auto Ticket=M.Start(Phase::Capturing);
        assert(Window.Sample(false,true)==Decision::Cancel);
        M.Interrupt();
        assert(M.State==Phase::Stowed && !M.Finish(Ticket));
        assert(Window.Sample(false,false)==Decision::Ignore);
        for (int I=0; I<100; ++I) assert(Window.Sample(true,true)==Decision::Ignore);
        assert(Window.Sample(false,true)==Decision::Ignore);
        assert(Window.Sample(true,false)==Decision::Ignore);
        assert(Window.Sample(true,true)==Decision::Process);
    }
    PrintHistogram Histogram;
    const uint8_t Colors[]={0,0,0,255, 255,255,255,0, 0,0,255,0, 0,255,0,1, 255,0,0,5, 1,1,1,255};
    assert(Histogram.ReadBGRA(Colors,sizeof Colors));
    assert(Histogram.Pixels==6 && Histogram.Saturated==4 && Histogram.Peak==2);
    assert(Histogram.Bins[0]==2 && Histogram.Bins[63]==1);
    assert(Histogram.Bins[13]==1 && Histogram.Bins[45]==1 && Histogram.Bins[4]==1);
    assert(!Histogram.ReadBGRA(Colors,sizeof Colors-1) && !Histogram.Pixels && !Histogram.Peak);
    assert(!Histogram.ReadBGRA(nullptr,4) && !Histogram.ReadBGRA(Colors,4ll*9*1024*1024+4));
    ReviewMarks Marks;
    uint8_t Full[4*6*6]{},Small[4*3*3]{};
    for (int I : {0,1,2}) Small[4*5+I]=200;
    // Two peaks in one cell, including the very last pixel.
    Full[4*34+2]=Full[4*35]=255;
    assert(Marks.Apply(Full,6,6,Small,3,3));
    assert(Marks.Highlights==1 && Marks.Edges==1);
    assert(Small[16]==255 && Small[17]==240 && Small[18]==0);
    assert(Small[32]==55 && Small[33]==55 && Small[34]==255);
    for (int I=0; I<9; ++I) assert(Small[4*I+3]==255);
    assert(Full[4*34+2]==255 && Full[4*35]==255 && Full[0]==0);
    Full[4*14+1]=255;
    assert(Marks.Apply(Full,6,6,Small,3,3) && Marks.Highlights==2 && Marks.Edges==0);
    assert(!Marks.Apply(Full,6,6,Full,3,3) && !Marks.Highlights);
    assert(!Marks.Apply(nullptr,6,6,Small,3,3) && !Marks.Apply(Full,6,6,Small,0,3));
    assert(!Marks.Apply(Full,8192,8192,Small,3,3) && !Marks.Apply(Full,641,6,Small,641,3));
    std::atomic<bool> Cancel{true};
    Small[3]=73;
    assert(!Marks.Apply(Full,6,6,Small,3,3,&Cancel) && Small[3]==73);
    Cancel.store(false);
    assert(Marks.Apply(Full,6,6,Small,3,3,&Cancel) && Small[3]==255);
    // The no-peak shortcut must yield the same marks on an unclipped
    // original and leave the reusable plain preview untouched.
    uint8_t Dim[6*6*4]{},Plain[3*3*4]{},Checked[3*3*4]{},Skipped[3*3*4]{};
    for (int I : {0,1,2}) Plain[4*5+I]=200;
    assert(Histogram.ReadBGRA(Dim,sizeof Dim) && !Histogram.Saturated);
    std::copy_n(Plain,sizeof Plain,Checked);
    std::copy_n(Plain,sizeof Plain,Skipped);
    assert(Marks.Apply(Dim,6,6,Checked,3,3) && Marks.Edges==1);
    assert(Marks.Apply(Dim,6,6,Skipped,3,3,&Cancel,Histogram.Saturated!=0));
    assert(!Marks.Highlights && Marks.Edges==1 && Plain[16]==0 && Skipped[16]==255);
    assert(std::equal(Checked,Checked+sizeof Checked,Skipped));
    Optics Lens;
    assert(Lens.Valid() && std::abs(Lens.Degrees()-39.5977527)<1e-6);
    // Thin-lens infinity blur diameter for this starting focus distance.
    assert(Lens.Mm*Lens.Mm/(Lens.FStop*(Lens.FocusCm*10.-Lens.Mm))<.03);
    Lens.Mm=24.; assert(std::abs(Lens.Degrees()-73.7397953)<1e-5);
    Lens.Mm=200.; assert(std::abs(Lens.Degrees()-10.285529)<1e-5);
    for (double Mm : {24.,29.,50.,99.,150.,200.})
        for (double F : {1.8,4.,8.,16.})
        {
            Lens.Mm=Mm;
            Lens.FStop=F;
            Lens.FocusCm=Lens.DistantCm();
            assert(Lens.Valid() && Lens.FocusCm>=2500.);
            assert(Mm*Mm/(F*(Lens.FocusCm*10.-Mm))<.03);
            assert(Lens.FocusRange().FarCm==0.);
            for (double Cm : {30.,60.,291.5,6648.8,1000000.})
            {
                Lens.FocusCm=Cm;
                const auto Range=Lens.FocusRange();
                assert(0.<Range.NearCm && Range.NearCm<Cm);
                auto Blur=[&](double At)
                {
                    return Mm*Mm*std::abs(At-Cm)/(F*At*(10.*Cm-Mm));
                };
                assert(std::abs(Blur(Range.NearCm)-.03)<1.e-9);
                if (Range.FarCm>0.)
                    assert(Range.FarCm>Cm && std::abs(Blur(Range.FarCm)-.03)<1.e-9);
                else
                    assert(Mm*Mm/(F*(10.*Cm-Mm))<=.03);
            }
        }
    for (double Mm : {24.,50.,99.,120.,200.})
    for (double F : {1.8,2.8,4.,8.,16.})
    {
        Lens.Mm=Mm;
        Lens.FStop=F;
        const double Join=Mm*.1*(1.+std::log(Optics::FineRatio)*Mm/(F*.015));
        for (double Cm : {30.,30.01,60.,184.1,291.5,Join*.99,Join,Join*1.01,6648.8,1000000.})
        for (int Direction : {-1,1})
        {
            if (Cm<30.) continue;
            Lens.FocusCm=Cm;
            const auto Limits=Lens.FocusRange();
            Lens.FineFocus(Direction);
            const double To=Lens.FocusCm;
            assert(Lens.Valid() && (To-Cm)*Direction>=0.);
            assert(To>Limits.NearCm && (!Limits.FarCm || To<Limits.FarCm));
            assert(To<=Cm*Optics::FineRatio+1.e-7 && To>=Cm/Optics::FineRatio-1.e-7);
            if (To>30. && To<1000000.)
            {
                assert(To!=Cm);
                Lens.FineFocus(-Direction);
                assert(std::abs(Lens.FocusCm-Cm)<1.e-7);
            }
        }
        for (int Hz : {24,60,144})
        {
            Lens.FocusCm=Join*1.1;
            auto Held=Lens;
            Lens.FineFocus(-9.);
            for (int I=0;I<Hz;++I) Held.FineFocus(-9./Hz);
            assert(std::abs(Held.FocusCm-Lens.FocusCm)<1.e-7);
        }
    }
    Lens.Mm=99.; Lens.FStop=4.; Lens.FocusCm=6648.8;
    Lens.FineFocus(-1.);
    assert(std::abs(Lens.FocusCm-6648.8/1.025)<1.e-7);
    Lens.Mm=200.; Lens.FStop=1.8; Lens.FocusCm=184.1;
    assert(Lens.FocusCm/1.025<Lens.FocusRange().NearCm);
    const double OldNear=Lens.FocusRange().NearCm;
    Lens.FineFocus(-1.);
    assert(OldNear<Lens.FocusCm && Lens.FocusCm<184.1);
    Lens.FocusCm=std::numeric_limits<double>::quiet_NaN();
    assert(!Lens.Valid());
}
#endif
