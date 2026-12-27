# Forest ecotones, riparian landforms and visible wind

**Research return — 2026-12-27.** Source-stage evidence; not a new playable release.

## Forest structure

* [USDA Forest Service: restoration of temperate savannas and woodlands](https://research.fs.usda.gov/treesearch/55048) describes the continuum between open and closed canopies. More transmitted light supports the herbaceous layer in those environments. In our authoring system, grass response should increase with canopy openness, all else equal; moisture, slope, substrate and disturbance still matter.
* [USDA Forest Service: differential effects of understory and overstory gaps](https://research.fs.usda.gov/treesearch/31587) reports that shrub competition changes resource availability and recruitment. Thus canopy, shrubs, grass, ferns, moss, young trees, litter, deadwood and solid geological elements cannot share one density multiplier.
* [USGS: geomorphic and vegetation processes of the Willamette floodplain](https://pubs.usgs.gov/of/2013/1246/pdf/ofr2013-1246.pdf) distinguishes vegetation of varying age and character across fluvial landforms and substrates.
* [USGS: woody vegetation and channel morphogenesis in gravel-bed streams](https://pubs.usgs.gov/publication/1001112) documents interactions among vegetation, rooting, erosion and channel geometry.
* [USGS: McKenzie River environmental-flow framework](https://pubs.usgs.gov/sir/2010/5016/section6.html) relates habitat, germination and recruitment to substrate, inundation and water tables.

These studies establish qualitative relationships, not universal numerical calibration for a game.

### Design and implementation

Use one authoritative physical habitat/map owner. Blend regional weights continuously before planting. Author each ecological role from distinct habitat envelopes; hold unqualified assets without reallocating their density to other roles. Age cohorts and species choice should be deterministic, spatially coherent and constrained by actual source evidence. Hanami should read as a cherry ecosystem: petal-carpet and loose-petal roles, characteristic grass/flower undergrowth and multiple ages of cherry, not Wildwood foliage with a pink canopy.

At shorelines, use physical relief and actual wet boundary to distinguish dry benches, depositional aprons, bars, exposed rock, root-supported banks and bare wet substrate. Avoid a uniformly ringed rock shoreline or indiscriminate grass/fern carpet. A near-water tree still needs a valid root seat; its crown may cross the water boundary, with collision and traversal preserved. Purchased river rock models must serve habitat-appropriate roles, with actual seating and coverage assessed. A candidate rock that cannot fit a shelf must not be forced into that shelf.

Geometry at metre scales (runnels, benches, small banks) and centimetre scales (root forms, litter, stones) is separate from material normals and visual displacement. Changes to the underlying terrain are experiments with their own map identity and require fresh wet/route, collision and placement validation.

## Wind and visible water

A separate experimental gravity-capillary surface model uses finite-depth dispersion,

`ω² = (gk + σk³/ρ) tanh(kh)`

where `k` is wavenumber, `h` physical depth, `σ` surface tension and `ρ` water density. This is a surface optical study, not a new hydraulic or boat-force solver. Directional components should use actual shared wind and gusts, real fetch and depth, and coherent world-fixed regions rather than a repeated Cartesian grid. Explicitly retain the existing water and sailing-force owners. See [ECMWF's wave model energy/action balance](https://www.ecmwf.int/en/elibrary/79883-wave-model) and [Elfouhaily et al.'s directional-spectrum study](https://ntrs.nasa.gov/citations/20000038164) for operational spectral-wave modeling context. No optical acceptance follows from a mathematical fixture alone.

## Validation required

* Fixed candidate/control viewpoints and arbitrary off-trail walks, across dense forest, thinning forest, meadow, wet shores, terraces and geological sites.
* Per-role occupancy and age/species balance; canopy/grass relationship conditioned on moisture and slope, not a total foliage count.
* Real substrate relief at several length scales; root/collision/route contact; crown extension over actual water; material and asset dependency checks.
* Native motion and visible disturbance: distinguish individual loose petals/litter and rooted plant recovery from movement of a whole ground-cover carpet.
* Matched lighting, wind and frame-time distributions with actual screenshots and motion evidence.

Current grouped qualification measured 74/78 effective checks. Shelf clearance and bank crown optics remain unqualified. The nine-role biome contract, finite-depth ripple source and a bounded sole-contact priority for existing loose petals have lightweight source evidence only; the latter does not create petals out of nothing. A new terrain experimental branch is distinct from the existing same-terrain comparison. Native visual and performance qualification remain required. Do not describe these source stages as playable acceptance.
