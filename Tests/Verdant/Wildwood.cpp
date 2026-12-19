#include "Verdant/Wildwood.h"
#include "Verdant/Journey.h"
#include "Verdant/Arbor/Broadleaf.h"
#include <map>
#include <cstdio>
#include <cassert>
#ifdef NDEBUG
#error Needs assertions
#endif

int main()
{
    namespace F=Verdant::Wildwood;
    auto world=Terra::Valley::Uplands::Generate({204,512.,84.});
    assert(world.Valid() && world.Digest==Verdant::CoveSelection::Wildwood.Digest);
    std::map<unsigned,int> forms;
    std::map<std::uint64_t,F::Stem> rows;
    const auto dry=[](double,double,double){return true;};
    int near=0;
    for (int sign:{1,-1})
    {
        int count=0;
        for (int y=-F::Limit;y<F::Limit;++y)
        for (int x=-F::Limit;x<F::Limit;++x)
        {
            const int i=sign==1 ? x : -x-1,j=sign==1 ? y : -y-1;
            auto p=F::Grow(world,i,j,.64f,dry);
            if (!p) continue;
            ++count;
            if (sign<0)
            {
                auto a=rows.at(p->Id);
                assert(a.Form==p->Form && a.X==p->X && a.Y==p->Y && a.Z==p->Z &&
                       a.Scale==p->Scale && a.Yaw==p->Yaw);
                assert(!F::Grow(world,i,j,.64f,[](double,double,double){return false;}));
                continue;
            }
            assert(rows.emplace(p->Id,*p).second);
            const auto* m=Verdant::Arbor::Stand::CrownFor(p->Form,p->Id);
            ++forms[p->Form*4+(m?m->Slot:0u)];
            assert(std::hypot(p->X,p->Y)>6.);
            if (p->X>=0. && p->X<=56.6)
            {
                assert(std::abs(p->Y)>3.5);
                if (std::abs(p->Y)<24.) ++near;
            }
            for (int v=-1;v<=1;++v)
            for (int u=-1;u<=1;++u)
            {
                auto q=F::Grow(world,i+u,j+v,.64f,dry);
                assert(!q || q->Id==p->Id || std::hypot(q->X-p->X,q->Y-p->Y)>=2.4);
            }
        }
        assert(std::size_t(count)==rows.size());
    }
    std::printf("before obstacles trees=%zu near=%d models=%zu\n",rows.size(),near,forms.size());
    for (const auto& [k,n]:forms) std::printf("form %u/%u %d\n",k/4,k%4,n);
    assert(forms.size()==13 && near>=10);
}
