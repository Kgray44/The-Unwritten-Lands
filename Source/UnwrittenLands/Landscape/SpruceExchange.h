#pragma once
#include "SpruceChanges.h"
#include "SpruceSections.h"
#include "../Performance/Streaming/TreeExchange.h"

namespace Living::SpruceFrame
{
// GT adapter only. The existing caller owns the O02 ticket and visible,
// pending and retiring components. Use an immobile Work per generation.
template<unsigned N>
std::optional<Budget::FGrant> Reserve(Budget::TExchange<N>& ledger,Budget::FKey key,
                                      const Work& w,const Snapshot* visible,bool bindingChanged)
{
    if (!IsInGameThread() || w.Failed || !key.Valid() || w.Next || !w.Selected) return {};
    const auto batch=w.Data.Read();
    const unsigned bit=Change::Bit(key.X,key.Y,batch.X,batch.Y);
    if (!bit || (visible && !(Change::Mask(*visible,w.Data,bindingChanged).value_or(0)&bit))) return {};
    return ledger.Reserve(key,w.Page);
}

enum class Push { Deferred, Staged, Cancel, Draining, Broken };

// Submit after all Pack calls on the worker have completed. A grant is
// consumed once even on failure. The caller handles cancellation and only
// calls Released after fences and actual resource teardown.
template<unsigned N,class Source,class Make,class Approved>
Push SubmitOne(Budget::TExchange<N>& ledger,Budget::FGrant grant,Budget::FPulse pulse,
               Work& w,std::span<Section> parts,const Source& source,AActor& island,
               UMaterialInterface& wind,const Make& make,const Approved& approved)
{
    if (!IsInGameThread() || !pulse.Current || w.Failed || !source.Current(w.Data.Read().Key) ||
        !w.Page.Ready() || parts.size()!=w.Page.BatchCount || w.Submitted>=w.Page.BatchCount) return Push::Cancel;
    const auto number=ledger.Submit(grant,w.Page,pulse);
    if (!number) return Push::Deferred;
    const double start=FPlatformTime::Seconds();
    UProceduralMeshComponent* component=(*number==w.Submitted && *number<parts.size()) ? make(*number) : nullptr;
    const bool ok=IsValid(component) && parts[*number].Submit(w,source,*component,island,wind,approved);
    const auto elapsed=Budget::U64(std::max(1.,std::ceil((FPlatformTime::Seconds()-start)*1.e6)));
    if (!ledger.Recorded(grant,elapsed,ok)) return Push::Broken;
    return ok ? Push::Staged : Push::Draining;
}

// Call in the owner's non-reentrant handoff, after its final shader,
// membership, upload, support, fallback and safe swap checks. No visibility
// or collision writes here. A caller without a proven swap must not promote.
// After success, expose Staged[i] via SetMeshSectionVisible(0,true) in the
// same handoff. Do not toggle component visibility or rebuild the proxy.
// Null visible is for a new page only. Its owner must keep the first complete
// accepted snapshot, then pass it on every subsequent replacement.
template<unsigned N,class Source,class Proof>
bool Activate(Budget::TExchange<N>& ledger,Budget::FGrant grant,Work& w,
              Snapshot* visible,const Source& source,const Proof& complete)
{
    if (!IsInGameThread() || !w.Ready() || !w.Selected) return false;
    const auto& k=grant.Key;
    const auto batch=w.Data.Read();
    const unsigned bit=Change::Bit(k.X,k.Y,batch.X,batch.Y);
    if (!bit || !source.Current(batch.Key) ||
        (visible && !(Change::Mask(*visible,w.Data,true).value_or(0)&bit))) return false;
    for (unsigned i=0;i<w.Selected;++i)
    {
        const auto index=w.Data.Orders()[w.Selection[i]].Index;
        const auto& m=*batch.Models[index];
        if (!I::Verify(batch.Key,source,batch,index,m.Id,m.Key)) return false;
    }
    if (!complete(grant,w) || !source.Current(batch.Key) || !ledger.Activate(grant,w.Page,true)) return false;
    return !visible || Change::Adopt(*visible,w.Data,k.X,k.Y);
}
}
