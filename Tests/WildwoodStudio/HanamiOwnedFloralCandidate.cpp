#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiOwnedFloralCandidate.h"
#include <cassert>
using namespace Unwritten::Hanami::OwnedFloral;
int main()
{
    assert(Catalog.size()==10);
    const auto* A=Find(Family::Yoshino,'A');const auto* C=Find(Family::Yoshino,'C');
    const auto* Rose=Find(Family::BeachRose,'A');const auto* Anemone=Find(Family::WoodAnemone,'D');
    const auto* Dandelion=Find(Family::Dandelion,'R');const auto* Lavender=Find(Family::Lavender,'H');
    assert(A&&C&&Rose&&Anemone&&Dandelion&&Lavender);
    assert(A->Next==Gate::ExistingMatureOwner&&C->CherryLineage&&!Rose->CherryLineage&&!Anemone->CherryLineage);
    assert(Anemone->Next==Gate::HardClosureRepair&&!Find(Family::Yoshino,'E')&&!Find(Family::Dandelion,'S'));
    NativeProof P;assert(!ReviewComplete(*Rose,P));P.AssetId=3;P.WidthM=1.;P.DepthM=1.;P.HeightM=1.;
    P.ExactOwnedBytes=P.HardClosure=P.AssembledBounds=P.ActualBranchRig=P.ActualRootSeat=P.ActualCollisionEnvelope=true;
    P.ActualWindRaster=P.ActualMaterialRaster=P.ActualHabit=P.ActualBlossomAppearance=true;
    assert(ReviewComplete(*Rose,P)&&!ReviewComplete(*C,P)&&!ReviewComplete(*A,P));
    P.ActualGrowthStage=true;assert(ReviewComplete(*C,P)&&!ReviewComplete(*A,P));
    P.ActualWindRaster=false;assert(!ReviewComplete(*Rose,P)&&!ReviewComplete(*C,P));
    P.ActualWindRaster=true;P.HardClosure=false;assert(!ReviewComplete(*Anemone,P));
    Habitat H;H.Valid=H.Dry=H.ExistingSeatReserved=H.ActualClearance=true;
    H.Canopy=.18;H.Moisture=.3;H.Exposure=.8;H.Stone=.1;H.Slope=.2;
    assert(HabitatReview(*Rose,H)&&HabitatReview(*Dandelion,H)&&HabitatReview(*Lavender,H)&&!HabitatReview(*Anemone,H));
    H.Canopy=.7;H.Moisture=.6;H.Exposure=.3;
    assert(HabitatReview(*Anemone,H)&&!HabitatReview(*Rose,H)&&!HabitatReview(*Lavender,H)&&!HabitatReview(*Dandelion,H));
    H.Dry=false;assert(!HabitatReview(*Anemone,H));H.Dry=true;H.ExistingSeatReserved=false;
    assert(!HabitatReview(*Anemone,H));
}
