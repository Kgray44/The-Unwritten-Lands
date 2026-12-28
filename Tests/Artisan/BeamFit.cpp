#include "../../Source/UnwrittenLands/Artisan/BeamFit.h"
#include <cassert>
#include <cstdio>
using namespace Artisan;
namespace Q=Quartermaster;

int main()
{
    TimberSurvey S;
    S.Wood={91,95,1,3780,80,80,11200,250000,true,{},2800};
    S.Origin={91,1000,95,69,1,14,1020,7,Q::HistoryKind::Gathered};
    S.Origin.Facts={Q::KnownMass|Q::KnownLength|Q::KnownMoisture|Q::KnownCondition,14000,3780,250000,930000};
    S.DefinitionRevision=3;S.ConditionPpm=930000;S.HeadLoss=50;
    const BeamPattern P{620,1,69,70,70,3,3240,80,80,4,250000,850000,1};
    const auto Mark=SuggestBeam(S,P);
    assert((Mark==CutMark{3240,false}));
    const auto Y=MeasureBeam(S,P,Mark);
    assert((Y.Fit==TimberFit::Ready && Y.Useful==3730 && Y.Beam==Q::Segment{50,3290} && Y.Offcut==Q::Segment{3294,3780}));
    assert((Y.Product==TimberMass{9600,2400} && Y.Spare==TimberMass{1440,360} && Y.Waste==TimberMass{160,40}));
    assert(Y.Product.Dry+Y.Spare.Dry+Y.Waste.Dry==S.Wood.DryGrams);
    assert(Y.Product.Water+Y.Spare.Water+Y.Waste.Water==WaterGrams(S.Wood));
    assert(LayOutOffcut(S,Y).Longest==486);
    auto Sliver=S;Sliver.TailLoss=489;
    assert(MeasureBeam(Sliver,P,Mark).Fit==TimberFit::Length);
    assert((SuggestBeam(Sliver,P)==CutMark{3241,false}));
    assert(!LayOutOffcut(Sliver,Y).Valid);
    assert(!(BeamFacts(100,{321,10},930000).Known&Q::KnownMoisture));
    auto Bad=S;Bad.Wood.Defects[0]={70,95,0,42};
    assert(MeasureBeam(Bad,P,Mark).Fit==TimberFit::Defect);
    assert(!LayOutOffcut(Bad,Y).Valid);
    const auto Tail=SuggestBeam(Bad,P);
    assert(Tail.FromTail);
    const auto TailY=MeasureBeam(Bad,P,Tail);
    assert(TailY.Fit==TimberFit::Ready && LayOutOffcut(Bad,TailY).Longest==441);
    const std::array<Q::Segment,2> Held{{{0,30},{220,270}}};
    assert(LayOutOffcut(Bad,TailY,Held).Longest==216);
    const std::array<Q::Segment,2> Overlap{{{0,100},{50,120}}};
    assert(!LayOutOffcut(Bad,TailY,Overlap).Valid);
    Bad=S;Bad.Wood.Defects[0]={3400,3510,0,25};Bad.Wood.Defects[1]={3292,3430,28,42};
    assert(LayOutOffcut(Bad,MeasureBeam(Bad,P,Mark)).Longest==270);
    auto Wrong=Y;Wrong.Offcut.Begin-=1;assert(!LayOutOffcut(S,Wrong).Valid);
    Wrong=Y;Wrong.Kerf=-1;assert(!LayOutOffcut(S,Wrong).Valid);
    Wrong=Y;Wrong.Useful++;assert(!LayOutOffcut(S,Wrong).Valid);
    Bad=S;Bad.Wood.InteriorKnown=false;assert(MeasureBeam(Bad,P,Mark).Fit==TimberFit::Inspect);
    auto Pattern=P;Pattern.MaxMoisturePpm=120000;assert(MeasureBeam(S,Pattern,Mark).Fit==TimberFit::Wet);
    Pattern=P;Pattern.Width=81;assert(MeasureBeam(S,Pattern,Mark).Fit==TimberFit::Section);
    Pattern=P;Pattern.MinimumConditionPpm=950000;assert(MeasureBeam(S,Pattern,Mark).Fit==TimberFit::Condition);
    assert(MeasureBeam(S,P,{3239,false}).Fit==TimberFit::Length);
    assert(MeasureBeam(S,P,{3242,false}).Fit==TimberFit::Length);
    Bad=S;Bad.Origin.Kind=static_cast<Q::HistoryKind>(6);assert(MeasureBeam(Bad,P,Mark).Fit==TimberFit::Invalid);
    std::puts("PASS surveyed 3240 mm beam, 486 mm remnant, 4 mm kerf, exact dry/water, 441/216/270 mm sound remnant, stale fit refused");
}
