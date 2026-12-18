"""Versioned camera and travel inputs for a single Windward packaged Development run.

Use -csvExecCmds for bounded events on the raw capture clock. A benchmark
step fixes game time only. A shot run is a visual witness, never a timing arm.
"""
from .Routes import FACES

VERSION = 1
FACES_BY_KEY = dict(zip(("One", "Two", "Three", "Four", "Five"), FACES))
ROUTES = ("boot", "geometry", "loop", "creek", "trees", "coast", "finder", "front", "weather",
          "cloak", *FACES_BY_KEY)
# One continuous sequence preserves accumulated wetness. Keep the separate
# single-face runs above for comparisons starting from a fresh climate.
WEATHER = tuple((36+252*i,key) for i,key in enumerate(FACES_BY_KEY))


def keys(frame, key, duration=3):
    return [(frame, "Input.+key "+key), (frame+duration, "Input.-key "+key)]


def turn(start, frames=60):
    # Measure the actual yaw arc. Mouse sensitivity is profile-dependent.
    return [(start, "Input.+key MouseX 34.285714"), (start+frames, "Input.+key MouseX 0"),
            (start+frames+2, "Input.-key MouseX")]


def warp(frame, xyz, pitch, yaw):
    return [(frame, f"BugItGo {xyz} {pitch} {yaw} 0"), (frame, "Walk")]


def plan(name, images=False):
    fps = None
    flags = []
    if name == "boot":
        total = 360
        events = keys(8, "W", 197)+keys(85, "LeftShift", 95)+keys(228, "V")+keys(276, "V")
        witnesses = (5, 15, 40, 90, 150, 230, 260, 320)
    elif name == "geometry":
        total = 120
        events = [(40, "stat unit"), (60, "r.ProfileGPU.ShowUI 0"),
                  (60, "r.ProfileGPU.ShowLeafEvents 1"), (61, "ProfileGPU")]
        witnesses = (90,)
        images = True
    elif name == "front":
        total = 210
        flags = ["-WayfinderReview"]
        events = []
        witnesses = (10, 40, 100, 190)
    elif name == "loop":
        # Step-controlled input keeps the movement path independent of frame rate.
        fps, total = 60, 1100
        events = (keys(45, "W", 125)+turn(200)+keys(310, "W", 272)+keys(310, "LeftShift", 268)
                  +turn(616, 30)+keys(690, "W", 282)+keys(690, "LeftShift", 278)+turn(998, 30))
        witnesses = (160, 200, 215, 230, 245, 260, 312, 570, 615, 632, 650, 950, 1040)
    elif name == "cloak":
        # Original sunny Windward, no weather or camera override. Include
        # both recovery directions outside a first-person sprint window.
        fps, total = 60, 610
        events = (keys(44,"V")+keys(102,"W",386)+keys(102,"LeftShift",382)+keys(530,"V"))
        witnesses = (32, 77, 126, 240, 352, 460, 523, 583)
    elif name == "finder":
        fps, total = 30, 370
        events = (keys(28, "V")+keys(60, "C")+keys(92, "RightMouseButton")+keys(125, "F")
                  +keys(208, "RightMouseButton")+keys(242, "C")+keys(270, "V")+keys(303, "W", 50))
        if images:
            events += keys(165, "LeftMouseButton")
        witnesses = (15, 53, 84, 113, 151, 200, 231, 263, 299, 341)
    elif name in ("creek", "trees"):
        fps, total = 30, 495
        start = (warp(12, "-636.94 -1759.26 1015", -18, -16) if name == "creek"
                 else warp(12, "-1200 -1100 1230", -9, -28))
        events = start+keys(90, "W", 130)+turn(250)+keys(340, "V")+keys(375, "W", 90)
        if name == "trees":
            events += keys(90, "LeftShift", 127)+keys(375, "LeftShift", 87)
        witnesses = (80, 117, 204, 251, 265, 280, 295, 310, 354, 455)
    elif name == "coast":
        fps, total = 30, 650
        events = keys(35, "W", 514)+keys(35, "LeftShift", 511)+turn(567)
        witnesses = (30, 160, 270, 412, 485, 525, 570, 600, 627)
    elif name == "weather":
        # 12 simulation steps/s for a short visual contact sheet. Never use
        # this witness cadence to evaluate the responsiveness of movement.
        if not images:
            raise ValueError("Visual weather sequence only")
        fps, total = 12, 1300
        flags = ["-FaceControls"]
        events = warp(12, "-636.94 -1759.26 1015", -18, -16)
        witnesses = []
        for at,key in WEATHER:
            events += keys(at,key)
            witnesses += [at+228, at+243]
    elif name in FACES_BY_KEY:
        # Compare the same third-person ford on every face, including the blend.
        fps, total = 20, 490
        flags = ["-FaceControls"]
        events = warp(12, "-636.94 -1759.26 1015", -18, -16)+keys(32, name)
        witnesses = (419, 456, 477)
    else:
        raise ValueError(name)
    if fps:
        flags += ["-benchmark", f"-fps={fps}"]
    if images:
        events += [(t, "Shot") for t in witnesses]
    return total, sorted(events, key=lambda item: item[0]), flags
