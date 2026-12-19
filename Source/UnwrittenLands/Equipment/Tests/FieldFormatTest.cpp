#if !defined(UE_BUILD_DEVELOPMENT)
#include "../FieldFormat.h"
#include "../FieldMechanism.h"
#include "../FieldSubject.h"
#include <cassert>
#include <cstdio>
#include <array>
#include <utility>

int main()
{
    using namespace FieldKit;
    struct Rect {};
    struct Legacy { void RequestPhotograph(bool) { assert(false); } };
    struct Adapted
    {
        int Calls=0;
        void RequestPhotograph(bool Instrument,Rect) { assert(Instrument); ++Calls; }
    };
    static_assert(!SupportsPrintGate<Legacy,Rect>);
    static_assert(SupportsPrintGate<Adapted,Rect>);
    Legacy Stock;
    Adapted Current;
    RequestGate(Stock,Rect{});
    RequestGate(Current,Rect{});
    assert(Current.Calls==1);
    using Shape=PrintShape;
    assert(!PrintGate::Fit(Shape::Full,-1,1).Valid());
    assert(!PrintGate::Fit(Shape::Wide,15,9).Valid());
    assert(!PrintGate::Fit(Shape::Classic,8193,300).Valid());
    assert(!PrintGate::Fit(Shape::Square,4096,4096).Valid());
    assert(!PrintGate::Fit(Shape(5),1024,768).Valid());
    int Count=0;
    constexpr std::array<std::pair<int,int>,5> Ratios{{{0,0},{3,2},{4,3},{1,1},{16,9}}};
    for (int W=301;W<=3841;W+=59)
    for (int H=245;H<=2161;H+=47)
    {
        auto Form=Shape::Full;
        for (auto [A,B] : Ratios)
        {
            const auto Gate=PrintGate::Fit(Form,W,H);
            assert(Gate.Valid() && Gate.Left>=0 && Gate.Top>=0);
            const int X=W-2*Gate.Left-Gate.Width,Y=H-2*Gate.Top-Gate.Height;
            assert(X>=0 && X<=1 && Y>=0 && Y<=1);
            if (A)
            {
                assert(Gate.Width*B==Gate.Height*A);
                assert(Gate.Width+A>W || Gate.Height+B>H);
            }
            else assert(W==Gate.Width && H==Gate.Height);
            const double SX=double(Gate.Width)/W,SY=double(Gate.Height)/H;
            for (double Mm : {24.,50.,99.,125.,200.})
            {
                Optics Lens;
                Lens.Mm=Mm;
                const double Angle=Gate.Horizontal(Lens.Degrees(),W);
                const double Half=3.14159265358979323846/360.;
                assert(std::abs(std::tan(Angle*Half)-18.*SX/Mm)<1.e-9);
                for (auto Axis : {-1.,1.})
                {
                    const double U=Axis*SX/6.,V=Axis*Gate.Height/(6.*W);
                    const double Span=300.*36./Mm;
                    const auto Mark=SubjectRay::Project(300.,Span*U,-Span*V,8.,Mm,double(W)/H,true,SX,SY);
                    assert(Mark.Depth==300.);
                    const double Col=Gate.U(Mark.U,W)*Gate.Width+Gate.Width*.5;
                    const double Row=Gate.V(Mark.V,W,H)*Gate.Width+Gate.Height*.5;
                    assert(std::abs(Gate.Left+Col-W*(.5+U))<1.e-8);
                    assert(std::abs(Gate.Top+Row-(H*.5+W*V))<1.e-8);
                    assert(SubjectRay::Project(300.,Span*SX*.22,0.,8.,Mm,double(W)/H,true,SX,SY).Depth==0.);
                    assert(SubjectRay::Project(300.,0.,Span*Gate.Height/W*.22,8.,Mm,double(W)/H,true,SX,SY).Depth==0.);
                    ++Count;
                }
            }
            Form=NextShape(Form);
        }
        assert(Form==Shape::Full);
    }
    std::printf("PASS %d projections over five formats, with both controller signatures\n",Count);
}
#endif
