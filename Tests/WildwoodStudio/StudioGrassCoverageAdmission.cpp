#include "../../Source/UnwrittenLands/WildwoodStudio/GrassCoverageAdmission.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::Ecology::GrassCoverage;
int main()
{
    // Actual 77ea native dimensions and local raw glTF geometry audit. No far
    // LOD geometry measurement: none may become a claimed real far source.
    std::vector<Source> Stock{
        {0,.317009032,.326558828,.146688789,.0212689504,1.4,6422,true,true,false},
        {1,.284097433,.275739878,.169262618,.0183959671,1.4,4626,true,true,false},
        {2,.278791070,.255069882,.142347410,.0147989503,1.4,5945,true,true,false}};
    const Habitat Open{true,false,false,0.,.10,.995,.75,.04,3.,.95,.9};
    Patch P{3,-6,36.8,Open}; // actual 77ea eligible 5483m2/149 active tiles as a representative area, not an actual individual tile
    const Budget Near{256,256ull*6422};
    const auto F=Assess(P,Layer::Near,Near,Stock);
    assert(F.State==Decision::ImpossibleUnderBudget&&F.IdealMinimumInstances>256&&!F.ActualCoverageMeasured&&!F.AdmittedForProduction);
    assert(Assess(P,Layer::Far,Near,Stock).State==Decision::NoMeasuredSource);
    auto H=Open;H.Light=.55;assert(TargetFraction(H)==0.);H.Light=.65;const double A=TargetFraction(H);H.Light=.75;const double B=TargetFraction(H);H.Light=.9;assert(A>0.&&B>A&&TargetFraction(H)>B);
    H=Open;H.Wet=true;assert(TargetFraction(H)==0.);H=Open;H.Channel=true;assert(TargetFraction(H)==0.);H=Open;H.Rock=.56;assert(TargetFraction(H)==0.);
    H=Open;H.Slope=.39;assert(TargetFraction(H)<.02);H=Open;H.Patch=.31;assert(TargetFraction(H)<.01);
    H=Open;H.Moisture=.22;assert(TargetFraction(H)==0.);
    Source Unsafe=Stock[0];Unsafe.Scale=3.;assert(!Unsafe.Valid(Layer::Near));Unsafe=Stock[0];Unsafe.TopUnionM2=1.;assert(!Unsafe.Valid(Layer::Near));
    // Synthetic mathematical target source for engineering validation only.
    // A broad dense meadow mesh with independently proven far geometry could
    // be candidate-feasible; neither claim a real asset nor optical result.
    const std::vector<Source> Hypothetical{{7,.8,.8,.22,.30,1.,1100,true,true,true}};
    const auto G=Assess(P,Layer::Near,Near,Hypothetical);assert(G.State==Decision::PotentialRequiresActualPlacementAndRender&&!G.ActualCoverageMeasured&&!G.AdmittedForProduction);
    const auto Far=Assess(P,Layer::Far,Budget{96,96ull*1100},Hypothetical);assert(Far.State==Decision::PotentialRequiresActualPlacementAndRender);
    const auto Restricted=Assess(P,Layer::Near,Budget{256,5000},Hypothetical);assert(Restricted.State==Decision::ImpossibleUnderBudget);
    assert(Assess(P,Layer::Near,Budget{0,0},Stock).State==Decision::ImpossibleUnderBudget);
    std::printf("representative_eligible_m2=%.3f target_union_m2=%.3f existing_ideal_upper_m2=%.3f min_instances=%u min_source_triangles=%llu far_stock=NO_MEASURED_SOURCE hypothetical_only=1 optical_claim=0\n",P.EligibleAreaM2,F.TargetUnionM2,F.IdealUpperBoundM2,F.IdealMinimumInstances,static_cast<unsigned long long>(F.IdealMinimumTriangles));
}
