"""Versioned instructions for Core's harnesses. No launch or registry writes."""
from itertools import product

VERSION = 1
# Island.cpp defaults. Check the actual camera, including map overrides, in each log.
# Local metres, pitch, yaw and FOV in degrees.
CAMERAS = {
    "Open water": (79, 0, 2.2, -6, -23, 75),
    "Shallows": (83, 0, 1.5, -46, 12, 75),
    "Ridge": (-80, 80, 66, -13, -12, 75),
    "Clearing": (10, 0, 10.4, -8, 4, 75),
    "Forest": (-6, 60, 13.71, 4, 53, 75),
    "Forest edge": (-8, 58, 13.85, -6, -15, 75),
    "Headland": (84, 1, 2.3, 6, -68, 75),
    "Cove": (110, -43, 2.8, -4, 148, 75),
    "Crosswind": (131, -60, 1.35, -4, 102, 66),
}
FACES = ("Morning Stillness", "Golden Coast", "Passing Squall",
         "Ocean Tempest", "Moonlit Waters")

# Route recipe, required outcome and counters. A recipe is not a passing replay.
ROUTES = {
    "B01": ("First launch after recorded cold state", "collision, assets and first accepted movement",
            ("control_ms", "PSO/PSOMisses")),
    "B02": ("Repeat B01 unchanged with warm caches", "same spawn and accepted input",
            ("control_ms", "PSO/PSOMisses")),
    "B03": ("Forest to Forest edge, then walk 60 s in each view", "grounded and consistent fir counts",
            ("GPU/NaniteVisBuffer", "GPU/ShadowDepths", "RHI/DrawCalls")),
    "B04": ("ShadowWalk stress 38 s then separate 480 s soak", "PASS, no overflow or fallback",
            ("GPU/ShadowProjection", "GPU/ShadowDepths", "vsm_pages")),
    "B05": ("Sprint from Clearing for 6 s, turn 180 degrees and return, repeat 5 times",
            "shared tile identities, no collision change", ("tile_add_ms", "tile_retire_ms")),
    "B06": ("PIE ShoreWalk then separate Wade and CreekReview crossing", "stop, wet save rejected, dry return",
            ("GPU/SingleLayerWater", "GPU/SingleLayerWaterDepthPrepass", "water_queries")),
    "B07": ("FaceRoute with WindMotion, WindDial and FaceAudit", "tempest, calm, gust recovery",
            ("GPU/VolumetricCloud", "GPU/Translucency", "rain_ms")),
    "B08": ("Moonlit Waters, Forest and Forest edge, 30 s each", "moon visible and shadows intact",
            ("GPU/ShadowDepths", "GPU/Lights")),
    "B09": ("Golden Coast to Moonlit Waters and back twice at Headland", "both transitions settle",
            ("GPU/SkyAtmosphere", "GPU/VolumetricCloudShadow", "GPU/Lights")),
    "B10": ("Walking from spawn, alternate view every second for 60 s", "60 switches, same pawn",
            ("Exclusive/GameThread/Camera",)),
    "B11": ("Build 1166 v3, radius 512 m, relief 84 m", "verify lattice, channel, groves and landing",
            ("sample_ms", "ground_mesh_ms", "register_ms", "build_ms")),
    "B12": ("WaymarkTest isolated save/new/earlier/continue repeated 3 times", "all visits and old identities",
            ("notice_ms", "PhysicalUsedMB", "GPUMem/LocalUsedMB")),
    "B13": ("Independent host and client, matched crossing and 60 s walk", "separate clocks and shared water",
            ("Replication/OutKBytes", "Replication/Ping", "corrections")),
    "B14": ("Wayfinder review, 3 menu/field pairs, 45 warm + 180 frames per window",
            "focus restored, separate hidden and visible developer trials",
            ("GPU/SlateUI", "Exclusive/GameThread/UI", "Slate/GameThread/DrawWindows_Private")),
    "B15": ("Repeat 60 s forest, meadow, coast and storm legs for 1800 s", "continuous, no yield or overflow",
            ("PhysicalUsedMB", "GPUMem/LocalUsedMB", "GPUMem/LocalBudgetMB", "gpu_temperature")),
    "B16": ("Two shutter confirmations via mouse, repeat via keyboard", "files written and gameplay restored",
            ("capture_latency_ms", "restore_ms")),
}


def cases():
    for key, (route, checks, counters) in ROUTES.items():
        yield dict(id=key, version=VERSION, route=route, check=checks, counters=counters,
                   kind="photography" if key == "B16" else "timing")
    for face, camera in product(FACES, CAMERAS):
        yield dict(id="FiveFaces", version=VERSION, recipe=2, face=face, camera=camera,
                   pose=CAMERAS[camera], check="verify actual transform and settled face separately")
