#pragma once

#include "CoreMinimal.h"
#if defined(UNWRITTEN_BUDGET_PROBE) && UNWRITTEN_BUDGET_PROBE
#include "BudgetWindow.h"

namespace Unwritten::Memory
{
// Optional game-thread copy with independently valid local and nonlocal
// segments. Available only if Core installs the matching module patch.
TOptional<FObservation> CurrentBudget();
}
#endif
