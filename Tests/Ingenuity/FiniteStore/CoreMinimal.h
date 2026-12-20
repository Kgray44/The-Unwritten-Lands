#pragma once
// Isolated TestWaterDrive translation unit only. No game headers beyond
// PortV1 and ShaftPort need or should see this compatibility surface.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

using int64=std::int64_t;
using uint64=std::uint64_t;
constexpr uint64 MAX_uint64=~uint64{0};
struct FGuid
{
    unsigned A=0,B=0,C=0,D=0;
    bool operator==(const FGuid&) const=default;
    bool IsValid() const {return A || B || C || D;}
};
template<class T> class TOptional
{
    std::optional<T> Value;
public:
    TOptional()=default;
    TOptional(const T& Item):Value(Item){}
    bool IsSet() const {return Value.has_value();}
    const T& GetValue() const {return Value.value();}
    const T* operator->() const {return &GetValue();}
};
namespace FMath
{
inline bool IsFinite(double X) {return std::isfinite(X);}
inline double Abs(double X) {return std::abs(X);}
template<class T> T Min(T A,T B) {return std::min(A,B);}
}
