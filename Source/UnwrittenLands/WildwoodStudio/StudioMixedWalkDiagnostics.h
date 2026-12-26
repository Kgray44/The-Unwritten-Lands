#pragma once
// Private route-planning lifecycle observation only; no UObject layout,
// reflection, PCH or gameplay API change. Include from owning implementation
// and the diagnostic caller, never Horizon.h or a shared gameplay header.
class AIsland;
namespace WildwoodStudio {
bool StudioMixedWalkPlansPending(const AIsland& Owner);
void StudioCancelMixedWalkPlans(const AIsland& Owner);
}
