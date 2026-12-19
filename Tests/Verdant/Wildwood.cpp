#include "Verdant/Wildwood.h"
#include "Verdant/Journey.h"
#include "Verdant/Arbor/Broadleaf.h"
#include "Verdant/Terra/BoulderSupport.h"
#include "CoastObstacle.h"
#include <map>
#include <cstdio>
#include <cassert>
#ifdef NDEBUG
#error Needs assertions
#endif

int main(int argc,char**)
{
    namespace F=Verdant::Wildwood;
    auto world=Terra::Valley::Drumlins::Generate({204,512.,84.});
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
    // Atlas is an independent proposal view, never an input to the game.
    // UE checks actual mesh extents and fitted channel and shingle masks.
    if (argc>1)
    {
        for (int i=0;i<Terra::Valley::Count;++i) std::printf("%d%c",int(world.HeightCm(i)),i==66048 ? '\n':' ');
        struct Rock { double X,Y,Radius; };
        std::vector<Rock> stones;
        auto z=[&](int k){return world.HeightCm(k);};
        for (int j=-93;j<93;++j)
        for (int i=-93;i<93;++i)
        {
            Coast::StoneSite b;
            if (Coast::BoulderAt(world.Field,i,j,true,z,b) && Terra::Valley::BoulderSupported(8,b,z))
                stones.push_back({b.X,b.Y,1.8*std::max({b.Scale,b.ScaleY,b.ScaleZ})});
        }
        for (const auto& [id,p]:rows)
        {
            const double radius=Verdant::Arbor::Stand::Find(p.Form)->RootM*p.Scale;
            if (std::any_of(stones.begin(),stones.end(),[&](const auto& b){
                const double dx=p.X-b.X,dy=p.Y-b.Y;
                return dx*dx+dy*dy<(b.Radius+radius)*(b.Radius+radius);
            })) continue;
            std::printf("%llu %.3f %.3f %u\n",static_cast<unsigned long long>(id),p.X,p.Y,p.Form);
        }
    }
}
