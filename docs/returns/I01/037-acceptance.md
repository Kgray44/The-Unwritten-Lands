# Wayfinder · 037 packaged acceptance

**NOT RUN for interactive packaged UI and cold restart.** This is a checklist for Genesis Core when an attended session is authorized. It does not start Unreal. The normal launcher follows the newest release and had already advanced beyond 037 at review time.

| What was checked | Result |
| --- | --- |
| Retained 037 Win64 Development runtime and receipt | PASS. Both SHA-256 values match the 037 manifest. The verification and publication receipts match the slot receipt. |
| Core's packaged movement smoke | PASS for movement. `037-Smoke.log` names UnwrittenLands.exe and HorizonMode. It requested W with the initial book skipped. |
| Scripted UI in the integration editor | PASS. All 12 original 037 runs passed the strengthened audit. The four interaction runs are Actions, Bindings, Optics and Options. |
| Two complete packaged launches with the same isolated profile | NOT RUN. File continuity and in-game read-back require separate results. |
| Physical controller, monitor mode changes, listening, input latency, co-op UI and multiple devices | NOT RUN by Wayfinder. Keep these results separate from simulated input and offscreen rendering. |

## Before opening the game

Target **037** at `a7b1574c59c4d93482b8d65da55e9fae3a886f62`, UE 5.9.0-61469031, Windward, standalone HorizonMode. The [review driver](../../../Source/UnwrittenLands/UI/WayfinderReview.cpp) and its [startup call](../../../Source/UnwrittenLands/UI/WayfinderHUD.cpp) are inside `WITH_EDITOR`. The packaged build cannot run that driver. Adding `-WayfinderReview` alone does not provide scripted input.

- [ ] Core confirms an attended window, the shared runtime slot, the 30 GiB reserve on each drive and continued availability of the verified slot. Defer if a player, editor or competing job is active. Do not change the launcher, republish, copy a package or bypass a lock. If 037 has rotated out, leave this result NOT RUN.
- [ ] Use the read-only identity check below. `$root` is Core's managed package root. Run from this branch with Python 3.11 or newer. The command checks the recorded receipt and the inner game executable. Core retains responsibility for the complete package manifest.

```powershell
$tests = 'Source/UnwrittenLands/UI/Tests'
$slot = Join-Path $root 'Slots/37'
python -B "$tests/WayfinderRestart.py" $slot
```

- [ ] Core supplies a **new empty** test root named `WayfinderTest-037-<unique>` under Tests, using `-WaymarkTest`, `-SaveToUserDir`, an absolute `-UserDir` for that root and separate absolute logs. Keep the player directory and real saves untouched. Use the same scratch root on both launches. Use the ordinary front door without unattended, offscreen, benchmark, Showcase or review switches. Do not proceed if isolated attended launch is unavailable.
- [ ] Record the two lease receipts, build, viewport and input devices locally. Keep private captures and logs out of Git. At each checkpoint record PASS, FAIL or NOT RUN and the evidence name. A yield or missing evidence cannot qualify the run.

## First launch

| Check | Action and expected result |
| --- | --- |
| ☐ Arrival and focus | Wait for **Enter Windward**. The island moves behind the book. Navigate with Tab, Shift+Tab and arrows. Confirm the highlight is visible and the cursor responds. Movement and look must not move the walker while the book owns input. |
| ☐ Release and recovery | Enter the world, sprint with Shift+W, open F10 while holding both and release them over the menu. Solo walking pauses. Close from the home page with Esc. The cursor hides, sprint and movement stay released, and fresh movement and mouse look work immediately. Repeat with Esc to open and F10 to back out. |
| ☐ Cancel and rebind | **Settings → Keybinds → View → Field guide**. Press Esc during capture, then repeat with F10. H must remain assigned. Bind Q and check that the label changes. In play, H no longer opens the guide. Q opens and closes it. F10 still recovers the book. |
| ☐ Conflict | Under **Keybinds → Travel → Forward**, press A. Confirm the conflict names Left. Cancel and verify Forward W and Left A. Repeat and choose **Swap keys**. Verify Forward A and Left W in the rows, in the guide and by walking. Leave the swap and Q in place. |
| ☐ Apply and cancel | **Camera → Daylight exposure** to −0.4 EV, then Apply. **Look sensitivity → Mouse** to 105%, then Apply. Change Field of view and Cancel. Reopen Camera and verify the original FOV and −0.4 EV. Visit Audio, Graphics, Display, Interface and temporary Developer without applying other changes. |
| ☐ Keyboard photo and note | **Through the Lens → Field of view** to 80°. Take photograph with Enter. Wait for saved confirmation, choose **Add to field notes → Edit text**, keep the filename and camera details, append a short test word, press Enter and **Save entry**. Open the new entry and verify the same text. |
| ☐ Mouse photo and album | Return home. Under **Through the Lens → Frame the scene**, pan to a different view and click once. After confirmation, open **The Explorer’s Journal → Photographs**. Open both prints, check for two different clean scenes without menus, HUD or grid, and match the first filename with **Field notes**. Return to play and verify camera, cursor and movement. |
| ☐ First exit | **Exit → Exit game**. Let the process finish. Retain the first log. Do not restore defaults or edit files between launches. |

With `$profile` set to the absolute isolated root and `$first` set to its first log, record the digest before the next launch. Stop on any error.

```powershell
$stamp = python -B "$tests/WayfinderRestart.py" $slot --profile $profile --first $first
if ($LASTEXITCODE -ne 0) { throw 'First launch evidence is incomplete.' }
```

## Second launch

- [ ] After a distinct start time, Core opens the same build and isolated profile in a fresh process with a new log. Before applying anything, verify Q, Forward A and Left W in the book and by playing. Check the canceled FOV, −0.4 EV and 105% mouse sensitivity.
- [ ] Open the two prints and the original note in the journal. Verify the first filename, test word and camera details. Take no more photographs. Repeat the F10 sprint release check, then exit normally without changing preferences.
- [ ] Set `$second` to the second log. Run the comparison and retain its result alongside the attended observations.

```powershell
python -B "$tests/WayfinderRestart.py" $slot --profile $profile --first $first --second $second --stamp $stamp
```

The check requires two different engine session IDs, non-overlapping times, the same profile, normal exits and matching first-log and saved-file hashes. It checks the key overrides, v5 preferences, note, two PNGs and first camera metadata. Only direct observation establishes effective controls, visually clean photos and actual UI read-back. Reopening a page or re-reading preferences in one process does not count as a restart.

## Replay the existing evidence without launching Unreal

The synthetic regressions use temporary fixtures. The remaining commands read the original isolated 037 profiles and logs. The two earlier Creek and Meter runs remain historical. Compass and Shutter contain the final corrections.

```powershell
python -B "$tests/test_wayfinder.py" -v
if ($LASTEXITCODE -ne 0) { throw 'Regression failure.' }
foreach ($name in 'Actions','Bindings','Optics','Options','Deep','Faces','Creek','Compass','Meter','Shutter','Profile','Cost') {
    $route = switch ($name) { 'Compass' { 'creek' } 'Shutter' { 'meter' } default { $name.ToLowerInvariant() } }
    $log = Join-Path $root "Evidence/037-$name.log"
    $isolated = Join-Path $root "Tests/WayfinderTest-037-$name"
    python -B "$tests/WayfinderAudit.py" $route $log $isolated --mode HorizonMode
    if ($LASTEXITCODE -ne 0) { throw "Review failed for $name" }
}
```

If a run fails, keep its original files and report the first failed step to Core. Do not retry against a player profile. The audit tools and this record can be reverted independently of the UE implementation and published packages.
