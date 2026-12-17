#include "../Source/UnwrittenLands/CoastRill.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <utility>
#include <vector>

using Key=std::pair<int,int>;
struct Mesh
{
    std::map<Key,int> index;
    std::vector<std::array<int,3>> nodes,faces;
    int lookups=0;

    int node(int x,int y,int owner,bool shared)
    {
        const int id=int(nodes.size());
        if (shared)
        {
            ++lookups;
            auto [entry,added]=index.emplace(Key{x,y},id);
            if (!added) return entry->second;
        }
        nodes.push_back({x,y,owner});
        return id;
    }
    void quad(int i,int j,int owner)
    {
        const int a=node(i,j,owner,true),b=node(i+1,j,owner,true);
        const int c=node(i,j+1,owner,true),e=node(i+1,j+1,owner,true);
        faces.push_back({a,c,b});
        faces.push_back({b,c,e});
    }
};

int main()
{
    // A hole, a diagonal join, a turn and a disconnected patch. Each
    // patch has a distinct owner so even equal-position swaps are visible.
    constexpr Key cells[]={{-2,-2},{-1,-2},{0,-2},{-2,-1},{0,-1},
                           {-2,0},{-1,0},{0,0},{1,1},{2,1},{2,2},{127,127}};
    for (int d=8;d<=32;++d)
    {
        Mesh control,trial;
        std::vector<int> ids((d+1)*(d+1),-1);
        int owner=0;
        for (const auto& [x,y] : cells)
        {
            ++owner;
            for (int j=y*d;j<(y+1)*d;++j)
            for (int i=x*d;i<(x+1)*d;++i) control.quad(i,j,owner);
            Coast::RillPatch(x,y,d,ids.data(),owner,
                [&](int i,int j,int reach,bool shared){return trial.node(i,j,reach,shared);},
                [&](int a,int b,int c){trial.faces.push_back({a,b,c});});
        }
        assert(control.nodes==trial.nodes && control.faces==trial.faces);
        assert(trial.lookups==4*d*owner && control.lookups==trial.lookups*d);
        // Every possible coarse stitch must still find its original ID.
        for (const auto& [key,id] : control.index)
        {
            if (key.first%d==0 || key.second%d==0) assert(trial.index.at(key)==id);
            else assert(!trial.index.count(key));
        }
    }
    std::puts("PASS all 25 creek resolutions, ordered vertices, owners, faces and perimeter IDs");
}
