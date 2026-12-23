# Material library and physical response

[Keystone](README.md) · [Registry](Registry.md) · [Components](Components.md) · [Measurements](Measurements.md)

A player choosing stock for a boat should be able to feel the difference at launch. The material library gives each system the same answer to a well-defined question. Each domain still decides what to do with that answer.

## Library coverage

Start with qualified timber samples, a copper conductor, a steel shaft, water and the contact surfaces needed for the first tests. Add families when a recipe, observation or experiment can demonstrate the difference.

| Family | Planned examples | First useful distinction |
| --- | --- | --- |
| Wood | Oak, maple, birch, pine, spruce, cedar, cherry, hickory | Grain, moisture, bending, mass, sound |
| Stone | Granite, limestone, sandstone, slate, marble | Cleavage, abrasion, weathering, masonry |
| Metals | Iron, copper, aluminium, tin, lead, zinc | Density, working, conductivity |
| Alloys | Steels including stainless grades, bronze, brass | Grade, heat treatment, corrosion and stiffness |
| Soil and loose deposits | Clay, sand, silt, gravel, loam | Water storage, compaction, bulk density and drainage |
| Fibres | Hemp, cotton, flax, wool | Tension, absorption, twist |
| Textiles | Canvas, linen, felt, woven sailcloth | Weave direction, stretch, porosity and damping |
| Organic materials | Leather, bone, bark, resin, beeswax | Flexibility, finish, weathering and decay |
| Ceramics | Fired clay, porcelain, brick | Firing state, brittleness and heat |
| Glass | Clear, coloured and tempered forms | Optical response, treatment and fracture |
| Elastomers | Natural rubber, manufactured grades | Grip, strain and damping |
| Fluids | Fresh water, salt water, oils | Density, viscosity, buoyancy and heat transport |
| Gases | Air, steam and supported mixtures | State, pressure, temperature and flow |
| Composites | Plywood, laminated timber, reinforced materials | Layup, bonding, direction and delamination |

A family supplies vocabulary and search. A specific grade, condition or measured sample supplies an engineering result. Processing may change a structure without changing its chemistry. Keep weave, heat treatment, finish, species and grade distinct. A pile of granite gravel has pore space. Its bulk density cannot be copied from a solid slab.

## Property dictionary

Only require fields used by a supported action. Record units, valid conditions and uncertainty per field. A dash may mean *not applicable*, *unknown*, *outside model* or *not yet measured*. Keep those states distinct from zero.

| Domain | Properties and conventions |
| --- | --- |
| General | Dry, true and bulk density (kg/m³), porosity, absorption and moisture basis, permeability (m²), hardness with scale, roughness with method, grain or weave axes, colour range |
| Mechanical | Young's and shear moduli, tensile, compressive, yield and bending strengths (Pa), recoverable strain and elasticity, toughness with method, fatigue curves, impact resistance, wear, static and sliding contact response |
| Thermal | Conductivity (W/(m·K)), specific heat (J/(kg·K)), expansion (1/K), melting and softening ranges (K), ignition conditions, heat resistance, available combustion energy (J/kg with stated basis) |
| Electrical and magnetic | Resistivity (Ω·m), conductivity (S/m), temperature coefficient (1/K), dielectric strength (V/m), permeability (H/m or explicitly relative), magnetic response and applicable frequency |
| Acoustic | Impedance with convention, wave speed (m/s), internal damping, absorption by frequency, directional response, support and geometry inputs for resonance |
| Environmental | Corrosion, UV degradation, moisture resistance, biological decay, freeze–thaw damage, weathering rates, exposure limits and protective treatments |
| Flow and light | Dynamic viscosity (Pa·s), dependence on pressure and temperature, transmission, tint, opacity and reflection where relevant |

Keep independent measurements distinct from derived values. Derive reciprocal electrical properties only where the chosen model applies. Distinguish stiffness from failure strength, fluid permeability from magnetic permeability, and a material's damping from the pitch of an assembled bell.

### A property is a claim with evidence

Store the source title, issuing body, edition or revision, page or table, permitted reference, sample and test method, units as published, normalization, relevant direction, moisture, temperature, grade, range, uncertainty, reviewer and review date. Track these categories explicitly.

- **Verified reference** for traceable published values checked against the right conditions.
- **Manufacturer specification** for a particular product, rating and stated conditions.
- **Experimental measurement** with a repeatable procedure and observation history.
- **Engineering approximation** with a named model, bounds and known limitations.
- **Gameplay adjustment** layered over a recorded baseline with intent and affected rules.
- **Temporary estimate** with a visible limitation, owner and replacement test.

Conflicting sources remain visible. Resolve applicability by grade, conditioning and method before choosing a value. Never average incompatible samples. A source correction produces a revision and dependency report. Unqualified examples in these guides cannot become production defaults.

## Conditions and pairs

For contact, resolve **both** surfaces, finishes, wetness, contamination, direction, load and sliding regime. Wet oak against steel can differ from dry oak against stone. Record whether the lookup is symmetric. Preserve orientation for directional wear and fibre response. Use a declared family fallback only within its qualified domain and label it approximate. Unknown fit or rating cannot silently authorize a connection.

For a rough timber sample with known dry mass d and dry-basis moisture u, wet mass is **d × (1 + u)**. An illustrative 10 g dry piece at 20% contains 2 g of water. At 10% it totals 11 g. Account for the 1 g leaving the piece and update the carried load once. Do not apply this factor to a density already measured wet. Rain on a sealed finish, internal water and surface water can change at different rates. Dry-basis moisture can exceed 100%.

Weather supplies the local exposure interval, including shelter, gusts and rain. The material model describes the response. The owning simulation commits changes, resource use and time together. A roof can keep a stockpile drier. An unpowered kiln cannot grant free drying. Preserve a distinction between gradual aging and a sudden fracture.

## One dock after a storm

A wet dock should look, sound and feel like the same dock. Rendering uses grain direction, roughness, reflectivity, wet darkening, finish, weathering, cut faces and fractures. Traverse reads the shoe–plank pair. Resonance uses footwear, impact speed, support, water and hollow space below. Weather and shelter drive drying. The save records the meaningful exposure state. A low graphics preset can omit droplets while preserving grip.

Bind footfalls, impact, sliding, scraping, sawing, splitting, breaking, debris and cutting particles to the same resolved surface and event. An exposed cut can reveal raw wood beneath a finish. Distinguish loose chips that can be collected from cosmetic dust. A particle effect must never create a second salvage yield. See [asset admission and laboratory checks](Quill.md).
