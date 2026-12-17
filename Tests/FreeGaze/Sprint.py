"""Observe Core's unchanged ShoreWalk during its screenshot-free sprint interval."""
import traceback
import unreal as u
import PIE as route

assert route.balanced and route.shore and route.audit and not route.shots
seen = set()


def observe(dt):
    if route.ending:
        u.unregister_slate_post_tick_callback(handle)
        return
    leg = route.route
    if not leg or leg.sprint is None or leg.stop is not None:
        return
    for threshold in (250., 4000.):
        if threshold in seen or leg.max_x < threshold:
            continue
        seen.add(threshold)
        try:
            width, height = leg.pawn.get_controller().get_viewport_size()
            assert width > 0 and height > 0
            values = tuple(u.SystemLibrary.get_console_variable_float_value(k)
                           for k in ("r.ScreenPercentage", "t.MaxFPS", "r.VSync"))
            u.log(f"GAZE_SPRINT viewport={width}x{height} tuning={route.quality_state()+values}")
        except Exception:
            u.log_error(traceback.format_exc())


handle = u.register_slate_post_tick_callback(observe)
