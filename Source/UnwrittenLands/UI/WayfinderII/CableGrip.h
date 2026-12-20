#pragma once
#include <cstdint>

namespace WayfinderII
{
struct CableGrip
{
    using Id=std::uint64_t;
    Id Binding=0,Revision=0,Subject=0,Last=0;
    bool Live() const {return Binding!=0;}
    bool Begin(Id Now,Id Owner,Id Version,Id Span,bool Offered,bool Accepted)
    {
        if (Live() || !Owner || !Span || !Offered || !Accepted) return false;
        *this={Owner,Version,Span,Now};
        return true;
    }
    bool Matches(Id Owner,Id Version,Id Span) const
    {return Live() && Binding==Owner && Revision==Version && Subject==Span;}
    bool Step(Id Now,Id Painted,bool Release)
    {
        if (!Live() || Now<Painted || Now-Painted>1 || Now<Last || Now-Last>1) return false;
        if (Release) { *this={}; return true; }
        if (Last==Now) return false;
        Last=Now;
        return true;
    }
};
}
