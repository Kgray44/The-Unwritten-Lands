# The Wanderer · asset record

A fictional adult explorer. The silhouette, garments, cloak and fastenings were designed for this project. The portrait uses a cropped and fitted [MakeHuman hm08 asset set](https://github.com/makehumancommunity/makehuman/tree/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/makehuman/data) and selected [system assets](https://static.makehumancommunity.org/assets/assetpacks/makehuman_system_assets.html). The [upstream asset license](https://github.com/makehumancommunity/makehuman/blob/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/LICENSE.md#c-the-license-for-the-bundled-assets) identifies graphical assets separately from application source. Only CC0 graphical data was used. The local upstream headers credit Data Collection AB, Joel Palmius and Jonas Hauquier. No MakeHuman program code, user-contributed gallery files, likeness or raw body mesh in this return.

## Native authoring

The trial uses one rigid head attachment with separate skin, eyeball, eyebrow, eyelash and hair surfaces in a shared 2048 atlas. One material uses a per-vertex region and mobility mask. Keep that layout if editing the texture or fitting the mesh. The bob is reshaped to clear the eyes. Blinking displaces the upper eyelids and lashes in the head's up direction. The hair tips respond to the local gust and motion, attenuated by moisture. This is a card mesh with weighted displacement, without strand collision, eye tracking or a speech rig. The existing character gives the hands their articulation under the leather glove material. Human proportions below the neck still use the installed rig.

The original costume includes two editable rest meshes. Bind them in the isolated checkout with the installed High template and the authoring command in [the fitting record](Wanderer.md). Keep the local SK_HillTunic and SK_HillBoots bindings out of public Git. Rebinding uses the existing source LODs of any edited SM_HillTunic and SM_HillBoots. Do not replace an existing owner's assets. The pack is the separately authored trail accessory. The cloak uses a native procedural mesh and M_SaltWool. No separate executable renderer or runtime Python.

## Optional portrait rebuild

The native assets are the intended inputs to play. This recipe supports a fresh, empty test directory if a new fit is needed. Use the repository snapshot above for base.obj, the four macrodetail targets, high-poly eyes and brown iris texture. From the [CC0 system archive](https://files.makehumancommunity.org/asset_packs/makehuman_system_assets/makehuman_system_assets_cc0.zip) select only the listed files from hair/bob01, eyelashes/eyelashes01, eyebrows/eyebrow005 and skins/middleage_asian_female. Keep inputs locally under Local/Anatomy using their basenames. Check the SHA-256 digests below. The last line is the generated atlas.

From the project root run the following with Windows Python, NumPy, Pillow for the numerical check, and Windows PowerShell with GDI+ available. The bake samples only the retained facial islands. It writes PortraitUV.bin, PortraitMesh.json and T_WandererPortrait.png in that local folder. The test checks connectivity, UV bounds, eye occlusion, blink and both wind directions. It also checks embedded paths if native portrait assets are present. These tests do not establish rendered quality.

```powershell
python -B Source/UnwrittenLands/Character/Tests/EmbodimentPortraitBake.py
python -B Source/UnwrittenLands/Character/Tests/EmbodimentPortraitProbe.py
```

```text
92d61eeb3c164b421fd5a7c3537ee45e7e1a51de4d49bf312e19c3df2be1d8fc  african-female-young.target
095fe79694fa19e1fe98d93009ec116199bd524e081c640351a10eccf2cca1eb  asian-female-young.target
8e761e6624b8f54536409135d1636da63b32486a90d4897f84e121d144f6fb4c  base.obj
2b38bc7a028e06e8e633accb7fe2dd1b2bacbb9d32463df73f39f82e63ef9009  bob01_diffuse.png
a295b11ab6c7808afa1e01d0c79fb595bbbd7885f65252766486c9fcf6d158c5  bob01.mhclo
d7fb73806f47ee37ba3c37bcfadff40a91ba99635d08c3e02d94b4acbf97c231  bob01.obj
4659691c7295ad6206c78b003e5fd0e5f91dcd53032fa914a229bb48cabe424b  brown_eye.png
6560982486c4b1a7a0b1d82b0ad3f09770c16b4f87c8f949537dc9cfc941a0b0  caucasian-female-old.target
118379f6e8ba9266247fdb8788a20e1df40a239f97ced0b9905bcbcc74f6e820  caucasian-female-young.target
84e8aa146f1c7a2985d024bb741f43323c65c2970b4bb86491d8e6a7b0daaeef  eyebrow005.mhclo
c89d4d0b6f89a6bdf5a33c5e3ed22414046d2465e37ba9ecd2d75613dcb74e63  eyebrow005.obj
7258dd3cf12413289ac814f81ab6b6afa00827f7cbd5deda80743308dd8c0389  eyebrow005.png
5a86b29c15649273d723084954b7fa7bf199112571d4f58539b46734d397ee6b  eyelashes01.mhclo
f78f5b93fea1946fcae103d32c4f082dd9612a1ec2e7e2f90b03ebe59b0baf20  eyelashes01.obj
4b69c0fff2648874460e9caf80c31413c444218a5c50afebc425aeaa65484a35  eyelashes01.png
b183cfe37120ab726f9b3f2ea6cd3a64c44ce7b4bd91a77c841cf70c04f83a0d  high-poly.mhclo
da2493215b708a344c33dc72f2a9a5b8fa985dcc5a70ad3b208995cf871da8e1  high-poly.obj
39c505ca224387bef0b20cd2bf513c3997c27c7e7434447228c9991b87cb8d01  middleage_lightskinned_female_diffuse2.png
162f2fd548cf296f1f5bfe5448050ecfeb5d6cf03da66f599a8e0d3e6988455a  T_WandererPortrait.png
```
