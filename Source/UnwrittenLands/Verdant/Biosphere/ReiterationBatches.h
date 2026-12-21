#pragma once
#include "ReiterationPlan.h"

namespace Verdant::Biosphere::Woodland::ReiterationTrial
{
// Staging only. Keep the two original rosters separate, including members
// without a new branch. A slot never identifies a HISM render index.
struct Batch
{
    unsigned Group{};
    std::string_view Mesh;
    std::vector<Donor> Members;
};

struct Batches
{
    static constexpr unsigned Unchanged=8;
    std::array<Batch,18> Draws{};
    unsigned Nonempty() const
    {
        unsigned n=0;
        for (const auto& draw:Draws) n+=!draw.Members.empty();
        return n;
    }

    template<class Host>
    static std::optional<Batches> Stage(const Plan& plan,const Ticket& key,const Baseline& base,const Host& host)
    {
        const auto choices=plan.Preview(key,host);
        if (!choices || !host.Current(key,base)) return {};
        const auto rows=base.Belt.Rows();
        Batches table;
        std::size_t next=0;
        const auto match=[&](unsigned i,std::uint64_t id,unsigned)
        {
            return i<rows.size() && rows[i].Tree.Id==id;
        };
        const auto stage=[&](const Stem& tree,unsigned i,unsigned body,unsigned ordinal)
        {
            const unsigned group=11000u+tree.Form;
            const auto resolve=[&](unsigned sector)
            {
                return key.Recipe==Palmar ? P::Resolve(group,sector) : A::Resolve(group,sector);
            };
            const auto parent=resolve(0);
            if (!parent || !host.Original(key,i,rows[i],group,parent->Parent)) return false;
            unsigned slot=Unchanged;
            std::string_view mesh=parent->Parent;
            if (next<choices->size() && (*choices)[next].Owner.Row==i)
            {
                const auto& selected=(*choices)[next++];
                const auto art=resolve(selected.Sector);
                if (!art || selected.Owner.Group!=group || selected.Owner.Carrier!=body ||
                    selected.Owner.Ordinal!=ordinal || !L::Sector::Same(tree,selected.Tree) ||
                    std::string_view(art->Mesh)!=selected.Art.Mesh ||
                    std::string_view(art->Parent)!=selected.Art.Parent) return false;
                slot=selected.Sector;
                mesh=art->Mesh;
            }
            auto& batch=table.Draws[(group==SugarStand::Group ? 0 : 9)+slot];
            if (!batch.Members.empty() && (batch.Group!=group || batch.Mesh!=mesh ||
                batch.Members.back().Ordinal>=ordinal)) return false;
            batch.Group=group;
            batch.Mesh=mesh;
            batch.Members.push_back({i,body,ordinal,group});
            return true;
        };
        if (!ShoulderStand::Bind(base.Land,base.Parents,base.Belt,base.Version,base.Display,unsigned(rows.size()),
                base.Belt.Stats().Physical,match,stage) || next!=choices->size() ||
            !host.Current(key,base) || !plan.Preview(key,host)) return {};
        return table;
    }
};
}
