# Project Trident roadmap

## Current world priority · 29 December 2026

Develop new systems in Unreal Engine 5.7 and Cesium. Follow the [technical roadmap](Unreal/ROADMAP.md) from the [regional survey](Unreal/README.md) to a persistent Kingston–Colón voyage. Keep the Godot game available for regression testing and preserve the [portable height store](docs/World.md). A globe viewer, weather experiments and four civilian studies are available in [World atlas](world/Atlas.html). See [regional population design](docs/Merchants.md) and [ocean forcing](docs/MarineWeather.md). The campaign plan below remains the longer-term goal.

## Product direction | 24 December 2026

**Career / Campaign** is the long-term primary mode. Begin with one configured ship, earn command points through missions, acquire additional hulls and lead a flotilla or surface action group across a global chart. **Scenarios** provide independent historical or fictional exercises with no career requirements or rewards.

Read the [career integration plan](docs/Career.md) for the proposed campaign loop, interface, progression examples, state ownership, migration and test gates. [Project status](docs/ProjectStatus.md) describes what ships today. [TASKS](TASKS.md) tracks work. Kingston now supports a single-cutter career, saved watches and repeatable orders.

**Immediate integration goal:** complete a Kingston patrol, return to port, receive one itemized award, save and carry the same ship into new orders. Start this alongside the survival and catalogue work. Connect combat after recovery, ship data and timekeeping are reliable.

The milestone table below supersedes earlier M9–M11 numbering. Persistent theater logistics now fall under M11. Scenario editing and mod support remain future tools after the standalone scenario format is stable. Presentation, performance and distribution continue under M13.

## Sea rendering and readable ships

The [spectral ocean](docs/SpectralOcean.md) combines a baked sea, a small real-time wind band and four long waves. [Wake effects](docs/WakeEffects.md) include moving contact spray. Next run blind motion tests, measure a full patrol and tune station keeping through turns. Compare a local foam buffer and larger GPU cascades independently against the [current benchmark](docs/SeaArt.md).

## High priority | Navigation, AIS and regional notices

[Departure controls, source data, analysis protocol and acceptance cases](docs/Navigation.md)

- **Playable now** — Choose an offshore port approach or open-water position and plot a passage in one of three Jamaican sectors. Annual port activity weights simulated merchant routes.
- **Historical AIS analysis** — Establish licensed coverage by port and class, then measure seasonal flows, density, arrival times, speeds and dwell. Validate synthetic traffic against unseen weeks.
- **Live AIS** — Offer an optional read-only real-time overlay with source age, coverage gaps and offline fallback. Keep live identities separate from playable cases.
- **Area notices** — Add UKMTO-style advisories and warnings filtered by route, radius or port, including corrections, cancellations and expiry. Evaluate NAVAREA IV and local sources for a separately labeled real-world inbox.
- **Continuous sailing** — Build higher resolution coast and depth tiles, test port channels and seam crossings, then support free voyages and a mission-area picker independent of the six-hour patrol.

## M6A development plan

[Drone operations, automation and integration tests](docs/DroneOperations.md) · [Five flagship concepts and model sourcing](docs/Flagships.md) · [Comparative profiles](docs/FlagshipProfiles.svg)

Prioritize roster and save migration, the briefing loadout editor and manual mixed operations. Next add optional patrol rotations, wet vehicles, fictional combat roles and the carrier stress test. Use the ship profiles to test storage, landing, service and concurrency independently. These studies are planning artifacts.

## High priority · Drones across the fleet

**Core design goal.** Most playable ships, including guided-missile destroyers, should be able to carry drones in modern scenarios. Make the player choose which mix to embark and when to risk losing it. Keep historical scenarios faithful to their period, with an explicit fictional refit option for experimentation. The Kite prototype covers the first reconnaissance workflows. Broader fleet coverage is planned.

**First playable mission.** Give Gravely a small reusable reconnaissance aircraft alongside its helicopter in Blue Current. Launch the drone to identify a lead. When an SOS interrupts, send the helicopter to assist while the drone keeps the vessel in sight. Resume the investigation, recover both aircraft and see which platform contributed each identification in the report. Repeat on Thetis with a smaller allowance and test an interrupted recovery.

| Vehicle family | Player choice | First acceptance check |
|---|---|---|
| Reconnaissance UAV | Carry small deck scouts or a larger rotary-wing aircraft. Search, observe, retask and recover. | A scout maintains a contact through a helicopter diversion. Last fixes age when observation ends. |
| One-way attack drone | Allocate limited expendable stores in combat scenarios. Require a deliberate player commitment. | Confirmation, cancellation before commitment, expenditure and outcome appear in replay. |
| Loitering munition | Hold a limited-duration patrol in reserve, authorize a fictional engagement or let the opportunity pass. | Expiry, abort and expenditure are distinct outcomes. No autonomous release against unknown tracks. |
| Uncrewed surface vessel (USV) | Send a recoverable scout boat to monitor harbor traffic, investigate a call or help search for survivors. | The boat respects land and shoals, reports observations and returns to a moving parent. |
| Uncrewed underwater vehicle (UUV) | Survey the bottom, inspect submerged contacts and mark possible mines for later review. | Depth and seabed clearance constrain travel. Survey discoveries persist through save and restore. |

**Shared command UI.** Add a Drones tab alongside the case desk. Group vehicles by parent ship and domain. Show role, ready count, assignment, endurance, control status and recovery queue. A single selection links the roster, chart, camera and log. Keep the primary track selected while assigning another asset. Highlight expiring endurance and blocked recoveries, and keep drone contacts visible in priority mode. Support mouse and keyboard, group orders and read-only replay.

**Modular packages.** Give hulls configurable deck, hangar, boat-bay and operator capacity. Show compatibility and tradeoffs before sailing. Compact kits should fit most ships. Larger types may require giving up a boat or helicopter slot. Let tenders and carriers support larger mixed complements. Track reusable vehicles, losses, service delays, replacements and consumable stores separately. Keep civilian patrols unarmed. Include friendly and opposing drones in combat exercises so the existing defense layers face varied threats.

**Development order**

1. Generalize the single-aircraft state into a per-ship roster, with migration for existing saves. Deliver the destroyer reconnaissance and rescue mission and its complete input replay first.
2. Add surface scouts and the harbor search mission. Introduce underwater surveys alongside better bathymetry, visibility and mine contacts.
3. Add expendable and loitering roles to a fictional Harbor Shield variant, with clear player authorization, defensive interactions and after-action accounting.
4. Expand hull compatibility across the catalogue, then connect replenishment, losses and readiness to campaign logistics.

**References for original models.** Start with [NAVAIR's MQ-8C Fire Scout](https://www.navair.navy.mil/news/MQ-8C-Fire-Scout-achieves-initial-operational-capability/Mon-07082019-1039) for rotary-wing reconnaissance, [Saildrone survey craft](https://www.saildrone.com/capabilities/ocean-mapping) for surface survey roles and [WHOI REMUS](https://www.whoi.edu/what-we-do/explore/underwater-vehicles/auvs/remus/) for underwater vehicles. Record dated public references for each family before modeling it. Use original geometry, fictional game statistics and explicit scenario compatibility. These examples do not establish equipment carried by a particular ship.

## High priority · Coastal realism and shore defence

Planning review · 23 December 2026 · Baseline `a83a130` · The table tracks full acceptance goals. Initial coastal rendering and Harbor Shield are playable.

**Art direction.** A believable Caribbean at sea, with a restrained 1980s command display. Keep the animated background, translucent dark glass, legible track symbols and neon accents. Let sunlight, water clarity, weather and materials determine the color of the world.

**First playable target.** Follow Thetis from deep water to a simulated anchorage near Ocho Rios. Watch the bottom emerge over sand, reduce speed, launch the Dolphin and inspect a fishing boat. Compare the same approach in a squall and at dusk. Repeat with Gravely. In a separate fictional exercise, protect a relief ship entering the same harbor with a ship escort and a friendly shore battery. Keep the unarmed patrol playable independently.

| High priority | Scope | First acceptance check |
|---|---|---|
| [ ] World scale and seabed · M1/M4 | One camera transform, terrain and water depth in meters | A known object keeps its chart bearing and clearance when cameras switch |
| [ ] Water and lighting · M4/M13 | Shallows, reflections, waves, sky, shadows and weather | The same seabed changes appearance with view angle, daylight and water clarity |
| [ ] UI and cameras · M1/M13 | Responsive command panels, contact priorities and unobstructed ship views | Complete a boarding and divert air to an SOS without losing the selected track |
| [ ] Models and materials · M5/M13 | Upgrade the cutter, destroyer, aircraft, traffic and shore landmarks | Hulls, decks and silhouettes hold up in close view and at distance |
| [ ] Motion and handling · M2/M6 | Vessel inertia, sea response, rotorcraft and wakes | A turning wake follows the actual course and speed. A stopped ship settles |
| [ ] Shore combat · M7/M8 | Land-based anti-ship cruise missiles and friendly missile defence | An escort and a shore battery can defend the same relief ship, with results in replay |

Start scale, UI layouts, model review and the shore encounter design together. Prove the water and vessel motion on one coast before extending them across the three sectors. Treat depth support as current work. Playable submarines, mine warfare, a larger fleet and campaign persistence follow the first coastal exercise.

## Blue Current interface

The first command interface pass adds priority traffic, paired framing, a folded deck plot, persistent SOS access, inspection feedback and a notification strip. Next, address variable screen widths and carry shared controls into fleet exercises and the drone roster.

## Harbor Shield prototype

F6 launches an independent fictional exercise with coastal launch sites, a friendly battery, a moving relief vessel and two escorts. The exercise records ship and battery outcomes in replay. Next, integrate a geographic harbor with real navigation constraints, improve shore silhouettes and align escort movement with the patrol simulation. The current schematic exercise uses a fixed route and separate scale.

## Existing milestones

| Phase | Goal | State |
|---|---|---|
| M0 | Repository, workflow, tests, playable Godot entry | Active |
| M1 | Tactical and cinematic views | Prototype |
| M2 | Moving traffic, helm, contact states, accelerated clock | Playable alpha |
| M3 | Operation Blue Current, inspections, rescues, report, save | Playable alpha |
| M4 | Geographic coastline, bathymetry, ports and weather | Playable in three Jamaican sectors |
| M5 | Dated, sourced vessel and equipment catalogue | Two sourced ship and aircraft packages. Broader equipment data pending |
| M6 | Expanded aviation and maintenance | Area search, retasking, deck checks and replenishment playable. No hangar roster |
| M6A | Fleet drone roster, air, surface and underwater operations | High priority. Start with shipboard recon and a concurrent helicopter rescue. |
| M7 | Fleet defence, damage and combat replay | Southern Watch has auxiliary kits, damage feedback and timeline replay |
| M8 | Multi-ship command, formations | Two-escort linked destinations in Southern Watch. Campaign group control pending |
| M9 | Damage and survivability | First four-zone build in F2 and F6. Next prove post-raid survival and port repair. |
| M10 | Sourced vessel and equipment database | Two dated patrol packages. Validate variants, interfaces, availability and simulation values. |
| M11 | Unified operations, career and scenarios | C0–C2a playable in Kingston. Sized modules and shared power on Thetis, temporary destroyer fitting preview. C2b–C4 planned. One ship through global command, separate standalone missions. |
| M12 | Expanded unmanned operations | Extend the Kite prototype to more hulls, domains, carrier operations and optional delegation. |
| M13 | Models, presentation, audio, performance and distribution | Active. Preserve existing effects and three themes while improving visual and audio fidelity. |

## Earlier graphics assessment and implementation plan

The following assessment records the original baseline. Consult the current [status](docs/ProjectStatus.md) and [acceptance tracker](TASKS.md) for progress.

### 1. Put the coast, ships and seabed in the same world

The current 2.2 nm approach in the deck view explains why ships look miniature. `living/bridge.gd` places the contact about 163 scene units away, roughly one 155-unit Gravely hull length. The actual separation is about 4,075 m. Terrain uses 64 units per nautical mile, the helicopter has its own distance curve, and the camera clips at 4,000 units. Changing the shader alone would leave water, hulls and terrain out of alignment.

- Keep nautical miles, knots and fixed simulation ticks in the patrol. Convert positions once to local meters relative to a camera origin. Give vessels, aircraft, land sites, sea floor and effects the same transform. Shift origin without moving the chart or changing wave phase. Use a distant terrain pass, horizon haze and optical zoom to retain scale. Provide a clearly marked tactical inset for distant identified targets.
- Today `living/geography.gd` stores four depth bands. Its second byte plane measures proximity to blocked cells. Neither gives depth in meters. Retain the existing shore mask and route guard for compatibility. Bake separate signed elevation, validity and source-type tiles offline, with matching chart projection and edge samples. Land height is positive, submerged ground is negative, and gameplay depth is positive down from mean sea level. Preserve unknown values and flag disputed coastline cells.
- Start with [GEBCO 2026 and its Type Identifier grid](https://www.gebco.net/data-products-gridded-bathymetry-data/gebco2026-grid). The 15 arc-second spacing is roughly 440–460 m near Jamaica. Use it for regional seabed shape. Check the [NOAA survey viewer](https://www.ncei.noaa.gov/maps/bathymetry/?layers=nos_hydro) for local coverage. Where detailed surveys are unavailable, identify hand-shaped harbor and shoal patches as simulated. Keep the survey source, datum, date, resolution and [GEBCO credit and disclaimer](https://www.gebco.net/data-products/gridded-bathymetry/terms-of-use) with each build. Game use only.
- Replace noise-based coastal elevations with a trial [Copernicus GLO-30](https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM) crop after datum and attribution review. Match the shoreline explicitly and retain the existing silhouette as a fallback.
- Derive the chart contours, near-field seabed and simulation queries from the same versioned surface. Test a virtual submerged hull, a bottom object and a tethered object over a slope. Check draft, bottom clearance and depth bounds through save/load and replay. Keep moving wave height separate from chart depth. Prevent camera, reflections, labels and shadows from revealing undiscovered objects.

### 2. Make the water and light explain the time and place

The current sea uses an opaque, unlit plane with two sine waves. Its pink highlight is tied to screen position. The sky sits outside the 3D viewport and the sun light has a fixed direction. Water stays dark even at the beach.

- Render a shallow bottom with sand, rock and sparse vegetation. Use the depth map for bottom elevation and the actual distance light travels through water for attenuation. Fade from visible sand through turquoise shelf water into deep blue. Allow silt and storm conditions to reduce clarity without changing bed depth. Stronger grazing reflections, subtle refraction and foam should soften the shore and waterline.
- Prove the effect in the current Godot Compatibility renderer. Render the opaque bottom and authorized objects first, reconstruct linear scene depth in the same 3D viewport, then shade the surface. Test off-screen edges, transparent spray, wet hulls and half-submerged shapes. Use an environment reflection fallback and compare Forward+ only after profiling. See [Godot screen reads](https://docs.godotengine.org/en/stable/tutorials/shaders/screen-reading_shaders.html) and the [renderer feature table](https://docs.godotengine.org/en/stable/tutorials/rendering/renderers.html).
- Drive sky, reflections, highlights, shadows and haze from one sun direction and weather state. Aim for neutral daylight, softer diffuse squalls, warm dusk and restrained deck and navigation lights at night. Keep the retro sunset available in the menu. Replace the uniformly subdivided water plane with finer geometry nearby and progressively coarser rings offshore.

### 3. Reduce clutter without losing command information

The fixed 1280 × 800 interface uses a fallback font and separate layouts for patrol and fleet duty. The patrol's full-height contact panel takes roughly 29% of the width in deck view. At anchor, the service status repeats across the contact panel, log, toast and controls.

- Use one responsive layout across the briefing, chart, 3D, loadout and replay screens. Keep the chart's full inspector. Collapse it in 3D to a contact strip with identity, range, confidence and next action. Expand for evidence, orders and confirmations. Let the player hide the HUD for a clear view and return to the same selection.
- Keep cyan for selection and friendly state, amber for decisions, and reserve urgent contrast for distress or threats. Pair every color with a shape, icon or label. Use tabular numerals, scalable type and adjustable background opacity. Add visible keyboard focus, tooltips and reasons for disabled controls. Show whether time is running in every overlay.
- Give SOS, the selected unit and the next waypoint label priority over ports and secondary traffic. Offer toggleable depth, weather, air and shore layers. Separate estimated coverage from confirmed tracks. Combine repeated progress notices into one countdown. Highlight the important evidence and explain the consequences of a ruling.
- Keep the ship and the selected contact in the usable part of the frame. Add a stabilized horizon, optional reduced motion, bridge-height view and smooth chart/ship/air transitions. Test ultrawide, 16:9 and 16:10 with keyboard and mouse at two UI scales.

### 4. Improve the models that players see most

A read-only inspection of the four local GLBs found no image textures or embedded animation clips. The main rotors already turn in code. Civilian ships and the two Southern Watch escorts use simple procedural geometry.

| Current file | Triangles | Mesh primitives | Recommended first pass |
|---|---:|---:|---|
| `thetis.glb` | 5,278 | 7 | First reference ship. Shape the submerged hull, refine the bow, bridge glass, hangar, boarding craft and deck fittings |
| `gravely.glb` | 4,143 | 274 | Consolidate static pieces by material, preserve movable parts, complete the underwater hull and improve the mast, panel detail and flight deck |
| `dolphin.glb` | 12,804 | 7 | Refine glazing, paint, gear, tail fan and deck contact |
| `seahawk.glb` | 11,552 | 9 | Improve the sensor housing, doors, rotor motion and landing stance |

Use Blender source files or generators, consistent meter scale and a waterline origin. Keep attachment points for aircraft, radars and swappable equipment. Bake material detail into base color, roughness, normals and occlusion. Use edge highlights, varied deck wear and restrained salt staining. Make three levels of detail and simple collision shapes. Measure draw calls before and after merging parts. Primitive counts alone cannot predict frame time.

Give the first inspection target a convincing waterline and visible wheelhouse. Then replace the cargo ship, rescue yacht, tanker and escort placeholders. Add ports with recognizable breakwaters, cranes, navigational lights and buildings. Compare against [Gravely flight operations](https://www.dvidshub.net/image/8954036/uss-gravely-maritime-operations) and [Thetis with an MH-65](https://www.dvidshub.net/image/8024866/us-coast-guard-cutter-thetis-conducts-counterdrug-patrol) for proportions.

### 5. Give ships and aircraft weight

The patrol already limits acceleration and turn rate. Visual roll and heave come from independent sine waves, while the helicopter moves straight toward its next point at a fixed speed. Southern Watch uses a separate movement model.

- Retain deterministic simulation and interpolate the visuals. Tune acceleration, coasting, stopping distance, rudder response, turn radius and drift per hull. Predict turns before reaching a waypoint. Recheck safety over the whole swept hull on sharp turns and at accelerated time.
- Sample the same wave field at bow, stern, port and starboard. Filter pitch, roll and heave according to hull size. Anchor foam, bow spray, prop wash and persistent curved wakes to each moving vessel. Test reduced motion with the horizon stabilized.
- Add spool-up, lift, acceleration, banking, approach and recovery relative to a moving deck. Keep landing gear on the deck while attached. Use separate simulation and visual detail budgets so a slower frame cannot change a rescue or impact.

### 6. Make the shoreline part of fleet defence

**First scenario · Harbor Shield.** A relief vessel approaches a fictional port. A hostile shore battery introduces an anti-ship cruise missile threat. A friendly land-based missile defence unit can cover part of the approach. The player must escort the relief vessel through the exposed stretch and manage finite defensive stores. Keep all sites, ranges and performance fictional.

- Represent a shore sensor, cruise missile battery, defensive battery and protected port as separate scenario entities. Give each a side, location on land, condition, inventory where applicable, and a visible, suspected or unknown contact state. Show the player's shore units in the same inspector as escorts.
- Adapt Southern Watch's engagement and recording logic to geographic coordinates and consistent time units before combining scenes. Share track identity and engagement assignments across friendly ships and shore units. Account for interrupted coverage, damaged sensors, ammunition depletion and manual hold orders. Keep the existing two-escort exercise as a regression case.
- In the chart and 3D camera, show only information the player has earned. On replay, identify the defending unit, layer, result, stores spent and interruptions in coverage. Compare identical runs with shore support active, unavailable and depleted. Verify a protected arrival, a failed escort, no duplicate scoring and no information leak through reload.

## Model and material shortlist

Listing review only. No external files have been obtained, imported or tested. The first six listings display Creative Commons Attribution. External triangle counts come from the listings. Confirm the exact license version, authorship, bundled textures and permitted redistribution before use. Keep the creator, source, license, credit and change record with each adopted asset. See [CC BY guidance](https://creativecommons.org/licenses/by/4.0/).

| Role | Candidate | Assessment |
|---|---|---|
| Patrol target | [Old Rusty Fishing Boat · Ottto3d](https://sketchfab.com/3d-models/low-poly-old-rusty-fishing-boat-3713c37983ea4c04b87fe173e2631b76) | First trial. 10.5k triangles, PBR materials and Blender origin. Check scale, deck and underwater geometry |
| Merchant traffic | [Container Ship · RM02](https://sketchfab.com/3d-models/container-ship-aaa41cca946b4a08bc08cf692b7757be) | 188.7k triangles. Reduce repeat geometry and instance containers before fleet use |
| Air defence | [Hawk · Dominik Biały](https://sketchfab.com/3d-models/mim-23-hawk-sam-air-defence-system-game-ready-8728909b6ce24ef8baeffabbf5bae8f4) | 53k triangles. Listing includes Blender, rigged and static FBX, and PBR textures. Visual candidate for a period scenario |
| Coastal vehicle | [Army truck · Virenimation](https://sketchfab.com/3d-models/low-poly-truck-95222c502299426099efba60e8f30bed) | 68.6k triangles. Evaluate as a common carrier with original, fictional radar and launcher modules |
| Submerged test hull | [Submarine · Shivansh Singh](https://sketchfab.com/3d-models/submarine-8239a2b80ffc4cef84362bed12dc5cd9) | 3k triangles. Test silhouette, submersion and occlusion before investing in a detailed boat |
| Underwater visibility test | [Sea mine · AbsoluteMadLadd](https://sketchfab.com/3d-models/sea-mine-5df948888c3748479a8b83ac1c5e0066) | 23.9k triangles. Inspect provenance and simplify for repeated objects. An original proxy is also practical |
| Coastal light and surfaces | [Qwantani Noon](https://polyhaven.com/a/qwantani_noon_puresky), [Overcast Soil](https://polyhaven.com/a/overcast_soil_puresky), [Seaside Rock](https://polyhaven.com/a/seaside_rock) | [Poly Haven CC0](https://polyhaven.com/). Compare daylight and cloud lighting on the same boat and test shoreline texture scale |

**Hold for review.** The [WMEC 270 listing](https://www.turbosquid.com/3d-models/3d-coast-guard-wmec-protection/324291) is editorial-only. The [Flight IIA pack](https://www.cgtrader.com/3d-model-packs/arleigh-burke-class-flight-i-flight-iia-flight-iii) depicts Winston S. Churchill and carries a no-AI restriction. Retain the original player ships. A [dedicated anti-ship truck](https://www.cgtrader.com/3d-models/vehicle/truck/tactical-anti-ship-missile-truck-camouflage) is a marketplace alternative pending rights, formats and geometry checks. Review [packaging terms](https://help.cgtrader.com/hc/en-us/articles/360015124437-Royalty-Free-License) before considering any commercial model in a project that loads loose GLB files.

## Verification for the next build

1. Capture matching baseline and candidate views of open water, a shoal, a close pass, flight recovery, the squall, dusk and shore defence. Include both a clean camera and the regular interface. Inspect for scale jumps, shimmer, clipping, hidden contacts and readable alert states.
2. Replay real inputs for anchoring, interdiction, rescue and escort success and failure. Check 1×, 5× and 60× patrols, pause, restore, air retasking and combat scrubbing. Preserve the [verification matrix](docs/Verification.md) and register new cases in `Verify.ps1`. Use isolated saves.
3. Establish frame time, draw calls and memory before replacing assets. Proposed target on the current RTX 3070 Ti is 60 fps at a true 1920 × 1080 render resolution, including the busy harbor. Record slow frames and compare identical cameras. This is a proposed target, with no new benchmark in this review.

## M6A prototype update

Blue Current supports two Kites on Gravely, one on Thetis, optional helicopter support and automatic repeat patrols. See [current controls](README.md#kite-reconnaissance) and [future fleet operations](docs/DroneOperations.md).


## Visual production order

M6A items 1–4 playable in Blue Current. Deck clearance uses slot limits and a shared pad sequence. Physical geometry checks remain future work.

1. [Kite model and follow camera](docs/Kite.md) using real reference dimensions.
2. Area reconnaissance and optional patrol automation.
3. Multiple drone management and shared deck scheduling.
4. Graphical loadout editor with visual stowage and deck conflicts.

Then undertake the graphics overhaul. Begin with measured lighting, exposure and contact shadows. Follow with material detail, water and wake interaction, then atmospheric perspective and restrained neon UI bloom. Aim for intricate 1980s mechanical animation detail in original, sourced machinery. Record references, scale checks, rights and performance before accepting replacements.

## Soundtrack direction

Use Quick Drive as a reference for the sense of motion. Give Trident its own more melodic, layered yacht rock groove, with warm electric piano, clean guitar, rounded bass and interlocking percussion under the 1980s synths.

For patrols, let the melody breathe over a relaxed but steady beat. As contacts develop, bring in more rhythmic layers. In combat, keep the groove recognizable and leave room for radio calls and alerts.

## Foundational sound effects

The [audio plan](docs/Audio.md) covers the current mix and three themes. Continue testing transitions at 1x and 60x. Preserve long quiet stretches and audible distress alerts.
