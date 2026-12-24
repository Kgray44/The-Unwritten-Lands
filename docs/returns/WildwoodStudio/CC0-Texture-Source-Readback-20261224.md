# Private CC0 native texture dimensions: actual imported source versus async size

The third author attempt held during fresh verification of reused assets before
new imports. Prior package hashes and source logs are preserved. All 31
downloaded texture files independently read as exactly 2048×2048 from
authenticated PNG IHDR, JPEG frame, or EXR dataWindow. Actual second author
native logs also recorded 2048×2048 texture builds; the failed third script
did not log the specific platform size, so it cannot establish source damage.

Installed UE5.9 Texture2D.cpp gives the exact distinction: GetSizeX/Y
return default texture dimensions while async platform data is still compiling.
The Blueprint getters use that platform data (or fallback cooked LOD size).
They cannot establish imported source extent during a new editor load.
The same native UTexture2D::GetAssetRegistryTags emits Dimensions using
GetImportedSize() (the uncooked FTextureSource logical size). The official
reflected EditorAssetLibrary.GetTagValues reads this persisted tag.

New verification requires exact native Dimensions=2048x2048, exact independent
provider header, exact native import-data source filename, and all original
source SHA, color-space/compression, mask and material/WPO graph safeguards.
Logs identify each texture and separate native Blueprint platform values before
and after source readback. Full-resolution residency during actual rendered
gameplay remains NOT_MEASURED until the later genuine native visual trial.
Wrong/missing source dimensions still fail closed. No resizing, streaming
override, asset mutation, fabricated resident resolution, or relaxed gate.
