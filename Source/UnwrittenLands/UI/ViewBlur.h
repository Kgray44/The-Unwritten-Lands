#pragma once

namespace WayfinderBlur
{
enum class View { Walk, Workshop, OpticalPawn, Other };

// A negative result leaves the authored view unchanged. Preserve the
// original explicit pawn preference during photography and control runs.
constexpr int Resolve(View Target, int Saved, bool Reduced, bool Trial)
{
    if (Target==View::Other || (!Trial && Target==View::Workshop)) return -1;
    if (!Trial || Target==View::OpticalPawn) return Saved;
    return Reduced || Saved<0 ? 0 : Saved;
}
}
