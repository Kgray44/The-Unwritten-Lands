#pragma once
#include <cstdint>
namespace WildwoodStudio::HanamiCompoundArt {
inline constexpr uint32_t Base=31u,Aggregate=32u,Shelf=64u,WaterReference=128u,WaterCandidate=256u,WideLow=512u,All=1023u;
inline constexpr bool Valid(uint32_t Bits){
 return (Bits&Base)==Base&&(Bits&~All)==0u&&(Bits&~Base)!=0u&&(Bits&(WaterReference|WaterCandidate))!=(WaterReference|WaterCandidate);
}
inline constexpr uint32_t Encode(uint32_t BaseBits,bool UseAggregate,bool UseShelf,unsigned WaterArm,bool UseWide){
 if(BaseBits!=Base||WaterArm>2u)return 0u;
 const auto Bits=BaseBits|(UseAggregate?Aggregate:0u)|(UseShelf?Shelf:0u)|(WaterArm==1u?WaterReference:WaterArm==2u?WaterCandidate:0u)|(UseWide?WideLow:0u);
 return Valid(Bits)?Bits:0u;
}
}
