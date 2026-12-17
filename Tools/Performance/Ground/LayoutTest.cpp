// C++20. Include Source/UnwrittenLands. No engine, large index buffer or UE allocator.
#include <Performance/Ground/BedLayout.h>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <unordered_set>
#include <vector>

namespace
{
using Unwritten::Ground::FBedLayout;
using Unwritten::Ground::FSeam;
constexpr int W=257;
using Bytes=std::vector<std::uint8_t>;
struct Cell { int X,Y; };

void Check(bool Ok,int Line)
{
    if (!Ok) { std::fprintf(stderr,"LayoutTest failed at line %d\n",Line); std::abort(); }
}
#define VERIFY(Test) Check((Test),__LINE__)

// Track absolute output slots without materializing the 256 x 256 uncut mesh.
struct Output
{
    int Size=0;
    struct Plain { int A,B,C,Slot; };
    std::vector<Plain> Triangles;
    int Num() const { return Size; }
    void AddUninitialized(int Count) { Size+=Count; }
    void Append(std::initializer_list<int> Face)
    {
        VERIFY(Face.size()==3);
        const int* P=Face.begin();
        Triangles.push_back({P[0],P[1],P[2],Size});
        Size+=3;
    }
};
struct Pending
{
    std::vector<FSeam> Seams;
    void Add(FSeam S) { Seams.push_back(S); }
};

void Trial(int D,std::initializer_list<Cell> Cells,bool ExpectDouble=false)
{
    Bytes Marks(FBedLayout::Size),Patch(FBedLayout::Size),Edges(2*FBedLayout::Size);
    FBedLayout Layout(Marks);
    std::unordered_set<int> Points,Perimeter;
    for (Cell P : Cells)
    {
        Layout.Include(P.X,P.Y);
        Layout.Include(P.X,P.Y); // repeated reaches
        const int X=P.X+128,Y=P.Y+128,K=Y*W+X;
        Patch[K]=1;
        // Canonical unit segments. Even keys run along X, odd along Y.
        Edges[2*K]=Edges[2*(K+W)]=Edges[2*K+1]=Edges[2*(K+1)+1]=1;
        for (int J=0;J<=D;++J)
        for (int I=0;I<=D;++I)
        {
            const int Id=(Y*D+J)*(256*D+1)+X*D+I;
            Points.insert(Id);
            if (I==0 || I==D || J==0 || J==D) Perimeter.insert(Id);
        }
    }
    VERIFY(Layout.Finish(D));
    VERIFY(Layout.Nodes==int(Points.size()) && Layout.Shared==int(Perimeter.size()));

    Output Out;
    Pending Jobs;
    int Slot=0,Doubles=0;
    std::size_t Seams=0,Plain=0;
    for (int Y=0;Y<256;++Y)
    for (int X=0;X<256;++X)
    {
        const int K=Y*W+X;
        VERIFY(Layout.IsPatch(K)==(Patch[K]!=0));
        if (Patch[K]) { Slot+=6*D*D; Out.Size+=6*D*D; continue; }
        const bool West=Edges[2*K+1]!=0,South=Edges[2*K]!=0;
        const bool East=Edges[2*(K+1)+1]!=0,North=Edges[2*(K+W)]!=0;
        const bool Split=West || South || East || North;
        VERIFY(Layout.NeedsFan(K)==Split);
        if (!Split) { Slot+=6; Out.Size+=6; continue; }
        Layout.Defer(K,D,Out,Jobs);
        auto Half=[&](int A,int B,int C,bool V,bool H)
        {
            if (!V && !H)
            {
                VERIFY(Plain<Out.Triangles.size());
                const auto& T=Out.Triangles[Plain++];
                VERIFY(T.A==A && T.B==B && T.C==C && T.Slot==Slot);
                Slot+=3;
                return;
            }
            VERIFY(Seams<Jobs.Seams.size());
            const auto& S=Jobs.Seams[Seams++];
            VERIFY(S.A==A && S.B==B && S.C==C && S.Vertical==V && S.Horizontal==H);
            // One triangle per boundary segment of the centroid fan.
            const int Count=3*(1+(V?D:1)+(H?D:1));
            VERIFY(S.Slot==Slot && S.Count(D)==Count);
            Slot+=Count;
            if (V && H) ++Doubles;
        };
        Half(K,K+W,K+1,West,South);
        Half(K+1,K+W,K+W+1,East,North);
        VERIFY(Out.Num()==Slot);
    }
    VERIFY(Seams==Jobs.Seams.size() && Plain==Out.Triangles.size());
    VERIFY(Layout.Fans==int(Seams) && Layout.Indices==Slot && Out.Num()==Slot);
    if (ExpectDouble) VERIFY(Doubles>=2);
}

void Limits()
{
    for (int N : {0,FBedLayout::Size-1,FBedLayout::Size+1})
    {
        Bytes Marks(static_cast<std::size_t>(N));
        FBedLayout Layout(Marks);
        Layout.Include(0,0);
        VERIFY(!Layout.Finish(16));
    }
    for (Cell P : {Cell{-128,0},Cell{127,0},Cell{0,-128},Cell{0,127},Cell{-999,999}})
    {
        Bytes Marks(FBedLayout::Size);
        FBedLayout Layout(Marks);
        Layout.Include(0,0);
        Layout.Include(P.X,P.Y);
        VERIFY(!Layout.Finish(16));
    }
    Bytes Marks(FBedLayout::Size);
    FBedLayout Layout(Marks);
    VERIFY(!Layout.Finish(8));
    Layout.Include(0,0);
    for (int D : {-1,0,7,33,65536}) VERIFY(!Layout.Finish(D));
    for (int N : {31,32,40})
    {
        Bytes Grid(FBedLayout::Size);
        FBedLayout Dense(Grid);
        for (int Y=0;Y<N;++Y) for (int X=0;X<N;++X) Dense.Include(X,Y);
        VERIFY(Dense.Finish(32)==(N==31));
        const int Side=32*N+1;
        VERIFY(Dense.Nodes==Side*Side);
        VERIFY((Dense.Indices>8*1048576)==(N==40));
    }
}
}

int main()
{
    Limits();
    for (int D=8;D<=32;++D)
    {
        Trial(D,{{-127,-127},{-127,126},{126,-127},{126,126},{-4,1},{-3,2}});
        Trial(D,{{-1,-1},{0,-1},{7,3},{7,4},{7,3}});
        Trial(D,{{-1,-1},{0,-1},{1,-1},{-1,0},{1,0},{-1,1},{0,1},{1,1}},true);
    }
    std::puts("PASS LayoutTest: 75 sparse layouts plus rejection and capacity checks");
}
