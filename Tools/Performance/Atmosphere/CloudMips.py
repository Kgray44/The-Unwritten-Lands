"""Read the original 045 change-only cloud observers as process-wide evidence."""
import re

TEXTURES = {"T_CloudPattern", "T_CloudMask", "T_Profile_08", "VT_Lightning", "VT_PerlinWorley_Balanced"}
PREFIX = "GENESIS_CLOUD_MIPS "
SAMPLE = re.compile(r"view=L_Windward age=(\d{1,3}\.\d{3}) frame=(\d{1,19}) "
                    r"asset=/Engine/EngineSky/VolumetricClouds/(\w+)\.\3 valid=1 stream=([01]) "
                    r"resident=(\d{1,3}) requested=(\d{1,3}) max=(\d{1,3})")


def require(ok):
    if not ok:
        raise ValueError("Incomplete or ambiguous 045 cloud observers")


def read(text, enabled):
    # Both PIE worlds report L_Windward. Group by asset and global engine
    # tick only. Do not assign these samples to a world or to CSV row IDs.
    records = re.finditer(r"GENESIS_CLOUD_MIPS[^\r\n]*", text)
    if not enabled:
        require(next(records, None) is None)
        return None
    frames = []
    ends = 0
    initial = None
    timeline = {name: {} for name in sorted(TEXTURES)}
    events = 0
    previous = -1
    for item in records:
        events += 1
        require(events <= 4096)
        row = item.group().strip()
        require(row.startswith(PREFIX))
        row = row[len(PREFIX):]
        if start := re.fullmatch(r"start view=L_Windward textures=5 frame=(\d{1,19})", row):
            require(not initial and not ends and len(frames) < 2)
            frame = int(start[1])
            require(frame >= previous)
            previous = frame
            frames.append(frame)
            initial = TEXTURES.copy()
        elif end := re.fullmatch(r"end view=L_Windward age=(\d{1,3}\.\d{3})", row):
            require(not initial and len(frames) == 2 and float(end[1]) >= 12. and ends < 2)
            ends += 1
        else:
            match = SAMPLE.fullmatch(row)
            require(match and frames and ends < 2)
            age, raw, name = match.groups()[:3]
            frame = int(raw)
            stream, resident, requested, maximum = state = tuple(map(int, match.groups()[3:]))
            require(frame >= previous and name in TEXTURES and maximum > 0 and
                    resident <= maximum and requested <= maximum)
            previous = frame
            if initial:
                require(frame == frames[-1] and name in initial and float(age) < .1)
                initial.remove(name)
            asset = timeline[name]
            require(frame not in asset or asset[frame] == state)
            asset[frame] = state
    require(ends == 2)
    result = {}
    for name, asset in timeline.items():
        samples = list(asset.items())
        _, (stream, resident, requested, maximum) = samples[0]
        require(all((s, m) == (stream, maximum) for _, (s, _, _, m) in samples))
        request = next((i for i, (_, _, r, _) in samples if r == maximum), None)
        full = next((i for i, (_, n, r, _) in samples if n == r == maximum), None)
        result[name] = dict(stream=bool(stream), initial_resident=resident, initial_requested=requested,
                            maximum=maximum, sampled_ticks=len(samples), first_full_request=request,
                            first_full_observation=full,
                            observed_tick_gap=None if full is None else full-request)
    return dict(assets=result, observer_start_ticks=frames, role_mapping=None, csv_row_offset=None)
