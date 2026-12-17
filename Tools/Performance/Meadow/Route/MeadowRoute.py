"""B05 single-player PIE. Only a direct UnrealLease optimization child may run this."""
import json
import math
import os
from pathlib import Path
import re
import time


RECIPE = (1166, 3, 512, 84)
REQUIRED = {"-unattended", "-renderoffscreen", "-waymarktest", "-meadowroute"}
PREFIX = "GENESIS_B05 "


class RouteError(ValueError):
    """Only static check labels may appear in the local diagnostic log."""


def require(ok, reason):
    if not ok:
        raise RouteError(reason)


def authorized(command, env, root, receipt, pid, parent, now):
    args = set(command.lower().split())
    signal = Path(env.get("UNWRITTEN_REVIEW_YIELD", ""))
    return (REQUIRED <= args and "-game" not in args and
            not re.search(r"(?i)(?:-\w*shots?\b|screenshot|csvprofile|highresshot|"
                          r"-(?:pairaudit|frameaudit|fivefaces|wayfinderreview|companiontest)\b)", command) and
            Path(env.get("UNWRITTEN_REVIEW_ROOT", "")) == root and
            signal.parent == root / "Evidence" and
            bool(re.fullmatch(r"window-optimization-\d+\.yield", signal.name)) and
            receipt.get("owner") == "optimization" and receipt.get("outcome") == "running" and
            receipt.get("child") == pid and receipt.get("pid") == parent and
            receipt.get("started", math.inf) <= now < receipt.get("expires", 0))


def check_leg(row, index, previous):
    sign = 1 if index % 2 == 0 else -1
    require(all(type(v) in (float, int) and math.isfinite(v) for v in row.values()), "nonfinite")
    heading = 180 * (index % 2)
    require(row["leg"] == index + 1 and abs((row["yaw"]-heading+180) % 360-180) <= 2, "turn")
    require(0 <= row["t"] - 6 * (index + 1) <= .35, "time")
    require(3300 <= sign * (row["x"] - previous) <= 4900 and
            abs(row["x"] - (4560 if sign == 1 else 0)) < 1250, "displacement")
    require(700 <= row["peak"] <= 800 and 0 < row["sprint"] <= row["samples"], "sprint")
    require(0 < row["ground"] <= row["samples"] and row["max_y"] <= 100 and
            abs(row["y"]) <= row["max_y"] and 0 <= row["max_error"] <= 30 and
            abs(row["feet"] - row["floor"]) <= row["max_error"], "footing")


class Route:
    def __init__(self, start, x, y):
        require(math.isfinite(start) and math.hypot(x, y) <= 5, "origin")
        self.start = self.last = self.ground_time = start
        self.x = x
        self.legs = 0
        self.reset()

    def reset(self):
        self.peak = self.lateral = self.error = 0.
        self.samples = self.ground = self.sprint = 0

    def update(self, now, x, y, feet, floor, vx, yaw, grounded, sprinting):
        require(all(map(math.isfinite, (now, x, y, feet, floor, vx, yaw))), "invalid-sample")
        require(self.legs < 10 and now >= self.last, "clock")
        if now == self.last:
            return None
        self.last = now
        t = now - self.start
        self.samples += 1
        self.lateral = max(self.lateral, abs(y))
        if grounded:
            self.ground_time = now
            self.ground += 1
            self.error = max(self.error, abs(feet - floor))
        require(self.error <= 30 and self.lateral <= 100 and now-self.ground_time <= .5, "unsafe")
        heading = 180 * (self.legs % 2)
        require(abs((yaw-heading+180) % 360-180) <= 2, "heading")
        if sprinting:
            self.sprint += 1
            self.peak = max(self.peak, vx if not heading else -vx)
        if t < (self.legs + 1)*6:
            return None
        require(grounded, "turn-airborne")
        row = dict(leg=self.legs+1, t=t, x=x, y=y, feet=feet, floor=floor, peak=self.peak,
                   yaw=yaw, samples=self.samples, sprint=self.sprint, ground=self.ground,
                   max_error=self.error, max_y=self.lateral)
        check_leg(row, self.legs, self.x)
        self.x = x
        self.legs += 1
        self.reset()
        return row


def run():
    import unreal as u
    from GenesisPlayer import ROOT, player_launched

    def owns_process():
        signal = Path(os.environ.get("UNWRITTEN_REVIEW_YIELD", ""))
        if signal.parent != ROOT / "Evidence" or not re.fullmatch(r"window-optimization-\d+\.yield", signal.name):
            return False
        with signal.with_suffix(".json").open(encoding="utf-8") as source:
            receipt = json.loads(source.read(4096))
        return authorized(u.SystemLibrary.get_command_line(), os.environ, ROOT, receipt,
                          os.getpid(), os.getppid(), time.time())

    require(owns_process(), "dedicated optimization child required")
    level = u.get_editor_subsystem(u.LevelEditorSubsystem)
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    gs = u.GameplayStatics
    require(not level.is_in_play_in_editor() and not editor.get_game_world(), "existing-session")
    require(gs.get_current_level_name(editor.get_editor_world(), True) == "L_Windward", "editor-map")
    deadline = time.monotonic()+120
    ending = held = yielded = False
    route = pawn = pc = island = world = None

    def send(command):
        u.SystemLibrary.execute_console_command(world, command, pc)

    def stop(result):
        nonlocal ending, deadline, held
        ending = True
        deadline = time.monotonic()+10
        if held:
            held = False
            for key in ("W", "LeftShift"):
                try:
                    send("Input.-key "+key)
                except Exception:
                    result = "FAIL release"
        u.log(PREFIX+result)
        if level.is_in_play_in_editor():
            level.editor_request_end_play()

    def turn(yaw):
        rotation = pawn.get_control_rotation()
        pc.set_control_rotation(u.Rotator(roll=rotation.roll, pitch=rotation.pitch, yaw=yaw))

    def tick(dt):
        nonlocal route, pawn, pc, island, world, held, yielded
        try:
            arrived = player_launched()
            if arrived and not yielded:
                yielded = True
                u.log("GENESIS_REVIEW YIELD player")
            if ending:
                if not level.is_in_play_in_editor() or time.monotonic() > deadline:
                    u.unregister_slate_post_tick_callback(token)
                    if owns_process():
                        u.SystemLibrary.quit_editor()
                return
            if yielded:
                return stop("DEFER player")
            require(time.monotonic() < deadline, "timeout")
            game = editor.get_game_world()
            if not game and route is None:
                return
            require(game and (world is None or game == world), "world-changed")
            now = gs.get_time_seconds(game)
            walker = gs.get_player_character(game, 0)
            if route is None:
                if now < 1 or not walker or not walker.get_controller():
                    return
                world, pawn, pc = game, walker, walker.get_controller()
                require(len(u.EditorLevelLibrary.get_pie_worlds(False)) == 1 and
                        not gs.get_player_controller(game, 1), "multiple-players")
                require(gs.get_current_level_name(game, True) == "L_Windward", "map")
                islands = gs.get_all_actors_of_class(game, u.Island)
                require(len(islands) == 1, "island-count")
                island = islands[0]
            require(walker == pawn and pawn.get_controller() == pc, "possession")
            state = pc.local_walk_state()
            require(state.local and state.solo and state.ready and not state.showcase, "not-ready")
            recipe = island.get_editor_property("recipe")
            identity = tuple(recipe.get_editor_property(k) for k in ("seed", "version", "radius", "relief"))
            require(identity == RECIPE and pc.get_editor_property("sprint_speed") == 760, "recipe-or-speed")
            pos = pawn.get_actor_location()
            local = pos - island.get_actor_location()
            grounded = pawn.character_movement.is_moving_on_ground()
            if route is None:
                require(grounded, "spawn")
                route = Route(now, local.x, local.y)
                speed = pc.get_editor_property("sprint_speed")
                u.log(PREFIX+"START "+json.dumps(dict(recipe=identity, speed=speed, x=local.x, y=local.y, time=now)))
                turn(0)
                held = True
                send("Input.+key LeftShift")
                send("Input.+key W")
                return
            sample = island.sample_environment(pos)
            require(sample.valid, "terrain")
            feet = pos.z - pawn.capsule_component.get_scaled_capsule_half_height()
            row = route.update(now, local.x, local.y, feet, sample.floor_z, pawn.get_velocity().x,
                               pawn.get_control_rotation().yaw, grounded, state.sprinting)
            if row:
                u.log(PREFIX+"LEG "+json.dumps(row))
                if route.legs == 10:
                    return stop("PASS")
                turn(180 * (route.legs % 2))
        except Exception as exc:
            if not ending:
                stop("FAIL "+(str(exc) if isinstance(exc, RouteError) else type(exc).__name__))

    if player_launched():
        u.log("GENESIS_REVIEW YIELD player")
        if owns_process():
            u.SystemLibrary.quit_editor()
        return
    level.editor_request_begin_play()
    token = u.register_slate_post_tick_callback(tick)


if __name__ == "__main__":
    run()
