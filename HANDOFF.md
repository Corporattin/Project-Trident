# Coastal Watch | alpha handoff

See [Unreal campaign release evidence and remaining U5 gates](Unreal/Readiness.md). The live watches, bounded Orra workshop and synthetic Pacific line are playable development slices. Full U4 acceptance remains open.

## U4.4 live watch development

[Survey.cmd](Unreal/Survey.cmd) opens the two-role watch menu. See [LiveWatch](Unreal/LiveWatch.md) and [test evidence](Unreal/WatchEvidence.md). Opening a legacy copy never converts scripted outcomes into visual reports. The earlier bridge and survey remain under training. U4.4 acceptance is still open.

## U4.3 | Saved command and U4.2b coastal views

Press X then J from the Unreal bridge to start or resume [saved command](Unreal/Ledger.md). Tab before J chooses the other role. X then M and Enter opens the free [3D survey](Unreal/Pacific.md). The saved clock controls inspection time in saved mode. Keep LedgerCheck.ps1, PacificCheck.ps1 with and without -Local, CampaignCheck.ps1 and the U3 controls. Next U4.4 must replace scripted reports and fixed fuel budgets with local mission handoff while keeping the same recovery guarantees.

## U4.2 | Pacific offshore survey

Start [Survey.cmd](Unreal/Survey.cmd), X then M. [Controls, evidence and verification](Unreal/Pacific.md). The survey is isolated from the live Caribbean bridge. Orra is a fictional strategic map using historical offshore forcing. Survey traffic has a timetable, no campaign save. Keep PacificCheck.ps1, CampaignCheck.ps1 and the U3 controls. The film option is separate.

## U4.0 and U4.1 | Command rehearsal

[Controls, implementation and tests](Unreal/Command.md). Press X on the regional bridge. Both roles rehearse LW-01 and LW-02 with temporary receipts and scripted evidence. K checks Kingston. I reads a local atlas draft. No live Pacific launch or durable campaign saves. See the [roadmap](Unreal/U4.md). Retain the U3 regression and fleet controls.

## Pre-U4 | Fleet rendering and bridge accessibility

[Display controls and paired measurements](Unreal/Rendering.md). Start with F6 on the regional watch. F7 enables high contrast and F8 steadies camera heading. Use FleetPerformance.ps1 for a direct renderer comparison. Median render thread p95 dropped from 5.129 to 2.961 ms on the controlled 100-hull fixture. Use the current paired benchmark before changing budgets. Continue checking player accessibility and navigation for every feature as tracked in TASKS.md.

## U3.6 | Regional acceptance

[Release results and reproduction](Unreal/Acceptance.md). VerifyU3.ps1 passed including the isolated missing-file launch, cross-process traces and voyage regressions. The scale runs and 360-frame exercise passed separately. KCP9-36 binds saves to the local pack and verifies queue state. Drone IDs are now stable. Leave recordings under Saved. Before increasing the default local hull budget, profile the 100-actor stress case, which achieved only 6.7 wall ticks/s. U4 is next in the roadmap.

## U3.5b | Watch management and uncrewed manifest

[Watch controls and limitations](Unreal/Watch.md). The contacts and watch log share one dock with three widths on either side. Report histories contain estimates, never passive ranging. Visual recognition accumulates over several scans. F3 edits the regional planning manifest and optional stowage kits for 24 designs. Model studies remain non-deployable.

Unreal WatchCheck passed clear, fog and offshore squall comparisons, history and sorting, storage rejection and checkpoint restart through arrival at 108786 s. WatchCheck -Film produced 600 frames in 40 seconds of playback. Recordings stay local. Traffic, regional, trip, ocean, weather replay and Cesium survey regressions passed. The scripted tests do not exercise OS pointer capture. For U3.6 migrate catalog indices to persistent IDs before changing row order.

## U3.5 | Standing watch

[Controls, limits and tests](Unreal/Watch.md). Unreal 5.7 WatchCheck compared the same offshore feeder in clear conditions and 32.9 mm/h rain. Visual reports dropped from one to zero while one bearing remained. Kingston clear and fog yielded six and zero sightings respectively. One passive report survived each. Traffic, regional, ocean, weather, voyage and Cesium checks passed during development. Use F10 to access the previous developer traffic controls. Next up is U3.6 checkpoint and replay hardening.

## U3.4b | Merchant realism

[Controls, sources and tests](Unreal/Fleet.md). The new 2,059-sailing population has eleven original hulls. The opening head-on encounter uses feeder 400001. The dry bulk queue reference is 100070. KCP7-34b saves preserve active diversions. See FleetClip.ps1 for the 40-second Unreal reel. Observer reports remain U3.5.

## U3.4 | Civilian traffic

[Controls, assumptions and results](Unreal/Traffic.md). Use P to clear weather arrows, I to cycle chart ships, U to center and N to toggle the traffic overlay. The regional fixture contains 1,913 voyages including warm-up. The Unreal restart and unload checks follow LPG voyage 100068. U3.5 should separate this development chart from actual observer reports.

## U3.3 | Navigation and fuel

[Controls, model and results](Unreal/Navigation.md). The Unreal game now starts paused in regional hold-track mode. Space departs, T toggles hold heading and Y previews the route. The hour-16 restart reached Colon in 108,887 seconds with 108.14 t consumed. The weather scenario and propulsion coefficients remain fictional.

## U3.2 | Regional weather

[Controls and verification](Unreal/Regional.md). Press M then Space for the regional voyage. L cycles chart layers. Unreal reached Colon in 111,196 simulated seconds across a restart. Wind and waves affect the ship.

## U3.0 and U3.1 | Offline replay

[Controls and checks](Unreal/Replay.md). B opens the station replay. G selects the six-minute squall and K selects peak wind. Use P to toggle the probe. The world subsystem owns the simulation clock and provider. KCP4 persists weather and the fractional clock. Unreal matched 958 atlas samples including midpoints. At 1x, 60x and 7200x the 24-hour squall run reached 1,492,929,238 accumulator units. Two Unreal processes verified a paused half-second checkpoint. The U2 Auto regression still arrives after 111,480 seconds.

Keep historical station observations distinct from synthetic weather. Use third-party naval mods only for inspiration. Create original ship assets for Trident.

## Pre-U3 | Spectral ocean

[Implementation, verification and controls](Unreal/Ocean.md). The ship view uses three CPU inverse FFT grids with 1,809 traveling modes. The chart skips surface generation. The Unreal trial checks FFT output against direct sums and verifies energy. Calm and storm samples measured 0.370 m and 6.331 m at an 18-knot order. Use Unreal/Setup.ps1, Check.ps1, TripCheck.ps1 and Capture.ps1. The latter records 720 HUD-free Spectrum frames at 24 simulated fps. The solver assumes deep water. Shallow-water propagation and calibrated hull response remain open.

## Pre-U3 | Unreal ocean and speed

[Ocean controls, model limits and capture instructions](Unreal/Ocean.md). Speed on the HUD is achieved / ordered. At 18 kn ordered the automatic weather voyage takes 111480 simulated seconds. The test compares 1x and 60x clocks, exercises KCP1 and KCP2 migration and restarts from KCP3. One-hour sample heights were 0.370 m and 6.579 m. Use Setup.ps1 then Check.ps1 and TripCheck.ps1 under Unreal. Capture.ps1 requests 600 frames across five views. All new verification runs in Unreal. The new ship source is Unreal/merchant.py, with generation instructions in Unreal/README.md. The chart retains the original relief resolution. U3 remains separate.

## U2b | Unreal voyage

[Controls and assumptions](Unreal/Ocean.md). Play.cmd launches Unreal. V switches to ship view, Space runs, H cycles conditions, WASD or right drag orbit, Q/E or wheel zoom. U2b verification uses Unreal only. Setup.ps1 builds TridentEditor, Check.ps1 checks three Cesium views, TripCheck.ps1 runs a fresh voyage and a separate resume process, and test_ocean.py reads their rendered frames. One-hour calm and storm estimates measured 0.387 and 6.521 m. The 480-frame capture uses four separate shots at 24 simulated fps. The coast is low resolution and shaft power is advisory.

## U2 · Unreal ocean

[Ocean controls, tests and limits](Unreal/Ocean.md). Play.cmd starts Unreal. Use V, Space, H and 1x. The two-process voyage, three survey views and 34 Godot regression checks passed. One-hour calm and storm samples measured 0.380 and 6.397 m significant height. The clip and image checks passed. Open work includes geographic wave directions, shore blending and a persistent wake through turns.

## U1 · Kingston to Panama

[Play.cmd](Play.cmd) launches Unreal. The legacy Godot launcher is [Play-Godot.cmd](Play-Godot.cmd). See [voyage controls](Unreal/README.md). Space starts MV Meridian, Tab cycles acceleration, V follows the hull and F5/F9 use a separate U1 checkpoint. U2 next adds a close-range ocean and hull response.

The fixed 545.57 NM WGS84 route ends offshore. The baker sampled 5,054 points and rejected a land crossing. The Unreal trial compares 1x and 60x, pauses at 16 hours, rejects a malformed save and unavailable write target, restarts in a new process and arrives at 109,115 simulated seconds. It injects key actions directly into the input handler. Physical keyboard mapping, manual course editing, surveyed clearance and crash-safe save backup remain unverified or outside scope. The three survey captures and 34 legacy Godot checks remain separate.

## Unreal and Cesium migration · 29 December 2026

The project owner selected Unreal and Cesium. [Start the survey](Unreal/README.md) and follow the [migration roadmap](Unreal/ROADMAP.md). Begin the next pass with U1, one vessel on a persistent open-water voyage. Keep Godot scenarios and saves intact.

The native editor target uses UE 5.7.4 and a project-local Cesium 2.33.0 build. Setup initializes a missing plugin metadata default only for the matching source file. The original unlit scene loaded meshes but returned black terrain. A directional light and map-interior pixel checks now guard against that false pass. The regional viewer has 15 tiles, no ion dependency and no harbor navigation. Test the three presets with Unreal/Check.ps1, inspect Saved/Study0–2.png and run python Unreal/test_tiles.py. The original Godot regression suite passed 34 checks in isolation. A packaged build, real keyboard input and the first ship are still outstanding.

## World study · 29 December 2026

World generation is the active research priority. [Run the atlas](world/README.md) and read the [engine comparison](docs/World.md), [sea replay](docs/MarineWeather.md) and [vessel register](docs/Merchants.md). The next playable goal is one continuous Kingston to offshore Colón voyage with a deterministic save across a resolution change. Keep C2b in the career backlog. No engine migration or gameplay save changes in this pass.

The separate atlas passed Chrome input checks covering all eight regions, locks, Suez years, weather, exported locations, coordinate validation and absent detail files. Inspected the globe, Panama, narrow viewport and four ship views. Numerical verification inflated 2,672 blocks. The existing Godot game passed 34 checks in an isolated copy. The world study is excluded from Godot import. Source rasters, temporary test files and numerical data live outside Git. The atlas is visual only. There is no validated canal transit, global game routing or live weather yet.

## Modular shipyard · C2a

F10 then R in port opens the [shipyard](docs/Career.md#kingston-shipyard). Thetis has four stations, five purchasable alternatives and seven power units. Gravely is a separate seven-station sandbox. The catalogue and limits are fictional. The cutter fit and purchases persist in career schema 2. Restoring the career reapplies modules to world.gd. The standalone save and fleet exercise presets stay independent.

All 34 verification runs passed on Godot 4.8. Three processes earned 75 CP, installed Kite, optics and tankage, then sailed, restored a drone in flight, returned and refitted the original helicopter. Reviewed the yard, overloaded draft, saved fit, destroyer mounts and drone return captures. See [verification](docs/Verification.md) for limits.

Next C2b needs independent hull ownership, finite equipment inventories and group command. Weapon mounts are preview only until integrated with combat, damage and stores. Only aviation changes the displayed 3D model today.

## Kingston career · C0 and C1

F10 from a fresh menu opens [Career](docs/Career.md). Enter starts shakedown or resumes a saved watch. Esc saves from sailing. The bridge switches session ownership, living/career.gd owns settlement and the two user snapshots, and world.gd restores the patrol state. The chart uses the existing Kingston mooring. Each new assignment replenishes the fixed cutter. C2a adds spending at the port desk.

All 33 runs passed in PowerShell 7 on Godot 4.8, including a second process accepting assignment four with 75 CP. Inspected the desk, watch, recall and award captures. An earlier Windows PowerShell run stopped on a legacy patrol_test ObjectDB exit warning. Track cleanup separately. See [coverage gaps](docs/Verification.md).

Preserve original patrol setup when leaving the desk and the separate scenario slot. Extend the two-process career replay before changing save schema. M9–M13 in [the roadmap](ROADMAP.md) supersede older numbering.

## Damage control

See [damage controls, model assumptions and references](docs/Damage.md). D opens the panel and P cycles work priority. Review retains full damage snapshots. The original three-hit rule is retired. Test the limited-stores scenario for an example of a surviving escort losing its launcher.

## Fleet combat presentation

Choose F2 or F6, then V for the 3D view. Space starts or pauses, Tab changes speed and 1 / 2 follow the escorts. M follows Mercy in Harbor Shield. J opens review after an engagement. Click the time bar or move one second with the arrow keys. F7 at home previews all three instrumentals.

Smoke and exhaust samples are retained for 32 simulation ticks. The renderer reconstructs effects using the selected frame, including hull fires on all three ships. The fleet water shader uses actual heading for contact darkening and reflection. The damage model now controls subsystem output and ship loss.

## Spatial audio and music

F7 includes Music. Enter Blue Current to hear the title fade into the patrol cue, then launch and recover aircraft. Strong bow strikes add spray and squalls add rain. Southern Watch and Harbor Shield now distinguish launches, successful intercepts and hull hits. The nearest Kite supplies one motor layer. Fleet sounds use stereo placement at event time. See [Audio](docs/Audio.md) for exact behavior.

## Mixer update

F7 opens the live mix on the home screen. Use the segmented meters or +/- buttons. Reset restores levels and leaves F8 unchanged. The aviation replay checks rapid adjustments, silence, reload in a second controller, bus cleanup and reset. Exercise levels are configured from home.

## Original sound pass

See [Audio](docs/Audio.md) for the 11 new runtime files, source prompts and listening route. F8 is shared across modes. Check the change from port to sea, then full chart, Kite follow and a new distress call. Speaker calibration remains open.

## Verification refresh

Fast-forwarded through 189297b, including the published drone camera and original sound backlog. All 31 runs passed on Godot 4.8, covering 30 scripts. The [verification matrix](docs/Verification.md) separates automated results from manual release checks. Confirmed the registration guard rejects an intentionally omitted test in a temporary copy.

Reviewed the orbit and two-scout screenshots. A queued scout previously kept the launch prompt after takeoff. The banner now switches to the actual assignment when the queue clears, unless a newer message supersedes it. The dual-scout replay checks this transition, camera handover and save recovery. Audio coverage includes F8 during paused flight and combat, silent battle replay and required effects by name. No new audio assets in this pass.

## Kite camera

The live case was a 5x watch on Port Bay. The repeatable input test uses seed 62123 and Port Skye. Select Kite + 1 spare, start, press Q and then K. Advance until the scout circles T01, then set 5x. The earlier camera followed the body yaw from tiny differences between rendered positions. It also faced along the orbit, so the ship could leave the screen.

The body now reads the last complete flight leg. The camera independently follows the bearing to the assigned visible, live hull, with a limited turn rate and a wider view near the ship. It follows flight direction during search or return and never aims at a hidden contact. It computes orientation directly to avoid losing precision when the scout is kilometres away. The pivot stays attached to Kite so camera lag cannot carry the drone off screen.

In living/kite_camera_test.gd the largest 5x yaw step at 30 fps fell from 0.727 to 0.237 degrees. The ship center stayed in the unobstructed rectangle for 240 of 240 sampled frames. The test also covers 60x, recall, paused input and K twice to reset. Sensor logic, flight paths and saves are unchanged. Manual orbit can intentionally move the ship off screen. Switching between separate Kites cuts directly to the selected aircraft.

## Aircraft, turns and equipment sounds

All 29 Verify.ps1 checks passed on Godot 4.8. Reviewed airborne, drone-only, mixed fitting and turn captures. The isolated renderer still reports its shader cache warning.

| Finding | Change | Reproduction and result |
| --- | --- | --- |
| The helicopter model and follow camera consumed raw two-second positions. At 112 knots each update travelled about 115 m. | Blend the previous and current aircraft positions with the same fraction used for the ship. Apply this to both Kites and chart markers. | In Blue Current press L, C and 1x. In the fixed 30 fps test, steady movement over 130 frames measured 1.906 to 1.936 m per frame. Pause held the model still. |
| Scout storage and helicopter presence were independent, with a helicopter always included. | Selecting a Kite package defaults to drones only. Add helo restores the mixed fit. Older saves default to carrying the helicopter. | The test launches with L, follows with C and recalls with R in both modes. A separate mixed patrol performs a helicopter rescue, while the dual-Kite patrol saves and restores without a helicopter. |
| Heading changed without a turn response beyond wave motion. | Add damped outward heel to Gravely and Thetis based on signed heading rate and measured forward travel. | The DDG port turn reached 2.74 degrees of heel at the captured frame. Stop reduced the turn component below 0.17 degrees. Pivoting at zero speed intentionally adds no heel. |

See [the sound register](docs/Audio.md) for sources, edits and credit. Press F8 to mute. The 1x flight replay loaded ten assets, measured nonzero mixer output, checked mute persistence, fired one SOS at 60x and verified that restore did not repeat it. Southern Watch played five long and five short launches in the test seed. Harbor Shield played fifteen long launches. Test scenes use a separate audio preference file.

Remaining work includes human listening across different speakers, real shipboard launch recordings, separate volume controls, drone motors and original ambience. The rotor is a generic flyby excerpt. Missile cues accompany live friendly defensive launches only. Island Passage has no new audio. Time compression can still make motion look fast and deck approach remains simplified.

## Blue Current crossing replay

All 28 Verify.ps1 checks passed on Godot 4.8. The isolated OpenGL run still warns that shader caching is unavailable. In living/approach_test.gd the player clicks Close, opens the deck camera, switches to optics and adjusts zoom. The crossing merchant stayed in frame and grew as range fell from 1.51 to 1.03 nm. The DDG settled at 0.924 nm doing 9.05 kn alongside a 9.22 kn leader. The helm now blends the leader's velocity into its final approach. The previous dead zone could freeze movement with positive indicated speed. Check an existing save on a follow order for changed timing.

Inspected deck, optics, low horizon and five civilian profiles. Read [Ocean](docs/Ocean.md) for clipping limits, spring motion and steering changes. [SeaArt](docs/SeaArt.md) records benchmark conditions and next steps. Keep the live CPU wind band and RGBA foam bake together. No save schema or install changes. A local override can select the secondary display. Remaining risks include accelerated turns, visibility in rough weather, and blind recognition of motion with the HUD off.

## Spectral sea and vessel wakes (previous build)

All 25 Verify.ps1 checks passed. The new living/spectrum_test.gd stages a close merchant, turns and stops it, then uses player inputs to sail, freeze and stop. Inspected dispersing wash, bow spray, turning, menu and six-slot renders. The manual benchmark and limitations are in [SeaArt](docs/SeaArt.md). Keep living/spectrum.png with tools/bake_sea.py. No install step for players. The isolated renderer reported its usual shader cache warning. Thin horizon lines persist. No real-time compute, fluid coupling or saved wake history. See [Ocean](docs/Ocean.md).

## Ocean motion

[Ocean notes](docs/Ocean.md) cover visual interpolation, shader and CPU wave agreement, contact wakes and limitations. Press V, zoom out and select a visible merchant. O shows its speed and range trend in optics. All 24 Verify.ps1 checks passed including the new staged relative motion replay. Inspected crossing, stopped, passing, horizon and squall frames. A separate eight-heading check confirmed consistent chart-relative sun direction and alignment with the water shader. Broadside shadows can still occur under side lighting. The regular wave pattern at distance and abrupt civilian wake rotations remain visible. No frame-time benchmark yet.

## Port departures

See [Navigation](docs/Navigation.md) for controls, historical inputs, live AIS and advisory plans. The planner uses the same raster and pathfinder as the watch. The six-hour mission includes transit. Saves without departure keys default to the central station. Port-linked traffic remains synthetic. No external services are required.

All 23 Verify.ps1 checks passed. The input replay rejected land, selected Ocho Rios, tested custom endpoints and sailed from Kingston through save and restore. Inspected the briefing, split view and outbound chart. Changed the split replay waypoint because a new merchant occupied its previous click. An additional seed 62123 sweep arrived from all four ports on both hulls without collisions. Continuous voyages, real berths and real feeds remain open.

Open Play.cmd or import project.godot in the standard Godot 4.8 executable. Git baseline 694071d contains the training scenarios. See git log for the successive workflow, simulation, integration and final validation commits. The private GitHub origin tracks master.

## State and modules

- living/Blue.tscn is the entry scene. living/bridge.gd owns the UI, camera, event dispatch and in-world vessel proxies. living/world.gd advances by two simulated seconds per tick with a fractional wall-time accumulator in the bridge. It stores orders, fuel, track knowledge, case and assistance state, outcomes and the event journal. One binary Variant save with objects disabled is staged under a temporary filename before replacement. No editor import is needed.
- ocean.gd, the two shaders and gravely.glb are shared. The helicopter, traffic meshes and ocean are stylized. Original missions still use patrol.gd and fleet.gd plus watch.gd.
- Keep game rules independent of rendering. Verify.ps1 needs a GPU for the UI and input replays. The agent sandbox can report an unavailable shader cache. Godot rendered successfully on the RTX 3070 Ti. Tests ignore that specific warning and require explicit success markers.
- Seed 62123 is the input replay fixture. Launch tests from the repo root. Force an isolated test slot before touching saves. The random assignment changes traffic, call timing, papers and weather, with three leads and two emergency calls per watch.

## Validation | 2026-12-22

All nine checks passed. The original combat modes, navigation and camera, interdiction state, live menu and ship-only patrol passed. Eight seeded mid-inspection saves matched uninterrupted play after restore. An unattended watch expired with both rescue windows missed. Twelve accelerated patrols each closed three cases and assisted both calls without collisions. The follow guard was added after two seeds sent the ship back into crossing traffic.

The rendered input replay clicked through the brief, followed an approaching contact, changed camera, hailed, boarded, saved/restored during inspection, responded to both SOS calls, recalled the helicopter, ruled on the evidence, retried and stood down. At 16:33 it scored 100 with two seizures and a release. The negative replay returned from both old scenes, checked automatic pause, radio log and orders, released illicit cargo and seized permitted cargo. It ended at 15:06 with relief of command and 40 points. This caught a bug where the failure was delayed while paused. Screenshots reviewed from the parent directory. These were accelerated playbacks, not a real-time endurance test.

## Coastal build | 2026-12-23

- Geography is local and offline. The source inventory and revision IDs live under living/maps. tools/charts.py builds chart images and 8-cell-per-nautical-mile masks from the included geometry. living/geography.gd handles projection, ports, clearance and A* detours. Each chart is a separate sector. The 3D terrain uses the land mask with decorative elevations. The wider region is an index.
- Saved worlds keep region, ship, port service, weather, air search and deck-check state. Earlier saves without a zone load on the original schematic test chart. Save tests use isolated files. Never use the player's .blue-current.save as a test fixture.
- living/catalogue.json records two historical pairings and their exercise settings. Godot reads the ships and helicopters from local GLBs. Regeneration commands and references are in README.md.
- Southern Watch uses fleet.gd for combat, modules, linked orders and in-memory 20 Hz history. watch.gd switches between the current fleet and a read-only replay view. See docs/Training.md for controls. Standard stores and default kits retain the original defence result. Fitting and retry start a fresh engagement.
- Blue Current now uses 1,852 scene metres per nautical mile for the coast, traffic and deployed helicopter. Legacy exercises retain their own staging. Civilian vessels and the two Southern Watch escorts have simplified models. Ports are offshore exercise points. Depths are broad bands. Weather is procedural. The aircraft uses a shared fuel allowance and a fixed postflight delay. The campaign, a full equipment database, group patrols and realistic damage systems are outstanding.

## Validation | 2026-12-23

All 15 Verify.ps1 checks passed using standard Godot 4.8. Keyboard and mouse replays ran through the viewport with accelerated time. Reviewed the resulting menu, briefing, chart, camera, inspection, storm, service, helicopter, success, failure, refit, damage and replay screenshots. The renderer reported an unavailable shader cache in this environment. No script errors occurred in the final run.

- Kingston seed 62123 scored 100 with two seizures, one release, two rescues and no collisions. The deliberately adverse input run ended at 40 after two wrong rulings. The complete replay also checked the post-result theater screen.
- All twelve simulated geographic watches closed three cases and answered both calls without collisions. Shore checks rejected land, routed around a blocked headland and verified resupply and reload. The north coast input test used Thetis, zoomed and panned, resupplied, launched a Dolphin area search, restored it, retasked and recalled it and verified the deck lockout. In Port Antonio the squall reduced 6 nm identification to 3.3 nm before the range recovered.
- The fleet simulation covered all 16 equipment pairings under two store settings. Both ships survived 16 standard and 12 limited runs at the starting stations. Limited stores with a point gun and decoys in the rendered input replay stopped 12 threats, three through auxiliaries. Both ships survived. The replay scrubbed, switched cameras, rejected live orders, retried and verified loss with all defences held. Results come from fixed exercise seeds and do not measure general win chances.

## Coastal rendering pass

All 15 Verify.ps1 checks passed again after this pass. Reviewed menu, approach, optics, mooring, Dolphin, storm and result captures. Seed 62123 finished at 100/100 with no collisions. Fine seams can appear in shallow water.

The geography sampler and ocean shader share a 576 by 384 estimated depth field. A partial bottom mesh underlies shallow water. Terrain relief and intermediate depths are synthetic. The swell drives own-ship heave, pitch and roll visually. Navigation remains two-dimensional. The seven procedural surface profiles in living/traffic_models.gd use approximate dimensions. O locks optics to a visible selected contact and F4 hides the HUD. The patrol replay captures approach, optics and clean views before boarding. Inspect fine horizon aliasing at high magnification in future camera work.

## Harbor Shield | 2026-12-23

F6 or Harbor Shield from the menu instantiates Harbor.tscn. The coastal flag selects the convoy variant of fleet.gd and watch.gd. M follows Mercy, G toggles shore fire, V switches view, J reviews the result and F3 returns. Other Southern Watch controls carry over. This is a compressed fictional port with decorative terrain and no collision model. The fixed-route relief ship has no independent helm. The battery shares target reservations with escorts. The limited preset changes both the seed and stores.

All 17 checks passed, including simulated matrix and viewport play. Reviewed home, tactical, Mercy, pier, replay and limited-stores captures. With unchanged stations the standard preset won 16/16 kit combinations with battery support and 4/16 without. Limited won none at initial stations. Moving Brilliant to chart point (560,280) with limited default kits saved Mercy without a hit. The input test also played through loss with the battery held. These are deterministic fixtures. The GPU reported the existing shader cache warning.

## Blue Current UI and drone planning | 2026-12-23

D filters chart traffic, Z fits own ship and selected fix, I folds the deck panel. Click the north-up plot to reopen the paired chart. Zoom or pan releases pairing. Home resets the chart. Priority filtering hides routine contacts without changing simulation or orders. Save restore resets these view settings. The UI still uses fixed logical coordinates. The fleet scenes retain separate controls.

All 17 Verify.ps1 checks passed on the final build. Reviewed menu, briefing, priority, compact plot, evidence, boarding, SOS and report captures. Kingston 62123 scored 100 with two seizures, a release and two rescues. The expanded replay waits for deck controls to draw before clicking. One earlier Island Passage play_test.gd run failed at line 34. It passed unchanged in both subsequent full runs. Cause unconfirmed. Existing shader cache warning remains.

Drone support is planned under M6A in ROADMAP.md. Start with the command roster and a reusable destroyer scout concurrent with a helicopter rescue. No drone simulation or save format changes in this build.

## Fleet planning pass

Read [DroneOperations](docs/DroneOperations.md) and [Flagships](docs/Flagships.md) before M6A. Original scale silhouettes are in docs/FlagshipProfiles.svg. Planning only. No third-party assets imported into Trident. Start on the existing two hulls before replacing meshes. The first acceptance scenario is a reusable scout and helicopter handling simultaneous investigation and rescue, followed by deck service and a second sortie.

## Next

Follow ROADMAP.md for the priority visual, depth and shore-system work. Preserve the following gameplay backlog.


1. Introduce a second ship to the geographic patrol. Build persistent relative stations and independent assignments for search and rescue.
2. Add variation to Southern Watch. The default seed is forgiving with every package. Check that improvements have tradeoffs across raid patterns.
3. Expand sensor and aviation records with dated references. Improve vessel geometry and ocean-space tracking near land.
4. Deepen civilian radio replies, verification and case generation. Link patrol outcomes to a longer campaign and resupply decisions.

## M6A first scout

Blue Current supports an optional Kite via the briefing. Q dispatches or retasks and G recovers. The version 1 save has an optional scout dictionary. Existing files default to no scout. The light scout has its own power supply, chart marker, last-fix orbit and reduced identification range in squalls. A spare is used at recovery even after a short flight. Port service refills a surviving scout. Reserve return is automatic. Simultaneous recovery priority is simplified. This iteration has one chart-only drone, no 3D model, free-area patrol editor, relief scheduler or user-defined automation.

The dedicated living/kite_test.gd replay used isolated slots, checked both hulls, a legacy save without a scout, in-flight restore, ID beyond ship range, a mid-service save, relaunch, concurrent rescue and recovery. Reviewed loadout and rescue captures.
All 18 checks passed in Verify.ps1.

## Kite visual pass
K follows the airborne scout. Wheel zoom, drag orbit, F4 clean and V chart. Source notes in docs/Kite.md. Reviewed the cockpit overlay and close captures and widened the default camera. All 18 Verify.ps1 checks passed including the camera transition test. Airborne only, no deck animation yet. Next area patrols, multiple vehicles and the graphical loadout editor precede the major graphics pass.

## M6A paired reconnaissance

Blue Current now has two independently tasked airborne models on Gravely when bay 03 is set to Kite B. Thetis keeps the single fit. See README for inputs. The shared spare count lives on scout. Wing is the optional second vehicle. Save version 1 merges absent fields for older patrols. The deck timer serializes launches and arrivals while bench_until schedules the shared crew. These capacities and times are fictional game settings.

The briefing is a schematic slot editor with a sample single-pad sequence. Physical rotor clearances, deck animation, automatic handoffs between aircraft and other drone classes remain open. Repeat reuses the same vehicle as long as packs are available. When both request repeat the first to recover gets the spare. Recall all scouts to finish the watch.

Next is the graphics pass in ROADMAP.md. Preserve real-world source records for original models.

Verification passed all 19 Verify.ps1 checks. The new living/patrol_pair.gd replay fits two Kites, assigns an area and a track, checks helicopter blocking and queue cancellation, restores the active vehicle from an isolated save, waits for automatic relief by the same Kite, recalls and verifies recovery. Reviewed both hull layouts and the two-scout chart. The launch notification can briefly outlast the wait at high time compression. Read each aircraft status for current state.

## M6B lighting foundation

Ocean now receives directional shadows and uses a near-hull occlusion approximation. Water slopes follow the two swell phases with secondary ripples. The sky uses procedural clouds. Blue Current balances key and ambient energy by weather and time with warm menu lighting. No mesh changes or external assets.

All 20 Verify.ps1 checks passed including a new input replay for camera zoom and orbit. Reviewed daylight, close, horizon, menu, storm and cutter views. In the 960 by 600 blue-cutter capture, the rectangle at (75,155) sized 490 by 265 had 6,334 pixels with all RGB channels at least 0.98, down from 11,291 on 92e3908. This is a brightness proxy. Bright bridge faces, a thin distant horizon seam and simplified contact shading remain. Profile GPU cost separately before increasing detail. Controls in README.

## M6B Gravely and split view

Read docs/Gravely.md for geometry sources and approximations. The geographic chart stays anchored top left. Use minus or Split map, then the diagonal grip. The chart retains its projection and maps input through chart_local. Scale is session-only. An enlarged chart can obscure the ship at some angles. Zoom out or orbit on the exposed sea. Legacy charts are unchanged.

All 21 Verify.ps1 checks passed with APPDATA redirected for the test process to a writable cache after a shader-cache write failure. Reviewed menu, bridge, resized and orbit captures. living/split_test.gd replays selection, waypoint placement, independent zoom, resize, orbit and full chart restore. Thetis is still the prior model.

## M6B hull finishes and stern wash

Gravely and Thetis now have original mesh markings, revised fittings and a shared marine_finish shader. See docs/Gravely.md and docs/Thetis.md. Blue Current tracks up to 16 stern samples at six simulated seconds apart. Wake history is cosmetic and clears on load. Other traffic does not yet keep wake history. Outside Blue Current the original straight wake remains. Distant sea fades into the background, but a thin horizon line can still show. Reflections, actual spray and GPU profiling remain open.

All 22 Verify.ps1 checks passed with a writable process-local APPDATA cache. Reviewed the broadside, stern, turn and stop captures. The new living/wake_test.gd accelerates, changes heading, tests pause, stops, waits for foam expiry and switches scenarios to inspect Thetis. It writes no player saves. See README for controls.
