#include "../../Source/UnwrittenLands/Artisan/CanoeLines.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cmath>
using namespace Artisan;
namespace C=Artisan::Cradle;
int main()
{
    const Billet B{1,10,4,4600,1000,600,1380000,200000,true,{}};
    const auto L=C::FitTo(B);
    const auto Plain=C::Draw(B,L);
    assert(Plain.Why==C::Fault::None && Plain.Shape.Count==5 && C::Joined(Plain.Shape));
    assert(Plain.Cut.Status==FitStatus::Ready && Plain.Cut.DryHull+Plain.Cut.DryPaddle+Plain.Cut.DryRemnants==B.DryGrams);
    assert(Plain.Cut.WaterHull+Plain.Cut.WaterPaddle+Plain.Cut.WaterRemnants==WaterGrams(B));
    assert(Plain.Cut.PaddleBlank.Id==0); // geometry cannot allocate stock
    assert(std::abs(Plain.Cut.Hull.CenterM[0])<1.e-9);
    auto Taper=L; Taper.Bow=60; Taper.Stern=20;
    const auto Fair=C::Draw(B,Taper);
    assert(Fair.Why==C::Fault::None && Fair.Shape.Count==7 && C::Joined(Fair.Shape));
    assert(Fair.Shape.Parts[0].OuterWidthMm==450 && Fair.Shape.Parts[6].OuterWidthMm==530);
    assert(Fair.Cut.Hull.CenterM[0]>.03088 && Fair.Cut.Hull.CenterM[0]<.03089);
    assert(Fair.Cut.Hull.Kg<Plain.Cut.Hull.Kg && Fair.Cut.ExteriorM3<Plain.Cut.ExteriorM3);
    assert(Fair.Cut.DryHull+Fair.Cut.DryPaddle+Fair.Cut.DryRemnants==B.DryGrams);
    assert(Fair.Cut.WaterHull+Fair.Cut.WaterPaddle+Fair.Cut.WaterRemnants==WaterGrams(B));
    auto Seam=Plain.Shape;
    Seam.Parts[0].OuterWidthMm=Seam.Parts[1].HollowWidthMm+59;
    assert(!C::Joined(Seam)); ++Seam.Parts[0].OuterWidthMm; assert(C::Joined(Seam));
    auto Invalid=Plain.Shape; Invalid.Parts[0].LengthMm=-1; assert(!C::Joined(Invalid));
    Invalid=Plain.Shape; Invalid.Parts[1].HollowWidthMm=-1; assert(!C::Joined(Invalid));
    Invalid=Plain.Shape; Invalid.Parts[1].HollowDepthMm=0; assert(!C::Joined(Invalid));
    auto Cut=Taper; Cut.Stern=21; assert(C::Draw(B,Cut).Why==C::Fault::End);
    Cut=Taper; Cut.Stern=100; assert(C::Draw(B,Cut).Why==C::Fault::End);
    Cut=Taper; Cut.Stern=-10; assert(C::Draw(B,Cut).Why==C::Fault::End);
    Cut=L; Cut.Wall=5; assert(C::Draw(B,Cut).Why==C::Fault::Wall);
    Cut=L; Cut.Floor=5; assert(C::Draw(B,Cut).Why==C::Fault::Floor);
    Cut=L; Cut.Seat=50; assert(C::Draw(B,Cut).Why==C::Fault::Seat);
    Cut=L; Cut.Beam=900; assert(C::Draw(B,Cut).Why==C::Fault::Narrow);
    auto Unknown=B; Unknown.InteriorKnown=false; assert(C::Draw(Unknown,L).Why==C::Fault::Inspect);
    Unknown=B; Unknown.Defects[0]={5,15,5,30}; assert(C::Draw(Unknown,L).Why==C::Fault::Knot);
    assert(std::strstr(C::Note(static_cast<C::Fault>(99)),"Unknown"));
    std::printf("PASS 5/7 sections, taper COM %.6f m, mass %.3f -> %.3f kg, exact dry/water partitions, 59/60 mm joint and refusal limits\n",Fair.Cut.Hull.CenterM[0],Plain.Cut.Hull.Kg,Fair.Cut.Hull.Kg);
}
