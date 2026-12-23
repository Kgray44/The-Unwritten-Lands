#include "CragProof.h"
template<class Generate,class Inspect>
static void Run(const Generate& make,const Inspect& inspectRiver,unsigned signature)
{
    const Coast::Field f{204,512.,84.};
    const auto first=Clock::now();
    const auto base=V::Drumlins::Generate(f);
    const double baseMs=Elapsed(first);
    const auto start=Clock::now();
    const auto w=make(f);
    const double ms=Elapsed(start);
    assert(base.Digest==0x845b1ddbu && w.Valid() && w.Digest==signature);
    TerrainCheck::River control(base),study(w);
    auto& r=study.Course;
    auto& q=study.Budget;
    assert(U::Inspect(f,8,base,control.Course,control.Budget));
    const auto gate=Clock::now();
    auto pass=inspectRiver(f,8,w,r,q);
    const double inspect=Elapsed(gate);
    assert(pass && !U::Inspect(f,8,w,r,q) && !inspectRiver(f,8,base,r,q));
    std::printf("digest=%08x gen=%.3f/%.3f fit=%.3f/%.3f check=%.3f signed=%.8g sea=%.2f\n",
        w.Digest,baseMs,ms,control.FitMs,study.FitMs,inspect,pass->MaxFluxErrorM3s,Waterline(w));
    assert(!inspectRiver(f,7,w,r,q));
    auto bad=q;
    bad.Gains[477]*=1.2;
    assert(!inspectRiver(f,8,w,r,bad));
    const double top=study.Rocks.back().Top;
    study.Rocks.back().Top+=.02;
    assert(!inspectRiver(f,8,w,r,q));
    study.Rocks.back().Top=top;
    assert(inspectRiver(f,8,w,r,q));
    control.Stock(base); study.Stock(w);
    TerrainCheck::CompareCreek(control,study);
    TerrainCheck::CompareLand(base,w);
    for (const auto& site:study.Sites)
    {
        const double burial=Seated(w,r,site);
        std::printf("retained %.4f,%.4f rim=%.5f\n",site.X,site.Y,burial);
        assert(burial>.015);
    }
    for (double x:{17.,32.,43.5})
    {
        TerrainCheck::ReadProfile(base,x,false);
        TerrainCheck::ReadProfile(w,x,false);
    }
    Fields(w); Seams(w);
    assert(Verdant::FValleyGrid::Prepare(f,w)->Digest()==w.Digest && make(f).Nodes==w.Nodes);
    assert(!make({204,512.,85.}).Valid());

}
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    namespace C=V::Crags;
    namespace S=V::Spurs;
    Run(C::Generate,C::Inspect,C::Signature);
    Run(S::Generate,S::Inspect,S::Signature);
    std::puts("PASS Crags and Spurs, signed creek, dry terrain, sightlines and baseline");
}
