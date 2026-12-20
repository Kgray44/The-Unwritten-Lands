"""Conditional UE 5.9 volume footprint from an existing review. Never a timing."""
import argparse
import math
import re
from pathlib import Path


def grid(size, pixel, slices, limit=2048):
    """Normal single-view D3D12 path. Clamp the effective tile for oversized views."""
    if min(*size, pixel, slices, limit) <= 0 or slices > limit:
        raise ValueError("invalid fog parameters")
    tile = max(pixel, (max(size) + limit - 1)//limit)
    return tuple((axis + tile - 1)//tile for axis in size) + (slices,)


def read(lines, start, stop):
    if not 0 <= start <= stop:
        raise ValueError("invalid interval")
    settings, frame, profile = {}, start, None
    for line in lines:
        for name, value in re.findall(r'\[\[r\.VolumetricFog(\.GridPixelSize|\.GridSizeZ|):([^\]]+)\]\]', line):
            settings[name] = int(value)
        if 'RAD_VIEW ' not in line:
            continue
        record = dict(re.findall(r'(\w+)=([^ \r\n]+)', line.split('RAD_VIEW ', 1)[1]))
        if not start <= int(record['f']) <= stop:
            continue
        if int(record['f']) != frame:
            raise ValueError("duplicate, gap or unordered view")
        frame += 1
        def rect(key):
            x, y, w, h = map(int, record[key].split(','))
            if min(x, y) < 0 or min(w, h) <= 0:
                raise ValueError("bad rectangle")
            return x, y, w, h
        current = (record['key'], rect('primary'), rect('output'), settings[''],
                   settings['.GridPixelSize'], settings['.GridSizeZ'])
        if profile is not None and profile != current:
            raise ValueError("split the interval at each view or grid change")
        profile = current
    if frame != stop + 1:
        raise ValueError("incomplete view interval")
    _, primary, output, enabled, pixel, slices = profile
    if enabled != 1:
        raise ValueError("fog disabled in logged configuration")
    return primary[2:], output[2:], grid(primary[2:], pixel, slices)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('log', type=Path)
    cli.add_argument('start', type=int)
    cli.add_argument('stop', type=int, help='inclusive frame')
    args = cli.parse_args()
    with args.log.open(encoding='utf-8-sig', errors='replace') as source:
        primary, output, view = read(source, args.start, args.stop)
    print("primary", primary, "output", output, "conditional view grid", view,
          "cells", math.prod(view), "one view-sized RGBA16F payload MiB",
          round(math.prod(view)*8/2**20, 4))
    print("Logged CVars only. Volume activity, scene texture extent, allocation and time unknown.")
