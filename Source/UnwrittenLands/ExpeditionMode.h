#pragma once

namespace Unwritten::Expedition
{
// The host chooses whether a census exists. Viewers joining the host do
// not need to repeat any launch option to see the same animals.
constexpr bool WildlifeHost(bool Windward, bool Authority, bool SoloOrListen,
                            bool NormalGame, bool Isolated, bool Requested, bool Disabled)
{
    return Windward && Authority && SoloOrListen && !Disabled &&
           (Requested || (NormalGame && !Isolated));
}

// Habitat suitability was fitted against the seventh terrain recipe.
// Keep older saves on their original ground and presentation.
constexpr bool HasHabitat(int RecipeVersion)
{
    return RecipeVersion==7;
}
}
