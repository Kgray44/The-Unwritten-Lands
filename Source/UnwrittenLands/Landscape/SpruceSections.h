#pragma once
#include "SpruceFrame.h"
#include "../Verdant/Arbor/TreeGeometry.h"
#include "../Performance/Streaming/TreeBatch.h"
#include "ProceduralMeshComponent.h"
#include "Materials/Material.h"
#include "GameFramework/Actor.h"

namespace Living::SpruceFrame
{
namespace Budget=Unwritten::Streaming::TreeBatch;

// UV2 encodes the approved island yaw. Arbor's batch material consumes
// world positions. As in LivingLandscape, only a translated island is
// compatible. Never replace the old surface under a divergent transform.
inline bool WindFrame(const AActor& actor)
{
    return actor.GetRootComponent() && !actor.GetActorTransform().ContainsNaN() &&
        actor.GetActorScale3D().Equals(FVector::OneVector) && actor.GetActorRotation().IsNearlyZero();
}

// Shared by the optional mixed cell and the original spruce control.
// Caller verifies a new transient component, owner, ticket and material.
inline bool Warm(UProceduralMeshComponent& out,AActor& island,UMaterialInterface& wind,
                 int x,int y,const FProcMeshSection& Surface)
{
    if (!WindFrame(island)) return false;
    const FTransform pose(FVector(x*1600.,y*1600.,0.));
    out.SetupAttachment(island.GetRootComponent());
    out.SetRelativeTransform(pose);
    out.SetVisibility(true);
    out.SetCanEverAffectNavigation(false);
    out.SetGenerateOverlapEvents(false);
    out.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    out.SetCastShadow(true);
    out.SetMaterial(0,&wind);
    out.SetProcMeshSection(0,Surface);
    out.RegisterComponent();
    const auto* actual=out.GetProcMeshSection(0);
    if (!actual || actual->bEnableCollision || out.GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
        !out.IsRegistered() || !out.IsVisible() || actual->bSectionVisible || out.GetMaterial(0)!=&wind ||
        !out.GetRelativeTransform().Equals(pose,.001) || out.GetAttachParent()!=island.GetRootComponent() ||
        actual->ProcVertexBuffer.Num()!=Surface.ProcVertexBuffer.Num() ||
        actual->ProcIndexBuffer.Num()!=Surface.ProcIndexBuffer.Num()) return false;
    return true;
}

inline bool Primed(const UProceduralMeshComponent* c,const AActor* island,
                   const UMaterialInterface* material,int x,int y)
{
    if (!c || !island || !WindFrame(*island) || island->IsHidden() || !material || c->GetOwner()!=island ||
        !c->IsRegistered() || c->GetAttachParent()!=island->GetRootComponent() ||
        !c->IsVisible() || c->GetNumSections()!=1 || c->IsMeshSectionVisible(0) ||
        c->GetCollisionEnabled()!=ECollisionEnabled::NoCollision || c->GetMaterial(0)!=material ||
        c->IsPSOPrecaching() || !c->IsRenderStateCreated() || c->IsRenderStateDirty() ||
        !c->GetSceneProxy()) return false;
    const FTransform pose(FVector(x*1600.,y*1600.,0.));
    return c->GetRelativeTransform().Equals(pose,.001);
}

// No allocator, job or actor owner here. Feed one complete, copied V3 tile
// to the shared budget. Staging belongs to the caller and is discarded on
// any failure. Extra bytes include live predecessor, fences and allocator slack.
struct Cell {int X,Y;};
struct Work
{
    Snapshot Data;
    Budget::FPage Page;
    std::array<unsigned,F::MaxRows> Selection{};
    // These weak references stay under the existing owner's lifetime.
    std::array<TWeakObjectPtr<UProceduralMeshComponent>,Budget::MaxStems> Staged{};
    TWeakObjectPtr<UMaterialInterface> Material;
    TWeakObjectPtr<AActor> Island;
    unsigned Selected=0;
    bool Failed=false;
    unsigned Next=0,Submitted=0;
    Work()=default;
    Work(const Work&)=delete;
    Work& operator=(const Work&)=delete;

    bool Begin(const Key& key,const I::Batch& input,std::span<const View> views,Quality tier,
               const Snapshot* previous,const Budget::FLimits& limits,Budget::FLayout layout,std::optional<Cell> cell={})
    {
        if (Failed || !Data.Capture(key,input,views,tier,previous)) return Fail();
        const auto batch=Data.Read();
        const auto orders=Data.Orders();
        if (cell && (cell->X<input.X*4 || cell->X>=input.X*4+4 ||
                     cell->Y<input.Y*4 || cell->Y>=input.Y*4+4)) return Fail();
        if (layout.Views<views.size() || layout.ProcVertexBytes<sizeof(FProcMeshVertex) ||
            layout.SourceVertexBytes<sizeof(M::Vertex) || layout.PlanBytes<sizeof(M::Plan) ||
            layout.ExtraCpuBytes<sizeof(Work)+sizeof(Budget::FStem)*F::MaxRows) return Fail();
        std::array<Budget::FStem,F::MaxRows> stems{};
        for (unsigned j=0;j<orders.size();++j)
        {
            const auto [index,lod]=orders[j];
            const auto& t=batch.Rows[index].Tree;
            if (cell && (std::floor(t.X/16.)!=cell->X || std::floor(t.Y/16.)!=cell->Y)) continue;
            Selection[Selected]=j;
            stems[Selected++]={t.Id,batch.Models[index]->Key,t.X,t.Y,lod};
        }
        if (!Selected) return layout.ExtraCpuBytes<=limits.MaxCpuBytes &&
            layout.ExtraGpuBytes<=limits.MaxGpuBytes ? true : Fail();
        return Page.Build(input.X,input.Y,std::span<const Budget::FStem>(stems.data(),Selected),limits,layout)
            ? true : Fail();
    }
    bool Ready()
    {
        if (!IsInGameThread() || Failed || !Data.Read().Key.Valid()) return false;
        if (!Selected) return true;
        if (!Page.Ready() || Next!=Page.BatchCount || Submitted!=Next ||
            !Island.IsValid() || Island->IsHidden() || !Material.IsValid()) return false;
        for (unsigned i=0;i<Next;++i)
        {
            const auto& b=Page.Batches[i];
            if (!Primed(Staged[i].Get(),Island.Get(),Material.Get(),b.CellX,b.CellY)) return false;
        }
        return true; // host still checks upload fence and all required passes
    }
    bool Fail(){Failed=true;return false;}
};

inline FVector Axis(const std::array<double,3>& a){return FVector(a[0],a[1],a[2]);}

struct Envelope {double CrownM,DepthM,HeightM;};
inline bool Append(FProcMeshSection& s,const Basis& basis,const M::Mesh& mesh,
                   const Envelope& e={M::Plan::CrownM,M::Plan::DepthM,M::Plan::HeightM})
{
    const int32 base=s.ProcVertexBuffer.Num();
    if (mesh.Vertices.empty() || mesh.Indices.empty() || mesh.Indices.size()%3 ||
        mesh.Vertices.size()>size_t(s.ProcVertexBuffer.Max()-base) ||
        mesh.Indices.size()>size_t(s.ProcIndexBuffer.Max()-s.ProcIndexBuffer.Num())) return false;
    for (const auto& p:mesh.Vertices)
    {
        if (!(std::abs(p.U)<65504.f && std::abs(p.V)<65504.f &&
              std::hypot(p.X,p.Y)<=100.*e.CrownM+.01 &&
              p.Z>=-100.*e.DepthM-.01 && p.Z<=100.*e.HeightM+.01 &&
              p.R>=0.f && p.R<=1.f && p.G>=0.f && p.G<=1.f &&
              p.B>=0.f && p.B<=1.f && p.A>=0.f && p.A<=1.f)) return false;
        const FVector n=Axis(basis.Rotate(p.NX,p.NY,p.NZ));
        const FVector t=Axis(basis.Rotate(p.TX,p.TY,p.TZ));
        if (!(FMath::Abs(n.SizeSquared()-1.)<.01 && FMath::Abs(t.SizeSquared()-1.)<.01 &&
              FMath::Abs(FVector::DotProduct(n,t))<.01)) return false;
        auto& v=s.ProcVertexBuffer.AddDefaulted_GetRef();
        v.Position=Axis(basis.Point(p.X,p.Y,p.Z));
        v.Normal=n;
        v.Tangent=FProcMeshTangent(t,false);
        v.Color=FLinearColor(p.R,p.G,p.B,p.A).ToFColor(false);
        v.UV0=FVector2D(p.U,p.V);
        v.UV1=FVector2D(p.X,p.Y);
        v.UV2=FVector2D(p.Z,basis.Radians);
        v.UV3=FVector2D(basis.Scale,basis.Phase);
        s.SectionLocalBox+=v.Position;
    }
    for (uint32 i:mesh.Indices)
    {
        if (i>=mesh.Vertices.size()) return false;
        s.ProcIndexBuffer.Add(uint32(base)+i);
    }
    return true;
}

// One geometry grant at a time. This part has no UObject or render state.
// Retain all sections until Page.Ready(), then submit one per grant.
class Section
{
    FProcMeshSection Surface;
    Key Ticket{};
    int TileX{},TileY{},CellX{},CellY{};
    unsigned Number=0;
    const Work* Owner=nullptr;
public:
    Section()=default;
    Section(const Section&)=delete;
    Section& operator=(const Section&)=delete;
    template<class Source>
    bool Pack(Work& w,const Source& source)
    {
        const auto batch=w.Data.Read();
        if (Owner || w.Failed || w.Next>=w.Page.BatchCount || !source.Current(batch.Key)) return w.Fail();
        Owner=&w; Number=w.Next;
        Ticket=batch.Key; TileX=batch.X; TileY=batch.Y;
        const auto& b=w.Page.Batches[Number];
        CellX=b.CellX; CellY=b.CellY;
        if (!b.Count || !b.Vertices || !b.Indices || b.Vertices>65536u || b.Indices>196608u ||
            CellX<TileX*4 || CellX>=TileX*4+4 || CellY<TileY*4 || CellY>=TileY*4+4) return w.Fail();
        Surface.ProcVertexBuffer.Reserve(int32(b.Vertices));
        Surface.ProcIndexBuffer.Reserve(int32(b.Indices));
        M::Mesh tree;
        for (unsigned offset=0;offset<b.Count;++offset)
        {
            if (b.First+offset>=w.Selected) return w.Fail();
            const auto j=w.Page.Order[b.First+offset];
            if (j>=w.Selected) return w.Fail();
            const auto [index,lod]=w.Data.Orders()[w.Selection[j]];
            const auto& r=batch.Rows[index];
            const auto& m=*batch.Models[index];
            if (std::floor(r.Tree.X/16.)!=CellX || std::floor(r.Tree.Y/16.)!=CellY ||
                !I::Verify(Ticket,source,batch,index,m.Id,m.Key)) return w.Fail();
            if (lod>=4 || !M::Build(m,lod,tree) || tree.Id!=m.Id || tree.Key!=m.Key || tree.Lod!=lod ||
                tree.Vertices.size()>M::MaxVertices[lod] || tree.Indices.size()>M::MaxIndices[lod] ||
                !w.Page.AcceptMesh(Number,offset,tree) ||
                !Append(Surface,Basis(r,m.Key,CellX,CellY),tree)) return w.Fail();
        }
        // 35/35/8 cm in stem axes, maximum yaw projection, maximum scale.
        Surface.SectionLocalBox=Surface.SectionLocalBox.ExpandBy(FVector(53.,53.,9.));
        Surface.bEnableCollision=false;
        // The proxy allocates buffers for an invisible section. Hiding
        // the component instead can suppress proxy creation altogether.
        Surface.bSectionVisible=false;
        ++w.Next;
        return source.Current(Ticket) ? true : w.Fail();
    }

    // A fresh component with its sole section hidden, from the existing owner. The
    // material callback must verify Arbor's UV1-3 batch material and shader
    // readiness. The stock local-position wind graph is incompatible.
    template<class Source,class MaterialReady>
    bool Submit(Work& w,const Source& source,UProceduralMeshComponent& out,AActor& island,
                UMaterialInterface& wind,const MaterialReady& approved)
    {
        if (!IsInGameThread() || Owner!=&w || w.Failed || Number!=w.Submitted ||
            w.Next!=w.Page.BatchCount || !w.Page.Ready() ||
            !source.Current(Ticket) || out.IsRegistered() || out.GetNumSections()!=0 ||
            island.IsHidden() || (Number && (w.Material.Get()!=&wind || w.Island.Get()!=&island)) ||
            out.GetOwner()!=&island || !out.HasAnyFlags(RF_Transient) || !island.GetRootComponent() ||
            !approved(wind) || !wind.GetMaterial() || wind.GetMaterial()->GetName()!=TEXT("M_ProvinceSpruce")) return w.Fail();
        const auto batch=w.Data.Read();
        if (batch.Key!=Ticket || batch.X!=TileX || batch.Y!=TileY) return w.Fail();
        const auto& b=w.Page.Batches[Number];
        for (unsigned i=0;i<b.Count;++i)
        {
            const auto index=w.Data.Orders()[w.Selection[w.Page.Order[b.First+i]]].Index;
            const auto& m=*batch.Models[index];
            if (!I::Verify(Ticket,source,batch,index,m.Id,m.Key)) return w.Fail();
        }
        if (!Warm(out,island,wind,CellX,CellY,Surface) || !source.Current(Ticket)) return w.Fail();
        w.Island=&island;
        w.Material=&wind;
        w.Staged[Number]=&out;
        ++w.Submitted;
        return true;
    }
};
}
