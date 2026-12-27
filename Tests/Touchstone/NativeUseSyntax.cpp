// Syntax-only consumer with the project's generated includes. No startup,
// registrations, worker, world writes or claim of a native gameplay test.
#include "../../Source/UnwrittenLands/Touchstone/NativeUse.h"

void TouchstoneUseSyntax(AHorizonController& PC, UHomeBuilder& Builder, Touchstone::FFieldRoute& Route,
                         Touchstone::Context C, FKey Binding, const Touchstone::FLooseSource& Bank)
{
    const auto Frame = Touchstone::FFieldSample::Read(PC, C, Binding, Builder, 1, Bank);
    const auto Cue = Route.Draw(PC, Frame);
    if (Route.Press(Frame, Cue.Physical, 1) == Touchstone::Edge::Locked)
        Route.Commit(Frame, Cue.Physical, Builder);
}
