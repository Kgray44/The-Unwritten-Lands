#pragma once
#include <charconv>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <optional>
#include <string>

namespace Keystone
{
// Stock dimensions are exact micrometres. Bounds match the history page's
// 1,000,000 mm limit. Never quantize an observation without permission.
using Microns = std::int64_t;
inline constexpr Microns MaxLength = 1'000'000'000;
inline constexpr Microns Inch = 25'400;
enum class Unit { Millimetres, Metres, Inches };

inline std::optional<Microns> ReadLength(double value, Unit unit)
{
    double scaled;
    switch (unit)
    {
        case Unit::Millimetres: scaled = value * 1000; break;
        case Unit::Metres: scaled = value * 1'000'000; break;
        case Unit::Inches: scaled = value * Inch; break;
        default: return {};
    }
    if (!std::isfinite(scaled) || scaled < 1 || scaled > MaxLength) return {};
    const double nearest = std::round(scaled);
    // Binary conversion noise only, below one millionth of a micrometre.
    if (std::abs(scaled - nearest) > 0.000001) return {};
    return static_cast<Microns>(nearest);
}

struct Reading
{
    Microns Original;
    std::string Text;
    bool Approximate;
};

// Observational only. Like Compass QuantityEdit, an unchanged view keeps
// Original. A deliberately entered fraction is a separate preview.
inline std::optional<Reading> Display(Microns length, Unit unit)
{
    if (length < 1 || length > MaxLength) return {};
    if (unit == Unit::Inches)
    {
        const auto ticks = (length * 32 + Inch / 2) / Inch;
        const auto num = ticks % 32;
        const auto divisor = std::gcd(num, 32);
        std::string text;
        if (ticks >= 32 || !num) text = std::to_string(ticks / 32);
        if (num)
        {
            if (!text.empty()) text += ' ';
            text += std::to_string(num / divisor) + "/" + std::to_string(32 / divisor);
        }
        const bool rounded = ticks * Inch != length * 32;
        return Reading{length, (rounded ? "~" : "") + text + " in", rounded};
    }
    if (unit != Unit::Metres && unit != Unit::Millimetres) return {};
    const bool metres = unit == Unit::Metres;
    char buffer[32];
    const auto end = std::to_chars(buffer, buffer + sizeof buffer,
        length / (metres ? 1e6 : 1e3), std::chars_format::fixed, metres ? 6 : 3);
    if (end.ec != std::errc{}) return {};
    std::string text(buffer, end.ptr);
    while (text.back() == '0') text.pop_back();
    if (text.back() == '.') text.pop_back();
    return Reading{length, text + (metres ? " m" : " mm"), false};
}

enum class Fit { Within, Measure, Outside, Invalid, WrongForm, WrongSpecies, WrongGrade, Wet, Stale, Unavailable };
inline Fit Compare(Microns actual, Microns uncertainty, Microns target, Microns tolerance)
{
    if (actual <= 0 || actual > MaxLength || target <= 0 || target > MaxLength ||
        uncertainty < 0 || uncertainty >= actual || tolerance < 0 || tolerance >= target)
        return Fit::Invalid;
    const auto error = std::abs(actual - target);
    if (error > tolerance + uncertainty) return Fit::Outside;
    if (error + uncertainty > tolerance) return Fit::Measure;
    return Fit::Within;
}
}
