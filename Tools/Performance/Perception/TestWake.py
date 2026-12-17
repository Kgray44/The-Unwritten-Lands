"""python -B -m unittest Tools.Performance.Perception.TestWake"""
from dataclasses import replace
from itertools import permutations
from math import exp, hypot
import unittest

from Tools.Performance.Motion.RunupClock import step
from .Wake import HOST, SKY, MAX_BATCH, Event, Session, Snapshot, Weather, interest, wake


A = Session(7, 0, 1)
B = Session(7, 1, 1)


def schedule(script, session=A):
    return tuple(Event(session, i, *item) for i, item in enumerate(script, 1))


def asleep(events, time, session=A):
    due = [e for e in events if e.time <= time]
    return wake(Snapshot(session), session, len(due), time, reversed(due))


class WakeTests(unittest.TestCase):
    def test_continuous_and_dormant(self):
        # Reference consumes each command immediately on the authority clock.
        # The dormant receiver has no interim samples, even during a reversal.
        for script in (HOST, SKY):
            events = schedule(script)
            live = Weather()
            cursor = 0
            checkpoints = {0., 2.125, 4.8, 5.8, 6.8, 7.8, 12.5, 12.8, 13.4, 17.4, 24., 1800.}
            for t in sorted(checkpoints.union(i/10 for i in range(18001))):
                while cursor < len(events) and events[cursor].time <= t:
                    e = events[cursor]
                    live = live.command(e.time, e.kind, e.target)
                    cursor += 1
                sampled = live.at(t)
                if t in checkpoints:
                    result = asleep(events, t)
                    self.assertEqual((result.through, result.weather), (cursor, live))
                    self.assertEqual(result.weather.at(t), sampled)

    def test_tempest_reversals_and_independent_cloud_integral(self):
        events = schedule(HOST)
        calm = asleep(events, 7.8).weather
        self.assertEqual(calm.at(7.8).wind, 0.)
        self.assertGreater(calm.at(8.8).swell, calm.at(7.8).swell)
        self.assertAlmostEqual(calm.at(7.8).travel, 12.28)
        final = calm.at(12.)
        self.assertAlmostEqual(final.wind*hypot(6, 2), 17.709, delta=.001)
        self.assertAlmostEqual(final.swell, 1.815, delta=.001)
        self.assertAlmostEqual(final.travel, 21.24)
        # Integrate each smooth ramp by Simpson's rule on its cubic segment.
        total = 0.
        for a, b in zip((0, 4.4, 4.8, 6.8, 7.8, 9.8), (4.4, 4.8, 6.8, 7.8, 9.8, 12)):
            w = asleep(events, a).weather
            total += (b-a)*(w.at(a).wind+4*w.at((a+b)/2).wind+w.at(b).wind)/6
        self.assertAlmostEqual(total, final.travel, places=10)
        self.assertNotEqual(final.wind*12., final.travel)

    def test_sky_history_and_closed_drying_tail(self):
        events = schedule(SKY)
        # Rounded archive checks at nominal script deadlines. The actual
        # handler can fire later, so this is a tolerance check, not bit parity.
        for t, rain, wet in ((5.6, .52, .107), (9.5, 1., .378), (12.8, .827, .587),
                             (13.4, .754, .610), (17., 1., .732), (23., 0., .698), (24., 0., .683)):
            s = asleep(events, t).weather.at(t)
            self.assertAlmostEqual(s.rain, rain, delta=.001)
            self.assertAlmostEqual(s.wet, wet, delta=.002)
        w = asleep(events, 24.).weather
        self.assertAlmostEqual(w.at(69.).wet, w.at(24.).wet*exp(-1.), places=7)
        self.assertEqual(w.at(24.).rain, Weather().at(24.).rain)
        self.assertGreater(w.at(24.).wet, Weather().at(24.).wet)

    def test_same_time_commands_and_zero_elapsed_refresh(self):
        events = schedule(((1., "rain", 1.), (1., "rain", .52)))
        r = wake(Snapshot(A), A, 2, 1., reversed(events))
        self.assertEqual(r.weather.at(1.).wet, 0.)
        self.assertAlmostEqual(r.weather.at(4.).rain, .52)
        self.assertEqual(wake(r, A, 2, 1., events), r)

    def test_rebase_to_large_world_clock(self):
        start = 2**22
        commands = ((0., "tempest", 3), (5., "wind", 0.), (6., "rain", .52))
        moved = tuple((t+start, k, v) for t, k, v in commands)
        for t in (0., 5., 6., 7.25, 10., 1200.):
            a = asleep(schedule(commands), t).weather.at(t)
            b = asleep(schedule(moved), start+t).weather.at(start+t)
            self.assertAlmostEqual(b.travel - a.travel, start)
            self.assertEqual(replace(b, travel=a.travel), a)

    def test_retry_reorder_and_duplicate(self):
        events = schedule(SKY)
        expected = asleep(events, 24.)
        base = asleep(events, 12.3)
        for order in permutations(events[3:]):
            replay = wake(base, A, 6, 24., (*order, order[0], events[0]))
            self.assertEqual(replay, expected)
            self.assertEqual(wake(replay, A, 6, 24., events), expected)

    def test_missing_and_conflicting_events_require_repair(self):
        events = schedule(HOST)
        base = Snapshot(A)
        for arrivals in (events[:-1], events[1:], events[::2],
                         events+(replace(events[1], target=1.),), (events[0],)*40):
            with self.assertRaises(ValueError):
                wake(base, A, 3, 12., arrivals)
            self.assertEqual(base, Snapshot(A))
        with self.assertRaises(ValueError):
            wake(base, A, MAX_BATCH+1, 12., ())
        self.assertEqual(wake(base, A, 3, 12., events).through, 3)

    def test_watermark_and_clock_cannot_regress(self):
        events = schedule(HOST)
        after = asleep(events, 8.)
        for through, t in ((2, 9.), (3, 7.), (3, float("nan")), (3, float("inf")), (True, 9.)):
            with self.assertRaises(ValueError):
                wake(after, A, through, t, ())
        for bad in (replace(events[2], time=2.), replace(events[2], time=18.),
                    replace(events[2], target=float("nan")), replace(events[2], serial=4),
                    replace(events[2], kind="camera")):
            with self.assertRaises(ValueError):
                wake(Snapshot(A), A, 3, 12., (*events[:2], bad))

    def test_stale_session_and_travel(self):
        old = schedule(HOST)
        for new in (Session(8, 0, 1), Session(7, 0, 2), B):
            with self.assertRaises(ValueError):
                wake(Snapshot(A), new, 0, 1., ())
            with self.assertRaises(ValueError):
                wake(Snapshot(new), new, 3, 12., old)

    def test_late_join_snapshot_and_disconnect(self):
        baseline = asleep(schedule(SKY), 24.)
        # Authority supplies the current transition and high-water sequence
        # when a peer joins. The peer receives only subsequent commands.
        joined = replace(asleep(schedule(SKY), 12.8), session=B)
        peer = wake(joined, B, 6, 24., schedule(SKY, B)[4:])
        self.assertEqual(peer.weather, baseline.weather)
        shared, away = (0, 0), (-2, 5)
        self.assertEqual(interest(7, [(A, [shared]), (B, [shared, away])]), {shared: 3, away: 2})
        self.assertEqual(interest(7, [(A, [shared])], causal=[away]), {shared: 1, away: 0})
        self.assertEqual(interest(7, (), causal=[away]), {away: 0})

    def test_invalid_or_stale_authority_interest(self):
        for records in ([(Session(8, 0, 1), [])], [(A, []), (Session(7, 0, 2), [])],
                        [(A, [(1.1, 0)])], [(B, [(0, 0)]*257)]):
            with self.assertRaises(ValueError):
                interest(7, records)
        with self.assertRaises(ValueError):
            Session(7, 32, 1)

    def test_one_elapsed_runup_step_can_lose_the_intermediate_crest(self):
        # Existing O05 fixture for Island.cpp's cosmetic high-water line.
        line = step(step(21., 84., 1.), 21., 1.)
        self.assertAlmostEqual(line, 83.2, places=4)
        self.assertEqual(step(21., 21., 2.), 21.)
        self.assertGreater(line-step(21., 21., 2.), 62.)
