// Compile with the two include roots Tests/Verdant/Terra and
// Source/UnwrittenLands at 23f24561. Reuse Terra's verified floor, fitted
// bed and triangle walker. Do not run the separate terrain test suite here.
#if defined(_MSC_VER)
// The unused suite entry has main's implicit return only under its original name.
#pragma warning(push)
#pragma warning(disable:4716)
#endif
#define main TerraTestEntry
#include <Terrain.cpp>
#undef main
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
#include <filesystem>

namespace
{
using N=Terra::Ground::Direction;
struct Source
{
    N Normal;
    double Green,Blue;
};
Source Coarse(const V::World& w,int k)
{
    assert(k>=V::Width && k<V::Count-V::Width && k%V::Width && k%V::Width!=256);
    const double dx=.00125*(w.HeightCm(k+1)-w.HeightCm(k-1));
    const double dy=.00125*(w.HeightCm(k+V::Width)-w.HeightCm(k-V::Width));
    const auto n=N{-dx,-dy,1.}.Unit();
    const double x=V::X(k),y=V::Y(k),z=.01*w.HeightCm(k);
    assert(z>4.);
    const auto shore=Coast::LandformAt(w.Field,x,y,z);
    const float rock=float(std::max(Coast::Ramp(.06,.23,1.-n.Z),shore.Rock));
    const float water=float(.5*w.Field.Noise(x,y,52.,12)+.5);
    const auto channel=[&](float a,float b,float c){
        const float grass=a+(b-a)*water;
        return std::round(255.*(grass+(c-grass)*rock));};
    return {n,channel(.185f,.106f,.115f),channel(.066f,.038f,.100f)};
}
}

int main(int argc,char** argv)
{
    if (argc!=2 || std::filesystem::exists(argv[1])) return 2;
    const auto w=V::Corries::Generate({232,512.,84.});
    assert(w.Valid() && w.Digest==0x996ef6ceu);
    TerrainCheck::River fit(w);
    const S::Ticket empty{{{9,8,7,6},232,w.Digest,w.Producer,T::Revision,1,1,1,0,1,8,.9918332990},1,1,0};
    const S::Rights rights{{true,true,true},true,true,true};
    const auto proof=S::Survey::Capture(w,empty,fit.Course,fit.Budget);
    assert(proof);
    fit.Stock(w);
    Mesh m(w,fit);
    std::vector<S::Tile> tiles{{-4,-4,1}};
    for(int y=-1;y<=1;++y)
        for(int x=0;x<=2;++x) tiles.push_back({x,y,y==0 && x<2 ? 1:2});
    const auto built=proof->Stage<Vec>(w,empty,rights,tiles,std::span<const S::Box>{},fit.Course,m.Faces,m.P);
    assert(built && built->Identity.Layout==0x8d90676au && built->Floor.Stats().Shape==0x962f9de9u);
    const auto& key=built->Identity;
    const auto& floor=built->Floor;
    const auto p=floor.Positions();
    const auto f=floor.Indices();
    std::vector<Surface::Frame> frames(floor.Stats().Added);
    assert(floor.Frames(key,frames));
    const Station eye{{4771.8,346.3,932.86},20.55028,90.};
    std::map<int,Source> cache;
    auto sample=[&](int k){
        if (!cache.contains(k))
        {
            const auto b=*floor.Material(k);
            const auto a=Coarse(w,b.A),u=Coarse(w,b.B),v=Coarse(w,b.C);
            const auto n=size_t(k)<m.P.size()?a.Normal:frames[k-m.P.size()].Normal;
            cache.emplace(k,Source{n,std::round(b.Mix(a.Green,u.Green,v.Green)),
                                     std::round(b.Mix(a.Blue,u.Blue,v.Blue))});
        }
        return cache.at(k);
    };
    std::vector<std::array<float,11>> result;
    // P in metres and interpolated normal. Keep the geometric normal,
    // primitive slot and interpolated green-blue difference separate.
    for(int y=222;y<421;++y)
    for(int x=454;x<907;++x)
    {
        const auto h=eye.Hit(floor,key,eye.Direction(x+.5,y+.5));
        const int i=f[h.Slot],j=f[h.Slot+1],k=f[h.Slot+2];
        const auto a=sample(i),b=sample(j),c=sample(k);
        const T::Blend r{i,j,k,1.-h.U-h.V,h.U,h.V};
        const auto n=N{r.Mix(a.Normal.X,b.Normal.X,c.Normal.X),r.Mix(a.Normal.Y,b.Normal.Y,c.Normal.Y),
                       r.Mix(a.Normal.Z,b.Normal.Z,c.Normal.Z)}.Unit();
        const auto delta=r.Mix(a.Green-a.Blue,b.Green-b.Blue,c.Green-c.Blue);
        result.push_back({float(.01*r.Mix(p[i].X,p[j].X,p[k].X)),float(.01*r.Mix(p[i].Y,p[j].Y,p[k].Y)),
            float(.01*h.HeightCm),float(n.X),float(n.Y),float(n.Z),float(h.NX),float(h.NY),float(h.NZ),
            float(delta/255.),float(h.Slot)});
    }
    auto* out=std::fopen(argv[1],"wbx");
    if (!out) return 3;
    const auto count=std::fwrite(result.data(),sizeof(result[0]),result.size(),out);
    if (std::fclose(out) || count!=result.size()) return 4;
    std::printf("Headwall layout %08x shape %08x pixels %zu vertices %zu\n",key.Layout,
                floor.Stats().Shape,count,cache.size());
}
