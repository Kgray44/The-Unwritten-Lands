# Wayfinder · I01 return

Base 39db314e12019185cb7d0e22db15450b918ea1b3, codex/wayfinder-i01, owned UI source and this record. In progress. Preserve stock mode. AWayfinderMode is a test-only URL override of AHorizonMode selecting AWayfinderHUD (a Blueprint-editable AWaymarkHUD subclass). No map, pawn, controller or config replacement. Core can select that HUD alone in its existing mode. Uses Slate and SlateCore from Engine. Please declare these directly at integration. No CommonUI plugin dependency.

Proposed keys F10 and Gamepad Special Right in the opt-in HUD. Escape only in game, never bound as opener in PIE. Existing controls remain in the controller. Need Core's local Waymark availability, cooldown, latest result text, earlier action and sprint release on entering menus. A bounded metadata page and selected-slot activation on Core's existing reader would enable direct choice. Will follow Core's actual API as published. No separate file reader.

Resource ownership follows guide 23. No package request or gameplay launch while a player is active.

## Additional settings request

Owner asks for detailed Audio, Graphics and temporary Developer sections covering available tuning. Proposed local options in the opt-in HUD use engine audio device volume, GameUserSettings display with timed revert, and local camera presentation. No shared source edits. Please expose a small Core API for the five scene quality groups (existing preset, apply, restore), audio channel trim, camera distance, FOV, blur and controller settings if available. Developer will use the existing authority-checked face, rain, front and light commands and list the live Details values of editor-only tuning without modifying generator identity, assets, reflection fields or replication.
