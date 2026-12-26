#pragma once
// Worker-local pure immutable source cache. Exact bit keys, fixed direct-mapped
// allocation, collisions are misses. No quantization, interpolation or shared state.
#include <bit>
#include <cmath>
#include <cstdint>
#include <vector>
namespace WildwoodStudio::RouteSampleMemo {
template<class Value,unsigned Power=17> class Cache {
    static_assert(Power>=1&&Power<=18);
    struct Entry {std::uint64_t X=0,Y=0;bool Valid=false;Value V{};};
    static constexpr std::size_t Count=std::size_t{1}<<Power;
    std::vector<Entry> Entries;
    std::uint64_t Requests_=0,Misses_=0;
    static std::uint64_t Hash(std::uint64_t V){
        V^=V>>30;V*=UINT64_C(0xbf58476d1ce4e5b9);V^=V>>27;V*=UINT64_C(0x94d049bb133111eb);return V^(V>>31);
    }
public:
    Cache():Entries(Count){}
    template<class Sample> Value Read(double X,double Y,const Sample& Source){
        ++Requests_;
        if(!std::isfinite(X)||!std::isfinite(Y)){++Misses_;return Source(X,Y);}
        const auto XB=std::bit_cast<std::uint64_t>(X),YB=std::bit_cast<std::uint64_t>(Y);
        auto& E=Entries[(Hash(XB)^std::rotl(Hash(YB),31))&(Count-1)];
        if(E.Valid&&E.X==XB&&E.Y==YB)return E.V;
        ++Misses_;E.V=Source(X,Y);E.X=XB;E.Y=YB;E.Valid=true;return E.V;
    }
    std::uint64_t Requests()const{return Requests_;}
    std::uint64_t Misses()const{return Misses_;}
    std::uint64_t Hits()const{return Requests_-Misses_;}
    std::size_t Bytes()const{return Entries.size()*sizeof(Entry);}
};
}
