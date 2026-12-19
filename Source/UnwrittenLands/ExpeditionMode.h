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

// The eighth recipe also requires a checked, supported landscape.
constexpr bool HasHabitat(int RecipeVersion,bool Cove=false)
{
    return RecipeVersion==7 || (RecipeVersion==8 && Cove);
}
}
