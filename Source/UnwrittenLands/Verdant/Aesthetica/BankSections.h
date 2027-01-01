#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// Priorities for the environment owner's existing site, support and clearance
// solvers. Metres in the immutable substrate frame. No new water or occupancy.
namespace Verdant::Aesthetica::BankSections {

struct Profile {
    double dryStart, width, shallow, exposure, grade, cove;
};

inline bool Valid(const Profile& p) {
    return std::isfinite(p.dryStart + p.width + p.shallow + p.exposure + p.grade + p.cove)
        && p.dryStart >= 0 && p.width > 0 && p.shallow >= 0 && p.grade >= 0
        && p.exposure >= 0 && p.exposure <= 1 && p.cove >= 0 && p.cove <= 1;
}

// The first row stays where the caller proved its full envelope. Only search
// for a second exposure when the same transect has enough residual depth.
// Negative means no return. This is a proposed centre, never a fitted seat.
inline double ReturnRow(const Profile& p, double first, double halfDepth, bool gravel) {
    if (!Valid(p) || !std::isfinite(first + halfDepth) || halfDepth <= 0
        || first < p.dryStart + halfDepth || p.cove >= .65) return -1;
    const double far = p.dryStart + p.width - halfDepth;
    const double stride = gravel ? 1.25 : 2.25;
    if (far - first < stride) return -1;
    // Wide ledges retain a tongue of soil at the back where sediment increases.
    const double extent = std::clamp(.48 + .45 * p.exposure - .30 * p.cove, .35, .93);
    return first + std::max(stride, (far - first) * extent);
}

// Lower cost is better. Preserve independent dry fits on a steep drop-off.
// Opportunity to test a submerged member must be proven separately.
inline double FrontCost(const Profile& p) {
    if (!Valid(p)) return 100.;
    return .8 * std::min(3., p.dryStart) + .35 * p.cove + .2 * std::min(1., p.grade)
        - .4 * p.exposure - .25 * std::min(1., p.shallow / .75);
}

// Reward interlocking dry silhouettes. The independent separation test and
// exact open-rim/contact tests belong to the placement owner.
inline double GapCost(double gap, bool gravel) {
    if (!std::isfinite(gap) || gap < 0.) return 100.;
    const double desired = gravel ? .095 : .16;
    return (gravel ? 2.5 : 3.) * std::min(2., std::abs(gap - desired));
}

// Spread a finite trial budget over the station/model product before trying
// several poses for a single rock. Rotate the leading shape at each station.
struct Trial { unsigned station, model, pose; };
inline Trial ToeTrial(unsigned i, unsigned stations, unsigned models, unsigned phase) {
    if (!stations || !models) return {stations, models, 0};
    const unsigned station = i % stations;
    const unsigned sweep = i / stations;
    const auto model = (std::uint64_t(phase) + station + sweep % models) % models;
    return {station, unsigned(model), sweep / models};
}

inline double Smooth(double t) {
    t = std::clamp(t, 0., 1.);
    return t * t * (3. - 2. * t);
}

struct Habitat {
    double height, grade, wetness, shelter, bloom;
    bool supported, wet, reserved, exposedStone;
};
struct Weights { double herbs = 0., roots = 0., petals = 0.; };

// Height is above the local stage. A canopy may overhang water while its
// entire root plate stays on stable dry soil. Bloom comes from the existing
// transported flowering cohort. A generic broadleaf is not a petal source.
inline Weights Retention(const Habitat& h) {
    if (!h.supported || h.wet || h.reserved || h.exposedStone
        || !std::isfinite(h.height + h.grade + h.wetness + h.shelter + h.bloom)
        || h.height <= .025 || h.grade < 0 || h.wetness < 0 || h.wetness > 1
        || h.shelter < 0 || h.shelter > 1 || h.bloom < 0 || h.bloom > 1) return {};
    const double loose = 1. - Smooth((h.grade - .15) / .33);
    const double soil = Smooth((h.wetness - .1) / .28) * (1. - Smooth((h.wetness - .78) / .2));
    return {
        soil * Smooth((h.height - .055) / .175) * (1. - Smooth((h.grade - .3) / .45)),
        soil * Smooth((h.height - .16) / .32) * (1. - Smooth((h.grade - .22) / .3)),
        h.bloom * (.25 + .75 * h.shelter) * loose * Smooth((h.height - .025) / .095)
    };
}

// A gently split lee and trailing tail in the transported pocket's local
// frame. The caller still applies the original source, moisture and fit gates.
inline double DriftRadius(double u, double v, double phase) {
    const double tail = std::clamp(u, -1., 1.);
    const double lane = v - .14 * std::sin(3.5 * tail + phase);
    const double width = .82 + .1 * std::cos(5. * tail + phase) - .09 * tail;
    const double body = std::hypot(u * (tail > 0 ? .95 : 1.1), lane / width);
    const double eddy = std::hypot((u - .42) / .46, (lane + .51) / .38);
    return std::min(body, eddy);
}
} // namespace Verdant::Aesthetica::BankSections
