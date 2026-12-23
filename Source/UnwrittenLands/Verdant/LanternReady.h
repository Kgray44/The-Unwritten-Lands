#pragma once
namespace Verdant::Lantern::FinalReadiness
{
// A large native scan forest can still be building HISM or precaching PSOs
// after 300 render frames. Never accept an unrealized component; wait on
// actual async work within independent wall-clock and tick limits only.
inline constexpr bool Continue(bool structurallyValid,int frames,double elapsedSeconds)
{
    return structurallyValid && frames>=0 && frames<3600 && elapsedSeconds>=0. && elapsedSeconds<35.;
}
}
