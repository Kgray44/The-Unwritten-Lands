"""Field checks independent of camera and renderer. Use only on Windward PIE."""
import math
import unreal as u


def check_swell(island, verbose=False):
    origin = island.get_actor_location()
    def point(m, t):
        return island.water_at(origin + u.Vector(m*100., 0., 0.), t)
    assert not point(0, 0).get_editor_property("valid")
    assert not point(10000, 0).get_editor_property("valid")
    radius = island.get_editor_property("recipe").get_editor_property("radius")
    sample = next(m for m in range(40, 118) if
                  island.elevation_metres(u.Vector2D(m*radius/128.,0.)) < -5.)
    x = sample*radius/128.
    heights = []
    for i in range(41):
        w = point(x, i*.25)
        assert w.get_editor_property("valid") and w.get_editor_property("has_swell")
        height = w.get_editor_property("surface_z") - origin.z
        assert abs(height) <= 116.1
        assert abs(w.get_editor_property("normal").length()-1.) < 1e-5
        assert w.get_editor_property("particle_velocity").length() < 240.
        depth = w.get_editor_property("mean_depth")
        assert abs(depth+100.*island.elevation_metres(u.Vector2D(x,0.))) < .01
        heights.append(round(height, 4))
    assert max(heights)-min(heights) > 10.
    if verbose:
        u.log(f"GENESIS_WATER samples={len(heights)} x_m={x} depth_cm={depth:.1f} "
              f"min_cm={min(heights)} max_cm={max(heights)}")
    return tuple(heights)
