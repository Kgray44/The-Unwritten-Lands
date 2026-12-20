#pragma once
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/FallRock.h"

// Optional CPU check for the retained survey arrays in a Core test.
// No second terrain generation. Never invoke on the game thread.
namespace Verdant::Aesthetica::FallRock::Test
{
template<class Read,class Keep>
bool Replay(const Partition& p,Index count,std::span<const Index> source,
            const Read& read,const Keep& current)
{
    if (!current() || !count || count>MaxNodes || source.size()>6*count || source.size()%3 ||
        p.Moved.empty() || p.Moved.size()>MaxMoved || p.Vertices.size()>MaxCopies ||
        p.Moved.size()*3!=p.Cliff.size() || p.Plain.size()+p.Cliff.size()!=source.size() ||
        p.Locate(-3) || p.Locate(1) || p.Locate(int(source.size()))) return false;
    std::vector<std::uint8_t> use(count,0);
    for (const auto& v:p.Vertices)
    {
        if (v.Original>=count || use[v.Original] || !(v.BankY>=0.f && v.BankY<=Rim)) return false;
        const Sample s=read(v.Original);
        if (s.Flooded || s.Sand || s.Green-s.Blue>4 || s.Zcm<710.) return false;
        use[v.Original]=v.BankY==Rim ? 1 : 2;
    }
    Index plain=0,cliff=0;
    for (Index i=0;i<source.size();i+=3)
    {
        if (!(i%12288) && !current()) return false;
        const auto a=p.Locate(int(i));
        if (!a || (a->Section!=0 && a->Section!=2)) return false;
        const bool projected=a->Section==2;
        Index& next=projected ? cliff : plain;
        const auto& indices=projected ? p.Cliff : p.Plain;
        if (a->First!=next || next+2>=indices.size()) return false;
        bool interior=false;
        for (Index j=0;j<3;++j)
        {
            const auto k=indices[next++];
            if (projected && k>=p.Vertices.size()) return false;
            const auto id=projected ? p.Vertices[k].Original : k;
            if (id>=count || id!=source[i+j]) return false;
            if (use[id]==2) interior=true;
        }
        // Every active vertex's entire incident set goes to slot 2.
        // A source vertex shared across slots must be in the neutral rim.
        if (interior!=projected) return false;
    }
    return plain==p.Plain.size() && cliff==p.Cliff.size() && current();
}
}
