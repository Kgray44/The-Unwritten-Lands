# Core integration · ordinary shore

**Private draft #203. Source only.** No queue record, execution authority or native acceptance. The first patch joins the existing solo game. The optional developer bank is a separate patch. Use the [classified contract](../../../Tests/Aether/CoreContract.json) for per-path ownership and native cases.

## Reproduce without changing a checkout

Use a private, clean checkout at the full tested SHA in the disabled PR return. The base is `35fca37187338a94d7e1e3136ba2f9dc2989d015`. Prior evidence ends at `d3797bd63f71964a977e97e755218abf4e380c43`. The runtime source and ReturnGuard are fixed at `22f17168ea5541c2c5af6190d6dfd8e06ec49c39`. No optional PR headers are in the ordinary build.

```sh
H=$(git rev-parse HEAD)
D=$(mktemp -d)
python3 Tools/AetherPacket.py --head "$H" --out "$D/aether"
python3 Tools/AetherPacket.py --head "$H" --check "$D/aether" --onto 35fca37187338a94d7e1e3136ba2f9dc2989d015
python3 Tests/Aether/CorePacket.py
```

Compare H with the immutable PR return first. Requires Python 3.10+, Git with all changed source blobs available locally and GCC or Clang C++20 for the test. Replace the last SHA on the check line with the local Core candidate SHA for a dry run. An overlapping preimage or changed pinned input blocks the check. Other project drift is listed for review. A clean application says nothing about ABI compatibility, terrain, gameplay or cooking.

The generator writes four text patches and a manifest to a new private directory. It replays the pinned range in an isolated index and object directory, compares the full tree, then reverses to each intermediate tree and the base. Manifest entries include the expected owner role, part, mode and before/after blob IDs. The manifest contains both the exact head and patch checksums. No engine, profile, raw save or binary assets are copied. No external actions are performed.
