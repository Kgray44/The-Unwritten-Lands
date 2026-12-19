// Dry contact study. Feed original Wildwood terrain and SM_BoulderFit
// transforms to StoneContact.py without touching the playable island.
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/StoneContact.h"
#include <Verdant/Terra/Drumlins.h>
#include <Verdant/Terra/Crags.h>
#include <Verdant/Terra/Spurs.h>
#include <Verdant/Terra/BoulderSupport.h>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>
#ifdef NDEBUG
#error Assertions required
#endif

int main()
{
    namespace A=Verdant::Aesthetica::Contact;
    namespace V=Terra::Valley;
    const Coast::Field F{204,512.,84.};
    for (unsigned Id:{0x845b1ddbu,0x3f4774a5u,0xe5254341u})
    {
        auto W=Id==0x845b1ddbu ? V::Drumlins::Generate(F) :
               Id==0x3f4774a5u ? V::Crags::Generate(F) : V::Spurs::Generate(F);
        assert(W.Valid() && W.Digest==Id);
        const auto Z=[&](int K){return W.HeightCm(K);};
        struct Point { struct { double X,Y,Z; } Position; struct { double X,Y; } UV1; };
        std::vector<Point> Points;
        std::vector<unsigned> Tri;
        for (unsigned K=0;K<V::Count;++K)
        {
            Points.push_back({{(K%257-128.)*400.,(K/257-128.)*400.,Z(K)},{0.,0.}});
            if (K%257<256 && K/257<256) Tri.insert(Tri.end(),{K,K+257,K+1,K+1,K+257,K+258});
        }
        using Grid=A::Grid;
        using Result=Grid::Result;
        using Clock=std::chrono::steady_clock;
        double Ms=0.,Peak=0.;
        int Calls=0;
        const auto Build=[&](Grid& G)
        {
            const int Count=int(Points.size()),Indices=int(Tri.size());
            assert(G.Begin(Count,Indices) && !G.Begin(Count,Indices));
            Result R=Result::More;
            do
            {
                assert(G.Pixels().empty());
                const auto Start=Clock::now();
                R=G.Next(W,Points,Tri,Count,Indices);
                const double Elapsed=std::chrono::duration<double,std::milli>(Clock::now()-Start).count();
                Ms+=Elapsed;
                Peak=std::max(Peak,Elapsed);
                ++Calls;
            } while (R==Result::More);
            return R;
        };
        Grid Original;
        assert(Build(Original)==Result::Complete);
        const auto& Rows=Original.Pixels();
        assert(Rows.size()==V::Count);
        std::vector<Coast::StoneSite> Sites;
        for (int j=-93;j<93;++j) for (int i=-93;i<93;++i)
        {
            Coast::StoneSite S;
            if (Coast::BoulderAt(F,i,j,true,Z,S) && V::BoulderSupported(8,S,Z))
                Sites.push_back(S);
        }
        std::fprintf(stderr,"%08x %zu supported. %zu bytes packed in %.4f ms, %d calls, peak %.4f ms.\n",
                     Id,Sites.size(),Rows.capacity()*sizeof(A::Pixel),Ms,Calls,Peak);
        std::printf("%08x %zu\n",Id,Sites.size());
        for (int K=0;K<V::Count;++K)
        {
            const auto& P=Rows[K];
            assert(int(P[0])+256*int(P[1])-32768==Z(K));
            assert(P[3]==0 || (Z(K)>280. && W.Nodes[K].ChannelM>33.));
            std::printf("%u %u %u %u\n",unsigned(P[0]),unsigned(P[1]),unsigned(P[2]),unsigned(P[3]));
        }
        for (const auto& S:Sites)
            std::printf("%.12f %.12f %.12f %.12f %.12f %.12f %.12f %.12f\n",
                S.X,S.Y,S.GroundCm,S.Scale,S.Yaw,S.Roll,S.ScaleY,S.ScaleZ);
        // Replace one full triangle with three fitted faces. Every corner of
        // the missing original must become ineligible even at full dry weight.
        unsigned K=0;
        while (K+258<V::Count && !(K%257<256 && Rows[K][3]==255 && Rows[K+1][3]==255 &&
                                  Rows[K+257][3]==255 && Rows[K+258][3]==255)) ++K;
        assert(K+258<V::Count);
        const unsigned Slot=(K-K/257)*6;
        assert(Tri[Slot]==K);
        Points.push_back(Points[K]);
        Tri[Slot]=V::Count;
        Tri.insert(Tri.end(),{K,K+257,V::Count,K,V::Count,K+1});
        Grid Fitted;
        assert(Build(Fitted)==Result::Complete);
        for (auto I:{K,K+257,K+1}) assert(Fitted.Pixels()[I][3]==0);
        assert(Fitted.Pixels()[K+258][3]==255);
        Points[K+258].Position.Z+=1.;
        Grid Moved;
        assert(Build(Moved)==Result::Complete && !Moved.Pixels()[K+258][3]);
        Points[K+258].Position.Z-=1.;
        Points[K+258].UV1.Y=.01;
        Grid Bank;
        assert(Build(Bank)==Result::Complete && !Bank.Pixels()[K+258][3]);
        Tri[Slot]+=1;
        Grid BadIndex;
        assert(Build(BadIndex)==Result::Invalid && BadIndex.Pixels().empty());
        Tri[Slot]-=1;
        Grid BadWorld;
        W.Nodes[V::Count/2].Moisture=std::numeric_limits<float>::quiet_NaN();
        assert(Build(BadWorld)==Result::Invalid && BadWorld.Pixels().empty());
    }
    return std::fflush(stdout)!=0;
}
