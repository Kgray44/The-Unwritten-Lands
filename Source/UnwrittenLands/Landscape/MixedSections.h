#pragma once
#include "MixedFrame.h"
#include "SpruceExchange.h"

namespace Living::MixedFrame
{
namespace B=S::Budget;

// One host-owned visit with one sealed palette under the same O02 grant. Do
// not reinterpret a sequence of partial cells as complete initial coverage.
struct Front
{
    B::FKey Active{};
    Choice Visible;
};
enum class State { Declined,Unchanged,Empty,Prepared };
class Cell
{
    Choice Requested;
    B::FPage Page;
    B::FKey Generation{},Before{};
    B::FGrant Grant{};
    struct Range { unsigned Batch,First,Length; Witness Stamp; };
    std::array<Range,Capacity> Vertex{};
    std::array<TWeakObjectPtr<UProceduralMeshComponent>,Capacity> Staged{};
    std::array<TWeakObjectPtr<UMaterialInterface>,3> Materials{};
    TWeakObjectPtr<AActor> Island;
    unsigned Packed{},Submitted{},Checked{};
    bool Failed{};
    bool Fail(){Failed=true;return false;}
    S::Push Reject(){Failed=true;return S::Push::Cancel;}
    A::Batch Batch() const {return Requested.Tile()->Read();}
    const A::Certified& Reader() const {return *Requested.Tile()->Reader();}

    static bool Master(unsigned binding,UMaterialInterface* wind)
    {
        if (!IsValid(wind) || !IsValid(wind->GetMaterial())) return false;
        const auto name=wind->GetMaterial()->GetName();
        return (binding==0 && name==TEXT("M_ProvinceSpruce")) ||
               (binding==1 && name==TEXT("M_ProvinceMaple")) ||
               (binding==2 && name==TEXT("M_ProvinceBirch"));
    }
    bool Warmed(unsigned number) const
    {
        const auto& b=Page.Batches[number];
        return b.Binding<Materials.size() && Master(b.Binding,Materials[b.Binding].Get()) &&
            S::Primed(Staged[number].Get(),Island.Get(),
            Materials[b.Binding].Get(),Generation.X,Generation.Y);
    }

    // Use registered island-relative positions in double precision and
    // independently check the GPU float position path. Never fit to UV half.
    struct ObservedPoses { R::Frame Original,Uploaded; };
    std::optional<ObservedPoses> ReadPose(unsigned i,const F::Row& r) const
    {
        const auto& [batch,start,count,stamp]=Vertex[i];
        if (batch>=Submitted || !Warmed(batch)) return {};
        auto* c=Staged[batch].Get();
        auto* s=c->GetProcMeshSection(0);
        if (!s || s->bEnableCollision || start>unsigned(s->ProcVertexBuffer.Num()) ||
            count>unsigned(s->ProcVertexBuffer.Num())-start) return {};
        const auto pose=c->GetComponentTransform().GetRelativeTransform(
            Island->GetRootComponent()->GetComponentTransform());
        if (!pose.Equals(c->GetRelativeTransform(),.001)) return {};
        const auto [index,lod,binding]=Requested.Orders()[i];
        const auto roster=Batch();
        if (binding!=Page.Batches[batch].Binding || index>=roster.Models.size() ||
            roster.Binding(index)!=binding) return {};
        const auto serial=A::Serial(roster.Models[index]);
        const S::Basis wind(r,serial,Generation.X,Generation.Y);
        const auto measure=[&](bool single)
        {
            bool channels=true;
            auto frame=ReadSpecies(r,serial,binding,lod,count,stamp,[&](unsigned j)
            {
                const auto& v=s->ProcVertexBuffer[int32(start+j)];
                channels=channels && std::abs(v.UV2.Y-wind.Radians)<1.e-6 &&
                    std::abs(v.UV3.X-wind.Scale)<1.e-6 && v.UV3.Y==wind.Phase;
                const FVector xyz=single ? FVector(FVector3f(v.Position)) : v.Position;
                const auto p=pose.TransformPosition(xyz);
                return Sample{{v.UV1.X,v.UV1.Y,v.UV2.X},{p.X,p.Y,p.Z}};
            });
            if (!channels) frame.reset();
            return frame;
        };
        const auto original=measure(false);
        const auto uploaded=measure(true);
        if (!original || !uploaded) return {};
        return ObservedPoses{*original,*uploaded};
    }

public:
    Cell()=default;
    Cell(const Cell&)=delete;
    Cell& operator=(const Cell&)=delete;
    unsigned Sections() const {return Page.BatchCount;}
    unsigned Remaining() const {return unsigned(Requested.Orders().size())-Checked;}
    B::FGrant Receipt() const {return Grant;}
    const B::FCost& Cost() const {return Page.Cost;}
    // Use only after Activate succeeds, within that same handoff.
    UProceduralMeshComponent* Component(unsigned i) const {return i<Submitted ? Staged[i].Get() : nullptr;}

    State Begin(const Roster& tile,B::FKey key,const Front& front,bool bindingChanged,
                std::span<const S::View> views,S::Quality quality,const B::FLimits& room,B::FLayout layout)
    {
        if (Generation.Valid() || !key.Valid()) return State::Declined;
        Before=front.Active;
        const Choice* prior=Before.Valid() ? &front.Visible : nullptr;
        if ((prior && (Before.Visit!=key.Visit || Before.X!=key.X || Before.Y!=key.Y ||
                        Before.Revision>=key.Revision)) ||
            !Requested.Select(tile,key.X,key.Y,views,quality,prior)) return State::Declined;
        if (prior && Requested.Same(*prior) && !bindingChanged) return State::Unchanged;
        const auto items=Requested.Orders();
        if (items.empty()) return State::Empty;
        if (layout.AllowBirch!=(Batch().Set==Palette::Trio)) return State::Declined;
        if (layout.Views<views.size() || layout.ProcVertexBytes<sizeof(FProcMeshVertex) ||
            layout.SourceVertexBytes<sizeof(M::Vertex) || layout.PlanBytes<sizeof(A::Record) ||
            layout.ExtraCpuBytes<sizeof(Cell)+sizeof(Roster)+Capacity*(sizeof(B::FStem)+sizeof(FProcMeshSection)))
            return State::Declined;
        const auto batch=Batch();
        std::array<B::FStem,Capacity> stems{};
        for (unsigned j=0;j<items.size();++j)
        {
            const auto [index,lod,binding]=items[j];
            const auto& t=batch.Rows[index].Tree;
            stems[j]={t.Id,A::Serial(batch.Models[index]),t.X,t.Y,lod,binding};
        }
        if (!Page.Build(batch.X,batch.Y,{stems.data(),items.size()},room,layout) ||
            !Page.BatchCount || Page.BatchCount>Capacity) return State::Declined;
        Generation=key;
        return State::Prepared;
    }

    template<unsigned N>
    bool Reserve(B::TExchange<N>& ledger)
    {
        if (!IsInGameThread() || !Generation.Valid() || Grant.Serial ||
            (Before.Valid() && !ledger.Active(Before))) return false;
        const auto g=ledger.Reserve(Generation,Page);
        if (!g) return false;
        Grant=*g;
        return true;
    }

    // Detached ordered work, one fresh FProcMeshSection per call. The host
    // supplies a stable array kept through submission and the release fence.
private:
    std::array<const FProcMeshSection*,Capacity> Parts{};
public:
    template<class Source>
    bool Pack(const Source& src,FProcMeshSection& part)
    {
        if (!Grant.Serial || Failed || Packed>=Sections() || part.ProcVertexBuffer.Num() ||
            part.ProcIndexBuffer.Num() || part.ProcVertexBuffer.Max() || part.ProcIndexBuffer.Max() ||
            part.SectionLocalBox.IsValid) return Fail();
        const auto b=Batch();
        const auto& section=Page.Batches[Packed];
        if (!src.Current(b.Key) || section.CellX!=Generation.X || section.CellY!=Generation.Y ||
            section.Binding>=Materials.size() || !section.Count || section.Vertices>65536u || section.Indices>196608u ||
            section.First+section.Count>Requested.Orders().size()) return Fail();
        part.ProcVertexBuffer.Reserve(int32(section.Vertices));
        part.ProcIndexBuffer.Reserve(int32(section.Indices));
        M::Mesh mesh;
        for (unsigned n=0;n<section.Count;++n)
        {
            const auto i=Page.Order[section.First+n];
            if (i>=Requested.Orders().size()) return Fail();
            const auto [index,lod,binding]=Requested.Orders()[i];
            const auto& r=b.Rows[index];
            const auto key=A::Serial(b.Models[index]);
            const S::Basis basis(r,key,Generation.X,Generation.Y);
            const auto out=Reader().Emit(b.Key,src,index,lod,mesh);
            if (!out || binding!=section.Binding ||
                !Channel(binding,*out,basis) || !Page.AcceptMesh(Packed,n,mesh,binding)) return Fail();
            const auto profile=Species(r.Tree.Form,binding);
            if (!profile || b.Binding(index)!=binding) return Fail();
            const S::Envelope bounds{profile->CrownM,profile->DepthM,profile->HeightM};
            const auto stamp=Remember(mesh,r.Tree.Form);
            if (!stamp.Length) return Fail();
            Vertex[i]={Packed,unsigned(part.ProcVertexBuffer.Num()),stamp.Length,stamp};
            if (!S::Append(part,basis,mesh,bounds)) return Fail();
        }
        part.SectionLocalBox=part.SectionLocalBox.ExpandBy(FVector(53.,53.,9.));
        part.bEnableCollision=false;
        part.bSectionVisible=false;
        Parts[Packed++]=&part;
        return src.Current(b.Key) ? true : Fail();
    }

    // Make returns a fresh transient component owned by island. Material
    // returns a shader-ready approved MID or null for the requested binding.
    template<unsigned N,class Source,class Make,class Material>
    S::Push SubmitOne(B::TExchange<N>& ledger,B::FPulse pulse,const Source& src,AActor& island,
                      const Make& make,const Material& material)
    {
        if (!IsInGameThread() || !Grant.Serial || Failed || !pulse.Current ||
            !src.Current(Batch().Key) || Packed!=Sections() || Submitted>=Packed || !Page.Ready() ||
            island.IsHidden() || !island.GetRootComponent() || (Submitted && Island.Get()!=&island))
            return Reject();
        const auto i=ledger.Submit(Grant,Page,pulse);
        if (!i) return S::Push::Deferred;
        const double start=FPlatformTime::Seconds();
        const auto stage=[&]()
        {
            if (*i!=Submitted) return false;
            const auto& b=Page.Batches[*i];
            const auto* s=Parts[*i];
            if (b.Binding>=Materials.size() || !s || s->bSectionVisible || s->bEnableCollision ||
                unsigned(s->ProcVertexBuffer.Num())!=b.ActualVertices ||
                unsigned(s->ProcIndexBuffer.Num())!=b.ActualIndices) return false;
            UMaterialInterface* wind=material(b.Binding);
            if (!Master(b.Binding,wind) ||
                (*i && Page.Batches[*i-1].Binding==b.Binding && Materials[b.Binding].Get()!=wind)) return false;
            UProceduralMeshComponent* c=make(*i);
            if (!IsValid(c) || c->IsRegistered() || c->GetNumSections()!=0 || c->GetOwner()!=&island ||
                !c->HasAnyFlags(RF_Transient) || !S::Warm(*c,island,*wind,b.CellX,b.CellY,*s)) return false;
            Island=&island;
            Materials[b.Binding]=wind;
            Staged[Submitted++]=c;
            return src.Current(Batch().Key);
        };
        const bool ok=stage();
        const auto elapsed=B::U64(std::max(1.,std::ceil((FPlatformTime::Seconds()-start)*1.e6)));
        if (!ok) Failed=true;
        if (!ledger.Recorded(Grant,elapsed,ok)) {Failed=true; return S::Push::Broken;}
        return ok ? S::Push::Staged : S::Push::Draining;
    }

    // After all proxies are warm. Each validation performs the two V3
    // footprint reads for exactly one stem. Body returns an actual measured
    // registration with matching identity, mount, slot and capsule. Ignore
    // its visual frame and use the registered PMC samples instead.
    bool Ready() const
    {
        if (!IsInGameThread() || !Grant.Serial || Failed || Submitted!=Sections()) return false;
        for (unsigned i=0;i<Submitted;++i) if (!Warmed(i)) return false;
        return true;
    }
    template<class Source,class Body>
    bool CheckOne(const Source& src,const Body& body)
    {
        if (!Ready() || !Remaining()) return false;
        if (!src.Current(Batch().Key)) return Fail();
        const auto b=Batch();
        const auto i=Requested.Orders()[Checked].Index;
        const auto& r=b.Rows[i];
        auto actual=body(r.Tree.Id);
        const auto observed=ReadPose(Checked,r);
        if (!actual || !observed) return Fail();
        actual->Visual=observed->Original;
        if (!Reader().RegisteredBoth(b.Key,src,i,A::Serial(b.Models[i]),*actual,observed->Uploaded)) return Fail();
        ++Checked;
        return true;
    }

    // Optional early-out before a submission. Mandatory again on the GT
    // at activation. On refusal keep the prior cover, cancel the grant,
    // release only after outstanding worker and render resources drain.
    Readiness Review(const Front& front,std::span<const S::View> views,S::Quality quality) const
    {
        if (!IsInGameThread() || !Generation.Valid() || front.Active!=Before)
            return Readiness::Invalid;
        const auto cost=ViewCharge(Sections(),Page.Cost.ViewBatches,views.size());
        if (cost!=Readiness::Usable) return cost;
        return Requested.Review(views,quality,Before.Valid() ? &front.Visible : nullptr);
    }

    // No partial exposure. Complete attests unchanged authority, readbacks,
    // membership, materials, all uploads, safe swap and old-cover retirement.
    // Only after success in this same GT handoff may the owning caller reveal
    // ALL sections with SetMeshSectionVisible(0,true). Never touch collision.
    template<unsigned N,class Source,class Proof>
    bool Activate(B::TExchange<N>& ledger,Front& front,const Source& src,
                  std::span<const S::View> latest,S::Quality quality,const Proof& complete)
    {
        if (!Ready() || Remaining() || Review(front,latest,quality)!=Readiness::Usable ||
            (Before.Valid() && !ledger.Active(Before)) || !src.Current(Batch().Key) ||
            !complete(Grant,*this) || !src.Current(Batch().Key) || !ledger.Activate(Grant,Page,true)) return false;
        front={Generation,Requested};
        return true;
    }
};
}
