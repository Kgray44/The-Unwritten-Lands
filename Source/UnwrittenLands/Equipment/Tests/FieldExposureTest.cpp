#if !defined(UE_BUILD_DEVELOPMENT)
#include "../FieldExposure.h"
#include "../FieldSampleSlot.h"
#include <cassert>
#include <limits>
#include <thread>
#include <barrier>

namespace FieldKit
{
struct ExposureTest
{
    static void TransferCheck()
    {
        const auto& Table=TimedExposure::Curve();
        auto Check=[&](float Value)
        {
            const auto Reference=std::upper_bound(Table.Boundary,Table.Boundary+255,Value);
            assert(Table.Encode(Value)==Reference-Table.Boundary);
        };
        for (float V : Table.Boundary)
        {
            Check(std::nextafter(V,0.f));
            Check(V);
            Check(std::nextafter(V,1.f));
        }
        for (int I=0; I<=4096; ++I) Check(float(I)/4096);
        uint32_t State=7;
        for (int I=0; I<1014*550*3; ++I)
        {
            State=State*1664525u+1013904223u;
            Check(float(State>>8)/16777216.f);
        }
    }
};
}

int main()
{
    FieldKit::ExposureTest::TransferCheck();
    using Exposure=FieldKit::TimedExposure;
    using Result=Exposure::Result;
    using Slot=FieldKit::SampleSlot;
    {
        // Simulate an odd-width surface with a 64-pixel row alignment.
        constexpr int W=1014,H=17,Pitch=1024;
        std::vector<uint32_t> Mapped(Pitch*H,0xffdeadde),Pixels(W*H);
        for (int Y=0;Y<H;++Y)
            for (int X=0;X<W;++X) Mapped[Y*Pitch+X]=Y*W+X;
        auto Copy=[&](int Stride,int Rows,int Bytes)
        {
            return Slot::CopyRows(Mapped.data(),Stride,Rows,W,H,Pixels.data(),Bytes);
        };
        assert(!Copy(W-1,H,W*H*4) && !Copy(Pitch,H-1,W*H*4));
        assert(!Copy(Pitch,H,W*H*4-1) && !Copy(8193,H,W*H*4));
        assert(Copy(Pitch,H,W*H*4));
        for (unsigned I=0;I<Pixels.size();++I) assert(Pixels[I]==I);
    }
    {
        // The render command can publish at the same instant as a game
        // thread cancellation. It must never resurrect the invalidated job.
        constexpr int Runs=512;
        Slot Slots[Runs];
        std::barrier Gate(2);
        std::thread Render([&]
        {
            for (auto& Item : Slots)
            {
                Gate.arrive_and_wait();
                Item.Publish();
                Gate.arrive_and_wait();
            }
        });
        for (auto& Item : Slots)
        {
            assert(Item.Begin(.25) && Item.Defer() && Item.Check());
            Gate.arrive_and_wait();
            Item.Close();
            Gate.arrive_and_wait();
            assert(Item.Status()==Slot::Phase::Closed && !Item.Take() && !Item.Begin(.5));
        }
        Render.join();
    }
    {
        Slot Shutter;
        assert(Shutter.Begin(12.99) && !Shutter.ShutterClosed(3.,10.));
        assert(Shutter.Defer() && Shutter.Check() && Shutter.Publish() && Shutter.Take());
        // Immediately turning at the endpoint must not discard the last
        // submitted frame even when the GPU delivers it several ticks later.
        assert(Shutter.Begin(13.) && Shutter.ShutterClosed(3.,10.));
        assert(Shutter.Defer() && Shutter.ShutterClosed(3.,10.));
        assert(Shutter.Check() && Shutter.Publish() && Shutter.ShutterClosed(3.,10.));
        Shutter.Close();
        assert(!Shutter.Take() && !Shutter.ShutterClosed(3.,10.));
    }
    for (int CancelAt=0;CancelAt<5;++CancelAt)
    {
        Slot S;
        assert(!S.Begin(std::numeric_limits<double>::quiet_NaN()));
        assert(S.Begin(.25) && !S.Begin(.5) && !S.Check() && !S.Take());
        if (CancelAt>=1) assert(S.Defer());
        if (CancelAt>=2) assert(S.Check());
        if (CancelAt==3) assert(S.Publish());
        if (CancelAt==4) S.Reject();
        S.Close();
        S.Reject();
        assert(!S.Publish() && !S.Take() && !S.Defer() && !S.Begin(1.) && !S.Check());
        assert(S.Status()==Slot::Phase::Closed);
    }
    {
        // Vary delivery time, retaining the source clock for the optical
        // integration. Padding, retries and GPU delay cannot change exposure.
        Slot S;
        Exposure Deferred,Direct;
        assert(Deferred.Open(8,1,1,10.) && Direct.Open(8,1,1,10.));
        for (int I=0; I<=109; ++I)
        {
            const double Source=15.+I*.092;
            uint8_t Input[4]={uint8_t(I%2 ? 255 : 0),uint8_t(I),75,1};
            assert(S.Begin(Source));
            for (int N=0; N<1+I%4; ++N)
                assert(S.Defer() && !S.Publish() && !S.Take() && S.Check() && !S.Check());
            assert(S.Publish() && !S.Begin(Source+.05) && S.Take() && !S.Take());
            assert(S.RenderTime()==Source);
            assert(Deferred.Sample(8,S.RenderTime(),1,1,Input,4)==Direct.Sample(8,Source,1,1,Input,4));
        }
        uint8_t A[4]{},B[4]{};
        std::thread Worker([Film=std::move(Deferred),&A]() mutable {
            assert(!Film.Finish(9,A,4));
            assert(Film.Finish(8,A,4) && Film.Storage()==0);
        });
        assert(Direct.Finish(8,B,4));
        Worker.join();
        assert(std::equal(A,A+4,B) && A[2]==75 && A[3]==255);
    }
    Exposure Film;
    uint8_t Frame[256*4]{},Print[256*4]{};
    for (int I=0; I<256; ++I)
    {
        Frame[4*I]=uint8_t(I);
        Frame[4*I+1]=uint8_t(255-I);
    }
    assert(!Film.Open(0,256,1,10.) && !Film.Open(1,256,1,11.));
    assert(!Film.Open(1,1921,1080,10.) && !Film.Open(1,256,1,.000125));
    assert(Film.Open(1,256,1,10.) && !Film.Open(2,256,1,10.));
    // Fixed blue and green ramp. A moving red stripe alternates pixels.
    for (int I=0; I<=100; ++I)
    {
        for (int X=0; X<256; ++X) Frame[4*X+2]=((X+I)%2) ? 255 : 0;
        const auto State=Film.Sample(1,15.+.1*I,256,1,Frame,sizeof Frame);
        assert(State==(I==100 ? Result::Complete : Result::Pending));
    }
    assert(Film.Samples()==101 && Film.Storage()==4096);
    assert(!Film.Finish(2,Print,sizeof Print) && !Film.Finish(1,Print,sizeof Print-4));
    assert(Film.Finish(1,Print,sizeof Print) && !Film.Active() && Film.Storage()==0);
    for (int I=0; I<256; ++I)
    {
        assert(Print[I*4]==I && Print[I*4+1]==255-I);
        assert(Print[I*4+2]==188 && Print[I*4+3]==255);
    }
    uint8_t Dark[4]{},Bright[4]={255,255,255,255};
    // Uneven times. A white pulse ramps from .1 to .3 then falls to zero
    // at .4. The next ramp is cut halfway at .5. Area .175 over .5 s.
    assert(Film.Open(2,1,1,.5));
    auto Add=[&](double T,bool White) { return Film.Sample(2,T,1,1,White?Bright:Dark,4); };
    assert(Add(0.,false)==Result::Pending && Add(.1,false)==Result::Pending);
    assert(Add(.3,true)==Result::Pending && Add(.4,false)==Result::Pending);
    assert(Add(.6,true)==Result::Complete && Film.Finish(2,Print,4));
    assert(Print[0]==160);
    assert(Film.Open(2,1,1,10.) && Add(0.,true)==Result::Pending);
    Film.Cancel(1);
    assert(Film.Sample(1,.1,1,1,Dark,4)==Result::Rejected && Film.Samples()==1);
    assert(Add(.21,true)==Result::Rejected && !Film.Active() && !Film.Storage());
    assert(Film.Open(2,1,1,.5) && Add(.2,true)==Result::Pending);
    assert(Add(.2,true)==Result::Rejected && !Film.Active());
    assert(Film.Open(2,1,1,10.));
    assert(Add(std::numeric_limits<double>::quiet_NaN(),true)==Result::Rejected);
    assert(Film.Open(2,1,1,10.));
    for (int I=0; I<Exposure::MaxFrames; ++I) assert(Add(.01*I,true)==Result::Pending);
    assert(Add(3.,true)==Result::Rejected && !Film.Active());
    assert(Film.Open(3,1,1,10.));
    Film.Cancel(3);
    Film.Cancel(3);
    assert(!Film.Storage() && !Film.Finish(3,Print,4));
}
#endif
