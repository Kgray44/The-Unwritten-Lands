# O10 · B05 Windward input route

Reference 034 `33f2cfb`, Meadow proposal #11 `bfa20a9`. PASS for five offline tests, including simulated callbacks at 10, 30, 60, 120 and 165 Hz and a mocked player handoff. NOT RUN for Unreal input, render, timings and visual parity.

## Dedicated review only

After Core admits a quiet optimization window, use a fresh editor as the direct child of UnrealLease with L_Windward and single-player standalone PIE configured. Supply `-unattended -RenderOffscreen -WaymarkTest -MeadowRoute` and invoke `Tools/Performance/Meadow/Route/MeadowRoute.py` with the editor's Python startup command. Both review environment variables and a live optimization receipt matching parent and child are required. Existing PIE is refused. The script checks `player_launched()` every callback, subject to that helper's one-second polling interval. It releases keys on exit and checks ownership again before quitting. The route allows 120 wall seconds from script start and ten more for PIE shutdown. Omit the script and flags to roll back.

The route holds Left Shift and W from the island origin, facing +X and reversing yaw every six game seconds for ten legs. It verifies recipe 1166/v3/512/84 and the configured sprint speed of 760 cm/s. The portable 720 cm/s model is a separate experiment. No teleport, screenshot or timed capture. Use identical patched controls and trials with `-MeadowWork`, adding `-MeadowPace` only for the trial.

## Offline checks

```powershell
python -B -m unittest Tools.Performance.Meadow.Route.TestRoute
python -B -m Tools.Performance.Meadow.Route.RouteCheck $ClosedLog
```

One start, ten measured leg summaries, a pass and a clean exit are required. Proposed route tolerances allow 5 cm spawn offset, 2° yaw error, 350 ms turn delay, 100 cm lateral drift, 30 cm grounded foot error and 0.5 s continuously airborne between grounded turns. Each leg needs a 700–800 cm/s directional sprint peak, 33–49 m progress and an endpoint within 12.5 m of the ideal 45.6 m or 0 m. Check actual endpoints across runs before comparison. The offline check reads summaries, so intermediate callback checks depend on the producer. Inspect warnings and independently validate actor identity and work samples with MeadowAudit. Observed marker counts include startup and shutdown and cannot establish expected ticks, frame cost or route equivalence.
