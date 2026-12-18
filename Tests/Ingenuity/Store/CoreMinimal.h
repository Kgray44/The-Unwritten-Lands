#pragma once
// Only for the isolated C++20 receipt test. Place this folder on that
// translation unit's include path, never the game's include path.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>

using int64=long long;
using uint64=unsigned long long;
constexpr uint64 MAX_uint64=~uint64(0);
struct FGuid
{
    unsigned A,B,C,D;
    bool operator==(const FGuid&) const=default;
    bool IsValid() const { return A || B || C || D; }
};
template<class V> using TOptional=std::optional<V>;
namespace FMath
{
inline bool IsFinite(double D) { return std::isfinite(D); }
inline double Abs(double D) { return std::abs(D); }
inline double Sign(double D) { return D>0. ? 1. : D<0. ? -1. : 0.; }
template<class V> V Min(V A,V B) { return std::min(A,B); }
}
#define TEXT(x) x
#define UE_LOG(category,level,...) do { std::printf(__VA_ARGS__); std::puts(""); } while(false)
