# Trident | Unreal and Cesium technical roadmap

See [Unreal campaign release evidence and remaining U5 gates](Readiness.md). The live watches, bounded Orra workshop and synthetic Pacific line are playable development slices. Full U4 acceptance remains open.

See [watch evidence](WatchEvidence.md) for the current U4.4 implementation and its open checks. U5 remains deferred.

Decision, 29 December 2026. Unreal Engine 5.7 is the new runtime target. Cesium for Unreal provides georeferencing and streaming. The Godot alpha remains playable and supplies regression examples. The browser atlas stays available for data inspection. No career save is migrated in place.

## First outcome

One civilian ship departs open water off Kingston and reaches an offshore point near Colón in continuous simulated time. The player can switch from chart to ship view, accelerate, pause, save, close, resume and still recognize the same ship and its surroundings. The trial ends before the canal approach. The existing relief cannot establish a safe harbor channel.

## Responsibilities and boundaries

| System | Owns | Must survive |
|---|---|---|
| Simulation core, portable C++ | Fixed ticks, UTC, seeded events, stable IDs, orders and vessel state in SI units | Paused rendering, 1×/60× speed, headless replay |
| Geographic services | WGS84 geodesics, ECEF positions, vertical references, water masks, route checks | Longitude wrap, poles, missing or coarse coverage |
| Cesium and Unreal | Tiles, visual origin, camera, lighting, models, input and HUD | Unloaded actors, delayed tiles, camera jumps |
| Environment | Gridded wind, sea partitions, currents, precipitation, visibility and sampling time | Stale inputs, direction wrap, changing LOD |
| Civilian population | Schedules, port services, spatial lookup and persistent voyage IDs | Different camera radii, activation and deactivation |
| Scenario and saves | Versioned inputs, world/forecast revisions, seeds, event queue and checkpoint generation | Interrupted writes, schema upgrades, missing dependencies |

**The ship exists in simulation even when its Unreal actor is gone.** Store longitude and latitude explicitly in degrees. Keep altitude in metres with a named vertical reference. Convert to Cesium longitude, latitude, ellipsoid height at the rendering boundary, then to local Unreal centimetres. A camera jump must never change a ship's route, fuel, engine clock or weather. A tile load callback can update a mesh, never advance a simulation tick.

Use small C++ types for the authoritative state, Unreal subsystems as adapters, Blueprints for presentation and authoring, and UMG for the player interface. Begin in one module. Split modules when game and headless consumers actually share the core. Keep scenario editing and save files separate. Preserve offline data access and do not require ion credentials to launch the baseline.

## Incremental delivery

| Step | Deliverable | Test before moving on |
|---|---|---|
| U0 · Geographic survey | Native project, local 3D Tiles, coordinate conversion, presets and camera movement | Cold launch, visually inspect Kingston, Colón and the basin. Confirm tile data on disk, correct north, no token and an explicit missing-data failure. |
| U1 · One persistent voyage | One original GLB, ordered waypoints, fixed simulation clock and checkpoint. Use a coarse open-water test track independently validated against water data. | Same state at equal UTC under 1×, 60×, view switches, skipped frames and a process restart. Verify a rejected land leg and a failed save. |
| U2 · Sea-level presentation | Floating local origin, close-range ocean surface, vessel motion, wakes, chart and follow camera. Separate depth, water level and textured terrain. | Cross 15°N, then 13°N, without a visible snap. Validate loaded/unloaded tiles, hull height, zoom transitions and missing data. |
| [U3 · Weather and traffic](U3.md) | Port the [buoy replay and squall](../docs/MarineWeather.md). Schedule merchant traffic from [regional evidence](../docs/Merchants.md). | Compare fixed samples with the atlas. One ship retains its identity through despawn. Dwell time changes visible density independently from transit counts. |
| [U4 · Campaigns and global scenario tools](U4.md) | Establish Career and Theatre Command as primary experiences with a shared persistent world. Begin with two linked orders in [The Long Wake](LongWake.md). Accept a validated atlas draft, UTC, area, entities, objectives, weather mode, optional detail packs and conditions at start | Test date line, high latitudes, unsupported coverage, offline use, instant camera relocation and package installation on a clean machine. |
| U5 · Gameplay migration | Bring across patrol, aviation, mission scoring, damage, fleet commands and deeper officer progression into the U4 campaign framework one tested journey at a time | Compare outcomes with the original fixtures. Migrate only copies of saves with explicit version checks. Keep original files intact. |

## Measurement and risks

Capture the build number, GPU, viewport, settings, cache state and scenario seed. Time both the game and render threads, p95/p99 frame time, VRAM, RAM, loaded tiles and simulation steps per second. Measure a single ship before scaling to 100 local and 10,000 scheduled contacts. Establish a 1080p baseline before promising a 60 fps target. Include a rapid camera jump, offline run and repeated save/restore in every release gate.

Use [NOAA relief and existing research](../docs/World.md) as the regional overview. Rendering elevations relative to a simplified zero surface is acceptable for U0 only. Before a deck-level or draft-sensitive test, define geoid, tide and chart-datum conversions and resolve near-shore water connectivity. Before shipping, stage non-asset tiles as loose files or implement an Unreal-aware accessor and test it in a packaged build. Preserve dataset and plugin credits.

The first deferred item is expanding the whole globe to high resolution. Prove one continuous crossing and a reliable save first. Global satellite imagery, a dedicated backend, multiplayer and a full rewrite of the shipyard are outside U0–U2.
