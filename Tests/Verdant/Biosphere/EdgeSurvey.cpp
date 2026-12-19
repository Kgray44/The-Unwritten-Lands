#include "InitialFloor.h"
#include "PassageAudit.h"
#include "Verdant/Biosphere/Thicket.h"
#include <fstream>
#include <iomanip>

static void Study(const W::World& world,const char* dest)
{
    InitialFloor s(world,true);
    RouteGaps trunks,combined;
    int bodies=0;
    std::ofstream poses(std::string(dest)+".trees.csv");
    poses<<std::setprecision(17)<<"Id,Form,X,Y,Z,Scale,Yaw\n";
    for (const auto& p:s.Parents)
    {
        poses<<p.Id<<','<<p.Form<<','<<p.X<<','<<p.Y<<','<<p.Z<<','<<p.Scale<<','<<p.Yaw<<'\n';
        const auto* art=Art::Find(p.Form);
        if (art->Intent!=Art::Collision::ExistingProxy) continue;
        const auto t=FRotator(0.,p.Yaw,0.).Vector();
        const double x=p.X+p.Scale*(.04*t.X+.02*t.Y),y=p.Y+p.Scale*(.04*t.Y-.02*t.X);
        trunks.Add(x,y,p.Scale*art->TrunkRadiusM);
        combined.Add(x,y,p.Scale*art->TrunkRadiusM);
        ++bodies;
    }
    poses.close();
    assert(poses);
    for (const auto& rock:s.Stones) combined.Add(rock.X,rock.Y,rock.R);
    std::printf("physical=%d\n",bodies);
    trunks.Print("fresh trunks");
    combined.Print("with stone masks");
    std::map<unsigned,int> counts[2];
    std::set<std::pair<double,double>> used;
    std::ofstream out(dest);
    out<<std::setprecision(17)<<"Early,Code,X,Y,Z,Size,Tall,Nx,Ny,Nz,Hx,Hy\n";
    for (std::size_t k=0;k<s.Captured.size();++k)
    {
        const auto& p=s.Captured[k];
        assert(used.emplace(p.X,p.Y).second);
        const int late=k>=s.EarlyVale;
        ++counts[late][p.Code];
        if (p.Code!=502 && p.Code!=506 && p.Code!=509) continue;
        out<<1-late<<','<<p.Code<<','<<p.X<<','<<p.Y<<','<<p.Z<<','<<p.Size<<','<<p.Tall<<','
           <<p.Up.X<<','<<p.Up.Y<<','<<p.Up.Z<<','<<p.Bearing.X<<','<<p.Bearing.Y<<'\n';
    }
    out.close();
    assert(out);
    for (unsigned k=501;k<=518;++k)
        assert(counts[0][k]+counts[1][k]==s.ValePlants[k-501].Num());
    std::printf("first=%zu remaining=%zu",s.EarlyVale,s.Captured.size()-s.EarlyVale);
    for (unsigned k:{502u,506u,509u}) std::printf(" %u=%d+%d",k,counts[0][k],counts[1][k]);
    std::printf("\n");
    if (world.Field.Seed==232)
    {
        W::Canopy trees;
        W::Regeneration prior;
        W::Thicket brush;
        for (const auto& p:s.Parents) assert(trees.Add(p));
        assert(trees.Freeze(world) && prior.Begin(trees,world,1,s.Prior.size()));
        for (const auto& p:s.Prior) assert(prior.Keep(p.X,p.Y,p.R));
        while (!prior.Ready()) assert(prior.Step(trees,world,1,16));
        assert(brush.Begin(trees,world,1,prior));
        while (!brush.Ready()) assert(brush.Step(trees,world,1,prior,16));
        for (auto rows:{prior.Resolve(trees,world,1),brush.Resolve(trees,world,1,prior)})
        {
            assert(rows);
            std::size_t n=0;
            std::uint64_t hash=14695981039346656037ull;
            for (const auto& p:*rows)
            {
                const auto z=s.Ground(p.X,p.Y);
                if (!s.Clear(p.X,p.Y,p.RadiusM) || s.Floodplain(p.X,p.Y,z) ||
                    !W::DryContact(world,p,z,true)) continue;
                ++n;
                hash=((hash^p.Id)*1099511628211ull^p.Code)*1099511628211ull;
            }
            std::printf("screened=%zu/%zu digest=%016llx\n",n,rows->size(),hash);
        }
    }
}

int main()
{
#if __has_include("Verdant/Terra/Corries.h")
    Study(V::Corries::Generate({232,512.,84.}),"CorriesEdge.csv");
#endif
    Study(V::Uplands::Generate({205,512.,84.}),"ShelfEdge.csv");
    Study(V::Uplands::Generate({222,512.,84.}),"GorgeEdge.csv");
}
