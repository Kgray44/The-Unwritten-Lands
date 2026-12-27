// Syntax-only consumer for a matching editor include environment. No startup
// hook, bindings or engine work are registered by this translation unit.
#include "../../Source/UnwrittenLands/Keepsake/SKeepsakeAlbum.h"

void CheckKeepsakePage()
{
    auto Album = SNew(Keepsake::SKeepsakeAlbum).RequestAction([](Keepsake::Choice){});
    Album->Present({},{},nullptr,0,true,false,true);
    Album->Revoke();
}
