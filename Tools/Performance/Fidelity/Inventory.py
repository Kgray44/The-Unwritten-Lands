"""Inspect local source and descriptor evidence. Never loads plugins or starts UE."""

import argparse
import json
from pathlib import Path
import re


MATCH = re.compile(r"Reflex|DLSS|Streamline|FSR|FidelityFX|XeSS|NGX|FrameGeneration|Upscal", re.I)


def inventory(engine, project):
    build = json.loads((engine / "Build/Build.version").read_text(encoding="utf-8-sig"))
    descriptor = json.loads(project.read_text(encoding="utf-8-sig"))
    project_plugins = {item["Name"].casefold(): item.get("Enabled")
                       for item in descriptor.get("Plugins", [])}
    results = []
    for scope, root in (("engine", engine / "Plugins"), ("project", project.parent / "Plugins")):
        if not root.is_dir():
            if scope == "engine":
                raise ValueError("missing Engine/Plugins")
            continue
        for path in sorted(root.rglob("*.uplugin")):
            if not MATCH.search(path.stem):
                continue
            plugin = json.loads(path.read_text(encoding="utf-8-sig"))
            results.append(dict(scope=scope, name=path.stem, version=plugin.get("VersionName"),
                                default=plugin.get("EnabledByDefault"),
                                project=project_plugins.get(path.stem.casefold())))
    source = engine / "Source/Runtime"
    return {
        "engine": ".".join(str(build[k]) for k in ("MajorVersion", "MinorVersion", "PatchVersion")),
        "changelist": build["Changelist"],
        "association": descriptor.get("EngineAssociation"),
        "tsrSource": (source / "Renderer/Private/PostProcess/TemporalSuperResolution.cpp").is_file(),
        "dynamicResolutionInterface": (source / "Engine/Public/DynamicResolutionState.h").is_file(),
        "matchingDescriptors": results,
        "runtimeVerified": False,
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine", type=Path, help="Installed Engine directory with Build/Build.version")
    parser.add_argument("project", type=Path, help="Path to the actual .uproject")
    args = parser.parse_args()
    print(json.dumps(inventory(args.engine, args.project), indent=2))
