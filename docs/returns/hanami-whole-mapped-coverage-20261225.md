# Rosewater whole mapped terrain coverage survey

This optional C++20 source survey is distinct from the first 49-tile route
preflight. It runs actual shared Rosewater3 terrain and adaptive geometry,
shared Ecoregions weights and actual PlanTile for every signed tile of the
512m square (32x32). The fixed 4m cell-center survey estimates dry area and
blended membership (not exact polygon area). Counts by dominant region are
integer and reconcile to globally unique physical placement IDs; blended
counts add actual region weights of each selected placement. Canonical
path clearance, mapped species admission, physical slope/drainage, actual
eight-sample root ring and tile ownership are independently rechecked on
every accepted mature tree. The actual measured source crown bounding
ellipse is separately summed for Yoshino; not occupied canopy or optical
coverage because it includes overlap and open crown gaps. Canopy potential
is the existing proposed map value, not measured leaf coverage. No native
registration or collider sweep is claimed.

Run HanamiRosewaterMappedCoverage.cpp using C++20 /W4 /WX /EHsc /O2 and
Source/UnwrittenLands/WildwoodStudio include path. No argument uses seed31,
--seed32 uses independent seed32; physically sampled route discovery remains
mandatory. Optional exact query caching per row changes no source values,
selection, IDs or signed ownership. Native compile and scene evidence
remain independent.
