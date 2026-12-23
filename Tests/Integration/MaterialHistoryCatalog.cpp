#include "Integration/MaterialPractice.h"
#include <cstdio>
#define CHECK(C) do{if(!(C)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#C);return 1;}}while(false)
int main()
{
    using namespace Quartermaster;
    auto S=std::make_unique<FMaterialPracticeState>();
    const auto A=S->HistoryCatalog({},true);
    CHECK(A.Status==HistoryStatus::Complete&&A.Total==110&&A.Rows.size()==8);
    const auto Q=S->HistoryCatalog({.Material=71,.State=CatalogState::Available},true);
    CHECK(Q.Status==HistoryStatus::Complete&&Q.Total==10&&Q.Rows[0].Event.Item==200);
    const auto Last=S->HistoryCatalog({.Material=71,.Page=99},true);
    CHECK(Last.Page==1&&Last.Pages==2&&Last.Rows.size()==2&&Last.Rows.back().Event.Item==209);
    CHECK(S->HistoryCatalog({.State=CatalogState::Protected},true).Total==1);
    CHECK(S->HistoryCatalog({.State=CatalogState::Reserved},true).Total==1);
    CHECK(S->HistoryCatalog({},false).Status==HistoryStatus::Denied);
    CHECK(!S->ChooseRecordedTwig({100,1000})&&!S->ChooseRecordedTwig({101,1001}));
    CHECK(!S->ChooseRecordedTwig({103,1002})&&!S->ChooseRecordedTwig({203,2003}));
    CHECK(S->Selected==142&&S->ChooseRecordedTwig({103,1003})&&S->Selected==103);
    CHECK(S->CanChooseRecordedFiber({203,2003})&&S->CanChooseRecordedFiber({209,2009}));
    CHECK(!S->CanChooseRecordedFiber({203,2009})&&!S->CanChooseRecordedFiber({103,1003}));
    const auto BeforeBench=S->Encode();
    CHECK(!S->CraftAtFieldBench(false,false,{203,209})&&S->Encode()==BeforeBench);
    CHECK(S->CraftAtFieldBench(true,false,{203,209}));
    CHECK(!S->ChooseRecordedTwig({103,1003})&&!S->CanChooseRecordedFiber({203,2003}));
    const auto R=S->HistoryCatalog({.Source=4003},true);
    CHECK(R.Status==HistoryStatus::Complete&&R.Total==2);
    CHECK(R.Rows[0].Event.Item==103&&R.Rows[0].State==CatalogState::Historical);
    CHECK(R.Rows[1].Event.Item==800&&R.Rows[1].State==CatalogState::Historical);
    CHECK(R.Rows[1].Origins.size()==3&&R.Rows[1].Origins[0].Item==103);
    const auto F=S->HistoryCatalog({.Source=6009},true);
    CHECK(F.Total==2&&F.Rows[0].Event.Item==209&&F.Rows[1].Event.Item==800);
    // Two distinct twigs may come from the very same tree. An exact-member
    // lineage filter must never confuse their provenance or future products.
    auto SharedTree=std::make_unique<FMaterialPracticeState>(*S);
    SharedTree->Archive[4].NaturalSource=4003;
    CHECK(SharedTree->HistoryCatalog({.Source=4003},true).Total==3);
    const auto Exact=SharedTree->HistoryCatalog({.DescendantOf={103,1003}},true);
    CHECK(Exact.Status==HistoryStatus::Complete&&Exact.Total==2);
    CHECK(Exact.Rows[0].Event.Item==103&&Exact.Rows[1].Event.Item==800);
    const auto OtherTwig=SharedTree->HistoryCatalog({.DescendantOf={104,1004}},true);
    CHECK(OtherTwig.Status==HistoryStatus::Complete&&OtherTwig.Total==1&&OtherTwig.Rows[0].Event.Item==104);
    CHECK(SharedTree->HistoryCatalog({.Material=80,.DescendantOf={103,1003}},true).Total==1);
    CHECK(SharedTree->HistoryCatalog({.DescendantOf={104,1003}},true).Status==HistoryStatus::Invalid);
    CHECK(SharedTree->HistoryCatalog({.DescendantOf={103,9999}},true).Status==HistoryStatus::Missing);
    CHECK(SharedTree->HistoryCatalog({.DescendantOf={103,0}},true).Status==HistoryStatus::Invalid);
    CHECK(SharedTree->HistoryCatalog({.DescendantOf={103,1003}},false).Status==HistoryStatus::Denied);
    const auto B=S->Encode();auto T=std::make_unique<FMaterialPracticeState>();
    CHECK(FMaterialPracticeState::Decode(B,*T));
    const auto Again=T->HistoryCatalog({.Source=6009},true);
    CHECK(Again==F);
    CHECK(T->HistoryCatalog({.DescendantOf={103,1003}},true)==S->HistoryCatalog({.DescendantOf={103,1003}},true));
    CHECK(T->HistoryCatalog({.Item=800,.Material=80},true).Total==1);
    CHECK(T->HistoryCatalog({.Item=999},true).Status==HistoryStatus::Complete&&T->HistoryCatalog({.Item=999},true).Total==0);
    auto Other=T->Twigs;Other.World=2;
    const std::array<const MemberStack*,1> WrongWorld{&Other};
    CHECK(QueryHistoryCatalog(1,{T->Archive.data(),T->Count},WrongWorld,{},true).Status==HistoryStatus::Invalid);
    Other=T->Twigs;Other.Id=12345;
    const std::array<const MemberStack*,2> Duplicate{&T->Twigs,&Other};
    CHECK(QueryHistoryCatalog(1,{T->Archive.data(),T->Count},Duplicate,{},true).Status==HistoryStatus::Invalid);
    Other.Members[0].Ref.History=9876543;
    const std::array<const MemberStack*,1> Missing{&Other};
    CHECK(QueryHistoryCatalog(1,{T->Archive.data(),T->Count},Missing,{},true).Status==HistoryStatus::Missing);
    CHECK(T->HistoryCatalog({.Page=123456789},true).Page==13);
    CHECK(T->HistoryCatalog({.State=static_cast<CatalogState>(255)},true).Status==HistoryStatus::Invalid);
    T->Archive[0].History=T->Archive[1].History;
    CHECK(T->HistoryCatalog({},true).Status==HistoryStatus::Invalid);
    std::puts("Material catalog: exact mixed inventory, source-to-output lookup, rights, page clamp, historical status and restart pass.");
}
