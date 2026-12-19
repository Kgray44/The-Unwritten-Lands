// Source-only relief and recruitment survey. Same replay includes as SeepageStand.cpp.
// WITH_EDITOR=0, BIOSPHERE_RIDGE + BIOSPHERE_MARGIN. No actors or placement writes.
#include "../Biosphere/WoodlandFixture.h"

namespace F=Verdant::Wildwood;

static bool Approach(double x,double y)
{
    return x*x+y*y<45. || (x>0. && x<68. && y> -3.55 && y<3.55) ||
           (x>43. && x<61. && y>0. && y<7.);
}

// Conservative upper scale in each family, both halves of every touched cell.
// This is a terrain preference survey. A real root still needs Grow and Core's masks.
static double MaxGrade(const V::World& w,double x,double y,double r)
{
    double result=0.;
    for (int v=int(std::floor((y-r)/4.));v<=int(std::floor((y+r)/4.));++v)
    for (int u=int(std::floor((x-r)/4.));u<=int(std::floor((x+r)/4.));++u)
    {
        const int k=V::Index(u+128,v+128);
        const double a=w.HeightCm(k),b=w.HeightCm(k+1),c=w.HeightCm(k+257),d=w.HeightCm(k+258);
        if (x+y-2.*r<=4.*(u+v+1)) result=std::max(result,std::hypot(b-a,c-a));
        if (x+y+2.*r>=4.*(u+v+1)) result=std::max(result,std::hypot(b-d,c-d));
    }
    return .0025*result;
}

static void Survey(std::FILE* file,const V::World& w,unsigned digest,std::uint64_t identity)
{
    assert(w.Valid() && w.Digest==digest);
    const WoodlandFixture stock(w);
    assert(stock.Identity==identity);
    std::map<WoodlandFixture::Cell,std::vector<W::Stem>> trees;
    std::map<std::uint64_t,unsigned> accepted;
    for (const auto& p:stock.Parents)
    {
        trees[WoodlandFixture::KeyAt(p.X,p.Y)].push_back(p);
        assert(accepted.emplace(p.Id,p.Form).second);
    }
    const auto emit=[&](int i,int j,int half,double x,double y)
    {
        const auto s=*w.At(x,y);
        if (s.ElevationM<=0.) return;
        const double grade=std::tan(s.SlopeRad);
        const auto h=F::Habitat(w.Field,x,y,s.ElevationM,grade,s.Moisture);
        const auto [u,v]=WoodlandFixture::KeyAt(x,y);
        double distance=16.,edge=11.;
        unsigned form=0;
        for (int b=v-1;b<=v+1;++b)
        for (int a=u-1;a<=u+1;++a)
            if (auto it=trees.find({a,b});it!=trees.end())
                for (const auto& p:it->second)
                {
                    const double d=std::hypot(p.X-x,p.Y-y);
                    distance=std::min(distance,d);
                    edge=std::min(edge,d-Art::Find(p.Form)->CrownM*p.Scale);
                }
        const bool dry=s.ElevationM>=2.9 && s.ElevationM<=89. && s.ChannelM>=13. && s.CoastM>=5.;
        const bool site=dry && !Approach(x,y) && s.NormalZ>=.97;
        const auto& spruce=*Art::Find(101);
        const auto& birch=*Art::Find(302);
        const auto& maple=*Art::Find(202);
        const double r=spruce.RootM*spruce.MaxScale,t=birch.RootM*birch.MaxScale;
        const double small=site?MaxGrade(w,x,y,t):1.,large=site?MaxGrade(w,x,y,r):1.;
        const bool clear=site && stock.Clear(x,y,r);
        const bool fir=clear && large<=spruce.ReliefM/spruce.RootM;
        const bool lantern=clear && small<=birch.ReliefM/birch.RootM;
        const bool sugar=clear && small<=maple.ReliefM/maple.RootM;
        const bool odds=half<0 && Coast::Unit(w.Field.Seed,i,j,14137)<
            .64f*(.138+1.56*h.Woods+.29*h.Meadow)*(1.-.77*s.Bedrock);
        bool rival=false;
        if (half<0)
        {
            const auto id=(std::uint64_t(w.Field.Seed)<<32)|(std::uint64_t(j+F::Limit+1)<<16)|std::uint64_t(i+F::Limit+1);
            const auto it=accepted.find(id);
            if (it!=accepted.end()) form=it->second;
            const auto p=F::Scatter(w.Field.Seed,i,j);
            for (int b=j-1;b<=j+1;++b)
            for (int a=i-1;a<=i+1;++a)
            {
                const auto q=F::Scatter(w.Field.Seed,a,b);
                rival|=(x-q.X)*(x-q.X)+(y-q.Y)*(y-q.Y)<5.76+2.65*(1.-h.Woods) &&
                    (p.Priority<q.Priority || (p.Priority==q.Priority && (b<j || (b==j && a<i))));
            }
            assert(!form || (site && odds && !rival && distance<1.e-8));
        }
        const double data[]={double(i),double(j),double(half),x,y,s.ElevationM,grade,s.Moisture,s.Soil,s.Bedrock,
            s.Exposure,s.SedimentM,s.TalusM,s.CurvaturePerM,s.AreaM2,s.CoastM,s.ChannelM,h.Woods,h.Meadow,
            distance,edge,double(dry),double(site),double(clear),double(fir),double(lantern),double(sugar),
            double(odds),double(rival),double(form),s.NormalX,s.NormalY};
        static_assert(std::size(data)==32);
        float row[32];
        for (int a=0;a<32;++a) row[a]=float(data[a]);
        assert(std::fwrite(row,sizeof(row),1,file)==1);
    };
    // 8 square metres per 4 m face centroid. All positive land inside scatter extent.
    for (int j=-118;j<118;++j)
    for (int i=-118;i<118;++i)
        for(int h=0;h<2;++h) emit(i,j,h,4.*(i+(1.+h)/3.),4.*(j+(1.+h)/3.));
    for (int j=-F::Limit;j<F::Limit;++j)
    for (int i=-F::Limit;i<F::Limit;++i)
    {
        const auto p=F::Scatter(w.Field.Seed,i,j);
        emit(i,j,-1,p.X,p.Y);
    }
    std::printf("digest=%08x trees=%zu id=%llx\n",w.Digest,accepted.size(),static_cast<unsigned long long>(stock.Identity));
    float end[32]={};
    end[2]=-2.f;
    assert(std::fwrite(end,sizeof(end),1,file)==1);
}

int main(int argc,char** argv)
{
    assert(argc==2);
    std::FILE* file=nullptr;
    assert(!fopen_s(&file,argv[1],"wbx") && file);
    Survey(file,V::Drumlins::Generate({204,512.,84.}),0x845b1ddbu,0x6911f098e9386a2bull);
    Survey(file,V::Aretes::Generate({204,512.,84.}),0xcdc194a5u,0x128116e085d8e493ull);
    Survey(file,V::Corries::Generate({232,512.,84.}),0x996ef6ceu,0xb87cdc07da1d1bcbull);
    assert(std::fclose(file)==0);
}
