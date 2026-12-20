// C++20 assertion fixture. Synthetic mesh echoes exercise the binding contract.
#include "../../../Source/UnwrittenLands/Performance/Streaming/TreeExchange.h"
#include <cassert>
#include <vector>
#ifdef NDEBUG
#error Assertions required
#endif

using namespace Unwritten::Streaming::TreeBatch;
namespace
{
struct FTestMesh
{
    U64 Id,Key;
    unsigned Lod;
    std::vector<std::array<float,15>> Vertices;
    std::vector<std::uint32_t> Indices;
    explicit FTestMesh(const FStem& S) : Id(S.Id),Key(S.Key),Lod(S.Lod),Vertices(3),Indices{0,1,2} {}
};

// A single signed cell. Birch is deliberately first in the input.
constexpr std::array<FStem,4> Stems{{{9,109,-16.,2.,1,2},{4,104,-1.,1.,1,0},
                                     {1,101,-8.,1.,1,2},{5,105,-7.,3.,1,1}}};
static_assert(!FLayout{}.AllowBirch);

void Rejections(FLayout Layout)
{
    FPage Stock,Unknown,Tight,Views,Duplicate;
    assert(!Stock.Build(-1,0,Stems,{},{}) && Stock.Failure==EFailure::Input);
    auto Edited=Stems;
    Edited[0].Binding=3;
    assert(!Unknown.Build(-1,0,Edited,{},Layout) && Unknown.Failure==EFailure::Input);
    Edited=Stems;
    Edited[0].Id=Edited[1].Id;
    assert(!Duplicate.Build(-1,0,Edited,{},Layout) && Duplicate.Failure==EFailure::Duplicate);
    FLimits Caps;
    Caps.MaxBatches=2;
    assert(!Tight.Build(-1,0,Stems,Caps,Layout) && Tight.Failure==EFailure::Draws);
    Caps.MaxBatches=3;
    Caps.MaxViewBatches=5;
    assert(!Views.Build(-1,0,Stems,Caps,Layout) && Views.Failure==EFailure::Draws);
}

void Echoes(FLayout Layout)
{
    FPage Wrong,Implicit,Swapped,Corrupt;
    const FTestMesh Birch(Stems[2]);
    assert(Wrong.Build(-1,0,Stems,{},Layout));
    assert(!Wrong.AcceptMesh(2,0,Birch,1) && Wrong.Failure==EFailure::Identity);
    assert(!Wrong.AcceptMesh(2,0,Birch,2) && !Wrong.Ready());
    assert(Implicit.Build(-1,0,Stems,{},Layout));
    assert(!Implicit.AcceptMesh(2,0,Birch) && Implicit.Failure==EFailure::Identity);
    assert(Swapped.Build(-1,0,Stems,{},Layout));
    assert(!Swapped.AcceptMesh(2,0,FTestMesh(Stems[0]),2) && Swapped.Failure==EFailure::Identity);
    assert(Corrupt.Build(-1,0,Stems,{},Layout));
    auto Bad=Birch;
    Bad.Indices.back()=3;
    assert(!Corrupt.AcceptMesh(2,0,Bad,2) && Corrupt.Failure==EFailure::Geometry && !Corrupt.Ready());
}

void Mixed(FLayout Layout)
{
    FPage Page,Split;
    TExchange<1> Ledger(FLimits{});
    assert(Page.Build(-1,0,Stems,Ledger.Available(),Layout));
    constexpr std::array<unsigned,4> Order{1,3,2,0};
    assert(Page.BatchCount==3 && Page.Cost.ViewBatches==6);
    assert(std::equal(Order.begin(),Order.end(),Page.Order.begin()));
    const FKey K{3,1,-1,0};
    const auto G=Ledger.Reserve(K,Page);
    assert(G);
    // Out-of-order section completion. No individual material can activate.
    for (unsigned I : {2u,0u,1u})
    {
        const auto& B=Page.Batches[I];
        assert(B.Binding==I && B.Count==(I==2 ? 2u : 1u));
        for (unsigned J=0; J<B.Count; ++J)
        {
            const auto& S=Stems[Page.Order[B.First+J]];
            assert(Page.AcceptMesh(I,J,FTestMesh(S),S.Binding));
        }
        assert(Page.Ready()==(I==1));
    }
    assert(Page.Cost.ActualVertices==12 && Page.Cost.ActualIndices==12);
    for (unsigned I=0; I<3; ++I)
    {
        assert(!Ledger.Activate(*G,Page,true));
        assert(Ledger.Submit(*G,Page,{I+1,12*MiB,4*MiB,1,true})==I);
        assert(Ledger.Recorded(*G,0,true));
    }
    assert(Ledger.Activate(*G,Page,true) && Ledger.Active(K));
    assert(!Ledger.Released(*G,false) && Ledger.Released(*G,true));
    assert(Ledger.Used().Sections==3 && Ledger.Used().ViewBatches==6);

    // Existing section caps still apply even inside a single binding.
    FLimits Caps;
    Caps.MaxVertices=VertexCap[1];
    assert(Split.Build(-1,0,Stems,Caps,Layout) && Split.BatchCount==4);
    assert(Split.Batches[2].Binding==2 && Split.Batches[3].Binding==2);
}
}

int main()
{
    FLayout Layout;
    Layout.AllowBirch=true;
    Layout.Views=2;
    Rejections(Layout);
    Echoes(Layout);
    Mixed(Layout);
}
