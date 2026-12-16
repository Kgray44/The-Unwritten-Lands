"""Compare completed Five Faces Unreal CsvProfile captures.

    python -B Tools/FaceAudit.py baseline.csv candidate.csv

Use the same reference camera or traversal. Check the route log for successful
completion. Optional adjacent baseline.face.json and candidate.face.json files
hold the observed SETTINGS below, e.g. "output_resolution": [2560, 1600].
Leave unknowns absent. Use a synthetic seed and keep private CSVs local.
Values in these files are operator reports, never inferred from system resolution.
"""

import argparse
import csv
import json
import math
from pathlib import Path

if __package__:
    from . import FrameAudit
else:
    import FrameAudit


SETTINGS = (
    "revision", "map", "seed", "camera", "route", "face", "transition",
    "output_resolution", "internal_resolution", "upscaler", "preset", "power",
    "shaders", "dynamic_resolution", "frame_generation", "cap", "effects", "background",
)
METADATA = ("cpu", "shaderplatform", "streamingpoolsizemb", "raytracing",
            "targetframerate", "vsyncenabled")
FACE_FLAGS = ("GoldenTrial", "GoldenCoast", "FaceTest", "FaceAudit", "FaceRoute", "FaceShots")
SCOPES = (
    "SingleLayerWater", "SingleLayerWaterDepthPrepass", "LumenReflections",
    "SkyAtmosphere", "SkyAtmosphereLUTs", "Fog", "VolumetricCloud",
    "VolumetricCloudShadow", "VolCloudReconstruction", "VolCloudComposeOverScene",
    "Lights", "RenderDeferredLighting", "TranslucentLighting", "LumenScreenProbeGather",
    "ShadowDepths", "ShadowProjection", "DistanceFieldShadows", "Basepass",
    "RenderVelocities", "TemporalSuperResolution", "PostProcessing",
)


def unknown(value):
    if isinstance(value, (list, dict)):
        items = value.values() if isinstance(value, dict) else value
        return not value or any(unknown(item) for item in items)
    if isinstance(value, str):
        return value.strip().lower() in ("", "unknown", "unmeasured", "n/a", "not run")
    return value is None or (isinstance(value, float) and not math.isfinite(value))


def gpu_scopes(header, rows):
    """Active samples only. UE writes zero for absent stats. Never sum scopes."""
    scopes = {}
    for name in SCOPES:
        key = "GPU/" + name
        values = []
        if key in header:
            index = header.index(key)
            for row in rows:
                if index >= len(row) or not row[index]:
                    continue
                value = float(row[index])
                if value < 0 or not math.isfinite(value):
                    raise ValueError(f"Invalid {key}")
                if value:
                    values.append(value)
        scopes[key] = FrameAudit.summary(values)
    return scopes


def read_profile(path, trim=5, settings=None):
    path = Path(path)
    sidecar = path.with_suffix(".face.json")
    if settings is None:
        settings = json.loads(sidecar.read_text(encoding="utf-8-sig")) if sidecar.exists() else {}
    if not isinstance(settings, dict):
        raise ValueError("Expected settings as a JSON object")
    with path.open(encoding="utf-8-sig", errors="replace", newline="") as stream:
        report = FrameAudit.audit(stream, trim)
        stream.seek(0)
        header, rows, _ = FrameAudit.capture(stream)
        stream.seek(0)
        trailer = next(row for row in csv.reader(stream) if row[:1] == ["[HasHeaderRowAtEnd]"])
    context = report["context"]
    # Unreal writes raw comma-separated metadata. Keep only known switches.
    for i, key in enumerate(trailer[:-1]):
        label = key.strip("[]").lower()
        if label == "commandline":
            command = {s.strip('"').lower().split("=", 1)[0] for s in ",".join(trailer[i+1:]).split()}
            context["flags"].extend(f for f in FACE_FLAGS if f not in context["flags"]
                                    and "-" + f.lower() in command)
            if "FaceShots" in context["flags"]:
                raise ValueError("Repeat without -FaceShots for timing")
            break
        if label == "csvmaxfilebytesreached" and trailer[i+1] == "1":
            raise ValueError("Capture reached its file limit")
        if label in METADATA:
            context[label] = trailer[i+1]
    for key in METADATA:
        context.setdefault(key, None)
    report["reported"] = {k: None if unknown(settings.get(k)) else settings[k] for k in SETTINGS}
    controls = {**context, **report["reported"]}
    report["missing"] = sorted(k for k, v in controls.items() if unknown(v))
    report["active_gpu_passes_ms"].update(gpu_scopes(header, rows[trim:len(rows)-trim]))
    report["partial_scopes"] = sorted(key for key, value in report["active_gpu_passes_ms"].items()
                                      if value and value["n"] < len(rows)-2*trim)
    report["warnings"] = []
    if "PairAudit" in context["flags"]:
        report["warnings"].append("Paired PIE render-thread counter unreliable. Excluded.")
        report["times_ms"]["RenderThreadTime"] = None
    if "QualityTest" in context["flags"]:
        report["warnings"].append("Quality cycling requested. Verify settings in the capture window.")
    return report


def compare(base, candidate):
    """Describe observed deltas only. No inference of equal quality or significance."""
    missing = sorted(set(base["missing"]) | set(candidate["missing"]))
    differences = []
    for group in ("context", "reported"):
        a, b = base[group], candidate[group]
        differences.extend(k for k in a if k not in missing and a[k] != b[k])
    if base["trim_each_end"] != candidate["trim_each_end"]:
        differences.append("trim_each_end")
    # Compare observed percentages independently of capture length.
    def resolution(run):
        sample = run["gauges"]["DynamicResolutionPercentage"]
        return {k: v for k, v in sample.items() if k != "n"} if sample else None
    if resolution(base) != resolution(candidate):
        differences.append("DynamicResolutionPercentage")
    result = {
        "status": "different_controls" if differences else
                  "incomplete_controls" if missing else "recorded_controls_agree",
        "missing": missing, "different": sorted(differences),
    }
    # Never present two views against one as a rendering cost delta.
    if ("PairAudit" in base["context"]["flags"]) != ("PairAudit" in candidate["context"]["flags"]):
        result["excluded"] = "Different player modes"
        return result
    deltas = {}
    for group in ("times_ms", "active_gpu_passes_ms"):
        a, b = base[group], candidate[group]
        for key in sorted(a.keys() | b.keys()):
            if not a.get(key) or not b.get(key):
                deltas[key] = None
                continue
            deltas[key] = {k: round(b[key][k]-a[key][k], 6) for k in ("median", "p95")}
    result["observed_delta_ms"] = deltas
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profiles", nargs="+", type=Path)
    parser.add_argument("--trim", type=int, default=5)
    args = parser.parse_args()
    try:
        runs = [read_profile(p, args.trim) for p in args.profiles]
        print(json.dumps({
            "method": "UE CsvProfile. Input order. Deltas from first run, candidate minus first. "
                      "Scopes overlap and include only positive samples. Check sample counts. "
                      "Matching metadata alone cannot establish visual equivalence or speedup.",
            "unmeasured": ["isolated foliage cost", "material complexity", "simulation overhead",
                           "motion stability", "displayed frames"],
            "runs": runs,
            "comparisons": [compare(runs[0], r) for r in runs[1:]],
        }, indent=2, allow_nan=False))
    except (OSError, ValueError, csv.Error) as exc:
        parser.error(str(exc))
