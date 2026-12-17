// Execute the real region, node, stitching and stream assembly loops on
// detached terrain. Test stand-ins are not the UE renderer or collision cook.
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include "../../../Source/UnwrittenLands/CoastShingle.h"
#include "../../../Source/UnwrittenLands/Performance/Channel/FlowLayout.h"
#include "ReplayTypes.h"
#include <chrono>
#include <cstdio>
#include <limits>
#include <type_traits>

#ifdef NDEBUG
#error Assertions are required
#endif

namespace
{
template<class T> bool Same(const T& A,const T& B)
{
    static_assert(std::is_trivially_copyable_v<T>);
    return !std::memcmp(&A,&B,sizeof(T));
}
bool Same(const FProcMeshTangent& A,const FProcMeshTangent& B)
{
    return Same(A.X,B.X) && A.Flip==B.Flip;
}
template<class T> bool Same(const TArray<T>& A,const TArray<T>& B)
{
    if (A.Num()!=B.Num()) return false;
    for (int I=0; I<A.Num(); ++I) if (!Same(A[I],B[I])) return false;
    return true;
}
template<class T> bool Same(const TMap<FIntPoint,T>& A,const TMap<FIntPoint,T>& B)
{
    if (A.Values.size()!=B.Values.size()) return false;
    for (const auto& Entry : A.Values)
        if (!Same(Entry.second,B.Values.at(Entry.first))) return false;
    return true;
}

struct Box
{
    FVector Min,Max;
    explicit Box(const TArray<FVector>& Points) : Min(Points.at(0)), Max(Min)
    {
        for (const auto& V : Points)
        {
            Min={std::min(Min.X,V.X),std::min(Min.Y,V.Y),std::min(Min.Z,V.Z)};
            Max={std::max(Max.X,V.X),std::max(Max.Y,V.Y),std::max(Max.Z,V.Z)};
        }
    }
};

void CheckGround(const Product& A,const Product& B)
{
    assert(Same(A.Bed,B.Bed) && Same(A.BedIndices,B.BedIndices));
    assert(Same(A.Normals,B.Normals) && Same(A.Tangents,B.Tangents));
    assert(Same(A.UV,B.UV) && Same(A.Colours,B.Colours) && Same(A.Banks,B.Banks));
    assert(Same(A.ChannelPath,B.ChannelPath) && Same(A.BankSegments,B.BankSegments));
    assert(Same(A.CreekNodes,B.CreekNodes) && Same(A.MouthDepth,B.MouthDepth));
    assert(A.StitchLookups==B.StitchLookups && A.ReverseCount==B.ReverseCount);
    assert(Same(A.CreekBounds,B.CreekBounds));
}

int CheckFlow(const Product& A,const Product& B,bool Packed)
{
    assert(Same(Box(A.Positions),Box(B.Positions)));
    assert(A.Faces.Num()==B.Faces.Num());
    if (!Packed)
    {
        assert(Same(A.Faces,B.Faces) && Same(A.Positions,B.Positions));
        assert(Same(A.UV0,B.UV0) && Same(A.Tint,B.Tint));
        assert(Same(A.FlowNormals,B.FlowNormals) && Same(A.FlowTangents,B.FlowTangents));
    }
    if (!A.Faces.Num()) return 0;
    const int Count=B.Positions.Num();
    assert(Count==B.FlowNormals.Num() && Count==B.FlowTangents.Num());
    assert(Count==B.Tint.Num() && Count==B.UV0.Num());
    std::vector<int> Mapping(A.Positions.Num(),-1);
    for (int I=0; I<A.Faces.Num(); ++I)
    {
        const int U=A.Faces[I],V=B.Faces[I];
        int& Dest=Mapping.at(U);
        assert(Dest==-1 || Dest==V);
        Dest=V;
        assert(Same(A.Positions[U],B.Positions[V]) && Same(A.FlowNormals[U],B.FlowNormals[V]));
        assert(Same(A.FlowTangents[U],B.FlowTangents[V]) && Same(A.UV0[U],B.UV0[V]));
        assert(Same(A.Tint[U],B.Tint[V]));
    }
    int Last=-1,References=0;
    for (const int Dest : Mapping) if (Dest>=0)
    {
        assert(Dest>Last);
        Last=Dest;
        ++References;
    }
    if (Packed) assert(References<=Count && Count<=References+6);
    return References;
}

void Init(Product& P,const TArray<FVector>& Terrain)
{
    // Common sentinel attributes exercise interpolation and fan construction
    // without depending on the presentation side of Island.cpp.
    for (const auto& V : Terrain)
    {
        P.Normals.Add({.1,-.2,.9});
        P.UV.Add({V.X/400.,V.Y/400.});
        P.Tangents.Add({FVector::ForwardVector,false});
        P.Colours.Add({float(V.X*.00001),float(V.Y*.00001),float(V.Z*.00001),.5f});
    }
}

struct Totals
{
    int Courses=0,Tests=0,Missing=0;
    int Stones=0,Considered=0;
    long long Generated=0,Kept=0,Corners=0,GroundFaces=0;
} Stats;

// Test the ordered inputs to the final transforms. The shared mesh box
// and Unreal quaternion operations remain outside this portable replay.
void CheckStones(Product& A,Product& B,const Coast::Field& Field,const Coast::Rill& Course)
{
    int Count=0;
    Coast::ScatterShingle(Field,Course,[&](const Coast::Shingle& Stone)
    {
        ++Stats.Considered;
        const FVector P{100.*Stone.X,100.*Stone.Y,0.};
        double ZA=0.,ZB=0.;
        FVector NA{},NB{};
        const bool Accept=A.Fit(P,Course.Pitch*100.,ZA,&NA);
        assert(Accept==B.Fit(P,Course.Pitch*100.,ZB,&NB));
        if (!Accept) return;
        assert(std::isfinite(ZA) && !NA.ContainsNaN() && NA.Z>0.);
        assert(Same(ZA,ZB) && Same(NA,NB));
        ++Count;
    });
    Stats.Stones+=Count;
    if (Field.Seed==1166u && Field.Radius==512.)
    {
        assert(Count>0);
        std::printf("windward_stones=%d\n",Count);
    }
}

void Timings(const Product& A,const Coast::Field& Field,const Coast::Rill& Course,
             const TArray<FVector>& Terrain)
{
    // For Core, alternate the order of the two real loops in each pair.
    // The separate five-condition experiment balances every slot twice.
    using Clock=std::chrono::steady_clock;
    constexpr int Order[]={0,1,4,2,3};
    constexpr const char* Names[]={"stock","off","nodes","flow","both"};
    constexpr int Conditions=Product::IsCore ? 2 : 5;
    for (int Run=-1; Run<10; ++Run)
    for (int Slot=0; Slot<Conditions; ++Slot)
    {
        const int Id=Run<0 ? Slot : Product::IsCore ? (Run+Slot)%2 : (Order[Run%2 ? 4-Slot : Slot]+Run/2)%5;
        const char* Name=Product::IsCore && Id==1 ? "core" : Names[Id];
        Options={Id==2 || Id==4,Id==3 || Id==4};
        Product B;
        Init(B,Terrain);
        const auto Start=Clock::now();
        if (!Id) B.Control(Field,Course,Terrain,true,true);
        else B.Candidate(Field,Course,Terrain,true,true);
        const auto Stop=Clock::now();
        CheckGround(A,B);
        CheckFlow(A,B,Options.Flow);
        if (Run>=0) std::printf("run=%d slot=%d variant=%s ms=%.5f\n",Run+1,Slot+1,Name,
            std::chrono::duration<double,std::milli>(Stop-Start).count());
    }
}

void Trial(const Coast::Field Field,bool Windward=false,bool Timed=false)
{
    TArray<FVector> Terrain;
    const double Cell=Field.Radius/128.;
    for (int J=-128; J<=128; ++J)
    for (int I=-128; I<=128; ++I)
    {
        const double X=I*Cell,Y=J*Cell;
        Terrain.Add({X*100.,Y*100.,100.*Coast::TerrainHeight(Field,3,X,Y)});
    }
    const auto Z=[&](int K){return Terrain[K].Z;};
    Coast::Rill Course;
    Course.Build(Field,Coast::TraceCreek(Field,3,true,Z),Z);
    if (!Course.Count) {assert(!Windward); ++Stats.Missing; return;}
    ++Stats.Courses;
    auto Exercise=[&](bool Render,bool Tidal)
    {
        Product A;
        Init(A,Terrain);
        A.Control(Field,Course,Terrain,Render,Tidal);
        if (Windward)
        {
            assert(A.Positions.Num()==68465 && Course.Count==152 && A.ReverseCount==309);
            assert(A.Faces.Num()==(Render ? 21505*3 : 0));
        }
        const auto Compare=[&](const Context& Flags,bool Main)
        {
            Product B;
            Init(B,Terrain);
            Options=Flags;
            B.Candidate(Field,Course,Terrain,Render,Tidal);
            const bool Packed=Flags.Game && Flags.Flow && !Flags.Custom && Flags.Net==NM_Standalone
                              && Render && A.Faces.Num();
            CheckGround(A,B);
            const int Used=CheckFlow(A,B,Packed);
            if (Flags.Nodes)
            {
                assert(B.Finds*Course.Divisions==A.Finds);
                assert(B.Inserts<A.Inserts);
            }
            else assert(B.Finds==A.Finds && B.Inserts==A.Inserts);
            ++Stats.Tests;
            if (!Main) return;
            CheckStones(A,B,Field,Course);
            Stats.Generated+=A.Positions.Num(); Stats.Kept+=B.Positions.Num();
            Stats.GroundFaces+=A.BedIndices.Num()/3; Stats.Corners+=A.Faces.Num();
            std::printf("seed=%u radius=%.1f d=%d generated=%d used=%d kept=%d tris=%d "
                        "finds=%d/%d keys=%d/%d stitched=%d bed_tris=%d\n",
                        Field.Seed,Field.Radius,Course.Divisions,A.Positions.Num(),Used,B.Positions.Num(),
                        A.Faces.Num()/3,A.Finds,B.Finds,A.Inserts,B.Inserts,A.StitchLookups,A.BedIndices.Num()/3);
        };
        Compare({true,!Product::IsCore},Render && Tidal);
        if (Windward && Render && Tidal)
        {
            if constexpr (!Product::IsCore)
            {
                Compare({false,false},false); // original walk and original render section
                Compare({true,false},false);
                Compare({false,true},false);
                Compare({true,true,false},false); // preview
                Compare({true,true,true,true},false); // custom material
                Compare({true,true,true,false,NM_Client},false);
            }
            if (Timed) Timings(A,Field,Course,Terrain);
        }
    };
    Exercise(true,true);
    if constexpr (Product::IsCore)
    {
        Exercise(false,true);
        Exercise(true,false);
        Exercise(false,false);
    }
    else if (Windward) {Exercise(false,true); Exercise(true,false);}
}

void Invalid()
{
    std::vector<FVector> P={{0.,0.,0.},{1.,1.,1.},{2.,2.,2.},{3.,3.,3.},{4.,4.,4.}};
    const auto Check=[&](std::vector<int32> Indices,int Scratch=5,bool Valid=true)
    {
        std::vector<int32> Map(Scratch);
        const auto Old=Indices;
        const int Kept=Unwritten::Channel::PackFlow(P.data(),5,Indices,Map,
            [=](int I){return I!=3 || Valid;},[](int,int){assert(false);});
        assert(Kept==5 && Indices==Old);
    };
    Check({}); Check({0,2}); Check({0,0,2}); Check({0,2,-1}); Check({0,2,5});
    Check({0,2,4,0,3,5}); Check({0,2,4},4); Check({0,2,4},5,false);
    P[1].Y=std::numeric_limits<double>::quiet_NaN();
    Check({0,2,4});
}
}

int main(int argc,char** argv)
{
    const bool Timed=argc==2 && std::string_view(argv[1])=="--time";
    if (!Timed && argc!=1) return 2;
    Invalid();
    Trial({1166u,512.,84.},true,Timed);
    if (Timed) return 0;
    for (double Radius : {256.,512.,1024.})
        for (Coast::U32 Seed : {31u,109u,781u,87651u,0u,4294967295u,57u,140u})
            Trial({Seed,Radius,84.});
    assert(Stats.Generated==855789);
    assert(Stats.Stones==16917 && Stats.Considered==Stats.Stones);
    assert(Stats.Tests==(Product::IsCore ? 52 : 21));
    assert(!Product::IsCore || Stats.Kept==Stats.Generated);
    std::printf("core=%d shingle_fit=%d/%d\n",int(Product::IsCore),Stats.Stones,Stats.Considered);
    std::printf("PASS courses=%d skipped=%d comparisons=%d vertices=%lld kept=%lld "
                "corners=%lld ground_triangles=%lld\n",Stats.Courses,Stats.Missing,Stats.Tests,
                Stats.Generated,Stats.Kept,Stats.Corners,Stats.GroundFaces);
}
