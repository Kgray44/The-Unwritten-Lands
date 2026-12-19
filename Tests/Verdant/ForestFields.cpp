// Compare all three channels at exact grid points, fine river strips and seams.
#include "Verdant/ForestFields.h"
#include "Verdant/Aesthetica/Catchment.h"
#include "Verdant/ValleyGrid.h"
#include "Verdant/Journey.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>

struct Pair { double X,Y; };
struct Array : std::vector<Pair>
{
    int Num() const { return int(size()); }
    void Reset() { clear(); }
    void Reserve(int n) { reserve(n); }
    void Emplace(double x,double y) { push_back({x,y}); }
};
int main()
{
    namespace J=Verdant::CoveSelection;
    namespace V=Terra::Valley;
    using Clock=std::chrono::steady_clock;
    for (auto Entry:{J::Wildwood,J::Corrie,J::Ridge})
    {
        auto W=J::ForestFor({Entry.Seed,512.,84.},Entry.Digest);
        assert(W.Valid() && W.Digest==Entry.Digest);
        Array P,A,B,C,X,Y,Z;
        for (int k=0;k<V::Count;++k) P.Emplace(V::X(k)*100.,V::Y(k)*100.);
        for (int k=0;k<W.Course.Count;++k)
        {
            int id=W.Course.Points[k].Index;
            for (int i=-16;i<=16;++i) for (int j=-16;j<=16;++j)
                P.Emplace(std::clamp(V::X(id)*100.+25*i,-51200.,51200.),
                          std::clamp(V::Y(id)*100.+25*j,-51200.,51200.));
        }
        X.resize(P.size()); Y.resize(P.size()); Z.resize(P.size());
        auto start=Clock::now();
        assert(Verdant::FillValleyFields(W,P,A,B));
        assert(Verdant::Aesthetica::FillCatchment(W,P,C,Verdant::Wildwood::Habitat));
        auto split=Clock::now();
        for (int lane=7;lane>=0;--lane)
        {
            const int first=lane*P.Num()/8,last=(lane+1)*P.Num()/8;
            assert(Verdant::ForestFields::Paint(W,P.data()+first,last-first,
                X.data()+first,Y.data()+first,Z.data()+first));
        }
        auto end=Clock::now();
        auto equal=[&](const Array& a,const Array& b){
            assert(a.size()==P.size() && !std::memcmp(a.data(),b.data(),a.size()*sizeof(Pair)));};
        equal(A,X); equal(B,Y); equal(C,Z);
        auto rejected=[&](){assert(!Verdant::ForestFields::Paint(W,P.data(),1,X.data(),Y.data(),Z.data()));};
        P.front()={51201.,0.}; rejected();
        P.front()={0.,-51201.}; rejected();
        P.front()={0.,0.};
        W.Nodes[V::Index(128,128)].Moisture=1.1f; rejected();
        W.Digest=0; rejected();
        std::printf("%08x %d exact sites, sequential reference %.3f vs paint %.3f ms\n",
            Entry.Digest,P.Num(),std::chrono::duration<double,std::milli>(split-start).count(),
            std::chrono::duration<double,std::milli>(end-split).count());
    }
}
