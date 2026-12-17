// Detached Windward and variable-pitch checks. Hash timings here are for
// std::unordered_map, never a substitute for a live UE TMap comparison.
#include "Performance/Runoff/Pages.h"
#include "Performance/Ground/BedLayout.h"
#include "CoastRill.h"
#include "CoastEstuary.h"
#ifdef RUNOFF_COMPARE_BANKS
#include "PriorCoast.h"
#endif
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <limits>
#include <map>
#include <string_view>
#include <unordered_map>
#include <vector>
#ifdef NDEBUG
#error Replay requires assertions
#endif

namespace
{
using U64=std::uint64_t;
struct alignas(16) Point { float X,Y,Z,W; };
template<class T>
struct Array : std::vector<T>
{
    void Empty() { std::vector<T>().swap(*this); }
    void Init(T V,int N) { this->assign(N,V); }
    void SetNum(int N) { this->resize(N); }
    int Num() const { return int(this->size()); }
    std::size_t GetAllocatedSize() const { return sizeof(T)*this->capacity(); }
};
using Grid=Unwritten::Runoff::TPages<Point,Array>;
using Map=std::unordered_map<U64,Point>;
struct XY { int X,Y; };
struct Range { int X,Y; };
struct Query { int X,Y,Step; };

U64 Key(int X,int Y) { return (U64(unsigned(X))<<32)|unsigned(Y); }
int Patch(int X,int Y) { return (Y+128)*257+X+128; }
const Point* Read(const Map& Ref,int X,int Y)
{
    const auto It=Ref.find(Key(X,Y));
    return It==Ref.end()?nullptr:&It->second;
}
bool Same(const Point* A,const Point* B)
{
    return (A && B) ? (std::memcmp(A,B,sizeof(Point))==0) : (A==B);
}
bool Reference(const Map& Ref,Query F,const Point*& A,const Point*& B,const Point*& C)
{
    A=Read(Ref,F.X,F.Y);
    if (!A) return false;
    B=Read(Ref,F.X+F.Step,F.Y);
    C=Read(Ref,F.X,F.Y+F.Step);
    return B && C;
}
struct Stats
{
    int Active=0,Dry=0,Fallback=0;
    U64 Nodes=0,Queries=0,Hits=0,Holes=0,Allocated=0,Raw=0;
};
void Compare(const Grid& G,const Map& Ref,Query F,Stats& S)
{
    const Point Sentinel{};
    const Point *A=&Sentinel,*B=A,*C=A,*D=nullptr,*E=nullptr,*H=nullptr;
    const bool Stock=Reference(Ref,F,D,E,H);
    assert(G.Face(F.X,F.Y,F.Step,A,B,C)==Stock);
    ++S.Queries;
    S.Hits+=Stock;
    if (Stock) assert(Same(A,D) && Same(B,E) && Same(C,H));
    else assert(A==&Sentinel && B==A && C==A);
}

#include "Contacts.h"

void Edges(Stats& S)
{
    Grid G;
    const auto Square=[](auto Emit)
    {
        for (int J=-4;J<4;++J)
        for (int I=-4;I<4;++I) Emit(Patch(I,J));
    };
    for (int D=8;D<=32;++D)
    {
        const int N=(8*D+1)*(8*D+1);
        assert(G.Prepare(D,N,Square));
        int K=0;
        for (int Y=-4*D;Y<=4*D;++Y)
        for (int X=-4*D;X<=4*D;++X)
        {
            const Point V{float(X),float(Y),float(K++),-0.f};
            assert(!G.Find(X,Y) && G.Store(X,Y,V) && Same(&V,G.Find(X,Y)));
        }
        assert(G.Num()==N);
        K=0;
        G.ForEach([&](int X,int Y,const Point& P)
        {
            assert(P.X==X && P.Y==Y && P.Z==(Y+4*D)*(8*D+1)+X+4*D && std::signbit(P.W));
            ++K;
        });
        assert(K==N && G.Store(-1,-1,{}) && G.Num()==N && G.Find(-1,-1)->X==0.f);
        assert(!G.Store(1024,1024,{}) && !G.Find(INT32_MIN,INT32_MAX));
        G.Clear();
        assert(!G.Find(0,0) && !G.Num() && G.AllocatedBytes()==0);
    }
    for (int Step:{-1,1})
    for (int X:{-9,-8,-1,0,7,8})
    for (int Y:{-9,-8,-1,0,7,8})
    for (int Mask=0;Mask<8;++Mask)
    {
        assert(G.Prepare(16,129*129,Square));
        Map Ref;
        for (int I=0;I<3;++I)
        {
            if (!(Mask&(1<<I))) continue;
            const int U=X+(I==1?Step:0),V=Y+(I==2?Step:0);
            const Point P=I==0 ? Point{} : Point{-0.f,float(I),-23.25f,69.f};
            Ref.emplace(Key(U,V),P);
            assert(G.Store(U,V,P));
        }
        Compare(G,Ref,{X,Y,Step},S);
    }
    // Missing coarse NE patch. The two neighbors together still supply
    // all three lower-half corners at (0,0).
    assert(G.Prepare(16,49*49-16*16,[](auto Emit)
    {
        for (int Y=-2;Y<=0;++Y)
        for (int X=-2;X<=0;++X)
            if (X!=0 || Y!=0) Emit(Patch(X,Y));
    }));
    const Point *A=nullptr,*B=nullptr,*C=nullptr;
    assert(G.Store(0,0,{}) && G.Store(1,0,{}) && G.Store(0,1,{}));
    assert(G.Face(0,0,1,A,B,C) && !G.Face(1,1,-1,A,B,C));
    assert(!G.Face(0,0,0,A,B,C));
    for (int D:{0,7,33,INT32_MAX}) assert(!G.Prepare(D,5000,Square));
    assert(!G.Prepare(16,0,Square) && !G.Prepare(16,1048577,Square));
    assert(!G.Prepare(8,81,[](auto Emit){Emit(Patch(-1,-1));}));
    assert(!G.Prepare(16,578,[](auto Emit){Emit(Patch(-120,-120));Emit(Patch(120,120));}));
    assert(!G.Prepare(16,1000,[](auto Emit){Emit(-1);}));
    assert(!G.Prepare(16,1000,[](auto){}));
    assert(G.AllocatedBytes()==0);
}

void Benchmark(const Grid& G,const Map& Ref,const std::vector<Query>& Queries)
{
    std::vector<std::uint32_t> Sig(Queries.size()),Other(Queries.size());
    auto Run=[&]<bool Fast>(std::vector<std::uint32_t>& Result)
    {
        const auto T=std::chrono::steady_clock::now();
        for (std::size_t I=0;I<Queries.size();++I)
        {
            const Query F=Queries[I];
            const Point *A=nullptr,*B=nullptr,*C=nullptr;
            bool Found;
            if constexpr (Fast) Found=G.Face(F.X,F.Y,F.Step,A,B,C);
            else Found=Reference(Ref,F,A,B,C);
            Result[I]=Found?std::bit_cast<std::uint32_t>(A->W+B->Y+C->X):0xffffffffu;
        }
        return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-T).count();
    };
    for (int I=0;I<14;++I)
    {
        double Baseline,Pages;
        if (I%2) { Pages=Run.operator()<true>(Other); Baseline=Run.operator()<false>(Sig); }
        else { Baseline=Run.operator()<false>(Sig); Pages=Run.operator()<true>(Other); }
        assert(Sig==Other);
        if (I>=2) std::printf("pair %d %zu %.6f %.6f\n",I-2,Queries.size(),Baseline,Pages);
        if (I%2) Sig.swap(Other);
    }
}

void Trial(const Coast::Field& Field,int Version,Stats& S,Map* Windward=nullptr,bool Time=false)
{
    const double Step=Field.Radius/128.;
    std::vector<double> Heights(257*257);
    for (int J=-128;J<=128;++J)
    for (int I=-128;I<=128;++I)
        Heights[Patch(I,J)]=100.*Coast::TerrainHeight(Field,Version,I*Step,J*Step);
    const auto Z=[&](int K){return Heights.at(K);};
    Coast::Rill Course;
    Course.Build(Field,Coast::TraceCreek(Field,Version,true,Z),Z,Version==4);
    if (!Course.Count) { assert(!Windward); ++S.Dry; return; }
    Contacts Contact;
#ifdef RUNOFF_COMPARE_BANKS
    PriorCoast::Rill Prior;
    Prior.Build(Field,Coast::TraceCreek(Field,Version,true,Z),Z,Version==4);
    assert(Prior.Count==Course.Count && Prior.Pitch==Course.Pitch);
#endif

    // Match BuildCreek's coarse inclusion rather than the wider Rill::Cells.
    std::map<int,Range> Region;
    std::vector<std::uint8_t> Cells(Unwritten::Ground::FBedLayout::Size);
    Unwritten::Ground::FBedLayout Layout(Cells);
    for (int I=1;I<Course.Count;++I)
    {
        const auto& A=Course.Path[I-1];
        const auto& B=Course.Path[I];
        const double Half=std::max(Course.Width[I-1],Course.Width[I]);
        const double Apron=std::max(Course.Apron[I-1],Course.Apron[I]);
        const double Pad=Half+.09+std::min(3.,1.54*Apron+.11)+1.36+Course.Pitch;
        for (int Y=int(std::floor((std::min(A.Y,B.Y)-Pad)/Course.Cell));
             Y<=int(std::floor((std::max(A.Y,B.Y)+Pad)/Course.Cell));++Y)
        for (int X=int(std::floor((std::min(A.X,B.X)-Pad)/Course.Cell));
             X<=int(std::floor((std::max(A.X,B.X)+Pad)/Course.Cell));++X)
        {
            Layout.Include(X,Y);
            Region.try_emplace(Patch(X,Y),Range{I,I}).first->second.Y=I;
        }
    }
    const int D=Course.Divisions;
    Grid G;
    if (!Layout.Finish(D) || !G.Prepare(D,Layout.Nodes,[&](auto Emit)
        { for (const auto& Item:Region) Emit(Item.first); }))
    {
        assert(!Windward && !G.AllocatedBytes());
        ++S.Fallback;
        return;
    }
    Map Ref;
    Ref.reserve(Layout.Nodes);
#ifdef RUNOFF_PREPARED
    using Terms=Unwritten::Reach::FTerms;
    std::vector<Terms> Rows;
    Rows.reserve(Course.Count-1);
    for (int I=1;I<Course.Count;++I) Rows.push_back(Terms::Read(Course,I));
#endif
    std::vector<XY> Keys;
    auto Node=[&](int X,int Y,const Range& R,bool Shared)
    {
        if (Shared && Ref.contains(Key(X,Y))) return 0;
        const double U=X*Course.Pitch,V=Y*Course.Pitch;
        const auto F=Coast::RillFace(double(X)/D,double(Y)/D);
        const int K=Patch(F.X,F.Y);
        const double H=F.At(Z(K),Z(K+F.Step),Z(K+257*F.Step));
#ifdef RUNOFF_PREPARED
        const auto Vtx=Course.Vertex(Field,U,V,H*.01,R.X,R.Y,Rows);
        const auto Old=Prior.Vertex(Field,U,V,H*.01,R.X,R.Y);
        const auto Direct=Course.Vertex(Field,U,V,H*.01,R.X,R.Y);
        assert(Unwritten::Reach::Same(Vtx,Direct));
        assert(std::bit_cast<U64>(Old.Gravel)==std::bit_cast<U64>(Vtx.Gravel));
        Contact.Bank(Version,Old,Vtx);
#else
        const auto Vtx=Course.Vertex(Field,U,V,H*.01,R.X,R.Y);
#ifdef RUNOFF_COMPARE_BANKS
        Contact.Bank(Version,Prior.Vertex(Field,U,V,H*.01,R.X,R.Y),Vtx);
#endif
#endif
        if (Windward && !Time && H<69.) Contact.Mouth.emplace(Key(X,Y),float(-H*.01));
        const Point P{float(Vtx.Depth*100.),float(Vtx.VX*100.),float(Vtx.VY*100.),float(100.*(Vtx.Bed+Vtx.Depth))};
        assert(Ref.emplace(Key(X,Y),P).second && G.Store(X,Y,P));
        Keys.push_back({X,Y});
        return 0;
    };
    std::vector<int> Scratch((D+1)*(D+1));
    for (const auto& [K,R]:Region)
        Coast::RillPatch(K%257-128,K/257-128,D,Scratch.data(),R,Node,[](int,int,int){});
    assert(G.Num()==Layout.Nodes && Ref.size()==std::size_t(G.Num()));
#ifdef RUNOFF_PREPARED
    std::vector<Terms>().swap(Rows);
    assert(!Contact.Changed);
#endif
    int Checked=0;
    G.ForEach([&](int X,int Y,const Point& P){assert(Same(&P,Read(Ref,X,Y))); ++Checked;});
    assert(Checked==G.Num());
    std::vector<Query> Samples;
    for (const auto& K:Keys)
    {
        for (int J=-1;J<=1;++J)
        for (int I=-1;I<=1;++I)
            assert(Same(G.Find(K.X+I,K.Y+J),Read(Ref,K.X+I,K.Y+J)));
        for (int J=-1;J<=0;++J)
        for (int I=-1;I<=0;++I)
        for (int Sign:{1,-1})
        {
            const int Shift=Sign<0;
            Compare(G,Ref,{K.X+I+Shift,K.Y+J+Shift,Sign},S);
        }
        if ((unsigned(K.X)&7)==0 || (unsigned(K.Y)&7)==0)
        {
            for (double Offset:{-.5,-.25,0.,.5,.75})
            {
                const auto F=Coast::RillFace(K.X+Offset,K.Y+Offset);
                Compare(G,Ref,{F.X,F.Y,F.Step},S);
            }
            for (double Dir:{-1.,1.})
            {
                const auto F=Coast::RillFace(std::nextafter(double(K.X),K.X+Dir),
                                             std::nextafter(double(K.Y),K.Y-Dir));
                Compare(G,Ref,{F.X,F.Y,F.Step},S);
            }
        }
    }
    ++S.Active;
    S.Nodes+=G.Num();
    S.Holes+=G.PageCount()*64-G.Num();
    S.Raw+=Ref.size()*24;
    S.Allocated+=G.AllocatedBytes();
    if (!Windward) return;
    assert(G.Num()==68465 && G.PageCount()==1195 && Region.size()==263 && D==16);
    if (!Time) Contact.Check(G,Ref,Keys,Course.Pitch*100.);
#ifdef RUNOFF_COMPARE_BANKS
#ifdef RUNOFF_PREPARED
    assert(Contact.Changed==0);
#else
    assert(Version==3 ? Contact.Changed==0 : Contact.Exposed>0);
#endif
    std::printf("uv1 version=%d changed=%d exposed=%d peak=%.8f\n",
                Version,Contact.Changed,Contact.Exposed,Contact.Peak);
#endif
    // Repeat a deterministic mix of in-patch and nearby probes. Walk in
    // shuffled order. A hit fraction here is not a distribution from play.
    int Matched=0;
    for (unsigned I=0;I<65536;++I)
    {
        const unsigned Bits=Coast::Scramble(I+1);
        const XY P=Keys[Bits%Keys.size()];
        const int X=P.X+int((Bits>>24)&63)-32,Y=P.Y+int((Bits>>16)&63)-32;
        const Query Q{X,Y,(Bits&128)?1:-1};
        Samples.push_back(Q);
        const auto Before=S.Hits;
        Compare(G,Ref,Q,S);
        Matched+=S.Hits!=Before;
    }
    std::printf("windward version=%d nodes=%d pages=%d entries=%d page_bytes=%d bytes=%llu mixed_hits=%d\n",
                Version,G.Num(),G.PageCount(),G.Entries(),Grid::PageBytes(),
                static_cast<unsigned long long>(G.AllocatedBytes()),Matched);
    if (!Time && Version==3) *Windward=Ref;
    if (!Time && Version==4)
    {
        int Changed=0;
        assert(Ref.size()==Windward->size());
        for (const auto& [K,V]:Ref)
        {
            const auto& Previous=Windward->at(K);
            if (Same(&V,&Previous)) continue;
            assert(V.X<=0.f && Previous.X<=0.f);
            ++Changed;
        }
        assert(Changed>0);
        std::printf("changed_dry_payloads=%d\n",Changed);
    }
    if (Time) Benchmark(G,Ref,Samples);
}
}

int main(int argc,char** argv)
{
    const bool Time=argc==2 && std::string_view(argv[1])=="--time";
    if (argc!=1 && !Time) return 2;
    Stats S;
    Map Windward;
    if (Time)
    {
        Trial({1166u,512.,84.},4,S,&Windward,true);
        return 0;
    }
    Edges(S);
    for (int Version:{3,4})
    {
        Trial({1166u,512.,84.},Version,S,&Windward);
        for (double Radius:{256.,512.,1024.})
        for (Coast::U32 Seed:{31u,109u,781u,87651u,0u,4294967295u,57u,140u})
            Trial({Seed,Radius,84.},Version,S);
    }
    assert(S.Active+S.Dry+S.Fallback==50 && S.Active>20 && S.Dry>0);
    std::printf("PASS active=%d dry=%d fallback=%d nodes=%llu holes=%llu queries=%llu hits=%llu bytes=%llu raw=%llu\n",
                S.Active,S.Dry,S.Fallback,S.Nodes,S.Holes,S.Queries,S.Hits,S.Allocated,S.Raw);
}
