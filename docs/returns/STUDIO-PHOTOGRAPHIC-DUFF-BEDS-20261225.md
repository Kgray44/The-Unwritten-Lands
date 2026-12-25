# Photographic duff beds: private candidate, not a new default

Actual e2e4 shrub population habitat close capture showed gravel-like ground. At its measured anchor (88,-100m) canopy .494065, moisture .575585, rock .180801, exposure .418036, V1 habitat weights before source height normalization are soil .44854, Moss alias .23353, Leaf .16909, Needle .14884, Rock 0. At actual shrub root (96.867220,-101.197818m) soil .63201 despite Rock 0. The private Reach catalog identifies V1 soil as Rocky Forest Floor wjvpaff; V1 Moss alias actually binds CC0 forest_leaves_02 (not green moss), Leaf binds leaves_forest_ground and Needle binds forrest_ground_03. This explains why a large soil weight can look gravel-like without rock exposure. No lighting inference is needed. Do not switch V2/V3 or tint ground.

Separate experiment: preserve original V1 blend, real texture scale, normal, roughness, AO and rock contribution; use signed smooth 2.4m/0.65m patches by measured canopy/moisture/exposure/rock. Transfer nonrock normalized weights toward only the genuine forest_leaves_02 PBR source on selected interiors. Other ground remains V1. At fixed measured anchor habitat over a synthetic 16m neighborhood on 0.25m spacing, 56.86% >0.5 mask, 37.87% <0.1; not actual native pixel coverage. This is not moss and no global tint/exposure/fog or WPO/PDO is introduced.

An independent geometry flag seats existing authored game forms (not scans) 401 MapleCurl, 402 MapleLace, 403 BirchGold, 406 ShedSpray, 410 Punkwood. Actual existing runtime packages (bytes, SHA256), read-only:
- BirchGold 100554 D177190D0797772CEACF384C066796C7C8C4A8527C9A8B4F844351305F9F9314
- MapleCurl 75177 B4500C8382B740AB3FB348C0AC43C60DF1C0451AD47C6B9C29EAF91A86C83E4A
- MapleLace 73580 4B825E150EB25AB36C3D6D2AD389C807ECF2E228667573788A1A3810FDDECDF2
- Punkwood 82671 FE81DCDFBD6872BE76EE256D89240476E3EE213C7EA7A8E519827AA953CB9647
- ShedSpray 96759 CA474B7320FFF6F0EDF12FE50504B10AD67612950ABD95FC11085E17BBD09DAB

The original 96 ordinary max per tile and stable contact IDs are unchanged; added separate cap144/tile, 12 beds and 18 candidate members each, 12–18m cull and actual original contact group owner. Actual support requires sampled dry footprint and native surface center/four footprint traces. Exclude arrival corridor and original physical parent/rock placements before near/far split, no collision/nav/save changes. Native separate logs must prove sources, instances and cap rather than mixed ordinary counts. Physical contact movement itself requires native test.

Native author requires exact existing 15 input textures/receipt via StudioGroundInputs; two new private packages in DuffBeds only, author then fresh independent reopen. No binary publication. Private flags StudioDuffBedsMaterial and StudioDuffBedsGeometry are separate and rejected by local preview. Need owner-approved isolated author, strict compiler, matched V1 versus material-only, geometry-only, combined, same camera/weather/EV/hardware, actual native source/readback and ground contact. Do not adopt from planned counts or encoded colors. No native/portable C++ run yet; Python source and habitat tests pass.
