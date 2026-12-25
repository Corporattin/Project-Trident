# Trident verification

## Run the suite

1. Open PowerShell at the project root. Use the standard Godot 4.8 executable. If it is elsewhere, set `$env:TRIDENT_GODOT` to its full path.
2. Run `.\Verify.ps1` with an available graphics device. Keep one suite running at a time. Test saves and screenshots use fixed filenames.
3. Check for the final success line. On failure, read the case name and the matching log in the temporary directory printed at startup. The runner isolates Windows application data, restores APPDATA after each case and checks both exit status and a literal completion marker. A known shader-cache directory warning is tolerated.
4. Inspect captures in the parent folder. Keep logs, screenshots and test saves out of commits.

## Automated coverage

The suite registers 31 distinct scripts and 34 runs. Godot uses fixed time steps with vertical sync disabled for the tests only. These rates control simulated time and do not measure GPU performance.

| Area | Entries in Verify.ps1 | What to watch |
|---|---|---|
| Original exercises | test, nav_test, patrol_test, ui_test, play_test | Ship handling, camera, patrol, menus and completion |
| Blue Current | sim_test, watch_test, playthrough, failure_test | Seed sweep, successful interdiction and rescue, failure and scenario transitions |
| Kingston career | career_test, then --resume-career-test and --refit-test | Fixed kit, stop and replot, resume, reward, abort, helicopter rescue and a new process |
| Geographic patrol | coast_test, region_test, chart_test, weather_test, depart_test, split_test | Routes, coastal limits, weather, departures and inset map |
| Fleet and harbor | loadout_test, fleet_play, harbor_test, harbor_play | Refits, defense, escort loss and survival, replay without new launch cues, muted combat |
| Ocean and ships | lighting_test, wake_test, motion_test, spectrum_test, sea_state_test, wave_parity, approach_test | Lighting, motion, roll, water agreement, sustained following and optics |
| Aviation | kite_test, patrol_pair, aviation_test, kite_camera_test | Mixed and drone-only flights, capture of audio output, alert deduplication, handover, battery rotation and smooth tracking |

The Kite camera replay runs twice. At 5x, check 240 frames at 30 fps and 480 at 60 fps. The assigned ship center must stay inside the unobstructed area. The test removes the live fix while paused and checks flight-direction fallback. It also checks drag, zoom, reset, 60x framing and recall. Inspect blue-kite-watch-end-30.png and blue-kite-watch-end-60.png. In blue-pair-transfer.png the selected drone should already be airborne with its current assignment.

The runner checks first-line SceneTree and test-base declarations in the root and living folders. Add new entry points there and register each with a completion marker. The timing benchmark living/sea_bench.gd is intentionally manual. Expand discovery when introducing other folders or conventions.

## Manual release checks

- Install from a fresh clone without network access. Check F5, the local launcher, restore of an older save and single- and dual-display behavior.
- Watch a full airborne orbit in rough weather at normal speed. Retask and switch scouts, lose and reacquire a contact, then recover both. Review clipping and jitter with the HUD off.
- Compare perceived ship movement with labels hidden. Profile real frame times in the harbor and over open water separately from fixed-step replays.
- Follow [Audio](Audio.md) for speaker and headphone checks. The mixer test detects output and counts events. It cannot judge timbre, fatigue or audible loop seams. The aviation replay adjusts Machinery with mouse input, verifies bus gain, reloads preferences, checks bus teardown and tests rapid clicks, mute and reset. The automation also checks shelter and propulsion playback, chart attenuation, F8 loop shutdown and Kite motor gain at both frame rates. Listen manually to transitions, radio priority and coastal ignition.

## Spatial audio and score checks

The aviation replay checks eight loops, Music level and routing, opposing pan directions, distance attenuation, launch and recovery, muted playback, safe Kite return and title-to-patrol transition. Fleet and harbor replays require hit and interception cues and check event counts during review and mute.

A separate Godot master capture on 2026-12-24 ran for 15 seconds from home through briefing, patrol and helicopter follow. At 48 kHz stereo it returned 720,384 frames, zero dropped and 0.2364 absolute peak. This samples a single route. Compare rotor prominence on speakers and headphones and audition heavy simultaneous combat separately.

## Fleet combat presentation

The fleet input replay seeks to a recorded interception, checks for an active burst and trails, returns to tick zero, then seeks back and compares instance counts without retriggering combat audio. The adverse run disables both escorts and checks foundering, silence of the victory cue and the pre-hit rewind. Harbor Shield follows Mercy after a loss. Inspect combat-burst, combat-fire and mercy-fire captures for placement and water contact. The audio mixer test selects Late Light and verifies Music routing. Instance counts cannot establish visual quality.

## Damage model coverage

The headless test compares both payload profiles at equal bearing, changes the crew priority, checks repair caps and irreparable parts, tests radar and drive degradation, fire spread and flood-induced loss. Loadout and harbor sweeps count actual hits independently of residual strength. Fleet input selects crew work by mouse and keyboard, compares snapshots, checks hull marks after the final seek and clears them on rewind. Inspect dc-status and dc-loss. The ship loss screen freezes all other vessels, including vessels still foundering. No hardware performance or historical accuracy is implied by a pass.

## Kingston career acceptance

The first run uses an isolated career. Stop and replot, checkpoint underway, recreate the scene and sail home for 40 CP. Reject duplicate settlement. Start a patrol, return early, save inbound and resume for zero gain. Launch the MH-65 on the next watch, assist a distress vessel and return with automatic recall for another 35 CP. Check that standalone defaults and the patrol slot are untouched. A separate fault fixture checks failed departure and settlement writes, retry, fallback and refusal when both copies are unreadable.

The second Godot process uses the same test data directory. It must find three settled watches, 75 CP and Thetis. Try incompatible and overpowered fits, cancel a draft, simulate an unavailable save directory, then buy Kite, optics and tankage together. The third process must load that 75 CP purchase with zero balance, launch watch four, save and reload a flying Kite, automatically recover it and reinstall the helicopter free. Inspect blue-career-desk, watch, award, recall and rescue captures. The standalone patrol covers all rulings. The career replay does not yet prove a perfect 100-point cutter patrol across all seeds, simultaneous game instances, or a physical power failure during file replacement.

Inspect blue-yard, yard-ddg, yard-over, yard-fit, yard-saved and refit-return captures. The simulation checks compare fuel depletion, visual identification, rescue reach and inspection time. The migration fixture constructs a schema-1 underway watch. The temporary destroyer layout tests module compatibility only. Fleet weapons continue to use the existing exercise tests.
