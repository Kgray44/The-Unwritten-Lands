#pragma once
#include <cstdint>

namespace WayfinderII
{
struct MeterContact
{
    std::uint64_t Item=0;
    int Pin=-1;
    constexpr bool Valid() const { return Item && (Pin==0 || Pin==1); }
    constexpr bool Same(MeterContact Other) const
    {return Valid() && Other.Item==Item && Other.Pin==Pin;}
    constexpr bool Accept(MeterContact Visible,MeterContact Hit,bool Fresh,bool Still) const
    {return Fresh && Still && Same(Visible) && Same(Hit);}
};
}
