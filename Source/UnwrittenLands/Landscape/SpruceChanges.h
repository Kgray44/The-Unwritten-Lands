#pragma once
#include "SpruceFrame.h"

namespace Living::SpruceFrame
{
// Compare only copies of a sealed V3 grant. Cell index is a transient
// 4x4 bit inside one signed 64 m tile, never a generation key.
struct Change
{
    static constexpr unsigned Bit(int x,int y,int tileX,int tileY)
    {
        if (!F::Inside(tileX,tileY) || x<4*tileX || x>=4*tileX+4 ||
            y<4*tileY || y>=4*tileY+4) return 0;
        return 1u<<((y-4*tileY)*4+x-4*tileX);
    }
    static unsigned At(const Snapshot& s,unsigned j)
    {
        const auto& t=s.Rows[s.Items[j].Index].Tree;
        return Bit(int(std::floor(t.X/16.)),int(std::floor(t.Y/16.)),s.X,s.Y);
    }

    // A missing result is a different grant, not an empty change set.
    // A new binding (e.g. material revision) invalidates every occupied cell.
    static std::optional<unsigned> Mask(const Snapshot& visible,const Snapshot& next,bool bindingChanged)
    {
        if (!visible.Ticket.Valid() || visible.Ticket!=next.Ticket || visible.X!=next.X ||
            visible.Y!=next.Y || visible.Size!=next.Size || visible.Used!=next.Used) return {};
        unsigned bits=0;
        for (unsigned i=0;i<next.Size;++i)
        {
            const auto& a=visible.Rows[i];
            const auto& b=next.Rows[i];
            const auto& p=a.Tree;
            const auto& q=b.Tree;
            if (p.Id!=q.Id || p.Form!=q.Form || p.X!=q.X || p.Y!=q.Y || p.Z!=q.Z ||
                p.Yaw!=q.Yaw || p.Scale!=q.Scale || a.Mount!=b.Mount || a.Solid!=b.Solid ||
                a.Grade!=b.Grade || a.RootM!=b.RootM || a.CrownM!=b.CrownM || a.HeightM!=b.HeightM ||
                a.Slot!=b.Slot || a.Bank!=b.Bank || a.Growth.Exposure!=b.Growth.Exposure ||
                a.Growth.Maturity!=b.Growth.Maturity || visible.Models[i]!=next.Models[i]) return {};
        }
        for (unsigned j=0;j<next.Used;++j)
        {
            if (visible.Items[j].Index!=next.Items[j].Index) return {};
            if (bindingChanged || visible.Items[j].Lod!=next.Items[j].Lod) bits|=At(next,j);
        }
        return bits;
    }

    // After a successful complete-cell swap only. Do not advance hysteresis
    // for a deferred neighbour, a failed upload, or a declined reservation.
    // The caller retains the separate binding version per cell.
    static bool Adopt(Snapshot& visible,const Snapshot& next,int x,int y)
    {
        const unsigned bit=Bit(x,y,next.X,next.Y);
        const auto scope=Mask(visible,next,true);
        if (!scope || !(*scope&bit)) return false;
        for (unsigned j=0;j<next.Used;++j)
            if (At(next,j)==bit) visible.Items[j].Lod=next.Items[j].Lod;
        return true;
    }
};
}
