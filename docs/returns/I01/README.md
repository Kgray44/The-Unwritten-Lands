# Wayfinder · I01 return

Base 39db314e12019185cb7d0e22db15450b918ea1b3, codex/wayfinder-i01, owned UI source and this record. In progress. Preserve stock mode. AWayfinderMode is a test-only URL override of AHorizonMode selecting AWayfinderHUD (a Blueprint-editable AWaymarkHUD subclass). No map, pawn, controller or config replacement. Core can select that HUD alone in its existing mode. Uses Slate and SlateCore from Engine. Please declare these directly at integration. No CommonUI plugin dependency.

Proposed keys F10 and Gamepad Special Right in the opt-in HUD. Escape only in game, never bound as opener in PIE. Existing controls remain in the controller. Need Core's local Waymark availability, cooldown, latest result text, earlier action and sprint release on entering menus. A bounded metadata page and selected-slot activation on Core's existing reader would enable direct choice. Will follow Core's actual API as published. No separate file reader.

Resource ownership follows guide 23. No package request or gameplay launch while a player is active.

## Additional settings request

Owner asks for detailed Audio, Graphics and temporary Developer sections covering available tuning. The opt-in HUD uses engine audio device volume, GameUserSettings display with timed revert, and a local camera modifier. No shared source edits. Please expose audio channel trim, camera distance and controller preferences if available. Developer uses the authority-checked face, rain, front and light commands. Live Details values of editor-only tuning remain read only.

Core owns Keybinds and help per ad1acba. The Settings category and current Controls reference are in WayfinderOptions.cpp, SWayfinderMenu::OptionsPage. Replace the Controls reference with Keybinds in integration, keeping F10 and Menu available for recovery. The single-letter help in the no-save hint and the RMB hint in camera settings must follow Core labels when key remapping is enabled. The clean-view toggle, inspection, focus and graphic actions remain Core-owned. The developer entry is compiled out of Shipping.

### Trial protocol

Only use an isolated editor Development target with the matching licensed character and input assets, a separate test map copy and the shared UnrealLease admission. Launch UnrealEditor with the project path followed by the URL `/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.WayfinderMode`. Add `-game -RenderOffscreen -NoSplash -NoLiveCoding -unattended -WaymarkTest -WayfinderReview` and an unused `-UserDir` whose final directory starts with `WayfinderTest-`. The review creates test saves. Never use a player profile. Each run gets its own user directory.

The default route exercises gamepad and keyboard events through Slate. Add `-WayfinderPages` for a page sweep, `-FiveFaces` for the reference route, or `-WayfinderProfile` for alternating frame samples without capture. Check WAYFINDER results and actual screenshot files independently of the process exit code. A missing result or FAIL needs investigation. The test uses a separate game process in editor binaries. PIE, packaged and physical controller checks remain separate.

For manual testing omit all review switches. F10 opens the solo menu, Esc backs out, D-pad and left stick navigate, A selects, B backs out, right click backs out. In PIE keep Escape for the editor. Remove the mode override to roll back to the original HUD. No migration or authoring writes are needed.
