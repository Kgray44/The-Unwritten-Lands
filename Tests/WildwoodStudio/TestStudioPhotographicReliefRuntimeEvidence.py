import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Verdant/Studio"))
import StudioPhotographicReliefRuntimeEvidence as E

# Synthetic parser fixture only, not runtime evidence.
def log(trial):
    rows=[]
    if trial:
        rows.extend([
            f"STUDIO_PHOTOGRAPHIC_RELIEF_ADMISSION source_sha1={E.SOURCE} bytes=8388608 source_relative=1 authored_max_m=0.018000 material={E.MATERIAL} near_cap=32 triangle_cap=102400 physical_terrain_mutation=0",
            "STUDIO_PHOTOGRAPHIC_RELIEF_PATCH id=000001 parent=000000 parent_kind=0 x_m=1.0 y_m=2.0 triangles=1200 envelope_m2=.54 max_rise_m=.015",
            f"STUDIO_PHOTOGRAPHIC_RELIEF_CANDIDATE actual_component=1 vertices=700 triangles=1200 patches=1 no_collision=1 no_navigation=1 exact_buffer=1 native_vertex_seats=700 max_native_seat_delta_cm=.08 exact_material={E.MATERIAL}"])
    else: rows.append(f"STUDIO_PHOTOGRAPHIC_RELIEF_CONTROL exact_material={E.MATERIAL} source_geometry=0")
    n=int(trial)
    rows.extend([
        f"STUDIO_PHOTOGRAPHIC_RELIEF_VIEW stage=ForestGround geometry=Studio03Hydraulic_1234 location_cm=12,34,56 rotation_deg=1,2,3 fov=80 trial={n}",
        f"STUDIO_PHOTOGRAPHIC_RELIEF_RESIDENCY stage=ForestGround ready=1 settled=1 selected={n} resident={n} triangles={1200*n} registered_total={n} rejected_total=0 retired_total=0 verified_buffers=1 physical_owner_unchanged=1",
        "STUDIO_CAPTURE_READY stage=ForestGround frame=100 shaders=0 assets=0 compiling=0 editor_manager=1 streak=8"])
    if trial:rows.append("STUDIO_PHOTOGRAPHIC_RELIEF_RETIRE id=000001 remaining=0")
    rows.append(f"STUDIO_PHOTOGRAPHIC_RELIEF_END resident=0 registered_total={n} rejected_total=0 retired_total={n}")
    return "\n".join(rows)

class TestRuntime(unittest.TestCase):
    def test_matched_required(self):
        a=E.inspect(log(False),["ForestGround"],False)
        b=E.inspect(log(True),["ForestGround"],True)
        p=E.matched(a,b)
        self.assertFalse(p["release_eligible"])
        self.assertEqual(p["stages"]["ForestGround"]["actual_triangles"],1200)
    def test_physical_capture_fail_closed(self):
        for changed in ("exact_buffer=0","native_vertex_seats=699","remaining=1","verified_buffers=0"):
            key=changed.split("=")[0]
            old={"exact_buffer":"1","native_vertex_seats":"700","remaining":"0","verified_buffers":"1"}[key]
            with self.assertRaises(ValueError):E.inspect(log(True).replace(key+"="+old,changed),["ForestGround"],True)
        a=E.inspect(log(False),["ForestGround"],False)
        b=E.inspect(log(True).replace("rotation_deg=1,2,3","rotation_deg=1,4,3"),["ForestGround"],True)
        with self.assertRaises(ValueError):E.matched(a,b)

if __name__=="__main__":unittest.main()
