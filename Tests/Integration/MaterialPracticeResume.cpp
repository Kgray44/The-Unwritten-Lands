#include "Integration/MaterialPractice.h"
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <cstring>
#define assert(expr) do { if (!(expr)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#expr); return 1; } } while(false)
#include <cstdio>
int main(int argc,char** argv){
    if(argc==3 && std::strcmp(argv[1],"--restore")==0){
        std::ifstream in(argv[2],std::ios::binary);std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        auto p=std::make_unique<FMaterialPracticeState>();assert(FMaterialPracticeState::Decode(bytes,*p));
        assert(p->Next==2 && p->Twigs.Count==98 && p->Fiber.Count==6 && p->Archive[110].Parents[0].Item==142);
        p->StepBasket(-1);assert(p->InspectBasket()&&p->InspectBasket()->Parents[0].Item==142);
        auto trace=Quartermaster::TraceOrigins(*p->InspectBasket(),{p->Archive.data(),p->Count},true);
        assert(trace.Status==Quartermaster::HistoryStatus::Complete && std::any_of(trace.Origins.begin(),trace.Origins.end(),[](const auto& H){return H.Item==142 && H.NaturalSource==4042;}));
        std::puts("Fresh process restored exact selected twig #142, original tree #4042, and remaining stock.");return 0;
    }
    auto ap=std::make_unique<FMaterialPracticeState>(); auto& a=*ap; a.Selected=142; assert(a.Craft(false));
    assert(a.Latest.Parents[0].Item==142);
    assert(a.Craft(true)); a.Step(1);
    auto bytes=a.Encode(); assert(!bytes.empty());
    if(argc==3 && std::strcmp(argv[1],"--save")==0){std::ofstream out(argv[2],std::ios::binary|std::ios::trunc);out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));out.close();assert(out);}
    auto bp=std::make_unique<FMaterialPracticeState>(); auto& b=*bp; assert(FMaterialPracticeState::Decode(bytes,b));
    assert(a.Twigs==b.Twigs && a.Fiber==b.Fiber && a.Latest==b.Latest && a.Archive==b.Archive);
    assert(a.Selected==b.Selected && a.Seed==b.Seed && a.Next==b.Next);
    auto trace=Quartermaster::TraceOrigins(b.Archive[110],{b.Archive.data(),b.Count},true);
    assert(trace.Status==Quartermaster::HistoryStatus::Complete && std::any_of(trace.Origins.begin(),trace.Origins.end(),[](const auto& H){return H.Item==142 && H.NaturalSource==4042;}));
    auto bad=bytes; bad.back()^=1; auto old=b.Latest; assert(!FMaterialPracticeState::Decode(bad,b)); assert(b.Latest==old);
    bad=bytes; bad.pop_back(); assert(!FMaterialPracticeState::Decode(bad,b));
    assert(b.Craft(true) && a.Craft(true) && a.Latest==b.Latest);
    while(a.Next<5)assert(a.Craft(true));assert(!a.Craft(true));
    auto full=a.Encode(); assert(FMaterialPracticeState::Decode(full,b)&&b.Twigs==a.Twigs&&b.Fiber==a.Fiber);
    std::puts("Material practice exact history survives round trip; corrupt/truncated input fails closed.");
}
