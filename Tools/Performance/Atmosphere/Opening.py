"""Bind paired Tempest captures to input events, separating stock and diagnostic arms."""
import argparse
import csv
import json
import math
from pathlib import Path
import re

from Tools import FrameAudit
from Tools.Performance.Qualification import Capture, FirTrial, LensEvidence, MeadowPulse, Pair, ReachEvidence, SoilEvidence
from Tools.Performance.Atmosphere import CloudEpisodes, CloudMips, Prelude, Pulse
from Tools.Performance.Governor import BudgetEvidence, Gaps
from Tools.Performance.Observatory import ViewEvidence
from Tools.Performance.Qualification import RainFrames


FLAGS = {"ExpectBalanced", "FaceControls", "GustDisplay", "PairAudit", "PairedFace",
         "RainAudit", "SwellTest", "WindDial", "csvGpuStats"}
REQUIRED = {"-unattended", "-companiontest", "-creekpair", "-meadowaudit",
            "-waymarktest", "-csvcategories=gpumem"} | {"-" + s.lower() for s in FLAGS}
CHANGED = {"-cloudbudget", "-nocloudshadow", "-cleartrial", "-opaquetrial", "-moonclouds",
           "-pairedmoon", "-holdsun", "-channelnodes", "-channelflow", "-channelverify",
           "-channelaudit", "-raincompact", "-motiontrace", "-pairedwind", "-pairedsun",
           "-fps", "-deterministic"}
CMD = ("Input.-key Four", "Input.-key W", "Input.-key LeftShift", "Input.+key One",
       "Input.-key One", "Input.+key Y", "Input.-key Y", "Input.+key RightBracket",
       "Input.-key RightBracket", "Input.+key Y", "Input.-key Y", "CsvProfile STOP")
LABELS = ("sprint", "released", "wind_change", "restored")
SCOPES = ("GameThreadTime", "GPUTime", "GPU/VolumetricCloudShadow", "GPU/VolumetricCloud",
          "GPU/ShadowDepths", "GPU/VolCloudReconstruction", "GPU/VolCloudComposeOverScene",
          "GPU/Unaccounted", "Exclusive/GameThread/EventWait",
          "Exclusive/RenderThread/EventWait/Visibility")
PHYSICS = ("Exclusive/AllWorkers/Physics", "Exclusive/GameThread/EventWait/EndPhysics")
GAUGES = ("RHI/DrawCalls", "PSO/PSOMisses", "PSO/PSOComputeMisses",
          "GPUMem/LocalUsedMB", "GPUMem/LocalBudgetMB")
DETAIL = (*PHYSICS, "Exclusive/GameThread/UI", "Slate/GameThread/DrawWindows_Private",
          "RenderThreadTime", "Exclusive/RenderThread/RenderThreadOther",
          "Exclusive/GameThread/WorldTickMisc", "COUNTS/Exclusive/GameThread/EventWait",
          "COUNTS/Exclusive/RenderThread/EventWait",
          "Exclusive/GameThread/GarbageCollection", "Exclusive/GameThread/GarbageCollectionFull",
          "CPUUsage_Process", "CPUUsage_Idle", "RHIThreadTime", "DrawSceneCommand_StartDelay",
          "GPU/Basepass", "GPU/NaniteBasePass", "DrawCall/Basepass", CloudEpisodes.SKY,
          "GPUMem/SystemUsedMB", "TextureStreaming/DesiredDataLoadedPercent",
          "TextureStreaming/PendingStreamInData", "CsvProfiler/ProcessCSVStats",
          "CsvProfiler/UpdateLatencyMs", "CsvProfiler/Stall", "Exclusive/GameThread/CsvProfiler_Stall",
          "Exclusive/RenderThread/RDG", "Exclusive/RenderThread/EventWait", "GPU/SingleLayerWater",
          "GPU/SkyAtmosphereLUTs", "GPU/Prepass", "GPU/PostProcessing", "GPU/SlateUI",
          "RHI/PrimitivesDrawn", "Ticks/VolumetricCloud")


def require(ok):
    if not ok:
        raise ValueError("Missing or mismatched paired Tempest evidence")


def markers(rows, expected):
    points = []
    for i, row in enumerate(rows):
        for cell in row[0].split(";"):
            if cell.startswith(("Cmd: Input.", "Cmd: CsvProfile")):
                key, seconds = cell[5:].split("##")
                points.append((i, key, float(seconds)))
    require(tuple(v[1] for v in points) == CMD)
    require([(i, key) for i, key, _ in points] == expected)
    require(all(math.isfinite(t) and t >= 0 for _, _, t in points))
    require(all(a[2] <= b[2] for a, b in zip(points, points[1:])))
    for start, end in ((1, 4), (5, 8), (9, 10)):
        require(points[start][0] == points[end][0] and points[end][2]-points[start][2] < .1)
    anchors = [points[i] for i in (0, 1, 5, 9, 11)]
    require(anchors[0][0] == 0 and anchors[-1][0] == len(rows)-1)
    require(all(abs(p[2]-t) < .55 for p, t in zip(anchors, (0., 2., 4.8, 7.8, 12.))))
    return [(i, t) for i, _, t in anchors]


def scope_coverage(header, rows):
    """Retain anomalous counters without assuming their work falls on the same row."""
    columns = [i for i, name in enumerate(header) if name.startswith("GPU/")]
    if len({header[i] for i in columns}) != len(columns):
        return dict(ambiguous=True)
    fields = ("RenderThreadTime", "Exclusive/RenderThread/RDG", "GPUTime")
    for field in fields:
        require(header.count(field) <= 1)
    indices = [header.index(field) if field in header else None for field in fields]

    def number(row, index):
        if index is None or index >= len(row) or row[index] == "":
            return None
        value = float(row[index])
        require(math.isfinite(value) and value >= 0)
        return value

    paired = above = 0
    zero_peak = minimum = None
    for i in range(5, len(rows)-5):
        row = rows[i]
        rt, rdg, total = (number(row, j) for j in indices)
        if rt is not None and rdg is not None:
            paired += 1
            above += int(rdg > rt)
        if total is not None and (minimum is None or total < minimum["ms"]):
            minimum = dict(raw=i, ms=total)
        passes = [number(row, j) for j in columns]
        zeros = passes.count(0.)
        if columns and (zero_peak is None or zeros > zero_peak["zeros"]):
            zero_peak = dict(raw=i, zeros=zeros, missing=passes.count(None), gpu_ms=total)
    return dict(ambiguous=False, pass_fields=len(columns), most_zero_passes=zero_peak, lowest_gpu=minimum,
                render_and_rdg=paired, rdg_larger_than_render=above)


def wait_neighbors(values, begin, end):
    """Compare neighboring CSV rows inside one interval. Neither alignment implies causality."""
    frame = values["FrameTime"]
    indices = range(begin, end)
    out = dict(rows=end-begin, at_least_25=sum(frame[i] >= 25 for i in indices), waits={})
    budget = values.get("GPUMem/LocalBudgetMB")
    if budget is not None:
        out["budget_missing"] = sum(budget[i] is None for i in indices)
        out["budget_zero"] = sum(budget[i] == 0 for i in indices)
        out["budget_zero_at_least_25"] = sum(budget[i] == 0 and frame[i] >= 25 for i in indices)
    for thread in ("GameThread", "RenderThread"):
        wait = values.get(f"Exclusive/{thread}/EventWait")
        if wait is None:
            continue
        # Same eligible indices for same-row and following-row observations.
        # Intervals end one pair early so an input or excluded edge cannot leak in.
        eligible = range(begin, end-1)
        def counts(group):
            return dict(n=len(group), same=sum(frame[i] >= 25 for i in group),
                        following=sum(frame[i+1] >= 25 for i in group),
                        below_then_slow=sum(frame[i] < 25 <= frame[i+1] for i in group))

        out["waits"][thread] = dict(
            missing=sum(wait[i] is None for i in eligible),
            zero=counts([i for i in eligible if wait[i] == 0]),
            under_5=counts([i for i in eligible if wait[i] is not None and 0 < wait[i] < 5]),
            at_least_5=counts([i for i in eligible if wait[i] is not None and wait[i] >= 5]))
    return out


def analyze(header, rows, expected):
    from Tools.Performance.Observatory import StartWindow
    marks = markers(rows, expected)
    cuts = [5, *(i for i, _ in marks[1:-1]), len(rows)-5]
    require(all(a < b for a, b in zip(cuts, cuts[1:])))
    require(header.count("FrameTime") == 1)
    values = {}
    ambiguous = []
    for name in ("FrameTime", *SCOPES, *GAUGES, *DETAIL):
        # In 039 the late header repeats the supplementary draw counter.
        # Keep independent timings, but never guess which draw count to use.
        if name == "DrawCall/Basepass" and header.count(name) > 1:
            ambiguous.append(name)
            continue
        require(header.count(name) <= 1)
        if name not in header:
            continue
        idx = header.index(name)
        column = [float(r[idx]) if len(r) > idx and r[idx] else None for r in rows]
        require(all(x is None or (math.isfinite(x) and x >= 0) for x in column))
        if name in ("Ticks/VolumetricCloud", "RHI/PrimitivesDrawn"):
            require(all(x is None or x.is_integer() for x in column))
        values[name] = column
    dt = values["FrameTime"]
    require(all(dt))

    def summarize(indices):
        counters = {}
        for name, full in values.items():
            if name == "FrameTime":
                continue
            cells = [full[i] for i in indices]
            known = [x for x in cells if x is not None]
            # Wait times can include zero fill. Report coverage and both
            # quantiles so loss of activity does not masquerade as faster work.
            counters[name] = dict(blank=cells.count(None), zero=known.count(0),
                                  reported=FrameAudit.summary(known),
                                  positive=FrameAudit.summary(x for x in known if x))
            if name.startswith("PSO/") and known:
                counters[name]["sum"] = math.fsum(known)
            if name == "CPUUsage_Idle":
                counters[name]["positive_below_one"] = sum(0 < x < 1 for x in known)
        return counters

    def window(a, b):
        if a == b:
            return None
        counters = summarize(range(a, b))
        pressure, spare = [], []
        for u, limit in zip(values.get(GAUGES[-2], [])[a:b], values.get(GAUGES[-1], [])[a:b]):
            if u and limit:
                pressure.append(100*u/limit)
                spare.append(limit-u)
        return dict(begin_raw=a, end_exclusive=b, pacing=Capture.pace(dt[a:b], 60),
                    counters=counters, usage_pct=FrameAudit.summary(pressure),
                    min_spare_mib=min(spare, default=None))

    def sample(i):
        return dict(row=i, samples={name: column[i] for name, column in values.items()})

    # Keep both excluded ends independent of the first in-budget row and
    # the retained windows. GPU counters can settle ahead of frame time.
    edges = dict(leading=[sample(i) for i in range(cuts[0])],
                 trailing=[sample(i) for i in range(cuts[-1], len(rows))])

    # Preserve the raw leading run, even where the normal edge trim masks it.
    end = next((i for i, value in enumerate(dt) if value <= 33.3), len(dt))
    peak = max(range(5, len(rows)-5), key=dt.__getitem__)
    # The release row contains four commands and may span work before input.
    # Use the next complete CSV rows up to and including the row crossing
    # one second. Never enter the first wind command or trim partial frames.
    first = cuts[1] + 1
    stop = first
    elapsed = 0.
    while stop < cuts[2] and elapsed < 1000.:
        elapsed += dt[stop]
        stop += 1
    release = None
    if elapsed >= 1000.:
        release = window(first, stop)
        slow = [i for i in range(first, stop) if dt[i] > 33.3]
        # At most 31 rows can each exceed 33.3 ms in this window. Export
        # only allowlisted numeric fields, never command text or identifiers.
        release["slow"] = [
            dict(**sample(i), through_ms=math.fsum(dt[first:i+1]))
            for i in slow]
    # Nearby scopes may correspond to work queued on different frames.
    # Bound this to two rows on either side and respect both trimmed edges.
    context = [sample(i) for i in range(max(5, peak-2), min(len(rows)-5, peak+3))]

    # The worst single frame can hide a more expensive burst elsewhere.
    # Keep raw coordinates for the first, highest and final hit. Preserve
    # measured zeros and gaps in the neighboring rows, including input cuts.
    bursts = Capture.hitch_groups(dt[cuts[0]:cuts[-1]], cuts[0], {})
    for burst in bursts["groups"]:
        anchors = (burst["first_raw"], burst["peak_raw"], burst["last_raw"])
        nearby = {i for a in anchors for i in range(max(cuts[0], a-2), min(cuts[-1], a+3))}
        burst["context"] = [dict(**sample(i), phase=next(
            label for label, stop in zip(LABELS, cuts[1:]) if i < stop)) for i in sorted(nearby)]

    def cohort(slow):
        # Counters on the same CSV rows are observations, not an additive
        # breakdown or proof that the named task caused those intervals.
        indices = [i for i in range(5, len(rows)-5) if (dt[i] > 33.3) == slow]
        if not indices:
            return None
        return dict(n=len(indices), first_raw=indices[0], last_raw=indices[-1],
                    counters=summarize(indices))

    # Compare slow and ordinary successor rows against their own preceding
    # intervals. Drop row 5 from this analysis alone, as its predecessor is
    # outside the retained window. Consecutive slow rows remain consecutive.
    quiet = 0.
    settled = set()
    for i in range(5, len(rows)-5):
        if quiet > 250.:
            settled.add(i)
        quiet = quiet+dt[i] if dt[i] <= 33.3 else 0.

    def preceding(slow, isolated=False):
        indices = [i-1 for i in range(6, len(rows)-5) if (dt[i] > 33.3) == slow
                   and (not isolated or i in settled)]
        if not indices:
            return None
        return dict(n=len(indices), also_slow=sum(dt[i] > 33.3 for i in indices),
                    counters=summarize(indices))

    def physics_waits():
        # Keep the worker and waiting thread independent, including neighboring
        # raw frames. The CSV scopes may straddle different frame boundaries.
        if not all(key in values for key in PHYSICS):
            return None
        paired = [i for i in range(5, len(dt)-5) if all(values[k][i] is not None for k in PHYSICS)]
        elevated = [i for i in paired if all(values[k][i] > 5. for k in PHYSICS)]
        around = sorted({i+d for i in elevated[:8] for d in (-1, 0, 1)})
        keys = ("FrameTime", "GPUTime", "GameThreadTime", *PHYSICS)
        return dict(reported=len(paired), both_over_5=len(elevated),
                    same_row_over_33_3=sum(dt[i] > 33.3 for i in elevated),
                    next_row_over_33_3=sum(i+1 < len(dt)-5 and dt[i+1] > 33.3 for i in elevated),
                    first_raw=elevated[:8],
                    context=[dict(raw=i, samples={k: values[k][i] for k in keys if k in values}) for i in around])

    return dict(raw=len(rows), anchors=marks, worst_retained_raw=peak, worst_context=context,
                **StartWindow.split(dt, cuts[1], window),
                hitch_bursts=bursts,
                scope_coverage=scope_coverage(header, rows),
                budget_coverage=Gaps.account(header, rows, paired_draws=True),
                physics_waits=physics_waits(),
                wait_neighbors=dict(retained=wait_neighbors(values, cuts[0], cuts[-1]),
                                    phases={name: wait_neighbors(values, a, b)
                                            for name, a, b in zip(LABELS, cuts, cuts[1:])}),
                before_slow=preceding(True), before_ordinary=preceding(False),
                quiet_before_slow=preceding(True, True), quiet_before_ordinary=preceding(False, True),
                cloud_episodes=CloudEpisodes.episodes(values, window),
                opening_recovery=CloudEpisodes.opening_recovery(values, cuts[1], cuts[2]),
                # Common retained prefix of the 039 and 065 incidents and repeats.
                # Keep the whole sprint alongside it. Never extend beyond release.
                first_14_sprint=window(5, 19) if cuts[1] >= 19 else None,
                stall_signals=CloudEpisodes.stall_signals(values),
                over_33_3_ms=cohort(True), at_or_below_33_3_ms=cohort(False),
                ambiguous_columns=ambiguous, edge_rows=edges,
                after_release=release,
                whole=window(5, len(rows)-5), raw_opening=window(0, end),
                trimmed_opening=window(5, min(max(5, end), len(rows)-5)),
                phases={name: window(a, b) for name, a, b in zip(LABELS, cuts, cuts[1:])})


WREN_FLAGS = ('-unattended -nosplash -NoSound -NoLiveCoding -NoP4 -NoRestoreOpenAssets '
              '-ExecCmds="py Companion.py" -NoSourceControl -NoAutoRecompile '
              '-ModelContextProtocolPort=PORT -NoThrottling -MeadowAudit -DisableAllScreenMessages '
              '-CompanionTest -PairAudit -CreekPair -ExpectBalanced -csvGpuStats -csvCategories=GPUMem '
              '-PairedFace -ReachAudit -CloudMips -OutletSaved -CreekLensPair -CreekFlowPair -WindDial '
              '-GustDisplay -RainAudit -FaceControls -SwellTest -MULTIHOME=127.0.0.1 -WaymarkTest')


def wren_control(line, classic=False, settled=False):
    line = re.sub(r'^[^"\r\n]*?\.uproject" ', "", line)
    line, n = re.subn(r"(?<=-ModelContextProtocolPort=)\d{1,5}\b", "PORT", line)
    expected = WREN_FLAGS.replace("-PairAudit", "-ClassicWalker -PairAudit") if classic else WREN_FLAGS
    line = line.removesuffix('"')
    if settled:
        tokens = line.split(" ")
        require(tokens.count("-SettlePair") == 1)
        tokens.remove("-SettlePair")
        line = " ".join(tokens)
    require(n == 1 and line == expected)


def check(log, profile, *, soil_arm=None, view_audit=False, prelude=None, cloud_mips=False,
          budget_probe=False, creek_flow=False, reach=None, glint_control=False, creek_lens=False,
          shadow_pulse=False, drift_probe=False, fir_arm=None, facet_saved=False, outlet_saved=False,
          field_grass=False, meadow_pulse=False, steady=None, require_jet=False, require_rain=False,
          rain_trial=None, require_foam=False, require_water=False, wren=False, classic=False, settled=False,
          work_audit=False):
    from Tools.Performance.Observatory import WorkReceipt
    require(not work_audit or (wren and settled))
    require(not (wren and classic))
    require(not settled or wren or classic)
    if wren or classic:
        require(not (field_grass or meadow_pulse or steady or shadow_pulse or rain_trial))
        drift_probe = outlet_saved = require_jet = require_rain = require_foam = require_water = True
    require(not require_jet or outlet_saved)
    require(steady is None or (steady in ("direct", "reverse") and not meadow_pulse))
    meadow_pulse = meadow_pulse or steady is not None
    require(soil_arm is None or prelude is None)
    require(not meadow_pulse or (outlet_saved and not field_grass))
    require(not field_grass or outlet_saved)
    require(not facet_saved or drift_probe)
    require(not outlet_saved or (drift_probe and not facet_saved))
    if outlet_saved and shadow_pulse:
        require(require_water and require_foam and not (field_grass or meadow_pulse or steady))
    if view_audit:
        require(not any((cloud_mips, budget_probe, creek_flow, shadow_pulse, glint_control, creek_lens,
                         drift_probe)) and all(v is None for v in (reach, prelude, soil_arm, fir_arm)))
    require(not creek_flow or (prelude is None and soil_arm is None))
    require(reach is None or (not any((view_audit, cloud_mips and reach != "audit", creek_flow, budget_probe)) and
                              prelude is None and soil_arm is None))
    require(not glint_control or (not any((view_audit, cloud_mips, creek_flow, budget_probe))
                                 and reach is None and prelude is None and soil_arm is None))
    require(not creek_lens or (not any((view_audit, cloud_mips, creek_flow, budget_probe, glint_control))
                               and reach is None and prelude is None and soil_arm is None))
    require(not shadow_pulse or drift_probe or (cloud_mips and reach == "audit"))
    if drift_probe or fir_arm is not None:
        require(not drift_probe or fir_arm is None)
        require(not any((view_audit, cloud_mips, creek_flow, budget_probe, glint_control, creek_lens))
                and soil_arm is None and prelude is None and reach is None)
    if drift_probe:
        # One observed 054 diagnostic, with pre-join bank work and camera
        # checks after STOP. Never classify it as an ordinary paired control.
        creek_flow = cloud_mips = creek_lens = True
        reach = "audit"
    uid, scene = Pair.evidence(log, reach=reach, glint_control=glint_control, creek_lens=creek_lens,
                               shadow_pulse=shadow_pulse, drift_probe=drift_probe, fir_arm=fir_arm,
                               view_audit=view_audit, facet_saved=facet_saved, outlet_saved=outlet_saved,
                               field_grass=field_grass, meadow_pulse=meadow_pulse, steady=steady, wren=wren,
                               classic=classic, settled=settled)
    require(not require_jet or scene.get("post_capture_jet") is not None)
    if require_foam:
        jets = scene.get("post_capture_jet") or {}
        require(outlet_saved and all(jets.get(k, {}).get("foam_join") == .94 for k in ("host", "peer")))
    if view_audit:
        require(scene["recipe"] == 4 and scene["firs"] == 7342)
    require((scene["bank"] is not None) == creek_flow)
    creek = dict(nodes=151, midpoints=132) if scene["recipe"] == 5 else dict(nodes=152, midpoints=133)
    require(scene["quality_groups"] == [2]*5 and scene["creek"] == creek)
    text = log.read_text(encoding="utf-8-sig", errors="replace")
    command, = re.findall(r"LogInit: Command Line: (.*)", text)

    def controls(line):
        if wren or classic:
            wren_control(WorkReceipt.control(line, work_audit), classic, settled)
        require("-csvstatcounts" not in line.lower())
        flags = {s.strip('"') for s in line.lower().split()}
        require(REQUIRED <= flags and not CHANGED.intersection(f.split("=")[0] for f in flags))
        ViewEvidence.control(line, view_audit)
        observers = [s.strip('"') for s in line.lower().split() if s.strip('"').startswith("-cloudmips")]
        require(observers == (["-cloudmips"] if cloud_mips else []))
        BudgetEvidence.control(line, budget_probe)
        Pair.require_flow(line, creek_flow)
        Pair.require_grass(line, field_grass)
        Pair.require_glints(line, glint_control)
        LensEvidence.control(line, creek_lens, facet_saved=facet_saved, outlet_saved=outlet_saved)
        ReachEvidence.control(line, reach, shadow_pulse=shadow_pulse, drift_probe=drift_probe,
                              meadow_pulse=meadow_pulse, steady=steady, classic=classic, settled=settled)
        Capture.check_steady(line, steady)
        Pulse.control(line, shadow_pulse)
        SoilEvidence.check_command(line, soil_arm)
        Prelude.check_command(line, prelude)

    controls(command)
    soil = SoilEvidence.receipts(text, soil_arm)
    elapsed = Prelude.receipt(text, prelude)
    residency = CloudMips.read(text, cloud_mips)
    require(re.findall(r"GENESIS_FACE selected=(\d+)", text) == ["3"])
    require(text.count("GENESIS_RUNOFF_PAIR PASS") == 1)
    records = [(int(i), k) for k, i in re.findall(
        r'CSVEvent "Cmd: ((?:Input\.|CsvProfile)[^"]+)" \[Frame (\d+)\]', text)]
    header, rows, active = Capture.read_csv(profile, expected_id=uid, check_command=controls,
                                             creek_lens=creek_lens, shadow_pulse=shadow_pulse, fir_arm=fir_arm,
                                             view_audit=view_audit, meadow_pulse=meadow_pulse, steady=steady,
                                             classic=classic, settled=settled)
    require(FLAGS <= set(active) and not CHANGED.intersection("-"+k.lower() for k in active))
    require(re.findall(r"LogCsvProfiler: Display:\s+Frames : (\d+)", text) == [str(len(rows))])
    if steady:
        # The 059 measurement begins after movement, not at the face key.
        # No sprint phase or input-event offsets exist in this CSV.
        from Tools.Performance.Qualification import SteadyMeadow
        report = SteadyMeadow.analyze(text, scene["pulses"], header, rows, records, steady)
        report["budget_coverage"] = Gaps.account(header, rows)
        report["rain_frames"] = RainFrames.analyze(text, header, rows, paired=True, required=require_rain,
                                                   trial=rain_trial, water=require_water)
        report["post_capture_jet"] = scene.get("post_capture_jet")
        report["outlet_meadow"] = scene["outlet_meadow"]
        report["sea"] = scene["outlet"]["sea"]
        report["recipe"] = scene["recipe"]
        report["cloud_mips"] = residency
        return report
    report = analyze(header, rows, records)
    if wren or classic:
        from Tools.Performance.Experience import CharacterCost
        report["character"] = CharacterCost.measure(header, rows, report["anchors"], classic=classic, text=text)
        work = WorkReceipt.verify(text, header, rows, report, work_audit)
        if work_audit:
            report["work_audit"] = work
    release = tuple(point[0] for point in report["anchors"][1:3])
    report["rain_frames"] = RainFrames.analyze(text, header, rows, paired=True, required=require_rain,
                                                release=release, trial=rain_trial, water=require_water)
    report["soil_trial"] = soil
    report["view_audit_requested"] = view_audit
    report["camera_views"] = ViewEvidence.verify(text, header, rows, view_audit)
    report["prelude"] = elapsed
    report["cloud_mips"] = residency
    if residency is not None:
        residency["mask_log_positions"] = CloudMips.positions(text, records, residency["assets"]["T_CloudMask"])
    report["budget_probe"] = BudgetEvidence.verify(text, header, rows, budget_probe)
    report["bank"] = scene["bank"]
    report["recipe"] = scene["recipe"]
    report["post_capture_lens"] = scene["post_capture_lens"]
    report["post_capture_jet"] = scene.get("post_capture_jet")
    report["glint_control"] = glint_control
    report["csv_gt_stall_warning"] = "Game thread stalled waiting for CSV processing thread" in text
    report["drift_probe"] = drift_probe
    report["facet_saved"] = facet_saved
    report["fir_trial"] = scene.get("fir_trial")
    report["outlet_saved"] = outlet_saved
    report["outlet_meadow"] = scene.get("outlet_meadow")
    if meadow_pulse:
        report["meadow_pulse"] = MeadowPulse.analyze(scene["pulses"], residency["mask_log_positions"],
                                                     header, rows, report["anchors"])
    report["reach"] = (scene["outlet"] if outlet_saved else
                       ReachEvidence.verify(text, reach, shadow_pulse=shadow_pulse, drift_probe=drift_probe))
    report["shadow_pulse"] = Pulse.analyze(text, header, rows, report["anchors"][1][0], shadow_pulse)
    return report


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    cli.add_argument("profile", type=Path)
    cli.add_argument("--soil-arm", choices=SoilEvidence.ARMS, help="Require a verified #15 trial in both worlds")
    cli.add_argument("--view-audit", action="store_true", help="Require matching #21 role layouts, ordinals and receipts")
    cli.add_argument("--prelude", choices=(0, 5), type=int, help="Require the diagnostic pre-input delay")
    cli.add_argument("--cloud-mips", action="store_true", help="Require both original 045 cloud observers")
    cli.add_argument("--budget-probe", action="store_true", help="Require #16 query receipts and CSV sequence pairs")
    cli.add_argument("--creek-flow", action="store_true", help="Require the 047 pre-join bank-current checks")
    cli.add_argument("--glint-control", action="store_true", help="Require the 050 in-memory Glints control")
    cli.add_argument("--creek-lens", action="store_true", help="Require the separate 052 post-capture camera checks")
    cli.add_argument("--reach", choices=ReachEvidence.ARMS, help="Select 053 audit or a separate #17 v3 build")
    cli.add_argument("--shadow-pulse", action="store_true", help="Require the pulse with audit and mips or --drift-probe")
    cli.add_argument("--drift-probe", action="store_true", help="Require all four 054 paired observers")
    cli.add_argument("--outlet-saved", action="store_true", help="Require v5 outlet with the four observers")
    cli.add_argument("--require-jet", action="store_true", help="Require both 062 post-capture wet flow receipts")
    cli.add_argument("--require-rain", action="store_true", help="Require the 063 CPU rain counters and role logs")
    cli.add_argument("--require-foam", action="store_true", help="Require the 065 outlet runoff and .94 join on both views")
    cli.add_argument("--require-water", action="store_true", help="Require paired water bead and cost records")
    cli.add_argument("--wren", action="store_true", help="Require the complete 067 Wren Host route")
    cli.add_argument("--classic-walker", action="store_true", help="Require the paired ClassicWalker control")
    cli.add_argument("--settled", action="store_true", help="Require two callbacks between bank checks and start")
    cli.add_argument("--rain-trial", choices=RainFrames.TRIALS, help="Require the matching DropFloor observer")
    cli.add_argument("--field-grass", action="store_true", help="Require the 057 editor grass control on v5")
    cli.add_argument("--meadow-pulse", action="store_true", help="Require four verified grass visibility changes")
    cli.add_argument("--steady", choices=("direct", "reverse"), help="Separate post-movement 059 diagnostic")
    cli.add_argument("--facet-saved", action="store_true", help="Require 055 FacetSaved with the four observers")
    cli.add_argument("--fir-arm", choices=FirTrial.ARMS, help="Select one isolated #20 fir trial")
    args = cli.parse_args()
    try:
        result = check(args.log, args.profile, soil_arm=args.soil_arm, view_audit=args.view_audit,
                       prelude=args.prelude, cloud_mips=args.cloud_mips, budget_probe=args.budget_probe,
                       creek_flow=args.creek_flow, reach=args.reach, glint_control=args.glint_control,
                       creek_lens=args.creek_lens, shadow_pulse=args.shadow_pulse, drift_probe=args.drift_probe,
                       fir_arm=args.fir_arm, facet_saved=args.facet_saved, outlet_saved=args.outlet_saved,
                       field_grass=args.field_grass, meadow_pulse=args.meadow_pulse, steady=args.steady,
                       require_jet=args.require_jet, require_rain=args.require_rain, rain_trial=args.rain_trial,
                       require_foam=args.require_foam, require_water=args.require_water, wren=args.wren,
                       classic=args.classic_walker, settled=args.settled)
        print(json.dumps(result, allow_nan=False, indent=2))
    except (OSError, ValueError, IndexError, OverflowError, ZeroDivisionError, csv.Error):
        cli.error("Invalid, mismatched or unsupported Tempest capture")
