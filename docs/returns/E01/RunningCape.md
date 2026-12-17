# Running cape follow-up to #48

Runtime 523c4a2655ab0494c4ab075efd7d4410b517a2fd, based on 2f41f3b. Only the cape changes. Use the regular island outfit and existing locally bound assets. No asset, save, control, networking or package changes. Integrate via Genesis Core. Revert the scoped follow-up to return to the #48 drape.

## Motion

The back clearance field used to rotate with each shoulder swing, even during a straight run. The free panel now blends toward the runner’s heading from 250 to 650 cm/s. Up to 32 degrees of relative yaw goes into the shoulder piece and the 21 sewn points. Beyond that the panel frame follows the excess turn. The shoulder fit keeps its original supports. The rear collision field reuses the skinned points, with another projection into the panel frame. The pattern fallback fits both surfaces when needed.

The 90 Hz solver interpolates seam twist and resolves travel, wind and water separately at each step. There is speed-dependent drag across the runner’s path. The free corners retain their point velocities. The solver keeps its existing inclined layer constraint and checks for nonpositive spacing before dividing. A loaded pack can conflict with layer separation. In that case the layer adjustment moves the point back in depth, so inspect the bottom edge of the pack. The display refreshes the pins between steps without changing integration history. Weather samples use the centre point in panel space, while the exposed Hem value remains in shoulder space.

## Evidence

- PASS control only, UE 5.9 Windward PIE at 24 Hz. Local/Tempo-stride.log used the #48 runtime and new capture script at 27eee02. The original script captured 312 poses with no sampled tunic, boot or free-panel crossings. Across sprint frames 34–116 the fitted lateral motion per degree of shoulder turn was −0.858 cm at mid-length, −1.412 cm across the hem and −1.403 and −1.527 cm at the corners. Peak one-frame hem shift was 37.94 cm. This explains why checking for clipping alone missed the problem.
- PASS standalone MSVC C++17 /O2 /W4 /WX with EXPLORER_TEST_MAIN for ExplorerRunningCapeTest, ExplorerDrapeTest, ExplorerGustTest and ExplorerShearTest. The running fixture uses a synthetic straight sprint, moving sleeves, boots and a simple collar. With dry and soaked fabric and display inputs at 24, 60 and 120 Hz, the absolute component in sync with the shoulders was at most 0.186 of a rigid arc at the same depth. The lower bend range was 8.76–21.12 cm. Dry and wet 120 Hz pack runs at 32 degrees also passed. Each 120 Hz run checked 180 display frames between physics steps, including all pins. The separate stress test exercised 7,560 steps. These measurements use a different route and unit from the PIE control. They cannot establish an in-game percentage improvement.
- NOT RUN candidate Unreal build, PIE and packaged gameplay. Editor admission deferred during shared work and then an active player session. No independent packaging. No performance claim. Check the extra projection and yoke rotation under WandererTunic and WandererDisplay.

## Normal integration check

Build the Development Editor target and run Character/Tests/EmbodimentRain.py on Windward with the regular outfit. Use the usual unattended offscreen test window and these switches.

```text
-WaymarkTest -benchmark -fps=24 -IslandOutfit -FaceControls -CheckExplorerSeams -CheckExplorerMantle -CheckExplorerBoots -CheckExplorerSheet -CheckExplorerDye -CapeStride
```

Run EmbodimentRainCheck.py on the finished log and EmbodimentCapeStride.py with the control log first, candidate second. A fresh control should use the same script on #48. The test converts both surfaces to shoulder space and then to the runner’s frame. It checks matched movement, exposure and attachment, and requires lower synchronized travel at all four sites, a smaller peak at the free edge and changing curvature. Review the 21 first-row lengths for stretch, especially frames 38, 74 and 110. Inspect the braid in motion, check the pack edge if equipped, then repeat with -CapeProfile in place of -CapeStride for the jump, gust, turn and release. Keep the usual collision survey. This remains a sampled cloth model.
