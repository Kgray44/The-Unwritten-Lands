# Structural Mechanics · Can this post go?

[Architect](README.md) · [Delivery phases](Roadmap.md) · [Field tests](Qualification.md) · **Design · NOT RUN**

Point to the post between the kitchen and the mill. Highlight the floor and roof that rely on it. Preview a header, a truss or a different support position. Let the builder move the replacement until the passage works. Keep the post in place until the whole change is accepted.

## Three levels of evidence

1. **Connectivity.** Start with Homestead's support rules. Form a graph of real seats, joints, spans and admitted foundations. Check bearing, reach, stability and disconnected groups after removal. A cycle of mutually attached beams in midair provides no grounding. Check occupied space and a way out.
2. **Load distribution.** Add self-weight, contents, player and traffic loads, operating equipment, snow and exposed wind where supported. Track directions, tributary areas, alternative paths and reactions. Recheck the affected connected assembly after changes. A removed support redistributes load only where the model permits.
3. **Optional analysis.** Evaluate individual members and qualified frames with declared support conditions, material assumptions, joints, load cases, solver version and uncertainty. Identify mechanisms, singular systems, unmodeled contact, large deformation or an unsupported combination. Report an unresolved case and keep the last valid state.

```mermaid
flowchart TD
    A["Snow and covering"] --> B["Rafters"]
    B --> C["Bearing ridge beam"]
    B --> D["Exterior walls"]
    C --> E["Posts"]
    D --> F["Footings"]
    E --> F
    F --> G["Ground"]
```

This example has a load-bearing ridge. A different truss may carry its loads straight to the exterior walls.

## Property sources

Use [Keystone](../Keystone/README.md) for density and self-weight, directional elastic modulus and stiffness, tension, compression and shear limits, grain orientation, moisture and dimensional change, thermal expansion, condition and durability. Preserve actual section orientation, defects and remaining area after cuts. A connection can govern before a member. Unknown values remain visible. [Equilibrium](../Equilibrium/README.md) reconciles contributions and residuals. Do not count a machine's weight twice through its mount and its room.

## A reproducible beam check

For a prismatic, simply supported, linearly elastic beam under a full-length uniform transverse load, using small deflection and ignoring shear deformation, compare against these reference magnitudes.

$$
R_A=R_B=\frac{wL}{2},\qquad M_{\max}=\frac{wL^2}{8},\qquad
\sigma_{\max}=\frac{M_{\max}c}{I},\qquad
\delta_{\max}=\frac{5wL^4}{384EI}
$$

Here $w$ is total load per length in N/m, $L$ the span in m, $E$ the modulus in Pa, $I$ the second moment about the bending axis in m⁴ and $c$ the extreme-fiber distance in m. Compare support reactions in N, midspan moment in N·m, extreme stress in Pa and midspan deflection in m.

Use synthetic fixtures with $w=1000$, $E=10^{10}$, $I=0.0001$ and $c=0.1$ in those units. These are numerical tests only. No new material definition is implied.

| Span | Each reaction | Peak moment | Peak stress | Deflection |
| --- | --- | --- | --- | --- |
| 2 m | 1 kN | 500 N·m | 0.5 MPa | 0.20833 mm |
| 4 m | 2 kN | 2,000 N·m | 2 MPa | 3.33333 mm |

Doubling span gives four times the moment and stress and sixteen times the deflection. Check the unrounded values, force and moment balance, symmetry, units and convergence. This formula does not cover arches, continuous beams, buckling or connection failure. Keep all inspection and exported sheets labeled as game approximations, unsuitable for real construction.

## Inspect and experiment

Toggle load paths, compression, tension, shear and moment diagrams, reactions, connection utilization, modeled margins and likely failure points. Give a plain explanation first. Label the scale of exaggerated deflection and keep actual collisions fixed. Move a wagon across a bridge in a trial, add a brace, then compare identical loads. A trial can accelerate a storm in an isolated [Atelier](../Atelier/Experiments.md) copy.

Under [the chosen rules](Rules.md), preview sag, timber cracking, joint separation, buckling, masonry fracture, settlement, wind damage, overloaded floors, snow accumulation and progressive collapse. Require explicit destructive permission. Warn where foreseeable, isolate energy sources, protect occupants and preserve the recovery point. Bound propagation, settle or stop with a recoverable diagnosis, account for debris and keep distant damage consistent on return. Reopening must never replay a collapse or award salvage twice.
