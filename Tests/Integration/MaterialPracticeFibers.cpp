#include "Integration/MaterialPractice.h"
#include <cstdio>
#define CHECK(C) do {if(!(C)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#C);return 1;}}while(false)
int main(){
    auto A=std::make_unique<FMaterialPracticeState>();
    A->Selected=142;
    CHECK(!A->Craft(false,{200,200}));
    CHECK(!A->Craft(false,{200,999}));
    CHECK(A->Next==0&&A->Twigs.Count==100&&A->Fiber.Count==10);
    CHECK(A->Craft(false,{209,203}));
    CHECK(A->Latest.Parents[0].Item==142&&A->Latest.Parents[1].Item==203&&A->Latest.Parents[2].Item==209);
    CHECK(A->Twigs.Count==99&&A->Fiber.Count==8);
    CHECK(!A->Craft(true,{209,202}));
    CHECK(A->Next==1);
    CHECK(A->Craft(true,{201,204}));
    auto B=std::make_unique<FMaterialPracticeState>();
    const auto Bytes=A->Encode();
    CHECK(!Bytes.empty()&&FMaterialPracticeState::Decode(Bytes,*B));
    CHECK(A->Twigs==B->Twigs&&A->Fiber==B->Fiber&&A->Archive==B->Archive&&A->Seed==B->Seed);
    CHECK(B->Latest.Parents[1].Item==201&&B->Latest.Parents[2].Item==204);
    auto Trace=B->TraceSource(209);
    CHECK(Trace.Status==Quartermaster::HistoryStatus::Complete&&Trace.Events.back().Item==800);
    auto Legacy=std::make_unique<FMaterialPracticeState>();
    CHECK(Legacy->Craft(false)&&Legacy->Craft(true));
    auto Old=Legacy->Encode();Old[3]=0x31;
    CHECK(FMaterialPracticeState::Decode(Old,*B)&&B->Archive==Legacy->Archive);
    std::puts("Exact hand-selected fiber and twig, random twig with chosen fibers, stale and duplicate refusal, backward journal and reverse lineage passed.");
}
