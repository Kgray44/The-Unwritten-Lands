// Independent fixed-step wind, fold and contact check, in centimetres.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace ExplorerDrape;
// Count nonadjacent intersections of the actual free sheet. Shared
// vertex pairs are topological neighbors, not a loop through the back.
static int Crossings(const Cloth& cape)
{
    struct Face
    {
        int i,j,k;
        Point lo,hi;
    };
    Face triangles[2*(Cloth::W-1)*(Cloth::H-1)];
    const auto& p=cape.Position;
    int count=0;
    auto add=[&](int i,int j,int k)
    {
        Point lo=p[i],hi=p[i];
        for (int n : {j,k})
        {
            lo={std::min(lo.x,p[n].x),std::min(lo.y,p[n].y),std::min(lo.z,p[n].z)};
            hi={std::max(hi.x,p[n].x),std::max(hi.y,p[n].y),std::max(hi.z,p[n].z)};
        }
        triangles[count++]={i,j,k,lo,hi};
    };
    for (int k=Cloth::W;k<Cloth::N;++k)
    {
        if (k%Cloth::W==0) continue;
        add(k-Cloth::W-1,k-1,k-Cloth::W);
        add(k-Cloth::W,k-1,k);
    }
    auto cut=[&](const Face& a,const Face& b)
    {
        const Point e=p[a.j]-p[a.i],g=p[a.k]-p[a.i];
        auto pierce=[&](int from,int to)
        {
            const Point ray=p[to]-p[from],h=ray.Cross(g),d=p[from]-p[a.i];
            const float det=e.Dot(h);
            if (std::abs(det)<.00001f) return false;
            const float u=d.Dot(h)/det;
            if (u<0.f || u>1.f) return false;
            const Point q=d.Cross(e);
            const float v=ray.Dot(q)/det;
            if (v<0.f || u+v>1.f) return false;
            const float t=g.Dot(q)/det;
            return t>.00001f && t<.99999f;
        };
        return pierce(b.i,b.j) || pierce(b.j,b.k) || pierce(b.k,b.i);
    };
    int pairs=0;
    std::sort(triangles,triangles+count,[](const Face& a,const Face& b){return a.lo.z<b.lo.z;});
    for (int i=0;i<count;++i)
    {
        const auto& a=triangles[i];
        for (int j=i+1;j<count && triangles[j].lo.z<=a.hi.z;++j)
        {
            const auto& b=triangles[j];
            if (a.hi.x<b.lo.x || b.hi.x<a.lo.x || a.hi.y<b.lo.y || b.hi.y<a.lo.y) continue;
            auto shared=[&](int n){return n==b.i || n==b.j || n==b.k;};
            if (shared(a.i) || shared(a.j) || shared(a.k)) continue;
            if (cut(a,b) || cut(b,a)) ++pairs;
        }
    }
    return pairs;
}

struct Stats
{
    float Low=1.e6f, High=-1.e6f, HingeLow=1.e6f, HingeHigh=-1.e6f;
    int Folds=0,Intersect=0;
    void Observe(const Cloth& cape,bool reversal,bool aero)
    {
        const auto& p=cape.Position;
        constexpr int w=Cloth::W;
        for (int i=w;i<Cloth::N;++i)
        {
            assert(std::isfinite(p[i].Square()) && p[i].Square()<180.f*180.f);
            if (aero && i%w)
            {
                // Both diagonals must keep their winding, even through
                // folds where width and drop separately stay positive.
                assert(p[i-w].z>p[i].z && p[i].y>p[i-1].y);
                assert((p[i-1]-p[i-w-1]).Cross(p[i-w]-p[i-w-1]).x>.0001f);
                assert((p[i-1]-p[i-w]).Cross(p[i]-p[i-w]).x>.0001f);
            }
            if (reversal && (p[i].z>=p[i-w].z || (i%w && p[i].y<=p[i-1].y))) ++Folds;
        }
        if (reversal) return;
        constexpr int k=Cloth::N-1-w/2;
        const float middle=p[k-5*w].x-.5f*(p[k].x+p[k-10*w].x);
        HingeLow=std::min(HingeLow,middle);
        HingeHigh=std::max(HingeHigh,middle);
        Low=std::min(Low,p[k].x);
        High=std::max(High,p[k].x);
    }
};

static void CheckFreeEdge(float speed,float wet)
{
    Cloth cape;
    cape.Fit(112.f,83.f,wet);
    Frame f;
    f.Gust=f.HemGust=.67f;
    f.Wind={speed,.12f*speed,0.f};
    constexpr int W=Cloth::W;
    float lo[2]={1000.f,1000.f},hi[2]={-1000.f,-1000.f};
    float bottom[2]={1000.f,1000.f},top[2]={-1000.f,-1000.f};
    Stats sample;
    for (int step=0;step<810;++step)
    {
        cape.Advance(f,step==0);
        sample.Observe(cape,true,true);
        if (step<450) continue;
        const auto& p=cape.Position;
        for (int side=0;side<2;++side)
        {
            const int mid=17*W+side*(W-1);
            const float corner=p[mid+3*W].x;
            const float bend=p[mid].x-.5f*(p[mid-3*W].x+corner);
            lo[side]=std::min(lo[side],bend);
            hi[side]=std::max(hi[side],bend);
            bottom[side]=std::min(bottom[side],corner);
            top[side]=std::max(top[side],corner);
        }
    }
    std::printf("back wind %.1f wet %.2f left/right travel %.2f %.2f cm bend %.2f %.2f cm\n",
        speed,wet,top[0]-bottom[0],top[1]-bottom[1],hi[0]-lo[0],hi[1]-lo[1]);
    std::fflush(stdout);
    assert(sample.Folds==0);
    for (int side=0;side<2;++side)
    {
        if (speed==0.f) assert(top[side]-bottom[side]<.1f);
        else assert(hi[side]-lo[side]>1.f && top[side]-bottom[side]<35.f);
    }
}

static Stats Run(bool aero,float wet)
{
    Frame f;
    f.Aerodynamics=aero;
    f.Gust=f.HemGust=.55f;
    Cloth cape;
    cape.Fit(112.f,83.f,wet);
    cape.Advance(f,true);
    Stats sample;
    for (int i=0;i<1080;++i)
    {
        f.Wind=i<540 ? Point{-780,135,0} : i<900 ? Point{1190,-210,0} : Point{-640,410,0};
        cape.Advance(f);
        if (i>=270) sample.Observe(cape,i>=540,aero);
        if (i>=270 && i%3==0) sample.Intersect+=Crossings(cape);
    }
    std::printf("aero=%d wet=%.1f hem travel %.3f cm bend range %.3f cm reversed edges %d crossing pairs %d\n",
        int(aero),wet,sample.High-sample.Low,sample.HingeHigh-sample.HingeLow,sample.Folds,sample.Intersect);
    return sample;
}
}

int main()
{
    using namespace ExplorerDrape;
    Tunic shirt;
    shirt.Clear();
    for (int i=-24;i<=24;++i)
    {
        for (int j=-78;j<=3;++j)
            shirt.Include(j<-55 ? -34.f : -17.f,float(i),float(j),j>=-15);
        shirt.Include(10.f,float(i),3.f,true);
    }
    shirt.Finish();
    assert(shirt.Outward(0,0,1,0,1,1) >= 2.99f);
    assert(shirt.Outward(0,0,6,0,1,1)==0.f);
    assert(shirt.Outward(11,0,-4,1,0,1)==0.f);
    assert(shirt.Outward(-14,0,-4,-1,0,1)>=3.99f);
    assert(shirt.Behind(0,-68,1)<=-35);
    Frame f;
    f.Shirt=&shirt;
    {
        Frame stride;
        stride.Boots=true;
        stride.Knees[0]={-8,-9,-84};
        stride.Ankles[0]={-53,-9,-80};
        stride.FitBoot(0,{-61,-9,-92});
        Point calf={-40,-9,-80}, heel={-52,-9,-83}, toe={-47,-9,-96};
        Cloth::Project(calf,stride);
        Cloth::Project(heel,stride);
        Cloth::Project(toe,stride);
        assert(calf.x<=-66.f && heel.x<=-66.f && toe.x<=-73.f);
        stride.Boots=false;
        stride.Shirt=&shirt;
        Point lifted={-52,-9,-83};
        Cloth::Project(lifted,stride);
        assert(lifted.x>heel.x);
    }
    f.Wind={1280,100,0};
    Cloth cape;
    cape.Fit(112.f,83.f,0.f);
    for (int i=0;i<360;++i)
    {
        cape.Advance(f,i==0);
        for (const auto& v:cape.Position) assert(v.x<=f.BackLimit(v.y,v.z)+.0001f);
    }
    // A sharp diagonal roll in an otherwise ordered sheet. The single
    // edge tests both pass on this fixture before the triangle flips.
    cape.Fit(112.f,83.f,0.f);
    auto& p=cape.Position;
    constexpr int a=4*Cloth::W+7,b=a+1,c=a+Cloth::W;
    p[b].z=p[a].z-3.5f;
    for (int i=c-7;i<c-7+Cloth::W;++i) p[i].y+=6.f;
    p[c].z=p[a].z-.5f;
    assert(p[c].z<p[a].z && p[b].y>p[a].y && (p[c]-p[a]).Cross(p[b]-p[a]).x<0.f);
    f.Floor=-64.f;
    cape.SeparateFolds(f,f.SleeveBack());
    Stats seat;
    seat.Observe(cape,true,true);
    assert(seat.Folds==0 && Crossings(cape)==0);
    for (float wind : {0.f,500.f,1040.f})
        for (float wet : {0.f,.35f,1.f}) CheckFreeEdge(wind,wet);
    const auto original=Run(false,0.f), dry=Run(true,0.f), wet=Run(true,1.f);
    std::fflush(stdout);
    assert(dry.Folds==0 && wet.Folds==0);
    assert(dry.Intersect==0 && wet.Intersect==0);
    assert(dry.High-dry.Low>original.High-original.Low+1.f);
    assert(dry.HingeHigh-dry.HingeLow>original.HingeHigh-original.HingeLow+1.f);
    assert(dry.HingeHigh-dry.HingeLow>wet.HingeHigh-wet.HingeLow);
    std::puts("PASS moving folds, wet damping, reversal and one-sided shirt contact");
}
#endif
