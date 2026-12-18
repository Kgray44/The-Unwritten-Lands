"""Compare character and whole-view counters in two complete UE CsvProfiles.
Use -B. Omit captures. Confirm matching scene, viewport, power and load separately.
Counter scopes can overlap. Zero samples are missing, never a measured cost.
"""
from pathlib import Path
import argparse
import math
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "Tools"))
import FrameAudit as frame

counters = (
    "Exclusive/GameThread/CharacterMovement",
    "Exclusive/GameThread/Animation",
    "AnimationParallelEvaluation/TotalTaskTime",
    "Exclusive/RenderThread/STAT_SkinningSceneExtension",
    "Ticks/SkeletalMeshComponent",
    "WandererHair",
    "WandererGuides",
    "WandererAdvances",
    "WandererHiddenHair",
    "WandererCloth",
    "WandererTunic",
    "WandererDisplay",
    "WandererPose",
    "WandererSoles",
    "WandererFingers",
    "WandererExposure",
    "WandererShade",
    "RHI/DrawCalls",
    "RHI/PrimitivesDrawn",
)


trial_flags = ("Embodiment", "ExplorerStride", "ExplorerLayers", "ExplorerBody", "ExplorerPack",
               "ExplorerOutfit", "ExplorerExpression", "ExplorerNoCloak", "ExplorerClassicPortrait", "ExplorerBriar",
               "ExplorerHazel", "ExplorerWillow", "ExplorerLinden", "ExplorerRowan", "ExplorerAsh", "ExplorerElm", "ExplorerWren", "ExplorerIris", "ExplorerSable", "ExplorerSmile", "ExplorerChestnut", "ExplorerSwing", "ExplorerDrapeHair", "ExplorerFullHair", "ExplorerLark", "ExplorerFinch", "ExplorerLegacyHair", "ExplorerSienna",
               "ExplorerGlance", "ExplorerOpenHands", "ExplorerHeels", "ExplorerSoleFit", "ExplorerRearEase", "ExplorerRidge", "ExplorerTrack", "ExplorerWelt", "PortraitCost", "ExplorerShots",
               "GroundProfile","ExplorerStockFeet","ExplorerFooting","ExplorerStockGaze","ExplorerAttention")


def trial_options(stream, contact_control=False):
    # Only report known switches. The raw trailer may include private paths.
    trailer = ""
    for line in stream:
        if line.startswith("[HasHeaderRowAtEnd]"):
            trailer = line
    tokens = {word.strip('"') for word in trailer.lower().partition("[commandline],")[2].split()}
    if not tokens:
        raise ValueError("Missing command line in CSV metadata")
    if "-ridgelow" in tokens:
        raise ValueError("Keep forced tunic detail out of timings")
    if "-checkrestingcloak" in tokens:
        raise ValueError("Keep restart diagnostics out of timings")
    if contact_control:
        if "-notuniccontactstudy" not in tokens:
            raise ValueError("Need the no-contact control first")
        tokens.remove("-notuniccontactstudy")
    if tokens & {"-checkexplorerseams","-originalcloakstudy","-notuniccontactstudy",
                 "-stiffcloakstudy","-tunicpatternstudy","-hairreststudy","-hairlowstudy"}:
        raise ValueError("Do not mix diagnostic garment or hair controls with live fitting timings")
    if "-checkexplorermantle" in tokens:
        raise ValueError("Run full mantle verification separately from display timing")
    if tokens & {"-benchmark", "-usefixedtimestep", "-deterministic"} or any(
            token.startswith(("-fps=", "-fixedfps=")) for token in tokens):
        raise ValueError("Use a real-time trial for performance comparison")
    return [key for key in trial_flags if "-"+key.lower() in tokens]


def scope_column(header, name):
    # In 5.9 global timing scopes still include the emitting thread.
    # Preserve older captures without selecting worker or exclusive variants.
    labels = (name, "GameThread/"+name) if name.startswith("Wanderer") else (name,)
    matches = [i for i, key in enumerate(header) if key in labels]
    if len(matches) > 1:
        raise ValueError("Ambiguous counter " + name)
    return matches[0] if matches else None


def check_finish(timing, log, profile, material, solo):
    flags = timing["context"]["flags"]
    gpu = timing["times_ms"]["GPUTime"]
    n = timing["raw_frames"] - 2*timing["trim_each_end"]
    if ("csvGpuStats" not in flags or not gpu or n < 90 or gpu["n"] < .95*n):
        raise ValueError("Need real GPU timings on at least 95% of the trimmed frames")
    if solo:
        if "FaceControls" not in flags or "PairAudit" in flags or "World NetDriver shutdown" in log:
            raise ValueError("Unexpected network or climate options in close-up")
    elif ("PairAudit" not in flags or "GENESIS_PAIR PASS" not in log or
          "Created socket for bind address: 127.0.0.1:17777" not in log or
          log.count("World NetDriver shutdown") < 2 or "Invalid multihome" in log or
          "Created socket for bind address: 0.0.0.0:17777" in log):
        raise ValueError("Incomplete local pair")
    captures = [line.strip().replace("\\","/").rsplit("/",1)[-1] for line in log.splitlines()
                if "Capture Ended. Writing CSV to file" in line]
    if captures != [profile]:
        raise ValueError("Log and profile differ")
    count = 1 if solo else 4
    from EmbodimentFinish import fitted_head
    mesh = fitted_head(["-"+k for k in timing["character"]])
    marker = f"EMBODY_BENCH PASS copies={count} portrait={mesh} finish={material}"
    if solo:
        marker += " FOV=45 distance_cm=84"
    if (sum(line.rstrip().endswith(marker) for line in log.splitlines()) != 1 or
            any(s in log for s in ("EMBODY_BENCH FAIL", "GENESIS_PAIR FAIL", ": Error:",
                                   "LogMaterial: Warning:", "GENESIS_REVIEW YIELD", "Fatal error")) or
            "Log file closed" not in log):
        raise ValueError("Missing live finish or incomplete game route")


def measure(path, contact_control=False):
    with path.open(encoding="utf-8-sig", errors="replace", newline="") as stream:
        timings = frame.audit(stream, 5)
        stream.seek(0)
        header, rows, _ = frame.capture(stream)
        stream.seek(0)
        timings["character"] = trial_options(stream, contact_control)
        if "ExplorerShots" in timings["character"]:
            raise ValueError("Omit -ExplorerShots for timing")
    observed = {}
    for key in counters:
        col = scope_column(header, key)
        if col is None:
            continue
        values = [float(r[col]) for r in rows[5:-5] if col < len(r) and r[col]]
        if any(v < 0 or not math.isfinite(v) for v in values):
            raise ValueError("Invalid counter " + key)
        observed[key] = frame.summary([v for v in values if v > 0])
    return timings, observed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--portraits", action="store_true",
                      help="Compare the same paired wardrobe with classic and Windward heads")
    mode.add_argument("--briar", action="store_true",
                      help="Compare the fitted Windward and Briar heads with the same mantle")
    mode.add_argument("--hazel", action="store_true",
                      help="Compare two identical Briar outfits with the Hazel material on the second")
    mode.add_argument("--willow", action="store_true",
                      help="Compare the Hazel and Willow materials on matched Briar outfits")
    mode.add_argument("--contact", action="store_true", help="Compare the Ridge tunic with and without cloak contact")
    mode.add_argument("--finch", action="store_true", help="Compare Lark and Finch with the same moving layers")
    mode.add_argument("--lark", action="store_true", help="Compare Wren and Lark with full physics on both")
    mode.add_argument("--full-hair", action="store_true", help="Compare both moving layers against the three anchors")
    mode.add_argument("--footing", action="store_true", help="Real-time Windward boot placement, no shots")
    mode.add_argument("--drape", action="store_true", help="Compare gravity and jaw contact on the same Wren material")
    mode.add_argument("--chestnut", action="store_true", help="Compare Wren dyes at the inspection distance")
    mode.add_argument("--swing", action="store_true", help="Compare head-turn springs on the same Smile and Wren portrait")
    mode.add_argument("--wren", action="store_true", help="Compare the two front sweeps with Smile")
    mode.add_argument("--smile", action="store_true", help="Compare Sable and Smile with Ash")
    mode.add_argument("--sable", action="store_true", help="Compare Iris and Sable on the same Ash cut")
    mode.add_argument("--elm", action="store_true", help="Compare two temple normal treatments with Iris")
    mode.add_argument("--ash", action="store_true", help="Compare two jaw cuts with Iris")
    mode.add_argument("--iris", action="store_true", help="Compare eye response on the same Rowan cut")
    mode.add_argument("--rowan", action="store_true", help="Compare fitted cuts with the same Linden finish")
    mode.add_argument("--linden", action="store_true",
                      help="Compare Willow and Linden on matched Briar outfits")
    mode.add_argument("--ridge", action="store_true",
                      help="Compare the two Willow tunics in a paired walk")
    mode.add_argument("--classic", action="store_true",
                      help="Compare the paired baseline with the first wardrobe portrait")
    mode.add_argument("--wardrobe", action="store_true",
                        help="Require the two-player baseline and the full unladen outfit with pose scopes")
    parser.add_argument("--logs", type=Path, nargs=2, metavar=("PRIOR_LOG", "TRIAL_LOG"),
                        help="Required game logs in profile order for --hazel, --willow, --linden, --rowan, --iris, --ash, --elm, --sable, --smile, --wren, --swing, --drape, --full-hair, --lark, --finch, --chestnut or --ridge")
    args = parser.parse_args()
    runs = [measure(args.baseline,args.contact),measure(args.candidate)]
    if runs[0][0]["context"] != runs[1][0]["context"]:
        parser.error("Different route flags or capture contexts")
    if args.footing:
        if [x[0]["character"] for x in runs] != [["GroundProfile","ExplorerStockFeet"],["GroundProfile"]]:
            parser.error("Need normal GroundProfile stock and new boots in that order")
        if not runs[1][1].get("WandererSoles") or runs[0][1].get("WandererSoles"):
            parser.error("Missing or unexpected sole correction times")
        if not all(x[1].get("WandererPose") for x in runs):
            parser.error("Missing pose scopes")
    both = args.lark or args.finch
    full = both or args.full_hair
    finish_check = args.contact or args.hazel or args.willow or args.linden or args.rowan or args.iris or args.ash or args.elm or args.sable or args.smile or args.wren or args.swing or args.chestnut or args.drape or full
    if args.wardrobe or args.portraits or args.classic or args.briar or finish_check or args.ridge:
        close = finish_check and "PortraitCost" in runs[0][0]["character"]
        if not close and "PairAudit" not in runs[0][0]["context"]["flags"]:
            parser.error("Missing expected two-player route")
        equipped = ["Embodiment", "ExplorerStride", "ExplorerOutfit", "ExplorerExpression"]
        classic = equipped + ["ExplorerClassicPortrait"]
        baseline = classic if args.portraits else []
        candidate = classic if args.classic else equipped
        if args.briar:
            baseline, candidate = equipped, equipped + ["ExplorerBriar"]
        if finish_check or args.ridge:
            baseline = equipped + ["ExplorerBriar"]
            candidate = baseline + ["ExplorerWillow" if args.willow else "ExplorerHazel"]
            materials = ("M_BriarFace","M_HazelFace")
            if args.willow:
                baseline.append("ExplorerHazel")
                materials = ("M_HazelFace","M_WillowFace")
            if args.linden:
                candidate = baseline + ["ExplorerLinden"]
                baseline.append("ExplorerWillow")
                materials = ("M_WillowFace","M_LindenFace")
            if args.rowan:
                baseline.append("ExplorerLinden")
                candidate = baseline + ["ExplorerRowan"]
                materials = ("M_LindenFace",)*2
            if args.iris:
                baseline += ["ExplorerLinden","ExplorerRowan"]
                candidate = baseline + ["ExplorerIris"]
                materials = ("M_LindenFace","M_IrisFace")
            if args.drape or full:
                if not close:
                    parser.error("Use the solo close-up for hair and jaw contact")
                baseline += ["ExplorerLinden","ExplorerWren","ExplorerIris","ExplorerSable",
                             "ExplorerSmile","ExplorerChestnut","ExplorerSwing"]
                if full:
                    baseline += ["ExplorerDrapeHair"]
                    if both:
                        baseline.append("ExplorerFullHair")
                    if args.finch:
                        baseline.append("ExplorerLark")
                    candidate = baseline + ["ExplorerFinch" if args.finch else "ExplorerLark" if args.lark else "ExplorerFullHair"]
                    if "ExplorerSienna" in runs[0][0]["character"]:
                        baseline.append("ExplorerSienna")
                        candidate.append("ExplorerSienna")
                    for key in ("WandererGuides","WandererAdvances"):
                        for i,(timing,metrics) in enumerate(runs):
                            samples = metrics.get(key)
                            if not i and not both:
                                if samples:
                                    parser.error("Unexpected guides on the three-anchor control")
                            elif not samples or samples["n"]<.95*(timing["raw_frames"]-10):
                                parser.error("Need active guides in >=95% of moving hair frames")
                else:
                    candidate = baseline + ["ExplorerDrapeHair"]
                materials = ("M_LarkFace" if args.finch else "M_ChestnutFace","M_LarkFace" if both else "M_ChestnutFace")
            if args.chestnut:
                if not close:
                    parser.error("Use the solo close-up for the hair color comparison")
                baseline += ["ExplorerLinden","ExplorerWren","ExplorerIris","ExplorerSable","ExplorerSmile","ExplorerSwing"]
                candidate = baseline + ["ExplorerChestnut"]
                materials = ("M_SmileFace","M_ChestnutFace")
            if args.swing:
                if not close:
                    parser.error("Use the solo close-up for the hair spring comparison")
                baseline += ["ExplorerLinden","ExplorerWren","ExplorerIris","ExplorerSable","ExplorerSmile"]
                candidate = baseline + ["ExplorerSwing"]
                materials = ("M_SmileFace",)*2
            if args.wren:
                tail = ["ExplorerIris","ExplorerSable","ExplorerSmile"]
                candidate = baseline + ["ExplorerLinden","ExplorerWren"] + tail
                baseline += ["ExplorerLinden","ExplorerAsh"] + tail
                materials = ("M_SmileFace",)*2
            if args.smile:
                baseline += ["ExplorerLinden","ExplorerAsh","ExplorerIris","ExplorerSable"]
                candidate = baseline + ["ExplorerSmile"]
                materials = ("M_SableFace","M_SmileFace")
            if args.sable:
                baseline += ["ExplorerLinden","ExplorerAsh","ExplorerIris"]
                candidate = baseline + ["ExplorerSable"]
                materials = ("M_IrisFace","M_SableFace")
            if args.elm:
                candidate = baseline + ["ExplorerLinden","ExplorerElm","ExplorerIris"]
                baseline += ["ExplorerLinden","ExplorerAsh","ExplorerIris"]
                materials = ("M_IrisFace",)*2
            if args.ash:
                candidate = baseline + ["ExplorerLinden","ExplorerAsh","ExplorerIris"]
                baseline += ["ExplorerLinden","ExplorerRowan","ExplorerIris"]
                materials = ("M_IrisFace",)*2
            if args.contact:
                if not close:
                    parser.error("Use the solo profile with normal hair and garment motion")
                baseline += ["ExplorerLinden","ExplorerWren","ExplorerIris","ExplorerSable","ExplorerSmile",
                             "ExplorerChestnut","ExplorerSwing","ExplorerDrapeHair","ExplorerFullHair",
                             "ExplorerSienna","ExplorerRearEase","ExplorerRidge","ExplorerWelt"]
                candidate = list(baseline)
                materials = ("M_ChestnutFace",)*2
                for i,(timing,metrics) in enumerate(runs):
                    # Fit.Pose returns immediately on the no-shirt control.
                    # The scope can be shorter than the CSV resolution.
                    required = ["WandererCloth","WandererGuides"]
                    if i:
                        required.append("WandererTunic")
                    for key in required:
                        samples = metrics.get(key)
                        if not samples or samples["n"]<.95*(timing["raw_frames"]-10):
                            parser.error("Missing timing samples for "+key)
            if args.ridge:
                baseline.append("ExplorerWillow")
                candidate = baseline + ["ExplorerRidge"]
                materials = ("M_WillowFace",)*2
            if close:
                baseline.append("PortraitCost")
                candidate.append("PortraitCost")
            if not args.logs or args.baseline.name == args.candidate.name:
                parser.error("Supply distinct CSVs with their two game logs")
            for i, (profile, material) in enumerate(zip((args.baseline, args.candidate), materials)):
                try:
                    log = args.logs[i].read_text(encoding="utf-8-sig", errors="replace")
                    check_finish(runs[i][0], log, profile.name, material, close)
                    if args.contact:
                        expected = f"EMBODY_WOOL_COST tunic=SK_RidgeTunic contact={i}"
                        if log.count(expected)!=1:
                            raise ValueError("Unexpected contact arm or tunic")
                    if full:
                        mark = "EMBODY_LOCKS enabled="
                        if log.count(mark)!=1 or not any(line.rstrip().endswith(mark+str(1 if both else i)) for line in log.splitlines()):
                            raise ValueError("Unexpected moving hair volume")
                    if args.drape or full:
                        marker = "EMBODY_DRAPE gravity="
                        expected = "0.860 jaw=1" if full else ("0.000 jaw=0","0.860 jaw=1")[i]
                        if log.count(marker)!=1 or not any(
                                line.rstrip().endswith(marker+expected) for line in log.splitlines()):
                            raise ValueError("Gravity or jaw contact mismatch")
                    if args.swing or args.chestnut or args.drape or full:
                        value = "0.860" if args.chestnut or args.drape or full else ("0.000","0.860")[i]
                        if log.count("EMBODY_SWING response=")!=1 or not any(
                                line.rstrip().endswith("EMBODY_SWING response="+value) for line in log.splitlines()):
                            raise ValueError("Hair response missing or mismatched")
                    if args.ridge:
                        tunic = ("SK_HillTunic","SK_RidgeTunic")[i]
                        marker = "EMBODY_TUNIC PASS copies=4 asset="
                        if log.count(marker)!=1 or not any(
                                line.rstrip().endswith(marker+tunic) for line in log.splitlines()):
                            raise ValueError("Missing or unexpected paired tunic")
                except ValueError as exc:
                    parser.error(str(exc))
        if runs[0][0]["character"] != baseline or runs[1][0]["character"] != candidate:
            parser.error("Unexpected character switches")
        required = ["WandererHair", "WandererCloth", "WandererPose", "WandererExposure"]
        if args.briar or finish_check or args.ridge:
            required.append("WandererDisplay")
        for key in required:
            if ((key in runs[0][1]) != bool(baseline) or
                    (baseline and not runs[0][1].get(key)) or not runs[1][1].get(key)):
                parser.error("Unexpected or missing candidate scope " + key)
    for label, (timings, observed) in zip(("baseline", "candidate"), runs):
        print(label, timings["raw_frames"] - 10, "measured frames")
        print("Character switches", ", ".join(timings["character"]) or "none")
        print(f"Elapsed {timings['elapsed_s']:.2f}s, mean {timings['mean_hz']:.2f} Hz, "
              f"slowest percent {timings['low_1pct_hz']:.2f} Hz, "
              f"over 33.3 ms {timings['over_33_3_ms']}, over 50 ms {timings['over_50_ms']}")
        for group, keys, unit in (("times_ms", frame.TIMES, "ms"),
                                  ("gauges", ("PhysicalUsedMB", "GPUMem/LocalUsedMB",
                                              "GPUMem/LocalBudgetMB"), "MB")):
            for name in keys:
                value = timings[group][name]
                if value is None:
                    print(name, "not measured")
                else:
                    print(name, f"n={value['n']} median={value['median']:.3f} "
                          f"p95={value['p95']:.3f} max={value['maximum']:.3f} {unit}")
        for counter in counters:
            value = observed.get(counter)
            if not value:
                print(counter, "not measured")
                continue
            print(counter, f"n={value['n']} median={value['median']:.4f} p95={value['p95']:.4f}")
