# Living Caribbean acceptance tracker

See [Unreal campaign release evidence and remaining U5 gates](Unreal/Readiness.md). The live watches, bounded Orra workshop and synthetic Pacific line are playable development slices. Full U4 acceptance remains open.

- [x] Unreal live watch development slice. Separate LW1 continuations and LW2 watches, delivered visual reports, offshore group orders, fuel, two roles, restart and rendered journeys. [Evidence](Unreal/WatchEvidence.md).
- [ ] Close outstanding [live watch checks](Unreal/WatchEvidence.md), creator, crossing and packaged release acceptance.

- [x] U2 · Add [open-water waves, hull response and speed-sensitive wakes](Unreal/Ocean.md).
- [x] U2b [Ship camera, coast, geographic swell, curved wakes, weather, spray and merchant response](Unreal/Ocean.md).
- [x] Pre-U3 Unreal realism pass. Improve nearshore terrain, lighting, spray, wind ripples, merchant geometry and speed loss in waves.
- [x] [Spectral ocean](Unreal/Ocean.md) with shared wave coefficients for rendering and motion, and Unreal FFT reference tests.
- [ ] Validate merchant resistance and motion against sea trials. Add machinery transients and directional resistance.

## U3 | [Weather, currents and civilian traffic](Unreal/U3.md)

- [x] Draft the staged plan and acceptance cases.
- [x] U3.0 Extract the simulation clock, environment query and legacy profile.
- [x] U3.1 Reproduce buoy and squall fixtures in Unreal with a chart probe.
- [x] U3.2 Add moving fields, surface currents and coverage handling.
- [x] U3.3 Couple [steering, fuel, ETA, spectral waves and relative wind](Unreal/Navigation.md) to the environment.
- [x] U3.4 [Schedule regional merchant voyages and verify dwell and identity across actor removal](Unreal/Traffic.md).
- [x] U3.4b [Seven hulls, ship motion and lights, traffic avoidance, anchorages, historical corridor fitting and coastal schedules](Unreal/Fleet.md).
- [x] U3.5 [Visual and passive reports in a squall, watch UI and drone library](Unreal/Watch.md).
- [x] U3.5b [Docking, contact tools, geographic chart, recognition, loadouts and model refinement](Unreal/Watch.md).
- [x] U3.6 [Verify replay, adverse cases, scale and the integrated exercise](Unreal/Acceptance.md).

- [x] Pre-U4 [Fleet detail, instancing, visibility budgets and bridge accessibility](Unreal/Rendering.md).

## U4 | [Persistent command and global scenario tools](Unreal/U4.md)

- [x] Plan Career and Theatre Command as primary modes sharing a persistent world.
- [x] U4.0 Define [The Long Wake](Unreal/LongWake.md), role permissions, stable IDs, relief reservations and recovery outcomes for LW-01 and LW-02.
- [x] U4.1 Import atlas drafts into [isolated preview](Unreal/Command.md). Validate Kingston and flag missing Pacific coverage before launch.
- [x] U4.2 Register [offline packs and Orra survey](Unreal/Pacific.md), isolate Orra geography and validate routes across space and time.
- [x] U4.2b [Local sea view, coastal relief, settlements, shelter, scheduled separation and navigation](Unreal/Pacific.md).
- [x] U4.3 Persist [campaign calendar, roster, reservations and settlement receipts](Unreal/Ledger.md).
- [ ] U4.4 Play The Missing Ferry and The Second Sailing in both roles with persistent consequences.
- [ ] U4.5 Create, validate and publish portable campaigns from the editor.
- [ ] U4.6 Test a trans-Pacific handoff and verify a 30-day campaign.
- [ ] U4.7 Audit packaged play, offline recovery, performance and accessibility.

## Ongoing player experience

For each new player-facing feature, make its controls discoverable in the bridge, provide keyboard and mouse paths where practical, use text alongside color, and preserve watch state when changing views. Check the normal departure flow, pause and return, high contrast, steady camera, and a smaller window in Unreal. Keep display options separate from simulation state. Compare performance using the same fixtures and report any visual compromise.

## First priority · Earth and civilian operations

- [x] U0 · Build an Unreal + Cesium regional survey from local ETOPO data. Test three geographic views and the mesh boundaries.
- [x] U1 · Simulate a single persistent merchant voyage. Verify fixed ticks, ordered waypoints, time acceleration, blocked routes, save failure and a cross-process resume.

- [x] Build standalone Earth relief viewer, zoom-dependent tiles, detailed Panama inset, coordinate selection, draft area export and separately queryable heights.
- [x] Compare real buoy conditions and a fictional wind event. Generate four original civilian ship studies and compare Panama and Suez traffic evidence.
- [ ] Follow [World](docs/World.md) for a Kingston to offshore Colón crossing. Share geodetic state, time, contact identity and weather across camera and resolution changes. Verify save, resume, date line and missing data.
- [ ] Profile the selected Unreal and Cesium runtime following the [technical roadmap](Unreal/ROADMAP.md). Measure residency, streaming stalls, frame time and coordinate drift.
- [ ] Build a surveyed coastal pilot, masks, anchorages, land cover and validated water connectivity. Keep lock passage unavailable pending appropriate data and service logic.
- [ ] Integrate [weather fields](docs/MarineWeather.md), vessel response and a [dated civilian population](docs/Merchants.md). Add LPG, geared cargo and separate large container hulls. Compare simulated counts with independent observations.

## Current delivery priorities

The [roadmap](ROADMAP.md) defines milestone scope. Follow the [career plan](docs/Career.md) for C0–C4 and the [status report](docs/ProjectStatus.md) for current limitations. Earlier M6–M8 items below retain their historical labels.

### M9 · Survivability

- [x] Four-zone fleet damage, subsystem outages, crew priorities, fires, flooding, progressive loss and replay.
- [ ] Add ship-specific side and overhead damage diagrams, asymmetric compartments, localized damage visuals, water spread and redundant electrical distribution with emergency generation.
- [ ] Model multiple crew parties, availability, transit, isolation, repair limits and service dependencies. Demonstrate one casualty where crew choice changes survival.
- [ ] Continue after the last raid. Track stabilization, mobility, tow, abandonment and return-to-port objectives. Carry damage through the voyage and workshop.
- [ ] Expand raid seeds and timings. Compare survival, system losses and crew interventions against the initial 31/32 Southern Watch loadout result.

### M10 · Vessel and equipment records

- [ ] Distinguish sourced facts, analogues and fictional tuning for every vessel, weapon, munition and subsystem. Include date, variant, units, evidence, uncertainty and rights.
- [ ] Separate Glasgow, Brilliant and Mercy layouts and verify modern patrol records before sharing equipment across eras.
- [ ] Validate modular fit, deck, power, ammunition, service requirements, readiness and maintenance. Test rejected configurations and shared simulation parameters.

### M11 · Career and scenarios

- [x] C0 · Introduce session ownership and isolated Career and Scenario saves. Retain direct access to all four existing exercises and version-1 patrols.
- [x] C1 · Launch one fixed-fit cutter, patrol Kingston, return, settle once and resume new orders. Test stand-down, duplicate settlement, failed write and recovery.
- [x] C2a · Buy a compatible Kite package at Kingston. Verify the balance, deck tradeoff, restart and return to helicopter service.
- [x] Four sized Thetis stations and seven-station Gravely fitting preview. Validate mount family, capacity, power, stored equipment and cost.
- [ ] C2b · Acquire a second hull, track physical module inventory per vessel and form a SAG. Test independent orders, group stations, inventory, loss and relief command.
- [ ] Integrate weapon mounts with combat, fire control, magazines, damage and visual attachments. Extend layouts to cruiser, corvette and drone carrier.
- [ ] C3 · Bring fleet combat into Blue Current. Preserve contacts, aircraft, fuel, ammunition, damage and clocks through escalation, withdrawal, repairs and reload.
- [ ] C4 · Link sectors, ports and theaters into a global career. Test transit, logistics, diversions, notices and offline continuity.
- [ ] Publish reusable scenario definitions with isolated scoring and replay. Retain editor and mod support as later tooling.

### M12 · Unmanned operations

- [ ] Expand the roster and per-hull loadouts. Extend optional automation, patrol relief, servicing and flight-deck management across ships.
- [ ] Add surface and underwater vehicles, surveys, fictional loitering and expendable roles, and coastal drone carrier operations. Apply the existing M6A test gates.

### M13 · Presentation and delivery

- [ ] Improve sourced ship and aircraft models, damage detail, atmospheric perspective, night lighting, dynamic weather transitions and responsive fleet panels.
- [ ] Extend original score, radio and spatial audio. Profile crowded battles, test motion readability, verify clean installs and prepare distribution.



## Sea rendering

- [x] Bake a shared FFT field, sample across tile boundaries and test periodicity.
- [x] Retain visible civilian stern paths through stops, add player bow spray and benchmark 0, 1 and 6 contact slots.
- [x] Recheck the low horizon, revise civilian silhouettes and measure CPU and shader height agreement.
- [x] Add inertial hull motion, harbor and squall profiles, live wind, crest memory and local reflections.
- [x] Test closing on a crossing vessel, fixed magnification, speed matching and continued travel at station.
- [ ] Run blind crossing trials at 1x and 5x with labels hidden. Include head-on, overtaking and loss of contact.
- [ ] Test GPU frame times in an active watch and measure interpolation error across the actual rendered triangles.

## Navigation and civilian traffic

- [x] Preview, select and sail from an offshore approach or custom point. Reject land and restore a voyage underway.
- [x] Weight background merchant routes with Jamaica's 2023 port visits.
- [ ] Measure historical AIS coverage and fit and validate traffic profiles per [Navigation](docs/Navigation.md).
- [ ] Prototype opt-in live AIS with delayed, stale, paused and disconnected states.
- [ ] Replay simulated route warnings through revision and cancellation. Review regional bulletin sources before real integration.
- [ ] Test adjoining depth tiles and continuous port-to-port voyages.

- [x] Local project skill, task ledger, architecture and design notes
- [x] Seeded traffic, changing visibility, identities and last fixes and radio history
- [x] Bounded navigation, accelerated clock, follow, safety and alerts
- [x] Investigations, air support, boarding, release, seizure and consequences
- [x] Distress calls, deadlines, resource limits and scored debrief
- [x] Save, resume and replay
- [x] Live 3D, chart, radio, overlays and access to both legacy missions
- [x] Play through normal and failure cases. Inspect screenshots and verify old missions.
- [x] Document the tested build, gaps and next steps

## Coastal Watch

- [x] M4 geographic sectors, generalized bathymetry, guarded navigation, sector index and replenishment
- [x] M4 weather crosses the local chart and affects sensors and the 3D view
- [x] M5 two dated unit records with ships and embarked aircraft
- [x] M6 independent search, retasking, return, fuel and turnaround
- [x] M7 Southern Watch optional packages, damage feedback and replay
- [x] M8 first group order with linked destinations
- [ ] Broader vessel catalogue, equipment provenance and flight-deck management
- [ ] Multi-ship patrol command, escort station keeping and persistent logistics
- [ ] More raid patterns and difficulty tuning

## Coastal rendering
- [x] Blue Current shared nautical scale, shallow bottom mesh and band-derived depth texture
- [x] Weather and light response, swell-driven ship motion, surface traffic geometry and O / F4 camera controls
- [ ] Higher resolution bathymetry, submerged-object visibility tests and underwater gameplay
- [ ] Finish model, lighting and interface polish and develop shore systems per ROADMAP.md

## Harbor Shield
- [x] Independent F6 exercise, shore raids, friendly battery and moving relief objective
- [x] Chart and 3D convoy camera, battery controls, damage and replay
- [ ] Geographic harbor, terrain-aware escort paths, collision handling and more varied raids

## Blue Current interface
- [x] Updated command menu, briefing, action buttons, watch and resource indicators
- [x] Priority chart, paired framing, folded deck plot, timed SOS and boarding progress
- [ ] Responsive layouts beyond the fixed 1280 by 800 canvas and fleet-wide interface alignment

## M6A planning gates
- [x] Research vehicle roles, optional automation and turnaround, audit model scale, define five original hulls and shortlist suppliers
- [ ] Implement the first [operations checkpoint](docs/DroneOperations.md) with isolated version 1 migration tests
- [ ] Build Kestrel and Sounder overhead clearance studies before approving art purchases
- [ ] Measure coverage gaps, operator interventions and inventory integrity under manual and delegated patrols

## Fleet drones · high priority
- [ ] M6A per-ship roster and modular drone packages for most modern hulls, starting with Gravely and Thetis
- [ ] Recon UAV and crewed helicopter operating concurrently, including rescue diversion, recovery and save migration
- [ ] USV harbor search and UUV seabed survey, mine contact and depth handling
- [ ] One-way attack and loitering roles in fictional combat exercises, defensive layers and replay

## Kite prototype
- [x] Hull-limited scout presets, manual track assignment, concurrent helicopter rescue, battery swap and return
- [x] Older save fallback and in-flight restore
- [ ] Expand vehicle roster and support alternating patrol relief between airframes


## M6A model and camera
- [x] Source-based Kite model, animated propellers, orbit camera and input replay
- [x] Recon areas and optional automated patrols
- [x] Multi-drone management, shared deck and maintenance queues
- [x] Graphical loadout editor with deck clearance previews
- [ ] Major graphics pass after the four M6A items. Require a source record for every model.

## M6B graphics

- [x] Balance sun and ambient light, enable directional shadows on the ocean, vary cloud and reflection detail. Add repeatable camera views.
- [x] First Gravely geometry pass, Navy dimensions, bridge, fittings and material groups. See docs/Gravely.md.
- [x] Resizable geographic chart with simultaneous ship orbit and map controls.
- [x] Reference aft details, add hull identification and apply a first paint and glass pass to Gravely and Thetis.
- [x] Blue Current player wake follows turns and fades after stopping. Fade the outer sea mesh.
- [x] Interpolate positions, share chart-fixed swells across ships, show relative motion and add wakes to up to six nearby surface contacts.
- [ ] Profile frame times, investigate remaining horizon and shadow artifacts, add ship reflections and improve turn histories for other traffic. See docs/Ocean.md.
- [ ] Finish atmospheric perspective, night lights and restrained interface glow.

## Verification

- [x] Register 30 scenarios with a second Kite timing profile. Check script discovery and isolate each suite's application data.
- [x] Verify stale-track camera behavior, dual-scout camera transfers, queue banner updates, silent combat review and muted launch events.
- [ ] Complete the [manual release checks](docs/Verification.md) for real-time frame pacing, offline installs and listening on different devices.

## Flight and ship motion

- [x] Stabilize the Kite camera independently of body rotation. Check 5x orbit, 60x framing, pause, drag, zoom, reset and recall.
- [ ] Review tracking through terrain occlusion, abrupt contact changes and simultaneous scout operations in rough weather.

- [x] Reproduce 115 m helicopter jumps at the two-second simulation boundary. Interpolate flight and camera positions on the ship clock. Measure steady flight and pause in living/aviation_test.gd.
- [x] Separate drone-only and mixed aircraft choices in the briefing, model, commands, camera and save. Verify a mixed rescue and two-scout recovery.
- [x] Add damped heel driven by actual turn rate and speed. Check a DDG turn and settling after a stop in living/wake_test.gd.
- [ ] Evaluate sharper turn transitions, low-speed pivot behavior and deck recovery at high time compression. Tune knots and rudder response on both hulls.

## Audio foundation

- [x] Define the first ten cues, event rules and listening checks in docs/Audio.md.
- [x] Source and credit initial console, alert, bow, rotor and missile effects. Verify playback and persisted mute.
- [ ] Compare more authentic shipboard launch recordings against the two stylized launch samples. Expand equipment variations.
- [x] Integrate six original environmental and aircraft loops, physical controls, radio and shore launch.
- [ ] Validate on speakers and headphones. Compare rotor and instrument balance in flight.
- [x] Add eight independent saved levels and separate point defense from console feedback.
- [ ] Expand event coverage in Blue Current. Verify at 1x and 60x.

- [x] Pan aircraft and fleet events, attenuate by distance and separate live damage and interception events from replay.
- [x] Add helicopter transitions, Kite recovery, rain on steel, spray, turbine and the Sundown / Night Watch instrumental pair.
- [ ] Separate both simultaneous drone motors, compare ship classes and extend the score beyond opening cues.

## Fleet presentation
- [x] Show ignition, independent missile exhaust, airbursts, impact spray and lasting hull fires in 3D and review.
- [x] Align fleet reflections with heading. Add Late Light for victory and three selectable tracks to F7.
- [x] Tie fire, scorch marks, flooding, list, sinking and damage-control priorities to four fleet zones.
- [ ] Validate ship-specific subsystem layouts and weapon variants against dated sources before claiming historical fidelity.
- [ ] Add post-raid survival, asymmetric compartments, crew availability and repair-party travel.
- [ ] Extend damage to patrol and aircraft after fleet calibration.
