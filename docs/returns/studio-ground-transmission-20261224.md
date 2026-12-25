# Ground foliage transmission: read-only qualification

The current three LivingGround derivative material chains were authored from actual
Fern, Grass and Flower scan inputs. Their authored shader adds rooted wind and
subsurface color = saturate(source pigment * 0.65). All ten current private
derivative packages match the original author receipt. Their actual source scan
families contain diffuse-alpha, tangent-space normal and roughness, not a separate
transmission map. The previous fresh gate checked reachable wind and pigment,
but did not check subsurface output reachability or evaluate it in the GBuffer.

The actual matched Studio 6dc leaf buffer investigation found nonzero stored
subsurface color in mature crown interiors. Several large visible ground-leaf
regions were rendered as Two Sided Foliage yet had zero stored subsurface
color in virtually all conservative interior pixels. Because the separate
renders may differ in wind motion these are spatial regions, not per-primitive
material identification. The observation does not establish that the fern
derivative graph is broken, nor does it support inventing a new transmission
texture or arbitrarily increasing intensity.

The next private read-only native audit records original and derivative effective
material overrides and source textures, material attribute root, direct
SubsurfaceColor root, actual reachable graph, named connections where the
native Python arrays are complete, and the existing source-pigment transmission
expression. It seals all actual staged package inputs before and after.
The audit is not a renderer qualification and deliberately does not modify
materials, model geometry, root wind, or default gameplay. Follow the measured
native result with a same-scene material-specific GBuffer witness before any
author correction; if the existing graph is connected correctly, inspect
effective blend/shading model and renderer output rather than assume a missing
pin. If native graph shows a disconnected subsurface input, repair only that
input from the verified existing real pigment, preserving normal, roughness,
opacity, rooted wind and source dependency identity.
